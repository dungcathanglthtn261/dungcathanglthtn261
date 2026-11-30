# Smart Irrigation — STM32F103C8T6

Project bài tập lớn môn Lập trình Hệ thống nhúng: giám sát độ ẩm đất và điều khiển tưới cây tự động.

## Công cụ

- STM32CubeIDE.
- STM32CubeMX qua file `SmartIrrigation.ioc`.
- FreeRTOS, giao diện CMSIS-RTOS v1.

## Bản lắp cảm biến MH và LCD I²C

Đọc [hướng dẫn đấu nối và hiệu chuẩn](../../docs/lap-mach-MH-LCD-I2C.md)
trước khi cấp nguồn. Bản này dùng I²C2 PB10/PB11, LCD backpack PCF8574/PCF8574A,
cảm biến AO vào PA0 và relay module kích mức cao trên PA4 (HIGH = ON, LOW = OFF).

- Đã có đủ 5 task và driver; các nút/UART dùng chung FIFO để giữ thứ tự sự kiện.
- LCD tự tìm một expander trong dải 0x20–0x27/0x38–0x3F; thử lại khi mất kết nối.
- ADC có calibration nội và lấy trung bình 8 mẫu, thời gian lấy mẫu 239,5 chu kỳ.
- Mặc định `SOIL_SENSOR_CALIBRATED=0`, giữ nguyên `DRY=4090`, `WET=1470` để người dùng xem lại.
  Trong cấu hình này bơm luôn OFF, kể cả MODE/PUMP hoặc UART `m`/`p`.
- UP (hoặc UART `+`) bắt đầu/đo lại: chờ ổn định 20 giây, thu 60 giá trị mới,
  mỗi giây một giá trị từ task Sensor. Mỗi giá trị là trung bình 8 chuyển đổi ADC.
  ADC lỗi không được tính, phiên đo chờ mẫu hợp lệ tiếp theo và có thể kéo dài hơn.
- LCD dòng 1 hiện `ADC:4095 N:23/60`; dòng 2 hiện đếm chờ/thu mẫu hoặc luân phiên
  MIN, MAX, AVG, MED mỗi 2 giây. AVG làm tròn 0,1 ADC; MED lấy trung bình hai số giữa.
  Mọi dòng tối đa 16 ký tự, `P:OFF` là lệnh bơm tắt. UP khởi động lại cả khi đang đo.
- Kết quả chỉ giữ trong RAM; không tự đổi DRY/WET hoặc lưu flash. Sau khi xem cả mẫu
  khô/ướt, nhập hai mốc và đặt cờ 1 để dùng các nút và AUTO/MANUAL như trước.
- Chưa nạp hoặc xác nhận bản sửa này trên mạch thật.

## Tác vụ

| Task | Chu kỳ chờ |
|---|---:|
| Sensor | Nhịp 1000 ms bằng `vTaskDelayUntil` |
| Button | 20 ms |
| Control | 100 ms |
| Display | 200 ms |
| UART | 1000 ms |

Các task chia sẻ trạng thái qua mutex `systemDataMutex`.
Phiên đo dùng thời gian và trạng thái, không có vòng chờ 20/60 giây. Chỉ task Sensor
thêm mẫu dưới mutex; Display đọc snapshot rồi nhả mutex trước khi ghi LCD.
Sau khởi tạo GPIO/main, chỉ task Control điều khiển relay.

## Kết nối phần cứng

| Chức năng | Chân |
|---|---|
| Cảm biến độ ẩm | PA0 — ADC1_IN0 |
| Relay | PA4 — kích mức cao, khởi tạo LOW (OFF), tiếp điểm NO–COM |
| USART2 TX/RX | PA2/PA3 — 115200, 8-N-1 |
| LCD I²C SCL/SDA | PB10/PB11 — I²C2 100 kHz, chuyển mức khi LCD 5 V |
| MODE/UP/DOWN/PUMP | PB5–PB8 — Input Pull-up |

## Cấu trúc mã nguồn

- `Core/Inc`: header cấu hình ngoại vi và giao diện mô-đun.
- `Core/Src`: mã khởi tạo ngoại vi và các task.
- `Drivers`: thư viện phần cứng.
- `Middlewares`: FreeRTOS và các thành phần liên quan.
- `SmartIrrigation.ioc`: cấu hình CubeMX.

