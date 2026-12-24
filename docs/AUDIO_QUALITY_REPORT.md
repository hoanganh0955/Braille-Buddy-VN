# Báo cáo chất lượng 73 tệp âm thanh — 2026-12-10

Đây là **kiểm tra tự động**, chưa phải thẩm định bằng tai. Đã đo đủ 73 WAV gốc và 73 WAV mới. Bản gốc giữ ở `assets/audio_backup_20261210/`; bản mới ở `assets/audio_sd/`. Bảng số liệu đầy đủ, gồm SHA256, peak, RMS, độ dài khoảng lặng đầu/cuối và pause nghi vấn: `docs/audio_audit_original.json` và `docs/audio_audit.json`.

- Dung lượng audio gốc: 4,861,878 byte; mới: 9,194,760 byte.
- 73 tệp được tổng hợp lại bằng Piper `vi_VN-vais1000-medium`, tốc độ 0,90; 73/73 qua kiểm tra WAV PCM16 mono 16 kHz.
- 73/73 tệp mới có đúng 8.000 mẫu zero cuối (500 ms); WAV cũ không có đuôi zero bắt buộc.
- Mỗi tệp `HUMAN_REVIEW_PENDING`. Nhận dạng cuối câu, phát âm, nhấn giọng, chữ sót/lặp và khoảng nghỉ chỉ có thể xác nhận bằng nghe.
- Peak mới từ -6.86 đến -3.01 dBFS; không phát hiện mẫu clipping. RMS là phép đo thích hợp hơn LUFS cho câu rất ngắn; chưa đo perceived loudness bằng tai.
- Bộ phát firmware gửi tối đa 512 byte/tick theo thứ tự. Ngắt ưu tiên khởi tạo lại I2S TX để bỏ dữ liệu đang chờ; cần xác minh DMA/loa thực tế. Không có `delay(500)`.
- `sdcard/manifest.json` được cập nhật SHA256, `production_ready=false` do chưa có người nghe duyệt và mapping Braille chưa được giáo viên duyệt.

## Danh sách từng tệp

`Đầu` và `đuôi` là ước tính theo ngưỡng mức tín hiệu; đuôi zero cuối được đếm chính xác. Các khoảng yên bên trong có thể là ngắt câu tự nhiên hoặc TTS bỏ sót từ, cần nghe.

