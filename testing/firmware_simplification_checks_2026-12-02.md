# Simplified Firmware Validation Record

Date: December 2, 2026.

## Change

The firmware now averages five attempts, requiring at least three valid readings. It uses direct category boundaries and three consecutive confirmations. It sends every five seconds and retries disconnected Wi-Fi every ten seconds. Median sorting, exponential smoothing, hysteresis margins, BOOT calibration, startup Wi-Fi scanning, immediate change-triggered transmission, and send counters were removed.

Calibration commands and the existing flash-storage keys are retained. Invalid measurement cycles reset the confirmation count and suppress fresh fill updates. The server and dashboard were not modified. The legacy `raw_median_cm` field is null; `distance_cm` contains the average.

## Checks Completed

- Compiled for `esp32:esp32:esp32` with Espressif board package 2.0.17. Program storage: 901561 bytes; global variables: 46816 bytes.
- Executed the actual firmware source with substitute hardware/network APIs in a temporary native C++ harness. Checked valid-only averaging, the three-valid-reading minimum, missing and out-of-range echoes, fill clamping, exact category boundaries, three-cycle confirmation, candidate changes, invalid-cycle reset, fixed send timing, invalid/disconnected send suppression, Wi-Fi retry timing, calibration rejection, stored references, and invalid stored-reference fallback.
- Parsed the generated status JSON and checked numeric types, the null legacy median field, and text escaping.
- Verified that `local_config.h` remains ignored by Git and checked the diff for whitespace errors.

These checks use simulated inputs and do not validate physical sensor behavior, actual Wi-Fi reconnection, flash writes on the ESP32, or dashboard updates from this firmware on hardware.

## Hardware Check Still Needed

The revised firmware has not been uploaded during this change. Before presenting it, verify the saved empty/full references, add and remove objects, repeat the upright/horizontal comparison, test invalid-reading recovery, and repeat USB disconnection/reconnection with the dashboard. The November 30 results belong to the archived original firmware and must not be relabeled as tests of this version.

Firmware SHA-256: `9fc87008febfb1d436580f7f5d7240dcfc4ab63721deb5cb5187434a4d26d42e`

## Subsequent Hardware Check

On December 2, the firmware matching the SHA-256 above was uploaded through Arduino IDE. Saved calibration, live Wi-Fi updates, empty/approximately half-full/near-full response, return to empty, and an upright bottle were checked. See [the hardware retest record](hardware_retest_2026-12-02.md). The final scope excludes additional horizontal, invalid-reading recovery, power-recovery, long-duration stability, and wireless-range testing. The earlier paragraph describes the state at the time of the initial software-only checks.
