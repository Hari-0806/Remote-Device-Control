#include <WiFi.h>
#include <WebServer.h>

// Wokwi's simulated Wi-Fi network
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// ESP32 GPIO connections
constexpr uint8_t LIGHT_PIN = 18;
constexpr uint8_t FAN_PIN   = 19;
constexpr uint8_t PUMP_PIN  = 21;

WebServer server(80);

const char DASHBOARD[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Remote Device Control</title>
  <style>
    * { box-sizing: border-box; }
    body {
      margin: 0; padding: 28px 16px; min-height: 100vh;
      font-family: Arial, sans-serif; color: #f8fafc;
      background: #0f172a;
    }
    main { width: min(100%, 520px); margin: auto; }
    h1 { margin-bottom: 8px; color: #38bdf8; text-align: center; }
    .subtitle, #connection { text-align: center; color: #cbd5e1; }
    #connection { margin: 18px 0; color: #facc15; }
    .device {
      display: flex; align-items: center; gap: 14px;
      margin: 14px 0; padding: 20px;
      background: #1e293b; border: 1px solid #334155;
      border-radius: 16px;
    }
    .symbol { width: 42px; font-size: 28px; text-align: center; }
    .details { flex: 1; }
    .details h2 { margin: 0 0 8px; font-size: 19px; }
    .status { margin: 0; color: #f87171; font-size: 14px; }
    .status.on { color: #4ade80; }
    .switch { position: relative; width: 62px; height: 34px; flex: 0 0 auto; }
    .switch input { width: 0; height: 0; opacity: 0; }
    .slider {
      position: absolute; inset: 0; cursor: pointer;
      border-radius: 34px; background: #64748b; transition: .2s;
    }
    .slider:before {
      content: ""; position: absolute; left: 4px; bottom: 4px;
      width: 26px; height: 26px; border-radius: 50%;
      background: white; transition: .2s;
    }
    input:checked + .slider { background: #16a34a; }
    input:checked + .slider:before { transform: translateX(28px); }
    input:disabled + .slider { cursor: wait; opacity: .65; }
    footer { margin-top: 24px; color: #94a3b8; text-align: center; font-size: 13px; }
  </style>
</head>
<body>
<main>
  <h1>REMOTE DEVICE CONTROL</h1>
  <p class="subtitle">ESP32 Smart Control Dashboard</p>
  <p id="connection">Connecting to ESP32...</p>

  <section class="device">
    <div class="symbol">??</div>
    <div class="details">
      <h2>Light</h2>
      <p class="status" id="lightStatus">OFF</p>
    </div>
    <label class="switch" aria-label="Toggle light">
      <input id="light" type="checkbox" onchange="controlDevice('light', this)">
      <span class="slider"></span>
    </label>
  </section>

  <section class="device">
    <div class="symbol">??</div>
    <div class="details">
      <h2>Fan</h2>
      <p class="status" id="fanStatus">OFF</p>
    </div>
    <label class="switch" aria-label="Toggle fan">
      <input id="fan" type="checkbox" onchange="controlDevice('fan', this)">
      <span class="slider"></span>
    </label>
  </section>

  <section class="device">
    <div class="symbol">??</div>
    <div class="details">
      <h2>Water Pump</h2>
      <p class="status" id="pumpStatus">OFF</p>
    </div>
    <label class="switch" aria-label="Toggle water pump">
      <input id="pump" type="checkbox" onchange="controlDevice('pump', this)">
      <span class="slider"></span>
    </label>
  </section>

  <footer>ESP32 · Wi-Fi · HTTP</footer>
</main>

<script>
  let requestInProgress = false;

  function applyConfirmedStates(data) {
    for (const name of ["light", "fan", "pump"]) {
      const isOn = Number(data[name]) === 1 || data[name] === true;
      document.getElementById(name).checked = isOn;
      const status = document.getElementById(name + "Status");
      status.textContent = isOn ? "ON" : "OFF";
      status.classList.toggle("on", isOn);
    }
    document.getElementById("connection").textContent =
      "ESP32 connected · device states confirmed";
  }

  async function refreshStates() {
    try {
      const response = await fetch("/api/state", { cache: "no-store" });
      if (!response.ok) throw new Error("State request failed");
      applyConfirmedStates(await response.json());
    } catch (error) {
      document.getElementById("connection").textContent =
        "ESP32 not reachable · checking connection...";
    }
  }

  async function controlDevice(device, checkbox) {
    if (requestInProgress) return;
    requestInProgress = true;
    checkbox.disabled = true;

    const requestedState = checkbox.checked ? 1 : 0;
    try {
      const url = `/api/set?device=${encodeURIComponent(device)}&state=${requestedState}`;
      const response = await fetch(url, { method: "POST", cache: "no-store" });
      if (!response.ok) throw new Error("Command rejected");
      // Update UI only from the ESP32's returned GPIO readings.
      applyConfirmedStates(await response.json());
    } catch (error) {
      await refreshStates();
      alert("Could not confirm the command. Check the ESP32 simulation and gateway.");
    } finally {
      checkbox.disabled = false;
      requestInProgress = false;
    }
  }

  refreshStates();
  setInterval(refreshStates, 2000);
</script>
</body>
</html>
)HTML";

// Return the actual GPIO output levels, rather than trusting the browser's request.
void sendDeviceStates() {
  String json = "{";
  json += "\"light\":" + String(digitalRead(LIGHT_PIN));
  json += ",\"fan\":" + String(digitalRead(FAN_PIN));
  json += ",\"pump\":" + String(digitalRead(PUMP_PIN));
  json += "}";
  server.send(200, "application/json", json);
}

void handleSetDevice() {
  if (!server.hasArg("device") || !server.hasArg("state")) {
    server.send(400, "text/plain", "Missing device or state");
    return;
  }

  const String device = server.arg("device");
  const String stateText = server.arg("state");

  if (stateText != "0" && stateText != "1") {
    server.send(400, "text/plain", "State must be 0 or 1");
    return;
  }

  const uint8_t level = stateText == "1" ? HIGH : LOW;
  uint8_t pin = 0;

  if (device == "light") {
    pin = LIGHT_PIN;
  } else if (device == "fan") {
    pin = FAN_PIN;
  } else if (device == "pump") {
    pin = PUMP_PIN;
  } else {
    server.send(400, "text/plain", "Unknown device");
    return;
  }

  digitalWrite(pin, level);
  sendDeviceStates();
}

void setup() {
  Serial.begin(115200);

  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(PUMP_PIN, OUTPUT);

  digitalWrite(LIGHT_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);
  digitalWrite(PUMP_PIN, LOW);

  Serial.println();
  Serial.println("Remote Device Control - ESP32");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);

  Serial.print("Connecting to Wokwi-GUEST");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi connected");
  Serial.print("ESP32 IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html; charset=utf-8", DASHBOARD);
  });

  server.on("/api/state", HTTP_GET, []() {
    sendDeviceStates();
  });

  server.on("/api/set", HTTP_POST, handleSetDevice);

  server.begin();
  Serial.println("HTTP server started on port 80");
}

void loop() {
  server.handleClient();
}

