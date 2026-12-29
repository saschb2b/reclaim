#include "game/play/cost.h"

#include <chrono>
#include <fstream>
#include <iterator>
#include <map>

#include "system/clock.h"
#include "system/window.h"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

namespace reclaim {

namespace {

double wall() {
    return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
}

template<typename T>
T function(const char* name) {
    return reinterpret_cast<T>(beyond::Window::find_function(name));
}

double resident() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS memory{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof(memory))) return static_cast<double>(memory.WorkingSetSize) / 1048576;
#elif defined(__linux__)
    if (FILE* file = std::fopen("/proc/self/statm", "r")) {
        long pages = 0;
        const bool ok = std::fscanf(file, "%*d %ld", &pages) == 1;
        std::fclose(file);
        if (ok) return static_cast<double>(pages * sysconf(_SC_PAGESIZE)) / 1048576;
    }
#endif
    return -1;
}

}  // namespace

// Put a timestamp between two shaders on the chip. Read all of them after the picture.
struct Cost::Timers {
    void (BEYOND_GL_CALL *make)(int, unsigned*) = function<decltype(make)>("glGenQueries");
    void (BEYOND_GL_CALL *erase)(int, const unsigned*) = function<decltype(erase)>("glDeleteQueries");
    void (BEYOND_GL_CALL *stamp)(unsigned, unsigned) = function<decltype(stamp)>("glQueryCounter");
    void (BEYOND_GL_CALL *read)(unsigned, unsigned, uint64_t*) = function<decltype(read)>("glGetQueryObjectui64v");
    std::vector<unsigned> queries;
    std::vector<std::string_view> names;
    ~Timers() {
        if (!queries.empty()) erase(static_cast<int>(queries.size()), queries.data());
    }

    void mark(std::string_view name) {
        if (!names.empty() && names.back() == name) return;
        if (names.size() == queries.size()) {
            queries.resize(queries.size() + 256);
            make(256, queries.data() + names.size());
        }
        stamp(queries[names.size()], 0x8e28);  // GL_TIMESTAMP
        names.push_back(name);
    }

    void report(FILE* file, int step) {
        std::map<std::string_view, uint64_t> spent;
        uint64_t last = 0;
        for (size_t i = 0; i < names.size(); i++) {
            uint64_t now = 0;
            read(queries[i], 0x8866, &now);  // GL_QUERY_RESULT
            if (!now || now < last) return;
            if (i) spent[names[i - 1]] += now - last;
            last = now;
        }
        for (const auto& pair : spent) {
            const auto name = pair.first.empty() ? std::string_view("plain") : pair.first;
            std::fprintf(file, "shader,%d,%.*s,,,,,%.6f,\n", step, static_cast<int>(name.size()), name.data(), static_cast<double>(pair.second) / 1e6);
        }
    }
};

Cost::Cost(const char* path, beyond::Graphics& graphics, const std::string& mode)
    : file_(std::fopen(path, "w")), graphics_(graphics), finish_(function<decltype(finish_)>("glFinish")) {
    if (!ready()) return;
    std::fprintf(file_, "kind,step,land,x,y,rain,time,ms,mib\n");
    using String = const char* (BEYOND_GL_CALL *)(unsigned);
    if (const auto get = function<String>("glGetString")) {
        if (const char* chip = get(0x1f01)) std::fprintf(file_, "chip,,\"%s\",,,,,,\n", chip);
    }
    if (mode == "parts") timers_ = std::make_unique<Timers>();
    if (mode == "kept") {
        programs_ = std::string(path) + ".bin";
        std::ifstream input(programs_, std::ios::binary);
        const std::istreambuf_iterator<char> first_byte(input), end;
        graphics_.keep_programs(std::vector<uint8_t>(first_byte, end), "cost", true);
    }
}

Cost::~Cost() {
    graphics_.on_draw = {};
    if (file_) std::fclose(file_);
}

void Cost::begin() {
    if (!timers_ || !timers_->make || !timers_->erase || !timers_->stamp || !timers_->read) return;
    timers_->names.clear();
    graphics_.on_draw = [this](std::string_view name) { timers_->mark(name); };
}

void Cost::first() {
    const auto prepared = graphics_.count_prepared();
    std::fprintf(file_, "start,%d,,%d,,,%.6f,,\n", prepared.kept, prepared.all, wall());
}

bool Cost::saved() {
    if (!programs_.empty()) {
        if (const auto* bytes = graphics_.programs_to_keep()) {
            std::ofstream out(programs_, std::ios::binary);
            out.write(reinterpret_cast<const char*>(bytes->data()), static_cast<std::streamsize>(bytes->size()));
            out.close();
            if (!out) return false;
        }
    }
    return !std::ferror(file_) && std::fflush(file_) == 0;
}

void Cost::loading() {
    const double now = beyond::Clock::now();
    std::fprintf(file_, "loading,,,,,,%.6f,%.3f,\n", wall(), last_ ? (now - last_) * 1000 : 0);
    last_ = now;
}

void Cost::note(const char* kind, const Rules& state, int step, double began) {
    if (graphics_.on_draw) {
        timers_->mark("end");
        graphics_.on_draw = {};
        timers_->report(file_, step);
    }
    finish_();  // A fast return from swap does not mean the chip has finished.
    const double now = beyond::Clock::now();
    const char* land = state.is_home() ? "yard" : state.awake ? "awake" : "heath";
    std::fprintf(file_, "%s,%d,%s,%.0f,%.0f,%.3f,%.6f,%.3f,%.1f\n", kind, step, land, state.hero.x, state.hero.y, state.rain,
                 now, (now - began) * 1000, resident());
    last_ = 0;
}

}  // namespace reclaim
