# BLACKBOX | ESP32 room monitor

An ESP32 hosts a local dashboard for temperature, humidity and sound events. Turn a rotary encoder to explore past readings in an interactive 3D bedroom, or clap twice about four seconds apart to start a 25-minute focus session.

## Build and connect

1. Download the repository and open [the illustrated build guide](docs/Start.html) locally in a browser. Disconnect USB before wiring.
2. Install the Espressif ESP32 board package in Arduino IDE, plus **DHT sensor library by Adafruit** and **Adafruit Unified Sensor**.
3. Open [Blackbox.ino](Blackbox/Blackbox.ino) with both header files in the same folder. Select ESP32 Dev Module for a classic ESP32 board. Set OFFSET_MIN to your UTC offset in minutes. The default is India (+330).
4. Upload using a partition scheme with filesystem space. Use 115200 baud for Serial Monitor. If necessary, reset the board to see its startup output.
5. On first boot join **BLACKBOX-Setup** with the generated key printed over USB. Visit http://192.168.4.1/setup and supply a 2.4 GHz network. Rejoin that network and open http://blackbox.local/ or the address printed on startup.

## Wiring

| Component | Pin | ESP32 |
|---|---|---|
| DHT22 | Data | GPIO 4 |
| Digital sound sensor | DO | GPIO 27 |
| Rotary encoder | CLK / DT / SW | GPIO 32 / 33 / 25 |

Use 3.3 V compatible modules and common ground. Follow the printed pin labels on your hardware. Keep the DHT22 away from warm electronics.

[Sensor wiring diagram](docs/Blackbox-Wiring.png) · [Encoder wiring diagram](docs/Encoder.png)

## Using the dashboard

- **Room DNA** learns a separate baseline for each hour. It needs three earlier days with at least three samples in that hour over the past week. Rapid changes and sound clusters are monitored while it learns.
- **3D replay** shows timestamped measurements in a stylized room. Turn the knob to move through the log, press to filter sound events and hold for a second to return live. Browser buttons work without the encoder.
- **Focus** starts from the dashboard or two accepted sound bursts 3–5 seconds apart. Other sounds can trigger it. Disable clap control on the dashboard if needed.
- **CSV export** downloads the retained records. Two rotating log files hold roughly 32–64 KiB combined. Export regularly. Readings before clock sync use uptime and are excluded from replay.

## Privacy and limitations

The board stores Wi-Fi settings in flash. Keep setup keys, credentials and room logs private. The HTTP dashboard and controls are accessible to other devices on the same reachable network. Use a trusted network and avoid port forwarding. Network clock synchronization needs internet access.

The sound module reports electrical pulses. BLACKBOX records event times without recording conversations. It cannot identify people, determine the sound source or measure calibrated decibels.
