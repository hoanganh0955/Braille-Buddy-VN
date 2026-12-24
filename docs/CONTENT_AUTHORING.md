# Biên soạn nội dung Braille và lời đọc

Nguồn chuẩn: [Thông tư 15/2019/TT-BGDĐT](https://chinhphu.vn/default.aspx?docid=198030&pageid=27160), bản [PDF chính thức](https://datafiles.chinhphu.vn/cpp/files/vbpq/2019/10/15-bgddt.signed.pdf) lưu tại `docs/15-2019-TT-BGDDT.signed.pdf`. Bảng 29 chữ và 5 dấu thanh ở trang PDF 4 (trang văn bản 2), ký hiệu trình bày ở PDF 5–6, quy tắc đặt dấu ở PDF 7–8. Cổng Chính phủ ghi hiệu lực từ 16/10/2019; tra cứu tháng 12/2026 thấy nguồn thứ cấp ghi còn hiệu lực, nhưng cần đối chiếu pháp chế trước phát hành chính thức.

`tools/import_official_braille.py` chứa bản chép chấm 1–6 và tạo `assets/lessons.json`, `assets/tone_marks.json`, `assets/braille_symbols.json`. Mỗi chấm d có mask `1 << (d-1)`; Unicode Braille là U+2800 + mask. 29 chữ hiện `SOURCE_VERIFIED`, nghĩa là đã đối chiếu hình trong PDF; **chưa** có giáo viên duyệt. `tools/validate_lessons.py` kiểm 29 chữ, sáu bài, chấm/mask/Unicode, nguồn/trang và chống trùng. `INSTRUCTOR_APPROVED` yêu cầu tên người duyệt và ngày duyệt riêng cho mỗi chữ. `TEST_FIXTURE` không được đưa vào `assets/lessons.json` production. Build mặc định không nhận câu trả lời từ dữ liệu `SOURCE_VERIFIED`; `tools/build_arduino.ps1 -ContentProfile SourceVerifiedDev` chỉ dành cho thử nghiệm có nhãn rõ.

Quy tắc dấu thanh trong `tone_marks.json` là mô tả nguồn, chưa phải codec tự động cho mọi tiếng Việt. Ký hiệu hoa và một số dấu câu trong `braille_symbols.json` cũng chưa được nối vào bộ soạn tin. Không suy từ phép ghép Unicode thông thường sang cách viết Braille nếu chưa kiểm các quy tắc âm tiết `qu`/`gi` của chuẩn.

`tools/generate_catalog.py` tạo `firmware/VietnameseCatalog.h` và `assets/audio_manifest.json`. `tools/generate_audio_text.py` tạo 73 lời đọc trong `assets/audio_text.json`. Giọng Piper `vi_VN-vais1000-medium` được tải bằng `tools/download_piper_voice.py` với SHA256 cố định. Model card nêu dataset VAIS-1000 CC BY 4.0 và mẫu giọng 22,05 kHz; pipeline `tools/synthesize_audio.py` xuất và chuẩn hóa về PCM16 mono 16 kHz qua ffmpeg, lưu ở `assets/audio_sd/`. [Model card](https://huggingface.co/rhasspy/piper-voices/blob/main/vi/vi_VN/vais1000/medium/MODEL_CARD). Ghi công nguồn giọng khi phân phối.

`tools/validate_audio.py --sd-root assets/audio_sd` kiểm định dạng, thời lượng, im lặng và clipping tự động. 73/73 đã qua kiểm định dạng; **chưa nghe kiểm tra** cách phát âm, nội dung, độ rõ, âm lượng thực tế hoặc playback MAX98357A. Không tự chuyển `human_listening_status` sang `APPROVED`. Sau khi giáo viên duyệt dữ liệu và người dùng thử nghe, tạo lại gói SD rồi kiểm `tools/validate_sdcard.py`.

## Tái tạo âm thanh 2026-12-10

Lời cũ được giữ ở `assets/audio_original_text.json`, 73 WAV gốc ở `assets/audio_backup_20261210/`. `tools/generate_audio_text.py` tạo lời mới từ chấm trong bảng `DOTS` nguồn đã xác minh; không đổi mapping. Giọng Piper `vi_VN-vais1000-medium`, `length_scale=1/0.90`, `sentence_silence=0.25` giây. Đây là tham số tổng hợp, không bảo đảm khoảng ngắt thực tế giữa từng chấm.

`uv run --no-project --with piper-tts python tools/synthesize_audio.py` tạo WAV vào `assets/audio_work/refined/`, tái dùng nguồn cache theo SHA256 model/tốc độ/lời đọc. Hỗ trợ `--select /audio/...`, `--dry-run`, chạy tiếp sau ngắt. `tools/normalize_wav.py` chuyển PCM16 mono 16 kHz, cắt yên đầu/cuối thận trọng, cân RMS cho câu ngắn với trần peak -3 dBFS, rồi nối **đúng 8.000 mẫu zero**. Không thêm khoảng dừng trong firmware. Chạy `tools/validate_audio.py --sd-root assets/audio_work/refined` trước khi chép vào `assets/audio_sd/`, sau đó `tools/audit_audio.py --update-manifest`, `tools/prepare_sdcard.py` và `tools/validate_sdcard.py`.

Kết quả tự động và từng tệp ở `docs/AUDIO_QUALITY_REPORT.md`; dùng `tools/preview_audio.py` và `docs/AUDIO_REVIEW_CHECKLIST.md` để nghe duyệt. Tất cả vẫn `HUMAN_REVIEW_PENDING`.

## Mẫu chữ cái rõ nét và pipeline phân đoạn

`assets/pronunciation/vi_alphabet.json` giữ 29 ký tự Unicode NFC tách khỏi `tts_input` của Piper; tên 17 phụ âm lấy từ [giáo trình tiếng Việt Đại học Thành Đô](https://oesr.thanhdo.edu.vn/wp-content/uploads/2025/12/Basic-Vietnamese-1755693547._print.pdf#page=56), không phiên âm tự suy đoán. `tools/build_alphabet_audio.py --phase benchmark` tạo 104 mẫu (29 chữ thường 0,90; 29 thường và 29 hoa 0,72; 17 tên phụ âm 0,72) và 5 nhóm so sánh. Mẫu phụ âm theo tên chữ nguồn, nguyên âm theo chữ thường được dùng tạm cho `audio_sources/alphabet/`; chỉ nghe duyệt mới chọn mẫu cuối. `tools/generate_audio_text.py` tạo câu dạy bắt đầu ngay bằng `A.`, `Ă.`... và lấy chấm từ dataset. Không đổi mapping.

`tools/synthesize_audio.py --force` tạo 44 lời còn lại ở 0,81 và tự ghép 29 WAV chữ: phát âm độc lập 0,72, nhấn tối đa 1,5 dB, 600 ms zero, chỉ dẫn chấm 0,81 với 350 ms giữa số, rồi đúng 500 ms zero cuối. `tools/validate_alphabet_audio.py` kiểm 29 câu, tên chữ, dãy chấm, 600/350/500 ms; `tools/validate_audio.py` kiểm đủ 73. Đây là kiểm kỹ thuật, không xác nhận cách phát âm. Bản WAV trước lượt này ở `assets/audio_backup_pronunciation_20261210/`.
# Tạo âm gTTS thử nghiệm — 2026-12-10

Dùng `uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --alphabet-only`, sau đó `--all`, và `python tools/validate_gtts_stage.py`. FFmpeg 9.0 phải có trên PATH. `--select Ă` tạo lại chữ trong benchmark; `--select /audio/letters/aw.wav` tạo lại một WAV staging. Cache MP3 có khóa provider/version/vi/text NFC/tốc độ/pipeline, không đọc cache Piper. Bản gTTS nằm ở `audio_diagnostics/gtts/` và `assets/audio_work/gtts_stage/`; không ghi vào `assets/audio_sd/` hoặc `sdcard/`. Chỉ chuyển bản sau nghe duyệt, đối chiếu quyền phân phối, cập nhật manifest và checksum. Xem `GOOGLE_TTS_BENCHMARK.md`.

