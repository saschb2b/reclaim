#include "game/play/film.h"

#include "system/real_files.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <new>

#ifdef _WIN32
#define PSAPI_VERSION 2
#include <windows.h>
#include <psapi.h>
#else
#include <csignal>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace reclaim {

namespace {

// No allocation, printing or unwinding left to do in the game. Its parent can still write the line.
constexpr int kNoMemory = 71, kUnhandled = 72;
using Draw = int (*)(int, char**, Film&);

int make(int argc, char** argv, Draw draw, Film& film) {
    std::set_new_handler([] { std::_Exit(kNoMemory); });
    std::set_terminate([] { std::_Exit(kUnhandled); });
#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);
#endif
    const int code = draw(argc, argv, film);
    if (film.end == Film::kRunning) film.end = code ? Film::kScene : film.sent == film.wanted ? Film::kDone : Film::kShort;
    return code ? code : film.end == Film::kDone ? 0 : 1;
}

// Wait outside the game. A forced stop cannot call a handler inside it.
#ifdef _WIN32
int watch(Film& film) {
    SECURITY_ATTRIBUTES security{sizeof security, nullptr, TRUE};
    HANDLE file = CreateFileMappingW(INVALID_HANDLE_VALUE, &security, PAGE_READWRITE, 0, sizeof film, nullptr);
    if (!file) return film.end = Film::kStart, 1;
    auto* copy = static_cast<Film*>(MapViewOfFile(file, FILE_MAP_WRITE, 0, 0, sizeof film));
    DWORD code = 1;
    if (copy) {
        new (copy) Film(film);
        film.end = Film::kStart;
        std::wstring command = GetCommandLineW();
        command += L" --writing=" + std::to_wstring(reinterpret_cast<uintptr_t>(file));
        wchar_t program[32768];
        STARTUPINFOW how{};
        how.cb = sizeof how;
        PROCESS_INFORMATION child{};
        if (GetModuleFileNameW(nullptr, program, 32768) &&
            CreateProcessW(program, command.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &how, &child)) {
            CloseHandle(child.hThread);
            if (WaitForSingleObject(child.hProcess, INFINITE) == WAIT_OBJECT_0 && GetExitCodeProcess(child.hProcess, &code)) film = *copy;
            CloseHandle(child.hProcess);
        }
        UnmapViewOfFile(copy);
    } else film.end = Film::kStart;
    CloseHandle(file);
    return static_cast<int>(code);
}
#else
int watch(int argc, char** argv, Draw draw, Film& film) {
    void* memory = mmap(nullptr, sizeof film, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) return film.end = Film::kStart, 1;
    auto* copy = new (memory) Film(film);
    film.end = Film::kStart;
    std::fflush(nullptr);
    const auto pid = fork();
    if (pid == 0) {
        const int result = make(argc, argv, draw, *copy);
        std::fflush(nullptr);
        std::_Exit(result);
    }
    int status = 0, code = 1;
    if (pid > 0) {
        pid_t ended;
        do ended = waitpid(pid, &status, 0); while (ended < 0 && errno == EINTR);
        if (ended == pid) {
            film = *copy;
            code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        }
    }
    munmap(memory, sizeof film);
    return code;
}
#endif

std::string memory_left() {
    unsigned long long free = 0, used = 0, limit = 0;
#ifdef _WIN32
    PERFORMANCE_INFORMATION m{};
    if (!GetPerformanceInfo(&m, sizeof m)) return "free and committed memory unknown";
    const unsigned long long page = m.PageSize / 1024;
    free = m.PhysicalAvailable * page;
    limit = m.CommitLimit * page;
    used = m.CommitTotal * page;
#elif defined(__linux__)
    if (FILE* f = std::fopen("/proc/meminfo", "r")) {
        char line[128];
        while (std::fgets(line, sizeof line, f)) {
            std::sscanf(line, "MemAvailable: %llu", &free);
            std::sscanf(line, "CommitLimit: %llu", &limit);
            std::sscanf(line, "Committed_AS: %llu", &used);
        }
        std::fclose(f);
    }
#endif
    if (!limit) return "free and committed memory unknown";
    return std::to_string(free / 1024) + " MiB free, " + std::to_string(used / 1024) + " of " + std::to_string(limit / 1024) + " MiB committed";
}

}  // namespace

int Film::record(int argc, char** argv, Draw draw) {
#ifdef _WIN32
    if (argc > 1 && std::strncmp(argv[argc - 1], "--writing=", 10) == 0) {
        HANDLE file = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(std::strtoull(argv[argc - 1] + 10, nullptr, 10)));
        auto* copy = static_cast<Film*>(MapViewOfFile(file, FILE_MAP_WRITE, 0, 0, sizeof(Film)));
        if (!copy) return 1;
        CloseHandle(file);
        const int result = make(argc - 1, argv, draw, *copy);
        UnmapViewOfFile(copy);
        std::fflush(nullptr);
        std::_Exit(result);
    }
    const int code = watch(*this);
#else
    const int code = watch(argc, argv, draw, *this);
#endif
    if (end == kRunning) {
        if (code == kNoMemory || static_cast<unsigned>(code) == 0xc0000017u) end = kMemory;
        else if (code == kUnhandled || static_cast<unsigned>(code) >= 0xc0000000u || code == 139 || code == 134) end = kException;
        else end = kOutside;
    }
    return !code && end != kDone ? 1 : code;
}

bool Film::context(bool present) {
    if (!present) end = kContext;
    return present;
}

bool Film::write(FILE* out, const void* data, size_t bytes) {
    if (std::fwrite(data, 1, bytes, out) != bytes || std::ferror(out)) {
        end = kPipe;
        return false;
    }
    ++sent;
    return true;
}

bool Film::close(FILE* out) {
    if (!out) return false;
#ifdef _WIN32
    encoder = _pclose(out);
#else
    const int status = pclose(out);
    encoder = status == -1 ? -1 : WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
#endif
    if (encoder && end == kRunning) end = kEncoder;
    return encoder == 0;
}

std::string Film::line(int code) const {
    constexpr const char* why[] = {"recording", "broken pipe to FFmpeg", "encoder failed", "graphics context lost", "picture size changed",
        "window closed", "scene failed", "sound failed", "allocation failed", "exception", "stopped from outside", "short film", "could not start", "complete"};
    std::string text = "Recording the opening, picture " + std::to_string(sent) + " of " + std::to_string(wanted) + ", " + why[end];
    if (encoder != -1) text += ", FFmpeg exit " + std::to_string(encoder);
    if (code) text += ", incomplete, " + memory_left();
    return text + ", game exit " + std::to_string(static_cast<unsigned>(code)) + ".";
}

int Film::report(const char* note, int code) const {
    std::string error;
    std::string text = line(code) + "\n";
    if (!beyond::write_quickly(note, {reinterpret_cast<const uint8_t*>(text.data()), text.size()}, error)) {
        if (!code) code = 1;
        text = "Could not write the recording note. " + line(code) + "\n";
    }
    std::fputs(text.c_str(), stderr);
    std::fflush(stderr);
    return code;
}

}  // namespace reclaim
