#include "ui.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unistd.h>

namespace fs = std::filesystem;

namespace cleanup {
namespace {

constexpr const char* kAppVersion = "2.0.0";
constexpr const char* kPublisher = "LoPhong Corporation";

bool detect_vietnamese_locale() {
    const char* vars[] = {"LC_ALL", "LC_MESSAGES", "LANGUAGE", "LANG"};
    for (const char* name : vars) {
        if (const char* val = std::getenv(name); val && *val != '\0') {
            std::string s(val);
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return s.starts_with("vi");
        }
    }
    return false;
}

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

std::string localized_cat_name(const CleanupCategory& cat, bool is_vi) {
    if (is_vi) return cat.name;
    if (cat.id == "trash") return "Trash";
    if (cat.id == "thumbnails") return "Thumbnails Cache";
    if (cat.id == "browsers") return "Browser Cache";
    if (cat.id == "dev_caches") return "Developer Tool Caches";
    if (cat.id == "flatpak_cache") return "Flatpak App Caches";
    if (cat.id == "app_cache") return "Other App Caches (~/.cache)";
    if (cat.id == "tmp_files") return "Temporary Files (/tmp)";
    if (cat.id == "crash_reports") return "Crash Reports (/var/crash)";
    return cat.name;
}

std::string localized_cat_desc(const CleanupCategory& cat, bool is_vi) {
    if (is_vi) return cat.description;
    if (cat.id == "trash") return "Permanently remove files in Trash (~/.local/share/Trash).";
    if (cat.id == "thumbnails") return "Preview thumbnail cache (~/.cache/thumbnails). Safe to remove.";
    if (cat.id == "browsers") return "Firefox, Chrome, Chromium, Brave, Edge... (keeps logins).";
    if (cat.id == "dev_caches") return "pip, yarn, pnpm, npm, ccache, go-build, cargo, gradle caches...";
    if (cat.id == "flatpak_cache") return "Cache directories for Flatpak apps (~/.var/app/*/cache).";
    if (cat.id == "app_cache") return "Other caches in ~/.cache (skips fontconfig, dconf, ibus...).";
    if (cat.id == "tmp_files") return "Regular files in /tmp owned by you and older than threshold.";
    if (cat.id == "crash_reports") return "Your crash report files in /var/crash.";
    return cat.description;
}

const char* kDarkCss = R"CSS(
window, .app-bg {
    background-color: #0c0d10;
    color: #dfe4ec;
    font-family: "Inter", "Ubuntu", "Noto Sans", sans-serif;
}

headerbar {
    background: #12151a;
    border-bottom: 1px solid #262c36;
    color: #e6ebf2;
    padding: 3px 10px;
    min-height: 44px;
}

headerbar .title { font-weight: 800; font-size: 13.5px; color: #f3f5f8; letter-spacing: 0.4px; }
headerbar .subtitle { font-size: 10px; color: #7e8794; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }

headerbar button.titlebutton {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 4px;
    padding: 4px;
    min-width: 24px;
    min-height: 24px;
    color: #b5becb;
    box-shadow: none;
    transition: all 140ms ease;
}
headerbar button.titlebutton:hover { background: #232833; border-color: #353d4b; }
headerbar button.titlebutton.close:hover { background: #dc2626; border-color: #ef4444; color: #ffffff; }

.sidebar {
    background-color: #101217;
    border-right: 1px solid #232933;
    padding: 10px 8px;
}

.brand-box {
    padding: 6px 8px 12px 8px;
    border-bottom: 1px solid #222730;
    margin-bottom: 6px;
}
.brand-name { font-size: 13px; font-weight: 800; color: #f4f4f5; letter-spacing: 0.3px; }
.brand-ver { font-size: 9.5px; color: #a1a1aa; font-weight: 700; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }

button.nav-btn {
    background: transparent;
    border: 1px solid transparent;
    border-left: 2px solid transparent;
    border-radius: 5px;
    padding: 7px 10px;
    color: #8f949e;
    font-weight: 600;
    font-size: 12px;
    box-shadow: none;
    text-shadow: none;
    transition: all 160ms ease;
}
button.nav-btn:hover { background: #181a1f; color: #f4f4f5; border-color: #272b33; }
button.nav-btn.nav-active {
    background: #1d2026;
    border-color: #343942;
    border-left: 2px solid #d4d4d8;
    color: #f4f4f5;
}

.sidebar-footer {
    border-top: 1px solid #22252b;
    padding: 8px 4px 2px 4px;
}

.gpl-pill {
    font-size: 9.5px;
    font-weight: 700;
    font-family: "JetBrains Mono", "Ubuntu Mono", monospace;
    color: #d4d4d8;
    background-color: rgba(161, 161, 170, 0.12);
    border: 1px solid rgba(161, 161, 170, 0.32);
    border-radius: 4px;
    padding: 2px 7px;
}

.card {
    background-color: #131519;
    border: 1px solid #272b33;
    border-radius: 6px;
    padding: 10px 14px;
    transition: border-color 160ms ease;
}
.card:hover { border-color: #3a404a; }

.kpi-card-emerald { border-top: 2px solid #a1a1aa; }
.kpi-card-cyan { border-top: 2px solid #71717a; }
.kpi-card-violet { border-top: 2px solid #d4d4d8; }

.about-hero {
    background: linear-gradient(135deg, #181b20, #111317);
    border: 1px solid #30353f;
    border-left: 3px solid #a1a1aa;
    border-radius: 6px;
    padding: 18px 22px;
}
.about-title { font-size: 20px; font-weight: 800; color: #f8fafc; letter-spacing: 0.4px; }
.about-sub { font-size: 12px; color: #9ca3af; }

.chip {
    background-color: #1c1f26;
    border: 1px solid #323741;
    border-radius: 4px;
    padding: 2px 9px;
    font-size: 10.5px;
    font-weight: 700;
    font-family: "JetBrains Mono", "Ubuntu Mono", monospace;
    color: #d4d4d8;
}

.metric-title { font-size: 9.5px; font-weight: 700; color: #8b919c; letter-spacing: 0.8px; }
.metric-value { font-size: 21px; font-weight: 800; color: #e4e4e7; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }
.metric-value-violet { font-size: 21px; font-weight: 800; color: #d4d4d8; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }
.metric-value-warn { font-size: 14px; font-weight: 700; color: #f4f4f5; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }
.muted { font-size: 11px; color: #8b919c; }
.section-title { font-size: 12px; font-weight: 700; color: #e4e4e7; letter-spacing: 0.3px; }
.kv-key { font-size: 11.5px; color: #8b919c; font-weight: 600; }
.kv-val { font-size: 11.5px; color: #f4f4f5; font-weight: 600; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }

list {
    background-color: #131519;
    border: 1px solid #272b33;
    border-radius: 6px;
}
list row {
    background-color: transparent;
    border-bottom: 1px solid #1e2127;
    padding: 0;
    transition: background-color 120ms ease;
}
list row:last-child { border-bottom: none; }
list row:hover { background-color: #1b1e24; }

.dup-header { background-color: #101215; border-top: 1px solid #272b33; border-bottom: 1px solid #272b33; padding: 4px 12px; }
.dup-header-label { font-size: 10.5px; font-weight: 700; color: #d4d4d8; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }

.cat-name { font-size: 12px; font-weight: 600; color: #f4f4f5; }
.cat-desc { font-size: 10.5px; color: #8b919c; }
.cat-size { font-size: 12px; font-weight: 700; color: #e4e4e7; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }
.cat-count { font-size: 10px; color: #71717a; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; }

.cmd-box {
    font-family: "JetBrains Mono", "Ubuntu Mono", monospace;
    font-size: 10.5px;
    color: #d4d4d8;
    background-color: #0b0c0f;
    border: 1px solid #272b33;
    border-radius: 4px;
    padding: 4px 8px;
}

.badge-risky {
    background-color: rgba(239, 68, 68, 0.14);
    color: #f87171;
    border: 1px solid rgba(239, 68, 68, 0.4);
    border-radius: 3px;
    padding: 1px 6px;
    font-size: 9px;
    font-weight: 700;
}
.badge-keep {
    background-color: rgba(161, 161, 170, 0.14);
    color: #d4d4d8;
    border: 1px solid rgba(161, 161, 170, 0.35);
    border-radius: 3px;
    padding: 1px 6px;
    font-size: 9px;
    font-weight: 700;
}

button {
    border-radius: 5px;
    padding: 5px 11px;
    font-weight: 600;
    font-size: 11.5px;
    border: 1px solid #323741;
    background: #1c1f26;
    color: #e4e4e7;
    box-shadow: none;
    text-shadow: none;
    transition: all 140ms ease;
}
button:hover { background: #272b34; border-color: #4b525e; }
button:disabled { opacity: 0.38; }

button.primary-btn {
    background: #3f444e;
    border-color: #6b7280;
    color: #f8fafc;
}
button.primary-btn:hover { background: #525866; border-color: #9ca3af; }

button.danger-btn {
    background: #d4d4d8;
    border-color: #f4f4f5;
    color: #0c0d10;
    font-weight: 700;
}
button.danger-btn:hover { background: #f4f4f5; color: #09090b; }

button.red-btn { background: #5c1919; border-color: #dc2626; color: #fecaca; }
button.red-btn:hover { background: #dc2626; color: #ffffff; }

button.ghost-btn { background: transparent; border-color: #2e323b; color: #9ca3af; padding: 3px 9px; font-size: 11px; }
button.ghost-btn:hover { background: #1d2026; color: #f4f4f5; border-color: #464c57; }

progressbar trough { background-color: #0a0b0e; border: 1px solid #272b33; border-radius: 3px; min-height: 7px; }
progressbar progress { background: linear-gradient(90deg, #71717a, #d4d4d8); border-radius: 2px; min-height: 7px; transition: all 220ms ease; }
progressbar.disk-bar progress { background: linear-gradient(90deg, #52525b, #a1a1aa); }
progressbar.disk-bar-high progress { background: linear-gradient(90deg, #991b1b, #ef4444); }
spinner { color: #d4d4d8; }

textview, textview text { background-color: #0a0b0e; color: #a1a1aa; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; font-size: 10.5px; }
scrolledwindow.log-wrap { border: 1px solid #272b33; border-radius: 5px; background-color: #0a0b0e; }

checkbutton { color: #d4d4d8; font-size: 11.5px; }
checkbutton check { background-color: #0c0d10; border: 1px solid #4b525e; border-radius: 3px; transition: all 120ms ease; }
checkbutton check:checked { background-color: #d4d4d8; border-color: #f4f4f5; color: #0c0d10; }
)CSS";

const char* kLightCss = R"CSS(
window, .app-bg {
    background-color: #f3f6fb;
    color: #0f172a;
    font-family: "Inter", "Ubuntu", "Noto Sans", sans-serif;
}

headerbar {
    background: #ffffff;
    border-bottom: 1px solid #e2e8f0;
    color: #0f172a;
    padding: 3px 10px;
    min-height: 44px;
}

headerbar .title { font-weight: 700; font-size: 13.5px; color: #0f172a; }
headerbar .subtitle { font-size: 10.5px; color: #64748b; }

headerbar button.titlebutton {
    background: transparent;
    border: none;
    border-radius: 999px;
    padding: 4px;
    min-width: 24px;
    min-height: 24px;
    color: #334155;
    box-shadow: none;
    transition: all 150ms ease;
}
headerbar button.titlebutton:hover { background: #e2e8f0; }
headerbar button.titlebutton.close:hover { background: #ef4444; color: #ffffff; }

.sidebar {
    background-color: #ffffff;
    border-right: 1px solid #e2e8f0;
    padding: 10px 8px;
}

.brand-box {
    padding: 6px 8px 12px 8px;
    border-bottom: 1px solid #e2e8f0;
    margin-bottom: 6px;
}
.brand-name { font-size: 13px; font-weight: 800; color: #0f172a; }
.brand-ver { font-size: 10px; color: #059669; font-weight: 700; }

button.nav-btn {
    background: transparent;
    border: 1px solid transparent;
    border-radius: 10px;
    padding: 8px 10px;
    color: #475569;
    font-weight: 600;
    font-size: 12px;
    box-shadow: none;
    text-shadow: none;
    transition: all 190ms cubic-bezier(0.2, 0.8, 0.2, 1);
}
button.nav-btn:hover { background: #f1f5f9; color: #0f172a; }
button.nav-btn.nav-active {
    background: linear-gradient(90deg, rgba(16, 185, 129, 0.14), rgba(6, 182, 212, 0.10));
    border-color: rgba(5, 150, 105, 0.35);
    color: #047857;
}

.sidebar-footer { border-top: 1px solid #e2e8f0; padding: 8px 4px 2px 4px; }
.gpl-pill { font-size: 9.5px; font-weight: 700; color: #047857; background-color: #dcfce7; border: 1px solid #86efac; border-radius: 999px; padding: 2px 7px; }

.card { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 12px; padding: 10px 14px; transition: all 180ms ease; }
.card:hover { border-color: #cbd5e1; }
.kpi-card-emerald { border-top: 2px solid #10b981; }
.kpi-card-cyan { border-top: 2px solid #0284c7; }
.kpi-card-violet { border-top: 2px solid #7c3aed; }

.about-hero { background: linear-gradient(135deg, #ecfeff, #ecfdf5); border: 1px solid #a7f3d0; border-radius: 14px; padding: 18px 22px; }
.about-title { font-size: 20px; font-weight: 800; color: #0f172a; }
.about-sub { font-size: 12px; color: #475569; }
.chip { background-color: #f1f5f9; border: 1px solid #cbd5e1; border-radius: 999px; padding: 3px 10px; font-size: 11px; font-weight: 600; color: #334155; }

.metric-title { font-size: 9.5px; font-weight: 700; color: #64748b; letter-spacing: 0.5px; }
.metric-value { font-size: 21px; font-weight: 800; color: #059669; }
.metric-value-violet { font-size: 21px; font-weight: 800; color: #7c3aed; }
.metric-value-warn { font-size: 14px; font-weight: 700; color: #0f172a; }
.muted { font-size: 11px; color: #64748b; }
.section-title { font-size: 12.5px; font-weight: 700; color: #1e293b; }
.kv-key { font-size: 11.5px; color: #64748b; font-weight: 600; }
.kv-val { font-size: 12px; color: #0f172a; font-weight: 600; }

list { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }
list row { background-color: transparent; border-bottom: 1px solid #f1f5f9; padding: 0; transition: background-color 140ms ease; }
list row:last-child { border-bottom: none; }
list row:hover { background-color: #f8fafc; }

.dup-header { background-color: #f1f5f9; border-top: 1px solid #e2e8f0; border-bottom: 1px solid #e2e8f0; padding: 4px 12px; }
.dup-header-label { font-size: 11px; font-weight: 700; color: #0284c7; }
.cat-name { font-size: 12px; font-weight: 600; color: #0f172a; }
.cat-desc { font-size: 10.5px; color: #64748b; }
.cat-size { font-size: 12px; font-weight: 700; color: #059669; }
.cat-count { font-size: 10px; color: #64748b; }

.cmd-box { font-family: "JetBrains Mono", "Ubuntu Mono", monospace; font-size: 10.5px; color: #0369a1; background-color: #f1f5f9; border: 1px solid #cbd5e1; border-radius: 7px; padding: 4px 8px; }
.badge-risky { background-color: #fef3c7; color: #b45309; border: 1px solid #fcd34d; border-radius: 6px; padding: 1px 6px; font-size: 9.5px; font-weight: 700; }
.badge-keep { background-color: #dcfce7; color: #15803d; border: 1px solid #86efac; border-radius: 6px; padding: 1px 6px; font-size: 9.5px; font-weight: 700; }

button { border-radius: 8px; padding: 5px 11px; font-weight: 600; font-size: 11.5px; border: 1px solid #cbd5e1; background: #f8fafc; color: #1e293b; box-shadow: none; text-shadow: none; transition: all 160ms ease; }
button:hover { background: #e2e8f0; }
button:disabled { opacity: 0.45; }
button.primary-btn { background: linear-gradient(135deg, #0284c7, #06b6d4); border-color: #0284c7; color: #ffffff; }
button.primary-btn:hover { background: linear-gradient(135deg, #0369a1, #0284c7); }
button.danger-btn { background: linear-gradient(135deg, #059669, #10b981); border-color: #059669; color: #ffffff; }
button.danger-btn:hover { background: linear-gradient(135deg, #047857, #059669); }
button.red-btn { background: #fef2f2; border-color: #ef4444; color: #b91c1c; }
button.red-btn:hover { background: #ef4444; color: #ffffff; }
button.ghost-btn { background: transparent; border-color: #cbd5e1; color: #475569; padding: 3px 9px; font-size: 11px; }
button.ghost-btn:hover { background: #e2e8f0; color: #0f172a; }

progressbar trough { background-color: #e2e8f0; border: 1px solid #cbd5e1; border-radius: 999px; min-height: 8px; }
progressbar progress { background: linear-gradient(90deg, #0284c7, #10b981); border-radius: 999px; min-height: 8px; transition: all 240ms ease; }
progressbar.disk-bar progress { background: linear-gradient(90deg, #0284c7, #7c3aed); }
progressbar.disk-bar-high progress { background: linear-gradient(90deg, #f59e0b, #ef4444); }
spinner { color: #059669; }

textview, textview text { background-color: #f8fafc; color: #334155; font-family: "JetBrains Mono", "Ubuntu Mono", monospace; font-size: 10.5px; }
scrolledwindow.log-wrap { border: 1px solid #e2e8f0; border-radius: 10px; background-color: #f8fafc; }

checkbutton { color: #1e293b; font-size: 11.5px; }
checkbutton check { background-color: #ffffff; border: 1px solid #94a3b8; border-radius: 5px; transition: all 140ms ease; }
checkbutton check:checked { background-color: #10b981; border-color: #059669; color: #ffffff; }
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
    if (css_provider_ && gtk_.g_object_unref) {
        gtk_.g_object_unref(css_provider_);
    }
}

fs::path MainWindow::resolve_assets_dir() const {
    char buf[4096] = {};
    ssize_t len = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    std::error_code ec;
    if (len > 0) {
        fs::path exe_dir = fs::path(std::string(buf, static_cast<std::size_t>(len))).parent_path();
        if (fs::is_directory(exe_dir / "assets/icons", ec)) return exe_dir / "assets/icons";
        if (fs::is_directory(exe_dir.parent_path() / "share/justoptimize/assets/icons", ec))
            return exe_dir.parent_path() / "share/justoptimize/assets/icons";
        if (fs::is_directory(exe_dir.parent_path() / "share/cleanup-tool/assets/icons", ec))
            return exe_dir.parent_path() / "share/cleanup-tool/assets/icons";
        if (fs::is_directory(exe_dir.parent_path() / "assets/icons", ec)) return exe_dir.parent_path() / "assets/icons";
    }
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

void* MainWindow::make_nav_button(const std::string& page_name, const std::string& label, const std::string& svg_file) {
    void* btn = gtk_.gtk_button_new();
    gtk_.add_class(btn, "nav-btn");
    void* box = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 9);
    void* lbl = gtk_.gtk_label_new(label.c_str());
    gtk_.gtk_label_set_xalign(lbl, 0.0f);
    gtk_.gtk_box_pack_start(box, make_svg_image(svg_file, 17), 0, 0, 0);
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
        if (ctx->page_name == page_name) gtk_.add_class(ctx->button, "nav-active");
        else gtk_.remove_class(ctx->button, "nav-active");
    }
    if (page_name == "sysinfo") update_sysinfo_card();
    else if (page_name == "optimize") refresh_optimize_tab();
}

void MainWindow::toggle_theme() {
    dark_mode_ = !dark_mode_;
    settings_.dark_mode = dark_mode_;
    settings_.save();
    apply_css();
    gtk_.gtk_button_set_label(theme_btn_, dark_mode_ ? tr("Giao diện Sáng", "Light Theme") : tr("Giao diện Tối", "Dark Theme"));
    if (set_theme_combo_) {
        gtk_.gtk_combo_box_set_active(set_theme_combo_, dark_mode_ ? 0 : 1);
    }
}

void MainWindow::apply_css() {
    void* screen = gtk_.gdk_screen_get_default();
    if (!screen) return;
    if (css_provider_) {
        gtk_.gtk_style_context_remove_provider_for_screen(screen, css_provider_);
        gtk_.g_object_unref(css_provider_);
        css_provider_ = nullptr;
    }
    css_provider_ = gtk_.gtk_css_provider_new();
    gtk_.gtk_css_provider_load_from_data(css_provider_, dark_mode_ ? kDarkCss : kLightCss, -1, nullptr);
    gtk_.gtk_style_context_add_provider_for_screen(screen, css_provider_, gtkdyn::GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

void MainWindow::copy_to_clipboard(const std::string& text, const std::string& label) {
    void* display = gtk_.gdk_display_get_default();
    void* atom = gtk_.gdk_atom_intern("CLIPBOARD", 0);
    if (display && atom) {
        void* cb = gtk_.gtk_clipboard_get_for_display(display, atom);
        if (cb) {
            gtk_.gtk_clipboard_set_text(cb, text.c_str(), -1);
            std::string msg = std::string(tr("Đã sao chép lệnh: ", "Copied command: ")) + label;
            gtk_.gtk_label_set_text(opt_status_label_, msg.c_str());
            append_log(msg);
        }
    }
}

void MainWindow::post_to_ui(std::function<void()> fn) {
    if (!alive_.load()) return;
    auto* task = new IdleTask{[this, f = std::move(fn)]() {
        if (alive_.load()) f();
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
    settings_.load();
    dark_mode_ = settings_.dark_mode;
    if (settings_.language == "vi") is_vi_ = true;
    else if (settings_.language == "en") is_vi_ = false;
    else is_vi_ = detect_vietnamese_locale();
    assets_dir_ = resolve_assets_dir();
    categories_ = create_default_categories();
    apply_settings_to_categories();
    large_scan_root_ = get_home_dir();
    fs::path dl = get_home_dir() / "Downloads";
    std::error_code ec;
    dup_scan_root_ = fs::is_directory(dl, ec) ? dl : get_home_dir();

    apply_css();
    build_ui();
    update_disk_card();
    update_sysinfo_card();
    update_summary();
    update_health_card();
    append_log(std::string(tr("Sẵn sàng. Đã nạp ", "Ready. Loaded ")) + std::to_string(categories_.size()) + tr(" hạng mục.", " categories."));

    gtk_.gtk_widget_show_all(window_);
    gtk_.gtk_widget_set_sensitive(cancel_btn_, 0);
    gtk_.gtk_widget_hide(global_spinner_);
    switch_page("cleanup");

    if (settings_.auto_scan_on_start) {
        post_to_ui([this]() { start_scan(); });
    }

    gtk_.gtk_main();
    alive_.store(false);
    cancel_flag_.store(true);
    if (worker_.joinable()) worker_.join();
    return 0;
}

void MainWindow::clear_listbox(void* listbox) {
    while (void* row = gtk_.gtk_list_box_get_row_at_index(listbox, 0)) {
        gtk_.gtk_container_remove(listbox, row);
    }
}

void MainWindow::build_ui() {
    window_ = gtk_.gtk_window_new(gtkdyn::GTK_WINDOW_TOPLEVEL);
    gtk_.gtk_window_set_title(window_, "JustOptimize");
    gtk_.gtk_window_set_default_size(window_, 980, 630);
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
    gtk_.gtk_header_bar_set_title(header, "JustOptimize");
    gtk_.gtk_header_bar_set_subtitle(header, "LoPhong Corporation • C++20 / GTK3");

    global_spinner_ = gtk_.gtk_spinner_new();
    gtk_.gtk_widget_set_margin_end(global_spinner_, 6);
    gtk_.gtk_header_bar_pack_end(header, global_spinner_);

    cancel_btn_ = gtk_.gtk_button_new_with_label(tr("Hủy", "Cancel"));
    gtk_.add_class(cancel_btn_, "ghost-btn");
    gtk_.connect(cancel_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_cancel_clicked), this);
    gtk_.gtk_header_bar_pack_end(header, cancel_btn_);

    add_folder_btn_ = gtk_.gtk_button_new_with_label(tr("+ Thư mục", "+ Folder"));
    gtk_.add_class(add_folder_btn_, "ghost-btn");
    gtk_.connect(add_folder_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_add_folder_clicked), this);
    gtk_.gtk_header_bar_pack_end(header, add_folder_btn_);
    gtk_.gtk_window_set_titlebar(window_, header);

    // Shell: Sidebar + Animated GtkStack
    void* shell = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_.gtk_container_add(window_, shell);

    void* sidebar = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 4);
    gtk_.add_class(sidebar, "sidebar");
    gtk_.gtk_widget_set_size_request(sidebar, 182, -1);
    gtk_.gtk_box_pack_start(shell, sidebar, 0, 0, 0);

    // Brand
    void* brand = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 9);
    gtk_.add_class(brand, "brand-box");
    gtk_.gtk_box_pack_start(brand, make_svg_image("logo.svg", 30), 0, 0, 0);
    void* brand_txt = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
    void* bn = gtk_.gtk_label_new("JustOptimize");
    gtk_.gtk_label_set_xalign(bn, 0.0f);
    gtk_.add_class(bn, "brand-name");
    void* bv = gtk_.gtk_label_new((std::string("v") + kAppVersion + " • IND").c_str());
    gtk_.gtk_label_set_xalign(bv, 0.0f);
    gtk_.add_class(bv, "brand-ver");
    gtk_.gtk_box_pack_start(brand_txt, bn, 0, 0, 0);
    gtk_.gtk_box_pack_start(brand_txt, bv, 0, 0, 0);
    gtk_.gtk_box_pack_start(brand, brand_txt, 1, 1, 0);
    gtk_.gtk_box_pack_start(sidebar, brand, 0, 0, 0);

    // Navigation
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("cleanup", tr("Dọn dẹp", "Cleanup"), "broom.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("optimize", tr("Tối ưu", "Optimize"), "zap.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("large", tr("Tệp lớn", "Large Files"), "hard-drive.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("dups", tr("Trùng lặp", "Duplicates"), "copy.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("sysinfo", tr("Hệ thống", "System"), "cpu.svg"), 0, 0, 0);

    void* spacer = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 0);
    gtk_.gtk_widget_set_vexpand(spacer, 1);
    gtk_.gtk_box_pack_start(sidebar, spacer, 1, 1, 0);

    theme_btn_ = gtk_.gtk_button_new_with_label(tr("Giao diện Sáng", "Light Theme"));
    gtk_.add_class(theme_btn_, "ghost-btn");
    gtk_.connect(theme_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_theme_clicked), this);
    gtk_.gtk_box_pack_start(sidebar, theme_btn_, 0, 0, 3);

    gtk_.gtk_box_pack_start(sidebar, make_nav_button("settings", tr("Cài đặt", "Settings"), "settings.svg"), 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, make_nav_button("about", tr("Giới thiệu", "About"), "info.svg"), 0, 0, 2);

    void* sfooter = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 3);
    gtk_.add_class(sfooter, "sidebar-footer");
    void* pub_lbl = gtk_.gtk_label_new(kPublisher);
    gtk_.gtk_label_set_xalign(pub_lbl, 0.0f);
    gtk_.add_class(pub_lbl, "cat-count");
    void* gpl_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 6);
    void* gpl = gtk_.gtk_label_new("GPL-3.0");
    gtk_.add_class(gpl, "gpl-pill");
    gtk_.gtk_box_pack_start(gpl_row, make_svg_image("shield.svg", 13), 0, 0, 0);
    gtk_.gtk_box_pack_start(gpl_row, gpl, 0, 0, 0);
    gtk_.gtk_box_pack_start(sfooter, pub_lbl, 0, 0, 0);
    gtk_.gtk_box_pack_start(sfooter, gpl_row, 0, 0, 0);
    gtk_.gtk_box_pack_start(sidebar, sfooter, 0, 0, 0);

    // Animated Stack
    stack_ = gtk_.gtk_stack_new();
    gtk_.gtk_stack_set_transition_type(stack_, gtkdyn::GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    gtk_.gtk_stack_set_transition_duration(stack_, 220);
    gtk_.gtk_widget_set_hexpand(stack_, 1);
    gtk_.gtk_widget_set_vexpand(stack_, 1);

    gtk_.gtk_stack_add_titled(stack_, build_cleanup_tab(), "cleanup", "Dọn dẹp");
    gtk_.gtk_stack_add_titled(stack_, build_optimize_tab(), "optimize", "Tối ưu");
    gtk_.gtk_stack_add_titled(stack_, build_large_files_tab(), "large", "Tệp lớn");
    gtk_.gtk_stack_add_titled(stack_, build_duplicates_tab(), "dups", "Trùng lặp");
    gtk_.gtk_stack_add_titled(stack_, build_sysinfo_tab(), "sysinfo", "Hệ thống");
    gtk_.gtk_stack_add_titled(stack_, build_settings_tab(), "settings", "Cài đặt");
    gtk_.gtk_stack_add_titled(stack_, build_about_tab(), "about", "Giới thiệu");

    gtk_.gtk_box_pack_start(shell, stack_, 1, 1, 0);
}

void* MainWindow::build_cleanup_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 8);
    gtk_.gtk_widget_set_margin_start(root, 14);
    gtk_.gtk_widget_set_margin_end(root, 14);
    gtk_.gtk_widget_set_margin_top(root, 10);
    gtk_.gtk_widget_set_margin_bottom(root, 10);

    // 3 KPI Cards strip
    void* top_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_.gtk_box_pack_start(root, top_row, 0, 0, 0);

    void* disk_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 4);
    gtk_.add_class(disk_card, "card");
    gtk_.add_class(disk_card, "kpi-card-cyan");
    gtk_.gtk_widget_set_hexpand(disk_card, 1);
    void* disk_title = gtk_.gtk_label_new(tr("Ổ ĐĨA ($HOME)", "DISK ($HOME)"));
    gtk_.gtk_label_set_xalign(disk_title, 0.0f);
    gtk_.add_class(disk_title, "metric-title");
    disk_stats_label_ = gtk_.gtk_label_new(tr("Đang đọc...", "Reading..."));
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
    gtk_.add_class(reclaim_card, "kpi-card-emerald");
    gtk_.gtk_widget_set_size_request(reclaim_card, 190, -1);
    void* reclaim_title = gtk_.gtk_label_new(tr("SẼ GIẢI PHÓNG", "RECLAIMABLE"));
    gtk_.gtk_label_set_xalign(reclaim_title, 0.0f);
    gtk_.add_class(reclaim_title, "metric-title");
    reclaim_value_label_ = gtk_.gtk_label_new("0 B");
    gtk_.gtk_label_set_xalign(reclaim_value_label_, 0.0f);
    gtk_.add_class(reclaim_value_label_, "metric-value");
    reclaim_sub_label_ = gtk_.gtk_label_new(tr("0 tệp đã chọn", "0 files selected"));
    gtk_.gtk_label_set_xalign(reclaim_sub_label_, 0.0f);
    gtk_.add_class(reclaim_sub_label_, "muted");
    gtk_.gtk_box_pack_start(reclaim_card, reclaim_title, 0, 0, 0);
    gtk_.gtk_box_pack_start(reclaim_card, reclaim_value_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(reclaim_card, reclaim_sub_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(top_row, reclaim_card, 0, 0, 0);

    void* health_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 2);
    gtk_.add_class(health_card, "card");
    gtk_.add_class(health_card, "kpi-card-violet");
    gtk_.gtk_widget_set_size_request(health_card, 165, -1);
    void* h_title = gtk_.gtk_label_new(tr("SỨC KHỎE MÁY", "HEALTH SCORE"));
    gtk_.gtk_label_set_xalign(h_title, 0.0f);
    gtk_.add_class(h_title, "metric-title");
    health_value_label_ = gtk_.gtk_label_new("—/100");
    gtk_.gtk_label_set_xalign(health_value_label_, 0.0f);
    gtk_.add_class(health_value_label_, "metric-value-violet");
    health_sub_label_ = gtk_.gtk_label_new(tr("Đang đánh giá...", "Calculating..."));
    gtk_.gtk_label_set_xalign(health_sub_label_, 0.0f);
    gtk_.add_class(health_sub_label_, "muted");
    gtk_.gtk_box_pack_start(health_card, h_title, 0, 0, 0);
    gtk_.gtk_box_pack_start(health_card, health_value_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(health_card, health_sub_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(top_row, health_card, 0, 0, 0);

    // Categories
    void* cat_header = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 6);
    void* cat_title = gtk_.gtk_label_new(tr("Hạng mục dọn dẹp", "Cleanup Categories"));
    gtk_.add_class(cat_title, "section-title");
    gtk_.gtk_box_pack_start(cat_header, cat_title, 0, 0, 0);
    deselect_all_btn_ = gtk_.gtk_button_new_with_label(tr("Bỏ chọn", "None"));
    gtk_.add_class(deselect_all_btn_, "ghost-btn");
    gtk_.connect(deselect_all_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_deselect_all_clicked), this);
    select_all_btn_ = gtk_.gtk_button_new_with_label(tr("Chọn hết", "All"));
    gtk_.add_class(select_all_btn_, "ghost-btn");
    gtk_.connect(select_all_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_select_all_clicked), this);
    gtk_.gtk_box_pack_end(cat_header, deselect_all_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_end(cat_header, select_all_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, cat_header, 0, 0, 0);

    void* list_scroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(list_scroll, gtkdyn::GTK_POLICY_NEVER, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_vexpand(list_scroll, 1);
    gtk_.gtk_widget_set_size_request(list_scroll, -1, 175);
    list_box_ = gtk_.gtk_list_box_new();
    gtk_.gtk_list_box_set_selection_mode(list_box_, gtkdyn::GTK_SELECTION_NONE);
    gtk_.gtk_container_add(list_scroll, list_box_);
    gtk_.gtk_box_pack_start(root, list_scroll, 1, 1, 0);
    rebuild_category_rows();

    status_label_ = gtk_.gtk_label_new(tr("Sẵn sàng.", "Ready."));
    gtk_.gtk_label_set_xalign(status_label_, 0.0f);
    gtk_.add_class(status_label_, "muted");
    progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, progress_bar_, 0, 0, 0);

    void* action_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    dry_run_check_ = gtk_.gtk_check_button_new_with_label(tr("Xem trước (Dry Run - không xóa thật)", "Dry Run (preview without deleting)"));
    gtk_.gtk_toggle_button_set_active(dry_run_check_, settings_.dry_run_default ? 1 : 0);
    gtk_.gtk_box_pack_start(action_row, dry_run_check_, 0, 0, 0);

    clean_btn_ = gtk_.gtk_button_new_with_label(tr("Dọn dẹp ngay", "Clean Now"));
    gtk_.add_class(clean_btn_, "danger-btn");
    gtk_.gtk_widget_set_size_request(clean_btn_, 126, 32);
    gtk_.connect(clean_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_clean_clicked), this);

    scan_btn_ = gtk_.gtk_button_new_with_label(tr("Quét lại", "Rescan"));
    gtk_.add_class(scan_btn_, "primary-btn");
    gtk_.gtk_widget_set_size_request(scan_btn_, 100, 32);
    gtk_.connect(scan_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_scan_clicked), this);

    gtk_.gtk_box_pack_end(action_row, clean_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_end(action_row, scan_btn_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, action_row, 0, 0, 0);

    void* log_header = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 6);
    void* log_title = gtk_.gtk_label_new(tr("Nhật ký", "Activity Log"));
    gtk_.add_class(log_title, "section-title");
    void* clear_log_btn = gtk_.gtk_button_new_with_label(tr("Xóa", "Clear"));
    gtk_.add_class(clear_log_btn, "ghost-btn");
    gtk_.connect(clear_log_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_clear_log_clicked), this);
    void* export_btn = gtk_.gtk_button_new_with_label(tr("Xuất .txt", "Export .txt"));
    gtk_.add_class(export_btn, "ghost-btn");
    gtk_.connect(export_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_export_log_clicked), this);
    gtk_.gtk_box_pack_start(log_header, log_title, 0, 0, 0);
    gtk_.gtk_box_pack_end(log_header, clear_log_btn, 0, 0, 0);
    gtk_.gtk_box_pack_end(log_header, export_btn, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, log_header, 0, 0, 0);

    void* log_scroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(log_scroll, gtkdyn::GTK_POLICY_AUTOMATIC, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_size_request(log_scroll, -1, 82);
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

void* MainWindow::build_optimize_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 9);
    gtk_.gtk_widget_set_margin_start(root, 14);
    gtk_.gtk_widget_set_margin_end(root, 14);
    gtk_.gtk_widget_set_margin_top(root, 10);
    gtk_.gtk_widget_set_margin_bottom(root, 10);

    // Quick optimize card
    void* quick_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_.add_class(quick_card, "card");
    gtk_.add_class(quick_card, "kpi-card-emerald");
    gtk_.gtk_box_pack_start(quick_card, make_svg_image("zap.svg", 22), 0, 0, 0);

    void* qcol = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
    gtk_.gtk_widget_set_hexpand(qcol, 1);
    void* qtitle = gtk_.gtk_label_new(tr("TỐI ƯU NHANH (KHÔNG CẦN QUYỀN ROOT)", "QUICK OPTIMIZE (NO ROOT REQUIRED)"));
    gtk_.gtk_label_set_xalign(qtitle, 0.0f);
    gtk_.add_class(qtitle, "metric-title");
    opt_status_label_ = gtk_.gtk_label_new(tr(
        "Làm mới font cache, dọn tệp .trashinfo lỗi, đóng app ngốn RAM và quản lý khởi động.",
        "Rebuild font cache, fix orphaned .trashinfo, close RAM-heavy apps & manage startup."));
    gtk_.gtk_label_set_xalign(opt_status_label_, 0.0f);
    gtk_.gtk_label_set_ellipsize(opt_status_label_, 3);
    gtk_.add_class(opt_status_label_, "muted");
    gtk_.gtk_box_pack_start(qcol, qtitle, 0, 0, 0);
    gtk_.gtk_box_pack_start(qcol, opt_status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(quick_card, qcol, 1, 1, 0);

    void* font_btn = gtk_.gtk_button_new_with_label(tr("Làm mới Font", "Font Cache"));
    gtk_.connect(font_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_opt_font_clicked), this);
    void* trash_fix_btn = gtk_.gtk_button_new_with_label(tr("Sửa TrashInfo", "Fix TrashInfo"));
    gtk_.connect(trash_fix_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_opt_trashinfo_clicked), this);
    void* refresh_btn = gtk_.gtk_button_new_with_label(tr("Làm mới", "Refresh"));
    gtk_.add_class(refresh_btn, "primary-btn");
    gtk_.connect(refresh_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_opt_refresh_clicked), this);
    gtk_.gtk_box_pack_start(quick_card, font_btn, 0, 0, 0);
    gtk_.gtk_box_pack_start(quick_card, trash_fix_btn, 0, 0, 0);
    gtk_.gtk_box_pack_start(quick_card, refresh_btn, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, quick_card, 0, 0, 0);

    // Split row: Top RAM processes | Startup apps
    void* mid_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_.gtk_widget_set_vexpand(mid_row, 1);

    // Left: Top RAM processes
    void* proc_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 5);
    void* pt = gtk_.gtk_label_new(tr("Tiến trình tốn RAM nhất (của bạn)", "Top RAM Processes (Yours)"));
    gtk_.gtk_label_set_xalign(pt, 0.0f);
    gtk_.add_class(pt, "section-title");
    void* pscroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(pscroll, gtkdyn::GTK_POLICY_NEVER, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_vexpand(pscroll, 1);
    proc_list_box_ = gtk_.gtk_list_box_new();
    gtk_.gtk_list_box_set_selection_mode(proc_list_box_, gtkdyn::GTK_SELECTION_NONE);
    gtk_.gtk_container_add(pscroll, proc_list_box_);
    gtk_.gtk_box_pack_start(proc_col, pt, 0, 0, 0);
    gtk_.gtk_box_pack_start(proc_col, pscroll, 1, 1, 0);
    gtk_.gtk_box_pack_start(mid_row, proc_col, 1, 1, 0);

    // Right: Startup apps
    void* st_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 5);
    void* stt = gtk_.gtk_label_new(tr("Khởi động cùng hệ thống (~/.config/autostart)", "Startup Apps (~/.config/autostart)"));
    gtk_.gtk_label_set_xalign(stt, 0.0f);
    gtk_.add_class(stt, "section-title");
    void* sscroll = gtk_.gtk_scrolled_window_new(nullptr, nullptr);
    gtk_.gtk_scrolled_window_set_policy(sscroll, gtkdyn::GTK_POLICY_NEVER, gtkdyn::GTK_POLICY_AUTOMATIC);
    gtk_.gtk_widget_set_vexpand(sscroll, 1);
    startup_list_box_ = gtk_.gtk_list_box_new();
    gtk_.gtk_list_box_set_selection_mode(startup_list_box_, gtkdyn::GTK_SELECTION_NONE);
    gtk_.gtk_container_add(sscroll, startup_list_box_);
    gtk_.gtk_box_pack_start(st_col, stt, 0, 0, 0);
    gtk_.gtk_box_pack_start(st_col, sscroll, 1, 1, 0);
    gtk_.gtk_box_pack_start(mid_row, st_col, 1, 1, 0);

    gtk_.gtk_box_pack_start(root, mid_row, 1, 1, 0);

    // Advanced sudo commands card (copy to clipboard only, never bypass sudo)
    void* adv_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 6);
    gtk_.add_class(adv_card, "card");
    void* at = gtk_.gtk_label_new(tr("TỐI ƯU NÂNG CAO (SAO CHÉP LỆNH CHẠY BẰNG SUDO)", "ADVANCED OPTIMIZE (COPY SUDO COMMANDS)"));
    gtk_.gtk_label_set_xalign(at, 0.0f);
    gtk_.add_class(at, "metric-title");
    gtk_.gtk_box_pack_start(adv_card, at, 0, 0, 0);

    auto add_cmd_row = [&](const std::string& label, const std::string& cmd) {
        void* r = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
        void* l = gtk_.gtk_label_new(label.c_str());
        gtk_.gtk_label_set_xalign(l, 0.0f);
        gtk_.gtk_widget_set_size_request(l, 155, -1);
        gtk_.add_class(l, "kv-key");
        void* c = gtk_.gtk_label_new(cmd.c_str());
        gtk_.gtk_label_set_xalign(c, 0.0f);
        gtk_.gtk_label_set_ellipsize(c, 3);
        gtk_.add_class(c, "cmd-box");
        auto ctx = std::make_unique<CopyCmdCtx>(CopyCmdCtx{this, cmd, label});
        void* copy_btn = gtk_.gtk_button_new_with_label("Copy");
        gtk_.add_class(copy_btn, "ghost-btn");
        gtk_.connect(copy_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_copy_cmd_clicked), ctx.get());
        copy_ctxs_.push_back(std::move(ctx));
        gtk_.gtk_box_pack_start(r, l, 0, 0, 0);
        gtk_.gtk_box_pack_start(r, c, 1, 1, 0);
        gtk_.gtk_box_pack_start(r, copy_btn, 0, 0, 0);
        gtk_.gtk_box_pack_start(adv_card, r, 0, 0, 0);
    };

    add_cmd_row(tr("Xả page cache RAM:", "Drop RAM page cache:"), "sudo sh -c 'sync; echo 3 > /proc/sys/vm/drop_caches'");
    add_cmd_row(tr("Dọn log systemd >7d:", "Vacuum systemd logs:"), "sudo journalctl --vacuum-time=7d");
    add_cmd_row(tr("Tối ưu SSD (TRIM):", "SSD TRIM:"), "sudo fstrim -av");

    gtk_.gtk_box_pack_start(root, adv_card, 0, 0, 0);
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
    gtk_.add_class(card, "kpi-card-cyan");

    void* path_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 2);
    gtk_.gtk_widget_set_hexpand(path_col, 1);
    void* title = gtk_.gtk_label_new(tr("THƯ MỤC QUÉT TỆP LỚN", "LARGE FILES SCAN FOLDER"));
    gtk_.gtk_label_set_xalign(title, 0.0f);
    gtk_.add_class(title, "metric-title");
    large_path_label_ = gtk_.gtk_label_new(large_scan_root_.string().c_str());
    gtk_.gtk_label_set_xalign(large_path_label_, 0.0f);
    gtk_.gtk_label_set_ellipsize(large_path_label_, 2);
    gtk_.add_class(large_path_label_, "kv-val");
    gtk_.gtk_box_pack_start(path_col, title, 0, 0, 0);
    gtk_.gtk_box_pack_start(path_col, large_path_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(card, path_col, 1, 1, 0);

    void* browse_btn = gtk_.gtk_button_new_with_label(tr("Chọn...", "Browse..."));
    gtk_.connect(browse_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_large_browse_clicked), this);
    gtk_.gtk_box_pack_start(card, browse_btn, 0, 0, 0);

    large_threshold_combo_ = gtk_.gtk_combo_box_text_new();
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 10 MB");
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 50 MB");
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 100 MB");
    gtk_.gtk_combo_box_text_append_text(large_threshold_combo_, "≥ 500 MB");
    gtk_.gtk_combo_box_set_active(large_threshold_combo_, 1);
    gtk_.gtk_box_pack_start(card, large_threshold_combo_, 0, 0, 0);

    large_scan_btn_ = gtk_.gtk_button_new_with_label(tr("Quét", "Scan"));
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

    large_status_label_ = gtk_.gtk_label_new(tr("Nhấn \"Quét\" để tìm các tệp chiếm nhiều dung lượng nhất.", "Click \"Scan\" to find the largest files."));
    gtk_.gtk_label_set_xalign(large_status_label_, 0.0f);
    gtk_.add_class(large_status_label_, "muted");
    large_progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, large_status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, large_progress_bar_, 0, 0, 0);

    void* action_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    large_trash_btn_ = gtk_.gtk_button_new_with_label(tr("Bỏ vào Thùng rác", "Move to Trash"));
    gtk_.add_class(large_trash_btn_, "danger-btn");
    gtk_.connect(large_trash_btn_, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_large_trash_clicked), this);
    large_delete_btn_ = gtk_.gtk_button_new_with_label(tr("Xóa vĩnh viễn", "Delete Permanently"));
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
    gtk_.add_class(card, "kpi-card-violet");

    void* path_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 2);
    gtk_.gtk_widget_set_hexpand(path_col, 1);
    void* title = gtk_.gtk_label_new(tr("TÌM TỆP TRÙNG LẶP (SO SÁNH TỪNG BYTE)", "DUPLICATE FINDER (BYTE-EXACT)"));
    gtk_.gtk_label_set_xalign(title, 0.0f);
    gtk_.add_class(title, "metric-title");
    dup_path_label_ = gtk_.gtk_label_new(dup_scan_root_.string().c_str());
    gtk_.gtk_label_set_xalign(dup_path_label_, 0.0f);
    gtk_.gtk_label_set_ellipsize(dup_path_label_, 2);
    gtk_.add_class(dup_path_label_, "kv-val");
    gtk_.gtk_box_pack_start(path_col, title, 0, 0, 0);
    gtk_.gtk_box_pack_start(path_col, dup_path_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(card, path_col, 1, 1, 0);

    void* browse_btn = gtk_.gtk_button_new_with_label(tr("Chọn...", "Browse..."));
    gtk_.connect(browse_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_dup_browse_clicked), this);
    gtk_.gtk_box_pack_start(card, browse_btn, 0, 0, 0);

    dup_min_combo_ = gtk_.gtk_combo_box_text_new();
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 1 KB");
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 100 KB");
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 1 MB");
    gtk_.gtk_combo_box_text_append_text(dup_min_combo_, "≥ 10 MB");
    gtk_.gtk_combo_box_set_active(dup_min_combo_, 1);
    gtk_.gtk_box_pack_start(card, dup_min_combo_, 0, 0, 0);

    dup_scan_btn_ = gtk_.gtk_button_new_with_label(tr("Tìm", "Find"));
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

    dup_status_label_ = gtk_.gtk_label_new(tr("Mỗi nhóm giữ lại bản đầu tiên và tự chọn các bản sao trùng lặp.", "Each group keeps the first copy and selects duplicates automatically."));
    gtk_.gtk_label_set_xalign(dup_status_label_, 0.0f);
    gtk_.add_class(dup_status_label_, "muted");
    dup_progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, dup_status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, dup_progress_bar_, 0, 0, 0);

    void* action_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    dup_trash_btn_ = gtk_.gtk_button_new_with_label(tr("Bỏ bản trùng vào Thùng rác", "Move Duplicates to Trash"));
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
    gtk_.add_class(info_card, "kpi-card-cyan");

    void* info_hdr = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    void* info_title = gtk_.gtk_label_new(tr("THÔNG TIN HỆ THỐNG", "SYSTEM INFORMATION"));
    gtk_.add_class(info_title, "metric-title");
    void* refresh_btn = gtk_.gtk_button_new_with_label(tr("Làm mới", "Refresh"));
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

    gtk_.gtk_box_pack_start(info_card, make_kv_row(tr("Hệ điều hành:", "OS:"), sys_os_label_), 0, 0, 0);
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
    void* fld_title = gtk_.gtk_label_new(tr("Top thư mục chiếm dụng ($HOME)", "Top Space-Using Folders ($HOME)"));
    gtk_.add_class(fld_title, "section-title");
    analyze_btn_ = gtk_.gtk_button_new_with_label(tr("Phân tích ngay", "Analyze Now"));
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

    folder_status_label_ = gtk_.gtk_label_new(tr("Nhấn \"Phân tích ngay\" để đo dung lượng thư mục trong $HOME.", "Click \"Analyze Now\" to measure folder sizes in $HOME."));
    gtk_.gtk_label_set_xalign(folder_status_label_, 0.0f);
    gtk_.add_class(folder_status_label_, "muted");
    folder_progress_bar_ = gtk_.gtk_progress_bar_new();
    gtk_.gtk_box_pack_start(root, folder_status_label_, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, folder_progress_bar_, 0, 0, 0);
    return root;
}

void* MainWindow::build_settings_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 10);
    gtk_.gtk_widget_set_margin_start(root, 18);
    gtk_.gtk_widget_set_margin_end(root, 18);
    gtk_.gtk_widget_set_margin_top(root, 14);
    gtk_.gtk_widget_set_margin_bottom(root, 14);

    // Header
    void* hdr = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_.gtk_box_pack_start(hdr, make_svg_image("settings.svg", 22), 0, 0, 0);
    void* htxt = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
    void* ht = gtk_.gtk_label_new(tr("Cài đặt", "Settings"));
    gtk_.gtk_label_set_xalign(ht, 0.0f);
    gtk_.add_class(ht, "section-title");
    void* hs = gtk_.gtk_label_new(AppSettings::config_path().string().c_str());
    gtk_.gtk_label_set_xalign(hs, 0.0f);
    gtk_.add_class(hs, "cat-count");
    gtk_.gtk_box_pack_start(htxt, ht, 0, 0, 0);
    gtk_.gtk_box_pack_start(htxt, hs, 0, 0, 0);
    gtk_.gtk_box_pack_start(hdr, htxt, 1, 1, 0);
    gtk_.gtk_box_pack_start(root, hdr, 0, 0, 0);

    // Appearance & Language card
    void* app_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 10);
    gtk_.add_class(app_card, "card");
    gtk_.add_class(app_card, "kpi-card-emerald");
    void* at = gtk_.gtk_label_new(tr("GIAO DIỆN & NGÔN NGỮ", "APPEARANCE & LANGUAGE"));
    gtk_.gtk_label_set_xalign(at, 0.0f);
    gtk_.add_class(at, "metric-title");
    gtk_.gtk_box_pack_start(app_card, at, 0, 0, 0);

    // Theme row
    void* tr_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    void* tr_lbl = gtk_.gtk_label_new(tr("Chủ đề:", "Theme:"));
    gtk_.gtk_label_set_xalign(tr_lbl, 0.0f);
    gtk_.gtk_widget_set_size_request(tr_lbl, 190, -1);
    gtk_.add_class(tr_lbl, "kv-key");
    set_theme_combo_ = gtk_.gtk_combo_box_text_new();
    gtk_.gtk_combo_box_text_append_text(set_theme_combo_, tr("Tối công nghiệp (Industrial Dark)", "Industrial Dark"));
    gtk_.gtk_combo_box_text_append_text(set_theme_combo_, tr("Sáng (Frost Light)", "Frost Light"));
    gtk_.gtk_combo_box_set_active(set_theme_combo_, settings_.dark_mode ? 0 : 1);
    gtk_.gtk_box_pack_start(tr_row, tr_lbl, 0, 0, 0);
    gtk_.gtk_box_pack_start(tr_row, set_theme_combo_, 0, 0, 0);
    gtk_.gtk_box_pack_start(app_card, tr_row, 0, 0, 0);

    // Language row
    void* lg_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    void* lg_lbl = gtk_.gtk_label_new(tr("Ngôn ngữ (khởi động lại):", "Language (restart required):"));
    gtk_.gtk_label_set_xalign(lg_lbl, 0.0f);
    gtk_.gtk_widget_set_size_request(lg_lbl, 190, -1);
    gtk_.add_class(lg_lbl, "kv-key");
    set_lang_combo_ = gtk_.gtk_combo_box_text_new();
    gtk_.gtk_combo_box_text_append_text(set_lang_combo_, tr("Tự động theo hệ điều hành", "Follow System Locale"));
    gtk_.gtk_combo_box_text_append_text(set_lang_combo_, "Tiếng Việt");
    gtk_.gtk_combo_box_text_append_text(set_lang_combo_, "English");
    int lang_idx = (settings_.language == "vi") ? 1 : ((settings_.language == "en") ? 2 : 0);
    gtk_.gtk_combo_box_set_active(set_lang_combo_, lang_idx);
    gtk_.gtk_box_pack_start(lg_row, lg_lbl, 0, 0, 0);
    gtk_.gtk_box_pack_start(lg_row, set_lang_combo_, 0, 0, 0);
    gtk_.gtk_box_pack_start(app_card, lg_row, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, app_card, 0, 0, 0);

    // Cleanup behavior card
    void* beh_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 10);
    gtk_.add_class(beh_card, "card");
    gtk_.add_class(beh_card, "kpi-card-cyan");
    void* bt = gtk_.gtk_label_new(tr("HÀNH VI DỌN DẸP", "CLEANUP BEHAVIOR"));
    gtk_.gtk_label_set_xalign(bt, 0.0f);
    gtk_.add_class(bt, "metric-title");
    gtk_.gtk_box_pack_start(beh_card, bt, 0, 0, 0);

    set_dry_run_check_ = gtk_.gtk_check_button_new_with_label(tr(
        "Mặc định bật chế độ xem trước (Dry Run)",
        "Enable Dry Run preview by default"));
    gtk_.gtk_toggle_button_set_active(set_dry_run_check_, settings_.dry_run_default ? 1 : 0);
    gtk_.gtk_box_pack_start(beh_card, set_dry_run_check_, 0, 0, 0);

    set_auto_scan_check_ = gtk_.gtk_check_button_new_with_label(tr(
        "Tự động quét hệ thống khi mở ứng dụng",
        "Automatically scan system on startup"));
    gtk_.gtk_toggle_button_set_active(set_auto_scan_check_, settings_.auto_scan_on_start ? 1 : 0);
    gtk_.gtk_box_pack_start(beh_card, set_auto_scan_check_, 0, 0, 0);

    void* age_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    void* age_lbl = gtk_.gtk_label_new(tr("Tuổi tối thiểu tệp /tmp:", "Minimum /tmp file age:"));
    gtk_.gtk_label_set_xalign(age_lbl, 0.0f);
    gtk_.gtk_widget_set_size_request(age_lbl, 190, -1);
    gtk_.add_class(age_lbl, "kv-key");
    set_tmp_age_combo_ = gtk_.gtk_combo_box_text_new();
    gtk_.gtk_combo_box_text_append_text(set_tmp_age_combo_, tr("12 giờ", "12 hours"));
    gtk_.gtk_combo_box_text_append_text(set_tmp_age_combo_, tr("24 giờ", "24 hours"));
    gtk_.gtk_combo_box_text_append_text(set_tmp_age_combo_, tr("48 giờ", "48 hours"));
    gtk_.gtk_combo_box_text_append_text(set_tmp_age_combo_, tr("72 giờ", "72 hours"));
    gtk_.gtk_combo_box_text_append_text(set_tmp_age_combo_, tr("7 ngày (168 giờ)", "7 days (168 hours)"));
    int age_idx = 1;
    if (settings_.tmp_min_age_hours <= 12) age_idx = 0;
    else if (settings_.tmp_min_age_hours <= 24) age_idx = 1;
    else if (settings_.tmp_min_age_hours <= 48) age_idx = 2;
    else if (settings_.tmp_min_age_hours <= 72) age_idx = 3;
    else age_idx = 4;
    gtk_.gtk_combo_box_set_active(set_tmp_age_combo_, age_idx);
    gtk_.gtk_box_pack_start(age_row, age_lbl, 0, 0, 0);
    gtk_.gtk_box_pack_start(age_row, set_tmp_age_combo_, 0, 0, 0);
    gtk_.gtk_box_pack_start(beh_card, age_row, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, beh_card, 0, 0, 0);

    // Action row
    void* act_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 10);
    set_status_label_ = gtk_.gtk_label_new("");
    gtk_.gtk_label_set_xalign(set_status_label_, 0.0f);
    gtk_.add_class(set_status_label_, "muted");
    void* reset_btn = gtk_.gtk_button_new_with_label(tr("Khôi phục mặc định", "Reset Defaults"));
    gtk_.add_class(reset_btn, "ghost-btn");
    gtk_.connect(reset_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_settings_reset_clicked), this);
    void* save_btn = gtk_.gtk_button_new_with_label(tr("Lưu cài đặt", "Save Settings"));
    gtk_.add_class(save_btn, "danger-btn");
    gtk_.connect(save_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_settings_save_clicked), this);
    gtk_.gtk_box_pack_start(act_row, set_status_label_, 1, 1, 0);
    gtk_.gtk_box_pack_end(act_row, save_btn, 0, 0, 0);
    gtk_.gtk_box_pack_end(act_row, reset_btn, 0, 0, 0);
    gtk_.gtk_box_pack_start(root, act_row, 0, 0, 4);

    return root;
}

void MainWindow::apply_settings_to_categories() {
    for (auto& cat : categories_) {
        if (cat.id == "tmp_files") {
            cat.min_age_hours = settings_.tmp_min_age_hours;
        }
    }
}

void MainWindow::save_settings_from_ui() {
    settings_.dark_mode = (gtk_.gtk_combo_box_get_active(set_theme_combo_) == 0);
    int lang_idx = gtk_.gtk_combo_box_get_active(set_lang_combo_);
    settings_.language = (lang_idx == 1) ? "vi" : ((lang_idx == 2) ? "en" : "auto");
    settings_.dry_run_default = (gtk_.gtk_toggle_button_get_active(set_dry_run_check_) != 0);
    settings_.auto_scan_on_start = (gtk_.gtk_toggle_button_get_active(set_auto_scan_check_) != 0);
    static const int kAges[] = {12, 24, 48, 72, 168};
    int age_idx = gtk_.gtk_combo_box_get_active(set_tmp_age_combo_);
    settings_.tmp_min_age_hours = (age_idx >= 0 && age_idx < 5) ? kAges[age_idx] : 24;

    dark_mode_ = settings_.dark_mode;
    apply_css();
    gtk_.gtk_button_set_label(theme_btn_, dark_mode_ ? tr("Giao diện Sáng", "Light Theme") : tr("Giao diện Tối", "Dark Theme"));
    gtk_.gtk_toggle_button_set_active(dry_run_check_, settings_.dry_run_default ? 1 : 0);
    apply_settings_to_categories();

    if (settings_.save()) {
        const char* msg = tr(
            "Đã lưu cài đặt. (Thay đổi ngôn ngữ sẽ áp dụng sau khi mở lại ứng dụng.)",
            "Settings saved. (Language changes apply after restarting.)");
        gtk_.gtk_label_set_text(set_status_label_, msg);
        append_log(msg);
    } else {
        gtk_.gtk_label_set_text(set_status_label_, tr("Lỗi khi lưu tệp cấu hình.", "Failed to save config file."));
    }
}

void MainWindow::reset_settings_defaults() {
    settings_ = AppSettings{};
    gtk_.gtk_combo_box_set_active(set_theme_combo_, 0);
    gtk_.gtk_combo_box_set_active(set_lang_combo_, 0);
    gtk_.gtk_toggle_button_set_active(set_dry_run_check_, 1);
    gtk_.gtk_toggle_button_set_active(set_auto_scan_check_, 1);
    gtk_.gtk_combo_box_set_active(set_tmp_age_combo_, 1);
    save_settings_from_ui();
}

void* MainWindow::build_about_tab() {
    void* root = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 12);
    gtk_.gtk_widget_set_margin_start(root, 22);
    gtk_.gtk_widget_set_margin_end(root, 22);
    gtk_.gtk_widget_set_margin_top(root, 18);
    gtk_.gtk_widget_set_margin_bottom(root, 18);

    void* hero = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 18);
    gtk_.add_class(hero, "about-hero");
    gtk_.gtk_box_pack_start(hero, make_svg_image("logo.svg", 68), 0, 0, 0);

    void* hero_txt = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 4);
    gtk_.gtk_widget_set_valign(hero_txt, gtkdyn::GTK_ALIGN_CENTER);
    void* title = gtk_.gtk_label_new("JustOptimize");
    gtk_.gtk_label_set_xalign(title, 0.0f);
    gtk_.add_class(title, "about-title");
    void* sub = gtk_.gtk_label_new(tr(
        "Công cụ dọn dẹp, tối ưu hiệu năng, tìm tệp lớn, lọc trùng lặp và phân tích ổ đĩa cho Linux.",
        "Lightweight cleanup, system optimization, large file & duplicate finder, and disk analyzer for Linux."));
    gtk_.gtk_label_set_xalign(sub, 0.0f);
    gtk_.gtk_label_set_line_wrap(sub, 1);
    gtk_.add_class(sub, "about-sub");

    void* chips = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
    auto add_chip = [&](const char* text) {
        void* lbl = gtk_.gtk_label_new(text);
        gtk_.add_class(lbl, "chip");
        gtk_.gtk_box_pack_start(chips, lbl, 0, 0, 0);
    };
    add_chip("v2.0.0");
    add_chip("LoPhong Corporation");
    add_chip("C++20 / GTK3");
    add_chip("GNU GPL-3.0");

    gtk_.gtk_box_pack_start(hero_txt, title, 0, 0, 0);
    gtk_.gtk_box_pack_start(hero_txt, sub, 0, 0, 0);
    gtk_.gtk_box_pack_start(hero_txt, chips, 0, 0, 4);
    gtk_.gtk_box_pack_start(hero, hero_txt, 1, 1, 0);
    gtk_.gtk_box_pack_start(root, hero, 0, 0, 0);

    void* feat_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 8);
    gtk_.add_class(feat_card, "card");
    void* feat_title = gtk_.gtk_label_new(tr("TÍNH NĂNG CHÍNH", "KEY FEATURES"));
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

    add_feature_line("broom.svg", tr("Dọn dẹp cache, Thùng rác, Flatpak, tệp tạm /tmp và báo cáo lỗi an toàn.", "Clean cache, Trash, Flatpak, old /tmp files and user crash reports safely."));
    add_feature_line("zap.svg", tr("Tối ưu RAM (đóng tiến trình nặng), quản lý khởi động, font cache và lệnh sudo.", "Optimize RAM, manage startup apps, rebuild font cache & copy sudo tips."));
    add_feature_line("hard-drive.svg", tr("Quét tệp dung lượng lớn, bỏ vào Thùng rác hoặc xóa vĩnh viễn có xác nhận.", "Scan large files, move to Trash or permanently delete with confirmation."));
    add_feature_line("copy.svg", tr("Lọc tệp trùng lặp chính xác từng byte, tự giữ lại bản đầu tiên.", "Detect byte-exact duplicates and keep the original file automatically."));
    add_feature_line("shield.svg", tr("Chuyển đổi Dark/Light trực tiếp, đồng bộ ngôn ngữ theo hệ điều hành.", "Live Dark/Light toggle with automatic OS locale synchronization."));
    gtk_.gtk_box_pack_start(root, feat_card, 0, 0, 0);

    void* lic_card = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 6);
    gtk_.add_class(lic_card, "card");
    void* lic_title = gtk_.gtk_label_new(tr("NHÀ PHÁT HÀNH & GIẤY PHÉP — GNU GPL v3.0", "PUBLISHER & LICENSE — GNU GPL v3.0"));
    gtk_.gtk_label_set_xalign(lic_title, 0.0f);
    gtk_.add_class(lic_title, "metric-title");
    void* lic_desc = gtk_.gtk_label_new(tr(
        "Phát hành bởi LoPhong Corporation (lophongcorporation.teamos@gmail.com).\n"
        "Phần mềm tự do theo Giấy phép Công cộng GNU (GPL) phiên bản 3. "
        "Ngôn ngữ giao diện tự động đồng bộ theo hệ điều hành.",
        "Published by LoPhong Corporation (lophongcorporation.teamos@gmail.com).\n"
        "Free software released under the GNU General Public License (GPL) version 3. "
        "UI language automatically syncs with your operating system locale."));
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

        gtk_.gtk_box_pack_start(hbox, make_svg_image(svg_for_category(cat.id), 19), 0, 0, 0);

        void* text_col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
        gtk_.gtk_widget_set_hexpand(text_col, 1);
        void* title_row = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 7);
        void* name_lbl = gtk_.gtk_label_new(localized_cat_name(cat, is_vi_).c_str());
        gtk_.gtk_label_set_xalign(name_lbl, 0.0f);
        gtk_.add_class(name_lbl, "cat-name");
        gtk_.gtk_box_pack_start(title_row, name_lbl, 0, 0, 0);
        if (cat.risky) {
            void* badge = gtk_.gtk_label_new(tr("Xóa vĩnh viễn", "Permanent"));
            gtk_.add_class(badge, "badge-risky");
            gtk_.gtk_box_pack_start(title_row, badge, 0, 0, 0);
        }
        void* desc_lbl = gtk_.gtk_label_new(localized_cat_desc(cat, is_vi_).c_str());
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
        std::string cnt_str = cat.scanned ? (std::to_string(cat.file_count) + tr(" tệp", " files")) : tr("Chưa quét", "Not scanned");
        void* count_lbl = gtk_.gtk_label_new(cnt_str.c_str());
        gtk_.gtk_label_set_xalign(count_lbl, 1.0f);
        gtk_.add_class(count_lbl, "cat-count");
        gtk_.gtk_box_pack_start(right_col, size_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_start(right_col, count_lbl, 0, 0, 0);
        gtk_.gtk_box_pack_end(hbox, right_col, 0, 0, 0);

        gtk_.gtk_list_box_insert(list_box_, hbox, -1);
        rows_.push_back({hbox, check, size_lbl, count_lbl});
    }
    updating_checks_ = false;
    gtk_.gtk_widget_show_all(list_box_);
}

void MainWindow::rebuild_process_rows() {
    clear_listbox(proc_list_box_);
    proc_ctxs_.clear();
    if (top_procs_.empty()) {
        void* empty = gtk_.gtk_label_new(tr("Không có dữ liệu tiến trình.", "No process data available."));
        gtk_.gtk_widget_set_margin_top(empty, 20);
        gtk_.gtk_widget_set_margin_bottom(empty, 20);
        gtk_.add_class(empty, "muted");
        gtk_.gtk_list_box_insert(proc_list_box_, empty, -1);
        gtk_.gtk_widget_show_all(proc_list_box_);
        return;
    }

    for (const auto& p : top_procs_) {
        void* hbox = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_.gtk_widget_set_margin_start(hbox, 10);
        gtk_.gtk_widget_set_margin_end(hbox, 10);
        gtk_.gtk_widget_set_margin_top(hbox, 5);
        gtk_.gtk_widget_set_margin_bottom(hbox, 5);

        void* col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
        gtk_.gtk_widget_set_hexpand(col, 1);
        void* nl = gtk_.gtk_label_new(p.name.c_str());
        gtk_.gtk_label_set_xalign(nl, 0.0f);
        gtk_.gtk_label_set_ellipsize(nl, 3);
        gtk_.add_class(nl, "cat-name");
        void* pidl = gtk_.gtk_label_new(("PID " + std::to_string(p.pid)).c_str());
        gtk_.gtk_label_set_xalign(pidl, 0.0f);
        gtk_.add_class(pidl, "cat-count");
        gtk_.gtk_box_pack_start(col, nl, 0, 0, 0);
        gtk_.gtk_box_pack_start(col, pidl, 0, 0, 0);
        gtk_.gtk_box_pack_start(hbox, col, 1, 1, 0);

        void* sz = gtk_.gtk_label_new(format_bytes(p.rss_bytes).c_str());
        gtk_.add_class(sz, "cat-size");
        gtk_.gtk_box_pack_start(hbox, sz, 0, 0, 0);

        auto ctx = std::make_unique<ProcActionCtx>(ProcActionCtx{this, p.pid, p.name});
        void* kill_btn = gtk_.gtk_button_new_with_label(tr("Đóng", "End"));
        gtk_.add_class(kill_btn, "red-btn");
        gtk_.connect(kill_btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_kill_proc_clicked), ctx.get());
        proc_ctxs_.push_back(std::move(ctx));
        gtk_.gtk_box_pack_start(hbox, kill_btn, 0, 0, 0);

        gtk_.gtk_list_box_insert(proc_list_box_, hbox, -1);
    }
    gtk_.gtk_widget_show_all(proc_list_box_);
}

void MainWindow::rebuild_startup_rows() {
    clear_listbox(startup_list_box_);
    startup_ctxs_.clear();
    if (startup_apps_.empty()) {
        void* empty = gtk_.gtk_label_new(tr("Không có ứng dụng khởi động trong ~/.config/autostart.", "No startup entries in ~/.config/autostart."));
        gtk_.gtk_widget_set_margin_top(empty, 20);
        gtk_.gtk_widget_set_margin_bottom(empty, 20);
        gtk_.gtk_label_set_line_wrap(empty, 1);
        gtk_.add_class(empty, "muted");
        gtk_.gtk_list_box_insert(startup_list_box_, empty, -1);
        gtk_.gtk_widget_show_all(startup_list_box_);
        return;
    }

    for (const auto& app : startup_apps_) {
        void* hbox = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_HORIZONTAL, 8);
        gtk_.gtk_widget_set_margin_start(hbox, 10);
        gtk_.gtk_widget_set_margin_end(hbox, 10);
        gtk_.gtk_widget_set_margin_top(hbox, 5);
        gtk_.gtk_widget_set_margin_bottom(hbox, 5);

        void* col = gtk_.gtk_box_new(gtkdyn::GTK_ORIENTATION_VERTICAL, 1);
        gtk_.gtk_widget_set_hexpand(col, 1);
        void* nl = gtk_.gtk_label_new(app.name.c_str());
        gtk_.gtk_label_set_xalign(nl, 0.0f);
        gtk_.gtk_label_set_ellipsize(nl, 3);
        gtk_.add_class(nl, "cat-name");
        void* ex = gtk_.gtk_label_new(app.exec.empty() ? app.desktop_path.filename().string().c_str() : app.exec.c_str());
        gtk_.gtk_label_set_xalign(ex, 0.0f);
        gtk_.gtk_label_set_ellipsize(ex, 3);
        gtk_.add_class(ex, "cat-count");
        gtk_.gtk_box_pack_start(col, nl, 0, 0, 0);
        gtk_.gtk_box_pack_start(col, ex, 0, 0, 0);
        gtk_.gtk_box_pack_start(hbox, col, 1, 1, 0);

        auto ctx = std::make_unique<StartupActionCtx>(StartupActionCtx{this, app.desktop_path, !app.enabled, app.name});
        void* btn = gtk_.gtk_button_new_with_label(app.enabled ? tr("Tắt", "Disable") : tr("Bật", "Enable"));
        gtk_.add_class(btn, app.enabled ? "ghost-btn" : "danger-btn");
        gtk_.connect(btn, "clicked", reinterpret_cast<gtkdyn::GCallback>(on_toggle_startup_clicked), ctx.get());
        startup_ctxs_.push_back(std::move(ctx));
        gtk_.gtk_box_pack_start(hbox, btn, 0, 0, 0);

        gtk_.gtk_list_box_insert(startup_list_box_, hbox, -1);
    }
    gtk_.gtk_widget_show_all(startup_list_box_);
}

void MainWindow::rebuild_large_rows() {
    clear_listbox(large_list_box_);
    large_rows_.clear();
    large_ctxs_.clear();
    if (large_files_.empty()) {
        void* empty = gtk_.gtk_label_new(tr("Không tìm thấy tệp nào vượt ngưỡng kích thước đã chọn.", "No files found above the selected threshold."));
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
        void* open_btn = gtk_.gtk_button_new_with_label(tr("Mở", "Open"));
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
        void* empty = gtk_.gtk_label_new(tr("Không tìm thấy tệp trùng lặp nào trong thư mục này.", "No duplicate files found in this folder."));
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
        oss << tr("Nhóm #", "Group #") << (g + 1) << " — " << grp.files.size() << tr(" bản × ", " copies × ")
            << format_bytes(grp.file_size) << tr(" (lãng phí ", " (wasted ") << format_bytes(wasted) << ")";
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
                void* badge = gtk_.gtk_label_new(tr("Giữ lại", "Keep"));
                gtk_.add_class(badge, "badge-keep");
                gtk_.gtk_box_pack_start(hbox, badge, 0, 0, 0);
            }

            auto ctx = std::make_unique<PathButtonCtx>(PathButtonCtx{path});
            void* open_btn = gtk_.gtk_button_new_with_label(tr("Mở", "Open"));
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
        void* open_btn = gtk_.gtk_button_new_with_label(tr("Mở", "Open"));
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
        << tr(" (trống ", " (free ") << format_bytes(info.free_bytes) << ")";
    gtk_.gtk_label_set_text(disk_stats_label_, oss.str().c_str());
    gtk_.gtk_progress_bar_set_fraction(disk_bar_, info.used_ratio);
    if (info.used_ratio >= 0.85) gtk_.add_class(disk_bar_, "disk-bar-high");
    else gtk_.remove_class(disk_bar_, "disk-bar-high");
}

void MainWindow::update_health_card() {
    auto disk = get_disk_usage(get_home_dir().string());
    auto sys = get_system_info();
    std::uint64_t reclaim = 0;
    for (const auto& c : categories_) reclaim += c.bytes;
    auto h = compute_health_score(disk, sys, reclaim);
    gtk_.gtk_label_set_text(health_value_label_, (std::to_string(h.score) + "/100").c_str());
    gtk_.gtk_label_set_text(health_sub_label_,
        is_vi_ ? h.status_text.c_str()
               : (h.score >= 85 ? "Excellent" : (h.score >= 65 ? "Good" : "Needs Care")));
}

void MainWindow::update_sysinfo_card() {
    auto s = get_system_info();
    gtk_.gtk_label_set_text(sys_os_label_, (s.os_name + " (" + s.hostname + ")").c_str());
    gtk_.gtk_label_set_text(sys_kernel_label_, s.kernel.c_str());
    gtk_.gtk_label_set_text(sys_cpu_label_, s.cpu_model.c_str());
    gtk_.gtk_label_set_text(sys_uptime_label_, format_duration(s.uptime_seconds).c_str());
    gtk_.gtk_label_set_text(sys_ram_label_, ("RAM: " + format_bytes(s.ram_used_bytes) + " / " + format_bytes(s.ram_total_bytes)).c_str());
    gtk_.gtk_progress_bar_set_fraction(sys_ram_bar_, s.ram_used_ratio);
    gtk_.gtk_label_set_text(sys_swap_label_, (s.swap_total_bytes > 0
        ? "Swap: " + format_bytes(s.swap_used_bytes) + " / " + format_bytes(s.swap_total_bytes)
        : tr("Swap: Không sử dụng", "Swap: Unused")).c_str());
    gtk_.gtk_progress_bar_set_fraction(sys_swap_bar_, s.swap_used_ratio);
}

void MainWindow::update_category_labels() {
    for (std::size_t i = 0; i < categories_.size() && i < rows_.size(); ++i) {
        const auto& cat = categories_[i];
        auto& rw = rows_[i];
        if (cat.scanned) {
            gtk_.gtk_label_set_text(rw.size_label, format_bytes(cat.bytes).c_str());
            gtk_.gtk_label_set_text(rw.count_label, (std::to_string(cat.file_count) + tr(" tệp", " files")).c_str());
        } else {
            gtk_.gtk_label_set_text(rw.size_label, "—");
            gtk_.gtk_label_set_text(rw.count_label, tr("Chưa quét", "Not scanned"));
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
    gtk_.gtk_label_set_text(reclaim_sub_label_, (std::to_string(total_files) + tr(" tệp đã chọn", " files selected")).c_str());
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
    if (busy) { gtk_.gtk_widget_show(global_spinner_); gtk_.gtk_spinner_start(global_spinner_); }
    else { gtk_.gtk_spinner_stop(global_spinner_); gtk_.gtk_widget_hide(global_spinner_); }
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

void MainWindow::refresh_optimize_tab() {
    top_procs_ = get_top_memory_processes(10);
    startup_apps_ = get_startup_apps();
    rebuild_process_rows();
    rebuild_startup_rows();
}

void MainWindow::show_message(int msg_type, const std::string& title, const std::string& body) {
    void* dlg = gtk_.gtk_message_dialog_new(window_,
        gtkdyn::GTK_DIALOG_MODAL | gtkdyn::GTK_DIALOG_DESTROY_WITH_PARENT,
        msg_type, gtkdyn::GTK_BUTTONS_OK, "%s", title.c_str());
    gtk_.gtk_message_dialog_format_secondary_text(dlg, "%s", body.c_str());
    gtk_.gtk_dialog_run(dlg);
    gtk_.gtk_widget_destroy(dlg);
}

bool MainWindow::confirm_dialog(const std::string& title, const std::string& body) {
    void* dlg = gtk_.gtk_message_dialog_new(window_,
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
        tr("Hủy", "Cancel"), gtkdyn::GTK_RESPONSE_CANCEL, tr("Chọn thư mục", "Select Folder"), gtkdyn::GTK_RESPONSE_ACCEPT, nullptr);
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
    append_log(tr("Bắt đầu quét...", "Starting scan..."));
    worker_ = std::thread([this]() {
        scan_categories(categories_,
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
            update_health_card();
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
        show_message(gtkdyn::GTK_MESSAGE_INFO, tr("Không có tệp nào để dọn dẹp", "Nothing to Clean"),
            tr("Hãy quét hệ thống và chọn ít nhất một hạng mục có dữ liệu.", "Scan first and select at least one category with files."));
        return;
    }
    const bool dry_run = gtk_.gtk_toggle_button_get_active(dry_run_check_) != 0;
    if (!dry_run && !confirm_dialog(tr("Xác nhận xóa tệp thật?", "Confirm Permanent Delete?"),
            is_vi_
                ? ("Bạn sắp XÓA VĨNH VIỄN " + std::to_string(sel_files) + " tệp (" + format_bytes(sel_bytes) + ").\n\nHành động này không thể hoàn tác.")
                : ("You are about to PERMANENTLY DELETE " + std::to_string(sel_files) + " files (" + format_bytes(sel_bytes) + ").\n\nThis cannot be undone."))) {
        append_log(tr("Đã hủy dọn dẹp.", "Cleanup cancelled."));
        return;
    }
    if (worker_.joinable()) worker_.join();
    cancel_flag_.store(false);
    set_busy(true);
    gtk_.gtk_progress_bar_set_fraction(progress_bar_, 0.0);
    worker_ = std::thread([this, selected, dry_run]() {
        CleanResult res = clean_categories(categories_, selected, dry_run,
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(progress_bar_, frac);
                    gtk_.gtk_label_set_text(status_label_, status.c_str());
                });
            },
            [this](const std::string& msg) { post_to_ui([this, msg]() { append_log(msg); }); },
            cancel_flag_);
        if (!dry_run && !cancel_flag_.load()) scan_categories(categories_, nullptr, nullptr, cancel_flag_);
        post_to_ui([this, res]() {
            update_category_labels();
            update_summary();
            update_disk_card();
            update_health_card();
            set_busy(false);
            std::ostringstream msg;
            if (res.dry_run) {
                if (is_vi_) msg << "Sẽ giải phóng: " << format_bytes(res.bytes_freed) << " (" << res.files_removed << " tệp).\nBỏ chọn \"Xem trước\" nếu muốn xóa thật.";
                else msg << "Would free: " << format_bytes(res.bytes_freed) << " (" << res.files_removed << " files).\nUncheck \"Dry Run\" to delete for real.";
            } else {
                if (is_vi_) msg << "Đã giải phóng: " << format_bytes(res.bytes_freed) << "\nTệp đã xóa: " << res.files_removed << "\nThư mục trống: " << res.dirs_removed << "\nLỗi bỏ qua: " << res.errors;
                else msg << "Freed: " << format_bytes(res.bytes_freed) << "\nFiles removed: " << res.files_removed << "\nEmpty dirs: " << res.dirs_removed << "\nErrors skipped: " << res.errors;
            }
            show_message(gtkdyn::GTK_MESSAGE_INFO,
                res.dry_run ? tr("Kết quả xem trước", "Preview Result") : tr("Dọn dẹp hoàn tất", "Cleanup Complete"), msg.str());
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
        auto found = find_large_files(root, min_bytes, 100,
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(large_progress_bar_, frac);
                    gtk_.gtk_label_set_text(large_status_label_, status.c_str());
                });
            }, cancel_flag_);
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
        auto found = find_duplicate_files(root, min_bytes,
            [this](double frac, const std::string& status) {
                post_to_ui([this, frac, status]() {
                    gtk_.gtk_progress_bar_set_fraction(dup_progress_bar_, frac);
                    gtk_.gtk_label_set_text(dup_status_label_, status.c_str());
                });
            }, cancel_flag_);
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
            }, cancel_flag_);
        post_to_ui([this, found = std::move(found)]() mutable {
            home_folders_ = std::move(found);
            rebuild_folder_rows();
            update_sysinfo_card();
            set_busy(false);
        });
    });
}

void MainWindow::handle_file_action(std::vector<FileCheckRow>& rows, bool to_trash, const std::string& kind_label, void* status_lbl, std::function<void()> after_fn) {
    if (busy_.load()) return;
    std::vector<FileCheckRow> targets;
    std::uint64_t total_bytes = 0;
    for (const auto& r : rows) {
        if (gtk_.gtk_toggle_button_get_active(r.check)) { targets.push_back(r); total_bytes += r.bytes; }
    }
    if (targets.empty()) {
        show_message(gtkdyn::GTK_MESSAGE_INFO, tr("Chưa chọn tệp", "No Files Selected"),
            tr("Hãy tick chọn ít nhất một tệp trước khi thực hiện.", "Please select at least one file first."));
        return;
    }
    if (!confirm_dialog(
            to_trash ? tr("Xác nhận chuyển vào Thùng rác", "Move to Trash?") : tr("Xác nhận xóa vĩnh viễn", "Delete Permanently?"),
            is_vi_
                ? ((to_trash ? "Chuyển " : "XÓA VĨNH VIỄN ") + std::to_string(targets.size()) + " " + kind_label +
                   " (" + format_bytes(total_bytes) + ")" + (to_trash ? " vào Thùng rác?" : "?\nHành động này KHÔNG thể hoàn tác."))
                : ((to_trash ? "Move " : "PERMANENTLY DELETE ") + std::to_string(targets.size()) + " " + kind_label +
                   " (" + format_bytes(total_bytes) + ")" + (to_trash ? " to Trash?" : "?\nThis action CANNOT be undone.")))) return;

    std::uint64_t ok_count = 0, fail_count = 0, freed = 0;
    for (const auto& t : targets) {
        std::string err;
        bool ok = to_trash ? move_to_trash(t.path, err) : [&]() { std::error_code ec; return fs::remove(t.path, ec) && !ec; }();
        if (ok) { ++ok_count; freed += t.bytes; } else { ++fail_count; }
    }
    std::string msg = std::string(to_trash ? tr("Đã chuyển vào Thùng rác: ", "Moved to Trash: ") : tr("Đã xóa: ", "Deleted: "))
        + std::to_string(ok_count) + tr(" tệp (", " files (") + format_bytes(freed) + ")";
    if (fail_count > 0) msg += std::string(tr(" | Lỗi: ", " | Failed: ")) + std::to_string(fail_count);
    gtk_.gtk_label_set_text(status_lbl, msg.c_str());
    append_log(msg);
    update_disk_card();
    update_health_card();
    if (after_fn) after_fn();
}

void MainWindow::add_custom_folder() {
    if (busy_.load()) return;
    fs::path p;
    if (pick_folder_dialog(tr("Chọn thư mục cần quét tệp tạm", "Select folder to scan for temp files"), p)) {
        for (std::size_t i = 0; i < rows_.size() && i < categories_.size(); ++i)
            categories_[i].default_selected = gtk_.gtk_toggle_button_get_active(rows_[i].check) != 0;
        categories_.push_back(create_custom_temp_category(p));
        rebuild_category_rows();
        append_log(std::string(tr("Đã thêm thư mục tùy chỉnh: ", "Added custom folder: ")) + p.string());
        switch_page("cleanup");
        start_scan();
    }
}

void MainWindow::export_log_report() {
    void* dlg = gtk_.gtk_file_chooser_dialog_new(tr("Xuất báo cáo nhật ký", "Export Log Report"), window_, gtkdyn::GTK_FILE_CHOOSER_ACTION_SAVE,
        tr("Hủy", "Cancel"), gtkdyn::GTK_RESPONSE_CANCEL, tr("Lưu", "Save"), gtkdyn::GTK_RESPONSE_ACCEPT, nullptr);
    gtk_.gtk_file_chooser_set_current_name(dlg, "justoptimize-report.txt");
    gtk_.gtk_file_chooser_set_do_overwrite_confirmation(dlg, 1);
    if (gtk_.gtk_dialog_run(dlg) == gtkdyn::GTK_RESPONSE_ACCEPT) {
        if (char* p = gtk_.gtk_file_chooser_get_filename(dlg)) {
            char s[128] = {}, e[128] = {};
            gtk_.gtk_text_buffer_get_start_iter(log_buffer_, s);
            gtk_.gtk_text_buffer_get_end_iter(log_buffer_, e);
            char* text = gtk_.gtk_text_buffer_get_text(log_buffer_, s, e, 0);
            std::ofstream out(p);
            if (out && text) { out << "=== JustOptimize Report ===\n" << text; append_log("Đã xuất báo cáo: " + std::string(p)); }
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
void MainWindow::on_nav_clicked(void*, void* data) { auto* c = static_cast<NavButtonCtx*>(data); if (c && c->self) c->self->switch_page(c->page_name); }
void MainWindow::on_theme_clicked(void*, void* data) { static_cast<MainWindow*>(data)->toggle_theme(); }
void MainWindow::on_scan_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_scan(); }
void MainWindow::on_clean_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_clean(); }
void MainWindow::on_cancel_clicked(void*, void* data) { static_cast<MainWindow*>(data)->cancel_flag_.store(true); }
void MainWindow::on_add_folder_clicked(void*, void* data) { static_cast<MainWindow*>(data)->add_custom_folder(); }
void MainWindow::on_export_log_clicked(void*, void* data) { static_cast<MainWindow*>(data)->export_log_report(); }
void MainWindow::on_select_all_clicked(void*, void* data) { static_cast<MainWindow*>(data)->set_all_selected(true); }
void MainWindow::on_deselect_all_clicked(void*, void* data) { static_cast<MainWindow*>(data)->set_all_selected(false); }
void MainWindow::on_clear_log_clicked(void*, void* data) { auto* s = static_cast<MainWindow*>(data); s->gtk_.gtk_text_buffer_set_text(s->log_buffer_, "", 0); }
void MainWindow::on_checkbox_toggled(void*, void* data) { auto* s = static_cast<MainWindow*>(data); if (!s->updating_checks_) s->update_summary(); }

void MainWindow::on_opt_refresh_clicked(void*, void* data) { static_cast<MainWindow*>(data)->refresh_optimize_tab(); }
void MainWindow::on_opt_font_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    std::string msg;
    rebuild_font_cache(msg);
    self->gtk_.gtk_label_set_text(self->opt_status_label_, msg.c_str());
    self->append_log(msg);
}
void MainWindow::on_opt_trashinfo_clicked(void*, void* data) {
    auto* self = static_cast<MainWindow*>(data);
    auto n = repair_orphaned_trashinfo();
    std::string msg = self->is_vi_
        ? ("Đã dọn " + std::to_string(n) + " tệp .trashinfo mồ côi.")
        : ("Cleaned " + std::to_string(n) + " orphaned .trashinfo file(s).");
    self->gtk_.gtk_label_set_text(self->opt_status_label_, msg.c_str());
    self->append_log(msg);
}
void MainWindow::on_kill_proc_clicked(void*, void* data) {
    auto* c = static_cast<ProcActionCtx*>(data);
    if (!c || !c->self) return;
    if (c->self->confirm_dialog(
            c->self->tr("Đóng tiến trình?", "End Process?"),
            std::string(c->self->tr("Gửi tín hiệu SIGTERM để đóng \"", "Send SIGTERM to close \"")) + c->name + "\" (PID " + std::to_string(c->pid) + ")?")) {
        std::string err;
        if (terminate_user_process(c->pid, err)) {
            c->self->gtk_.gtk_label_set_text(c->self->opt_status_label_, ("Đã gửi yêu cầu đóng PID " + std::to_string(c->pid) + ".").c_str());
            c->self->refresh_optimize_tab();
            c->self->update_health_card();
        } else {
            c->self->show_message(gtkdyn::GTK_MESSAGE_ERROR, c->self->tr("Không thể đóng tiến trình", "Failed to end process"), err);
        }
    }
}
void MainWindow::on_toggle_startup_clicked(void*, void* data) {
    auto* c = static_cast<StartupActionCtx*>(data);
    if (!c || !c->self) return;
    std::string err;
    if (set_startup_app_enabled(c->desktop_path, c->target_enabled, err)) {
        std::string msg = std::string(c->target_enabled ? c->self->tr("Đã bật khởi động: ", "Enabled startup: ") : c->self->tr("Đã tắt khởi động: ", "Disabled startup: ")) + c->name;
        c->self->gtk_.gtk_label_set_text(c->self->opt_status_label_, msg.c_str());
        c->self->append_log(msg);
        c->self->refresh_optimize_tab();
    } else {
        c->self->show_message(gtkdyn::GTK_MESSAGE_ERROR, c->self->tr("Lỗi cập nhật", "Update failed"), err);
    }
}
void MainWindow::on_copy_cmd_clicked(void*, void* data) {
    auto* c = static_cast<CopyCmdCtx*>(data);
    if (c && c->self) c->self->copy_to_clipboard(c->command, c->label);
}

void MainWindow::on_large_browse_clicked(void*, void* data) {
    auto* s = static_cast<MainWindow*>(data);
    fs::path p;
    if (s->pick_folder_dialog("Chọn thư mục quét tệp lớn", p)) { s->large_scan_root_ = p; s->gtk_.gtk_label_set_text(s->large_path_label_, p.string().c_str()); }
}
void MainWindow::on_large_scan_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_large_scan(); }
void MainWindow::on_large_trash_clicked(void*, void* data) { auto* s = static_cast<MainWindow*>(data); s->handle_file_action(s->large_rows_, true, s->tr("tệp lớn", "large file(s)"), s->large_status_label_, [s]() { s->start_large_scan(); }); }
void MainWindow::on_large_delete_clicked(void*, void* data) { auto* s = static_cast<MainWindow*>(data); s->handle_file_action(s->large_rows_, false, s->tr("tệp lớn", "large file(s)"), s->large_status_label_, [s]() { s->start_large_scan(); }); }

void MainWindow::on_dup_browse_clicked(void*, void* data) {
    auto* s = static_cast<MainWindow*>(data);
    fs::path p;
    if (s->pick_folder_dialog("Chọn thư mục tìm trùng lặp", p)) { s->dup_scan_root_ = p; s->gtk_.gtk_label_set_text(s->dup_path_label_, p.string().c_str()); }
}
void MainWindow::on_dup_scan_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_duplicate_scan(); }
void MainWindow::on_dup_trash_clicked(void*, void* data) { auto* s = static_cast<MainWindow*>(data); s->handle_file_action(s->dup_rows_, true, s->tr("bản sao trùng lặp", "duplicate copy(ies)"), s->dup_status_label_, [s]() { s->start_duplicate_scan(); }); }

void MainWindow::on_analyze_home_clicked(void*, void* data) { static_cast<MainWindow*>(data)->start_home_analyze(); }
void MainWindow::on_refresh_sysinfo_clicked(void*, void* data) { static_cast<MainWindow*>(data)->update_sysinfo_card(); }
void MainWindow::on_open_path_clicked(void*, void* data) { auto* c = static_cast<PathButtonCtx*>(data); if (c) open_in_file_manager(c->path); }
void MainWindow::on_settings_save_clicked(void*, void* data) { static_cast<MainWindow*>(data)->save_settings_from_ui(); }
void MainWindow::on_settings_reset_clicked(void*, void* data) { static_cast<MainWindow*>(data)->reset_settings_defaults(); }

} // namespace cleanup
