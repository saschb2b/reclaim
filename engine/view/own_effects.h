// The effects (effects.h) for whoever has none of the game's objects: a land of our own says itself what happens where, and gets the same sparks, dust, flames and
// splashes. Everything here is called between Effects::begin and Effects::end.
//
// Places are those of the room, and z is over the upper floor. Lengths are pixels, times are steps.
#pragma once

#include "view/effects.h"
#include "view/fire_line.h"

namespace beyond {

class OwnEffects {
public:
    explicit OwnEffects(Effects& effects) : of_(effects) {}

    int passed() const { return of_.passed_; }
    int64_t now() const { return of_.steps_; }
    bool every(int steps, int from = 0) const { return of_.passed_ > 0 && (of_.steps_ + from) % steps < of_.passed_; }
    int many(float count) const { return of_.many(count); }  // so many of them in this quality
    float chance() { return of_.chance(); }
    float between(float least, float most) { return of_.between(least, most); }
    float around(float middle, float far) { return of_.around(middle, far); }

    double floor_at(double x, double y) const;  // how high what is solid is there
    bool is_water(double x, double y) const { return of_.is_water(x, y); }
    Particle at(double x, double y, double up = 0, double row = 0) const;  // so high over the floor there. `row`: Particle::Depth

    void add(const Particle& particle, float matters = 1) { of_.add(particle, matters); }
    void show(const Particle& particle) { of_.show(particle); }  // only in this picture

    void sparks(const Particle& from, int count, float speed, const Colour& colour) { of_.add_sparks(from, count, speed, colour); }
    void flash(const Particle& from, float size, int life, const Colour& colour, float strength = 1) { of_.add_flash(from, size, life, colour, strength); }
    void stir_up(const Particle& from, int count, float far, float size, float strength) { of_.stir_up(from, count, far, size, strength); }  // dust, or drops
    void roll_dust(const Particle& from, double way, float far, float size, float strength) { of_.roll_dust(from, static_cast<float>(way), far, size, of_.dust_of(from), strength); }
    void crumbs(const Particle& from, int count, float speed, float rise, float size) { of_.add_chips(from, count, speed, rise, size, of_.crumbs_of(from)); }
    void chips(const Particle& from, int count, float speed, float rise, float size, const Colour& colour) { of_.add_chips(from, count, speed, rise, size, colour); }
    void leaf(const Particle& from, float size, const Colour& colour, bool is_twig = false) { of_.add_leaf(from, size, colour, is_twig ? Effects::Leaf::kTwig : Effects::Leaf::kWhole); }
    void petal(const Particle& from, float size, const Colour& colour) { of_.add_leaf(from, size, colour, Effects::Leaf::kPetal); }
    void motes(const Particle& from, int count, float far, const Colour& colour) { of_.add_motes(from, count, far, colour); }

    // `own` tells one from the others, and `much` is how strongly it burns, from 0 to 1
    void flames(const Particle& foot, float size, const Colour& colour, float much, int own) { of_.show_flames(foot, size, colour, much, own); }
    void fire(const FireLine& line) { add_fire(line, of_.pieces_); }  // many of them that are one
    void ember(const Particle& from, const Colour& colour, float up) { of_.add_ember(from, colour, up); }
    void smoke(const Particle& from, float size, const Colour& colour, float strength) { of_.add_smoke(from, size, colour, strength); }
    void glow(const Particle& at, float size, const Colour& colour, float strength) { of_.show_light(at, size, colour, strength); }
    void pool(const Particle& at, float size, const Colour& colour, float strength) { of_.show_pool(at, size, colour, strength); }
    void lamp(int own, const Particle& at, float reach, const Colour& colour, float weight);  // as long as somebody says so
    void lamp_for(const Particle& from, float reach, const Colour& colour, int life, float up = 10) { of_.add_lamp(from, reach, colour, life, up); }

    void splash(const Particle& place, float size) { of_.splash(place, size); }
    void drops(const Particle& from, int count, float far, float high) { of_.add_drops(from, count, far, high, of_.water_of(from)); }
    void wave(const Particle& from, float size, int life, float strength, int later = 0) { of_.add_wave(from, size, life, of_.water_of(from), strength, later); }
    void foam(const Particle& from, int count, float far, float size, float strength) { of_.add_foam(from, count, far, size, strength); }

    Band& band(int own) { return of_.bands_.find(own, Particle::Depth{}); }
    void stir(const Stir& stir) { of_.stirs_.push_back(stir); }

private:
    Effects& of_;
};

}  // namespace beyond
