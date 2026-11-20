# Quy ước làm việc của nhóm

Đặc tả đầy đủ (ai làm gì, deadline, checklist) nằm trong `docs/DacTa_PhanCong_BTL_CO3009.pdf`.

## Tìm việc của mình

```
grep -rn "TODO(B)" Core/Src      # đổi B thành A / C
```
Mỗi `TODO(X)` có sẵn gợi ý thuật toán. **Không sửa file `.h`** (đó là hợp đồng giữa 3 người).
Muốn đổi API thì nhắn A trước (A giữ các file .h).

## Kiểm tra trước khi push

```
cd tests && make test-B          # phần của mình phải PASS hết
```
Không có gcc trên máy thì cứ push lên nhánh của mình: GitHub Actions chạy test và báo ✅ / ❌.

## Nhánh và commit

- `main`: chỉ merge bản đã chạy trên board. `dev`: nhánh tích hợp.
- Mỗi người làm trên `feature/<tên-việc>`, ví dụ `feature/button`, rồi mở Pull Request vào `dev`.
- **Commit bằng tài khoản GitHub của chính mình** (điểm đóng góp chấm theo lịch sử commit).
- Mỗi commit một thay đổi có nghĩa, message dạng `module: việc đã làm`, ví dụ
  `button: debounce 3 samples`, `lcd: diff-only print_line`.
- Tên file chữ thường, nối bằng `_`. Tên hàm `<module>_<action>()`.

## Luật kiến trúc (bị chấm 10%)

- Chỉ `button.c`, `traffic_light.c`, `led.c`, `lcd.c`, `dht20.c`, `debug_log.c` (và `main.c`) được gọi `HAL_*`.
- `fsm_*.c`, `lights.c`, `display.c`, `app.c`, `scheduler.c` **không** gọi `HAL_*`.
- Không `HAL_Delay` sau khi scheduler chạy (chỉ được dùng trong `lcd_init` / `dht20_init`).
