"""Summarize measured stages; never infer pronunciation acceptance from statistics."""
import json
import statistics
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
rows = json.loads((ROOT / "audio_diagnostics/reports/measurements.json").read_text(encoding="utf-8"))
short = sum(row["stages"]["raw_tts"]["duration_s"] < .2 for row in rows)
removed = max((row["trimmed_leading_samples"] + row["trimmed_trailing_samples"]) / 16
              for row in rows)
median = lambda key: statistics.median(row["stages"][key]["duration_s"] for row in rows)

lines = ["# Phân tích gốc lỗi phát âm chữ cái — 2026-12-10", "",
         "## Kết luận có bằng chứng", "",
         f"Piper `vi_VN-vais1000-medium` sinh **{short}/29** chữ dưới 0,20 giây ngay trong WAV thô 22.050 Hz. "
         f"Trung vị WAV thô {median('raw_tts'):.4f} giây; sau bước cắt {median('trimmed'):.4f} giây. "
         f"Bước cắt RMS loại tối đa {removed:.1f} ms trong mẫu được chọn, nên không phải nguyên nhân chính. "
         "WAV chuẩn hóa dài hơn chủ yếu vì 0,5 giây im lặng bắt buộc. "
         "Người dùng đã nghe WAV cuối và báo các chữ như tiếng thở; đây là bằng chứng cảm nhận rằng âm tiết chưa đạt, "
         "không phải kết quả suy từ ngưỡng thời lượng. Một sample chạm 32767 trong mỗi WAV thô; "
         "chưa đủ để kết luận clipping nghe được.", "",
         "## Kiểm tra từng công đoạn", "",
         "`audio_diagnostics/` giữ `raw_tts`, `resampled` (chỉ chuyển PCM), `trimmed` (chỉ để đo), "
         "`normalized`, `segmented` (đầu WAV dạy) và `final` (bản đang dùng). "
         "`reports/measurements.json` chứa text, giọng/tốc độ của ứng viên, format, thời lượng, "
         "ước lượng tiếng nói, im lặng đầu/cuối, RMS, peak, clipping, SHA256. "
         "Bản chuẩn hóa hiện tại vẫn bị người dùng từ chối; file dạy và SD chưa được thay.", "",
         "| Chữ | Thô (s) | Chỉ chuyển dạng (s) | Cắt (s) | Chuẩn hóa gồm đuôi 0,5 s (s) | Đoạn chữ trong WAV dạy (s) | Loại đầu/cuối (ms) |",
         "|---|---:|---:|---:|---:|---:|---:|"]
for row in rows:
    stage = row["stages"]
    lines.append(f"| {row['character']} | {stage['raw_tts']['duration_s']:.3f} | "
                 f"{stage['resampled']['duration_s']:.3f} | {stage['trimmed']['duration_s']:.3f} | "
                 f"{stage['normalized']['duration_s']:.3f} | {stage['segmented']['duration_s']:.3f} | "
                 f"{(row['trimmed_leading_samples'] + row['trimmed_trailing_samples']) / 16:.1f} |")
lines += ["", "## Ứng viên và giới hạn", "",
          "Mỗi chữ có mẫu chữ thường gốc, chữ thường mới, chữ hoa, và lặp trong ngữ cảnh; "
          "17 phụ âm còn có tên chữ từ từ điển hiện tại. Tất cả 133 ứng viên đều giữ bản không cắt/không tăng gain. "
          "Mẫu lặp giữ nguyên toàn câu; chưa tách mù một lần đọc. 15 playlist nhóm tương tự "
          "có 1 giây im lặng giữa các chữ. Không có ứng viên nào được chọn làm bản thay thế. "
          "Các phép đo chỉ chỉ ra nơi lỗi xuất hiện; chúng không xác nhận âm đúng.", "",
          "Giọng Piper thứ hai `25hours_single-low` có giấy phép tập huấn luyện ghi 'Unknown', "
          "nên chưa tải/sử dụng. Google Cloud và Azure hỗ trợ tiếng Việt theo tài liệu chính thức "
          "nhưng cần tài khoản/credential và có thể tính phí; chưa gọi API, chưa phát sinh phí. "
          "Không dùng endpoint Google Translate không chính thức. Máy Windows hiện chỉ có giọng tiếng Anh.", "",
          "Nguồn: [Piper vais1000 model card](https://huggingface.co/rhasspy/piper-voices/blob/main/vi/vi_VN/vais1000/medium/MODEL_CARD), "
          "[Piper 25hours model card](https://huggingface.co/rhasspy/piper-voices/blob/main/vi/vi_VN/25hours_single/low/MODEL_CARD), "
          "[Google Cloud voices](https://docs.cloud.google.com/text-to-speech/docs/list-voices-and-types), "
          "[Azure language support](https://learn.microsoft.com/en-us/azure/ai-services/speech-service/language-support).", "",
          "## Cổng chất lượng", "",
          "Mở `audio_diagnostics/reports/review.html` và nghe mẫu. Chỉ sau khi người nghe chọn/duyệt "
          "một phát âm đầy đủ cho từng chữ mới được tạo lại 29 WAV dạy. "
          "`build_alphabet_audio.py` hiện từ chối tạo WAV dạy nếu `pronunciation_review_status` chưa là "
          "`HUMAN_REVIEW_PASS`; benchmark không tự ghi đè thư viện canonical. "
          "Không coi mẫu lặp nguyên câu là tài nguyên chữ đứng riêng. `sdcard/production_ready=false` giữ nguyên.", ""]
(ROOT / "docs/AUDIO_ROOT_CAUSE_ANALYSIS.md").write_text("\n".join(lines), encoding="utf-8")

review = ["# Phiếu nghe đối chiếu 29 chữ", "",
          "Mở [trang nghe thử](../audio_diagnostics/reports/review.html) trong trình duyệt cục bộ. "
          "Nghe mỗi chữ theo thứ tự `raw_tts` → `normalized` → `segmented` → "
          "`raw_lower` → `raw_upper` → `canonical_name` (nếu có) → `context_repeat`. "
          "Mẫu `context_repeat` là cả câu lặp, chưa có chữ đơn được tách. "
          "Chọn ứng viên chỉ khi toàn bộ tên chữ nghe đủ, đúng dấu, không có từ thừa. "
          "Google Translate tiếng Việt là mốc nghe của người dùng, không phải nguồn âm được tải.", "",
          "Nhóm ưu tiên: A–Ă–Â, E–Ê, O–Ô–Ơ, U–Ư, D–Đ. "
          "Trên trang HTML có playlist 1 giây ngắt giữa các chữ cho ba biến thể. "
          "Các lựa chọn hiện đều `HUMAN_REVIEW_PENDING`; bản đang dùng bị người dùng đánh giá không đạt.", "",
          "| Chữ | Ứng viên có thể nghe | Đúng tên/dấu | Âm tiết trọn vẹn | Tự nhiên | Lựa chọn | Ghi chú/người/ngày |",
          "|---|---|---|---|---|---|---|"]
for row in rows:
    names = ", ".join(row["candidates"])
    review.append(f"| {row['character']} | {names} | — | — | — | HUMAN_REVIEW_PENDING | — |")
review += ["", "Không chuyển trạng thái sang `HUMAN_REVIEW_PASS` chỉ dựa trên thời lượng, "
           "checksum, định dạng WAV hoặc nhận dạng tiếng nói tự động.", ""]
(ROOT / "docs/ALPHABET_PRONUNCIATION_REVIEW.md").write_text("\n".join(review), encoding="utf-8")
print(f"Report: {len(rows)} letters, {short} raw under 0.2 s, max trim {removed:.1f} ms")
