# Pocket Snake 1.10 · Đối chiếu menu 3D

## Kết quả đọc tĩnh

Đối chiếu APK Snake Rewind 1.1.0.1 do người dùng cung cấp, SHA-256 `26e5d4fa862fa147b90d87b1538c95f5874ad8c72a85941b841e2e2ce0e7bd94`. DLL có SHA-256 `b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c`. Không chạy APK gốc trong lần đối chiếu này.

| REA | Bằng chứng |
|---|---|
| Nhận diện DLL | `ev_cd1885953eed1909cf3cd90f491df45ee4e890536749adaadf9bf215bfb096b2` |
| PhoneMainMenuScreen, PhoneMenuScreen, BackgroundScreen | `ev_642f8a1800df70e1735c6632da8ba9d7181024c72590eea2047255e762adc710` |
| RumilusGame, MatoPeliScreen, PhoneUIScreen, LevelUIScreen, GameOverUIScreen | `ev_0239d75cb9fa85212e086b203f9ecba438b2419e34533ac8b6a20958786f773a` |
| Chuỗi tài nguyên của nhóm trên | `ev_216b682b685aaa02eae70fffedaba583b4d8a90a1166a2dfd32c74d482b9c823` |

Kiểm tra thêm lệnh CIL bằng Mono.Cecil. `RumilusGame.AddInitialScreens` tạo MatoPeliScreen tại IL_001c. `PhoneMainMenuScreen` có nút TestUI. Tên lớp này chưa đủ để kết luận đó là giao diện khởi động thực tế. `MatoPeliScreen.EndOfGame` tạo GameOverUIScreen tại IL_00cf.

Trong `GameOverUIScreen.Activate`, khung Play có cạnh vát tại IL_06f6. Hoạt ảnh playbutton (IL_072b) nằm giữa khung, phóng 3 lần. Có thêm rewind (IL_07ac), leaderboards_ui (IL_0149), fruit_ui (IL_0360), levels_ui (IL_0547) và settings_ui (IL_09d0). Tọa độ ảnh nằm trong [bảng spritemap](rea-visuals.csv).

## Cách áp dụng

Menu cũ dùng cảnh rừng, linh vật và cùng một kiểu nút cho cả hai góc nhìn. Menu 3D mới dùng lưới tối, rắn đốt vuông, chữ Pocket Snake có cạnh nổi và cụm Play lớn. Màu xanh ngọc, hai đường rắn trên nền, tên game, vị trí nút và bố cục ngang/dọc là lựa chọn riêng của Pocket Snake. Đây là bản chuyển thể từ các thành phần đọc được, chưa có ảnh chạy APK gốc để xác nhận trùng khớp từng điểm ảnh.

Các biểu tượng và vòng Play lấy từ spritesheet_ui trong APK. Chạy `node scripts/rewind-art.mjs <đường-dẫn-APK>` để tái tạo hai dải ảnh. Build thường dùng `scripts/menu.rgba.z` và `scripts/rewind.rgba.z` có sẵn. Giao diện dùng chung mã vẽ trên ba nền tảng.