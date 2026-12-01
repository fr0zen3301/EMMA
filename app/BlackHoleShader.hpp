#pragma once

// The GPU program that ray traces a black hole, or one or two neutron stars. Each pixel follows
// its light ray backward from the eye, bending around the mass. Lengths are in Schwarzschild
// radii (of the first star, for neutron stars). Written for GLSL 1.10, the version SFML uses
inline constexpr const char* BLACK_HOLE_SHADER = R"(
uniform vec2 uCenter;      // the middle of the picture, in pixels
uniform float uFocal;      // focal length, in pixels
uniform vec3 uEye;         // the eye, relative to the hole or the first star
uniform vec3 uRight;       // the camera's axes
uniform vec3 uUp;
uniform vec3 uForward;
uniform vec3 uAxis;        // the axis the gas turns around
uniform vec3 uAxis1;       // two directions flat across the gas
uniform vec3 uAxis2;
uniform float uLook;       // 0 = real gas, 1 = thin disk, 2 = nothing
uniform float uBend;       // 1 = light bends, 0 = light goes straight
uniform float uDoppler;    // 1 = moving gas and moving stars change color and brightness
uniform float uExposure;
uniform float uEyeShift;   // the color shift from the eye being in gravity
uniform float uEscape;     // a ray moving out past this radius has escaped
uniform sampler2D uSky;    // the sky map, textures/sky.jpg
uniform float uSkyBrightness;  // the Sky slider: 1 = as converted, 0 = off

// Neutron stars. The first one sits at the center
uniform float uSurface;    // the first star's radius; 0 for a black hole, which has no surface
uniform vec3 uSpinAxis;    // its spin axis
uniform vec3 uSpinZero;    // where its longitude 0 points right now: it turns with the star
uniform vec3 uMagnetic;    // its magnetic axis right now
uniform vec3 uFieldRef;    // across its magnetic axis, where field line 0 lies
uniform vec3 uVelocity;    // its velocity, as a fraction of c
uniform float uCapCos;     // the cosine of a hot cap's angular radius
uniform float uLineWidth;  // half the width of a grid line, in radians
uniform float uCompanion;  // 1 = a second neutron star shares the picture
uniform vec3 uCenter2;     // the second star's center
uniform float uMass2;      // its Rs, as a share of the first star's
uniform float uSurface2;   // its radius
uniform vec3 uSpinAxis2;   // its axes and velocity, as for the first star
uniform vec3 uSpinZero2;
uniform vec3 uMagnetic2;
uniform vec3 uFieldRef2;
uniform vec3 uVelocity2;
uniform float uTide;       // how much the second star stretches the first: R (1 + uTide P2(cos theta))
uniform float uTide2;      // and the first the second. 0 for a star on its own
uniform float uFieldLines; // 1 = draw the field lines and beams, a diagram
uniform vec4 uShells;      // where the drawn field lines cross the magnetic equator, in star radii
uniform vec2 uBeam;        // a beam's half width (radians) and length (star radii)
uniform float uGlare;      // 1 = add a camera's glare round the stars

// A quasar's jet, along uAxis both ways
uniform float uJetBeta;    // the jet's speed, a fraction of c; 0 = no jet
uniform float uJetIndex;   // its spectral index: its light falls as frequency^-uJetIndex
uniform float uJetLength;  // how far out it's drawn

