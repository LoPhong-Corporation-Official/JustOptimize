# JustOptimize

**JustOptimize** là bộ công cụ dọn dẹp, tối ưu và phân tích hệ thống Linux viết bằng **C++20** với giao diện **GTK3 native** (nạp động qua `dlopen`, không cần cài thêm gói `-dev`), phong cách **tối công nghiệp (Industrial Dark)** kèm chế độ **Light**, bộ icon SVG tùy chỉnh và chuyển trang mượt mà.

## Tính năng chính

- **Dọn dẹp hệ thống**: 3 thẻ KPI (`Ổ đĩa`, `Sẽ giải phóng`, `Điểm sức khỏe /100`), dọn Thùng rác, Thumbnails, Cache trình duyệt, Cache công cụ lập trình, Cache Flatpak, Cache ứng dụng khác, `/tmp` của bạn (>24h), Báo cáo lỗi (`/var/crash`) và **Thư mục tùy chỉnh**. Mặc định bật **Dry Run**, có nút **Hủy** và **Xuất `.txt`**.
- **Tối ưu hệ thống**: Làm mới Font Cache (`fc-cache -f`), sửa `.trashinfo` mồ côi, **Top 10 tiến trình tốn RAM nhất** kèm nút **Đóng** (`SIGTERM`), **Quản lý ứng dụng khởi động** (`~/.config/autostart`), và **Copy 1 chạm** các lệnh `sudo` nâng cao (`drop_caches`, `journalctl --vacuum-time=7d`, `fstrim -av`).
- **Tệp dung lượng lớn**: Quét `$HOME` hoặc thư mục bất kỳ (`≥ 10/50/100/500 MB`), đưa vào Thùng rác (`gio trash`) hoặc xóa vĩnh viễn.
- **Trùng lặp tệp**: Nhóm theo kích thước → băm mẫu 64 KB → so sánh từng byte chính xác, tự giữ lại bản gốc đầu tiên.
- **Hệ thống & Phân tích**: OS, Hostname, Kernel, CPU, Uptime, RAM/Swap, và Top thư mục chiếm dụng trong `$HOME`.
- **Giới thiệu (About)**: Thông tin phiên bản, công nghệ và giấy phép **GNU GPL-3.0**.

## Cài đặt

### Cách 1: Script cài đặt (`install.sh`)
```bash
./install.sh                # Cài cho user hiện tại (~/.local), không cần sudo
./install.sh --uninstall    # Gỡ cài đặt
sudo ./install.sh --system  # Cài toàn hệ thống (/usr/local)
```

### Cách 2: Gói `.deb` (Ubuntu / Debian)
```bash
./packaging/build-deb.sh
sudo dpkg -i dist/justoptimize_2.0.0_amd64.deb
```

### Build & chạy trực tiếp
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/cleanup-tool
```

## Giấy phép

Phát hành theo **GNU General Public License v3.0 (GPL-3.0)**. Xem [LICENSE](LICENSE).
