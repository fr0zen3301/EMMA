# EMMA

EMMA (Engine for Multi-body Mechanics and Astrophysics) is a real-time gravity simulator written in C++. Every body pulls on every other body through Newton's law of gravity, and EMMA works out where they all go, frame by frame. It draws the result with [SFML 3](https://www.sfml-dev.org/learn/) and puts the controls in a [Dear ImGui](https://github.com/ocornut/imgui) sidebar.

Everything runs in real units: distances in astronomical units (AU), masses in solar masses and time in days. The solar system starts from the planets' real positions today, downloaded from NASA JPL's Horizons service, so Earth takes a year to go around the Sun and the Moon takes 27.3 days to go around Earth. A drift readout shows how well the simulation is holding up. In a perfect simulation, total energy and angular momentum never change, and the readout shows how far they have moved.

## What you can do

- Watch the Sun, the eight planets and the Moon carry on from where they are today, or switch to Alpha Centauri A and B, a real pair of stars on an 80-year orbit.
- Switch to Sgr A* and the S-stars. Sgr A*, the black hole at the center of the Milky Way, is a real body there, and it pulls S2, S29, S38 and S55 along the orbits the GRAVITY instrument measured. The view starts from Earth, so the orbits look the way GRAVITY sees them. S2 swings 120 AU from the hole at 7,700 km/s.
- Watch orbits turn a little every lap, as general relativity says they should: 43 arcseconds a century for Mercury and 12 arcminutes a lap for S2. Relativity is on by default, and the Exaggerate slider multiplies it up to 100 times, enough to turn an orbit into a rosette.
- Watch a spinning black hole drag space round with it: the orbits near it slowly turn about its spin axis, the Lense-Thirring effect, checked against the 31 milliarcseconds a year the LAGEOS satellites show round the Earth. Details in `docs/lense-thirring.md`.
- Add a black hole of 1 to 100 billion solar masses, spinning or not. The top of the range is past TON 618, the heaviest measured. It swallows whatever touches its horizon and keeps its own name, even when what fell in was heavier.
- Add a neutron star of 1.17 to 2.3 solar masses, 24 km across. Up close it's ray traced: light from its far side bends into view, its two hot caps turn with it, and its magnetic field lines and pulsar beams can be drawn on as a diagram. Pushed over 2.3 solar masses, it collapses into a black hole.
- Switch to the neutron star merger: GW170817's two stars, 100 km apart. Gravitational waves drain their orbit at the rate general relativity predicts, so they spiral together in under half a second and leave a 2.73 solar-mass black hole. Both stars are ray traced in one picture, and the one coming toward you looks brighter.
- Switch to the quasar 3C 273, the first quasar found: a black hole of 260 million solar masses, 550 Mpc away, with the gas clouds the GRAVITY instrument saw orbiting it at 3,000 km/s. Its jet, which moves at 99.6% of the speed of light, shows from the start as a beam coming toward you, and up close it's ray traced with a bright disk. The side of the jet coming toward Earth looks about 190,000 times brighter than the side going away, so only one side shows, and seen side-on the jet all but disappears. Details in `docs/quasars.md`.
- Switch to Gargantua, the black hole from Interstellar, as Kip Thorne worked it out: 100 million solar masses, spinning within one part in 10¹⁴ of the fastest a black hole can, with Miller's planet on the exact orbit where one hour lasts seven years far away. Hover over the planet to see its clock. Up close it's ray traced along a spinning hole's own light paths: the shadow is flattened on one side and the disk shines brighter on the side coming toward you. A switch shows it the way the film did. Details in `docs/gargantua.md`.
- See the real night sky behind everything: NASA's Deep Star Maps, drawn from 1.7 billion stars, with the glowing hydrogen of nebulae such as Orion's and Carina's added from a full-sky H-alpha map. Black holes and neutron stars bend it. Names on it mark the Magellanic Clouds, the Andromeda Galaxy, the quasar 3C 273, bright nebulae and the brightest stars.
- Bend the grid into a sheet that dips where clocks run slower. That's the time part of spacetime's curvature, which is what holds orbits. The sheet is drawn as someone falling freely with the middle of the view would see it, and the sidebar says how slow a clock there runs: exactly, outside a body that doesn't spin, and with general relativity's answer for a ball of even density inside one. Details in `docs/spacetime-grid.md`.
- Add a body anywhere, in the galaxy view too. A click places it. Pressing and dragging sets its speed and direction, and a dashed line shows where it will go before you let go.
- Pick Circular orbit and a click puts the new body on a circular orbit around whatever dominates gravity at that spot. That is the Sun almost everywhere, and Earth when you click close to Earth.
- Run in real time (one second per second, in step with your computer's clock) or at any speed from 0.1 milliseconds per second up to ten years per second. You can also pause, or step one frame at a time.
- Pick the integrator: velocity Verlet, which is fast and keeps energy steady over the long run, or IAS15, which aims for errors near the rounding limit of a double.
- Zoom from the Earth and Moon out to about 48 kiloparsecs, far enough to fit the Galactic center in the view, turn the view to see how the orbits tilt, follow any planet, and hover over any body to see its mass, radius, distance and speed.
- Switch on the galaxy view to watch the planets trace stretched helices as the solar system moves through the Milky Way at 247 km/s, or slow the Sun down until their paths start to loop.
- See what the Sun's curving path does to the sky: as the Galaxy turns its velocity, every quasar creeps toward Sagittarius by about 5 millionths of an arcsecond a year. 3C 273's tooltip gives its drift, and the tests set EMMA's number beside what Gaia measured from 2.8 million quasars in DR4. Details in `docs/quasar-drift.md`.
- Zoom in on the Sun, a planet or the Moon to see its real surface, turned the way it faces at the simulated moment and lit by the Sun: Earth's city lights on its night side and its clouds, the Moon's craters along the line between day and night, and Saturn's rings with their shadows.
- Go to Sgr A*, the black hole at the Galactic center, and see it ray traced: every pixel's light is followed backward through the curved space around the hole. Show it with the dim gas it really has, with a thin glowing disk, or with only the starfield bent around it, and switch the bending off to see what gravity does.

## Controls

| Input | Action |
|-------|--------|
| Left click on empty space | Place a body with the sidebar's settings |
| Double-click a body | Follow it: the view glides to it and stays on it |
| Left drag | Launch a body: the arrow's length is the speed and its angle the direction |
| Esc | Cancel a launch |
| Right drag | Turn the view around the point it looks at |
| Shift + right drag, or middle drag | Pan |
| Scroll | Zoom toward the cursor. Scrolling in over a body follows it, so the zoom heads for it and stops where the whole body fills the view |
| Space | Pause or resume |
| N | Step one frame |
| F | Fit the view to the current system |
| T | Look straight down on the ecliptic |

Speeds are measured relative to the body that dominates gravity where you click, so a launch next to Earth moves along with Earth.

## The interface

The top of the sidebar is always on show. It has Pause and Step, a Real time switch for the solar system, the speed slider, and the system picker with a Reset button beside it. Below the picker, a line says where the solar system's starting positions came from. The ? button in the corner lists the keyboard and mouse shortcuts.

The rest of the sidebar is split into tabs:

- Add sets up the next body you add. A list picks a planet or star, a black hole of 1 to 100 billion solar masses with a spin from 0 to 0.998, or a neutron star of 1.17 to 2.3 solar masses. A swatch shows the color and class the body will get, anywhere from a rocky body up to an O-type star. A second switch picks a circular orbit or a custom launch, and the speed and direction controls appear only for a custom launch.
- View has Follow, which keeps a named body in the middle of the view, the Fit view and Top view buttons, and switches for trails, labels and the grid. Bend the grid turns the grid into a spacetime sheet, with a Depth slider. The Sky slider dims the background sky and its names, down to off. For the solar system there's also the galaxy view, with a slider for the Sun's speed and how far the Sun has moved.
- Physics picks the integrator, velocity Verlet (the default) or IAS15, and switches general relativity on and off, with an Exaggerate slider that multiplies it by up to 100. With relativity on, Gravitational waves drains tight orbits, with its own Exaggerate slider up to a million times. Changing any of these starts the drift readout from a new baseline. Below them are the drift readouts, with a graph of the last 30 seconds, the energy the waves have carried off (which the drift counts back in), the body count and the frame rate.
- Neutron stars appears whenever a neutron star is on show. Its Go to button follows the first named one from 10 of its radii away, and switches turn on and off light bending, the Doppler effect, the drawn star's turning, a camera's glare, and the field lines. Only the neutron star that looks biggest is ray traced, together with a second one if it's close; the others are drawn as discs.
- Black holes appears whenever a black hole is on show. Its Go to button jumps to the named one, which is Sgr A* in both the solar system and the S-stars preset. In the quasar scene it's 3C 273, looked at from Earth's direction. A switch picks how black holes look: Sgr A*'s gas as observed (the default), a thin disk (the default in the quasar and Gargantua scenes), or no disk. There are also switches for light bending and the Doppler effect, a Jet switch in the quasar scene, a switch between Thorne's spin and the film's look in the Gargantua scene, and a brightness slider. Only the hole that looks biggest is ray traced; the others are drawn as markers.

To clear the scene, pick Empty space.

The status bar along the bottom shows how wide the view is at the point the camera looks at, the cursor's position on the grid, the date and the size of the time step. Distances are in AU, and in parsecs and light-years once the view is wider than 100,000 AU. In real time the date includes your local time of day; outside the solar system it shows the time elapsed instead. When a step is split into pieces, the status bar also shows how many.

## The physics

### Units

EMMA uses the units astronomers use for the solar system. One astronomical unit (AU) is 149,597,870.7 km, roughly the average distance between Earth and the Sun. Masses are in solar masses (M☉), so the Sun's mass is 1, and time is in days. In these units the numbers stay close to 1: Earth orbits at about 1 AU and Neptune at about 30, instead of hundreds of millions of kilometers.

The gravitational constant then becomes G = k², where k = 0.01720209895 is the Gaussian gravitational constant. That gives G = 2.959 × 10⁻⁴ AU³ M☉⁻¹ day⁻². The interface converts to km/s and to Earth, Jupiter or solar masses for display.

### Starting positions

When EMMA starts, it asks JPL Horizons for the position and velocity of the Sun, each planet and the Moon at 00:00 UTC today. The numbers are measured from the solar system's barycenter, which is the center of mass of the whole system, in the J2000 ecliptic frame: x and y lie in the ecliptic plane, the plane of Earth's orbit, with x pointing toward the March equinox, and z is the height above or below that plane. Horizons computes them from DE441, JPL's planetary ephemeris: a model that gives the position of each planet and moon at any moment. For Mars and the outer planets, EMMA asks for the barycenter of the planet together with its moons, which matches the masses it uses for them: each one includes the planet's moons.

The ten requests take a few seconds, and the solar system waits, paused, until they finish. EMMA saves the result in the system's temporary folder, so a second start on the same day needs no network.

Without a connection, EMMA starts from the last positions it saved. If it has never downloaded any, it starts from average orbits for 1 January 2000 (mean orbital elements). These keep each orbit's tilt (its inclination) and the line where it crosses the ecliptic (its ascending node), so Mercury's orbit sits 7° out of the plane and the Moon's about 5°. The sidebar says which start it used and offers to try the download again.

### Integration

EMMA moves time forward in fixed steps. The base step is 0.1 day for the solar system (about 880 steps per orbit of Mercury) and 1 day for Alpha Centauri. When time runs slowly, the step shrinks to one frame's worth of time, 10 minutes at 10 hours per second, so bodies glide instead of jumping. In real time it shrinks to a fraction of a second.

An integrator carries the bodies through each step, and the sidebar picks one of two: velocity Verlet, the default, or IAS15. Either one can split a step into as many as 4,096 smaller pieces. After every piece, EMMA merges any bodies that touched and records trail points. A body gets a new trail point each time its direction of travel has turned by 2°, so tight loops and wide orbits both draw as smooth curves.

Each frame runs as many base steps as the chosen speed needs. If that would take too long, EMMA drops the backlog and shows "Running behind" instead of freezing the window.

#### Velocity Verlet

Each piece does three things:

1. Drift: move every body by v·dt + ½·a·dt², using its velocity v and acceleration a.
2. Work out the accelerations again at the new positions.
3. Kick: update every velocity using the average of the old and new accelerations.

Verlet is symplectic. In practice that means its energy error rises and falls around a fixed value and never builds up. With simpler methods such as Euler steps, the error builds up and planets slowly spiral away. EMMA works out a new body's acceleration before its first step, so new bodies get Verlet's full (second-order) accuracy from their very first step.

Close passes need smaller steps. A single long step through a near miss would jump past the closest point and send the pair apart faster than it arrived, which looks like the bodies pushing each other away. So before each piece of a step, EMMA works out two times for every pair of bodies. One is the pair's dynamical time, √(r³ / G(m₁ + m₂)), which sets how quickly the two can swing around each other. The other is the time the pair needs to close the gap at its current speed. A piece can last at most 3% of the shortest of these times.

Away from close passes, that rule allows the whole base step in one piece, so Verlet keeps its long-run energy behavior. During a close pass the step splits into smaller pieces, and the status bar shows the count. Above 64 bodies, checking every pair would cost more than the forces themselves, so EMMA instead sizes the pieces from how fast each body's acceleration changed over the previous piece. Right after a load, a new body or a merge there is no previous piece, so that one piece uses the pairwise check. The dashed predicted path always uses Verlet with this rule, whichever integrator moves the bodies.

#### IAS15

IAS15 (Rein & Spiegel 2015) is a 15th-order integrator that aims for errors near the rounding limit of a double. Over each piece it writes every body's acceleration as a polynomial in time. It works out the forces at the start of the piece and at seven moments spread across it (Gauss-Radau spacing), fits the polynomial to them, and repeats until the fit stops changing. Then it moves every body along the polynomial to the end of the piece.

IAS15 picks its own piece length from the polynomial's highest term, which shows how quickly the forces are changing. When a piece turns out far too long, it redoes it shorter, and from one piece to the next it grows by at most four times. A piece never runs past the end of the base step. Each piece costs at least 8 force calculations instead of Verlet's one, so IAS15 is slower, but through a close pass its energy error stays far smaller than Verlet's.

Above 64 bodies, EMMA switches from IAS15 to Verlet by itself, and the sidebar says so. IAS15 is built for exact forces, and the approximate ones from the Barnes-Hut tree (see Forces) would make it take far shorter pieces.

### Forces

Up to 64 bodies, EMMA adds up the pull between every pair directly, once per pair. That is exact, and at this size it is faster than building a tree. Above 64 bodies it switches to a Barnes-Hut octree, which splits space into nested cubes and treats a distant group of bodies as a single point mass at the group's center of mass. With an opening angle of 0.5, a group counts as distant when it is less than half as wide as its distance from the body being pulled. That brings the cost down from N² to about N log N. The tree is stored in one flat array that gets reused every step.

Gravity is softened very slightly (Plummer softening), so the force can't divide by zero when two bodies sit at the same point. Each pair is softened by the smaller of 10⁻⁷ AU (about 15 km) and 1% of the two bodies' radii added up: 15 km for anything with a planet or an ordinary star in it, 0.24 km for two neutron stars, which touch at 24 km. In practice the force is plain Newtonian gravity. Above 64 bodies the Barnes-Hut tree uses 15 km for every pair. The energy readout uses the potential energy that goes with exactly this softened force.

### General relativity

Newton's gravity gives closed ellipses. In Einstein's, each ellipse turns a little in its own plane every lap, by

```
Δω = 6π G M / (c² a (1 − e²))
```

where M is both masses together, a the semi-major axis and e the eccentricity. For Mercury that's 0.1035″ a lap, or 43″ a century, the anomaly Newton's gravity couldn't explain and Einstein's could. For S2 around Sgr A* it's 12.2′ a lap, which GRAVITY measured.

EMMA gets this turn from one extra potential between every pair of bodies:

```
U = −3 G² m₁ m₂ (m₁ + m₂) / (c² r²)
```

For a light body around a heavy one, this is Nobili & Roxburgh's (1986) potential. It turns orbits by exactly the amount above, to first order in GM/(c²r), whatever the two masses are. It doesn't reproduce relativity's other effects on an orbit, such as the change to its period. Because it depends only on positions (the full post-Newtonian force also depends on velocities), Verlet stays symplectic, and the energy readout, which includes this potential, stays exact.

The Exaggerate slider multiplies the potential. GRAVITY's fits scale their relativistic terms by a similar factor, f_SP, and their four-star fit gives 0.997 ± 0.144. Above 64 bodies the extra pull acts only between pairs that include one of the 16 heaviest bodies, which keeps the cost from going back up to N². Details in `docs/relativity.md`.

### Frame dragging

A spinning black hole drags space round with it. EMMA adds the pull this gives a light body near it, from the IERS Conventions (2010):

```
a = 2 G M / (c² r³) [ 3/r² (r × v)(r · j) + v × j ]
```

where j = a* G M / c is the hole's angular momentum per unit mass, along its spin axis. The pull is square to the body's velocity, so it does no work: it turns an orbit's plane about the spin axis at 2 G J / (c² a³ (1 − e²)^(3/2)), Lense and Thirring's rate, and turns its pericenter backward. The hole feels the opposite pull, so momentum is kept. It scales with the Exaggerate slider and goes off with relativity. Only black holes drag, and EMMA's Sgr A* doesn't spin. Details in `docs/lense-thirring.md`.

### Gravitational waves

Two masses in orbit send out gravitational waves, and the waves carry the orbit's energy away. EMMA adds the pull that does this, the leading (2.5 post-Newtonian) radiation-reaction term in harmonic coordinates, between every pair. On a circular orbit it takes energy away at exactly the rate Peters (1964) worked out, so a pair 100 km apart with GW170817's masses touches 0.4 s later. From 24 Hz, where LIGO started hearing GW170817, Peters' formula gives 102 s; LIGO heard about 100. The pull depends on the bodies' speeds, so Verlet guesses each speed at the end of a piece while it works out the new pull, and IAS15 moves the speeds along its curve. The energy the waves carry off is added up after every piece and counted back into the drift readout. For the planets the effect is far too small to see: Peters' formula gives Mercury about 10²² years to spiral into the Sun.

### Neutron stars

A neutron star is a body of its own type, `BodyType::NeutronStar`: 12 km in radius at every mass, the radius NICER's pulsars and GW170817 point to. Over 2.3 solar masses, the most one can hold up, it collapses into a black hole. Up close, the one that looks biggest is ray traced the same way as a black hole, but its rays stop at its surface: light from its far side bends round into view, and its surface is drawn redshifted by its gravity, with two hot caps at its magnetic poles and a grid that turns with it. A second neutron star close by is traced in the same picture, each ray bent by both stars' pulls added together. Field lines and beams, when switched on, are dipole field lines, r = L sin²θ, drawn as a diagram: a field has no color, and pulsar beams are radio waves.

### Black holes

A black hole is a body of its own type, `BodyType::BlackHole`. Its radius is its event horizon, r₊ = GM/c² (1 + √(1 − a*²)). For a hole that doesn't spin (a* = 0) that's the Schwarzschild radius, 2GM/c², and it shrinks to 0.53 of that at a* = 0.998, the fastest a hole can spin up by swallowing a disk (Thorne 1974). A hole pulls like any other mass, relativistic term included. Only the hole that looks biggest on screen is ray traced. A hole that doesn't spin is traced with the light-ray equation in `docs/black-hole.md`. A spinning one is traced along the full light paths of a Kerr hole, followed in Kerr-Schild coordinates, so its shadow is flattened on one side and its thin disk shines with Page and Thorne's brightness (`docs/gargantua.md`).

### Quasars

A quasar is a supermassive black hole swallowing gas fast enough to outshine its galaxy. The quasar scene is 3C 273, from the GRAVITY instrument's 2018 measurements: a hole of 2.6 × 10⁸ solar masses, and 48 gas clouds of its broad-line region on circular orbits around it, from 0.23 of their mean radius of 145 light-days outward, tipped up to 45° from the disk. The hole's axis, which its disk and its jet share, is 12° from our line of sight. The clouds have no mass.

The jet moves with a Lorentz factor of 11. Up close, the ray tracer adds its light along every ray, multiplied by the Doppler factor δ = 1/(Γ (1 − β cos θ)) to the power 2 + α, where θ is the angle between the jet's motion and the light's way to the eye and α = 0.8 is the jet's spectral index. That's why the side coming toward us outshines the other, and why the jet fades seen side-on. Farther out, while the hole isn't ray traced, the jet is a beam 0.5 parsecs long each way, each side brightened by the same factor for its angle to the eye, on a logarithmic curve six factors of ten deep, with a glow at the hole for the quasar's own light. The hole's tooltip compares its light at 5,100 Å with its Eddington luminosity, 4π G M m_p c / σ_T, the brightest it can shine before its light pushes the gas away. Details in `docs/quasars.md`.

### Quasar drift

The Sun's velocity turns as it goes round the Galaxy, at v²/R₀ = 2.426 × 10⁻¹⁰ m/s² for EMMA's 247 km/s and 8.15 kpc. Aberration shifts every source toward the velocity by v/c, so as the velocity turns, every source drifts across the sky at a/c, 5.27 microarcseconds a year, toward the Galactic center: μ = g − (g · u) u for a source in direction u. 3C 273, 81.5° from the center, drifts at 5.21. Gaia's EDR3 measured 5.05 ± 0.35, within one sigma of EMMA's number; DR4 measured 5.83 ± 0.14, four sigma above it, from a Sun that doesn't move on a perfect circle in a Galaxy with a bar and spiral arms. Details in `docs/quasar-drift.md`.

### The galaxy view

The simulation always runs around the solar system's barycenter, which stays at rest. The galaxy view changes only the picture. It turns everything from ecliptic coordinates into Galactic coordinates, where the grid is the plane of the Milky Way, and slides each point along the Sun's path to where the Sun was at the moment the point was recorded. That path is a circle around the Galactic center, 8.15 kpc away, at the Sun's speed. That is why every trail point carries a time. The orbits themselves don't change: Newton's laws are the same when the whole system moves at a steady speed, and the Galaxy's pull, which bends that motion into a circle, is almost exactly the same on every body. So this is the same motion seen from the Galaxy's frame.

The Sun moves at 247 km/s around the Galactic center, plus a small drift toward the center and out of the plane, about 52 AU a year. Its path points about 61° out of the plane of the planets' orbits, so at the real speed every planet traces a long, stretched helix. A path only loops when the planet's own speed is larger than the part of the Sun's velocity that lies in its orbital plane, about half of it. The slider lets you lower the Sun's speed to see that.

### Collisions

Bodies merge when their surfaces touch. The check follows each pair along the path both moved during the step, so a fast body can't jump through another between two steps. To keep this quick, EMMA first sorts the bodies along the x axis and only runs the exact check on pairs whose paths overlap there. A merge keeps the total mass and momentum, places the new body at the pair's center of mass, and shows a short ring. The heavier body keeps its name and color.

A neutron star that grows past 2.3 solar masses, by a merge or by swallowing something, collapses into a black hole of the same mass.

A black hole merges when something touches its horizon. It always survives, even when what fell in was heavier: it keeps its name, type and spin, and its horizon grows with the new mass. The spin doesn't change, although in reality whatever falls in carries angular momentum, and two holes that merge leave one spinning at about 0.7.

### Sizes and colors

Bodies from the presets use their measured radius and color. A body you add gets its radius and color from its mass:

| Mass | Class | Radius | Color |
|------|-------|--------|-------|
| below 2 Earth masses | rocky body | R ∝ M^0.28 | grey |
| up to 0.41 Jupiter masses | Neptune-like planet | R ∝ M^0.59 | pale blue |
| up to 13 Jupiter masses | gas giant | about one Jupiter radius | tan |
| up to 0.08 solar masses | brown dwarf | about one Jupiter radius | blackbody, 800 to 2,300 K |
| 0.08 solar masses and up | main-sequence star | R ∝ M^0.8, or M^0.57 above 1 M☉ | blackbody at its surface temperature |
| any mass, with Black hole ticked | stellar-mass (under 100 M☉), intermediate-mass, or supermassive (10⁵ M☉ and up) | its event horizon | a shadow in a glowing ring |
| 1.17 to 2.3 M☉, with Neutron star picked | neutron star | 12 km | blue-white, a blackbody at 40,000 K (real ones are hotter still) |

The planet and brown dwarf radii follow Chen & Kipping (2017). A star's surface temperature comes from the main-sequence mass-luminosity relation and the Stefan-Boltzmann law, and its color is that of a blackbody (an ideal glowing object) at that temperature. A 0.1 M☉ red dwarf comes out near 2,700 K and orange-red, the Sun at 5,772 K and nearly white, and a 10 M☉ star near 24,000 K and blue. The sidebar and tooltips name the spectral type.

At solar-system scale a planet is much smaller than a pixel, so every body is drawn at least as large as a marker that grows with the logarithm of its mass. Zoom in far enough and the true size takes over. From there, once a body is at least 3 px in radius, EMMA draws its real surface from a map in `textures`, as a sphere flattened by the body's real flattening, turned by the IAU's model of where its pole points and how fast it spins, and lit from the Sun's direction.

### The sky

The background is the real sky, from `textures/sky.jpg`: NASA's Deep Star Maps 2020, drawn from 1.7 billion stars in the Hipparcos-2, Tycho-2 and Gaia DR2 catalogs, with Finkbeiner's (2003) full-sky H-alpha map added for the glowing hydrogen of nebulae. It's turned into Galactic coordinates with the same matrix as `Galaxy.hpp`, at 8192 × 4096, about one texel per screen pixel, and comes with the repository, so nothing has to be run to see it. A shader draws it, and the ray tracer reads the same map, so black holes and neutron stars bend the real Milky Way. It turns with the view but stays put while you pan and zoom, as real stars would at their distance. 21 names are drawn on it, each placed from its catalog position through the same matrix, and hidden while a ray-traced picture bends the view or the camera is more than about 2,000 AU from the Sun.

The sky is painted from wherever the camera is. The 22,152 Hipparcos stars within 100 pc are taken out of the image and painted back from the camera's place, so they shift and change brightness as it moves, and the Sun shows as a star from other scenes. Between 100 and 900 pc from the Sun the photographed sky fades into a Milky Way painted from where the camera is: ESA's face-on picture of the Galaxy, built on Gaia's results, for the disk's arms, bar and colors, and a published model of the Galaxy (McMillan 2017's bulge, disks and gas, with the star cluster round Sgr A* from Schödel et al. 2014) for its thickness, its dust and the cluster, each line of sight's light added up through the dust, its brightness matched to the photo's band as seen from the Sun. From outside you see the spiral, and the galaxy view draws the Sun's orbit round Sgr A* on it; near Sgr A* the sky is the inside of that cluster. Details in `docs/galaxy-model.md`.

## Accuracy and limits

- A body you add starts on the grid, the plane parallel to the ecliptic through the point the camera looks at, and its launch velocity lies in that plane. In the galaxy view, where the grid is the Galactic plane, it starts on the ecliptic through that point instead, drawn faintly while you place it. When you look at the plane edge-on there is nothing to click on, so turn the view first.
- Gravity is Newtonian plus general relativity's periastron precession, which turns Mercury's orbit 43 arcseconds a century and S2's 12 arcminutes a lap. Relativity's other effects are left out, including its small change to orbital periods and the redshift of S2's light. The dragging of space is there only round spinning black holes.
- Offline, the planets start from mean Keplerian elements, good to a fraction of a degree around the year 2000.
- The galaxy view moves the Sun on a circle around the Galactic center. The Sun's small drifts toward the center and out of the Galactic plane stay straight lines, though they are really slow oscillations tens of millions of years long.
- With Verlet, a split step isn't symplectic, so each close pass leaves a small permanent offset in the energy drift. The planets and the Moon never need split steps. IAS15 isn't symplectic either, but its error through a close pass is far smaller.
- Merges are perfectly inelastic (the two bodies stick together), so they lower the total energy. The drift readout starts from a new baseline whenever bodies are added, merged or loaded.
- In the solar system, Sgr A* is drawn but not simulated, so it pulls on nothing. Its pull would be almost the same on every body there and would only move the system as a whole, which the galaxy view already shows. In the Sgr A* and S-stars preset it's a real body. Neither version spins, though the EHT's results suggest the real one does, and its gas is a simple model of the right shape, not a simulation. The thin disk is an illustration: Sgr A* doesn't have one.
- A spinning black hole drags orbits with the leading-order pull for a light body near it. The hole's own spin doesn't change in return, so the angular momentum readout drifts a little when it drags something heavy. A hole from the Add tab spins about the grid's pole, so clicked orbits lie in its equator, where the drag can't turn the plane (`docs/lense-thirring.md`).
- Gravitational waves are the leading-order term only, so their pull is rough in the last orbits before two neutron stars touch. The stars aren't stretched by each other's tides, and a merger leaves a black hole straight away: no matter thrown out, no short-lived heavier neutron star, and no spin.
- Two neutron stars in one ray-traced picture are approximate between them: no exact formula for light near two masses exists, so each ray adds both stars' pulls, exact near each star on its own. The picture is frozen while light crosses it.
- Away from the Sun the disk's arms, bar and dust lanes seen from above are ESA's artist's impression, not a measured map, and how thick it is is a drawing choice. The dust is the model's smooth layers, so it doesn't follow the picture's lanes, the Sagittarius dwarf painted into the picture lies flat in the disk, and no stars beyond the 22,152 near ones are points, so the sky inside the cluster round Sgr A* is an even glow. Far from the Galaxy, in the merger and quasar scenes, the sky is black. Glowing gas comes only from the H-alpha map, so blue reflection nebulae are missing.
- Quasar drift comes from a Sun on a perfect circle round the Galactic center, pulled straight at it. Gaia DR4's measured acceleration is 11% larger and points 3.7° away, which EMMA's orbit doesn't model.
- 3C 273's disk is the same thin disk any hole gets, with colors chosen to look good; a real quasar's disk gives off much of its light in the ultraviolet. The jet's beaming follows the formula, but its shape and its brightness at rest are drawing choices. Up close it's drawn out to 60 Schwarzschild radii, and from farther out as a beam 0.5 parsecs long and wider than the real jet; the real one runs on for more than 100 kpc. Gravity's redshift on the jet's light is left out. The broad-line region's spread of radii is an exponential, since GRAVITY's fitted shape isn't in EMMA's sources, and sources disagree on the jet's speed and angle (`docs/quasars.md`).
- Gargantua is ray traced at spin 0.9999: the graphics card's floats can't hold Thorne's spin, and closer to 1 the shadow's flattened edge moves less than half a pixel. In that picture Miller's planet is a 3 px marker, as far outside the drawn hole's innermost stable orbit, for its share of the gap to the horizon, as it really is, and its light isn't shifted by its slow clock. It follows its exact orbit instead of being moved by gravity, weighs nothing, and in flat space sits about 5,500 km outside the horizon, where the real distance is far larger. Its mass and size aren't known. Gargantua's spin is past the 0.998 real holes are thought to reach (`docs/gargantua.md`).
- Inside a body, the clock readout treats it as a ball of even density. Real bodies are denser at the center, so their center clocks run slower than it says.
- GRAVITY gives the S-stars' orbits as osculating elements near each star's apocenter: 2010.35 for S2, 1977 for S29, 2000 for S38 and 2012 for S55. EMMA starts all four from these elements in 2017.0. S38 passed pericenter in 2003, after the date of its elements, so the 7′ its orbit turned then is missing. Only S2's mass has been measured, so S29, S38 and S55 move as test particles with no mass of their own. A star's mass is a few millionths of Sgr A*'s, so leaving it out doesn't change the orbits.

## Building

EMMA needs a C++17 compiler, CMake 3.28 or newer, and Git. If SFML 3 is installed, CMake uses it. If not, CMake downloads SFML and builds it along with Dear ImGui and ImGui-SFML, so the first configure needs an internet connection and takes a few minutes. The build copies `fonts` and `textures` next to the executable, so EMMA starts from any folder. Run a Release build: a Debug build runs the physics many times slower.

### macOS

With Homebrew:

```
brew install cmake sfml
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/nbody.app/Contents/MacOS/nbody
```

On macOS EMMA builds as an app bundle, `build/nbody.app`, so it can draw at the full resolution of a Retina screen. `open build/nbody.app` starts it too.

### Windows

Install the Build Tools for Visual Studio and tick the "Desktop development with C++" workload. That gives you the MSVC compiler, the Windows SDK, CMake and Ninja. Then open "Developer PowerShell for VS" in the project folder:

```
cmake -B build
cmake --build build --config Release
build\Release\nbody.exe
```

In VS Code, install the C/C++ and CMake Tools extensions and open the folder. When CMake Tools asks for a kit, pick the Visual Studio one ending in amd64. Set the build variant to Release, then press F7 to build and Shift+F5 to run.

Release builds on Windows open without a console window. If the font is missing, EMMA falls back to ImGui's built-in font.

### Tests

The tests build along with EMMA. The physics tests link only the engine and don't need SFML. They check that:

- the offline start puts Earth where it was on 1 January 2000
- the offline start tilts Mercury's orbit by 7° and the Moon's by about 5°, and Mercury's stays at 7° over ten years
- Earth's orbit takes one sidereal year
- energy and angular momentum stay conserved over ten simulated years
- a close pass doesn't speed bodies up
- a head-on collision keeps mass and momentum
- IAS15 passes the same four checks, and holds energy and angular momentum to 1 part in 10¹⁰ over the ten years
- IAS15 hands over to Verlet above 64 bodies
- above 64 bodies, a close pass right after bodies are added still splits the step
- the Barnes-Hut tree matches an exact sum
- each star of Alpha Centauri rules the space around it
- trails stay smooth, and their points keep their times in order
- the ecliptic to Galactic rotation is a true rotation, sends the north Galactic pole to straight up and the north ecliptic pole to l = 96.38°, b = 29.81°, and points the Sun's motion about 61° out of the ecliptic
- Greenwich points where the IAU says at J2000, Earth's axis tilts 23.44° from the ecliptic's pole, Saturn's 28.05° and the Moon's about 1.5°, and each body's axes stay at right angles after millions of degrees of spin
- Sgr A*'s horizon is 0.0849 AU; with the same ray step the shader uses, light aimed inside 2.6 Schwarzschild radii falls in, light circles the hole at 1.5, and light passing far away bends by the amount Einstein predicted; gas at the disk's inner edge moving toward you shifts its light by √2
- a black hole's horizon is Rs without spin and 0.5316 Rs at spin 0.998, and a black hole swallows a star four times its mass, keeping its name and spin while its horizon grows
- with relativity, Mercury's perihelion turns 42.98″ a century around the Sun alone, to within 1%; without relativity it doesn't turn
- in the Sgr A* preset, S2 passes pericenter in 2018.38, 120 AU from the hole at about 7,700 km/s; with IAS15, its orbit turns by relativity's 12.2′ between its 2026 and 2042 apocenters, to within 1%. The test also prints how far Verlet's own error turns the orbit at the same step
- a neutron star is 12 km across, grows when it swallows a planet, collapses into a black hole when two of them merge past 2.3 solar masses, and looks as big as general relativity says
- each pair is softened by its own length, so two touching neutron stars pull less than 0.02% too weakly
- the merger scene's pair stays circular for 10 orbits without gravitational waves; with them and Newton's gravity it shrinks from 100 to 50 km in Peters' 0.3748 s, within 1%, and the energy the waves carry off adds back up to the start to within 10⁻⁶
- from 24 Hz, Peters' formula gives GW170817 within 5% of the 100 s LIGO heard, and 1.46 and 1.27 solar masses give its chirp mass
- a pulsar's light cylinder is 47,700 km for each second of spin, and a dipole field line starts and ends on the star's surface
- the merger scene, as the app starts it, ends in one black hole of 2.73 solar masses, before Peters' time
- a catalog position turns into the right Galactic direction: Sirius at l = 227.23°, b = −8.89°
- a jet's Doppler factor matches the published one for S5 1928+738, its apparent speed peaks at √(Γ² − 1), and 3C 273's jet outshines its counterjet about 190,000 times, the same whether worked out from the ratio formula or from the two Doppler factors
- the Eddington luminosity is 1.26 × 10³¹ W per solar mass, and 3C 273's light at 5,100 Å is about a quarter of its limit
- an acceleration of 4.60566 × 10⁻¹¹ m/s² is a drift of 1 microarcsecond a year; EMMA's Sun accelerates at 2.42597 × 10⁻¹⁰ m/s², 5.267 a year; across 200 directions every drift is across the line of sight, toward the Galactic center, and the full rate times the sine of the angle from it; 3C 273 drifts 5.21; Gaia DR4's direction is within 6° of the Galactic center. The test also prints EMMA's number against EDR3's and DR4's, in sigmas
- the quasar scene puts 3C 273 at Galactic l = 289.95°, b = +64.36°, 550 Mpc out, with its axis 12° from the line of sight at position angle 222°; its clouds are on circular orbits averaging 145 light-days, and keep their distances over 30 years
- a spinning hole's innermost stable orbit is at 6 GM/c² without spin, 1.237 at 0.998 and 1 at the maximum, and GM/c³ for the Sun is 4.925490947 μs
- the orbit whose clock runs 61,362 times slow, one hour for seven years, is just outside Gargantua's innermost stable orbit and goes round in Thorne's 1.7 hours, and in the scene Miller's planet stays exactly on it
- along a spinning hole's light paths H stays 0; without spin the traced shadow's edge is at √27 GM/c²; with spin the traced edges land on the photon orbits' impact parameters, which the edge formula gives as 2 and 7 at the maximum (Bardeen 1973; Teo 2003)
- a thin disk round a spinning hole is dark inside its innermost stable orbit, matches Page and Thorne's integral to 10⁻⁶, falls as 3/(2r³) far out, and shifts light exactly as the old tracer does round a hole that doesn't spin
- at the drawn spin, 0.9999, the shadow's flattened edge is under half a pixel from the maximum's, floats put it where doubles do, and with the shader's 2400 steps it's drawn within a pixel of Thorne's
- frame dragging turns LAGEOS's node 30.6 milliarcseconds a year and its pericenter 31.4, against the published 31 and 31.6, and the pull, followed for 128 orbits, gives the same node rate within 1%; round a hole of 4.3 million Suns at spin 0.9, a tilted star's node turns at Lense and Thirring's rate for its orbit within 1%, and stays put without spin or in the equator; the pull does no work, and a pair keeps its momentum
- the Milky Way model's bulge, disks, gas and nuclear star cluster add up to McMillan's (2017) and Schödel et al.'s (2014) masses, the cluster has half its mass inside 4.2 pc as seen in projection, the thick disk is 0.12 of the thin one at the Sun, and the dust dims about 2 magnitudes per kiloparsec there; its sky is the same either side of the line to the center, the band outshines high latitudes, over 10 magnitudes of dust hide the center, the Galaxy shows from 50 kpc above, and 0.005 pc from Sgr A* the dimmest direction outshines the Sun's brightest over a hundred times; ESA's face-on picture is read the right way round (toward the Sun below the middle, longitude 90 to the left), adds up to McMillan's stars, and puts the Sun at 0.705 of its height
- the calendar reads dates correctly, and the Horizons code reads tables, JSON replies and error messages
- the clock keeps the chosen speed, pauses and steps, and lands on the right moment in real time

The view tests are a separate program, `view_tests`, because the camera and the galaxy view's frame are part of the app, and the camera measures pixels with SFML's vector and rectangle types. They use only those headers and never open a window. They check that:

- a grid point turned into a pixel and picked back lands where it started, from 20 view angles, and the target lands in the middle of the view
- clipping leaves a line in front of the eye untouched, cuts one that crosses the near plane exactly at it, and drops one that's entirely behind
- zooming at the cursor keeps the grid point under it fixed, and the distance stops at its limits
- panning keeps the grabbed grid point under the cursor, and near the horizon slides by the drag at the same height
- picking finds nothing when the view ray runs along the grid, when the grid is behind the eye, and when the ray would meet it past the pick limit
- Fit view shows the requested radius on the short side of the view
- zoomed all the way out from the Sun, the Galactic center is in view, and picking still works there and zoomed in close to the Galactic center
- in the galaxy view, the Sun's path bends toward the Galactic center by about 80 AU over 10,000 years, stays R₀ from the center a quarter of the way round, and its heading matches the path
- the bent grid's clocks lose 2.12 × 10⁻⁶ on the Sun's surface, 9.87 × 10⁻⁹ at 1 AU and 6.96 × 10⁻¹⁰ on Earth, run at exactly √(1/3) of the far rate at 1.5 Rs from a black hole, and stop at its horizon; a body's well joins its inside smoothly at the surface; and seen falling at 1 AU, the Sun's slope disappears, leaving a tide that dips along the line to the Sun and rises across it
- at the center of a 1.46 solar-mass neutron star a clock runs 29.94% slow, Schwarzschild's answer for a ball of even density, against 32.10% from the weak-field ball
- in the galaxy view, a point sent into the picture and back returns where it started, even 10,000 years on; a click on the tilted ecliptic lands where the point was drawn; and on the ordinary grid the new pick agrees with the old one

Run them from the project folder:

```
ctest --test-dir build -C Release --output-on-failure
```

## Project structure

EMMA has two parts. The engine, in `engine/`, is built as the `emma_core` library and has no graphics: it holds the physics, time, the Horizons download and the calendar, all in `namespace emma`. Its public headers are in `engine/include/emma/`, included as `"emma/Simulation.hpp"` and so on, and its source files are in `engine/src/`. The app, in `app/`, is the window, the drawing and the sidebar, built on the engine with SFML and Dear ImGui.

### Engine

| File | Role |
|------|------|
| `Simulation.hpp` / `Simulation.cpp` | Ties the parts below together for the app: loading, stepping, adding bodies and black holes, switching integrators and relativity, and queries like the dominant body, circular velocity and the predicted path |
| `World.hpp` / `World.cpp` | The bodies and where the system is in time, plus trails, kinetic energy and angular momentum |
| `Gravity.hpp` / `Gravity.cpp` | The force: exact pairwise sum or Barnes-Hut, plus general relativity's precession term, frame dragging round spinning holes and gravitational waves' pull, the potential energy that matches it, and the power the waves carry off |
| `GravitationalWaves.hpp` | The waves' pull on a pair, and Peters' formulas for how fast an orbit shrinks |
| `GalaxyModel.hpp` | The Milky Way as smooth densities of stars, gas and dust, and the light they send to a camera anywhere in it |
| `FrameDragging.hpp` | Frame dragging round a spinning mass: its pull on a light body, and how fast it turns an orbit's node and pericenter |
| `NeutronStar.hpp` | Neutron stars' radius and masses, each with its sources, and the light cylinder, polar cap and dipole field lines |
| `Integrator.hpp` | The interface every integrator implements, so `Simulation` can swap them |
| `VerletIntegrator.hpp` / `VerletIntegrator.cpp` | Velocity Verlet, split into pieces through close passes |
| `IAS15Integrator.hpp` / `IAS15Integrator.cpp` | IAS15, which picks its own piece length and aims for errors near the rounding limit |
| `Collisions.hpp` / `Collisions.cpp` | Swept contact checks and merges |
| `Presets.hpp` / `Presets.cpp` | The solar system, Alpha Centauri, Sgr A* with the S-stars, the neutron star merger, the quasar 3C 273, and Gargantua, each built as a scenario: bodies plus settings |
| `Kerr.hpp` | A spinning black hole's horizon, innermost stable orbit, circular orbits' speed and clock rate, photon orbits, the shadow's edges and the thin disk's brightness; Gargantua's numbers |
| `KerrRay.hpp` | Light paths round a spinning hole, step for step the shader's, in doubles for exact answers and in floats like the shader |
| `Quasar.hpp` | 3C 273's measured numbers, a jet's Doppler factor, apparent speed and brightness against its counterjet, the Eddington luminosity, and quasar drift with Gaia's EDR3 and DR4 measurements |
| `Clock.hpp` / `Clock.cpp` | Time: speed, pause, single steps, real time, and how many fixed steps each frame runs |
| `Body.hpp` / `Body.cpp` | A single body and its type (ordinary, black hole or neutron star), plus the mass-radius, temperature and color relations |
| `Octree.hpp` / `Octree.cpp` | Barnes-Hut tree for systems above 64 bodies |
| `Galaxy.hpp` | The Galactic frame: the ecliptic to Galactic rotation, catalog positions to Galactic directions, the Sun's velocity around the Galactic center and its acceleration, where Sgr A* is, and the sky as seen from Earth for orbits measured on it |
| `BlackHole.hpp` | Black holes: the horizon with and without spin, and light around a hole: the ray step the shader uses, and the Doppler and gravitational shifts |
| `Spin.hpp` / `Spin.cpp` | Where the Sun's, the planets' and the Moon's poles point and how they spin, from the IAU, so their surfaces face the right way |
| `Horizons.hpp` / `Horizons.cpp` | Today's positions from JPL Horizons: the requests, the JSON replies and their error messages, the parser and the cache |
| `Calendar.hpp` / `Calendar.cpp` | Julian days, calendar dates and local time |
| `Constants.hpp` | Units and physical constants |
| `Vector3D.hpp` | Header-only 3D vector |
| `engine/src/Http.hpp` / `Http.cpp` | HTTPS requests, with WinHTTP on Windows and the system curl elsewhere. Private to the engine |

### App

| File | Role |
|------|------|
| `app/main.cpp` | Window, event loop, input (click, drag-launch, turn, pan, zoom, follow), the drift readout and the background Horizons download |
| `app/Camera.hpp` | Orbit camera: projects AU onto pixels with perspective and picks points on the grid under the cursor, with turn, pan and zoom |
| `app/SceneFrame.hpp` | Places simulation points in the picture: as they are, or in Galactic coordinates moving with the Sun |
| `app/SpacetimeSheet.hpp` | The bent grid's math: each mass's well, how much a clock lags (exactly for the nearest body), and the sheet seen falling with the middle of the view |
| `app/Renderer.hpp` / `Renderer.cpp` | The sky, grid, trails, bodies, merge rings, predicted path, launch arrow and the Sun's heading; black holes and neutron stars, ray traced up close |
| `app/BlackHoleShader.hpp` | The fragment shader that ray traces black holes, spinning ones included, and neutron stars against the sky map |
| `app/SkyShader.hpp` | The fragment shader that draws the background sky from `textures/sky.jpg` |
| `app/GalaxySkyShader.hpp` | The fragment shader that paints the model Milky Way as seen from the camera, for the sky away from the Sun |
| `app/SkyLabels.hpp` | The names on the sky, with their catalog positions |
| `app/SurfaceShader.hpp` | The fragment shader that draws a body's real surface, with Earth's night lights and clouds, the Moon's relief and Saturn's rings |
| `app/Ui.hpp` / `Ui.cpp` | Sidebar, status bar, labels, tooltips and the color theme |

### Build and tests

| File | Role |
|------|------|
| `tests/physics_tests.cpp` | Engine tests, run through CTest |
| `tests/view_tests.cpp` | Camera and galaxy-view frame tests, run through CTest. They use SFML's vector and rectangle headers but open no window |
| `CMakeLists.txt` | Build recipe: uses an installed SFML 3 or builds one, fetches ImGui and ImGui-SFML, and registers the tests |

## Data sources

- Today's positions: NASA JPL Horizons, https://ssd.jpl.nasa.gov/horizons/, computed from the DE441 ephemeris.
- Offline starting orbits: E. M. Standish, "Keplerian Elements for Approximate Positions of the Major Planets", JPL Solar System Dynamics, table 1 (epoch J2000).
- Planet and Moon masses: IAU 2009 system of astronomical constants.
- Moon's starting position: J. Meeus, *Astronomical Algorithms*, mean elements at J2000.
- Radii and the Sun's temperature: IAU 2015 nominal values and the NASA planetary fact sheets.
- Alpha Centauri: period and eccentricity from Pourbaix et al. (2002), masses from Akeson et al. (2021), radii from Kervella et al. (2017).
- Mass-radius relation for planets and brown dwarfs: Chen & Kipping (2017), ApJ 834, 17.
- IAS15: H. Rein & D. S. Spiegel (2015), MNRAS 446, 1424.
- Galactic coordinates: the ICRS to Galactic matrix from *The Hipparcos and Tycho Catalogues* (ESA 1997), vol. 1, p. 92, and the J2000 obliquity of 84,381.448 arcseconds.
- The Sun's speed around the Galactic center, 247 km/s: M. J. Reid et al. (2019), ApJ 885, 131.
- The Sun's drift toward the Galactic center and the north Galactic pole, 11.1 and 7.25 km/s: R. Schönrich, J. Binney & W. Dehnen (2010), MNRAS 403, 1829.
- Planet and Sun textures: Solar System Scope, https://www.solarsystemscope.com/textures/, distributed under the Creative Commons Attribution 4.0 International license. They're based on NASA imagery, with colors slightly more saturated than in real photos, and unmapped areas filled with matching made-up terrain.
- Moon color and height maps: NASA's Scientific Visualization Studio, CGI Moon Kit, https://svs.gsfc.nasa.gov/4720, from Lunar Reconnaissance Orbiter camera and laser altimeter data.
- Where each body's pole points and how it spins: B. A. Archinal et al. (2018), the IAU Working Group on Cartographic Coordinates and Rotational Elements' 2015 report, Celestial Mechanics and Dynamical Astronomy 130, 22, as given with the bodies' radii in NASA NAIF's pck00011.tpc.
- Sgr A*'s mass, 4.3 million solar masses: GRAVITY Collaboration (2023), A&A 677, L10. The size of its ring and the limits on its tilt: Event Horizon Telescope Collaboration (2022), ApJL 930, L12.
- The S-stars' orbits, with Sgr A*'s mass (4.297 million M☉) and distance (8,277 pc) fitted together with them: GRAVITY Collaboration (2022), A&A 657, L12, table B.1.
- S2's mass, radius and temperature (13.6 M☉, 5.53 R☉, 28,513 K): M. Habibi et al. (2017), ApJ 847, 120, table 2.
- Sgr A*'s position on the sky: M. J. Reid & A. Brunthaler (2004), ApJ 616, 872.
- The potential that turns orbits the way general relativity does: A. M. Nobili & I. W. Roxburgh (1986), IAU Symposium 114, 105.
- The most a black hole spins up, 0.998: K. S. Thorne (1974), ApJ 191, 507.
- The Milky Way seen from above, `textures/milky_way_face_on.jpg`: ESA's January 2025 face-on artist's impression, based on Gaia data. Credit: ESA/Gaia/DPAC, Stefan Payne-Wardenaar, CC BY-SA 3.0 IGO; EMMA's copy is resized to 4096 px and carries the same license. Its scale, 39.8 kpc across, was read off ESA's labelled version.
- The Milky Way model: P. J. McMillan (2017), MNRAS 465, 76, for the bulge, disks and gas; R. Schödel et al. (2014), A&A 566, A47, for the nuclear star cluster; R. C. Bohlin, B. D. Savage & J. F. Drake (1978), ApJ 224, 132, and J. A. Cardelli, G. C. Clayton & J. S. Mathis (1989), ApJ 345, 245, for the dust.
- Frame dragging: J. Lense & H. Thirring (1918), Physikalische Zeitschrift 19, 156, and the pull from G. Petit & B. Luzum (eds.), IERS Conventions (2010), IERS Technical Note 36, equation 10.12. LAGEOS's rates and their measurement: I. Ciufolini & E. C. Pavlis (2004), Nature 431, 958. The rest are listed in `docs/lense-thirring.md`.
- The thin disk's temperature profile: N. I. Shakura & R. A. Sunyaev (1973), A&A 24, 337. The idea of tracing light rays with a central force: R. Antonelli, *Starless*, https://rantonels.github.io/starless/.
- Neutron stars' radius and masses: Miller et al. (2021), Raaijmakers et al. (2021), Choudhury et al. (2024), Huth et al. (2022), Fan et al. (2024), Romani et al. (2025) and Martinez et al. (2015), as listed in `NeutronStar.hpp`.
- GW170817's masses: LIGO and Virgo, GWTC-1 (2019), Physical Review X 9, 031040, and Physical Review X 9, 011001. Its signal from 24 Hz and the orbit at 200 Hz: B. P. Abbott et al. (2017), PRL 119, 161101, and ApJL 848, L12.
- How fast gravitational waves shrink an orbit: P. C. Peters (1964), Physical Review 136, B1224. The pull that does it: M. E. Pati & C. M. Will (2002), Physical Review D 65, 104008.
- The clock inside a ball of even density: K. Schwarzschild (1916), Sitzungsberichte der Königlich Preußischen Akademie der Wissenschaften, 424. No star more compact than Rs/R = 8/9: H. A. Buchdahl (1959), Physical Review 116, 1027.
- The sky: NASA/Goddard Space Flight Center Scientific Visualization Studio, Deep Star Maps 2020, https://svs.gsfc.nasa.gov/4851. Gaia DR2: ESA/Gaia/DPAC. Public domain. The H-alpha map: D. P. Finkbeiner (2003), ApJS 146, 407, from NASA's LAMBDA archive.
- The positions of the names on the sky: Sky & Telescope's Binocular Stargazing Catalogue, the Messier catalogue, Turn Left at Orion, Astronomy magazine, the Whole Earth Blazar Telescope, and lists of the brightest stars, each named in `app/SkyLabels.hpp`.
- Gargantua and Miller's planet: K. S. Thorne (2014), *The Science of Interstellar*. A spinning hole's innermost stable orbit: J. M. Bardeen, W. H. Press & S. A. Teukolsky (1972), ApJ 178, 347. The rest of Gargantua's sources are listed in `docs/gargantua.md`.
- 3C 273's black hole mass, distance and broad-line region: GRAVITY Collaboration (2018), Nature 563, 657. Its jet's Lorentz factor, its Hbeta lag and width, and its light at 5,100 Å: Z.-X. Zhang et al. (2019), ApJ 876, 49. The jet to counterjet ratio and the jet's spectral index: T. J.-L. Courvoisier (1998), Astronomy and Astrophysics Review 9, 1. Its position and redshift: the Whole Earth Blazar Telescope's 3C 273 page. The rest of the quasar's sources are listed in `docs/quasars.md`.
- Quasar drift: Gaia Collaboration, S. A. Klioner et al. (2026), "Gaia Data Release 4: Global patterns in the quasar proper motions", arXiv 2612.06165, and Gaia Collaboration, S. A. Klioner et al. (2021), A&A 649, A9, for EDR3. The rest are listed in `docs/quasar-drift.md`.
