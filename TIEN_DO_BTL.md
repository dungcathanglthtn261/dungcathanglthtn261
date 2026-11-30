# TIẾN ĐỘ BÀI TẬP LỚN — SMART IRRIGATION

**Ngày tổng hợp:** 28/11/2026.  
**Mục đích:** bàn giao để tiếp tục bằng Codex trong VS Code.  
**Phạm vi:** tổng hợp cuộc trò chuyện hiện có, mã nguồn và tài liệu đọc được; không triển khai thêm hoặc thay đổi phương án trong lần bàn giao này.

> **Cập nhật 29/11/2026:** mặc định nguồn hiện là `SOIL_SENSOR_CALIBRATED=0`, bơm luôn OFF. UP chờ 20 giây rồi thu 60 mẫu ADC mới ở 1 Hz; LCD luân phiên MIN/MAX/AVG/MED, UP đo lại. Giữ nguyên mốc tạm **4090/1470**, không tự ghi đè. Theo kết quả NO–COM người dùng cung cấp, đã sửa relay sang **PA4 HIGH = ON, LOW = OFF**, đồng bộ khởi tạo và CubeMX. Makefile cờ 0/cờ 1 và CubeIDE Debug đã build, 21 lượt kiểm tra ARM và khởi tạo FreeRTOS trên ba ELF đã qua. **Chưa nạp hoặc kiểm tra bản mới trên mạch.** Xem mục 8; các mục trước đó là ghi nhận bàn giao ngày 28/11 và có thể mô tả cấu hình cũ.

## 1. Thông tin BTL

### 1.1. Môn học, đề tài và nhóm

| Nội dung | Thông tin |
|---|---|
| Môn học | Lập trình Hệ thống nhúng |
| Đề tài | Hệ thống tưới cây tự động — Smart Irrigation System |
| Trường | HCMUT, theo README của project |
| Học kỳ | HK261, theo README và báo cáo mô phỏng |
| Nhóm | Dũng, Ca, Thắng, theo README |
| Giảng viên, lớp, mã môn | Chưa xác định |
| Hạn nộp | Chưa xác định |

### 1.2. Mục tiêu và chức năng đang triển khai

Theo mã nguồn và tài liệu project:

- Đọc cảm biến độ ẩm qua ADC, quy đổi thành thang tương đối 0–100%.
- Tưới tự động ở chế độ AUTO.
- Điều khiển bơm bằng tay ở chế độ MANUAL.
- Chỉnh ngưỡng bằng nút UP/DOWN.
- Hiển thị độ ẩm, ngưỡng, chế độ và lệnh bật/tắt bơm trên LCD 16×2.
- Gửi trạng thái và nhận lệnh qua UART.
- Tổ chức chương trình bằng FreeRTOS, có mutex bảo vệ dữ liệu và hàng đợi sự kiện.
- Xử lý trạng thái chờ số đo, cảm biến không hợp lệ và phục hồi.

**Giới hạn:** đây là các chức năng đã thể hiện trong project, chưa được đối chiếu với bản đề bài chính thức của giảng viên.

### 1.3. Sản phẩm cần nộp

- Mã nguồn firmware: đang có.
- Phần cứng mô hình tưới cây: đang lắp thử, chưa xác nhận hoàn thiện.
- Báo cáo: có báo cáo mô phỏng; chưa xác định đã có báo cáo BTL hoàn chỉnh.
- Bản đặc tả: người dùng đã yêu cầu lập và đưa vào project, nhưng chưa tìm thấy file đặc tả riêng trong cây project hiện tại.
- Video demo, slide thuyết trình, mẫu báo cáo, rubric chấm điểm, yêu cầu PCB/Gerber: **Chưa xác định**.
- Chưa có căn cứ khẳng định các mục trên đều là sản phẩm bắt buộc theo đề.

## 2. Tài liệu và project đang sử dụng

### 2.1. Project chính

**Vị trí project cập nhật ngày 28/11/2026:**

- Project hiện tại: `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation`.
- Firmware hiện tại: `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation`.
- Đường dẫn cũ (lịch sử, trước khi chuyển): `C:\STM32Projects\SmartIrrigation-Main`.
- Đã chuyển nguyên working tree, gồm `.git`, file ẩn, modified, untracked và dữ liệu bị Git ignore.
- Chỉ thay đổi vị trí; chưa build, nạp hoặc sửa chức năng trong lần chuyển này.
- Đối chiếu sau chuyển: giữ nguyên 19 file modified và 9 file untracked ban đầu; `TIEN_DO_BTL.md` có sẵn ở đích nay nằm trong repo nên là file untracked bổ sung thứ 10. Nhánh và commit không đổi.

**Thư mục cần mở trong VS Code:**

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation
```

**Thư mục firmware:**

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation
```

Đường dẫn ban đầu người dùng cung cấp:

```text
C:\STM32Projects\SmartIrrigation
```

Đây là đường dẫn cũ; phiên trước xác nhận không còn dùng. Ở lần bàn giao trước, project nằm tại `SmartIrrigation-Main`; vị trí hiện tại đã được cập nhật ở đầu mục này.

### 2.2. Trạng thái Git đã đọc lại ngày 28/11/2026

- Nhánh hiện tại: `hardware/lcd-i2c-mh-sensor`.
- Commit HEAD: `9e054f5`.
- Nội dung commit: `Remove unused pre-CubeMX firmware draft (firmware/app)`.
- Working tree chưa sạch: có **19 mục modified** và **9 mục untracked**, trong đó có thư mục `tests/`.
- Các thay đổi phần cứng I²C/MH và cấu hình hiệu chuẩn chưa được phản ánh đầy đủ chỉ bằng commit HEAD.

