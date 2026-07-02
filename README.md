# Smart SOS — Emergency Tracking & Communication System

A portable emergency safety device built on the **ESP8266 NodeMCU** and the **Ai-Thinker A9G** GSM/GPS module. It sends live GPS location over SMS, places emergency voice calls, auto-answers incoming calls, and responds to location requests from an authorized number — all without needing internet/Wi-Fi, using only the GSM network.

Designed with use cases like personal safety, elderly monitoring, child tracking, and lone-worker protection in mind.

## Features

- **Emergency Tracking Button** — hold for 3s, sends a Google Maps link via SMS every 20s for 2 minutes (6 messages total).
- **SOS Button** — hold for 3s, fetches GPS location, sends it via SMS, and places a call to the emergency contact.
- **Incoming SMS detection** — any SMS from the authorized SOS number triggers an automatic location reply.
- **Auto call answer** — incoming calls are answered automatically (`RING` → `ATA`).
- **GPS auto-init on boot**.
- **Google Maps link generation** from raw GPS coordinates.

## Hardware

| Component | Qty | Purpose |
|---|---|---|
| ESP8266 NodeMCU | 1 | Main controller |
| Ai-Thinker A9G module | 1 | GPS + GSM |
| SIM card | 1 | GSM communication |
| Push buttons | 2 | SOS triggers |
| Speaker | 1 | Voice calls |
| Electret microphone | 1 | Voice input |
| Li-ion battery | 1 | Portable power |
| TP4056 charger | 1 | Battery charging |
| DC boost converter | 1 (if needed) | Stable voltage |

### Wiring

**ESP8266 ↔ A9G**

| ESP8266 | A9G |
|---|---|
| D1 | TX |
| D2 | RX |
| GND | GND |
| 5V / external supply | VCC |

**Buttons** (other side to GND, internal pull-ups enabled)

| Button | Pin |
|---|---|
| Button 1 (Tracking) | D6 |
| Button 2 (SOS) | D5 |

GSM and GPS antennas connect to the A9G's respective antenna pads; speaker to `SPK+`/`SPK-`; mic to `MIC+`/`MIC-`.

## Software

- Arduino IDE
- ESP8266 board package
- `SoftwareSerial` library (built-in)

## Setup

1. Open `firmware/smart_sos.ino` in the Arduino IDE.
2. Install the ESP8266 board package if you haven't already.
3. **Replace the placeholder in `SOS_NUM`** with your own authorized number (E.164 format, e.g. `+91XXXXXXXXXX`). Never commit a real phone number to a public repo.
4. Select your NodeMCU board and port, then flash.
5. Insert an activated SIM into the A9G and power the device.

## How it works

```
Power ON → Init ESP8266 → Init A9G → Enable GPS → Enable SMS mode → Wait for events
                                                                          │
                          ┌───────────────────────────────────────────────┤
                          ▼                          ▼                    ▼
                  Button 1 (Tracking)         Button 2 (SOS)      Incoming SMS / Call
                  Location every 20s ×6   Get GPS → SMS → Call   Reply location / Auto-answer
```

Location is fetched via `AT+LOCATION=2`, parsed out of the A9G's multi-line response, and formatted into a clickable `http://maps.google.com/maps?q=<lat>,<long>` link before being sent via `AT+CMGS`.

## Known limitations

- `readSerialResponse()` and the SOS call flow use blocking `delay()`/busy-wait loops, so button and message handling pause during those windows. A future revision could move this to a non-blocking state machine.
- GPS requires a clear sky view for a reliable fix; accuracy drops indoors.
- SMS/call reliability depends on GSM network coverage.
- `SoftwareSerial` at 115200 baud on ESP8266 can be unstable; lower baud rates or hardware serial are more robust if your board supports it.

## Roadmap

- [ ] Audio recording via a third button (A9G + microSD)
- [ ] Live GPS streaming to a cloud server over GPRS
- [ ] Companion mobile app for live map tracking
- [ ] Geo-fencing alerts
- [ ] Fall detection via accelerometer (e.g. MPU6050) to auto-trigger SOS
- [ ] Battery level reporting in emergency messages
- [ ] Authenticated remote SMS commands (`SEND LOCATION`, `BATTERY?`, `CALL BACK`, `RECORD AUDIO`)
- [ ] Non-blocking rewrite of serial/call handling

