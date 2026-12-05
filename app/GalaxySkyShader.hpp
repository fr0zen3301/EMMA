#pragma once

// The GPU program that paints the Milky Way as seen from where the camera is. Two ways: into a small sky
// map in the same layout as textures/sky.jpg (uMode 0), which the ray tracer reads, and straight onto
// the screen, one ray per pixel from the camera (uMode 1), sharp enough to see the arms from outside.
// Each ray is followed through the Galaxy in steps sized to it, adding up the light of ESA's face-on
// picture spread above and below the plane (or the model's stars without it) and the nuclear cluster's,
// dimmed by the model's dust. It's galaxymodel::skyLight, step for step, in floats: keep the two in step.
// Written for GLSL 1.10
inline constexpr const char* GALAXY_SKY_SHADER = R"(
uniform int uMode;         // 0: the equirectangular sky map, 1: the screen
uniform vec2 uSize;        // map mode: the map's size, in texels
uniform vec2 uCenter;      // screen mode: the middle of the view, in pixels from the bottom left
uniform float uFocal;      // screen mode: focal length, in pixels
uniform vec3 uRight;       // screen mode: the camera's axes, Galactic
uniform vec3 uUp;
uniform vec3 uForward;
uniform vec3 uFromCenter;  // the camera, from the Galactic center, Galactic, parsecs
uniform float uScale;      // the model's light to the sky map's light, the exposure included
uniform vec4 uNsc;         // the nuclear star cluster: rho0, Re, b, p
uniform float uDustPerGas; // magnitudes of A_V per parsec through gas of 1 Msun/pc^3 (GalaxyModel.hpp)
uniform sampler2D uFace;   // ESA's face-on picture
uniform float uFacePerUnit;  // its light per unit of linear brightness, per pc^2; 0 without the picture
uniform float uFaceAcross; // pc it spans

const float PI = 3.14159265;
// GalaxyModel.hpp's SKY_ constants
const int MAX_STEPS = 1024;
const float CENTER_SHARE = 0.1;
const float MIN_STEP = 1e-4;
const float PLANE_SHARE = 0.25;
const float PLANE_SOFT = 100.0;
const float DUST_PER_STEP = 0.25;
const float MAX_STEP = 2000.0;
const float OUTER_R = 40000.0;
const float OUTER_Z = 15000.0;
const float FAR = 300000.0;
// And its FACE_ ones
const float FACE_DISK_ZD = 300.0;
const float FACE_BULGE_ZD = 500.0;
const float FACE_BULGE_RD = 1000.0;

const vec3 OLD_COLOR = vec3(1.0, 0.82, 0.62);
const vec3 DISK_COLOR = vec3(0.95, 0.93, 1.0);
const vec3 EXTINCTION = vec3(0.751, 1.0, 1.32258);

// McMillan (2017) and Schoedel et al. (2014), as in GalaxyModel.hpp
float bulge(float R, float z) {
    float zq = z / 0.5;
    float m = sqrt(R * R + zq * zq);
    float cut = m / 2100.0;
    return 98.4 / pow(1.0 + m / 75.0, 1.8) * exp(-cut * cut);
}
float disk(float R, float z, float sigma0, float rd, float zd) {
    return sigma0 / (2.0 * zd) * exp(-abs(z) / zd - R / rd);
}
float nsc(float R, float z) {
    float zq = z / 0.71;
    float x = max(sqrt(R * R + zq * zq), 1e-6 * uNsc.y) / uNsc.y;
    return uNsc.x * pow(x, -uNsc.w) * exp(-uNsc.z * sqrt(x));  // n = 2: x^(1/n) is sqrt(x)
}
// sech^2(z / 2zd) without cosh, which GLSL 1.10 lacks: 4 / (e^u + e^-u)^2
float gas(float R, float z, float sigma0, float rd, float rm, float zd) {
    if (R <= 0.0) return 0.0;
    float u = abs(z) / (2.0 * zd);
    float e = exp(-u);
    float sech = 2.0 * e / (1.0 + e * e);
    return sigma0 / (4.0 * zd) * exp(-rm / R - R / rd) * sech * sech;
}
float dustAt(float R, float z) {
    return (gas(R, z, 53.1, 7000.0, 4000.0, 85.0) + gas(R, z, 2180.0, 1500.0, 12000.0, 45.0)) * uDustPerGas;
}
// The picture's light per pc^2 over the plane at (x, y) from the center: up is +x, left is +y
vec3 faceAt(vec2 xy) {
    vec2 uv = vec2(0.5 - xy.y / uFaceAcross, 0.5 - xy.x / uFaceAcross);
    if (uv.x < 0.0 || uv.x >= 1.0 || uv.y < 0.0 || uv.y >= 1.0) return vec3(0.0);
    return pow(texture2D(uFace, uv).rgb, vec3(2.2)) * uFacePerUnit;
}

void main() {
    vec3 d;
    if (uMode == 0) {
        vec2 t = gl_FragCoord.xy / uSize;
        float lon = (t.x - 0.5) * 2.0 * PI;
        float lat = (0.5 - t.y) * PI;
        d = vec3(cos(lat) * cos(lon), cos(lat) * sin(lon), sin(lat));
    } else {
        vec2 q = gl_FragCoord.xy - uCenter;
        d = normalize(uForward * uFocal + uRight * q.x + uUp * q.y);
    }

    vec3 q = uFromCenter;  // where the line has got to, from the center
    float s = 0.0, tau = 0.0;
    vec3 light = vec3(0.0);
    for (int k = 0; k < MAX_STEPS; ++k) {
        float Rq = length(q.xy);
        bool leaving = (Rq > OUTER_R && dot(q.xy, d.xy) > 0.0) || (abs(q.z) > OUTER_Z && q.z * d.z > 0.0);
        if (leaving || s > FAR) break;

        float ds = min(CENTER_SHARE * length(q) + MIN_STEP, MAX_STEP);
        ds = min(ds, PLANE_SHARE * (abs(q.z) + PLANE_SOFT) / max(abs(d.z), 1e-9));
        float dustHere = dustAt(Rq, q.z);
        if (dustHere > 0.0) ds = min(ds, DUST_PER_STEP / dustHere);

        vec3 mid = q + d * (0.5 * ds);
        float R = length(mid.xy), z = mid.z;
        float dust = dustAt(R, z) * ds;
        vec3 emitted;
        if (uFacePerUnit > 0.0) {
            float h = FACE_DISK_ZD + FACE_BULGE_ZD * exp(-R / FACE_BULGE_RD);
            emitted = (faceAt(mid.xy) * (exp(-abs(z) / h) / (2.0 * h)) + nsc(R, z) * OLD_COLOR) * ds;
        } else {
            float old = (bulge(R, z) + disk(R, z, 183.0, 3020.0, 900.0) + nsc(R, z)) * ds;
            float young = disk(R, z, 896.0, 2500.0, 300.0) * ds;
            emitted = old * OLD_COLOR + young * DISK_COLOR;
        }
        light += emitted * pow(vec3(10.0), -0.4 * (tau + 0.5 * dust) * EXTINCTION);
        tau += dust;
        q += d * ds;
        s += ds;
    }
    // Light to the screen: a soft limit near white, then the 2.2 curve the sky image was made with
    vec3 shown = pow(1.0 - exp(-uScale * light), vec3(1.0 / 2.2));
    gl_FragColor = vec4(shown, 1.0);
}
)";
