# Braille Buddy VN

Trao đổi và báo cáo bằng tiếng Việt. Đọc `AGENTS.md` để biết quy tắc an toàn, GPIO Revision 9.2 và giới hạn flash.

- Checkpoint mới nhất nằm ở **cuối** `docs/SESSION_HANDOFF.md`; các checkpoint trong `AGENTS.md` có thể cũ hơn.
- OLED: `docs/OLED_INTEGRATION_REPORT.md`. Kết quả test: `docs/TEST_MATRIX.md`.
- Flash chỉ app-only vào app0, sau live preflight và phê duyệt riêng của người dùng.
- Đổi dây chỉ khi đã ngắt USB và mọi nguồn ngoài.
- Host tests: `tools/run_host_tests.ps1`.
- Dự án có repo git riêng (gốc là thư mục này, remote private trên GitHub). Thư mục home cũng là một repo khác: không commit hoặc push từ đó. Commit/push chỉ khi người dùng yêu cầu.
- `production_ready=false` cho đến khi nghiệm thu.
