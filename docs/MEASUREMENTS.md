# X-Ray 2 measurement notes

## Signal path

The NFC front end runs in short field pulses. Each measurement retains four amplitude and phase readings as sums in quarter-code units. The baseline consists of 20 pulses. Noise allowance is the largest measured L1 deviation from their mean, with a floor of two ADC codes. Excessive spread or saturated reference readings stop calibration.

The relative score equals gain times the positive part of the absolute amplitude and phase differences added together, minus the noise allowance. It is rounded and clipped to 0–100. Auto gain is chosen during calibration. At ×16 one quarter of an ADC code corresponds to four score units. The sensor may return only integer steps. Increasing gain cannot increase antenna power.

Live and peak views filter the latest five samples using a componentwise median. MAX requires four positive samples and is bounded by the second smallest score in the window. A high reading is not a probability. A map cell uses a fresh five-pulse median. Deep scan averages five block medians from 25 readings. It updates every five pulses and rejects unstable windows for peak tracking.

## Experimental channels

Dual band releases NFC before starting a 125 kHz burst. The LF measurement collects pulse widths during twelve carrier interruptions. It discards boundary events, rejects implausible widths and uses the median of at least eight usable values. A separate baseline uses seven bursts. Width and drift are affected by timing and coupling. This mode has not demonstrated an increase in range or improved classification. It does not read tag IDs.

Profiles compare signed amplitude and phase changes at the same gap. Training rejects very weak examples and inconsistent repeats. Four slots each store the centroid of three readings. Matching rejects distant candidates and near ties. The result is a nearest saved example, not a chemical analysis. A change of gap, angle or nearby material can dominate the response. Repeated measurements of one example do not establish a classification accuracy.

## Verification for 2.3.0

The release binary was installed on a physical Momentum F7 device with API 87.1 and read back byte for byte. The signature screen refused a zero-response sample. A stationary 6×4 manual acquisition reached 24/24, switched to the estimate view and yielded a valid 24-point CSV. This exercises the workflow without testing spatial fidelity.

The USB graph publishes a 16-byte measurement strip in the last screen row. Layout is XR, 0x23, sample number modulo 256, four little-endian 16-bit quarter codes (filtered amplitude, phase and both references), noise floor, score, packed hits/gain/auto and CRC-8 polynomial 0x07. The HTML reader receives standard Flipper GUI screen frames. It checks the marker, bounds, CRC and recomputed score. The CRC detects accidental errors and provides no authentication. Five seconds of real USB capture yielded 63 distinct frames, all decoded by the reader. The permission dialog and browser serial connection were not tested end to end.

Auto range uses the original noise cap. It changes the score multiplier only in Live, Pinpoint and USB graph. The two-gap matcher uses signed changes at both user-set separations and rejects near ties. Its tolerances are experimental. No material classification or distance guarantee is implied. The heat view interpolates the measured grid bilinearly. It adds no measurements.

## Earlier 2.0 verification

- Built for F7, Momentum API 87.1. The final installed binary was read back over USB and verified byte for byte. The original 1.2 application, preferences and map were unchanged.
- Tested live, peak, an LF reference and sequential switching, 25-sample hold/resume, rejection of an empty training attempt, two languages, persistence, pause and undo on a physical device during development.
- Verified four CSV runs across the 2.0 builds, including manual and timed 10×6 runs and a final 4×3 timed run after timer corrections. The 144 scores and acquisition coordinates were independently recalculated from the files. Positions were not externally tracked.
- Host tests cover score bounds, median filtering, persistence thresholds, configuration validation, deep-scan outliers, profile ties and all 136 grid indices. Viewer tests exercise bounds, malformed input, duplicate positions and language switching.
- Physical profile accuracy across different objects, LF discrimination, continuous 5-second sampling across all 60 points and maximum range remain unverified.

The app stores maps and preferences locally. Do not include private scans, serial numbers or credentials in issue reports.
