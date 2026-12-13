#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_nfc.h>
#include <furi_hal_rfid.h>
#include <lib/drivers/st25r3916.h>
#include <gui/gui.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint16_t a, p; // Q2 ADC codes, four readings per field pulse
} Pair;

static uint8_t adc(uint8_t cmd) {
    uint8_t v = 0;
    st25r3916_direct_cmd(&furi_hal_spi_bus_handle_nfc, cmd);
    furi_delay_us(300);
    st25r3916_read_reg(&furi_hal_spi_bus_handle_nfc, ST25R3916_REG_AD_RESULT, &v);
    return v;
}

static Pair sample(void) {
    // Pulse the field only during a measurement to limit thermal drift.
    furi_hal_nfc_poller_field_on();
    furi_delay_us(1200);
    unsigned a = 0, p = 0;
    for (int i = 0; i < 4; i++) {
        a += adc(ST25R3916_CMD_MEASURE_AMPLITUDE);
        p += adc(ST25R3916_CMD_MEASURE_PHASE);
    }
    st25r3916_clear_reg_bits(&furi_hal_spi_bus_handle_nfc, ST25R3916_REG_OP_CONTROL,
                             ST25R3916_REG_OP_CONTROL_rx_en | ST25R3916_REG_OP_CONTROL_tx_en);
    return (Pair){a, p};
}
enum Page { Home, Zero, Live, Grid, Result, Help, Error, Leave, Replace };
enum Mode { Meter, Peak, Deep, Dual, Finger, Manual, Timed, Alert, Language, Guide, NumModes };
typedef struct {
    int16_t a, p;
} Vector;
typedef struct {
    uint32_t generation;
    Vector slots[4];
    uint8_t valid, lang, choice, alert, size, interval;
    uint8_t version, check;
} Config;

typedef struct {
    enum Page page;
    uint8_t menu, size, w, h, pos, done, gain, help, progress, peak, noise;
    Pair base, raw, cells[60];
    uint8_t scores[60], trace[60];
    int saved;
    bool map, active, pinpoint, alerted, dirty;
    uint8_t choice, alert, count, cursor, last_band;
    Pair window[5];
    uint8_t hits, confirmed;
    uint32_t pulse;
    Config cfg;
    uint8_t lang, interval, slot, training, deepScore, match, notice;
    Vector train[3];
    bool paused, sdError;
    uint32_t deadline, nextLf;
    uint16_t lfRef, lfNow, lfNoise;
    Pair deepSet[25];
    uint8_t deepCount, deepPos;
    uint16_t scatter;

} Model;
typedef struct {
    Model display;
    NotificationApp *notify;
    FuriMutex *lock;
    FuriMessageQueue *q;
} App;
#define T(tr, en) (m->lang ? (en) : (tr))
static const char *const names[2][NumModes] = {
    {"Canli", "Tepe bul", "Derin olcum", "Cift frekans", "Profil", "Harita", "Oto tara", "Uyari",
     "Dil", "Kilavuz"},
    {"Live", "Pinpoint", "Deep scan", "Dual band", "Profile", "Map", "Auto scan", "Alert",
     "Language", "Help"}};
static const char *const alerts[2][5] = {{"Kapali", "LED", "Ses", "Titresim", "Hepsi"},
                                         {"Off", "LED", "Sound", "Vibrate", "All"}};
static const char *const gains[] = {"Oto", "x2", "x4", "x8", "x16"};
static const uint8_t seconds[] = {1, 2, 3, 5};
static const char *gain_name(const Model *m) {
    return m->choice ? gains[m->choice] : T("Oto", "Auto");
}

// Alternate records so a failed write cannot destroy the last valid configuration.
static uint8_t checksum(const Config *c) {
    const uint8_t *p = (const uint8_t *)c;
    uint8_t v = 0xc7;
    for (size_t i = 0; i < offsetof(Config, check); i++)
        v = (uint8_t)((v << 1 | v >> 7) ^ p[i]);
    return v;
}
static bool valid_config(const Config *c) {
    if (c->version != 2 || c->check != checksum(c) || c->lang > 1 || c->choice > 4 || c->size > 3 ||
        c->alert > 4 || c->interval > 3 || c->valid > 15)
        return false;
    for (int i = 0; i < 4; i++)
        if (abs(c->slots[i].a) > 1020 || abs(c->slots[i].p) > 1020)
            return false;
    return true;
}
static void settings(Model *m, bool write) {
    const char *paths[] = {EXT_PATH("apps_data/xray2/a.bin"), EXT_PATH("apps_data/xray2/b.bin")};
    Storage *st = furi_record_open(RECORD_STORAGE);
    File *f = storage_file_alloc(st);
    if (write) {
        storage_common_mkdir(st, EXT_PATH("apps_data/xray2"));
        Config c = m->cfg;
        c.version = 2;
        c.lang = m->lang;
        c.interval = m->interval;
        c.choice = m->choice;
        c.alert = m->alert;
        c.size = m->size;
        c.generation++;
        c.check = checksum(&c);
        bool ok = storage_file_open(f, paths[c.generation & 1], FSAM_WRITE, FSOM_CREATE_ALWAYS);
        if (ok)
            ok = storage_file_write(f, &c, sizeof c) == sizeof c && storage_file_sync(f);
        ok = storage_file_close(f) && ok;
        if (ok)
            m->cfg = c;
        m->dirty = m->sdError = !ok;
    } else {
        for (int i = 0; i < 2; i++) {
            Config c = {0};
            if (storage_file_open(f, paths[i], FSAM_READ, FSOM_OPEN_EXISTING) &&
                storage_file_read(f, &c, sizeof c) == sizeof c && valid_config(&c) &&
                c.generation > m->cfg.generation)
                m->cfg = c;
            storage_file_close(f);
        }
        if (m->cfg.generation) {
            m->choice = m->cfg.choice;
            m->alert = m->cfg.alert;
            m->size = m->cfg.size;
            m->interval = m->cfg.interval;
            m->lang = m->cfg.lang;
        }
    }
    storage_file_free(f);
    furi_record_close(RECORD_STORAGE);
}

