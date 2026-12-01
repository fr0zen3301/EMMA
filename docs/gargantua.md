# Gargantua and Miller's planet

This document explains the spinning black hole from the film Interstellar, as Kip Thorne worked it out in *The Science of Interstellar* (2014), and the planet where an hour lasts seven years. The code is in `personal/gargantua-code.md`. Pick Gargantua (Interstellar) in the system list: the hole sits in the middle and Miller's planet goes round it every 1.7 hours. Hover over the planet to see its clock.

For now Gargantua is drawn by the ray tracer as a hole that doesn't spin, which gets its shadow wrong: a hole spinning this fast casts a shadow flattened on one side, and the planet sits right at its edge. Drawing it right needs a ray tracer for spinning holes, the next step (`personal/ROADMAP.md`).

## 1. Gargantua: what it is and why EMMA has it

### Thorne's black hole

Interstellar's black hole was worked out by the physicist Kip Thorne, the film's science adviser, from the story's needs. One hour on Miller's planet had to last seven years on Earth. Thorne found that Gargantua must then have at least 100 million times the Sun's mass, or its tides would tear Miller's planet apart, and must spin within about one part in 100 trillion of the fastest a black hole can spin (Thorne 2014).

With that mass, GM/c² is 0.987 AU, and EMMA measures everything near the hole in that unit. Gargantua's horizon is at 1.00000014 GM/c², about 148 million km, close to the size of Earth's orbit.

### What spin does

A spinning black hole drags space round with it. Two things move inward as it spins faster, both written in units of GM/c²:

- The horizon, at r₊ = 1 + √(1 − a²), where a is the spin from 0 to 1. Without spin it's at 2, the Schwarzschild radius; at the maximum, at 1.
- The innermost stable circular orbit, the closest anything can orbit without falling in. For an orbit going round the same way as the hole spins, Bardeen, Press & Teukolsky (1972) give it as r = 3 + Z₂ − √((3 − Z₁)(3 + Z₁ + 2Z₂)), with Z₁ = 1 + (1 − a²)^⅓ ((1 + a)^⅓ + (1 − a)^⅓) and Z₂ = √(3a² + Z₁²). Without spin it's at 6; at spin 0.998 it's at 1.237; at the maximum it meets the horizon at 1. Just short of the maximum it's at about 1 + (4 (1 − a))^⅓.

### Why the spin has to be that high

A clock on a circular orbit in the hole's equator runs slower than a clock far away, by

```
dτ/dt = r^¾ √(r^(3/2) − 3 r^(1/2) + 2a) / (r^(3/2) + a)
```

Without spin that's √(1 − 3/r), and at the innermost stable orbit, r = 6, it's 0.71: only 1.4 times slow. At spin 0.998, the most a hole is thought to reach by swallowing a disk (Thorne 1974), the innermost stable orbit is at 1.237 and a clock there runs about 11 times slow. Miller's planet needs 61,362 times: seven years (7 × 365.25 × 24 hours) per hour. Only a hole spinning almost exactly at the maximum lets an orbit get close enough to the horizon for that.

### Miller's planet

EMMA finds Miller's orbit from that one number, by solving dτ/dt = 1/61,362 with Thorne's spin, 1 − 10⁻¹⁴. The orbit comes out at 1 + 3.76 × 10⁻⁵ GM/c², just outside the innermost stable orbit at 1 + 3.42 × 10⁻⁵. It goes round once every

```
T = 2π (r^(3/2) + a) GM/c³
```

as a far-away clock measures it. GM/c³ is 492.5 seconds for Gargantua, so T is 1.72 hours. Thorne gives about 1.7 hours, from his own working, so the two agree.

### Distances near the horizon

The r in these formulas is the Boyer-Lindquist radius, a coordinate. Near the horizon of a hole spinning this fast it squeezes enormous real distances into tiny steps of r. EMMA draws in flat space, using r as if it were a distance, so Miller's planet is drawn only about 5,600 km outside Gargantua's horizon. The real distance between them is far larger.

### The disk

Thorne describes Gargantua's disk as "anemic": not fed in a long time, cooled to about the temperature of the Sun's surface, so it doesn't fry the planets near it (Luminet 2015). Gargantua has no jet. The scene starts with EMMA's thin disk.

### The film's pictures

