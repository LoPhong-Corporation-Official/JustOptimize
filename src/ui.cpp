#include "ui.hpp"

#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unistd.h>

namespace fs = std::filesystem;

namespace cleanup {
namespace {

constexpr const char* kAppVersion = "1.2.0";

struct IdleTask {
    std::function<void()> fn;
};

int run_idle_task(void* data) {
    std::unique_ptr<IdleTask> task(static_cast<IdleTask*>(data));
    if (task && task->fn) {
        task->fn();
    }
    return 0;
}

std::string timestamp_now() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf {};
    ::localtime_r(&t, &tm_buf);
    char buf[16];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", &tm_buf);
    return std::string(buf);
}

std::string svg_for_category(const std::string& id) {
    if (id == "trash") return "trash.svg";
    if (id == "thumbnails") return "image.svg";
    if (id == "browsers") return "globe.svg";
    if (id == "dev_caches") return "code.svg";
    if (id == "flatpak_cache") return "package.svg";
    if (id == "tmp_files") return "clock.svg";
    if (id == "crash_reports") return "warning.svg";
    return "folder.svg";
}

const char* kAppCss = R"CSS(
window, .app-bg {
    background-color: #0f131b;
    color: #e6ebf5;
    font-family: "Inter", "Ubuntu", "Noto Sans", sans-serif;
}

headerbar {
    background: #141923;
    border-bottom: 1px solid #232b3d;
    color: #e6ebf5;
    padding: 3px 10px;
    min-height: 44px;
}

headerbar .title {
    font-weight: 700;
    font-size: 13.5px;
    color: #f3f6fc;
}

headerbar .subtitle {
    font-size: 10.5px;
    color: #7d8ba6;
}

headerbar button.titlebutton {
    background: transparent;
    border: none;
    border-radius: 999px;
    padding: 4px;
    min-width: 24px;
    min-height: 24px;
    color: #dbe3f2;
    box-shadow: none;
    transition: all 150ms ease;
}

headerbar button.titlebutton:hover {
    background: #273044;
}

headerbar button.titlebutton.close:hover {
    background: #ef4444;
    color: #ffffff;
}

/* Sidebar Navigation */
.sidebar {
    background-color: #131822;
    border-right: 1px solid #202838;
    padding: 10px 8px;
}

.brand-box {
    padding: 6px 8px 12px 8px;
    border-bottom: 1px solid #1e2636;
    margin-bottom: 6px;
}

.brand-name {
    font-size: 13px;
    font-weight: 800;
    color: #f8fafc;
}

.brand-ver {
    font-size: 10px;
    color: #5eead4;
    font-weight: 600;
}

button.nav-btn {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 9px;
    padding: 8px 10px;
    color: #93a2be;
    font-weight: 600;
    font-size: 12px;
    box-shadow: none;
    text-shadow: none;
    transition: all 180ms cubic-bezier(0.2, 0.8, 0.2, 1);
}

button.nav-btn:hover {
    background: #1b2232;
    color: #e6ebf5;
}

button.nav-btn.nav-active {
    background: linear-gradient(90deg, rgba(20, 184, 166, 0.20), rgba(14, 165, 233, 0.12));
    border-color: rgba(45, 212, 191, 0.35);
    color: #5eead4;
}

.sidebar-footer {
    border-top: 1px solid #1e2636;
    padding: 8px 6px 2px 6px;
}

.gpl-pill {
    font-size: 10px;
    font-weight: 700;
    color: #4ade80;
    background-color: rgba(34, 197, 94, 0.12);
    border: 1px solid rgba(34, 197, 94, 0.3);
    border-radius: 999px;
    padding: 2px 8px;
}

/* Cards */
.card {
    background-color: #161c28;
    border: 1px solid #242e42;
    border-radius: 12px;
    padding: 10px 14px;
    transition: border-color 180ms ease;
}

.card:hover {
    border-color: #2f3d57;
}

.about-hero {
    background: linear-gradient(135deg, #162032, #14262b);
    border: 1px solid #293a4d;
    border-radius: 14px;
    padding: 20px 24px;
}

.about-title {
    font-size: 20px;
    font-weight: 800;
    color: #f8fafc;
}

.about-sub {
    font-size: 12px;
    color: #9fb0cc;
}

.chip {
    background-color: #1d2638;
    border: 1px solid #2d3a54;
    border-radius: 999px;
    padding: 3px 10px;
    font-size: 11px;
    font-weight: 600;
    color: #cbd5e1;
}

.metric-title {
    font-size: 10px;
    font-weight: 700;
    color: #7d8ba6;
    letter-spacing: 0.5px;
}

.metric-value {
    font-size: 22px;
    font-weight: 800;
    color: #5eead4;
}

.metric-value-warn {
    font-size: 14.5px;
    font-weight: 700;
    color: #f1f5f9;
}

.muted {
    font-size: 11px;
    color: #7d8ba6;
}

.section-title {
    font-size: 12.5px;
    font-weight: 700;
    color: #dbe3f2;
}

.kv-key {
    font-size: 11.5px;
    color: #8291ad;
    font-weight: 600;
}

.kv-val {
    font-size: 12px;
    color: #f1f5f9;
    font-weight: 600;
}

/* Lists */
list {
    background-color: #161c28;
    border: 1px solid #242e42;
    border-radius: 10px;
}

list row {
    background-color: transparent;
    border-bottom: 1px solid #1e2636;
    padding: 0;
    transition: background-color 140ms ease;
}

list row:last-child {
    border-bottom: none;
}

list row:hover {
    background-color: #1d2536;
}

.dup-header {
    background-color: #121824;
    border-top: 1px solid #242e42;
    border-bottom: 1px solid #242e42;
    padding: 4px 12px;
}

.dup-header-label {
    font-size: 11px;
    font-weight: 700;
    color: #93c5fd;
}

.cat-name {
    font-size: 12px;
    font-weight: 600;
    color: #f1f5f9;
}

.cat-desc {
    font-size: 10.5px;
    color: #7d8ba6;
}

.cat-size {
    font-size: 12px;
    font-weight: 700;
    color: #5eead4;
}

.cat-count {
    font-size: 10px;
    color: #6b7894;
}

.badge-risky {
    background-color: rgba(245, 158, 11, 0.14);
    color: #fbbf24;
    border: 1px solid rgba(245, 158, 11, 0.35);
    border-radius: 6px;
    padding: 1px 6px;
    font-size: 9.5px;
    font-weight: 700;
}

.badge-keep {
    background-color: rgba(34, 197, 94, 0.14);
    color: #4ade80;
    border: 1px solid rgba(34, 197, 94, 0.35);
    border-radius: 6px;
    padding: 1px 6px;
    font-size: 9.5px;
    font-weight: 700;
}

/* Buttons */
button {
    border-radius: 8px;
    padding: 5px 12px;
    font-weight: 600;
    font-size: 11.5px;
    border: 1px solid #2b354b;
    background: #1d2434;
    color: #e6ebf5;
    box-shadow: none;
    text-shadow: none;
    transition: all 160ms cubic-bezier(0.2, 0.8, 0.2, 1);
}

button:hover {
    background: #273147;
    border-color: #3a4763;
}

button:active {
    background: #151b28;
}

button:disabled {
    opacity: 0.42;
}

button.primary-btn {
    background: linear-gradient(135deg, #0284c7, #0ea5e9);
    border-color: #38bdf8;
    color: #ffffff;
}

button.primary-btn:hover {
    background: linear-gradient(135deg, #0369a1, #0284c7);
}

button.danger-btn {
    background: linear-gradient(135deg, #0d9488, #14b8a6);
    border-color: #2dd4bf;
    color: #05201c;
}

button.danger-btn:hover {
    background: linear-gradient(135deg, #0f766e, #0d9488);
    color: #ffffff;
}

button.red-btn {
    background: #7f1d1d;
    border-color: #ef4444;
    color: #fecaca;
}

button.red-btn:hover {
    background: #dc2626;
    color: #ffffff;
}

button.ghost-btn {
    background: transparent;
    border-color: #283247;
    color: #9aa8c4;
    padding: 3px 9px;
    font-size: 11px;
}

button.ghost-btn:hover {
    background: #1f2738;
    color: #f8fafc;
}

/* Progress Bars */
progressbar trough {
    background-color: #0d1118;
    border: 1px solid #222b3d;
    border-radius: 999px;
    min-height: 8px;
}

progressbar progress {
    background: linear-gradient(90deg, #0ea5e9, #14b8a6);
    border-radius: 999px;
    min-height: 8px;
    transition: all 240ms cubic-bezier(0.2, 0.8, 0.2, 1);
}

progressbar.disk-bar progress {
    background: linear-gradient(90deg, #38bdf8, #6366f1);
}

progressbar.disk-bar-high progress {
    background: linear-gradient(90deg, #f59e0b, #ef4444);
}

spinner {
    color: #5eead4;
}

/* Logs */
textview, textview text {
    background-color: #0c1017;
    color: #aebcd6;
    font-family: "JetBrains Mono", "Ubuntu Mono", monospace;
    font-size: 10.5px;
}

scrolledwindow.log-wrap {
    border: 1px solid #242e42;
    border-radius: 10px;
    background-color: #0c1017;
}

checkbutton {
    color: #d6deed;
    font-size: 11.5px;
}

checkbutton check {
    background-color: #0f131b;
    border: 1px solid #394661;
    border-radius: 5px;
    transition: all 140ms ease;
}

checkbutton check:checked {
    background-color: #14b8a6;
    border-color: #2dd4bf;
    color: #05201c;
}
)CSS";

std::uint64_t threshold_from_combo(int idx) {
    switch (idx) {
        case 0: return 10ULL * 1024 * 1024;
        case 1: return 50ULL * 1024 * 1024;
        case 2: return 100ULL * 1024 * 1024;
        case 3: return 500ULL * 1024 * 1024;
        default: return 50ULL * 1024 * 1024;
    }
}

std::uint64_t dup_min_from_combo(int idx) {
    switch (idx) {
        case 0: return 1024ULL;
        case 1: return 100ULL * 1024;
        case 2: return 1024ULL * 1024;
        case 3: return 10ULL * 1024 * 1024;
        default: return 100ULL * 1024;
    }
}

} // namespace

MainWindow::MainWindow() = default;

MainWindow::~MainWindow() {
    alive_.store(false);
    cancel_flag_.store(true);
    if (worker_.joinable()) {
        worker_.join();
    }
}

fs::path MainWindow::resolve_assets_dir() const {
    char buf[4096] = {};
    ssize_t len = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    std::error_code ec;
    if (len > 0) {
        fs::path exe_dir = fs::path(std::string(buf, static_cast<std::size_t>(len))).parent_path();
        if (fs::is_directory(exe_dir / "assets/icons", ec)) return exe_dir / "assets/icons";
        if (fs::is_directory(exe_dir.parent_path() / "assets/icons", ec)) return exe_dir.parent_path() / "assets/icons";
    }
    if (fs::is_directory("assets/icons", ec)) return fs::path("assets/icons");
    return fs::path("assets/icons");
}

void* MainWindow::make_svg_image(const std::string& filename, int size) const {
    fs::path p = assets_dir_ / filename;
    void* pixbuf = gtk_.gdk_pixbuf_new_from_file_at_scale(p.c_str(), size, size, 1, nullptr);
    if (pixbuf) {
        void* img = gtk_.gtk_image_new_from_pixbuf(pixbuf);
        gtk_.g_object_unref(pixbuf);
        return img;
    }
    return gtk_.gtk_image_new_from_icon_name("applications-utilities", gtkdyn::GTK_ICON_SIZE_BUTTON);
}

void* MainWindow::make_nav_button(
    const std::string& page_name,
    const std::string& label,
    const std::string& svg_file) {
    void* btn = gtk_.gtk_button_new();
    gtk_.add_class(btn, "nav-btn");

    void* box = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 9);
    void* icon = make_svg_image(svg_file, 18);
    void* lbl = gtk_.gtk_label_new(label.c_str());
    gtk_.gtk_label_set_xalign(lbl, 0.0f);
    gtk_.gtk_box_pack_start(box, icon, 0, 0, 0);
    gtk_.gtk_box_pack_start(box, lbl, 1, 1, 0);
    gtk_.gtk_container_add(btn, box);

    auto ctx = std::make_unique<NavButtonCtx>(NavButtonCtx{this, page_name, btn});
    gtk_.connect(btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_nav_clicked), ctx.get());
    nav_ctxs_.push_back(std::move(ctx));
    return btn;
}

void MainWindow::switch_page(const std::string& page_name) {
    gtk_.gtk_stack_set_visible_child_name(stack_, page_name.c_str());
    for (const auto& ctx : nav_ctxs_) {
        if (ctx->page_name == page_name) {
            gtk_.add_class(ctx->button, "nav-active");
        } else {
            gtk_.remove_class(ctx->button, "nav-active");
        }
    }
    if (page_name == "sysinfo") {
        update_sysinfo_card();
    }
}

void MainWindow::post_to_ui(std::function<void()> fn) {
    if (!alive_.load()) return;
    auto* task = new IdleTask{[this, f = std::move(fn)]() {
        if (alive_.load()) {
            f();
        }
    }};
    gtk_.g_idle_add(run_idle_task, task);
}

int MainWindow::run(int argc, char** argv) {
    std::string err;
    if (!gtk_.load(err)) {
        std::cerr << "Lỗi: " << err << "\n";
        return 1;
    }

    gtk_.gtk_init(&argc, &argv);
    assets_dir_ = resolve_assets_dir();
    categories_ = create_default_categories();
    large_scan_root_ = get_home_dir();
    fs::path dl = get_home_dir() / "Downloads";
    std::error_code ec;
    dup_scan_root_ = fs::is_directory(dl, ec) ? dl : get_home_dir();

    apply_css();
    build_ui();
    update_disk_card();
    update_sysinfo_card();
    update_summary();
    append_log("Sẵn sàng. Đã nạp " + std::to_string(categories_.size()) + " hạng mục.");

    gtk_.gtk_widget_show_all(window_);
    gtk_.gtk_widget_set_sensitive(cancel_btn_, 0);
    gtk_.gtk_widget_hide(global_spinner_);
    switch_page("cleanup");

    post_to_ui([this]() { start_scan(); });

    gtk_.gtk_main();
    alive_.store(false);
    cancel_flag_.store(true);
    if (worker_.joinable()) {
        worker_.join();
    }
    return 0;
}

void MainWindow::apply_css() {
    void* provider = gtk_.gtk_css_provider_new();
    gtk_.gtk_css_provider_load_from_data(provider, kAppCss, -1, nullptr);
    void* screen = gtk_.gdk_screen_get_default();
    if (screen) {
        gtk_.gtk_style_context_add_provider_for_screen(
            screen, provider, gtkdyn::GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }
    gtk_.g_object_unref(provider);
}

void MainWindow::clear_listbox(void* listbox) {
    while (void* row = gtk_.gtk_list_box_get_row_at_index(listbox, 0)) {
        gtk_.gtk_container_remove(listbox, row);
    }
}

void MainWindow::build_ui() {
    window_ = gtk_.gtk_window_new(gtkdyn::GTK_WINDOW_TOPLEVEL);
    gtk_.gtk_window_set_title(window_, "Linux Cleanup Tool");
    gtk_.gtk_window_set_default_size(window_, 960, 620);
    gtk_.gtk_window_set_resizable(window_, 1);
    gtk_.gtk_window_set_position(window_, 1);
    gtk_.add_class(window_, "app-bg");
    gtk_.connect(window_, "destroy", reinterpret_cast<gtkdyn::GCallback>(on_destroy), this);

    fs::path logo_path = assets_dir_ / "logo.svg";
    if (void* icon_pix = gtk_.gdk_pixbuf_new_from_file_at_scale(logo_path.c_str(), 48, 48, 1, nullptr)) {
        gtk_.gtk_window_set_icon(window_, icon_pix);
        gtk_.g_object_unref(icon_pix);
    }

    // HeaderBar
    void* header = gtk_.gtk_header_bar_new();
    gtk_.gtk_header_bar_set_show_close_button(header, 1);
    gtk_.gtk_header_bar_set_decoration_layout(header, ":minimize,maximize,close");
    gtk_.gtk_header_bar_set_title(header, "Linux Cleanup Tool");
    gtk_.gtk_header_bar_set_subtitle(header, "C++20 • GTK3 • GPL-3.0");

    global_spinner_ = gtk_.gtk_spinner_new();
    gtk_.gtk_widget_set_margin_end(global_spinner_, 6);
    gtk_.gtk_header_bar_pack_end(header, global_spinner_);

    cancel_btn_ = gtk_.gtk_button_new_with_label("Hủy");
    gtk_.add_class(cancel_btn_, "ghost-btn");
    gtk_.connect(cancel_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_cancel_clicked), this);
    gtk_.gtk_header_bar_pack_end(header, cancel_btn_);

    add_folder_btn_ = gtk_.gtk_button_new_with_label("+ Thư mục");
    gtk_.add_class(add_folder_btn_, "ghost-btn");
    gtk_.gtk_widget_set_tooltip_text(add_folder_btn_, "Thêm thư mục tùy chỉnh để quét tệp tạm");
    gtk_.connect(add_folder_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_add_folder_clicked), this);
    gtk_.gtk_header_bar_pack_end(header, add_folder_btn_);

    gtk_.gtk_window_set_titlebar(window_, header);

    // Main horizontal layout: Sidebar + Animated GtkStack
    void* shell = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_.gtk_container_add(window_, shell);

    void* sidebar = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 4);
    gtk_.add_class(sidebar, "sidebar");
    gtk_.gtk_widget_set_size_request(sidebar, 178, -1);
    gtk_.gtk_box_pack_start(shell, sidebar, 0, 0, 0);

    // Brand header inside sidebar
    void* brand = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 9);
    gtk_.add_class(brand, "brand-box");
    gtk_.gtk_box_pack_start(brand, make_svg_image("logo.svg", 30), 0, 0, 0);
    void* brand_txt = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
    void* bn = gtk_.gtk_label_new("Cleanup Tool");
    gtk_.gtk_label_set_xalign(bn, 0.0f);
    gtk_.add_class(bn, "brand-name");
    void* bv = gtk_.gtk_label_new((std::string("v") + kAppVersion).c_str());
    gtk_.gtk_label_set_xalign(bv, 0.0f);
    gtk_.add_class(bv, "brand-ver");
    gtk_.gtk_box_pack_start(brand_txt, bn, 0, 0, 0);
    gtk_.gtk_box_pack_start(brand_txt, bv, 0, 0, 0);
    gtk_.gtk_box_pack_start(brand, brand_txt, 1, 1, 0);
    gtk_.gtk_box_pack_start(sidebar, brand, 0, 0, 0);

    // Navigation buttons
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("cleanup", "Dọn dẹp", "broom.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("large", "Tệp lớn", "hard-drive.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("dups", "Trùng lặp", "copy.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("sysinfo", "Hệ thống", "cpu.svg"), 0, 0, 0);

    void* spacer = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 0);
    gtk_.gtk_widget_set_vexpand(spacer, 1);
    gtk_.gtk_box_pack_start(sidebar, spacer, 1, 1, 0);

    gtk_.gtk_box_pack_start(sidebar, make_nav_button("about", "Giới thiệu", "info.svg"), 0, 0, 2);

    void* sfooter = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_.add_class(sfooter, "sidebar-footer");
    void* gpl = gtk_.gtk_label_new("GPL-3.0");
    gtk_.add_class(gpl, "gpl-pill");
    gtk_.gtk_box_pack_start(sfooter, make_svg_image("shield.svg", 14), 0, 0, 0);
    gtk_.gtk_box_pack_start(sfooter, gpl, 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, sfooter, 0, 0, 0);

    // Animated GtkStack
    stack_ = gtk_.gtk_stack_new();
    gtk_.gtk_stack_set_transition_type(stack_, gtkdyn::GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    gtk_.gtk_stack_set_transition_duration(stack_, 220);
    gtk_.gtk_widget_set_hexpand(stack_, 1);
    gtk_.gtk_widget_set_vexpand(stack_, 1);

    gtk_.gtk_stack_add_titled(stack_, build_cleanup_tab(), "cleanup", "Dọn dẹp");
    gtk_.gtk_stack_add_titled(stack_, build_large_files_tab(), "large", "Tệp lớn");
    gtk_.gtk_stack_add_titled(stack_, build_duplicates_tab(), "dups", "Trùng lặp");
    gtk_.gtk_stack_add_titled(stack_, build_sysinfo_tab(), "sysinfo", "Hệ thống");
    gtk_.gtk_stack_add_titled(stack_, build_about_tab(), "about", "Giới thiệu");

    gtk_.gtk_box_pack_start(shell, stack_, 1, 1, 0);
}

void* MainWindow::build_cleanup_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 8);
    gtk_.gtk_widget_set_margin_start(root, 14);
    gtk_.gtk_widget_set_margin_end(root, 14);
    gtk_.gtk_widget_set_margin_top(root, 10);
    gtk_.gtk_widget_set_margin_bottom(root, 10);

    // Top summary row
    void* top_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_.gtk_box_pack_start(root, top_row, 0, 0, 0);

    void* disk_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 4);
    gtk_.add_class(disk_card, "card");
    gtk_.gtk_widget_set_hexpand(disk_card, 1);
    void* disk_title = gtk_.gtk_label_new("Ổ ĐĨA HỆ THỐNG ($HOME)");
    gtk_.gtk_label_set_xalign(disk_title, 0.0f);
    gtk_.add_class(disk_title, "metric-title");
    disk_stats_label_ = gtk_.gtk_label_new("Đang đọc...");
    gtk_.gtk_label_set_xalign(disk_stats_label_, 0.0f);
    gtk_.add_class(disk_stats_label_, "metric-value-warn");
    disk_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.add_class(disk_bar_, "disk-bar");
    gtk_.gtk_box_pack_start(disk_card, disk_title, 0, 0, 0);
    gtk_.gtk_box_pack_start(disk_card, disk_stats_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(disk_card, disk_bar_, 0, 0, 2);
    gtk_.gtk_box_pack_start(top_row, disk_card, 1, 1, 0);

    void* reclaim_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 2);
    gtk_.add_class(reclaim_card, "card");
    gtk_.gtk_widget_set_size_request(reclaim_card, 220, -1);
    void* reclaim_title = gtk_.gtk_label_new("SẼ GIẢI PHÓNG");
    gtk_.gtk_label_set_xalign(reclaim_title, 0.0f);
    gtk_.add_class(reclaim_title, "metric-title");
    reclaim_value_label_ = gtk_.gtk_label_new("0 B");
    gtk_.gtk_label_set_xalign(reclaim_value_label_, 0.0f);
    gtk_.add_class(reclaim_value_label_, "metric-value");
    reclaim_sub_label_ = gtk_.gtk_label_new("0 tệp được chọn");
    gtk_.gtk_label_set_xalign(reclaim_sub_label_, 0.0f);
    gtk_.add_class(reclaim_sub_label_, "muted");
    gtk_.gtk_box_pack_start(reclaim_card, reclaim_title, 0, 0, 0);
    gtk_.gtk_box_pack_start(reclaim_card, reclaim_value_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(reclaim_card, reclaim_sub_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(top_row, reclaim_card, 0, 0, 0);

    // Category header
    void* cat_header = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 6);
    void* cat_title = gtk_.gtk_label_new("Hạng mục dọn dẹp");
    gtk_.add_class(cat_title, "section-title");
    gtk_.gtk_box_pack_start(cat_header, cat_title, 0, 0, 0);

    deselect_all_btn_ = gtk_.gtk_button_new_with_label("Bỏ chọn");
    gtk_.add_class(deselect_all_btn_, "ghost-btn");
    gtk_.connect(deselect_all_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_deselect_all_clicked), this);
    select_all_btn_ = gtk_.gtk_button_new_with_label("Chọn hết");
    gtk_.add_class(select_all_btn_, "ghost-btn");
    gtk_.connect(select_all_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_select_all_clicked), this);
    gtk_.gtk_box_pack_end(cat_header, deselect_all_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_end(cat_header, select_all_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, cat_header, 0, 0, 0);

    void* list_scroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(list_scroll, gtkdyn::GTK_POLICY_NEVER, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_vexpand(list_scroll, 1);
    gtk_.gtk_widget_set_size_request(list_scroll, -1, 180);

    list_box_ = gtk_.gtk_list_box_new();
    gtk_.gtk_list_box_set_selection_mode(list_box_, gtkdyn::GTK_SELECTION_NONE);
    gtk_.gtk_container_add(list_scroll, list_box_);
    gtk_.gtk_box_pack_start(root, list_scroll, 1, 1, 0);

    rebuild_category_rows();

    // Progress
    status_label_ = gtk_.gtk_label_new("Sẵn sàng.");
    gtk_.gtk_label_set_xalign(status_label_, 0.0f);
    gtk_.add_class(status_label_, "muted");
    progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, progress_bar_, 0, 0, 0);

    // Actions
    void* action_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    dry_run_check_ = gtk_.gtk_check_button_new_with_label("Xem trước (Dry Run - không xóa thật)");
    gtk_.gtk_toggle_button_set_active(dry_run_check_, 1);
    gtk_.gtk_box_pack_start(action_row, dry_run_check_, 0, 0, 0);

    clean_btn_ = gtk_.gtk_button_new_with_label("Dọn dẹp ngay");
    gtk_.add_class(clean_btn_, "danger-btn");
    gtk_.gtk_widget_set_size_request(clean_btn_, 126, 32);
    gtk_.connect(clean_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_clean_clicked), this);

