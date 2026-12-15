# Đồ họa Snake Rewind 1.1.0.1 trên Android

**Kết luận từ phân tích tĩnh.** Màn chơi dùng MonoGame, kết hợp sprite, mặt nạ texture, hình học và nhiều lượt vẽ vào bộ đệm. Đường vẽ tìm thấy tạo quầng sáng bằng cách thu nhỏ ảnh rồi cộng lại, còn sóng va chạm làm lệch tọa độ texture trên lưới. APK cũng chứa shader bloom và biến dạng riêng. Chưa thấy màn chơi nạp hai nhóm shader này.

## Một khung hình được ghép thế nào

`ScreenBuffers` tạo hai `RenderTarget2D`. Các bước cần đọc lại ảnh như tách màu và biến dạng lấy `InBuffer` làm nguồn, ghi vào `OutBuffer`, rồi gọi `Swap` để đổi vai trò hai bộ đệm. [IL, `ScreenBuffers..ctor` 0079 và 009C, `Swap` 0000–001F]

Thứ tự gọi rút gọn trong `MatoPeliScreen.PreDraw` [IL] như sau.

| Vị trí IL | Các lớp theo thứ tự vẽ |
| --- | --- |
| 002E–018B | Nền chuyển màu, vệt đường đi, lưới và vật thể, bóng, LED, khiên, lớp Gameboy |
| 0197–023B | Nam châm và cầu plasma, LCD, hạt ở đuôi, tách RGB, sọc quét, viền, sóng va chạm |
| 0260–039E | Điểm nổi, hạt trái cây và phấn, biến dạng, viền nhỏ, bảng điểm, quầng sáng |
| 0417–047C | Hiệu chỉnh vị trí và tỉ lệ đầu rắn trang trí, vẽ đầu, phần thưởng nếu có, dải quét Rollbar |

`MatoPeliScreen.Draw` đưa ảnh cuối lên màn hình rồi mới vẽ biểu tượng tua ngược. `GridEventCallback` bật và tắt biểu tượng theo `SnakeRewindStart` và `SnakeRewindEnd`. [IL, `Draw` 0028–004D và 018A, `GridEventCallback` 0237–024F, `RewindSpinner.Draw` 0017–0077]

Mỗi màn chọn tổ hợp riêng. `EffectTransition` giảm dần hiệu ứng cũ, đọc `Level.ScreenEffectList` và tăng dần hiệu ứng mới. Ví dụ, `LevelManager.InitLevels` ghép bóng với ánh sáng tại 0034–0047, ghép biến dạng, ánh sáng, sọc quét và tách RGB tại 0D4E–0D6B. Danh sách này điều khiển cường độ. Thứ tự vẽ do `PreDraw` quy định. [IL, `ScreenEffectType`, `Level.SetScreenEffects`, `MatoPeliScreen.EffectTransition` 0010–0198]

## Cách tạo hiệu ứng

