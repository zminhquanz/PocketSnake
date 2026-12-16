# Pocket Snake 1.21.0

Game rắn săn mồi cho Web, Windows và Android. Cả ba phiên bản dùng chung lõi WebAssembly và hỗ trợ góc nhìn 2D hoặc 3D.

## Chơi game

| Nền tảng | Cách mở |
|---|---|
| Web | [Chơi trên GitHub Pages](https://zminhquanz.github.io/PocketSnake/) hoặc mở `PocketSnake.html` bằng Chrome hay Edge. |
| Windows x64 | Giải nén `PocketSnake-Windows-x64.zip` rồi mở `PocketSnake.exe`. |
| Android ARM64 | Cài `PocketSnake.apk` trên Android 6.0 trở lên. Bản thử dùng chữ ký debug. |

- **Rewind** có điều khiển Classic hoặc Smooth, vật phẩm nâng cấp và hồi sinh sau va chạm. Hoàn thành Quests để mở bản đồ.
- **Arena** có bản đồ 3.840 × 3.840, tối đa 1.000 bot, ba mức độ khó và bảng xếp hạng. Rắn lớn dần khi ăn, camera zoom ra mượt theo chiều dài. Mồi Arena chỉ dùng trong trận, không cộng vào ví mua đồ hoặc tổng mồi thu hoạch.
- Trong **Options → Arena**, chọn **Low** (100 bot), **Medium** (500), **High** (1.000) hoặc **Auto**. Auto đo thời gian xử lý CPU và điều chỉnh số bot từng bước trong trận, có thể chọn mọi số lượng từ 100 đến 1.000. Lựa chọn được lưu trên thiết bị và áp dụng khi bắt đầu trận.
- Dùng **WASD**, phím mũi tên hoặc thao tác chạm để di chuyển. Nhấn **Space** để tua khi được đề nghị hoặc tăng tốc trong Arena. Nhấn **Esc** để tạm dừng.
- Mở **Achievements** bằng nút cúp cạnh Settings để xem kỷ lục hai chế độ và 12 mục tiêu từ Easy đến Hard. Mỗi loại thành tích có biểu tượng cúp riêng. Mở **Quests** bằng nút cuộn giấy.

Mỗi thiết bị hỗ trợ tối đa sáu hồ sơ. Web lưu tiến trình trong `localStorage` theo địa chỉ và hồ sơ trình duyệt. Windows lưu ở `%APPDATA%\PocketSnake\PocketSnake\profile.bin` và Android lưu `profile.bin` trong vùng dữ liệu ứng dụng.

## Build và kiểm tra

Chạy `node scripts/serve.mjs` để thử bản Web tại `http://127.0.0.1:8080`. Khi cần đóng gói lại, chạy các lệnh dưới đây trong PowerShell. Xem [hướng dẫn build native](scripts/native.md) để cài công cụ cho Windows và Android.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/core.ps1
node tests/game.mjs
node tests/layout.mjs
node scripts/offline.mjs
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/native.ps1
```

## Credits

**Quan Vu** phát triển Pocket Snake. Cảm ơn **Rumilus Design** và **Taneli Armanto** vì **Snake Rewind**, cùng **Steve Howse** vì **Slither.io**. Trong game, mở **? → Credits** để xem lời cảm ơn.
