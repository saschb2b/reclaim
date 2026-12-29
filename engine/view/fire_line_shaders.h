// The shader of fire that stands along a line (fire_line.h). It is one sheet: the tongues in it run into each other, and what burns streams up through all of them.
// Its tones and the way it rises are those of every other fire (fire_shaders.h).
#pragma once

namespace beyond {

// u is where a corner is along the line, and v how high it is over the foot of the fire, both in pixels of the game. Its colour says how high the fire is there, in
// parts of 64 pixels, how hot it is, which line it belongs to, and how whole it is.
constexpr const char* kFireLineVertex = R"(
attribute vec2 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;
uniform mat4 gm_Matrices[5];
uniform float Time;
varying vec2 at;
varying vec4 how;
varying vec4 flow;      // where in the noise its three sizes are now
void main() {
    gl_Position = gm_Matrices[4] * vec4(in_Position, 0.0, 1.0);
    at = in_TextureCoord;
    how = in_Colour;
    flow = fract(vec4(how.b * 7.3 + Time * 0.0006, how.b * 3.1 - Time * 0.0052, how.b * 5.7, how.b * 2.3 - Time * 0.0125));
}
)";

// The noise begins again after 512 pixels, so whoever counts u may begin again there, too.
constexpr const char* kFireLineFragment = R"(
varying vec2 at;
varying vec4 how;
varying vec4 flow;
void main() {
    // Broad tongues, some higher than others, that wander along the line
    float place = at.x / 512.0, high = max(how.r * 64.0, 0.5);
    float crest = texture2D(Noise, vec2(place * 9.0 + flow.x, flow.z)).r * 0.6 + texture2D(Noise, vec2(place * 21.0 - flow.x, flow.z + 0.4)).g * 0.4;
    float tall = high * mix(0.50, 1.22, smoothstep(0.34, 0.66, crest)), up = max(at.y - 2.2 * (1.0 - crest), 0.0) / tall, way = risen(up);
    vec4 large = texture2D(Noise, vec2(place * 7.0, way * 0.13) + flow.xy);
    float aside = up * (large.r - 0.5) * 0.9 * high;
    vec4 small = texture2D(Noise, vec2((at.x - aside) / 512.0 * 17.0, way * 0.27) + flow.zw);
    float above = max(up - 0.75, 0.0);
    float calm = 1.0 - 1.02 * smoothstep(0.02, 1.25, up) - above * (0.30 + 0.40 * above) - 0.16;
    float licks = 1.15 * smoothstep(0.05, 0.75, up) * (small.g - 0.52) + 0.95 * smoothstep(0.05, 0.60, up) * (large.g - 0.52);
    float inside = calm + licks - 1.3 * (1.0 - how.a) * (0.4 + small.b);  // It ends in rags, and not in a line.
    float strokes = smoothstep(0.08, 0.50, up) * smoothstep(0.40, 0.72, small.r);
    // Its foot is hottest where it has just begun to burn. What nearly has burnt is red.
    float heat = min(inside - 0.16 * smoothstep(0.35, 1.10, up), 0.40 - 0.20 * strokes) + max(min(inside, calm) - 0.44 - 0.75 * up - 0.10 * strokes, 0.0) * how.g * smoothstep(0.36, 0.60, 0.5 * small.b + 0.5 * large.b);
    heat *= mix(0.42, 1.0, how.g) * mix(0.35, 1.0, smoothstep(1.5, 9.0, high));  // and what is low has no heart
    float there = smoothstep(0.0, 0.09, inside) * smoothstep(0.0, 0.16 + 4.5 / high, at.y / high + 0.10 * (large.r - 0.5)) * mix(0.74, 1.0, smoothstep(0.05, 0.30, heat));
    gl_FragColor = vec4(burning(heat, vec3(1.0, 0.55, 0.14)), 1.0) * there;
}
)";

}  // namespace beyond
