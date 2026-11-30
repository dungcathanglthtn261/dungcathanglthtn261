# Kịch bản thuyết trình (3 người — 20 slides)

**Đề tài:** Hệ thống tưới cây thông minh sử dụng STM32 và FreeRTOS  
**Môn học:** Lập trình hệ thống nhúng (L01 — Nhóm 5)  
**Thời lượng dự kiến:** 12–15 phút (~4–5 phút/người)

## Phân công trình bày

| Người trình bày | MSSV | Phần phụ trách | Các slide |
|---|---|---|---|
| **Người 1: Trịnh Hoàng Dũng** | 2310575 | Tổng quan đề tài & Thiết kế phần cứng | Slide 1 – 7 |
| **Người 2: Nguyễn Thanh Ca** | 2310321 | Kiến trúc phần mềm & FreeRTOS | Slide 8 – 14 |
| **Người 3: Trịnh Đức Thắng** | 2313195 | Mô phỏng (Mokxi, Renode), Kiểm thử & Kết luận | Slide 15 – 20 |

---

## Phần 1: Trịnh Hoàng Dũng (Slide 1 – 7, ~4.5 phút)

### Slide 1 — Trang bìa
> "Xin chào Thầy/Cô và các bạn. Hôm nay nhóm 5 lớp L01 xin phép được trình bày bài tập lớn môn Lập trình hệ thống nhúng với đề tài: **Hệ thống tưới cây thông minh sử dụng STM32 và FreeRTOS**. Nhóm em gồm 3 thành viên: em là Trịnh Hoàng Dũng, bạn Nguyễn Thanh Ca và bạn Trịnh Đức Thắng."

### Slide 2 — Nội dung trình bày
> "Bài trình bày của nhóm gồm 3 phần chính:
> - Phần 1: Tổng quan đề tài và thiết kế phần cứng do em trình bày.
> - Phần 2: Kiến trúc phần mềm và FreeRTOS do bạn Ca trình bày.
> - Phần 3: Mô phỏng trên Mokxi, kiểm thử firmware trên Renode và kết luận do bạn Thắng trình bày."

### Slide 3 — Đặt vấn đề & Mục tiêu đề tài
> "Về đặt vấn đề: việc tưới cây thủ công phụ thuộc nhiều vào cảm tính, tốn thời gian theo dõi và dễ gây thiếu nước hoặc úng nước. Vì vậy, nhóm đặt mục tiêu xây dựng một hệ thống nhúng sử dụng vi điều khiển **STM32F103C8T6**, kết hợp hệ điều hành thời gian thực **FreeRTOS** để thu thập độ ẩm đất và điều khiển máy bơm tự động, ổn định, có tính mô-đun cao."

### Slide 4 — Yêu cầu chức năng & Phạm vi thực hiện
> "Hệ thống đáp ứng 4 nhóm chức năng chính:
> 1. Đo độ ẩm đất qua cảm biến điện dung và quy đổi về thang 0–100%.
> 2. Vận hành ở 2 chế độ: **AUTO** (tự động tưới theo ngưỡng cài đặt từ 10–90%, bước 5%) và **MANUAL** (bật/tắt bơm thủ công).
> 3. Hiển thị thông số lên màn hình LCD1602, đồng thời giao tiếp với máy tính qua UART 115200 baud để theo dõi và nhận lệnh điều khiển (`m`, `p`, `+`, `-`).
> 4. Phát hiện lỗi cảm biến (trạng thái ERROR), tự ngắt bơm để đảm bảo an toàn và tự phục hồi khi cảm biến ổn định lại."

### Slide 5 — Sơ đồ khối & Lựa chọn linh kiện
> *(Chỉ vào sơ đồ khối bên trái)* "Trên slide là sơ đồ khối tổng quát với STM32F103C8T6 làm trung tâm. Đầu vào gồm cảm biến độ ẩm điện dung — được chọn để hạn chế ăn mòn điện cực — cùng 4 nút nhấn MODE, UP, DOWN, PUMP. Đầu ra gồm LCD1602 và module relay 5V đóng/ngắt máy bơm DC, có diode 1N4007 chống xung điện áp ngược và các tụ 100nF/100µF lọc nhiễu, ổn định nguồn."

