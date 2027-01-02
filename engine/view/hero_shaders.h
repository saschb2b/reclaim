// The shaders that draw a hero of our own (hero_figure.h): his body with bones, twice, and what a figure's cell gets out of that.
#pragma once

namespace beyond {

// Each corner hangs on up to three bones (hero_body.h says how its colour tells which). Each bone is a dual quaternion, and what lies between bones goes around their joint (HeroBody::turns).
constexpr const char* kHeroVertex = R"(
attribute vec3 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;
uniform mat4 gm_Matrices[5];
uniform vec4 Bones[92];
uniform vec4 Right, Up, Eye;  // Of the picture. Up in w: how much taller it is than he. Eye in w: 1 / how far something may be from his middle
uniform vec4 Grows[3];        // What hangs on one of three bones may be larger: around this place, and by so much.
uniform vec3 Grown;           // Those bones
varying vec2 on;
#ifdef GROUND
varying float over_ground;
varying vec3 rests;
#endif
#ifdef SLOPES
varying vec3 across, above, towards;
vec3 back(vec3 way, vec4 turn) { return way + 2.0 * cross(turn.xyz, cross(turn.xyz, way) - turn.w * way); }
#endif
void main() {
    vec4 hung = floor(in_Colour * 255.0 + 0.5), high = floor(hung / vec4(64.0, 64.0, 128.0, 128.0));
    hung -= high * vec4(64.0, 64.0, 128.0, 128.0);
    ivec3 bone = ivec3(vec3(hung.xy, dot(high, vec4(1.0, 4.0, 16.0, 32.0))) * 2.0 + 0.5);
    vec3 much = vec3(127.0 - hung.z - hung.w, hung.zw);
    vec4 turn = Bones[bone.x] * much.x + Bones[bone.y] * much.y + Bones[bone.z] * much.z;
    vec4 way = Bones[bone.x + 1] * much.x + Bones[bone.y + 1] * much.y + Bones[bone.z + 1] * much.z;
    float size = inversesqrt(dot(turn, turn));
    turn *= size;
    way *= size;
    vec3 larger = vec3(lessThan(abs(hung.xxx - Grown), vec3(0.5))) * vec3(Grows[0].w, Grows[1].w, Grows[2].w);
    vec3 at = in_Position + (in_Position - Grows[0].xyz) * larger.x + (in_Position - Grows[1].xyz) * larger.y + (in_Position - Grows[2].xyz) * larger.z;
    vec3 there = at + 2.0 * (cross(turn.xyz, cross(turn.xyz, at) + turn.w * at + way.xyz) + turn.w * way.xyz - way.w * turn.xyz);
    gl_Position = gm_Matrices[4] * vec4(dot(there, Right.xyz), -dot(there, Up.xyz) * Up.w, 0.0, 1.0);
    gl_Position.z = -dot(there, Eye.xyz) * Eye.w * gl_Position.w;
    on = in_TextureCoord;
#ifdef GROUND
    over_ground = there.y;
    rests = in_Position;
#endif
#ifdef SLOPES
    across = back(Right.xyz, turn);
    above = back(Up.xyz, turn);
    towards = back(Eye.xyz, turn);
#endif
}
)";

