# Pocket Snake 1.19.1

Game rắn săn mồi ngoại tuyến. Một mô-đun WebAssembly chạy luật chơi, bot, cửa hàng, nhiệm vụ và dựng danh sách sprite cho cả ba nền tảng. Giao diện game dùng tiếng Anh.

## Chơi ngay

| Bản | Cách mở |
|---|---|
| Web online | [Chơi Pocket Snake trên GitHub Pages](https://zminhquanz.github.io/PocketSnake/). |
| Web offline | Mở `dist/PocketSnake.html` trong Chrome hoặc Edge hiện đại. Không cần cài đặt. Tệp gói sẵn Wasm, shader và ảnh, cần trình duyệt hỗ trợ DecompressionStream. |
| Web qua HTTP | Trong thư mục dự án chạy `node scripts/serve.mjs`, mở [localhost](http://127.0.0.1:8080/). Thêm `?gl` để khởi động với WebGL 2. Có thể đưa thư mục `web/` lên máy chủ tĩnh HTTPS. |
| Windows x64 | Mở `dist/windows/PocketSnake.exe`. Nếu dùng ZIP, giải nén cả thư mục trước. Cần driver hỗ trợ OpenGL 3.3. |
| Android | Dùng `dist/PocketSnake.apk` cho ARM64, Android 6.0 trở lên và OpenGL ES 3.0. Đây là bản thử ký bằng khóa debug cục bộ. |

Khi mở game, logo Pocket Snake hiện trong lúc tải. Các màn hình chuyển qua nền đen trong khoảng 0,3 giây. Khi điều khiển rắn, game hiện ngay sân chơi. Hiệu ứng va chạm chạy trước khi hiện bảng kết quả.

## Credits

**Quan Vu** phát triển Pocket Snake.

Cảm ơn **Rumilus Design** và **Taneli Armanto** vì **Snake Rewind**, nguồn cảm hứng cho chế độ Rewind. Cảm ơn **Steve Howse** vì **Slither.io**, nguồn cảm hứng cho chế độ Arena.

Để xem lời cảm ơn trong game, chọn **? → Credits** hoặc nhấn **H**, sau đó nhấn **C**.

## Theme 3D

Chọn **Options → View → 3D**. Dòng **3D Theme** cho phép chuyển qua các theme đã mở bằng hai mũi tên. **Default** tự lấy giao diện của map đang trang bị, kể cả khi bạn đổi map sau đó. Chọn tên cụ thể để giữ giao diện cố định. Ví dụ, bạn có thể dùng menu và HUD Blue LED khi chơi trên sân Star Dust.

**Shop → Themes** trong 3D cho xem trước Default và bảy theme. Chọn **Equip** để áp dụng. Nếu chưa mở map, chọn **View Quests** để xem các nhiệm vụ. Mỗi theme được mở miễn phí cùng map tương ứng. Game ghi nhớ lựa chọn 3D riêng cho từng hồ sơ. Hồ sơ cũ bắt đầu ở Default. Chuyển về 2D sẽ dùng lại theme 2D đã chọn.

## Hướng màn hình

Vào **Options → Orientation**. Bấm hai mũi tên hoặc dùng phím trái/phải để chọn **Auto**, **Landscape** hoặc **Portrait**. Thiết lập dùng chung cho các hồ sơ. Android yêu cầu hệ thống xoay màn hình. Trên Web, Windows hoặc khi thiết bị không cho xoay, game căn giữa bố cục trong cửa sổ hiện tại. Bàn Rewind có 20 × 12 ô ngang hoặc 12 × 20 ô dọc, giữ nguyên mồi, hướng di chuyển trên bàn và lịch sử tua.

Trong **Rewind → Smooth**, đuôi vẫn di chuyển khi đến gần mồi. Với rắn đã đủ chiều dài, sau khi ăn, đầu đi hai ô thì đuôi tiến một ô để thân dài thêm một ô. Năm bước đầu dành cho phần thân xuất hiện. Mồi đầu tiên trên đường thẳng ở ô thứ sáu. Khi vào Trail Blazer, đuôi trượt nhanh hơn đầu để rút ngắn thân.

## Chọn API đồ họa

Mở bánh răng hoặc nhấn **O**, chọn **Options → API**. Hàng này hoạt động độc lập với **View → 2D / 3D**. Chọn trực tiếp hoặc dùng phím trái/phải. Dòng dưới hai nút cho biết API đang chạy hoặc báo khi lựa chọn không khả dụng. Có thể đổi giữa ván mà vẫn giữ vị trí và điểm số.

| Nền tảng | WEBGL 2 | WEBGPU |
|---|---|---|
| Web | WebGL 2 | WebGPU của trình duyệt |
| Windows x64 | OpenGL 3.3 Core | wgpu-native trên Direct3D 12 hoặc Vulkan |
| Android ARM64 | OpenGL ES 3.0 | wgpu-native trên Vulkan |

WebGL 2 là API trình duyệt. Trên Windows và Android, nút cùng tên dùng API GL tương ứng của hệ điều hành để chạy trực tiếp qua SDL. Khi chưa chọn, Web ưu tiên WebGPU và hai bản native ưu tiên GL. Nếu một API không khởi tạo được, game thử dùng API còn lại. Khả năng dùng WebGPU phụ thuộc trình duyệt, GPU và driver.

Game lưu riêng API đã chọn trong `pocket-snake-renderer` ở localStorage trên Web và `profile.bin.renderer` bên cạnh tệp tiến độ ở bản native.

## Hiển thị

Từ bản 1.1.1, giao diện tự căn theo diện tích hiển thị khả dụng. Windows tính kích thước cửa sổ theo vùng làm việc và mức DPI. Web dùng mật độ điểm ảnh của màn hình trong giới hạn GPU. Web và Android chừa khoảng trống cho phần khuyết màn hình khi hệ thống báo vùng này. Hình nền và thế giới Arena vẫn phủ kín màn hình. Ở chế độ 2D, các ô Rewind giữ nguyên tỷ lệ vuông khi xoay hoặc đổi kích thước cửa sổ.

**Options → View** cho phép chọn **2D** (mặc định) hoặc **3D** trong cả Rewind và Arena. Để thay đổi kiểu rắn, vào **Shop → Skins** từ menu chính. Arena giữ sân nghiêng khoảng 35°. Thiết kế lấy cảm hứng từ các màn Snake Rewind trong APK đã cung cấp. Vùng chạm điều hướng Arena được quy đổi về mặt sân. Việc chuyển góc nhìn giữ nguyên va chạm, tốc độ và điểm.

## Điều khiển

- Dùng trái/phải hoặc chạm hàng **Rewind / Arena** để chuyển chế độ. Chọn **Play**, sau đó vuốt hoặc dùng phím mũi tên, WASD để bắt đầu.
- **Rewind** có 12 × 20 ô di chuyển trên màn hình dọc, 20 × 12 ô trên màn hình ngang. Bản 3D hiển thị thêm một vòng tường. Rắn xuất phát từ một ô, dài dần tới mục tiêu 10 đốt ban đầu. Thời gian cơ sở là 300 ms mỗi bước, nhân 0,999 sau mỗi 250 ms chơi. Từ ô thân thứ 11, mỗi lần rắn đạt chiều dài mới, thời gian mỗi bước giảm thêm 1%. Các ô mọc lại sau khi tua hoặc đi Trail không được tính lần nữa. Giới hạn thông thường là 90 ms mỗi bước. Paradise dùng các mốc riêng.
- **Rewind** có hai kiểu chuyển động. Chọn **Smooth** (mặc định) để đầu và thân di chuyển liên tục, kể cả khi tua. **Classic** bước từng ô. Chạm nút ở menu hoặc nhấn lên/xuống để đổi. Smooth nhận lệnh rẽ cho tâm ô tiếp theo. Cả hai giữ lưới va chạm và rẽ vuông góc. Ăn để lớn lên, tránh chạm tường, chướng ngại và thân. Sau khi va chạm, rắn phải có ít nhất bốn đốt thân ngoài đầu để được tua. Khi bảng **Rewind?** hiện ra, chọn giá bằng trái cây hoặc **Free** nếu có quà. Space ưu tiên lượt miễn phí. Rắn lùi đầu tối đa 20 bước, còn ít nhất ba đốt thân. Chọn hướng để đi tiếp.
- Chọn **Shop → Powers** để nâng cấp vật phẩm và mua giảm giá hồi sinh.
- **Arena 100** cho phép đổi hướng liên tục bằng kéo chuột, chạm kéo hoặc bàn phím. Cắt đường bot để chúng đâm vào thân bạn và rơi mồi. Được đi xuyên thân mình. Tránh mép bản đồ và thân đối thủ. Giữ Space hoặc Boost để tăng tốc bằng chiều dài của rắn. Phải còn trên 6 đốt.
- **Esc** hoặc nút tạm dừng để nghỉ. **M** bật tắt âm thanh. Ở menu, **H** mở trợ giúp, **B** mở shop, **Q** mở nhiệm vụ. Trong shop, lên/xuống chuyển giữa năm thẻ, trái/phải để xem, Enter để mua hoặc trang bị.

## Hồi sinh trong Rewind

Một ván mới bắt đầu với giá 5 trái. Các lần trả phí tiếp theo có giá 10, 20, 40, 80, 150, 300, 600, 1.200, 2.500, 5.000 và tối đa 10.000 trái. Chỉ trừ tiền khi bạn chọn hồi sinh và ví đủ trả. Restart và Home bỏ qua đề nghị. Crash Helmet chặn va chạm trước khi đề nghị hồi sinh xuất hiện.

**Mystery Box** có 20% cơ hội tặng một lượt miễn phí cho ván Rewind kế tiếp. Bạn có thể dùng ngay khi va chạm hoặc trả tiền để giữ lượt cho lần sau trong cùng ván. Dùng quà không tăng giá và không giảm thưởng Paradise.

## Chướng ngại vật trong Rewind

**Shop → Obstacles** cho phép xem trước và chọn thử thách. Mặc định là **Off**, kể cả khi nâng cấp từ 1.9. Tường biên và va chạm với thân vẫn giữ nguyên. Các map mở bằng nhiệm vụ chỉ đổi hình ảnh. Arena 100 luôn có sân trống bên trong đường biên.

| Bố cục | Giá (mồi) |
|---|---:|
| Off | 0 |
| Posts | 100 |
| Gates | 160 |
| Steps | 240 |
| Crosses | 360 |
| Elbows | 520 |
| Labyrinth | 750 |

Mua một lần cho mỗi hồ sơ. Nhấn **Buy + Equip** để mua và bật, chọn **Off → Equip** để tắt. Bật lại miễn phí bằng **Equip**. Tên thử thách đang dùng nằm dưới chữ Rewind. Chuyển map hoặc đổi 2D/3D giữ nguyên lựa chọn.

**Options → View → 3D** dùng menu sân tối với đốt vuông, vòng sáng xoay quanh tam giác Play cố định ở giữa, Quests bên trái và Shop bên phải.

## Arena 100

Bản đồ 1.920 × 1.920 có 2.400 mồi, 100 bot và một người chơi. Bản đồ nhỏ góc trái đánh dấu bạn bằng màu chủ đề và bot bằng chấm sáng. Trước khi nhấn Play, chạm nút độ khó hoặc dùng phím lên/xuống. Lựa chọn áp dụng cho cả 100 bot và được lưu tại máy.

| Mức | Cách chơi của bot |
|---|---|
| Easy · Dễ | Tìm mồi gần, đổi hướng chậm, đôi khi lệch hướng. |
| Medium · Trung bình | Nhìn xa hơn, ưu tiên mồi phía trước, né sớm và tăng tốc đến mồi. Đây là mặc định. |
| Hard · Khó | Phản ứng nhanh, ước lượng chuyển động đối thủ và tăng tốc đón đầu khi có cơ hội. |

Chạm **Scores** ở góc phải hoặc nhấn **L** để tạm dừng và xem thứ hạng. Dùng trái/phải để lật 10 trang. Dòng mang tên người chơi luôn hiện ở cuối. Chọn **Back** hoặc nhấn **L** để quay lại. Bảng cũng mở được khi tạm dừng hoặc kết thúc trận.

Mỗi bot nhận 1 điểm cho một mồi. Người chơi nhận 1 điểm cộng với số nhiệm vụ đã hoàn thành. Mỗi lần hạ đối thủ được 50 điểm. Khi bằng điểm, thứ tự dựa theo mã rắn, với người chơi mang mã 0. Bot bị hạ hiện **Out** khoảng 3 giây rồi hồi sinh với chiều dài ban đầu, giữ điểm và số KO trong ván. Điểm của bot không vào ví của người chơi. Chơi lại sẽ đặt lại bảng điểm.

## Hồ sơ người chơi

Bấm thẻ tên trên cùng của menu chính hoặc nhấn **P** để mở **Choose Player**. Mỗi máy hoặc vùng lưu của trình duyệt có tối đa 6 hồ sơ. Game mở lại với người chơi gần nhất. Khi nâng cấp, game chuyển tiến độ cũ vào **Player 1**. Có thể đổi tên và ảnh ngay trong **Edit**.

- **+ New Player** hoặc **N** tạo hồ sơ mới. Chọn ảnh đại diện bằng hai mũi tên rồi nhập tên trên bàn phím pixel hoặc bàn phím vật lý. Tên có tối đa 10 ký tự gồm A–Z không dấu, số, dấu cách và gạch nối. **Create** tạo và chuyển sang hồ sơ đó.
- Bấm một hàng hoặc dùng phím lên/xuống rồi bấm **Switch** hoặc Enter để đổi người chơi. Dấu **>** đánh dấu người đang chơi. Hai cột bên phải là kỷ lục Rewind và Arena. Phía dưới hiển thị ví và số nhiệm vụ đã xong của hồ sơ đang chọn.
- **Edit** hoặc **E** để sửa tên và ảnh. Nhập tên mới để thay tên cũ. **Save** giữ các thay đổi. **Esc** hủy.
- **Delete** mở xác nhận xóa vĩnh viễn. Chọn **Cancel** để giữ hồ sơ. Nếu xóa người đang chơi, game chọn hồ sơ đầu tiên còn lại. Luôn giữ ít nhất một hồ sơ.

Mỗi hồ sơ có ví, kỷ lục, nhiệm vụ, map, giao diện, skin, cấp power-up, âm thanh và góc nhìn riêng. API đồ họa và hướng màn hình dùng chung trên thiết bị. Hồ sơ lưu cục bộ, ai dùng chung máy cũng có thể chọn hoặc sửa. Nếu thẻ tên hiện **!** và danh sách báo **Save Failed**, hãy kiểm tra quyền ghi và tránh mở cùng bản Web ở nhiều tab.

## Tiến độ

Mồi thường cộng 1 vào ví dùng chung cho hai chế độ, trừ khi có thưởng mồi từ Mystery Box. Hệ số điểm không nhân tiền trong ví. Power-up chỉ cấp hiệu ứng riêng. Mồi đã ăn không xuất hiện lại khi tua. Bản 1.5 đọc hồ sơ từ các phiên bản cũ và giữ số dư, món đã mở và kỷ lục. Dữ liệu 1.3 chỉ ghi vị trí trong ba vòng nhiệm vụ, nên lần chuyển đổi đầu tiên dùng tổng số nhiệm vụ tối thiểu suy ra được từ ba vị trí này. Từ bản 1.4, game lưu tổng số hoàn thành riêng.

**Điểm mồi thường** bắt đầu từ 1. Hoàn thành một nhiệm vụ bất kỳ làm tăng 1 điểm cho các mồi tiếp theo, kể cả sau khi mở hết bản đồ. Mồi giúp đạt mục tiêu vẫn được tính ở mức trước khi hoàn thành. **PTS / FOOD** trên bảng nhiệm vụ hiển thị mức hiện tại.

### Hệ số trong Rewind

**Score Multiplier** thay Double Score. Mỗi lần nhặt cộng 1 vào hệ số đang có, chẳng hạn 1× → 2× → 3×. Từ 2× trở lên, hệ số nằm cạnh số mồi ở góc trên bên trái. Điểm của ván luôn nằm giữa. Hiệu ứng kéo dài hết ván, kể cả khi tạm dừng, tua hoặc vào Paradise. Khi bắt đầu ván khác, game dùng cấp Score Multiplier đã mua cộng số nhiệm vụ đã hoàn thành. Ví dụ ở cấp 2 và đã xong ba nhiệm vụ, hệ số khởi đầu là 5×. Hệ số từ Mystery Box được cộng riêng cho ván nhận quà.

Hệ số trên HUD cho biết điểm mỗi mồi thường. Multi Point, Head Start và quà điểm Mystery Box chỉ nhân với hệ số power-up. Phần cộng do hoàn thành nhiệm vụ dành riêng cho mồi thường. Ví dụ khi đã hoàn thành 3 nhiệm vụ và có hệ số power-up 2×, một mồi được 5 điểm, Multi Point được 10 điểm.

Bàn Rewind có ba mồi thường lúc đầu. Sau 20 giây chơi, hai vật phẩm đặc biệt khác nhau xuất hiện trong 7 và 7,5 giây ở cấp cơ bản. Những đợt sau cách nhau 15 giây khi chơi bình thường. Trong 3 giây cuối, biểu tượng và quầng sáng của từng vật phẩm mờ dần rồi sáng lại mỗi giây. Bạn vẫn nhặt được vật phẩm khi nó mờ. Thời hạn trên bàn chỉ giới hạn lúc nhặt. Khi lấp kín bàn, game chuyển sang **Paradise**, giữ nguyên điểm và hệ số rồi thả dần mồi và power-up.

### Nhiệm vụ

Chạm cúp hoặc nhấn **Q** ở menu. Hoàn thành cả ba mục tiêu trong **Rewind** để mở bản đồ tiếp theo. Mỗi hàng chuyển sang **Done** khi hoàn thành và trả thưởng một lần. Arena vẫn cộng điểm và mồi vào ví. Mồi thường và power-up đều tính là vật phẩm khi làm nhiệm vụ trong Rewind.

| Bản đồ mở khóa | Mục tiêu 1 | Mục tiêu 2 | Mục tiêu 3 |
|---|---|---|---|
| Pillars | Ăn 25 mồi | Va chạm 3 lần | Đi 500 ô |
| Fortress | Tua sau va chạm 3 lần | Bắt đầu 5 ván | Nhặt 50 vật phẩm |
| Circuit | Nhặt 3 Mystery Box | Va chạm khi đã đi 400–600 ô trong ván | Tích 1.000 điểm |
| Koi Garden | Hoàn thành 2 Trail Blazer | Đi liền 300 ô không nhặt vật phẩm | Để Magnet hết hạn mà không hút được gì |
| Ice Floes | Nhặt 1.000 vật phẩm | Va chạm khi đã đi 1.200–1.400 ô trong ván | Nhặt 5 Multi Point trong một ván |
| Lunar Base | Hút 250 vật phẩm bằng Magnet | Đạt 1.000 điểm trong một ván | Nhặt 15 Score Multiplier |

Khi đã mở hết bản đồ, **Bonus Quests** rút ba mục tiêu khác nhau từ 19 mục tiêu. Hoàn thành cả bộ để nhận bộ mới. Bảng lưu tiến độ khi thoát game, bao gồm thành tích tốt nhất của từng mục tiêu giới hạn trong một ván. Tiền thưởng ngẫu nhiên mỗi hàng nằm trong khoảng hiển thị, từ 6 đến 20 mồi.

### Nâng cấp Rewind

Trong **Shop → Powers**, dùng trái/phải để chọn vật phẩm rồi chọn **Upgrade**. Các vật phẩm trong bảng bắt đầu ở cấp 1. Chi phí lần lượt là 100, 180, 300 và 480 mồi để lên cấp 2, 3, 4 và 5. Mỗi loại cần tổng cộng 1.060 mồi. Cấp Score Multiplier đặt mức khởi đầu, các nâng cấp khác có hiệu lực khi nhặt vật phẩm.

| Vật phẩm | Cấp 1 | Cấp 2 | Cấp 3 | Cấp 4 | Cấp 5 |
|---|---:|---:|---:|---:|---:|
| Magnet | 12,5 s | 15 s | 17,5 s | 20 s | 25 s |
| Score Multiplier | 1× | 2× | 3× | 4× | 5× |
| Slow Time | 2 s | 2 s | 2,5 s | 2,5 s | 3 s |
| Multi Point, thêm thời gian nhặt | 0 s | 1 s | 2 s | 3 s | 4 s |
| Mystery Box | Quà 1 | Quà 2 | Quà 3 | Quà 4 | Quà 5 |
| Trail Blazer | Chậm 15% | 20% | 25% | 35% | 50% |
| Super Size | +5 | +8 | +12 | +18 | +25 đốt |
| Fruit Bomb, thêm thời gian nhặt | 0 s | 1 s | 2 s | 3 s | 4 s |
| Pollenator | +4 | +5 | +6 | +7 | +8 mồi |
| Crash Helmet | 8,5 s | 10,5 s | 12,5 s | 14,5 s | 16,5 s |
| Plasma Ball | 5,5 s | 7 s | 8,5 s | 10 s | 11,5 s |

**Head Start** mua một lần với giá 10.000 trái. Từ ván kế tiếp, khối điểm đầu ván cho 150 × hệ số power-up. Người đã nâng cấp trong bản cũ giữ quyền sở hữu. Multi Point luôn cho 5 × hệ số power-up. Thời gian cộng thêm trong bảng áp dụng vào các đợt thả vật phẩm thông thường.

**Rewind Discount** dùng vị trí nâng cấp Paradise cũ trong hồ sơ. Mỗi lần đã nâng cấp trước đây được tính thành một bậc giảm giá. Năm bậc giảm 10% đến 50%, giá lần lượt 500, 1.000, 2.000, 5.000 và 10.000 trái. Số trái giảm được làm tròn lên.

Slow Time giảm một nửa tốc độ rồi trả dần về nhịp mới. Thời gian cơ sở mỗi ô tăng 7%, 9%, 12%, 15% hoặc 20% theo cấp và tối đa 330 ms. Mystery Box và Trail Blazer được giải thích bên dưới. Super Size làm dài thân dần qua các bước đi. Fruit Bomb thu vật phẩm trên sân một lần. Paradise thưởng 100% điểm hiện có nếu chưa trả phí tua, sau đó lần lượt là 80%, 60%, 50%, 45%, 40%, 35%, 30%, 25%, 20%, 15% và 10%. Pollenator sinh thêm mồi sau một giây. Crash Helmet chặn một lần va chạm, sau đó chọn hướng an toàn để tiếp tục. Plasma Ball hút mồi trong phạm vi 9 ô sau mỗi 3 bước.

**Mystery Box** được đưa vào lượt chọn ngẫu nhiên khi chiều dài mục tiêu từ 40 ô, tối đa một lần mỗi ván. Ăn hộp để nhận một quà vào đầu ván Rewind kế tiếp. Quà có thể là điểm, mồi, lượt tua, tăng điểm mỗi lần ăn hoặc tăng mồi vào ví khi ăn mồi thường. Hai loại tăng hệ số kéo dài trong ván đó. Arena và tua ngược không mở hộp.

**Trail Blazer** dọn sân và tạm thu ngắn rắn về 5 ô. Trong 20 giây, tìm chấm sáng có mũi tên rồi đi theo chỉ dẫn. Khi vào đường, đồng hồ dừng và rắn chậm theo cấp nâng cấp. Hoàn thành để nhận mồi. Đi sai sau khi vào đường, hết thời gian tìm điểm đầu hoặc tua ngược sẽ kết thúc thử thách. Mồi xuất hiện trở lại và rắn dài dần đến mục tiêu trước đó. Mỗi hồ sơ lưu số đường đã hoàn thành.

Kiểm thử `tests/power-logic.mjs` dùng Clang hỗ trợ Wasm, cấu hình qua `WASM_CLANG` nếu cần.

Bán kính nam châm cũng tăng theo cấp, từ khoảng 2,24 ô lên 4 ô.

### Giao diện và bản đồ

Trong 2D, vào **Shop → Themes** để xem trước nền, màu rắn và mồi. **Maps** hiển thị toàn bộ bàn Rewind hoặc một trong chín khu vực lặp lại của Arena. Chọn **Equip** để trang bị. Hoàn thành một bộ ba nhiệm vụ sẽ mở bản đồ chưa có đầu tiên trong danh sách. **View Quests** đưa bạn đến bảng nhiệm vụ. Bản đồ đã mở từ trước được giữ lại. **Buy + Equip** dùng cho giao diện 2D và skin. Có 49 cách phối giao diện và bản đồ.

| Chủ đề | Giá bằng mồi | Bản đồ | Số nhiệm vụ khi chơi mới |
|---|---:|---|---:|
| Moon Grove | 0 | Meadow | 0 |
| Mint Coast | 100 | Pillars | 3 |
| Ember Woods | 160 | Fortress | 6 |
| Neon City | 240 | Circuit | 9 |
| Sakura | 360 | Koi Garden | 12 |
| Aurora | 520 | Ice Floes | 15 |
| Star Voyage | 750 | Lunar Base | 18 |

Neon City có mưa ánh sáng và pha lê. Sakura có cánh hoa rơi và quả anh đào. Aurora có tuyết và cá vàng. Star Voyage có sao băng và sao chổi. Từng bản đồ có hiệu ứng riêng trên mặt sân. Circuit dùng đường mạch, Koi Garden dùng lá súng, Ice Floes dùng băng trôi và Lunar Base dùng các cổng đá.

**Shop → Skins** dùng được ở cả 2D và 3D trong Rewind lẫn Arena. Mục **Square** miễn phí nằm cạnh Pocket, có thể chọn bằng mũi tên trái khi đang xem Pocket. Chọn **Equip** để bật kiểu đang xem. Ở **2D**, cả sáu skin giữ hình pixel nhìn từ trên xuống. Ở **3D**, shader dựng đầu dạng khối thuôn, mắt cầu và thân tròn có vảy, bắt sáng từ trên trái và đổ bóng xuống sàn. Hoa văn bám theo đường cong của thân. Shop dùng cùng cách dựng khối với Arena và Rewind. Khi di chuyển, rắn thỉnh thoảng thè lưỡi chẻ. Mỗi skin chỉ cần mua một lần cho mỗi hồ sơ.

Hồ sơ nhớ lựa chọn **Square / Skin** riêng cho từng góc nhìn. Mặc định 2D dùng Skin và 3D dùng Square. Khi bật Skin, hai góc nhìn dùng chung mẫu rắn đã chọn. Đổi sang Square giữ lại mẫu đó. Đốt vuông dùng màu giao diện ở 2D và màu map ở 3D. Trong Arena lựa chọn này áp dụng cho người chơi, bot giữ cách hiển thị mặc định.

| Skin | Giá bằng mồi | Đặc điểm |
|---|---:|---|
| Square | 0 | Đốt vuông, góc rẽ vuông |
| Pocket | 0 | Rắn mặc định theo màu giao diện |
| Voxel | 100 | Khoang xanh ngọc viền vàng |
| Prism | 180 | Vảy tím hình thoi lõi xanh |
| Koi | 300 | Nền kem đốm cam đỏ |
| Kitty | 480 | Vằn hồng đậm trên nền hồng nhạt |
| Dragon | 720 | Vằn xanh đậm viền hổ phách |

### Map ở chế độ 3D

Vào **Options → View → 3D**, sau đó mở **Shop → Maps** để xem trước và chọn. Thân rắn hiển thị liền mạch theo kiểu màn hình của map. Mỗi cặp map dùng chung trạng thái mở khóa bằng nhiệm vụ. Không cần mua lại khi đổi góc nhìn.

| Map 2D | Hiển thị 3D | Đặc điểm |
|---|---|---|
| Meadow | Dark Ages | Nền đỏ sẫm, rắn vàng và mồi sáng |
| Pillars | Blue LED | Ma trận đèn xanh lam |
| Fortress | Amber | Sọc quét và phản chiếu màu hổ phách |
| Circuit | Rattle Zone | Đường viền vector xanh lục |
| Koi Garden | 6110 Classic | Chấm LCD tối trên nền xanh ô liu |
| Ice Floes | Gameboy | Thân vuông trắng và tường sọc đỏ |
| Lunar Base | Star Dust | Nền trời sao tím và trăng lưỡi liềm |

Trong 2D, chủ đề đổi nền, màu giao diện, rắn mặc định và mồi. Chỉ mục Obstacles thay đổi vị trí vật cản trong Rewind.

## Lưu tiến trình

Game tự lưu hồ sơ, ví, vật phẩm, nhiệm vụ và kỷ lục trên thiết bị. Ván đang chơi không được lưu để tiếp tục sau khi thoát. Không có đồng bộ đám mây hay mua bằng tiền thật.

- **Web** dùng khóa `pocket-snake-v1` trong `localStorage`. Trang xin lưu trữ bền khi bạn tương tác lần đầu nếu trình duyệt hỗ trợ, đồng thời ghi lại thay đổi khi ẩn hoặc đóng trang. Khi chơi lại, hãy dùng cùng địa chỉ và hồ sơ trình duyệt. Mở HTML offline và chơi trên GitHub Pages có thể dùng hai vùng lưu riêng. Chế độ ẩn danh, xóa dữ liệu trang hoặc cài đặt tự xóa khi thoát có thể làm mất tiến trình.
- **Windows** lưu ở `%APPDATA%\PocketSnake\PocketSnake\profile.bin`.
- **Android** lưu `profile.bin` trong thư mục riêng của ứng dụng. Xóa dữ liệu ứng dụng hoặc gỡ cài đặt có thể xóa tệp này.

## Nhạc và hiệu ứng

Chạm bánh răng hoặc nhấn **O** ở menu, trong ván hay khi tạm dừng để mở **Options**. Game dừng trong lúc chỉnh. Chọn **Done** hoặc nhấn Esc để quay lại. **Music** và **SFX** có công tắc và thanh âm lượng riêng từ 0 đến 100%. Mặc định 70% cho cả hai. Chạm tên bài dưới Music để chọn trong 12 bài. Nếu đang tắt nhạc, lựa chọn có hiệu lực khi bật lại. **M** bật hoặc tắt toàn bộ âm thanh. Dùng phím lên/xuống để chọn dòng, trái/phải để chỉnh, Enter để xác nhận. Các tùy chọn âm thanh được lưu cùng tiến độ.

Web phát sau lần chạm hoặc nhấn phím đầu tiên, cần trình duyệt hỗ trợ Vorbis. Windows và Android dùng SDL2 và stb_vorbis. Nhạc và 47 mẫu âm thanh trong bản 1.4 lấy từ APK người dùng cung cấp. Xem [danh sách âm thanh](scripts/audio.csv). Dùng Python 3 chạy `python scripts/audio.py <đường-dẫn-APK>` nếu cần tạo lại các tệp âm thanh.

Vệt sáng xuất hiện khi dùng Star Voyage hoặc Lunar Base. Bản 1.7 dùng thêm sprite mồi, thân rắn và viền tường từ APK đã cung cấp. Tệp nén `scripts/rewind.rgba.z` cho phép build lại mà không cần APK.

## Mã nguồn và build

- `core/` chứa C++17 freestanding. `game.cpp` xuất giao diện với host. `rewind.hpp`, `arena.hpp` và `paint.hpp` xử lý từng chế độ và dựng khung hình. Mô-đun không import WASI hay thư viện máy chủ.
- `web/game.js` tải Wasm, mặc định ưu tiên WebGPU rồi dùng WebGL 2 khi không khả dụng. `scene.wgsl` và `scene.vert/frag` vẽ theo lô, dùng quầng sáng, dòng quét, lưới và sóng va chạm. `scripts/art.mjs` tạo atlas và biểu tượng.
- `native/main.cpp` dùng SDL2 và wasm3 interpreter, chạy cùng tệp game.wasm. Windows dùng OpenGL 3.3 Core. Android dùng SDLActivity, C++ NDK và OpenGL ES 3.0. Cả hai có thể dùng thêm WebGPU qua `native/gpu.cpp` và dùng chung `scene.wgsl` với bản Web. Cả hai chạy trực tiếp, không có WebView, Electron hay Tauri.
- Xem [hướng dẫn native](scripts/native.md) cho đường dẫn VS, Android SDK, JDK và dependency. Dự án có sẵn Wasm, atlas và biểu tượng. Chạy script native trước nếu cần tự tải NDK. Khi biên dịch lại lõi, dùng Node 24 và Clang hỗ trợ wasm32, có wasm-ld. Biến WASM_CLANG có thể trỏ tới clang++.exe. Mặc định script tìm Clang trong NDK r27d tại .work, sau đó tìm trong PATH.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/core.ps1
node tests/game.mjs
node tests/layout.mjs
node tests/themes.mjs
node tests/progression.mjs
node tests/missions.mjs
node tests/orientation.mjs
node tests/items.mjs
node tests/power-logic.mjs
node tests/presentation.mjs
node tests/audio.mjs
node tests/options.mjs
node tests/appearance.mjs
node tests/players.mjs
node tests/obstacles.mjs
node tests/skins.mjs
node tests/turns.mjs
node tests/reference.mjs
node scripts/offline.mjs
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/native.ps1
```

Để thử lưu hồ sơ và chuyển API trên Web, cài Chrome và `playwright-core` trong dự án, rồi chạy `node tests/players-web.mjs`, `node tests/restart-web.mjs` và `node tests/renderers.mjs` sau khi tạo bản offline. Trên Windows, chạy `dist/windows/PocketSnake.exe --smoke` và `dist/windows/PocketSnake.exe --smoke-gpu` để kiểm tra cả hai đường vẽ.

Gói mã nguồn gồm phần âm thanh đã nhập và bộ giải mã stb_vorbis kèm giấy phép. Gói không chứa DLL hay XNB gốc, khóa ký, cache build, SDL và wasm3. Bản cài native kèm thư viện cần thiết và giấy phép của chúng.
