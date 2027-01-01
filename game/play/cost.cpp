#include "game/play/cost.h"

#include <chrono>
#include <ctime>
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

// CPU time of the thread that makes the picture. The clock can be coarse. Only use sums over many pictures.
double thread_seconds() {
#ifdef _WIN32
    FILETIME created, exited, kernel, user;
    if (GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user)) {
        const auto ticks = [](FILETIME t) { return (static_cast<uint64_t>(t.dwHighDateTime) << 32) + t.dwLowDateTime; };
        return static_cast<double>(ticks(kernel) + ticks(user)) / 1e7;
    }
#elif defined(CLOCK_THREAD_CPUTIME_ID)
    timespec t{};
    if (!clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t)) return static_cast<double>(t.tv_sec) + static_cast<double>(t.tv_nsec) / 1e9;
#endif
    return -1;
}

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
    std::fprintf(file_, "kind,step,land,x,y,rain,time,ms,mib,driver_ms,cpu_ms\n");
    using String = const char* (BEYOND_GL_CALL *)(unsigned);
    if (const auto get = function<String>("glGetString")) {
        if (const char* chip = get(0x1f01)) std::fprintf(file_, "chip,,\"%s\",,,,,,\n", chip);
    }
    if (mode == "parts") timers_ = std::make_unique<Timers>();
    graphics_.driver_time.on = mode == "frames";
    if (mode == "kept") {
        programs_ = std::string(path) + ".bin";
        std::ifstream input(programs_, std::ios::binary);
        const std::istreambuf_iterator<char> first_byte(input), end;
        graphics_.keep_programs(std::vector<uint8_t>(first_byte, end), "cost", true);
    }
}

Cost::~Cost() {
    graphics_.driver_time.on = false;
    graphics_.on_draw = {};
    if (file_) std::fclose(file_);
}

void Cost::begin() {
    if (graphics_.driver_time.on) {
        late_before_ = graphics_.late_shaders().size();
        stages_.clear();
        graphics_.driver_time.take();
        cpu_ = thread_seconds();
        before_ = beyond::Clock::now();
    }
    if (!timers_ || !timers_->make || !timers_->erase || !timers_->stamp || !timers_->read) return;
    timers_->names.clear();
    graphics_.on_draw = [this](std::string_view name) { timers_->mark(name); };
}

void Cost::mark(const char* name) {
    if (!before_) return;
    const double now = beyond::Clock::now(), cpu = thread_seconds();
    stages_.push_back({name, now - before_, graphics_.driver_time.take(), cpu < 0 ? -1 : cpu - cpu_});
    before_ = now;
    cpu_ = cpu;
}

void Cost::sent() {
    mark("Submit");
    if (graphics_.on_draw) {
        timers_->mark("end");
        graphics_.on_draw = {};
    }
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

void Cost::loading(bool notice) {
    const double now = beyond::Clock::now();
    std::fprintf(file_, "loading,,%s,,,,%.6f,%.3f,\n", notice ? "notice" : "", wall(), last_ ? (now - last_) * 1000 : 0);
    last_ = now;
}

void Cost::note(const char* kind, const Rules& state, int step, double began) {
    finish_();  // A fast return from swap does not mean the chip has finished.
    const double now = beyond::Clock::now();
    mark("Wait");
    const char* land = state.is_home() ? "yard" : state.awake ? "awake" : "heath";
    std::fprintf(file_, "%s,%d,%s,%.0f,%.0f,%.3f,%.6f,%.3f,%.1f\n", kind, step, land, state.hero.x, state.hero.y, state.rain,
                 now, (now - began) * 1000, resident());
    if (before_) {
        for (const Stage& stage : stages_) {
            std::fprintf(file_, "stage,%d,%s,,,,,%.6f,,%.6f,%.6f\n", step, stage.name, stage.wall * 1000, stage.driver * 1000, stage.cpu * 1000);
        }
        const auto& late = graphics_.late_shaders();
        for (size_t i = late_before_; i < late.size(); i++) {
            std::fprintf(file_, "late,%d,\"%.*s\",,,,,,,,\n", step, static_cast<int>(late[i].size()), late[i].data());
        }
        before_ = 0;
    }
    if (timers_ && !timers_->names.empty()) {
        timers_->report(file_, step);
        timers_->names.clear();
    }
    last_ = 0;
}

}  // namespace reclaim
