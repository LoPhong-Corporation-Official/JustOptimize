#include "scanner.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fcntl.h>
#include <fstream>
#include <iomanip>
#include <map>
#include <pwd.h>
#include <set>
#include <signal.h>
#include <sstream>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;

namespace cleanup {
namespace {

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

bool is_in_set(const std::vector<std::string>& items, const std::string& value) {
    return std::find(items.begin(), items.end(), value) != items.end();
}

bool matches_extension(const fs::path& p, const std::vector<std::string>& exts) {
    if (exts.empty()) {
        return true;
    }
    std::string ext = to_lower(p.extension().string());
    std::string filename = to_lower(p.filename().string());
    for (const auto& candidate : exts) {
        if (candidate.starts_with('.')) {
            if (ext == candidate) return true;
        } else if (filename == candidate) {
            return true;
        }
    }
    return false;
}

std::string format_mtime(std::time_t t) {
    struct tm tm_buf {};
    ::localtime_r(&t, &tm_buf);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tm_buf);
    return std::string(buf);
}

bool check_file_filters(const fs::path& p, const CleanupCategory& cat, std::uint64_t& out_size) {
    out_size = 0;
    struct stat st {};
    if (::lstat(p.c_str(), &st) != 0) {
        return false;
    }
    if (!S_ISREG(st.st_mode)) {
        return false;
    }
    if (cat.only_owned_by_current_user && st.st_uid != ::getuid()) {
        return false;
    }
    if (cat.min_age_hours > 0) {
        const auto now = std::time(nullptr);
        const auto age_sec = static_cast<double>(now - st.st_mtime);
        if (age_sec < static_cast<double>(cat.min_age_hours) * 3600.0) {
            return false;
        }
    }
    if (!matches_extension(p, cat.extension_filter)) {
        return false;
    }
    out_size = static_cast<std::uint64_t>(st.st_size > 0 ? st.st_size : 0);
    return true;
}

std::vector<fs::path> collect_existing_subdirs(const fs::path& base, const std::vector<std::string>& names) {
    std::vector<fs::path> result;
    std::error_code ec;
    for (const auto& name : names) {
        fs::path p = base / name;
        if (fs::exists(p, ec) && !ec) {
            result.push_back(p);
        }
        ec.clear();
    }
    return result;
}

std::vector<fs::path> collect_flatpak_caches(const fs::path& home) {
    std::vector<fs::path> result;
    fs::path flatpak_apps = home / ".var/app";
    std::error_code ec;
    if (!fs::is_directory(flatpak_apps, ec) || ec) {
        return result;
    }
    for (const auto& entry : fs::directory_iterator(flatpak_apps, fs::directory_options::skip_permission_denied, ec)) {
        if (ec) break;
        std::error_code st_ec;
        fs::path c = entry.path() / "cache";
        if (fs::is_directory(c, st_ec) && !st_ec) {
            result.push_back(c);
        }
    }
    return result;
}

void scan_single_target(
    const fs::path& target,
    CleanupCategory& cat,
    const std::atomic<bool>& cancel_flag) {
    std::error_code ec;
    if (!fs::exists(target, ec) || ec) {
        return;
    }
    if (fs::is_symlink(target, ec)) {
        return;
    }
    if (fs::is_regular_file(target, ec)) {
        std::uint64_t sz = 0;
        if (check_file_filters(target, cat, sz)) {
            cat.matched_files.push_back(target);
            cat.bytes += sz;
            cat.file_count += 1;
        }
        return;
    }
    if (!fs::is_directory(target, ec)) {
        return;
    }

    fs::directory_iterator top_it(target, fs::directory_options::skip_permission_denied, ec);
    if (ec) {
        return;
    }

    for (const auto& entry : top_it) {
        if (cancel_flag.load()) {
            return;
        }
        std::error_code entry_ec;
        if (entry.is_symlink(entry_ec) || entry_ec) {
            continue;
        }

        const std::string top_name = entry.path().filename().string();
        if (is_in_set(cat.excluded_top_level, top_name)) {
            continue;
        }

        if (entry.is_regular_file(entry_ec)) {
            std::uint64_t sz = 0;
            if (check_file_filters(entry.path(), cat, sz)) {
                cat.matched_files.push_back(entry.path());
                cat.bytes += sz;
                cat.file_count += 1;
            }
            continue;
        }

        if (!entry.is_directory(entry_ec) || entry_ec) {
            continue;
        }

        if (cat.extension_filter.empty() && !cat.only_owned_by_current_user && cat.min_age_hours == 0) {
            cat.matched_dirs.push_back(entry.path());
        }

        fs::recursive_directory_iterator it(
            entry.path(),
            fs::directory_options::skip_permission_denied,
            entry_ec);
        if (entry_ec) {
            continue;
        }

        for (fs::recursive_directory_iterator end; it != end; it.increment(entry_ec)) {
            if (cancel_flag.load()) {
                return;
            }
            if (entry_ec) {
                entry_ec.clear();
                continue;
            }
            std::error_code st_ec;
            if (it->is_symlink(st_ec) || st_ec) {
                it.disable_recursion_pending();
                continue;
            }
            if (it->is_directory(st_ec) && !st_ec) {
                if (cat.extension_filter.empty() && !cat.only_owned_by_current_user && cat.min_age_hours == 0) {
                    cat.matched_dirs.push_back(it->path());
                }
                continue;
            }
            if (it->is_regular_file(st_ec) && !st_ec) {
                std::uint64_t sz = 0;
                if (check_file_filters(it->path(), cat, sz)) {
                    cat.matched_files.push_back(it->path());
                    cat.bytes += sz;
                    cat.file_count += 1;
                }
            }
        }
    }
}

std::uint64_t hash_file_sample(const fs::path& p, std::size_t max_bytes = 65536) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return 0;
    std::array<char, 8192> buf{};
    std::uint64_t h = 14695981039346656037ULL;
    std::size_t remaining = max_bytes;
    while (remaining > 0 && in) {
        std::size_t to_read = std::min(remaining, buf.size());
        in.read(buf.data(), static_cast<std::streamsize>(to_read));
        auto n = static_cast<std::size_t>(in.gcount());
        if (n == 0) break;
        for (std::size_t i = 0; i < n; ++i) {
            h ^= static_cast<unsigned char>(buf[i]);
            h *= 1099511628211ULL;
        }
        remaining -= n;
    }
    return h;
}

