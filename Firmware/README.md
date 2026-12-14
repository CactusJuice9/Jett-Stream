# Jett-Stream firmware

ESP32 firmware for the Jett-Stream that listens to **both** at the same time:

* **Lovense Remote app** (Bluetooth): the Jett-Stream shows up as a Lovense **Edge** (two motors,
  separate) or **Diamo** (one control, both motors). Local control, patterns and Lovense
  long-distance all work through the app.
* **TCode / MultiFunPlayer** (WiFi or USB): `ws://tcode.local/ws` or UDP `tcode.local:8000`, the same
  addresses TCodeESP32 uses, so an existing MultiFunPlayer setup keeps working.

Whichever sends the latest command controls the motors. No switching, rebooting or timers. A setting
(or an optional hardware switch) can lock out one side.

A small web page at **http://tcode.local** shows live status and has every setting.

<img src="../Images/firmware-lovense.png" width="49%" alt="Lovense tab"> <img src="../Images/firmware-tcode.png" width="49%" alt="TCode tab">

> [!NOTE]
> This replaces Khrull's TCodeESP32 on the Jett-Stream. TCodeESP32 can't keep its web page while
> Bluetooth is on (on a classic ESP32), and a vibrator only needs a small part of what it does.
> If you only want TCode, TCodeESP32 is still a great choice (README step 12, option B).

## Install

You need the ESP32 connected with the **bottom** USB-C port (the data port).

### Arduino IDE

1. Boards Manager: install **esp32 by Espressif** (3.x).
2. Library Manager: install **NimBLE-Arduino by h2zero** (2.x).
3. Open `Firmware/JettStream/JettStream.ino`.
4. Tools menu: Board **ESP32 Dev Module**, Partition Scheme **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**.
   > The default partition scheme is too small; the *No OTA* schemes disable updates over WiFi.
5. Upload. If it fails with *"Wrong boot mode"* or *"Failed to connect"*, the board has no automatic
   download mode: hold **BOOT**, tap **EN/RST**, release **BOOT**, then upload again.
   This is only needed for the first install.

### Command line (optional)

`Firmware/tools/jettstream.py` builds and flashes with arduino-cli and talks to the serial console.
It needs Python 3 and `pip install pyserial esptool`.

```
python Firmware/tools/jettstream.py flash --esptool      first install (add --manual if you had to press BOOT)
python Firmware/tools/jettstream.py flash                later updates over USB, no buttons
python Firmware/tools/jettstream.py monitor              watch the log
python Firmware/tools/jettstream.py cmd "!status"        send a console command
```

## First-time setup (WiFi)

1. On a phone or PC, join the WiFi hotspot **Jett-Stream-Setup**, password `jettsetup`.
2. Open **http://192.168.4.1** → **System** tab → enter `ssid` and `pass` (Save each) → **Restart Jett-Stream**.
3. From then on the page is at **http://tcode.local**. If your network can't reach the Jett-Stream
   for 30 seconds, the setup hotspot opens again.

WiFi can also be set over USB: `!set ssid <name>`, `!set pass <password>`, `!reboot`.

## Lovense Remote

1. Lovense Remote → add toy → **Jett-Stream** appears as an **Edge** (or **Diamo**). Connect.
2. Pick the toy on the web page's **Lovense** tab:
   * **Edge**: the app's two controls drive motor 1 and motor 2 separately.
   * **Diamo**: the app's single control drives both motors.
   Switching disconnects the app and restarts. Each toy has its own Bluetooth address, so add it
   in the app once per toy.
3. Tune the feel on the same tab. Each motor has:
   * **Power range** (two handles): power at the lowest and highest app level. The low end skips
     the dead zone where the Jett's motors don't spin (default 47–100 %). 0 always means off.
   * **Scale**: multiplies the app level (0–200 %).
   * **Offset**: adds to the app level while the motor is on (−100 to +100 %). For example, in
     Diamo mode an offset of −20 % on motor 2 keeps it a bit gentler than motor 1.
   * **Kick-start** (both motors): full power briefly when a motor starts from off.