// LED and acoustic feedback use the system notification service and respect silent mode.
static void emit_signal(App *a, int mode, int band, bool edge) {
    if (!mode)
        return;
    NotificationSequence q = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
    int n = 0;
    if (band != 2)
        q[n++] = &message_green_255;
    if (band != 0)
        q[n++] = &message_red_255;
    if (mode == 2 || mode == 4)
        q[n++] = band == 0 ? &message_note_c5 : band == 1 ? &message_note_g5 : &message_note_c6;
    if (edge && (mode == 3 || mode == 4))
        q[n++] = &message_vibro_on;
    q[n++] = &message_delay_50;
    // Wait until notification service has consumed this stack-local sequence.
    notification_message_block(a->notify, &q);
}

static void feedback(App *a, Model *m, int value) {
    if (!m->alert)
        return;
    if (value < 4) {
        m->alerted = false;
        return;
    }
    if (!m->alerted && value < 8)
        return;
    uint32_t now = furi_get_tick();
    int band = value < 28 ? 0 : value < 64 ? 1 : 2;
    if (!m->alerted || band != m->last_band ||
        now - m->pulse >= furi_ms_to_ticks(730 - 5 * value)) {
        emit_signal(a, m->alert, band, !m->alerted);
        m->pulse = now;
        m->last_band = band;
        m->alerted = true;
    }
}

// Median rejects single sample spikes; no baseline tracking across a target.
static uint16_t median(uint16_t *a, int n) {
    for (int i = 1; i < n; i++) {
        int j = i;
        uint16_t x = a[i];
        while (j && a[j - 1] > x) {
            a[j] = a[j - 1];
            j--;
        }
        a[j] = x;
    }
    return a[n / 2];
}
static Pair filtered(const Pair *p, int n) {
    uint16_t a[5], b[5];
    for (int i = 0; i < n; i++) {
        a[i] = p[i].a;
        b[i] = p[i].p;
    }
    return (Pair){median(a, n), median(b, n)};
}
static Pair point_sample(void) {
    Pair burst[5];
    for (int i = 0; i < 5; i++) {
        furi_delay_ms(22);
        burst[i] = sample();
    }
    return filtered(burst, 5);
}
static void select_gain(Model *m) {
    m->gain = m->choice ? m->choice - 1
                        : (m->noise <= 8    ? 3
                           : m->noise <= 16 ? 2
                           : m->noise <= 24 ? 1
                                            : 0);
    memset(m->trace, 0, sizeof m->trace);
    m->peak = m->hits = m->confirmed = m->count = m->cursor = 0;
    m->alerted = false;
}
static const char *const sizes[] = {"4x3", "6x4", "8x5", "10x6"};
static const int widths[] = {4, 6, 8, 10};
static const int heights[] = {3, 4, 5, 6};

