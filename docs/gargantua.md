# Gargantua and Miller's planet

In Interstellar, the crew lands on a planet where every hour costs them seven years back home. Kip Thorne, the physicist who advised the film, worked out what kind of black hole could do that and published the working in *The Science of Interstellar* (2014). This document follows his numbers: the spinning black hole Gargantua, Miller's planet on its edge, and how EMMA draws both.

Pick Gargantua (Interstellar) in the system list. The hole sits in the middle, and Miller's planet goes round it every 1.7 hours; hover over the planet to see its clock. Then open the Black holes tab and press Go to Gargantua. The picture is traced along the light paths of a spinning hole, so the shadow is flattened on one side, the disk shines brighter on the side coming toward you, and Miller's planet hangs near the flattened edge.

## 1. Gargantua: what it is and why EMMA has it

### Thorne's black hole

Thorne started from the story and worked backward. If one hour on Miller's planet has to last seven years on Earth, Gargantua needs at least 100 million times the Sun's mass, or its tides would pull the planet apart. It also has to spin within about one part in 100 trillion of the fastest a black hole can spin (Thorne 2014). Written out, that spin is 0.99999999999999: fourteen nines.

With that mass, GM/c² is 0.987 AU, and EMMA measures everything near the hole in that unit. Gargantua's horizon is at 1.00000014 GM/c², about 148 million km from its center, almost exactly the radius of Earth's orbit. Put Gargantua where the Sun is, and Earth would be skimming its horizon.

### What spin does

A spinning black hole drags the space around it along with it. The faster it spins, the farther in two things move, both written in units of GM/c²:

- The horizon, at r₊ = 1 + √(1 − a²), where a is the spin, from 0 to 1. Without spin it's at 2, the Schwarzschild radius; at the maximum, at 1.
- The innermost stable circular orbit, the closest anything can orbit without falling in. For an orbit going round the same way as the hole spins, Bardeen, Press & Teukolsky (1972) give it as r = 3 + Z₂ − √((3 − Z₁)(3 + Z₁ + 2Z₂)), with Z₁ = 1 + (1 − a²)^⅓ ((1 + a)^⅓ + (1 − a)^⅓) and Z₂ = √(3a² + Z₁²). Without spin it's at 6. At spin 0.998 it's at 1.237, and at the maximum it meets the horizon at 1. Just short of the maximum it's at about 1 + (4 (1 − a))^⅓.

### Why the spin has to be that high

A clock on a circular orbit in the hole's equator runs slower than a clock far away, by

```
dτ/dt = r^¾ √(r^(3/2) − 3 r^(1/2) + 2a) / (r^(3/2) + a)
```

Without spin that's √(1 − 3/r). The closest stable orbit is at r = 6, where it comes to 0.71, so a clock there runs only 1.4 times slow. A hole that has spun itself up by swallowing a disk reaches about 0.998 (Thorne 1974); its innermost stable orbit is at 1.237, and a clock there runs about 11 times slow. Miller's planet needs 61,362 times: seven years, 7 × 365.25 × 24 hours, for every hour. The only way to get an orbit that close to the horizon is a hole spinning almost exactly at the limit.

### Miller's planet

EMMA finds Miller's orbit from that one number, by solving dτ/dt = 1/61,362 with Thorne's spin, 1 − 10⁻¹⁴. The orbit comes out at 1 + 3.76 × 10⁻⁵ GM/c², just outside the innermost stable orbit at 1 + 3.42 × 10⁻⁵. A far-away clock times one lap at

```
T = 2π (r^(3/2) + a) GM/c³
```

GM/c³ is 492.5 seconds for Gargantua, so T is 1.72 hours. Thorne gives about 1.7 hours from his own working. On the planet's own clock the same lap takes a tenth of a second.

### Distances near the horizon