    scan_btn_ = gtk_.gtk_button_new_with_label("Quét lại");
    gtk_.add_class(scan_btn_, "primary-btn");
    gtk_.gtk_widget_set_size_request(scan_btn_, 105, 32);
    gtk_.connect(scan_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_scan_clicked), this);

    gtk_.gtk_box_pack_end(action_row, clean_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_end(action_row, scan_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, action_row, 0, 0, 0);

    // Compact log
    void* log_header = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 6);
    void* log_title = gtk_.gtk_label_new("Nhật ký");
    gtk_.add_class(log_title, "section-title");
    void* clear_log_btn = gtk_.gtk_button_new_with_label("Xóa");
    gtk_.add_class(clear_log_btn, "ghost-btn");
    gtk_.connect(clear_log_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_clear_log_clicked), this);
    void* export_btn = gtk_.gtk_button_new_with_label("Xuất .txt");
    gtk_.add_class(export_btn, "ghost-btn");
    gtk_.connect(export_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_export_log_clicked), this);
    gtk_.gtk_box_pack_start(log_header, log_title, 0, 0, 0);
    gtk_.gtk_box_pack_end(log_header, clear_log_btn, 0, 0, 0);
    gtk_.gtk_box_pack_end(log_header, export_btn, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, log_header, 0, 0, 0);

    void* log_scroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(log_scroll, gtkdyn::GTK_POLICY_AUTOMATIC, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_size_request(log_scroll, -1, 86);
    gtk_.add_class(log_scroll, "log-wrap");

    log_view_ = gtk_.gtk_text_view_new();
    gtk_.gtk_text_view_set_editable(log_view_, 0);
    gtk_.gtk_text_view_set_cursor_visible(log_view_, 0);
    gtk_.gtk_text_view_set_wrap_mode(log_view_, gtkdyn::GTK_WRAP_WORD_CHAR);
    gtk_.gtk_text_view_set_left_margin(log_view_, 8);
    gtk_.gtk_text_view_set_right_margin(log_view_, 8);
    gtk_.gtk_text_view_set_top_margin(log_view_, 5);
    gtk_.gtk_text_view_set_bottom_margin(log_view_, 5);
    log_buffer_ = gtk_.gtk_text_view_get_buffer(log_view_);
    gtk_.gtk_container_add(log_scroll, log_view_);
    gtk_.gtk_box_pack_start(root, log_scroll, 0, 0, 0);

    return root;
}

