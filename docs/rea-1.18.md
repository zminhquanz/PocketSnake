# Pocket Snake 1.18 — Hồi sinh và điểm thưởng

Đối chiếu tĩnh bằng REA trên `com.rumilusdesign.snake.dll` trích từ APK Snake Rewind 1.1.0.1 của người dùng. SHA-256 của DLL là `b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c`. Mã bằng chứng REA là `ev_476ad8b0358e365bc8240ffc064bbfbc61414c28d751dda1943f6a748499cf86`. Đã tra 2.740 liên kết gọi hàm và dùng Mono.Cecil đọc nhánh lệnh, bảng tĩnh và các toán hạng IL. Không chạy mã của APK tham chiếu.

## Khi rắn va chạm

- `Snake..ctor` 001F–0028 đặt chiều dài tối thiểu 3 và số bước tối đa 20. `InitializeSnake` 007E–0080 bắt đầu chiều dài bằng 0. `MatoPeliScreen.GridEventCallback` 01DB–0223 chỉ mở đề nghị khi chiều dài lớn hơn 3. Trong Pocket Snake, chiều dài ở đây là số ô thân ngoài đầu.
- `RewindUIScreen.GetRewindPrice` 0000–0025 chặn chỉ số tại cuối mảng tĩnh 6000697-1. Giá lần lượt 5, 10, 20, 40, 80, 150, 300, 600, 1.200, 2.500, 5.000 và 10.000 trái. `RestartLevel` 0050–0052 đặt lại bộ đếm.
- `StashManager.InitStash` 01DC–028D định giá năm bậc giảm 500, 1.000, 2.000, 5.000 và 10.000. `GetRewindDiscountPercent` và `SetRewindParams` 0019–003F trừ phần giảm 10% mỗi bậc, làm tròn lên phần được giảm. Giá 5 khi giảm 50% còn 2.
- `MysteryBoxAward.AwardLottery` dùng số nguyên từ 0 đến 99. Nhánh 21–40 ở 01B4–01C1 tặng lượt miễn phí. `MatoPeliScreen.MysteryBoxAwarded` 0100–0102 bật một cờ. `RewindUIScreen.Activate` 01C6–023C và 0333–03BA cung cấp nút trả phí và nút dùng quà riêng.
- `PurchaseButton_Tapped` 001D–006D so sánh số dư và chỉ rút tiền nếu đủ. `MatoPeliScreen.MenuExit` 007E–00CA chỉ tăng bộ đếm ở nhánh trả phí, chỉ xóa cờ quà ở nhánh miễn phí. Cả hai tính nhiệm vụ và gọi `Snake.StartRewind`. `Snake.Update` 0363–0380 kiểm tra giới hạn khi tua.

## Điểm trong bản tham chiếu

| Vị trí IL | Luật |
|---|---|
| GetStartupScoreMultiplier 0002–0019, EatingFruit 01F7–0209 | Bắt đầu bằng 1 cộng số lần mua, nhặt hệ số thì tăng 1 trong ván |
| EatingFruit 062C–06D1 | Multi Point cộng 5 nhân hệ số |
| InitStash 07EA–0854, GetHeadStartPoints 0000–001E, RestartLevel 00F4–0105, EatingFruit 0954–0A04 | Head Start mua một lần giá 10.000, chỉ xuất hiện khi đã sở hữu, cộng 150 nhân hệ số |
| EatingFruit 0AEA | Fruit Bomb thu những vật phẩm khác, không có khoản cộng riêng |
| MysteryBoxAwarded 0030–005A | Quà điểm dùng số điểm trúng thưởng nhân hệ số |
| EatingFruit 0B2C–0B61, mảng 60000C5-1 | Paradise lấy phần nguyên của điểm hiện tại nhân tỷ lệ 100%, 80%, 60%, 50%, 45%, 40%, 35%, 30%, 25%, 20%, 15%, 10% theo số lần tua trả phí |

## Cách áp dụng trong Pocket Snake

Giữ điểm nhiệm vụ cho mồi thường. Hệ số nhân của vật phẩm chỉ gồm cấp Score Multiplier, số lần nhặt hệ số và thưởng hệ số từ hộp. HUD chính vẫn báo giá trị một mồi. Ví vẫn tách khỏi điểm số. Quà mở đầu ván Rewind kế tiếp. Khi thiếu trái, nút trả phí bị khóa. Game không mở cửa hàng tiền thật. Space ưu tiên lượt miễn phí khi bảng giá đã hiện. Hiệu ứng lùi giữ nhịp 55 ms mỗi bước của Pocket Snake. Arena giữ cơ chế Boost.

Không đổi kích thước hồ sơ. Head Start cấp cũ từ 2 trở lên đã sở hữu. Mỗi lần nâng Multi Point hoặc Fruit Bomb cũ nay kéo dài thời gian nhặt trong đợt thả thường thêm một giây. Mỗi lần nâng Paradise cũ nay tương ứng một bậc giảm giá hồi sinh. Paradise vẫn xuất hiện và dùng toàn bộ bảng thưởng. Đây là cách giữ giá trị nâng cấp của Pocket Snake khi áp dụng luật tính điểm mới.

## Kiểm tra

Chạy `node tests/revival.mjs` để kiểm tra bảng giá, giới hạn chiều dài, thẻ quà, số dư, hồ sơ, mũ bảo vệ và điểm từng loại. Các bài `obstacles.mjs`, `turns.mjs`, `game.mjs`, `items.mjs` và `power-logic.mjs` kiểm tra va chạm, thanh toán, đường tua, quà và hiệu ứng. Bộ thử dùng fixture riêng, tệp Wasm phát hành không chứa các hàm đặt vật phẩm hay giả lập va chạm.
