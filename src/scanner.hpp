#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace cleanup {

struct DiskUsage {
    std::string path;
    std::uint64_t total_bytes = 0;
    std::uint64_t used_bytes = 0;
    std::uint64_t free_bytes = 0;
    double used_ratio = 0.0;
};

struct SystemInfo {
    std::string hostname;
    std::string os_name;
    std::string kernel;
    std::string cpu_model;
    std::uint64_t uptime_seconds = 0;
    std::uint64_t ram_total_bytes = 0;
    std::uint64_t ram_used_bytes = 0;
    double ram_used_ratio = 0.0;
    std::uint64_t swap_total_bytes = 0;
    std::uint64_t swap_used_bytes = 0;
    double swap_used_ratio = 0.0;
};

struct FolderUsage {
    std::string name;
    std::filesystem::path path;
    std::uint64_t bytes = 0;
    double ratio_of_max = 0.0;
};

struct CleanupCategory {
    std::string id;
    std::string name;
    std::string description;
    std::string icon_name;
    std::vector<std::filesystem::path> targets;
    std::vector<std::string> excluded_top_level;
    std::vector<std::string> extension_filter;
    bool only_owned_by_current_user = false;
    int min_age_hours = 0;
    bool default_selected = true;
    bool risky = false;

    std::uint64_t bytes = 0;
    std::uint64_t file_count = 0;
    std::vector<std::filesystem::path> matched_files;
    std::vector<std::filesystem::path> matched_dirs;
    bool scanned = false;
};

struct LargeFileEntry {
    std::filesystem::path path;
    std::uint64_t bytes = 0;
    std::string modified_date;
};

struct DuplicateGroup {
    std::uint64_t file_size = 0;
    std::vector<std::filesystem::path> files; // [0] = original kept by default
};

struct ProcessInfo {
    int pid = 0;
    std::string name;
    std::uint64_t rss_bytes = 0;
    bool owned_by_me = false;
};

struct StartupApp {
    std::string name;
    std::string exec;
    std::filesystem::path desktop_path;
    bool enabled = true;
};

struct HealthScore {
    int score = 100; // 0-100
    std::string status_text;
    std::string detail_text;
};

struct CleanResult {
    std::uint64_t files_removed = 0;
    std::uint64_t dirs_removed = 0;
    std::uint64_t bytes_freed = 0;
    std::uint64_t errors = 0;
    bool dry_run = true;
};

using LogCallback = std::function<void(const std::string& message)>;
using ProgressCallback = std::function<void(double fraction, const std::string& status)>;

std::string format_bytes(std::uint64_t bytes);
std::string format_duration(std::uint64_t seconds);
DiskUsage get_disk_usage(const std::string& path = "/");
SystemInfo get_system_info();
std::filesystem::path get_home_dir();

std::vector<CleanupCategory> create_default_categories();
CleanupCategory create_custom_temp_category(const std::filesystem::path& folder);

void scan_categories(
    std::vector<CleanupCategory>& categories,
    const ProgressCallback& on_progress,
    const LogCallback& on_log,
    const std::atomic<bool>& cancel_flag);

CleanResult clean_categories(
    std::vector<CleanupCategory>& categories,
    const std::vector<bool>& selected,
    bool dry_run,
    const ProgressCallback& on_progress,
    const LogCallback& on_log,
    const std::atomic<bool>& cancel_flag);

std::vector<LargeFileEntry> find_large_files(
    const std::filesystem::path& root_dir,
    std::uint64_t min_bytes,
    std::size_t max_results,
    const ProgressCallback& on_progress,
    const std::atomic<bool>& cancel_flag);

std::vector<DuplicateGroup> find_duplicate_files(
    const std::filesystem::path& root_dir,
    std::uint64_t min_bytes,
    const ProgressCallback& on_progress,
    const std::atomic<bool>& cancel_flag);

std::vector<FolderUsage> analyze_home_folders(
    const ProgressCallback& on_progress,
    const std::atomic<bool>& cancel_flag);

bool move_to_trash(const std::filesystem::path& path, std::string& err_out);
bool open_in_file_manager(const std::filesystem::path& path);

std::vector<ProcessInfo> get_top_memory_processes(std::size_t max_count = 10);
bool terminate_user_process(int pid, std::string& err_out);

std::vector<StartupApp> get_startup_apps();
bool set_startup_app_enabled(const std::filesystem::path& desktop_path, bool enabled, std::string& err_out);

std::uint64_t repair_orphaned_trashinfo();
bool rebuild_font_cache(std::string& msg_out);
HealthScore compute_health_score(const DiskUsage& disk, const SystemInfo& sys, std::uint64_t reclaimable_bytes);

} // namespace cleanup
