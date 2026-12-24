# API contract backend nền (mock only)

Các endpoint thiết bị hiện kiểm tra Bearer device token riêng. Triển khai production yêu cầu HTTPS với kiểm tra CA/hostname; bản Compose thử nghiệm chỉ bind HTTP trên `127.0.0.1`, chưa có TLS. Mã PIN không gửi lên backend. Token Zalo/AI chỉ trên server.

Profile `PROFILE_STANDALONE_NO_MIC` vẫn giữ hợp đồng tin nhắn/AI/TTS. Firmware chưa có HTTPS client hay gửi tin; không có endpoint nào được gọi từ firmware hiện tại. Voice/STT/wake word được hoãn và không phải điều kiện gọi API này.

| Route | Yêu cầu | Trả về |
|---|---|---|
| `GET /v1/contacts?limit=...` | Bearer device token; chỉ contact `enabled=1`, limit 1–50 | danh sách ID contact, không lộ OA UID |
| `GET /v1/inbox/unread-count` | Bearer device token | số tin `UNREAD` của thiết bị |
| `POST /v1/messages` | Bearer device token; `idempotency_key`, contact ID allowlist, body UTF-8 ≤300 codepoints | `message_id`, `status=QUEUED`; không khẳng định đã giao |
| `GET /v1/messages/{id}` | Bearer device token | trạng thái tin đi |
| `GET /v1/inbox?cursor=...&limit=...` | Bearer device token; cursor số tăng dần | danh sách tin đến có giới hạn, cursor mới |
| `POST /v1/inbox/{id}/ack` | Bearer device token | ACK idempotent |
| `POST /admin/contacts` | Bearer admin token | tạo/cập nhật contact allowlist và OA UID |
| `POST /admin/mock-incoming` | Bearer admin token | tạo tin thử, dedup theo event ID; chỉ dùng test |
| `POST /admin/process-once` | Bearer admin token | xử lý một tin queued bằng MockZaloProvider |
| `POST /webhooks/zalo` | chưa có validator chính thức | **503**, không nhận/lưu payload |

Trạng thái hiện tại: QUEUED → SUBMITTING → **MOCK_ACCEPTED** trong mock, hoặc FAILED khi provider từ chối chắc chắn. Timeout/lỗi không rõ kết quả → UNKNOWN và cần đối soát, không retry mù. OA_ACCEPTED/DELIVERED/READ chỉ được dùng sau khi upstream thật cung cấp bằng chứng. Endpoint Zalo, token refresh và webhook validation chưa chốt; RealZaloProvider chưa triển khai. Backend không chứng minh thiết bị đã xác nhận nội dung bằng thao tác vật lý; firmware Message Manager còn phải thực hiện bước đó trước khi gọi API.

Đối chiếu tài liệu OA ngày 2026-12-08: [hướng dẫn cấp quyền](https://oa.zalo.me/home/documents/guides/Khoi-tao-ung-dung-va-cap-quyen_117071366476220195) yêu cầu OA, Zalo App và cấp quyền; webhook là POST đến URL của ứng dụng. [Tổng quan các loại tin](https://oa.zalo.me/home/documents/guides/tong-quan-cac-loai-tin-nhan-tren-zalo-official-account-_3651713298729094511) nêu UID theo từng OA và Tin Tư vấn qua OpenAPI cần người dùng từng tương tác với OA; cửa sổ gửi qua OpenAPI là 7 ngày từ tương tác cuối theo tài liệu hiện tại. Chưa xác minh endpoint kỹ thuật, chữ ký webhook hoặc quy trình refresh token qua tài liệu chi tiết; không tự suy diễn adapter thật.
# Firmware sync 2026-12-10

Firmware sau mở khóa PIN gọi `GET /v1/inbox/unread-count` bằng Bearer device token qua HTTPS với CA lưu NVS. Backend trả đúng `{"unread":N}` (có thể có whitespace); firmware giới hạn Content-Length 1–128 byte, chỉ đọc tối đa 128 byte, từ chối body khác và hiển thị tối đa 255. Khi PIN khóa, số đếm cục bộ về 0. Endpoint này không mang nội dung tin nhắn. Chưa kiểm TLS/HTTP thật trên board.

