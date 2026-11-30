# Lắp SmartIrrigation với cảm biến MH và LCD 1602A I²C

Bản firmware cho STM32F103C8T6 Blue Pill, cảm biến MH có AO/DO/VCC/GND,
LCD có backpack **PCF8574/PCF8574A**, module relay kích mức cao theo kết quả thử NO–COM.
Chữ “1602A” chỉ mô tả LCD: cần kiểm tra mã chip trên backpack. Nếu chip khác
PCF8574/PCF8574A hoặc thứ tự chân P0–P7 khác, cần đổi driver/mapping tương ứng.

## 1. Đấu phần tín hiệu khi đã ngắt nguồn

| Thiết bị | Chân module | Nối tới |
|---|---|---|
| Cảm biến MH | VCC | 3V3 của STM32, **nếu module hỗ trợ 3,3 V** |
| Cảm biến MH | GND | GND chung |
| Cảm biến MH | AO | PA0 / ADC1_IN0 |
| Cảm biến MH | DO | Để trống; biến trở comparator chỉnh DO, không dùng để hiệu chuẩn AO |
| LCD I²C | SCL | PB10 / I²C2_SCL, qua bộ chuyển mức như mục 2 nếu LCD 5 V |
| LCD I²C | SDA | PB11 / I²C2_SDA, qua bộ chuyển mức như mục 2 nếu LCD 5 V |
| LCD I²C | GND | GND chung |
| LCD I²C | VCC | Nguồn đúng điện áp của module; cấu hình dưới đây dùng module 5 V |
| Relay module | IN | PA4, chỉ nối trực tiếp nếu IN nhận logic 3,3 V |
| Relay module | VCC | Nguồn đúng điện áp ghi trên module; thường là 5 V, cần kiểm tra thực tế |
| Relay module | GND | GND chung với STM32 cho cách đấu module không cách ly này |
| Nút MODE/UP/DOWN/PUMP | Hai đầu nút | PB5/PB6/PB7/PB8 tương ứng và GND |
| USB–UART tùy chọn | RX/TX/GND | PA2/PA3/GND, mức logic 3,3 V |
| ST-LINK | SWDIO/SWCLK/GND | PA13/PA14/GND |

Cấp bo Blue Pill qua USB lúc thử; không cấp bơm từ chân 3V3 hoặc ST-LINK.
Giữ BOOT0 = 0. Nếu dùng nguồn USB và nguồn ngoài, tránh nối chồng hai đường 5 V
khi chưa kiểm tra cách cấp nguồn của bo.

**PA0 là ngõ analog: AO phải nằm trong 0–3,3 V khi VDDA là 3,3 V.**
Nếu cảm biến chỉ hoạt động ở 5 V, đo AO và dùng chia áp/buffer phù hợp trước PA0;
không nối AO 5 V trực tiếp. Các phiên bản mang tên MH không có cùng thông số nguồn.

## 2. LCD 5 V và bộ chuyển mức I²C hai chiều

Dùng module chuyển mức I²C hai chiều loại open-drain có pull-up hai phía,
ví dụ module dựa trên PCA9306 hoặc BSS138 được đấu đúng cho I²C.

```text
Blue Pill              Chuyển mức I²C                LCD backpack 5 V
3V3 ------------------ LV
5 V ngoài ------------ HV ------------------------- VCC
PB10 ----------------- LV1  <--------> HV1 ---------- SCL
PB11 ----------------- LV2  <--------> HV2 ---------- SDA
GND ------------------ GND ------------------------- GND
```

Nếu module chuyển mức có chân EN, cấu hình theo hướng dẫn của chính module.
Đo khi bus rỗi: phía STM32 khoảng 3,3 V; phía LCD khoảng 5 V. Không chỉ chuyển
pull-up của backpack 5 V xuống 3,3 V rồi mặc định PCF8574 nhận được mức HIGH:
ngưỡng HIGH tối thiểu của chip là 0,7 × VCC.

