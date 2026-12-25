#pragma once

#include "scanner.hpp"

#include <filesystem>
#include <fstream>
#include <string>

namespace cleanup {

struct AppSettings {
    bool dark_mode = true;
    std::string language = "auto"; // "auto", "vi", "en"
    bool dry_run_default = true;
    bool auto_scan_on_start = true;
    int tmp_min_age_hours = 24;

    static std::filesystem::path config_path() {
        return get_home_dir() / ".config/justoptimize/config.ini";
    }

    void load() {
        std::ifstream in(config_path());
        if (!in) return;
        std::string line;
        while (std::getline(in, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);
            while (!val.empty() && (val.back() == '\r' || val.back() == '\n')) val.pop_back();
            if (key == "dark_mode") dark_mode = (val == "1" || val == "true");
            else if (key == "language" && (val == "auto" || val == "vi" || val == "en")) language = val;
            else if (key == "dry_run_default") dry_run_default = (val == "1" || val == "true");
            else if (key == "auto_scan_on_start") auto_scan_on_start = (val == "1" || val == "true");
            else if (key == "tmp_min_age_hours") {
                try {
                    int h = std::stoi(val);
                    if (h >= 1 && h <= 720) tmp_min_age_hours = h;
                } catch (...) {}
            }
        }
    }

    bool save() const {
        std::error_code ec;
        auto p = config_path();
        std::filesystem::create_directories(p.parent_path(), ec);
        std::ofstream out(p, std::ios::trunc);
        if (!out) return false;
        out << "dark_mode=" << (dark_mode ? "true" : "false") << "\n";
        out << "language=" << language << "\n";
        out << "dry_run_default=" << (dry_run_default ? "true" : "false") << "\n";
        out << "auto_scan_on_start=" << (auto_scan_on_start ? "true" : "false") << "\n";
        out << "tmp_min_age_hours=" << tmp_min_age_hours << "\n";
        return true;
    }
};

} // namespace cleanup
