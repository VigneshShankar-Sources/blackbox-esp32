<div align="center">

# BLACKBOX

**An ESP32 room monitor with a physical dial for exploring the past.**

[Live dashboard](#live-dashboard) · [Build guide](#quick-start) · [Wiring](#hardware-and-wiring) · [Firmware](Blackbox/Blackbox.ino)

</div>

![BLACKBOX 3D room showing the sensor on the desk, live temperature and humidity, and a timeline of 220 saved readings](docs/room.png)

Turn the dial to revisit a noisy moment, check the temperature at the time, then hold the button to jump back to the present. BLACKBOX serves both views directly from the ESP32 over local Wi-Fi. A phone or laptop handles the graphics, so the board can keep logging while the browser is closed.

## Live dashboard

![BLACKBOX overview with temperature and humidity cards, Room DNA, an active sound-triggered focus timer, a temperature graph and the sound log](docs/dashboard.png)

Both screenshots were captured from a running ESP32. The dashboard shows a focus timer started by two sound events. The earlier temperature peaks were recorded during sensor placement tests.

| Feature | How it works |
| --- | --- |
| **3D replay** | Drag to rotate the illustrated bedroom. The desk light changes with temperature and rings mark a sound at the sensor. |
| **Room DNA** | Each hour learns its own temperature and humidity baseline from up to seven previous days. Comparisons begin after three days with at least three samples each for that hour. |
| **Automatic alerts** | Flags a change of 2 °C or 10 humidity percentage points in about five minutes, or four sound events in one minute. Keeps the latest ten alerts. |
| **Focus timer** | Clap twice about four seconds apart to start a 25-minute session. The dashboard can also start or stop the timer and disable clap control. |
| **Local history** | Saves readings every five minutes and logs sound events separately. Export the retained records as CSV. |

## Hardware and wiring

[![Powered BLACKBOX prototype with the ESP32 at upper left, rotary encoder above the breadboard, microphone at left and DHT22 at right](docs/prototype.png)](https://raw.githubusercontent.com/VigneshShankar-Sources/blackbox-esp32/main/docs/prototype-demo.mp4)

**[Watch the prototype demo](https://raw.githubusercontent.com/VigneshShankar-Sources/blackbox-esp32/main/docs/prototype-demo.mp4)** · 5 seconds · Silent · [MP4 file](docs/prototype-demo.mp4)

The photo shows the working breadboard build. The DHT22 sits on a separate lead to keep it away from heat from the ESP32. Use the pin table and diagrams below to trace the connections.

Use a classic ESP32 development board, a DHT22, a digital microphone module, a rotary encoder with a push switch, a breadboard and jumper wires.

| Component | Signal | ESP32 GPIO |
| --- | --- | --- |
| DHT22 | Data | 4 |
| Sound sensor | DO | 27 |
| Rotary encoder | CLK | 32 |
| Rotary encoder | DT | 33 |
| Rotary encoder | SW | 25 |

Disconnect USB before wiring. Use 3.3 V compatible modules with a common ground. Match the printed pin labels on your boards. Keep the DHT22 clear of laptop exhaust, direct sunlight and heat from the ESP32.

[Sensor wiring diagram](docs/Blackbox-Wiring.png) · [Rotary encoder diagram](docs/Encoder.png)

## Quick start

1. **Install the tools.** In Arduino IDE, install the ESP32 board package by Espressif Systems, the DHT sensor library by Adafruit and Adafruit Unified Sensor.
2. **Open the sketch.** Open [Blackbox.ino](Blackbox/Blackbox.ino) with [dashboard.h](Blackbox/dashboard.h) and [room.h](Blackbox/room.h) in the same folder. Set `OFFSET_MIN` to your UTC offset in minutes. The default is UTC+05:30.
3. **Flash the board.** Select ESP32 Dev Module for a generic classic ESP32, choose a partition scheme with filesystem space, select the USB port and upload. The reference build used 115200 baud for upload and Serial Monitor.
4. **Join Wi-Fi.** On first boot, read the generated setup key in Serial Monitor. Join `BLACKBOX-Setup` and visit [the setup page](http://192.168.4.1/setup) to enter a 2.4 GHz network.
5. **Open BLACKBOX.** Rejoin your home network and visit [blackbox.local](http://blackbox.local/) or use the address printed in Serial Monitor. Choose **3D replay** to explore recorded events.

For the complete illustrated walkthrough, download the repository and open [Start.html](docs/Start.html) locally.

## Using the dial

| Action | Result |
| --- | --- |
| Turn left or right | Step backward or forward by one saved record |
| Press once | Switch between all records and sound events |
| Hold for one second | Return to live mode |

The timeline also works with the on-screen controls. Each step represents one record, so the time between steps varies.

## Data and privacy

- The microphone reports electrical pulses. BLACKBOX stores event times without recording conversations. Other sharp sounds can trigger clap control.
- The room illustrates one sensor location. The system cannot locate sound sources or measure calibrated decibels.
- Two rotating files retain about 32–64 KiB of readings. Export regularly to keep a longer history. Records captured before clock synchronization use uptime and are excluded from replay.
- Wi-Fi settings stay in device flash. Keep setup keys and exported logs private. Anyone who can reach the HTTP dashboard can use its controls. Use a trusted network and keep the ESP32 off the public internet.
