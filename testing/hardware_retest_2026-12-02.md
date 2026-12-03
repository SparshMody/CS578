# Final Firmware Hardware Retest

Date: December 2, 2026.

Firmware SHA-256: `9fc87008febfb1d436580f7f5d7240dcfc4ab63721deb5cb5187434a4d26d42e`

## Scope

A functional classroom demonstration using the existing small bin and US-100 sensor. No ruler-based distance or volume accuracy is claimed. Long-duration stability and wireless-range tests are excluded.

## Progress

- Final firmware compiled successfully for ESP32 Dev Module (board package 2.0.17).
- USB device detected at `/dev/cu.usbserial-0001`.
- Final firmware uploaded through Arduino IDE. New serial output and `raw_median_cm: null` in received payloads confirm the simplified firmware is running.
- Device status confirmed Wi-Fi connected and retained empty/full references of 36.4/5.9 cm.
- Live dashboard received fresh measurements.
- Empty-bin baseline: 7 server records; distance 35.7–37.6 cm; estimated fill 0.0–2.3%; all valid-ping ratios 1.00. The small residual fill reflects the current placement relative to the saved reference. The firmware reports its lowest category as `25%` even near zero; the dashboard separately shows numeric fill.
- Final scope: basic functional checks only. Horizontal bottle retesting, long-duration stability, wireless range, invalid-reading recovery, and power-disconnection/recovery were not performed on this final firmware. Historical power-recovery evidence belongs to November 30.

## Check Status

1. Completed: final firmware upload, stored references, and fresh Wi-Fi updates.
2. Completed: empty-bin baseline.
3. Completed: approximately half-full and near-full response, with variability documented below. Numeric estimates map to the intended dashboard color bands; no separate hardware-fed screenshot was captured for these two states.
4. Completed: removal of contents and return toward empty.
5. Upright bottle recorded; horizontal retest skipped by user choice.
6. Not performed: final-firmware invalid-reading recovery.
7. Not performed: final-firmware USB disconnection/reconnection test. Earlier firmware evidence is recorded separately on November 30.

## Approximately Half-Full Arrangement

The user described the contents as approximately half full. Five consecutive fresh server samples (sequence 11–15) measured 25.0, 10.2, 11.7, 12.7, and 13.2 cm, corresponding to 37.4%, 85.9%, 81.0%, 77.6%, and 76.0%. All valid-ping ratios were 1.00. Reported categories changed from 25% to 75%. These results demonstrate reception and response to contents but do not validate half-volume accuracy. The arrangement or sensor alignment needs checking before drawing conclusions. Raw snapshots: `retest_half_2026-12-02.json`.

## Placement Check After Movement

The user confirmed that the sensor or contents moved during the first approximately half-full capture. That capture is not a stationary half-full test. A follow-up capture (sequence 29–33) measured 35.7, 35.9, 35.7, 36.7, and 58.8 cm, corresponding to 0.0–2.3% fill. All readings were fresh with valid-ping ratios of 1.00. The last distance exceeds the saved empty reference. Current placement and target position remain unconfirmed; this capture is not accepted as a half-full test. Raw snapshots: `retest_half_stationary_2026-12-02.json` (filename describes intended condition, not a verified stationary setup).

## Fixed Approximately Half-Full Arrangement

After the user confirmed the sensor and contents were fixed, five consecutive fresh server records (sequence 41–45) measured 22.3–23.4 cm and estimated 42.6–46.3% fill. All five reported `50%`, with valid-ping ratios of 1.00. Reception intervals were approximately 4.86–5.14 seconds. The numeric estimates consistently map to the blue 50% dashboard color band. This passes the functional half-full response check; it does not establish volume or distance accuracy. Raw data: `retest_half_fixed_2026-12-02.json`.

## Near-Full Arrangement

After the user confirmed a fixed near-full setup, sequence 53–57 measured 36.2, 8.3, 15.2, 8.8, and 9.6 cm (0.7%, 91.9%, 69.6%, 90.4%, and 87.9%). All valid-ping ratios were 1.00. The initial empty-like sample and intermediate lower estimate show variability; this is not a stable near-full sequence. A follow-up hold captured sequence 60–63 at 11.4, 8.2, 7.7, and 7.8 cm (81.8%, 92.3%, 94.1%, and 93.7%). The last three records reported `Full`; all four valid-ping ratios were 1.00. Full detection is demonstrated, with remaining fluctuation between 75% and Full. No distance or volume accuracy is claimed. Raw snapshots: `retest_near_full_2026-12-02.json` and `retest_near_full_hold_2026-12-02.json`.

## Return to Empty

After the user removed all contents while keeping the sensor in place, six consecutive fresh server records (sequence 69–74) measured 35.7–37.4 cm and 0.0–2.3% fill. All reported the lowest firmware category (`25%`) and valid-ping ratios of 1.00. The numeric fill returned close to zero, confirming recovery from the near-full state. This passes the functional empty-return check. Raw data: `retest_empty_return_2026-12-02.json`.

## Bottle Orientation: Upright

The user placed a single bottle upright on the bin bottom below the fixed sensor, without holding it. Four fresh server records (sequence 86–89) measured 15.7–16.7 cm and 64.7–67.7% estimated fill. All reported `75%`, with valid-ping ratios of 1.00 and reception intervals close to five seconds. The result represents detected surface height, not the bottle's occupied volume or the bin's actual volume fraction. The horizontal retest was subsequently skipped by user choice. Raw data: `retest_bottle_upright_2026-12-02.json`.

## Scope Update and Limitation

The user elected to skip the horizontal bottle retest. The upright bottle demonstrated an important limitation: a single high surface below the sensor can produce a high estimated fill despite low occupied volume. The current calculation estimates fill from one measured distance and cannot establish whole-bin volume occupancy. A hardware or scanning change would be required to sample multiple spatial regions; temporal averaging alone does not resolve this limitation.