The film's images of Gargantua were traced through the curved space of a spinning hole, but with a slower spin, 0.6, and with the Doppler and gravitational shifts left out, so the disk looks evenly bright instead of lopsided (James et al. 2015; Luminet 2015). EMMA keeps the Doppler shift by default, so its disk is brighter on the side coming toward you. The Doppler switch shows it the film's way.

## 2. Problems and decisions

### A spin past the real limit

Problem: EMMA's black holes stop at spin 0.998, the most a hole is thought to reach by eating a disk. Thorne's Gargantua is past it, and with 0.998 Miller's planet would orbit inside EMMA's horizon.

Decision: Gargantua alone gets Thorne's spin, with the horizon worked out from the exact formula. The Add tab still stops at 0.998, and the hole's tooltip says how far short of the maximum its spin is.

### A spin a double can't hold

Problem: a double holds about 16 digits. 1 − 10⁻¹⁴ is stored with an error of about 1% in the 10⁻¹⁴, and every formula that subtracts a from 1 inherits it. The clock rate at Miller's orbit is worse: the part under its square root is about 10⁻⁹, made by subtracting numbers near 3, so seven of the 16 digits would be lost.

Decision: the formulas take the spin's shortfall below the maximum, 1 − a, so 1 − a² comes out as (1 − a)(2 − (1 − a)) with no subtraction from 1. The clock rate's square root is rewritten exactly as (√r − 1)²(√r + 2) − 2(1 − a), with √r − 1 worked out as (r − 1)/(√r + 1), so nothing near 3 gets subtracted.

### Newton's gravity fails there

Problem: EMMA moves bodies by Newton's gravity with a small correction from relativity. At 1.00004 GM/c² that's nowhere near right: Newton's gravity has no innermost stable orbit and no slowed clocks.

Decision: Miller's planet follows its exact circular orbit, worked out from the time after every step rather than stepped by gravity. It weighs nothing, so it pulls on nothing, and collisions leave it alone. Thorne doesn't give its mass or size, so it's drawn as a marker.

### Time

The planet goes round in 1.72 hours. The scene runs at ten minutes a second, so one orbit takes about ten seconds, with a step of 30 seconds.

## Things to try

1. Pick Gargantua (Interstellar) and hover over Miller's planet. Its clock line says one hour there is seven years far away.
2. Watch it go round once in about ten seconds. That's 1.72 hours on a far-away clock, and a tenth of a second on the planet's own: 1.72 hours divided by 61,362.
3. Hover over Gargantua: its horizon is about 148 million km, and its spin falls short of the maximum by 1 part in 10¹⁴.

## Glossary

| Term | Meaning |
|---|---|
| Kerr black hole | A spinning black hole, described by Roy Kerr's 1963 solution of Einstein's equations |
| Spin a | How fast a hole spins, from 0 to 1, the most general relativity allows |
| GM/c² | The length that sets a hole's size: half its Schwarzschild radius, 0.987 AU for Gargantua |
| GM/c³ | The time that goes with it: 492.5 seconds for Gargantua |
| Innermost stable circular orbit | The closest a body can orbit without falling in |
| Boyer-Lindquist r | The radius coordinate the Kerr formulas use; near a fast-spinning hole's horizon it isn't the real distance |
| Time dilation | A clock deep in gravity, or moving fast, running slow against a far-away one |

## Sources

- K. S. Thorne (2014), *The Science of Interstellar*, W. W. Norton: Gargantua's mass and spin, one hour on Miller's planet being seven years, and its period of about 1.7 hours. Quoted from the book's excerpt on space.com.
- J. M. Bardeen, W. H. Press & S. A. Teukolsky (1972), ApJ 178, 347: the innermost stable circular orbit of a spinning hole.
- K. S. Thorne (1974), ApJ 191, 507: spin 0.998, and the innermost stable orbit there.
- O. James, E. von Tunzelmann, P. Franklin & K. S. Thorne (2015), Classical and Quantum Gravity 32, 065001: how the film's images of Gargantua were made.
- J.-P. Luminet (2015), "The Warped Science of Interstellar", arXiv 1503.08305: the anemic disk at about the Sun's surface temperature, and the shifts the film left out.
- GM/c³ for the Sun, 4.925490947 microseconds: the IAU's nominal solar mass parameter.
