// Pictures of the land without a window that anybody sees: shot OUT.png key=value ...
//   q=2 (quality 0-3)  land=dry|awake|home|yard (that of the opening, which goes on beyond its gate)  x= y= (where she is)  clock= (0-1, or how dark it is at home)  days= (since the stone was lifted, up to 3.9)
//   film=KEYS.txt (a film of that instead of a picture, see `Key`)  to=COMMAND (a program that reads its pictures one after the other, 30 for each second, four bytes for each point)
//   wind_on= root_on= (the skill that has that piece)  do=STEP:ACT,STEP:ACT (more than one act. A number: she walks there from now on, stand: she stops, run and walk: she holds the button from then on or lets it go)
//   foe= (so far before her lies a wolf)  foes=3 (so many are around her instead, awake and after her, the first one that far away)
//   hp=1 (so many blows each of the pack still takes)  old_at=44 (the old one lies on dry ground so far before her, where no blade gets into it)
//   steps= (of the rules before the picture)  walk= (degrees, 0 is east)  act=sweep|stone|ember|roll  at= (in which of the steps)  wind= (degrees)  rain= wet=  autumn=1  lit=1 (her fire)  bare=1 (her hat is off)  care=1|2|3 (she kneels, pours, and is seen)
//   wide= high= (of the picture)  more= (so many pictures, one every `every` steps, as OUT-1.png and so on)
//   film=OUT.mp4 (those `more` pictures become a film instead, as fast as the game goes. ffmpeg has to be there)
//   lost= (how many shores the lake has sunk)
//   hour= (at home, 0-24, beside clock=)  inside=1 (she has been in her house for a while)
//   gate= (that of the yard, from 0, shut, to 1)  tea=5,4,1,1 (Taper's cup from 5, full, to 0, the heap of pods from 4 to 1 or 0 for none, and whether the cup and the pot stand on the table)  in_bed=1 (somebody lies under the quilt of the child)  bucket=300,250,0.2 (where it stands, and so many seconds after a knock from the west)  basket=1 (in her arms)  basket=280,250 (on the ground)  young=1
//   look_x= look_y= (the middle of the picture, if that is not where she is)
//   her_x= her_y= (where the one who raised her is. In the yard she stands there)  tale= told= (how far the tale at home is, Rules::step_home)
//   pack=2,0,3 (each wolf beside her stays in one state, by its number in Beast::State, and all of them look to face= degrees, or each another way)  apart=52 rows=38 (how much room each of them has)
//   bank=20 (nothing but grass and a bank that high, from north to south at x=800. It breaks off to the east, or to the west with bank_west=1)
//   clouds_x= clouds_y= (how far the clouds have gone, each from 0 to 1, and to 3 for the large ones of the night. One place of the land lies in the sun with one, and in their shade with another)  clouds_by=0.01 (so far they go across in each step besides, for all of a passage in one run)  clouds=0 (they throw no shadow)
//   air= (how thick it lies where the ground is low, from 0 to 1)
//   play=SECONDS:STATE:SPEED:DEGREES:SIGN,... play_x= play_y= (one of the pack alone, which does this from there, one after the other. What comes after the state may be left out. SIGN: what it has noticed, by its number in Beast::Why)
//   struck=STEP:DEGREES,... (a blade drives it there, 0 to the east and 90 to the south. The fourth is the last one)
//   mud=13,8 old=19 (the same for those in the mud and for the old one)  alone=1 (nobody but her)
//   people=WHO:X:Y:DEGREES:SITS,... (1 Okka, 2 Fenna, 3 Tjark, 4 Jelle, 9 the dog: each is there, looks that way, and sits if the last one is 1)  sits=1 (Taper does)
//   few=3 (only so many of the pack)  meets=STEP (from then on she goes at whoever hunts her and strikes. The rules do the rest, and what each of the pack turns to is printed)
//   yard=1 (the yard of the beginning, with Taper at six. She goes with walk= and push=, from 0 to 1)  gran= (what Gran does there, by its number in State::Gran::Pose)  gran_dir= (degrees, where the sound is)
//   touch=1 (Taper lays her hand on her shoulder)  let_go=1 (and has just taken it away)  hat= (whose it is, by its number in State::Hat::Wearer)  hat_x= hat_y= hat_up= (where it flies)  back=1 (she looks over her shoulder)  basket=1 (she carries it)
// RECLAIM_KEPT=FILE keeps what the driver has made of the shaders, so that the next picture does not wait for that.
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>

#include "core/png.h"
#include "game/look/land_view.h"
#include "game/play/yard_props.h"
#include "game/rules/bank.h"
#include "game/rules/coming.h"
#include "game/rules/waterworks.h"
#include "game/play/engine.h"
#include "system/window.h"
#include "view/hero_body.h"
#include "view/wind.h"

using namespace beyond;

