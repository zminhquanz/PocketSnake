# Snake Rewind 1.1.0.1 · Hình ảnh tham khảo cho Pocket Snake

**12 màn dùng chung 5 bộ sprite gameplay.** Mỗi màn phối màu nền, hiệu ứng và đôi khi thêm hình trang trí. Biểu tượng trong cửa hàng, trên bàn và khi kích hoạt có thể đến từ ba atlas khác nhau. Đây là kết quả đọc tĩnh APK và DLL, không chạy game.

## Kiểm kê và cách tra

[Bảng CSV](rea-visuals.csv) có 50 dòng `xnb` đồ họa, 562 dòng `sprite` và 137 dòng `png` thuộc `res/` (kể cả thư viện Android, 3 ảnh splash 480×480). ZIP có 319 mục trực tiếp. Con số 924 trong [ghi chép cũ](rea.md) thuộc phạm vi kiểm kê REA. Trong `assets/Android/Assets/Content/` có 97 XNB và 12 OGG. Đã loại 47 XNB âm thanh khỏi CSV.

- Tất cả XNB có phiên bản 5, không nén ở lớp XNB. 50 tệp đồ họa gồm 40 `XNBm` cờ 0, 3 `XNBw` và 7 `XNBa` cờ 1. Sau chữ ký và byte nền tảng là phiên bản, cờ, độ dài 32 bit little-endian, bảng reader, số tài nguyên dùng chung (0) và chỉ số reader gốc.
- 29 `Texture2DReader` có mã định dạng 0 (RGBA 8 bit/kênh). Từ `0xA7` lần lượt là định dạng, rộng, cao, số mip, số byte mip đầu. Pixel bắt đầu ở `0xBB`. Riêng `white_dxt1` thực tế là RGBA 16×16, 5 mip. Với 5 `SpriteFontReader`, kích thước trong CSV là ảnh chứa glyph. Hai font điểm và hệ số đều 256×256 (`MatoPeliScreen.Activate` 0170/0186).
- 9 `DictionaryReader<String,Rectangle>` có số mục tại `0x188`, mục đầu tại `0x18C`. Mỗi mục gồm chỉ số reader 2, độ dài UTF-8 mã hóa 7 bit, tên và bốn Int32 `x,y,w,h`. Offset CSV tính từ đầu từng XNB đã lấy khỏi ZIP. `width,height` là kích thước ảnh, `entry_offset` trỏ tới đầu mục. Cả 562 vùng đều nằm trong ảnh ghép cùng hậu tố.

| Hậu tố của cặp `Graphics/spritesheet_*` và `spritemap_*` | Pixel | Số mục tương ứng |
|---|---|---|
| game_color, game_gameboy, game_vector | 512×256 | 75, 71, 70 |
| game_monocolor, game_office, game_common | 512×512 | 72, 73, 21 |
| level, mysterybox, ui | 512×512, 1024×512, 1024×1024 | 48, 26, 106 |

## Màn và nền

`MatoPeliScreen.Activate` 019C–0208 ghép tên bộ theo màn rồi nạp thêm `game_common`. Trong `Level.SetContent`, các trường sprite, nền và nhạc được ghi tại 0002/0009/0010. **Cả 12 lần gọi đều truyền nền null.** `shang_background1` tại 0D77 trỏ tới nhạc OGG. Ảnh nền xanh xám có vòng tròn 800×480 ở `Template/Graphics/background` có đường nạp và vẽ riêng (`BackgroundScreen.Activate` 0042, `Draw` 00F6). Chưa thấy lệnh tạo trực tiếp lớp này trong DLL.

Các hàng theo thứ tự `LevelManager.InitLevels`. Tên rút từ khóa `String_*`. Hai offset là lời gọi `SetScreenEffects` và `SetContent`. Cột hiệu ứng mô tả cấu hình, thứ tự vẽ xem [graphics.md](graphics.md).

| Màn | Bộ game | Hiệu ứng | Hình thêm, lớp | IL |
|---|---|---|---|---|
| DarkAges | color | Bóng, sáng | — | 0047 / 0058 |
| BlueLed | color | LED, sáng | — | 01DE / 01EF |
| GreenMonitor | monocolor | Sọc, biến dạng, sáng, viền | grid 120×200 · 1 | 037B / 038C |
| Gameboy | gameboy | Gameboy raster, sáng, viền | — | 0567 / 0578 |
| ComputerSpace | color | Viền | basicbytes 242×10 · 1 | 0745 / 0756 |
| RedLed | monocolor | LED, viền | — | 0B89 / 0B9A |
| CathodRayTube | color | Biến dạng, sáng, sọc, lệch RGB | — | 0D6B / 0D7C |
| AmberMonitor | monocolor | Sọc, sáng, viền, dải quét | reflection 133×200 · 2 | 1024 / 1035 |
| StarDust | color | Sáng | moon 100×100 · 1 | 1211 / 1237 |
| 6110Classic | monocolor | LCD, viền | — | 1691 / 16A2 |
| RumilusOffice | office | Giữ mặc định của `Level..ctor` 0222–0228 | stationary 311×154 · 2 | — / 1A9F |
| RattleZone | vector | Sáng | — | 1C81 / 1C92 |

