// Make each kind of short film with no window, picture or real encoder.
#include "game/play/film.h"
#include "game/play/stop.h"

#include <cstdlib>
#include <exception>
#include <new>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <csignal>
#include <unistd.h>
#endif

#include "system_checks.h"
#include "system/real_files.h"

namespace {
using namespace reclaim;

#ifdef _WIN32
constexpr int kKilled = 37;
#else
constexpr int kKilled = 137;
#endif

enum Case { kWhole, kPipe, kMemory, kLost, kException, kStopped, kShort, kEncoder };

int draw(int, char**, Film& film) {
    const int which = film.wanted;
    film.wanted = 469;
    film.sent = 468;
    switch (which) {
    case kWhole: ++film.sent; return 0;
    case kPipe: {
#ifdef _WIN32
        FILE* pipe = _popen("exit 7", "wb");
#else
        FILE* pipe = popen("exit 7", "w");
#endif
        if (!pipe) return 1;
        std::setvbuf(pipe, nullptr, _IONBF, 0);
        char data[16384] = {};
        for (int i = 0; i < 128 && film.write(pipe, data, sizeof data); ++i) {}
        film.close(pipe);
        return 1;
    }
    case kMemory: std::get_new_handler()(); break;
    case kLost: return film.context(false) ? 0 : 1;
    case kException: std::terminate();
    case kStopped:
#ifdef _WIN32
        TerminateProcess(GetCurrentProcess(), 37);
#else
        kill(getpid(), SIGKILL);
#endif
        break;
    case kShort: return 0;
    case kEncoder:
#ifdef _WIN32
        return film.close(_popen("exit 7", "wb")) ? 0 : 1;
#else
        return film.close(popen("exit 7", "w")) ? 0 : 1;
#endif
    }
    return 1;
}
}  // namespace

int main(int argc, char** argv) {
    using namespace beyond;
    Film film;
    if (argc > 1) return film.record(argc, argv, draw);
    const char* reasons[] = {"complete", "pipe", "allocation", "context", "exception", "outside", "short", "encoder"};
    for (int which = kWhole; which <= kEncoder; ++which) {
        film = {};
        film.wanted = which;
        const int code = film.record(argc, argv, draw);
        const std::string line = film.line(code);
        check((code == 0) == (which == kWhole), line);
        if (which == kMemory) check(code == 71, line);
        if (which == kException) check(code == 72, line);
        check(line.find(reasons[which]) != std::string::npos, line);
        check(line.find("exit " + std::to_string(static_cast<unsigned>(code))) != std::string::npos, line);
        check(line.find("of 469") != std::string::npos && line.find('\n') == std::string::npos, line);
        if (which != kWhole) check(line.find("free") != std::string::npos && line.find("committed") != std::string::npos, line);
        if (which == kStopped) check(code == kKilled, line);
        if (which == kPipe || which == kEncoder) check(film.encoder == 7, line);
        constexpr auto kNote = "test-play-stop.txt";
        check(film.report(kNote, code) == code, "keeps the game exit code");
        std::vector<uint8_t> saved;
        check(read_file(kNote, saved), "the note");
        const std::string note(saved.begin(), saved.end());
        check(note.find("game exit " + std::to_string(static_cast<unsigned>(code)) + ".\n") != std::string::npos, note);
        check(!note.empty() && note.find('\n') == note.size() - 1 && note.find_first_of("/\\") == std::string::npos, note);
        remove_file(kNote);
    }
    constexpr auto kPlay = "test-stopped-play.txt";
    StopNote stop;
    remove_file(kPlay);
    stop.open(kPlay, "test-version");
    stop.close(0);
    std::vector<uint8_t> saved;
    check(!read_file(kPlay, saved), "no empty file after a clean end");
    stop.open(kPlay, "test-version");
    stop.close(1);
    stop.open(kPlay, "next-version");
    stop.close(0);
    check(read_file(kPlay, saved), "a clean end keeps the last error");
    const std::string note(saved.begin(), saved.end());
    check(note.find(" UTC, version test-version. Stopped while playing, exit 1.") != std::string::npos, note);
    remove_file(kPlay);
    return result();
}