Firmware dùng I²C2 **100 kHz**. Mặc định tự tìm một expander trong
`0x20–0x27` hoặc `0x38–0x3F`, không cố định `0x27`/`0x3F`.
Địa chỉ này là **7-bit**, không nhập `0x4E`/`0x7E` vào cấu hình.
Bus chỉ dùng cho một LCD. Nếu có nhiều expander, đặt `LCD_I2C_ADDRESS` cụ thể.
Mapping mặc định: P0=RS, P1=RW, P2=EN, P3=đèn nền active-high, P4–P7=D4–D7.

## 3. Relay và bơm DC

Firmware hiện dành cho **module relay kích mức cao, nhận tín hiệu 3,3 V**:
**PA4 HIGH = lệnh bật motor, PA4 LOW = lệnh tắt motor**. GPIO ghi LOW trước
khi PA4 thành output; main và task Control khởi tạo `pump_on=false`.
`pump_on=true` tương ứng LCD `PUMP:ON`, `false` tương ứng `PUMP:OFF`.
Chế độ hiệu chuẩn dùng `P:OFF` để đủ 16 ký tự.
không nối cuộn relay rời trực tiếp vào PA4. Relay có nguồn/logic khác cần mạch
đệm phù hợp; không chỉ dựa vào chữ “5 V” trên vỏ relay để kết luận IN nhận 3,3 V.

```text
Nguồn (+), đúng điện áp bơm ---- COM [RELAY] NO ---- (+) bơm
Nguồn (−) ---------------------------------------- (−) bơm
```

Dùng tiếp điểm **NO** để bơm tắt khi relay chưa kích. Với bơm DC chổi than,
gắn diode chống xung song song hai cực bơm (đầu có vạch về cực +), chọn diode
theo dòng và điện áp bơm. Chọn nguồn chịu được dòng khởi động bơm và tiếp điểm
relay phù hợp tải DC. Hướng dẫn này dành cho bơm DC điện áp thấp.

## 4. Build, nạp và hiệu chuẩn

1. Trong CubeIDE: chọn project, nhấn **F5** để nhận file mới, **Project → Clean**,
   rồi **Build Project**. Project vẫn ở `firmware/SmartIrrigation`.
2. Nạp qua ST-LINK khi chưa nối bơm. Chỉ cấp bo, cảm biến và LCD trước.
3. Mặc định hiện tại `SOIL_SENSOR_CALIBRATED=0`, giữ nguyên `DRY=4090`, `WET=1470`.
   **Bơm luôn OFF** trong lúc chờ bắt đầu, ổn định, thu mẫu và xem kết quả;
   MODE/PUMP/DOWN và UART `m`/`p`/`-` không bật được bơm hoặc đổi SET.
4. Đặt cố định đầu dò trong mẫu đất khô dùng làm mốc 0%, nhấn **UP** (hoặc UART `+`).
   LCD hiện `ADC:xxxx N:00/60` và `WAIT:20s P:OFF`; sau ít nhất 20 giây,
   task Sensor thu 60 giá trị mới theo nhịp một giây. Dòng 2 chuyển `READING P:OFF`.
   Mỗi giá trị là trung bình 8 chuyển đổi ADC; không đếm lại snapshot theo nhịp LCD.
   ADC lỗi hiện `ADC: ERR`, không tăng N và chờ lần đọc hợp lệ mới; không bù mẫu.
5. Khi `N:60/60`, dòng 2 luân phiên **MIN → MAX → AVG → MED**, mỗi trang 2 giây,
   kèm `P:OFF`; dòng 1 vẫn hiện ADC hiện tại. AVG làm tròn đến 0,1 ADC;
   MED là trung bình hai số giữa sau sắp xếp. Xem/ghi lại kết quả trước khi chọn mốc.
   Đổi sang mẫu ướt, giữ cùng độ sâu và nhấn UP để đo lại; UP cũng có thể bắt đầu lại
   phiên đang chạy. Kết quả chỉ có trong RAM, firmware **không tự ghi DRY/WET/flash**.
   Tự nhập hai mốc được chọn vào `SOIL_ADC_DRY`, `SOIL_ADC_WET` trong `Core/Inc/app_config.h`.
   Giữ bo comparator và đầu nối khô. Hai mốc phải khác nhau và nằm trong 0–4095.
