"""PC IoT Gateway Server (T08, T09, T10, T15) for Smart Plant Care."""

from pathlib import Path
import threading
import time
import yaml
from flask import Flask, jsonify, render_template, request

from ai_engine import NurseryAIEngine
from coreiot_bridge import CoreIOTGatewayBridge

BASE_DIR = Path(__file__).resolve().parent


def load_config() -> dict:
    cfg_path = BASE_DIR / "config.yaml"
    if not cfg_path.is_file():
        cfg_path = BASE_DIR / "config.example.yaml"
    with cfg_path.open("r", encoding="utf-8") as f:
        return yaml.safe_load(f)


config = load_config()
DEVICE_NAME = config.get("device_name", "Nursery_Zone_01")
MODEL_PATH = (BASE_DIR / config.get("ai", {}).get("model_path", "../ai/models/nursery_rf.joblib")).resolve()

state_lock = threading.Lock()
state = {
    "device": DEVICE_NAME,
    "temperature": 0.0,
    "humidity": 0.0,
    "soil_moisture": 0,
    "light": 0,
    "pump": False,
    "fan": False,
    "led": False,
    "auto_mode": True,
    "ai_status": "INIT",
    "last_seen": None,
}


def handle_coreiot_rpc(method: str, params) -> object:
    with state_lock:
        if method == "setPump":
            state["auto_mode"] = False
            state["pump"] = bool(params)
            res = state["pump"]
        elif method == "setFan":
            state["auto_mode"] = False
            state["fan"] = bool(params)
            res = state["fan"]
        elif method == "setLed":
            state["auto_mode"] = False
            state["led"] = bool(params)
            res = state["led"]
        elif method == "setAutoMode":
            state["auto_mode"] = bool(params)
            res = state["auto_mode"]
        elif method == "getState":
            res = {
                "pump": state["pump"],
                "fan": state["fan"],
                "led": state["led"],
                "auto_mode": state["auto_mode"],
            }

        # Per-switch getters for CoreIoT switch widgets. A switch's "get value" RPC
        # needs a single true/false; getState returns a dict, so the widget couldn't
        # use it and always reset to 0 on dashboard reload.
        
        # Known limit: the switch widgets query the gateway only when the dashboard loads, 
        # so they show the right state after a reload but don't update live
        elif method == "getPump":
            res = state["pump"]
        elif method == "getFan":
            res = state["fan"]
        elif method == "getLed":
            res = state["led"]
        elif method == "getAutoMode":
            res = state["auto_mode"]

        else:
            res = {"error": f"Unknown method {method}"}
        attrs = {
            "pump_state": state["pump"],
            "fan_state": state["fan"],
            "led_state": state["led"],
            "auto_mode": state["auto_mode"],
        }

    bridge.publish_attributes(attrs)
    print(f"[RPC] {method}({params}) -> {res}")
    return res


ai_engine = NurseryAIEngine(MODEL_PATH)
coreiot_cfg = config.get("coreiot", {})
bridge = CoreIOTGatewayBridge(
    host=coreiot_cfg.get("host", "app.coreiot.io"),
    port=int(coreiot_cfg.get("port", 1883)),
    token=coreiot_cfg.get("gateway_token", ""),
    device_name=DEVICE_NAME,
    on_rpc=handle_coreiot_rpc,
)

app = Flask(__name__, template_folder=str(BASE_DIR / "templates"))


@app.route("/", methods=["GET"])
def index():
    return render_template("index.html")


@app.route("/api/state", methods=["GET"])
def api_state():
    with state_lock:
        snapshot = dict(state)
    snapshot["coreiot_connected"] = bridge.connected
    return jsonify(snapshot)


@app.route("/api/control", methods=["POST"])
def api_control():
    data = request.get_json(silent=True) or {}
    with state_lock:
        if "auto_mode" in data:
            state["auto_mode"] = bool(data["auto_mode"])
        if "pump" in data:
            state["auto_mode"] = False
            state["pump"] = bool(data["pump"])
        if "fan" in data:
            state["auto_mode"] = False
            state["fan"] = bool(data["fan"])
        if "led" in data:
            state["auto_mode"] = False
            state["led"] = bool(data["led"])

        attrs = {
            "pump_state": state["pump"],
            "fan_state": state["fan"],
            "led_state": state["led"],
            "auto_mode": state["auto_mode"],
        }
        snapshot = dict(state)

    bridge.publish_attributes(attrs)
    snapshot["coreiot_connected"] = bridge.connected
    return jsonify(snapshot)


@app.route("/api/telemetry", methods=["POST"])
def api_telemetry():
    data = request.get_json(silent=True) or {}
    temp = float(data.get("temperature", 0.0))
    humi = float(data.get("humidity", 0.0))
    soil = int(data.get("soil_moisture", 0))
    light = int(data.get("light", 0))
    manual_override = bool(data.get("manual_override", False))

    ai_status, rec = ai_engine.predict(temp, humi, soil, light)

    attrs_to_publish = None
    with state_lock:
        state["device"] = data.get("device", DEVICE_NAME)
        state["temperature"] = temp
        state["humidity"] = humi
        state["soil_moisture"] = soil
        state["light"] = light
        state["ai_status"] = ai_status
        state["last_seen"] = time.strftime("%H:%M:%S")

        if manual_override:
            if "auto_mode" in data:
                state["auto_mode"] = bool(data["auto_mode"])
            if "pump" in data:
                state["pump"] = bool(data["pump"])
            if "fan" in data:
                state["fan"] = bool(data["fan"])
            if "led" in data:
                state["led"] = bool(data["led"])
            attrs_to_publish = {
                "pump_state": state["pump"],
                "fan_state": state["fan"],
                "led_state": state["led"],
                "auto_mode": state["auto_mode"],
            }

        # Snapshot actuator state before the AI recommendation is applied. If auto mode
        # changed anything, publish the attributes (pump_state, fan_state, ...) so CoreIoT
        # stays in sync. Before, attributes were published only on manual actions or RPC.
        prev = (state["pump"], state["fan"], state["led"], state["auto_mode"])
        if state["auto_mode"]:
            state["pump"] = rec["pump"]
            state["fan"] = rec["fan"]
            state["led"] = rec["led"]
        if (state["pump"], state["fan"], state["led"], state["auto_mode"]) != prev:
            attrs_to_publish = {
                "pump_state": state["pump"],
                "fan_state": state["fan"],
                "led_state": state["led"],
                "auto_mode": state["auto_mode"],
            }

        response_cmd = {
            "auto_mode": state["auto_mode"],
            "pump": state["pump"],
            "fan": state["fan"],
            "led": state["led"],
            "ai_status": state["ai_status"],
        }
        telemetry_payload = {
            "temperature": temp,
            "humidity": humi,
            "soil_moisture": soil,
            "light": light,
            "pump": state["pump"],
            "fan": state["fan"],
            "led": state["led"],
            "auto_mode": state["auto_mode"],
            "ai_status": ai_status,
        }

    if attrs_to_publish is not None:
        bridge.publish_attributes(attrs_to_publish)
    bridge.publish_telemetry(telemetry_payload)
    return jsonify(response_cmd)


if __name__ == "__main__":
    bridge.start()
    srv_cfg = config.get("server", {})
    try:
        app.run(
            host=srv_cfg.get("host", "0.0.0.0"),
            port=int(srv_cfg.get("port", 5000)),
            debug=False,
        )
    finally:
        bridge.stop()
