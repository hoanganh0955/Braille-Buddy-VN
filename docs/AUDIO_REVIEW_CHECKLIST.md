# Phiếu nghe thẩm định âm thanh tiếng Việt

Trạng thái hiện tại: **HUMAN_REVIEW_PENDING cho cả 73 tệp**. Bảng đủ đường dẫn, lời cũ, lời mới và thời lượng nằm trong `AUDIO_QUALITY_REPORT.md`. Để nghe trên máy phát triển: `python tools/preview_audio.py` hoặc chọn riêng bằng `--select /audio/letters/dd.wav`. Công cụ này không tham gia vận hành ESP32.

Đối với 29 chữ, nghe thêm mẫu đứng riêng qua `python tools/preview_audio.py --benchmark --character Ă` và nhóm A/Ă/Â qua `--benchmark --comparison a_aw_aa`. Phiếu 29 hàng chi tiết ở `ALPHABET_PRONUNCIATION_REVIEW.md`. So cách phát âm của người nghe với Google Translate theo đề nghị người dùng, nhưng không coi đó là provider hay bằng chứng tự động.

Với mỗi tệp, ghi tên người nghe, ngày, đường dẫn, kết quả và nhận xét. Chỉ đổi trạng thái sau khi đã thực sự nghe. Đánh dấu riêng:

- [ ] Phát âm tiếng Việt, tên chữ và thanh điệu đúng; không có từ mất, lặp hoặc bị cắt cuối.
- [ ] Dãy chấm Braille được đọc từng số rõ ràng và khớp dữ liệu `SOURCE_VERIFIED`; kiểm đặc biệt chữ đ, ư, ơ, ô, ă, â, ê.
- [ ] Nhịp đọc khoảng 0,90 tự nhiên; dấu câu chia câu hợp lý, không ngắt giữa âm tiết.
- [ ] Lời PIN không đọc mã PIN; lời nhắc không nhập nhằng giữa nút chấm và nút Gửi.
- [ ] Âm lượng các nhóm system, lesson, letter, feedback nhất quán; không rè, vỡ hoặc click.
- [ ] Không có khoảng yên bất thường giữa câu. Đuôi 500 ms nghe vừa đủ, không bị cắt và không kéo dài.
- [ ] Nếu sửa, ghi đường dẫn, transcript mới, lý do, chạy lại tổng hợp, validator và đóng gói SD.

Mẫu ghi: `đường dẫn | người nghe | ngày | PASS/REVISE | phát âm | số chấm | nhịp | âm lượng | nhận xét`. Chưa có mục nào được điền thay người nghe.
# Bổ sung cổng nghe chữ cái — 2026-12-10

Người dùng đã đánh giá phát âm chữ đứng riêng của gói hiện tại **không đạt**. Trước khi tiếp tục duyệt 73 WAV, nghe bảng so sánh 29 chữ ở `audio_diagnostics/reports/review.html`, ghi lựa chọn theo `ALPHABET_PRONUNCIATION_REVIEW.md`. WAV đạt định dạng không tương đương với phát âm đạt. Không cập nhật `sdcard/` bằng ứng viên chưa duyệt.

