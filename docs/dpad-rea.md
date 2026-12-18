# D-pad trong lượt chơi Snake Rewind

Đối chiếu bằng REA inspect_managed_members trên Rumilus.SnakeController trong com.rumilusdesign.snake.dll. SHA-256 b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c. Bằng chứng ev_cb7d9622e7bdfe84c1984df5ceb0c8e4c019fb74f35c100b3ca06c04c4a2700c. Đã đọc CIL bằng ILDasm và kiểm tra spritemap_game_common.xnb trong APK. Đây là kiểm tra tĩnh, chưa xác minh ứng dụng gốc đang chạy.

- ControlScheme_ButtonDPad (0x06000314) chỉ xét lần nhấn đầu tiên và nhận hai hướng vuông góc. Bán kính vùng chạm bằng hai lần bán kính nhìn thấy, dùng phép so sánh nhỏ hơn nghiêm ngặt.
- Draw (0x06000318), nhánh IL_10f4–12eb, dùng control_dir_button cho cả bốn hướng, quay 0/90/180/270 độ. Màu trắng nhân 0,2, không đổi màu theo hướng.
- Sprite control_dir_button tại (101,257), kích thước 64 × 64, là viền tròn và dấu chevron trắng. SetDPadScale (0x0600030b) dùng 0,8 + 0,3 × lựa chọn. Mặc định 3 tương ứng 1,7 trong hệ tọa độ native.
- Tâm các nút cách tâm cụm hai lần bán kính nhìn thấy.

## Điều chỉnh trong PocketSnake

Giữ bán kính nhìn thấy 16 đơn vị giao diện và bán kính chạm 32. Hình nút dựng bằng lệnh vẽ và giữ tròn trên màn hình, kể cả Low-poly. Mục D-pad chỉ xuất hiện trên Android native hoặc web Android. Windows native và web Windows dùng Swipe hoặc Tap, kể cả thiết bị Windows có cảm ứng. Lựa chọn Pad trong bản lưu cũ được giữ lại nhưng dùng Swipe khi nền tảng không hỗ trợ.

Theo yêu cầu bố cục mới, sân dành vùng riêng rộng 128 đơn vị bên phải khi màn hình ngang, hoặc cao 128 đơn vị bên dưới khi màn hình dọc. Cụm nút tách khỏi viền sân và nút Rewind. Thay đổi này là thiết kế riêng cho PocketSnake.

Đã kiểm tra vùng chạm, hướng rẽ ở màn hình dọc, biên sân, 5 kích thước màn hình và 3 góc nhìn. Test trình duyệt mô phỏng user-agent Android/Windows và Client Hints, gồm Windows có cảm ứng. Chưa xác minh bản APK mới trên thiết bị Android thật.
