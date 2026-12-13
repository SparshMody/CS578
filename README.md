[Download Project Summary (PDF)]([https://github.com/SparshMody/CS578/raw/refs/heads/main/CS578_smart bin.pdf](https://github.com/SparshMody/CS578/blob/main/CS578%20smart%20bin.pdf))

[Download Source Code (ZIP)](https://github.com/SparshMody/CS578/raw/refs/heads/main/CS578_Source_Code.zip)

# Wireless Smart Trash Bin Fill-Level Monitoring System

CS 578 · Group 15

Hongzhen Xu · Sparsh Mody · Chinmay Patel

A classroom prototype that uses an ultrasonic sensor and an ESP32 to estimate trash height and send the estimated fill level over Wi-Fi to a web dashboard. The goal is to help maintenance staff identify bins that may need collection without checking every bin in person.

The prototype monitors one bin. Its percentage is a **height-based estimate**, not a measurement of the total volume of trash. A tall object directly below the sensor can produce a high estimate even when most of the bin is empty.

## How It Works

```mermaid
flowchart LR
    A[US-100 sensor] -->|Distance| B[ESP32]
    B -->|Fill status over Wi-Fi| C[Python server]
    C --> D[Web dashboard]
    C --> E[CSV log]
```

The sensor points down from the top of the bin. The ESP32 averages valid distance readings, calculates an estimated fill percentage, and sends the result to the laptop about every five seconds. The Python server stores readings and serves the dashboard.

## What We Built

- ESP32 firmware for a US-100 ultrasonic sensor.
- Saved empty and full calibration references.
- Wi-Fi transmission to a local Python server.
- A single-bin dashboard with distance, estimated fill, reported category, Wi-Fi signal, valid-reading ratio, and recent history.
- An animated bin whose water-like fill rises and falls with the estimate and changes color.
- A stale-data indicator when no new reading arrives for more than 20 seconds.
- Test mode with live observation recording and a hardware-free browser simulation.
- English test records and selected measurement samples.

## Hardware and Wiring

| Item | Quantity | Purpose |
|---|---:|---|
| ESP32-WROOM development board | 1 | Read the sensor and send data over Wi-Fi |
| US-100 ultrasonic sensor | 1 | Measure distance to a surface inside the bin |
| Female-to-female jumper wires | 4 | Connect the sensor to the board |
| USB data cable matching the board | 1 | Upload firmware and supply power |
| Small bin and a laptop | 1 each | Physical setup and dashboard server |

Disconnect USB power before changing wiring. Remove the mode jumper on the back of the US-100 to use trigger/echo mode.

| US-100 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| Trig/TX | GPIO5 / D5 |
| Echo/RX | GPIO18 / D18 |

Use the printed pin labels. This setup uses a US-100 powered at 3.3 V; the wiring must not be assumed suitable for other sensor models.

Mount the sensor securely at the top of the bin, pointing down. Keep hands and wires out of its path. Keep the mounting position unchanged after calibration.

## Run the Project

### 1. Start the server

Install Python 3.8 or newer. No additional Python packages are needed. From the repository root, run:

```bash
python3 server/server.py
```

Open [http://localhost:8000](http://localhost:8000). Keep the terminal running. On Windows, use `python` if that is the installed command.

### 2. Configure and upload the firmware

1. Install Arduino IDE and the **esp32 by Espressif Systems** board package. We compiled and uploaded the current firmware using version **2.0.17**.
2. Copy `firmware/SmartBin/local_config.example.h` to `firmware/SmartBin/local_config.h`.
3. Enter your Wi-Fi name, password, and server URL in the local copy:

   ```cpp
   const char* WIFI_SSID = "YOUR_WIFI_NAME";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
   const char* SERVER_URL = "http://YOUR_LAPTOP_LAN_IP:8000/api/update";
   ```

4. Connect the laptop and ESP32 to the same local network. The ESP32 uses 2.4 GHz Wi-Fi. This firmware does not implement campus eduroam authentication.
5. Open `firmware/SmartBin/SmartBin.ino`, select **ESP32 Dev Module** and the USB serial port, and upload. If connecting stalls, hold BOOT until writing begins.
6. Open Serial Monitor at **115200 baud**. Send `s` to check calibration and Wi-Fi status.

Replace `YOUR_LAPTOP_LAN_IP` with the laptop's actual Wi-Fi IP address. `localhost` in the firmware would refer to the ESP32, not the laptop. Allow the Python server through the local firewall if required. Upload again after changing the local configuration.

`local_config.h` is ignored by Git. Only the placeholder example is included in this repository.

### 3. Calibrate the bin

1. Fix the sensor in place and empty the bin. Send `e` in Serial Monitor to save the empty distance.
2. Place a flat surface at the intended full line, at least 5 cm below the sensor. Send `f` to save the full reference.
3. Send `s` to confirm both values. The empty distance must exceed the full reference by more than 5 cm.

Calibration is saved in the ESP32's flash memory. Our test mounting used **36.4 cm empty** and **5.9 cm full**. These values apply to that setup; recalibrate when the sensor position or bin changes.

| Serial command | Action |
|---|---|
| `e` | Measure and save the empty distance |
| `f` | Measure and save the full reference |
| `s` | Print calibration, latest reading, and Wi-Fi status |
| `r` | Reset references to defaults: 60 cm empty / 8 cm full |
| `h` | Show available commands |

For a detailed walkthrough, see [START_HERE.md](START_HERE.md).

## Fill Calculation

```text
fill (%) = (empty distance - measured distance)
           / (empty distance - full reference) * 100
```

The result is limited to 0–100%. With the tested references, a distance of 21.15 cm corresponds to 50%.

About once per second, the firmware takes five measurements, rejects missing echoes and distances outside 2–400 cm, and averages the valid readings. At least three valid readings are required. A reported category changes after three consecutive valid cycles select the same category.

| Numeric estimate | Reported category | Dashboard fill color |
|---|---|---|
| Rounded numeric estimate is 0% | Lowest category: 25% | White |
| Above the empty visual state and below 37.5% | 25% | Gray |
| 37.5% to below 62.5% | 50% | Blue |
| 62.5% to below 87.5% | 75% | Green |
| 87.5% and above | Full | Red |

The category is a coarse label, not an exact percentage. The lowest firmware category is named `25%`, including when the bin is empty. The dashboard shows the numeric percentage separately. Its color follows the numeric estimate, so it can change before the confirmed firmware category does. `Full` is a visual status; there is no sound alarm.

Invalid measurement cycles do not send fresh fill updates. If updates stop for more than 20 seconds, the dashboard marks the last reading as stale, pauses the wave animation, and uses a neutral color. Stale data can indicate a power, sensing, or network problem.

## Dashboard Test Mode

Open **Test mode** below the history chart.

- **Live:** show real device data and optionally record the current reading with an arrangement and notes. Leave reference values blank unless independently measured.
- **Simulation:** use a distance slider or Empty / 25% / 50% / 75% / Full presets without hardware. Empty and full references can be edited independently. Changing them recalculates the estimate and slider range.

To use Simulation, teammates only need to run the Python server and open the dashboard. Browser simulation does not send readings to the server, modify ESP32 calibration, or write to the real measurement log. It has a separate temporary history. It does not test the physical sensor, Wi-Fi, averaging, or three-cycle category confirmation. Switch back to Live for hardware testing.

Real readings are logged to `server/logs/readings.csv`; manually recorded observations go to `testing/observations.csv`. Both are ignored by Git. Selected test samples are published under `testing/`.

## Basic Hardware Test Results

The final simplified firmware was compiled, uploaded, and tested on **December 2, 2026**. The saved references remained 36.4 / 5.9 cm, and real Wi-Fi updates reached the server. These are short functional checks, with no ruler-based reference or measured trash volume.

| Condition | Observed distance | Estimated fill | Finding |
|---|---|---|---|
| Empty bin | 35.7–37.6 cm | 0–2.3% | Estimate close to zero |
| Approximately half-full arrangement, fixed setup | 22.3–23.4 cm | 42.6–46.3% | Five consecutive records reported 50% |
| Near-full arrangement, last three records of follow-up hold | 7.7–8.2 cm | 92.3–94.1% | Three consecutive records reported Full |
| Contents removed | 35.7–37.4 cm | 0–2.3% | Estimate returned close to zero |
| One upright bottle | 15.7–16.7 cm | 64.7–67.7% | Demonstrated the limitation of single-point height estimation |

The near-full test also showed lower estimates before the last three readings; it was not uniformly stable. All records in the conditions above had a valid-reading ratio of 1.00. This ratio means that echoes passed the firmware checks, not that the volume estimate was accurate.

The [December 2 hardware record](testing/hardware_retest_2026-12-02.md) includes all captured intervals, setup movement, variability, and links to sample files. The [November 30 record](testing/functional_test_record_2026-11-30.md) covers the earlier firmware, including an upright/horizontal comparison and a power-disconnection/recovery check. Those earlier results are not presented as tests of the current firmware.

The final scope keeps basic functional testing. Horizontal bottle retesting, ten-minute stability, wireless range, and further invalid-reading and power-recovery checks were not performed on the final firmware. No classification-accuracy, packet-loss, or deployment-scale performance claim is made.

## Limitations and Possible Improvements

A single fixed sensor detects surfaces within its beam. It cannot measure how trash is distributed across the whole bin. A tall bottle beneath it can produce a high estimate while the rest of the bin is mostly empty. Repeated averaging reduces some temporal noise but cannot resolve this spatial limitation.

Uneven or angled surfaces and sensor movement can change the readings. The prototype uses USB power and a local Wi-Fi connection. It sends plain HTTP to a local server and is intended for a classroom prototype. The server keeps recent state in memory; CSV files remain after restart.

A future version could sample several regions using multiple sensors or a scanning mount, then combine those measurements. That would provide broader surface coverage, while still requiring validation against independently measured conditions.

## Repository Guide

| Path | Contents |
|---|---|
| `firmware/SmartBin/SmartBin.ino` | Final ESP32 firmware |
| `firmware/SmartBin/local_config.example.h` | Configuration template without real credentials |
| `server/server.py` | Python HTTP server, history, and CSV recording |
| `server/dashboard.html` | Live dashboard and browser simulation |
| `START_HERE.md` | Step-by-step setup guide |
| `testing/hardware_retest_2026-12-02.md` | Current firmware's basic hardware test record |
| `testing/retest_*.json` | Selected December 2 server samples |
| `testing/functional_test_record_2026-11-30.md` | Earlier firmware's observations |
| `testing/baselines/` | Archived earlier code, stored as text for comparison |
| `testing/*simplification_checks_2026-12-02.md` | Software validation records |
| `tools/simulate_bins.py` | Optional server-fed development simulator; stop it before real tests |
| `testing/analyze_results.py`, `testing/link_and_stability_stats.py` | Optional analysis tools; independent labels or suitable logs are required |

The browser's built-in Simulation mode is the simplest option for hardware-free dashboard use. The optional analysis tools are not evidence that extra experiments were completed.
