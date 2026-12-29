#include "view/own_effects.h"

namespace beyond {

namespace {
constexpr int kFirstLamp = -30000;  // of those that somebody names here: this minus the number (Lamps::add)
}

double OwnEffects::floor_at(double x, double y) const {
    bool low = false;
    return static_cast<double>(Effects::ground(&of_, static_cast<float>(x), static_cast<float>(y), low));
}

Particle OwnEffects::at(double x, double y, double up, double row) const {
    Particle particle;
    particle.x = static_cast<float>(x), particle.y = static_cast<float>(y), particle.z = static_cast<float>(floor_at(x, y) + up);
    particle.depth.row = static_cast<float>(row);
    return particle;
}

void OwnEffects::lamp(int own, const Particle& at, float reach, const Colour& colour, float weight) {
    Effects::Glow glow;
    glow.lamp.x = at.x, glow.lamp.y = at.y, glow.lamp.z = at.z;
    glow.lamp.reach = reach, glow.lamp.colour = colour;
    glow.lamp.casts = true;
    glow.name = kFirstLamp - own, glow.weight = weight;
    of_.steady_.push_back(glow);
}

}  // namespace beyond
