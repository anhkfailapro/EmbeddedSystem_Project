# Yolo UNO ESP32-S3: quạt, bơm và cảm biến độ ẩm đất

Firmware đọc DHT20 và cảm biến độ ẩm đất analog. Quạt tự động theo nhiệt độ; bơm tự động theo **độ ẩm đất đã hiệu chuẩn**. Dashboard web chạy trên ESP32-S3, còn CoreIoT nhận telemetry và gửi lệnh RPC đến cùng thiết bị ESP32S3 hiện có.

## Đấu nối

| Phụ kiện | Cổng Yolo UNO | GPIO ESP32-S3 | Ghi chú |
| --- | --- | ---: | --- |
| Quạt mini | D3–D4, tín hiệu D3 | 6 | PWM 50% khi bật |
| Module đóng ngắt bơm | **D7–D8**, tín hiệu D7 | **10** | Chuyển đầu cắm module từ D9–D10 sang D7–D8; giữ bơm ở USB Output1 của module |
| Cảm biến độ ẩm đất analog 3,3 V | **A1–A2**, tín hiệu A1 | **2** | Đầu ra analog vào A1; cần hiệu chuẩn khô/ướt |
| DHT20 và LCD | I²C | SDA 11, SCL 12 | Đã có trong dự án |

**Ngắt nguồn trước khi chuyển đầu cắm.** GPIO chỉ điều khiển ngõ vào module đóng ngắt; không cấp điện cho máy bơm trực tiếp từ GPIO. Dùng cảm biến đất analog có tín hiệu tối đa 3,3 V. Kiểm tra thứ tự VCC/GND/SIG in trên cảm biến và cáp trước khi cắm. Sơ đồ chân: [OhStem Yolo UNO](https://github.com/AITT-VN/ohstem_arduino_board/blob/main/ohstem_esp32-3.1.3/variants/yolo_uno/pins_arduino.h), [ví dụ vườn thông minh của OhStem](https://wiki.ohstem.vn/yolo_uno/yolo_uno_khoi_lenh/cam_bien/vuon_thong_minh).

## Hiệu chuẩn cảm biến đất

1. Nạp firmware và filesystem, kết nối Wi-Fi AP của Yolo UNO, mở `http://192.168.4.1` rồi vào **Control**. PIN 8 chữ số được in trên Serial Monitor lúc khởi động dưới tên `Local actuator Control PIN`.
2. Để đầu dò trong đất khô, ghi số **ADC reading**. Đặt đầu dò trong đất ẩm và ghi số mới. Tránh làm ướt phần mạch điện của cảm biến.
3. Nhập hai số vào **Dry ADC reading** và **Wet ADC reading**, rồi lưu. Hai số phải cách nhau ít nhất 150 đơn vị ADC. Giá trị phần trăm trên dashboard chỉ có ý nghĩa sau bước này.
4. Thử lệnh **Pump Manual ON** trong thời gian ngắn để xác nhận cổng D7 và module hoạt động. Sau đó mới chọn **Automatic by soil moisture**.

Khi chưa hiệu chuẩn, cảm biến mất dữ liệu hoặc ADC nằm sát giới hạn, chế độ bơm tự động giữ bơm tắt. Chân analog thả nổi vẫn có thể cho số hợp lệ; cần kiểm tra dây và giá trị thực khi tháo cảm biến. Dữ liệu hiệu chuẩn được lưu trong bộ nhớ ESP32-S3.

## Điều khiển và dự báo

- **Fan Auto:** bật ở ngưỡng mặc định 40 °C, tắt sau khi thấp hơn ngưỡng 1 °C.
- **Pump Auto:** khi đất thấp hơn ngưỡng mặc định 35%, chạy một xung 2 giây, tối đa một lần mỗi 60 giây; dừng yêu cầu khi đất cao hơn ngưỡng 3%. Pump Manual tự tắt sau 30 giây.
- **Dự báo nhiệt độ/độ ẩm không khí:** `tinyml.cpp` dùng hồi quy trên tối đa hai phút số đo để dự báo năm phút tới, cảnh báo khi nhiệt độ dự báo chạm ngưỡng quạt hoặc độ ẩm biến động nhanh.
- **Gợi ý tưới:** dùng phần trăm độ ẩm đất và xu hướng trong tối đa năm phút để báo `NORMAL`, `SOON`, `DRY`. `SOON` chỉ là cảnh báo; bơm Auto vẫn cần độ ẩm đất hiện tại dưới ngưỡng.

Các dự báo trên là **thuật toán thử nghiệm**, cần kiểm tra bằng dữ liệu thực. Điểm `ai_score` trong khoảng 0–1 biểu thị mức cảnh báo tương đối, không phải xác suất đã được hiệu chuẩn. Mô hình TFLite cũ chỉ nhận một cặp nhiệt độ/độ ẩm và không có dữ liệu huấn luyện trong repo; điểm `ai_model_score` được gửi để tham khảo, không ra lệnh quạt/bơm.

## Biên dịch và dashboard

```powershell
pio run -e yolo_uno
pio run -e yolo_uno -t upload
pio run -e yolo_uno -t uploadfs
pio device monitor -b 115200
```

Import [dashboard CoreIoT gọn](docs/coreiot-esp32s3-compact-dashboard.json) theo [hướng dẫn](docs/coreiot-compact-dashboard.md). Bản này gộp các số đo vào hai thẻ tổng hợp và ba đường dữ liệu vào mỗi biểu đồ, đồng thời giữ bốn nút điều khiển và hai ngưỡng. [Dashboard v2 đầy đủ](docs/coreiot-esp32s3-soil-ai-dashboard.json) vẫn có thể import riêng. Cả hai file đều gắn alias tới thiết bị CoreIoT ESP32S3 hiện có. CoreIoT cần MQTT trực tiếp để gửi RPC. Khi chỉ dùng gateway dự phòng, telemetry có thể tới được nhưng nút điều khiển có thể không hoạt động.
