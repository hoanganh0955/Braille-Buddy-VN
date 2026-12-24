# Braille Buddy VN

Trao đổi và báo cáo bằng tiếng Việt. Đọc `AGENTS.md` để biết quy tắc an toàn, GPIO Revision 9.2 và giới hạn flash.

- Checkpoint mới nhất nằm ở **cuối** `docs/SESSION_HANDOFF.md`; các checkpoint trong `AGENTS.md` có thể cũ hơn.
- OLED: `docs/OLED_INTEGRATION_REPORT.md`. Kết quả test: `docs/TEST_MATRIX.md`.
- Flash chỉ app-only vào app0, sau live preflight và phê duyệt riêng của người dùng.
- Đổi dây chỉ khi đã ngắt USB và mọi nguồn ngoài.
- Host tests: `tools/run_host_tests.ps1`.
- Git root là thư mục home của người dùng, không phải thư mục dự án: không dùng `git add -A` hoặc `git add .` từ root.
- `production_ready=false` cho đến khi nghiệm thu.