namespace {

double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

bool read_file(const std::string& path, std::vector<uint8_t>& to) {
    FILE* const file = std::fopen(path.c_str(), "rb");
    if (!file) return false;
    std::fseek(file, 0, SEEK_END);
    to.resize(static_cast<size_t>(std::ftell(file)));
    std::rewind(file);
    const bool is_read = std::fread(to.data(), 1, to.size(), file) == to.size();
    std::fclose(file);
    return is_read;
}

bool read_model(const std::string& path, std::vector<uint8_t>& to) {
    const char* const folder = std::getenv("RECLAIM_FILES");
    return read_file(std::string(folder ? folder : "game") + "/" + path, to);
}

FILE* open_film(const std::string& path, const Size& size, double pictures) {
    const std::string command = "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s " + std::to_string(size.width) + "x" + std::to_string(size.height) + " -r " + std::to_string(pictures) +
                                " -i - -threads 4 -c:v libx264 -crf 17 -preset veryfast -pix_fmt yuv420p \"" + path + "\"";
#ifdef _WIN32
    return _popen(command.c_str(), "wb");
#else
    return popen(command.c_str(), "w");
#endif
}

void close_film(FILE* film) {
#ifdef _WIN32
    _pclose(film);
#else
    pclose(film);
#endif
}

void write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    FILE* const file = std::fopen(path.c_str(), "wb");
    if (!file) return void(printf("cannot write %s\n", path.c_str()));
    std::fwrite(bytes.data(), 1, bytes.size(), file);
    std::fclose(file);
}

// A line of a film: its second, and what is so then. Between two lines all of it goes on evenly, but she walks to the place of the next one. `pull` is how much the camera looks at a
// place of its own and not at her, and `light` how much one sees of the picture.
struct Key {
    enum { kSecond, kDays, kClock, kRain, kWet, kClouds, kLookX, kLookY, kPull, kGoX, kGoY, kLight, kAll };
    double is[kAll];
};
// A line `who KIND SECOND X Y` says where one of the people is then (Person::Kind). Between two of them that one walks.
struct Stop {
    int kind;
    double second, x, y;
};

std::vector<Key> read_keys(const std::string& path, std::vector<Stop>& stops) {
    std::vector<Key> keys;
    std::vector<uint8_t> bytes;
    if (!read_file(path, bytes)) return keys;
    std::istringstream lines(std::string(bytes.begin(), bytes.end()));
    for (std::string line; std::getline(lines, line);) {
        std::istringstream words(line.substr(0, line.find('#')));
        if (line.compare(0, 4, "who ") == 0) {
            std::string who;
            Stop stop{};
            if (words >> who >> stop.kind >> stop.second >> stop.x >> stop.y) stops.push_back(stop);
            continue;
        }
        Key key;
        int count = 0;
        while (count < Key::kAll && words >> key.is[count]) count++;
        if (count == Key::kAll) keys.push_back(key);
    }
    return keys;
}

