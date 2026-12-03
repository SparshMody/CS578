# Smart Trash Bin Setup Guide

CS 578 Group 15. This guide describes the simplified ESP32 firmware and the existing laptop dashboard.

The final firmware was uploaded and given basic hardware checks on December 2. See `testing/hardware_retest_2026-12-02.md` for results. The November 30 observations used an earlier firmware version.

## Step 1 Prepare the Software

Install Arduino IDE and **esp32 by Espressif Systems** in Boards Manager. The simplified firmware is compiled with board package 2.0.17. Select **ESP32 Dev Module** when working with our ESP32-WROOM board.

Check Python in Terminal:

```bash
python3 --version
```

The server uses Python 3.8 or newer and only the standard library. Windows may use `python` instead of `python3`.

## Step 2 Connect the Sensor

Unplug USB power. Remove the US-100's mode jumper on the back and connect:

| US-100 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| Trig/TX | GPIO5 or D5 |
| Echo/RX | GPIO18 or D18 |

Either US-100 GND pin can be used. Follow the printed labels rather than guessing pin order. Reconnect USB only after checking the wiring.

## Step 3 Enter Local Wi-Fi Settings

In `firmware/SmartBin/`, copy `local_config.example.h` to `local_config.h`. Enter your Wi-Fi name, password, and laptop server URL there. Wi-Fi names and passwords must match exactly, including capitalization. Keep this file private; Git ignores it.

Connect the laptop and ESP32 to the same 2.4 GHz home network or phone hotspot. This code does not configure eduroam authentication. For an iPhone hotspot, enable Maximize Compatibility if available.

Find the laptop's LAN IP in its Wi-Fi connection details. The server URL should look like `http://192.168.1.100:8000/api/update`, using your laptop's actual address. Check it again if you change networks.

## Step 4 Upload and Read Distances

Open `firmware/SmartBin/SmartBin.ino` in Arduino IDE. Select **ESP32 Dev Module** and the USB serial port. Click Upload. If it stalls at Connecting, hold BOOT until writing starts. BOOT is no longer a calibration shortcut.

Open Serial Monitor at **115200 baud**. Aim the sensor straight at a flat surface and move it closer and farther. Distance should change in the corresponding direction.

The output format is:

```text
CSV,ms,average_cm,fill_pct,level,valid_ratio
```

The firmware takes five measurements and averages the valid ones. At least three must be valid. `No valid reading` means that cycle failed; check wiring, the mode jumper, aim, and obstructions. A good echo alone does not prove measurement accuracy.

If the computer has no USB serial port, try a different data cable. Install the official CP210x USB driver only if required by the USB chip on your board.

## Step 5 Start the Dashboard

From the repository root, run:

```bash
python3 server/server.py
```

Keep that terminal open. Open `http://localhost:8000` in the browser. The ESP32 sends data every five seconds when Wi-Fi and sensing are working. The laptop's local firewall may need to allow Python to receive connections.

Test mode below the history chart records the current live reading, arrangement, and notes in `testing/observations.csv`. Leave optional reference values blank when not measured. Recording is disabled while waiting or offline, and the server rejects stale data. The file is ignored by Git. Packet-loss statistics are not displayed.

If no bin appears, check the Wi-Fi name and password, laptop IP in `local_config.h`, server port, and network connection. Changes to the local configuration require another firmware upload.

For a hardware-free interface test, open Test mode and choose **Simulation**. Use the default references (empty 36.4 cm, full 5.9 cm), drag the simulated distance slider, or click a fill preset. The page clearly labels simulated readings, uses a separate temporary history, and disables live sample recording. No simulated data is sent to the server or saved in the real test log. Choose **Live** to return to actual device data. Simulation does not validate sensor accuracy, radio performance, averaging, or consecutive-category confirmation.

For a software-only preview, run `python3 tools/simulate_bins.py` in another terminal. Stop the simulator with Ctrl+C before testing real hardware.

## Step 6 Calibrate the Bin

Fix the sensor above the bin, pointing down, and keep it there during calibration and testing.

1. Empty the bin. In Serial Monitor, type `e` and press Enter. Keep still until the saved references are printed.
2. Place a flat surface at the intended full line, at least 5 cm below the sensor. Type `f` and press Enter, keeping the surface still.
3. Type `s` to check the saved values. Empty must exceed full by more than 5 cm.

The references are saved to flash. Valid values from the original firmware are reused. The previous test used empty 36.4 cm and full 5.9 cm, but those values only apply to that mounting position. Moving the sensor or changing the bin requires recalibration.

Commands: `e` = empty, `f` = full, `s` = status, `r` = reset to 60/8 cm defaults, `h` = help.

## Step 7 Run Basic Functional Checks

Keep the sensor fixed and use the Live dashboard.

1. Observe the empty bin and confirm that numeric fill is close to zero.
2. Add contents with a reasonably even surface. Check that distance decreases and the fill estimate increases.
3. Add more contents near the full line, leaving at least 5 cm below the sensor. Check for Full status. The category requires three consecutive confirmations, and device messages arrive about every five seconds.
4. Remove the contents and confirm that the numeric fill returns close to zero.

The lowest firmware category is labeled 25%, including at zero numeric fill. A high object directly below the sensor can cause a high estimate even when the rest of the bin is empty. Treat this as a surface-height estimate, not measured occupied volume. Leave reference fields blank unless independently measured.

The December 2 results cover the basic sequence above and one upright bottle. Some near-full readings fluctuated, and the first half-full captures involved movement; these are documented rather than counted as stable measurements. The horizontal bottle retest was skipped. Long-duration stability, wireless range, invalid-reading recovery, and power-recovery checks were not performed on the final firmware. Earlier power-recovery evidence belongs to the November 30 version.