6. Đổi `SOIL_SENSOR_CALIBRATED` thành `1`, build và nạp lại. Chiều ADC tăng hoặc
   giảm khi ướt đều được hỗ trợ. Tỷ lệ là quy đổi tuyến tính theo hai mẫu, không
   phải phép đo độ ẩm thể tích tuyệt đối.
7. Thử AUTO bằng hai mẫu khô/ướt, thử MODE rồi PUMP ở MANUAL với relay chưa
   nối bơm. Sau khi trạng thái đúng mới nối bơm và nguồn bơm.

Khi cờ bằng **1**, ngưỡng mặc định 60%; AUTO bật dưới 55%, tắt từ 65%, giữ trạng thái ở giữa.
UP/DOWN thay đổi ngưỡng mỗi lần 5%, trong 10–90%. Đổi MODE đặt trạng thái bơm
về tắt; khi quay lại AUTO, điều kiện đất khô có thể bật lại bơm.
UART: `m` đổi MODE, `p` đổi bơm MANUAL, `+`/`-` đổi ngưỡng. FIFO giữ thứ tự
nhận giữa nút và UART, tối đa 32 sự kiện chờ; không gửi liên tục vượt tốc độ xử lý.

## 5. Khi chưa thấy kết quả

| Hiện tượng | Kiểm tra |
|---|---|
| LCD sáng nhưng trống/ô đen | Chỉnh vít tương phản, SDA/SCL, GND, điện áp; xem `LCD:0x..` trên UART |
| `LCD:0x00` kéo dài | Không ACK, lỗi bus, nhiều expander cùng đáp ứng, sai chip hoặc sai nguồn; driver thử lại mỗi 2 giây |
| Có địa chỉ nhưng chữ sai | Kiểm tra mapping P0–P7 và cực tính đèn nền; ACK không xác nhận LCD hiển thị đúng |
| `ADC_OK:0` | Kiểm tra ADC, PA0, nguồn bo; ADC calibration/chuyển đổi chưa thành công |
| `CALIB` trên UART / `N:xx/60` trên LCD | Cờ hiệu chuẩn bằng 0, bơm bị khóa OFF; UP bắt đầu/đo lại |
| `%` không đổi / `ERR` sau hiệu chuẩn | Kiểm tra AO, GND, hai mốc ADC và mẫu đất |
| Rút đầu dò mà vẫn có số | Ngõ AO trôi vẫn có thể nằm trong dải hợp lệ; kiểm tra ngoài dải không bảo đảm phát hiện mọi lỗi đứt dây |
| Bơm làm bo reset | Tách đường nguồn bơm, kiểm tra dòng khởi động, diode, dây GND và tụ lọc |

Schematic/PCB cũ trong `hardware/kicad` vẫn dành cho LCD song song. **Lắp dây
theo tài liệu này; cần sửa schematic/PCB trước khi đặt mạch cho phiên bản I²C.**
Mô hình Renode hiện chưa mô phỏng backpack LCD/I²C2. Các test AUTO cũ cần build
với `SOIL_SENSOR_CALIBRATED=1`; không dùng kết quả cũ để xác nhận bộ LCD thật.

### Bản sửa thu ADC và cực tính relay — 29/11/2026

Đã build Makefile ở cả hai cấu hình và CubeIDE Debug: **0 lỗi, 0 cảnh báo**.
ARM GCC đang dùng 14.3.1. Bộ kiểm tra mã C bằng Unicorn qua **21 lượt** ở bốn
cấu hình (cờ 0; cờ 1 với mốc 3164/1576, đảo chiều 1576/3164, và 4090/1470).
Bao gồm driver relay và GPIO khởi tạo thật với HAL giả lập, khóa PUMP,
hysteresis, ADC lỗi, thời gian/đủ 60 mẫu, đo lại, tràn tick, thống kê và các dòng LCD.
Kiểm tra cấp phát bằng kernel/heap FreeRTOS thật qua trên cả ba ELF, đủ mutex
và 5 task; heap còn lần lượt 1424, 1416 và 2496 byte. Không mô phỏng scheduler,
bus hoặc motor vật lý; chưa nạp bản mới lên board.

