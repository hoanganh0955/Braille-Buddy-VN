# BrailleBuddy SD + I2S

## Mục tiêu
ESP32-S3 tự đọc WAV từ microSD và phát qua MAX98357; không cần Python/PC audio.

## Pin
Xem `BrailleConfig.h`. Pin mặc định:
- D1..D6 = 39,40,41,42,2,1
- Study=4, Practice=5, Submit=48
- I2S: BCLK=18, LRCK=8, DOUT=17
- SD: SCK=12, MISO=13, MOSI=11, CS=10

## Audio format
- WAV RIFF PCM (format 1)
- 16-bit
- mono hoặc stereo
- sample rate đọc trực tiếp từ header; khuyến nghị 16000 Hz mono

## Volume
`AudioConfig::VOLUME_PERCENT` trong `BrailleConfig.h`.

## Test trước khi chạy full
1. Chạy `01_button_test/ButtonTest_SD_I2S_Wiring`.
2. Chạy `02_audio_test/I2S_Stereo_Speaker_Test`.
3. Copy một file WAV thành `/audio/test.wav` rồi chạy `02_audio_test/SD_WAV_I2S_Test`.
4. Sau khi cả 3 PASS mới upload code full.
