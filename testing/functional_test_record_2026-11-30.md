# Smart Trash Bin Functional Test Record

Firmware version: these results belong to the original median/EMA/hysteresis firmware, archived in [the tested baseline](baselines/SmartBin_2026-11-30.ino.txt). The simplified firmware introduced on December 2 has not been hardware-tested by this record.


Test date: November 30, 2026. All times are local to Los Angeles, California.

Project: Wireless Smart Trash Bin Fill-Level Monitoring System, CS 578 Group 15.
Team members: Hongzhen Xu, Sparsh Mody, Chinmay Patel.

The prototype demonstrated distance sensing, changes in estimated fill level, Wi-Fi data transmission, stale-data warnings, and automatic recovery after power was restored. These were basic functional tests. No ruler measurements were collected, so the results do not establish distance error, classification accuracy, or trash volume accuracy.

## Hardware and Setup

- ELEGOO ESP32 development board, US-100 ultrasonic sensor, four female-to-female jumper wires, and a USB data cable.
- The US-100 used 3.3 V power with its mode jumper removed. Trig connected to GPIO5, Echo to GPIO18, and GND to GND.
- The sensor pointed down into a small trash bin. The tester held the assembly in place by hand; a permanent mounting bracket was not used.
- The ESP32 sent readings over Wi-Fi to a Python server on the laptop. The server displayed the repository's `server/dashboard.html` at `http://localhost:8000`.
- Test objects included a water bottle and other filling materials. A reference surface positioned by the tester was used for full calibration.

| Calibration setting | Saved value |
|---|---:|
| Sensor-to-bottom distance with the bin empty | 36.4 cm |
| Sensor-to-surface distance at the full reference | 5.9 cm |
| Height between the two reference positions | 30.5 cm |

Fill calculation: `(36.4 - measured distance) / (36.4 - 5.9) * 100%`, limited to 0–100%. This estimates surface height below the sensor, rather than the total volume of trash in the bin.

## Functional Test Results

| Test | Procedure and observation | Result and scope |
|---|---|---|
| Basic distance sensing | The sensor was aimed at a tabletop. Raising it increased readings from about 29–31 cm to about 41–42 cm. | Passed: readings changed in the expected direction. Absolute error was not measured. |
| Empty calibration | With the bin empty and the sensor pointing down, the device reported `EMPTY set to 36.4 cm (saved)`. | Passed: the empty reference was saved. |
| Water bottle detection | Once the bottle was stationary, consecutive readings were about 17.8 cm, shorter than the empty distance. | Passed: the sensor detected a closer object. This does not establish the fill level of the entire bin. |
| Full calibration | The device reported `FULL line set to 5.9 cm (saved)`. After calibration, distance was about 6.0 cm, estimated fill was 99.5%, and the category was `Full`. | Passed: reference storage and conversion worked. The same surface was used for calibration, so this was not an independent accuracy test. |
| Adding and removing objects | After full calibration, one arrangement produced about 70–73% fill and the 75% category. Removing some objects produced a steady distance of about 23.8 cm and estimated fill of about 41.2%. | Passed: readings responded to changes in the contents. A visually estimated half-full bin was not treated as a measured 50% reference. |
| Return to empty | After the contents were removed, consecutive serial readings were about 35.7–36.6 cm. After smoothing settled, estimated fill was about 0–0.2%. | Passed: the estimate returned close to the empty state. |
| Wi-Fi transmission | The dashboard received real distance, fill, update time, and signal strength for `bin-1`. An early connected reading showed about 39.8 cm and RSSI of -47 dBm. | Passed: data reached the dashboard. Wireless coverage was not tested. |
| Stale-data warning | USB power was disconnected. The card still showed its category when the last update was 11 seconds old. `STALE` was confirmed when it was 29 seconds old. The configured threshold was 20 seconds. | Passed: the warning appeared. The exact transition time was not measured. |
| Recovery after power restoration | USB power was restored. Updates resumed automatically and `STALE` cleared. Readings after recovery were about 35.6–36.2 cm and 0.6–2.6% fill. | Passed: communication recovered automatically. Only one power-disconnection cycle was tested, without precise timing. |
| Calibration retained after restart | Received records after restart still contained `empty_cm=36.4` and `full_cm=5.9`. | Passed: calibration survived the power cycle. |

## Representative Logged Data

These are readings received by the server. The distance column contains the firmware's smoothed distance. The selected intervals show brief periods after specific actions, rather than a formal stability test of the complete session.

