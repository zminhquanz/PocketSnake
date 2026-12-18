# Đối chiếu điều khiển Rewind và Trail

Đã kiểm tra tĩnh bằng REA inspect_managed_members và đọc nhánh CIL bằng ILDasm trên cùng DLL. Không chạy APK. SHA-256 của assemblies/com.rumilusdesign.snake.dll trong Snake+Rewind_1.1.0.1_APKPure.apk và tệp tham chiếu cục bộ đều là b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c. Các token dưới đây chỉ áp dụng cho bản này.

## Điều khiển

- Rumilus.SnakeController.ControlScheme_Swipe (0x06000315) so sánh trục chính trong một cửa sổ 10 mẫu chạm. Lệnh hợp lệ khóa thao tác cho tới khi nhả. Vuốt ngược tạo hai lần rẽ. Điểm đầu của cửa sổ mẫu hiện tại so với đầu rắn quyết định phía rẽ đầu tiên.
- ControlScheme_Tap (0x0600030f) dùng tọa độ trên trục vuông góc với hướng di chuyển. ControlSnake có thể lấy vị trí nội suy của đầu rắn làm mốc chia.
- ControlScheme_ButtonDPad (0x06000314) xét bốn vùng tròn, chỉ nhận hai hướng vuông góc khi ấn. Đây là một trong nhiều lựa chọn D-pad của game gốc.
- Snake.GetDirection trả hướng cuối hàng đợi. SetDirection (0x06000137) loại hướng trùng và hướng ngược trực tiếp.
- Tái hiện trên web/game.wasm ở commit 2bc7dca, seed 123, màn 1120 × 700, rắn đi phải ở ô 124. Vuốt trái từ phía trên đầu cho 124 → 125 → 126. Kéo lên rồi sang phải trong cùng lượt chạm cho 124 → 104 → 105. Cả hai sai khác xuất phát từ việc chuyển trực tiếp mỗi delta thành một lệnh rẽ.

## Trail

- TrailBlazer.ChooseTrailIndex (0x060007c1) cho bốn đường đầu theo số lần hoàn thành. Sau đó nếu thắng thì lấy một trong ba đường kế tiếp, nếu thua thì lùi một nhóm ba đường. Giới hạn chỉ số trong danh sách. Mỗi lần tạo thứ mười sau giai đoạn đầu lấy từ nửa khó và giữ mốc đường cũ. Bản gốc đăng ký 55 mẫu trong constructor. PocketSnake có 8 mẫu và phải kiểm tra tường riêng.
- Start (0x060007c2) đặt hạn vào đường 20.000 ms, tạo danh sách ô và điểm giữa, mở dần trong khoảng 3.000 ms. ArrowBlink theo chu kỳ 1.000 ms. Stop (0x060007c4) làm mờ đường trong 2.000 ms.
- SnakeMoved (0x060007c7) xét vị trí từng ô, không bắt buộc hướng tiếp cận. Trước khi vào có thể đi ngoài đường. Khi đã vào, lệch một ô là hỏng. Update (0x060007c8) chỉ trừ thời gian trước khi chạm ô đầu. Draw (0x060007c9) giữ cả phần đã đi qua và phần chưa đi với hai trạng thái sáng khác nhau.
- MatoPeliScreen.EatingFruit lưu chiều dài mục tiêu, tạm đặt 5 rồi tính thưởng theo hệ số. GridEventCallback giảm tốc khi vào, trả tốc độ và chiều dài khi kết thúc, hết lượt khi thắng và giảm một lượt khi thua. AddSpecialFruit kiểm tra khoảng bước trên 160 ms, chiều dài mục tiêu tối đa 80 và còn lượt.
- Ở commit 2bc7dca, core/trail.hpp bốc ngẫu nhiên từ mẫu 4 đến 7 sau phần đầu, chưa lưu lịch sử thất bại. core/paint.hpp bỏ phần đã đi và chuyển mũi tên tới ô tiếp theo. Thời hạn vào và việc giảm tốc sau khi vào đã đúng.

## Điều chỉnh trong PocketSnake

- Giữ ngưỡng 8 đơn vị giao diện của PocketSnake trên trục chính. D-pad dùng bốn viền trắng 20 phần trăm và vùng chạm rộng gấp đôi, xem dpad-rea.md. Tap có nút Straight để đi thẳng khi tiếp tục.
- Giữ tám mẫu đường. Nếu có tường chắn thì thử đường ngắn hơn, lưu chỉ số đường thực tế. Nếu rắn vừa đi từ ô thứ hai ngược vào mũi tên thì tiếp tục chờ, tránh bắt người chơi quay ngược vào cổ.
- Ô sắp đi luôn xuất hiện dù rắn đi nhanh hơn hiệu ứng vẽ. Mỗi hồ sơ lưu số lần tạo, mốc đường và kết quả. Thoát khi chưa xong tính là chưa thắng cho lần chọn đường kế tiếp. Bản lưu cũ không có lịch sử chi tiết nên dùng số lần hoàn thành làm mốc ban đầu.