Các file untracked quan trọng:

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\docs\lap-mach-MH-LCD-I2C.md
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Inc\i2c.h
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Inc\input_events.h
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\i2c.c
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\input_events.c
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Drivers\STM32F1xx_HAL_Driver\Inc\stm32f1xx_hal_i2c.h
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Drivers\STM32F1xx_HAL_Driver\Src\stm32f1xx_hal_i2c.c
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\tests\
```

Ngoài ra có một file thiết lập CubeIDE untracked:

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\.settings\com.st.stm32cube.ide.mcu.sfrview.prefs
```

**Lưu ý:** chỉ clone lại repository hoặc checkout commit HEAD có thể làm thiếu trạng thái đang làm. Không xóa file untracked hoặc khôi phục hàng loạt file modified.

### 2.3. Tài liệu chính đã đọc

| Đường dẫn | Nội dung và giới hạn |
|---|---|
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\README.md` | Tổng quan, chức năng, mô phỏng, PCB; còn nhiều thông tin của bản cũ |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\CLAUDE.md` | Kiến trúc, phân công file, lưu ý Git và build |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\README.md` | Firmware MH + LCD I²C; phần hiệu chuẩn mặc định chưa cập nhật theo lần đo mới |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\docs\lap-mach-MH-LCD-I2C.md` | Bảng nối dây, nguồn, LCD, relay, hiệu chuẩn; còn mô tả cấu hình mặc định cũ |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\docs\bao-cao-mo-phong-renode.md` | Báo cáo mô phỏng ngày 17/11/2026, liên quan phiên bản trước |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\tests\run_hardware_checks.py` | Kiểm thử mã C bằng CPU ARM giả lập, HAL/queue giả |

### 2.4. Các file chương trình chính

Các đường dẫn dưới đây đều nằm trong firmware chính:

| File | Vai trò |
|---|---|
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Inc\app_config.h` | Chu kỳ task, hiệu chuẩn ADC, cấu hình LCD |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Inc\app_types.h` | Enum chế độ, nút và dữ liệu dùng chung |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Inc\main.h` | Định nghĩa chân relay, nút |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\freertos.c` | Tạo và thực thi 5 task |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\irrigation_control.c` | Máy trạng thái, ngưỡng và điều khiển bơm |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\soil_sensor.c` | Đọc, lấy trung bình và quy đổi ADC |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\button.c` | Chống dội và bắt lần nhấn |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\input_events.c` | Hàng đợi sự kiện nút/UART |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\relay_pump.c` | Xuất lệnh relay |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\lcd16x02.c` | Driver LCD qua PCF8574/PCF8574A |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Core\Src\uart_comm.c` | Gửi trạng thái, nhận lệnh UART |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\SmartIrrigation.ioc` | Cấu hình CubeMX |
| `C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\Makefile` | Build firmware bằng ARM GCC |

Các file khởi tạo ngoại vi: `adc.c`, `gpio.c`, `i2c.c`, `usart.c`, `main.c` trong cùng thư mục `Core\Src`.

### 2.5. Mô phỏng và thiết kế cũ

**Renode:**

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\irrigation.repl
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\irrigation.resc
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation\test_irrigation.resc
```

Mô hình chưa mô phỏng backpack LCD I²C. Các giá trị ADC minh họa cũ không còn phù hợp trực tiếp với hai mốc 4090/1470.

**Mokxi/Wokwi:**

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\simulation\mokxi\sketch.ino
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\simulation\mokxi\sketch_mokxi.ino
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\simulation\mokxi\diagram.json
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\simulation\mokxi\diagram_mokxi_native.json
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\simulation\mokxi\mokxi_project.json
```

Đây là mã/mô hình tham khảo Arduino, không thay thế firmware STM32 HAL + FreeRTOS.

