# Đối chiếu Snake Rewind và Pocket Snake 1.15

Đã tra cứu assembly `com.rumilusdesign.snake.dll` của bản APK 1.1.0.1 do người dùng cung cấp bằng REA và đọc các lệnh IL bằng Mono.Cecil. Đây là phân tích tĩnh. Mã bằng chứng cha trong REA là `ev_03b6ee1cc1a21f327091af2410c5340908e77b95f816a4b75fc5f0877bda842d`. Xem [kiểm kê APK](rea.md).

## Chuyển động

Trong `Snake.Update` (IL 002B–007C), tốc độ đuôi phụ thuộc vào chênh lệch giữa chiều dài hiện tại và mục tiêu. Đuôi chạy cùng tốc độ với đầu khi đủ chiều dài, chậm bằng nửa tốc độ khi đang dài ra sau giai đoạn đầu, và nhanh hơn khi cần thu ngắn. Đã đối chiếu thêm `Snake.Grow`, `MoveHead` và `EatingFruit`.

Bản Pocket Snake cũ khóa đuôi ngay khi tìm thấy mồi ở ô kế tiếp. Trong 1.15, `consume` mới tăng chiều dài mục tiêu. Rewind lưu cả trạng thái đuôi đang ở giữa hai ô. Hình đốt vuông, thân 2D và bề mặt 3D dùng chung khoảng cách dọc theo thân. Riêng Pocket Snake giữ ba bước đầu để thân xuất hiện, sau đó cho đuôi di chuyển ngay khi tiến tới mồi bảo đảm ở bước bốn. Classic vẫn vẽ từng bước. Trail Blazer vẫn có cơ chế rút ngắn riêng.

## Hướng màn hình

`OrientationSettingsUIScreen.Activate`, `Button_Tapped`, `DeviceOrientation` và `SensorManager.SetOrientation` cho thấy game lưu khóa `orientation` và khởi động chuyển hướng. Bản gốc phân biệt hai phía xoay dọc, hai phía xoay ngang và tự động. Pocket Snake gộp thành Auto, Landscape và Portrait. Bản Android dùng cảm biến chọn phía trong mỗi hướng khóa. Auto theo cài đặt hệ thống. Web và Windows dùng khung chơi trong cửa sổ. Tọa độ logic của bàn không đổi.

## Tiến độ và thưởng

`LevelManager.InitLevels` gán ba mã nhiệm vụ cho mỗi màn bằng `SetMissions`. `MissionManager.InitMissions` đặt mục tiêu, giới hạn và điều kiện đặt lại. Pocket Snake có một bản đồ miễn phí và sáu bản đồ cần mở, nên dùng sáu bộ đầu trong số 12 bộ của bản tham chiếu. Các mã là 11–13, 21–23, 31–33, 41–43, 51–53 và 61–63. [Bảng mục tiêu và cách chơi](../README.md#nhiệm-vụ) mô tả từng bộ.

`MissionManager.ActivateRewardMissions` (IL 001C–00B3) chọn các nhiệm vụ thưởng có cờ 16, loại mục đã rút và kích hoạt ba mục. Bản 1.15 còn loại ba mã của lượt liền trước. Tiến độ và trạng thái ngẫu nhiên đi theo hồ sơ. Những hàng đã xong chỉ nhận thưởng một lần. Mỗi hàng tăng một điểm cho các mồi sau và trả 6–20 mồi theo mức hiển thị để giữ giá cửa hàng hiện tại. Các mục tiêu chung cũng có thể hoàn thành ở Arena.

| Mã thưởng | Mục tiêu trong Pocket Snake |
|---|---|
| 901–904 | Bắt đầu 50 ván, tua sau va chạm 100 lần, nhặt 40 Slow Time, nhặt 200 Super Size |
| 905–908 | Va chạm trong khoảng 1.400–1.500 ô, nhặt 40 Mystery Box, ăn 1.500 mồi, đi 10.000 ô |
| 909–912 | Tích 15.000 điểm, nhặt 250 Multi Point, nhặt 50 Double Score, nhặt 1.500 vật phẩm |
| 913–915 | Thu 200 vật phẩm bằng Bomb, hút 1.500 vật phẩm bằng Magnet, hoàn thành 30 Trail Blazer |
| 916–919 | Nhặt 20 Multi Point trong một ván, ăn 200 mồi trong một ván, nhặt 75 Pollenator, tạo 200 mồi từ Pollenator |

Các mốc va chạm dùng cả hai đầu khoảng. Điểm, vật phẩm và quãng đường đã ghi nhận không bị trừ khi tua. Hồ sơ trước 1.15 giữ bản đồ, số nhiệm vụ hoàn thành, ví, các giao dịch và kỷ lục. Nhiệm vụ đang làm được chuyển sang bộ tương ứng với bản đồ chưa mở tiếp theo. Chỉ các bộ đếm cũ tương thích về mồi, quãng đường, điểm và lực hút được chuyển tiếp, tối đa bằng mục tiêu mới trừ một.

## Kiểm tra

- `tests/progression.mjs` đo sprite đuôi qua lần ăn đầu. `tests/power-logic.mjs` đo đuôi khi rắn đạt chiều dài mục tiêu, tua ngược, kiểm tra sáu lần mở bản đồ, các sự kiện đặc biệt và 60 lượt nhiệm vụ thưởng.
- `tests/missions.mjs` kiểm tra điểm của mồi vừa ăn, mở bản đồ, tua sau va chạm và chuyển đổi hồ sơ cũ.
- `tests/orientation.mjs` kiểm tra kích thước ô, thao tác, chuyển hướng giữa bước và đọc dữ liệu 1.14. Đã kiểm tra thêm việc chuyển hướng trong Options trên Android 16 giả lập.
