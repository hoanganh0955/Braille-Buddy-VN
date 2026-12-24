# Khả thi chẩn đoán chạy từ RAM — 2026-12-16

`esptool` 5.3.1 đang cài có lệnh `load-ram FILENAME`; lệnh này chỉ nhận image có entry point và các segment phù hợp với RAM trên ESP32-S3. **Chưa chạy lệnh trên board.**

Đã kiểm `image-info` trên `.arduino-build-diagnostics-usb/HardwareDiagnostics.ino.bin`: image chứa DROM ở `0x3c0c0020` và IROM ở `0x42000020` bên cạnh DRAM/IRAM. Hai vùng DROM/IROM của ứng dụng Arduino thông thường dùng ánh xạ flash; không được đưa file đó vào `load-ram` như một RAM image. Log: `hardware/diagnostics/logs/2026-12-16_arduino_diag_image_info.txt`.

Môi trường hiện có Arduino ESP32 Core 3.3.11, esptool và trình biên dịch của core; `idf.py` chưa tìm thấy trên PATH hoặc thư mục ESP-IDF thông dụng. Chưa có image RAM với linker script, entry point và bộ khởi tạo UART0 đã được kiểm. Trạng thái **BLOCKED_TOOLCHAIN/NOT_TESTED**: không tạo hoặc chạy image chỉ để đáp ứng tên lệnh `load-ram`.

Để thử sau này cần một build ESP-IDF riêng với toàn bộ mã/const cần thiết nằm trong IRAM/DRAM, entry point hợp lệ, không có segment DROM/IROM ánh xạ flash, không khởi tạo PSRAM/Wi-Fi/ngoại vi/NVS và không tắt watchdog hoặc brownout. Kiểm tra `image-info`, map file, địa chỉ segment, stack/heap nội bộ và lệnh `load-ram` trước khi chạy. Không ghi flash trong phương án này. Việc chuẩn bị cần toolchain phù hợp; kết quả chưa phải nghiệm thu phần cứng.
