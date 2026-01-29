# Phân Tích Lỗi CAN Communication - Không Nhận Được Dữ Liệu

## Mô Tả Vấn Đề
`can_ready` đã được set đúng (`true`), nhưng `CAN0.checkReceive()` không nhận được dữ liệu từ CAN_Tx. Serial hiển thị "NO MSG AVAILABLE" liên tục.

## Các Nguyên Nhân Có Thể Xảy Ra

### 1. **Priority Task Sai Trong CAN_Tx**
**Nguyên nhân:**
- Trong `CAN_Tx.oil`, `CAN_TxTask` có `PRIORITY = 1` (cao nhất)
- `CAN_InitTask` có `PRIORITY = 2` (thấp hơn)
- Trong OSEK, số priority thấp hơn = priority cao hơn
- Nếu alarm `CAN_TxAl` kích hoạt ở `ALARMTIME = 100` ticks, `CAN_TxTask` có thể chạy TRƯỚC khi `CAN_InitTask` hoàn thành
- Điều này dẫn đến việc gửi dữ liệu khi CAN chưa được khởi tạo đúng cách

**Giải pháp:**
- Đảm bảo `CAN_InitTask` có priority cao hơn (số thấp hơn) so với `CAN_TxTask`
- Hoặc tăng `ALARMTIME` để đảm bảo initialization hoàn tất

### 2. **Timing Issue - CAN_Tx Gửi Quá Sớm**
**Nguyên nhân:**
- `CAN_Tx`: `ALARMTIME = 100` ticks (~102.4ms)
- `CAN_Rx`: `ALARMTIME = 200` ticks (~204.8ms)
- Nếu CAN_Tx gửi ở tick 100 nhưng CAN_Rx check ở tick 200, message có thể đã bị mất hoặc buffer đã bị clear
- CAN message buffer có thể chỉ giữ message trong một khoảng thời gian nhất định

**Giải pháp:**
- Đảm bảo CAN_Rx check thường xuyên hơn (giảm `CYCLETIME`)
- Hoặc đảm bảo CAN_Tx gửi sau khi CAN_Rx đã sẵn sàng

### 3. **CAN Bus Yêu Cầu Ít Nhất 2 Node**
**Nguyên nhân:**
- CAN bus protocol yêu cầu ít nhất 2 node kết nối để hoạt động
- Nếu chỉ có 1 node, node đó không thể gửi message vì không có node khác để ACK
- MCP2515 sẽ không thể transmit nếu không có ACK từ node khác
- Điều này có nghĩa là cả CAN_Tx và CAN_Rx phải được kết nối trên cùng một CAN bus

**Giải pháp:**
- Đảm bảo cả 2 Arduino (CAN_Tx và CAN_Rx) đều được kết nối trên cùng CAN bus
- Kiểm tra kết nối vật lý: CAN_H, CAN_L, và GND phải được kết nối đúng

### 4. **Không Kiểm Tra Return Value Của sendMsgBuf**
**Nguyên nhân:**
- Trong `CAN_Tx.cpp`, `CAN0.sendMsgBuf()` được gọi nhưng không kiểm tra return value
- Nếu send fail (ví dụ: CAN bus chưa sẵn sàng, không có ACK, timeout), code vẫn tiếp tục chạy
- Không có cách nào biết được message có được gửi thành công hay không

**Giải pháp:**
- Kiểm tra return value của `sendMsgBuf()` và in ra Serial để debug
- Chỉ in "CAN TX" nếu send thành công

### 5. **CAN_Rx Check Quá Nhanh Hoặc Quá Chậm**
**Nguyên nhân:**
- Nếu CAN_Rx check quá nhanh sau khi CAN_Tx gửi, message có thể chưa đến
- Nếu CAN_Rx check quá chậm, message có thể đã bị overwrite hoặc clear
- `CYCLETIME = 100` có thể không phù hợp với tốc độ gửi

**Giải pháp:**
- Điều chỉnh `CYCLETIME` để phù hợp với tần suất gửi
- Thêm delay nhỏ sau khi gửi để đảm bảo message được truyền

### 6. **CAN Bus Baudrate Không Khớp**
**Nguyên nhân:**
- Cả CAN_Tx và CAN_Rx phải sử dụng cùng baudrate
- Hiện tại cả hai đều dùng `CAN_125KBPS`, nhưng cần đảm bảo cấu hình đúng

**Giải pháp:**
- Kiểm tra cả hai node đều dùng cùng baudrate
- Đảm bảo MCP2515 được cấu hình đúng

### 7. **CAN Bus Termination Resistor**
**Nguyên nhân:**
- CAN bus yêu cầu termination resistor (120Ω) ở 2 đầu bus
- Nếu không có termination resistor, signal có thể bị reflection và không truyền được

**Giải pháp:**
- Đảm bảo có termination resistor 120Ω ở 2 đầu CAN bus
- Nếu chỉ có 2 node, mỗi node nên có 1 termination resistor

### 8. **SPI.begin() Không Được Gọi Trong CAN_Tx**
**Nguyên nhân:**
- Trong `CAN_Tx.cpp`, không có `SPI.begin()` được gọi trước `CAN0.begin()`
- Mặc dù `CAN0.begin()` gọi `SPI.begin()` bên trong, nhưng có thể có vấn đề về timing hoặc initialization order

**Giải pháp:**
- Đảm bảo SPI được khởi tạo đúng cách (có thể cần gọi trước hoặc đảm bảo `CAN0.begin()` gọi đúng)

## Giải Pháp Đề Xuất

### Giải Pháp 1: Sửa Priority Trong CAN_Tx
- Đặt `CAN_InitTask` priority = 1 (cao nhất)
- Đặt `CAN_TxTask` priority = 2 (thấp hơn)
- Đảm bảo CAN được khởi tạo trước khi gửi

### Giải Pháp 2: Tăng ALARMTIME và Điều Chỉnh Timing
- Tăng `ALARMTIME` của CAN_Tx lên ít nhất 200 ticks để đảm bảo initialization hoàn tất
- Giảm `CYCLETIME` của CAN_Rx để check thường xuyên hơn

### Giải Pháp 3: Thêm Error Checking
- Kiểm tra return value của `sendMsgBuf()` trong CAN_Tx
- In ra Serial nếu send fail
- Thêm debug output để theo dõi quá trình

### Giải Pháp 4: Kiểm Tra Kết Nối Vật Lý
- Đảm bảo cả 2 node được kết nối trên cùng CAN bus
- Kiểm tra CAN_H, CAN_L, GND
- Kiểm tra termination resistor

## Kết Luận
Nguyên nhân có khả năng cao nhất là **Priority sai trong CAN_Tx** (CAN_TxTask chạy trước CAN_InitTask) kết hợp với **Timing issue** (CAN_Tx gửi quá sớm hoặc CAN_Rx check không đúng lúc). Cần sửa priority và thêm error checking để debug tốt hơn.

