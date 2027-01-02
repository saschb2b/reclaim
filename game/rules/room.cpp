// Whoever runs past a sleeper gives way. The ground still decides where both can stand.
#include "game/rules/rules.h"

namespace reclaim {

void Rules::make_room() {
    struct Walker {
        Body* body;
        double radius;
        int weight;
        bool by_book = false;
    };
    std::vector<Walker> all;
    all.reserve(2 + wolves.size() + people.size() + sheep.size());
    const bool tucked = hero.roll > 0 && !hero.flies;
    if (dead <= 0) all.push_back({&hero, tucked ? Hero::kTucked : 5.0, 3});
    for (Person& p : people) if (!p.inside) all.push_back({&p, 5, p.walks ? 0 : 2, p.by_book()});
    for (Sheep& s : sheep) all.push_back({&s, 5, 0});  // None of them stands in the way of somebody who walks.
    if (dog.there) all.push_back({&dog, 4, dog.state == Dog::kLies ? 1 : 0});
    for (Beast& w : wolves) if (!w.under) all.push_back({&w, 6, w.hit_stop > 0 || w.rising > 0 ? 3 : w.state == Beast::kSleep ? 2 : 0});

    // Several short passes share a shove down the line at a narrow ford.
    for (int pass = 0; pass < 8; pass++) {
        bool moved = false;
        for (size_t i = 1; i < all.size(); i++) for (size_t j = 0; j < i; j++) {
            const Walker& a = all[i];
            const Walker& b = all[j];
            const double dx = a.body->x - b.body->x, dy = a.body->y - b.body->y;
            // The two readers share a bench. Taper still gets the whole width of the way.
            const double space = a.by_book && b.by_book ? 8 : a.radius + b.radius + (tucked && b.body == &hero ? 0 : 3);
            if (std::abs(dx) >= space || std::abs(dy) >= space) continue;
            const double far = length(dx, dy);
            if (far >= space - 0.01) continue;
            if (b.body == &hero && is_apart(*a.body)) continue;
            const double nx = far > 0 ? dx / far : (i % 2 ? 1.0 : -1.0), ny = far > 0 ? dy / far : 0;
            const auto give = [&](const Walker& one, double amount) {
                if (one.weight == 3 || !amount) return false;
                return go(*one.body, amount * nx, amount * ny, one.radius, kOnFoot);
            };
            const double gap = space - far;
            const double share = a.weight == b.weight ? 0.5 : a.weight < b.weight ? 1 : 0;
            const bool first = give(a, gap * share);
            const bool second = give(b, -gap * (first ? 1 - share : 1));
            if (!second && !first) moved |= give(a, gap);
            moved |= first || second;
        }
        if (!moved) break;
    }
}

}  // namespace reclaim