`EffectTransition` 0193–0198 tăng hiệu ứng trong 3.000 ms, 021E–0254 chuyển màu lưới và ba màu nền trên/giữa/dưới trong 2.000 ms. `Activate` 0E45–0E5A tra hình thêm. `PreDraw` vẽ nền chuyển màu 0059, lớp 1 tại 00EE trước lưới 0129, lớp 2 tại 0349 sau hạt và trước điểm 038D. Quan sát pixel cho thấy Office dùng nét chì, bút và tẩy, Vector dùng đường viền mảnh, Gameboy dùng góc bo và tường sọc chéo.

## Sprite và phản hồi giao diện

- **Thân rắn.** `Snake.InitLookupTables` 0031–04E3 tra 29 hình thân và 4 hình cho mỗi hướng thẳng/trái/phải, đều 32×32. `GetSnakeRectangle` 003C–00A3 chuyển tỷ lệ thành chỉ số 0–32 rồi chọn theo hướng. Đây là các mức hình dạng, không suy ra tốc độ khung hình.
- **Vật phẩm.** `Fruits.CreateFruitObject` 0044 rẽ nhánh theo `FruitType − 1`. Mỗi bộ có 12 hình 32×32. Bảng ghi hậu tố `fruit_*` và offset `ldstr`. Lệnh ghi `SourceRectangle` cách đó 0xA byte. Luật chơi xem [effects.md](effects.md).

| Loại | Hình · IL | Loại | Hình · IL |
|---|---|---|---|
| Point | cross · 0085 | FruitMagnet | magnet · 014D |
| MultiPoint | multipoint · 00FB | SuperSize | supersizer · 0187 |
| ScoreMultiplier | x · 00C0 | FruitBomb | smartbomb · 0273 |
| HeadStartBox | pointcube · 024D | SnailSnake | snail · 01AD |
| MysteryBox | square · 01EE | ParadiseBonus | paradisebonus · 02AA |
| TrailBlazer | trailblazer · 0214 | Pollenator | pollenator · 02D6 |

- **Cửa hàng và HUD.** `ui` có 57 hình 90×64. Nam châm nổi có quầng xanh `fruitmagnet_ui` ở (566,0), mục 0x407, được tham chiếu tại `StashManager.InitStash` 002A. Trên bàn `game_color`, nam châm chữ U đỏ trắng ở (171,11), mục 0x238. `RewindUIScreen.Activate` 02A5 chọn tim `rewindheart_ui`. Khi tua, `MatoPeliScreen.Activate` 0C62–0C8F cấp atlas chung cho vòng tua 100×100 và nút dừng 64×64 (`RewindSpinner..ctor` 0054, `PauseButton..ctor` 00D5).
- **Mở khóa và quà.** Atlas `level` có 12 ảnh xem trước 96×96 cùng hai hình mặc định/làm tối. `UILevelButton..ctor` 01E8–0304 chọn lớp tối, khóa và nút chơi. `Unlock` 0022–0081 ghép 31 khung khóa 45×55. `MysteryBoxAward.LoadContent` 0002–006C và `Update` 0201/0217 tham chiếu atlas có 23 khung 120×120, hai nửa hộp và quầng 96×96.

## Hạt và shader

Ba emitter dùng cùng ảnh trắng đặc `Graphics/Particles/4x4pixel`. Các khoảng tốc độ ban đầu và tuổi thọ dưới đây lấy từ `InitializeConstants` 000C–0048 của từng lớp, trước khi cập nhật chuyển động. `ParticleEmitter.Update` 0009 dùng giây.

| Lớp | Tốc độ / tuổi thọ | Điểm phát trong MatoPeliScreen | PreDraw |
|---|---|---|---|
| FruitBreakParticleEmitter | 70–80 / 0,5–1,5 s | EatingFruit 016C–0178 yêu cầu 4 hạt ở nhánh Point | 0299 |
| SnakeTailParticleEmitter | 0–3 / 5–20 s | Update 01FA–01FF bám đuôi, GridEventCallback 00F0–0102 đặt 16 hạt/s khi bật | 01FB |
| PollenatorParticleEmitter | 300–400 / 2 s | EatingFruit 0CAB–0CB8 yêu cầu 30 hạt ngoài hai đợt vỡ 0C22/0C39 | 02A6 |

Chỉ StarDust gọi `SetParticleEffects` trong `InitLevels` 1217–1226. Mảng hai phần tử ghi 1 (FruitBreak) vào ô đầu, ô còn lại mặc định 0 (SnakeTrail). `EnableParticleEffects` 0030–0035 kiểm tra 0 để bật vệt đuôi. Các đợt vỡ gọi trực tiếp khi ăn. Số hạt thực phát còn tùy số hạt rảnh.