The r in these formulas is the Boyer-Lindquist radius, a coordinate. Near the horizon of a hole spinning this fast it squeezes enormous real distances into tiny steps of r. EMMA draws in flat space and uses r as if it were a distance, so Miller's planet is drawn only about 5,500 km outside Gargantua's horizon, 3.75 × 10⁻⁵ of 147.7 million km. That's less than Earth's radius. The real distance between them is far larger.

### The disk

Thorne calls Gargantua's disk "anemic": it hasn't been fed in a long time and has cooled to about the temperature of the Sun's surface, which is why it doesn't fry the planets near it (Luminet 2015). Gargantua has no jet. The scene starts with EMMA's thin disk.

### The film's pictures

The film's images of Gargantua were traced through the curved space of a spinning hole, with two changes: the spin was turned down to 0.6, and the Doppler and gravitational shifts were left out, so the disk looks evenly bright instead of lopsided (James et al. 2015; Luminet 2015). EMMA keeps the Doppler shift by default, so its disk is brighter on the side coming toward you. The Black holes tab can switch to the film's look.

### Light round a spinning hole

Light can orbit a black hole too, on unstable circles called photon orbits. A hole without spin has one, at r = 3 GM/c², 1.5 Schwarzschild radii. A spinning hole has two in its equator. Light going round the same way as the hole spins gets carried along by the dragging and can circle closer in; light going against the spin has to stay farther out:

```
r = 2 (1 + cos(⅔ arccos(−a)))   going with the spin
r = 2 (1 + cos(⅔ arccos(a)))    going against it
```

Both are 3 without spin. At the maximum they're 1 and 4.

The edge of a hole's shadow is light that only just escapes from those orbits. Seen from far away in the hole's equator, the edge along the equator sits at the impact parameter of light on each orbit, b = L/E: how far to the side of the hole the light would pass if it went straight. Put in the photon orbit's r, and the general formula (Bardeen 1973; Teo 2003) comes out as

```
b = √r (r + 3) / 2
```

on both sides. Without spin both edges are at √27 = 5.196, the round shadow of a hole that doesn't spin. Add spin, and the edge on the side turning toward you moves in while the other side moves out:

