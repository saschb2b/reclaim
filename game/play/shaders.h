// The smooth letters, controller signs and glass hearts from Beyond. See docs/ENGINE.md.
#pragma once

namespace reclaim {

inline constexpr char kVertex[] = R"(precision mediump float;
uniform mat4 ToScreen;
attribute vec3 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;

varying vec2 v_Place;
varying vec4 v_Colour;

void main() {
    gl_Position = ToScreen * vec4(in_Position, 1.0);
    v_Place = in_TextureCoord;
    v_Colour = in_Colour;
})";

inline constexpr char kHeart[] = R"(precision mediump float;
uniform sampler2D gm_BaseTexture;
// A heart of polished glass. Red of the picture is the distance to its edge, green the light on it, blue how much of it lies below.
// The colour is no colour: red says how full it is, green how much it flashes, blue how much it glows.
varying vec2 v_Place;
varying vec4 v_Colour;

uniform float u_Edge;  // pixels of the screen from the smallest to the largest distance

void main() {
    vec3 heart = texture2D(gm_BaseTexture, v_Place).rgb;
    float inside = (heart.r - 0.5) * u_Edge;
    float shape = clamp(inside + 0.5, 0.0, 1.0), rim = 1.0 - smoothstep(0.6, 0.6 + max(u_Edge * 0.07, 1.0), inside);
    float full = clamp((v_Colour.r * 1.04 - heart.b) * 14.0 + 0.5, 0.0, 1.0) * step(0.02, v_Colour.r);
    vec3 empty = mix(vec3(0.10, 0.07, 0.12), vec3(0.62, 0.56, 0.66), rim * 0.75) + heart.g * 0.25;
    vec3 liquid = mix(vec3(0.80, 0.05, 0.10), vec3(1.0, 0.36, 0.34), heart.g) + max(heart.g - 0.62, 0.0) * vec3(0.4, 1.5, 1.5);
    liquid = mix(liquid, vec3(1.0, 0.72, 0.62), rim * 0.55) + v_Colour.b * vec3(0.25, 0.12, 0.08);
    vec3 colour = mix(mix(empty, liquid, full), vec3(1.0), v_Colour.g);
    float opacity = shape * mix(0.72 + 0.28 * rim, 1.0, max(full, v_Colour.g));
    // Dark around it, so that it stands out from snow
    float shade = clamp((heart.r - 0.12) * 2.6, 0.0, 1.0) * 0.6 * (1.0 - opacity);
    float glow = clamp(heart.r * 2.0, 0.0, 1.0);
    glow = glow * glow * v_Colour.b * 0.6 * (1.0 - opacity);
    float all = opacity + max(shade, glow);
    gl_FragColor = vec4((colour * opacity + vec3(1.0, 0.25, 0.2) * glow) / max(all, 0.001), all * v_Colour.a);
})";

inline constexpr char kLetter[] = R"(precision mediump float;
uniform sampler2D gm_BaseTexture;
// Headings. The picture holds the distance to the edge of a letter, 0.5 lies on it, so it is sharp at every size.
// Text in (nearly) black is the soft shade.
varying vec2 v_Place;
varying vec4 v_Colour;

uniform vec2 u_Edge;  // pixels of the screen from the smallest to the largest distance, how much bolder in pixels

void main() {
    float distance = texture2D(gm_BaseTexture, v_Place).r;
    float letter = clamp((distance - 0.5) * u_Edge.x + 0.5 + u_Edge.y, 0.0, 1.0);
    // Keep the shade against the stroke, even when the words lie on sunlit grass.
    float shade = smoothstep(0.0, 0.42, distance);
    bool dark = v_Colour.r + v_Colour.g + v_Colour.b < 0.15;
    gl_FragColor = vec4(v_Colour.rgb, v_Colour.a * (dark ? shade : letter));
})";

inline constexpr char kGlyph[] = R"(precision mediump float;
uniform sampler2D gm_BaseTexture;
// A large picture drawn small: the mean of all of its pixels that lie in a pixel of the screen.
varying vec2 v_Place;
varying vec4 v_Colour;

uniform vec2 u_Step;  // a quarter of a pixel of the screen, in the texture

void main() {
    vec4 sum = vec4(0.0);
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            vec4 one = texture2D(gm_BaseTexture, v_Place + (vec2(float(x), float(y)) - 1.5) * u_Step);
            sum += vec4(one.rgb * one.a, one.a);
        }
    }
    gl_FragColor = vec4(sum.rgb / max(sum.a, 0.001), sum.a / 16.0) * v_Colour;
})";

inline constexpr char kBlur[] = R"(precision mediump float;
uniform sampler2D gm_BaseTexture;
// One of the passes that make a soft copy of a picture.
varying vec2 v_Place;
varying vec4 v_Colour;

uniform vec2 u_Step;  // between two of the places that it reads

void main() {
    vec3 sum = texture2D(gm_BaseTexture, v_Place).rgb * 0.227;
    sum += (texture2D(gm_BaseTexture, v_Place + u_Step * 1.385).rgb + texture2D(gm_BaseTexture, v_Place - u_Step * 1.385).rgb) * 0.316;
    sum += (texture2D(gm_BaseTexture, v_Place + u_Step * 3.231).rgb + texture2D(gm_BaseTexture, v_Place - u_Step * 3.231).rgb) * 0.0705;
    gl_FragColor = vec4(sum, 1.0) * v_Colour;
})";

}  // namespace reclaim
