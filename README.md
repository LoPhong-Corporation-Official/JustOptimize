# Linux Cleanup Tool

Bộ công cụ dọn dẹp và phân tích hệ thống Linux viết bằng **C++20** với giao diện **GTK3 native** (nạp động qua `dlopen`, không cần cài thêm gói `-dev`), sử dụng **bộ icon SVG tùy chỉnh** và hiệu ứng chuyển trang mượt mà bằng `GtkStack`.

## Tính năng chính

- **Giao diện Sidebar + Animation mượt mà**: Chuyển trang `slide-left-right` (220ms) bằng `GtkStack`, hiệu ứng hover/transition CSS, `GtkSpinner` trực tiếp trên header khi quét/dọn, và bộ **15 icon SVG sắc nét**.
- **Dọn dẹp hệ thống**:
  - Thùng rác (`~/.local/share/Trash`), Ảnh thu nhỏ (`~/.cache/thumbnails`), Cache trình duyệt, Cache công cụ lập trình, Cache ứng dụng Flatpak (`~/.var/app/*/cache`), Cache ứng dụng khác (`~/.cache`), `/tmp` của bạn (>24h), Báo cáo lỗi (`/var/crash`), và **Thư mục tùy chỉnh**.
  - Mặc định bật **Xem trước (Dry Run)**, có nút **Hủy** tác vụ và **Xuất báo cáo (.txt)**.
- **Tệp dung lượng lớn**: Quét `$HOME` hoặc thư mục bất kỳ với ngưỡng `≥ 10/50/100/500 MB`, bỏ vào Thùng rác (`gio trash`) hoặc xóa vĩnh viễn.
- **Trùng lặp tệp**: Nhóm theo kích thước → băm mẫu 64 KB → **so sánh từng byte chính xác**, tự gắn nhãn **Giữ lại** cho bản đầu tiên.
- **Hệ thống & Phân tích**: OS, Hostname, Kernel, CPU, Uptime, thanh RAM/Swap, và **Top thư mục chiếm dụng trong `$HOME`**.
- **Trang Giới thiệu (About)**: Hiển thị phiên bản, công nghệ, tính năng an toàn và giấy phép **GPL-3.0**.

## Cách build & chạy

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/cleanup-tool
```

Kiểm tra nhanh bằng dòng lệnh (không xóa tệp):

```bash
./build/cleanup-tool --cli-scan
```

## Đưa mã nguồn lên GitHub

Nếu máy chưa cài `git` / `gh`:

```bash
sudo apt install git gh
gh auth login
```

Sau đó commit và đẩy lên repository mới (GPL-3.0):

```bash
git init
git add .
git commit -m "feat: Linux Cleanup Tool v1.2.0 (C++20, GTK3, SVG UI, GPL-3.0)"
gh repo create linux-cleanup-tool --public --source=. --remote=origin --push
```

## Giấy phép

Dự án này được phát hành theo **GNU General Public License v3.0 (GPL-3.0)**. Xem chi tiết tại tệp [LICENSE](LICENSE).