### Slide 6 — Sơ đồ nguyên lý & Phân bố chân STM32
> "Nhóm sử dụng KiCad để vẽ sơ đồ nguyên lý. Các chân chính được phân bố như bảng bên phải: PA0 đọc ADC cảm biến; PA2/PA3 cho USART2; PA4 điều khiển relay; PB5–PB8 cho 4 nút nhấn kéo lên nội; và cụm chân PB cho LCD1602. *(Lưu ý thêm nếu cần)*: Ở bản lắp phần cứng mới nhất, nhóm có chuyển sang dùng LCD I2C trên PB10/PB11 để tiết kiệm chân. Sơ đồ nguyên lý đã kiểm tra ERC đạt **0 lỗi**."

### Slide 7 — Thiết kế mạch in PCB 2 lớp
> "Từ sơ đồ nguyên lý, nhóm thiết kế PCB 2 lớp kích thước 100 × 100 mm, mặt dưới phủ đồng GND, đường tín hiệu 0,5 mm và đường nguồn 1,0 mm. Kiểm tra DRC ghi nhận **0 lỗi**, chỉ còn 4 cảnh báo nhẹ về chữ silkscreen đè vùng mở solder mask.
>
> Tiếp theo, em xin mời bạn **Ca** trình bày phần thiết kế phần mềm và FreeRTOS."

---

## Phần 2: Nguyễn Thanh Ca (Slide 8 – 14, ~5 phút)

### Slide 8 — Kiến trúc phần mềm phân lớp
> "Cảm ơn Dũng. Em là Nguyễn Thanh Ca, xin tiếp tục với phần thiết kế phần mềm. Firmware được viết bằng C trên nền STM32 HAL và FreeRTOS theo kiến trúc 4 lớp rõ ràng như hình minh họa: lớp HAL phần cứng ở dưới cùng, tiếp đến là các driver ngoại vi độc lập, lớp middleware FreeRTOS quản lý 5 tác vụ và Mutex, cuối cùng là lớp ứng dụng `Task_Control` xử lý logic điều khiển."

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
> - `Display Task` (200 ms) và `UART Task` (1000 ms) ở mức **Below Normal** vì chỉ phục vụ hiển thị và giám sát."

### Slide 12 — Đồng bộ dữ liệu & Xử lý sự kiện
> "Vì nhiều task cùng truy cập biến trạng thái hệ thống như độ ẩm, ngưỡng và trạng thái bơm, nhóm sử dụng **Mutex** để khóa dữ liệu dùng chung, tránh xung đột đọc/ghi.
> Ngoài ra, `Button Task` và ngắt nhận UART không tự ý đổi trạng thái bơm mà chỉ tăng **bộ đếm sự kiện**; `Control Task` sẽ tiêu thụ các sự kiện này để cập nhật FSM tập trung tại một chỗ."

### Slide 13 — Thiết kế các Driver ngoại vi
> "Mỗi ngoại vi được đóng gói thành một driver riêng: `soil_sensor` lo đọc và kiểm tra biên ADC; `button` đọc chân PB5–PB8 và chống dội phần mềm mỗi 20 ms; `relay_pump` điều khiển PA4 và khởi tạo tắt bơm ngay từ đầu; `lcd16x02` hiển thị 2 dòng thông số độ ẩm, ngưỡng, chế độ và trạng thái bơm."

### Slide 14 — Giao tiếp UART & Xử lý lệnh từ PC
> "Cuối cùng ở phần mềm là giao tiếp UART cấu hình 115200 baud, 8N1. Mỗi giây `UART Task` gửi một bản tin trạng thái lên máy tính theo định dạng `SOIL | SET | MODE | PUMP`. Ở chiều ngược lại, ngắt UART RX nhận từng ký tự lệnh: `m` để đổi chế độ, `p` để bật/tắt bơm ở MANUAL, và `+`/`-` để tăng giảm ngưỡng 5%.
>
> Sau đây, em xin mời bạn **Thắng** trình bày phần mô phỏng Mokxi, kiểm thử và kết luận."

---

