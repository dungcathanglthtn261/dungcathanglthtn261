# Kịch bản thuyết trình (3 người — 21 slides)

**Đề tài:** Thiết bị đo độ ẩm đất và tự động tưới cây  
**Môn học:** Lập trình hệ thống nhúng (Tổ 5 — Nhóm L01)  
**GVHD:** Trần Phương Thảo  
**Thời lượng dự kiến:** 12–15 phút (~4–5 phút/người)

## Phân công trình bày

| Người trình bày | MSSV | Phần phụ trách | Các slide |
|---|---|---|---|
| **Người 1: Trịnh Hoàng Dũng** | 2310575 | Tổng quan đề tài & Thiết kế phần cứng | Slide 1 – 7 |
| **Người 2: Nguyễn Thanh Ca** | 2310321 | Kiến trúc phần mềm & FreeRTOS | Slide 8 – 14 |
| **Người 3: Trịnh Đức Thắng** | 2313195 | Mô phỏng (Mokxi, Renode), Kiểm thử & Kết luận | Slide 15 – 21 |

---

## Phần 1: Trịnh Hoàng Dũng (Slide 1 – 7, ~4.5 phút)

### Slide 1 — Trang bìa
> "Xin chào Cô và các bạn. Hôm nay Tổ 5, nhóm L01 xin phép được trình bày bài tập lớn môn Lập trình hệ thống nhúng với đề tài: **Thiết bị đo độ ẩm đất và tự động tưới cây**. Nhóm em gồm 3 thành viên: bạn Trịnh Đức Thắng, em là Trịnh Hoàng Dũng và bạn Nguyễn Thanh Ca."

### Slide 2 — Nội dung trình bày
> "Bài trình bày của nhóm gồm 3 phần chính:
> - Phần 1: Tổng quan đề tài và thiết kế phần cứng do em trình bày.
> - Phần 2: Kiến trúc phần mềm và FreeRTOS do bạn Ca trình bày.
> - Phần 3: Mô phỏng trên Mokxi, kiểm thử firmware trên Renode và kết luận do bạn Thắng trình bày."

### Slide 3 — Đặt vấn đề & Mục tiêu đề tài
> "Về đặt vấn đề: việc tưới cây thủ công phụ thuộc nhiều vào cảm tính, tốn thời gian theo dõi và dễ gây thiếu nước hoặc úng nước. Vì vậy, nhóm đặt mục tiêu xây dựng một hệ thống nhúng sử dụng vi điều khiển **STM32F103C8T6**, kết hợp hệ điều hành thời gian thực **FreeRTOS** để thu thập độ ẩm đất và điều khiển máy bơm tự động, ổn định, có tính mô-đun cao."

### Slide 4 — Yêu cầu chức năng & Phạm vi thực hiện
> "Hệ thống đáp ứng 4 nhóm chức năng chính:
> 1. Đọc ADC từ cảm biến MH-Sensor-Series và quy đổi về thang 0–100%.
> 2. Vận hành ở 2 chế độ: **AUTO** (tự động tưới theo ngưỡng cài đặt từ 10–90%, bước 5%) và **MANUAL** (bật/tắt bơm bằng nút nhấn hoặc lệnh USB CDC).
> 3. Hiển thị thông số lên màn hình LCD1602, đồng thời giao tiếp với máy tính qua USB CDC để theo dõi và nhận lệnh điều khiển (`m`, `p`, `+`, `-`).
> 4. Phát hiện lỗi cảm biến (trạng thái ERROR), tự ngắt bơm để đảm bảo an toàn và tự phục hồi khi cảm biến ổn định lại.
>
> Phạm vi thực hiện gồm thiết kế schematic/PCB trên KiCad, lập trình firmware C với STM32 HAL và FreeRTOS, và kiểm thử trên Mokxi và Renode."

