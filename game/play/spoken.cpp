#include "game/play/spoken.h"

namespace reclaim {

namespace {

constexpr int kGran = 0, kTaper = -1;
constexpr Point kSand{1210, 440}, kCamp{372, 868}, kComes{420, 872}, kBeside{359, 837};  // at night, when Okka sits east of the fire

}  // namespace

Spoken::Spoken(Rules& state, Place place, bool night) : state_(state), place_(place), night_(night) {
    if (place == kYard) {
        state.start_home();
        state.story.at = 3;  // Nothing of the tale comes in between.
        state.people[kGran].x = 250, state.people[kGran].y = 259;
        stand(600, 300, kPi);
    } else {
        state.start_heath();
        state.wolves.clear();
        state.clock = 0.25;
        stand(kSand.x, kSand.y, 0);
        if (place == kDay) {  // beside Okka on the bare ground of the camp
            stand(state.people.front().x + 25, state.people.front().y - 4, kPi);
            return;
        }
        if (place != kHeath) {  // As Taper comes upon them on the first evening
            state.clock = 0.47;
            state.wind.a = state.wind.to = kPi, state.wind.lee_is_east = false;  // so they sit where they sit all night
            for (Person& one : state.people) {
                const Point seat = state.seat_of(one.kind);
                one.x = seat.x, one.y = seat.y;
            }
        }
        if (place == kFire) {
            state.clock = 0.62;
            stand(kBeside.x, kBeside.y, kPi);
            return;
        }
        if (place == kOthers) {
            state.stool = 1, state.stool_at = {356, 853};
            state.talked[Talk::kHat] = static_cast<int8_t>(Talk::steps_of(Talk::kHat));
            state.talked[Talk::kStone] = static_cast<int8_t>(Talk::steps_of(Talk::kStone));
            return;
        }
        if (place != kHeath) {
            stand(kComes.x, kComes.y, kPi);
            return;
        }
        const Point close[] = {{331, 830}, {352, 846}, {318, 852}};
        for (size_t i = 0; i < std::size(close); i++) {
            Person& one = state.people[i];
            one.x = close[i].x, one.y = close[i].y, one.west = one.east = close[i];
        }
    }
    state.cut = {};
    state.saying = state.caption = {};
    weather();
}

void Spoken::weather() {
    if (!night_) return;
    state_.rain = state_.wet = state_.clouds = 1;
    if (state_.is_home()) state_.dark = 0.9;
    else state_.clock = 0.75;
}

void Spoken::say(int who, const char* text) {
    next_ = {text, 0, 1.6 + static_cast<double>(std::string(text).size()) * 0.055, who, {}};
}

void Spoken::stand(double x, double y, double dir) {
    state_.hero.x = x, state_.hero.y = y, state_.hero.dir = dir;
    jumped_ = true;
}

bool Spoken::step(const Voices& voices, Input& input) {
    jumped_ = t_ == 0 && beat_ == 0;
    const int before = beat_;
    const bool goes_on = place_ == kYard ? yard(voices, input) : place_ == kHeath ? heath(voices, input) : place_ == kOkka ? okka(input) : place_ == kAway ? away(input) : place_ == kOthers ? others(input) : rows(voices);
    t_ = beat_ == before ? t_ + 1 : 0;
    state_.events.clear();
    state_.step(1.0 / 60, input);
    if (next_.there()) state_.saying = next_, next_ = {};  // after the step, as the rules do it
    weather();
    return goes_on;
}

// She walks up to Gran, is caught, runs back to the gate, and catches her in the end.
bool Spoken::yard(const Voices& voices, Input& input) {
    const auto rests = [&](int after) { return t_ > after && voices.quiet(); };
    switch (beat_) {
    case 0:  // Gran is still outside of the picture
        input.x = -1;
        if (t_ == 30) say(kGran, "Fast asleep.");
        if (state_.hero.x < 385) beat_++, say(kGran, "Jam.");
        break;
    case 1:
        if (t_ < 22) input.x = -1;
        else input.x = 1, input.run = true;
        if (t_ == 140) say(kGran, "Still jam.");
        if (rests(200)) beat_++, stand(285, 270, kPi);
        break;
    case 2:
        if (t_ == 25) say(kTaper, "Got you!");
        if (rests(60)) beat_++, say(kGran, "Doesn't count. I was asleep.");
        break;
    case 3:
        if (rests(60)) beat_++, say(kTaper, "Again!");
        break;
    case 4:
        input.x = 1, input.run = true;
        if (rests(90)) beat_++, state_.people[kGran].x = 340, state_.people[kGran].y = 306, stand(340, 290, kPi / 2);
        break;
    case 5:  // Taper stands right behind her, and walks round her
        if (t_ == 25) say(kGran, "That goat has small feet.");
        if (t_ > 90 && t_ < 130) input.x = -1;
        if (t_ >= 130 && t_ < 170) input.y = 1;
        if (rests(170)) return false;
        break;
    }
    return true;
}

// Both of her talks, to their ends
bool Spoken::okka(Input& input) {
    const double x = kBeside.x - state_.hero.x, y = kBeside.y - state_.hero.y, far = length(x, y);
    switch (beat_) {
    case 0:
        if (t_ < 30) break;
        if (far > 3) input.x = x / far, input.y = y / far;
        else beat_++;
        break;
    case 1:
    case 2:
        input.act = t_ == 40;
        if (t_ > 40 && !state_.talk.on()) beat_++;
        break;
    default: return t_ < 60;
    }
    return true;
}

// Fenna, Tjark twice, and Jelle, one after the other
bool Spoken::others(Input& input) {
    constexpr Person::Kind kOrder[] = {Person::kFenna, Person::kTjark, Person::kTjark, Person::kJelle};
    if (beat_ == 4) return t_ < 60;
    if (t_ == 0 && (beat_ == 0 || kOrder[beat_] != kOrder[beat_ - 1])) {
        // Behind the seat, as the fire sees it
        const Point seat = state_.seat_of(kOrder[beat_]);
        const double out = std::atan2(seat.y - reclaim::kFire.y, seat.x - reclaim::kFire.x);
        stand(seat.x + 25 * std::cos(out), seat.y + 25 * std::sin(out), out + kPi);
        jumped_ = true;
    }
    input.act = t_ == 60;
    if (t_ > 60 && !state_.talk.on()) beat_++;
    return true;
}

// Two rows, three, four and four
bool Spoken::rows(const Voices& voices) {
    constexpr struct { int who; const char* text; } kLines[] = {
        {0, "Everybody here did. So you're her granddaughter!"},
        {0, "Everybody here did. So you're her granddaughter! Where is she? Is she coming?"},
        {kTaper, "Not really. She was old, and she got tired very quickly. One morning I went to wake her, and she was dead."},
        {0, "I always thought that she would come back one day. I was going to shout at her, and then we'd be friends again."},
    };
    if (beat_ == static_cast<int>(std::size(kLines))) return false;
    if (t_ == 40) say(kLines[beat_].who, kLines[beat_].text);
    if (t_ > 60 && voices.quiet()) beat_++;
    return true;
}

// Taper goes in the middle of a line, comes back, and the next one is said.
bool Spoken::away(Input& input) {
    const Point to = beat_ == 2 ? kComes : kBeside;
    const double x = to.x - state_.hero.x, y = to.y - state_.hero.y, far = length(x, y);
    const auto goes = [&] { if (far > 3) input.x = x / far, input.y = y / far; };
    switch (beat_) {
    case 0:
    case 3:
        if (t_ >= 30) goes();
        if (t_ >= 30 && far <= 3) beat_++;
        break;
    case 1:
        input.act = t_ == 30;
        if (state_.talk.step == 7 && state_.talk.t > 0.6) beat_++;
        break;
    case 2:
        goes();
        if (t_ > 150) beat_++;
        break;
    case 4:
        input.act = t_ == 30;
        if (t_ > 30 && !state_.talk.on()) beat_++;
        break;
    default: return t_ < 60;
    }
    return true;
}

// On the palest ground there is, then among three who stand close together
bool Spoken::heath(const Voices& voices, Input& input) {
    const auto rests = [&](int after) { return t_ > after && voices.quiet(); };
    switch (beat_) {
    case 0:
        if (t_ == 150) say(kTaper, "It rattles.");
        if (t_ > 60 && t_ < 200) input.x = 0.6;
        if (rests(300)) beat_++, stand(kCamp.x, kCamp.y, kPi);
        break;
    case 1:
        if (t_ == 25) say(0, "Have you seen a goat?");
        if (rests(60)) beat_++, say(1, "She's in the barn.");
        break;
    case 2:
        if (rests(60)) beat_++, say(2, "There is no barn. Not any more, and you know who burnt it.");
        break;
    case 3:
        if (rests(60)) beat_++, say(0, "There was a barn.");
        break;
    case 4:
        input.y = 1;
        if (rests(60)) return false;
        break;
    }
    return true;
}

}  // namespace reclaim
