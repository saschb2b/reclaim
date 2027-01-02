// Set down the version and start time while the game can still ask for them.
#pragma once

#include <ctime>

#include "core/log.h"
#include "system/real_files.h"

namespace reclaim {

class StopNote {
public:
    void open(const std::string& path, const char* version) {
        path_ = path;
        const auto now = std::time(nullptr);
        char when[32] = "unknown start";
        if (const auto* utc = std::gmtime(&now)) std::strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S UTC", utc);
        start_ = std::string(when) + ", version " + version + ". ";
        beyond::crash_start() = start_.c_str();
#ifdef _WIN32
        beyond::crash_file() = _wfopen(std::filesystem::u8path(path).c_str(), L"ab");
#else
        beyond::crash_file() = std::fopen(path.c_str(), "ab");
#endif
    }

    void close(int code) {
        FILE* file = beyond::crash_file();
        beyond::crash_file() = nullptr;
        beyond::crash_start() = "";
        if (!file) return;
        if (code) std::fprintf(file, "%sStopped while playing, exit %d.\n", start_.c_str(), code);
        std::fclose(file);
        if (!code && !beyond::file_size(path_)) beyond::remove_file(path_);
    }

private:
    std::string path_, start_;
};

}  // namespace reclaim
