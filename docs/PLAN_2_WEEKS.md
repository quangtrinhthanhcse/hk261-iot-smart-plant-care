# Kế Hoạch Chạy Nước Rút 2 Tuần — Đề Tài `smart-plant-care`

> **Cấu hình đã chốt:** `1 YoloUNO (ESP32-S3)` + Bộ kit cảm biến/chấp hành OhStem + `PC IoT Gateway (Python)` + `CoreIOT (Smart irrigation)`.  
> **Giao thức:** `YoloUNO` $\xleftrightarrow{\text{HTTP REST JSON / Wi-Fi LAN}}$ `PC Gateway` $\xleftrightarrow{\text{MQTT v1/gateway/*}}$ `CoreIOT`.  
> **Mục tiêu điểm công nghệ:** `8.5 → 8.0 / 8.0 điểm` (chưa tính điểm cộng; ưu tiên hoàn thành chắc chắn phần cơ bản).

---

## 1. Kiến trúc hệ thống & Ánh xạ `F0x → Txx`

```text
[YoloUNO (ESP32-S3)] ◄── Wi-Fi LAN (HTTP POST) ──► [PC IoT Gateway (Python)] ◄── MQTT v1/gateway/* ──► [CoreIOT]
  ├── DHT20 (I2C: SDA=11, SCL=12)                    ├── Flask HTTP API (T08)                            ├── Smart irrigation (T11)
  ├── Độ ẩm đất + Ánh sáng (Analog)                  ├── CoreIOT Bridge paho-mqtt (T15)                  ├── RuleChain anti-flood (T12)
  ├── Công tắc USB (5V rời) -> Bơm nước              ├── AI scikit-learn (T09)                           └── Notification cảnh báo (T13)
  ├── Quạt mini + LED RGB + LCD 16x2 (0x21)          └── Web UI Local (T10)
  └── Webserver cục bộ ESP32 (T07)
```

| Mã | Mô tả tính năng | Mã công nghệ | Điểm | Phụ trách |
| :---: | :--- | :---: | :---: | :--- |
| `F01` | Đọc `DHT20`, độ ẩm đất, ánh sáng mỗi 3s; hiển thị `LCD 16x2` & `LED RGB` | *(Nền tảng)* | — | **TV1** |
| `F02` | Điều khiển Bơm (`Công tắc USB` 5V rời), Quạt mini & LED quang hợp | *(Nền tảng)* | — | **TV1** |
| `F03` | Webserver cục bộ trực tiếp trên `YoloUNO` (hoạt động khi mất Gateway/Internet) | `T07` | 1.0 | **TV1** |
| `F04` | PC IoT Gateway nhận telemetry HTTP & phân phối lệnh điều khiển xuống YoloUNO | `T08` | 1.0 | **TV2** |
| `F05` | Đồng bộ Gateway local với CoreIOT Gateway (`v1/gateway/connect`, `telemetry`, `attributes`, `rpc`) | `T15` | 2.0 | **TV2 + TV3** |
| `F06` | Giao diện Web giám sát – điều khiển cục bộ trên PC Gateway | `T10` | 1.0 | **TV2** |
| `F07` | Mô hình AI (`RandomForest`) trên Gateway dự đoán trạng thái vườn & gửi lên CoreIOT | `T09` | 1.0 | **TV2** |
| `F08` | Dashboard `Smart irrigation`, RuleChain tự tưới an toàn & Notification cảnh báo | `T11, T12, T13` | 2.5 | **TV3** |
| **Tổng** | **8 yếu tố công nghệ** | `T07–T13, T15` | **8.5 → 8.0** | **33.3% × 3** |

---

## 2. Hợp đồng JSON thống nhất (Data Contract)

* **`YoloUNO` $\rightarrow$ `PC Gateway` (`POST /api/telemetry`):**
  ```json
  {
    "device": "Nursery_Zone_01",
    "temperature": 29.4,
    "humidity": 68.5,
    "soil_moisture": 32,
    "light": 410,
    "pump": false,
    "fan": false,
    "led": false
  }
  ```
* **`PC Gateway` $\rightarrow$ `YoloUNO` (HTTP Response):**
  ```json
  {
    "auto_mode": true,
    "pump": true,
    "fan": false,
    "led": true,
    "ai_status": "NEED_WATER"
  }
  ```

---

## 3. Lộ trình chi tiết 2 tuần (14 ngày)

### Tuần 1 (Ngày 1–7): Hiện thực mã nguồn & chạy thông 3 tầng

| Ngày | 🤖 Phần mềm AI hỗ trợ | 👤 Phần vật lý & thủ công nhóm làm |
| :---: | :--- | :--- |
| **Ngày 1** | Dựng toàn bộ khung `smart-plant-care/`, copy `yolo_uno.json`, `DHT20`, `LCD` từ Lab 3, tạo code khung PlatformIO + Python Gateway + AI. | **TV1:** Tạo `config.h`, build thử `pio run`. **TV2:** Cài venv & `requirements.txt`. **TV3:** Tạo GitHub repo; trên `app.coreiot.io` cài `Smart irrigation` & tạo **Gateway** lấy Access Token. |
| **Ngày 2** | Tinh chỉnh chân Grove trong `pins.h`, kiểm tra `coreiot_bridge.py` (`T15`) & `mock_yolouno.py`. | **TV1:** Cắm rời cảm biến/chấp hành lên YoloUNO, nạp test Serial lấy ngưỡng đất khô/ẩm & sáng/tối. **TV2:** Tạo `config.yaml`, chạy `mock_yolouno.py` đẩy dữ liệu lên CoreIOT. **TV3:** Xác nhận `Nursery_Zone_01` hiện dưới Gateway. |
| **Ngày 3–4** | Hoàn thiện `gateway_client.cpp`, `local_webserver.cpp` (`T07`), `gateway/app.py` (`T08`) và `templates/index.html` (`T10`). | **TV1:** Nạp firmware hoàn chỉnh, test Webserver `T07` qua điện thoại/PC. **TV2:** Test Web local `T10` & đồng bộ RPC 2 chiều với CoreIOT. **TV3:** Tùy biến Dashboard `Smart irrigation` (`T11`) gắn `Nursery_Zone_01`. |
| **Ngày 5–6** | Hoàn thiện `ai/train_model.py` + `ai_engine.py` (`T09`), hướng dẫn cấu hình từng node **RuleChain (`T12`)** & **Notification (`T13`)**. | **TV2:** Chạy train model, kiểm tra `ai_status` lên CoreIOT. **TV3:** Kéo nối RuleChain anti-flood & Notification, chụp ảnh lưu `docs/`. **TV1:** Hiệu chuẩn lại ngưỡng đất/sáng theo mạch thật. |
| **Ngày 7** | Debug log tích hợp (HTTP timeout, mapping RPC, Wi-Fi reconnect). | **Cả 3 thành viên (Code Freeze):** Ghép `YoloUNO thật` $\rightarrow$ `PC Gateway` $\rightarrow$ `CoreIOT` chạy thông 2 chiều và commit đều lên GitHub. |

### Tuần 2 (Ngày 8–14): Phần cứng thực tế, Đo đạc, Video Demo & Báo cáo

| Ngày | 🤖 Phần mềm AI hỗ trợ | 👤 Phần vật lý & thủ công nhóm làm |
| :---: | :--- | :--- |
| **Ngày 8–9** | Hỗ trợ thu log CSV mẫu thật, đánh giá lại model AI (`T09`) trên dữ liệu thật & tinh chỉnh chu kỳ bơm. | **TV1:** Dựng chậu cây + khay chống nước + ống bơm + nguồn 5V rời vào `Công tắc USB`; kiểm tra không sụt áp reset mạch. **TV1+TV2:** Ghi mẫu thật (khô/ẩm, tối/sáng, nóng/mát) kiểm thử lại AI. |
| **Ngày 10–11** | Viết script tổng hợp bảng Min/Avg/Max & vẽ biểu đồ Chương 4. | **Cả nhóm:** Đo lặp $\ge 10$ lần các chỉ số: độ trễ cảm biến $\rightarrow$ Dashboard, độ trễ RPC $\rightarrow$ Bơm, kịch bản mất Internet (`T07` & `T10`), độ chính xác AI (`T09`), thời gian Notification (`T13`). |
| **Ngày 12** | Soạn kịch bản thoại video demo 5–8 phút bám sát từng mã `Txx`. | **TV1 + TV3:** Quay & dựng video demo 4 cảnh, ghi lại timestamp `mm:ss` của từng mã `T07–T13, T15`. |
| **Ngày 13** | Hỗ trợ rà soát nội dung 6 chương theo `BaoCaoMau_BaiTapLon_IoT.docx`, chuẩn IEEE & đồng bộ `README.md`. | **TV3 (chủ trì) + TV1, TV2:** Export JSON Dashboard/RuleChain vào `coreiot/exports/`, điền Bảng phân công, Bảng tự đánh giá, phần kế thừa `Smart irrigation` & khai báo dùng AI ở Phụ lục. |
| **Ngày 14** | Rà soát bảo mật lần cuối (không lộ token/pass) & bộ câu hỏi ôn vấn đáp. | **Cả nhóm:** Vấn đáp chéo nội bộ, xuất `[Mã lớp]_[Mã nhóm]_BaoCaoIoT.pdf`, kiểm tra link GitHub & Video công khai và nộp LMS. |