void* MainWindow::build_large_files_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 9);
    gtk_.gtk_widget_set_margin_start(root, 14);
    gtk_.gtk_widget_set_margin_end(root, 14);
    gtk_.gtk_widget_set_margin_top(root, 10);
    gtk_.gtk_widget_set_margin_bottom(root, 10);

    void* card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_.add_class(card, "card");

    void* path_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 2);
    gtk_.gtk_widget_set_hexpand(path_col, 1);
    void* title = gtk_.gtk_label_new("THƯ MỤC QUÉT TỆP LỚN");
    gtk_.gtk_label_set_xalign(title, 0.0f);
    gtk_.add_class(title, "metric-title");
    large_path_label_ = gtk_.gtk_label_new(large_scan_root_.string().c_str());
    gtk_.gtk_label_set_xalign(large_path_label_, 0.0f);
    gtk_.gtk_label_set_ellipsize(large_path_label_, 2);
    gtk_.add_class(large_path_label_, "kv-val");
    gtk_.gtk_box_pack_start(path_col, title, 0, 0, 0);
    gtk_.gtk_box_pack_start(path_col, large_path_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(card, path_col, 1, 1, 0);

    void* browse_btn = gtk_.gtk_button_new_with_label("Chọn...");
    gtk_.connect(browse_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_large_browse_clicked), this);
    gtk_.gtk_box_pack_start(card, browse_btn, 0, 0, 0);

    large_threshold_combo_ = gtk_.gtk_combo_box_text_new();
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 10 MB");
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 50 MB");
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 100 MB");
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 500 MB");
    gtk_.gtk_combo_box_set_active(large_threshold_combo_, 1);
    gtk_.gtk_box_pack_start(card, large_threshold_combo_, 0, 0, 0);

    large_scan_btn_ = gtk_.gtk_button_new_with_label("Quét");
    gtk_.add_class(large_scan_btn_, "primary-btn");
    gtk_.connect(large_scan_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_large_scan_clicked), this);
    gtk_.gtk_box_pack_start(card, large_scan_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, card, 0, 0, 0);

    void* scroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(scroll, gtkdyn::GTK_POLICY_NEVER, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_vexpand(scroll, 1);
    large_list_box_ = gtk_.gtk_list_box_new();
    gtk_.gtk_list_box_set_selection_mode(large_list_box_, gtkdyn::GTK_SELECTION_NONE);
    gtk_.gtk_container_add(scroll, large_list_box_);
    gtk_.gtk_box_pack_start(root, scroll, 1, 1, 0);

    large_status_label_ = gtk_.gtk_label_new("Nhấn \"Quét\" để tìm các tệp chiếm nhiều dung lượng nhất.");
    gtk_.gtk_label_set_xalign(large_status_label_, 0.0f);
    gtk_.add_class(large_status_label_, "muted");
    large_progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, large_status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, large_progress_bar_, 0, 0, 0);

    void* action_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    large_trash_btn_ = gtk_.gtk_button_new_with_label("Bỏ vào Thùng rác");
    gtk_.add_class(large_trash_btn_, "danger-btn");
    gtk_.connect(large_trash_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_large_trash_clicked), this);
    large_delete_btn_ = gtk_.gtk_button_new_with_label("Xóa vĩnh viễn");
    gtk_.add_class(large_delete_btn_, "red-btn");
    gtk_.connect(large_delete_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_large_delete_clicked), this);
    gtk_.gtk_box_pack_end(action_row, large_delete_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_end(action_row, large_trash_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, action_row, 0, 0, 0);

    return root;
}

