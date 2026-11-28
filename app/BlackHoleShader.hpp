#pragma once

// The GPU program that ray traces a black hole or a neutron star. Each pixel follows its light
// ray backward from the eye, bending around the mass. Lengths are in Schwarzschild radii.
// Written for GLSL 1.10, the version SFML uses
inline constexpr const char* BLACK_HOLE_SHADER = R"(
uniform vec2 uCenter;      // the middle of the picture, in pixels
uniform float uFocal;      // focal length, in pixels
uniform vec3 uEye;         // the eye, relative to the hole
uniform vec3 uRight;       // the camera's axes
uniform vec3 uUp;
uniform vec3 uForward;
uniform vec3 uAxis;        // the axis the gas turns around
uniform vec3 uAxis1;       // two directions flat across the gas
uniform vec3 uAxis2;
uniform float uLook;       // 0 = real gas, 1 = thin disk, 2 = nothing
uniform float uBend;       // 1 = light bends, 0 = light goes straight
uniform float uDoppler;    // 1 = moving gas changes color and brightness
uniform float uExposure;
uniform float uEyeShift;   // the color shift from the eye being in the hole's gravity
uniform float uEscape;     // a ray moving out past this radius has escaped
uniform sampler2D uSky;    // the starfield
uniform float uSurface;    // a neutron star's radius; 0 for a black hole, which has no surface
uniform vec3 uSpinAxis;    // the neutron star's spin axis
uniform vec3 uSpinZero;    // where its longitude 0 points right now: it turns with the star
uniform vec3 uMagnetic;    // its magnetic axis right now
uniform float uCapCos;     // the cosine of a hot cap's angular radius
uniform float uLineWidth;  // half the width of a grid line, in radians

const float PI = 3.14159265;
const float DISK_IN = 3.0;        // the disk's inner edge
const float DISK_OUT = 14.0;
const float FLUX_PEAK = 0.05665;  // the disk's brightest value, used to scale it
const float T_PEAK = 6500.0;      // kelvin, chosen so the colors look good

float hash(float n) { return fract(sin(n * 127.1) * 43758.5453); }

float noise(float x) {
    float i = floor(x);
    float f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(hash(i), hash(i + 1.0), f);
}

vec3 sky(vec3 d) {
    float lon = atan(d.y, d.x);
    float lat = asin(clamp(d.z, -1.0, 1.0));
    return texture2D(uSky, vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI)).rgb;
}

// The color of a glowing object at a temperature, in kelvin
vec3 blackbody(float kelvin) {
    float t = clamp(kelvin, 1000.0, 40000.0) / 100.0;
    float r;
    float g;
    float b;
    if (t <= 66.0) {
        r = 1.0;
        g = 0.39008157876 * log(t) - 0.63184144378;
    } else {
        r = 1.29293618606 * pow(t - 60.0, -0.1332047592);
        g = 1.12989086089 * pow(t - 60.0, -0.0755148492);
    }
    if (t >= 66.0) b = 1.0;
    else if (t <= 19.0) b = 0.0;
    else b = 0.54320678911 * log(t - 10.0) - 1.19625408914;
    return clamp(vec3(r, g, b), 0.0, 1.0);
}

// Black to red to yellow to white, like the EHT's images
vec3 heat(float k) { return clamp(vec3(2.0 * k, 2.0 * k - 0.5, 2.0 * k - 1.0), 0.0, 1.0); }

// How much the light from gas at p shifts in color on its way to the eye
float shift(vec3 p, vec3 dir, float fraction) {
    float r = length(p);
    vec3 c = cross(uAxis, p);
    float l = length(c);
    vec3 along = l > 0.000001 ? c / l : vec3(0.0);
    float v = min(fraction * uDoppler * sqrt(0.5 / max(r - 1.0, 0.05)), 0.95);
    float gamma = 1.0 / sqrt(1.0 - v * v);
    return sqrt(max(1.0 - 1.0 / r, 0.0)) / (gamma * (1.0 - v * dot(along, -dir))) * uEyeShift;
}

// The pull that bends a ray the way gravity bends light
vec3 pull(vec3 x, float h2) {
    float r2 = dot(x, x);
    return -1.5 * h2 * x / (r2 * r2 * sqrt(r2)) * uBend;
}

// A neutron star's surface at n, the unit-length point where a ray hit it
vec3 starSurface(vec3 n) {
    // Light climbing out of the star loses energy, the same redshift as gas near a hole
    float g = sqrt(1.0 - 1.0 / uSurface) * uEyeShift;
    // Two hot caps where the magnetic axis meets the surface, with soft edges
    float cap = smoothstep(uCapCos - 0.015, uCapCos + 0.015, abs(dot(n, uMagnetic)));
    // A grid line every 30 degrees of latitude and longitude, turning with the star
    float spacing = PI / 6.0;
    float lat = asin(clamp(dot(n, uSpinAxis), -1.0, 1.0));
    vec3 east = cross(uSpinAxis, uSpinZero);
    float lon = atan(dot(n, east), dot(n, uSpinZero) + 0.000001);
    float dLat = abs(lat - spacing * floor(lat / spacing + 0.5));
    float dLon = abs(lon - spacing * floor(lon / spacing + 0.5)) * cos(lat);
    float line = 1.0 - smoothstep(uLineWidth, 2.0 * uLineWidth, min(dLat, dLon));
    // The caps are 16 times as bright as the rest, as if twice as hot (brightness goes as T^4).
    // The surface is hotter than the color table goes, so it gets the table's hottest color
    float intensity = (0.6 + 0.4 * line + 9.0 * cap) * g * g * g * g;
    return vec3(1.0) - exp(-blackbody(40000.0) * intensity * uExposure);
}