### Slide 5 — Sơ đồ khối & Lựa chọn linh kiện
> *(Chỉ vào sơ đồ khối bên trái)* "Trên slide là sơ đồ khối tổng quát với STM32F103C8T6 làm trung tâm. Đầu vào gồm cảm biến độ ẩm đất MH-Sensor-Series, đưa ngõ AO vào ADC, cùng 4 nút nhấn MODE, UP, DOWN, PUMP. Đầu ra gồm LCD1602 giao tiếp I2C qua mạch HW-061 và module relay 5V đóng/ngắt máy bơm DC, có diode 1N4007 chống xung điện áp ngược và các tụ 100nF/100µF lọc nhiễu, ổn định nguồn."

### Slide 6 — Sơ đồ nguyên lý & Phân bố chân STM32
> "Nhóm sử dụng KiCad để vẽ sơ đồ nguyên lý. Các chân chính được phân bố như bảng bên phải: PA0 đọc ADC cảm biến; PA4 điều khiển relay, kích mức cao; PA11/PA12 cho USB CDC; PB10/PB11 là I2C2 nối LCD; PB5–PB8 cho 4 nút nhấn kéo lên nội; PA13/PA14 để nạp và debug. Máy tính giao tiếp qua cổng USB-C nên PA2/PA3 để trống. Sơ đồ nguyên lý đã kiểm tra ERC đạt **0 lỗi**."

### Slide 7 — Thiết kế mạch in PCB 2 lớp
> "Từ sơ đồ nguyên lý, nhóm thiết kế PCB 2 lớp kích thước 100 × 100 mm, mặt dưới phủ đồng GND, đường tín hiệu 0,5 mm, đường nguồn 1,0 mm, khoảng cách 0,3 mm và có 4 lỗ bắt vít M3. Kiểm tra DRC đạt **0 lỗi, 0 cảnh báo**.
>
> Tiếp theo, em xin mời bạn **Ca** trình bày phần thiết kế phần mềm và FreeRTOS."

---

## Phần 2: Nguyễn Thanh Ca (Slide 8 – 14, ~5 phút)

### Slide 8 — Kiến trúc phần mềm phân lớp
> "Cảm ơn Dũng. Em là Nguyễn Thanh Ca, xin tiếp tục với phần thiết kế phần mềm. Firmware viết bằng C, phân lớp từ trên xuống: lớp tác vụ FreeRTOS quản lý 5 task và Mutex; lớp ứng dụng `irrigation_control` chứa FSM và Hysteresis; lớp dịch vụ gồm `input_events` và `uart_comm`; lớp driver cho từng ngoại vi; dưới cùng là STM32 HAL và phần cứng. Để dễ tái sử dụng, mỗi mô-đun tách file `.h`/`.c`, thông số cấu hình tập trung, `usb_cdc` dùng callback, và nút nhấn với USB dùng chung một hàng đợi sự kiện."

### Slide 9 — Máy trạng thái hữu hạn (FSM)
> "Để quản lý hành vi hệ thống chặt chẽ, nhóm áp dụng máy trạng thái hữu hạn FSM gồm 4 trạng thái:
> - **IDLE:** trạng thái khởi tạo, chờ mẫu đo hợp lệ đầu tiên và giữ bơm luôn tắt.
> - **AUTO:** tự động bật/tắt bơm theo thuật toán Hysteresis.
> - **MANUAL:** người dùng chủ động bật/tắt bơm, không phụ thuộc cảm biến.
> - **ERROR:** kích hoạt khi cảm biến mất tín hiệu hoặc giá trị bất thường ở chế độ AUTO; hệ thống lập tức tắt bơm và tự phục hồi khi cảm biến hợp lệ trở lại.
> Đặc biệt, mỗi khi chuyển đổi giữa AUTO và MANUAL, bơm luôn được tắt để đảm bảo an toàn."

