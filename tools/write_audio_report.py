"""Build a reviewable Markdown audit from the machine-readable per-file measurements."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
old = json.loads((ROOT / "docs/audio_audit_original.json").read_text(encoding="utf-8"))
new = json.loads((ROOT / "docs/audio_audit.json").read_text(encoding="utf-8"))
lines = ["# Báo cáo chất lượng 73 tệp âm thanh — 2026-12-10", "",
         "Đây là **kiểm tra tự động**, chưa phải thẩm định bằng tai. Đã đo đủ 73 WAV gốc và 73 WAV mới. "
         "Bản gốc giữ ở `assets/audio_backup_20261210/`; bản mới ở `assets/audio_sd/`. "
         "Bảng số liệu đầy đủ, gồm SHA256, peak, RMS, độ dài khoảng lặng đầu/cuối và pause nghi vấn: "
         "`docs/audio_audit_original.json` và `docs/audio_audit.json`.", "",
         f"- Dung lượng audio gốc: {sum(x['size_bytes'] for x in old):,} byte; mới: {sum(x['size_bytes'] for x in new):,} byte.",
         "- 73 tệp được tổng hợp lại bằng Piper `vi_VN-vais1000-medium`, tốc độ 0,90; 73/73 qua kiểm tra WAV PCM16 mono 16 kHz.",
         "- 73/73 tệp mới có đúng 8.000 mẫu zero cuối (500 ms); WAV cũ không có đuôi zero bắt buộc.",
         "- Mỗi tệp `HUMAN_REVIEW_PENDING`. Nhận dạng cuối câu, phát âm, nhấn giọng, chữ sót/lặp và khoảng nghỉ chỉ có thể xác nhận bằng nghe.",
         f"- Peak mới từ {min(x['peak_dbfs'] for x in new):.2f} đến {max(x['peak_dbfs'] for x in new):.2f} dBFS; không phát hiện mẫu clipping. RMS là phép đo thích hợp hơn LUFS cho câu rất ngắn; chưa đo perceived loudness bằng tai.",
         "- Bộ phát firmware gửi tối đa 512 byte/tick theo thứ tự. Ngắt ưu tiên khởi tạo lại I2S TX để bỏ dữ liệu đang chờ; cần xác minh DMA/loa thực tế. Không có `delay(500)`.",
         "- `sdcard/manifest.json` được cập nhật SHA256, `production_ready=false` do chưa có người nghe duyệt và mapping Braille chưa được giáo viên duyệt.",
         "", "## Danh sách từng tệp", "",
         "`Đầu` và `đuôi` là ước tính theo ngưỡng mức tín hiệu; đuôi zero cuối được đếm chính xác. "
         "Các khoảng yên bên trong có thể là ngắt câu tự nhiên hoặc TTS bỏ sót từ, cần nghe.", "",
         "| Tệp | Mục đích | Lời cũ | Lời mới | Gốc → mới (giây) | Đầu mới (ms) | Peak mới (dBFS) | Đuôi zero | Đánh giá |",
         "|---|---|---|---|---:|---:|---:|---:|---|"]
for before, after in zip(old, new):
    assert before["path"] == after["path"]
    safe = lambda value: str(value).replace("|", "\\|")
    lines.append(f"| `{after['path']}` | {safe(after['purpose'])} | {safe(before['original_transcript'])} | "
                 f"{safe(after['refined_transcript'])} | {before['duration_seconds']:.2f} → "
                 f"{after['duration_seconds']:.2f} | {after['leading_silence_ms_estimate']} | "
                 f"{after['peak_dbfs']:.2f} | {after['trailing_silence_samples']} | HUMAN_REVIEW_PENDING |")
lines += ["", "## Giới hạn của đo tự động", "",
          "- Không có ASR đối chiếu, nên chưa thể kết luận tệp không thiếu/cắt từ hoặc phát âm đúng tên chữ và chấm Braille.",
          "- Khoảng im lặng đầu/cuối và pause bên trong tính theo RMS cửa sổ 10–100 ms, chỉ là ước tính. "
          "Ngưỡng có thể nhầm phụ âm rất nhỏ với im lặng.",
          "- Chưa phát trên MAX98357A hoặc đo thời gian ngắt I2S thực tế. Chưa thử bằng power bank.", ""]
previous = ROOT / "docs/audio_audit_pre_alphabet.json"
if previous.exists():
    before = json.loads(previous.read_text(encoding="utf-8"))
    lines += ["", "## Lượt tinh chỉnh chữ cái đứng riêng 2026-12-10", "",
              f"- TTS giữ Piper `vi_VN-vais1000-medium`. Tốc độ cũ 0,90; hệ thống mới 0,81; "
              "chữ đứng riêng 0,72, phần chỉ dẫn chấm 0,81.",
              "- 29 chữ được tổng hợp độc lập, không có tiền tố 'Chữ'. "
              "Benchmark có 104 mẫu chữ thường/hoa/tên chữ ở hai tốc độ và 5 nhóm so sánh; kết quả nghe còn `HUMAN_REVIEW_PENDING`.",
              "- Mỗi WAV dạy chữ ghép chữ đứng riêng + 9.600 mẫu zero (600 ms) + "
              "chỉ dẫn lấy chấm từ dataset SOURCE_VERIFIED; giữa các số chấm dùng 5.600 mẫu zero (350 ms); cuối 8.000 mẫu zero.",
              f"- Dung lượng WAV trước lượt này {sum(x['size_bytes'] for x in before):,} byte; "
              f"sau lượt này {sum(x['size_bytes'] for x in new):,} byte.",
              "- Không có kết luận phát âm chữ đơn, nhấn giọng hay so sánh với Google Translate khi chưa nghe. "
              "Xem `ALPHABET_PRONUNCIATION_REVIEW.md`.", ""]
(ROOT / "docs/AUDIO_QUALITY_REPORT.md").write_text("\n".join(lines), encoding="utf-8")
print(f"Wrote report for {len(new)} WAV files")