Các file **vừa build**, đường dẫn tương đối từ gốc repo:

| Cấu hình | ELF | HEX |
|---|---|---|
| Cờ 0 — dùng ngay để thu ADC | `firmware/SmartIrrigation/build/Project.elf` | `firmware/SmartIrrigation/build/Project.hex` |
| Cờ 0 — CubeIDE Debug | `firmware/SmartIrrigation/Debug/SmartIrrigation.elf` | `firmware/SmartIrrigation/Debug/SmartIrrigation.hex` |
| Cờ 1 — kiểm tra tưới, mốc tạm 4090/1470 | `firmware/SmartIrrigation/build/calibrated/Project.elf` | `firmware/SmartIrrigation/build/calibrated/Project.hex` |

Log trong `firmware/SmartIrrigation/build/`: `adc_calibration_build.log`,
`adc_calibrated_build.log`, `adc_cubeide_build.log`, `adc_calibration_tests.log`.
Các file `build/lcd_diagnostics/*` ở mục 6 là bản sửa LCD trước đó.

**Cần kiểm tra trên mạch sau khi nạp đúng cấu hình:**

| Thao tác | Kết quả mong đợi |
|---|---|
| Cờ 0: chưa UP, WAIT, thu N:01–60, xem kết quả; thử MODE/PUMP/UART `p` | PA4 LOW, lệnh OFF, motor luôn tắt |
| Cờ 0: cố định đầu dò, nhấn UP | Chờ ít nhất 20 giây; N tăng mỗi lần đọc mới khoảng 1 giây; đủ 60 rồi luân phiên MIN/MAX/AVG/MED mỗi 2 giây |
| Cờ 0: nhấn UP khi đang đo hoặc xem kết quả | N về 00/60, bắt đầu lại chờ 20 giây, bơm vẫn OFF |
| Cờ 1: MANUAL, nhấn PUMP thành `PUMP:ON` | PA4 HIGH, motor chạy |
| Cờ 1: MANUAL, nhấn PUMP thành `PUMP:OFF` | PA4 LOW, motor tắt |
| Cờ 1: AUTO, đất dưới SET−5 / từ SET+5 trở lên | LCD và motor cùng ON / OFF; giữa hai ngưỡng giữ trạng thái |
| Cờ 1: AUTO, số đọc cảm biến không hợp lệ | Chuyển ERR, PA4 LOW, motor tắt |

## Tài liệu đối chiếu

Kiểm tra trên máy: build Makefile và STM32CubeIDE thành công, không lỗi/cảnh báo;
12 lượt kiểm tra ARM ứng dụng với HAL/queue giả lập qua ở bốn cấu hình hiệu chuẩn,
gồm cấu hình hiện tại 4090/1470. Kiểm tra khởi tạo RTOS bằng ELF đầy đủ qua ở cả
bản Makefile và bản Debug của CubeIDE. Đã đọc board bằng SWD hot-plug như mục 6;
chưa nạp bản sửa, đo bus bằng đồng hồ/oscilloscope hoặc quan sát chữ trên LCD.

