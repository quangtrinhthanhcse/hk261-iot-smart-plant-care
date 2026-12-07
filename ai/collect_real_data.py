import argparse
import csv
import time
from pathlib import Path

import requests

AI_DIR = Path(__file__).resolve().parent
DEFAULT_OUT = AI_DIR / "dataset" / "real_telemetry.csv"
DEFAULT_URL = "http://127.0.0.1:5000/api/state"

LABEL_MENU = {
    "1": "OPTIMAL",
    "2": "NEED_WATER",
    "3": "LOW_LIGHT",
    "4": "HEAT_STRESS",
}
FIELDNAMES = ["temperature", "humidity", "soil_moisture", "light", "label"]


def fetch_state(url: str) -> dict:
    """Fetch current telemetry state from the local PC Gateway."""
    resp = requests.get(url, timeout=3)
    resp.raise_for_status()
    return resp.json()


def choose_label() -> str | None:
    """Ask the user which ground-truth label is being recorded."""
    print("\nChon nhan cho dot thu mau:")
    for key, name in LABEL_MENU.items():
        print(f"  {key}. {name}")
    print("  0. Lay theo ai_status tu Gateway")

    choice = input("Nhap lua chon (0-4) [mac dinh 1]: ").strip() or "1"
    if choice == "0":
        return None
    if choice in LABEL_MENU:
        return LABEL_MENU[choice]
    print("Lua chon khong hop le, mac dinh dung OPTIMAL.")
    return "OPTIMAL"


def collect_samples(url: str, out_path: Path, label: str | None, count: int, interval: float) -> int:
    """Poll Gateway state and append real sensor rows to a CSV dataset."""
    out_path.parent.mkdir(parents=True, exist_ok=True)
    write_header = not out_path.is_file() or out_path.stat().st_size == 0

    saved = 0
    with out_path.open("a", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=FIELDNAMES)
        if write_header:
            writer.writeheader()

        for idx in range(1, count + 1):
            data = fetch_state(url)
            row_label = label if label is not None else str(data.get("ai_status", "OPTIMAL"))
            row = {
                "temperature": round(float(data.get("temperature", 0.0)), 1),
                "humidity": round(float(data.get("humidity", 0.0)), 1),
                "soil_moisture": int(data.get("soil_moisture", 0)),
                "light": int(data.get("light", 0)),
                "label": row_label,
            }
            writer.writerow(row)
            f.flush()
            saved += 1

            print(
                f"[{idx}/{count}] T={row['temperature']}C H={row['humidity']}% "
                f"Soil={row['soil_moisture']}% Light={row['light']} -> {row_label}"
            )
            if idx < count:
                time.sleep(interval)

    return saved


def main() -> None:
    parser = argparse.ArgumentParser(description="Thu mau du lieu cam bien that tu PC Gateway.")
    parser.add_argument("--url", default=DEFAULT_URL, help="Endpoint /api/state cua PC Gateway")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT, help="File CSV dau ra")
    parser.add_argument("--interval", type=float, default=1.0, help="Chu ky lay mau (giay)")
    args = parser.parse_args()

    try:
        sample = fetch_state(args.url)
        print(f"Da ket noi Gateway ({args.url}) - Device: {sample.get('device', 'unknown')}")
    except requests.RequestException as exc:
        print(f"Khong ket noi duoc Gateway tai {args.url}: {exc}")
        print("Hay bat PC Gateway (python gateway/app.py) truoc khi chay script nay.")
        return

    label = choose_label()
    raw_count = input("So mau muon thu [mac dinh 30]: ").strip() or "30"
    count = max(1, int(raw_count))

    print(f"Bat dau thu {count} mau moi {args.interval}s -> {args.out} (Ctrl+C de dung som)")
    try:
        saved = collect_samples(args.url, args.out, label, count, args.interval)
    except KeyboardInterrupt:
        print("\nDa dung thu mau theo yeu cau.")
        return
    except requests.RequestException as exc:
        print(f"\nMat ket noi Gateway trong luc thu mau: {exc}")
        return

    print(f"Hoan tat! Da luu {saved} mau vao {args.out}")


if __name__ == "__main__":
    main()