static void stop(Model *m) {
    if (!m->active)
        return;
    furi_hal_nfc_reset_mode();
    furi_hal_nfc_low_power_mode_start();
    furi_hal_nfc_release();
    m->active = false;
}
static bool start(Model *m) {
    if (furi_hal_nfc_acquire() != FuriHalNfcErrorNone)
        return false;
    if (furi_hal_nfc_low_power_mode_stop() != FuriHalNfcErrorNone) {
        furi_hal_nfc_low_power_mode_start();
        furi_hal_nfc_release();
        return false;
    }
    m->active = true;
    if (furi_hal_nfc_set_mode(FuriHalNfcModePoller, FuriHalNfcTechIso14443a) !=
        FuriHalNfcErrorNone) {
        stop(m);
        return false;
    }
    furi_delay_ms(20);
    return true;
}
static int difference(Pair a, Pair b) { return abs((int)a.a - b.a) + abs((int)a.p - b.p); }
// Dimensionless contrast relative to the reference, not a detection probability.
static uint8_t score(Model *m, Pair v) {
    int s = (difference(m->base, v) - m->noise) * (2 << m->gain);
    return s <= 0 ? 0 : s >= 400 ? 100 : (s + 2) / 4;
}
// Peak must be supported by at least 4 of 5 independent pulses.
// Use the second smallest score and cap it at the filtered value.
static uint8_t supported(Model *m) {
    m->hits = 0;
    int first = 101, second = 101;
    for (int i = 0; i < m->count; i++) {
        int v = score(m, m->window[i]);
        if (v > 0)
            m->hits++;
        if (v < first) {
            second = first;
            first = v;
        } else if (v < second)
            second = v;
    }
    int now = score(m, m->raw);
    if (m->count != 5 || m->hits < 4)
        return 0;
    return now < second ? now : second;
}
// Store in physical row order even though acquisition snakes across each row.
static int index_at(Model *m, int step) {
    int y = step / m->w, x = step % m->w;
    return y * m->w + ((y & 1) ? m->w - 1 - x : x);
}
// Deep scan: five independent block medians, then mean and maximum residual.
static void deep_update(Model *m, Pair p) {
    m->deepSet[m->deepPos] = p;
    m->deepPos = (m->deepPos + 1) % 25;
    if (m->deepCount < 25)
        m->deepCount++;
    if (m->deepCount != 25 || m->deepPos % 5)
        return;
    Pair blocks[5];
    unsigned x = 0, y = 0;
    for (int i = 0; i < 5; i++) {
        blocks[i] = filtered(&m->deepSet[5 * i], 5);
        x += blocks[i].a;
        y += blocks[i].p;
    }
    Pair mean = {(x + 2) / 5, (y + 2) / 5};
    int spread = 0;
    for (int i = 0; i < 5; i++) {
        int d = difference(blocks[i], mean);
        if (d > spread)
            spread = d;
    }
    m->scatter = spread;
    int net = abs((int)x - 5 * m->base.a) + abs((int)y - 5 * m->base.p) - 5 * m->noise;
    int val = net <= 0 ? 0 : (net * (2 << m->gain) + 10) / 20;
    m->deepScore = val > 100 ? 100 : val;
    if (spread <= m->noise && m->deepScore > m->peak)
        m->peak = m->deepScore;
}
static Vector delta(Pair now, Pair ref) { return (Vector){(int)now.a - ref.a, (int)now.p - ref.p}; }
static int distance(Vector x, Vector y) { return abs(x.a - y.a) + abs(x.p - y.p); }
static uint8_t nearest(const Model *m, Vector v) {
    int first = 9999, second = 9999, id = 0;
    for (int i = 0; i < 4; i++)
        if (m->cfg.valid & (1 << i)) {
            int d = distance(m->cfg.slots[i], v);
            if (d < first) {
                second = first;
                first = d;
                id = i + 1;
            } else if (d < second)
                second = d;
        }
    int magnitude = abs(v.a) + abs(v.p);
    int tolerance = 4 + magnitude / 8;
    if (magnitude <= m->noise || first > tolerance || second - first <= 3)
        return 0;
    return id;
}
static int average3(int x) { return (x + (x < 0 ? -1 : 1)) / 3; }
static bool train_add(Model *m, Vector v) {
    if (abs(v.a) + abs(v.p) <= m->noise) {
        m->notice = 1;
        return false;
    }
    if (m->training && distance(m->train[0], v) > 4 + (abs(v.a) + abs(v.p)) / 8) {
        m->training = 0;
        m->notice = 2;
        return false;
    }
    m->train[m->training++] = v;
    m->notice = 0;
    if (m->training != 3)
        return false;
    int x = 0, y = 0;
    for (int i = 0; i < 3; i++) {
        x += m->train[i].a;
        y += m->train[i].p;
    }
    m->cfg.slots[m->slot] = (Vector){average3(x), average3(y)};
    m->cfg.valid |= 1 << m->slot;
    m->training = 0;
    m->notice = 3;
    return true;
}
// LF shares a pin with NFC IRQ. Run only with NFC stopped and released.
typedef struct {
    volatile uint32_t width[20];
    volatile uint8_t count;
} Capture;
static void edge(bool high, uint32_t duration, void *ctx) {
    Capture *c = ctx;
    if (high && c->count < 20) {
        c->width[c->count] = duration;
        c->count++;
    }
}
static uint16_t lf_burst(void) {
    Capture c = {0};
    furi_hal_rfid_tim_read_start(125000, 0.5f);
    furi_delay_ms(6);
    furi_hal_rfid_tim_read_capture_start(edge, &c);
    furi_delay_ms(2);
    for (int i = 0; i < 12; i++) {
        furi_hal_rfid_tim_read_pause();
        furi_delay_us(1280);
        furi_hal_rfid_tim_read_continue();
        furi_delay_us(2400);
    }
    furi_hal_rfid_tim_read_capture_stop();
    furi_hal_rfid_tim_read_stop();
    furi_hal_rfid_pins_reset();
    uint16_t values[20];
    int n = 0;
    for (int i = 1; i + 1 < c.count; i++) {
        uint32_t w = c.width[i];
        if (w >= 2000 && w <= 3200)
            values[n++] = w;
    }
    if (n < 8)
        return 0;
    int v = median(values, n);
    if (values[n - 2] - values[1] > 100)
        return 0;
    return v;
}
static void lf_reference(Model *m) {
    uint16_t values[7];
    int n = 0;
    for (int i = 0; i < 7; i++) {
        uint16_t v = lf_burst();
        if (v)
            values[n++] = v;
    }
    m->lfRef = n >= 5 ? median(values, n) : 0;
    m->lfNow = 0;
    m->lfNoise = 0;
    if (m->lfRef) {
        m->lfNoise = values[n - 1] - values[0];
        if (m->lfNoise > 80)
            m->lfRef = 0;
    }
    m->nextLf = 0;
}
// Never overwrite a previous scan, including after a restart.
static int save_map(Model *m) {
    Storage *s = furi_record_open(RECORD_STORAGE);
    File *f = storage_file_alloc(s);
    storage_common_mkdir(s, EXT_PATH("apps_data/xray2"));
    char path[64], line[112];
    int id = 0;
    for (int i = 1; i <= 999; i++) {
        snprintf(path, sizeof(path), EXT_PATH("apps_data/xray2/map%03d.csv"), i);
        if (storage_file_open(f, path, FSAM_WRITE, FSOM_CREATE_NEW)) {
            id = i;
            break;
        }
        FS_Error err = storage_file_get_error(f);
        storage_file_close(f);
        if (err != FSE_EXIST)
            break;
    }
    if (id) {
        const char *header = "col,row,score,amplitude,phase,ref_amplitude,ref_phase,noise,gain\n";
        bool ok = storage_file_write(f, header, strlen(header)) == strlen(header);
        for (int i = 0; ok && i < m->done; i++) {
            int j = index_at(m, i);
            const Pair c = m->cells[j], r = m->base;
            int n =
                snprintf(line, sizeof line, "%d,%d,%d,%u.%02u,%u.%02u,%u.%02u,%u.%02u,%u.%02u,%d\n",
                         j % m->w + 1, j / m->w + 1, m->scores[j], c.a / 4u, c.a % 4u * 25u,
                         c.p / 4u, c.p % 4u * 25u, r.a / 4u, r.a % 4u * 25u, r.p / 4u,
                         r.p % 4u * 25u, m->noise / 4u, m->noise % 4u * 25u, 2 << m->gain);
            if (n < 0 || (size_t)n >= sizeof line) {
                ok = false;
                break;
            }
            ok = storage_file_write(f, line, n) == (size_t)n;
        }
        ok = storage_file_sync(f) && ok;
        ok = storage_file_close(f) && ok;
        if (!ok) {
            storage_common_remove(s, path);
            id = 0;
        }
    }
    storage_file_free(f);
    furi_record_close(RECORD_STORAGE);
    return id ? id : -1;
}

