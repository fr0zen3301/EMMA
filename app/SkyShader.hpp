#pragma once

// The GPU program that draws the background sky: each pixel's direction, in Galactic
// coordinates, looks up textures/sky.jpg. The ray tracer reads the same map the same way, in
// BlackHoleShader.hpp. Written for GLSL 1.10, the version SFML uses.
// Theory: personal/real-sky-draft.md
inline constexpr const char* SKY_SHADER = R"(
uniform vec2 uCenter;       // the middle of the view, in window pixels from the bottom left
uniform float uFocal;       // focal length, in pixels
uniform vec3 uRight;        // the camera's axes, in Galactic coordinates
uniform vec3 uUp;
uniform vec3 uForward;
uniform sampler2D uSky;     // the sky map
uniform float uBrightness;  // 1 = as converted, 0 = off

const float PI = 3.14159265;

// Where a direction (Galactic, unit length) falls on the sky map. Longitude runs from -180 on
// the left edge to +180 on the right and wraps there, so u jumps at the edge. Two versions of
// u, jumping in different places, and taking whichever changes less from one pixel to the next,
// stops the jump from picking the map's smallest copy and drawing a line down the sky
vec2 skyUV(vec3 d) {
    float u1 = atan(d.y, d.x) / (2.0 * PI) + 0.5;  // 0 to 1, jumps at l = 180
    float u2 = fract(u1 + 0.5) - 0.5;             // -0.5 to 0.5, jumps at l = 0
    float u = fwidth(u1) <= fwidth(u2) + 0.000001 ? u1 : u2;
    return vec2(u, 0.5 - asin(clamp(d.z, -1.0, 1.0)) / PI);
}

void main() {
    vec2 q = gl_FragCoord.xy - uCenter;
    vec3 d = normalize(uForward * uFocal + uRight * q.x + uUp * q.y);
    gl_FragColor = vec4(texture2D(uSky, skyUV(d)).rgb * uBrightness, 1.0);
}
)";
