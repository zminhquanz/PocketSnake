# Đối chiếu Rewind 1.16

Đã phân tích tĩnh assembly com.rumilusdesign.snake.dll của APK Snake Rewind 1.1.0.1 do người dùng cung cấp. SHA-256 là b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c. Bằng chứng REA của inspect_managed_members là ev_bac91513df736d9e0ad2d0180280802812b0e4d2088e1cbac416c811ad13dcd0. Đã tra 2.339 vị trí gọi hàm trong năm lớp Rumilus.Snake, MatoPeliScreen, ScoreDisplay, Fruits và TrailBlazer. Các hằng số và điều kiện rẽ nhánh được kiểm tra thêm bằng Mono.Cecil. Các địa chỉ dưới đây là offset IL hệ 16. Việc chạy thử thực hiện trên Pocket Snake.

## Đầu, thân và đuôi

- Snake.InitializeSnake 007E–0080 khởi tạo chiều dài đường đi bằng 0 khi đầu và đuôi cùng ô. MatoPeliScreen.Activate 09FE–0A24 truyền mục tiêu 10 và khoảng bước 300 ms. Snake.Update 002B–007C và 0113–01F4 tách chuyển động của hai đầu. Khi đang lớn, đuôi đứng trong năm bước khởi đầu, rồi đi bằng nửa tốc độ đầu. Khi đủ chiều dài, hai đầu đi cùng tốc độ. Khi vượt mục tiêu, đuôi chạy nhanh hơn theo thương nguyên của chiều dài và mục tiêu.
- Bản 1.15 làm dài thân khi nhặt cả power-up và xóa nhiều ô cùng lúc khi bắt đầu Trail. Bản 1.16 tính quãng đường đuôi trên thân, giữ phần ô chưa đi hết và hướng ô vừa ra khỏi. Khi vào Trail, đuôi trượt đến độ dài 5. Mồi thường tăng mục tiêu 1 khi ăn. Super Size dùng riêng số đốt của cấp đã mua. Trong shader đốt vuông, mép cuối rời góc theo hướng đi ra sau khi đã đi qua mép vào.
- Snake.MoveHead 0071–0099 cho phép vào ô đuôi khi đã trống ít nhất 75%. Snake.RewindHead 0000–009A lùi đầu trên thân hiện tại. Snake.Update 0363–0385 dùng giới hạn 3 và 20 của hàm khởi tạo. Snake.StopRewind 000C–007B giảm tốc độ sau khi tua. Bản 1.16 giữ nguyên vật phẩm đã ăn và hệ số. Khi bấm tua giữa bước, phần di chuyển của đuôi được ghi nhận trước khi kéo đầu về.

## Điểm và vật phẩm

| Vị trí | Kết quả đối chiếu |
|---|---|
| MatoPeliScreen.GetStartupScoreMultiplier 0008–0018 và RestartLevel 0022–002E | Đặt lại hệ số đầu ván theo cấp nâng cấp. Cấp 0 của bản tham chiếu tương ứng cấp 1 trong shop Pocket Snake. |
| EatingFruit 017D–01D4 và ScoreDisplay.AddScoreWithMultiplier 0000–0010 | Mồi cộng 1 nhân hệ số vào điểm. Số mồi trong ví được tính riêng. |
| EatingFruit 01F7–0209, ScoreDisplay.AddScoreMultiplier 0000–0009 | Cộng 1 trực tiếp vào hệ số, rồi đọc hệ số mới để hiển thị. Không có thời hạn sau khi nhặt. |
| ScoreDisplay.Draw 00A2–00C4 và UpdateScoreMultiplierPosition 0000–0029 | Khi lớn hơn 1, hiện số kèm ký tự x ở cạnh trái điểm trong hướng đọc bình thường. |
| EatingFruit 062C–0638, 0955–0965, 0AEA | Multi Point nhân 5, Head Start nhân 150 với hệ số tại mức cơ sở đã mở. Fruit Bomb thu các vật phẩm khác trên bàn. |
| GetSimultaneousPointFruits, RestartLevel 009D–00B8 và AddSpecialFruit 0000–01B5 | Ba mồi thường cơ sở. Đợt đầu sau 20 giây, các đợt sau cách 15 giây. Vật phẩm đầu ưu tiên Multi Point và Score Multiplier, vật phẩm thứ hai khác loại. Hạn nhặt 7 giây và 7,5 giây. |
| InitParadiseEntryWhenNeeded 0000–008F, GoToParadise 0099–01A4, Snake.SnakeInParadise 0000–00C6 | Khi kín bàn và hết vật phẩm, chuyển cảnh trong một giây, đặt lại thân và thả 71 vật phẩm theo hàng đợi. Khoảng bước đầu của các lượt Paradise lần lượt là 200, 150, 100, 80, 60 và 40 ms. |

## Phần riêng của Pocket Snake

Giữ các điểm cộng từ nhiệm vụ, sáu mẫu rắn, hai góc nhìn, Classic, thao tác tua chủ động và hai lượt tua miễn phí. Vẫn có nâng cấp năm cấp cho Multi Point, Head Start, Fruit Bomb và Paradise. Crash Helmet và Plasma Ball vẫn là power-up riêng. Vị trí mồi, thời điểm thao tác, tốc độ chuyển cảnh và cách hiển thị được triển khai trong lõi Wasm. Không khẳng định trùng từng khung hình với APK. Arena 100 giữ cách tính điểm riêng.

## Cách kiểm tra

- tests/power-logic.mjs kiểm tra nhiều lần ăn, hệ số qua thời gian, tránh cấp mồi cho power-up, HUD 2D/3D, tua dở bước, Trail, đợt vật phẩm và Paradise. tests/power-module.cjs biên dịch riêng tests/power-fixture.cpp để đặt tình huống, không xuất hàm thử nghiệm vào bản phát hành.
- tests/vfx.mjs đọc pixel ở năm vị trí khi đuôi rời góc trên WebGL 2 và WebGPU. tests/turns.mjs kiểm tra tám hướng rẽ và sáu skin.
- Đã chạy ván offline với seed 17 trên cả hai bộ dựng hình và hai góc nhìn. Sau khoảng 27 giây, rắn nhặt hệ số ở ô 116. Cả bốn lần, HUD hiện 2×, điểm 2 và hai mồi đã ăn.
