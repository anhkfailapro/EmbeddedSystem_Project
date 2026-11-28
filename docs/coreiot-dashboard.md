# Cấu hình dashboard CoreIoT

## Import dashboard đã tạo

Tệp [coreiot-esp32s3-dashboard.json](coreiot-esp32s3-dashboard.json) chứa 10 widget và đã gắn alias tới thiết bị **ESP32S3** bằng ID thiết bị CoreIoT. Trong CoreIoT, mở **Dashboards → + → Import dashboard**, chọn tệp JSON này rồi nhấn **Import**. Thao tác này tạo **dashboard mới**; dashboard cũ vẫn còn. Nếu cần chỉnh trực tiếp dashboard cũ, hãy xuất JSON của dashboard đó để có thể ghép các widget vào đúng cấu hình hiện tại.

Nạp firmware ESP32-S3 trong dự án trước khi thử nút điều khiển. CoreIoT cần kết nối MQTT trực tiếp với thiết bị để chuyển RPC; khi chỉ dùng gateway dự phòng, telemetry vẫn có thể hiển thị nhưng nút điều khiển không hoạt động.

## Cấu hình widget thủ công

Trong dashboard hiện có, chọn **Edit → Add widget**. Chọn đúng thiết bị ESP32-S3 đang dùng access token trong `src/coreiot.cpp`. Firmware kết nối trực tiếp CoreIoT để nhận RPC, đồng thời gửi trạng thái thực lên **client attributes** và telemetry.

| Widget | Trạng thái ban đầu: Get attribute, Client scope | Power ON: Execute RPC | Power OFF: Execute RPC |
| --- | --- | --- | --- |
| Fan Power button | `fan_state`, ON = Integer `1` | `setFanState`, params Integer `1` | `setFanState`, params Integer `0` |
| Pump Power button | `pump_state`, ON = Integer `1` | `setPumpState`, params Integer `1` | `setPumpState`, params Integer `0` |

Tên phương thức phải nhập đúng như bảng. Widget công tắc mặc định có thể dùng `setValue`/`getValue`, không trùng với firmware này. Nút ON/OFF là lệnh **Manual**: nhấn sẽ chuyển thiết bị về chế độ Manual. Pump Manual tự tắt sau 30 giây nên nút trên dashboard cũng trở lại OFF khi nhận trạng thái mới.

Để điều khiển tự động trên CoreIoT, thêm hai công tắc hoặc cặp nút với cấu hình:

| Thiết bị | Get attribute, Client scope | RPC bật Auto | RPC về Manual |
| --- | --- | --- | --- |
| Fan | `fan_mode`, ON = String `auto` | `setFanMode`, params String `auto` | `setFanMode`, params String `manual` |
| Pump | `pump_mode`, ON = String `auto` | `setPumpMode`, params String `auto` | `setPumpMode`, params String `manual` |

Nếu dashboard có **Value stepper**, có thể thêm bộ chỉnh ngưỡng:

| Ngưỡng | Client attribute | RPC khi đổi giá trị | Miền hợp lệ |
| --- | --- | --- | --- |
| Nhiệt độ bật quạt | `fan_threshold` | `setFanThreshold`, params Number | 15–60 °C |
| Độ ẩm bật bơm | `pump_humidity_threshold` | `setPumpHumidityThreshold`, params Number | 10–95% RH |

Chọn **Get attribute** và truyền giá trị dạng số từ widget sang RPC. Các khóa telemetry `temperature`, `humidity`, `fan_state`, `pump_state`, `fan_mode`, `pump_mode`, `fan_threshold`, `pump_humidity_threshold`, `sensor_valid` cũng có thể dùng để vẽ biểu đồ hoặc thẻ trạng thái. Sau khi thêm widget, lưu dashboard rồi thử một lệnh với thiết bị đang kết nối. Nếu thiết bị chỉ kết nối được MQTT gateway dự phòng, telemetry vẫn gửi nhưng RPC từ CoreIoT không tới thiết bị.

Hướng dẫn: [CoreIoT Power button/RPC](https://coreiot.io/docs/dieu-khien-thiet-bi-voi-rpc/), [ThingsBoard MQTT RPC](https://thingsboard.io/docs/reference/mqtt-api/rpc/), [client attributes](https://thingsboard.io/docs/reference/mqtt-api/attributes/), [Value stepper](https://thingsboard.io/docs/reference/widgets/buttons/value-stepper/).
