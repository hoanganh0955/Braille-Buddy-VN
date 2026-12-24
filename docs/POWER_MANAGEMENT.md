# Nguồn và idle

Software idle sau 60 giây tắt LED/OLED qua mã đã tích hợp; tự khóa sau 120 giây. Deep sleep không bật mặc định vì thiết bị cần nhận tin. LED tắt không đồng nghĩa nguồn đã ngắt. Wake gesture phải được tiêu thụ hoàn toàn. `StateMachine`, DisplayManager và sketch đã có logic nền, chưa có thử trên hardware.
`WiFiManager` hiện gọi `WiFi.setSleep(true)` khi có profile; chưa đo dòng hoặc độ trễ tin đến. Audio bận giữ màn hình/LED hoạt động, nhưng không kéo dài phiên mở khóa quá 120 giây.

Nguồn MVP: power bank USB 5V ≥2A, ưu tiên 2,4–3A, cấp qua cổng nguồn board. Xác minh rail 5V chia cho MAX98357A và giới hạn 3,3V board cho đầu đọc SPI microSD/OLED. INMP441 chưa gắn, không tính dòng mic vào profile hiện tại. Không cấp cell LiPo trực tiếp vào 3V3. Nếu dùng LiPo Rider Plus SKU 106990290, đầu ra USB-A 5V tối đa 2,4A theo yêu cầu thiết kế; đầu 3,3V 250mA không dùng cấp toàn ESP32. Xác minh cực JST, cell protected, dòng sạc/xả, power path và công tắc trước khi nối.

Power budget chưa có số đo. Đo dòng trung bình và đỉnh ở boot, Wi-Fi connect, SD+loa, idle, nhận tin; kiểm tra brownout; chạy pin tối thiểu 30 phút và ghi dung lượng/điện áp/dòng/thiết bị đo. Thời lượng thực tế = năng lượng khả dụng đo được / công suất trung bình đo được; không suy diễn % pin vì chưa có fuel gauge/ADC. Kiểm tra power bank tự ngắt ở idle và không cắm đồng thời 5V header/USB laptop khi board không hỗ trợ.
