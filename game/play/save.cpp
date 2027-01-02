#include "game/play/save.h"

#include <SDL_filesystem.h>
#include <algorithm>
#include <chrono>
#include <filesystem>

#include "core/zip.h"
#include "system/real_files.h"

namespace reclaim {

std::string Save::folder(bool sip) {
    char* path = SDL_GetPrefPath("", sip ? "Reclaim-Sip" : "Reclaim");
    std::string result = path ? path : "";
    SDL_free(path);
    return result;
}

Save::Save(std::string path) : folder_(std::move(path)) {
    if (!folder_.empty() && folder_.back() != '/' && folder_.back() != '\\') folder_ += '/';
}

Read Save::read(const char* name, std::vector<uint8_t>& data, uint8_t latest) const {
    if (folder_.empty()) return Read::kDamaged;
    const auto path = folder_ + name;
    beyond::FileReader in;
    if (!in.open(path)) {
        std::error_code error;
        if (!std::filesystem::exists(std::filesystem::u8path(path), error) && !error) return Read::kEmpty;
        return Read::kDamaged;
    }
    if (in.size() < 9 || in.size() > 8 * 1024 * 1024) return Read::kDamaged;
    data.resize(static_cast<size_t>(in.size()));
    if (!in.read(0, data.data(), data.size())) return Read::kDamaged;
    const beyond::Bytes file{data.data(), data.size()};
    const size_t end = data.size() - 4;
    if (beyond::crc32(file.part(0, end)) != file.u32(end)) return Read::kDamaged;
    data.resize(end);
    return data[4] >= 1 && data[4] <= latest ? Read::kReady : Read::kUnknown;
}

bool Save::put(const char* name, std::vector<uint8_t>& data) {
    if (folder_.empty()) return false;
    const uint32_t sum = beyond::crc32({data.data(), data.size()});
    for (int i = 0; i < 32; i += 8) data.push_back(static_cast<uint8_t>(sum >> i));
    std::string error;
    if (!beyond::write_file(folder_ + name, {data.data(), data.size()}, error)) return false;
    beyond::keep_names(folder_);
    return true;
}

Read Save::options(Options& into) {
    std::vector<uint8_t> data;
    Read result = read("options", data, 2);  // the first version knew no sound
    if (result == Read::kReady) {
        if (data.size() != (data[4] > 1 ? 10u : 9u) || std::memcmp(data.data(), "RCLO", 4) != 0 ||
            data[5] > 1 || data[6] > 1 || data[7] > 1 || data[8] > 4 || data.back() > 10) result = Read::kDamaged;
        else into = {bool(data[5]), bool(data[6]), bool(data[7]), data[8], data[4] > 1 ? data[9] : Options().sound};
    }
    options_locked_ = result != Read::kEmpty && result != Read::kReady;
    return result;
}

bool Save::write(const Options& values) {
    std::vector<uint8_t> data{'R','C','L','O',2,values.full,values.sync,values.rumble,static_cast<uint8_t>(values.family),static_cast<uint8_t>(values.sound)};
    return !options_locked_ && put("options", data);
}

double Save::days_away() const {
    std::error_code error;
    const auto written = std::filesystem::last_write_time(std::filesystem::u8path(folder_ + "journey"), error);
    if (error) return 0;
    return std::max(0.0, std::chrono::duration<double>(std::filesystem::file_time_type::clock::now() - written).count() / 86400);
}

bool Save::set_aside() {
    if (locked_) return true;
    const std::string from = folder_ + "journey";
    std::error_code error;
    if (!std::filesystem::exists(std::filesystem::u8path(from), error)) return !error;
    std::string reason;
    if (!beyond::rename_file(from, folder_ + "journey.old", reason)) return false;
    beyond::keep_names(folder_);
    return true;
}

bool Save::due(const Rules& state) {
    if (part_ != state.opening) {
        part_ = state.opening;
        steps_ = 0;
        return true;
    }
    if (state.sip.phase == LastSip::kPour && state.sip.ticks == 0) steps_ = 45 * 60;
    const bool now = ++steps_ >= 45 * 60 || state.is_home() != home_ || state.awake != awake_ || state.dark != dark_ ||
                     rests_ != state.notes.rests || state.autumn != autumn_ || state.panel.open() != panel_ ||
                     (sitting_ && !state.hero.sits);
    if (now) steps_ = 0;
    home_ = state.is_home();
    dark_ = state.dark;
    awake_ = state.awake;
    autumn_ = state.autumn;
    rests_ = state.notes.rests;
    panel_ = state.panel.open();
    sitting_ = state.hero.sits;
    return now;
}

}  // namespace reclaim