const float PI = 3.14159265;
const float SQRT_PI = 1.7724539;
const float DISK_IN = 3.0;        // the disk's inner edge
const float DISK_OUT = 14.0;
const float FLUX_PEAK = 0.05665;  // the disk's brightest value, used to scale it
const float T_PEAK = 6500.0;      // kelvin, chosen so the colors look good
const float LINE_HALF_WIDTH = 0.035;  // a field line's half width, in star radii
const float LINE_GLOW = 0.5;          // the light a ray picks up crossing a field line
const float BEAM_GLOW = 0.9;          // and crossing a beam
const float FIELD_REACH = 6.0;        // star radii: the outermost drawn field line reaches 5.6
const float FIELD_STEP = 0.08;        // star radii: the longest step among the field lines
const float GLARE_REACH = 0.25;       // star radii: how far glare spreads past the edge
const float GLARE_GLOW = 0.8;
// The jet's shape and brightness are drawing choices: 3C 273's jet isn't resolved this close in
const float JET_BASE = 3.0;           // where it starts to show
const float JET_WIDTH = 0.5;          // its half width there
const float JET_SPREAD = 0.06;        // how much its half width grows along it, per unit of length
const float JET_GLOW = 0.1;           // the light a ray picks up crossing it, if it weren't moving
const vec3 JET_COLOR = vec3(0.55, 0.7, 1.0);  // bluish, like 3C 273's optical jet

float hash(float n) { return fract(sin(n * 127.1) * 43758.5453); }

float noise(float x) {
    float i = floor(x);
    float f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(hash(i), hash(i + 1.0), f);
}

