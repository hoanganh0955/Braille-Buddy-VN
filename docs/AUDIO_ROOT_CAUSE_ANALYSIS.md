# Phân tích gốc lỗi phát âm chữ cái — 2026-12-10

## Kết luận có bằng chứng

Piper `vi_VN-vais1000-medium` sinh **23/29** chữ dưới 0,20 giây ngay trong WAV thô 22.050 Hz. Trung vị WAV thô 0.1277 giây; sau bước cắt 0.1278 giây. Bước cắt RMS loại tối đa 0.0 ms trong mẫu được chọn, nên không phải nguyên nhân chính. WAV chuẩn hóa dài hơn chủ yếu vì 0,5 giây im lặng bắt buộc. Người dùng đã nghe WAV cuối và báo các chữ như tiếng thở; đây là bằng chứng cảm nhận rằng âm tiết chưa đạt, không phải kết quả suy từ ngưỡng thời lượng. Một sample chạm 32767 trong mỗi WAV thô; chưa đủ để kết luận clipping nghe được.

## Kiểm tra từng công đoạn

`audio_diagnostics/` giữ `raw_tts`, `resampled` (chỉ chuyển PCM), `trimmed` (chỉ để đo), `normalized`, `segmented` (đầu WAV dạy) và `final` (bản đang dùng). `reports/measurements.json` chứa text, giọng/tốc độ của ứng viên, format, thời lượng, ước lượng tiếng nói, im lặng đầu/cuối, RMS, peak, clipping, SHA256. Bản chuẩn hóa hiện tại vẫn bị người dùng từ chối; file dạy và SD chưa được thay.

| Chữ | Thô (s) | Chỉ chuyển dạng (s) | Cắt (s) | Chuẩn hóa gồm đuôi 0,5 s (s) | Đoạn chữ trong WAV dạy (s) | Loại đầu/cuối (ms) |
|---|---:|---:|---:|---:|---:|---:|
| A | 0.104 | 0.104 | 0.104 | 0.605 | 0.104 | 0.0 |
| Ă | 0.093 | 0.093 | 0.093 | 0.593 | 0.093 | 0.0 |
| Â | 0.104 | 0.104 | 0.104 | 0.605 | 0.104 | 0.0 |
| B | 0.174 | 0.174 | 0.174 | 0.674 | 0.174 | 0.0 |
| C | 0.116 | 0.116 | 0.116 | 0.616 | 0.116 | 0.0 |
| D | 0.174 | 0.174 | 0.174 | 0.674 | 0.174 | 0.0 |
| Đ | 0.116 | 0.116 | 0.116 | 0.616 | 0.116 | 0.0 |
| E | 0.128 | 0.128 | 0.128 | 0.628 | 0.128 | 0.0 |
| Ê | 0.081 | 0.081 | 0.081 | 0.581 | 0.081 | 0.0 |
| G | 0.197 | 0.197 | 0.197 | 0.697 | 0.197 | 0.0 |
| H | 0.197 | 0.197 | 0.197 | 0.697 | 0.197 | 0.0 |
| I | 0.093 | 0.093 | 0.093 | 0.593 | 0.093 | 0.0 |
| K | 0.139 | 0.139 | 0.139 | 0.639 | 0.139 | 0.0 |
| L | 0.395 | 0.395 | 0.395 | 0.895 | 0.395 | 0.0 |
| M | 0.488 | 0.488 | 0.488 | 0.988 | 0.487 | 0.0 |
| N | 0.395 | 0.395 | 0.395 | 0.895 | 0.395 | 0.0 |
| O | 0.093 | 0.093 | 0.093 | 0.593 | 0.093 | 0.0 |
| Ô | 0.116 | 0.116 | 0.116 | 0.616 | 0.116 | 0.0 |
| Ơ | 0.128 | 0.128 | 0.128 | 0.628 | 0.128 | 0.0 |
| P | 0.116 | 0.116 | 0.116 | 0.616 | 0.116 | 0.0 |
| Q | 0.174 | 0.174 | 0.174 | 0.674 | 0.174 | 0.0 |
| R | 0.464 | 0.464 | 0.464 | 0.964 | 0.464 | 0.0 |
| S | 0.464 | 0.464 | 0.464 | 0.964 | 0.464 | 0.0 |
| T | 0.128 | 0.128 | 0.128 | 0.628 | 0.128 | 0.0 |
| U | 0.093 | 0.093 | 0.093 | 0.593 | 0.093 | 0.0 |
| Ư | 0.093 | 0.093 | 0.093 | 0.593 | 0.093 | 0.0 |
| V | 0.104 | 0.104 | 0.104 | 0.605 | 0.104 | 0.0 |
| X | 0.464 | 0.464 | 0.464 | 0.964 | 0.464 | 0.0 |
| Y | 0.093 | 0.093 | 0.093 | 0.593 | 0.093 | 0.0 |

