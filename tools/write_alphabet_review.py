"""Create a human listening sheet with all 29 canonical letters."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
dictionary = json.loads((ROOT / "assets/pronunciation/vi_alphabet.json").read_text(encoding="utf-8"))
high = set("ăâêôơưđ")
lines = ["# Phiếu nghe 29 chữ cái tiếng Việt", "",
         "Mục tiêu tham chiếu: cách phát âm chữ đứng riêng rõ như người học nghe chữ cái tiếng Việt trên Google Translate. "
         "Đây chỉ là mốc nghe của người dùng; dự án không tải âm thanh từ Google Translate. "
         "Piper `vi_VN-vais1000-medium` vẫn là provider tạo file. Chưa có người nghe xác nhận từng chữ.", "",
         "Dùng `python tools/preview_audio.py --benchmark --character Ă` để nghe mốc 0,90 và hai mẫu 0,72 "
         "(chữ thường/chữ hoa); phụ âm còn có `--variant refined_name` theo tên chữ nguồn. "
         "Dùng `--benchmark --comparison a_aw_aa` để nghe nhóm so sánh. "
         "Các nhóm khác: `e_ee`, `o_oo_ow`, `u_uw`, `d_dd`. "
         "File dạy thật ở `assets/audio_sd/audio/letters/` và có khoảng ngắt 600 ms trước hướng dẫn chấm.", "",
         "Với từng hàng, người nghe ghi độ đúng tên chữ, sắc thái Việt, rõ âm, tốc độ, nhấn, tự nhiên, "
         "phân biệt nhóm tương tự, khoảng ngắt 600 ms, rồi chọn HUMAN_REVIEW_PASS / HUMAN_REVIEW_FAIL / REGENERATION_REQUIRED. "
         "`AUTOMATED_VALIDATION_PASS` chỉ xác nhận file và khoảng ngắt, không xác nhận phát âm.", "",
         "| Ưu tiên | Chữ | Tên chữ tham chiếu | Mẫu chữ thường | Mẫu chữ hoa | WAV dạy | Tên chữ đúng | Rõ/tốc độ/nhấn | Phân biệt | Ngắt 600 ms | Trạng thái | Người nghe/ngày/ghi chú |",
         "|---|---|---|---|---|---|---|---|---|---|---|---|"]
for item in dictionary["entries"]:
    slug = Path(item["audio_source"]).stem
    character = item["display_name"]
    priority = "CAO" if item["character"] in high else "thường"
    lines.append(f"| {priority} | {character} | {item['canonical_name']} | `refined_lower/{slug}.wav` | "
                 f"`refined_upper/{slug}.wav` | `audio/letters/{slug}.wav` | — | — | — | — | "
                 "HUMAN_REVIEW_PENDING | — |")
lines += ["", "## Kiểm tra dấu thanh", "",
          "Gói 73 WAV hiện chưa có thông báo riêng cho năm dấu thanh. Khi bổ sung, cần nghe từng dấu, "
          "vị trí trong âm tiết và cách phân biệt; không gán PASS trước khi có mẫu thực tế.", ""]
target = ROOT / "docs/ALPHABET_PRONUNCIATION_REVIEW.md"
target.write_text("\n".join(lines), encoding="utf-8")
print(f"Wrote {len(dictionary['entries'])} review rows")
