#pragma once
#include "emma/Kerr.hpp"
#include <algorithm>
#include <cmath>

// Light paths round a spinning (Kerr) black hole, step for step the same as the shader's
// (app/BlackHoleShader.hpp, traceKerr), so the tests check what it draws. Lengths are in GM/c^2, and
// the hole spins round +z. Explained in personal/gargantua-code.md, "Stage 3".
//
// Space is written in Kerr-Schild coordinates x, y, z: far from the hole they're ordinary flat
// coordinates, and at the horizon nothing in them goes wrong, so a ray can cross it. The metric is
// flat space plus f l l, with
//   f = 2 r^3 / (r^4 + a^2 z^2),   l = ((r x + a y) / (r^2 + a^2), (r y - a x) / (r^2 + a^2), z / r)
// and r the Boyer-Lindquist radius, found from (x^2 + y^2) / (r^2 + a^2) + z^2 / r^2 = 1.
// A ray is a position x and a momentum p. Its energy is 1 and stays 1, so p is the momentum's three
// space parts. They change as Hamilton's equations say for H = (|p|^2 - 1 - f (1 + l.p)^2) / 2, which
// is 0 for light:
//   dx/dlambda = p - f (1 + l.p) l
//   dp/dlambda = grad(f) (1 + l.p)^2 / 2 + f (1 + l.p) grad(l.p)
// stepped with the classic fourth-order Runge-Kutta method.
//
// Everything is a template on Real: double for the tests' exact answers, float for the shader's
// digits. The same code runs both ways (personal/gargantua-code.md, "Templates")
namespace emma::kerr {

// Kept the same as the shader's KERR_STEP, KERR_MIN_STEP and KERR_STEPS
constexpr double STEP_FRACTION = 0.05;  // a step moves the ray 5% of r through space
constexpr double MIN_STEP = 0.01;
// A ray still going after this many steps is drawn black. Near spin 1, light just outside the flattened
// edge goes round several times before it leaves. At spin 1 - 10^-4 the edge is drawn 3.5 px too far out
// with 600 steps, 1.3 with 1200, 0.43 with 2400 and 0.10 with 4800 (test kerr_spin_cap, 1 December 2026)
constexpr int MAX_STEPS = 2400;

// A point or a direction, in whatever precision Real is
template <typename Real>
struct Vec {
    Real x{}, y{}, z{};
};

// The scalar's type is taken from the vector alone. In v * 0.5 with a float vector, 0.5 is a double;
// if both were template parameters, the compiler would find two answers for Real and stop
template <typename T>
struct Plain {
    using type = T;
};

template <typename Real>
Vec<Real> operator+(const Vec<Real>& a, const Vec<Real>& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
template <typename Real>
Vec<Real> operator-(const Vec<Real>& a, const Vec<Real>& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
template <typename Real>
Vec<Real> operator*(const Vec<Real>& a, typename Plain<Real>::type k) {
    return {a.x * k, a.y * k, a.z * k};
}
template <typename Real>
Real dot(const Vec<Real>& a, const Vec<Real>& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// The Boyer-Lindquist r of a point: r^2 = (A + sqrt(A^2 + 4 a^2 z^2)) / 2 with A = x^2 + y^2 + z^2 - a^2.
// When A is negative the same thing is worked out as 2 a^2 z^2 / (sqrt(A^2 + 4 a^2 z^2) - A), which
// doesn't subtract two nearly equal numbers
template <typename Real>
Real radiusAt(const Vec<Real>& x, Real a) {
    const Real a2 = a * a, z2 = x.z * x.z;
    const Real big = dot(x, x) - a2;
    const Real q = std::sqrt(big * big + Real(4) * a2 * z2);
    Real r2 = Real(0);
    if (big > Real(0)) r2 = Real(0.5) * (big + q);
    else if (q - big > Real(0)) r2 = Real(2) * a2 * z2 / (q - big);
    return std::sqrt(r2);
}

// f and l at a point, and the r they were worked out from
template <typename Real>
struct Field {
    Real r{}, f{};
    Vec<Real> l;
};

template <typename Real>
Field<Real> fieldAt(const Vec<Real>& x, Real a) {
    Field<Real> out;
    out.r = std::max(radiusAt(x, a), Real(1e-3));  // r = 0 is the ring at the center, never reached
    const Real r = out.r;
    const Real w = r * r + a * a;
    out.f = Real(2) * r * r * r / (r * r * r * r + a * a * x.z * x.z);
    out.l = {(r * x.x + a * x.y) / w, (r * x.y - a * x.x) / w, x.z / r};
    return out;
}

// How fast the position and the momentum change, per unit of the ray's affine parameter
template <typename Real>
struct Rates {
    Vec<Real> dx, dp;
};

template <typename Real>
Rates<Real> rates(const Vec<Real>& x, const Vec<Real>& p, Real a) {
    const Field<Real> field = fieldAt(x, a);
    const Real r = field.r, f = field.f;
    const Real r2 = r * r, a2 = a * a, z = x.z;
    const Real w = r2 + a2;
    const Real s = r2 * r2 + a2 * z * z;
    const Real k1 = Real(1) + dot(field.l, p);
    // r changes with x, y and z as (x r^3, y r^3, z r (r^2 + a^2)) / (r^4 + a^2 z^2)
    const Vec<Real> dr{x.x * r * r2 / s, x.y * r * r2 / s, z * r * w / s};
    // f changes through r, and through z directly
    const Real dfdr = Real(2) * r2 * (Real(3) * a2 * z * z - r2 * r2) / (s * s);
    const Real dfdz = Real(-4) * a2 * z * r * r2 / (s * s);
    const Vec<Real> df = dr * dfdr + Vec<Real>{Real(0), Real(0), dfdz};
    // l.p changes with x, y and z directly, and through r
    const Real along = x.x * p.x + x.y * p.y;
    const Real turn = x.y * p.x - x.x * p.y;
    const Real dkdr = along / w - Real(2) * r * (r * along + a * turn) / (w * w) - z * p.z / r2;
    const Vec<Real> dk = Vec<Real>{(r * p.x - a * p.y) / w, (r * p.y + a * p.x) / w, p.z / r} + dr * dkdr;
    Rates<Real> out;
    out.dx = p - field.l * (f * k1);
    out.dp = df * (Real(0.5) * k1 * k1) + dk * (f * k1);
    return out;
}

// A ray being followed
template <typename Real>
struct Photon {
    Vec<Real> x;  // where it is
    Vec<Real> p;  // its momentum's space parts; its energy part is -1 throughout
    Real spin{};  // the spin it's followed round: minus the hole's, see cameraRay
};

// H for a ray, 0 for light. The tests check it stays 0 along a ray
template <typename Real>
Real hamiltonian(const Photon<Real>& ph) {
    const Field<Real> field = fieldAt(ph.x, ph.spin);
    const Real k1 = Real(1) + dot(field.l, ph.p);
    return Real(0.5) * (dot(ph.p, ph.p) - Real(1) - field.f * k1 * k1);
}

// A ray leaving the eye along dir (unit length), followed backward in time, from the eye to where the
// light came from. Round a spinning hole, a path followed backward in time is the same as one followed
// forward in time round a hole spinning the other way. These coordinates let a ray cross the horizon
// only going forward in time, so the ray is followed forward, round spin -a.
//
// It starts moving along dir: with dt/dlambda = 1 and dx/dlambda = v dir, being light fixes v from
// v^2 (1 + f c^2) + 2 f c v + f - 1 = 0, with c = l.dir. Its momentum is that motion lowered with
// the metric, scaled so its energy is 1
template <typename Real>
Photon<Real> cameraRay(const Vec<Real>& eye, const Vec<Real>& dir, Real spin) {
    Photon<Real> ph;
    ph.spin = -spin;
    ph.x = eye;
    const Field<Real> field = fieldAt(eye, ph.spin);
    const Real f = field.f;
    const Real c = dot(field.l, dir);
    const Real big = Real(1) + f * c * c;
    const Real v = (-f * c + std::sqrt(f * f * c * c - big * (f - Real(1)))) / big;
    const Real lu = Real(1) + v * c;
    ph.p = (dir * v + field.l * (f * lu)) * (Real(1) / (Real(1) - f * lu));
    return ph;
}

// The light's impact parameter round the real hole, b = L/E, with L its angular momentum round the
// spin axis. The ray is followed round -a, which turns the sign of L. It stays the same all along
template <typename Real>
Real impactParameter(const Photon<Real>& ph) {
    return -(ph.x.x * ph.p.y - ph.x.y * ph.p.x);
}

// How far through space a step moves the ray
template <typename Real>
Real stepLength(Real r) {
    return std::max(Real(STEP_FRACTION) * r, Real(MIN_STEP));
}

// One fourth-order Runge-Kutta step, moving the ray stepLength(r) through space. Near the horizon of a
// fast-spinning hole, light going round with the spin covers many units of these coordinates per unit of
// its affine parameter, so a step of fixed length in the parameter would jump straight across the thin
// gap between the photon orbit and the horizon. The step's length in the parameter is the distance
// divided by how fast the ray moves through space right now
template <typename Real>
void stepRay(Photon<Real>& ph) {
    const Real a = ph.spin;
    const Rates<Real> k1 = rates(ph.x, ph.p, a);
    const Real speed = std::sqrt(dot(k1.dx, k1.dx));
    const Real h = stepLength(radiusAt(ph.x, a)) / std::max(speed, Real(1e-6));
    const Rates<Real> k2 = rates(ph.x + k1.dx * (h / Real(2)), ph.p + k1.dp * (h / Real(2)), a);
    const Rates<Real> k3 = rates(ph.x + k2.dx * (h / Real(2)), ph.p + k2.dp * (h / Real(2)), a);
    const Rates<Real> k4 = rates(ph.x + k3.dx * h, ph.p + k3.dp * h, a);
    ph.x = ph.x + (k1.dx + k2.dx * Real(2) + k3.dx * Real(2) + k4.dx) * (h / Real(6));
    ph.p = ph.p + (k1.dp + k2.dp * Real(2) + k3.dp * Real(2) + k4.dp) * (h / Real(6));
}

// The horizon, 1 + sqrt(1 - a^2), from the shortfall, in Real's precision
template <typename Real>
Real horizonOf(Real shortfall) {
    return Real(1) + std::sqrt(shortfall * (Real(2) - shortfall));
}

// Inside this radius a ray can only fall in: the photon orbit going round with the spin, the smallest
// a spinning hole has. Light that escapes turns round outside its own photon orbit, and every photon
// orbit is at least this far out. Stopping rays here instead of at the horizon saves the steps light
// just inside the shadow's edge spends going round before it falls
template <typename Real>
Real captureRadius(Real shortfall) {
    return Real(photonOrbit(static_cast<double>(shortfall), true));
}

enum class End { Horizon, Escaped, Unfinished };

// Follows a ray until it gets inside captureR, where it can only fall in (captureRadius, or the horizon),
// or moves out past escape. Unfinished after maxSteps, which the shader draws black like a ray that fell in
template <typename Real>
End traceRay(Photon<Real>& ph, Real captureR, Real escape, int maxSteps = MAX_STEPS) {
    for (int i = 0; i < maxSteps; ++i) {
        stepRay(ph);
        const Real r = radiusAt(ph.x, ph.spin);
        if (r < captureR) return End::Horizon;
        if (r > escape && dot(ph.x, rates(ph.x, ph.p, ph.spin).dx) > Real(0)) return End::Escaped;
    }
    return End::Unfinished;
}

// How much light from gas on a circular orbit in the equator at r shifts on its way to a far-away eye,
// for light with impact parameter b: g = (dtau/dt) / (1 - Omega b). Colors scale by g, brightness by g^4
template <typename Real>
Real diskShift(Real r, Real b, Real shortfall) {
    const Real s = std::sqrt(r);
    const Real omega = Real(1) / (r * s + (Real(1) - shortfall));
    return Real(orbitClockRate(double(r), double(shortfall))) / (Real(1) - omega * b);
}

}
