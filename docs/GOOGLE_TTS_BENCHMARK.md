# Thử giọng gTTS cho 29 chữ cái — 2026-12-10

[Mở trang nghe toàn bộ mẫu và playlist](../audio_diagnostics/gtts/reports/review.html). MP3 thô, WAV giải mã, 24 playlist và JSON checksum nằm trong `audio_diagnostics/gtts/`. Chọn một mẫu cho từng chữ sau khi nghe; cột 'đề xuất' chỉ là điểm bắt đầu nghe, **không phải duyệt**.

gTTS 2.5.4, `lang=vi`, `tld=com`, so tốc độ thường/chậm. [Tài liệu gTTS](https://gtts.readthedocs.io/en/stable/) mô tả đây là thư viện truy cập chức năng TTS của Google Translate. Đây **không phải Google Cloud TTS chính thức**, không có SLA/API contract ổn định; chỉ dùng thử tạo nội dung tĩnh trong quá trình phát triển. Điều khoản sử dụng và quyền phát hành âm thanh cần được xác minh trước khi phân phối sản phẩm. Không có lời gọi API trả phí.

Đã tạo 116 MP3 ứng viên cho 29 chữ; trung vị chữ hoa chậm gTTS 0.864 s so với Piper thô 0.128 s. Thời lượng là tín hiệu kỹ thuật, không chứng minh âm tiết đúng. Đã tạo 73 WAV trong staging; kích thước WAV cũ 9,194,760 byte, staging 15,244,606 byte. `assets/audio_sd/` và `sdcard/` chưa đổi.

| Chữ | Tên chữ tham chiếu | Piper thô (s) | gTTS thường (s) | gTTS chậm (s) | Đề xuất nghe trước | Trạng thái |
|---|---|---:|---:|---:|---|---|
| A | a | 0.104 | 0.744 | 0.840 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/a.wav) | HUMAN_REVIEW_PENDING |
| Ă | ă | 0.093 | 0.792 | 0.888 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/aw.wav) | HUMAN_REVIEW_PENDING |
| Â | â | 0.104 | 0.768 | 0.864 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/aa.wav) | HUMAN_REVIEW_PENDING |
| B | bê | 0.174 | 0.768 | 0.864 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/b.wav) | HUMAN_REVIEW_PENDING |
| C | xê | 0.116 | 0.768 | 0.888 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/c.wav) | HUMAN_REVIEW_PENDING |
| D | dê | 0.174 | 0.768 | 0.864 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/d.wav) | HUMAN_REVIEW_PENDING |
| Đ | đê | 0.116 | 0.816 | 0.912 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/dd.wav) | HUMAN_REVIEW_PENDING |
| E | e | 0.128 | 0.720 | 0.816 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/e.wav) | HUMAN_REVIEW_PENDING |
| Ê | ê | 0.081 | 0.720 | 0.792 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/ee.wav) | HUMAN_REVIEW_PENDING |
| G | giê | 0.197 | 0.840 | 0.936 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/g.wav) | HUMAN_REVIEW_PENDING |
| H | hát | 0.197 | 0.720 | 0.792 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/h.wav) | HUMAN_REVIEW_PENDING |
| I | i | 0.093 | 0.936 | 1.056 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/i.wav) | HUMAN_REVIEW_PENDING |
| K | ka | 0.139 | 0.744 | 0.840 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/k.wav) | HUMAN_REVIEW_PENDING |
| L | e lờ | 0.395 | 0.936 | 1.056 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/l.wav) | HUMAN_REVIEW_PENDING |
| M | e mờ | 0.488 | 0.984 | 1.128 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/m.wav) | HUMAN_REVIEW_PENDING |
| N | en nờ | 0.395 | 0.960 | 1.104 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/n.wav) | HUMAN_REVIEW_PENDING |
| O | o | 0.093 | 0.768 | 0.864 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/o.wav) | HUMAN_REVIEW_PENDING |
| Ô | ô | 0.116 | 0.768 | 0.864 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/oo.wav) | HUMAN_REVIEW_PENDING |
| Ơ | ơ | 0.128 | 0.744 | 0.840 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/ow.wav) | HUMAN_REVIEW_PENDING |
| P | pê | 0.116 | 0.720 | 0.816 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/p.wav) | HUMAN_REVIEW_PENDING |
| Q | quy | 0.174 | 0.744 | 0.840 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/q.wav) | HUMAN_REVIEW_PENDING |
| R | e rờ | 0.464 | 0.912 | 1.056 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/r.wav) | HUMAN_REVIEW_PENDING |
| S | ét xì | 0.464 | 0.696 | 0.768 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/s.wav) | HUMAN_REVIEW_PENDING |
| T | tê | 0.128 | 0.720 | 0.816 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/t.wav) | HUMAN_REVIEW_PENDING |
| U | u | 0.093 | 0.744 | 0.840 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/u.wav) | HUMAN_REVIEW_PENDING |
| Ư | ư | 0.093 | 0.744 | 0.840 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/uw.wav) | HUMAN_REVIEW_PENDING |
| V | vê | 0.104 | 0.768 | 0.864 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/v.wav) | HUMAN_REVIEW_PENDING |
| X | ích xì | 0.464 | 0.552 | 0.600 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/x.wav) | HUMAN_REVIEW_PENDING |
| Y | y | 0.093 | 0.960 | 1.104 | [chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/y.wav) | HUMAN_REVIEW_PENDING |

## Các mẫu nghe

Mỗi chữ có chữ thường/chữ hoa, thường/chậm. Playlist nhóm A–Ă–Â, E–Ê, O–Ô–Ơ, U–Ư, D–Đ và cả 29 chữ, mỗi cặp cách nhau một giây. WAV dạy trong staging dùng tạm chữ hoa chậm, 600 ms ngắt, lời hướng dẫn chấm từ dataset SOURCE_VERIFIED, 500 ms zero cuối; **không phải bản canonical đã duyệt**. Nếu một chữ vẫn nghe sai, giữ `HUMAN_REVIEW_FAIL` và thử tên chữ có nguồn hoặc giọng được phép khác. Không cắt mù từ câu dài.

## Lệnh tái lập

```powershell
$env:UV_CACHE_DIR='.uv-cache'
uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --alphabet-only
uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --all
python tools/validate_gtts_stage.py
```

Có thể dùng `--select Ă` để tạo lại một chữ hoặc `--select /audio/letters/aw.wav` để tạo lại WAV staging của một tài nguyên. Cache chứa MP3 theo provider/version/vi/text NFC/slow/pipeline; `--resume` tiếp tục từ cache. Nếu bị từ chối/giới hạn, công cụ dừng hoặc đợi, không đổi proxy/CAPTCHA. FFmpeg 9.0 giải mã MP3 sang PCM16 mono 16 kHz.
