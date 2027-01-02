// Wet earth, and the prints of feet in it.
#pragma once

namespace beyond {

// Between the puddles the ground lies in soft lumps, each of which shines on one side. Around a puddle it is smooth and dark. `deep` is how much
// water has collected at a place (kRings).
constexpr const char* kMud = R"(
void lay_mud(float deep, float bare, inout vec3 colour, inout vec2 slope, inout float gloss, inout float sharpness) {
    vec4 lump = noise(world.xy / vec2(84.0, 66.0));
    float rim = smoothstep(0.480, 0.560, deep) * bare;
    colour *= 1.0 + bare * (lump.r - 0.5) * 0.34 - 0.20 * rim;
    slope = slope * (1.0 - 0.6 * rim) + (lump.rg - 0.5) * (1.10 * bare - 0.4 * rim);
    gloss = gloss * mix(1.0, 0.55 + 0.75 * lump.b, bare) + 0.20 * rim;
    sharpness = mix(sharpness, 0.52, bare);
}
)";

// A thread of water (rills.h) in its furrow. It shows the sky like the puddles, and small waves hurry along it.
constexpr const char* kRillVertex = R"(
attribute vec3 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;
uniform mat4 gm_Matrices[5];
varying vec3 world;
varying vec4 rill;      // from one edge to the other from -1 to 1, along it in pixels, 0 at both ends, and a number of its own
varying vec3 light;
void main() {
    gl_Position = gm_Matrices[4] * vec4(in_Position, 1.0);
    world = in_Position;
    rill = vec4(in_TextureCoord, in_Colour.rg);
    vec3 sum = dull_light(in_Position, vec3(0.0, 0.0, 1.0), 1.0, 0.7 * moonlight(in_Position.xy), 0.2);
    light = limited(max(sum, vec3(0.80, 0.92, 1.05) * Night.y));
}
)";
constexpr const char* kRillFragment = R"(
varying vec4 rill;
varying vec3 light;
uniform float Time;
uniform float Runs;     // how much water it has
uniform vec3 EyeAt;
void main() {
    if (InPools > 0.0) {
        // The banks stay put. Two little crests travel down the thread at different speeds.
        float along = rill.y, seed = rill.w * 40.0, across = abs(rill.x);
        float bend = sin(along * 0.43 + seed), tip = smoothstep(0.0, 0.68, rill.z);
        float wide = (0.24 + 0.06 * bend) * tip * (0.35 + 0.65 * Runs);
        float edge = 1.0 - smoothstep(wide * 0.34, wide + 0.08, across);
        float water = edge * tip, bank = (1.0 - smoothstep(wide, wide + 0.22, across)) * tip * 0.35;
        float wave = 0.65 * sin(along * 0.95 - Time * 0.10 + seed) + 0.35 * sin(along * 1.48 - Time * 0.19);
        vec2 slope = vec2(rill.x * 0.24, wave * 0.11);
        vec3 view = normalize(world - EyeAt);
        vec3 sky = pool_sky(view, normalize(vec3(slope, 1.0)), slope, Time);
        vec3 colour = sky * (0.93 + 0.23 * wave) + Horizon.rgb * (InPools * (0.15 + 0.44 * (1.0 - edge) + 0.38 * smoothstep(0.52, 1.0, wave)));
        // As in the puddle the sky adds light to the mud. The water hides only half the ground under it.
        vec4 thread = shown(shoulder(colour), water);
        thread.a = mix(bank, 0.5, water);
        gl_FragColor = thread * smoothstep(0.0, 0.4, Runs);
        return;
    }
    vec2 since = fract(rill.y / vec2(13.0, 31.0) - Time * vec2(0.021, 0.0110) + rill.w * vec2(3.0, 7.0));
    float waves = since.x * since.x * since.x * (1.0 - since.x) * 6.0 + since.y * since.y * since.y * since.y * (1.0 - since.y) * 7.0;
    float wide = (0.26 + 0.08 * sin(rill.y * 0.41 + rill.w * 40.0) + 0.05 * waves) * (0.35 + 0.65 * Runs), far = abs(rill.x);
    // Its ends lie in puddles, which have no furrow, and are lost in what those show.
    float water = (1.0 - smoothstep(wide * 0.6, wide, far)) * smoothstep(0.1, 0.6, rill.z) * 0.85, bank = smoothstep(1.0, 0.3, far) * smoothstep(0.4, 0.8, rill.z) * 0.42;
    vec3 colour = mix(vec3(0.08, 0.12, 0.15), vec3(0.34, 0.48, 0.56), min(0.25 + waves, 1.3)) * light;
    gl_FragColor = (shown(shoulder(colour), water) + vec4(0.0, 0.0, 0.0, bank * (1.0 - water))) * smoothstep(0.0, 0.4, Runs);
}
)";

