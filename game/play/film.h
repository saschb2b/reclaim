// The recorder keeps these numbers even when the game cannot return from a picture.
// Only values here. The other process has its own addresses.
#pragma once

#include <cstdio>
#include <string>

namespace reclaim {

struct Film {
    enum End { kRunning, kPipe, kEncoder, kContext, kSize, kWindow, kScene, kSound, kMemory, kException, kOutside, kShort, kStart, kDone };
    End end = kRunning;
    int wanted = 0, sent = 0, encoder = -1;
    bool write(FILE* out, const void* data, size_t bytes);
    bool close(FILE* out);
    bool context(bool present);
    int record(int argc, char** argv, int (*draw)(int, char**, Film&));
    std::string line(int code) const;
    int report(const char* note, int code) const;
};

}  // namespace reclaim
