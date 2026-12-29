#include "game/sound/tape.h"

#include <cstdio>

namespace reclaim {

bool Tape::save(const std::string& path) const {
    std::FILE* const file = std::fopen(path.c_str(), "wb");
    if (!file) return false;
    const uint32_t size = static_cast<uint32_t>(samples_.size() * 2);
    const uint32_t head[11] = {0x46464952, 36 + size, 0x45564157, 0x20746d66, 16, 1 | 2 << 16, kSpeed, kSpeed * 4, 4 | 16 << 16, 0x61746164, size};
    const bool all = std::fwrite(head, 1, sizeof head, file) == sizeof head && std::fwrite(samples_.data(), 2, samples_.size(), file) == samples_.size();
    return std::fclose(file) == 0 && all;
}

}  // namespace reclaim
