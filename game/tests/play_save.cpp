// Repeat the real hand from the first save onwards. After each rest let a new game take over.
#include <chrono>
#include <cstdio>
#include <filesystem>

#include "game/play/journey.h"
#include "game/play/hand.h"
#include "game/rules/small_one.h"
#include "game/rules/bench.h"
#include "game/play/save.h"
#include "core/zip.h"
#include "system/real_files.h"
#include "play.h"

namespace {
using namespace reclaim;
namespace fs = std::filesystem;

bool plays(const std::string& path, bool keys) {
    Save save(path);
    Rules from_disk;
    if (save.load(from_disk) != Read::kEmpty) return false;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
    int saves = 0, rests = 0;
    bool under = false;
    bool ashes = false, arrived = false, garden = false;
    const auto step = [&](const Rules& original, const Input& input, int at) {
        if (at) {
            from_disk.events.clear();
            from_disk.step(1. / 60, input);
        }
        bool due = save.due(original);
        if (original.wrap > 0 && !under) due = under = true;
        if (!due && at) return true;
        Rules state = original;
        if (!save.write(state)) return false;
        if (at) {
            // Compare all persistent fields after playing on independently from the previous save.
            std::vector<uint8_t> wanted, got;
            if (!beyond::read_file(path + "/journey", wanted) || !save.write(from_disk) ||
                !beyond::read_file(path + "/journey", got) || wanted != got) {
                std::printf("different at step %d\n", at);
                return false;
            }
        }
        if (Save(path).load(from_disk) != Read::kReady) return false;
        saves++;
        if (original.notes.rests > rests) rests++;
        if (original.awake && original.wake == 0) ashes = true;
        if (!original.is_home() && original.time < 1) arrived = true;
        if (original.garden == 3) garden = true;
        return true;
    };
    const bool ok = journey(devices, keys, 7, step);
    devices.stop();
    std::printf("%d saves, %d rests, ashes %d, arrival %d, garden %d\n", saves, rests, ashes, arrived, garden);
    return ok && under && rests && ashes && arrived && garden;
}

// Come back empty-handed. Leave the game before, during and after the sip.
bool at_lake(const std::string& path, bool keys) {
    using S = LastSip;
    Save save(path);
    Rules g;
    if (save.load(g) != Read::kReady) return false;
    beyond::Input devices;
    devices.start(false);
    if (!keys) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    Hand hand;
    int tick = 0;
    const auto play = [&](int steps, Input in = {}) {
        for (int i = 0; i < steps; i++) {
            if (keys) {
                devices.keyboard.set(binding(Key::kLeft).arrow, in.x < 0);
                devices.keyboard.set(binding(Key::kRight).arrow, in.x > 0);
            }
            Input pressed = in;
            if (keys) pressed.x = 0;
            press(devices, keys, pressed);
            devices.begin_step(tick++);
            g.events.clear();
            g.step(1. / 60, hand.read(devices, g));
        }
    };
    const auto reload = [&] { return save.write(g) && save.load(g) == Read::kReady; };
    const auto fail = [&](int line) {
        std::printf("sip line %d, step %d, phase %d, at %d, sits %d, %.1f %.1f\n", line, tick, g.sip.phase, g.sip.at, g.hero.sits, g.hero.x, g.hero.y);
        return false;
    };
    for (int who = 0; who < 3; who++) {
        g.start_sip();
        play(165, {1});
        if (g.sip.phase != S::kKneel || !g.hero.sits || g.hero.care != Hero::kKneels) return fail(__LINE__);
        if (g.hero.x != S::middle.x || g.hero.y != S::middle.y - 9 || g.hero.dir != kPi / 2) return fail(__LINE__);
        play(80, button(&Input::skip));
        if (g.sip.phase != S::kChoose || g.sip.at != -1) return fail(__LINE__);
        play(1, button(&Input::act));
        play(60, button(&Input::skip));
        if (g.sip.phase != S::kLeave || g.hero.sits || g.hero.care != Hero::kNotNow) return fail(__LINE__);
        play(45, {1});
        SmallOne small;
        small.at_lake(g, 0, 1. / 60);
        if (g.sip.phase != S::kWaiting || small.blown(g) < 0.1) return fail(__LINE__);
        play(420, {-1});
        if (g.sip.at != -1 || !g.hero.sits || g.sip.phase != S::kChoose) return fail(__LINE__);
        play(1);
        play(40, {who == 2 ? 1. : -1.});
        play(1);
        // A second tilt at the edge cannot wrap round. A held tilt in the middle cannot repeat.
        play(40, {who == 0 ? -1. : 1.});
        play(60 * 70);
        if (g.sip.at != who || g.sip.phase != S::kChoose || !reload() || g.sip.hand != S::place(who)) return fail(__LINE__);
        if (g.hero.care != Hero::kKneels || g.hero.along != (who - 1) * 10) return fail(__LINE__);
        save.due(g);
        play(1, button(&Input::act));
        if (g.sip.phase != S::kPour || !save.due(g) || !reload() || g.sip.at != who) return fail(__LINE__);
        if (g.hero.care != Hero::kPours || g.hero.along != (who - 1) * 10) return fail(__LINE__);
        play(S::drops[2], {1});
        if (g.hero.care != Hero::kPours) return fail(__LINE__);
        play(1, {1});
        if (g.hero.care != Hero::kKneels) return fail(__LINE__);
        play(S::wakes - S::drops[2] - 1, {1});
        if (g.sip.phase != S::kWake || !g.hero.sits || g.hero.care != Hero::kKneels) return fail(__LINE__);
        play(287, {1});
        if (g.hero.care != Hero::kKneels) return fail(__LINE__);
        play(1, {1});
        if (!reload() || g.sip.ticks != 288 || !g.hero.sits || g.hero.care != Hero::kIsSeen || g.hero.along != (who - 1) * 10) return fail(__LINE__);
        for (int i = 0; i < 3; i++) {
            small.at_lake(g, i, 1. / 60);
            if (small.blown(g) || small.does != (i == who ? SmallOne::kWakes : SmallOne::kLies)) return fail(__LINE__);
            if (i == who && (small.water != SmallOne::kSip || small.dir != std::atan2(g.hero.y - small.y, g.hero.x - small.x))) return fail(__LINE__);
        }
        play(who == 1 ? 335 : 119);
        if (!g.hero.sits || g.hero.care != Hero::kIsSeen) return fail(__LINE__);
        if (who == 1 && (!reload() || g.sip.ticks != 623 || g.hero.care != Hero::kIsSeen)) return fail(__LINE__);
        play(1);
        play(12, {1});
        if (g.hero.sits || g.hero.care != Hero::kNotNow || g.hero.x <= S::knees.x || !reload() || g.sip.at != who || g.sip.phase != S::kSeen) return fail(__LINE__);
    }
    devices.stop();
    std::printf("%s: left, middle and right. Left and came back. Thirteen reloads and three first looks.\n", keys ? "keys" : "pad");
    return true;
}

bool older(const std::string& path) {
    Rules r(19), loaded;
    r.start_heath(true);
    r.on[kWind] = kRoll;
    if (r.wolves.empty() || r.sheep.empty()) return false;
    r.seen.front() = r.seen.back() = 1;
    r.breezes = Dice(81);
    r.wolves.front().rising = 0.25;
    r.sheep.front().bolt = 0.75;
    r.signs.run = 0, r.signs.dodge = 1.5;
    Save save(path);
    if (save.load(loaded) != Read::kReady || !save.write(r) || save.load(loaded) != Read::kReady ||
        loaded.signs.run != 0 || loaded.signs.dodge != 1.5 || loaded.seen != r.seen || loaded.breezes.seed() != 81 ||
        loaded.wolves.front().rising != 0.25 || loaded.sheep.front().bolt != 0.75) return false;

    // Continue while the wind carries a coal and grass has started to smoke.
    const int cell = r.land.at(700, 700);
    r.tag[static_cast<size_t>(cell)] = kSmoking;
    r.smoke.push_back({cell, 0.25});
    r.embers.push_back({{700, 700}, {740, 700}, 9, 3, 0.125});
    if (!save.write(r) || save.load(loaded) != Read::kReady || loaded.smoke.size() != 1 || loaded.embers.size() != 1 ||
        loaded.smoke.front().left != 0.25 || loaded.smoke.front().cell != r.smoke.front().cell ||
        loaded.embers.front().at().x != 730 || loaded.embers.front().radius != 9 || loaded.embers.front().tag != 3) return false;
    r.hero.blade.from = {720, 680};
    r.hero.blade.pause = 0.07;
    r.hero.blade.touches.push_back({2, 0.11, true});
    if (!save.write(r) || save.load(loaded) != Read::kReady || loaded.hero.blade.from.x != 720 ||
        loaded.hero.blade.pause != 0.07 || loaded.hero.blade.touches.size() != 1 || loaded.hero.blade.touches.front().number != 2 ||
        loaded.hero.blade.touches.front().left != 0.11 || !loaded.hero.blade.touches.front().asleep) return false;
    r.hero.blade = {};
    r.wolves.front().ear = {0.6, true, true, {320, 482}};
    if (!save.write(r) || save.load(loaded) != Read::kReady || loaded.wolves.front().ear.left != 0.6 ||
        !loaded.wolves.front().ear.drawn || !loaded.wolves.front().ear.follows || loaded.wolves.front().ear.at.y != 482) return false;
    Rules gap;
    gap.start_heath();
    gap.clock = 0.47, gap.waits_for_okka = true;
    if (!save.write(gap) || save.load(loaded) != Read::kReady || !loaded.waits_for_okka || loaded.clock != 0.47) return false;
    gap.waits_for_okka = false, gap.clock = Rules::kSunset + 35 / kDay;
    gap.bowl = {Bowl::kWaiting, 2, 19.5};
    gap.place_pack();
    if (gap.passed != 5 || !save.write(gap) || save.load(loaded) != Read::kReady || loaded.passed != 5 ||
        loaded.quiet != gap.quiet || loaded.wolves.back().trip != Beast::kOut || loaded.wolves.back().next != gap.wolves.back().next) return false;
    for (int step = 0; step < 8 * 60; step++) loaded.step(1.0 / 60, {});
    if (loaded.passed != 6 || loaded.bowl.state != Bowl::kWaiting || loaded.bowl.laps != 2 || loaded.bowl.seconds != 19.5) return false;

    // Stop between the fifth and the sixth with the lake full. The last must still walk, drink and lie down.
    Rules shore;
    shore.start_heath(true);
    shore.on[kWind] = kRoll;
    shore.clock = Rules::kLakeWalk + 35 / kDay;
    shore.place_pack();
    if (shore.passed != 5 || !save.write(shore) || save.load(loaded) != Read::kReady || loaded.passed != 5) return false;
    for (int step = 0; step < 45 * 60; step++) loaded.step(1.0 / 60, {});
    for (const Beast& w : loaded.wolves) if (w.trip != Beast::kShore || w.state != Beast::kSleep) return false;

    // A night from before there was a walk opens after the six have passed.
    Rules night;
    night.start_heath();
    night.clock = 0.62;
    const auto boards = size_t(night.land.at(kCrossing.x, kCrossing.y));
    night.land.ground[boards] = Ground::kGrass;
    night.land.grass[boards] = night.land.full[boards] = 1;
    std::vector<uint8_t> file;
    if (!save.write(night) || !beyond::read_file(path + "/journey", file)) return false;
    const auto shorten = [&](uint8_t version, size_t drop) {
        file[4] = version;
        file.resize(file.size() - 4 - drop);
        const auto sum = beyond::crc32({file.data(), file.size()});
        for (int i = 0; i < 32; i += 8) file.push_back(static_cast<uint8_t>(sum >> i));
        std::string error;
        return beyond::write_file(path + "/journey", {file.data(), file.size()}, error) && save.load(loaded) == Read::kReady;
    };
    if (!shorten(10, 3 + 107 + Talk::kMany + 10 + 13 + 13 * night.wolves.size()) || loaded.passed != 6 || !loaded.events.empty()) return false;
    if (loaded.land.ground[boards] != Ground::kBoards || loaded.land.grass[boards] != 0) return false;
    // A day after the stone a save comes back in the middle of it. In the older ones all of the water came in the one film, so it is all there.
    Rules brook;
    brook.start_heath();
    brook.hero.jar = true;
    brook.place_ashes();
    for (int step = 0; step < 2 * 60; step++) brook.step(1.0 / 60, {});
    if (!save.write(brook) || save.load(loaded) != Read::kReady || loaded.wake != brook.wake || loaded.cut.kind != Cut::kAwake || !beyond::read_file(path + "/journey", file)) return false;
    if (!shorten(15, 2) || loaded.land.shores_lost != 0 || !shorten(14, 1) || loaded.wake != brook.wake || loaded.cut.kind != Cut::kAwake || loaded.opening != State::kJourney) return false;
    if (!shorten(13, 0) || loaded.wake != kLongAgo || loaded.cut.on() || !loaded.have[kWind] || loaded.on[kWind] != kSweep || loaded.garden != 1 || loaded.leaves.size() < 6 || loaded.sheep.empty() || loaded.places.size() != 3) return false;
    // The lake comes back as low as it was.
    Rules low;
    low.start_heath(true);
    low.on[kWind] = kRoll;
    low.sink_lake(1);
    if (!save.write(low) || save.load(loaded) != Read::kReady || loaded.land.shores_lost != 1 || loaded.land.depth != low.land.depth) return false;
    if (!beyond::read_file(path + "/journey", file) || !shorten(16, 1) || loaded.land.shores_lost != 1 || loaded.sip.phase != LastSip::kAway) return false;
    r.hero.roll_phase = 0.5, r.hero.roll = Hero::kRise;
    r.hero.hit_stop = 0.08, r.hero.stumble = 0.35, r.hero.shove = {4, 0};
    r.wolves.front().hit_stop = 0.1, r.wolves.front().swept = true;
    if (!save.write(r) || save.load(loaded) != Read::kReady || loaded.hero.roll_phase != 0.5 ||
        loaded.hero.hit_stop != 0.08 || loaded.hero.stumble != 0.35 || loaded.hero.shove.x != 4 ||
        loaded.wolves.front().hit_stop != 0.1 || !loaded.wolves.front().swept) return false;
    // Halfway through a straight roll in the old files below.
    r.hero.roll_phase = 1, r.hero.roll = 0.135, r.hero.hit_stop = r.hero.stumble = 0, r.hero.shove = {};
    r.wolves.front().hit_stop = 0, r.wolves.front().swept = false;
    r.smoke.clear(), r.embers.clear();
    r.tag[static_cast<size_t>(cell)] = 0;
    if (!save.write(r)) return false;

    // Restore the ending and checksum of each earlier version.
    if (!beyond::read_file(path + "/journey", file) || file[4] != 17) return false;
    for (uint8_t version = 16; version > 0; version--) {
        const size_t timers = 8 * (r.wolves.size() + r.old.size() + r.sleepers.size() + r.sheep.size());
        const size_t pauses = 40 + 9 * (r.wolves.size() + r.old.size() + r.sleepers.size());
        const size_t drop = version >= 14 ? 1 : version == 13 ? 0 : version == 12 ? 107 + Talk::kMany : version == 11 ? 10 : version == 10 ? 13 + 13 * r.wolves.size() : version == 9 ? 26 * r.wolves.size() : version == 8 ? 28 : version == 7 ? 16 : version == 6 ? pauses : version == 5 ? 8 : version == 4 ? 17 :
                            version == 3 ? (r.land.cells() + 7) / 8 : version == 2 ? timers : 4;
        if (!shorten(version, drop)) return false;
        if (loaded.talk.on() || loaded.jar.is_down || loaded.stool != 0 || loaded.talked[Talk::kHat] != 0) return false;
        if (version < 7 && (std::abs(loaded.hero.roll_phase - 1.0 / 3) > 1e-9 || loaded.hero.cool[kRoll] != loaded.hero.roll)) return false;
        if (version >= 7 && (loaded.hero.roll_phase != 1 || loaded.hero.roll != 0.135)) return false;
        if (loaded.signs.run != (version >= 8 ? 0 : -1) || loaded.signs.dodge != (version >= 8 ? 1.5 : -1)) return false;
        if (loaded.wolves.front().ear.left != (version >= 10 ? 0.6 : 0) || !loaded.hero.blade.touches.empty() || !loaded.smoke.empty() || !loaded.embers.empty() ||
            !loaded.has_seen(r.hero.x, r.hero.y) || loaded.seen.front() != (version >= 4) || loaded.seen.back() != (version >= 4) ||
            loaded.breezes.seed() != (version >= 2 ? 81 : r.dice.seed()) || loaded.wind.a != r.wind.a ||
            loaded.wolves.front().rising != (version >= 3 ? 0.25 : 0) || loaded.sheep.front().bolt != (version >= 3 ? 0.75 : 0) ||
            !save.write(loaded) || save.load(loaded) != Read::kReady || !loaded.has_seen(r.hero.x, r.hero.y)) return false;
    }
    return true;
}

bool yard(const std::string& path) {
    Save save(path);
    Bench b;
    if (save.load(b.game) != Read::kReady || b.game.opening != State::kJourney) return false;
    b.open();
    const auto cell = static_cast<size_t>(b.game.land.at(Bench::kSeat.x - 32, Bench::kSeat.y));
    for (auto part : {State::kSix, State::kAgain}) {
        if (part == State::kAgain) b.open(part);
        if (!save.due(b.game) || !save.write(b.game) || save.due(b.game)) return false;
        Bench second;
        if (save.load(second.game) != Read::kReady || second.game.opening != part) return false;
        second.open(second.game.opening);
        if (second.game.hero.x != Bench::kGate.x || second.game.people.size() != 1 || second.game.cut.on()) return false;
        if (second.game.land.ground[cell] != (part == State::kSix ? Ground::kStraw : Ground::kPath)) return false;
        b.game.land.ground[cell] = Ground::kPath;
        if (!save.write(b.game) || save.load(second.game) != Read::kReady) return false;
        second.open(second.game.opening);
        if (second.game.land.ground[cell] != Ground::kPath) return false;
    }
    for (auto part : {State::kTwelve, State::kGrown, State::kSwapped}) {
        b.open(part);
        if (!save.due(b.game) || !save.write(b.game)) return false;
        Bench second;
        if (save.load(second.game) != Read::kReady || second.game.opening != part) return false;
        second.open(second.game.opening);
        if (second.game.hero.sits != (part != State::kGrown) || second.game.people.size() != (part == State::kTwelve ? 2u : 1u)) return false;
    }
    b.prints = {{1.7, {348, 247}, true}, {3, {296, 253}, false}};
    b.open(State::kAutumn);
    b.game.swept.front().gone = 1;
    b.game.broom = true;
    Bench morning;
    if (!save.write(b.game) || save.load(morning.game) != Read::kReady) return false;
    morning.open(morning.game.opening);
    if (!morning.game.broom || morning.game.swept.front().gone != 1 || morning.game.prints.size() != 2 ||
        morning.game.prints.back().foot.x != 296 || morning.game.prints.front().when != 1.7 || morning.game.hero.jar) return false;
    // Come back at the table. The jar still stands there and the door opens onto the same yard.
    morning.game.hero.sits = false;
    morning.game.hero.x = 281, morning.game.hero.y = 175;
    if (!save.write(morning.game) || save.load(b.game) != Read::kReady) return false;
    b.open(b.game.opening);
    if (!b.game.jar.is_down || b.game.indoors.much != 1 || !Indoors::is_open(b.game.land, 1)) return false;
    Input take;
    take.act = true;
    b.play(take);
    if (b.game.jar.is_down || !b.game.hero.jar) return false;
    morning.open(State::kRiver);
    Rules river;
    return save.write(morning.game) && save.load(river) == Read::kReady && river.opening == State::kRiver &&
           river.hero.jar && river.hero.x == Bench::kGap.x && river.waits_for_okka && !river.is_home();
}

// How long nobody has played is the date of the file. Once she sits there, whoever plays and saves has to be away again before she does it a second time.
bool after_days(const std::string& path) {
    std::error_code error;
    if (!fs::create_directory(fs::u8path(path), error)) return false;
    Save save(path);
    if (save.days_away() != 0) return false;
    Rules g(5), loaded;
    g.start_heath();
    g.hero.x = 640, g.hero.y = 420;
    if (save.load(loaded) != Read::kEmpty || !save.write(g) || save.days_away() > 0.01) return false;
    const auto put_back = [&](int hours) { fs::last_write_time(fs::u8path(path + "/journey"), fs::file_time_type::clock::now() - std::chrono::hours(hours), error); };
    put_back(47);
    if (save.load(loaded) != Read::kReady || loaded.come_back(save.days_away())) return false;
    put_back(49);
    if (!loaded.come_back(save.days_away()) || !loaded.jar.is_down || loaded.hero.jar) return false;
    if (!save.write(loaded) || save.load(loaded) != Read::kReady || loaded.come_back(save.days_away()) || loaded.after_days.sits || loaded.jar.is_down || !loaded.hero.jar) return false;
    put_back(-49);
    return save.days_away() == 0;
}

// Left in the middle of a talk, it goes on in the same step.
bool talks_on(const std::string& path) {
    Play g(3);
    g.start_heath();
    g.wolves.clear();
    const Person& okka = g.people.front();
    g.put_near(okka.x, okka.y + 14);
    g.press();
    g.press(button(&Input::act));
    if (!g.wait(30, [&] { return g.talk.on() && g.talk.now()->kind == Talk::Step::kKnocks && g.talk.t > 1; })) return false;
    Save save(path);
    Play loaded;
    if (save.load(loaded) != Read::kReady || !save.write(g) || save.load(loaded) != Read::kReady || loaded.talk.t != g.talk.t || loaded.talk.step != g.talk.step || !loaded.jar.is_down || loaded.hero.jar ||
        loaded.talked[Talk::kHat] != g.talked[Talk::kHat]) return false;
    for (int i = 0; i < 60 * 30 && g.talk.on(); i++) {
        g.press(), loaded.press();
        if (loaded.saying.text != g.saying.text || loaded.talk.step != g.talk.step) return false;
    }
    if (g.talk.on() || g.stool != 1 || loaded.stool != 1) return false;
    // A row that has fewer steps one day still opens.
    g.talked[Talk::kStone] = 100;
    if (!save.write(g) || save.load(loaded) != Read::kReady || loaded.talked[Talk::kStone] != Talk::steps_of(Talk::kStone)) return false;
    // So does one that was saved in a step which is no longer there. The talk is over then.
    g.talk.which = Talk::kStone, g.talk.who = 0, g.talk.step = 1, g.talk.t = 0;
    std::vector<uint8_t> file;
    if (!save.write(g) || save.load(loaded) != Read::kReady || !loaded.talk.on() || !beyond::read_file(path + "/journey", file)) return false;
    const size_t end = file.size() - 4, at = end - sizeof(int) - 12 * sizeof(double) - 4;  // before time, three places, jar, stool, opening, shore and sip
    int step = 0;
    std::memcpy(&step, file.data() + at, sizeof step);
    if (step != 1) return false;
    step = 90;
    std::memcpy(file.data() + at, &step, sizeof step);
    const auto sum = beyond::crc32({file.data(), end});
    std::memcpy(file.data() + end, &sum, 4);
    std::string error;
    return beyond::write_file(path + "/journey", {file.data(), file.size()}, error) && save.load(loaded) == Read::kReady && !loaded.talk.on();
}

// Settings from before there was any sound get it, and nothing else in them changes.
bool older_options(const std::string& path) {
    const std::string name = path + "/options";
    std::vector<uint8_t> file;
    std::string error;
    if (!beyond::read_file(name, file) || file.size() != 14 || file[4] != 2) return false;
    file.resize(9);
    file[4] = 1;
    const auto sum = beyond::crc32({file.data(), file.size()});
    for (int i = 0; i < 32; i += 8) file.push_back(static_cast<uint8_t>(sum >> i));
    Options after;
    return beyond::write_file(name, {file.data(), file.size()}, error) && Save(path).options(after) == Read::kReady && after == Options{true, false, false, 3, 8};
}

// A new journey sets the last one aside, whole, and only the last one.
bool begins_again(const std::string& path) {
    const auto file = [&](const char* name) {
        std::vector<uint8_t> data;
        beyond::read_file(path + name, data);
        return data;
    };
    Save save(path);
    Rules r, fresh;
    if (save.load(r) != Read::kReady) return false;
    for (int round = 0; round < 2; round++) {
        const auto before = file("/journey");
        if (before.empty() || !save.set_aside() || !file("/journey").empty() || file("/journey.old") != before) return false;
        fresh = Rules();
        fresh.start_home();
        if (!save.set_aside() || file("/journey.old") != before || !save.write(fresh) || file("/journey") == before) return false;
        Rules loaded;
        if (Save(path).load(loaded) != Read::kReady || !loaded.is_home() || loaded.time != 0) return false;
        fresh.step(1. / 60, {});
        if (!save.write(fresh)) return false;
    }
    return save.write(r);
}

bool damaged(const std::string& path) {
    const std::string name = path + "/journey";
    std::vector<uint8_t> data;
    if (!beyond::read_file(name, data) || data.size() < 128) return false;
    const auto reject = [&](Read why) {
        std::string error;
        if (!beyond::write_file(name, {data.data(), data.size()}, error)) return false;
        Save saved(path);
        Rules r;
        r.start_home();
        std::vector<uint8_t> kept;
        return saved.load(r) == why && r.is_home() && !saved.write(r) && saved.set_aside() && beyond::read_file(name, kept) && data == kept;
    };
    data[8] ^= 1;
    if (!reject(Read::kDamaged)) return false;
    data[8] ^= 1;
    const auto sum = [&] {
        const auto crc = beyond::crc32({data.data(), data.size() - 4});
        std::memcpy(data.data() + data.size() - 4, &crc, 4);
    };
    const double impossible = -0.5;
    // After the stool come its two coordinates, the opening, shore, sip and checksum.
    std::memcpy(data.data() + data.size() - 7 - 3 * sizeof(double), &impossible, sizeof(double));
    sum();
    if (!reject(Read::kDamaged)) return false;
    const double restored = 0;
    std::memcpy(data.data() + data.size() - 7 - 3 * sizeof(double), &restored, sizeof(double));
    data[data.size() - 7] = 255;
    sum();
    if (!reject(Read::kDamaged)) return false;
    data.resize(100);
    sum();
    if (!reject(Read::kDamaged)) return false;
    data[4] = 0;
    sum();
    return reject(Read::kUnknown);
}
}  // namespace