// His colours, with how open each place is in alpha. Or the way of his surface across and down the picture, whether he covers this pixel, and what it is made
// of. In the file that way has z up, and he looks to the front.
constexpr const char* kHeroFragment = R"(
varying vec2 on;
uniform sampler2D gm_BaseTexture;
#ifdef GROUND
varying float over_ground;
varying vec3 rests;
uniform float Ground;  // Below this he is in the ground.
uniform vec4 Gaps[3];  // Here a piece is missing: around this place at rest, and so far. Behind the last of them all are 0.
// How far it is to the torn edge of one. Below 0 nothing is there.
float to_gap() {
    float least = 9.0;
    for (int i = 0; i < 3; i++) {
        if (Gaps[i].w <= 0.0) break;
        vec3 way = rests - Gaps[i].xyz;
        least = min(least, length(way) - Gaps[i].w * (1.0 + 0.16 * sin(way.x * 2.3 + way.y * 1.7) + 0.13 * sin(way.z * 2.9 - way.x * 1.3)));
    }
    return least;
}
#ifndef SLOPES
uniform vec4 Earth;    // How much dry earth is on each third of it, and how far these have come apart
vec3 under_earth(vec3 own) {
    float round = atan(rests.x, rests.z) / 2.0944 + 1.06 + 0.16 * (abs(fract(rests.y * 0.42) * 2.0 - 1.0) - 0.5) + 0.05 * sin(rests.y * 5.3 + 1.0), part = fract(round);
    float much = round < 0.0 || round >= 2.0 ? Earth.z : round < 1.0 ? Earth.x : Earth.y, light = dot(own, vec3(0.34));
    if (own.b > own.r + 0.06) return own;  // water
    // What is deep stays dark, and what is green keeps a little of that.
    vec3 earth = vec3(0.541, 0.518, 0.490) * (0.52 + 0.46 * light);
    own = mix(own, earth, much * mix(0.3, 0.88, smoothstep(0.16, 0.26, light)) * (own.g > own.r ? 0.8 : 1.0));
    float to_crack = min(part, 1.0 - part) * 2.0944 * length(rests.xz);
    return to_crack < 0.24 * Earth.w ? own * (1.0 - 0.72 * much) : own;
}
#endif
#endif
#ifdef SLOPES
varying vec3 across, above, towards;
void main() {
#ifdef GROUND
    if (over_ground < Ground || to_gap() < 0.0) discard;
#endif
    vec4 shape = texture2D(gm_BaseTexture, on);
    vec3 way = vec3(shape.r, shape.b, 1.0 - shape.g) * 2.0 - 1.0, seen = vec3(dot(across, way), dot(above, way), dot(towards, way));
    seen /= max(length(seen), 0.01);
    seen *= seen.z < -0.15 ? -1.0 : 1.0;  // cloth has two sides
    gl_FragColor = vec4(seen.x * 0.5 + 0.5, 0.5 - seen.y * 0.5, 1.0, shape.a);
}
#else
void main() {
#ifdef GROUND
    float gap = to_gap();
    if (over_ground < Ground || gap < 0.0) discard;
#endif
    gl_FragColor = texture2D(gm_BaseTexture, on);
#ifdef GROUND
    if (gap < 1.1) gl_FragColor.rgb = vec3(0.64, 0.60, 0.50);  // Torn earth is pale.
    if (Earth.x + Earth.y + Earth.z > 0.0) gl_FragColor.rgb = under_earth(gl_FragColor.rgb);
#endif
}
#endif
)";

