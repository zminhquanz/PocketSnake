# Pocket Snake 1.7 · Đối chiếu Rewind

## Phạm vi

Phân tích tĩnh Snake Rewind 1.1.0.1 từ [APK người dùng cung cấp](rea.md), SHA-256 `26e5d4fa862fa147b90d87b1538c95f5874ad8c72a85941b841e2e2ce0e7bd94`. DLL `com.rumilusdesign.snake.dll` có SHA-256 `b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c`. REA `inspect_managed_members` đã nhận đủ 10 kiểu được chọn, 154 phương thức, 2.624 cạnh gọi và 3.042 truy cập trường. Mã bằng chứng `ev_e6aa91a025a4111f92e96a7f661d550326aa07b0fb411fe41adc2c7000a839f3`, bản tóm tắt `ev_69cf19b87b16ad357d1ca1068c144f0aedf0e6baa54b0ded033daadc1c91fc6f`.

Dùng Mono.Cecil đối chiếu hằng số, lệnh CIL, bảng dữ liệu và [spritemap](rea-visuals.csv). Các offset là hệ 16 trong từng phương thức. Chưa chạy APK gốc để đo từng khung hình. Hình minh họa lấy từ Pocket Snake.

## Quan sát và áp dụng

| Hạng mục | Dữ liệu trong APK | Pocket Snake |
| --- | --- | --- |
| Số ô | MatoPeliScreen.Activate 0983–09AA truyền 14 và 22. MatoGrid.CreateEmptyGrid 007F–01FA gán tường cho cả bốn cạnh và bốn góc | 68 ô biên, 240 ô bên trong trước khi thêm vật cản. Xoay cả hình và điều khiển, giữ lịch sử trong hệ tọa độ 20 × 12 |
| Xuất phát | MatoPeliScreen..ctor 0001–0008 tạo điểm (6,1). Activate 09FE–0A24 truyền 10, 300 và hướng Down. Snake.InitializeSnake 0042–0113 đặt một đầu trùng đuôi và mục tiêu 10. Snake.Update 002B–0063 điều chỉnh tiến độ đuôi | Khi dọc bắt đầu ở (5,0) trong phần chơi, hướng xuống. Khi ngang bắt đầu ở (0,6), hướng phải. Lúc đầu đuôi đứng yên, sau đó dịch cách bước trong giai đoạn tăng chiều dài |
| Tăng tốc | Snake..ctor 000C–0019 giới hạn 90–330 ms. Snake.Update 009E–010E đếm thời gian, nhân 0,999 khi bộ đếm âm, ép số nguyên, cộng 250 ms | Khởi tạo 300 ms. Lần cập nhật dương đầu tiên cho 299 ms. Nhịp cơ sở sau 5 giây là 294 ms, sau 60 giây là 235 ms. Tạm dừng và tua lại giữ đồng hồ |
| Giảm tốc | GetSnailSpeedDamp, GetTrailBlazerSlowdownPercentage, Snake.SlowDown và SetSnail. Phaser.UpdateFunction 0047–0057 dùng lũy thừa bốn | Dùng các mục 1–5 của bảng sáu mức cho năm cấp đã có. Nam châm dùng bán kính 65, 65, 88, 88, 94 pixel gốc trên ô 32 pixel |
| Hình rắn | Snake.GetSnakeRectangle 003C–00AA tra trạng thái 0–32, nhánh thẳng, trái hoặc phải | 3D dùng mặt nạ vuông trong spritesheet_game_color, quay theo hướng vào và ra, cắt theo 1/32 ô. 2D giữ sáu skin bo góc |
| Va chạm | GridEventCallback 0149–0187, DrawCrashWave 0045–00C4, ScreenDistortionEffect.ApplyRipple 0031–0080 | Hai vòng plasma 200 px với tỉ lệ 0→20 và 0→15 trong 3 giây, hiệu ứng lấy mẫu lại ảnh sân theo lưới tam giác, biên độ 15→0 px nhân sin(20t). HUD được vẽ sau đó |

## Hạt và điểm nổi

MatoPeliScreen.EatingFruit gọi phát hạt theo bảng. Hạt vỡ có tối đa 25 hạt đồng thời, vận tốc ban đầu 70–80 pixel mỗi giây, thời gian sống 0,5–1,5 giây, giảm tốc dần. Pollenator có vùng riêng cho 45 hạt, thời gian sống 2 giây. ParticleEmitter.Draw 001E–005F điều chỉnh độ đậm theo 4u(1−u). Điểm nổi tồn tại 1,5 giây. Tên vật phẩm hiện 1 giây.

| Vật phẩm | Số hạt | Offset |
| --- | --- | --- |
| Mồi thường | 4 | 0178 |
| Magnet | 5 + 2 | 03BD, 03D4 |
| Double Score | 5 | 0310 |
| Slow Time | 6 + 1 | 059A, 05B1 |
| Multi Point | 4 + 1 | 06AD, 06C4 |
| Head Start | 5 | 09F7 |
| Mystery Box | 8 | 078C |
| Trail Blazer | 5 | 085A |
| Super Size | 5 | 04D9 |
| Fruit Bomb | 6 + 1 | 0AC2, 0AD9 |
| Paradise | 6 | 0BD8 |
| Pollenator | 2 + 2 và 30 hạt phấn | 0C22, 0C39, 0C8F |

## Phần thiết kế riêng và giới hạn

- Kết quả xem lại 2D bằng unslop cho thấy các sọc quét, lưới đậm và quầng sáng lặp lại làm mồi khó phân biệt với vật phẩm. Giữ cảnh nền và bố cục cầm tay. Thu nhỏ mồi, giảm tương phản lưới, giữ quầng sáng cho power-up. Giữ chữ pixel, biểu tượng và vị trí điều khiển.
- Bản 3D dùng sprite 32 × 32 từ gói được cung cấp, shader viết lại và ánh sáng riêng cho bảy map. Hai vòng va chạm được dựng bằng shader. Hiệu ứng phát sáng, nội suy, màu, thứ tự kích hoạt Fruit Bomb, bố cục vật cản và hộp Game Over của Pocket Snake có thể khác bản gốc. Giữ 2 lượt tua và cho phép tua ngay sau va chạm. Popup tự hiện sau 1,25 giây trong khi sóng vẫn chạy.
- Bản 2D và 3D dùng chung logic Rewind để đổi chế độ giữa ván. Arena giữ thế giới và tốc độ riêng. Hồ sơ, điểm, nhiệm vụ và giá nâng cấp vẫn theo Pocket Snake.
- Có thể tái tạo gói sprite bằng `node scripts/rewind-art.mjs "<đường dẫn APK>"`. Dữ liệu đã đóng gói trong `scripts/rewind.rgba.z`. Xem `tests/reference.mjs`, `tests/turns.mjs`, `tests/items.mjs` và `tests/vfx.mjs`.