void* MainWindow::build_duplicates_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 9);
    gtk_.gtk_widget_set_margin_start(root, 14);
    gtk_.gtk_widget_set_margin_end(root, 14);
    gtk_.gtk_widget_set_margin_top(root, 10);
    gtk_.gtk_widget_set_margin_bottom(root, 10);

    void* card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_.add_class(card, "card");

    void* path_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 2);
    gtk_.gtk_widget_set_hexpand(path_col, 1);
    void* title = gtk_.gtk_label_new("TÌM TỆP TRÙNG LẶP (SO SÁNH TỪNG BYTE)");
    gtk_.gtk_label_set_xalign(title, 0.0f);
    gtk_.add_class(title, "metric-title");
    dup_path_label_ = gtk_.gtk_label_new(dup_scan_root_.string().c_str());
    gtk_.gtk_label_set_xalign(dup_path_label_, 0.0f);
    gtk_.gtk_label_set_ellipsize(dup_path_label_, 2);
    gtk_.add_class(dup_path_label_, "kv-val");
    gtk_.gtk_box_pack_start(path_col, title, 0, 0, 0);
    gtk_.gtk_box_pack_start(path_col, dup_path_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(card, path_col, 1, 1, 0);

    void* browse_btn = gtk_.gtk_button_new_with_label("Chọn...");
    gtk_.connect(browse_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_dup_browse_clicked), this);
    gtk_.gtk_box_pack_start(card, browse_btn, 0, 0, 0);

    dup_min_combo_ = gtk_.gtk_combo_box_text_new();
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 1 KB");
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 100 KB");
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 1 MB");
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 10 MB");
    gtk_.gtk_combo_box_set_active(dup_min_combo_, 1);
    gtk_.gtk_box_pack_start(card, dup_min_combo_, 0, 0, 0);

    dup_scan_btn_ = gtk_.gtk_button_new_with_label("Tìm");
    gtk_.add_class(dup_scan_btn_, "primary-btn");
    gtk_.connect(dup_scan_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_dup_scan_clicked), this);
    gtk_.gtk_box_pack_start(card, dup_scan_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, card, 0, 0, 0);

    void* scroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(scroll, gtkdyn::GTK_POLICY_NEVER, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_vexpand(scroll, 1);
    dup_list_box_ = gtk_.gtk_list_box_new();
    gtk_.gtk_list_box_set_selection_mode(dup_list_box_, gtkdyn::GTK_SELECTION_NONE);
    gtk_.gtk_container_add(scroll, dup_list_box_);
    gtk_.gtk_box_pack_start(root, scroll, 1, 1, 0);

    dup_status_label_ = gtk_.gtk_label_new("Mỗi nhóm giữ lại bản đầu tiên và tự chọn các bản sao trùng lặp.");
    gtk_.gtk_label_set_xalign(dup_status_label_, 0.0f);
    gtk_.add_class(dup_status_label_, "muted");
    dup_progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, dup_status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, dup_progress_bar_, 0, 0, 0);

    void* action_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    dup_trash_btn_ = gtk_.gtk_button_new_with_label("Bỏ bản trùng vào Thùng rác");
    gtk_.add_class(dup_trash_btn_, "danger-btn");
    gtk_.connect(dup_trash_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_dup_trash_clicked), this);
    gtk_.gtk_box_pack_end(action_row, dup_trash_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, action_row, 0, 0, 0);

    return root;
}

void* MainWindow::build_sysinfo_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 9);
    gtk_.gtk_widget_set_margin_start(root, 14);
    gtk_.gtk_widget_set_margin_end(root, 14);
    gtk_.gtk_widget_set_margin_top(root, 10);
    gtk_.gtk_widget_set_margin_bottom(root, 10);

    void* info_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 6);
    gtk_.add_class(info_card, "card");

    void* info_hdr = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    void* info_title = gtk_.gtk_label_new("THÔNG TIN HỆ THỐNG");
    gtk_.add_class(info_title, "metric-title");
    void* refresh_btn = gtk_.gtk_button_new_with_label("Làm mới");
    gtk_.add_class(refresh_btn, "ghost-btn");
    gtk_.connect(refresh_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_refresh_sysinfo_clicked), this);
    gtk_.gtk_box_pack_start(info_hdr, info_title, 0, 0, 0);
    gtk_.gtk_box_pack_end(info_hdr, refresh_btn, 0, 0, 0);
    gtk_.gtk_box_pack_start(info_card, info_hdr, 0, 0, 0);

    auto make_kv_row = [this](const char* key, void*& val_out) {
        void* r = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
        void* k = gtk_.gtk_label_new(key);
        gtk_.gtk_label_set_xalign(k, 0.0f);
        gtk_.gtk_widget_set_size_request(k, 115, -1);
        gtk_.add_class(k, "kv-key");
        val_out = gtk_.gtk_label_new("—");
        gtk_.gtk_label_set_xalign(val_out, 0.0f);
        gtk_.gtk_label_set_ellipsize(val_out, 3);
        gtk_.add_class(val_out, "kv-val");
        gtk_.gtk_box_pack_start(r, k, 0, 0, 0);
        gtk_.gtk_box_pack_start(r, val_out, 1, 1, 0);
        return r;
    };

    gtk_.gtk_box_pack_start(info_card, make_kv_row("Hệ điều hành:", sys_os_label_), 0, 0, 0);
    gtk_.gtk_box_pack_start(info_card, make_kv_row("Kernel:", sys_kernel_label_), 0, 0, 0);
    gtk_.gtk_box_pack_start(info_card, make_kv_row("CPU:", sys_cpu_label_), 0, 0, 0);
    gtk_.gtk_box_pack_start(info_card, make_kv_row("Uptime:", sys_uptime_label_), 0, 0, 0);

    void* mem_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 14);
    void* ram_box = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 3);
    sys_ram_label_ = gtk_.gtk_label_new("RAM: —");
    gtk_.gtk_label_set_xalign(sys_ram_label_, 0.0f);
    gtk_.add_class(sys_ram_label_, "muted");
    sys_ram_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.add_class(sys_ram_bar_, "disk-bar");
    gtk_.gtk_box_pack_start(ram_box, sys_ram_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(ram_box, sys_ram_bar_, 0, 0, 0);

    void* swap_box = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 3);
    sys_swap_label_ = gtk_.gtk_label_new("Swap: —");
    gtk_.gtk_label_set_xalign(sys_swap_label_, 0.0f);
    gtk_.add_class(sys_swap_label_, "muted");
    sys_swap_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(swap_box, sys_swap_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(swap_box, sys_swap_bar_, 0, 0, 0);

    gtk_.gtk_box_pack_start(mem_row, ram_box, 1, 1, 0);
    gtk_.gtk_box_pack_start(mem_row, swap_box, 1, 1, 0);
    gtk_.gtk_box_pack_start(info_card, mem_row, 0, 0, 4);
    gtk_.gtk_box_pack_start(root, info_card, 0, 0, 0);

    void* fld_hdr = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    void* fld_title = gtk_.gtk_label_new("Top thư mục chiếm dụng ($HOME)");
    gtk_.add_class(fld_title, "section-title");
    analyze_btn_ = gtk_.gtk_button_new_with_label("Phân tích ngay");
    gtk_.add_class(analyze_btn_, "primary-btn");
    gtk_.connect(analyze_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_analyze_home_clicked), this);
    gtk_.gtk_box_pack_start(fld_hdr, fld_title, 0, 0, 0);
    gtk_.gtk_box_pack_end(fld_hdr, analyze_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, fld_hdr, 0, 0, 0);

    void* scroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(scroll, gtkdyn::GTK_POLICY_NEVER, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_vexpand(scroll, 1);
    folder_list_box_ = gtk_.gtk_list_box_new();
    gtk_.gtk_list_box_set_selection_mode(folder_list_box_, gtkdyn::GTK_SELECTION_NONE);
    gtk_.gtk_container_add(scroll, folder_list_box_);
    gtk_.gtk_box_pack_start(root, scroll, 1, 1, 0);

    folder_status_label_ = gtk_.gtk_label_new("Nhấn \"Phân tích ngay\" để đo dung lượng thư mục trong $HOME.");
    gtk_.gtk_label_set_xalign(folder_status_label_, 0.0f);
    gtk_.add_class(folder_status_label_, "muted");
    folder_progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, folder_status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, folder_progress_bar_, 0, 0, 0);

    return root;
}

