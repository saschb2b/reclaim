// One step of everything, and the tale of the heath: the way to her stone, the ashes, the water, and what goes on afterwards.
#include "game/rules/rules.h"

namespace reclaim {

namespace {
constexpr Point kPads[] = {{868, 668}, {800, 760}, {930, 850}, {1100, 672}, {1196, 790}, {1066, 862}, {1010, 664}, {1210, 730}};
}

// Keep the same oval as the map study on every screen. Only her feet move it.
void Rules::remember() {
    if (seen.empty()) seen.resize(land.cells());
    else if (last_view.x == hero.x && last_view.y == hero.y) return;
    last_view = {hero.x, hero.y};
    constexpr double kAcross = 210, kDown = 135;
    land.each(hero.x, hero.y, kAcross, [&](int cell, double x, double y) {
        if (length((x - hero.x) / kAcross, (y - hero.y) / kDown) < 1) seen[static_cast<size_t>(cell)] = 1;
    });
}

void Rules::new_game(Land place) {
    std::vector<Event> kept = std::move(events);
    static_cast<State&>(*this) = State();
    events = std::move(kept);
    land = std::move(place);
    hero.x = 30, hero.y = 620;
    hero.jar = !is_home();
    fire.assign(land.cells(), 0);
    ash.assign(land.cells(), 0);
    tag.assign(land.cells(), 0);
}

void Rules::say(int who, const std::string& text) {
    saying = {text, 0, Text::needs(text.size()), who, {}};
    if (who >= 0 && static_cast<size_t>(who) < people.size()) saying.at = {people[static_cast<size_t>(who)].x, people[static_cast<size_t>(who)].y};
}

void Rules::remark(const std::string& text, bool once) {
    if (once) {
        if (std::find(told.begin(), told.end(), text) != told.end()) return;
        told.push_back(text);
    }
    caption = {text, 0, 2.4 + static_cast<double>(text.size()) * 0.05, -1, {}};
}

// Dark, something happens, light again
void Rules::fade(const std::string& text, Cut::Then then) {
    cut = {};
    cut.kind = Cut::kFade, cut.then = then, cut.text = text;
    cut.hold = text.empty() ? 0.3 : 1.1 + static_cast<double>(text.size()) * 0.05;
}

void Rules::start_heath(bool is_awake) {
    new_game(make_heath());
    clock = 0.1;
    plan_wind();
    rest = {64, 634};
    make_wolves();
    const struct {
        Person::Kind kind;
        Point west, east;
        bool seat, small;
    } kPeople[] = {
        {Person::kOkka, {259, 824}, {336, 830}, true, false},
        {Person::kFenna, {346, 738}, {438, 736}, false, true},
        {Person::kTjark, {170, 934}, {262, 934}, false, false},
        {Person::kJelle, {368, 950}, {448, 914}, false, false},
    };
    for (const auto& one : kPeople) {
        Person person;
        person.kind = one.kind, person.west = one.west, person.east = one.east, person.seat = one.seat, person.small = one.small;
        person.x = one.east.x, person.y = one.east.y, person.dir = one.seat ? std::atan2(kFire.y - one.east.y, kFire.x - one.east.x) : kPi / 2;
        people.push_back(person);
    }
    dog.there = true;
    dog.home = {292, 868};
    dog.x = dog.home.x, dog.y = dog.home.y;
    places = {{kFire.x, kFire.y, {300, 848}, Place::kAtFire}, {kShelter.x, kShelter.y, {kShelter.x + 4, kShelter.y + 20}, Place::kAtShelter}};
    if (!is_awake) return remember();
    bring_all_water();
    hero.x = kSpring.x + 44, hero.y = kSpring.y + 20;
    rest = {hero.x, hero.y};
    make_wolves();
    remember();
}

// The ashes go into the ground, and the water comes back. From here on the clock of the water runs, and nobody has to wait for it (coming.h).
void Rules::place_ashes() {
    if (bowl.waits()) bowl.state = Bowl::kSaved;
    hero.jar = false, awake = true, wake = 0, hold = 0, hero.laid = 2;
    passed = 0, quiet = 0;
    puffs.clear();
    cut = {};
    cut.kind = Cut::kAwake, cut.x = hero.x, cut.y = hero.y;
    tell(Event::kLift, kSpring.x, kSpring.y);
    for (Beast& wolf : wolves) {
        lie_to(wolf);
        wolf.suspects = 0, wolf.ear = {};
        if (wolf.under || (wolf.state == Beast::kRest && wolf.rising > 0)) continue;
        if (wolf.state != Beast::kSleep) wolf.state = Beast::kReturn, wolf.t = -20;
    }
    let_water_come();
}

// As if the stone had been lifted long ago.
void Rules::bring_all_water(double days) {
    awake = true, wake = 0, have[kWind] = true, hero.jar = false;
    let_water_come(), step_water(days * kDay);
}

void Rules::let_water_come() {
    make_sleepers();
    places.erase(std::remove_if(places.begin(), places.end(), [](const Place& one) { return one.kind == Place::kAtGarden; }), places.end());
    leaves.clear();
    sheep.clear();
    places.push_back({kSpring.x, kSpring.y, {kSpring.x + 34, kSpring.y + 24}, Place::kAtGarden});
}

// The clock of the water, while she plays and while she sleeps. Every large leaf comes up once, in the first night, when it is deep enough for it there.
void Rules::pass_days(double days) {
    const double before = wake;
    wake = std::min(kLongAgo, wake + days);
    constexpr double kFirstLeaf = 0.36, kNextLeaf = 0.012, kFloats = 0.3, kSmall = 5, kGrowsIn = 40;
    for (int k = 0; k < static_cast<int>(std::size(kPads)); k++) {
        const int cell = land.at(kPads[k].x, kPads[k].y);
        const size_t i = static_cast<size_t>(cell);
        const double floats = static_cast<double>(land.when[i]) + static_cast<double>(land.fills[i]) * std::min(1.0, kFloats / static_cast<double>(land.depth[i]));
        const double comes = std::max(floats, kFirstLeaf + kNextLeaf * k);
        if (comes < before || comes >= wake) continue;
        Leaf leaf{kPads[k].x, kPads[k].y};
        leaf.look = k, leaf.r = std::min(leaf.r, kSmall + (wake - comes) * kDay * (leaf.r - kSmall) / kGrowsIn);
        leaves.push_back(leaf);
    }
    for (Leaf& leaf : leaves) leaf.r = std::min(Leaf().r, leaf.r + days * kDay * (Leaf().r - kSmall) / kGrowsIn);
}

// What the water changes, each at its own place and when it is there. All of it asks the clock, so it does not matter whether she walked, fought or slept.
void Rules::step_water(double dt) {
    if (!awake || is_home()) return;
    pass_days(dt / kDay);
    const bool is_over = wake >= kLongAgo;
    if (is_green(land.at(kSpring.x, kSpring.y + 20))) garden = std::max(garden, 1);

    // The sheep walk over from the camp when there is something to eat.
    constexpr Point kPasture[] = {{560, 770}, {590, 792}, {530, 800}, {604, 758}}, kFold{352, 800};
    if (sheep.empty() && !is_night() && is_green(land.at(kPasture[0].x, kPasture[0].y))) {
        int k = 0;
        for (const Point& at : kPasture) {
            Sheep one;
            one.x = is_over ? at.x : kFold.x + 12 * (k % 2), one.y = is_over ? at.y : kFold.y + 14 * k;
            one.home = one.to = at, one.goes = !is_over, one.dir = k, one.t = is_over ? k : 30, one.look = k;
            sheep.push_back(one);
            k++;
        }
    }

    // It rises under whoever stands there. That is no fall, it only carries them to the bank.
    if (wake > 1.2) return;
    const auto save = [&](Body& body) { if (depth_at(body.x, body.y) > kDeep) set_free(body.x, body.y, 5, kOnFoot); };
    for (Person& one : people) save(one);
    save(dog);
    for (Sheep& one : sheep) save(one);
    for (Beast& wolf : wolves) if (!wolf.under && !wolf.rising) save(wolf);
    const int cell = land.at(hero.x, hero.y);
    const bool rises = is_wet(cell) && wake < static_cast<double>(land.when[static_cast<size_t>(cell)] + land.fills[static_cast<size_t>(cell)]);
    if (rises && hero.roll <= 0 && depth_of(cell) > kDeep && !is_carried(hero.x, hero.y)) tell(Event::kSplash, hero.x, hero.y), save(hero);
}

void Rules::do_then(Cut::Then then, double until) {
    switch (then) {
    case Cut::kEvening: {
        dark = 0.8, indoors = {};
        Person& her = people[0];
        her.inside = false, her.x = 386, her.y = 218, her.dir = kPi;  // her ear reaches the step from here
        hero.x = 412, hero.y = 238, hero.dir = -kPi / 2;
        story.at = 4, story.t = 0;
        break;
    }
    case Cut::kAutumn:
        people.clear();
        dark = 0, hearth_lit = false, autumn = true, indoors = {};
        swept.clear();
        for (const Point& at : kLeaves) swept.push_back({at.x, at.y});
        hero.x = 372, hero.y = 262, hero.dir = kPi, hero.young = false;
        story.at = 9, story.t = 0;
        break;
    case Cut::kToHeath: {
        const auto learned = signs;
        start_heath();
        clock = kLate, waits_for_okka = true, bowl.state = Bowl::kWaiting;
        plan_wind();
        clock = kFirstHour, arrives = true;
        signs = learned;
        break;
    }
    case Cut::kUntil:
        begin_until(until);
        break;
    case Cut::kNothing:
        break;
    }
}

void Rules::step_cut(double dt) {
    cut.t += dt;
    if (cut.kind == Cut::kFade) {
        if (cut.then != Cut::kNothing && cut.t >= 0.6) {
            Cut kept = cut;
            kept.then = Cut::kNothing;
            do_then(cut.then, cut.until);
            cut = kept;
        }
        if (cut.t > 1.2 + cut.hold) cut = {};
        return;
    }
    // It begins to rain, the spring runs over, and the camera shows that to her. Then it is hers again, and she can go beside the water or ahead of it.
    constexpr double kLooks = 4, kRainsOn = 48;
    const Point to = cut.t < kLooks - 0.9 ? Point{kSpring.x - 6, kSpring.y + 34} : Point{hero.x, hero.y - 10};
    cut.x += (to.x - cut.x) * std::min(1.0, dt * 2.6), cut.y += (to.y - cut.y) * std::min(1.0, dt * 2.6);
    if (cut.t < kLooks) return;
    cut = {};
    pours = kRainsOn;
    have[kWind] = true;
    if (on[kWind] == kOnNothing) on[kWind] = kSweep;
    show_hint(static_cast<Skill>(on[kWind]));
}

// --- What lies within reach -----------------------------------------------------------------------------------------

Near Rules::reach() const {
    Near best;
    best.far = 1e9;
    const auto add = [&](double x, double y, double r, const char* word, Act act, int which = 0, double long_hold = 0) {
        const double far = length(x - hero.x, y - hero.y);
        if (far < r && far < best.far) best = {act, which, x, y, far, word, long_hold};
    };
    if (is_home()) {
        for (const int side : {0, 1}) {
            if (!Indoors::is_open(land, side)) add(Indoors::door(side).x, Indoors::door(side).y, 24, "Open", Act::kOpen, side);
        }
        if (story.at == 4 || story.at == 9) add(kHouse.step.x, kHouse.step.y + 6, 34, "Listen", Act::kListen, 0, 1.1);
        if (story.at == 9 && !hero.jar) add(kHouse.bench.x + 8, kHouse.bench.y + 6, 36, "Take Gran", Act::kTake);
        return best;
    }
    for (size_t i = 0; i < people.size(); i++) if ((!people[i].walks || (opening == kJourney && !waits_for_okka)) && !people[i].inside) add(people[i].x, people[i].y, 30, "Talk", Act::kTalk, static_cast<int>(i));
    // On the first evening she comes to Okka past the place to rest, and Okka is the one to ask.
    const bool talks_first = opening == kRiver && waits_for_okka && best.act == Act::kTalk;
    for (size_t i = 0; i < places.size() && !talks_first; i++) add(places[i].seat.x, places[i].seat.y, places[i].kind == Place::kAtGarden ? 26 : 32, "Rest", Act::kRest, static_cast<int>(i));
    if (!awake) add(kSpring.x, kSpring.y + 14, 30, "Lift the stone", Act::kLift, 0, 4);
    if (!have[kRoot]) add(kPod.x, kPod.y, 32, is_isle() ? "Reach in" : "Knock", Act::kReach, 0, is_isle() ? 1 : 0);
    add(kSign.x, kSign.y + 10, 30, "Read", Act::kRead);
    return best;
}

void Rules::do_near(const Near& what) {
    const size_t which = static_cast<size_t>(what.which);
    switch (what.act) {
    case Act::kOpen: return knock();
    case Act::kListen:
        hero.laid = 1.6;
        tell(Event::kBreath, hero.x, hero.y);
        if (story.at == 4) story.at = 5, story.t = 0;
        else remark("Still there.");
        return;
    case Act::kTake:
        hero.jar = true;
        return remark("To the thorn tree, then.");
    case Act::kTalk: return speak_with(people[which]);
    case Act::kRest: return sit_down(places[which]);
    case Act::kLift: return place_ashes();
    case Act::kReach:
        if (!is_isle()) return remark("It rattles."), tell(Event::kKnock, kPod.x, kPod.y);
        have[kRoot] = true;
        garden = std::max(garden, 2);
        tell(Event::kGain, kPod.x, kPod.y);
        open_panel(Panel::kBind, kRoot, Place::kAtFire);
        wakes_old = 1.2;
        return;
    case Act::kRead: return remark("No way on yet.");
    case Act::kNone: return;
    }
}

void Rules::sit_down(const Place& place) {
    rest = place.seat;
    hero.hp = kHearts, hero.moves = hero.braced = false;
    notes.rests++;
    open_panel(Panel::kResting, kWind, place.kind);
}

void Rules::sleep_until(double until) {
    hero.sits = true;
    fade("", Cut::kUntil);
    cut.until = until;
}

void Rules::begin_until(double until) {
    waits_for_okka = false;
    const bool dawn = clock < kDawn && (until < clock || until >= kDawn);
    if (awake) pass_days((until < clock ? 1 : 0) + until - clock);  // The water does not sleep.
    if (until < clock) begin_morning();
    clock = until, hero.sits = false, time += 60;
    puffs.clear();
    burning.clear(), smoke.clear(), embers.clear(), sparks.clear();
    std::fill(tag.begin(), tag.end(), 0);
    std::fill(fire.begin(), fire.end(), 0.0f);
    std::fill(ash.begin(), ash.end(), 0.0f);
    land.grass = land.full;
    wind = {};
    if (dawn) raise_pack();
    for (Beast& wolf : wolves) {
        if (wolf.under || (wolf.state == Beast::kRest && wolf.rising > 0)) continue;
        wolf.hp = 4, wolf.suspects = 0, wolf.t = 0, wolf.rising = 0, wolf.ear = {};
        if (awake && (wolf.trip == Beast::kShore || wolf.trip == Beast::kRange || (dawn && (wolf.trip == Beast::kToLake || wolf.trip == Beast::kOut)))) {
            wolf.post = shore(wolf.k);
            wolf.trip = Beast::kShore, wolf.next = 0, wolf.drinks = false;
        } else lie_to(wolf);
        wolf.x = wolf.post.x, wolf.y = wolf.post.y;
        wolf.state = Beast::kSleep;
    }
    for (Beast& one : old) if (one.state != Beast::kRests) one.hp = 22;
    place_pack();
    if (is_night()) wind.a = kPi, wind.lee_is_east = false;
    plan_wind();
}

// --- Panels: resting, and putting a piece on a skill ----------------------------------------------------------------

void Rules::open_panel(Panel::Kind kind, Piece piece, Place::Kind place) {
    panel = {};
    panel.kind = kind, panel.place = place;
    if (kind == Panel::kBind) {
        panel.rows = {piece == kWind ? Panel::kWindRow : Panel::kRootRow};
        if (on[piece] == kOnNothing) on[piece] = piece == kWind ? kSweep : kThrow;
        return;
    }
    panel.rows.push_back(is_night() ? Panel::kUntilMorning : Panel::kUntilNight);
    if (have[kWind]) panel.rows.push_back(Panel::kWindRow);
    if (have[kRoot]) panel.rows.push_back(Panel::kRootRow);
    if (place == Place::kAtGarden && old_rests()) panel.rows.push_back(Panel::kStay);
    panel.rows.push_back(Panel::kUp);
}

void Rules::step_panel(const Input& input) {
    const int many = static_cast<int>(panel.rows.size());
    const Panel::Row row = panel.rows[static_cast<size_t>(panel.row)];
    if (input.down) panel.row = (panel.row + 1) % many;
    if (input.up) panel.row = (panel.row + many - 1) % many;
    const bool is_piece = row == Panel::kWindRow || row == Panel::kRootRow;
    if (is_piece && (input.sweep || input.stone || input.ember || input.roll)) {
        on[row == Panel::kWindRow ? kWind : kRoot] = input.sweep ? kSweep : input.stone ? kThrow : input.ember ? kEmber : kRoll;
        tell(Event::kTick, hero.x, hero.y);
    } else if (is_piece && (input.left || input.right)) {
        int8_t& skill = on[row == Panel::kWindRow ? kWind : kRoot];
        skill = static_cast<int8_t>((std::max<int>(skill, kSweep) + (input.right ? 1 : 3)) % 4);
        tell(Event::kTick, hero.x, hero.y);
    }
    if (input.back) {
        panel = {};
        return;
    }
    if (!input.act) return;
    if (panel.kind == Panel::kBind) {
        show_hint(static_cast<Skill>(on[row == Panel::kWindRow ? kWind : kRoot]));
        panel = {};
        return;
    }
    if (is_piece) {
        panel.row = many - 1;
        return;
    }
    panel = {};
    if (row == Panel::kUntilNight) sleep_until(0.62);
    if (row == Panel::kUntilMorning) sleep_until(0.04);
    if (row == Panel::kStay) over = true, over_t = 0;
}

// Let the way open before offering a run. A sleeping hill must get up close enough to see.
void Rules::first_signs() {
    if (cut.on() || dead > 0 || talk.on() || saying.there() || caption.there() || near.act != Act::kNone) return;
    if (is_low(hero)) {  // In the bed of the old channel a run is heard, so nobody is told to. The sign comes later.
        if (signs.run > 0) signs.run = -1;
        return;
    }
    if (signs.dodge < 0) {
        for (const Beast& w : wolves) {
            if (w.state == Beast::kAlert && w.rising > 0 && length(w.x - hero.x, w.y - hero.y) < 120) {
                signs.dodge = FirstSigns::kLasts;
                if (signs.run > 0) signs.run = 0;
                return;
            }
        }
    }
    if (signs.run >= 0 || signs.dodge > 0 || !hero.moves || hero.roll > 0 || awake) return;
    const Point way{std::cos(hero.dir), std::sin(hero.dir)};
    for (int d = 8; d <= 144; d += 8)
        if (!fits(hero.x + d * way.x, hero.y + d * way.y, 5, kAsHero)) return;
    signs.run = FirstSigns::kLasts;
}

// --- One step of everything -----------------------------------------------------------------------------------------

void Rules::step(double dt, Input input) {
    time += dt;
    heard.clear();
    ripples.clear();
    for (Text* const one : {&saying, &caption}) if (one->there() && (one->t += dt) > one->lasts) *one = {};
    if (hint != kOnNothing && (hint_t += dt) > 9) hint = kOnNothing;
    if (panel.open()) return step_panel(input);
    if (cut.on()) step_cut(dt);
    if (cut.on() || dead > 0) input = {};
    step_away(dt, input);
    if (input.run) signs.run = 0;
    if (input.tapped_dodge || input.roll) signs.dodge = 0;
    for (double* left : {&signs.run, &signs.dodge}) if (*left > 0) *left = *left > dt + 1e-9 ? *left - dt : 0;
    if (dead > 0 && (dead -= dt) <= 0) come_back();
    hero.hit_stop = std::max(0.0, hero.hit_stop - dt);
    for (auto* pack : {&wolves, &sleepers, &old})
        for (Beast& one : *pack) one.hit_stop = std::max(0.0, one.hit_stop - dt);
    step_wind(dt);
    step_weather(dt);
    step_fire(dt);
    step_growth(dt);
    if (cut.kind != Cut::kFade) step_water(dt);
    step_leaves(dt);
    if (cut.kind != Cut::kAwake) step_hero(dt, input);
    step_scent(dt);
    step_gusts(dt);
    step_shots(dt);
    step_sparks(dt);
    const bool talks = step_talk(dt, input.act);
    if (at_bench) return;  // The separate yard has its own story and no map.
    near = talks || cut.on() || dead > 0 || hero.roll > 0 || hero.stumble > 0 || hero.hit_stop > 0 ? Near() : reach();
    // Stay leaves the garden quiet until she leaves the seat or chooses to rest again.
    if (over) {
        over_t += dt;
        if (near.act != Act::kRest || input.act) over = false;
    }
    if (near.act != Act::kNone && near.hold > 0) {
        if (input.hold && hero.hp > 0 && !hero.moves) {
            hold += dt;
            if (hold >= near.hold) hold = 0, do_near(near);
        } else {
            hold = 0;
        }
    } else {
        hold = 0;
        if (input.act && !talks) do_near(near);
    }
    for (Ring& ring : rings) ring.t += dt;
    rings.erase(std::remove_if(rings.begin(), rings.end(), [](const Ring& ring) { return ring.t >= ring.lasts; }), rings.end());
    if (is_home()) {
        step_home(dt);
        return remember();
    }
    const bool passed_camp = opening == kRiver ? hero.y < kFire.y - 100 || hero.x > kFire.x + 350 : hero.x > kFire.x + 120;
    if (waits_for_okka && (passed_camp || length(hero.x - kSpring.x, hero.y - kSpring.y) <
                         0.5 * length(rest.x - kSpring.x, rest.y - kSpring.y))) waits_for_okka = false;
    if (opening == kRiver && !waits_for_okka && !talk.on()) opening = kJourney;
    if (!cut.on() && is_first_afternoon()) {
        // All the way through the dry land the sun stands high. Near the fire it begins to go down, and it is late when she has met them.
        constexpr double kNear = 150, kTakes = 20;
        if (!waits_for_okka || clock > kFirstHour || length(hero.x - kFire.x, hero.y - kFire.y) < kNear) clock = std::min(kLate, clock + dt * (kLate - kFirstHour) / kTakes);
        notes.dry += waits_for_okka ? 0 : dt;
    } else if (!cut.on() && !waits_for_okka) {
        (awake ? notes.green : notes.dry) += dt;
        const bool before_dawn = clock < kDawn;
        if (!talk.on() || talk.runs() || clock >= pack_leaves()) clock += dt / kDay;  // The evening waits for two who talk.
        if (before_dawn && clock >= kDawn) raise_pack();
        if (clock >= 1) clock -= 1, begin_morning();
    }
    if (clock < pack_leaves() || clock >= kDawn) passed = 0, quiet = 0;
    else if (passed) quiet += dt;
    step_people(dt);
    step_bowl(dt);
    step_wolves(dt);
    if (signs.run < 0 || signs.dodge < 0 || is_low(hero)) first_signs();
    make_room();
    step_sleepers(dt);
    step_old(dt);
    if (wakes_old > 0 && !cut.on() && (wakes_old -= dt) <= 0) wakes_old = 0, wake_old();
    if (old_rests() && garden < 3) garden = 3;
    if (hero.x > land.width - 34 && hero.jar) hero.x = land.width - 36, remark("The thorn tree's the other way.");
    if (hero.x < 14) hero.x = 14;
    remember();
}

}  // namespace reclaim
