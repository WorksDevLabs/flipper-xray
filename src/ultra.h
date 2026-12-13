#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

// One record per NFC field pulse. Four alternating amplitude/phase ADC reads.
typedef struct {
    uint32_t ms;
    uint8_t a[4], p[4];
} UltraRaw;

typedef struct {
    int16_t a, p;
} UltraPoint;
typedef struct {
    UltraPoint block[10], center;
    uint16_t spread, worst;
    bool clipped;
} UltraStats;

typedef struct {
    UltraRaw pulse[3][100];
    UltraStats stats[3];
} UltraData;

typedef enum { UQuiet, UTrace, UWeak, UHit, UMotion, UDrift, UInvalid } UltraState;
typedef struct {
    UltraState state;
    uint16_t step, floor, gate, drift;
    uint8_t votes, score, level;
} UltraResult;

static uint16_t ultra_dist(UltraPoint x, UltraPoint y) {
    return (uint16_t)(abs(x.a - y.a) + abs(x.p - y.p));
}
static void ultra_order(uint16_t v[10]) {
    for (int i = 1; i < 10; i++) {
        uint16_t t = v[i];
        int j = i;
        while (j && v[j - 1] > t) {
            v[j] = v[j - 1];
            j--;
        }
        v[j] = t;
    }
}
// Drop a single extreme at each end of each ten-pulse block.
// Values remain in 1/32 ADC codes until display, including in the CSV.
static uint16_t ultra_trim(uint16_t v[10]) {
    ultra_order(v);
    uint16_t sum = 0;
    for (int i = 1; i < 9; i++)
        sum += v[i];
    return sum;
}
static void ultra_analyze(const UltraRaw raw[100], UltraStats *s) {
    *s = (UltraStats){0};
    uint16_t x[10], y[10], a[10], p[10], res[10];
    for (int b = 0; b < 10; b++) {
        for (int j = 0; j < 10; j++) {
            const UltraRaw *r = &raw[b * 10 + j];
            a[j] = p[j] = 0;
            for (int k = 0; k < 4; k++) {
                a[j] += r->a[k];
                p[j] += r->p[k];
            }
            if (!a[j] || !p[j] || a[j] == 1020 || p[j] == 1020)
                s->clipped = true;
        }
        x[b] = ultra_trim(a);
        y[b] = ultra_trim(p);
        s->block[b] = (UltraPoint){x[b], y[b]};
    }
    ultra_order(x);
    ultra_order(y);
    s->center = (UltraPoint){(x[4] + x[5] + 1) / 2, (y[4] + y[5] + 1) / 2};
    for (int i = 0; i < 10; i++)
        res[i] = ultra_dist(s->block[i], s->center);
    ultra_order(res);
    s->spread = res[8];
    s->worst = res[9];
}
static bool ultra_noisy(const UltraStats *s) {
    return s->clipped || s->spread > 64 || s->worst > 96;
}
static unsigned ultra_max(unsigned a, unsigned b) {
    return a > b ? a : b;
}
static bool ultra_aligned(UltraPoint ref, UltraPoint expected, UltraPoint sample) {
    return (expected.a - ref.a) * (sample.a - ref.a) + (expected.p - ref.p) * (sample.p - ref.p) >
           0;
}
// A = clear, B = test, C = clear again. Before C we display only a preview.
// Both clear readings must support the change; a monotone drift is rejected.
static UltraResult ultra_compare(const UltraStats *a, const UltraStats *b, const UltraStats *c,
                                 unsigned gain) {
    UltraResult r = {0};
    bool verified = c != NULL;
    if (!c)
        c = a;
    unsigned clearSpread = ultra_max(a->spread, c->spread);
    r.floor = ultra_max(24, ultra_max(clearSpread, b->spread) + 12);
    r.gate = ultra_max(64, r.floor + 8);
    r.drift = ultra_dist(a->center, c->center);
    unsigned ab = ultra_dist(a->center, b->center), cb = ultra_dist(c->center, b->center);
    r.step = ab < cb ? ab : cb;
    if (a->clipped || b->clipped || c->clipped) {
        r.state = UInvalid;
        return r;
    }
    if (ultra_noisy(a) || ultra_noisy(b) || ultra_noisy(c)) {
        r.state = UMotion;
        return r;
    }
    // Compare the two controls against their own trace threshold. A noisy target
    // cannot excuse disagreement between otherwise quiet reference windows.
    if (r.drift > ultra_max(24, clearSpread + 12)) {
        r.state = UDrift;
        return r;
    }
    int full = 0;
    for (int i = 0; i < 10; i++) {
        UltraPoint v = b->block[i];
        if (!ultra_aligned(a->center, b->center, v) || !ultra_aligned(c->center, b->center, v))
            continue;
        int d1 = ultra_dist(a->center, v), d2 = ultra_dist(c->center, v);
        int d = d1 < d2 ? d1 : d2;
        if (d > r.floor)
            r.votes++;
        if (d > r.gate)
            full++;
    }
    if (r.step <= r.floor) {
        r.state = UQuiet;
        return r;
    }
    if (r.votes < 8 || r.drift * 2 > r.step) {
        r.state = UMotion;
        return r;
    }
    if (r.step <= r.gate || full < 8) {
        r.state = UTrace; // Separate from the normal score. No acoustic claim.
        return r;
    }
    unsigned score = ((r.step - r.gate) * gain + 16) / 32;
    r.score = score > 100 ? 100 : (score ? score : 1);
    r.state = r.score < 8 ? UWeak : UHit;
    if (verified)
        r.level = r.score < 8 ? 1 : r.score < 28 ? 2 : r.score < 64 ? 3 : 4;
    return r;
}