// Into the cell. His body is drawn with hard edges, so each point here is a soft middle of itself and the four beside it, and where he ends he goes over into what is behind him. What
// lies in a fold or under something has less light. That goes over softly, too, and keeps some of its colour, because light there comes from cloth and skin.
constexpr const char* kHeroPaintFragment = R"(
varying vec2 place;
varying vec4 tint;
uniform sampler2D gm_BaseTexture;
uniform sampler2D Slopes;
uniform sampler2D Depths;
uniform vec2 Point;       // one point of these pictures
uniform vec2 Near;        // so far around something it takes light from what is behind it
uniform float Step;       // and so much nearer it has to be
uniform float Flash;      // 1 in a picture in which lightning goes through him: light lines on a dark body
vec2 around(int i) { return i == 0 ? vec2(0.0) : i == 1 ? vec2(1.0, 0.0) : i == 2 ? vec2(-1.0, 0.0) : i == 3 ? vec2(0.0, 1.0) : vec2(0.0, -1.0); }
float far_at(vec2 aside) { return texture2D(Depths, place + aside).r; }
// How much of what is around this place stands before it
float behind_others() {
    float here = far_at(vec2(0.0)), much = 0.0;
    for (int i = 0; i < 5; i++) {
        float turn = float(i) * 2.513 + 0.39, wide = 0.5 + 0.12 * float(i);
        much += smoothstep(0.5 * Step, 3.0 * Step, here - far_at(vec2(cos(turn), sin(turn)) * wide * Near));
    }
    return much * 0.2;
}
// How much of the light from above something else of him takes: a hat from a face, and its crown from its brim. The further away that is the softer it gets.
float in_shade() {
    const vec3 kFrom = vec3(-0.42, -0.72, 0.55);  // across and down the picture, and towards the eye
    const float kPixel = 1.0 / 128.0;             // one of the game, as a part of the depth
    float here = far_at(vec2(0.0)), most = 0.0;
    for (int i = 0; i < 6; i++) {
        float way = 0.7 + 0.7 * float(i) + 0.27 * float(i * i);
        float over = (here - far_at(kFrom.xy * way * Near * 0.91)) / kPixel - kFrom.z * way;
        most = max(most, smoothstep(0.35, 1.0 + 0.30 * way, over) * (1.0 - way * 0.065));
    }
    return most;
}
vec3 less_open(vec3 colour, float open) {
    vec3 first = 2.04 * colour - 0.33, second = 0.64 - 4.80 * colour, third = 2.76 * colour + 0.69;
    return max(vec3(open), ((open * first + second) * open + third) * open);
}
void main() {
    vec3 colour = vec3(0.0);
    float there = 0.0, open = 0.0, lit = 0.0, much[5];
    for (int i = 0; i < 5; i++) {
        vec4 slope = texture2D(Slopes, place + around(i) * Point);
        much[i] = (i == 0 ? 0.5556 : 0.1111) * step(0.5, slope.b);
        there += much[i];
        lit += step(0.92, slope.a) * much[i];
    }
    if (there <= 0.0) {
        gl_FragColor = vec4(0.0);  // Most of a cell is empty, and that has to cost next to nothing.
        return;
    }
    for (int i = 0; i < 5; i++) {
        vec4 here = texture2D(gm_BaseTexture, place + around(i) * Point);
        colour += here.rgb * much[i];
        open += here.a * much[i];
    }
    colour /= there;
    // A plumage or a cloth is open as a whole. What one feather takes from the next is only a little of that.
    float wide_open = open / there, count = 1.0;
    for (int i = 1; i < 5; i++) {
        vec2 at = place + around(i) * 1.8 * Near;
        float is_there = step(0.5, texture2D(Slopes, at).b);
        wide_open += texture2D(gm_BaseTexture, at).a * is_there, count += is_there;
    }
    open = mix(open, wide_open / count * there, 0.75);
    float others = behind_others();
    open = mix(0.16, 1.0, smoothstep(0.02, 0.50, open / there)) * (1.0 - 0.50 * others) * (1.0 - 0.40 * in_shade());
    colour *= mix(less_open(colour, open), vec3(1.0), lit / there);
    if (Flash > 0.5) colour = mix(vec3(0.10, 0.09, 0.26) + 0.16 * dot(colour, vec3(0.3, 0.6, 0.1)), vec3(1.0, 0.93, 0.55), smoothstep(0.1, 0.4, max(others, 1.0 - there)));
    there = clamp(1.7 * there - 0.35, 0.0, 1.0);  // He ends within one point of the picture.
    gl_FragColor = vec4(colour * there, there);
}
)";

constexpr const char* kHeroShapeFragment = R"(
varying vec2 place;
varying vec4 tint;
uniform sampler2D gm_BaseTexture;
uniform sampler2D Slopes;
uniform vec2 Point;
uniform vec2 Near;
vec2 around(int i) { return i == 0 ? vec2(0.0) : i == 1 ? vec2(1.0, 0.0) : i == 2 ? vec2(-1.0, 0.0) : i == 3 ? vec2(0.0, 1.0) : vec2(0.0, -1.0); }
vec3 way_of(vec2 slope) {
    slope = slope * 2.0 - 1.0;
    return vec3(slope, sqrt(max(1.0 - dot(slope, slope), 0.0)));
}
void main() {
    vec4 all = vec4(0.0);
    float there = 0.0;
    for (int i = 0; i < 5; i++) {
        vec4 slope = texture2D(Slopes, place + around(i) * Point);
        float weight = (i == 0 ? 1.0 : 0.2) * step(0.5, slope.b);
        there += weight;
        all += slope * weight;
    }
    if (there <= 0.0) {
        gl_FragColor = vec4(0.5, 0.5, 1.0, 0.0);
        return;
    }
    all /= there;
    // What lies close together shares its light, so no crease is hard. Further away it would put small copies of every edge onto his skin.
    vec3 way = way_of(all.rg) * 4.0;
    float open = texture2D(gm_BaseTexture, place).a, count = 1.0;
    if (there < 0.9) open = count = 0.0;  // Here is only the edge of him.
    for (int i = 0; i < 5; i++) {
        float turn = float(i) * 2.513, far = 0.12 + 0.08 * float(i);
        vec2 at = place + vec2(cos(turn), sin(turn)) * far * Near;
        vec4 slope = texture2D(Slopes, at);
        float is_there = step(0.5, slope.b);
        way += way_of(slope.rg) * is_there;
        open += texture2D(gm_BaseTexture, at).a * is_there, count += is_there;
    }
    gl_FragColor = vec4(normalize(way).xy * 0.5 + 0.5, min(open / max(count, 1.0) * 1.25, 1.0), all.a);
}
)";