void* MainWindow::build_about_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 14);
    gtk_.gtk_widget_set_margin_start(root, 24);
    gtk_.gtk_widget_set_margin_end(root, 24);
    gtk_.gtk_widget_set_margin_top(root, 20);
    gtk_.gtk_widget_set_margin_bottom(root, 20);

    // Hero card
    void* hero = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 18);
    gtk_.add_class(hero, "about-hero");
    gtk_.gtk_box_pack_start(hero, make_svg_image("logo.svg", 68), 0, 0, 0);

    void* hero_txt = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 4);
    gtk_.gtk_widget_set_valign(hero_txt, gtkdyn::GTK_ALIGN_CENTER);
    void* title = gtk_.gtk_label_new("Linux Cleanup Tool");
    gtk_.gtk_label_set_xalign(title, 0.0f);
    gtk_.add_class(title, "about-title");

    void* sub = gtk_.gtk_label_new("Công cụ dọn dẹp hệ thống, tìm tệp lớn, lọc trùng lặp và phân tích ổ đĩa cho Linux.");
    gtk_.gtk_label_set_xalign(sub, 0.0f);
    gtk_.gtk_label_set_line_wrap(sub, 1);
    gtk_.add_class(sub, "about-sub");

    void* chips = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    auto add_chip = [&](const char* text) {
        void* lbl = gtk_.gtk_label_new(text);
        gtk_.add_class(lbl, "chip");
        gtk_.gtk_box_pack_start(chips, lbl, 0, 0, 0);
    };
    add_chip("Phiên bản 1.2.0");
    add_chip("C++20");
    add_chip("GTK3 Native");
    add_chip("SVG Icons");
    add_chip("GNU GPL-3.0");

    gtk_.gtk_box_pack_start(hero_txt, title, 0, 0, 0);
    gtk_.gtk_box_pack_start(hero_txt, sub, 0, 0, 0);
    gtk_.gtk_box_pack_start(hero_txt, chips, 0, 0, 4);
    gtk_.gtk_box_pack_start(hero, hero_txt, 1, 1, 0);
    gtk_.gtk_box_pack_start(root, hero, 0, 0, 0);

    // Features card
    void* feat_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 8);
    gtk_.add_class(feat_card, "card");
    void* feat_title = gtk_.gtk_label_new("TÍNH NĂNG & AN TOÀN");
    gtk_.gtk_label_set_xalign(feat_title, 0.0f);
    gtk_.add_class(feat_title, "metric-title");
    gtk_.gtk_box_pack_start(feat_card, feat_title, 0, 0, 0);

    auto add_feature_line = [&](const char* svg, const char* text) {
        void* row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_.gtk_box_pack_start(row, make_svg_image(svg, 16), 0, 0, 0);
        void* lbl = gtk_.gtk_label_new(text);
        gtk_.gtk_label_set_xalign(lbl, 0.0f);
        gtk_.add_class(lbl, "cat-name");
        gtk_.gtk_box_pack_start(row, lbl, 1, 1, 0);
        gtk_.gtk_box_pack_start(feat_card, row, 0, 0, 0);
    };

    add_feature_line("broom.svg", "Dọn dẹp bộ nhớ đệm, Thùng rác, Flatpak, tệp tạm /tmp và báo cáo lỗi an toàn.");
    add_feature_line("hard-drive.svg", "Tìm kiếm tệp dung lượng lớn, hỗ trợ đưa vào Thùng rác (gio trash) hoặc xóa vĩnh viễn.");
    add_feature_line("copy.svg", "Phát hiện tệp trùng lặp chính xác từng byte, tự giữ lại bản gốc đầu tiên.");
    add_feature_line("cpu.svg", "Theo dõi thông tin hệ thống, RAM/Swap và phân tích dung lượng thư mục $HOME.");
    add_feature_line("shield.svg", "Không yêu cầu quyền root, bỏ qua symlink, mặc định bật Chế độ xem trước (Dry Run).");
    gtk_.gtk_box_pack_start(root, feat_card, 0, 0, 0);

    // License card
    void* lic_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 6);
    gtk_.add_class(lic_card, "card");
    void* lic_title = gtk_.gtk_label_new("GIẤY PHÉP MÃ NGUỒN MỞ — GNU GPL v3.0");
    gtk_.gtk_label_set_xalign(lic_title, 0.0f);
    gtk_.add_class(lic_title, "metric-title");
    void* lic_desc = gtk_.gtk_label_new(
        "Chương trình này là phần mềm tự do: bạn có thể phân phối lại và/hoặc sửa đổi nó "
        "theo các điều khoản của Giấy phép Công cộng GNU (GNU General Public License) phiên bản 3 "
        "do Quỹ Phần mềm Tự do (FSF) công bố.\n"
        "Xem chi tiết trong tệp LICENSE đi kèm mã nguồn.");
    gtk_.gtk_label_set_xalign(lic_desc, 0.0f);
    gtk_.gtk_label_set_line_wrap(lic_desc, 1);
    gtk_.add_class(lic_desc, "about-sub");
    gtk_.gtk_box_pack_start(lic_card, lic_title, 0, 0, 0);
    gtk_.gtk_box_pack_start(lic_card, lic_desc, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, lic_card, 0, 0, 0);

    return root;
}

