"""Mock YoloUNO publisher for testing PC Gateway & CoreIOT without hardware."""

import random
import time
import requests

GATEWAY_URL = "http://127.0.0.1:5000/api/telemetry"


def main() -> None:
    print(f"Sending mock YoloUNO telemetry to {GATEWAY_URL} every 3s...")
    while True:
        payload = {
            "device": "Nursery_Zone_01",
            "temperature": round(random.uniform(24.0, 36.0), 1),
            "humidity": round(random.uniform(50.0, 85.0), 1),
            "soil_moisture": random.randint(20, 80),
            "light": random.randint(200, 3500), # Change low value to 200 (from 500) so LOW_LIGHT status can be hit
            "pump": False,
            "fan": False,
            "led": False,
        }
        try:
            resp = requests.post(GATEWAY_URL, json=payload, timeout=3)
            print("Sent:", payload, "| Gateway reply:", resp.json())
        except Exception as exc:
            print("Gateway unreachable:", exc)
        time.sleep(3)


if __name__ == "__main__":
    main()
