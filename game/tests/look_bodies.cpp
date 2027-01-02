// Whether everybody who lives here has a body that the picture can draw, with a movement for each thing that they do. A new body takes the place of the clay under the same names.
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "system_checks.h"
#include "view/hero_body.h"

using namespace beyond;

namespace {

struct Who {
    const char* name;
    std::vector<const char*> moves;
};

bool read(const std::string& path, std::vector<uint8_t>& to) {
    FILE* const file = std::fopen(path.c_str(), "rb");
    if (!file) return false;
    std::fseek(file, 0, SEEK_END);
    to.resize(static_cast<size_t>(std::ftell(file)));
    std::rewind(file);
    const bool is_read = std::fread(to.data(), 1, to.size(), file) == to.size();
    std::fclose(file);
    return is_read;
}

}  // namespace

int main() {
    const std::vector<Who> all = {
        {"wolf", {"rests", "sleeps", "snores", "lifts", "stands", "listens", "watches", "hears", "walks", "stalks", "runs", "crouches", "leaps", "bites", "pants", "flees", "keeps_away", "drinks", "waits", "seeks", "gets_up", "falls", "lies", "gathers"}},
        {"mud", {"swims", "rises", "leaps", "stuck", "crawls", "digs"}},
        {"old", {"swims", "jumps", "lies", "gapes", "tired"}},
        {"dog", {"sleeps", "lifts", "stands", "walks", "runs"}},
        {"sheep", {"stands", "grazes", "walks"}},
        {"bed", {"opens"}},
        {"her", {"stands", "walks", "watches", "listens", "gets_up", "at_right", "at_left", "opens", "holds"}},
        {"okka", {"sits", "walks"}},
        {"fenna", {"sits", "stands", "walks"}},
        {"tjark", {"sits", "stands", "walks"}},
        {"jelle", {"sits", "stands", "walks"}},
        {"small", {"stands", "walks", "runs", "halts", "gazes", "braces", "shows", "stares", "hides", "gives", "sleeps", "lies", "wakes", "pulls", "peers", "looks_back", "listens", "hears", "asks"}},
        {"tussock", {"stands", "walks", "runs", "halts", "gazes", "braces", "stares", "hides", "sleeps", "lies", "wakes", "sees_her", "waits", "guards", "hears"}},
        {"small-dry", {"lies"}},
        {"tussock-dry", {"lies"}},
        {"sip", {"stands", "gazes", "stares", "braces", "lies"}},
        {"sip-dry", {"lies"}},
    };
    for (const Who& who : all) {
        std::vector<uint8_t> file;
        std::string error;
        HeroBody body;
        const std::string name = who.name;
        const bool is_there = read(std::string(RECLAIM_FOLDER) + "/game/models/living/" + name + ".glb", file) && body.read({file.data(), file.size()}, error);
        check(is_there, name + " has a body. " + error);
        if (!is_there) continue;
        size_t quads = 0;
        for (const HeroBody::Part& part : body.parts) quads += part.quads;
        check(quads < 15000 / 2, name + " is light enough");
        for (const char* const move : who.moves) {
            const HeroBody::Movement* const found = body.movement(move);
            check(found != nullptr, name + " has the movement " + move);
            if (!found) continue;
            const bool goes = std::string(move) == "walks" || std::string(move) == "runs" || std::string(move) == "stalks" || std::string(move) == "flees";
            if (goes) check(found->loops && found->ahead > 0, name + " gets ahead when it " + move);
            // Nobody hangs in the air or in the ground: at the end of it a bone is still close to where it belongs.
            HeroPose pose;
            std::vector<float> rows;
            for (const float part : {0.0f, 0.37f, 1.0f}) {
                body.pose(*found, part, pose);
                body.bend(pose, rows, {});
                bool is_near = true;
                for (const float number : rows) is_near = is_near && std::fabs(number) < 120;
                check(is_near, name + " stays in one piece when it " + move);
            }
        }
    }
    return result();
}
