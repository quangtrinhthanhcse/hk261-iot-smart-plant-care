# Hướng Dẫn Cấu Hình CoreIOT (`app.coreiot.io`)

Tài liệu dành cho **TV3** thiết lập phần nền tảng CoreIOT (`T11`, `T12`, `T13`, `T15`).

## 1. Cài đặt Template `Smart irrigation` (`T11`)
1. Đăng nhập `https://app.coreiot.io` bằng tài khoản Tenant Admin.
2. Vào **IoT Hub → Solution Templates** → chọn **Smart irrigation** → bấm **Install**.
3. Mở Dashboard vừa tạo từ template, dùng **Edit mode** để tùy biến/bổ sung widget cho thiết bị `Nursery_Zone_01`:
   * Hiển thị Telemetry: `temperature`, `humidity`, `soil_moisture`, `light`, `ai_status`.
   * Nút điều khiển RPC (`Switch`): `setPump`, `setFan`, `setLed`, `setAutoMode`.

## 2. Tạo Gateway trên CoreIOT (`T15`)
1. Vào **Entities → Gateways** → nhấn **`+`** tạo Gateway mới (ví dụ tên: `SmartPlant_Gateway`).
2. Mở phần **Settings / Manage credentials** của Gateway → sao chép **Access Token**.
3. Dán token đó vào file cục bộ `gateway/config.yaml` (copy từ `gateway/config.example.yaml`).
4. Khi chạy `python gateway/app.py` (hoặc `mock_yolouno.py`), thiết bị con `Nursery_Zone_01` sẽ tự động xuất hiện dưới mục **Devices** của Gateway.

## 3. Cấu hình RuleChain thông minh (`T12`) & Notification (`T13`)
1. Vào **Rule Chains** → mở RuleChain mặc định (hoặc RuleChain gắn với Device Profile của `Nursery_Zone_01`).
2. Thêm luồng xử lý sau node **Save TimeSeries**:
   * **Filter (Script):** Kiểm tra ngưỡng vượt giới hạn (ví dụ `msg.soil_moisture < 30 || msg.temperature > 35`).
   * **Action (Create Alarm):** Tạo cảnh báo (`High Temperature` / `Dry Soil`) khi điều kiện đúng và **Clear Alarm** khi giá trị trở lại bình thường.
   * **Action (Send Notification / Email):** Gửi thông báo cảnh báo tới tài khoản quản lý (`T13`).
   * **Tự động hóa & Anti-flood:** Khi `auto_mode == true` và `soil_moisture < 30`, giữ thời gian bật bơm tối đa (ví dụ kiểm tra cooldown giữa 2 lần tưới) trước khi phát lệnh RPC `setPump = true`.

## 4. Export lưu trữ phục vụ nộp bài
Trước khi nộp BTL, export các file JSON sau và lưu vào `coreiot/exports/`:
* File JSON của Dashboard (`Export dashboard`).
* File JSON của RuleChain (`Export rule chain`).
