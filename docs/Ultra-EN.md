# Ultra 100 · X-Ray 2.2.0

## Taking a measurement

Choose Ultra 100 and set the gain with Left or Right. Keep the device, cable, surface and direction fixed. Slide the sample underneath without compressing the pad. OK starts each of three separate stages. Wait for the stage number to change before touching the setup.

1. **A · Clear.** Remove the sample and press OK.
2. **B · Test.** Insert the sample, move your hand away and press OK.
3. **C · Clear.** Remove the sample completely, leave the pad in place and press OK.

Each stage skips 50 settling pulses before collecting 100 pulses. Expect about six seconds per stage. The preview after B needs the return measurement to complete the comparison. Run the entire sequence with no target as a control. The instrument cannot sense whether the user actually removed the sample.

Back cancels an active stage. Confirm before discarding an unfinished test. After a completed scan, Left or Right switches the result view, and OK begins a new comparison. If the card write fails, OK retries the write.

## Interpreting the output

Each pulse has four amplitude and four phase readings. Each ten-pulse block drops the smallest and largest sums for each component. The remaining eight sums give 1/32 ADC code units. A stage is represented by the componentwise median of its ten blocks. Dispersion is the second largest absolute residual using the sum of the two component distances.

A trace must clear the larger of 24 units and the largest stage dispersion plus 12. Numeric scoring additionally requires the larger of 64 units and the trace threshold plus 8. The smaller target-to-reference distance determines the result. A block must clear the threshold and point in the same direction as the stage change relative to both references. At least eight of ten blocks must agree. The two clear readings must also agree within their own noise allowance. Excess variation, invalid reads, and failure to return to baseline suppress alerts.

The display shows a dash for a trace or invalid comparison. A weak result has a score of 1–7. Audio, if enabled, uses four tones for 1–7, 8–27, 28–63 and 64–100. A trace alone is silent. The regular 25-reading Deep mode now issues a low tone after two consecutive weak evaluations.

## Local records

Completed runs save to /ext/apps_data/xray2/ultraNNN.csv. Copy a file over USB and open Ultra100.html locally. The model uses 300 pulses with 2,400 individual ADC readings. Each row includes the stage, index, elapsed milliseconds, eight raw ADC readings and final result metadata. Use XRay.html only for the original grid maps.

No gain setting increases transmitted power. The score does not measure depth, probability or material type. Range depends on environment, target size and geometry. A missing response cannot confirm a clear drilling area.

## Build

Target F7, Momentum API 87.1. Apply XRay-2.0.0-to-2.2.0.patch to a clean checkout of v2.0.0. In src run ufbt with the matching SDK. From the project root run python3 tests/test_signal.py, node tests/viewer.test.cjs and node tests/ultra.test.cjs. The application binary is xray2.fap. Configuration and object-profile records are compatible with 2.1.