## Ứng viên và giới hạn

Mỗi chữ có mẫu chữ thường gốc, chữ thường mới, chữ hoa, và lặp trong ngữ cảnh; 17 phụ âm còn có tên chữ từ từ điển hiện tại. Tất cả 133 ứng viên đều giữ bản không cắt/không tăng gain. Mẫu lặp giữ nguyên toàn câu; chưa tách mù một lần đọc. 15 playlist nhóm tương tự có 1 giây im lặng giữa các chữ. Không có ứng viên nào được chọn làm bản thay thế. Các phép đo chỉ chỉ ra nơi lỗi xuất hiện; chúng không xác nhận âm đúng.

Giọng Piper thứ hai `25hours_single-low` có giấy phép tập huấn luyện ghi 'Unknown', nên chưa tải/sử dụng. Google Cloud và Azure hỗ trợ tiếng Việt theo tài liệu chính thức nhưng cần tài khoản/credential và có thể tính phí; chưa gọi API, chưa phát sinh phí. Không dùng endpoint Google Translate không chính thức. Máy Windows hiện chỉ có giọng tiếng Anh.

Nguồn: [Piper vais1000 model card](https://huggingface.co/rhasspy/piper-voices/blob/main/vi/vi_VN/vais1000/medium/MODEL_CARD), [Piper 25hours model card](https://huggingface.co/rhasspy/piper-voices/blob/main/vi/vi_VN/25hours_single/low/MODEL_CARD), [Google Cloud voices](https://docs.cloud.google.com/text-to-speech/docs/list-voices-and-types), [Azure language support](https://learn.microsoft.com/en-us/azure/ai-services/speech-service/language-support).

## Cổng chất lượng

Mở `audio_diagnostics/reports/review.html` và nghe mẫu. Chỉ sau khi người nghe chọn/duyệt một phát âm đầy đủ cho từng chữ mới được tạo lại 29 WAV dạy. `build_alphabet_audio.py` hiện từ chối tạo WAV dạy nếu `pronunciation_review_status` chưa là `HUMAN_REVIEW_PASS`; benchmark không tự ghi đè thư viện canonical. Không coi mẫu lặp nguyên câu là tài nguyên chữ đứng riêng. `sdcard/production_ready=false` giữ nguyên.
# Bổ sung: đối chứng gTTS 2026-12-10

gTTS 2.5.4 tạo 116 MP3 thô cho 29 chữ; trung vị chữ hoa chậm sau giải mã 0,864 giây, không còn hiện tượng 23/29 chữ dưới 0,20 giây của Piper. Pipeline mới chỉ bỏ mẫu số 0 ở biên, không dùng bộ cắt RMS. Chữ trong WAV dạy staging có trung vị 0,781 giây trước khoảng ngắt 600 ms; chênh lệch với WAV giải mã do mẫu zero của MP3, chưa có bằng chứng bị mất âm có biên độ khác 0. Chỉ người nghe mới xác nhận được âm tiết trọn vẹn và đúng dấu.

