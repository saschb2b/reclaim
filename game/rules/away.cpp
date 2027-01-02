// Whoever comes back to their journey after days finds Taper on her knees, with Gran's jar beside her. She looks where she wants to go and says one sentence to Gran.
#include "game/rules/rules.h"

namespace reclaim {
namespace {

// What she says at each place of the story. An empty one is not said, and she only sits there.
// `story` writes them. At most 23 words and 115 letters, for the ears of Gran and never for the player. She says what she still wants to do.
// After the water Gran lies under the stone, and Taper still talks to her. She knows that Gran cannot see it any more. Proposals, until the owner has read them.
constexpr const char* kWords[Away::kPlaces] = {
    // kToTheFire: she has just come through the gap with the jar at her belt, on the first evening. She has seen the stone and the six hills far off. Nobody has spoken to her yet.
    "Gran, there's smoke over there. I'll go to that fire and ask how we get up to your stone.",
    // kFirstNight: she has passed the fire of the camp, where Okka may have told her about Gran. It is her first night, and she has not rested yet. The stone is still far off.
    "I don't want to sleep yet. First I'm going to find your stone, Gran. It has to be next to that thorn tree.",
    // kToTheStone: she has rested on the heath at least once. She knows that the six walk at night. She has not been at the stone.
    "You were right, Gran. The hills do walk around at night. I'll keep away from them and go on to the thorn tree.",
    // kAtTheStone: she has seen the stone from near, and has not lifted it. Gran is still in the jar.
    "I've found your stone. I don't want to let you go, Gran, but I promised I'd lay you under it.",
    // kWaterComes: she has laid the ashes under the stone, hours ago at most. It rains, and the water is on its way. The jar is empty, and nobody has got up.
    "It's finally rained, Gran. I wish you could see it. I'll go down to the old lake and see if it's filling up.",
    // kWaterThere: the lake is full and the heath turns green. The pod lies on an island that she has not opened yet.
    "You'd know what that huge seed is, Gran. I'll see if those big leaves carry me over to the island.",
    // kOldAwake: she has the root from the pod. That has woken the old one in the mud by the lake, and it is not at rest yet.
    "I shouldn't have taken that root, Gran. I've woken something huge in the lake, and I have to get it back to sleep.",
    // kOldRests: the old one rests, and the garden round the stone is in bloom. Nothing is left to do here but to stay for an evening, or to go on.
    "Everything's in bloom around your stone. I'd like to sit there with you for one evening, Gran, and then I'll go on.",
};

constexpr double kBreath = 1.2;  // before she says it
constexpr double kNear = 280;    // Whatever is awake nearer than this may hunt her. The pack sees as far as half of it.

}  // namespace

const char* Away::words_at(Place place) { return kWords[place]; }

Away::Place Rules::place_in_story() const {
    if (!awake) return waits_for_okka ? Away::kToTheFire : has_seen(kSpring.x, kSpring.y) ? Away::kAtTheStone : notes.rests ? Away::kToTheStone : Away::kFirstNight;
    if (old_rests()) return Away::kOldRests;
    return have[kRoot] ? Away::kOldAwake : is_isle() ? Away::kWaterThere : Away::kWaterComes;
}

bool Rules::is_quiet() const {
    const Hero& h = hero;
    if (is_home() || at_bench || opening == kAutumn || cut.on() || dead > 0 || talk.on() || panel.open() || over) return false;
    if (h.hp <= 0 || h.sits || h.flies || h.roll > 0 || h.stumble > 0 || h.hit_stop > 0 || h.laid > 0) return false;
    if (depth_at(h.x, h.y) > 0 || is_carried(h.x, h.y) || !fits(h.x, h.y, 5, kOnFoot)) return false;
    if (Point fire_at; nearest_fire(h.x, h.y, 90, fire_at)) return false;
    const auto is_awake = [&](const Beast& one) {
        return one.hp > 0 && !one.under && one.state != Beast::kSleep && one.state != Beast::kGone && one.state != Beast::kRests && length(one.x - h.x, one.y - h.y) < kNear;
    };
    for (const auto* all : {&wolves, &sleepers, &old}) if (std::any_of(all->begin(), all->end(), is_awake)) return false;
    return true;
}

bool Rules::come_back(double days) {
    if (!is_home() && !talk.on() && jar.is_down) jar = {}, hero.jar = !awake;  // from a talk, or from the last time that she sat
    if (days < Away::kLong || !is_quiet() || saying.there() || caption.there()) return false;
    after_days = {};
    after_days.place = place_in_story(), after_days.words = Away::words_at(after_days.place);
    Hero& h = hero;
    const Point to = after_days.place == Away::kToTheFire ? kFire : after_days.place == Away::kOldAwake && !old.empty() ? Point{old[0].x, old[0].y} : after_days.place == Away::kWaterComes || after_days.place == Away::kWaterThere ? kPod : kSpring;
    after_days.to = to;
    if (length(to.x - h.x, to.y - h.y) > 40) h.dir = std::atan2(to.y - h.y, to.x - h.x);
    after_days.sits = true;
    h.moves = h.braced = false, h.run = 0;
    if (!h.jar) return true;
    // Beside her, on the side that whoever looks at the picture can see, and where the lowest grass stands before it
    const auto tall = [&](double x, double y) { const int cell = land.at(x, y); return cell < 0 ? 1.0 : static_cast<double>(land.grass[static_cast<size_t>(cell)]); };
    double least = 1e9;
    for (int k = 0; k <= 8; k++) {
        const double a = kPi * (0.1 + 0.1 * k), apart = std::fabs(turn(h.dir, a));
        const Point at{h.x + 11.5 * std::cos(a), h.y + 11.5 * std::sin(a)};
        const double hides = tall(at.x, at.y) + tall(at.x, at.y + 9) + 0.1 * std::fabs(apart - 1.1);  // a little before her, if nothing speaks against it
        if (hides < least && fits(at.x, at.y, 3, kOnFoot)) least = hides, jar = {true, at};
    }
    h.jar = !jar.is_down;
    return true;
}

// Any press gets her up in the same step, so she walks as soon as ever. Nothing here protects her: the pack sees and smells her as if she stood.
void Rules::step_away(double dt, const Input& in) {
    if (!after_days.sits) return;
    const bool wants = in.x || in.y || in.sweep || in.stone || in.ember || in.roll || in.act || in.hold || in.up || in.down || in.left || in.right || in.back;
    if (wants || !is_quiet()) {
        after_days.sits = false;
        if (jar.is_down) jar = {}, hero.jar = !awake;
        return;
    }
    after_days.t += dt;
    if (after_days.t < kBreath || after_days.said) return;
    after_days.said = true;
    if (!after_days.words.empty() && !saying.there() && !caption.there()) remark(after_days.words);
}

}  // namespace reclaim
