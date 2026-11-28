# ESP32-S3: quạt và máy bơm trên Yolo UNO

Firmware dùng cảm biến DHT20 của dự án để điều khiển quạt theo nhiệt độ và máy bơm theo **độ ẩm không khí**. Dashboard web vẫn chạy trên ESP32-S3; CoreIoT nhận trạng thái và lệnh RPC của cùng thiết bị.

## Đấu nối

| Thiết bị | Cổng Yolo UNO | GPIO ESP32-S3 | Ghi chú |
| --- | --- | ---: | --- |
| Quạt mini | D3–D4, tín hiệu D3 | 6 | PWM 50% khi bật |
| Module đóng ngắt/driver máy bơm | D9–D10, tín hiệu D9 | 18 | Mức bật/tắt; cắm máy bơm vào module và cấp nguồn theo hướng dẫn module |
| DHT20 | I2C | SDA 11, SCL 12 | Đã có trong dự án |

Các số D3/D9 là **nhãn cổng Yolo UNO**, không phải GPIO3/GPIO9 và cũng không phải P10/P15 của Yolo:Bit. GPIO8 hiện đã được chương trình dùng cho NeoPixel. Không nối động cơ hoặc máy bơm trực tiếp vào GPIO của ESP32-S3. Với driver dùng nguồn riêng, nối chung GND theo hướng dẫn của driver.

Sơ đồ chân và ví dụ phần cứng: [Yolo UNO pinout](https://github.com/AITT-VN/ohstem_arduino_board/blob/main/ohstem_esp32-3.1.3/variants/yolo_uno/pins_arduino.h), [quạt mini](https://wiki.ohstem.vn/yolo_uno/yolo_uno_khoi_lenh/dong_co/mini_fan), [máy bơm với module đóng ngắt USB](https://github.com/AITT-VN/documents/blob/main/docs/source/yolo_uno/arduino_yolo_uno/vuon_thong_minh.rst).

## Cách điều khiển

- Khi khởi động lần đầu, cả hai thiết bị ở chế độ **Manual / OFF**. Chế độ và ngưỡng được lưu; trạng thái Manual / ON không được tự khôi phục sau khi khởi động lại.
- Fan Auto: bật khi nhiệt độ đạt ngưỡng mặc định **40 °C**, tắt khi thấp hơn ngưỡng **1 °C**. Có thể đặt ngưỡng 15–60 °C.
- Pump Auto: nếu độ ẩm không khí dưới **60% RH**, bơm chạy **2 giây**, tối đa một lần mỗi **60 giây**. Ngừng yêu cầu bơm khi độ ẩm đạt ngưỡng +3%. Có thể đặt ngưỡng 10–95% RH.
- Pump Manual / ON tự tắt sau tối đa **30 giây**. Có thể nhấn OFF trước đó.
- Khi DHT20 đọc lỗi hoặc dữ liệu cũ quá 15 giây, các đầu ra ở chế độ Auto sẽ tắt. Chế độ Manual vẫn theo lệnh người dùng.

**Độ ẩm không khí không thay thế độ ẩm đất.** Nếu mục đích là tưới cây theo độ ẩm đất, cần gắn thêm cảm biến độ ẩm đất và đổi điều kiện Pump Auto sang dữ liệu cảm biến đó.

## Nạp và dùng dashboard web

```powershell
pio run -e yolo_uno
pio run -e yolo_uno -t upload
pio run -e yolo_uno -t uploadfs
pio device monitor -b 115200
```

Mở `http://192.168.4.1` khi kết nối Wi-Fi AP của Yolo UNO, vào **Control**. PIN 8 chữ số để gửi lệnh quạt/bơm được in ở Serial Monitor dưới tên `Local actuator Control PIN` khi khởi động. Nếu mở monitor sau lúc khởi động, nhấn Reset để xem lại. PIN này được lưu trong bộ nhớ ESP32-S3; không xuất qua API web.

Chi tiết cấu hình các nút trên dashboard CoreIoT: [docs/coreiot-dashboard.md](docs/coreiot-dashboard.md).
