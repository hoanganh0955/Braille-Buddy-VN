"""Write Vietnamese review documents from measured, unapproved gTTS artifacts."""
import json
import statistics
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIAG = ROOT / "audio_diagnostics/gtts"
bench = json.loads((DIAG / "reports/benchmark.json").read_text(encoding="utf-8"))
stage = json.loads((DIAG / "reports/stage_manifest.json").read_text(encoding="utf-8"))
old = json.loads((ROOT / "audio_diagnostics/reports/measurements.json").read_text(encoding="utf-8"))
dictionary = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))["entries"]
old_by = {row["character"]: row for row in old}
name_by = {row["display_name"]: row["canonical_name"] for row in dictionary}
median_new = statistics.median(row["variants"]["upper_slow"]["duration_s"] for row in bench)
median_old = statistics.median(row["stages"]["raw_tts"]["duration_s"] for row in old)
old_size = sum(path.stat().st_size for path in (ROOT / "assets/audio_sd").rglob("*.wav"))
new_size = sum(path.stat().st_size for path in (ROOT / "assets/audio_work/gtts_stage").rglob("*.wav"))

lines = ["# Thử giọng gTTS cho 29 chữ cái — 2026-12-10", "",
         "[Mở trang nghe toàn bộ mẫu và playlist](../audio_diagnostics/gtts/reports/review.html). "
         "MP3 thô, WAV giải mã, 24 playlist và JSON checksum nằm trong `audio_diagnostics/gtts/`. "
         "Chọn một mẫu cho từng chữ sau khi nghe; cột 'đề xuất' chỉ là điểm bắt đầu nghe, **không phải duyệt**.", "",
         "gTTS 2.5.4, `lang=vi`, `tld=com`, so tốc độ thường/chậm. "
         "[Tài liệu gTTS](https://gtts.readthedocs.io/en/stable/) mô tả đây là thư viện truy cập chức năng "
         "TTS của Google Translate. Đây **không phải Google Cloud TTS chính thức**, không có SLA/API contract ổn định; "
         "chỉ dùng thử tạo nội dung tĩnh trong quá trình phát triển. Điều khoản sử dụng và quyền phát hành "
         "âm thanh cần được xác minh trước khi phân phối sản phẩm. Không có lời gọi API trả phí.", "",
         f"Đã tạo {len(bench) * 4} MP3 ứng viên cho {len(bench)} chữ; "
         f"trung vị chữ hoa chậm gTTS {median_new:.3f} s so với Piper thô {median_old:.3f} s. "
         "Thời lượng là tín hiệu kỹ thuật, không chứng minh âm tiết đúng. "
         f"Đã tạo {len(stage)} WAV trong staging; kích thước WAV cũ {old_size:,} byte, "
         f"staging {new_size:,} byte. `assets/audio_sd/` và `sdcard/` chưa đổi.", "",
         "| Chữ | Tên chữ tham chiếu | Piper thô (s) | gTTS thường (s) | gTTS chậm (s) | Đề xuất nghe trước | Trạng thái |",
         "|---|---|---:|---:|---:|---|---|"]
for row in bench:
    char, slug = row["character"], row["slug"]
    lines.append(f"| {char} | {name_by[char]} | {old_by[char]['stages']['raw_tts']['duration_s']:.3f} | "
                 f"{row['variants']['upper_normal']['duration_s']:.3f} | "
                 f"{row['variants']['upper_slow']['duration_s']:.3f} | "
                 f"[chữ hoa chậm](../audio_diagnostics/gtts/decoded/alphabet/upper_slow/{slug}.wav) | "
                 "HUMAN_REVIEW_PENDING |")
lines += ["", "## Các mẫu nghe", "",
          "Mỗi chữ có chữ thường/chữ hoa, thường/chậm. Playlist nhóm A–Ă–Â, E–Ê, O–Ô–Ơ, "
          "U–Ư, D–Đ và cả 29 chữ, mỗi cặp cách nhau một giây. "
          "WAV dạy trong staging dùng tạm chữ hoa chậm, 600 ms ngắt, lời hướng dẫn chấm từ dataset "
          "SOURCE_VERIFIED, 500 ms zero cuối; **không phải bản canonical đã duyệt**. "
          "Nếu một chữ vẫn nghe sai, giữ `HUMAN_REVIEW_FAIL` và thử tên chữ có nguồn hoặc giọng được phép khác. "
          "Không cắt mù từ câu dài.", "", "## Lệnh tái lập", "",
          "```powershell", "$env:UV_CACHE_DIR='.uv-cache'",
          "uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --alphabet-only",
          "uv run --no-project --python 3.13 --with gTTS python tools/generate_audio.py --all",
          "python tools/validate_gtts_stage.py", "```", "",
          "Có thể dùng `--select Ă` để tạo lại một chữ hoặc `--select /audio/letters/aw.wav` "
          "để tạo lại WAV staging của một tài nguyên. Cache chứa MP3 theo provider/version/vi/text NFC/slow/" 
          "pipeline; `--resume` tiếp tục từ cache. Nếu bị từ chối/giới hạn, công cụ dừng hoặc đợi, "
          "không đổi proxy/CAPTCHA. FFmpeg 9.0 giải mã MP3 sang PCM16 mono 16 kHz.", ""]
(ROOT / "docs/GOOGLE_TTS_BENCHMARK.md").write_text("\n".join(lines), encoding="utf-8")

review = ["# Duyệt phát âm 29 chữ cái — gTTS", "",
          "[Nghe bốn biến thể mỗi chữ và playlist](../audio_diagnostics/gtts/reports/review.html). "
          "Đối chiếu bản Piper cũ. Chỉ ghi `HUMAN_REVIEW_PASS` sau khi nghe rõ một âm tiết trọn vẹn, "
          "đúng tên chữ/dấu, không có tiếng thở hoặc từ ngoài ý muốn. Các chữ Ă, Â, Ê, Ô, Ơ, Ư, Đ "
          "và nhóm dễ nhầm cần nghe riêng kỹ hơn. Tên chữ tham chiếu lấy từ từ điển hiện hành; "
          "các biến thể gTTS không tự được chấp thuận.", "",
          "| Chữ | Tên chữ | Chữ thường thường | Chữ thường chậm | Chữ hoa thường | Chữ hoa chậm | Chọn mẫu | Đúng dấu/âm tiết/tự nhiên | Trạng thái | Người/ngày/ghi chú |",
          "|---|---|---|---|---|---|---|---|---|---|"]
for row in bench:
    review.append(f"| {row['character']} | {name_by[row['character']]} | nghe | nghe | nghe | nghe | — | — | HUMAN_REVIEW_PENDING | — |")
review += ["", "Đối với lời thông báo dấu thanh tương lai, nghe riêng từng dấu; hiện gói 73 WAV "
           "chưa có tệp thông báo dấu thanh độc lập. Không dùng kết quả validator để xác nhận phát âm.", ""]
(ROOT / "docs/ALPHABET_PRONUNCIATION_REVIEW.md").write_text("\n".join(review), encoding="utf-8")
print(f"Wrote 29 review rows; staging {len(stage)} WAV")
