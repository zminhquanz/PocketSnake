# Gift Box và biểu tượng Touch

## Bằng chứng từ Snake Rewind 1.1.0.1

Đã dùng REA inspect_managed_members trên com.rumilusdesign.snake.dll, SHA-256 b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c. Đối chiếu các nhánh CIL với ILDasm và kiểm tra bản đồ sprite XNB trong APK. Các mốc thời gian là thời gian danh định theo mã. Chưa đo trực tiếp trên máy Android.

- Rumilus.MysteryBoxAward.LoadContent (0x0600062e) nạp bản đồ sprite và âm thanh. Bản đồ chứa mysterybox_01 đến mysterybox_23, mỗi ô 120 × 120, cùng hai phần split_back và split_front.
- AwardLottery (0x0600062f) chọn quà khi bắt đầu. Update (0x06000630) gọi hàm nhận thưởng khi chuyển sang trạng thái tách hộp. MatoPeliScreen.MysteryBoxAwarded cập nhật phần thưởng và số hộp. Điều khiển vẫn hoạt động trong HandleInput.
- UpdateAnimFrame (0x06000631) bắt đầu với bộ đếm −2, tăng mỗi 100 ms. Lần tra khung 24 chuyển sang tách lớp khi đã đi hết 23 khung. Draw (0x06000632) vẽ lớp sau, ánh sáng và giá trị thưởng, rồi lớp trước. Khi hộp hạ xuống thì có thêm mô tả phần thưởng.
- Rumilus.Phaser.UpdateFunction dùng sin cho chuyển động đi lên, lũy thừa 0,7 cho phần thưởng và 1 − cos cho hộp đi xuống.

| Thời gian trong lượt Rewind mới | Hiển thị |
|---|---|
| 0–1.500 ms | Hộp đi từ dưới màn hình lên giữa sân, đồng thời bắt đầu xoay |
| 1.500–2.600 ms | Khối hộp dày lên và bốn nắp lần lượt mở |
| 2.600 ms | Trao quà một lần, xóa cờ chờ và phát âm thanh 17 |
| 2.600–4.100 ms | Giá trị thưởng nổi lên giữa hai lớp hộp |
| 4.100–5.100 ms | Hộp hạ xuống, hiện mô tả phần thưởng |
| 5.100–7.100 ms | Chữ và ánh sáng mờ dần |

## Điều chỉnh trong PocketSnake

Hình hộp được dựng bằng các mặt phẳng chiếu lên màn hình. Hộp mờ đi nếu người chơi điều khiển đầu rắn băng qua giữa sân. Tạm dừng và Options giữ nguyên thời gian. Nếu ra Home trước khi nhận thưởng thì cờ quà vẫn ở hồ sơ đó cho lượt Rewind kế tiếp. Arena không tiêu quà. Không đổi định dạng lưu.

SettingsUIScreen và ControlSettingsUIScreen tham chiếu control_swipe_ui, control_dpad_ui và control_tap_ui. PocketSnake dùng hình tự vẽ với nền thoi xanh, mũi tên, bốn nút tròn và vòng chạm. Nút Touch trong Options chỉ hiện chữ. Các biểu tượng được giữ trong màn chọn điều khiển.

Video xem trước trong dist/Gift-Box.webm được ghi từ WebGL2 với fixture đặt hộp ngay trước đầu rắn. Bản chơi bình thường giữ nguyên điều kiện xuất hiện hộp. Video không có âm thanh. Test kiểm tra riêng thời điểm phát âm thanh.
