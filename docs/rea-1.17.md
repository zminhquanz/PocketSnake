# Rewind 1.17 — Thời hạn vật phẩm và tốc độ

Đã kiểm tra tĩnh assembly com.rumilusdesign.snake.dll của Snake Rewind 1.1.0.1 bằng REA và đối chiếu các phép tính trong IL bằng Mono.Cecil. Bản tham chiếu có SHA-256 b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c. Mã bằng chứng REA là ev_96ac1d87bf87418c211c10d8acd2fab2548a64a90eb7a51da266b93c6eb12824. Phạm vi tra cứu gồm 2.827 lượt truy cập trường trong Snake, Fruits, FruitObject, MatoGrid, Phaser và MatoPeliScreen.

## Cảnh báo sắp hết hạn

FruitObject.Update (IL 0000–0036) trừ thời gian đã trôi và giới hạn số mili giây còn lại. Tại 003B–007F, nếu còn tối đa 3.000 ms, độ đục bằng 0,3 + 0,7 × (số ms còn lại chia lấy dư cho 1.000) / 1.000. Fruits.Update kiểm tra thời gian bằng 0 tại 0021–0029 và phát sự kiện hết hạn tại 0083–0092.

Pocket Snake áp dụng cùng công thức cho biểu tượng, vòng sáng và quầng sáng ở cả hai góc nhìn. Độ đục giảm dần rồi trở lại gần 100% mỗi giây. Hình còn nhìn thấy được ở mức 30%. Thời gian tính theo từng vật phẩm trên bàn, bao gồm hai Slow Time có hạn trong Paradise. Khi đã nhặt, hiệu ứng có luật riêng. Hệ số điểm vẫn kéo dài đến hết ván.

## Tốc độ

Snake.Update (IL 002B–007C) dùng chênh lệch chiều dài để điều khiển đuôi. Đoạn 009E–010E giảm khoảng thời gian giữa các bước theo thời gian chơi, nhân 0,999 mỗi 250 ms. Trong các đường ghi vào _updateIntervalFloat đã kiểm tra, không thấy tăng trực tiếp tốc độ đầu khi ăn mồi. Các đường ghi còn lại nằm ở khởi tạo, đọc dữ liệu, SlowDown, StopRewind và SnakeInParadise.

Pocket Snake giữ cách tăng tốc theo thời gian và bổ sung quy tắc tăng theo chiều dài để đáp ứng yêu cầu. Mỗi ô thân hoàn chỉnh vượt kỷ lục hiện tại giảm 1% khoảng thời gian cơ sở. Mốc ban đầu là 10. Tăng chiều dài mục tiêu chưa làm thay đổi tốc độ cho tới khi đuôi thực sự giãn ra. Super Size cũng áp dụng quy tắc này. Kỷ lục được đặt lại khi vào Paradise hoặc bắt đầu ván mới. Việc tua và thu ngắn thân trong Trail giữ kỷ lục. Giới hạn thời gian bước thông thường là 90 ms. Các hiệu ứng làm chậm vẫn có thể kéo dài bước.

## Kiểm tra

- tests/power-logic.mjs kiểm tra độ đục từng lớp, hai hạn lệch nhau 500 ms, tạm dừng, vật phẩm không có hạn, Paradise, lần tăng tốc đầu tiên, mọc lại sau tua và hành trình 340 bước với giới hạn tốc độ.
- Trên Web offline, dùng seed 17 ở cả WebGL 2 và WebGPU, trong 2D và 3D. Tại 24 giây, độ đục hai vật phẩm lần lượt là 30% và 100%. Tại 24,5 giây là 65% và 30%. Hai vật phẩm rời bàn lần lượt lúc 27 và 27,5 giây. Các số này được đo trên lệnh vẽ của Pocket Snake.
