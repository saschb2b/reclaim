// Journeys 1 to 17. Keep this reader when the next version comes. No pointers, padding or C++ containers on disk.
#include "game/play/save.h"

#include <cstring>
#include <type_traits>

namespace reclaim {
namespace {

static_assert(sizeof(int) == 4 && sizeof(double) == 8 && sizeof(float) == 4);

constexpr uint8_t kJourney = 17;

class Record {
public:
    Record(std::vector<uint8_t>& file, bool read) : file_(file), read_(read) {}

    bool journey(Rules& r) {
        bool home = r.is_home();
        int seed = r.dice.seed();
        fields(home, seed);
        auto& m = r.land;
        int width = m.width, height = m.height;
        fields(width, height);
        if (read_) {
            r.dice = Dice(seed);
            m = home ? make_home(file_[4] >= 15 && width == kYardWidth) : make_heath();
        }
        if (!ok_ || width != m.width || height != m.height) return false;
        // The grass can burn and grow back. Even the bed of the lake can become an island.
        cells(m.grass, m.cells());
        cells(m.full, m.cells());
        cells(m.ground, m.cells());
        cells(m.depth, m.cells());
        cells(m.reed, m.cells());
        cells(r.fire, m.cells());
        cells(r.ash, m.cells());
        cells(r.tag, m.cells());
        auto& w = r.wind;
        fields(r.time, r.clock, w.a, w.to, w.strong, w.t, w.next, w.phase, w.lee_is_east);
        auto& h = r.hero;
        body(h);
        fields(h.hp, h.roll, h.sweep, h.throwing, h.immune, h.walked, h.wet, h.hidden, h.still, h.laid, h.puff, h.sown);
        for (auto& t : h.cool) field(t);
        fields(h.flies, h.moves, h.sits, h.sails, h.young, h.jar, h.safe);
        fields(r.wolves, r.sleepers, r.old, r.people);
        auto& d = r.dog;
        body(d);
        fields(d.home, d.state, d.t, d.knows, d.nose, d.there);
        fields(r.sheep, r.puffs, r.shots, r.gusts, r.sparks, r.growth, r.leaves, r.rings, r.burning);
        uint32_t sweep = static_cast<uint32_t>(r.sweep_at);
        fields(r.spread, sweep, r.awake, r.wake, r.clouds, r.rain, r.wet, r.pours, r.garden);
        if (read_) r.sweep_at = sweep;
        const bool was_quick = read_ && file_[4] < 14 && r.awake;  // All of the water came within half a minute, and after that nothing did.
        if (was_quick) r.wake = kLongAgo;
        if (!ok_ || r.wake < 0 || r.wake > kLongAgo) return false;
        fields(r.have[0], r.have[1], r.on[0], r.on[1], r.hold);
        // The rules find what is near again on the next step. A hint may use that hold right away.
        auto& p = r.panel;
        auto& c = r.cut;
        fields(p.kind, p.place, p.row, p.rows, c.kind, c.then, c.t, c.hold, c.end, c.x, c.y, c.until, c.text);
        fields(r.saying, r.caption, r.hint, r.hint_t, r.dead, r.dark, r.story.at, r.story.t, r.story.told, r.told);
        fields(r.autumn, r.hearth_lit, r.over, r.over_t, r.swept, r.places, r.rest, r.wakes_old);
        const bool was_coming = was_quick && c.kind == Cut::kAwake;
        auto& n = r.notes;
        fields(n.smelled, n.seen, n.heard, n.fires, n.rests, n.fell, n.dry, n.green);
        // Keep version 1 whole. Its single die gives the first weather after the saved wind.
        int weather = read_ ? seed : r.breezes.seed();
        if (file_[4] >= 2) field(weather);
        if (read_) r.breezes = Dice(weather);
        if (file_[4] >= 3) {
            for (auto* pack : {&r.wolves, &r.sleepers, &r.old}) for (auto& beast : *pack) field(beast.rising);
            for (auto& sheep : r.sheep) field(sheep.bolt);
        }
        if (file_[4] >= 4) {
            if (read_) r.seen.resize(m.cells());
            if (r.seen.size() != m.cells()) return false;
            for (size_t i = 0; i < m.cells(); i += 8) {
                uint8_t bits = 0;
                if (read_) field(bits);
                for (size_t j = 0; j < 8 && i + j < m.cells(); j++) {
                    if (read_) r.seen[i + j] = (bits >> j) & 1;
                    else if (r.seen[i + j]) bits |= static_cast<uint8_t>(1u << j);
                }
                if (!read_) field(bits);
            }
        }
        if (file_[4] >= 5) fields(r.story.phase, r.wrap, r.story.held);
        if (file_[4] >= 6) fields(r.smoke, r.embers);
        if (file_[4] >= 7) {
            fields(h.roll_phase, h.stumble, h.hit_stop, h.shove);
            if (h.roll_phase < 0 || h.roll_phase > 1 || h.stumble < 0 || h.stumble > 1 || h.hit_stop < 0 || h.hit_stop > 1 ||
                length(h.shove.x, h.shove.y) > 4.001) return false;
            for (auto* pack : {&r.wolves, &r.sleepers, &r.old}) for (auto& beast : *pack) {
                fields(beast.hit_stop, beast.swept);
                if (beast.hit_stop < 0 || beast.hit_stop > 1) return false;
            }
        } else if (read_ && h.roll > 0 && !h.flies) {
            // Resume an old straight roll at the same share of the distance.
            const double moved = clamp(1 - h.roll / 0.27, 0, 1);
            h.roll_phase = moved < 0.75 ? moved / 1.5 : 2 * moved - 1;
            h.roll = h.roll_phase < 0.5 ? Hero::kDodge - 2 * h.roll_phase * Hero::kTuck : 2 * (1 - h.roll_phase) * Hero::kRise;
            h.cool[kRoll] = h.roll;
        }
        if (file_[4] >= 8) {
            fields(r.signs.run, r.signs.dodge);
            for (double left : {r.signs.run, r.signs.dodge}) if (left != -1 && (left < 0 || left > State::FirstSigns::kLasts)) return false;
        }
        if (file_[4] >= 9) {
            fields(h.blade.from, h.blade.pause);
            if (h.blade.pause < 0 || h.blade.pause > 1 || !count(h.blade.touches, 32)) return false;
            uint32_t seen = 0;
            for (auto& touch : h.blade.touches) {
                fields(touch.number, touch.left, touch.asleep);
                if (!ok_ || touch.number < 0 || touch.number >= 32 || touch.left <= 0 || touch.left > 1) return false;
                const uint32_t bit = 1u << touch.number;
                if (seen & bit) return false;
                seen |= bit;
            }
        }
        if (file_[4] >= 10) for (Beast& wolf : r.wolves) {
            Ear& ear = wolf.ear;
            fields(ear.at, ear.drawn, ear.follows, ear.left);
            if (!ok_ || ear.left < 0 || ear.left > Ear::kSpell || (ear.drawn && !ear.follows)) return false;
        }
        if (file_[4] >= 11) {
            fields(r.passed, r.quiet, r.waits_for_okka);
            if (read_) r.arrives = r.waits_for_okka;
            if (r.passed < 0 || r.passed > 6 || r.quiet < 0) return false;
        }
        for (Beast& wolf : r.wolves) {
            if (home || wolf.k < 0 || size_t(wolf.k) >= m.pack.beds.size()) return false;
            if (file_[4] >= 11) {
                fields(wolf.trip, wolf.next, wolf.boards);
                if (wolf.boards < 0 || wolf.boards > 46) return false;
                const auto& way = m.pack;
                const auto& line = wolf.trip == Beast::kRange ? way.rounds[wolf.k / 2] : wolf.trip == Beast::kIn ? way.home : way.out;
                if (wolf.trip > Beast::kShore || (!r.awake && wolf.trip > Beast::kIn) || wolf.next < 0 || size_t(wolf.next) >= line.size()) return false;
            } else if (read_ && !r.awake) {
                wolf.post = m.pack.beds[size_t(wolf.k)];
                if (!wolf.under && !wolf.rising && (wolf.state == Beast::kGuard || wolf.state == Beast::kRest || wolf.state == Beast::kSleep)) {
                    wolf.state = Beast::kSleep;
                    wolf.x = wolf.post.x, wolf.y = wolf.post.y;
                }
            }
        }
        if (file_[4] >= 12) {
            Bowl& b = r.bowl;
            fields(b.state, b.laps, b.seconds);
            if (b.state > Bowl::kAfter || b.laps > 3 || b.seconds < 0 || b.seconds > kDay ||
                (b.state != Bowl::kAfter && (b.state == Bowl::kHalf) != (b.laps == 3)) || (home && b.state != Bowl::kAway)) return false;
        } else if (r.waits_for_okka) r.bowl.state = Bowl::kWaiting;
        if (file_[4] >= 13) {
            // Count them, so that a file with fewer or more talks still opens.
            uint8_t many = Talk::kMany;
            field(many);
            for (int i = 0; i < many && ok_; i++) {
                int8_t none = 0, &steps = i < Talk::kMany ? r.talked[i] : none;
                field(steps);
                if (read_) steps = static_cast<int8_t>(std::clamp(int{steps}, 0, Talk::steps_of(i)));
            }
            auto& t = r.talk;
            fields(t.which, t.who, t.step, t.t, t.from, t.start, t.round, r.jar.is_down, r.jar.at, r.stool, r.stool_at);
            if (t.t < 0 || t.t > 60 || r.stool < 0 || r.stool > 1 || (r.jar.is_down && m.at(r.jar.at.x, r.jar.at.y) < 0)) return false;
            if (read_ && t.which >= 0 && t.which < Talk::kMany && t.step >= Talk::steps_of(t.which)) t = {};  // The talk has become shorter since.
            if (t.on() && (t.which < 0 || t.which >= Talk::kMany || t.who < 0 || size_t(t.who) >= r.people.size() || t.step < 0 || t.step >= Talk::steps_of(t.which))) return false;
        }
        if (file_[4] >= 15) {
            field(r.opening);
            const bool yard = r.opening != State::kJourney && r.opening != State::kRiver;
            if (r.opening > State::kRiver || yard != (home && width == kYardWidth) || (home && r.opening == State::kRiver)) return false;
            if (r.opening == State::kAutumn) {
                fields(r.broom, r.knife, r.gate, r.prints);
                if (!r.autumn || r.people.size() != 1 || r.gate < 0 || r.gate > 1) return false;
                for (const auto& print : r.prints) if (m.at(print.foot.x, print.foot.y) < 0 || print.when < 0) return false;
            }
        }
        if (file_[4] >= 16) {
            uint8_t lost = static_cast<uint8_t>(m.shores_lost);
            field(lost);
            if (lost > (home ? 0 : kMostShores)) return false;
            m.shores_lost = lost;
        }
        if (file_[4] >= 17) {
            auto& sip = r.sip;
            field(sip.phase);
            if (sip.phase != LastSip::kAway) {
                fields(sip.at, sip.ticks, sip.held, sip.hand);
                if (home || sip.phase > LastSip::kPour || sip.at < -1 || sip.at > 2 || (sip.given() && sip.at < 0) ||
                    sip.ticks < 0 || sip.ticks > LastSip::gets_up(sip.at) || (sip.phase == LastSip::kPour && sip.ticks >= LastSip::wakes) || sip.held < 0 || sip.held > 61 ||
                    sip.hand < LastSip::place(0) || sip.hand > LastSip::place(2)) return false;
                if (read_) sip.pose(r.hero);
            }
        }
        for (const Smoke& one : r.smoke) {
            if (one.cell < 0 || size_t(one.cell) >= m.cells() || !(r.tag[size_t(one.cell)] & kSmoking)) return false;
            if (one.left <= 0 || one.left > kFireWarning) return false;
        }
        for (const Ember& one : r.embers) {
            if (one.left <= 0 || one.left > kFireWarning || one.radius < 0 || one.radius > 9 || one.tag > 3) return false;
        }
        if (r.story.phase > State::Story::kAfter || r.wrap < 0 || r.wrap > 1 || r.story.held < 0 || r.story.held > 26) return false;
        if (!ok_ || at_ != file_.size() || m.at(h.x, h.y) < 0 || (!home && m.at(h.safe.x, h.safe.y) < 0)) return false;
        if (read_ && file_[4] < 4) r.remember();
        if (home && r.story.at < 9 && r.people.empty()) return false;
        if (r.hint < -1 || r.hint >= kSkills || h.hp < 0 || h.hp > kHearts || p.kind > Panel::kResting ||
            (p.open() && (p.row < 0 || size_t(p.row) >= p.rows.size())) || r.old.size() > 1) return false;
        for (auto row : p.rows) {
            if (row > Panel::kUp || (row == Panel::kWindRow && !r.have[kWind]) || (row == Panel::kRootRow && !r.have[kRoot])) return false;
        }
        for (int i = 0; i < kPieces; i++) if (r.on[i] < (r.have[i] ? 0 : -1) || r.on[i] >= kSkills) return false;
        for (int cell : r.burning) if (cell < 0 || size_t(cell) >= m.cells()) return false;
        for (const auto& person : r.people) if (person.kind > Person::kJelle || (!home && person.kind == Person::kHer)) return false;
        for (const auto& one : r.shots) if (one.kind >= kSkills) return false;
        for (const auto* pack : {&r.wolves, &r.sleepers, &r.old})
            for (const auto& b : *pack) if (b.number < 0 || b.number >= 32 || b.kind > Beast::kOld || b.state > Beast::kBank) return false;
        // Older journeys still have grass where the ditch now runs.
        if (read_ && !home && m.ground[size_t(m.at(kCrossing.x, kCrossing.y))] != Ground::kBoards) dig_ditch(m);
        if (read_ && !home && file_[4] < 11 && !r.awake) r.place_pack();
        if (was_coming) c = {}, r.bring_all_water(), r.on[kWind] = std::max<int8_t>(r.on[kWind], kSweep);
        return true;
    }

private:
    void bytes(void* from, size_t count) {
        if (!ok_ || !count) return;
        if (read_) {
            if (count > file_.size() - at_) { ok_ = false; return; }
            std::memcpy(from, file_.data() + at_, count);
        } else {
            auto* p = static_cast<uint8_t*>(from);
            file_.insert(file_.end(), p, p + count);
        }
        at_ += count;
    }

