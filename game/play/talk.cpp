#include "game/play/talk.h"

namespace reclaim {

namespace {

constexpr int kGran = 0, kTaper = -1;
constexpr Point kSand{1210, 440}, kCamp{372, 868};

}  // namespace

Talk::Talk(Rules& state, Place place, bool night) : state_(state), place_(place), night_(night) {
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

void Talk::weather() {
    if (!night_) return;
    state_.rain = state_.wet = state_.clouds = 1;
    if (state_.is_home()) state_.dark = 0.9;
    else state_.clock = 0.75;
}

void Talk::say(int who, const char* text) {
    next_ = {text, 0, 1.6 + static_cast<double>(std::string(text).size()) * 0.055, who, {}};
}

void Talk::stand(double x, double y, double dir) {
    state_.hero.x = x, state_.hero.y = y, state_.hero.dir = dir;
    jumped_ = true;
}

bool Talk::step(const Voices& voices, Input& input) {
    jumped_ = t_ == 0 && beat_ == 0;
    const int before = beat_;
    const bool goes_on = place_ == kYard ? yard(voices, input) : heath(voices, input);
    t_ = beat_ == before ? t_ + 1 : 0;
    state_.events.clear();
    state_.step(1.0 / 60, input);
    if (next_.there()) state_.saying = next_, next_ = {};  // after the step, as the rules do it
    weather();
    return goes_on;
}

// She walks up to Gran, is caught, runs back to the gate, and catches her in the end.
bool Talk::yard(const Voices& voices, Input& input) {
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

// On the palest ground there is, then among three who stand close together
bool Talk::heath(const Voices& voices, Input& input) {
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
