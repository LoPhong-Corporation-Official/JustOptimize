# Linux Cleanup Tool v2.0

Bộ công cụ dọn dẹp, tối ưu và phân tích hệ thống Linux viết bằng **C++20** với giao diện **GTK3 native** (nạp động qua `dlopen`, không cần cài thêm gói `-dev`), sử dụng **bộ icon SVG tùy chỉnh**, **chuyển đổi theme Dark/Light trực tiếp**, và **animation mượt mà**.

## Tính năng chính

### 1. Dọn dẹp hệ thống
- 3 thẻ KPI trực quan: **Ổ đĩa ($HOME)**, **Sẽ giải phóng**, và **Điểm sức khỏe hệ thống (0–100)**.
- Hạng mục an toàn: Thùng rác, Thumbnails, Cache trình duyệt, Cache công cụ lập trình, Cache Flatpak, Cache ứng dụng khác (`~/.cache`), `/tmp` của bạn (>24h), Báo cáo lỗi (`/var/crash`), và **Thư mục tùy chỉnh**.
- Mặc định bật **Xem trước (Dry Run)**, có nút **Hủy** tác vụ và **Xuất .txt**.

### 2. Tối ưu hệ thống (`Tối ưu`)
- **Làm mới Font Cache** (`fc-cache -f`) và **Sửa tệp `.trashinfo` mồ côi** trong Thùng rác.
- **Top 10 tiến trình tốn RAM nhất** của bạn kèm nút **Đóng** an toàn (`SIGTERM` có xác nhận).
- **Quản lý ứng dụng khởi động cùng hệ thống** (`~/.config/autostart/*.desktop`) — bật/tắt nhanh.
- **Lệnh tối ưu nâng cao (Copy 1 chạm)**: xả page cache RAM, dọn log `journalctl`, và `fstrim -av`.

### 3. Tệp dung lượng lớn
- Quét `$HOME` hoặc thư mục bất kỳ (`≥ 10/50/100/500 MB`), bỏ vào Thùng rác (`gio trash`) hoặc xóa vĩnh viễn.

### 4. Trùng lặp tệp
- Thuật toán 2 bước + **so sánh từng byte chính xác**, tự gắn nhãn **Giữ lại** cho bản đầu tiên.

### 5. Hệ thống & Phân tích
- Thông tin OS, Hostname, Kernel, CPU, Uptime, thanh RAM/Swap, và **Top thư mục chiếm dụng trong `$HOME`**.

### 6. Giao diện kép Dark / Light & Giới thiệu
- Chuyển đổi trực tiếp giữa **Obsidian Dark** và **Frost Light** ngay trên thanh bên (không cần khởi động lại).
- Trang **Giới thiệu (About)** kèm thông tin giấy phép **GNU GPL-3.0**.

## Cách build & chạy

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/cleanup-tool
```

## Giấy phép

Phát hành theo **GNU General Public License v3.0 (GPL-3.0)**. Xem [LICENSE](LICENSE).