### Slide 10 — Xử lý cảm biến & Thuật toán Hysteresis
> "Về xử lý tín hiệu: cảm biến được đọc trung bình **8 mẫu ADC** để lọc nhiễu rồi quy đổi tuyến tính sang 0–100% theo 2 mốc hiệu chuẩn khô và ướt.
> Ở chế độ AUTO, nhóm dùng thuật toán **Hysteresis ±5%**: chỉ bật bơm khi độ ẩm xuống dưới `Ngưỡng - 5%` và chỉ tắt bơm khi độ ẩm đạt từ `Ngưỡng + 5%` trở lên. Vùng trễ 10% này giúp tránh tình trạng relay đóng/ngắt liên tục khi độ ẩm dao động ngay sát ngưỡng."

### Slide 11 — Thiết kế 5 tác vụ FreeRTOS
> "Hệ thống sử dụng bộ lập lịch preemptive của FreeRTOS với tick 1000 Hz, chia thành 5 task:
> - `Control Task` có mức ưu tiên cao nhất (**Above Normal**, delay 100 ms) để quyết định trạng thái bơm kịp thời.
> - `Button Task` (20 ms) và `Sensor Task` (1000 ms) ở mức **Normal**.
> - `Display Task` (200 ms) và `UART Task` (1000 ms) ở mức **Below Normal** vì chỉ phục vụ hiển thị và giám sát. Riêng `Sensor Task` dùng `vTaskDelayUntil()` để giữ đúng chu kỳ."

### Slide 12 — Đồng bộ dữ liệu & Xử lý sự kiện
> "Vì nhiều task cùng truy cập biến trạng thái hệ thống như độ ẩm, ngưỡng và trạng thái bơm, nhóm sử dụng **Mutex** để khóa dữ liệu dùng chung, tránh xung đột đọc/ghi.
> Ngoài ra, `Button Task` và ngắt nhận UART không tự ý đổi trạng thái bơm mà chỉ đưa sự kiện vào **hàng đợi FIFO**; `Control Task` lấy các sự kiện theo đúng thứ tự để cập nhật FSM tập trung tại một chỗ."

### Slide 13 — Thiết kế các Driver ngoại vi
> "Mỗi ngoại vi được đóng gói thành một driver riêng: `soil_sensor` lo đọc và kiểm tra biên ADC; `button` đọc chân PB5–PB8 và chống dội phần mềm mỗi 20 ms; `relay_pump` điều khiển PA4 và khởi tạo tắt bơm ngay từ đầu; `lcd16x02` giao tiếp I2C2 qua PCF8574 (HW-061), tự quét địa chỉ, khởi tạo lại I2C khi lỗi và hiển thị 2 dòng thông số."

### Slide 14 — Giao tiếp USB CDC & Xử lý lệnh từ PC
> "Cuối cùng ở phần mềm là giao tiếp USB CDC, tức cổng COM ảo 115200 baud, 8N1 qua cổng USB-C trên PA11/PA12. Mỗi giây `UART Task` gửi một bản tin trạng thái lên máy tính gồm `SOIL`, giá trị `ADC`, cờ `ADC_OK`, `SET`, `MODE`, `PUMP` và địa chỉ `LCD`. Ở chiều ngược lại, ngắt nhận RX xử lý từng ký tự lệnh: `m` để đổi chế độ, `p` để bật/tắt bơm ở MANUAL, và `+`/`-` để tăng giảm ngưỡng 5%. Cách này giúp không bỏ lỡ lệnh và không làm nghẽn CPU.
>
> Sau đây, em xin mời bạn **Thắng** trình bày phần mô phỏng, kiểm thử và kết luận."

---

## Phần 3: Trịnh Đức Thắng (Slide 15 – 21, ~4.5 phút)

### Slide 15 — Mục tiêu & Phương pháp kiểm thử
> "Cảm ơn Ca. Em là Trịnh Đức Thắng, xin trình bày phần mô phỏng, kiểm thử và đánh giá kết quả. Do điều kiện kiểm thử trên mạch thật chưa hoàn tất đầy đủ, nhóm kết hợp 2 môi trường mô phỏng bổ trợ cho nhau:
> - **Mokxi** trên trình duyệt để quan sát trực quan mạch điện, LCD và máy bơm.
> - **Renode** để chạy trực tiếp file ELF firmware STM32 + FreeRTOS và kiểm thử qua terminal Hercules."

