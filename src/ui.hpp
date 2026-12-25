#pragma once

#include "gtk_dyn.hpp"
#include "scanner.hpp"

#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace cleanup {

struct CategoryRowWidgets {
    void* row_box = nullptr;
    void* check = nullptr;
    void* size_label = nullptr;
    void* count_label = nullptr;
};

struct FileCheckRow {
    void* check = nullptr;
    std::filesystem::path path;
    std::uint64_t bytes = 0;
};

struct PathButtonCtx {
    std::filesystem::path path;
};

struct NavButtonCtx {
    class MainWindow* self = nullptr;
    std::string page_name;
    void* button = nullptr;
};

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    int run(int argc, char** argv);
    void post_to_ui(std::function<void()> fn);

private:
    std::filesystem::path resolve_assets_dir() const;
    void* make_svg_image(const std::string& filename, int size) const;
    void* make_nav_button(const std::string& page_name, const std::string& label, const std::string& svg_file);
    void switch_page(const std::string& page_name);

    void apply_css();
    void build_ui();
    void* build_cleanup_tab();
    void* build_large_files_tab();
    void* build_duplicates_tab();
    void* build_sysinfo_tab();
    void* build_about_tab();

    void clear_listbox(void* listbox);
    void rebuild_category_rows();
    void rebuild_large_rows();
    void rebuild_duplicate_rows();
    void rebuild_folder_rows();

    void update_disk_card();
    void update_sysinfo_card();
    void update_summary();
    void update_category_labels();
    void append_log(const std::string& line);
    void set_busy(bool busy);

    void start_scan();
    void start_clean();
    void start_large_scan();
    void start_duplicate_scan();
    void start_home_analyze();
    void add_custom_folder();
    void export_log_report();
    void handle_file_action(std::vector<FileCheckRow>& rows, bool to_trash, const std::string& kind_label, void* status_lbl, std::function<void()> after_fn);
    void set_all_selected(bool value);
    void show_message(int msg_type, const std::string& title, const std::string& body);
    bool confirm_dialog(const std::string& title, const std::string& body);
    bool pick_folder_dialog(const std::string& title, std::filesystem::path& out);

    static void on_destroy(void* widget, void* data);
    static void on_nav_clicked(void* widget, void* data);
    static void on_scan_clicked(void* widget, void* data);
    static void on_clean_clicked(void* widget, void* data);
    static void on_cancel_clicked(void* widget, void* data);
    static void on_add_folder_clicked(void* widget, void* data);
    static void on_export_log_clicked(void* widget, void* data);
    static void on_select_all_clicked(void* widget, void* data);
    static void on_deselect_all_clicked(void* widget, void* data);
    static void on_clear_log_clicked(void* widget, void* data);
    static void on_checkbox_toggled(void* widget, void* data);

    static void on_large_browse_clicked(void* widget, void* data);
    static void on_large_scan_clicked(void* widget, void* data);
    static void on_large_trash_clicked(void* widget, void* data);
    static void on_large_delete_clicked(void* widget, void* data);

    static void on_dup_browse_clicked(void* widget, void* data);
    static void on_dup_scan_clicked(void* widget, void* data);
    static void on_dup_trash_clicked(void* widget, void* data);

    static void on_analyze_home_clicked(void* widget, void* data);
    static void on_refresh_sysinfo_clicked(void* widget, void* data);
    static void on_open_path_clicked(void* widget, void* data);

    gtkdyn::GtkApi gtk_;
    std::filesystem::path assets_dir_;

    std::vector<CleanupCategory> categories_;
    std::vector<CategoryRowWidgets> rows_;

    std::vector<LargeFileEntry> large_files_;
    std::vector<FileCheckRow> large_rows_;
    std::vector<std::unique_ptr<PathButtonCtx>> large_ctxs_;
    std::filesystem::path large_scan_root_;

    std::vector<DuplicateGroup> dup_groups_;
    std::vector<FileCheckRow> dup_rows_;
    std::vector<std::unique_ptr<PathButtonCtx>> dup_ctxs_;
    std::filesystem::path dup_scan_root_;

    std::vector<FolderUsage> home_folders_;
    std::vector<std::unique_ptr<PathButtonCtx>> folder_ctxs_;

    std::vector<std::unique_ptr<NavButtonCtx>> nav_ctxs_;

    // Main window
    void* window_ = nullptr;
    void* stack_ = nullptr;
    void* cancel_btn_ = nullptr;
    void* global_spinner_ = nullptr;

    // Tab 1 widgets
    void* disk_stats_label_ = nullptr;
    void* disk_bar_ = nullptr;
    void* reclaim_value_label_ = nullptr;
    void* reclaim_sub_label_ = nullptr;
    void* list_box_ = nullptr;
    void* progress_bar_ = nullptr;
    void* status_label_ = nullptr;
    void* dry_run_check_ = nullptr;
    void* scan_btn_ = nullptr;
    void* clean_btn_ = nullptr;
    void* add_folder_btn_ = nullptr;
    void* select_all_btn_ = nullptr;
    void* deselect_all_btn_ = nullptr;
    void* log_view_ = nullptr;
    void* log_buffer_ = nullptr;

    // Tab 2 widgets (Large Files)
    void* large_path_label_ = nullptr;
    void* large_threshold_combo_ = nullptr;
    void* large_list_box_ = nullptr;
    void* large_progress_bar_ = nullptr;
    void* large_status_label_ = nullptr;
    void* large_scan_btn_ = nullptr;
    void* large_trash_btn_ = nullptr;
    void* large_delete_btn_ = nullptr;

    // Tab 3 widgets (Duplicates)
    void* dup_path_label_ = nullptr;
    void* dup_min_combo_ = nullptr;
    void* dup_list_box_ = nullptr;
    void* dup_progress_bar_ = nullptr;
    void* dup_status_label_ = nullptr;
    void* dup_scan_btn_ = nullptr;
    void* dup_trash_btn_ = nullptr;

    // Tab 4 widgets (Sysinfo & Analyzer)
    void* sys_os_label_ = nullptr;
    void* sys_kernel_label_ = nullptr;
    void* sys_cpu_label_ = nullptr;
    void* sys_uptime_label_ = nullptr;
    void* sys_ram_label_ = nullptr;
    void* sys_ram_bar_ = nullptr;
    void* sys_swap_label_ = nullptr;
    void* sys_swap_bar_ = nullptr;
    void* folder_list_box_ = nullptr;
    void* folder_progress_bar_ = nullptr;
    void* folder_status_label_ = nullptr;
    void* analyze_btn_ = nullptr;

    std::atomic<bool> busy_{false};
    std::atomic<bool> cancel_flag_{false};
    std::atomic<bool> alive_{true};
    std::thread worker_;
    bool updating_checks_ = false;
};

} // namespace cleanup
