# Setup & Usage Guide

Step-by-step guide to get the Smart SOS device from a bare ESP8266 + A9G to a working, flashed unit.

---

## 1. Install the Arduino IDE

1. Download and install the Arduino IDE (2.x recommended) from arduino.cc.
2. Open **File → Preferences**.
3. In "Additional Boards Manager URLs", add:
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
4. Go to **Tools → Board → Boards Manager**, search `esp8266`, and install the **"esp8266 by ESP8266 Community"** package.
5. Go to **Tools → Board** and select **NodeMCU 1.0 (ESP-12E Module)**.

## 2. Install required libraries

This project only needs one library, which ships with the ESP8266 core (no separate install needed):

- `SoftwareSerial` — bundled with the ESP8266 board package from step 1.

If Arduino complains it's missing, go to **Sketch → Include Library → Manage Libraries**, search `SoftwareSerial`, and install the ESP8266-compatible version.

## 3. Wiring / connections

Double-check every wire against this table **before** powering anything on. A swapped TX/RX pair or a missing ground is the #1 cause of "AT command never responds."

### ESP8266 ↔ A9G

| ESP8266 pin | A9G pin | Notes |
|---|---|---|
| D1 | TX | A9G's TX → ESP8266's "RX" role (D1) |
| D2 | RX | A9G's RX → ESP8266's "TX" role (D2) |
| GND | GND | **Must be common ground** — both boards need this even if powered separately |
| 5V / external supply | VCC | A9G draws current spikes during calls/GPS; a weak 3.3V rail from the NodeMCU alone is often not enough — use an external 3.7–4.2V Li-ion or a solid 5V supply per the A9G module's spec |

### Buttons

| Button | ESP8266 pin | Wiring |
|---|---|---|
| Button 1 (Tracking) | D6 | One leg to D6, other leg to GND |
| Button 2 (SOS) | D5 | One leg to D5, other leg to GND |

Internal pull-ups are enabled in software (`INPUT_PULLUP`), so no external resistors are needed.

### Antennas & audio

- GSM antenna → A9G's **GSM ANT** pad.
- GPS antenna → A9G's **GPS ANT** pad.
- Speaker → `SPK+` / `SPK-`.
- Microphone → `MIC+` / `MIC-`.
- Insert an **activated Nano SIM** with a data/voice plan into the A9G's SIM slot.

## 4. Pre-flash checklist

Before uploading code, verify:

- [ ] SIM card is activated and has signal (try it in a phone first if unsure).
- [ ] SIM PIN lock is disabled (the code doesn't handle `AT+CPIN` prompts).
- [ ] A9G is getting stable power — check for a solid power LED, not flickering.
- [ ] GND is shared between ESP8266 and A9G.
- [ ] GPS antenna has a rough line of sight to the sky for testing (a window is fine).
- [ ] You've replaced `SOS_NUM` in `smart_sos.ino` with your real number in **international format** (e.g. `+91XXXXXXXXXX`), not a local 10-digit number.
- [ ] Correct board (`NodeMCU 1.0`) and correct COM/USB port selected in the Arduino IDE.

## 5. Sanity-test the A9G before flashing your sketch

It's worth confirming the module responds to raw AT commands first, so you know any later issue is in your code, not the wiring:

1. Open a blank Arduino sketch that just bridges `Serial` ↔ `SoftwareSerial` (a simple passthrough), or use a USB-TTL adapter directly to the A9G.
2. Open the Serial Monitor, set baud to match (115200) and line ending to **"Both NL & CR"**.
3. Send `AT` → expect `OK`.
4. Send `AT+GPS=1` → expect `OK` (GPS power on).
5. Send `AT+CSQ` → expect a signal quality reading like `+CSQ: 15,99` (higher first number = better signal; below ~10 means weak signal).
6. Send `AT+CMGF=1` → expect `OK` (SMS text mode).

If any of these time out or return nothing, stop and recheck wiring/power before flashing the full sketch.

## 6. Basic AT command reference

These are the commands the firmware uses under the hood — useful for debugging over Serial Monitor.

| Command | Purpose | Expected response |
|---|---|---|
| `AT` | Check module is alive | `OK` |
| `AT+CSQ` | Check GSM signal strength | `+CSQ: <rssi>,<ber>` |
| `AT+CPIN?` | Check SIM lock status | `+CPIN: READY` |
| `AT+GPS=1` | Turn GPS on | `OK` |
| `AT+GPS=0` | Turn GPS off | `OK` |
| `AT+LOCATION=2` | Request GPS fix | `+LOCATION: <lat>,<long>` |
| `AT+CMGF=1` | Set SMS mode to text (vs PDU) | `OK` |
| `AT+CMGS="<number>"` | Start sending an SMS to `<number>` | `>` prompt, then type message, end with Ctrl+Z (byte `26`) |
| `ATD<number>;` | Dial a voice call (note trailing `;`) | Call initiates |
| `ATA` | Answer an incoming call | Call connects |
| `ATH` | Hang up | Call ends |
| `+CMT:` | *(unsolicited)* incoming SMS notification | Followed by sender number and message body |
| `RING` | *(unsolicited)* incoming call notification | — |

Note: `AT+LOCATION=2` can return an error (`+LOCATION: ERROR`) if GPS hasn't acquired a fix yet — this typically takes anywhere from 30 seconds to a few minutes outdoors with a clear sky view, longer indoors.

## 7. Flash and test

1. Connect the NodeMCU via USB, select the correct port under **Tools → Port**.
2. Click **Upload**.
3. Open **Serial Monitor** at 115200 baud to watch the init sequence (`AT` → `AT+GPS=1` → `AT+CMGF=1` → `Device Ready!`).
4. Test each feature individually the first time:
   - Hold Button 1 for 3s → confirm 6 location SMS arrive roughly 20s apart.
   - Hold Button 2 for 3s → confirm you receive a call, then a location SMS after it ends.
   - Text the device's SIM number from your SOS number → confirm you get a location reply.
   - Call the device's SIM number → confirm it auto-answers.

## 8. Troubleshooting

| Symptom | Likely cause |
|---|---|
| No response to any AT command | TX/RX swapped, no common GND, or A9G underpowered |
| `AT+LOCATION=2` always errors | No GPS fix yet — move outdoors, wait longer, check GPS antenna connection |
| SMS never sends | Check `AT+CPIN?` (SIM locked), signal strength via `AT+CSQ`, or account balance/plan |
| Call doesn't connect | Check number format (`+<countrycode><number>`), signal, or SIM voice plan |
| Random reboots when calling | Power supply can't handle current draw during a call — use a beefier supply/battery, add a large capacitor near A9G VCC |
| Garbled Serial Monitor text | Baud mismatch — confirm both `Serial` and `A9GSerial` are set to 115200, and Serial Monitor is too |