bool files_identical(const fs::path& a, const fs::path& b) {
    std::ifstream fa(a, std::ios::binary);
    std::ifstream fb(b, std::ios::binary);
    if (!fa || !fb) return false;
    std::array<char, 32768> ba{};
    std::array<char, 32768> bb{};
    while (fa && fb) {
        fa.read(ba.data(), static_cast<std::streamsize>(ba.size()));
        fb.read(bb.data(), static_cast<std::streamsize>(bb.size()));
        auto na = fa.gcount();
        auto nb = fb.gcount();
        if (na != nb) return false;
        if (na == 0) break;
        if (!std::equal(ba.begin(), ba.begin() + na, bb.begin())) {
            return false;
        }
    }
    return fa.eof() && fb.eof();
}

int spawn_command_wait(const std::vector<std::string>& args) {
    pid_t pid = ::fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (const auto& a : args) {
            argv.push_back(const_cast<char*>(a.c_str()));
        }
        argv.push_back(nullptr);
        // Silence stdout/stderr of helper command
        int devnull = ::open("/dev/null", 1 /* O_WRONLY */);
        if (devnull >= 0) {
            ::dup2(devnull, STDOUT_FILENO);
            ::dup2(devnull, STDERR_FILENO);
            ::close(devnull);
        }
        ::execvp(argv[0], argv.data());
        ::_exit(127);
    }
    int status = 0;
    if (::waitpid(pid, &status, 0) < 0) return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

std::uint64_t compute_dir_size(const fs::path& dir, const std::atomic<bool>& cancel_flag) {
    std::uint64_t total = 0;
    std::error_code ec;
    if (!fs::is_directory(dir, ec) || ec) return 0;
    fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
    if (ec) return 0;
    for (fs::recursive_directory_iterator end; it != end; it.increment(ec)) {
        if (cancel_flag.load()) break;
        if (ec) {
            ec.clear();
            continue;
        }
        std::error_code st_ec;
        if (it->is_symlink(st_ec) || st_ec) {
            it.disable_recursion_pending();
            continue;
        }
        if (it->is_regular_file(st_ec) && !st_ec) {
            struct stat st {};
            if (::lstat(it->path().c_str(), &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
                total += static_cast<std::uint64_t>(st.st_size);
            }
        }
    }
    return total;
}

std::string read_first_matching_line(const std::string& path, const std::string& prefix) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.starts_with(prefix)) {
            return line.substr(prefix.size());
        }
    }
    return {};
}

std::string trim_quotes(std::string s) {
    while (!s.empty() && (s.front() == '"' || s.front() == ' ' || s.front() == '\t')) {
        s.erase(s.begin());
    }
    while (!s.empty() && (s.back() == '"' || s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) {
        s.pop_back();
    }
    return s;
}

} // namespace

