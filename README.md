# Pocket Snake 1.23.0

Game rắn săn mồi cho Web, Windows và Android. Cả ba phiên bản dùng chung lõi WebAssembly. Trong **Options → View**, chọn **2D**, **3D** hoặc **Low-poly** bằng thao tác chạm hoặc phím trái/phải.

## Chơi game

| Nền tảng | Cách mở |
|---|---|
| Web | [Chơi trên GitHub Pages](https://zminhquanz.github.io/PocketSnake/) hoặc mở `PocketSnake.html` bằng Chrome hay Edge. |
| Windows x64 | Giải nén `PocketSnake-Windows-x64.zip` rồi mở `PocketSnake.exe`. |
| Android ARM64 | Cài `PocketSnake.apk` trên Android 6.0 trở lên. Bản thử dùng chữ ký debug. |

- **Rewind** có điều khiển Classic hoặc Smooth, vật phẩm nâng cấp và hồi sinh sau va chạm. Hoàn thành Quests để mở bản đồ.
- Mở **Options → Touch** để chọn điều khiển Rewind. **Swipe** mặc định nhận một lượt rẽ mỗi lần vuốt. Vuốt ngược để quay đầu qua hai góc vuông. **D-pad** dành cho Android và trình duyệt Android, đặt bên phải sân khi nằm ngang và dưới sân khi dựng dọc. Windows dùng Swipe hoặc Tap.
- Với **Tap**, khi rắn đi ngang, chạm phía trên hoặc dưới đầu rắn. Khi đi dọc, chạm bên trái hoặc phải đầu rắn. Chọn **Straight** khi đang chờ để đi tiếp theo hướng hiện tại.
- Nhặt **Gift Box** rồi chọn **Restart** hoặc về **Home → Play** trong Rewind. Hộp mở và trao quà sau 2,6 giây. Bạn vẫn có thể điều khiển rắn trong lúc hộp mở. Xem [chi tiết Gift Box và biểu tượng Touch](docs/gift-rea.md).
- **Trail** cho 20 giây để đến mũi tên. Từ đó, đi đúng từng ô sáng theo thứ tự. Đường đã qua sáng lên và cả đường mờ dần khi kết thúc. Xem [đối chiếu Snake Rewind bằng REA](docs/rewind-rea.md).
- **Arena** có bản đồ 3.840 × 3.840, tối đa 1.000 bot, ba mức độ khó và bảng xếp hạng. Rắn lớn dần khi ăn, camera zoom ra mượt theo chiều dài. Mồi Arena chỉ dùng trong trận, không cộng vào ví mua đồ hoặc tổng mồi thu hoạch.
- Trong **Options → Arena**, chọn **Low** (100 bot), **Medium** (500), **High** (1.000) hoặc **Auto**. Auto đo thời gian xử lý CPU và điều chỉnh số bot từng bước trong trận, có thể chọn mọi số lượng từ 100 đến 1.000. Lựa chọn được lưu trên thiết bị và áp dụng khi bắt đầu trận.
- Dùng **WASD**, phím mũi tên hoặc thao tác chạm để di chuyển. Nhấn **Space** để tua khi được đề nghị hoặc tăng tốc trong Arena. Nhấn **Esc** để tạm dừng.
- Mở **Achievements** bằng nút cúp cạnh Settings để xem kỷ lục hai chế độ và 12 mục tiêu từ Easy đến Hard. Mỗi loại thành tích có biểu tượng cúp riêng. Mở **Quests** bằng nút cuộn giấy.
- **Shop → Themes** có background mới. Bản 2D gồm Sunset Dunes (1.200), Coral Depths (2.200), Ember Peaks (3.600 mồi). Bản 3D gồm Dune Temple (1.800), Abyss Garden (3.200), Obsidian Citadel (5.200 mồi), có vật thể, phối cảnh và bóng đổ. Khi chọn 3D, các nút và popup cũng có độ dày, cạnh vát và ánh sáng. Mua một lần theo hồ sơ bằng mồi thu hoạch trong Rewind.

Mỗi thiết bị hỗ trợ tối đa sáu hồ sơ. Web lưu tiến trình trong `localStorage` theo địa chỉ và hồ sơ trình duyệt. Windows lưu ở `%APPDATA%\PocketSnake\PocketSnake\profile.bin` và Android lưu `profile.bin` trong vùng dữ liệu ứng dụng.

Ở góc nhìn 3D, chọn **Shop → Themes → Default** để nền và màu giao diện tự đi theo map đang chọn. Bảy theme gốc có chất liệu LED, phosphor, vector, LCD, Gameboy và Star Dust riêng.

**Low-poly** có đảo nổi trên menu, nút vát cạnh và sân chơi nghiêng giữa cây và đá trong Rewind. Cả Rewind và Arena đều dùng rắn và vật phẩm đa diện. **Shop** hiển thị bản xem trước theo góc nhìn đang chọn. Low-poly dùng chung lựa chọn theme với 3D và các món đã mở trong hồ sơ.

## Build và kiểm tra

Chạy `node scripts/serve.mjs` để thử bản Web tại `http://127.0.0.1:8080`. Khi cần đóng gói lại, chạy các lệnh dưới đây trong PowerShell. Xem [hướng dẫn build native](scripts/native.md) để cài công cụ cho Windows và Android.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/core.ps1
node tests/game.mjs
node tests/layout.mjs
node tests/low-poly.mjs
node scripts/offline.mjs
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/native.ps1
```

## Credits

**Quan Vu** phát triển Pocket Snake. Cảm ơn **Rumilus Design** và **Taneli Armanto** vì **Snake Rewind**, cùng **Steve Howse** vì **Slither.io**. Trong game, mở **? → Credits** để xem lời cảm ơn.
