# X-Ray 2.3.0 for Flipper Zero

**Map changes in the near field with the hardware already inside your Flipper.** Run a live sweep, compare a fixed point against a reference, or walk a grid and export up to 60 measured positions. No add-on or PC connection is required for scanning.

[Download the release](https://github.com/WorksDevLabs/flipper-xray/releases/latest) · [Türkçe kılavuz](docs/TR.md) · [Measurement notes](docs/MEASUREMENTS.md)

| Live tools | Deep scan | Dual band |
| --- | --- | --- |
| ![Menu](docs/menu-en.png) | ![25-reading stationary measurement](docs/deep.png) | ![Independent LF and NFC readings](docs/dual.png) |

## Stable release 2.3.0

[**Flipper app**](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/xray2.fap) · [**Complete package**](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/XRay-2.3.0.zip) · [**Checksums**](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/SHA256SUMS.txt) · [Security](SECURITY.md)

| New control | How to use it |
| --- | --- |
| **Print** | Choose S1–S4 with Left/Right. Calibrate on a clear spot. Take one steady reading at 5 mm, then one at 10 mm at the same center and angle. Confirm with OK or cancel with Back. Choose Scan to compare against all four signatures. A weak, unstable or indistinguishable pair can remain unmatched. These are user-set gaps. |
| **USB graph** | Download [Live.html](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/Live.html) and open it locally in Chrome or Edge with Web Serial. Close qFlipper. Calibrate in USB graph, wait for the plot, connect in the page and select the Flipper. Switch between score and amplitude/phase changes. Stop before leaving. Export before reconnecting. |
| **Heat map** | Finish any grid and press Up to toggle between cells and an estimate. Left/Right select a real sample. Download [XRay.html](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/XRay.html) for the color view. Only measured points are saved. |
| **Auto range** | Choose Auto using Left/Right. Live, Pinpoint and USB graph reduce scale after three confirmed scores ≥94. Twelve scores ≤32 restore a step, up to the calibrated limit. A scale change resets MAX. Select ×16 for fixed comparisons. |

**Ultra 100** performs three 100-pulse runs. Start over a clear surface, add the target and remove it before the third run. [Protocol](docs/Ultra-EN.md) · [Ultra100.html](https://github.com/WorksDevLabs/flipper-xray/releases/download/v2.3.0/Ultra100.html)

The new signature files are independent of P1–P4. Back up the entire `/ext/apps_data/xray2/` directory and previous FAP before updating. To roll back, close the app and restore the earlier FAP. No changes to firmware, USB configuration or other apps are needed.

## First sweep

1. Use the F7 build on a compatible Momentum API 87.1 device. Compare the release SHA-256 with the downloaded file. Copy **xray2.fap** into **/ext/apps/Tools/** while the app is closed. X-Ray 1.x can stay installed.
2. The first launch uses Turkish. Select **Dil** near the bottom of the menu and press OK for English. Back out of the app normally to persist the settings.
3. Choose **Pinpoint**. Press OK with the back of the Flipper parallel to a clear part of the target surface. Hold still during calibration. Keep cards, phones and jewelry away.
4. Move slowly across a coin under a thin pad. Pause for a second, then return to the reference point. Compare several passes in both directions. If the reading stays elevated, go back to the clear area and press Down to recalibrate.

The score describes a change in antenna response. Many objects, including NFC cards, can change it. The device cannot identify an alloy, measure depth, image the interior of an object or clear an area for drilling. No range is guaranteed.

## Controls

| Mode | Controls and interpretation |
| --- | --- |
| Live / Pinpoint | Left and Right change gain. Up switches view. Down opens calibration. OK clears a peak or opens calibration in Live. Four of five readings must support a peak. |
| Deep scan | Rest on a single spot for 25 readings. OK freezes or resumes. Variable readings do not update MAX. Longer averaging does not establish greater range. |
| Dual band | Alternates 13.56 MHz NFC with 125 kHz LF. The NFC score and LF pulse-width change in microseconds are independent. A dash indicates unavailable LF data. |
| Profile | Choose P1–P4 with Left or Right. Calibrate clear, place a target at a repeatable gap and press OK three times, waiting for the readings to settle each time. A star marks a saved slot. Replacing a slot requires confirmation. The app compares the current signed amplitude/phase change against all saved examples. Similar examples can remain unmatched. |
| Map / Auto scan | Left and Right on the menu select 4×3, 6×4, 8×5 or 10×6. Start top left at A1. Move right on row A, then left on B, without rotating the device. OK records a manual cell. In Auto scan, Up/Down at calibration sets 1, 2, 3 or 5 seconds. Move one cell after each blue flash. OK pauses/resumes. Left undoes a cell and pauses the timer. |
| Alert | Left/Right select Off, LED, Sound, Vibrate or All. OK previews. System settings apply. |
| Language / Help | OK toggles the language. Left/Right browse the guide. |

| Object profile | Example acquisition sequence |
| --- | --- |
| ![Training screen](docs/profile.png) | ![Recorded readings in acquisition order](docs/map.png) |

The example records readings during motion. The grid is assigned by acquisition order. The app has no position sensor, so its shape depends on how you move.

## Files and recovery

A completed scan creates a numbered CSV in `/ext/apps_data/xray2/`. Inactivity during a partial scan can save the measured portion. After a write error, check the SD card and use OK to retry. The scanner never overwrites an existing numbered map. Copy the CSV to a computer and open the downloaded **XRay.html** locally. It accepts files from X-Ray 1.x and 2.x, supports English and Turkish, and needs no network. Two alternating configuration files store settings and learned examples. Back up both files before changing devices.

To return to X-Ray 1.x, close X-Ray 2 and launch the original app. No firmware replacement is required.

## Build and test

Use a trusted uFBT installation with the matching Momentum F7 SDK. The release was built with API 87.1 and GCC 12.3.1. A matching API number alone does not establish compatibility with other firmware builds.

```sh
cd src
ufbt
cd ..
python3 tests/test_signal.py
node tests/viewer.test.cjs
node tests/ultra.test.cjs
node tests/live.test.cjs
python3 tests/security.py
```

The Python check compiles selected functions from the actual application with host GCC. The viewer check runs the embedded JavaScript using Node's built-in test utilities. Hardware checks are documented separately. No personal scans, profiles or device identifiers are required for development.

WorksDevLabs · Independent experimental project for Flipper Zero.

## License

Original WorksDevLabs code and documentation are licensed under the [MIT License](LICENSE). Third-party components retain their own terms; see [third-party license review](docs/THIRD_PARTY_LICENSES.md).