| Tệp | Mục đích | Lời cũ | Lời mới | Gốc → mới (giây) | Đầu mới (ms) | Peak mới (dBFS) | Đuôi zero | Đánh giá |
|---|---|---|---|---:|---:|---:|---:|---|
| `/audio/letters/a.wav` | letter a | Chữ a. Các chấm một. | A. Tổ hợp phím gồm chấm một. | 0.98 → 2.64 | 0 | -4.24 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/aw.wav` | letter ă | Chữ ă. Các chấm ba, bốn, năm. | Ă. Tổ hợp phím gồm chấm ba, chấm bốn và chấm năm. | 1.56 → 4.39 | 0 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/aa.wav` | letter â | Chữ â. Các chấm một, sáu. | Â. Tổ hợp phím gồm chấm một và chấm sáu. | 1.15 → 3.56 | 0 | -4.09 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/b.wav` | letter b | Chữ b. Các chấm một, hai. | B. Tổ hợp phím gồm chấm một và chấm hai. | 1.32 → 3.55 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/c.wav` | letter c | Chữ c. Các chấm một, bốn. | C. Tổ hợp phím gồm chấm một và chấm bốn. | 1.23 → 3.53 | 0 | -4.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/d.wav` | letter d | Chữ d. Các chấm một, bốn, năm. | D. Tổ hợp phím gồm chấm một, chấm bốn và chấm năm. | 1.58 → 4.40 | 0 | -4.24 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/dd.wav` | letter đ | Chữ đ. Các chấm hai, ba, bốn, sáu. | Đ. Tổ hợp phím gồm chấm hai, chấm ba, chấm bốn và chấm sáu. | 2.09 → 5.38 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/e.wav` | letter e | Chữ e. Các chấm một, năm. | E. Tổ hợp phím gồm chấm một và chấm năm. | 1.14 → 3.47 | 0 | -4.24 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/ee.wav` | letter ê | Chữ ê. Các chấm một, hai, sáu. | Ê. Tổ hợp phím gồm chấm một, chấm hai và chấm sáu. | 1.46 → 4.39 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/g.wav` | letter g | Chữ g. Các chấm một, hai, bốn, năm. | G. Tổ hợp phím gồm chấm một, chấm hai, chấm bốn và chấm năm. | 1.80 → 5.28 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/h.wav` | letter h | Chữ h. Các chấm một, hai, năm. | H. Tổ hợp phím gồm chấm một, chấm hai và chấm năm. | 1.75 → 4.39 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/i.wav` | letter i | Chữ i. Các chấm hai, bốn. | I. Tổ hợp phím gồm chấm hai và chấm bốn. | 1.73 → 3.62 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/k.wav` | letter k | Chữ k. Các chấm một, ba. | K. Tổ hợp phím gồm chấm một và chấm ba. | 1.29 → 3.47 | 0 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/l.wav` | letter l | Chữ l. Các chấm một, hai, ba. | L. Tổ hợp phím gồm chấm một, chấm hai và chấm ba. | 1.64 → 4.58 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/m.wav` | letter m | Chữ m. Các chấm một, ba, bốn. | M. Tổ hợp phím gồm chấm một, chấm ba và chấm bốn. | 1.65 → 4.70 | 1 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/n.wav` | letter n | Chữ n. Các chấm một, ba, bốn, năm. | N. Tổ hợp phím gồm chấm một, chấm ba, chấm bốn và chấm năm. | 1.92 → 5.43 | 0 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/o.wav` | letter o | Chữ o. Các chấm một, ba, năm. | O. Tổ hợp phím gồm chấm một, chấm ba và chấm năm. | 1.40 → 4.24 | 0 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/oo.wav` | letter ô | Chữ ô. Các chấm một, bốn, năm, sáu. | Ô. Tổ hợp phím gồm chấm một, chấm bốn, chấm năm và chấm sáu. | 1.96 → 5.27 | 0 | -4.09 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/ow.wav` | letter ơ | Chữ ơ. Các chấm hai, bốn, sáu. | Ơ. Tổ hợp phím gồm chấm hai, chấm bốn và chấm sáu. | 1.85 → 4.59 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/p.wav` | letter p | Chữ p. Các chấm một, hai, ba, bốn. | P. Tổ hợp phím gồm chấm một, chấm hai, chấm ba và chấm bốn. | 2.02 → 5.18 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/q.wav` | letter q | Chữ q. Các chấm một, hai, ba, bốn, năm. | Q. Tổ hợp phím gồm chấm một, chấm hai, chấm ba, chấm bốn và chấm năm. | 2.59 → 6.05 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/r.wav` | letter r | Chữ r. Các chấm một, hai, ba, năm. | R. Tổ hợp phím gồm chấm một, chấm hai, chấm ba và chấm năm. | 2.07 → 5.46 | 1 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/s.wav` | letter s | Chữ s. Các chấm hai, ba, bốn. | S. Tổ hợp phím gồm chấm hai, chấm ba và chấm bốn. | 2.06 → 4.80 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/t.wav` | letter t | Chữ t. Các chấm hai, ba, bốn, năm. | T. Tổ hợp phím gồm chấm hai, chấm ba, chấm bốn và chấm năm. | 2.19 → 5.28 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/u.wav` | letter u | Chữ u. Các chấm một, ba, sáu. | U. Tổ hợp phím gồm chấm một, chấm ba và chấm sáu. | 1.45 → 4.35 | 0 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/uw.wav` | letter ư | Chữ ư. Các chấm một, hai, năm, sáu. | Ư. Tổ hợp phím gồm chấm một, chấm hai, chấm năm và chấm sáu. | 1.83 → 5.22 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/v.wav` | letter v | Chữ v. Các chấm một, hai, ba, sáu. | V. Tổ hợp phím gồm chấm một, chấm hai, chấm ba và chấm sáu. | 1.99 → 5.22 | 0 | -3.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/x.wav` | letter x | Chữ x. Các chấm một, ba, bốn, sáu. | X. Tổ hợp phím gồm chấm một, chấm ba, chấm bốn và chấm sáu. | 1.99 → 5.61 | 0 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/letters/y.wav` | letter y | Chữ y. Các chấm một, ba, bốn, năm, sáu. | Y. Tổ hợp phím gồm chấm một, chấm ba, chấm bốn, chấm năm và chấm sáu. | 2.35 → 6.05 | 0 | -3.27 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/lessons/lesson01_intro.wav` | lesson 1 introduction | Bài 1. Học các chữ a, ă, â, b, c. Nghe và nhập các chấm nổi rồi bấm Gửi. | Bài 1. Học các chữ a, ă, â, b, c. Hãy nghe hướng dẫn, giữ các nút chấm tương ứng, rồi bấm Gửi. | 4.25 → 7.26 | 2 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/lessons/lesson02_intro.wav` | lesson 2 introduction | Bài 2. Học các chữ d, đ, e, ê, g. Nghe và nhập các chấm nổi rồi bấm Gửi. | Bài 2. Học các chữ d, đ, e, ê, g. Hãy nghe hướng dẫn, giữ các nút chấm tương ứng, rồi bấm Gửi. | 4.79 → 7.90 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/lessons/lesson03_intro.wav` | lesson 3 introduction | Bài 3. Học các chữ h, i, k, l, m. Nghe và nhập các chấm nổi rồi bấm Gửi. | Bài 3. Học các chữ h, i, k, l, m. Hãy nghe hướng dẫn, giữ các nút chấm tương ứng, rồi bấm Gửi. | 4.61 → 7.66 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/lessons/lesson04_intro.wav` | lesson 4 introduction | Bài 4. Học các chữ n, o, ô, ơ, p. Nghe và nhập các chấm nổi rồi bấm Gửi. | Bài 4. Học các chữ n, o, ô, ơ, p. Hãy nghe hướng dẫn, giữ các nút chấm tương ứng, rồi bấm Gửi. | 4.52 → 7.56 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/lessons/lesson05_intro.wav` | lesson 5 introduction | Bài 5. Học các chữ q, r, s, t, u. Nghe và nhập các chấm nổi rồi bấm Gửi. | Bài 5. Học các chữ q, r, s, t, u. Hãy nghe hướng dẫn, giữ các nút chấm tương ứng, rồi bấm Gửi. | 4.56 → 7.51 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/lessons/lesson06_intro.wav` | lesson 6 introduction | Bài 6. Học các chữ ư, v, x, y. Nghe và nhập các chấm nổi rồi bấm Gửi. | Bài 6. Học các chữ ư, v, x, y. Hãy nghe hướng dẫn, giữ các nút chấm tương ứng, rồi bấm Gửi. | 4.25 → 7.23 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/boot.wav` | system boot | Braille Buddy đang khởi động. | Braille Buddy đang khởi động. | 0.96 → 1.48 | 3 | -3.67 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/login.wav` | system login | Hãy nhập mã PIN sáu chữ số bằng các nút chấm và nút Gửi. | Hãy nhập mã PIN sáu chữ số bằng các nút chấm và nút Gửi. | 3.52 → 4.08 | 6 | -3.25 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/pin_setup.wav` | system pin_setup | Thiết lập mã PIN mới gồm sáu chữ số. Nhập lại để xác nhận. | Hãy thiết lập mã PIN gồm sáu chữ số. Sau đó, nhập lại mã PIN để xác nhận. | 3.38 → 5.84 | 0 | -3.22 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/pin_repeat.wav` | system pin_repeat | Hãy nhập lại mã PIN để xác nhận. | Hãy nhập lại mã PIN để xác nhận. | 1.85 → 2.43 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/pin_wrong.wav` | system pin_wrong | Mã PIN chưa đúng. Hãy thử lại. | Mã PIN chưa đúng. Bạn hãy thử lại. | 1.87 → 3.02 | 15 | -3.69 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/pin_locked.wav` | system pin_locked | Thiết bị đang tạm khóa. Vui lòng chờ một phút. | Thiết bị đang tạm khóa. Vui lòng chờ một phút. | 2.18 → 2.91 | 17 | -4.80 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/home.wav` | system home | Trang chủ. Bấm Học để học bài, bấm Luyện tập để ôn tập. | Trang chủ. Bấm nút Học để chọn bài. Bấm nút Luyện tập để ôn tập. | 2.98 → 4.23 | 16 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/study.wav` | system study | Chế độ học. Chọn bài và nhập tổ hợp chấm nổi. | Chế độ học. Chọn bài và nhập tổ hợp chấm nổi. | 2.26 → 2.93 | 3 | -4.05 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/practice.wav` | system practice | Chế độ luyện tập. Nghe chữ, nhập tổ hợp chấm nổi rồi bấm Gửi. | Chế độ luyện tập. Nghe chữ, nhập tổ hợp chấm nổi rồi bấm Gửi. | 3.00 → 3.97 | 0 | -3.77 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/message.wav` | system message | Chế độ tin nhắn. Nhập chữ nổi bằng các nút chấm. | Chế độ tin nhắn. Giữ các nút chấm Braille, rồi bấm Gửi để nhập một ký tự. | 2.25 → 4.44 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/no_content.wav` | system no_content | Nội dung học chưa được phê duyệt hoặc chưa sẵn sàng. | Nội dung học chưa được phê duyệt hoặc chưa sẵn sàng. | 2.39 → 3.12 | 22 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/sd_error.wav` | system sd_error | Không đọc được thẻ nhớ. Hãy kiểm tra thẻ micro SD. | Không đọc được thẻ nhớ micro SD. Hãy kiểm tra thẻ. | 2.68 → 3.50 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/lesson_complete.wav` | system lesson_complete | Bạn đã hoàn thành bài học này. | Bạn đã hoàn thành bài học này. | 1.39 → 1.95 | 4 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/all_complete.wav` | system all_complete | Bạn đã hoàn thành tất cả bài học. | Bạn đã hoàn thành tất cả bài học. | 1.46 → 2.00 | 7 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/replay.wav` | system replay | Đang phát lại hướng dẫn. | Đang phát lại hướng dẫn. | 1.03 → 1.54 | 3 | -3.25 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/offline.wav` | system offline | Không có mạng. Bạn vẫn có thể học và luyện tập. | Không có mạng. Bạn vẫn có thể học và luyện tập. | 2.11 → 2.79 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/idle_wake.wav` | system idle_wake | Thiết bị đã sẵn sàng. | Thiết bị đã sẵn sàng. | 1.03 → 1.57 | 17 | -4.16 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/network_online.wav` | system network_online | Đã kết nối mạng. | Đã kết nối mạng. | 0.71 → 1.20 | 20 | -4.10 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/network_error.wav` | system network_error | Không kết nối được mạng. Tin nhắn sẽ chờ. | Không kết nối được mạng. Tin nhắn sẽ chờ. | 1.72 → 2.57 | 0 | -3.89 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/storage_error.wav` | system storage_error | Lỗi tài nguyên trên thẻ nhớ. Không ghi tiến độ học. | Lỗi tài nguyên trên thẻ nhớ. Không ghi tiến độ học. | 2.36 → 3.26 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/message_confirm.wav` | system message_confirm | Kiểm tra người nhận và nội dung trước khi xác nhận gửi. | Kiểm tra người nhận và nội dung trước khi xác nhận gửi. | 2.51 → 3.17 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/message_sent.wav` | system message_sent | Yêu cầu gửi tin đã được tiếp nhận. Hãy kiểm tra trạng thái giao tin. | Yêu cầu gửi tin đã được tiếp nhận. Hãy kiểm tra trạng thái giao tin. | 3.08 → 4.05 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/message_failed.wav` | system message_failed | Gửi tin thất bại. Bản nháp vẫn còn. | Gửi tin thất bại. Bản nháp vẫn còn. | 1.60 → 2.40 | 0 | -3.10 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/message_unknown.wav` | system message_unknown | Chưa xác định được kết quả gửi. Không tự gửi lại để tránh trùng tin. | Chưa xác định được kết quả gửi. Không tự gửi lại để tránh trùng tin. | 3.08 → 4.09 | 0 | -4.22 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/message_cancelled.wav` | system message_cancelled | Đã hủy thao tác gửi tin. | Đã hủy thao tác gửi tin. | 1.36 → 1.88 | 1 | -3.29 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/inbox_empty.wav` | system inbox_empty | Chưa có tin nhắn mới. | Chưa có tin nhắn mới. | 0.95 → 1.49 | 1 | -6.86 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/contact_missing.wav` | system contact_missing | Chưa chọn người nhận hợp lệ. | Chưa chọn người nhận hợp lệ. | 1.14 → 1.67 | 0 | -3.31 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/ai_review.wav` | system ai_review | Có gợi ý sửa chính tả. Hãy nghe và xác nhận trước khi dùng. | Có gợi ý sửa chính tả. Hãy nghe và xác nhận trước khi dùng. | 2.86 → 3.77 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/ai_timeout.wav` | system ai_timeout | Dịch vụ sửa chính tả không phản hồi. Bản nháp vẫn còn. | Dịch vụ sửa chính tả không phản hồi. Bản nháp vẫn còn. | 2.61 → 3.49 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/tts_unavailable.wav` | system tts_unavailable | Hiện không đọc được nội dung động. Vui lòng thử lại khi có mạng. | Hiện không đọc được nội dung động. Vui lòng thử lại khi có mạng. | 2.79 → 3.66 | 0 | -4.02 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/pin_digit.wav` | system pin_digit | Đã nhận một chữ số. | Đã nhận một chữ số. | 1.14 → 1.63 | 11 | -3.93 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/pin_change.wav` | system pin_change | Đang đổi mã PIN. Hãy xác nhận mã cũ trước. | Đang đổi mã PIN. Hãy xác nhận mã cũ trước. | 2.60 → 3.25 | 11 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/system/draft_changed.wav` | system draft_changed | Đã cập nhật bản nháp. | Đã cập nhật bản nháp. | 0.94 → 1.46 | 10 | -3.69 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/feedback/correct.wav` | feedback correct | Đúng rồi. | Chính xác! Chúng ta sẽ chuyển sang chữ tiếp theo. | 0.49 → 2.94 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/feedback/wrong_01.wav` | feedback wrong_01 | Chưa đúng. Hãy thử lại. | Chưa chính xác. Bạn hãy thử lại. | 1.08 → 2.30 | 7 | -4.57 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/feedback/hint.wav` | feedback hint | Gợi ý: nghe lại tên chữ và vị trí chấm. | Gợi ý: nghe lại tên chữ và vị trí chấm. | 2.50 → 2.94 | 0 | -3.01 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/feedback/wrong_03.wav` | feedback wrong_03 | Chưa đúng. Nghe lại hướng dẫn rồi thử tiếp. | Chưa chính xác. Hãy nghe lại chữ và thử tiếp. | 1.81 → 3.35 | 10 | -4.57 | 8000 | HUMAN_REVIEW_PENDING |
| `/audio/feedback/invalid_cell.wav` | feedback invalid_cell | Tổ hợp chấm chưa hợp lệ. | Tổ hợp chấm chưa hợp lệ. | 1.09 → 1.63 | 0 | -5.30 | 8000 | HUMAN_REVIEW_PENDING |

## Giới hạn của đo tự động

- Không có ASR đối chiếu, nên chưa thể kết luận tệp không thiếu/cắt từ hoặc phát âm đúng tên chữ và chấm Braille.
- Khoảng im lặng đầu/cuối và pause bên trong tính theo RMS cửa sổ 10–100 ms, chỉ là ước tính. Ngưỡng có thể nhầm phụ âm rất nhỏ với im lặng.
- Chưa phát trên MAX98357A hoặc đo thời gian ngắt I2S thực tế. Chưa thử bằng power bank.


## Lượt tinh chỉnh chữ cái đứng riêng 2026-12-10

- TTS giữ Piper `vi_VN-vais1000-medium`. Tốc độ cũ 0,90; hệ thống mới 0,81; chữ đứng riêng 0,72, phần chỉ dẫn chấm 0,81.
- 29 chữ được tổng hợp độc lập, không có tiền tố 'Chữ'. Benchmark có 104 mẫu chữ thường/hoa/tên chữ ở hai tốc độ và 5 nhóm so sánh; kết quả nghe còn `HUMAN_REVIEW_PENDING`.
- Mỗi WAV dạy chữ ghép chữ đứng riêng + 9.600 mẫu zero (600 ms) + chỉ dẫn lấy chấm từ dataset SOURCE_VERIFIED; giữa các số chấm dùng 5.600 mẫu zero (350 ms); cuối 8.000 mẫu zero.
- Dung lượng WAV trước lượt này 8,076,912 byte; sau lượt này 9,194,760 byte.
- Không có kết luận phát âm chữ đơn, nhấn giọng hay so sánh với Google Translate khi chưa nghe. Xem `ALPHABET_PRONUNCIATION_REVIEW.md`.
# Cập nhật 2026-12-10: người dùng từ chối phát âm chữ cái

Người dùng báo chữ đứng riêng nghe như tiếng thở, dù 73 WAV đạt kiểm tra cấu trúc. Phân tích `AUDIO_ROOT_CAUSE_ANALYSIS.md` cho thấy **23/29 WAV Piper thô ngắn dưới 0,20 giây**, trung vị 0,1277 giây; xử lý cắt hầu như không loại mẫu nào. Vì vậy kết quả tự động trước đây không chứng minh chất lượng phát âm. Không thay file đang dùng hoặc gói SD. 29 chữ đang chờ chọn qua `audio_diagnostics/reports/review.html`; 133 ứng viên có trạng thái `HUMAN_REVIEW_PENDING`.

# Gói thử nghiệm gTTS — 2026-12-10

Đã tạo **116 MP3 chữ độc lập** (29 chữ × chữ thường/hoa × thường/chậm), 24 playlist và **73 WAV ứng viên** trong `assets/audio_work/gtts_stage/`. Cache provider-aware có 167 MP3 thô duy nhất (gồm chữ, chấm và lời hệ thống). FFmpeg 9.0 chuyển MP3 24 kHz sang PCM16 mono 16 kHz; chỉ bỏ mẫu **zero đúng nghĩa** ở biên, không dùng VAD/cắt theo RMS. Trung vị mẫu chữ hoa chậm gTTS 0,864 s; đoạn chữ đầu WAV dạy sau bỏ zero biên có trung vị 0,781 s. Piper thô cũ có trung vị 0,128 s. Kết quả này chưa xác nhận âm tiết nghe đúng.

`tools/validate_gtts_stage.py`: **73 WAV, 0 lỗi, 0 cảnh báo đoạn ngắn**; tất cả `HUMAN_REVIEW_PENDING`. Kích thước WAV active 9.194.760 byte; staging 15.244.606 byte. `assets/audio_sd/`, `assets/audio_manifest.json` và `sdcard/` chưa đổi. Gói trên SD chưa phải bản gTTS. Xem [bảng so sánh](GOOGLE_TTS_BENCHMARK.md) và [trang nghe](../audio_diagnostics/gtts/reports/review.html).