Các header ứng dụng:
`app_types.h`, `app_config.h`, `soil_sensor.h`, `button.h`,
`relay_pump.h`, `lcd16x02.h`, `uart_comm.h`,
`irrigation_control.h`, `soil_calibration.h`.

## Mở và build

1. Mở STM32CubeIDE.
2. Chọn File → Import → General → Existing Projects into Workspace.
3. Chọn thư mục chứa project và hoàn tất import.
4. Chọn Project → Build Project.

Khi sửa cấu hình CubeMX, giữ mã tự viết trong các vùng USER CODE.
Giữ PA4 `GPIO_PIN_RESET` và `INCLUDE_vTaskDelayUntil=1` trong `.ioc`.

Makefile (chạy trong thư mục firmware, cần ARM GCC và make trên PATH):

```text
make -j4
make -j4 BUILD_DIR=build/calibrated APP_DEFS=-DSOIL_SENSOR_CALIBRATED=1
```

- Bản thu ADC mặc định: `build/Project.elf`, `build/Project.hex`.
- Bản cờ 1 để kiểm tra tưới: `build/calibrated/Project.elf`, `.hex`, dùng mốc 4090/1470
  hiện có; cần tự xem kết quả hiệu chuẩn trước khi dùng các mốc này.
- CubeIDE Debug cũng là bản thu ADC: `Debug/SmartIrrigation.elf`, `.hex`.
  Sau build CubeIDE, có thể tạo HEX bằng
  `arm-none-eabi-objcopy -O ihex Debug/SmartIrrigation.elf Debug/SmartIrrigation.hex`.
  Khi đổi `APP_DEFS`, dùng thư mục build khác hoặc clean/build lại để tránh object cũ.

## Kiểm tra ứng dụng tự động

`tests/run_hardware_checks.py` ở gốc repo chạy mã C thật trên CPU ARM giả lập
với HAL và queue được thay bằng test doubles: đọc/lỗi ADC, hiệu chuẩn hai chiều,
LCD không có/đổi địa chỉ/lỗi truyền/padding, FIFO, relay PA4 thật trong mã C,
AUTO/MANUAL/hysteresis và khóa bơm trong mọi pha hiệu chuẩn. Bộ kiểm tra phiên đo
bao gồm mốc 20 giây, 60 mẫu, mẫu cũ/lỗi/trùng, đo lại, tràn tick, thống kê, trang LCD
và giới hạn 16 ký tự. Không thay driver relay bằng mock; chỉ thay HAL GPIO.
Cần Python `unicorn` và `arm-none-eabi-gcc`:

```text
python tests/run_hardware_checks.py --gcc <đường-dẫn-arm-none-eabi-gcc>
```

Các kiểm tra này không xác nhận điện áp, timing vật lý trên bus, hiển thị LCD
hoặc FreeRTOS trên board. Renode cũ chưa mô phỏng backpack I²C.

`tests/check_rtos_init.py <ELF> --nm <đường-dẫn-arm-none-eabi-nm>` chạy
`MX_FREERTOS_Init()` từ ELF đầy đủ bằng Unicorn, với kernel và heap thật:
kiểm tra mutex và đủ 5 task trong SRAM 20 KB. Không chạy scheduler/ngoại vi.

Chẩn đoán LCD: xem `g_app_diag`, `g_lcd_diag` trong Debug → Expressions.
[Cách nạp, đọc biến và kiểm tra bus bị LOW](../../docs/lap-mach-MH-LCD-I2C.md#6-chẩn-đoán-lcd-không-hiện-chữ-29112026).
UART cũ vẫn ở USART2 115200 8N1; `LCD:0x..` chỉ báo driver truyền thành công,
không xác nhận LCD hiển thị đúng.

## Lưu ý triển khai

- Chỉ cho phép Auto điều khiển tưới sau khi có dữ liệu cảm biến hợp lệ.
- Hiệu chuẩn lại ADC_DRY và ADC_WET trên mạch thật.
- Kiểm tra lại stack, heap và thời gian thực thi khi bổ sung driver.
