# Smart Plant Care — Hệ thống Giám sát & Chăm sóc Vườn ươm Thông minh

Dự án Bài tập lớn môn **Internet of Things (HK261 – ĐHBK ĐHQG-HCM)** sử dụng **YoloUNO (ESP32-S3)**, bộ cảm biến/chấp hành OhStem, **PC IoT Gateway** (Python + AI) và nền tảng **CoreIOT (`app.coreiot.io`)**.

## 1. Cấu trúc thư mục

```text
smart-plant-care/
├── firmware/
│   └── node_yolouno/     # Firmware PlatformIO (ESP32-S3): cảm biến, chấp hành, HTTP client, Webserver local (T07)
├── gateway/              # PC IoT Gateway (Flask + paho-mqtt + AI): đồng bộ CoreIOT (T08, T15), AI (T09), Web UI local (T10)
├── ai/                   # Dữ liệu huấn luyện (.csv), script train_model.py và model RandomForest (.joblib)
├── coreiot/              # Hướng dẫn cấu hình Smart irrigation, RuleChain, Notification & file JSON export
├── docs/                 # Kế hoạch 2 tuần, sơ đồ, hình ảnh minh chứng
├── .gitignore
└── README.md
```

## 2. Yêu cầu môi trường

* **Phần cứng:** 1× YoloUNO (ESP32-S3), DHT20 (I2C), LCD 16x2 (I2C `0x21`), Cảm biến độ ẩm đất (Analog), Cảm biến ánh sáng (Analog), LED RGB, Quạt mini, Công tắc USB + Bơm chìm mini 5V (cấp nguồn USB 5V riêng qua cổng nguồn phụ của Công tắc USB).
* **Phần mềm:**
  * VS Code + **PlatformIO** (biên dịch & nạp `firmware/node_yolouno`)
  * **Python 3.10+** (khuyến nghị tạo virtualenv cho `gateway/` và `ai/`)

## 3. Cài đặt và cấu hình

### 3.1. Cấu hình Firmware YoloUNO (`firmware/node_yolouno`)
1. Sao chép `include/config.example.h` thành `include/config.h`:
   ```powershell
   copy firmware\node_yolouno\include\config.example.h firmware\node_yolouno\include\config.h
   ```
2. Mở `include/config.h` và điền:
   * `WIFI_SSID`, `WIFI_PASS` (mạng Wi-Fi LAN dùng chung với PC Gateway)
   * `GATEWAY_TELEMETRY_URL`: đổi IP thành IP LAN của PC chạy Gateway (ví dụ `http://192.168.1.50:5000/api/telemetry`)
3. Kiểm tra sơ đồ chân cắm trong `include/pins.h` cho khớp cổng Grove thực tế trên mạch YoloUNO.

### 3.2. Cấu hình PC IoT Gateway & AI (`gateway/`, `ai/`)
1. Cài đặt thư viện Python:
   ```powershell
   python -m venv .venv
   .\.venv\Scripts\Activate.ps1
   pip install -r gateway\requirements.txt
   ```
2. Sao chép `gateway/config.example.yaml` thành `gateway/config.yaml` và điền `gateway_token` lấy từ Gateway trên `app.coreiot.io`.
3. Huấn luyện mô hình AI khởi tạo:
   ```powershell
   python ai\train_model.py
   ```
4. Xem hướng dẫn cấu hình CoreIOT (`Smart irrigation`, Gateway, RuleChain, Notification) tại [coreiot/README.md](coreiot/README.md).

> **Bảo mật:** Không commit `firmware/node_yolouno/include/config.h` và `gateway/config.yaml` lên GitHub.

## 4. Biên dịch, nạp và vận hành

1. **Biên dịch & nạp firmware YoloUNO:**
   ```powershell
   pio run -d firmware\node_yolouno -t upload
   pio device monitor -d firmware\node_yolouno -b 115200
   ```
2. **Khởi chạy PC IoT Gateway (và Giao diện local tại `http://127.0.0.1:5000`):**
   ```powershell
   python gateway\app.py
   ```
3. *(Tùy chọn khi chưa cắm mạch thật)* **Chạy giả lập YoloUNO để test Gateway & CoreIOT:**
   ```powershell
   python gateway\mock_yolouno.py
   ```

## 5. Phân công nhóm (3 thành viên)

| Thành viên | Vai trò phụ trách | Mã công nghệ chính | Tỉ lệ |
| :--- | :--- | :--- | :---: |
| **TV1** *(Có YoloUNO)* | Phần cứng bộ kit, Firmware `node_yolouno`, Webserver local, thu mẫu thực tế | `T07` | 33.3% |
| **TV2** | PC IoT Gateway, Giao diện local, Đồng bộ CoreIOT Gateway, Mô hình AI | `T08, T09, T10, T15` | 33.3% |
| **TV3** | CoreIOT (`Smart irrigation`, RuleChain, Notification), Đo đạc Chương 4, Video & Báo cáo | `T11, T12, T13` | 33.4% |
