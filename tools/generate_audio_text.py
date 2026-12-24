"""Create reviewable Vietnamese narration for each static audio catalog path."""
import json
from pathlib import Path

from import_official_braille import DOTS
from generate_catalog import SLUGS

ROOT = Path(__file__).resolve().parents[1]
DOT_NAMES = {"1": "một", "2": "hai", "3": "ba", "4": "bốn", "5": "năm", "6": "sáu"}
SYSTEM_TEXT = {
    "boot": "Braille Buddy đang khởi động.",
    "login": "Hãy nhập mã PIN sáu chữ số bằng các nút chấm và nút Gửi.",
    "pin_setup": "Hãy thiết lập mã PIN gồm sáu chữ số. Sau đó, nhập lại mã PIN để xác nhận.",
    "pin_repeat": "Hãy nhập lại mã PIN để xác nhận.",
    "pin_wrong": "Mã PIN chưa đúng. Bạn hãy thử lại.",
    "pin_locked": "Thiết bị đang tạm khóa. Vui lòng chờ một phút.",
    "home": "Trang chủ. Bấm nút Học để chọn bài. Bấm nút Luyện tập để ôn tập.",
    "study": "Chế độ học. Chọn bài và nhập tổ hợp chấm nổi.",
    "practice": "Chế độ luyện tập. Nghe chữ, nhập tổ hợp chấm nổi rồi bấm Gửi.",
    "message": "Chế độ tin nhắn. Giữ các nút chấm Braille, rồi bấm Gửi để nhập một ký tự.",
    "no_content": "Nội dung học chưa được phê duyệt hoặc chưa sẵn sàng.",
    "sd_error": "Không đọc được thẻ nhớ micro SD. Hãy kiểm tra thẻ.",
    "lesson_complete": "Bạn đã hoàn thành bài học này.",
    "all_complete": "Bạn đã hoàn thành tất cả bài học.",
    "replay": "Đang phát lại hướng dẫn.",
    "offline": "Không có mạng. Bạn vẫn có thể học và luyện tập.",
    "idle_wake": "Thiết bị đã sẵn sàng.",
    "network_online": "Đã kết nối mạng.",
    "network_error": "Không kết nối được mạng. Tin nhắn sẽ chờ.",
    "storage_error": "Lỗi tài nguyên trên thẻ nhớ. Không ghi tiến độ học.",
    "message_confirm": "Kiểm tra người nhận và nội dung trước khi xác nhận gửi.",
    "message_sent": "Yêu cầu gửi tin đã được tiếp nhận. Hãy kiểm tra trạng thái giao tin.",
    "message_failed": "Gửi tin thất bại. Bản nháp vẫn còn.",
    "message_unknown": "Chưa xác định được kết quả gửi. Không tự gửi lại để tránh trùng tin.",
    "message_cancelled": "Đã hủy thao tác gửi tin.",
    "inbox_empty": "Chưa có tin nhắn mới.",
    "contact_missing": "Chưa chọn người nhận hợp lệ.",
    "ai_review": "Có gợi ý sửa chính tả. Hãy nghe và xác nhận trước khi dùng.",
    "ai_timeout": "Dịch vụ sửa chính tả không phản hồi. Bản nháp vẫn còn.",
    "tts_unavailable": "Hiện không đọc được nội dung động. Vui lòng thử lại khi có mạng.",
    "pin_digit": "Đã nhận một chữ số.",
    "pin_change": "Đang đổi mã PIN. Hãy xác nhận mã cũ trước.",
    "draft_changed": "Đã cập nhật bản nháp.",
}
FEEDBACK_TEXT = {"correct": "Chính xác! Chúng ta sẽ chuyển sang chữ tiếp theo.",
                 "wrong_01": "Chưa chính xác. Bạn hãy thử lại.",
                 "hint": "Gợi ý: nghe lại tên chữ và vị trí chấm.",
                 "wrong_03": "Chưa chính xác. Hãy nghe lại chữ và thử tiếp.",
                 "invalid_cell": "Tổ hợp chấm chưa hợp lệ."}


def generate() -> dict:
    catalog = json.loads((ROOT / "assets" / "audio_manifest.json").read_text(encoding="utf-8"))
    letters = list(DOTS)
    texts = {}
    for char, slug in zip(letters, SLUGS):
        spoken = [f"chấm {DOT_NAMES[c]}" for c in DOTS[char]]
        dots = spoken[0] if len(spoken) == 1 else ", ".join(spoken[:-1]) + " và " + spoken[-1]
        texts[f"/audio/letters/{slug}.wav"] = f"{char.upper()}. Tổ hợp phím gồm {dots}."
    lessons = json.loads((ROOT / "assets" / "lessons.json").read_text(encoding="utf-8"))["lessons"]
    for item in lessons:
        number = item["number"]
        letters_text = ", ".join(item["letters"])
        texts[f"/audio/lessons/lesson{number:02d}_intro.wav"] = (
            f"Bài {number}. Học các chữ {letters_text}. Hãy nghe hướng dẫn, giữ các nút chấm tương ứng, rồi bấm Gửi.")
    for key, value in SYSTEM_TEXT.items():
        texts[f"/audio/system/{key}.wav"] = value
    for key, value in FEEDBACK_TEXT.items():
        texts[f"/audio/feedback/{key}.wav"] = value
    paths = {entry["path"] for entry in catalog["files"]}
    assert paths == set(texts), (paths - set(texts), set(texts) - paths)
    result = {"schema": 1, "locale": "vi-VN", "provider": "Piper vi_VN-vais1000-medium",
              "model_sha256": "0567643f67b8329a46b3f0b549befc58e1e7e21ef558677768068d23a41d8471",
              "speaking_rate": 0.81, "alphabet_speaking_rate": 0.72,
              "sentence_pause_seconds": 0.25, "alphabet_pause_seconds": 0.6,
              "dot_pause_seconds": 0.35,
              "trailing_silence_seconds": 0.5,
              "human_listening_status": "HUMAN_REVIEW_PENDING", "texts": texts}
    (ROOT / "assets" / "audio_text.json").write_text(
        json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return result


if __name__ == "__main__":
    result = generate()
    print(f"Prepared {len(result['texts'])} Vietnamese narration texts")
