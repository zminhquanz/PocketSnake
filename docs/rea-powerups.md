# Đối chiếu 13 power-up · Pocket Snake 1.14

Kiểm tra tĩnh bằng REA trên DLL của Snake Rewind 1.1.0.1. Đã đối chiếu SHA-256 của DLL trong APK với DLL đã phân tích. Mono.Cecil được dùng để kiểm tra nhánh rẽ và các hằng số CIL. Chưa chạy APK Snake Rewind. Kết quả thử nghiệm bên dưới thuộc Pocket Snake.

## Hai cơ chế đã sửa

### Mystery Box

- Trong APK, `AddSpecialFruit` tại 00D2–00F2 loại hộp khỏi danh sách khi đã từng đề xuất hộp trong ván hoặc chiều dài mục tiêu dưới 40. Đạt 40 chỉ mở khả năng xuất hiện.
- `EatingFruit` tại 0793–07BA tăng và lưu bộ đếm. `MysteryBoxAward.Update` tại 002C–0054 đọc bộ đếm, nhân cấp nâng cấp rồi gọi xổ thưởng **một lần**. `AwardLottery` giới hạn đầu vào từ 0 tới 5. Pocket Snake giữ cấp 1–5, lưu cấp của hộp đang chờ và dùng cấp cao hơn nếu đã nâng cấp trước khi mở. Tối đa một hộp mỗi ván nên không cần lưu nhiều hộp.
- Các khoảng dưới đây lấy từ nhánh so sánh với số nguyên 0–99, không ước lượng từ số lần chơi. Cấp nâng cấp nhân ngưỡng của lần rút thứ hai với 1 + 0,2 × cấp. Xác suất loại quà giữ nguyên.

| Số rút | Tỉ lệ | Phần thưởng | Ngưỡng gốc của lần rút phụ, so sánh nhỏ hơn |
|---|---:|---|---|
| 61–99 | 39% | 500, 400, 350, 300, 250, 200 hoặc 150 điểm trước hệ số | 2, 5, 10, 25, 50, 80 |
| 41–60 | 20% | 250, 200, 150, 100 hoặc 50 mồi | 5, 10, 25, 50 |
| 21–40 | 20% | Một lượt tua miễn phí | Không rút thêm |
| 6–20 | 15% | Cộng 5, 4, 3, 2 hoặc 1 vào hệ số điểm | 5, 15, 30, 60 |
| 0–5 | 6% | Cộng 3, 2 hoặc 1 vào hệ số mồi | 1, 5 |

`MysteryBoxAwarded` tại 0030–0112 chuyển phần thưởng tới điểm, ví, hệ số hoặc lượt tua. Bản 1.14 công bố quà ngay ở đầu ván Rewind kế tiếp, không mở trong Arena. Điểm thưởng dùng hệ số nhiệm vụ. Hệ số mồi chỉ cộng thêm vào ví khi ăn mồi thường và thưởng đường Trail, không nhân số lần ăn cho nhiệm vụ. Hệ số hết khi sang ván mới. Lượt tua nhận thêm không làm sai số lần đã tua khi tính Paradise.

### Trail Blazer

- `EatingFruit` tại 0860–094A xóa các mồi và kết nối nam châm, lưu chiều dài mục tiêu, đặt mục tiêu tạm là 5 và bắt đầu thử thách. `TrailBlazer.Start` đặt 20.000 ms để tiếp cận, mở đường dần trong khoảng 3 giây. `Update` kiểm tra bước số 0 trước khi trừ thời gian.
- `SnakeMoved` so sánh ô tiếp theo. Đi ra ngoài trước khi vào đường vẫn được phép. Sau khi vào đường, sai một bước là thất bại. `GridEventCallback` tại 02DB, 034F và 04F2 đặt và gỡ giảm tốc. Cấp 1–5 giảm lần lượt 15%, 20%, 25%, 35%, 50%. Bản cũ bắt đầu giảm tốc quá sớm, để mồi trên đường và vẫn trừ thời gian sau khi vào.
- APK chọn thưởng mồi mặc định hoặc điểm nếu trang bị Point Blazer. Số thưởng lấy từ mẫu đường và hệ số tương ứng. Pocket Snake dùng nhánh mồi, có tám đường hình học và thử hướng đối xứng hoặc đường ngắn hơn khi gặp chướng ngại. Đường đầu tiên gồm 7 ô, thưởng 5 mồi trước hệ số. Lưu số lần hoàn thành theo hồ sơ. Mỗi ván có tối đa năm lần thất bại hoặc một lần thành công.
- Khác biệt còn lại gồm số mẫu, thuật toán chọn đường sau bốn lần đầu, âm thanh từng bước, cách thu ngắn và mọc lại thân theo từng ô. Pocket Snake hủy đường khi tua ngược và đưa 5 vật phẩm chính trở lại. Chưa có trang bị Point Blazer. Không sao chép toàn bộ hệ thống sinh vật phẩm của APK.