void MainWindow::rebuild_category_rows() {
    clear_listbox(list_box_);
    rows_.clear();

    updating_checks_ = true;
    for (const auto& cat : categories_) {
        void* hbox = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_.gtk_widget_set_margin_start(hbox, 10);
        gtk_.gtk_widget_set_margin_end(hbox, 12);
        gtk_.gtk_widget_set_margin_top(hbox, 5);
        gtk_.gtk_widget_set_margin_bottom(hbox, 5);

        void* check = gtk_.gtk_check_button_new();
        gtk_.gtk_toggle_button_set_active(check, cat.default_selected ? 1 : 0);
        gtk_.gtk_widget_set_valign(check, gtkdyn::GTK_ALIGN_CENTER);
        gtk_.connect(check, "toggled", reinterpret_cast<gtkdyn::GCallback>(on_checkbox_toggled), this);
        gtk_.gtk_box_pack_start(hbox, check, 0, 0, 0);

        void* icon = make_svg_image(svg_for_category(cat.id), 20);
        gtk_.gtk_widget_set_valign(icon, gtkdyn::GTK_ALIGN_CENTER);
        gtk_.gtk_box_pack_start(hbox, icon, 0, 0, 0);

        void* text_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
        gtk_.gtk_widget_set_hexpand(text_col, 1);

        void* title_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 7);
        void* name_lbl = gtk_.gtk_label_new(cat.name.c_str());
        gtk_.gtk_label_set_xalign(name_lbl, 0.0f);
        gtk_.add_class(name_lbl, "cat-name");
        gtk_.gtk_box_pack_start(title_row, name_lbl, 0, 0, 0);

        if (cat.risky) {
            void* badge = gtk_.gtk_label_new("Xóa vĩnh viễn");
            gtk_.add_class(badge, "badge-risky");
            gtk_.gtk_box_pack_start(title_row, badge, 0, 0, 0);
        }

        void* desc_lbl = gtk_.gtk_label_new(cat.description.c_str());
        gtk_.gtk_label_set_xalign(desc_lbl, 0.0f);
        gtk_.gtk_label_set_ellipsize(desc_lbl, 3);
        gtk_.add_class(desc_lbl, "cat-desc");

        gtk_.gtk_box_pack_start(text_col, title_row, 0, 0, 0);
        gtk_.gtk_box_pack_start(text_col, desc_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_start(hbox, text_col, 1, 1, 0);

        void* right_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 0);
        gtk_.gtk_widget_set_valign(right_col, gtkdyn::GTK_ALIGN_CENTER);
        gtk_.gtk_widget_set_size_request(right_col, 88, -1);

        void* size_lbl = gtk_.gtk_label_new(cat.scanned ? format_bytes(cat.bytes).c_str() : "—");
        gtk_.gtk_label_set_xalign(size_lbl, 1.0f);
        gtk_.add_class(size_lbl, "cat-size");

        std::string cnt_str = cat.scanned ? (std::to_string(cat.file_count) + " tệp") : "Chưa quét";
        void* count_lbl = gtk_.gtk_label_new(cnt_str.c_str());
        gtk_.gtk_label_set_xalign(count_lbl, 1.0f);
        gtk_.add_class(count_lbl, "cat-count");

        gtk_.gtk_box_pack_start(right_col, size_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_start(right_col, count_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_end(hbox, right_col, 0, 0, 0);

        std::string tooltip;
        for (std::size_t i = 0; i < cat.targets.size() && i < 4; ++i) {
            if (i > 0) tooltip += "\n";
            tooltip += cat.targets[i].string();
        }
        if (!tooltip.empty()) {
            gtk_.gtk_widget_set_tooltip_text(hbox, tooltip.c_str());
        }

        gtk_.gtk_list_box_insert(list_box_, hbox, -1);
        rows_.push_back({hbox, check, size_lbl, count_lbl});
    }
    updating_checks_ = false;
    gtk_.gtk_widget_show_all(list_box_);
}

void MainWindow::rebuild_large_rows() {
    clear_listbox(large_list_box_);
    large_rows_.clear();
    large_ctxs_.clear();

    if (large_files_.empty()) {
        void* empty = gtk_.gtk_label_new("Không tìm thấy tệp nào vượt ngưỡng kích thước đã chọn.");
        gtk_.gtk_widget_set_margin_top(empty, 24);
        gtk_.gtk_widget_set_margin_bottom(empty, 24);
        gtk_.add_class(empty, "muted");
        gtk_.gtk_list_box_insert(large_list_box_, empty, -1);
        gtk_.gtk_widget_show_all(large_list_box_);
        return;
    }

    for (const auto& entry : large_files_) {
        void* hbox = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_.gtk_widget_set_margin_start(hbox, 10);
        gtk_.gtk_widget_set_margin_end(hbox, 10);
        gtk_.gtk_widget_set_margin_top(hbox, 5);
        gtk_.gtk_widget_set_margin_bottom(hbox, 5);

        void* check = gtk_.gtk_check_button_new();
        gtk_.gtk_widget_set_valign(check, gtkdyn::GTK_ALIGN_CENTER);
        gtk_.gtk_box_pack_start(hbox, check, 0, 0, 0);

        gtk_.gtk_box_pack_start(hbox, make_svg_image("hard-drive.svg", 17), 0, 0, 0);

        void* col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
        gtk_.gtk_widget_set_hexpand(col, 1);
        void* name_lbl = gtk_.gtk_label_new(entry.path.filename().string().c_str());
        gtk_.gtk_label_set_xalign(name_lbl, 0.0f);
        gtk_.gtk_label_set_ellipsize(name_lbl, 3);
        gtk_.add_class(name_lbl, "cat-name");
        void* path_lbl = gtk_.gtk_label_new(entry.path.parent_path().string().c_str());
        gtk_.gtk_label_set_xalign(path_lbl, 0.0f);
        gtk_.gtk_label_set_ellipsize(path_lbl, 1);
        gtk_.add_class(path_lbl, "cat-desc");
        gtk_.gtk_box_pack_start(col, name_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_start(col, path_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_start(hbox, col, 1, 1, 0);

        void* rcol = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 0);
        gtk_.gtk_widget_set_valign(rcol, gtkdyn::GTK_ALIGN_CENTER);
        void* sz_lbl = gtk_.gtk_label_new(format_bytes(entry.bytes).c_str());
        gtk_.gtk_label_set_xalign(sz_lbl, 1.0f);
        gtk_.add_class(sz_lbl, "cat-size");
        void* dt_lbl = gtk_.gtk_label_new(entry.modified_date.c_str());
        gtk_.gtk_label_set_xalign(dt_lbl, 1.0f);
        gtk_.add_class(dt_lbl, "cat-count");
        gtk_.gtk_box_pack_start(rcol, sz_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_start(rcol, dt_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_start(hbox, rcol, 0, 0, 0);

        auto ctx = std::make_unique<PathButtonCtx>(PathButtonCtx{entry.path});
        void* open_btn = gtk_.gtk_button_new_with_label("Mở");
        gtk_.add_class(open_btn, "ghost-btn");
        gtk_.gtk_widget_set_valign(open_btn, gtkdyn::GTK_ALIGN_CENTER);
        gtk_.connect(open_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_open_path_clicked), ctx.get());
        gtk_.gtk_box_pack_start(hbox, open_btn, 0, 0, 0);

        large_ctxs_.push_back(std::move(ctx));
        large_rows_.push_back({check, entry.path, entry.bytes});
        gtk_.gtk_list_box_insert(large_list_box_, hbox, -1);
    }
    gtk_.gtk_widget_show_all(large_list_box_);
}

void MainWindow::rebuild_duplicate_rows() {
    clear_listbox(dup_list_box_);
    dup_rows_.clear();
    dup_ctxs_.clear();

    if (dup_groups_.empty()) {
        void* empty = gtk_.gtk_label_new("Không tìm thấy tệp trùng lặp nào trong thư mục này.");
        gtk_.gtk_widget_set_margin_top(empty, 24);
        gtk_.gtk_widget_set_margin_bottom(empty, 24);
        gtk_.add_class(empty, "muted");
        gtk_.gtk_list_box_insert(dup_list_box_, empty, -1);
        gtk_.gtk_widget_show_all(dup_list_box_);
        return;
    }

    for (std::size_t g = 0; g < dup_groups_.size(); ++g) {
        const auto& grp = dup_groups_[g];
        std::uint64_t wasted = grp.file_size * (grp.files.size() - 1);

        void* hdr = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_.add_class(hdr, "dup-header");
        std::ostringstream oss;
        oss << "Nhóm #" << (g + 1) << " — " << grp.files.size() << " bản × "
            << format_bytes(grp.file_size) << " (lãng phí " << format_bytes(wasted) << ")";
        void* hlbl = gtk_.gtk_label_new(oss.str().c_str());
        gtk_.gtk_label_set_xalign(hlbl, 0.0f);
        gtk_.add_class(hlbl, "dup-header-label");
        gtk_.gtk_box_pack_start(hdr, hlbl, 1, 1, 0);
        gtk_.gtk_list_box_insert(dup_list_box_, hdr, -1);

        for (std::size_t i = 0; i < grp.files.size(); ++i) {
            const auto& path = grp.files[i];
            void* hbox = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
            gtk_.gtk_widget_set_margin_start(hbox, 14);
            gtk_.gtk_widget_set_margin_end(hbox, 10);
            gtk_.gtk_widget_set_margin_top(hbox, 4);
            gtk_.gtk_widget_set_margin_bottom(hbox, 4);

            void* check = gtk_.gtk_check_button_new();
            gtk_.gtk_toggle_button_set_active(check, i == 0 ? 0 : 1);
            gtk_.gtk_widget_set_valign(check, gtkdyn::GTK_ALIGN_CENTER);
            gtk_.gtk_box_pack_start(hbox, check, 0, 0, 0);

            void* path_lbl = gtk_.gtk_label_new(path.string().c_str());
            gtk_.gtk_label_set_xalign(path_lbl, 0.0f);
            gtk_.gtk_label_set_ellipsize(path_lbl, 2);
            gtk_.add_class(path_lbl, "cat-desc");
            gtk_.gtk_box_pack_start(hbox, path_lbl, 1, 1, 0);

            if (i == 0) {
                void* badge = gtk_.gtk_label_new("Giữ lại");
                gtk_.add_class(badge, "badge-keep");
                gtk_.gtk_box_pack_start(hbox, badge, 0, 0, 0);
            }

            auto ctx = std::make_unique<PathButtonCtx>(PathButtonCtx{path});
            void* open_btn = gtk_.gtk_button_new_with_label("Mở");
            gtk_.add_class(open_btn, "ghost-btn");
            gtk_.connect(open_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_open_path_clicked), ctx.get());
            gtk_.gtk_box_pack_start(hbox, open_btn, 0, 0, 0);

            dup_ctxs_.push_back(std::move(ctx));
            dup_rows_.push_back({check, path, grp.file_size});
            gtk_.gtk_list_box_insert(dup_list_box_, hbox, -1);
        }
    }
    gtk_.gtk_widget_show_all(dup_list_box_);
}

void MainWindow::rebuild_folder_rows() {
    clear_listbox(folder_list_box_);
    folder_ctxs_.clear();

    for (const auto& item : home_folders_) {
        void* hbox = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_.gtk_widget_set_margin_start(hbox, 10);
        gtk_.gtk_widget_set_margin_end(hbox, 10);
        gtk_.gtk_widget_set_margin_top(hbox, 5);
        gtk_.gtk_widget_set_margin_bottom(hbox, 5);

        gtk_.gtk_box_pack_start(hbox, make_svg_image("folder.svg", 16), 0, 0, 0);

        void* name_lbl = gtk_.gtk_label_new(("~/" + item.name).c_str());
        gtk_.gtk_label_set_xalign(name_lbl, 0.0f);
        gtk_.gtk_widget_set_size_request(name_lbl, 145, -1);
        gtk_.gtk_label_set_ellipsize(name_lbl, 3);
        gtk_.add_class(name_lbl, "cat-name");
        gtk_.gtk_box_pack_start(hbox, name_lbl, 0, 0, 0);

        void* bar = gtk_.gtk_progress_bar_new();
        gtk_.gtk_progress_bar_set_fraction(bar, item.ratio_of_max);
        gtk_.gtk_widget_set_valign(bar, gtkdyn::GTK_ALIGN_CENTER);
        gtk_.gtk_widget_set_hexpand(bar, 1);
        gtk_.add_class(bar, "disk-bar");
        gtk_.gtk_box_pack_start(hbox, bar, 1, 1, 0);

        void* sz_lbl = gtk_.gtk_label_new(format_bytes(item.bytes).c_str());
        gtk_.gtk_label_set_xalign(sz_lbl, 1.0f);
        gtk_.gtk_widget_set_size_request(sz_lbl, 80, -1);
        gtk_.add_class(sz_lbl, "cat-size");
        gtk_.gtk_box_pack_start(hbox, sz_lbl, 0, 0, 0);

        auto ctx = std::make_unique<PathButtonCtx>(PathButtonCtx{item.path});
        void* open_btn = gtk_.gtk_button_new_with_label("Mở");
        gtk_.add_class(open_btn, "ghost-btn");
        gtk_.connect(open_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_open_path_clicked), ctx.get());
        gtk_.gtk_box_pack_start(hbox, open_btn, 0, 0, 0);

        folder_ctxs_.push_back(std::move(ctx));
        gtk_.gtk_list_box_insert(folder_list_box_, hbox, -1);
    }
    gtk_.gtk_widget_show_all(folder_list_box_);
}

void MainWindow::update_disk_card() {
    auto info = get_disk_usage(get_home_dir().string());
    if (info.total_bytes == 0) info = get_disk_usage("/");
    std::ostringstream oss;
    oss << format_bytes(info.used_bytes) << " / " << format_bytes(info.total_bytes)
        << " (trống " << format_bytes(info.free_bytes) << ")";
    gtk_.gtk_label_set_text(disk_stats_label_, oss.str().c_str());
    gtk_.gtk_progress_bar_set_fraction(disk_bar_, info.used_ratio);
    if (info.used_ratio >= 0.85) gtk_.add_class(disk_bar_, "disk-bar-high");
    else gtk_.remove_class(disk_bar_, "disk-bar-high");
}

void MainWindow::update_sysinfo_card() {
    auto s = get_system_info();
    gtk_.gtk_label_set_text(sys_os_label_, (s.os_name + " (" + s.hostname + ")").c_str());
    gtk_.gtk_label_set_text(sys_kernel_label_, s.kernel.c_str());
    gtk_.gtk_label_set_text(sys_cpu_label_, s.cpu_model.c_str());
    gtk_.gtk_label_set_text(sys_uptime_label_, format_duration(s.uptime_seconds).c_str());

    std::string ram_str = "RAM: " + format_bytes(s.ram_used_bytes) + " / " + format_bytes(s.ram_total_bytes);
    gtk_.gtk_label_set_text(sys_ram_label_, ram_str.c_str());
    gtk_.gtk_progress_bar_set_fraction(sys_ram_bar_, s.ram_used_ratio);

    std::string swap_str = s.swap_total_bytes > 0
        ? "Swap: " + format_bytes(s.swap_used_bytes) + " / " + format_bytes(s.swap_total_bytes)
        : "Swap: Không sử dụng";
    gtk_.gtk_label_set_text(sys_swap_label_, swap_str.c_str());
    gtk_.gtk_progress_bar_set_fraction(sys_swap_bar_, s.swap_used_ratio);
}

void MainWindow::update_category_labels() {
    for (std::size_t i = 0; i < categories_.size() && i < rows_.size(); ++i) {
        const auto& cat = categories_[i];
        auto& rw = rows_[i];
        if (cat.scanned) {
            gtk_.gtk_label_set_text(rw.size_label, format_bytes(cat.bytes).c_str());
            gtk_.gtk_label_set_text(rw.count_label, (std::to_string(cat.file_count) + " tệp").c_str());
        } else {
            gtk_.gtk_label_set_text(rw.size_label, "—");
            gtk_.gtk_label_set_text(rw.count_label, "Chưa quét");
        }
    }
}

void MainWindow::update_summary() {
    std::uint64_t total_bytes = 0, total_files = 0;
    for (std::size_t i = 0; i < categories_.size() && i < rows_.size(); ++i) {
        if (gtk_.gtk_toggle_button_get_active(rows_[i].check)) {
            total_bytes += categories_[i].bytes;
            total_files += categories_[i].file_count;
        }
    }
    gtk_.gtk_label_set_text(reclaim_value_label_, format_bytes(total_bytes).c_str());
    gtk_.gtk_label_set_text(reclaim_sub_label_, (std::to_string(total_files) + " tệp đã chọn").c_str());
}

void MainWindow::append_log(const std::string& line) {
    char iter[128] = {};
    gtk_.gtk_text_buffer_get_end_iter(log_buffer_, iter);
    std::string formatted = "[" + timestamp_now() + "] " + line + "\n";
    gtk_.gtk_text_buffer_insert(log_buffer_, iter, formatted.c_str(), -1);
    void* mark = gtk_.gtk_text_buffer_get_mark(log_buffer_, "end_mark");
    if (!mark) {
        gtk_.gtk_text_buffer_get_end_iter(log_buffer_, iter);
        mark = gtk_.gtk_text_buffer_create_mark(log_buffer_, "end_mark", iter, 0);
    }
    gtk_.gtk_text_view_scroll_to_mark(log_view_, mark, 0.0, 0, 0.0, 1.0);
}

void MainWindow::set_busy(bool busy) {
    busy_.store(busy);
    int sens = busy ? 0 : 1;
    if (busy) {
        gtk_.gtk_widget_show(global_spinner_);
        gtk_.gtk_spinner_start(global_spinner_);
    } else {
        gtk_.gtk_spinner_stop(global_spinner_);
        gtk_.gtk_widget_hide(global_spinner_);
    }
    gtk_.gtk_widget_set_sensitive(cancel_btn_, busy ? 1 : 0);
    gtk_.gtk_widget_set_sensitive(scan_btn_, sens);
    gtk_.gtk_widget_set_sensitive(clean_btn_, sens);
    gtk_.gtk_widget_set_sensitive(add_folder_btn_, sens);
    gtk_.gtk_widget_set_sensitive(select_all_btn_, sens);
    gtk_.gtk_widget_set_sensitive(deselect_all_btn_, sens);
    gtk_.gtk_widget_set_sensitive(dry_run_check_, sens);
    gtk_.gtk_widget_set_sensitive(large_scan_btn_, sens);
    gtk_.gtk_widget_set_sensitive(large_trash_btn_, sens);
    gtk_.gtk_widget_set_sensitive(large_delete_btn_, sens);
    gtk_.gtk_widget_set_sensitive(dup_scan_btn_, sens);
    gtk_.gtk_widget_set_sensitive(dup_trash_btn_, sens);
    gtk_.gtk_widget_set_sensitive(analyze_btn_, sens);
    for (auto& rw : rows_) gtk_.gtk_widget_set_sensitive(rw.check, sens);
}

void MainWindow::show_message(int msg_type, const std::string& title, const std::string& body) {
    void* dlg = gtk_.gtk_message_dialog_new(
        window_,
        gtkdyn::GTK_DIALOG_MODAL | gtkdyn::GTK_DIALOG_DESTROY_WITH_PARENT,
        msg_type, gtkdyn::GTK_BUTTONS_OK, "%s", title.c_str());
    gtk_.gtk_message_dialog_format_secondary_text(dlg, "%s", body.c_str());
    gtk_.gtk_dialog_run(dlg);
    gtk_.gtk_widget_destroy(dlg);
}

bool MainWindow::confirm_dialog(const std::string& title, const std::string& body) {
    void* dlg = gtk_.gtk_message_dialog_new(
        window_,
        gtkdyn::GTK_DIALOG_MODAL | gtkdyn::GTK_DIALOG_DESTROY_WITH_PARENT,
        gtkdyn::GTK_MESSAGE_WARNING, gtkdyn::GTK_BUTTONS_YES_NO, "%s", title.c_str());
    gtk_.gtk_message_dialog_format_secondary_text(dlg, "%s", body.c_str());
    int resp = gtk_.gtk_dialog_run(dlg);
    gtk_.gtk_widget_destroy(dlg);
    return resp == gtkdyn::GTK_RESPONSE_YES;
}

bool MainWindow::pick_folder_dialog(const std::string& title, fs::path& out) {
    void* dlg = gtk_.gtk_file_chooser_dialog_new(
        title.c_str(), window_, gtkdyn::GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        "Hủy", gtkdyn::GTK_RESPONSE_CANCEL,
        "Chọn thư mục", gtkdyn::GTK_RESPONSE_ACCEPT, nullptr);
    bool ok = false;
    if (gtk_.gtk_dialog_run(dlg) == gtkdyn::GTK_RESPONSE_ACCEPT) {
        if (char* p = gtk_.gtk_file_chooser_get_filename(dlg)) {
            out = fs::path(p);
            gtk_.g_free(p);
            ok = true;
        }
    }
    gtk_.gtk_widget_destroy(dlg);
    return ok;
}

void MainWindow::start_scan() {
    if (busy_.load()) return;
    if (worker_.joinable()) worker_.join();
    cancel_flag_.store(false);
    set_busy(true);
    gtk_.gtk_progress_bar_set_fraction(progress_bar_, 0.0);
    append_log("Bắt đầu quét...");

    worker_ = std::thread([this]() {
        scan_categories(
            categories_,
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(progress_bar_, frac);
                    gtk_.gtk_label_set_text(status_label_, status.c_str());
                });
            },
            [this](const std::string& msg) { post_to_ui([this, msg]() { append_log(msg); }); },
            cancel_flag_);
        post_to_ui([this]() {
            update_category_labels();
            update_summary();
            update_disk_card();
            set_busy(false);
        });
    });
}