| Local time | Condition | Distance | Estimated fill | Category |
|---|---|---:|---:|---|
| 13:39:21–13:39:36 | Full reference surface after calibration | 6.0 cm | 99.5% | Full |
| 13:40:14–13:40:28 | One arrangement after objects were added | 14.0–15.0 cm | 70.3–73.2% | 75% |
| 13:41:01–13:41:06 | Some objects removed and remaining contents stationary | 23.8 cm | 41.2% | 25% |
| 13:41:51–13:41:56 | Bin emptied and smoothed distance settling | 36.4–36.7 cm | 0–0.2% | 25% |
| 13:43:41–13:44:05 | Power restored | 35.6–36.2 cm | 0.6–2.6% | 25% |

Raw received records are stored in [server/logs/readings.csv](../server/logs/readings.csv). This file is excluded by `.gitignore` and is not automatically included in the public repository. Serial readings were more frequent than server records, so ranges from the selected serial and server intervals may differ.

The last message before disconnection was received at 13:42:46, and the first message after restart was received at 13:43:41. The receive-time gap was approximately 54.1 seconds. It includes the time power was intentionally disconnected and must not be reported as device reconnection time.

## Display Rules and Limitations

The numeric fill estimate differs from the four reported categories. The firmware uses base boundaries of 37.5%, 62.5%, and 87.5%, with a 4-percentage-point hysteresis margin and three consecutive confirmations. This means an empty bin is placed in the lowest category, labeled 25%. While rising from that category, a reading of about 41.2% can still display 25%. Smoothing also causes a delay after objects are moved.

Invalid echoes and readings longer than the empty reference occurred while objects or the assembly were being moved. A single sensor may detect a protruding object or the bin wall. Calibration assumes the sensor stays in the same position and orientation. Brief steady readings do not replace a ten-minute stability test.

Independent distance accuracy, classification accuracy across six arrangements, wireless range, and wall penetration were not evaluated. Warning and recovery times were not repeatedly measured. No independently labeled samples were entered into `testing/results.csv`, so these observations cannot support a classification accuracy percentage or a confusion matrix.

## Results Paragraph for the Report or Presentation

We tested our prototype using an ESP32, a US-100 ultrasonic sensor, and a small trash bin. We calibrated the empty distance to 36.4 cm and the full reference distance to 5.9 cm. Adding objects reduced the measured distance, while removing them increased it. After the bin was emptied, the estimated fill level returned close to zero. The ESP32 sent real readings over Wi-Fi to the laptop dashboard. Disconnecting power caused a stale-data warning, and restoring power allowed updates to resume automatically. The calibration values were retained after the restart. These tests demonstrate basic system functionality. Measurement accuracy was not independently evaluated because no ruler-based reference measurements were collected.

## Water Bottle Orientation Test

The simplified arrangement test compares the same water bottle standing upright and lying horizontally. The sensor position and bottle contents should remain unchanged between conditions. This comparison examines sensitivity to object orientation; it does not measure classification accuracy. Tests B and C were skipped by agreement.

### Upright bottle

Nine consecutive serial samples were recorded from device uptime 626403 to 634403 ms, spanning 8 seconds. Raw median distance varied from 16.8 to 32.5 cm. Smoothed distance varied from 18.6 to 27.1 cm, and estimated fill varied from 30.4% to 58.2%. The reported category changed from 25% to 50%. Each sample had a valid-ping ratio of 1.00.

The upright condition produced changing distance readings even though echoes were valid. Reflections from different surfaces, the bottle's small top area, or movement could contribute; these causes were not independently verified.

Recorded samples: [upright bottle evidence](bottle_orientation_upright_2026-11-30.json). The horizontal condition is recorded below.

### Horizontal bottle

Nine consecutive serial samples were recorded from device uptime 695403 to 703403 ms, spanning 8 seconds. Raw median distance varied from 29.8 to 30.3 cm. Smoothed distance varied from 30.0 to 30.3 cm, and estimated fill varied from 19.9% to 21.1%. The reported category remained 25%. Each sample had a valid-ping ratio of 1.00.

Recorded samples: [horizontal bottle evidence](bottle_orientation_horizontal_2026-11-30.json).

### Orientation comparison

| Condition | Raw median distance | Smoothed distance | Estimated fill | Reported category | Valid-ping ratio |
|---|---:|---:|---:|---|---:|
| Upright | 16.8–32.5 cm | 18.6–27.1 cm | 30.4–58.2% | 25%, then 50% | 100% in each recorded sample |
| Horizontal | 29.8–30.3 cm | 30.0–30.3 cm | 19.9–21.1% | 25% throughout | 100% in each recorded sample |

In these short samples, the horizontal condition produced less variation than the upright condition. The two orientations produced different fill estimates even though the same bottle was used. This illustrates sensitivity to surface height and object orientation; the reading is not a direct measure of total trash volume. A valid echo does not by itself establish that the distance represents the entire trash surface.

Only one short recording was collected per orientation, without an independent ruler measurement. Causes of the upright variation, including possible movement or reflections from different surfaces, were not isolated. These results are a qualitative arrangement comparison and do not establish classification accuracy or a general advantage for one orientation.