// In the flat picture: the colour that most of sixteen samples have
constexpr const char* kHeroPixelsFragment = R"(
varying vec2 place;
varying vec4 tint;
uniform sampler2D gm_BaseTexture;
uniform sampler2D Slopes;
uniform float Sample;     // from one to the next
uniform float Flash;
uniform vec4 Eyes[2];     // the upper left pixel of each, to which side its white is, and whether it is to be seen: 1 open, 2 shut
void main() {
    vec3 seen[16];
    float there = 0.0;
    for (int i = 0; i < 16; i++) {
        float row = floor(float(i) * 0.25);
        vec2 at = place + Sample * (vec2(float(i) - 4.0 * row, row) - 1.5);
        vec4 slope = texture2D(Slopes, at), here = texture2D(gm_BaseTexture, at);
        float much = slope.a > 0.92 ? 1.0 : here.a < 0.20 ? 0.44 : here.a < 0.42 ? 0.76 : 1.0;
        vec3 colour = here.rgb * much * (much < 1.0 ? vec3(0.95, 0.96, 1.05) : vec3(1.0));
        if (Flash > 0.5) colour = vec3(0.10, 0.09, 0.26) + 0.3 * dot(colour, vec3(0.3, 0.6, 0.1));
        seen[i] = slope.b < 0.5 ? vec3(-9.0) : floor(colour * 31.0 + 0.5) / 31.0;
        there += step(0.5, slope.b);
    }
    vec3 best = vec3(0.0);
    float most = 0.0;
    for (int i = 0; i < 16; i++) {
        float same = 0.0;
        for (int k = 0; k < 16; k++) {
            vec3 apart = seen[i] - seen[k];
            same += step(dot(apart, apart), 0.01);
        }
        if (seen[i].r >= 0.0 && same > most) {
            most = same;
            best = seen[i];
        }
    }
    // The pupil, two pixels high, and beside it the white
    vec2 pixel = floor(place / (4.0 * Sample));
    for (int i = 0; i < 2; i++) {
        vec2 at = (pixel - Eyes[i].xy) * vec2(Eyes[i].z, 1.0);
        if (Eyes[i].w < 0.5 || at.x < -0.5 || at.x > 1.5 || at.y < -0.5 || at.y > 1.5) continue;
        if (Eyes[i].w > 1.5 && at.y < 0.5) continue;
        best = at.x < 0.5 || Eyes[i].w > 1.5 ? vec3(0.09, 0.06, 0.10) : vec3(0.93, 0.88, 0.80);
    }
    gl_FragColor = there < 7.5 ? vec4(0.0) : vec4(best, 1.0);
}
)";

constexpr const char* kHeroBorderFragment = R"(
varying vec2 place;
varying vec4 tint;
uniform sampler2D gm_BaseTexture;
uniform float Pixel;
uniform float Flash;
float there(vec2 aside) { return texture2D(gm_BaseTexture, place + aside).a; }
void main() {
    vec4 here = texture2D(gm_BaseTexture, place);
    float beside = max(max(there(vec2(Pixel, 0.0)), there(vec2(-Pixel, 0.0))), max(there(vec2(0.0, Pixel)), there(vec2(0.0, -Pixel))));
    gl_FragColor = here.a > 0.5 ? here : beside > 0.5 ? vec4(mix(vec3(0.09, 0.07, 0.10), vec3(1.0, 0.93, 0.55), Flash), 1.0) : vec4(0.0);
}
)";

}  // namespace beyond