void MainWindow::start_clean() {
    if (busy_.load()) return;
    std::vector<bool> selected(categories_.size(), false);
    std::uint64_t sel_bytes = 0, sel_files = 0;
    for (std::size_t i = 0; i < categories_.size() && i < rows_.size(); ++i) {
        if (gtk_.gtk_toggle_button_get_active(rows_[i].check)) {
            selected[i] = true;
            sel_bytes += categories_[i].bytes;
            sel_files += categories_[i].file_count;
        }
    }
    if (sel_files == 0) {
        show_message(gtkdyn::GTK_MESSAGE_INFO, "Không có tệp nào để dọn dẹp",
            "Hãy quét hệ thống và chọn ít nhất một hạng mục có dữ liệu.");
        return;
    }

    const bool dry_run = gtk_.gtk_toggle_button_get_active(dry_run_check_) != 0;
    if (!dry_run) {
        std::ostringstream detail;
        detail << "Bạn sắp XÓA VĨNH VIỄN " << sel_files << " tệp ("
               << format_bytes(sel_bytes) << ").\n\nHành động này không thể hoàn tác.";
        if (!confirm_dialog("Xác nhận xóa tệp thật?", detail.str())) {
            append_log("Đã hủy dọn dẹp.");
            return;
        }
    }

    if (worker_.joinable()) worker_.join();
    cancel_flag_.store(false);
    set_busy(true);
    gtk_.gtk_progress_bar_set_fraction(progress_bar_, 0.0);

    worker_ = std::thread([this, selected, dry_run]() {
        CleanResult res = clean_categories(
            categories_, selected, dry_run,
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(progress_bar_, frac);
                    gtk_.gtk_label_set_text(status_label_, status.c_str());
                });
            },
            [this](const std::string& msg) { post_to_ui([this, msg]() { append_log(msg); }); },
            cancel_flag_);

        if (!dry_run && !cancel_flag_.load()) {
            scan_categories(categories_, nullptr, nullptr, cancel_flag_);
        }

        post_to_ui([this, res]() {
            update_category_labels();
            update_summary();
            update_disk_card();
            set_busy(false);
            std::ostringstream msg;
            if (res.dry_run) {
                msg << "Sẽ giải phóng: " << format_bytes(res.bytes_freed)
                    << " (" << res.files_removed << " tệp).\nBỏ chọn \"Xem trước\" nếu muốn xóa thật.";
            } else {
                msg << "Đã giải phóng: " << format_bytes(res.bytes_freed)
                    << "\nTệp đã xóa: " << res.files_removed
                    << "\nThư mục trống đã dọn: " << res.dirs_removed
                    << "\nLỗi bỏ qua: " << res.errors;
            }
            show_message(gtkdyn::GTK_MESSAGE_INFO,
                res.dry_run ? "Kết quả xem trước" : "Dọn dẹp hoàn tất", msg.str());
        });
    });
}

