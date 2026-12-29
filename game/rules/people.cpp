// The people of the heath, their dog and their sheep. Everybody lives on the side that the wind does not reach.
#include "game/rules/rules.h"

namespace reclaim {

namespace {

constexpr int kStages = 3, kMostLines = 3;  // before the water, with it, and once the old one rests
constexpr const char* kLines[][kStages][kMostLines] = {
    {},  // her
    {
        {"That is her hat.", "She left in the night the brook stopped. Nobody here ever asked.", "Her stone is up there, by the thorn tree. We do not go there. They do."},
        {"She made us promise never to lift it.", "Well. Now it runs.", "My mother had a tale about the lake. I thought it was only to make us sleep."},
        {"So it was not only a tale.", "You can go on. You can also stay for a while. She never knew how to do that."},
    },
    {
        {"They lie where the wind does not reach them. Like us!", "At night they sleep. All but one.", "I threw a stone once. They all went to look. Not at me. At the stone."},
        {"There is something in the water. It has no eyes!", "If you stand still, it does not hear you.", "The big leaves go where the wind goes. I am not allowed."},
        {"We have an island now. It breathes!"},
    },
    {
        {"If he can smell you, so can they.", "We walk round the house when it turns. At night we do not. Nobody does.", "Dry grass, a spark, and the wind on the right side. We lost a barn that way."},
        {"They moved up to the ridge. They come down to drink at dusk, like everybody.", "My sheep have never seen so much green. They do not trust it yet."},
        {"He sleeps on the shore now, the dog. Next to it. As if they knew each other."},
    },
    {
        {"The water used to turn it. I only grew old beside it.", "What lies in the old lake bed? A tree that never opens. My father tried an axe."},
        {"Do you hear that? It turns!", "The tree on the isle has opened. You would need the wind to get there.", "Something bit my wheel."},
        {"It turns, it turns. I had forgotten how little I sleep when it does."},
    },
};

}  // namespace

void Rules::step_people(double dt) {
    int number = 0;
    for (Person& one : people) {
        // Finish a walk begun by day. A turn at night can wait until morning.
        if (is_night()) one.wait = 0;
        else if (one.is_east != wind.lee_is_east && wind.phase != Wind::kLull) {
            one.wait += dt;
            if (one.wait > 0.6 + number * 0.7) one.is_east = wind.lee_is_east, one.wait = 0, one.walks = true;
        }
        number++;
        if (!one.walks) continue;
        const Point& at = one.is_east != one.seat ? one.east : one.west;  // Who sits at the fire sits on its other side.
        if (walk_to(one, at.x, at.y, 48, dt, kOnFoot, 5) >= 4 && (one.long_way += dt) <= 14) continue;
        one.walks = false, one.long_way = 0, one.dir = kPi / 2;
        remark("The other door. Here, too, everybody takes the other door.", true);
    }
    if (dog.there) {
        dog.t += dt;
        dog.nose = std::any_of(puffs.begin(), puffs.end(), [&](const Puff& puff) { return length(puff.x - dog.x, puff.y - dog.y) < puff.r + 9; });
        if (dog.state == Dog::kLies) {
            if (dog.nose) {  // It knows this smell, but only when the wind brings it.
                dog.state = Dog::kComes, dog.t = 0;
                tell(Event::kBark, dog.x, dog.y);
                for (size_t i = 0; i < people.size(); i++) {
                    if (people[i].kind == Person::kTjark && !dog.knows) say(static_cast<int>(i), "He never gets up. He only knew one smell like that.");
                }
                dog.knows++;
            }
        } else if (dog.state == Dog::kComes) {
            if (length(hero.x - dog.x, hero.y - dog.y) > 26) walk_to(dog, hero.x, hero.y, 88, dt, kOnFoot, 4);
            if (dog.t > 16 || length(dog.x - dog.home.x, dog.y - dog.home.y) > 230) dog.state = Dog::kGoes, dog.t = 0;
        } else if (walk_to(dog, dog.home.x, dog.home.y, 52, dt, kOnFoot, 4) < 5 || dog.t > 14) {
            dog.state = Dog::kLies, dog.t = 0;
        }
    }
    for (Sheep& one : sheep) {
        // They flee the flame, but let the wind pick a side. The fire can follow.
        Point flame;
        if (one.bolt <= 0 && !burning.empty() && nearest_fire(one.x, one.y, 52, flame)) {
            const Point way = wind_at(one.x, one.y);
            const double a = std::atan2(one.y - flame.y + way.y * 0.6, one.x - flame.x + way.x * 0.6);
            one.to = {one.x + 120 * std::cos(a), one.y + 120 * std::sin(a)};
            one.bolt = 1.2;
            one.goes = true;
        }
        if (one.bolt > 0) {
            walk_to(one, one.to.x, one.to.y, 100, dt, kOnFoot, 5);
            one.bolt = std::max(0.0, one.bolt - dt);
            if (!one.bolt) one.goes = false, one.t = 1;
            continue;
        }
        one.t -= dt;
        if (one.t < 0) {
            one.t = 3 + dice.roll() * 6;
            one.goes = dice.roll() >= 0.5;
            if (one.goes) {
                one.to.x = one.home.x + (dice.roll() - 0.5) * 110;
                one.to.y = one.home.y + (dice.roll() - 0.5) * 70;
            }
        }
        if (one.goes && walk_to(one, one.to.x, one.to.y, 17, dt, kOnFoot, 5) < 4) one.goes = false;
    }
}

void Rules::talk(Person& person) {
    const int stage = old_rests() ? 2 : awake ? 1 : 0;
    if (person.stage != stage) person.stage = stage, person.talks = 0;
    const auto& lines = kLines[person.kind][stage];
    int many = 0;
    while (many < kMostLines && lines[many]) many++;
    person.dir = std::atan2(hero.y - person.y, hero.x - person.x);
    if (many) say(static_cast<int>(&person - people.data()), lines[person.talks++ % many]);
}

}  // namespace reclaim
