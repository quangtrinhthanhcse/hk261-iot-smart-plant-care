"""CoreIOT MQTT Gateway Bridge (T15) using paho-mqtt 2.x."""

import json
import time
from typing import Callable
import paho.mqtt.client as mqtt


class CoreIOTGatewayBridge:
    """Syncs local child devices and RPC commands with CoreIOT Gateway MQTT API."""

    def __init__(
        self,
        host: str,
        port: int,
        token: str,
        device_name: str,
        on_rpc: Callable[[str, object], object],
    ):
        self.host = host
        self.port = port
        self.token = token
        self.device_name = device_name
        self.on_rpc = on_rpc
        self.connected = False
        self.client: mqtt.Client | None = None

    def start(self) -> None:
        if not self.token or "YOUR_COREIOT" in self.token:
            print("[CoreIOT] Gateway token not configured; running in local-only mode.")
            return

        client = mqtt.Client(
            mqtt.CallbackAPIVersion.VERSION2,
            client_id=f"SmartPlantGW_{int(time.time())}",
        )
        client.username_pw_set(self.token)
        client.on_connect = self._on_connect
        client.on_disconnect = self._on_disconnect
        client.on_message = self._on_message
        self.client = client

        try:
            client.connect(self.host, self.port, keepalive=60)
            client.loop_start()
        except Exception as exc:
            self.connected = False
            print(f"[CoreIOT] Offline / connection error ({exc}); continuing in local mode.")

    def stop(self) -> None:
        if self.client is not None:
            try:
                self.client.publish(
                    "v1/gateway/disconnect",
                    json.dumps({"device": self.device_name}),
                )
                self.client.loop_stop()
                self.client.disconnect()
            except Exception:
                pass

    def _on_connect(self, client, userdata, flags, reason_code, properties) -> None:
        if reason_code == 0:
            self.connected = True
            print(f"[CoreIOT] Connected to {self.host}:{self.port}")
            client.subscribe("v1/gateway/rpc")
            client.subscribe("v1/gateway/attributes")
            client.publish(
                "v1/gateway/connect",
                json.dumps({"device": self.device_name}),
                qos=1,
            )
        else:
            self.connected = False
            print(f"[CoreIOT] Connect failed: reason_code={reason_code}")

    def _on_disconnect(self, client, userdata, disconnect_flags, reason_code, properties) -> None:
        self.connected = False
        print(f"[CoreIOT] Disconnected (reason_code={reason_code})")

    def _on_message(self, client, userdata, msg) -> None:
        try:
            payload = json.loads(msg.payload.decode("utf-8"))
        except Exception as exc:
            print(f"[CoreIOT] Invalid JSON on {msg.topic}: {exc}")
            return

        if msg.topic == "v1/gateway/rpc":
            device = payload.get("device", self.device_name)
            data = payload.get("data", {})
            req_id = data.get("id")
            method = data.get("method", "")
            params = data.get("params")

            result = self.on_rpc(method, params)
            if req_id is not None:
                reply = {"device": device, "id": req_id, "data": result}
                client.publish("v1/gateway/rpc", json.dumps(reply), qos=1)

    def publish_telemetry(self, values: dict) -> None:
        if not self.connected or self.client is None:
            return
        ts_ms = int(time.time() * 1000)
        payload = {self.device_name: [{"ts": ts_ms, "values": values}]}
        self.client.publish("v1/gateway/telemetry", json.dumps(payload), qos=1)

    def publish_attributes(self, attrs: dict) -> None:
        if not self.connected or self.client is None:
            return
        payload = {self.device_name: attrs}
        self.client.publish("v1/gateway/attributes", json.dumps(payload), qos=1)
