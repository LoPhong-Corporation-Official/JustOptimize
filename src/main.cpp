#include "scanner.hpp"
#include "ui.hpp"

#include <atomic>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    // Optional CLI smoke-test mode: --cli-scan
    if (argc > 1 && std::string(argv[1]) == "--cli-scan") {
        auto disk = cleanup::get_disk_usage(cleanup::get_home_dir().string());
        std::cout << "Disk: " << cleanup::format_bytes(disk.used_bytes)
                  << " / " << cleanup::format_bytes(disk.total_bytes)
                  << " (free " << cleanup::format_bytes(disk.free_bytes) << ")\n";

        auto cats = cleanup::create_default_categories();
        std::atomic<bool> cancel{false};
        cleanup::scan_categories(
            cats,
            nullptr,
            [](const std::string& msg) { std::cout << msg << "\n"; },
            cancel);

        std::uint64_t total = 0;
        for (const auto& c : cats) {
            total += c.bytes;
        }
        std::cout << "Total reclaimable: " << cleanup::format_bytes(total) << "\n";
        return 0;
    }

    cleanup::MainWindow app;
    return app.run(argc, argv);
}