## Từng loại trong Shop

Mốc IL ghi theo hệ 16 trong `MatoPeliScreen.EatingFruit` trừ khi ghi rõ tên hàm khác. Các biến thể đã có của Pocket Snake được giữ để tránh đổi giá trị nâng cấp ngoài phạm vi hai lỗi.

| Loại | Bằng chứng trong DLL | Hành vi Pocket Snake 1.14 |
|---|---|---|
| Magnet | 03F8–0422, thời gian 12,5 / 15 / 17,5 / 20 / 25 giây, bán kính 65 / 65 / 88 / 88 / 94 px | Khớp bảng cấp. Mỗi bước chỉ thu vật phẩm gần nhất trong tầm. |
| Double Score | 01FD–01FE, cộng 1 vào hệ số điểm | Khác. Nhân đôi có thời hạn 7,5–13,5 giây. |
| Slow Time | 05E6–0605, SetSnail và SlowDown | Khớp bảng thời gian 2 / 2 / 2,5 / 2,5 / 3 giây và giảm nhịp 7 / 9 / 12 / 15 / 20%. |
| Multi Point | 062C–0638, 5 lần hệ số điểm | Khớp cấp đầu. Cấp sau tăng đến ×9. |
| Head Start | GetHeadStartPoints 0011–001C, 150 nếu đã mở. 0955–0960 nhân hệ số | Khác. Cộng 15–55 điểm theo cấp, cộng thêm lượt ăn thông thường. |
| Mystery Box | 0793–07BA và AwardLottery | Đã sửa như trên. |
| Trail Blazer | 0860–094A và SnakeMoved | Đã sửa như trên. |
| Super Size | 04F5–04FA, Grow | Khớp số đốt 5 / 8 / 12 / 18 / 25. Tăng dần theo bước. |
| Fruit Bomb | 0AEA, EatAllFruitsExcept đưa các quả khác vào danh sách ăn | Thu các vật phẩm đang có một lần, thêm 4–12 điểm riêng theo cấp. |
| Paradise | 0B2D–0B61, điểm hiện có nhân tỉ lệ theo số lần tua | Có thêm thang thưởng 20–100% theo cấp. APK có pha vào Paradise riêng. |
| Pollenator | GetPollenatorFruitAmount, cấp + 3 | Khớp 4–8 mồi. Pocket Snake đợi 1 giây rồi thả dần. |
| Crash Helmet | Snake.InitializeSnake 0008 và GetCrashHelmetPercentage gắn với độ trễ va chạm | Khác. Là vật phẩm đỡ một lần va chạm trong thời hạn. |
| Plasma Ball | PreDraw 01BD gọi FruitMagnet.DrawPlasmaBall | Khác. Pocket Snake có vật phẩm riêng hút một mục tiêu sau mỗi 3 bước trong bán kính 9 ô. |

Trong DLL, FruitType có 12 loại ngoài None, gồm Point thường. Crash Helmet và Plasma Ball không nằm trong danh sách quả độc lập. Pocket Snake giữ quy tắc thu một đơn vị mỗi lần ăn và cho power-up thường cũng nhận điểm ăn. APK phân nhánh riêng theo loại quả. Kiểm tra tĩnh không chứng minh mọi thời điểm, hiệu ứng hay phân bố vật phẩm giống nhau.

## Nguồn và kiểm thử

- [APK, DLL và mã định danh](rea.md). REA `inspect_managed_members` và `inspect_analysis_view` với 11 kiểu đã khớp, 155 phương thức, 2.372 cạnh gọi và 3.159 truy cập trường. Mã bằng chứng `ev_46eeb6e7236bca41846855978cdb21f315a4a5e6dbe857e5bb8e49ffecb173da`. [56 cạnh gọi liên quan](power-calls.csv).
- [Kiểm thử hành vi](../tests/power-logic.mjs) biên dịch mã game với các hàm đặt tình huống chỉ có trong bản kiểm thử. Bao gồm 239 hạt giống phần thưởng, 168 tình huống đường đi, chuyển ván, tua ngược, hồ sơ cũ và hiệu ứng 3D. [Kiểm thử vật phẩm](../tests/items.mjs) và [kiểm thử tham chiếu](../tests/reference.mjs) chạy trên Wasm phát hành.
