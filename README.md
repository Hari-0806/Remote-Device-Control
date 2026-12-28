# Remote Device Control Dashboard (ESP32 + Wokwi + VS Code)

This project simulates three appliances using LEDs:
- Light: red LED on ESP32 GPIO 18
- Fan: blue LED on ESP32 GPIO 19
- Water pump: green LED on ESP32 GPIO 21

The ESP32 hosts an HTTP dashboard. The browser sends commands to the ESP32, and the ESP32 returns the GPIO output levels as confirmed states.

## Files

- `RemoteDeviceControl.ino` — ESP32 firmware and embedded HTML/CSS/JavaScript dashboard
- `diagram.json` — Wokwi circuit diagram
- `wokwi.toml` — Wokwi firmware and port-forwarding configuration

## Wiring

For each LED:
1. ESP32 GPIO pin -> 220 ohm resistor -> LED anode (A / long leg)
2. LED cathode (C / short leg) -> ESP32 GND

| Device | LED colour | ESP32 pin |
|---|---|---|
| Light | Red | GPIO 18 |
| Fan | Blue | GPIO 19 |
| Pump | Green | GPIO 21 |

## Build in VS Code

### 1. Install software
1. Install Visual Studio Code: https://code.visualstudio.com/
2. Install the Wokwi Simulator extension: https://marketplace.visualstudio.com/items?itemName=Wokwi.wokwi-vscode
3. Install Arduino CLI: https://arduino.github.io/arduino-cli/latest/installation/
4. Install the ESP32 Arduino core.

### 2. Open the project
1. Extract this ZIP.
2. In VS Code, choose **File -> Open Folder**.
3. Select the extracted `RemoteDeviceControl` folder.

### 3. Install the ESP32 core
Open **Terminal -> New Terminal**, then run:

```bash
arduino-cli config init
arduino-cli core update-index
arduino-cli core install esp32:esp32
```

If Arduino CLI is already configured, you can skip `arduino-cli config init`.

### 4. Compile the sketch
Run this command from the folder containing `RemoteDeviceControl.ino`:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir build .
```

The output should include:
- `build/RemoteDeviceControl.ino.bin`
- `build/RemoteDeviceControl.ino.elf`

These are the firmware files referenced by `wokwi.toml`.

### 5. Configure Wokwi
1. Sign in to Wokwi from VS Code when prompted.
2. If required by the extension, request/activate a Wokwi license using the command palette.
3. Start the simulator with **Ctrl+Shift+P -> Wokwi: Start Simulator**.

### 6. Open the browser dashboard
This project forwards host port `8180` to port `80` on the simulated ESP32. Open:

`http://localhost:8180`

**Gateway requirement:** Browser access to a server running inside the simulator requires the Wokwi Private IoT Gateway. The standard public gateway does not provide this inbound connection. If you do not have Private IoT Gateway access, the circuit and firmware can still be simulated, but this local browser dashboard route will not be reachable. Check current Wokwi documentation and your account's gateway access.

## Test checklist

1. Start simulation and open the Serial Monitor at 115200 baud.
2. Confirm that Wi-Fi connects to `Wokwi-GUEST`.
3. Open `http://localhost:8180`.
4. Turn Light ON: red LED should glow and dashboard should show ON.
5. Turn Fan ON: blue LED should glow and dashboard should show ON.
6. Turn Pump ON: green LED should glow and dashboard should show ON.
7. Turn each OFF and confirm its LED turns off.
8. Refresh the dashboard; it should reload the states reported by the ESP32.

## HTTP API

- `GET /` — serves the dashboard page
- `GET /api/state` — returns actual GPIO output states
- `POST /api/set?device=light&state=1` — turns the light on
- `POST /api/set?device=fan&state=0` — turns the fan off
- `POST /api/set?device=pump&state=1` — turns the pump on

Example state response:

```json
{"light":1,"fan":0,"pump":1}
```

## Notes and limitations

- The LEDs represent appliances only; they are not real fan or pump loads.
- Never connect a real fan, pump, or mains-powered light directly to an ESP32 GPIO.
- For physical appliances, use an appropriately rated relay/driver, isolated power design, correct protection, and safe mains wiring.
- The dashboard is intended for a trusted local simulation network. Do not expose this unauthenticated HTTP server directly to the public internet.