void main() {
    vec2 q = gl_FragCoord.xy - uCenter;
    vec3 v = normalize(uForward * uFocal + uRight * q.x + uUp * q.y);
    vec3 x = uEye;
    vec3 h = cross(x, v);
    float h2 = dot(h, h);
    vec3 a = pull(x, h2);

    vec3 light = vec3(0.0);  // light from the thin disk
    float cover = 0.0;       // how much the disk blocks what's behind it
    float glow = 0.0;        // light from the gas
    int stop = 0;            // 1 = fell in, 2 = escaped, 3 = hidden behind the disk, 4 = hit a neutron star
    if (length(x) < uSurface) stop = 4;  // the eye is inside the star

    for (int i = 0; i < 600; i++) {
        if (stop != 0) break;
        float r = length(x);
        float dt = max(0.06 * r, 0.01);
        vec3 xn = x + v * dt + 0.5 * a * dt * dt;
        vec3 an = pull(xn, h2);
        vec3 vn = v + 0.5 * (a + an) * dt;

        if (uLook > 0.5 && uLook < 1.5) {
            // Did the ray cross the disk's plane during this step?
            float s0 = dot(x, uAxis);
            float s1 = dot(xn, uAxis);
            if (s0 * s1 < 0.0) {
                float t = s0 / (s0 - s1);
                vec3 p = mix(x, xn, t);
                float rc = length(p);
                if (rc > DISK_IN && rc < DISK_OUT) {
                    vec3 d = normalize(mix(v, vn, t));
                    float s = DISK_IN / rc;
                    float flux = s * s * s * (1.0 - sqrt(s)) / FLUX_PEAK;
                    float g = shift(p, d, 1.0);
                    float angle = atan(dot(p, uAxis2), dot(p, uAxis1));
                    float streaks = 0.7 + 0.3 * noise(rc * 5.0 + 1.6 * sin(2.0 * angle + rc * 0.7));
                    vec3 c = blackbody(T_PEAK * pow(flux, 0.25) * g) * flux * g * g * g * g * streaks;
                    float alpha = smoothstep(DISK_IN, DISK_IN + 0.3, rc) *
                                  (1.0 - smoothstep(DISK_OUT - 5.0, DISK_OUT, rc)) * 0.97;
                    light += (1.0 - cover) * alpha * c;
                    cover += (1.0 - cover) * alpha;
                }
            }
        }

        if (uLook < 0.5) {
            // See-through gas: add up its glow along the ray
            vec3 m = 0.5 * (x + xn);
            float rm = length(m);
            if (rm > 1.0 && rm < 200.0) {
                float z = dot(m, uAxis);
                float thick = 0.6 * rm;
                float j = pow(rm, -2.5) * exp(-0.5 * z * z / (thick * thick)) * smoothstep(1.0, 1.8, rm);
                float g = shift(m, normalize(v), 0.8);
                glow += j * g * g * g * g * length(xn - x);
            }
        }

        vec3 xp = x;
        x = xn;
        v = vn;
        a = an;
        float rn = length(x);
        if (rn < uSurface) {
            // The step ended inside a neutron star. Back up to where the straight step meets
            // its surface, the same as traceRay in BlackHole.hpp
            vec3 d = x - xp;
            float qa = dot(d, d);
            float qb = dot(xp, d);
            float qc = dot(xp, xp) - uSurface * uSurface;
            x = xp + d * ((-qb - sqrt(max(0.0, qb * qb - qa * qc))) / qa);
            stop = 4;
            break;
        }
        if (rn < 1.0) { stop = 1; break; }
        if (rn > uEscape && dot(x, v) > 0.0) { stop = 2; break; }
        if (cover > 0.995) { stop = 3; break; }
    }

    vec3 background = stop == 2 ? sky(normalize(v)) : vec3(0.0);
    vec3 color;
    if (stop == 4) {
        color = starSurface(normalize(x));
    } else if (uLook < 0.5) {
        float k = 1.0 - exp(-glow * uExposure * 2.0);
        color = heat(k) + background * (1.0 - k);
    } else if (uLook < 1.5) {
        color = (vec3(1.0) - exp(-light * uExposure * 1.2)) + background * (1.0 - cover);
    } else {
        color = background;
    }
    gl_FragColor = vec4(color, 1.0);
}
)";