Bảy `EffectReader` có độ dài tại 0x89 và `MGFX 07 00` tại 0x8D, chứa GLSL. `ScreenShadowEffect_Android.LoadContent` 0007/0012/001D gọi nạp `resolveShadowsEffect`, `reductionEffect`, `2xMultiBlend`. `MatoPeliScreen.Activate` 02DB tạo `ScreenShadowEffect`. Quét IL không thấy khởi tạo trực tiếp biến thể Android hay chuỗi nạp `BloomExtract`, `GaussianBlur`, `BloomCombine`, `Distortion`. Không thể xác nhận shader thực chạy, thời gian hiển thị hay bố cục trên thiết bị từ dữ liệu tĩnh.

## Áp dụng cho Pocket Snake 1.5

| Quan sát từ Snake Rewind | Triển khai trong Pocket Snake |
|---|---|
| `AudioSettingsUIScreen` tách điều khiển nhạc và âm thanh. Các khóa `sounds_music_on_ui`, `sounds_effects_on_ui` nằm trong spritemap UI. | [Popup](../core/popup.hpp) thêm hai thanh âm lượng, danh sách 12 bài và nút chọn góc nhìn. |
| Mỗi màn kết hợp nhiều lớp màu nền, lưới và hiệu ứng. | [GLSL](../web/scene.frag) và [WGSL](../web/scene.wgsl) dùng ba tông nền, LCD cho Pillars, dải quét cho Fortress và LED cho Circuit. |
| Ảnh vật phẩm trong cửa hàng có quầng, khóa mở theo chuỗi khung hình. | [Atlas](../scripts/art.mjs) có dải ảnh ổ khóa và quầng xoay. [Giao diện](../core/paint.hpp) dùng các dải này khi mở bản đồ và xem vật phẩm. |
| StarDust, Pollenator và đuôi rắn có hạt riêng. | [Lõi game](../core/game.cpp) phát 30 hạt cho Pollenator và vệt đuôi khoảng 16 hạt/giây ở Star Voyage hoặc Lunar Base. Thời gian tồn tại được rút ngắn cho sân nhỏ. |
| Rắn gốc dùng nhiều vùng ảnh 32×32. | [Skin](../core/solids.hpp) ở bản 1.5.1 dùng [sprite 16 × 16](../scripts/skins.mjs) trong chế độ 2D. 3D dùng phép chiếu trực giao, tính pháp tuyến và ánh sáng trên từng đốt. |

Các hiệu ứng được viết lại cho Pocket Snake. Số màn, skin và tùy chọn 3D thuộc thiết kế riêng của dự án.

## Cập nhật 1.6

Các ô `level_dark`, `level_blueled`, `level_amber`, `level_vector`, `level_classic`, `level_playboy` và `level_stardust` trong atlas level là mẫu tham khảo cho bảy map ở chế độ 3D. Các ảnh `snake_left_*` và `snake_right_*` trong bộ game_gameboy có góc cong, trong khi bộ game_vector dùng nét viền. Pocket Snake dùng shader riêng, tham chiếu hình dáng và cách phối màu của các bộ này. Xem [bảng đối chiếu map](../README.md#map-ở-chế-độ-3d).

[Đường đi](../core/track.hpp) giữ một ô riêng cho mỗi góc, với hướng vào, hướng ra và khoảng cách đến đầu. Shader lấy mẫu hoa văn trên cung 90° thay cho việc đặt hai sprite thẳng chồng lên nhau. Di chuyển, va chạm và điểm vẫn tính theo lưới của Pocket Snake.

## Bằng chứng

APK và DLL khớp SHA-256 trong [rea.md](rea.md). Đã kiểm tra lại DLL trong ZIP với `.work/com.rumilusdesign.snake.dll`, MVID `d14f6d2d-44ae-462a-aec9-b0300963e536`. Offset IL là số hex tương đối trong hàm. REA đọc metadata, chuỗi và cạnh gọi. Mono.Cecil đối chiếu toán hạng, nhánh và hằng số. Kích thước, màu và vùng cắt lấy trực tiếp từ APK.

| REA | Evidence ID |
|---|---|
| inspect_managed_artifact | `ev_cd1885953eed1909cf3cd90f491df45ee4e890536749adaadf9bf215bfb096b2` |
| inspect_managed_members · 30 kiểu khớp, 380 hàm, 4.485 cạnh gọi | `ev_419a168669df745420d7222385e46c61c42ae21e4f539b0d493400d2da67344c` |
| inspect_analysis_view · 287 chuỗi | `ev_7f0b58a6d3908328310c367529c9c0422081ff8c6cfdad228ff77ede5d9f0442` |
| EatingFruit và PreDraw | `ev_f3f943987dcf297cd85a81892a11134a68c92ce5afad1652c9c4c5b98b00dc12` |
| InitLevels · hai trang | `ev_43468ed6b3ab39c506f46cce04d8220391e1671524aac3e2d4bb508e2a3464c2` và `ev_6ce0efeab1898dfdfd834d24104e83500ff71165c376c497768c430914986cc1` |
| Màn hình âm thanh, Level và ScreenEffectType | `ev_b8ee03907351729cc301735c1936b00a50113c5bd2bdef0186b413a8b4142054` |
| Nạp shader | `ev_11244b99ac949a5e7b069990cfecd9d7c39f7c62c1b9b0863197393348ad3183` |