- **Sọc và LED.** Cả 14 XNB trong `Graphics/Effects` dùng `Texture2DReader`. Hai mặt nạ scanline 8×8 xen kẽ alpha 255 và 0 theo hàng hoặc cột. LED dùng `LinearWrap`, phủ mặt nạ bằng `AlphaBlend` rồi cộng lớp sáng bằng `Additive`. RGB được vẽ ba lượt với mặt nạ ghi từng kênh và độ lệch riêng. [XNB, `raster_scanline*`, `raster_led*`. IL, `ScreenScanlineRasterEffect.Draw`, `ScreenLEDRasterEffect.Draw`, `ScreenRGBShiftEffect`]
- **Ánh sáng và bóng.** `ScreenLightEffect.Draw` thu nhỏ lần lượt còn ½, ¼, ⅛ mỗi chiều bằng `LinearClamp`, rồi phóng lớp ⅛ và cộng vào ảnh gốc theo cường độ hiện tại. `ScreenShadowEffect.DrawLightMapBuffer` ghi bóng hình học vào kênh alpha, vẽ nguồn sáng theo alpha rồi `Draw` nhân bản đồ sáng với cảnh. [IL, `ScreenLightEffect.Draw` 0037–0280, `ShadowCaster.DrawShadows` 0253, `ScreenShadowEffect`]
- **Va chạm.** Khi nhận `SnakeCrashed` ngoài nhánh vào Paradise, game gọi `StartRipple` tại vị trí va chạm. Biên độ giảm từ 15 về 0 trong 3.000 ms, nhân với `sin(20t)` theo thời gian game tính bằng giây. CPU cập nhật UV hướng xuyên tâm trên lưới 14×22 ô. `BasicEffect` lấy mẫu ảnh qua lưới tam giác có chỉ số. [IL, `MatoPeliScreen.Activate` 02A7–02AB, `GridEventCallback` 013E–016C, `ScreenDistortionEffect` từ `BuildGeometry` đến `ApplyRipple`]
- **Hạt.** Với tuổi tương đối `u = thời gian đã sống / tuổi thọ`, hệ số màu là `4u(1−u)` và hệ số kích thước là `0,75 + 0,25u`. Hạt sáng nhất ở giữa vòng đời. [IL, `ParticleEmitter.Draw` 001E–005F]

## Shader đóng gói và giới hạn bằng chứng

Bảy XNB trong `Shaders` dùng `EffectReader`, chứa MGFX phiên bản 7 với GLSL. Đọc cấu trúc và mã shader cho thấy các nhóm sau [XNB].

| Tên tệp bỏ đuôi XNB | Nội dung xác nhận |
| --- | --- |
| `BloomExtract`, `GaussianBlur`, `BloomCombine` | Tách theo ngưỡng từng kênh, làm mờ 15 mẫu, ghép hai ảnh có chỉnh cường độ và độ bão hòa |
| `Distortion` | Kỹ thuật `Bend` đổi UV theo bình phương khoảng cách tới tâm |
| `reductionEffect`, `resolveShadowsEffect`, `2xMultiBlend` | Giảm theo chiều ngang, dựng bóng và làm mờ 5/9/13 mẫu tùy mức, phối texture ánh sáng với cảnh |

`ScreenShadowEffect_Android.LoadContent` có lệnh nạp ba effect ở hàng cuối. Khi quét các thân hàm trong DLL game, chưa thấy lệnh khởi tạo lớp này. `MatoPeliScreen.Activate` tại 02DB khởi tạo `ScreenShadowEffect`. Không thể suy ra shader thực thi trên GPU chỉ từ tên lớp hoặc tài nguyên. Chưa chạy game, đo hiệu năng hay kiểm chứng hình ảnh trên thiết bị.

## Nguồn đối chiếu

- **[XNB]** Kiểm kê APK của REA `ev_a3fbf83fb7e9b96f3d802ba4147342fbb15fd6d3d094e0b7b4e4260edf5e9e18`. Đọc trực tiếp 21 tệp dưới `assets/Android/Assets/Content/{Graphics/Effects,Shaders}/`. SHA-256 APK `26e5d4fa862fa147b90d87b1538c95f5874ad8c72a85941b841e2e2ce0e7bd94`.
- **[IL]** Bản ghi managed của REA `ev_cd1885953eed1909cf3cd90f491df45ee4e890536749adaadf9bf215bfb096b2`. Đọc IL bằng Mono.Cecil net472 trong SDK 7.0.410 trên `assemblies/com.rumilusdesign.snake.dll` (MVID `d14f6d2d-44ae-462a-aec9-b0300963e536`). Các vị trí là offset thập lục phân trong từng hàm. Đối chiếu định dạng với `MonoGame.Framework.dll`, lớp `Effect` và `Shader`. Các kết luận về lệnh vẽ và dữ liệu shader đến từ bước đọc cục bộ này.
