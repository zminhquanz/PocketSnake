# Đối chiếu giao diện 3D theo map

REA đã đọc tĩnh assembly `com.rumilusdesign.snake.dll` trong APK Snake Rewind 1.1.0.1 do người dùng cung cấp. SHA-256 là `b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c`. Bằng chứng REA có mã `ev_8903f086493e1c031c874ee84b4a5e8577b07dd79d13804dfbfe0ab580ff0a52`. Phạm vi gồm Level, LevelManager, BackgroundScreen, PhoneMainMenuScreen, LevelUIScreen và UILevelButton. Đã rà 1.011 liên kết gọi hàm và đối chiếu vị trí IL bằng Mono.Cecil.

## Quan sát từ APK

LevelManager.GetLevel tra theo Id. Trong InitLevels, các lệnh gán bảng màu, nội dung và hiệu ứng gắn với từng level. Có 12 lần gọi SetIndicatorColors, 11 lần SetScreenEffects, 11 lần SetGradientColors và 10 lần SetGridColors. Dưới đây là bảy level tương ứng với các map 3D đã có trong Pocket Snake. Các số là offset IL hệ 16 trong InitLevels.

| Map | Tên level | Hiệu ứng | Màu lưới | Màu chỉ báo |
|---|---|---|---|---|
| Dark Ages | 0011 | 0047 | 00A1 | 0107 |
| Blue LED | 019B | 01DE | 0230 | 0281 |
| Amber Monitor | 0FE2 | 1024 | 1079 | 113E |
| Rattle Zone | 1C4B | 1C81 | 1CCC | 1D66 |
| 6110 Classic | 165A | 1691 | 16F5 | 17A3 |
| Gameboy | 052A | 0567 | 05D5 | 0658 |
| Star Dust | 11E0 | 1211 | — | 12C7 |

Dấu gạch ở Star Dust chỉ việc không thấy lời gọi SetGridColors trong đoạn này. Không có bằng chứng trong phạm vi đã đọc rằng bản gốc có bộ chọn theme cố định riêng cho menu.

## Áp dụng trong Pocket Snake

Default dùng map đã trang bị. Bảy bảng màu menu, mẫu xem trước, popup, HUD và khả năng ghim một theme là thiết kế riêng của Pocket Snake dựa trên các màn hình đó. Dùng lại shader nền 3D cho menu và cùng một bộ màu trên WebGL2, WebGPU và hai host native. Màu logo lấy từ độ sáng của dải hình menu trong atlas. Bề mặt sân, mồi và vật liệu của rắn tiếp tục lấy từ map và skin.

Mỗi người chơi lưu một số nguyên từ 0 đến 7 ở cuối Book. Số 0 là Default. Các số còn lại ánh xạ tới bit map tương ứng. Quyền sở hữu luôn đọc từ danh sách map đã mở. Hồ sơ 1.18 giữ nguyên 1.288 byte đầu, bao gồm hướng màn hình. Lựa chọn ngoài phạm vi hoặc chưa mở được đưa về Default khi nạp.

Chạy `node tests/themes-3d.mjs` và `node tests/layout.mjs` để kiểm tra quyền mở khóa, chuyển hồ sơ, xem trước, đổi giao diện trong ván và căn lề trên 15 kích thước màn hình.