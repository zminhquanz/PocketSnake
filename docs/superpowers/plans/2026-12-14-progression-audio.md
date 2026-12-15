# Pocket Snake 1.4

Mỗi mồi thường có giá trị bằng 1 cộng số nhiệm vụ hoàn tất, áp dụng từ mồi tiếp theo. Ví vẫn cộng 1 và nhận thưởng riêng. Mỗi nhiệm vụ mở bản đồ chưa có tiếp theo. Giữ nguyên các món cũ. Giữ nét pixel của game, dùng dãy đốt rắn để báo tiến độ. Nghe nhạc và hiệu ứng lấy từ APK do người chơi cung cấp.

- [x] Viết kiểm thử hồi quy cho hai chế độ, ví, map, cấp vật phẩm và dữ liệu lưu cũ trong tests.
- [x] Chuyển profile trong core/game.cpp. Thay giá map bằng mốc nhiệm vụ trong catalog, quests và Shop. Cập nhật điểm trên HUD và bảng xếp hạng.
- [x] Kiểm kê FruitType, mã âm thanh và hiệu ứng bằng REA. Tách logic vật phẩm khỏi di chuyển. Thêm biểu tượng, hiệu lực, nâng cấp và kiểm thử.
- [x] Thay tiếng bíp trong Web và SDL bằng nhạc nền và hiệu ứng theo sự kiện. Kiểm tra âm thanh, tắt tiếng, chạy ngoại tuyến.
- [x] Vẽ sóng tại vị trí va chạm, hiệu ứng tua, hạt và vật phẩm trên WebGPU, GL và GLES.
- [x] Chạy lại các bộ kiểm tra, dựng ba bản, kiểm tra ảnh và đối chiếu tệp trong từng gói.