static void label(Canvas *c, int x, int y, const char *t) { canvas_draw_str(c, x, y, t); }
static void mid(Canvas *c, int x, int y, const char *t) {
    canvas_draw_str_aligned(c, x, y, AlignCenter, AlignBottom, t);
}
static void badge(Canvas *c, int x, int y, int w, const char *t) {
    canvas_draw_rbox(c, x, y, w, 11, 3);
    canvas_set_color(c, ColorWhite);
    mid(c, x + w / 2, y + 9, t);
    canvas_set_color(c, ColorBlack);
}
static void title(Canvas *c, const char *name, const char *state) {
    canvas_set_font(c, FontPrimary);
    label(c, 1, 10, name);
    canvas_set_font(c, FontSecondary);
    int w = canvas_string_width(c, state) + 10;
    badge(c, 128 - w, 0, w, state);
    canvas_draw_line(c, 0, 13, 127, 13);
}
static void foot(Canvas *c, const char *a, const char *b) {
    canvas_draw_line(c, 0, 52, 127, 52);
    canvas_set_font(c, FontSecondary);
    label(c, 1, 62, a);
    canvas_draw_str_aligned(c, 127, 62, AlignRight, AlignBottom, b);
}
static void icon(Canvas *c, int n, int x, int y) {
    if (!n) {
        for (int i = 0; i < 5; i++) {
            int h = 1 + ((i * 3) % 5);
            canvas_draw_line(c, x + i * 2, y + 4 - h / 2, x + i * 2, y + 4 + h / 2);
        }
    } else if (n == 1) {
        for (int i = 0; i < 4; i++)
            canvas_draw_box(c, x + (i % 2) * 5, y + (i / 2) * 5, 4, 4);
    } else {
        canvas_draw_circle(c, x + 4, y + 4, 4);
        canvas_draw_dot(c, x + 4, y + 2);
        canvas_draw_line(c, x + 4, y + 4, x + 4, y + 6);
    }
}
static void home(Canvas *c, Model *m) {
    char buf[22];
    snprintf(buf, sizeof buf, "2.0  /  %02d", m->menu + 1);
    title(c, "X-RAY", m->sdError ? "SD !" : buf);
    int first = m->menu ? m->menu - 1 : 0;
    if (first > NumModes - 3)
        first = NumModes - 3;
    for (int i = first; i < first + 3; i++) {
        int y = 15 + 12 * (i - first);
        if (i == m->menu) {
            canvas_draw_rbox(c, 0, y, 122, 12, 3);
            canvas_set_color(c, ColorWhite);
        }
        if (i == Meter || i == Manual || i == Guide)
            icon(c, i == Meter ? 0 : i == Manual ? 1 : 2, 4, y + 1);
        if (i == Peak || i == Timed) {
            canvas_draw_circle(c, 8, y + 5, 4);
            if (i == Peak)
                canvas_draw_disc(c, 8, y + 5, 1);
            else {
                canvas_draw_line(c, 8, y + 2, 8, y + 5);
                canvas_draw_line(c, 8, y + 5, 10, y + 6);
            }
        }
        if (i == Deep)
            for (int j = 0; j < 3; j++) {
                canvas_draw_line(c, 4, y + 1 + j * 3, 8, y + 3 + j * 3);
                canvas_draw_line(c, 8, y + 3 + j * 3, 12, y + 1 + j * 3);
            }
        if (i == Dual) {
            canvas_draw_circle(c, 6, y + 5, 3);
            canvas_draw_circle(c, 10, y + 5, 3);
        }
        if (i == Finger) {
            canvas_draw_rframe(c, 3, y + 1, 11, 9, 2);
            canvas_draw_box(c, 5, y + 3, 3, 5);
            canvas_draw_line(c, 9, y + 4, 12, y + 4);
            canvas_draw_line(c, 9, y + 6, 11, y + 6);
        }
        if (i == Alert) {
            canvas_draw_box(c, 4, y + 4, 3, 4);
            for (int j = 0; j < 3; j++)
                canvas_draw_line(c, 7 + j, y + 4 - j, 7 + j, y + 7 + j);
            canvas_draw_line(c, 12, y + 4, 12, y + 7);
        }
        if (i == Language) {
            canvas_draw_circle(c, 8, y + 5, 4);
            canvas_draw_line(c, 4, y + 5, 12, y + 5);
            canvas_draw_line(c, 8, y + 1, 8, y + 9);
        }
        label(c, 18, y + 9, names[m->lang][i]);
        const char *value = NULL;
        if (i == Finger) {
            snprintf(buf, sizeof buf, "P%d %c", m->slot + 1,
                     (m->cfg.valid & (1 << m->slot)) ? '*' : '-');
            value = buf;
        }
        if (i == Manual || i == Timed)
            value = sizes[m->size];
        if (i == Language)
            value = T("TR", "EN");
        if (i == Alert)
            value = alerts[m->lang][m->alert];
        if (value) {
            label(c, 68, y + 9, "<");
            mid(c, 93, y + 9, value);
        }
        label(c, 114, y + 9, ">");
        canvas_set_color(c, ColorBlack);
    }
    canvas_draw_line(c, 125, 15, 125, 49);
    canvas_draw_box(c, 124, 15 + m->menu * 30 / (NumModes - 1), 3, 5);
    const char *hint = m->menu == Finger                       ? T("< > Yuva", "< > Slot")
                       : m->menu == Manual || m->menu == Timed ? T("< > Boyut", "< > Size")
                       : m->menu == Language                   ? "< > TR / EN"
                       : m->menu == Alert                      ? T("< > Uyari", "< > Mode")
                                                               : T("Geri Cikis", "Back Exit");
    foot(c,
         m->menu == Alert      ? T("OK Dene", "OK Test")
         : m->menu == Language ? "OK TR/EN"
                               : T("OK Sec", "OK Open"),
         hint);
}
static void extra_live(Canvas *c, Model *m) {
    char t[48];
    if (m->menu == Dual) {
        title(c, T("CIFT", "DUAL"), "NFC + LF");
        snprintf(t, sizeof t, "13.56 MHz    %d / 100", score(m, m->raw));
        label(c, 2, 25, t);
        if (m->lfNow && m->lfRef)
            snprintf(t, sizeof t, "125 kHz      %+d us", (int)m->lfNow - m->lfRef);
        else
            snprintf(t, sizeof t, "125 kHz      --");
        label(c, 2, 37, t);
        snprintf(t, sizeof t, "REF %u us   %s %u", m->lfRef, T("Fark", "Span"), m->lfNoise);
        label(c, 2, 48, m->lfRef ? t : T("LF kararsiz", "LF unstable"));
        foot(c, T("OK Sifirla", "OK Recal"), T("< > Kazanc", "< > Gain"));
    } else if (m->menu == Deep) {
        snprintf(t, sizeof t, "x%d / MAX %d", 2 << m->gain, m->peak);
        title(c, T("DERIN", "DEEP"), t);
        canvas_set_font(c, FontBigNumbers);
        snprintf(t, sizeof t, "%d", m->deepScore);
        if (m->deepCount == 25)
            mid(c, 25, 37, t);
        else
            canvas_draw_line(c, 17, 31, 32, 31);
        canvas_set_font(c, FontSecondary);
        snprintf(t, sizeof t, "%d / 25", m->deepCount);
        label(c, 55, 25, t);
        label(c, 55, 37,
              m->paused               ? T("Donduruldu", "Held")
              : m->deepCount < 25     ? T("Sabit tut", "Hold still")
              : m->scatter > m->noise ? T("Degisken", "Unstable")
                                      : T("Kararli", "Stable"));
        canvas_draw_frame(c, 3, 43, 122, 6);
        if (m->deepCount)
            canvas_draw_box(c, 4, 44, m->deepCount * 120 / 25, 4);
        foot(c, m->paused ? T("OK Devam", "OK Resume") : T("OK Tut", "OK Hold"),
             T("Alt Sifirla", "Down Recal"));
    } else {
        snprintf(t, sizeof t, "P%d  %d/3", m->slot + 1, m->training);
        title(c, T("PROFIL", "PROFILE"), t);
        snprintf(t, sizeof t, "A %+d    P %+d    /4", (int)m->raw.a - m->base.a,
                 (int)m->raw.p - m->base.p);
        mid(c, 64, 25, t);
        if (m->match)
            snprintf(t, sizeof t, T("En yakin P%d", "Closest P%d"), m->match);
        else
            snprintf(t, sizeof t, "%s",
                     m->confirmed ? T("Eslesme yok", "No match") : T("Nesneyi tut", "Hold object"));
        mid(c, 64, 37, t);
        const char *msg = m->sdError                        ? "SD !"
                          : m->notice == 1 && !m->confirmed ? T("Sinyal yetersiz", "Signal too low")
                          : m->notice == 2 ? T("Degisti, tekrar dene", "Changed, retry")
                          : m->notice == 3 ? T("Kaydedildi", "Saved")
                          : m->notice == 4 ? T("OK ile basla", "OK to train")
                          : m->training    ? T("Tekrar yerlestir", "Place again")
                                           : T("Ayni mesafede tut", "Keep same gap");
        mid(c, 64, 48, msg);
        foot(c, T("OK Ogren", "OK Train"), T("< > Yuva", "< > Slot"));
    }
}
static void pinpoint(Canvas *c, Model *m) {
    char t[32];
    int v = score(m, m->raw);
    snprintf(t, sizeof t, "%s%d  /  MAX %d", m->choice ? "x" : "A", 2 << m->gain, m->peak);
    title(c, T("TEPE", "PEAK"), t);
    canvas_set_font(c, FontBigNumbers);
    snprintf(t, sizeof t, "%d", v);
    mid(c, 24, 36, t);
    canvas_set_font(c, FontSecondary);
    snprintf(t, sizeof t, "%d / 5", m->hits);
    mid(c, 24, 48, t);
    // A fixed scale keeps a 16-point response visually distinct from 96.
    for (int i = 0; i < 15; i++) {
        int h = 4 + i;
        if (i * 100 < 15 * v)
            canvas_draw_box(c, 52 + i * 5, 37 - h, 4, h);
        else
            canvas_draw_line(c, 52 + i * 5, 36, 55 + i * 5, 36);
    }
    if (m->peak)
        canvas_draw_box(c, 52 + 70 * m->peak / 100, 15, 4, 3);
    const char *status = m->count < 5    ? T("Bekle", "Wait")
                         : !v            ? T("Yavas tara", "Sweep")
                         : !m->confirmed ? T("Tekrar bak", "Recheck")
                         : m->confirmed < m->peak && m->confirmed * 10 < m->peak * 8
                             ? T("Tepe alti", "Below peak")
                         : m->confirmed < 28 ? T("Zayif tepe", "Weak peak")
                         : m->confirmed < 64 ? T("Orta tepe", "Mid peak")
                                             : T("Guclu tepe", "Strong peak");
    mid(c, 89, 48, status);
    foot(c, T("OK Tepe sil", "OK Reset"), T("< > Kazanc", "< > Gain"));
}
static void live(Canvas *c, Model *m) {
    char t[36];
    if (m->menu == Dual || m->menu == Finger || m->menu == Deep) {
        extra_live(c, m);
        return;
    }
    if (m->pinpoint) {
        pinpoint(c, m);
        return;
    }
    snprintf(t, sizeof t, "%s%d  /  MAX %d", m->choice ? "x" : "A", 2 << m->gain, m->peak);
    title(c, T("CANLI", "LIVE"), t);
    canvas_set_font(c, FontBigNumbers);

    snprintf(t, sizeof t, "%d", score(m, m->raw));
    mid(c, 25, 36, t);
    canvas_set_font(c, FontSecondary);
    snprintf(t, sizeof t, "A%d P%d", (m->raw.a + 2) / 4, (m->raw.p + 2) / 4);
    label(c, 1, 48, t);
    canvas_draw_rframe(c, 57, 17, 71, 32, 3);
    for (int i = 0; i < 60; i++) {
        int y = 45 - (m->trace[i] * 25 / 100);
        canvas_draw_line(c, 63 + i, 45, 63 + i, y);
    }
    foot(c, T("OK Sifirla", "OK Recal"), T("^ Tepe  < > x", "^ Peak   < > x"));
}
static void grid(Canvas *c, Model *m) {
    char t[32];
    bool end = m->page == Result;
    int j = index_at(m, m->pos);
    snprintf(t, sizeof t, "%d / %d", m->done, m->w * m->h);
    title(c,
          end                ? T("SONUC", "RESULT")
          : m->menu == Timed ? T("OTO", "AUTO")
                             : T("HARITA", "MAP"),
          t);
    int d = 36 / m->h, pitch = 80 / m->w;
    for (int k = 0; k < m->w * m->h; k++) {
        int i = index_at(m, k);
        int x = 1 + (i % m->w) * pitch, y = 15 + (i / m->w) * d;
        if (k >= m->done)
            canvas_draw_dot(c, x + (pitch - 1) / 2, y + d / 2);
        else {
            int value = m->scores[i];
            if (!value)
                canvas_draw_line(c, x + 2, y + d - 2, x + pitch - 4, y + d - 2);
            else {
                // Ordered 4x4 dithering keeps the grayscale stable across cell sizes.
                static const uint8_t bayer[] = {0, 8,  2, 10, 12, 4, 14, 6,
                                                3, 11, 1, 9,  15, 7, 13, 5};
                int level = 2 + value * 14 / 100;
                for (int r = 1; r < d - 1; r++)
                    for (int u = 1; u < pitch - 2; u++)
                        if (bayer[(r % 4) * 4 + u % 4] < level)
                            canvas_draw_dot(c, x + u, y + r);
            }
        }
        if (k == m->pos)
            canvas_draw_frame(c, x, y, pitch - 1, d);
    }
    snprintf(t, sizeof t, "%c%d  %s", 'A' + j / m->w, j % m->w + 1,
             end              ? ""
             : (j / m->w) % 2 ? "<--"
                              : "-->");
    label(c, 85, 23, t);
    snprintf(t, sizeof t, "%d", end ? m->scores[j] : score(m, m->raw));
    canvas_set_font(c, FontPrimary);
    label(c, 85, 36, t);
    canvas_set_font(c, FontSecondary);
    if (m->saved > 0)
        snprintf(t, sizeof t, "#%03d", m->saved);
    else if (!end && m->menu == Timed) {
        int32_t rem = (int32_t)(m->deadline - furi_get_tick());
        if (m->paused)
            snprintf(t, sizeof t, "%s", T("Durdu", "Pause"));
        else
            snprintf(t, sizeof t, "%ld.%lds", (long)(rem > 0 ? rem / 1000 : 0),
                     (long)(rem > 0 ? rem / 100 % 10 : 0));
    } else if (m->saved < 0)
        snprintf(t, sizeof t, T("SD hata", "SD error"));
    else
        snprintf(t, sizeof t, "Max %d", m->peak);
    label(c, 85, 48, t);
    if (end)
        foot(c, m->saved > 0 ? T("OK Menu", "OK Menu") : T("OK Kaydet", "OK Save"),
             T("< > Incele", "< > Review"));
    else
        foot(c,
             m->menu == Timed ? (m->paused ? T("OK Devam", "OK Resume") : T("OK Dur", "OK Pause"))
                              : T("OK Olc", "OK Add"),
             m->done ? T("Sol Geri al", "Left Undo") : T("A1 Basla", "A1 Start"));
}
static void draw(Canvas *c, void *ctx) {
    App *a = ctx;
    furi_mutex_acquire(a->lock, FuriWaitForever);
    Model copy = a->display;
    furi_mutex_release(a->lock);
    Model *m = &copy;
    canvas_clear(c);
    switch (m->page) {
    case Home:
        home(c, m);
        break;
    case Live:
        live(c, m);
        break;
    case Result:
    case Grid:
        grid(c, m);
        break;
    case Zero: {
        char ref[26];
        snprintf(ref, sizeof ref, "%s %s",
                 m->map              ? sizes[m->size]
                 : m->menu == Dual   ? "HF/LF"
                 : m->menu == Finger ? "P"
                 : m->menu == Deep   ? T("Derin", "Deep")
                 : m->pinpoint       ? T("Tepe", "Peak")
                                     : T("Canli", "Live"),
                 gain_name(m));
        title(c, T("REFERANS", "BASELINE"), ref);
        mid(c, 64, 25, T("Metalsiz noktada tut.", "Hold over a clear spot."));
        if (m->menu == Timed) {
            snprintf(ref, sizeof ref, T("^ v Sure  %d sn", "^ v Timer  %d s"),
                     seconds[m->interval]);
            mid(c, 64, 36, ref);
        } else
            mid(c, 64, 36, T("Arka yuz asagi baksin.", "Keep the back down."));
        if (m->progress)
            canvas_draw_box(c, 4, 43, m->progress * 6, 4);
        else
            mid(c, 64, 48, T("< > Hassasiyet", "< > Gain"));
        foot(c, m->progress ? T("Olculuyor", "Reading") : T("OK Baslat", "OK Start"),
             m->progress ? T("Sabit tut", "Hold still") : T("Geri Iptal", "Back Cancel"));
        break;
    }
    case Replace:
    case Leave:
        title(c, T("ONAY", "CONFIRM"),
              m->page == Leave ? T("Harita", "Map") : T("Profil", "Profile"));
        mid(c, 64, 28,
            m->page == Leave ? T("Kayit yapilmadi.", "Unsaved map.")
                             : T("Bu yuva dolu.", "Occupied slot."));
        mid(c, 64, 43,
            m->page == Leave ? T("Haritadan cikilsin mi?", "Discard and exit?")
                             : T("Yeniden ogrenilsin mi?", "Replace after training?"));
        foot(c, T("OK Evet", "OK Yes"), T("Geri Iptal", "Back Cancel"));
        break;
    case Error:
        title(c, T("OLCUM", "SCAN"), T("HATA", "ERROR"));
        mid(c, 64, 28, T("NFC veya referans hatasi", "NFC or reference error"));
        mid(c, 64, 43, T("Metalsiz yerde dene.", "Retry on a clear spot."));
        foot(c, T("OK Tekrar", "OK Retry"), T("Geri Menu", "Back Menu"));
        break;
    case Help: {
        static const char *const pages[][2][3] = {
            {{"Bos yerde OK ile basla.", "Mesafeyi sabit tut.", "Yavas tara."},
             {"OK on a clear surface.", "Keep the gap fixed.", "Move slowly."}},
            {{"Yukari grafik / tepe.", "Asagi yeni referans.", "OK tepeyi temizler."},
             {"Up graph / peak.", "Down recalibrates.", "OK clears peak."}},
            {{"4/5 ile tepe onayi.", "Puan alan farkidir.", "Derinlik gostermez."},
             {"4/5 confirms a peak.", "Score is field change.", "No depth estimate."}},
            {{"Derin olcum 25 okuma.", "Sabit tut. OK dondurur.", "Degiskense tekrar et."},
             {"Deep uses 25 samples.", "Hold still. OK freezes.", "Retry if unstable."}},
            {{"Cift frekans sirali.", "LF sure farki, us.", "Puana dahil degil."},
             {"Sequential dual band.", "LF pulse change in us.", "Separate from score."}},
            {{"Profil icin yuva sec.", "Ayni hedefe 3 kez OK.", "* dolu profil demek."},
             {"Select profile slot.", "OK 3 times on object.", "* means saved."}},
            {{"Eslesme deneysel.", "Ayni araligi koru.", "Metal turu belirlemez."},
             {"Matching is a trial.", "Keep the same gap.", "No alloy ID."}},
            {{"Harita A1'den baslar.", "Saga, sonra sola git.", "Sol son adimi siler."},
             {"Start at A1. Go right,", "then left next row.", "Left undoes one."}},
            {{"Oto tarama: ^ v sure.", "Her surede bir adim.", "OK duraklat / devam."},
             {"Auto: ^ v set interval.", "Move one cell per tick.", "OK pauses / resumes."}},
            {{"Uyari: sol / sag sec.", "OK ile dene.", "Dil: OK TR / EN."},
             {"Alerts: left / right.", "OK previews.", "Language: OK TR / EN."}},
            {{"Harita SD'ye kaydolur.", "apps_data/xray2", "map001.csv ..."},
             {"Maps saved to SD.", "apps_data/xray2", "map001.csv ..."}}};
        char t[16];
        snprintf(t, sizeof t, "%u / 11", m->help + 1);
        title(c, T("KILAVUZ", "GUIDE"), t);
        for (int i = 0; i < 3; i++)
            mid(c, 64, 25 + 11 * i, pages[m->help][m->lang][i]);
        foot(c, T("< > Sayfa", "< > Page"), T("Geri Menu", "Back Menu"));
        break;
    }
    }
}
static void input(InputEvent *e, void *ctx) {
    App *a = ctx;
    if (e->type == InputTypeShort)
        furi_message_queue_put(a->q, &e->key, 0);
}
static void show(App *a, ViewPort *v, Model *m) {
    furi_mutex_acquire(a->lock, FuriWaitForever);
    a->display = *m;
    furi_mutex_release(a->lock);
    view_port_update(v);
}
static bool calibrate(App *a, ViewPort *v, Model *m) {
    if (m->menu == Dual) {
        m->progress = 1;
        show(a, v, m);
        lf_reference(m);
        m->progress = 0;
    }
    if (!start(m))
        return false;
    Pair samples[20];
    unsigned x = 0, y = 0;
    for (int i = 0; i < 20; i++) {
        samples[i] = sample();
        x += samples[i].a;
        y += samples[i].p;
        m->progress = i + 1;
        if (i % 3 == 0)
            show(a, v, m);
        furi_delay_ms(78);
    }
    m->progress = 0;
    m->base = (Pair){(x + 10) / 20, (y + 10) / 20};
    m->noise = 8; // ADC dead band for small fluctuations
    for (int i = 0; i < 20; i++) {
        int d = difference(m->base, samples[i]);
        if (d > 48 || !x || !y || x == 20400 || y == 20400)
            return false;
        if (d > m->noise)
            m->noise = d;
    }
    m->done = m->pos = m->saved = 0;
    m->cursor = m->count = 0;
    select_gain(m);
    memset(m->trace, 0, sizeof m->trace);
    m->w = widths[m->size];
    m->h = heights[m->size];
    m->scatter = 0;
    m->paused = false;
    m->notice = m->training = m->match = m->deepPos = m->deepCount = m->deepScore = 0;
    m->deadline = furi_get_tick() + furi_ms_to_ticks(seconds[m->interval] * 1000);
    m->page = m->map ? Grid : Live;
    return true;
}
static void new_peak(Model *m) {
    m->peak = 0;
    for (int i = 0; i < m->done; i++) {
        int n = index_at(m, i);
        if (m->scores[n] > m->peak) {
            m->peak = m->scores[n];
            m->pos = i;
        }
    }
}
static void restart_clock(Model *m) {
    m->deadline = furi_get_tick() + furi_ms_to_ticks(seconds[m->interval] * 1000);
}
static void commit_cell(Model *m) {
    int j = index_at(m, m->done);
    m->cells[j] = point_sample();
    m->scores[j] = score(m, m->cells[j]);
    if (m->scores[j] > m->peak)
        m->peak = m->scores[j];
    m->pos = ++m->done;
    if (m->done == m->w * m->h) {
        stop(m);
        m->page = Result;
        m->pos = 0;
        new_peak(m);
        m->saved = save_map(m);
    } else if (m->menu == Timed) {
        // Keep a fixed start-to-start period. Never catch up by taking two cells at once.
        uint32_t period = furi_ms_to_ticks(seconds[m->interval] * 1000);
        m->deadline += period;
        if ((int32_t)(m->deadline - furi_get_tick()) < (int32_t)(period / 2))
            restart_clock(m);
    }
}
static void profile_action(Model *m) {
    if (!m->confirmed || m->count < 5) {
        m->notice = 1;
        return;
    }
    if (train_add(m, delta(m->raw, m->base))) {
        // SD and NFC must never contend during a profile write.
        stop(m);
        settings(m, true);
        if (!start(m)) {
            m->page = Error;
            return;
        }
    }
    m->cursor = m->count = m->hits = m->confirmed = m->match = 0;
}
static void read_step(App *a, Model *m) {
    if (m->menu == Dual && (!m->nextLf || (int32_t)(furi_get_tick() - m->nextLf) >= 0)) {
        stop(m);
        m->lfNow = lf_burst();
        if (!start(m)) {
            m->page = Error;
            return;
        }
        m->nextLf = furi_get_tick() + furi_ms_to_ticks(350);
    }
    Pair fresh = sample();
    m->window[m->cursor] = fresh;
    m->cursor = (m->cursor + 1) % 5;
    if (m->count < 5)
        m->count++;
    m->raw = filtered(m->window, m->count);
    m->confirmed = supported(m);
    if (m->menu == Deep) {
        deep_update(m, fresh);
        feedback(a, m, m->deepCount == 25 && m->scatter <= m->noise ? m->deepScore : 0);
        return;
    }
    if (m->menu == Finger)
        m->match = m->confirmed ? nearest(m, delta(m->raw, m->base)) : 0;
    if (m->menu != Timed)
        feedback(a, m, m->confirmed);
    if (m->page == Live) {
        memmove(m->trace, m->trace + 1, 59);
        m->trace[59] = score(m, m->raw);
        if (m->confirmed > m->peak)
            m->peak = m->confirmed;
    }
}
int32_t xray2_main(void *ctx) {
    UNUSED(ctx);
    App *a = calloc(1, sizeof(App));
    a->q = furi_message_queue_alloc(8, sizeof(InputKey));
    a->lock = furi_mutex_alloc(FuriMutexTypeNormal);
    Model m = {.size = 1, .interval = 1, .alert = 4, .choice = 4};
    settings(&m, false);
    a->notify = furi_record_open(RECORD_NOTIFICATION);
    ViewPort *v = view_port_alloc();
    view_port_draw_callback_set(v, draw, a);
    view_port_input_callback_set(v, input, a);
    Gui *g = furi_record_open(RECORD_GUI);
    gui_add_view_port(g, v, GuiLayerFullscreen);
    bool running = true;
    uint32_t last = furi_get_tick();
    while (running) {
        if ((m.page == Grid || m.page == Live) && !m.paused)
            read_step(a, &m);
        if (m.page == Grid && m.menu == Timed && !m.paused &&
            (int32_t)(furi_get_tick() - m.deadline) >= 0) {
            commit_cell(&m);
            last = furi_get_tick();
            const NotificationSequence tick = {&message_blue_255, &message_delay_25, NULL};
            notification_message_block(a->notify, &tick);
            if (m.done)
                feedback(a, &m, m.scores[index_at(&m, m.done - 1)]);
        }
        show(a, v, &m);
        InputKey k;
        if (furi_message_queue_get(a->q, &k,
                                   m.active ? (m.menu == Deep ? 48 : 78) : FuriWaitForever) !=
            FuriStatusOk) {
            if (furi_get_tick() - last > furi_ms_to_ticks(300000)) {
                stop(&m);
                if (m.map && m.done) {
                    m.page = Result;
                    m.pos = 0;
                    new_peak(&m);
                    m.saved = save_map(&m);
                } else
                    m.page = Home;
            }
            continue;
        }
        last = furi_get_tick();
        if (k == InputKeyBack) {
            if (m.page == Home)
                running = false;
            else if (m.page == Replace)
                m.page = Live;
            else if (m.page == Leave) {
                m.page = m.active ? Grid : Result;
                if (m.menu == Timed)
                    m.paused = true;
            } else if ((m.page == Grid && m.done) || (m.page == Result && m.saved < 0))
                m.page = Leave;
            else {
                stop(&m);
                m.page = Home;
            }
            continue;
        }
        int dir = k == InputKeyRight ? 1 : k == InputKeyLeft ? -1 : 0;
        switch (m.page) {
        case Home:
            if (k == InputKeyDown)
                m.menu = (m.menu + 1) % NumModes;
            if (k == InputKeyUp)
                m.menu = (m.menu + NumModes - 1) % NumModes;
            if (dir && (m.menu == Manual || m.menu == Timed)) {
                m.size = (m.size + 4 + dir) % 4;
                m.dirty = true;
            }
            if (dir && m.menu == Finger)
                m.slot = (m.slot + 4 + dir) % 4;
            if (dir && m.menu == Alert) {
                m.alert = (m.alert + 5 + dir) % 5;
                m.dirty = true;
            }
            if (m.menu == Language && (dir || k == InputKeyOk)) {
                m.lang ^= 1;
                m.dirty = true;
                break;
            }
            if (k == InputKeyOk) {
                if (m.menu == Alert) {
                    emit_signal(a, m.alert, 1, true);
                    break;
                }
                m.map = m.menu == Manual || m.menu == Timed;
                m.pinpoint = m.menu == Peak;
                m.help = 0;
                m.page = m.menu == Guide ? Help : Zero;
            }
            break;
        case Help:
            m.help = (m.help + 11 + dir + (k == InputKeyOk)) % 11;
            break;
        case Replace:
            if (k == InputKeyOk) {
                m.page = Live;
                m.training = 0;
                m.count = m.cursor = m.confirmed = m.hits = 0;
                m.notice = 4;
            }
            break;
        case Leave:
            if (k == InputKeyOk) {
                stop(&m);
                m.page = Home;
            }
            break;
        case Error:
        case Zero:
            if (m.menu == Timed && (k == InputKeyUp || k == InputKeyDown)) {
                m.interval = (m.interval + (k == InputKeyUp ? 1 : 3)) % 4;
                m.dirty = true;
            }
            if (m.page == Zero && dir) {
                m.choice = (m.choice + 5 + dir) % 5;
                m.dirty = true;
            }
            if (k == InputKeyOk) {
                m.page = Zero;
                if (!calibrate(a, v, &m)) {
                    stop(&m);
                    m.page = Error;
                }
                furi_message_queue_reset(a->q);
            }
            break;
        case Live:
            if (k == InputKeyDown) {
                stop(&m);
                m.page = Zero;
                break;
            }
            if (m.menu == Finger) {
                if (dir) {
                    m.slot = (m.slot + 4 + dir) % 4;
                    m.training = m.notice = 0;
                }
                if (k == InputKeyOk) {
                    if (!m.training && (m.cfg.valid & (1 << m.slot)) && m.notice != 4)
                        m.page = Replace;
                    else
                        profile_action(&m);
                }
                break;
            }
            if (dir) {
                m.choice = (m.choice + 5 + dir) % 5;
                m.dirty = true;
                select_gain(&m);
                m.paused = false;
                m.deepCount = m.deepPos = m.deepScore = 0;
            }
            if (k == InputKeyUp && (m.menu == Meter || m.menu == Peak))
                m.pinpoint = !m.pinpoint;
            if (k == InputKeyOk) {
                if (m.menu == Deep) {
                    m.paused = !m.paused;
                    if (!m.paused)
                        m.deepCount = m.deepPos = m.deepScore = 0;
                } else if (m.pinpoint)
                    select_gain(&m);
                else {
                    stop(&m);
                    m.page = Zero;
                }
            }
            break;
        case Grid:
            if (dir < 0 && m.done) {
                m.done--;
                new_peak(&m);
                m.pos = m.done;
                if (m.menu == Timed)
                    m.paused = true;
            }
            if (k == InputKeyOk) {
                if (m.menu == Timed) {
                    m.paused = !m.paused;
                    restart_clock(&m);
                } else
                    commit_cell(&m);
            }
            break;
        case Result:
            m.pos = (m.pos + dir + m.done) % m.done;
            if (k == InputKeyOk) {
                if (m.saved < 0)
                    m.saved = save_map(&m);
                else
                    m.page = Home;
            }
            break;
        }
    }
    stop(&m);
    if (m.dirty)
        settings(&m, true);
    furi_record_close(RECORD_NOTIFICATION);
    view_port_enabled_set(v, false);
    gui_remove_view_port(g, v);
    view_port_free(v);
    furi_record_close(RECORD_GUI);
    furi_message_queue_free(a->q);
    furi_mutex_free(a->lock);
    free(a);
    return 0;
}