**Toy ID.** The app checks the toy's ID with Lovense's servers and rejects IDs it doesn't know
("Unknown Toy"). The firmware reports `0082059AD3BD`, the public example ID from the
[lovesense-py protocol docs](https://github.com/qdot/lovesense-py/blob/master/docs/protocol.rst).
Every Jett-Stream reports this same ID, so Lovense could block it at any time. If that happens,
set the ID of a Lovense toy you own on the **Lovense** tab (`lvId`).

The firmware reports version `999`, so the app never offers a "firmware update". Never run an app
firmware update on the Jett-Stream.

## MultiFunPlayer / TCode

* Output **WebSocket** `ws://tcode.local/ws`, or **UDP** `tcode.local` port `8000`, or **Serial**
  (115200 baud, USB).
* `V0` → motor 1, `V1` → motor 2. Values are passed through **raw** (0–100 % power). Set the range,
  scale and offset in MultiFunPlayer; the Lovense feel settings don't apply to TCode.
* Supported: `V0`/`V1` with `I` (ramp time, ms) and `S` (speed), `D0`, `D1`, `D2`, `DSTOP`. Other
  axes (`L0`, `R0`, …) are ignored, so multi-axis scripts are fine.

## Web page

* **Lovense**: toy, live motor output, test sliders, feel settings, advanced Lovense settings.
* **TCode (MFP)**: connection addresses, receiving or not, raw output, TCode timeout.
* **System**: source lock, WiFi, hardware (pins, PWM frequency, motor swap), firmware upload, restart.

The page opens on **TCode**, or on **Lovense** when the app is connected.

**Firmware updates over WiFi:** System tab → upload `JettStream.ino.bin` (Arduino IDE:
Sketch → Export Compiled Binary). About 15 seconds; settings are kept.

> [!WARNING]
> The web page has no password. Anyone on your WiFi network can open it. Don't use it on
> networks you don't trust.

## Optional source switch

A switch between any free GPIO and **GND**, with `switchPin` set to that GPIO (System tab):
closed = Lovense only, open = TCode only. Without a switch (`switchPin` = −1), both are active, and
the `source` setting can lock one side instead.

## Settings

All settings are on the web page and over USB (`!get`, `!set <key> <value>`). They are kept across
updates.

| Key | Default | |
|---|---|---|
| `toy` | 0 | 0 Edge, 1 Diamo |
| `m1Min` `m1Max` `m2Min` `m2Max` | 47 / 100 | Lovense: power range per motor, % |
| `m1Scale` `m2Scale` | 100 | Lovense: level multiplier, % |
| `m1Offset` `m2Offset` | 0 | Lovense: level offset, % |
| `kickMs` | 0 | Lovense: kick-start, ms |
| `source` | 0 | 0 both, 1 Lovense only, 2 TCode only |
| `switchPin` | −1 | optional source switch GPIO |
| `tcTimeout` | 0 | stop TCode motors after this many ms of silence (0 = never) |
| `ble` / `wifi` | 1 / 1 | turn Lovense Bluetooth / WiFi off entirely |
| `m1Pin` `m2Pin` | 18 / 19 | motor GPIOs (H-bridge IN2 / IN4) |
| `pwmFreq` | 8000 | PWM frequency, Hz |
| `swap` | 0 | swap motor 1 and 2 |
| `lvName` | Jett-Stream | Bluetooth name |
| `lvFw` | 999 | firmware number reported to the app |
| `lvId` | 0082059AD3BD | toy ID reported to the app (`-` = the ESP32's own address) |
| `ssid` `pass` | | WiFi |
| `hostname` | tcode | http://tcode.local |
| `udpPort` | 8000 | TCode UDP port |
| `apPass` | jettsetup | setup hotspot password |
| `debug` | 1 | serial log level 0–2 |
| `led` | 2 | status LED (slow blink: waiting · solid: app/TCode connected · flicker: motors running) |

## USB console

115200 baud. `!help` lists everything: `!status`, `!get`, `!set`, `!defaults`, `!m <1|2> <0-100>`
(test a motor), `!stop`, `!lv <cmds>` (pretend to be the app), `!lvlog` (recent app traffic),
`!parts`, `!reboot`. Any other line is treated as TCode (`V05`, `DSTOP`, …).

## Troubleshooting

| Problem | Fix |
|---|---|
| "Unknown Toy" in the Lovense app | The toy ID was rejected: set your own Lovense toy's ID (`lvId`), restart. |
| App shows the old toy's controls after switching | Remove the old toy in the app; each toy has its own Bluetooth address. |
| MultiFunPlayer: *"status code 200 when 101 was expected"* | Old firmware without WebSocket support: update. |
| `tcode.local` doesn't open | Use the IP address from `!status` (USB) or your router. Some Android phones don't support `.local`. |
| Motor doesn't start at low levels (Lovense) | Raise the low end of its power range, or add kick-start. |
| Motor doesn't start at low levels (TCode) | Set the range in MultiFunPlayer (TCode is raw). |

## Credits

Lovense protocol details: [buttplug.io](https://github.com/buttplugio/buttplug) (device list, type codes),
[lovesense-py](https://github.com/qdot/lovesense-py) (protocol notes, example ID). TCode:
[Tempest](https://patreon.com/tempestvr). The idea of TCode over WebSocket at `tcode.local` and the
8 kHz vibe PWM come from Khrull's [TCodeESP32](https://github.com/jcfain/TCodeESP32).
Not affiliated with Lovense or Hot Octopuss.

-CactusJuice