    template<class T>
    void field(T& n) {
        static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
        bytes(&n, sizeof n);
        if constexpr (std::is_floating_point_v<T>) {
            if (!std::isfinite(n)) ok_ = false;
        }
    }
    void field(bool& b) {
        uint8_t n = b;
        field(n);
        if (n > 1) ok_ = false;
        if (read_) b = n != 0;
    }
    template<class... T>
    void fields(T&... v) { (field(v), ...); }

    template<class T>
    void cells(std::vector<T>& v, size_t count) {
        if (read_) v.resize(count);
        if (v.size() != count) { ok_ = false; return; }
        bytes(v.data(), count * sizeof(T));
        if constexpr (std::is_floating_point_v<T>) {
            if (read_) for (auto n : v) if (!std::isfinite(n)) ok_ = false;
        }
    }
    template<class T>
    bool count(T& v, size_t most) {
        auto n = static_cast<uint32_t>(v.size());
        field(n);
        if (!ok_ || n > most || (read_ && n > file_.size() - at_)) return ok_ = false;
        if (read_) v.resize(n);
        return true;
    }
    template<class T>
    void field(std::vector<T>& v) {
        if (count(v, std::is_same_v<T, int> ? 100000 : 8192))
            for (auto& one : v) field(one);
    }
    void field(std::string& v) { if (count(v, 65536)) bytes(v.data(), v.size()); }
    void field(Point& v) { fields(v.x, v.y); }
    void body(Body& v) { fields(v.x, v.y, v.dir, v.stride, v.held, v.side, v.bend, v.destination, v.follow_until); }
    void field(Beast& v) {
        body(v);
        bool kept_watch = false;  // the old sentry, through journey 10
        fields(v.kind, v.state, v.number, v.k, v.hp, v.t, v.cool, v.hurt, v.push_x, v.push_y, v.under, v.bit, v.may, kept_watch, v.drinks);
        fields(v.suspects, v.why, v.sign, v.outside, v.has_aim, v.aim, v.post, v.from, v.to, v.has_from, v.wind, v.lost, v.look, v.near, v.fresh, v.speed, v.z, v.start);
    }
    void field(Person& v) {
        body(v);
        fields(v.kind, v.west, v.east, v.is_east, v.seat, v.small, v.walks, v.inside, v.wait, v.long_way, v.talks, v.stage);
    }
    void field(Sheep& v) { body(v); fields(v.home, v.to, v.goes, v.t, v.look); }
    void field(Puff& v) { fields(v.x, v.y, v.from_x, v.from_y, v.t, v.r, v.strong); }
    void field(Shot& v) { fields(v.kind, v.x, v.y, v.across, v.down, v.t, v.lasts, v.wind, v.root, v.over, v.sown, v.hit); }
    void field(Gust& v) { fields(v.x, v.y, v.across, v.down, v.r, v.t, v.root, v.over, v.sown, v.hit); }
    void field(Smoke& v) { fields(v.cell, v.left); }
    void field(Ember& v) { fields(v.from, v.to, v.radius, v.tag, v.left); }
    void field(Spark& v) { fields(v.x, v.y, v.t, v.next, v.tag); }
    void field(Growth& v) { fields(v.kind, v.x, v.y, v.r, v.t, v.lasts, v.held, v.look); }
    void field(Leaf& v) { fields(v.x, v.y, v.across, v.down, v.r, v.look); }
    void field(Ring& v) { fields(v.x, v.y, v.t, v.lasts, v.r, v.hard); }
    void field(State::Print& v) { fields(v.when, v.foot, v.left); }
    void field(Swept& v) { fields(v.x, v.y, v.gone, v.dir); }
    void field(Place& v) { fields(v.x, v.y, v.seat, v.kind); }
    void field(Text& v) { fields(v.text, v.t, v.lasts, v.who, v.at); }

    std::vector<uint8_t>& file_;
    bool read_, ok_ = true;
    size_t at_ = 5;
};

}  // namespace

Read Save::load(Rules& into) {
    std::vector<uint8_t> data;
    Read result = read("journey", data, kJourney);
    if (result == Read::kReady) {
        Rules candidate;
        if (std::memcmp(data.data(), "RCLJ", 4) != 0 || !Record(data, true).journey(candidate)) result = Read::kDamaged;
        else into = std::move(candidate);
    }
    locked_ = result != Read::kEmpty && result != Read::kReady;
    return result;
}

bool Save::write(Rules& state) {
    if (locked_) return false;
    std::vector<uint8_t> data{'R','C','L','J',kJourney};
    data.reserve(state.land.cells() * 26 + 16384);
    return Record(data, false).journey(state) && put("journey", data);
}

}  // namespace reclaim