std::string format_bytes(std::uint64_t bytes) {
    static const char* kUnits[] = {"B", "KB", "MB", "GB", "TB"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    std::ostringstream oss;
    if (unit == 0) {
        oss << bytes << " " << kUnits[unit];
    } else if (value >= 100.0) {
        oss << std::fixed << std::setprecision(0) << value << " " << kUnits[unit];
    } else if (value >= 10.0) {
        oss << std::fixed << std::setprecision(1) << value << " " << kUnits[unit];
    } else {
        oss << std::fixed << std::setprecision(2) << value << " " << kUnits[unit];
    }
    return oss.str();
}

std::string format_duration(std::uint64_t seconds) {
    const std::uint64_t days = seconds / 86400;
    const std::uint64_t hours = (seconds % 86400) / 3600;
    const std::uint64_t mins = (seconds % 3600) / 60;
    std::ostringstream oss;
    if (days > 0) oss << days << " ngày ";
    if (hours > 0 || days > 0) oss << hours << " giờ ";
    oss << mins << " phút";
    return oss.str();
}

DiskUsage get_disk_usage(const std::string& path) {
    DiskUsage info;
    info.path = path;
    struct statvfs vfs {};
    if (::statvfs(path.c_str(), &vfs) == 0 && vfs.f_blocks > 0) {
        const auto block_size = static_cast<std::uint64_t>(vfs.f_frsize);
        info.total_bytes = static_cast<std::uint64_t>(vfs.f_blocks) * block_size;
        info.free_bytes = static_cast<std::uint64_t>(vfs.f_bavail) * block_size;
        info.used_bytes = static_cast<std::uint64_t>(vfs.f_blocks - vfs.f_bfree) * block_size;
        info.used_ratio = info.total_bytes > 0
            ? static_cast<double>(info.used_bytes) / static_cast<double>(info.total_bytes)
            : 0.0;
    }
    return info;
}

SystemInfo get_system_info() {
    SystemInfo info;

    char host[256] = {};
    if (::gethostname(host, sizeof(host) - 1) == 0) {
        info.hostname = host;
    }

    info.os_name = trim_quotes(read_first_matching_line("/etc/os-release", "PRETTY_NAME="));
    if (info.os_name.empty()) info.os_name = "Linux";

    struct utsname uts {};
    if (::uname(&uts) == 0) {
        info.kernel = std::string(uts.sysname) + " " + uts.release;
    }

    info.cpu_model = trim_quotes(read_first_matching_line("/proc/cpuinfo", "model name\t: "));
    if (info.cpu_model.empty()) {
        info.cpu_model = trim_quotes(read_first_matching_line("/proc/cpuinfo", "model name : "));
    }
    if (info.cpu_model.empty()) info.cpu_model = "Không xác định";

    {
        std::ifstream in("/proc/uptime");
        double up = 0.0;
        if (in >> up) {
            info.uptime_seconds = static_cast<std::uint64_t>(up > 0 ? up : 0);
        }
    }

    {
        std::ifstream in("/proc/meminfo");
        std::string key;
        std::uint64_t val_kb = 0;
        std::string unit;
        std::uint64_t mem_total = 0, mem_avail = 0, swap_total = 0, swap_free = 0;
        while (in >> key >> val_kb >> unit) {
            if (key == "MemTotal:") mem_total = val_kb * 1024ULL;
            else if (key == "MemAvailable:") mem_avail = val_kb * 1024ULL;
            else if (key == "SwapTotal:") swap_total = val_kb * 1024ULL;
            else if (key == "SwapFree:") swap_free = val_kb * 1024ULL;
        }
        info.ram_total_bytes = mem_total;
        info.ram_used_bytes = mem_total >= mem_avail ? (mem_total - mem_avail) : 0;
        info.ram_used_ratio = mem_total > 0
            ? static_cast<double>(info.ram_used_bytes) / static_cast<double>(mem_total)
            : 0.0;
        info.swap_total_bytes = swap_total;
        info.swap_used_bytes = swap_total >= swap_free ? (swap_total - swap_free) : 0;
        info.swap_used_ratio = swap_total > 0
            ? static_cast<double>(info.swap_used_bytes) / static_cast<double>(swap_total)
            : 0.0;
    }

    return info;
}

fs::path get_home_dir() {
    if (const char* env_home = std::getenv("HOME"); env_home && *env_home != '\0') {
        return fs::path(env_home);
    }
    if (struct passwd* pw = ::getpwuid(::getuid()); pw && pw->pw_dir) {
        return fs::path(pw->pw_dir);
    }
    return fs::path("/tmp");
}

std::vector<CleanupCategory> create_default_categories() {
    const fs::path home = get_home_dir();
    const fs::path cache = home / ".cache";
    const fs::path trash = home / ".local/share/Trash";

    std::vector<CleanupCategory> cats;

    // 1. Trash
    {
        CleanupCategory c;
        c.id = "trash";
        c.name = "Thùng rác (Trash)";
        c.description = "Xóa vĩnh viễn các tệp đã bỏ vào Thùng rác (~/.local/share/Trash).";
        c.icon_name = "user-trash-full";
        c.targets = {trash / "files", trash / "info"};
        c.default_selected = true;
        c.risky = true;
        cats.push_back(std::move(c));
    }

    // 2. Thumbnails
    {
        CleanupCategory c;
        c.id = "thumbnails";
        c.name = "Ảnh thu nhỏ (Thumbnails)";
        c.description = "Bộ nhớ đệm ảnh xem trước (~/.cache/thumbnails). An toàn để xóa.";
        c.icon_name = "image-x-generic";
        c.targets = {cache / "thumbnails"};
        c.default_selected = true;
        cats.push_back(std::move(c));
    }

    // 3. Browser Cache
    const std::vector<std::string> browser_dirs = {
        "mozilla", "google-chrome", "chromium", "BraveSoftware",
        "microsoft-edge", "opera", "vivaldi", "zen"
    };
    {
        CleanupCategory c;
        c.id = "browsers";
        c.name = "Cache trình duyệt";
        c.description = "Firefox, Chrome, Chromium, Brave, Edge... (giữ nguyên đăng nhập).";
        c.icon_name = "web-browser";
        c.targets = collect_existing_subdirs(cache, browser_dirs);
        if (c.targets.empty()) {
            c.targets.push_back(cache / "mozilla");
        }
        c.default_selected = true;
        cats.push_back(std::move(c));
    }

    // 4. Dev & Build Caches
    const std::vector<std::string> dev_cache_dirs = {
        "pip", "yarn", "pnpm", "ccache", "go-build", "node-gyp",
        "uv", "cargo", "composer", "ms-playwright"
    };
    {
        CleanupCategory c;
        c.id = "dev_caches";
        c.name = "Cache công cụ lập trình";
        c.description = "pip, yarn, pnpm, npm, ccache, go-build, cargo, gradle caches...";
        c.icon_name = "applications-development";
        c.targets = collect_existing_subdirs(cache, dev_cache_dirs);
        c.targets.push_back(home / ".npm/_cacache");
        c.targets.push_back(home / ".cargo/registry/cache");
        c.targets.push_back(home / ".gradle/caches");
        c.default_selected = false;
        cats.push_back(std::move(c));
    }

    // 5. Flatpak app caches
    {
        auto fp = collect_flatpak_caches(home);
        if (!fp.empty()) {
            CleanupCategory c;
            c.id = "flatpak_cache";
            c.name = "Cache ứng dụng Flatpak";
            c.description = "Bộ nhớ đệm của các ứng dụng Flatpak (~/.var/app/*/cache).";
            c.icon_name = "package-x-generic";
            c.targets = std::move(fp);
            c.default_selected = false;
            cats.push_back(std::move(c));
        }
    }

    // 6. Other user app caches
    {
        CleanupCategory c;
        c.id = "app_cache";
        c.name = "Cache ứng dụng khác (~/.cache)";
        c.description = "Bộ nhớ đệm khác trong ~/.cache (bỏ qua fontconfig, dconf, ibus...).";
        c.icon_name = "folder-saved-search";
        c.targets = {cache};
        c.excluded_top_level = {
            "thumbnails",
            "mozilla", "google-chrome", "chromium", "BraveSoftware", "microsoft-edge", "opera", "vivaldi", "zen",
            "pip", "yarn", "pnpm", "ccache", "go-build", "node-gyp", "uv", "cargo", "composer", "ms-playwright",
            "fontconfig", "dconf", "ibus", "at-spi", "mesa_shader_cache", "mesa_shader_cache_db",
            "gstreamer-1.0", "gnome-shell"
        };
        c.default_selected = false;
        cats.push_back(std::move(c));
    }

    // 7. Old /tmp files owned by current user
    {
        CleanupCategory c;
        c.id = "tmp_files";
        c.name = "Tệp tạm của bạn (/tmp)";
        c.description = "Chỉ tệp thông thường trong /tmp thuộc sở hữu của bạn và cũ hơn 24 giờ.";
        c.icon_name = "edit-clear";
        c.targets = {"/tmp"};
        c.only_owned_by_current_user = true;
        c.min_age_hours = 24;
        c.default_selected = true;
        cats.push_back(std::move(c));
    }

    // 8. User crash reports
    {
        CleanupCategory c;
        c.id = "crash_reports";
        c.name = "Báo cáo lỗi (Crash reports)";
        c.description = "Các tệp crash của bạn trong /var/crash.";
        c.icon_name = "dialog-warning";
        c.targets = {"/var/crash"};
        c.only_owned_by_current_user = true;
        c.default_selected = true;
        cats.push_back(std::move(c));
    }

    return cats;
}

CleanupCategory create_custom_temp_category(const fs::path& folder) {
    CleanupCategory c;
    c.id = "custom";
    c.name = "Thư mục tùy chỉnh: " + folder.filename().string();
    c.description = "Tệp tạm (.tmp, .bak, .old, .log, .cache, .o, core) trong " + folder.string();
    c.icon_name = "folder";
    c.targets = {folder};
    c.extension_filter = {".tmp", ".temp", ".bak", ".old", ".log", ".swp", ".cache", ".o", "core"};
    c.default_selected = true;
    return c;
}

void scan_categories(
    std::vector<CleanupCategory>& categories,
    const ProgressCallback& on_progress,
    const LogCallback& on_log,
    const std::atomic<bool>& cancel_flag) {
    const std::size_t total = categories.size();
    std::uint64_t grand_total = 0;

    for (std::size_t i = 0; i < total; ++i) {
        if (cancel_flag.load()) {
            if (on_log) on_log("Đã hủy quá trình quét.");
            break;
        }

        auto& cat = categories[i];
        cat.bytes = 0;
        cat.file_count = 0;
        cat.matched_files.clear();
        cat.matched_dirs.clear();
        cat.scanned = false;

        if (on_progress) {
            double frac = total > 0 ? static_cast<double>(i) / static_cast<double>(total) : 0.0;
            on_progress(frac, "Đang quét: " + cat.name + "...");
        }

        for (const auto& target : cat.targets) {
            if (cancel_flag.load()) break;
            scan_single_target(target, cat, cancel_flag);
        }

        if (cat.matched_files.size() > 1) {
            std::set<fs::path> seen;
            std::vector<fs::path> unique_files;
            unique_files.reserve(cat.matched_files.size());
            std::uint64_t recomputed_bytes = 0;
            for (const auto& f : cat.matched_files) {
                if (seen.insert(f).second) {
                    struct stat st {};
                    if (::lstat(f.c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
                        recomputed_bytes += static_cast<std::uint64_t>(st.st_size > 0 ? st.st_size : 0);
                    }
                    unique_files.push_back(f);
                }
            }
            cat.matched_files = std::move(unique_files);
            cat.file_count = cat.matched_files.size();
            cat.bytes = recomputed_bytes;
        }

        cat.scanned = true;
        grand_total += cat.bytes;

        if (on_log) {
            on_log("  [Quét] " + cat.name + ": " + std::to_string(cat.file_count) +
                   " tệp (" + format_bytes(cat.bytes) + ")");
        }
    }

    if (on_progress && !cancel_flag.load()) {
        on_progress(1.0, "Hoàn tất quét! Tìm thấy " + format_bytes(grand_total) + " có thể dọn dẹp.");
    }
}

CleanResult clean_categories(
    std::vector<CleanupCategory>& categories,
    const std::vector<bool>& selected,
    bool dry_run,
    const ProgressCallback& on_progress,
    const LogCallback& on_log,
    const std::atomic<bool>& cancel_flag) {
    CleanResult result;
    result.dry_run = dry_run;

    std::size_t total_files = 0;
    for (std::size_t i = 0; i < categories.size() && i < selected.size(); ++i) {
        if (selected[i]) {
            total_files += categories[i].matched_files.size();
        }
    }

    if (total_files == 0) {
        if (on_progress) on_progress(1.0, "Không có tệp nào được chọn để dọn dẹp.");
        if (on_log) on_log("Không có tệp nào để xử lý.");
        return result;
    }

    if (on_log) {
        on_log(dry_run
            ? "Bắt đầu CHẾ ĐỘ XEM TRƯỚC (không xóa tệp thật)..."
            : "Bắt đầu dọn dẹp thật...");
    }

    std::size_t processed = 0;
    for (std::size_t i = 0; i < categories.size() && i < selected.size(); ++i) {
        if (cancel_flag.load()) {
            if (on_log) on_log("Đã hủy quá trình dọn dẹp.");
            break;
        }
        if (!selected[i]) continue;

        auto& cat = categories[i];
        std::uint64_t cat_freed = 0;
        std::uint64_t cat_removed = 0;

        for (const auto& file : cat.matched_files) {
            if (cancel_flag.load()) break;

            struct stat st {};
            std::uint64_t sz = 0;
            if (::lstat(file.c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
                sz = static_cast<std::uint64_t>(st.st_size > 0 ? st.st_size : 0);
            }

            if (dry_run) {
                cat_freed += sz;
                cat_removed += 1;
                result.bytes_freed += sz;
                result.files_removed += 1;
            } else {
                std::error_code ec;
                if (fs::remove(file, ec) && !ec) {
                    cat_freed += sz;
                    cat_removed += 1;
                    result.bytes_freed += sz;
                    result.files_removed += 1;
                } else if (ec) {
                    result.errors += 1;
                    if (result.errors <= 10 && on_log) {
                        on_log("  [Lỗi] Không thể xóa " + file.string() + ": " + ec.message());
                    }
                }
            }

            ++processed;
            if (on_progress && (processed % 25 == 0 || processed == total_files)) {
                double frac = static_cast<double>(processed) / static_cast<double>(total_files);
                std::string label = dry_run ? "Đang mô phỏng: " : "Đang dọn dẹp: ";
                on_progress(frac, label + cat.name + " (" +
                    std::to_string(processed) + "/" + std::to_string(total_files) + ")");
            }
        }

        if (!dry_run && !cancel_flag.load() && !cat.matched_dirs.empty()) {
            std::sort(cat.matched_dirs.begin(), cat.matched_dirs.end(),
                [](const fs::path& a, const fs::path& b) {
                    return a.string().size() > b.string().size();
                });
            for (const auto& d : cat.matched_dirs) {
                std::error_code ec;
                if (fs::is_empty(d, ec) && !ec) {
                    if (fs::remove(d, ec) && !ec) {
                        result.dirs_removed += 1;
                    }
                }
            }
        }

        if (on_log) {
            on_log((dry_run ? "  [Xem trước] " : "  [Đã dọn] ") +
                   cat.name + ": " + std::to_string(cat_removed) + " tệp (" +
                   format_bytes(cat_freed) + ")");
        }
    }

    if (on_progress && !cancel_flag.load()) {
        std::string summary = dry_run
            ? "Xem trước xong: sẽ giải phóng " + format_bytes(result.bytes_freed) + " (" +
                std::to_string(result.files_removed) + " tệp)."
            : "Đã dọn dẹp xong! Giải phóng " + format_bytes(result.bytes_freed) + " (" +
                std::to_string(result.files_removed) + " tệp).";
        on_progress(1.0, summary);
    }

    return result;
}

std::vector<LargeFileEntry> find_large_files(
    const fs::path& root_dir,
    std::uint64_t min_bytes,
    std::size_t max_results,
    const ProgressCallback& on_progress,
    const std::atomic<bool>& cancel_flag) {
    std::vector<LargeFileEntry> results;
    std::error_code ec;
    if (!fs::is_directory(root_dir, ec) || ec) {
        if (on_progress) on_progress(1.0, "Thư mục không hợp lệ.");
        return results;
    }

    if (on_progress) on_progress(0.0, "Đang quét tệp lớn trong " + root_dir.string() + "...");

    std::uint64_t scanned = 0;
    fs::recursive_directory_iterator it(root_dir, fs::directory_options::skip_permission_denied, ec);
    if (ec) {
        if (on_progress) on_progress(1.0, "Không thể đọc thư mục.");
        return results;
    }

    for (fs::recursive_directory_iterator end; it != end; it.increment(ec)) {
        if (cancel_flag.load()) break;
        if (ec) {
            ec.clear();
            continue;
        }
        std::error_code st_ec;
        if (it->is_symlink(st_ec) || st_ec) {
            it.disable_recursion_pending();
            continue;
        }
        // Skip hidden virtual/system dirs if scanning root
        if (it->is_directory(st_ec) && !st_ec) {
            const auto name = it->path().filename().string();
            if (name == ".git" || name == "node_modules" || name == "proc" || name == "sys") {
                it.disable_recursion_pending();
            }
            continue;
        }
        if (it->is_regular_file(st_ec) && !st_ec) {
            struct stat st {};
            if (::lstat(it->path().c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
                auto sz = static_cast<std::uint64_t>(st.st_size > 0 ? st.st_size : 0);
                if (sz >= min_bytes) {
                    results.push_back({it->path(), sz, format_mtime(st.st_mtime)});
                }
            }
            ++scanned;
            if (on_progress && (scanned % 500 == 0)) {
                on_progress(0.5, "Đã kiểm tra " + std::to_string(scanned) + " tệp, tìm thấy " +
                    std::to_string(results.size()) + " tệp lớn...");
            }
        }
    }

    std::sort(results.begin(), results.end(), [](const LargeFileEntry& a, const LargeFileEntry& b) {
        return a.bytes > b.bytes;
    });
    if (results.size() > max_results) {
        results.resize(max_results);
    }

    if (on_progress && !cancel_flag.load()) {
        on_progress(1.0, "Hoàn tất! Tìm thấy " + std::to_string(results.size()) +
            " tệp ≥ " + format_bytes(min_bytes) + ".");
    }
    return results;
}

std::vector<DuplicateGroup> find_duplicate_files(
    const fs::path& root_dir,
    std::uint64_t min_bytes,
    const ProgressCallback& on_progress,
    const std::atomic<bool>& cancel_flag) {
    std::vector<DuplicateGroup> groups;
    std::error_code ec;
    if (!fs::is_directory(root_dir, ec) || ec) {
        if (on_progress) on_progress(1.0, "Thư mục không hợp lệ.");
        return groups;
    }

    if (on_progress) on_progress(0.1, "Bước 1/2: Nhóm tệp theo kích thước...");

    std::map<std::uint64_t, std::vector<fs::path>> by_size;
    fs::recursive_directory_iterator it(root_dir, fs::directory_options::skip_permission_denied, ec);
    if (!ec) {
        std::uint64_t count = 0;
        for (fs::recursive_directory_iterator end; it != end; it.increment(ec)) {
            if (cancel_flag.load()) return groups;
            if (ec) {
                ec.clear();
                continue;
            }
            std::error_code st_ec;
            if (it->is_symlink(st_ec) || st_ec) {
                it.disable_recursion_pending();
                continue;
            }
            if (it->is_directory(st_ec) && !st_ec) {
                const auto name = it->path().filename().string();
                if (name == ".git" || name == "node_modules") {
                    it.disable_recursion_pending();
                }
                continue;
            }
            if (it->is_regular_file(st_ec) && !st_ec) {
                struct stat st {};
                if (::lstat(it->path().c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
                    auto sz = static_cast<std::uint64_t>(st.st_size > 0 ? st.st_size : 0);
                    if (sz >= std::max<std::uint64_t>(min_bytes, 1)) {
                        by_size[sz].push_back(it->path());
                    }
                }
                ++count;
                if (on_progress && count % 500 == 0) {
                    on_progress(0.25, "Đã lập chỉ mục " + std::to_string(count) + " tệp...");
                }
            }
        }
    }

    std::vector<std::pair<std::uint64_t, std::vector<fs::path>>> candidates;
    for (auto& [sz, files] : by_size) {
        if (files.size() >= 2) {
            candidates.emplace_back(sz, std::move(files));
        }
    }

    if (on_progress) on_progress(0.5, "Bước 2/2: So sánh nội dung chính xác từng byte...");

    std::size_t idx = 0;
    for (auto& [sz, files] : candidates) {
        if (cancel_flag.load()) return groups;
        ++idx;

        std::map<std::uint64_t, std::vector<fs::path>> by_hash;
        for (const auto& f : files) {
            if (cancel_flag.load()) return groups;
            by_hash[hash_file_sample(f)].push_back(f);
        }

        for (auto& [h, bucket] : by_hash) {
            if (bucket.size() < 2) continue;
            std::vector<bool> used(bucket.size(), false);
            for (std::size_t i = 0; i < bucket.size(); ++i) {
                if (used[i]) continue;
                DuplicateGroup grp;
                grp.file_size = sz;
                grp.files.push_back(bucket[i]);
                used[i] = true;
                for (std::size_t j = i + 1; j < bucket.size(); ++j) {
                    if (used[j] || cancel_flag.load()) continue;
                    if (files_identical(bucket[i], bucket[j])) {
                        grp.files.push_back(bucket[j]);
                        used[j] = true;
                    }
                }
                if (grp.files.size() >= 2) {
                    groups.push_back(std::move(grp));
                }
            }
        }

        if (on_progress && !candidates.empty()) {
            double frac = 0.5 + 0.5 * (static_cast<double>(idx) / static_cast<double>(candidates.size()));
            on_progress(frac, "Đang xác minh nhóm " + std::to_string(idx) + "/" +
                std::to_string(candidates.size()) + "...");
        }
    }

    std::sort(groups.begin(), groups.end(), [](const DuplicateGroup& a, const DuplicateGroup& b) {
        return a.file_size * (a.files.size() - 1) > b.file_size * (b.files.size() - 1);
    });

    std::uint64_t wasted = 0;
    for (const auto& g : groups) {
        wasted += g.file_size * (g.files.size() - 1);
    }

    if (on_progress && !cancel_flag.load()) {
        on_progress(1.0, "Tìm thấy " + std::to_string(groups.size()) +
            " nhóm tệp trùng lặp (lãng phí " + format_bytes(wasted) + ").");
    }
    return groups;
}

std::vector<FolderUsage> analyze_home_folders(
    const ProgressCallback& on_progress,
    const std::atomic<bool>& cancel_flag) {
    fs::path home = get_home_dir();
    std::vector<FolderUsage> list;
    std::error_code ec;
    std::vector<fs::path> dirs;

    for (const auto& entry : fs::directory_iterator(home, fs::directory_options::skip_permission_denied, ec)) {
        if (ec) break;
        std::error_code st_ec;
        if (entry.is_symlink(st_ec) || st_ec) continue;
        if (entry.is_directory(st_ec) && !st_ec) {
            dirs.push_back(entry.path());
        }
    }

    std::uint64_t max_sz = 0;
    for (std::size_t i = 0; i < dirs.size(); ++i) {
        if (cancel_flag.load()) break;
        if (on_progress) {
            double frac = dirs.empty() ? 1.0 : static_cast<double>(i) / static_cast<double>(dirs.size());
            on_progress(frac, "Đang đo dung lượng: ~/" + dirs[i].filename().string());
        }
        std::uint64_t sz = compute_dir_size(dirs[i], cancel_flag);
        if (sz > 0) {
            max_sz = std::max(max_sz, sz);
            list.push_back({dirs[i].filename().string(), dirs[i], sz, 0.0});
        }
    }

    std::sort(list.begin(), list.end(), [](const FolderUsage& a, const FolderUsage& b) {
        return a.bytes > b.bytes;
    });
    if (list.size() > 14) {
        list.resize(14);
    }
    if (max_sz > 0) {
        for (auto& item : list) {
            item.ratio_of_max = static_cast<double>(item.bytes) / static_cast<double>(max_sz);
        }
    }

    if (on_progress && !cancel_flag.load()) {
        on_progress(1.0, "Hoàn tất phân tích " + std::to_string(list.size()) + " thư mục lớn nhất.");
    }
    return list;
}

bool move_to_trash(const fs::path& path, std::string& err_out) {
    int rc = spawn_command_wait({"gio", "trash", path.string()});
    if (rc == 0) {
        return true;
    }
    err_out = "Lệnh 'gio trash' trả về mã " + std::to_string(rc) + ".";
    return false;
}

bool open_in_file_manager(const fs::path& path) {
    fs::path target = path;
    std::error_code ec;
    if (fs::is_regular_file(target, ec) && !ec) {
        target = target.parent_path();
    }
    pid_t pid = ::fork();
    if (pid == 0) {
        int devnull = ::open("/dev/null", 1);
        if (devnull >= 0) {
            ::dup2(devnull, STDOUT_FILENO);
            ::dup2(devnull, STDERR_FILENO);
            ::close(devnull);
        }
        ::execlp("xdg-open", "xdg-open", target.c_str(), nullptr);
        ::_exit(127);
    }
    return pid > 0;
}

std::vector<ProcessInfo> get_top_memory_processes(std::size_t max_count) {
    std::vector<ProcessInfo> procs;
    std::error_code ec;
    const uid_t my_uid = ::getuid();
    const int my_pid = ::getpid();

    for (const auto& entry : fs::directory_iterator("/proc", fs::directory_options::skip_permission_denied, ec)) {
        if (ec) break;
        const std::string fname = entry.path().filename().string();
        if (fname.empty() || !std::all_of(fname.begin(), fname.end(), [](unsigned char c) {
                return std::isdigit(c) != 0;
            })) {
            continue;
        }
        int pid = std::atoi(fname.c_str());
        if (pid <= 1 || pid == my_pid) continue;

        std::ifstream st_file(entry.path() / "status");
        if (!st_file) continue;

        ProcessInfo p;
        p.pid = pid;
        std::string line;
        while (std::getline(st_file, line)) {
            if (line.starts_with("Name:\t")) {
                p.name = line.substr(6);
            } else if (line.starts_with("VmRSS:")) {
                std::istringstream iss(line.substr(6));
                std::uint64_t kb = 0;
                if (iss >> kb) p.rss_bytes = kb * 1024ULL;
            } else if (line.starts_with("Uid:")) {
                std::istringstream iss(line.substr(4));
                uid_t ruid = 0;
                if (iss >> ruid) p.owned_by_me = (ruid == my_uid);
            }
        }
        if (p.rss_bytes > 0 && !p.name.empty() && p.owned_by_me) {
            procs.push_back(std::move(p));
        }
    }

    std::sort(procs.begin(), procs.end(), [](const ProcessInfo& a, const ProcessInfo& b) {
        return a.rss_bytes > b.rss_bytes;
    });
    if (procs.size() > max_count) procs.resize(max_count);
    return procs;
}

bool terminate_user_process(int pid, std::string& err_out) {
    if (pid <= 1 || pid == ::getpid()) {
        err_out = "Không thể đóng tiến trình hệ thống hoặc chính ứng dụng này.";
        return false;
    }
    if (::kill(pid, SIGTERM) == 0) {
        return true;
    }
    err_out = "Không thể gửi tín hiệu SIGTERM tới PID " + std::to_string(pid) + ".";
    return false;
}

std::vector<StartupApp> get_startup_apps() {
    std::vector<StartupApp> apps;
    fs::path dir = get_home_dir() / ".config/autostart";
    std::error_code ec;
    if (!fs::is_directory(dir, ec) || ec) return apps;

    for (const auto& entry : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
        if (ec) break;
        if (entry.path().extension() != ".desktop") continue;

        StartupApp app;
        app.desktop_path = entry.path();
        app.name = entry.path().stem().string();
        app.enabled = true;

        std::ifstream in(entry.path());
        std::string line;
        while (std::getline(in, line)) {
            if (line.starts_with("Name=")) {
                app.name = line.substr(5);
            } else if (line.starts_with("Exec=")) {
                app.exec = line.substr(5);
            } else if (line == "Hidden=true" || line == "X-GNOME-Autostart-enabled=false") {
                app.enabled = false;
            }
        }
        apps.push_back(std::move(app));
    }

    std::sort(apps.begin(), apps.end(), [](const StartupApp& a, const StartupApp& b) {
        return to_lower(a.name) < to_lower(b.name);
    });
    return apps;
}

bool set_startup_app_enabled(const fs::path& desktop_path, bool enabled, std::string& err_out) {
    std::ifstream in(desktop_path);
    if (!in) {
        err_out = "Không thể đọc tệp " + desktop_path.string();
        return false;
    }
    std::vector<std::string> lines;
    std::string line;
    bool has_hidden = false;
    bool has_gnome = false;
    while (std::getline(in, line)) {
        if (line.starts_with("Hidden=")) {
            lines.push_back(enabled ? "Hidden=false" : "Hidden=true");
            has_hidden = true;
        } else if (line.starts_with("X-GNOME-Autostart-enabled=")) {
            lines.push_back(enabled ? "X-GNOME-Autostart-enabled=true" : "X-GNOME-Autostart-enabled=false");
            has_gnome = true;
        } else {
            lines.push_back(line);
        }
    }
    in.close();

    if (!has_hidden) lines.push_back(enabled ? "Hidden=false" : "Hidden=true");
    if (!has_gnome) lines.push_back(enabled ? "X-GNOME-Autostart-enabled=true" : "X-GNOME-Autostart-enabled=false");

    std::ofstream out(desktop_path, std::ios::trunc);
    if (!out) {
        err_out = "Không thể ghi tệp " + desktop_path.string();
        return false;
    }
    for (const auto& l : lines) {
        out << l << "\n";
    }
    return true;
}

std::uint64_t repair_orphaned_trashinfo() {
    fs::path trash = get_home_dir() / ".local/share/Trash";
    fs::path files_dir = trash / "files";
    fs::path info_dir = trash / "info";
    std::error_code ec;
    if (!fs::is_directory(info_dir, ec) || ec) return 0;

    std::uint64_t removed = 0;
    for (const auto& entry : fs::directory_iterator(info_dir, fs::directory_options::skip_permission_denied, ec)) {
        if (ec) break;
        if (entry.path().extension() != ".trashinfo") continue;
        std::string stem = entry.path().stem().string();
        fs::path data_path = files_dir / stem;
        std::error_code st_ec;
        if (!fs::exists(data_path, st_ec) && !st_ec) {
            if (fs::remove(entry.path(), st_ec) && !st_ec) {
                ++removed;
            }
        }
    }
    return removed;
}

bool rebuild_font_cache(std::string& msg_out) {
    int rc = spawn_command_wait({"fc-cache", "-f"});
    if (rc == 0) {
        msg_out = "Đã làm mới bộ nhớ đệm font (fc-cache -f) thành công.";
        return true;
    }
    msg_out = "Không chạy được fc-cache (mã lỗi " + std::to_string(rc) + ").";
    return false;
}

HealthScore compute_health_score(const DiskUsage& disk, const SystemInfo& sys, std::uint64_t reclaimable_bytes) {
    int score = 100;
    if (disk.used_ratio > 0.90) score -= 35;
    else if (disk.used_ratio > 0.80) score -= 22;
    else if (disk.used_ratio > 0.65) score -= 10;

    if (sys.ram_used_ratio > 0.90) score -= 25;
    else if (sys.ram_used_ratio > 0.78) score -= 14;
    else if (sys.ram_used_ratio > 0.65) score -= 6;

    if (sys.swap_used_ratio > 0.50) score -= 10;

    const std::uint64_t one_gb = 1024ULL * 1024 * 1024;
    if (reclaimable_bytes > 2 * one_gb) score -= 20;
    else if (reclaimable_bytes > one_gb / 2) score -= 12;
    else if (reclaimable_bytes > 100ULL * 1024 * 1024) score -= 5;

    score = std::clamp(score, 0, 100);
    HealthScore h;
    h.score = score;
    if (score >= 85) {
        h.status_text = "Rất tốt";
        h.detail_text = "Hệ thống hoạt động mượt mà, dung lượng ổn định.";
    } else if (score >= 65) {
        h.status_text = "Ổn định";
        h.detail_text = "Có thể dọn dẹp nhẹ hoặc đóng bớt tiến trình tốn RAM.";
    } else {
        h.status_text = "Cần tối ưu";
        h.detail_text = "Ổ đĩa hoặc RAM đang cao — nên dọn dẹp và tối ưu ngay.";
    }
    return h;
}

} // namespace cleanup