README ghi đường dẫn mô phỏng [Mokxi](https://app.mokxi.com/p/RN2hMLpKIqXbyVL_). Chưa mở lại hoặc kiểm tra hoạt động đường dẫn trong lần bàn giao.

**KiCad cũ:**

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\hardware\kicad\smart_irrigation.kicad_pro
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\hardware\kicad\smart_irrigation.kicad_sch
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\hardware\kicad\smart_irrigation.kicad_pcb
```

Tài liệu mô tả PCB 100×100 mm, hai lớp, LCD song song. Đây **không phải bản đã xác nhận phù hợp với LCD I²C và lựa chọn hàn board đục lỗ một mặt hiện tại**.

### 2.6. Các sơ đồ minh họa đã có

Thư mục:

```text
C:\Users\user\.codex\visualizations\2026\11\12\01a1cdf7-bec3-7950-bf7e-b9f4a61f3358
```

Các file xác nhận tồn tại:

- `smart-irrigation-board-layout.html`
- `smart-irrigation-board-preview.html`
- `smart-irrigation-full-wiring.html`
- `button-pin-wiring.html`

Đây là minh họa đề xuất, không chứng minh mạch thật đã được nối đúng. Trong sơ đồ toàn hệ thống có mô tả bơm 5 V; **điện áp bơm thật chưa được xác nhận**, không lấy chi tiết này làm thông số đã chốt.

### 2.7. Tài liệu khác và giới hạn đọc

- Workspace của cuộc trò chuyện:

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded
```

- Có `Lap_trinh_He_thong_nhung\02_Exercises\FreeRTOS_BaiNop\README.md`, mô tả một bài điều khiển động cơ DC dự kiến dùng STM32L476VG. Đã đọc phần đầu để phân biệt. **Không phải project SmartIrrigation**, không nhập board/chân/tiến độ của bài này vào BTL tưới cây.
- Có tài liệu tổng hợp môn học:

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\01_Slides\He_thong_kien_thuc_Lap_trinh_he_thong_nhung.md
```

Đã đọc phần đầu. Đây là tài liệu học chung, không xác nhận yêu cầu riêng của BTL.

- Có một số PDF môn học trong `tmp\course_extract`; chưa đọc toàn bộ PDF trong lần bàn giao.
- Chưa tìm thấy bản đề BTL chính thức, rubric, slide yêu cầu BTL hoặc đặc tả riêng trong cây SmartIrrigation hiện tại.
- Các ảnh đính kèm trước đây có đường dẫn tạm trong `C:\Users\user\AppData\Local\Temp`; chưa xác minh chúng còn tồn tại.
- Lịch sử được dùng gồm các tin nhắn đang hiển thị, kết quả công cụ và phần tóm tắt phiên trước. Không có bản xuất đầy đủ mọi câu trả lời cũ; không suy diễn nội dung bị thiếu.
- Các trang linh kiện người dùng từng yêu cầu tra: [IC Đây Rồi](https://icdayroi.com/), [Thế Giới IC](https://www.thegioiic.com/). Chưa xác định danh sách link mua hàng cuối cùng hoặc linh kiện đã mua từ các link đó.

## 3. Các quyết định đã chốt

### 3.1. Phương án triển khai

- Tiếp tục project SmartIrrigation hiện có.
- Nền tảng firmware: STM32 HAL + FreeRTOS, CMSIS-RTOS v1.
- Phiên bản phần cứng đang làm dùng cảm biến MH ngõ AO và LCD có I²C backpack.
- Người dùng xác nhận đã có LCD kèm I²C.
- Người dùng chọn **hàn board đục lỗ, PCB phủ xanh một mặt**.
- Chưa có xác nhận đã hàn xong board.
- Tạm dùng không khí và nước để hiệu chuẩn vì chưa có đất.
- Các đề xuất sửa UART, đổi cách hiển thị CAL/SET và thêm tùy chọn cực tính relay **chưa được triển khai**.

### 3.2. Phần cứng và công cụ

| Thành phần | Trạng thái xác định |
|---|---|
| MCU/board trong project | STM32F103C8T6 Blue Pill |
| Cảm biến | Mô tả hiện tại là MH, có AO/DO/VCC/GND; chưa xác minh đầy đủ mã module và thông số nguồn |
| LCD | Người dùng có LCD kèm I²C; firmware giả định PCF8574/PCF8574A |
| Chip backpack LCD thật, địa chỉ I²C thật | Chưa xác định |
| Relay | Người dùng ghi “TONGLING JOC-3FF-s-z”; trao đổi có cách gọi JQC-3FF-S-Z; cần đọc lại nhãn thật |
| Điện áp module relay, cực tính H/L, tương thích IN 3,3 V | Chưa xác định bằng phép thử đã ghi nhận |
| Bơm | Đã lắp thử; điện áp, dòng định mức và dòng khởi động chưa xác định |
| Adapter | Người dùng báo 12 V–1 A |
| Mạch nguồn | Ban đầu người dùng ghi HW-288; trao đổi sau nhận diện là HW-228, cần kiểm tra mã in trên bo |
| ST-LINK | Dùng cho phương án nạp/debug; phiên bản cụ thể chưa xác định |
| USB–UART | Đã bàn CP2102; lần xác nhận gần nhất người dùng chưa lắp UART |
| Đồng hồ đo điện | Người dùng xác nhận có |
| STM32CubeIDE | Có bộ cài tại `D:\ST\STM32CubeIDE_2.2.0\STM32CubeIDE` |
| STM32CubeMX | Có sử dụng qua `.ioc`; phiên bản chưa xác định |
| FreeRTOS | CMSIS-RTOS v1; phiên bản kernel chưa xác minh |
| Renode | Báo cáo cũ ghi v1.17.0; chưa xác nhận bản cài đang dùng trên Windows |

Bộ ARM GCC đã dùng build trong cuộc trò chuyện:

```text
D:\ST\STM32CubeIDE_2.2.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740\tools\bin
```

GNU Make đã dùng:

```text
D:\ST\STM32CubeIDE_2.2.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.200.202604021615\tools\bin\make.exe
```

Tên gói toolchain chứa `14.3.rel1`; chưa lấy kết quả `gcc --version` để ghi phiên bản executable chính xác. Phiên bản GCC 14.2.1 trong báo cáo Renode thuộc môi trường mô phỏng cũ.

### 3.3. Bảng chân theo code hiện tại

Bảng này xác nhận **cấu hình phần mềm và cách nối đã hướng dẫn**, không xác nhận mọi dây thực tế đã được cắm đúng.

| Chức năng | Chân STM32 | Kết nối |
|---|---|---|
| Cảm biến analog | PA0 / ADC1_IN0 | AO cảm biến |
| Relay | PA4 | IN module, chỉ nối trực tiếp nếu nhận logic 3,3 V |
| MODE | PB5 | Nút nối xuống GND khi nhấn |
| UP | PB6 | Nút nối xuống GND khi nhấn |
| DOWN | PB7 | Nút nối xuống GND khi nhấn |
| PUMP | PB8 | Nút nối xuống GND khi nhấn |
| LCD SCL | PB10 / I²C2_SCL | Qua chuyển mức nếu LCD/backpack chạy 5 V |
| LCD SDA | PB11 / I²C2_SDA | Qua chuyển mức nếu LCD/backpack chạy 5 V |
| UART TX | PA2 / USART2_TX | RX của USB–UART |
| UART RX | PA3 / USART2_RX | TX của USB–UART |
| SWDIO | PA13 | SWDIO của ST-LINK |
| SWCLK | PA14 | SWCLK của ST-LINK |
| GND logic | GND | GND chung cho cách đấu module đang hướng dẫn |

Các hướng dẫn điện đã thống nhất trong trao đổi:

- Cảm biến cấp 3,3 V nếu module hỗ trợ; AO vào PA0 phải phù hợp miền ADC 0–3,3 V khi MCU chạy 3,3 V.
- DO cảm biến để trống.
- LCD 5 V dùng bộ chuyển mức I²C hai chiều phù hợp; chưa xác nhận người dùng đã lắp bộ chuyển mức.
- Không cấp 12 V trực tiếp vào chân 5V/3V3 của Blue Pill.
- Không nối chồng nguồn USB và nguồn ngoài khi chưa kiểm tra đường nguồn của board.
- BOOT0 giữ ở 0 để khởi động chương trình trong Flash.
- Nguồn bơm phải theo thông số bơm thật.

Đấu tiếp điểm relay đã hướng dẫn:

```text
(+) nguồn bơm → COM
NO → (+) bơm
(−) bơm → (−) nguồn bơm
NC để trống
```

Diode chống xung đã được đề xuất mắc song song bơm DC, đầu có vạch về cực dương. **Chưa xác nhận đã lắp**, chưa chọn mã diode theo dòng bơm.

### 3.4. Cấu hình hiệu chuẩn mới nhất

Đọc lại ngày 28/11/2026, file `app_config.h` đang có:

```c
#define SOIL_SENSOR_CALIBRATED     1U
#define SOIL_ADC_DRY            4090U
#define SOIL_ADC_WET            1470U
#define SOIL_ADC_MARGIN          300U
#define SOIL_AVERAGE_SAMPLES       8U
```

Nguồn số đo: người dùng báo không khí khoảng 4090, trong nước khoảng 1470, có dao động quanh hai giá trị.

- 4090 tương ứng mốc tương đối 0%.
- 1470 tương ứng mốc tương đối 100%.
- Code quy đổi tuyến tính, chặn kết quả trong 0–100%.
- Khoảng 26 ADC tương ứng 1%.
- Đây chưa phải hiệu chuẩn độ ẩm đất thực tế.
- Khi có đất phải đo lại hai mốc phù hợp.
- Không khôi phục các giá trị mẫu cũ 3164/1576 làm cấu hình phần cứng hiện tại.

### 3.5. Cấu trúc chương trình và task

| Task | Khoảng chờ mỗi vòng | Ưu tiên | Stack khai báo |
|---|---:|---|---:|
| Button | 20 ms | Normal | 128 |
| Sensor | 1000 ms | Normal | 128 |
| Control | 100 ms | AboveNormal | 128 |
| Display | 200 ms | BelowNormal | 384 |
| UART | 1000 ms | BelowNormal | 384 |

Các giá trị stack là tham số khai báo trong project, không phải số byte sử dụng thực tế đã đo.

- Dữ liệu chung: `system_data_t`, bảo vệ bằng `systemDataMutex`.
- Display/UART lấy snapshot rồi nhả mutex trước khi thực hiện I/O.
- Nút và UART đưa sự kiện vào FIFO 32 phần tử.
- Control lấy tối đa 32 sự kiện mỗi vòng.
- Chống dội: 3 mẫu, chu kỳ lấy mẫu nút 20 ms.
- Heap FreeRTOS: 8192 byte.
- Clock theo cấu hình: HSE 8 MHz, PLL ×9, SYSCLK 72 MHz.
- ADC clock chia APB2 cho 6; thời gian lấy mẫu 239,5 chu kỳ.
- UART: USART2, 115200, 8-N-1.
- I²C2: 100 kHz.

### 3.6. Chế độ và thao tác nút

Thứ tự enum đang dùng:

```text
AUTO = 0, MANUAL = 1, IDLE = 2, ERROR = 3
```

- IDLE: chờ số đo hợp lệ đầu tiên, sau đó vào AUTO.
- AUTO: bật dưới `SET − 5`, tắt từ `SET + 5`; ở giữa giữ trạng thái.
- ERROR: AUTO gặp dữ liệu không hợp lệ thì tắt lệnh bơm; có dữ liệu hợp lệ lại thì về AUTO.
- MANUAL: nút PUMP đổi lệnh bật/tắt bơm.

| Nút | Hành vi trong code |
|---|---|
| MODE | MANUAL → AUTO; IDLE/AUTO/ERROR → MANUAL |
| UP | SET +5%, tối đa 90% |
| DOWN | SET −5%, tối thiểu 10% |
| PUMP | Đổi bật/tắt khi ở MANUAL; bị bỏ qua ở chế độ khác |

Đổi trạng thái đặt lệnh bơm về OFF; sau khi vào AUTO, điều kiện khô có thể bật lại bơm. SET mặc định 60%, nên bật dưới 55%, tắt từ 65%.

Relay trong code vẫn cố định **LOW = ON, HIGH = OFF**. LCD hiển thị lệnh phần mềm, không có cảm biến phản hồi xác nhận bơm thật đang chạy.

### 3.7. LCD và UART

LCD giả định backpack:

```text
P0=RS, P1=RW, P2=EN, P3=Backlight, P4..P7=D4..D7
```

- `LCD_I2C_ADDRESS = 0`: tự tìm một expander trong `0x20–0x27` hoặc `0x38–0x3F`.
- Chưa xác định địa chỉ thực tế.
- Mất kết nối thì driver thử khởi tạo lại khoảng mỗi 2 giây.
- Khi dữ liệu hợp lệ: dòng đầu dạng `SOIL... SET...`.
- Khi chưa hiệu chuẩn và ADC đọc được: `ADC:xxxx CALIB`.
- Khi cảm biến không hợp lệ: `SOIL ERR SET...`.
- Dòng hai: chế độ và `PUMP:ON/OFF`.
- Cấu hình mới đã bật hiệu chuẩn; không mặc định rằng sau nạp vẫn thấy `CALIB`.

UART nhận:

```text
m/M: MODE
p/P: PUMP
+: UP
-: DOWN
```

Gói gửi hiện có các trường:

```text
SOIL, ADC, ADC_OK, SET, MODE, PUMP, LCD
```

### 3.8. Yêu cầu riêng của giảng viên

**Chưa xác định.** Chưa có nội dung đã kiểm chứng về yêu cầu riêng của cô, thư viện bắt buộc/cấm dùng, board bắt buộc, số task bắt buộc hoặc cách chấm điểm.

## 4. Tiến độ hiện tại

Quy ước: “đã kiểm tra” luôn ghi rõ phạm vi. Build hoặc mô phỏng không đồng nghĩa đã chạy đúng trên phần cứng.

| Hạng mục | Trạng thái | Kết quả/bằng chứng | Việc còn lại |
|---|---|---|---|
| Xác định project chính | Đã hoàn thành và đã kiểm tra | Đọc được cây nguồn, Git, nhánh hiện tại | Tiếp tục trên đúng thư mục |
| Firmware 5 task | Đã thực hiện; đã kiểm tra build | Có task, driver, mutex, FIFO trong nguồn | Kiểm thử trên board |
| Cấu hình MH + LCD I²C | Đã thực hiện nhưng chưa xác nhận phần cứng | PA0, PB10/PB11 trong mã và tài liệu | Đối chiếu module, nguồn và dây thật |
| Đo ADC không khí/nước | Đã hoàn thành bước lấy số theo xác nhận người dùng | Khoảng 4090/1470, có dao động | Xác nhận độ ổn định, hiệu chuẩn lại khi có đất |
| Nhập hai mốc tạm, bật cờ hiệu chuẩn | Đã hoàn thành và đã kiểm tra nội dung file | `app_config.h` có 4090/1470 và cờ 1 | Nạp và kiểm tra thực tế |
| Build sau hiệu chuẩn | Đã hoàn thành và đã kiểm tra trên máy | Build phiên trước thành công; còn ELF/HEX/BIN ngày 22/11/2026 | Không coi là đã nạp board |
| Nạp bản hiệu chuẩn mới | Chưa xác định đã thực hiện | Chỉ có hướng dẫn nạp, chưa có xác nhận kết quả | Nạp, ghi rõ bản và kết quả |
| AUTO trên mạch thật với mốc mới | Chưa kiểm tra/xác nhận | Chưa có kết quả sau cập nhật | Thử không khí/nước khi chưa nối bơm |
| Nút và LCD trên mạch thật | Đang kiểm tra, chưa chốt | Từng thấy MAN/ERR; LCD có lúc sáng nhưng không chữ | Kiểm tra lần lượt và ghi kết quả |
| Relay và bơm | Đang kiểm tra, chưa giải quyết | Bơm từng chạy khi LCD báo OFF | Xác định H/L, COM–NO, mức IN |
| Nguồn | Đang kiểm tra, chưa giải quyết | Đèn nguồn từng nhấp nháy cả khi chưa tải | Đo điện áp, kiểm tra adapter/module |
| UART vật lý | Chưa lắp theo xác nhận gần nhất | Người dùng nói chưa lắp UART | Lắp khi cần, kiểm tra mức logic |
| Sửa kéo lên PA3 và xử lý lỗi UART | Mới được đề xuất, chưa thực hiện | Nguồn vẫn `GPIO_NOPULL`, callback vẫn xóa `tx_busy` | Sửa có kiểm thử khi tiếp tục |
| Đổi CAL/SET trên LCD, thêm cấu hình H/L | Mới được đề xuất, chưa thực hiện | Chưa thấy thay đổi tương ứng | Xác định nhu cầu rồi triển khai |
| Sơ đồ/bảng dây | Đã thực hiện ở mức tài liệu | Có bảng trong chat, tài liệu và HTML | Đối chiếu dây thật, loại bỏ giả định chưa xác nhận |
| KiCad cũ | Đã có thiết kế; kiểm tra chỉ được ghi trong tài liệu | README ghi ERC/DRC cũ | Không dùng để đặt mạch I²C hiện tại |
| Hàn board một mặt | Đã chọn phương án; chưa xác nhận bắt đầu/hoàn tất | Người dùng chọn board đục lỗ phủ xanh một mặt | Chốt mạch thử rồi bố trí, hàn |
| Renode | Có kết quả lịch sử theo tài liệu | Tài liệu ghi 13/13; báo cáo cũ thuộc commit khác | Chạy lại với cấu hình phù hợp nếu cần |
| Kiểm thử ARM với HAL giả | Có script; tài liệu ghi đã đạt 9 lượt ở cấu hình cũ | Script hiện vẫn dùng 3164/1576 và chiều đảo | Chưa xác nhận kiểm thử mốc 4090/1470 |
| Báo cáo BTL cuối, video, slide | Chưa xác định; chưa có bằng chứng hoàn thành | Có báo cáo mô phỏng riêng | Đối chiếu yêu cầu nộp |
| Đề bài/đặc tả chính thức | Chưa xác minh được file | Có yêu cầu lập đặc tả trong lịch sử | Tìm lại file và đối chiếu với đề |

### Bằng chứng build gần nhất trong cuộc trò chuyện

Build sau cập nhật hiệu chuẩn đã trả mã thoát 0, với:

```text
text = 24000
data = 156
bss  = 11736
```

Đầu ra nằm ngoài project:

```text
C:\Users\user\.codex\visualizations\2026\11\12\01a1cdf7-bec3-7950-bf7e-b9f4a61f3358\firmware-review-build\Project.elf
C:\Users\user\.codex\visualizations\2026\11\12\01a1cdf7-bec3-7950-bf7e-b9f4a61f3358\firmware-review-build\Project.hex
C:\Users\user\.codex\visualizations\2026\11\12\01a1cdf7-bec3-7950-bf7e-b9f4a61f3358\firmware-review-build\Project.bin
```

Các file còn tồn tại khi đọc ngày 28/11/2026, thời gian sửa ghi ngày 22/11/2026. Không build lại trong lần bàn giao này.

## 5. Vấn đề đang gặp

### 5.1. Chỉ thấy MAN và ERR

**Hiện tượng:** người dùng báo code/màn hình chỉ có MAN và ERR.

**Nguyên nhân đã xác định trong cấu hình trước:**

- `SOIL_SENSOR_CALIBRATED = 0`.
- Hàm quy đổi trả dữ liệu không hợp lệ.
- MODE từ MANUAL vào AUTO, rồi Control đổi ngay sang ERROR trong cùng vòng xử lý.
- LCD khó thấy trạng thái AUTO trung gian.

**Đã làm:** nhập mốc 4090/1470, bật cờ hiệu chuẩn 1, build thành công.

**Chưa xác nhận:** đã nạp bản mới và hết hiện tượng. Không tiếp tục kết luận nguồn hiện tại chỉ có hai chế độ.

### 5.2. LCD sáng nhưng không có chữ

Người dùng từng báo:

- Đèn nền sáng, không có chữ.
- Đã thử chỉnh tương phản.
- Sau chỉnh có ô vuông đen nhưng chưa có chữ.
- Có đồng hồ đo.

Đã hướng dẫn kiểm tra nguồn LCD, SCL/SDA, GND, tương phản, địa chỉ và backpack. **Chưa có số đo điện áp hoặc kết quả cuối xác nhận khắc phục**.

Sau đó người dùng báo MAN/ERR và cung cấp ADC, nhưng chưa ghi rõ việc này có nghĩa LCD đã ổn định trở lại hay số ADC được lấy bằng cách nào.

### 5.3. Bơm chạy trong khi LCD báo PUMP:OFF

Đây là vấn đề chưa giải quyết dứt điểm.

Các khả năng đã bàn:

- Đấu COM–NC thay vì COM–NO.
- Module kích HIGH trong khi firmware kích LOW.
- IN không nhận đúng mức OFF 3,3 V.
- Vấn đề nguồn, dây hoặc module.

Chưa có phép thử xác nhận nguyên nhân. Không tự đảo cực tính trong code chỉ dựa vào tên relay hoặc tiếng “tạch”.

### 5.4. Nguồn nhấp nháy

- Mạch từng nhấp nháy khi cấp điện.
- Người dùng nghi mạch nguồn chuyển 12 V sang 5 V/3,3 V.
- Người dùng báo chỉ nối adapter 12 V–1 A với module nguồn, chưa tải, LED vẫn nhấp nháy đỏ.
- Chưa có số đo điện áp, phép thử adapter khác hoặc xác nhận thay module.

Không coi nguồn đã ổn.

### 5.5. UP/DOWN khó thấy tác dụng

Ở cấu hình chưa hiệu chuẩn, LCD ưu tiên `ADC:xxxx CALIB`, không hiện SET dù code vẫn thay đổi ngưỡng.

- Đề xuất trước: hiện cả ADC và SET hoặc đổi cách hiển thị.
- Chưa sửa giao diện này.
- Với cờ hiệu chuẩn hiện tại là 1, khi cảm biến hợp lệ nhánh LCD sẽ hiện SOIL và SET; cần kiểm tra sau nạp trước khi quyết định sửa thêm.

### 5.6. Hai điểm UART phát hiện khi đọc code

1. PA3 đang `GPIO_NOPULL`, trong khi UART vẫn bật nhận lệnh. Khi không nối USB–UART, RX bị thả nổi có nguy cơ nhận nhiễu. Chưa chứng minh đây là nguyên nhân sự cố thực tế.
2. `HAL_UART_ErrorCallback()` xóa `tx_busy` ngay cả khi chỉ lỗi nhận. Lỗi RX không nhất thiết dừng TX; nếu có lần gửi mới khi TX cũ chưa xong, có nguy cơ ghi đè bộ đệm.

Cả hai vẫn chưa sửa. Điểm thứ hai là rủi ro có điều kiện, chưa có tái hiện trên board.

### 5.7. Giới hạn phát hiện mất cảm biến

Kiểm tra ngoài dải ADC không bảo đảm phát hiện mọi trường hợp rút đầu dò hoặc AO trôi.

Với mốc không khí gần mức tối đa ADC, không được coi số ADC cao hoặc phần trăm 0% là bằng chứng chắc chắn cảm biến còn kết nối. Chưa có thiết kế phát hiện đứt dây đầy đủ.

### 5.8. Tài liệu và mô phỏng chưa đồng bộ

- README/CLAUDE/hướng dẫn còn mô tả cờ hiệu chuẩn 0 hoặc mốc mẫu cũ.
- README vẫn có bảng chân LCD song song.
- KiCad chưa đổi sang LCD I²C.
- Renode chưa mô phỏng LCD I²C.
- Script kiểm thử ARM chưa có cấu hình 4090/1470.
- Sơ đồ minh họa từng ghi bơm 5 V, nhưng điện áp bơm thật chưa được xác nhận.

## 6. Các bước tiếp theo

Các bước dưới đây là việc cần làm sau bàn giao, chưa được thực hiện trong lần tổng hợp này.

| Ưu tiên | Việc cần làm | Phụ thuộc | Dấu hiệu hoàn thành |
|---|---|---|---|
| 1 | Mở đúng repo, đọc tài liệu, kiểm tra Git và cấu hình hiện tại | Không | Xác nhận đúng nhánh, giữ đủ file modified/untracked, thấy cờ 1 và mốc 4090/1470 |
| 2 | Xác minh phần cứng thật và nguồn, tạm ngắt bơm | Bước 1 | Có mã module, thông số nguồn/bơm, điện áp đo thực tế và nguồn ổn định |
| 3 | Build lại đúng working tree để chuẩn bị nạp | Bước 1 | Có build thành công và xác định đúng ELF/HEX vừa tạo |
| 4 | Nạp, kiểm tra LCD và ADC với bơm chưa nối | Nguồn ổn, bước 3 | LCD ổn định; không khí gần 0%, nước gần 100%; ghi nhận bản đã nạp |
| 5 | Kiểm tra MODE, UP, DOWN, PUMP ở mức lệnh | Bước 4 | MODE đúng chế độ, SET đổi ±5%, PUMP chỉ tác dụng ở MANUAL |
| 6 | Xác định relay LOW/HIGH, mức IN và COM/NO | Nguồn ổn; hiểu trạng thái lệnh | Relay nhả/kích khớp lệnh OFF/ON, tiếp điểm được xác định |
| 7 | Nếu cần, sửa UART/cấu hình relay/hiển thị theo kết quả kiểm tra | Có bằng chứng từ các bước trên | Build và kiểm thử trường hợp vừa sửa đạt |
| 8 | Nối bơm, thử tải và sụt nguồn | Bước 6 đạt; biết thông số bơm | Bơm chỉ chạy khi có lệnh, không reset/nhấp nháy nguồn |
| 9 | Hiệu chuẩn lại bằng đất khi có đất | Cảm biến và nguồn ổn | Có hai mốc mới, điều kiện đo và kết quả AUTO thực tế |
| 10 | Hàn board đục lỗ phủ xanh một mặt | Mạch thử chạy đúng | Đo thông mạch/không chập, chạy lại toàn bộ chức năng sau hàn |
| 11 | Đồng bộ tài liệu, sơ đồ, bài kiểm thử và báo cáo | Có kết quả kiểm tra mới | Tài liệu đúng phiên bản, mỗi kết quả có bằng chứng |
| 12 | Chốt sản phẩm nộp và thời hạn với đề chính thức | Có đề/rubric | Có checklist nộp, hạn nộp và phân công rõ |

### Bước đầu tiên khi tiếp tục trong VS Code

Mở:

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation
```

Sau đó chỉ đọc và kiểm tra:

```powershell
git -C 'C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation' status --short
git -C 'C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation' branch --show-current
```

Đọc `CLAUDE.md`, `docs\lap-mach-MH-LCD-I2C.md` và `Core\Inc\app_config.h` trong firmware chính.

**Chưa nạp hoặc bật bơm ngay.** Trước thao tác phần cứng, xác nhận người dùng đã thử gì từ sau lần bàn giao, đặc biệt nguồn, LCD và relay.

### Build và kiểm thử đã có trong project

Chạy tại:

```text
C:\Users\user\OneDrive - hcmut.edu.vn\Documents\ChatGPT\embeded\Lap_trinh_He_thong_nhung\03_BTL\Smart_Irrigation\firmware\SmartIrrigation
```

Nếu công cụ đã có trên PATH:

```powershell
make
```

Nếu chưa có trên PATH, dùng đường dẫn công cụ đã ghi ở mục 3.2 và biến `GCC_PATH` của Makefile.

Renode:

```powershell
renode --console --disable-gui -e "include @test_irrigation.resc"
```

Không dùng kết quả cũ hoặc ADC mẫu cũ để kết luận bản hiệu chuẩn mới đạt. Cần kiểm tra lại dữ liệu test; không sửa hiệu chuẩn thật về giá trị cũ chỉ để test cũ qua.

Kiểm thử ARM:

```text
python tests/run_hardware_checks.py --gcc <đường-dẫn-arm-none-eabi-gcc>
```

Chạy từ gốc repo và thay placeholder bằng đường dẫn thật. Cần Python có `unicorn`. Trong phiên rà soát trước, Python mặc định và Anaconda được kiểm tra đều chưa có `unicorn`; chưa xác minh lại môi trường hiện tại.

## 7. Lưu ý bàn giao cho Codex

### 7.1. Những thứ cần giữ nguyên trước khi có quyết định mới

- Project chính và working tree hiện tại.
- Nhánh `hardware/lcd-i2c-mh-sensor`; không tự checkout làm mất thay đổi.
- Hai mốc tạm **4090/1470**; cập nhật 29/11: cờ mặc định **0** theo yêu cầu thu ADC.
- Sơ đồ chân hiện tại, đặc biệt LCD I²C trên PB10/PB11.
- 5 task, mutex và FIFO sự kiện.
- Thứ tự enum chế độ vì bảng chuỗi LCD/UART truy cập theo enum.
- Kích thước stack Display/UART đang khai báo 384; không tự giảm.
- Đồng bộ task giữa `freertos.c` và `.ioc` khi sinh lại code.
- Makefile được duy trì thủ công; file `.c` mới cần được đưa vào `C_SOURCES`.
- Giữ các vùng USER CODE khi thao tác CubeMX.

Theo `CLAUDE.md`, Ca phụ trách phần CubeMX, nút, UART, kiểu/cấu hình và driver; Dũng phụ trách điều khiển, phần thân task, Makefile và Renode. Đây là phân công ghi trong tài liệu, chưa xác minh lại với nhóm.

### 7.2. Lưu ý Git từ tài liệu dự án

- Không merge lại nhánh `Dung` cũ hoặc nhánh dựa trên nó.
- Tài liệu cảnh báo nhánh cũ có lịch sử xóa file và có thể làm mất phần đã tích hợp.
- Tài liệu yêu cầu giữ merge commit thay vì squash khi tích hợp.
- Không xóa thư mục/file untracked vì nhiều file cần cho bản I²C đang ở trạng thái này.
- Không tạo lại `firmware/app` chỉ vì thấy tên này trong tài liệu hoặc lịch sử cũ; HEAD hiện đã bỏ bản nháp đó.

### 7.3. Thông tin còn thiếu phải xác minh

- Đề bài chính thức, yêu cầu riêng của cô, rubric và hạn nộp.
- File đặc tả đã từng được yêu cầu lưu.
- Board thực tế, chip LCD backpack, mapping và địa chỉ I²C.
- Người dùng đã lắp chuyển mức I²C hay chưa.
- Mã cảm biến, dải cấp nguồn và mức AO thật.
- Mã relay chính xác, điện áp module, mức kích và khả năng nhận 3,3 V.
- Nhận diện COM/NO/NC trên module có nhãn tiếng Trung.
- Điện áp/dòng bơm, dòng khởi động, diode đã có hay chưa.
- Mã và tình trạng mạch nguồn, điện áp khi không tải/có tải.
- Bản firmware cuối cùng đã nạp lên board.
- Kết quả LCD, nút, relay và AUTO sau hiệu chuẩn mới.
- Tiến độ hàn board và tình trạng UART.
- Danh sách linh kiện thực tế đã có so với các linh kiện chỉ mới được đề xuất.

### 7.4. Phương án cũ hoặc chưa được xác nhận cần tránh làm lại

- Không quay về LCD song song PB0/PB1/PB10–PB13.
- Không dùng PCB KiCad hai lớp cũ làm bản đặt mạch cho phương án hiện tại.
- Không coi Mokxi/Wokwi Arduino là firmware STM32 chính.
- Không lấy số hiệu chuẩn mô phỏng 3164/1576 thay cho số người dùng vừa đo.
- Không coi việc chỉ thấy MAN/ERR là bằng chứng code thiếu AUTO.
- Theo kết quả thử NO–COM ngày 29/11, relay hiện đã sửa active-high. Giữ PA4 HIGH = ON, LOW = OFF; tránh đảo lại lần nữa.
- Không coi COM–NO, diode, chuyển mức, kéo lên UART hoặc nguồn mới là đã lắp chỉ vì từng có hướng dẫn.
- Không coi các đề xuất CAL/SET, cấu hình H/L và sửa UART là đã triển khai.
- Không nhập thông tin board STM32L476VG của `FreeRTOS_BaiNop` vào BTL SmartIrrigation.
- Không coi tiếng relay, đèn module hoặc chữ PUMP trên LCD là phép đo xác nhận bơm đã hoạt động đúng.
- Không khẳng định bản mới đã chạy trên phần cứng khi mới có kết quả build.

### 7.5. Quy tắc tiếp tục công việc

1. Ưu tiên xác nhận mới nhất của người dùng và mã nguồn thực tế hơn phần README đã cũ.
2. Phân biệt rõ kết quả đọc code, build, mô phỏng, nạp và đo trên mạch.
3. Mỗi lần sửa ghi file đã đổi, mục đích, cách kiểm tra và điều chưa kiểm tra.
4. Trước khi đổi phương án phần cứng, đối chiếu linh kiện thật và lựa chọn đã chốt.
5. Bản bàn giao này chỉ tổng hợp; không có thay đổi firmware, sơ đồ hoặc phương án được triển khai trong ngày tổng hợp.

## 8. Thu ADC tự động và relay kích mức cao — 29/11/2026

- Thêm `Core/Inc/soil_calibration.h`, `Core/Src/soil_calibration.c`: phiên đo không chặn
  task, chỉ task Sensor thêm mẫu mới; bỏ mẫu ADC lỗi, không bù/nhân bản mẫu cũ.
- `freertos.c` dùng `vTaskDelayUntil` cho nhịp Sensor 1 giây; LCD đọc snapshot để
  hiện ADC/N và bốn trang kết quả. Bật API tương ứng trong `FreeRTOSConfig.h`/`.ioc`.
- `irrigation_control.c` khóa bơm OFF và chỉ nhận UP khi cờ 0. Với cờ 1, giữ
  MANUAL PUMP, SET 10–90 bước 5, hysteresis ±5%, IDLE ban đầu và ERR khi AUTO lỗi.
- Đồng bộ cực tính trong `relay_pump.c/.h`, `gpio.c`, chú thích `main.c`, `.ioc`
  và mô hình relay Renode. Không thay đổi hai mốc DRY/WET.
- Bổ sung kiểm tra thật driver relay/GPIO, điều khiển và phiên đo vào
  `tests/run_hardware_checks.py`; 21 lượt qua ở bốn cấu hình. Ba ELF đều qua
  `tests/check_rtos_init.py` với kernel/heap thật, đủ mutex và 5 task.
- Build Makefile cờ 0/cờ 1 và CubeIDE Debug: 0 lỗi, 0 cảnh báo. Chưa nạp lên board.
- File mới để thu ADC: `firmware/SmartIrrigation/build/Project.elf`, `.hex`;
  CubeIDE: `firmware/SmartIrrigation/Debug/SmartIrrigation.elf`, `.hex`.
  Bản cờ 1 dùng mốc tạm: `firmware/SmartIrrigation/build/calibrated/Project.elf`, `.hex`.
- Các bước đo và bảng kiểm tra motor sau khi nạp nằm trong
  [hướng dẫn phần cứng](docs/lap-mach-MH-LCD-I2C.md#bản-sửa-thu-adc-và-cực-tính-relay--29112026).
