#include "local_webserver.h"
#include "state.h"
#include <WebServer.h>
#include <ArduinoJson.h>

static WebServer server(80);

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>YoloUNO Local Control (T07)</title>
  <style>
    body { font-family: Arial, sans-serif; background: #eef5f0; color: #1f2937; margin: 0; padding: 20px; }
    .card { max-width: 460px; margin: 0 auto; background: #fff; border-radius: 14px; padding: 20px; box-shadow: 0 4px 16px rgba(0,0,0,0.08); }
    h2 { margin-top: 0; color: #15803d; }
    .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 16px 0; }
    .box { background: #f8fafc; border: 1px solid #e2e8f0; border-radius: 10px; padding: 12px; }
    .label { font-size: 12px; color: #64748b; }
    .val { font-size: 20px; font-weight: bold; margin-top: 4px; }
    .controls { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-top: 12px; }
    button { padding: 12px; border: none; border-radius: 8px; font-weight: bold; cursor: pointer; background: #e2e8f0; }
    button.on { background: #16a34a; color: #fff; }
    .meta { font-size: 13px; color: #475569; margin-top: 10px; }
  </style>
</head>
<body>
  <div class="card">
    <h2>YoloUNO Local Dashboard (T07)</h2>
    <div class="meta">AI Status: <strong id="ai_status">--</strong> | Gateway: <strong id="gw">--</strong></div>
    <div class="grid">
      <div class="box"><div class="label">Nhiệt độ</div><div class="val" id="temp">-- °C</div></div>
      <div class="box"><div class="label">Độ ẩm KK</div><div class="val" id="humi">-- %</div></div>
      <div class="box"><div class="label">Độ ẩm đất</div><div class="val" id="soil">-- %</div></div>
      <div class="box"><div class="label">Ánh sáng</div><div class="val" id="light">--</div></div>
    </div>
    <div class="controls">
      <button id="btn_auto" onclick="toggle('auto_mode')">Auto: --</button>
      <button id="btn_pump" onclick="toggle('pump')">Bơm: --</button>
      <button id="btn_fan"  onclick="toggle('fan')">Quạt: --</button>
      <button id="btn_led"  onclick="toggle('led')">Đèn: --</button>
    </div>
  </div>
  <script>
    let current = { auto_mode: true, pump: false, fan: false, led: false };
    async function refresh() {
      try {
        const res = await fetch('/api/state');
        const d = await res.json();
        current = d;
        document.getElementById('temp').textContent = d.temperature.toFixed(1) + ' °C';
        document.getElementById('humi').textContent = d.humidity.toFixed(1) + ' %';
        document.getElementById('soil').textContent = d.soil_moisture + ' %';
        document.getElementById('light').textContent = d.light;
        document.getElementById('ai_status').textContent = d.ai_status;
        document.getElementById('gw').textContent = d.gateway_connected ? 'ONLINE' : 'LOCAL ONLY';
        setBtn('btn_auto', 'Auto', d.auto_mode);
        setBtn('btn_pump', 'Bơm', d.pump);
        setBtn('btn_fan', 'Quạt', d.fan);
        setBtn('btn_led', 'Đèn', d.led);
      } catch (e) {}
    }
    function setBtn(id, name, val) {
      const el = document.getElementById(id);
      el.textContent = name + ': ' + (val ? 'ON' : 'OFF');
      el.className = val ? 'on' : '';
    }
    async function toggle(key) {
      const next = !current[key];
      await fetch('/api/control', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ [key]: next })
      });
      refresh();
    }
    refresh();
    setInterval(refresh, 1000);
  </script>
</body>
</html>
)rawliteral";

static String stateToJson() {
    NurseryState snap{};
    if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        snap = g_state;
        xSemaphoreGive(g_state_mutex);
    }
    JsonDocument doc;
    doc["temperature"] = snap.temperature;
    doc["humidity"] = snap.humidity;
    doc["soil_moisture"] = snap.soil_moisture;
    doc["light"] = snap.light;
    doc["pump"] = snap.pump;
    doc["fan"] = snap.fan;
    doc["led"] = snap.led;
    doc["auto_mode"] = snap.auto_mode;
    doc["ai_status"] = snap.ai_status;
    doc["gateway_connected"] = snap.gateway_connected;

    String out;
    serializeJson(doc, out);
    return out;
}

static void handleRoot() {
    server.send_P(200, "text/html", INDEX_HTML);
}

static void handleGetState() {
    server.send(200, "application/json", stateToJson());
}

static void handleControl() {
    JsonDocument doc;
    if (server.hasArg("plain") && server.arg("plain").length() > 0) {
        deserializeJson(doc, server.arg("plain"));
    }

    if (xSemaphoreTake(g_state_mutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        bool changed = false;
        bool actuatorChanged = false;

        if (doc["auto_mode"].is<bool>()) { g_state.auto_mode = doc["auto_mode"].as<bool>(); changed = true; }
        if (doc["pump"].is<bool>())      { g_state.pump = doc["pump"].as<bool>(); actuatorChanged = true; }
        if (doc["fan"].is<bool>())       { g_state.fan = doc["fan"].as<bool>(); actuatorChanged = true; }
        if (doc["led"].is<bool>())       { g_state.led = doc["led"].as<bool>(); actuatorChanged = true; }

        if (server.hasArg("auto_mode")) { g_state.auto_mode = (server.arg("auto_mode") == "1" || server.arg("auto_mode") == "true"); changed = true; }
        if (server.hasArg("pump"))      { g_state.pump = (server.arg("pump") == "1" || server.arg("pump") == "true"); actuatorChanged = true; }
        if (server.hasArg("fan"))       { g_state.fan = (server.arg("fan") == "1" || server.arg("fan") == "true"); actuatorChanged = true; }
        if (server.hasArg("led"))       { g_state.led = (server.arg("led") == "1" || server.arg("led") == "true"); actuatorChanged = true; }

        if (actuatorChanged) {
            // Manual control from T07 disables auto_mode so Gateway will not override it
            g_state.auto_mode = false;
            changed = true;
        }
        if (changed) {
            g_state.local_seq++;
        }

        xSemaphoreGive(g_state_mutex);
    }
    server.send(200, "application/json", stateToJson());
}

void local_webserver_init() {
    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/state", HTTP_GET, handleGetState);
    server.on("/api/control", HTTP_POST, handleControl);
    server.begin();
    Serial.println("[WebServer] Local HTTP server started on port 80");
}

void task_webserver(void *pvParameters) {
    (void)pvParameters;
    local_webserver_init();

    while (1) {
        server.handleClient();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
