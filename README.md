# RF Energy Harvesting System for Powering IoT Devices — Wireless Link Prototype

Prototype firmware for the wireless-communication side of an RF energy-harvesting IoT project. The
project report (`docs/project-report.docx`) covers the energy-harvesting design. This folder contains
the **ESP8266 firmware used to demonstrate and test the RF and Wi-Fi links** between two IoT nodes.

> Scope note: none of the sketches here measure or manage harvested energy. They implement a 433 MHz
> ASK chat/heartbeat link, a Wi-Fi UDP broadcast link, and an RF diagnostic test.

## Sketches

| Sketch | Board role | What it does |
|---|---|---|
| `RFChat_ESP8266_transmitter/` and `RFChat_ESP8266_receiver/` | Node B / Node A | **The same sketch twice**; only `NODE_NAME` differs (`NODE-B` / `NODE-A`). Each node runs a 433 MHz ASK link (RadioHead `RH_ASK`, 2000 bps), sends a heartbeat every 15 s, and hosts a Wi-Fi access point `RFChat_<NODE_NAME>` with a web chat page at `http://192.168.4.1` (`/`, `/log`, `/send`). |
| `WiFiChat_transmitter/` | Access point | Creates the WPA2 hotspot `RFChat_WIFI`, broadcasts a UDP message on port 4210 every 5 s, and serves a status page at `http://192.168.4.1` (`/`, `/log`, `/clients`). |
| `WiFiChat_receiver/` | Station | Joins `RFChat_WIFI` with the static IP `192.168.4.2`, listens for the UDP broadcasts, shows them as a live log at `http://192.168.4.2`, and lights a signal LED on D2 while messages keep arriving (it turns off 20 s after the last one). |
| `RFTest_NoWiFi/` | Either | Diagnostic: runs `RH_ASK` without Wi-Fi, sends `TEST:<n>` every 2 s and prints stage markers at 9600 baud, to isolate radio problems from Wi-Fi timing issues. |

The Arduino IDE requires each `.ino` file to sit in a folder with the same name, which is why every
sketch has its own folder.

## Hardware

- 2 × ESP8266 NodeMCU 1.0 (ESP-12E)
- FS1000A 433 MHz ASK transmitter: DATA → **D5** (GPIO14), powered from **5 V**
- XY-MK 433 MHz receiver: DATA → **D6** (GPIO12), powered from **3.3 V**. Its data output follows its
  supply voltage, and ESP8266 GPIOs are not 5 V tolerant.
- `RH_ASK driver(2000, D6, D5, D0)`: receive pin, transmit pin, then the PTT pin on D0 (GPIO16). The PTT
  pin was moved off GPIO0 because GPIO0 is a boot-strap pin.
- Optional LED + 220 Ω–1 kΩ resistor on D2 for `WiFiChat_receiver`

## Software requirements

- Arduino IDE with the **ESP8266 core** (board: *NodeMCU 1.0 (ESP-12E Module)*)
- **RadioHead** library (for `RH_ASK`)

## Usage

### 433 MHz RF chat

1. Flash `RFChat_ESP8266_receiver` to board A and `RFChat_ESP8266_transmitter` to board B. If you change
   the logic, apply it to both files.
2. Connect a phone or laptop to the Wi-Fi network `RFChat_NODE-A` (or `RFChat_NODE-B`). These networks
   are open.
3. Browse to `http://192.168.4.1` to read the message log and send messages over the RF link.
4. Open the serial monitor at **9600 baud** to see heartbeats. Garbage at reset is the ESP8266 boot ROM
   printing at 74880 baud, which is normal.

### Wi-Fi UDP link

1. Flash `WiFiChat_transmitter` to one board and `WiFiChat_receiver` to the other.
2. Join the `RFChat_WIFI` hotspot (the password is set in `AP_PASS` in both sketches; change it before
   any real deployment).
3. Open `http://192.168.4.1` for the transmitter status and `http://192.168.4.2` for the receiver log.

### RF diagnostic

Flash `RFTest_NoWiFi` to both boards and watch the serial monitor at 9600 baud for `STAGE 1–3` markers
and received `TEST:<n>` messages.

## Documentation

- `docs/project-report.docx`: project report, *An RF Energy Harvesting System Powering IoT Devices*