- [ST: STM32F103x8/xB, pinout và giới hạn ADC](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf)
- [TI: PCF8574, điện áp logic và giao tiếp](https://www.ti.com/lit/ds/symlink/pcf8574.pdf)
- [TI: PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf)
- [TI: PCA9306, chuyển mức I²C hai chiều](https://www.ti.com/product/PCA9306)
- [Hitachi: HD44780U, timing và khởi tạo 4-bit](https://cdn-shop.adafruit.com/datasheets/HD44780.pdf)

## 6. Chẩn đoán LCD không hiện chữ (29/11/2026)

**Bằng chứng trước khi nạp bản sửa:** CubeProgrammer kết nối SWD hot-plug
100 kHz thành công, Vref 3,28 V. Ba snapshot GPIOB đều có `IDR=0xF3F8`
(PB10/PB11 đều LOW); I2C2 `SR2=0x03` (MSL/BUSY). RAM tại ErrorCode của
driver đang trên board là `0x220` = TIMEOUT (`0x20`) + WRONG_START (`0x200`).
`CFSR=HFSR=0`, CPU không ở trạng thái halt/lockup trong snapshot.
Clock dùng HSE/PLL, SYSCLK 72 MHz, APB1 36 MHz; hai chân I²C là AF open-drain.
Đây là quan sát thanh ghi, chưa phải phép đo điện áp hoặc kết luận nguyên nhân.
Mã `lcd16x02_init` và `StartdisplayTask` trong flash khớp bản Debug cũ ở các
địa chỉ đã kiểm tra; toàn bộ flash không khớp hoàn toàn ELF cũ, nên không dùng
ELF đó để suy luận thêm các biến khác hoặc khẳng định bản đang nạp là mới nhất.

**Sửa firmware:** bỏ vòng chờ DWT không giới hạn; ở I²C 100 kHz, mỗi byte port
mất ít nhất 90 µs, đủ giữ EN và chờ lệnh thường. Khởi tạo vẫn gửi 3/3/3/2,
chờ nguồn 50 ms, 5 ms sau nibble đầu, 1 ms ở hai khoảng tiếp theo, 2 ms sau clear.
Giữ mapping P0=RS, P1=RW, P2=EN, P3=BL, P4–P7=D4–D7; RW luôn LOW.
Dò đủ hai dải và giữ bitmap ACK; nhiều ACK không tự chọn. Mỗi giao dịch vẫn có
timeout 10 ms (HAL còn có timeout BUSY riêng); task thử lại sau 2 giây.
Khi có BUSY/timeout/lỗi bus, lần thử tiếp reset **ngoại vi I2C2** rồi init lại;
không phát xung GPIO và không giải phóng được đường bus do phần cứng giữ LOW.
Đọc snapshot dưới mutex rồi nhả trước mọi truyền I²C như trước.

**Nạp lại:** dùng `firmware/SmartIrrigation/build/lcd_diagnostics/Project.elf`
hoặc `.hex`; CubeIDE Debug cũng đã build mới tại `Debug/SmartIrrigation.elf`
và xuất `.hex`. Chọn đúng file trong Debug Configuration → C/C++ Application,
nạp/verify, nhấn Resume (F8) nếu dừng ở `main`. Dùng ELF cùng bản với HEX đã nạp
để đọc biến. Nếu mất kết nối: nối thêm NRST, chọn Connect under reset/Hardware
reset và SWD 100 kHz; giữ BOOT0=0. Không đổi PA13/PA14 sang GPIO.

Trong Debug → Expressions/Live Expressions, thêm:

| Biến | Cách đọc |
|---|---|
| `g_app_diag.boot_stage` | 1 HAL, 2 clock, 3 GPIO, 4 ADC, 5 UART, 6 I²C, 7 tạo RTOS, 8 scheduler, 9 đã vào display |
| `g_app_diag.tasks_created`, `.tasks_started` | `0x1F` = đủ 5 task; bit 0..4: button/sensor/control/display/UART; bit `0x08` = display |
| `g_app_diag.display_loops`, `.display_last_tick` | Phải tăng khi Resume; tick đứng thì kiểm tra `uwTick`, TIM2; `xTickCount` là tick FreeRTOS/SysTick riêng |
| `g_app_diag.display_frames_sent` | Đã gửi thành công hai dòng qua HAL; không xác nhận LCD đã hiện chữ |
| `g_app_diag.rtos_heap_free_after_init` | Makefile: 1416 byte; CubeIDE Debug: 2496 byte, do cấu hình newlib khi compile khác nhau |
| `g_app_diag.display_stack_free_words` | Mức stack trống thấp nhất đã quan sát, đơn vị word 4 byte; stack display vẫn 384 word |
| `g_app_diag.error_handler`, `.error_return_address` | Có vào Error_Handler và địa chỉ nơi gọi; xem Call Stack/Disassembly |
| `g_app_diag.assert_file`, `.assert_line`, `.stack_overflow_task` | Vị trí FreeRTOS assert hoặc tên task tràn stack nếu có |
| `g_app_diag.fault_exception`, `.cfsr`, `.hfsr`, `.bfar`, `.mmfar` | Bản chụp fault; exception 3 là HardFault; BFAR/MMFAR chỉ có nghĩa khi cờ VALID tương ứng bật |
| `g_lcd_diag.state` | 0 chưa chạy, 1 dò, 2 không ACK, 3 nhiều ACK, 4 init LCD, 5 HAL TX sẵn sàng, 6 lỗi I²C |
| `g_lcd_diag.init_attempts`, `.ack_mask` | Số lần thử; bit 0..7 = 0x20..27, bit 8..15 = 0x38..3F; 0x80 = ACK 0x27, 0x8000 = ACK 0x3F |
| `g_lcd_diag.detected_address7` | Địa chỉ ACK, giữ khi truyền/init lỗi; 0 nếu không tìm thấy hoặc có nhiều ACK |
| `g_lcd_diag.last_hal_status` | Kết quả HAL mới nhất: 0 OK, 1 ERROR, 2 BUSY, 3 TIMEOUT |
| `g_lcd_diag.last_i2c_error`, `.error_address7` | Lỗi vận hành gần nhất và địa chỉ gây lỗi, giữ qua reconnect; `0x04` NACK truyền, `0x20` timeout, `0x200` START lỗi |

NACK ở các địa chỉ không tồn tại khi scan là bình thường và không ghi đè lỗi
vận hành. Nếu cả dải không ACK, HAL F1 có thể trả ERROR mà ErrorCode=0; cần đọc
`state` và `ack_mask` cùng nhau. `state=5`/có ACK không kiểm tra được mã chip,
mapping, tương phản hoặc LCD thực sự nhận lệnh. Trạng thái UART `LCD:0x00`
cũng không phân biệt được các trường hợp lỗi; dùng các biến trên.

**Phép kiểm tra phần cứng tiếp theo, ưu tiên bus đang LOW:**

1. Ngắt nguồn trước khi đổi dây. Kiểm tra thông mạch GND LCD–Blue Pill,
   SCL–PB10, SDA–PB11 và không chập hai dây với GND/nhau. Xác nhận mã chip
   backpack, vị trí A0/A1/A2 và có bộ chuyển mức hay không.
2. Đo trực tiếp VCC–GND ở LCD khoảng 5 V, nguồn MCU khoảng 3,3 V. Chỉnh chậm
   biến trở tương phản qua toàn dải; có thể thấy ô đen khi LCD chưa init.
3. Với bộ chuyển mức đúng như mục 2, đo khi bus rỗi: SCL/SDA phía LV khoảng
   3,3 V và phía HV khoảng 5 V. Kiểm tra điện trở pull-up từng đường ở từng
   phía khi đã ngắt nguồn; không dùng chế độ đo điện trở trên mạch đang cấp điện.
4. Nếu vẫn LOW: ngắt nguồn, tháo dây bus phía LCD, cấp lại và đo riêng từng
   phía có pull-up; tiếp tục tách bộ chuyển mức để tìm phía giữ LOW. Phía không
   có pull-up có thể trôi, nên không kết luận hỏng chỉ từ số đo ở phía đó.
5. Nếu đã ACK/HAL TX mà không chữ: kiểm tra hàn chân backpack–LCD và mapping
   P0–P7 bằng thông mạch khi ngắt nguồn, rồi đối chiếu `LCD_PCF_*`. Không tự
   thử mapping ngẫu nhiên. Nếu có logic analyzer, kiểm tra START/ACK, clock
   khoảng 100 kHz và xung EN trên backpack.

Kết quả build/test không xác nhận hiển thị trên mạch thật. Lần đọc SWD thành công
hiện tại cũng chưa giải thích được lỗi mất kết nối ST-LINK từng xảy ra.