// The print of a foot (prints.h) on the canvas of the slopes: a sole and a heel that lie deeper, with some mud pressed up around them. What it
// takes away from alpha is how wet it is there, and the more water is in it, the further from its middle that is a puddle.
constexpr const char* kPrintVertex = R"(
attribute vec3 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;
uniform mat4 gm_Matrices[5];
varying vec4 foot;      // across the foot and along it from its middle, in pixels, how deep it is, and how much of it is full
varying vec2 along;     // the way it points
void main() {
    gl_Position = gm_Matrices[4] * vec4(in_Position.xy, 0.0, 1.0);
    foot = vec4(in_TextureCoord, in_Colour.rg);
    along = in_Colour.ba * 2.0 - 1.0;
}
)";
constexpr const char* kPrintFragment = R"(
varying vec4 foot;
varying vec2 along;
uniform float Soft;     // how wide its edge is for an eye that is close to it. Without that it is where one point ends
uniform float Old;      // 1: a Dent. What is below one half in its blue says so
uniform float Round;    // and 1 if that is no foot
void main() {
    vec2 sole = (foot.xy - vec2(0.0, 1.4)) / vec2(1.8, 2.9), heel = (foot.xy + vec2(0.0, 3.1)) / vec2(1.45, 1.35);
    vec2 out_of = dot(sole, sole) < dot(heel, heel) ? sole : heel;
    // Mud that has got hard keeps the shape of a boot: more than twice as long as it is wide, blunt at both ends, and the heel is almost as wide as the ball.
    if (Old > 0.0) out_of = vec2(foot.x / (1.66 - 0.22 * smoothstep(-2.9, -1.4, foot.y) + 0.58 * smoothstep(-1.4, 1.4, foot.y)), foot.y * abs(foot.y) / 19.0);
    if (Round > 0.0) out_of = foot.xy;
    float far = length(out_of), wet = 0.80 + 0.36 * (mix(-0.33, 0.50, foot.w) - far * far);
    float steep = far < 1.0 ? -0.85 * far * far : 0.30 * (1.0 - smoothstep(1.1, 1.7, far));
    if (Soft > 0.0) steep = mix(-0.85 * far * far, 0.30 * (1.0 - smoothstep(1.1, 1.7, far)), smoothstep(1.0 - Soft, 1.0 + Soft, far));
    float before = foot.y + 1.3, ridge = 0.0;
    if (Old > 0.0) {
        // Its floor is level and its walls are steep. Before the heel a small ridge of ground has stayed, and by that one knows a boot.
        wet = (1.0 - smoothstep(0.84, 1.08, far)) * (1.0 - 0.92 * (1.0 - Round) * (1.0 - smoothstep(0.18, 0.72, abs(before))));
        ridge = 0.75 * (1.0 - Round) * sign(before) * smoothstep(0.10, 0.40, abs(before)) * (1.0 - smoothstep(0.50, 0.90, abs(before))) * (1.0 - smoothstep(0.70, 0.95, far));
        steep = -0.85 * smoothstep(0.60, 0.90, far) * (1.0 - smoothstep(1.0, 1.25, far));
    }
    vec2 slope = (vec2(-along.y, along.x) * out_of.x + along * out_of.y) * (steep * foot.z / max(far, 0.1)) + along * (ridge * foot.z);
    gl_FragColor = vec4(slope * 0.5 + 0.5, 0.5 - 0.5 * Old * (1.0 - smoothstep(1.5, 1.7, far)), clamp(wet, 0.0, 1.0) * foot.z);
}
)";

}  // namespace beyond