| Spin | Edge on the side turning toward you | Edge on the side turning away |
|---|---|---|
| 0 | 5.196 | 5.196 |
| 0.6 (the film's) | 3.838 | 6.316 |
| 0.998 | 2.111 | 6.997 |
| 0.9999 (as EMMA draws Gargantua) | 2.025 | 7.000 |
| 1 | 2 | 7 |

Near the maximum spin the shadow is 9 GM/c² wide instead of 10.4. It has a nearly straight edge on the side turning toward you and is shifted 2.5 GM/c² toward the side turning away. Look down on the hole from above its pole, and light going with and against the spin passes on every side alike, so the shadow is round again.

### The disk's light

A thin disk loses energy as its gas spirals in through circular orbits, and that energy leaves as light. Page & Thorne (1974) worked out how brightly each ring shines round a spinning hole, with the gas falling freely once it passes the innermost stable orbit. The brightness is 0 at that inner edge, peaks a little way out, and far out falls as 1/r³, like a disk round an ordinary star. Without spin the peak is at 9.55 GM/c². Near the maximum spin the inner edge moves in toward 1 and the peak to about 1.5.

The surface's temperature goes as the brightness to the ¼. EMMA puts the hottest ring at 5,772 K, the Sun's surface temperature (IAU 2015), to match Thorne's anemic disk.

On its way to a far-away eye, light from gas on a circular orbit shifts in frequency by

```
g = (dτ/dt) / (1 − Ω b)
```

dτ/dt is the gas's clock rate from above, which reddens the light the same in every direction. Ω = 1/(r^(3/2) + a) is how fast the gas goes round, and b is the light's impact parameter, positive for light leaving in the direction the gas moves. On the side coming toward you, 1 − Ω b is small and g is large. Colors scale by g and brightness by g⁴, so the approaching side looks bluer and much brighter.

## 2. The picture

EMMA draws Gargantua the way it already draws Sgr A* (`docs/black-hole.md`): each pixel's light is followed backward from the eye through the hole's curved space. Round a hole that doesn't spin, a ray stays in one plane and a short formula bends it. Round a spinning hole the dragging pulls the ray out of its plane, and the path has to come from the full geometry.

Light follows a null geodesic, the straightest path through spacetime for something with no mass. In Hamilton's form a ray is a position and a momentum, and one quantity,

```
H = ½ g^μν p_μ p_ν
```

stays 0 all along it, where g^μν is the spacetime's metric, inverted. Hamilton's two equations say how the position and the momentum change. EMMA steps them with the classic fourth-order Runge-Kutta method, which samples the rates four times per step, and checks its work by how well H stays at 0.

What the ray meets on its way sets the pixel's color: the disk, where it crosses the equator between the innermost stable orbit and 28 GM/c²; Miller's planet; the sky, if it escapes; black, if it falls in.

## 3. Problems and decisions

### A spin past the real limit

Problem: EMMA's black holes stop at spin 0.998, the most a hole is thought to reach by eating a disk. Thorne's Gargantua is past it, and at 0.998 Miller's planet would orbit inside EMMA's horizon.

Decision: Gargantua alone gets Thorne's spin, with its horizon from the exact formula. The Add tab still stops at 0.998, and the hole's tooltip says how far short of the maximum its spin is.

### A spin a double can't hold

Problem: a double holds about 16 digits. It stores 1 − 10⁻¹⁴ with an error of about 1% in the 10⁻¹⁴, and every formula that subtracts a from 1 inherits that error. The clock rate at Miller's orbit is worse: the part under its square root is about 10⁻⁹, made by subtracting numbers near 3, which would throw away seven of the 16 digits.

Decision: the formulas take the spin's shortfall below the maximum, 1 − a, so 1 − a² comes out as (1 − a)(2 − (1 − a)) with no subtraction from 1. The clock rate's square root is rewritten exactly as (√r − 1)²(√r + 2) − 2(1 − a), with √r − 1 worked out as (r − 1)/(√r + 1), so nothing near 3 gets subtracted.

### Newton's gravity fails there

Problem: EMMA moves bodies by Newton's gravity with a small correction from relativity. At 1.00004 GM/c² that's nowhere near right: Newton's gravity has no innermost stable orbit and no slowed clocks.

Decision: Miller's planet follows its exact circular orbit, placed from the time after every step instead of moved by gravity. It weighs nothing, so it pulls on nothing, and collisions leave it alone. Thorne doesn't give its mass or size, so it's drawn as a marker.

### Time

The planet goes round in 1.72 hours. The scene runs at ten minutes a second, so one orbit takes about ten seconds on screen, with a step of 30 seconds.

### Coordinates that cross the horizon

Problem: the usual coordinates for a spinning hole, Boyer-Lindquist, break down at the horizon. Some parts of the metric grow without limit there, and a ray's angle round the hole winds up without limit as it gets close. They also use a radius and two angles, and the ray tracer works in x, y and z.

Decision: Kerr-Schild coordinates (Visser 2007). Far from the hole they're ordinary x, y, z. Near it the metric is flat space plus one extra piece, f l l, with

```
f = 2 r³ / (r⁴ + a² z²)
l = ((r x + a y) / (r² + a²), (r y − a x) / (r² + a²), z / r)
```

and nothing in them blows up at the horizon. r is still the Boyer-Lindquist radius, found from x, y and z; in the equator it's √(x² + y² − a²). With the light's energy set to 1, H becomes (|p|² − 1 − f (1 + l·p)²) / 2, where p is the momentum's three space parts.

### Following light backward

Problem: in these coordinates a ray can cross the horizon only going forward in time. Followed backward, a ray that fell in would wind round the hole faster and faster without ever reaching it.

Decision: run time forward round a hole spinning the other way. Reversing time turns a hole spinning one way into one spinning the other, and the light's path through space stays the same, traced in reverse. So each pixel's ray starts at the eye, heads out along the pixel's direction, and is followed forward in time round spin −a. Its angular momentum round the axis then has the wrong sign for the real light, so the impact parameter is read with its sign flipped. The gas belongs to the real hole and keeps +a.

### Steps measured in distance

Problem: the first build stepped each ray by a fixed share of r in its own parameter. Near the horizon of a fast-spinning hole, light going round with the spin covers many units of distance per unit of that parameter, so the steps jumped straight across the gap between the photon orbit and the horizon, which is 0.011 GM/c² wide at spin 0.998. The flattened edge came out at 2.19 instead of 2.11, at every spin near 1.

Decision: each step moves the ray 5% of r through space, and at least 0.01 GM/c². Dividing that distance by how fast the ray is moving through space at that moment gives the step in the ray's parameter. Traced in doubles, the edges now land within 0.002 of the photon orbits, at spin 0.998 too (2.1109).

### A budget of steps

Problem: light just outside the flattened edge goes round the hole several times before it leaves, and every step costs time for every pixel. A ray still going when its steps run out is drawn black, so a small budget puts the edge too far out. At spin 0.9999 the edge landed 3.5 pixels out with 600 steps, 1.3 with 1200, 0.43 with 2400, 0.10 with 4800 and 0.01 with 9600.

Decision: 2400 steps. Rays also stop once they're inside the photon orbit going with the spin, the smallest any spinning hole has. Light that escapes turns round outside its own photon orbit, and none is smaller than that one, so a ray inside it can only fall in. Stopping it there saves the steps that light just inside the edge would spend circling before it falls.

### A spin floats can hold

Problem: the graphics card works in floats, about 7 digits, and a float can't tell 1 − 10⁻¹⁴ from 1.

Decision: Gargantua is drawn at spin 1 − 10⁻⁴, 0.9999. Its flattened edge is then at b = 2.0246 instead of 2, a difference of 0.025 GM/c². At the Go to distance a pixel covers 0.053, so that's under half a pixel. Floats put the edge exactly where doubles with the same 2400 steps do, which means the step budget limits the picture and the precision doesn't. With both effects together, the edge is drawn about 0.9 pixels from Thorne's. The spin and its shortfall go to the card separately, so 1 − a² and the clock rate keep their digits, as in the engine.

### Miller's planet in a picture drawn at another spin

Problem: Miller's real orbit, 1 + 3.76 × 10⁻⁵, lies inside the horizon of a hole spinning at 0.9999, which is at 1.0141.

Decision: draw the planet as far outside the drawn hole's innermost stable orbit, as a share of the gap between that orbit and the horizon, as it really is outside Gargantua's. That share is 1.10. At 0.9999 the horizon is at 1.0141 and the innermost stable orbit at 1.0785, so the planet is drawn at r = 1.085, where a clock runs about 28 times slow instead of 61,362. The tooltip still gives the real clock.

Shifted like the gas's light, by its slow clock and its motion, the planet's light came out about a million times dimmer than the disk from most directions, and black on the disk's brightness curve. So it's drawn as a marker: a sphere 3 pixels in radius from wherever the camera is, in its marker's blue, brighter on the side facing the hole, with no shift. Its light still reaches the eye along the bent paths, so where it shows up is where the hole's gravity puts it.

### The disk's brightness on screen

Problem: near the maximum spin the disk's brightness peaks close to r = 1.5 and falls as 1/r³, ending about 10,000 times dimmer at the outer edge. EMMA's other disk goes through 1 − exp(−x), which shows a range of about 20. On that curve everything past r ≈ 4 came out black, and because the disk hides what's behind it, Gargantua looked like a black eye-shaped band with one bright spot.

Decision: the spinning hole's disk goes through a logarithmic curve, like a photograph's. Its peak is full brightness and 10⁻⁴ of the peak is black. Colors stay as the physics gives them; only the ratios between brightnesses on screen are squeezed.

### The two looks

Problem: both Thorne's hole and the film's are worth seeing.

Decision: the Black holes tab switches between Thorne's spin and the film's look, spin 0.6 with the Doppler and gravitational shifts off (James et al. 2015). With the shifts off, the disk is evenly bright and shows the gas's own color. The shadow is still the 0.6 hole's, flattened a little.

### Bend light off

With Bend light off, a spinning hole is drawn by the straight-line code, since without bending there's nothing for the spin to change.

## Things to try

1. Pick Gargantua (Interstellar) and hover over Miller's planet. Its clock line says one hour there is seven years far away.
2. Watch it go round once in about ten seconds. That's 1.72 hours on a far-away clock, and a tenth of a second on the planet's own: 1.72 hours divided by 61,362.
3. Hover over Gargantua. Its horizon is about 148 million km, its spin falls short of the maximum by 1 part in 10¹⁴, and the tooltip gives the shadow's two edges.
4. Go to Gargantua. The shadow is flattened on one side, and the disk is whiter and brighter on that side, where the gas comes toward you. Miller's planet is the small blue dot near the flattened edge.
5. Switch to the film's look. The shadow rounds out and the disk turns evenly bright.
6. Turn Doppler off with Thorne's spin. The disk's two sides even out, and the whole disk stays redder than its gas, because its clocks run slow.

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
| Frame dragging | A spinning mass pulling space, and everything in it, round with it |
| Photon orbit | A circle on which light orbits a hole; unstable, so light near it either escapes or falls in |
| Shadow | The dark patch a hole casts on the light behind it, bounded by light that only just escapes the photon orbits |
| Impact parameter | b = L/E: how far to the side of the hole light would pass if it went straight |
| Null geodesic | The path light takes through curved spacetime |
| Kerr-Schild coordinates | x, y, z for a spinning hole that stay well behaved at the horizon |
| Hamiltonian | A quantity whose changes give a ray's equations of motion; 0 for light |
| Runge-Kutta | A way of stepping equations of motion that samples their rates several times per step |
| Page-Thorne disk | A thin disk round a spinning hole, its brightness worked out by Page & Thorne (1974) |

## Sources

- K. S. Thorne (2014), *The Science of Interstellar*, W. W. Norton: Gargantua's mass and spin, one hour on Miller's planet being seven years, and its period of about 1.7 hours. Quoted from the book's excerpt on space.com.
- J. M. Bardeen, W. H. Press & S. A. Teukolsky (1972), ApJ 178, 347: the innermost stable circular orbit of a spinning hole, and the circular orbits' speeds and clocks.
- J. M. Bardeen (1973), "Timelike and null geodesics in the Kerr metric", in *Black Holes* (Les Houches), Gordon and Breach: the shadow's edge.
- E. Teo (2003), General Relativity and Gravitation 35, 1909: spherical photon orbits round a spinning hole, and the impact parameter formula.
- D. N. Page & K. S. Thorne (1974), ApJ 191, 499: the thin disk's brightness.
- K. S. Thorne (1974), ApJ 191, 507: spin 0.998, and the innermost stable orbit there.
- M. Visser (2007), "The Kerr spacetime: a brief introduction", arXiv 0706.0622: the Kerr metric in Kerr-Schild coordinates.
- O. James, E. von Tunzelmann, P. Franklin & K. S. Thorne (2015), Classical and Quantum Gravity 32, 065001: how the film's images of Gargantua were made, at spin 0.6.
- J.-P. Luminet (2015), "The Warped Science of Interstellar", arXiv 1503.08305: the anemic disk at about the Sun's surface temperature, and the shifts the film left out.
- IAU 2015 Resolution B3: the Sun's nominal surface temperature, 5,772 K, and GM/c³ for the Sun, 4.925490947 microseconds.
