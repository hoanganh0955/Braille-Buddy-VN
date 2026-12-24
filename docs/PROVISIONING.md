# Cấu hình cục bộ sau PIN — nguyên mẫu

Firmware tự chạy offline, không cần USB trong vận hành thường ngày. Đường cấu hình thử nghiệm qua USB Serial chỉ mở **60 giây** sau khi người dùng nhập PIN bằng nút, ở HOME giữ Gửi 2 giây để vào SETTINGS. Giữ Luyện tập 2 giây để thoát. Auto-lock đóng cửa cấu hình. Không có lệnh Serial mở khóa PIN.

Trong cửa sổ đó, chương trình cấu hình trên máy đáng tin cậy gửi từng dòng JSON UTF-8, tối đa 4096 byte. Firmware trả `OK` hoặc `ERR INVALID`, không in lại payload. Hai loại dòng:

```json
{"kind":"wifi","ssid":"TEN_MANG","password":"MAT_KHAU_THUC"}
{"kind":"backend","url":"https://api.example.org","device_id":"device-1","device_token":"TOKEN_DAI_TOI_THIEU_16_KY_TU","ca_pem":"-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n"}
```

Ví dụ chỉ là định dạng; không lưu secret thật vào tài liệu, script hoặc log. URL phải `https://`; CA PEM phải parse được bằng mbedTLS; token 16–128 ký tự. Cả Wi-Fi profile và backend profile nằm trong blob NVS riêng, có kiểm tra kích thước/checksum và khởi động fail closed nếu hỏng. Cấu hình Wi-Fi được áp dụng lại theo backoff hiện có. Backend profile mới được worker HTTPS GET `/health` sử dụng **sau khi khởi động lại**; worker chưa gọi API contact/inbox/send.

**Giới hạn bảo mật:** USB Serial truyền payload rõ trên cáp/máy cấu hình; NVS nguyên mẫu chưa bật flash encryption/secure boot, nên người có quyền đọc flash có thể lấy mật khẩu/token. Checksum chỉ phát hiện hỏng, không chống sửa bởi người có quyền flash. Chỉ dùng máy/cáp tin cậy, không dùng trên thiết bị phát hành trước khi có kế hoạch flash encryption, cấp phát và xoay token. Chưa thử trên ESP32 thật.