void MainWindow::start_large_scan() {
    if (busy_.load()) return;
    if (worker_.joinable()) worker_.join();
    std::uint64_t min_bytes = threshold_from_combo(gtk_.gtk_combo_box_get_active(large_threshold_combo_));
    cancel_flag_.store(false);
    set_busy(true);
    gtk_.gtk_progress_bar_set_fraction(large_progress_bar_, 0.0);

    worker_ = std::thread([this, root = large_scan_root_, min_bytes]() {
        auto found = find_large_files(
            root, min_bytes, 100,
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(large_progress_bar_, frac);
                    gtk_.gtk_label_set_text(large_status_label_, status.c_str());
                });
            },
            cancel_flag_);
        post_to_ui([this, found = std::move(found)]() mutable {
            large_files_ = std::move(found);
            rebuild_large_rows();
            set_busy(false);
        });
    });
}

void MainWindow::start_duplicate_scan() {
    if (busy_.load()) return;
    if (worker_.joinable()) worker_.join();
    std::uint64_t min_bytes = dup_min_from_combo(gtk_.gtk_combo_box_get_active(dup_min_combo_));
    cancel_flag_.store(false);
    set_busy(true);
    gtk_.gtk_progress_bar_set_fraction(dup_progress_bar_, 0.0);

    worker_ = std::thread([this, root = dup_scan_root_, min_bytes]() {
        auto found = find_duplicate_files(
            root, min_bytes,
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(dup_progress_bar_, frac);
                    gtk_.gtk_label_set_text(dup_status_label_, status.c_str());
                });
            },
            cancel_flag_);
        post_to_ui([this, found = std::move(found)]() mutable {
            dup_groups_ = std::move(found);
            rebuild_duplicate_rows();
            set_busy(false);
        });
    });
}

void MainWindow::start_home_analyze() {
    if (busy_.load()) return;
    if (worker_.joinable()) worker_.join();
    cancel_flag_.store(false);
    set_busy(true);
    gtk_.gtk_progress_bar_set_fraction(folder_progress_bar_, 0.0);

    worker_ = std::thread([this]() {
        auto found = analyze_home_folders(
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(folder_progress_bar_, frac);
                    gtk_.gtk_label_set_text(folder_status_label_, status.c_str());
                });
            },
            cancel_flag_);
        post_to_ui([this, found = std::move(found)]() mutable {
            home_folders_ = std::move(found);
            rebuild_folder_rows();
            update_sysinfo_card();
            set_busy(false);
        });
    });
}

void MainWindow::handle_file_action(
    std::vector<FileCheckRow>& rows,
    bool to_trash,
    const std::string& kind_label,
    void* status_lbl,
    std::function<void()> after_fn) {
    if (busy_.load()) return;
    std::vector<FileCheckRow> targets;
    std::uint64_t total_bytes = 0;
    for (const auto& r : rows) {
        if (gtk_.gtk_toggle_button_get_active(r.check)) {
            targets.push_back(r);
            total_bytes += r.bytes;
        }
    }
    if (targets.empty()) {
        show_message(gtkdyn::GTK_MESSAGE_INFO, "Chưa chọn tệp",
            "Hãy tick chọn ít nhất một tệp trước khi thực hiện.");
        return;
    }

    std::ostringstream detail;
    detail << (to_trash ? "Chuyển " : "XÓA VĨNH VIỄN ") << targets.size() << " " << kind_label
           << " (" << format_bytes(total_bytes) << ")"
           << (to_trash ? " vào Thùng rác?" : "?\nHành động này KHÔNG thể hoàn tác.");
    if (!confirm_dialog(to_trash ? "Xác nhận chuyển vào Thùng rác" : "Xác nhận xóa vĩnh viễn", detail.str())) {
        return;
    }

    std::uint64_t ok_count = 0, fail_count = 0, freed = 0;
    for (const auto& t : targets) {
        std::string err;
        bool ok = false;
        if (to_trash) ok = move_to_trash(t.path, err);
        else {
            std::error_code ec;
            ok = fs::remove(t.path, ec) && !ec;
        }
        if (ok) { ++ok_count; freed += t.bytes; }
        else { ++fail_count; }
    }

    std::ostringstream msg;
    msg << (to_trash ? "Đã chuyển vào Thùng rác: " : "Đã xóa: ") << ok_count
        << " tệp (" << format_bytes(freed) << ")";
    if (fail_count > 0) msg << " | Lỗi: " << fail_count;
    gtk_.gtk_label_set_text(status_lbl, msg.str().c_str());
    append_log(msg.str());
    update_disk_card();
    if (after_fn) after_fn();
}

void MainWindow::add_custom_folder() {
    if (busy_.load()) return;
    fs::path p;
    if (pick_folder_dialog("Chọn thư mục cần quét tệp tạm", p)) {
        for (std::size_t i = 0; i < rows_.size() && i < categories_.size(); ++i) {
            categories_[i].default_selected = gtk_.gtk_toggle_button_get_active(rows_[i].check) != 0;
        }
        categories_.push_back(create_custom_temp_category(p));
        rebuild_category_rows();
        append_log("Đã thêm thư mục tùy chỉnh: " + p.string());
        switch_page("cleanup");
        start_scan();
    }
}

void MainWindow::export_log_report() {
    void* dlg = gtk_.gtk_file_chooser_dialog_new(
        "Xuất báo cáo nhật ký", window_, gtkdyn::GTK_FILE_CHOOSER_ACTION_SAVE,
        "Hủy", gtkdyn::GTK_RESPONSE_CANCEL,
        "Lưu", gtkdyn::GTK_RESPONSE_ACCEPT, nullptr);
    gtk_.gtk_file_chooser_set_current_name(dlg, "cleanup-report.txt");
    gtk_.gtk_file_chooser_set_do_overwrite_confirmation(dlg, 1);

    if (gtk_.gtk_dialog_run(dlg) == gtkdyn::GTK_RESPONSE_ACCEPT) {
        if (char* p = gtk_.gtk_file_chooser_get_filename(dlg)) {
            char start_iter[128] = {}, end_iter[128] = {};
            gtk_.gtk_text_buffer_get_start_iter(log_buffer_, start_iter);
            gtk_.gtk_text_buffer_get_end_iter(log_buffer_, end_iter);
            char* text = gtk_.gtk_text_buffer_get_text(log_buffer_, start_iter, end_iter, 0);
            std::ofstream out(p);
            if (out && text) {
                out << "=== Linux Cleanup Tool Report ===\n" << text;
                append_log("Đã xuất báo cáo: " + std::string(p));
            }
            if (text) gtk_.g_free(text);
            gtk_.g_free(p);
        }
    }
    gtk_.gtk_widget_destroy(dlg);
}

void MainWindow::set_all_selected(bool value) {
    updating_checks_ = true;
    for (auto& rw : rows_) gtk_.gtk_toggle_button_set_active(rw.check, value ? 1 : 0);
    updating_checks_ = false;
    update_summary();
}

void MainWindow::on_destroy(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    self->alive_.store(false);
    self->cancel_flag_.store(true);
    self->gtk_.gtk_main_quit();
}

void MainWindow::on_nav_clicked(void*, void* data) {
    auto* ctx = static_cast<NavButtonCtx*>(data);
    if (ctx && ctx->self) ctx->self->switch_page(ctx->page_name);
}

void MainWindow::on_scan_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_scan(); }
void MainWindow::on_clean_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_clean(); }
void MainWindow::on_cancel_clicked(void*, void* data) { static_cast<MainWindow*>(data)->cancel_flag_.store(true); }
void MainWindow::on_add_folder_clicked(void*, void* data) { static_cast<MainWindow*>(data)->add_custom_folder(); }
void MainWindow::on_export_log_clicked(void*, void* data) { static_cast<MainWindow*>(data)->export_log_report(); }
void MainWindow::on_select_all_clicked(void*, void* data) { static_cast<MainWindow*>(data)->set_all_selected(true); }
void MainWindow::on_deselect_all_clicked(void*, void* data) { static_cast<MainWindow*>(data)->set_all_selected(false); }
void MainWindow::on_clear_log_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    self->gtk_.gtk_text_buffer_set_text(self->log_buffer_, "", 0);
}
void MainWindow::on_checkbox_toggled(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    if (!self->updating_checks_) self->update_summary();
}

void MainWindow::on_large_browse_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    fs::path p;
    if (self->pick_folder_dialog("Chọn thư mục quét tệp lớn", p)) {
        self->large_scan_root_ = p;
        self->gtk_.gtk_label_set_text(self->large_path_label_, p.string().c_str());
    }
}
void MainWindow::on_large_scan_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_large_scan(); }
void MainWindow::on_large_trash_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    self->handle_file_action(self->large_rows_, true, "tệp lớn", self->large_status_label_,
        [self]() { self->start_large_scan(); });
}
void MainWindow::on_large_delete_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    self->handle_file_action(self->large_rows_, false, "tệp lớn", self->large_status_label_,
        [self]() { self->start_large_scan(); });
}

void MainWindow::on_dup_browse_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    fs::path p;
    if (self->pick_folder_dialog("Chọn thư mục tìm trùng lặp", p)) {
        self->dup_scan_root_ = p;
        self->gtk_.gtk_label_set_text(self->dup_path_label_, p.string().c_str());
    }
}
void MainWindow::on_dup_scan_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_duplicate_scan(); }
void MainWindow::on_dup_trash_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    self->handle_file_action(self->dup_rows_, true, "bản sao trùng lặp", self->dup_status_label_,
        [self]() { self->start_duplicate_scan(); });
}

void MainWindow::on_analyze_home_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_home_analyze(); }
void MainWindow::on_refresh_sysinfo_clicked(void*, void* data) { static_cast<MainWindow*>(data)->update_sysinfo_card(); }
void MainWindow::on_open_path_clicked(void*, void* data) {
    auto* ctx = static_cast<PathButtonCtx*>(data);
    if (ctx) open_in_file_manager(ctx->path);
}

} // namespace cleanup