FILE* start_reader(const std::string& command) {
#ifdef _WIN32
    return _popen(command.c_str(), "wb");
#else
    return popen(command.c_str(), "w");
#endif
}
int wait_for_reader(FILE* reader) {
#ifdef _WIN32
    return _pclose(reader);
#else
    return pclose(reader);
#endif
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) return printf("shot OUT.png key=value ...\n"), 1;
    std::map<std::string, std::string> given;
    for (int i = 2; i < argc; i++) {
        const std::string one = argv[i];
        const size_t at = one.find('=');
        if (at != std::string::npos) given[one.substr(0, at)] = one.substr(at + 1);
    }
    const auto number = [&](const char* key, double usual) { return given.count(key) ? std::atof(given[key].c_str()) : usual; };
    const auto word = [&](const char* key, const char* usual) { return given.count(key) ? given[key] : std::string(usual); };
    const Quality quality = static_cast<Quality>(static_cast<int>(number("q", 2)));
    const Size size{static_cast<int>(number("wide", 1280)), static_cast<int>(number("high", 720))};
    Window window;
    Drawing drawing;
    WindowSettings settings;
    settings.title = "Reclaim";
    settings.full_screen = false;
    settings.width = size.width, settings.height = size.height;
    settings.hidden = true;
    std::string error;
    if (!window.open(settings, error)) return printf("window: %s\n", error.c_str()), 1;
    Engine engine(make_game(), drawing);
    if (!drawing.start(engine.game, Window::find_function, error, true)) return printf("drawing: %s\n", error.c_str()), 1;
    Graphics& graphics = drawing.graphics;
    HeroBody::set_files(read_model);
    const char* const kept = std::getenv("RECLAIM_KEPT");
    if (kept) {
        std::vector<uint8_t> programs;
        if (!read_file(kept, programs)) programs.clear();
        graphics.keep_programs(std::move(programs), "shot", true);
    }

    reclaim::Rules rules;
    const std::string land = word("land", "dry");
    const bool is_yard = number("yard", 0) > 0;
    if (is_yard) {
        reclaim::Bench bench;
        bench.open();
        rules = bench.game;
        rules.hero.young = true;
    } else if (land == "home" || land == "yard") rules.start_home(land == "yard");
    else rules.start_heath(land == "awake" && !given.count("days"));
    if (given.count("sip")) {  // sip=-1 (the three at the lake, and she kneels beside them), or sip=WHICH,TICKS (that one wakes)
        int which = -1, ticks = 0;
        std::sscanf(word("sip", "").c_str(), "%d,%d", &which, &ticks);
        rules.start_sip();
        rules.hero.x = reclaim::LastSip::knees.x, rules.hero.y = reclaim::LastSip::knees.y, rules.hero.dir = reclaim::kPi, rules.hero.sits = true;
        rules.sip.phase = which < 0 ? reclaim::LastSip::kChoose : reclaim::LastSip::kWake, rules.sip.at = static_cast<int8_t>(which), rules.sip.ticks = ticks;
        double way = 180;
        if (std::sscanf(word("kneels", "").c_str(), "%lf,%lf,%lf", &rules.hero.x, &rules.hero.y, &way) == 3) given["walk"] = word("kneels", "").substr(word("kneels", "").rfind(',') + 1);
    }
    if (given.count("clock")) (rules.is_home() ? rules.dark : rules.clock) = number("clock", 0);
    if (given.count("days")) rules.bring_all_water(number("days", 0));
    if (given.count("lost")) rules.sink_lake(static_cast<int>(number("lost", 0)));
    if (given.count("wind")) rules.wind.a = rules.wind.to = number("wind", 0) * reclaim::kPi / 180, rules.wind.lee_is_east = std::cos(rules.wind.a) > 0;
    if (number("autumn", 0) > 0) rules.people.clear();
    rules.hero.bare = number("bare", 0) > 0;
    rules.hero.care = static_cast<reclaim::Hero::Care>(static_cast<int>(number("care", 0)));
    rules.autumn = number("autumn", 0) > 0, rules.hearth_lit = number("lit", 0) > 0;
    rules.rain = number("rain", rules.rain), rules.wet = number("wet", rules.wet);
    if (given.count("rain")) rules.clouds = std::max(rules.clouds, rules.rain);
    if (given.count("x")) rules.hero.x = number("x", 0), rules.hero.y = number("y", 0);
    rules.hero.dir = number("walk", 90) * reclaim::kPi / 180;
    rules.cut = {};
    if (given.count("few")) rules.wolves.resize(std::min(rules.wolves.size(), static_cast<size_t>(number("few", 3))));
    if (rules.is_home() && !rules.people.empty() && given.count("her_x")) rules.people[0].x = number("her_x", 0), rules.people[0].y = number("her_y", 0);
    rules.hour = number("hour", 0);
    if (given.count("inside")) rules.indoors.much = 1;
    if (!is_yard || given.count("gate")) rules.gate = number("gate", 1);
    rules.in_bed = number("in_bed", 0) != 0;
    if (given.count("bucket")) {
        rules.bucket.is_there = true;
        std::sscanf(word("bucket", "").c_str(), "%lf,%lf,%lf", &rules.bucket.at.x, &rules.bucket.at.y, &rules.bucket.since);
    }
    if (given.count("basket")) rules.basket = std::sscanf(word("basket", "").c_str(), "%lf,%lf", &rules.basket_at.x, &rules.basket_at.y) < 2, rules.basket_stands = !rules.basket;
    if (given.count("young")) rules.hero.young = true;
    if (given.count("tea")) {  // tea=CUP,PODS,HAS_CUP,HAS_POT
        int told[4] = {0, 0, 1, 1};
        std::sscanf(word("tea", "").c_str(), "%d,%d,%d,%d", &told[0], &told[1], &told[2], &told[3]);
        rules.tea.cup = told[0], rules.tea.pods = told[1], rules.tea.has_cup = told[2] != 0, rules.tea.has_pot = told[3] != 0;
    }
    if (given.count("tale")) rules.story.at = static_cast<int>(number("tale", 0)), rules.story.told = static_cast<uint32_t>(number("told", 0));
    if (given.count("foe") && !given.count("foes") && !rules.wolves.empty()) rules.wolves[0].x = rules.hero.x + std::cos(rules.hero.dir) * number("foe", 22), rules.wolves[0].y = rules.hero.y + std::sin(rules.hero.dir) * number("foe", 22);
    // Some of the pack that have seen her already, all around her
    for (size_t i = 0; i < std::min(rules.wolves.size(), static_cast<size_t>(number("foes", 0))); i++) {
        reclaim::Beast& wolf = rules.wolves[i];
        const double way = rules.hero.dir + 0.5 + static_cast<double>(i) * 2.1, far = number("foe", 60) + 26 * static_cast<double>(i);
        wolf.x = rules.hero.x + std::cos(way) * far, wolf.y = rules.hero.y + std::sin(way) * far;
        wolf.post = {wolf.x, wolf.y}, wolf.suspects = 1, wolf.why = reclaim::Beast::kSeen;
        wolf.state = reclaim::Beast::kChase, wolf.under = false, wolf.has_aim = true, wolf.aim = {rules.hero.x, rules.hero.y}, wolf.dir = way + reclaim::kPi;
    }
    if (given.count("hp")) for (reclaim::Beast& wolf : rules.wolves) wolf.hp = static_cast<int>(number("hp", 4));
    if (given.count("old_at")) {  // The old one lies on dry ground that far before her, and its hide is hard.
        rules.wake_old();
        reclaim::Beast& old = rules.old[0];
        old.x = rules.hero.x + std::cos(rules.hero.dir) * number("old_at", 44), old.y = rules.hero.y + std::sin(rules.hero.dir) * number("old_at", 44);
        old.state = reclaim::Beast::kMouth, old.under = false, old.bit = true, old.dir = rules.hero.dir + reclaim::kPi;
    }
    const auto skill_of = [](const std::string& name) { return name == "sweep" ? reclaim::kSweep : name == "stone" ? reclaim::kThrow : name == "ember" ? reclaim::kEmber : reclaim::kRoll; };
    if (given.count("wind_on")) rules.have[reclaim::kWind] = true, rules.on[reclaim::kWind] = static_cast<int8_t>(skill_of(word("wind_on", "")));
    if (given.count("root_on")) rules.have[reclaim::kRoot] = true, rules.on[reclaim::kRoot] = static_cast<int8_t>(skill_of(word("root_on", "")));
    if (given.count("bank")) {
        reclaim::Land& heath = rules.land;
        heath.high.clear(), heath.things.clear(), heath.channel.line.clear();
        std::fill(heath.solid.begin(), heath.solid.end(), 0), std::fill(heath.ground.begin(), heath.ground.end(), reclaim::Ground::kGrass);
        for (size_t i = 0; i < heath.cells(); i++) heath.full[i] = static_cast<float>(0.3 + 0.3 * reclaim::noise(heath.middle(static_cast<int>(i)).x / 40, heath.middle(static_cast<int>(i)).y / 40, 90)), heath.reed[i] = 0;
        heath.grass = heath.full;
        reclaim::Line line{{806, 330}, {796, 420}, {804, 508}, {795, 600}, {803, 700}};
        if (given.count("bank_west")) std::reverse(line.begin(), line.end());
        reclaim::add_bank(heath, {line, number("bank", 20)});
        heath.mark_shelter();
    }
    if (given.count("channel")) {
        reclaim::lay_channel(rules.land, reclaim::channel_of_the_heath());
        rules.land.mark_shelter();
    }
    if (given.count("list")) {
        for (const reclaim::Thing& thing : rules.land.things) printf("%d %.0f %.0f size %.2f look %.2f\n", static_cast<int>(thing.kind), thing.x, thing.y, thing.r, thing.look);
        return 0;
    }

    double begun = now();
    ShaderSet shaders(graphics);
    reclaim::LandView view(engine.world, drawing, shaders);
    if (given.count("eye")) {  // eye=X,Y,Z,AWAY,DOWN,TURN,VIEW: LandView::LowEye, as TiltedCamera::Follow has them, and part=
        auto& low = view.low_eye;
        std::sscanf(word("eye", "").c_str(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf", &low.at.x, &low.at.y, &low.at.z, &low.at.away, &low.at.down, &low.at.turn, &low.at.view);
        std::sscanf(word("dust", "").c_str(), "%f,%f,%f,%f", &low.dust_from, &low.dust_over, &low.dust_most, &low.dust_light);
        low.is_wanted = true, low.part = number("part", 1), low.all_sides = number("sides", 0) > 0, low.camp = given.count("sip") > 0;
    }
    view.open(size, quality, is_yard);
    printf("opened in %.2f s\n", now() - begun);
    begun = now();
    // Linking alone misses the first reflections. Record what the driver actually drew.
    const bool check_room = number("check_room", 0) != 0;
    bool late = false;
    int walking = 0;
    std::set<std::string_view> drawn;
    if (check_room) graphics.on_draw = [&](std::string_view name) {
        if (!name.empty() && drawn.insert(name).second && walking > 0) {
            printf("step %d first drew with %s\n", walking, std::string(name).c_str());
            late = true;
        }
    };
    view.begin(rules);
    view.set_clouds(number("clouds", 1));
    if (given.count("clouds_x")) beyond::Clouds::own = {static_cast<float>(number("clouds_x", 0)), static_cast<float>(number("clouds_y", 0))};
    int portions = 0;
    double longest = 0;
    for (double last = now(); view.prepare(rules); portions++, last = now()) longest = std::max(longest, now() - last);
    printf("the land in %.2f s, %d portions, the longest %.2f\n", now() - begun, portions, longest);

    const int canvas = graphics.add_surface(size.width, size.height);
    const auto draw = [&](const reclaim::Rules& state) {
        graphics.set_target(canvas);
        graphics.clear(0xff000000);
        graphics.set_view(0, 0, static_cast<float>(size.width), static_cast<float>(size.height), {0, 0, size.width, size.height});
        view.draw(state, {0, 0, static_cast<float>(size.width), static_cast<float>(size.height)});
        if (is_yard) reclaim::YardProps{drawing, view, size.width, size.height, size.width / view.camera().width()}.show(state, state.time * 40);
        graphics.reset_target();
        uint8_t pixel[4];
        graphics.read(canvas, {0, 0, 1, 1}, pixel);  // waits for the graphics chip
    };
    const auto save = [&](const std::string& path) {
        Pixels picture{size.width, size.height, std::vector<uint8_t>(static_cast<size_t>(size.width * size.height * 4))};
        graphics.read(canvas, {0, 0, size.width, size.height}, picture.rgba.data());
        for (size_t at = 3; at < picture.rgba.size(); at += 4) picture.rgba[at] = 255;
        write_file(path, write_png(picture));
    };
    if (given.count("dives")) {  // dives=STAYS,LASTS: the low eye goes down in so many seconds, stays, and comes up again. to= reads the pictures.
        double stays = 3, lasts = 2;
        std::sscanf(word("dives", "").c_str(), "%lf,%lf", &stays, &lasts);
        FILE* const reader = start_reader(word("to", ""));
        if (!reader) return printf("nobody reads it\n"), 1;
        std::vector<uint8_t> picture(static_cast<size_t>(size.width * size.height * 4));
        graphics.on_draw = [&](std::string_view name) {
            if (!name.empty() && drawn.insert(name).second) printf("first drew with %s\n", std::string(name).c_str());
        };
        double since = now();
        view.after = [&](const char* part) {
            if (const double took = 1000 * (now() - since); took > 15) printf("%s: %.1f ms\n", part, took);
            since = now();
        };
        for (int step = 0; step < static_cast<int>(60 * (2 + stays + 2 * lasts)); step++) {
            const double second = step / 60.0 - 1, hour = rules.clock;
            rules.step(1.0 / 60, {});
            rules.clock = hour;
            view.step(rules, 1.0 / 60);
            view.low_eye.part = second <= 0 ? 0 : second < lasts ? reclaim::smooth(0, lasts, second) : second < lasts + stays ? 1 : 1 - reclaim::smooth(0, lasts, second - lasts - stays);
            const double before = since = now();
            draw(rules);
            if (const double took = 1000 * (now() - before); took > 25) printf("%.2f s: %.1f ms\n", step / 60.0, took);
            rules.events.clear();
            if (step % 2) continue;
            graphics.read(canvas, {0, 0, size.width, size.height}, picture.data());
            if (std::fwrite(picture.data(), 1, picture.size(), reader) != picture.size()) return printf("the reader has stopped\n"), 1;
        }
        const int ended = wait_for_reader(reader);
        view.close(), window.close();
        return ended;
    }
    if (given.count("film")) {
        std::vector<Stop> stops;
        const std::vector<Key> keys = read_keys(word("film", ""), stops);
        if (keys.size() < 2) return printf("no film in %s\n", word("film", "").c_str()), 1;
        FILE* const reader = start_reader(word("to", ""));
        if (!reader) return printf("nobody reads it\n"), 1;
        std::vector<uint8_t> picture(static_cast<size_t>(size.width * size.height * 4));
        const double first = keys.front().is[Key::kSecond], last = keys.back().is[Key::kSecond];
        rules.hero.x = keys[0].is[Key::kGoX], rules.hero.y = keys[0].is[Key::kGoY];
        size_t next = 1;
        reclaim::Rules shown;
        if (given.count("alone")) rules.wolves.clear(), rules.sleepers.clear();  // Nobody bites her whom one does not see.
        for (int step = 0; first + step / 60.0 < last; step++) {
            const double second = first + step / 60.0;
            while (next + 1 < keys.size() && second >= keys[next].is[Key::kSecond]) next++;
            const Key &from = keys[next - 1], &to = keys[next];
            const double part = reclaim::clamp((second - from.is[Key::kSecond]) / std::max(to.is[Key::kSecond] - from.is[Key::kSecond], 0.001), 0, 1);
            const auto is = [&](int what) { return reclaim::lerp(from.is[what], to.is[what], part); };
            reclaim::Input pressed;
            const double x = to.is[Key::kGoX] - rules.hero.x, y = to.is[Key::kGoY] - rules.hero.y, far = reclaim::length(x, y);
            if (far > 600) rules.hero.x = to.is[Key::kGoX], rules.hero.y = to.is[Key::kGoY];  // a cut
            else if (far > 3) pressed.x = x / far, pressed.y = y / far;
            rules.step(1.0 / 60, pressed);
            rules.wake = is(Key::kDays), rules.clock = is(Key::kClock), rules.rain = is(Key::kRain), rules.wet = is(Key::kWet), rules.clouds = is(Key::kClouds);
            rules.clock = std::fmod(rules.clock, 1);
            shown = rules;
            if (given.count("alone")) shown.wolves.clear(), shown.sleepers.clear(), shown.people.clear(), shown.sheep.clear(), shown.dog.there = false;
            for (size_t i = 0; i + 1 < stops.size(); i++) {
                const Stop &here = stops[i], &there = stops[i + 1];
                const bool is_last = i + 2 == stops.size() || stops[i + 2].kind != there.kind;
                if (here.kind != there.kind || second < here.second || (second >= there.second && !is_last)) continue;
                const double way = reclaim::clamp((second - here.second) / std::max(there.second - here.second, 0.001), 0, 1);
                reclaim::Person one;
                one.kind = static_cast<reclaim::Person::Kind>(here.kind), one.small = one.kind == reclaim::Person::kFenna;
                one.x = reclaim::lerp(here.x, there.x, way), one.y = reclaim::lerp(here.y, there.y, way), one.dir = std::atan2(there.y - here.y, there.x - here.x);
                shown.people.push_back(one);
            }
            view.step(shown, 1.0 / 60);
            rules.events.clear();
            if (step % 2) continue;
            const double pull = reclaim::smooth(0, 1, is(Key::kPull));
            if (pull > 0) view.look_at(reclaim::lerp(rules.hero.x, is(Key::kLookX), pull), reclaim::lerp(rules.hero.y - 10, is(Key::kLookY), pull));
            draw(shown);
            graphics.read(canvas, {0, 0, size.width, size.height}, picture.data());
            const double light = is(Key::kLight);
            if (light < 1) for (uint8_t& one : picture) one = static_cast<uint8_t>(one * light);
            if (std::fwrite(picture.data(), 1, picture.size(), reader) != picture.size()) return printf("the reader has stopped\n"), 1;
        }
        const int ended = wait_for_reader(reader);
        view.close(), window.close();
        return ended;
    }
    const int steps = static_cast<int>(number("steps", 30)), at = static_cast<int>(number("at", steps - 8)), more = static_cast<int>(number("more", 0)), every = static_cast<int>(number("every", 30));
    const std::string act = word("act", ""), out = argv[1];
    FILE* const film = given.count("film") ? open_film(given["film"], size, 60.0 / every) : nullptr;
    std::vector<uint8_t> shown_now(film ? static_cast<size_t>(size.width * size.height * 4) : 0);
    std::map<int, std::string> acts;
    acts[at] = act;
    for (std::string left = word("do", ""); !left.empty();) {
        const size_t end = left.find(','), colon = left.find(':');
        if (colon != std::string::npos) acts[std::atoi(left.c_str())] = left.substr(colon + 1, end == std::string::npos ? end : end - colon - 1);
        left = end == std::string::npos ? "" : left.substr(end + 1);
    }
    const bool is_still = given.count("clock") && !given.count("runs");
    // Only the picture gets to see the wolves that way. The rules go on with their own.
    const auto put = [&](reclaim::Rules& shown, const char* key, std::vector<reclaim::Beast>& beasts, double apart, double seconds) {
        const std::string all = word(key, "");
        size_t which = 0;
        for (size_t from = 0; from < all.size() && which < beasts.size(); which++) {
            const size_t end = std::min(all.find(',', from), all.size());
            reclaim::Beast& wolf = beasts[which];
            wolf.state = static_cast<reclaim::Beast::State>(std::atoi(all.substr(from, end - from).c_str()));
            const double lasts = wolf.state == reclaim::Beast::kCrouch ? 0.42 : wolf.state == reclaim::Beast::kLeap ? (wolf.kind == reclaim::Beast::kWolf ? 0.26 : 0.36) : wolf.state == reclaim::Beast::kRise ? 0.55 : wolf.state == reclaim::Beast::kMouth ? 1 : 1e9;
            wolf.t = std::fmod(seconds, lasts), wolf.under = false, wolf.has_aim = true, wolf.fresh = 0;
            wolf.x = shown.hero.x + (static_cast<double>(which % 3) - 1) * apart, wolf.y = shown.hero.y + 0.65 * apart + static_cast<double>(which / 3) * number("rows", 38);
            wolf.dir = (given.count("face") ? number("face", 0) : 30 + 60 * static_cast<double>(which)) * reclaim::kPi / 180;
            from = end + 1;
        }
    };
    // One of the pack as an actor
    struct Act {
        double seconds, speed, way;
        reclaim::Beast::Why sign;
        reclaim::Beast::State state;
    };
    std::vector<Act> play;
    double played = 0;
    size_t playing = 0;
    reclaim::Beast actor;
    if (given.count("play") && !rules.wolves.empty()) {
        actor = rules.wolves[0];
        actor.x = number("play_x", rules.hero.x), actor.y = number("play_y", rules.hero.y);
        double way = 90;
        std::string left = word("play", "") + ",";
        for (size_t end = left.find(','); end != std::string::npos; left = left.substr(end + 1), end = left.find(',')) {
            double seconds = 0, speed = 0;
            int state = 0, sign = 0;
            if (std::sscanf(left.substr(0, end).c_str(), "%lf:%d:%lf:%lf:%d", &seconds, &state, &speed, &way, &sign) >= 2) play.push_back({seconds, speed, way, static_cast<reclaim::Beast::Why>(sign), static_cast<reclaim::Beast::State>(state)});
        }
        if (!play.empty()) actor.dir = play[0].way * reclaim::kPi / 180;
        rules.wolves.clear();  // Nobody else of the pack comes and disturbs it.
    }
    std::map<int, double> blows;
    double stands = 0;
    for (std::string left = word("struck", ""); !left.empty(); left = left.find(',') == std::string::npos ? "" : left.substr(left.find(',') + 1)) {
        int when = 0;
        double way = 0;
        if (std::sscanf(left.c_str(), "%d:%lf", &when, &way) == 2) blows[when] = way * reclaim::kPi / 180;
    }
    reclaim::Rules posed;
    std::vector<int> did;
    double spent = 0, most = 0, goes = -1;
    bool runs = false;
    std::vector<double> took;
    bool entered = false, left = false;
    for (int step = 0; step < steps + more * every; step++) {
        reclaim::Input pressed;
        if (given.count("walk") && step >= static_cast<int>(number("from", 0))) pressed.x = number("push", 1) * std::cos(rules.hero.dir), pressed.y = number("push", 1) * std::sin(rules.hero.dir);
        if (const auto now_done = acts.find(step); now_done != acts.end()) {
            const std::string& what = now_done->second;
            if (what == "stand") goes = -1;
            if (what == "run" || what == "walk") runs = what == "run";
            if (!what.empty() && std::isdigit(static_cast<unsigned char>(what[0]))) goes = std::atof(what.c_str());
            pressed.sweep = what == "sweep", pressed.stone = what == "stone", pressed.ember = what == "ember", pressed.roll = what == "roll";
        }
        if (given.count("meets") && step >= static_cast<int>(number("meets", 0))) {
            const reclaim::Beast* next = nullptr;
            for (const reclaim::Beast& wolf : rules.wolves) if (wolf.hunts() && !wolf.under && !wolf.rising && (!next || wolf.near < next->near)) next = &wolf;
            goes = next && next->near < 130 ? std::atan2(next->y - rules.hero.y, next->x - rules.hero.x) * 180 / reclaim::kPi + 360 : -1;
            pressed.sweep = next && next->near < 34;
        }
        if (goes >= 0) pressed.x = std::cos(goes * reclaim::kPi / 180), pressed.y = std::sin(goes * reclaim::kPi / 180);
        pressed.run = runs;
        const double hour = rules.clock, wake = rules.wake, wet = rules.wet, rain = rules.rain, clouds = rules.clouds;
        rules.step(1.0 / 60, pressed);
        if (is_still) rules.clock = hour;
        if (given.count("meets")) {
            did.resize(rules.wolves.size(), -1);
            for (size_t k = 0; k < did.size(); k++) {
                const reclaim::Beast& wolf = rules.wolves[k];
                if (did[k] != wolf.state) printf("step %d: %zu does %d, sign %d, %.0f from her, who has %d\n", step, k, static_cast<int>(wolf.state), static_cast<int>(wolf.sign), wolf.near, rules.hero.hp);
                did[k] = wolf.state;
            }
        }
        if (given.count("days") && !given.count("runs")) rules.wake = wake;
        if (given.count("rain") || given.count("wet")) rules.wet = wet, rules.rain = rain, rules.clouds = clouds;
        if (is_yard) {
            using State = reclaim::State;
            const auto pose = static_cast<State::Gran::Pose>(static_cast<int>(number("gran", 0)));
            rules.gran.since = step * (1.0 / 60), rules.gran.pose = pose, rules.gran.dir = given.count("gran_dir") ? number("gran_dir", 0) * reclaim::kPi / 180 : std::atan2(rules.hero.y - reclaim::kHouse.bench.y, rules.hero.x - reclaim::kHouse.bench.x);
            rules.gran.touch = given.count("touch") ? step * (1.0 / 60) : -1, rules.gran.let_go = given.count("let_go") ? step * (1.0 / 60) : -1, rules.gran.looks_back = number("back", 0) > 0;
            rules.hat.wearer = static_cast<State::Hat::Wearer>(static_cast<int>(number("hat", 0)));
            if (rules.hat.wearer == State::Hat::kNobody) rules.hat.at = {number("hat_x", 380), number("hat_y", 270)}, rules.hat.height = number("hat_up", 0);
            if (pose == State::Gran::kChases && !rules.people.empty()) rules.people[0].seat = false, rules.people[0].dir = 0, rules.people[0].x += 74.0 / 60;
            else if (given.count("her_x") && !rules.people.empty()) rules.people[0].seat = false, rules.people[0].x = number("her_x", 0), rules.people[0].y = number("her_y", 0), rules.people[0].dir = rules.gran.dir;
        }
        const bool is_posed = given.count("pack") || given.count("mud") || given.count("old") || given.count("alone") || given.count("people") || !play.empty();
        if (is_posed) {
            posed = rules;
            if (given.count("alone")) posed.wolves.clear(), posed.sleepers.clear(), posed.people.clear(), posed.sheep.clear(), posed.dog.there = false;
            for (std::string rest = word("people", ""); !rest.empty(); rest = rest.find(',') == std::string::npos ? "" : rest.substr(rest.find(',') + 1)) {
                double x = 0, y = 0, way = 90;
                int who = 1, sits = 0;
                std::sscanf(rest.c_str(), "%d:%lf:%lf:%lf:%d", &who, &x, &y, &way, &sits);
                if (who == 9) posed.dog.x = x, posed.dog.y = y, posed.dog.dir = way * reclaim::kPi / 180, posed.dog.there = true;
                for (reclaim::Person& one : posed.people) if (one.kind == who) one.x = x, one.y = y, one.dir = way * reclaim::kPi / 180, one.seat = sits, one.walks = one.inside = false;
            }
            if (given.count("old")) posed.wake_old(), put(posed, "old", posed.old, 90, step / 60.0);
            put(posed, "pack", posed.wolves, number("apart", 52), step / 60.0);
            if (!play.empty()) {
                while (playing + 1 < play.size() && played >= play[playing].seconds) played = 0, playing++;
                const Act& now_does = play[playing];
                const double wish = std::remainder(now_does.way * reclaim::kPi / 180 - actor.dir, 2 * reclaim::kPi);
                const auto blow = blows.find(step);
                constexpr double kStands = 0.1, kFalls = 0.13, kHard = 240, kLess = 15.0 / 60;  // as the rules have it for a blade
                stands = std::max(0.0, stands - 1.0 / 60);
                if (blow != blows.end() && actor.hp > 0) {
                    const double x = std::cos(blow->second), y = std::sin(blow->second);
                    const bool last = --actor.hp <= 0;
                    stands = last ? kFalls : kStands, actor.push_x = last ? 0 : x * kHard, actor.push_y = last ? 0 : y * kHard;
                    posed.events.push_back({reclaim::Event::kHit, actor.x, actor.y, x, y, last});
                }
                actor.hit_stop = stands;
                if (stands <= 0 && actor.hp > 0) {
                    actor.x += actor.push_x / 60, actor.y += actor.push_y / 60, actor.push_x -= actor.push_x * kLess, actor.push_y -= actor.push_y * kLess;
                    actor.dir += wish * std::min(1.0, 5.0 / 60);
                    actor.x += std::cos(actor.dir) * now_does.speed / 60, actor.y += std::sin(actor.dir) * now_does.speed / 60;
                    played += 1.0 / 60;
                }
                actor.state = actor.hp > 0 ? now_does.state : reclaim::Beast::kBeaten, actor.sign = now_does.sign, actor.t = played, actor.under = actor.hp <= 0;
                posed.wolves = {actor};
            }
            put(posed, "mud", posed.sleepers, 44, step / 60.0);
        }
        if (given.count("sits")) (is_posed ? posed : rules).hero.sits = true;
        const reclaim::Rules& shown = is_posed ? posed : rules;
        view.step(shown, 1.0 / 60);
        if (given.count("clouds_by")) beyond::Clouds::own.across = std::fmod(beyond::Clouds::own.across + static_cast<float>(number("clouds_by", 0)), 3.0f);
        rules.events.clear();
        if (given.count("looks")) (is_posed ? posed : rules).hero.dir = number("looks", -90) * reclaim::kPi / 180;  // seen from behind
        walking = step;
        const double before = now();
        if (given.count("air")) view.set_air(number("air", 0));
        if (given.count("look_x")) view.look_at(number("look_x", 0), number("look_y", 0));
        draw(shown);
        spent += now() - before, took.push_back(now() - before);
        if (step > 4) most = std::max(most, took.back());
        if (check_room && step > 0) {
            if (shown.indoors.much == 1) entered = true;
            if (entered && shown.indoors.much == 0) left = true;
            if (took.back() > 0.03) printf("step %d took %.0f ms, inside %.2f\n", step, took.back() * 1000, shown.indoors.much);
        }
        if (step == steps - 1) save(out);
        if (step < steps || (step - steps) % every != every - 1) continue;
        if (film) graphics.read(canvas, {0, 0, size.width, size.height}, shown_now.data()), std::fwrite(shown_now.data(), 1, shown_now.size(), film);
        else save(out.substr(0, out.size() - 4) + "-" + std::to_string((step - steps) / every + 1) + ".png");
    }
    if (film) close_film(film);
    printf("she is at %.0f %.0f\n", rules.hero.x, rules.hero.y);
    std::sort(took.begin(), took.end());
    printf("%d pictures, %.1f ms each, half of them below %.1f, the longest after the fifth %.1f\n", steps + more * every, spent / (steps + more * every) * 1000, took[took.size() / 2] * 1000, most * 1000);
    if (const std::vector<uint8_t>* const programs = kept ? graphics.programs_to_keep() : nullptr) write_file(kept, *programs);
    graphics.on_draw = {};
    view.close(), window.close();  // in this order: without a context Linux has no functions left to put the land away
    if (check_room && !left) printf("She did not %s the room.\n", entered ? "leave" : "enter");
    return check_room && (!left || late) ? 1 : 0;
}