int main(int argc, char** argv) {
    if (argc == 2) return plays(argv[1], false) ? 0 : 1;
    std::error_code error;
    const auto root = fs::current_path(error) / "save-test";
    if (error || !fs::create_directory(root, error)) return 1;
    bool ok = true;
    for (bool keys : {false, true}) {
        const std::string path = (root / (keys ? "keys" : "pad")).u8string();
        if (!fs::create_directory(fs::u8path(path), error)) return 1;
        Options before{true, false, false, 3, 0}, after;
        Save saved(path);
        ok &= saved.options(after) == Read::kEmpty && saved.write(before) &&
              Save(path).options(after) == Read::kReady && before == after && older_options(path);
        if (!after_days(path + "/days")) std::puts("days"), ok = false;
        if (!plays(path, keys)) return std::puts("journey failed"), 1;
        if (!at_lake(path, keys)) return std::puts("last sip failed"), 1;
        for (auto test : {older, yard, talks_on, begins_again, damaged}) {
            if (test(path)) continue;
            std::puts(test == older ? "older" : test == yard ? "opening" : test == talks_on ? "talk" : test == begins_again ? "again" : "damaged");
            ok = false;
            break;
        }
    }
    fs::remove_all(root, error);
    return ok && !error ? 0 : 1;
}