// The sky in direction d (Galactic, unit length), read the same way as SkyShader.hpp: longitude
// runs from -180 on the left edge to +180 on the right, and of two versions of u, jumping in
// different places, the one that changes less from pixel to pixel is used, so the wrap at the
// edge doesn't draw a line. Call it for every pixel, never inside an if: the map's smaller
// copies are picked from how fast u changes between neighboring pixels
vec3 sky(vec3 d) {
    float u1 = atan(d.y, d.x) / (2.0 * PI) + 0.5;
    float u2 = fract(u1 + 0.5) - 0.5;
    float u = fwidth(u1) <= fwidth(u2) + 0.000001 ? u1 : u2;
    return texture2D(uSky, vec2(u, 0.5 - asin(clamp(d.z, -1.0, 1.0)) / PI)).rgb * uSkyBrightness;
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

// The pull that bends a ray the way gravity bends light. Alone, a mass bends it with the ray's
// angular momentum about it, h2 squared, which then stays the same all along. With a second star
// each star pulls with the ray's angular momentum about that star right now, worked out from the
// ray's direction dir, and the two pulls are added
vec3 pull(vec3 x, vec3 dir, float h2) {
    float r2 = dot(x, x);
    if (uCompanion < 0.5) return -1.5 * h2 * x / (r2 * r2 * sqrt(r2)) * uBend;
    vec3 h = cross(x, dir);
    vec3 a = -1.5 * dot(h, h) * x / (r2 * r2 * sqrt(r2));
    vec3 y = x - uCenter2;
    vec3 k = cross(y, dir);
    float s2 = dot(y, y);
    a -= 1.5 * uMass2 * dot(k, k) * y / (s2 * s2 * sqrt(s2));
    return a * uBend;
}

// A stretched neutron star's radius in direction n (unit length) from its center: R (1 + e P2(cos
// theta)), theta measured from toward, the direction to the other star. e = 0 leaves it round
float stretched(float R, float e, vec3 n, vec3 toward) {
    float c = dot(n, toward);
    return R * (1.0 + e * (1.5 * c * c - 0.5));
}

// How much a surface moving at beta (a fraction of c) shifts the frequency of light it sends
// toward the eye, in direction toEye
float beaming(vec3 beta, vec3 toEye) {
    float gamma = 1.0 / sqrt(max(1.0 - dot(beta, beta), 0.0001));
    return 1.0 / (gamma * (1.0 - dot(beta, toEye)));
}

// A neutron star's surface at n, the unit-length point where a ray hit it. g is how much its
// light shifts on the way to the eye, from climbing out of gravity and from the star's motion
vec3 starSurface(vec3 n, vec3 spinAxis, vec3 spinZero, vec3 magnetic, float g) {
    // Two hot caps where the magnetic axis meets the surface, with soft edges
    float cap = smoothstep(uCapCos - 0.015, uCapCos + 0.015, abs(dot(n, magnetic)));
    // A grid line every 30 degrees of latitude and longitude, turning with the star
    float spacing = PI / 6.0;
    float lat = asin(clamp(dot(n, spinAxis), -1.0, 1.0));
    vec3 east = cross(spinAxis, spinZero);
    float lon = atan(dot(n, east), dot(n, spinZero) + 0.000001);
    float dLat = abs(lat - spacing * floor(lat / spacing + 0.5));
    float dLon = abs(lon - spacing * floor(lon / spacing + 0.5)) * cos(lat);
    float line = 1.0 - smoothstep(uLineWidth, 2.0 * uLineWidth, min(dLat, dLon));
    // The caps are 16 times as bright as the rest, as if twice as hot (brightness goes as T^4).
    // The surface is hotter than the color table goes, so it gets the table's hottest color
    float intensity = (0.6 + 0.4 * line + 9.0 * cap) * g * g * g * g;
    return vec3(1.0) - exp(-blackbody(40000.0) * intensity * uExposure);
}

// How far p, relative to a star's center, is from the nearest drawn field line. R is the star's
// radius, m its magnetic axis and e1 where field line 0 lies across it. The lines are dipole
// lines, r = L sin^2(theta): four shells of them, six round the axis in each
float lineDistance(vec3 p, float R, vec3 m, vec3 e1) {
    float r = length(p);
    float c = dot(p, m) / r;
    float s2 = max(1.0 - c * c, 0.0001);
    float s = sqrt(s2);
    float lambda = r / (s2 * R);  // where the line through p crosses the magnetic equator, in radii
    vec4 apart = abs(vec4(lambda) - uShells);
    float shell = min(min(apart.x, apart.y), min(apart.z, apart.w));
    // A change in L moves the line this far across: L changes sqrt(1 + 3 cos^2) / sin^3 per unit of distance
    float across = shell * R * s2 * s / sqrt(1.0 + 3.0 * c * c);
    vec3 e2 = cross(m, e1);
    float phi = atan(dot(p, e2), dot(p, e1) + 0.000001);
    float spacing = PI / 3.0;
    float around = r * s * abs(phi - spacing * floor(phi / spacing + 0.5));
    return sqrt(across * across + around * around);
}

// The light a star's field lines and beams send along a ray at p (relative to the star's center),
// per unit of path, for a ray that samples it every ds. A line or beam thinner than the step is
// widened to it and dimmed to match, so the light it adds stays the same whatever the step
float fieldGlow(vec3 p, float R, vec3 m, vec3 e1, float ds) {
    float r = length(p);
    if (r < R) return 0.0;
    float glow = 0.0;
    if (r < FIELD_REACH * R) {
        float w = LINE_HALF_WIDTH * R;
        float we = max(w, 0.5 * ds);
        float d = lineDistance(p, R, m, e1);
        glow += LINE_GLOW * w / (SQRT_PI * we * we) * exp(-d * d / (we * we));
    }
    float along = abs(dot(p, m));
    if (along < uBeam.y * R) {
        float d = sqrt(max(r * r - along * along, 0.0));
        float w = uBeam.x * along;
        float we = max(w, 0.5 * ds);
        float fade = smoothstep(R, 1.5 * R, along) * (1.0 - smoothstep(0.6 * uBeam.y * R, uBeam.y * R, along));
        glow += BEAM_GLOW * fade * w / (SQRT_PI * we * we) * exp(-d * d / (we * we));
    }
    return glow;
}

// The light a jet sends along a ray at p, toward the eye in direction toEye, per unit of path, for
// a ray that samples it every ds. Across, it's a soft-edged tube, widened to the step if it's
// thinner, like the beams above. Its brightness is multiplied by the Doppler factor to the power
// 2 + alpha, the boost for a steady jet: each side moves away from the hole, so the side coming
// toward the eye is brightened and the other dimmed (docs/quasars.md)
float jetGlow(vec3 p, vec3 toEye, float ds) {
    float z = dot(p, uAxis);
    float along = abs(z);
    if (along < 0.5 * JET_BASE || along > uJetLength) return 0.0;
    float d = length(p - uAxis * z);
    float w = JET_WIDTH + JET_SPREAD * along;
    float we = max(w, 0.5 * ds);
    float fade = smoothstep(0.5 * JET_BASE, JET_BASE, along) * (1.0 - smoothstep(0.6 * uJetLength, uJetLength, along));
    float boost = 1.0;
    if (uDoppler > 0.5) {
        float gamma = 1.0 / sqrt(1.0 - uJetBeta * uJetBeta);
        float cosAngle = (z > 0.0 ? 1.0 : -1.0) * dot(uAxis, toEye);
        float delta = 1.0 / (gamma * (1.0 - uJetBeta * cosAngle));
        boost = pow(delta, 2.0 + uJetIndex);
    }
    return JET_GLOW * boost * fade * w / (SQRT_PI * we * we) * exp(-d * d / (we * we));
}

void main() {
    vec2 q = gl_FragCoord.xy - uCenter;
    vec3 v = normalize(uForward * uFocal + uRight * q.x + uUp * q.y);
    vec3 x = uEye;
    vec3 h = cross(x, v);
    float h2 = dot(h, h);
    vec3 a = pull(x, v, h2);

    vec3 light = vec3(0.0);  // light from the thin disk
    float cover = 0.0;       // how much the disk blocks what's behind it
    float glow = 0.0;        // light from the gas
    float field = 0.0;       // light from the field lines and beams
    float jet = 0.0;         // light from a quasar's jet
    float closest1 = 1000.0; // how close the ray came to each star's surface, in that star's radii
    float closest2 = 1000.0;
    // 1 = fell in, 2 = escaped, 3 = hidden behind the disk, 4 = hit the first star, 5 = hit the second
    int stop = 0;
    // Each star of a pair is stretched along the line between them
    vec3 toward = uCompanion > 0.5 ? normalize(uCenter2) : vec3(0.0, 0.0, 1.0);
    if (length(x) < stretched(uSurface, uTide, normalize(x), toward)) stop = 4;  // the eye is inside a star
    if (uCompanion > 0.5 && length(x - uCenter2) < stretched(uSurface2, uTide2, normalize(x - uCenter2), -toward))
        stop = 5;
    // Field lines and a second star need more, shorter steps
    int limit = (uFieldLines > 0.5 || uCompanion > 0.5) ? 900 : 600;

    for (int i = 0; i < 900; i++) {
        if (stop != 0 || i >= limit) break;
        float r = length(x);
        float r2 = 1000000.0;
        if (uCompanion > 0.5) r2 = length(x - uCenter2);
        float dt = max(0.06 * min(r, r2), 0.01);
        if (uFieldLines > 0.5) {
            if (r < FIELD_REACH * uSurface) dt = min(dt, FIELD_STEP * uSurface);
            if (r2 < FIELD_REACH * uSurface2) dt = min(dt, FIELD_STEP * uSurface2);
        }
        vec3 xn = x + v * dt + 0.5 * a * dt * dt;
        vec3 an = pull(xn, v + a * dt, h2);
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

        if (uJetBeta > 0.0) {
            // The jet the ray passes on this step, unless the disk is in front of it
            vec3 mid = 0.5 * (x + xn);
            float ds = length(xn - x);
            jet += (1.0 - cover) * jetGlow(mid, -normalize(v), ds) * ds;
        }

        if (uFieldLines > 0.5) {
            // The field lines and beams the ray passes on this step
            vec3 mid = 0.5 * (x + xn);
            float ds = length(xn - x);
            field += fieldGlow(mid, uSurface, uMagnetic, uFieldRef, ds) * ds;
            if (uCompanion > 0.5) field += fieldGlow(mid - uCenter2, uSurface2, uMagnetic2, uFieldRef2, ds) * ds;
        }

        vec3 xp = x;
        x = xn;
        v = vn;
        a = an;
        float rn = length(x);
        float surface1 = uSurface > 0.0 ? stretched(uSurface, uTide, x / rn, toward) : 0.0;
        if (rn < surface1) {
            // The step ended inside a neutron star. Back up to where the straight step meets
            // its surface, the same as traceRay in BlackHole.hpp, taking the surface as round
            // at the radius it has where the step ended: the stretch changes slowly across a step
            vec3 d = x - xp;
            float qa = dot(d, d);
            float qb = dot(xp, d);
            float qc = dot(xp, xp) - surface1 * surface1;
            x = xp + d * ((-qb - sqrt(max(0.0, qb * qb - qa * qc))) / qa);
            stop = 4;
            break;
        }
        if (uCompanion > 0.5) {
            vec3 y = x - uCenter2;
            float rn2 = length(y);
            float surface2 = stretched(uSurface2, uTide2, y / rn2, -toward);
            if (rn2 < surface2) {
                // The same for the second star, measured from its center
                vec3 yp = xp - uCenter2;
                vec3 d = x - xp;
                float qa = dot(d, d);
                float qb = dot(yp, d);
                float qc = dot(yp, yp) - surface2 * surface2;
                x = xp + d * ((-qb - sqrt(max(0.0, qb * qb - qa * qc))) / qa);
                stop = 5;
                break;
            }
            closest2 = min(closest2, (rn2 - uSurface2) / uSurface2);
        }
        if (uSurface > 0.0) closest1 = min(closest1, (rn - uSurface) / uSurface);
        if (rn < 1.0) { stop = 1; break; }
        if (rn > uEscape && dot(x, v) > 0.0) { stop = 2; break; }
        if (cover > 0.995) { stop = 3; break; }
    }

    vec3 skyLight = sky(normalize(v));  // every pixel, see sky()
    vec3 background = stop == 2 ? skyLight : vec3(0.0);
    vec3 color;
    if (stop == 4) {
        // Light climbing out of the star loses energy, the same redshift as gas near a hole,
        // a little more with a second star's gravity on top
        float depth = 1.0 / uSurface + (uCompanion > 0.5 ? uMass2 / length(uCenter2) : 0.0);
        float g = sqrt(max(1.0 - depth, 0.0001)) * uEyeShift;
        if (uDoppler > 0.5) g *= beaming(uVelocity, -normalize(v));
        color = starSurface(normalize(x), uSpinAxis, uSpinZero, uMagnetic, g);
    } else if (stop == 5) {
        float depth = uMass2 / uSurface2 + 1.0 / length(uCenter2);
        float g = sqrt(max(1.0 - depth, 0.0001)) * uEyeShift;
        if (uDoppler > 0.5) g *= beaming(uVelocity2, -normalize(v));
        color = starSurface(normalize(x - uCenter2), uSpinAxis2, uSpinZero2, uMagnetic2, g);
    } else if (uLook < 0.5) {
        float k = 1.0 - exp(-glow * uExposure * 2.0);
        color = heat(k) + background * (1.0 - k);
    } else if (uLook < 1.5) {
        color = (vec3(1.0) - exp(-light * uExposure * 1.2)) + background * (1.0 - cover);
    } else {
        color = background;
    }

    // Field lines, beams and glare add their light on top, in the stars' color
    float extra = field;
    if (uGlare > 0.5) {
        if (stop != 4 && uSurface > 0.0) extra += GLARE_GLOW * exp(-max(closest1, 0.0) / GLARE_REACH);
        if (stop != 5 && uCompanion > 0.5) extra += GLARE_GLOW * exp(-max(closest2, 0.0) / GLARE_REACH);
    }
    color += (vec3(1.0) - color) * (vec3(1.0) - exp(-blackbody(40000.0) * extra * uExposure));
    color += (vec3(1.0) - color) * (vec3(1.0) - exp(-JET_COLOR * jet * uExposure));
    gl_FragColor = vec4(color, 1.0);
}
)";