## Phần 3: Trịnh Đức Thắng (Slide 15 – 20, ~4.5 phút)

### Slide 15 — Mục tiêu & Phương pháp kiểm thử
> "Cảm ơn Ca. Em là Trịnh Đức Thắng, xin trình bày phần mô phỏng, kiểm thử và đánh giá kết quả. Do điều kiện kiểm thử trên mạch thật chưa hoàn tất đầy đủ, nhóm kết hợp 2 môi trường mô phỏng bổ trợ cho nhau:
> - **Mokxi** trên trình duyệt để quan sát trực quan mạch điện, LCD và máy bơm.
> - **Renode** để chạy trực tiếp file ELF firmware STM32 + FreeRTOS và kiểm thử qua terminal Hercules."

### Slide 16 — Kết quả mô phỏng trên Mokxi
> *(Chỉ vào hình mô phỏng Mokxi)* "Trên Mokxi, nhóm xây dựng 3 kịch bản kiểm thử gồm chế độ AUTO, chế độ MANUAL và điều chỉnh ngưỡng độ ẩm. Kết quả ghi nhận **14/14 bước quan sát** ở trạng thái ổn định đều khớp với thiết kế mong đợi; màn hình LCD và Serial Monitor cập nhật đúng trạng thái bơm."

### Slide 17 — Kết quả kiểm thử Firmware trên Renode & Hercules
> *(Chỉ vào ảnh terminal Hercules)* "Trên môi trường Renode — nơi chạy đúng code C và FreeRTOS của STM32 — nhóm đã kiểm thử 10/10 kịch bản ở phiên bản firmware trước và **13/13 kịch bản đạt** ở phiên bản cập nhật. Qua công cụ Hercules, hệ thống phản hồi chính xác thuật toán Hysteresis ±5%, tự ngắt bơm khi vào trạng thái ERROR, tự phục hồi khi cảm biến hợp lệ lại và nhận đúng các lệnh `m`, `p`, `+`, `-` từ PC."

### Slide 18 — Đánh giá tài nguyên Firmware & So sánh mô phỏng
> "Về tài nguyên bộ nhớ đo tại commit `2958e75`: firmware chiếm khoảng **22 KB Flash (33,61%)** và **11,8 KB RAM (57,70%)**, hoàn toàn nằm trong giới hạn 64 KB Flash và 20 KB RAM của STM32F103C8T6.
> Bảng bên phải tóm tắt sự khác biệt giữa 2 công cụ: Mokxi mạnh về trực quan mạch nhưng không chạy FreeRTOS, còn Renode kiểm chứng chính xác logic firmware STM32."

### Slide 19 — Tổng hợp kết quả & Hạn chế của đề tài
> "Tổng kết lại, nhóm đã hoàn thành thiết kế schematic/PCB đạt 0 lỗi ERC/DRC, hoàn thiện firmware FreeRTOS 5 task với FSM và Hysteresis, đồng thời vượt qua toàn bộ kịch bản mô phỏng trên Mokxi và Renode.
> Tuy nhiên, đề tài vẫn còn một số hạn chế: chưa có đầy đủ số liệu đo thực tế trên mạch thật; ADC vẫn đang dùng Polling và task dùng `osDelay()`; ngưỡng cài đặt chưa lưu vào bộ nhớ không mất dữ liệu khi mất nguồn; và chưa có cảm biến mực nước hay giới hạn thời gian chạy bơm liên tục."

### Slide 20 — Hướng phát triển & Kết luận
> "Từ những hạn chế đó, hướng phát triển tiếp theo của nhóm là: gia công PCB và hiệu chuẩn cảm biến thực tế; nâng cấp phần mềm sang `vTaskDelayUntil()`, ADC kết hợp DMA, Message Queue, Watchdog Timer và lưu ngưỡng vào Flash/EEPROM; đồng thời mở rộng kết nối Wi-Fi/IoT để giám sát và tưới nhiều khu vực từ xa.
>
> Phần trình bày của nhóm 5 đến đây là kết thúc. Em xin cảm ơn Thầy/Cô và các bạn đã lắng nghe, rất mong nhận được ý kiến đóng góp ạ!"