### Slide 16 — Kết quả mô phỏng trên Mokxi
> *(Chỉ vào hình mô phỏng Mokxi)* "Trên Mokxi, nhóm xây dựng 3 kịch bản kiểm thử gồm chế độ AUTO, chế độ MANUAL và điều chỉnh ngưỡng độ ẩm. Kết quả ghi nhận **14/14 bước quan sát** ở trạng thái ổn định đều khớp với thiết kế mong đợi; màn hình LCD và Serial Monitor cập nhật đúng trạng thái bơm."

### Slide 17 — Kết quả kiểm thử Firmware trên Renode & Hercules
> *(Chỉ vào ảnh terminal Hercules)* "Trên môi trường Renode — nơi chạy đúng code C và FreeRTOS của STM32 — nhóm đã kiểm thử 10/10 kịch bản ở phiên bản firmware trước và **13/13 kịch bản đạt** ở phiên bản cập nhật. Qua công cụ Hercules, hệ thống phản hồi chính xác thuật toán Hysteresis ±5%, tự ngắt bơm khi vào trạng thái ERROR, tự phục hồi khi cảm biến hợp lệ lại và nhận đúng các lệnh `m`, `p`, `+`, `-` từ PC."

### Slide 18 — Đánh giá tài nguyên Firmware & So sánh mô phỏng
> "Về tài nguyên bộ nhớ, firmware chiếm **25.992 byte Flash (39,66%)** và **12.108 byte RAM (59,12%)**, hoàn toàn nằm trong giới hạn 64 KB Flash và 20 KB RAM của STM32F103C8T6.
> Bảng bên phải tóm tắt sự khác biệt giữa 2 công cụ: Mokxi mạnh về trực quan mạch nhưng không chạy FreeRTOS, còn Renode kiểm chứng chính xác logic firmware STM32."

### Slide 19 — Tổng hợp kết quả & Hạn chế của đề tài
> "Tổng kết lại, nhóm đã hoàn thành thiết kế schematic/PCB đạt 0 lỗi ERC, 0 lỗi và 0 cảnh báo DRC, hoàn thiện firmware FreeRTOS 5 task với Mutex, FSM, Hysteresis và USB CDC, đồng thời vượt qua toàn bộ kịch bản mô phỏng trên Mokxi và Renode.
> Tuy nhiên, đề tài vẫn còn một số hạn chế: chưa có đầy đủ số liệu đo thực tế trên mạch thật; ADC vẫn đang dùng Polling, mới chỉ `Sensor Task` dùng `vTaskDelayUntil()`; ngưỡng cài đặt chưa lưu vào bộ nhớ không mất dữ liệu khi mất nguồn; và chưa có cảm biến mực nước hay giới hạn thời gian chạy bơm liên tục."

### Slide 20 — Hướng phát triển
> "Từ những hạn chế đó, hướng phát triển tiếp theo của nhóm là: về phần cứng, gia công PCB, hiệu chuẩn cảm biến thực tế và bổ sung cảm biến mực nước/lưu lượng; về phần mềm, áp dụng `vTaskDelayUntil()` cho các task còn lại, ADC kết hợp DMA, Watchdog Timer và lưu ngưỡng vào bộ nhớ không mất dữ liệu; đồng thời mở rộng kết nối Wi-Fi/IoT để giám sát và tưới nhiều khu vực từ xa."

### Slide 21 — Cảm ơn
> "Phần trình bày của Tổ 5, nhóm L01 đến đây là kết thúc. Em xin cảm ơn Cô và các bạn đã lắng nghe, rất mong nhận được ý kiến đóng góp ạ!"
