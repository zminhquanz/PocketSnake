# Pocket Snake 1.4 · Vật phẩm, đồ họa và âm thanh

## Dữ liệu đối chiếu

APK Snake Rewind 1.1.0.1 do người dùng cung cấp có SHA-256 `26e5d4fa862fa147b90d87b1538c95f5874ad8c72a85941b841e2e2ce0e7bd94`. Phiên này dùng REA đọc tĩnh assembly CIL trong [báo cáo gốc](rea.md). DLL có SHA-256 `b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c`. Không chạy APK gốc. Nhà cung cấp JADX của REA chưa được cấu hình. Phần đã xác nhận dựa trên bảng kiểu, cạnh gọi managed, đối chiếu lệnh CIL bằng Mono.Cecil và đọc tài nguyên trong ZIP.

- REA `inspect_managed_artifact`, bản tóm tắt `ev_a69cf80bf8161629f03128efeaffec43cbc7d0625b411cfed2ed5f46ad161e92`.
- Toàn bộ metadata `ev_901de1da56e56362fd04495f1f71a171c5950f2f5a7185be1d7da9a15496af11`.
- REA `inspect_managed_members` và `inspect_analysis_view` trên 9 kiểu, 285 trường, 2.138 cạnh gọi và 91 chuỗi, mã `ev_fa7b20c0c7478a52f44d4e309608d77e0d5eb31f6f0700f64f5de40038e80f65`. Các địa chỉ dưới đây là offset IL hệ 16.

## Vật phẩm

`Rumilus.FruitType` có `None` và 12 giá trị có thể thu thập. Hai cột đầu dưới đây phản ánh dữ liệu gốc trong `MatoPeliScreen.EatingFruit`. Cột cuối mô tả luật của Pocket Snake.

| Loại | Nhánh hoặc lời gọi | Bản 1.4 |
|---|---|---|
| Point | 0184 AddScoreWithMultiplier, 0190 AddFruitWithMultiplier | Mỗi mồi thêm 1 vào ví, điểm theo tổng nhiệm vụ |
| MultiPoint | 060F, 06D1 AddScore | Nhân điểm của lần nhặt từ 5 đến 9 |
| ScoreMultiplier | 01FE AddScoreMultiplier | Giữ hiệu lực Double Score theo thời gian đã nâng từ bản cũ |
| HeadStartBox | 0954, 0A04 AddScore | Hộp điểm ở vùng phía trên điểm xuất phát |
| MysteryBox | 06F6 | Lưu quà cho lần chơi Rewind kế tiếp |
| TrailBlazer | 088B RemoveAllFruits, 091B và 093F SetRewardParams, 094A Start | Tạo đường tối đa 8 ô. Giữ thân và mồi hiện tại |
| FruitMagnet | 03F8 GetFruitMagnetTimeAndRadius, 0406 SetMagnetRange | Tăng bán kính và thời gian hút |
| SuperSize | 04F5 GetSuperSizerGrowth, 04FA Grow | Tăng dần 5, 8, 12, 18 hoặc 25 đốt |
| FruitBomb | 0AEA EatAllFruitsExcept | Xử lý một lượt vật phẩm trên sân trước khi sinh lại |
| SnailSnake | 05E6 GetSnailSpeedDamp, 05F8 SetSnail | Giữ Slow Time với thời lượng theo cấp |
| ParadiseBonus | 0B32 get_Score, 0B61 AddScore | Thưởng phần trăm điểm theo cấp và số lượt tua đã dùng |
| Pollenator | 0BE2, 0D01 QueueFruit | Sinh 4 đến 8 mồi sau 1 giây |

Crash Helmet và Plasma Ball là hai nâng cấp thêm của Pocket Snake. Cả hai có hiệu ứng riêng, ngoài danh sách 12 giá trị trên. Tần suất xuất hiện, giá, thưởng và cân bằng của phiên bản này được thiết kế cho bàn 23 × 19. Arena vẫn tính điểm mồi theo nhiệm vụ, không áp dụng nâng cấp Rewind cho bot.

## Hiệu ứng và âm thanh

- `GridEventCallback` gọi PlaySound ở 00A1, 0131, 01B0, 0309, 0327 và 04BA. StartRipple ở 016C và PlayVibra ở 0231. [Chi tiết lớp kết xuất](graphics.md) mô tả lưới biến dạng, hạt, bóng và ánh sáng gốc.
- Pocket Snake vẽ sóng tròn giảm dần trong 3 giây tại điểm va chạm, tia sáng và hạt trong 420 ms đầu. Sóng là lớp shader phủ lên cảnh. Game gốc biến dạng UV của ảnh đã vẽ. Vật liệu -11 đến -14 lần lượt là tua ngược, trường nam châm, khiên và tia plasma. Hạt mồi dùng đường cong độ sáng 4u(1−u).
- `AudioPolicy.PlaySong` dừng bản đang phát ở 00A8 rồi phát bản mới ở 00CA. `EatingFruit` có các lệnh PlaySound ở 008B, 0228, 033F, 045B, 051C, 0627, 070E, 07DC, 0980, 0A44, 0B27 và 0BFA. Các mốc này xác nhận sự kiện âm thanh trong bản gốc. Pocket Snake điều khiển các sự kiện bằng hàng đợi riêng.
- [Bảng 59 tệp](../scripts/audio.csv) có ID, tên gốc, tần số, số kênh và thời lượng. [Trình nhập](../scripts/audio.py) kiểm tra mã băm trước khi đọc. 12 bản OGG Vorbis giữ nguyên dữ liệu. 47 XNB SoundEffectReader dùng PCM 16 bit được gỡ vỏ và ghép thành audio.bin. Toàn bộ mẫu được đóng gói, một số biến thể nốt nhạc và âm thanh màn phụ chỉ có trong kho. Không khẳng định mọi mẫu đều phát trong một ván.
- Web dùng Web Audio, Windows và Android giải mã một luồng nhạc bằng stb_vorbis và trộn hiệu ứng bằng SDL. Xem [giấy phép bộ giải mã](../native/third_party/stb_vorbis.txt). Tệp nhạc và hiệu ứng đến từ APK đã cung cấp. Phạm vi kiểm thử là bản cục bộ.
