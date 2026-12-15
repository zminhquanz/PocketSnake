# Snake Rewind trên Android và thiết kế Pocket Snake

## Phạm vi phân tích

Đã dùng plugin REA trên tệp Snake+Rewind_1.1.0.1_APKPure.apk người dùng cung cấp. Quá trình phân tích tĩnh gồm kiểm kê gói, đọc metadata và cạnh gọi CIL của assembly chính. Bước đối chiếu dùng Mono.Cecil đọc trực tiếp từng lệnh CIL và đọc các tài nguyên XNB liên quan. Không chạy APK gốc, không dùng dịch vụ mạng của game và không khôi phục được dự án C# gốc.

| Nguồn | Định danh |
|---|---|
| SHA-256 APK | `26e5d4fa862fa147b90d87b1538c95f5874ad8c72a85941b841e2e2ce0e7bd94` |
| REA `open_binary` và `inspect_artifact` | `ev_a3fbf83fb7e9b96f3d802ba4147342fbb15fd6d3d094e0b7b4e4260edf5e9e18`, 924 mục trong phạm vi kiểm kê |
| `assemblies/com.rumilusdesign.snake.dll` | SHA-256 `b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c` |
| REA `inspect_managed_artifact` | `ev_cd1885953eed1909cf3cd90f491df45ee4e890536749adaadf9bf215bfb096b2`, CIL, MVID `d14f6d2d-44ae-462a-aec9-b0300963e536` |
| REA `inspect_managed_members` và `inspect_analysis_view` | `ev_901de1da56e56362fd04495f1f71a171c5950f2f5a7185be1d7da9a15496af11`, 265 kiểu, 2.191 phương thức và 17.168 cạnh gọi |

Các mã bằng chứng thuộc phiên REA. [Bảng cạnh gọi chọn lọc](calls.json) giữ tên hàm gọi, offset IL hệ 16 và tên hàm được gọi. Địa chỉ chỉ có nghĩa với đúng DLL trên.

## Quan sát và cách áp dụng

| Nội dung | Quan sát trong APK | Quyết định cho Pocket Snake |
|---|---|---|
| Điều hướng | `Snake.SetDirection` đọc hàng đợi, tra hướng đối diện tại IL_0034 và thêm lệnh tại IL_004E. `Snake.MoveHead` gọi `CanEnterSquare` tại IL_00B2. `SnakeController` có các hàm cho swipe, tap và D-pad. | Lưới 23 × 19, đệm hai lượt rẽ, hỗ trợ vuốt và phím, cho phép đi vào ô đuôi khi đuôi rời ô. |
| Tua lại | `MenuExit` gọi `StartRewind`. `Snake.Update` gọi `RewindHead` tại IL_03E5. Hàm này giảm chiều dài, tăng số bước lùi, giải phóng đầu hiện tại, lần theo hướng vào và xóa hàng đợi. `RewindUIScreen.PurchaseButton_Tapped` gọi `WithdrawCurrency` tại IL_0068. | Lưu hình dạng và hướng của tối đa 12 bước, mỗi lần lùi tối đa 8 bước. Hai lượt miễn phí mỗi ván. Điểm và ví giữ nguyên sau tua, vật phẩm đã ăn không phục hồi. |
| Vật phẩm | `MatoPeliScreen.EatingFruit` gọi `AddScoreWithMultiplier` tại 0184, `AddScoreMultiplier` tại 01FE, lấy thời gian và bán kính nam châm tại 03F8, `Grow` tại 04FA, `SetSnail` tại 05F8 và `EatAllFruitsExcept` tại 0AEA. | Ăn trực tiếp giúp dài thêm, nam châm hút mồi gần, sao nhân đôi điểm, đồng hồ làm chậm. Các hằng số thời gian do Pocket Snake đặt riêng. |
| Tiến độ | `LevelUIScreen.MissionActionButton_Tapped` gọi `DepositCurrency` và `UnlockLevel`. `StashUIScreen.PurchaseStashItem` gọi `WithdrawCurrency` và `SetItemLevel`. `LevelManager.InitLevels` liên kết màn với nhiều tên tài nguyên và hiệu ứng. | Mỗi mồi cộng một đơn vị. Bản 1.3 dùng nhiệm vụ luân phiên, thưởng ngẫu nhiên và nâng cấp theo cấp. Bản 1.4 dùng nhiệm vụ để mở bản đồ. |
| Đồ họa | [Báo cáo kết xuất riêng](graphics.md) giải thích thứ tự kết xuất, hạt, ánh sáng, bóng, biến dạng và bảy shader MGFX. | Sprite tự vẽ bằng mã, shader GLSL và WGSL viết mới cho ánh sáng, lưới, dòng quét và vòng xung. |
| Đấu trường | Chế độ bổ sung theo yêu cầu. | Từ bản 1.1 có 100 bot với ba mức AI, bảng điểm và bản đồ nhỏ. Di chuyển liên tục, né thân đối thủ, tăng tốc tiêu hao chiều dài. Thân bot bị hạ rơi thành mồi, bot hồi sinh. |

## Đối chiếu nhiệm vụ và nâng cấp cho bản 1.3

REA đọc lại sáu kiểu liên quan từ cùng DLL. Bằng chứng chọn lọc của `inspect_managed_members` có mã `ev_4d1bb85267b1bf0f083bf79aa54fed98800fcd2a4c65be6b3049723233c3783c`.

- `Mission` có bộ đếm, điều kiện đặt lại, độ khó và phần thưởng. `MissionManager` quản lý các nhiệm vụ đang hoạt động, ghi nhận hành động và lưu trạng thái. Các chuỗi `String_TravelNSquares`, `String_CollectNObjectsWithMagnet`, `String_ScoreNPointsOneGame` gợi ý các mục tiêu theo quãng đường, hút mồi và điểm trong một ván.
- `StashItem` có `MaxLevel`, `UpgradePrice`. `StashManager` có `GetItemLevel`, `SetItemLevel`, `GetItemMaxLevel`. Các định danh vật phẩm gồm `fruitmagnet`, `scoremultiplier` và `snail`.
- Pocket Snake tự quy định ba nhóm nhiệm vụ, khoảng thưởng, giá, thời lượng và năm cấp. Bằng chứng tĩnh không xác nhận cách game mẫu tính xác suất thưởng. Tùy chọn Smooth của Pocket Snake nội suy vị trí theo thời gian trên lưới và giữ các ô làm mốc đổi hướng.

## Đối chiếu hình ảnh

Đã xem [bộ ảnh của Snake Rewind trên APKPure](https://apkpure.com/snake-rewind/com.rumilusdesign.snake) gồm màn chơi dọc có nam châm, lựa chọn tua sau va chạm, màn nhiệm vụ và màn chơi ngang. Ảnh giúp đối chiếu bố cục và cách báo trạng thái. Phiên bản trong ảnh có thể khác APK đã phân tích.

Bản 1.4 dùng nhạc và hiệu ứng âm thanh từ APK. Xem [báo cáo REA về âm thanh, vật phẩm và VFX](effects.md). Gói không chứa ảnh tham khảo, DLL, tệp XNB gốc hay mã CIL từ APK. Màu, giá, điều kiện thưởng và hành vi bot đều là lựa chọn triển khai mới. Không triển khai quảng cáo, thanh toán, tài khoản, xếp hạng trực tuyến hay đồng bộ giữa thiết bị.
