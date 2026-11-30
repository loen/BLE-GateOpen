# BLE-GateOpen

[![Build](https://github.com/loen/BLE-GateOpen/actions/workflows/build.yml/badge.svg)](https://github.com/loen/BLE-GateOpen/actions/workflows/build.yml)

Hands-free gate opener. BLE beacons are mounted at the entrance gate, and an
ESP32-C3 sits in the car. When the car gets close enough to a beacon, the ESP32
"presses" the button of the original gate remote through a PC817 optocoupler,
and the gate opens. No changes to the gate controller are needed.

![Full kit: two BLE beacons, the ESP32-C3 board and the gate remote](docs/full-kit.jpg)

*The full kit: two BLE beacons (left), the ESP32-C3 + PC817 board, and the gate
remote with wires soldered to its button.*

## How it works

```mermaid
flowchart LR
    subgraph Gate["At the gate"]
        B1["BLE beacon 1"]
        B2["BLE beacon 2"]
        RX["Gate controller<br/>(radio receiver)"]
    end

    subgraph Car["In the car"]
        ESP["ESP32-C3 SuperMini<br/>BLE scanner"]
        OPTO["PC817<br/>optocoupler"]
        REM["Original gate remote"]
    end

    B1 -. "BLE advertising" .-> ESP
    B2 -. "BLE advertising" .-> ESP
    ESP -- "GPIO 10 pulse (350 ms)" --> OPTO
    OPTO -- "shorts the button" --> REM
    REM -. "radio code" .-> RX
```

Two beacons are supported (`TAG_MAC_1`, `TAG_MAC_2`), so either of them can
trigger the gate. Both share one cooldown, so seeing both at once opens the gate
only once.

## Hardware

| Part | Notes |
|---|---|
| ESP32-C3 SuperMini | Any ESP32 with BLE works, but pins below are for the C3 SuperMini |
| PC817 optocoupler | Use the through-hole (DIP-4) version on a breadboard. The SMD version doesn't make reliable contact there |
| Resistor 100–150 Ω | In series with the PC817 LED |
| Gate remote | Wires soldered to the pads of the button you want to press |
| 2× BLE beacon | Any beacon with a fixed MAC address |
| USB-C power | Car USB socket, ideally switched by the ignition |

## Wiring

![Wiring diagram](docs/wiring.svg)

<img src="docs/board-closeup.jpg" alt="Soldered board: ESP32-C3 SuperMini, PC817 and resistor on a perfboard" width="560">

*The assembled board: ESP32-C3 SuperMini, series resistor and PC817 on a
perfboard. The red and brown wires go to the remote's button.*

| From | To |
|---|---|
| ESP32 GPIO 10 | resistor 100–150 Ω → PC817 pin 1 (dot) |
| ESP32 G | PC817 pin 2 |
| PC817 pin 4 (collector) | remote button pad with the higher voltage (+) |
| PC817 pin 3 (emitter) | other remote button pad (−) |

- **Don't connect the ESP32 ground to the remote.** The optocoupler is the only
  link between the two circuits.
- **Polarity on the output matters.** The phototransistor conducts only from
  pin 4 to pin 3. If the remote LED doesn't light, swap the two remote wires.
- Keep the wires to the remote short and away from its PCB antenna.
- Don't use GPIO 2, 8 or 9 for the remote: they are strapping pins on the C3.

## Configuration

Settings live in `include/config.h`, which is ignored by git so your beacon
addresses stay private. Create it from the template:

```bash
cp include/config.example.h include/config.h
```

| Setting | Default | Meaning |
|---|---|---|
| `TAG_MAC_1`, `TAG_MAC_2` | – | MAC addresses of your beacons |
| `RSSI_MIN` | `-85` | Weaker signals are ignored. Closer to 0 = the car must be nearer |
| `PIN_PILOT` | `10` | GPIO driving the PC817 |
| `PULSE_MS` | `350` | How long the button is held. Long presses can make rolling-code remotes send a frame the gate rejects |
| `COOLDOWN_MS` | `4000` | Minimum pause between presses |
| `DEBUG_ALL` | `false` | Print every nearby BLE device (useful to find beacon MACs) |
| `TEST_PILOT_ON` | `false` | Keep the PC817 permanently on and skip BLE, for multimeter checks |

### Tuning `RSSI_MIN`

1. Set `RSSI_MIN` to `-100` and open the serial monitor in the car.
2. Drive slowly towards the gate a few times and note the RSSI at the spot where
   the gate should start opening.
3. Set `RSSI_MIN` 3–5 dB below that value.

The car body weakens the signal by roughly 10–15 dB, so always tune with the
ESP32 inside the car.

## Build and upload

The project uses [PlatformIO](https://platformio.org/) with
[pioarduino](https://github.com/pioarduino/platform-espressif32), the community
fork of the Espressif platform with Arduino core 3.x. In VS Code, install the
**pioarduino IDE** extension (and disable the official PlatformIO IDE one).

```bash
pio run                 # build
pio run -t upload       # upload
pio device monitor      # serial monitor (115200 baud)
```

If the upload fails, put the board in download mode: hold **BOOT**, tap
**RST**, release **BOOT**, then upload again.

Expected serial output:

```
Starting BLE scan...
Alive, scanning... (uptime: 5 s)
Tag 1 seen, RSSI: -71
>>> Opening gate
```

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| No serial output | `ARDUINO_USB_CDC_ON_BOOT` missing, or the board is not running |
| Remote LED lights, gate doesn't open | Pulse too long (`PULSE_MS`), poor contact of the PC817, or weak remote battery |
| Remote LED never lights | Remote wires swapped on pins 3/4, wrong GPIO, or short between PC817 pins 1 and 2 |
| ~1.2 V between PC817 pins 1 and 2 when on | Normal: the internal LED is conducting |
| < 0.3 V between pins 4 and 3 when on | Normal: the phototransistor is conducting |
| Gate keeps being triggered while parked | The beacon is in range and the ESP32 is powered. Power it from the ignition or raise `COOLDOWN_MS` |
