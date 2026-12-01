# The galaxy view

This document explains how the solar system moves through the Milky Way and how EMMA shows it, and the problems that shaped the galaxy view. The code is in `personal/galaxy-view-code.md`. Tick Galaxy view in the View tab: the picture turns so the grid becomes the plane of the Galaxy, the camera rides along with the Sun, and every planet's trail stretches out into a long helix behind it. A slider sets how fast the Sun moves, from 0 up to 300 km/s, with the real value, 247 km/s, one click away.

The whole feature rests on one line:

```
scene position = R · p + D(t)
```

p is where the simulation had a body at time t, R is a rotation from ecliptic coordinates into Galactic ones, and D(t) is how far the Sun has moved through the Galaxy since the start.

## 1. The solar system in the Galaxy: what it is and why we need it

### Why look at it this way

The planets go around the Sun, but the Sun isn't standing still: it carries the whole solar system around the center of the Milky Way at about 247 km/s. Seen from the Galaxy, no planet traces a closed ellipse. Each one traces a long coil, stretched out behind the moving Sun. The galaxy view shows the same orbits from that point of view.

### Two frames

A frame, or reference frame, is a choice of origin, axes and units to measure positions in.

The simulation frame is what the physics uses. Its origin is the solar system's barycenter, its center of mass, held at rest. Its axes are the J2000 ecliptic, and its units are AU and days.

The scene frame is what the camera looks at. In the normal view it's the same as the simulation frame. In the galaxy view its axes are Galactic, and everything slides along the Sun's path.

Newton's laws work the same in any frame moving at a steady velocity. That's Galilean invariance: add the same drift to every position, and every distance, every force and every orbit stays the same. The helix is the ordinary orbit, seen by someone the Sun is flying past.

### Three sets of axes

Three sets of axes are involved. Each is a right-handed x, y, z, and each is a rotation of the others.

| Frame | Its flat plane | x points to | z points to |
|---|---|---|---|
| Ecliptic (J2000) | Earth's orbit | the March equinox | the north ecliptic pole |
| Equatorial (ICRS) | Earth's equator | the March equinox | the north celestial pole |
| Galactic | the Milky Way's disk | the Galactic center, in Sagittarius | the north Galactic pole |

Ecliptic and equatorial share their x axis, the equinox, which is where their planes cross. They differ by a tilt about it: the obliquity, 84,381.448″ = 23.4392911°, Earth's axial tilt at J2000.

Equatorial to Galactic is a fixed table from the Hipparcos Catalogue (ESA 1997). Each row of the table is one Galactic axis, written as a direction in equatorial coordinates. Row 0, turned into right ascension and declination, is RA 266.40°, Dec −28.94°: the Galactic center. Row 2 is RA 192.86°, Dec +27.13°: the north Galactic pole. Multiplying the table by a direction takes its dot product with each row, which measures how far it reaches along each Galactic axis, exactly what "its Galactic x, y and z" means.

The two turns multiply into one rotation. Rounded, it is:

```
Galactic x = (-0.0549, -0.9938, -0.0965) · ecliptic
Galactic y = ( 0.4941, -0.1110,  0.8623) · ecliptic
Galactic z = (-0.8677, -0.0004,  0.4971) · ecliptic
```

Two things can be read off it. The ecliptic is tilted 60.2° to the Galactic plane: the angle between their poles is acos(0.4971). And the north ecliptic pole sits at Galactic longitude 96.38°, latitude 29.81°: that's the third column.

A rotation's rows are unit vectors at right angles to each other, and for such a matrix the inverse is just the transpose, the matrix flipped across its diagonal. Going back from Galactic to ecliptic costs nothing extra.

### How fast the Sun moves, and which way

The Sun's velocity relative to the Galactic center has three parts, in Galactic axes:

```
V = (U, Θ₀ + V☉, W) = (11.1, 247, 7.25) km/s
```

- Θ₀ + V☉ = 247 km/s, along the Galaxy's rotation. Θ₀ is the speed of a perfectly circular orbit at the Sun's distance, called the local standard of rest. V☉ is how much faster than that the Sun goes. Reid et al. (2019) measure the sum directly, 247 ± 4 km/s, more precisely than either part on its own. The same paper puts the Galactic center 8.15 kpc away.
- U = 11.1 km/s toward the Galactic center and W = 7.25 km/s toward the north Galactic pole. These are the Sun's peculiar motion, its small drift relative to the local standard of rest (Schönrich, Binney & Dehnen 2010).

Altogether that's 247.36 km/s, or 0.14286 AU a day, or 52.18 AU a year. Every year the Sun covers about the distance from itself to the outer edge of the Kuiper belt.

Turned into ecliptic coordinates, the Sun's velocity points 60.6° out of the ecliptic plane, roughly toward the constellation Cygnus. Only cos 60.6° ≈ 0.49 of the speed lies in the plane of the planets' orbits, and the larger part, sin 60.6° ≈ 0.87, carries them out of it. That tilt decides the shape of every trail.

### Helix or loops?

Each planet's path in the scene is its orbit plus a steady drift. Split the Sun's velocity into two parts relative to the planet's orbital plane:

- The part perpendicular to the plane pulls each circle out into a coil, a helix. The distance along the axis per orbit is the helix's pitch.
- The part in the plane slides each circle sideways as it's drawn. Seen face-on, the curve is a trochoid, the curve a point on a rolling wheel traces.

A trochoid has loops only when the planet's own speed beats the in-plane drift. Otherwise it's a smooth wave.

For Earth, the in-plane drift is 247.36 × cos 60.6° ≈ 121 km/s, against Earth's 29.8 km/s. That's no loops by a factor of four, so Earth's real path is a long, gently twisted helix that advances about 52 AU per orbit. Slow the Sun down and loops appear:

- Earth starts looping once the Sun is below about 29.8 / 0.49 ≈ 61 km/s.
- Neptune, at 5.4 km/s, needs the Sun below about 11 km/s.
- Mercury moves between 39 and 59 km/s along its eccentric orbit, and its plane is tilted 7°, so its threshold is fuzzier, somewhere around 80 to 120 km/s.

The Sun's own path isn't perfectly straight either. The Sun circles the barycenter, mostly because of Jupiter, by up to about two solar radii, which shows as a tiny wiggle along a nearly straight line.

### The Sun's path around the Galactic center

Over a session the Sun's path is all but straight, but really it goes around the Galactic center, close to a circle of radius R₀ = 8.15 kpc, about 1.68 billion AU. At 247 km/s one lap takes 2π R₀ / 247 km/s ≈ 203 million years.

The Galactic center sits R₀ away along Galactic +x. The part of the Sun's velocity along the Galaxy's rotation carries it around that center: after a time t it has turned through an angle θ = v t / R₀, so it has moved R₀ sin θ along its starting direction and R₀ (1 − cos θ) toward the center.

A straight line misses an arc of radius R by about its sagitta, R θ² / 2:

| Simulated time | Distance traveled | How far the circle bends from a straight line |
|---|---|---|
| 1,000 years | 52,000 AU | under 1 AU |
| 10,000 years | 522,000 AU | about 80 AU |
| 36,000 years (an hour at 10 years/s) | 1.9 million AU | about 1,000 AU |

### The Milky Way band

Seen from inside the Galaxy, its disk is a band of stars around the whole sky, the Milky Way. In Galactic coordinates the band lies along latitude 0, and from Earth it crosses the ecliptic at about 60°.

To scatter stars evenly over a sphere, a simple trick works: take three independent random numbers from a normal distribution, a bell curve, and scale the result to length 1. The 3D normal distribution looks the same from every direction, so scaling it can't favor any of them. Picking random angles instead would bunch the stars at the poles.

## 2. Problems and decisions

### Moving the Sun in the physics or in the picture

Problem: the obvious way to show the Sun's motion would be to give every body an extra 247 km/s in the simulation itself. But that changes nothing physical, by Galilean invariance. It would also ruin the drift readout: at 247 km/s the Sun's whole mass would be moving, about 300,000 times the kinetic energy of all the planets' orbits, and since the readout divides by the total energy, it would shrink every real error by that factor and hide it (`energy-drift.md`). And every preset moves the system to its barycenter at rest when it loads, which would undo it anyway.

Decision: the galaxy view is purely a way of drawing. The physics stays exactly as it is, and one function turns each simulation position into a scene position.

### Data in one frame, the Galaxy in another

Problem: EMMA's data is ecliptic, because it asks JPL Horizons for the ecliptic plane and its fallback orbits are ecliptic too. Astronomers publish the Galactic frame relative to the equatorial one. And turning thousands of trail points through two rotations every frame would waste time.

Decision: two hops, ecliptic to equatorial to Galactic, multiplied into one rotation once, the first time it's needed.

### A table that's almost a rotation

Problem: the Hipparcos table is written to 10 digits, so it's a rotation only to about 10⁻¹⁰, and its transpose undoes it only that well. Going there and back would drift.

Decision: straighten the combined matrix once, when it's built. The pole row keeps its direction and is scaled to length 1; the x row loses the tiny part of it that lies along the pole, then is scaled to length 1; and the y row is rebuilt as z × x. This is the Gram-Schmidt process. Each axis moves by about 10⁻¹⁰, under half a kilometer at Neptune's distance, and afterward the transpose is the inverse to the last digit of a double.

### A slider for the Sun's speed

Problem: animations of the solar system flying through the Galaxy don't always agree with their own numbers. This feature started from a clip I'd seen whose readout says 18.7k AU in 403.4 years, which is 46 AU a year, or about 220 km/s, close to the real speed. Yet it draws the planets in tight coils near the Sun. At that speed no planet can loop, so the drawing must use a slower speed than its readout says.

Decision: a slider from 0 to 300 km/s with a Real button, so you can see both honestly: the real speed, and the speeds where loops appear. The slider sets only the length of the Sun's velocity; its direction always comes from the measured vector.

### Where to draw a trail

Problem: a trail point recorded at time t₁ has to be drawn where the system was then, R · p₁ + D(t₁). Drawn at D(now), the whole trail would shift along with the Sun, and you'd see an ordinary closed orbit riding along instead of a helix left behind.

Decision: every trail point stores the moment it was recorded, and the picture places it with that time. Storing the time instead of the finished Galactic position means the slider can change the speed at any moment and every trail redraws at once as if the Sun had always moved that fast, switching the view on or off needs no recalculation, and the simulation stays unaware of views.

### Trail points between samples

Problem: a body records a trail point each time its direction around the barycenter turns 2°, and the picture draws straight segments between them. In the galaxy view the true path between two samples is curved.

Decision: keep the same rule. The steady drift grows in a straight line with time, so a straight segment gets it exactly right. The Galactic circle bends between two samples by under 30 km, even for Neptune, whose samples are about a year apart. So the segment's only error is the same small chord as in the normal view. Each trail keeps 540 points, three turns of its orbit: about 38 AU long for Mercury, 157 AU for Earth and 25,800 AU for Neptune at 247 km/s.

### A straight line or the real circle

Problem: inside a session the Sun's path bends a few parts in 10,000, invisible next to the solar system. But the big-scale view (`big-scale-view.md`) puts the Galactic center in the picture, and there the Sun has to go around it.

Decision: follow the circle. The small drifts toward the center and the pole are added as plain velocity × time: they're really slow oscillations, tens of millions of years long, which no run gets near. The circle uses the Sun's actual speed, and keeps the Sun exactly R₀ from the center, which keeps the big picture consistent. (Strictly, the Sun moves a little faster than a circular orbit at its distance, about 236 km/s according to Reid et al., so its real path bends slightly less and slowly drifts outward. Over thousands of years that's about a tenth of the sagitta.) Lowering the speed with the slider moves the Sun around the same center more slowly.

### The stars in two frames

Problem: the starfield has to look right in both views, and turning 21,000 stars every frame would waste time.

Decision: make the stars in Galactic coordinates, 12,000 spread evenly over the sky and 9,000 dimmer ones in the Milky Way band, with latitudes scattered by about 5° above and below the plane. Store each star in both frames, and pick one when drawing. In the galaxy view the band lies flat along the grid. In the normal view it crosses the ecliptic at about 60°, as in the real sky.

### The camera

Problem: in the galaxy view the solar system moves 52 AU a year, so a camera left behind would lose it at once.

Decision: when the galaxy view switches on, the camera follows the Sun, turns so the Sun travels from left to right across the screen, along the Galaxy's rotation, and looks from 25° above the Galactic plane. The grid then lies on the Galactic plane through the Sun. F fits the view and goes back to following the Sun, since the point where the system started is far behind. The status bar hides the cursor's position, because grid coordinates in a moving frame wouldn't mean much.

After 10,000 years the scene's positions are around 500,000 AU from the origin. A double holds 15 to 16 significant digits, so positions there are still good to about 10⁻¹⁰ AU, roughly 15 m, and since the camera works relative to its target, zooming in on the Earth and Moon still works anywhere along the path.

### Adding bodies

Problem: a click in the galaxy view lands in the picture, but a new body has to start in the simulation. Three things have to be taken back: the point, the launch direction, and the dashed preview of the path. On top of that, the grid there is the Galactic plane, 60.2° to the ecliptic, so a body placed on it would orbit tilted 60° to every planet.

Decision: clicks land on the ecliptic through the point the camera looks at. That plane is drawn faintly while you place a body. New bodies then orbit in the planets' plane, as they do in the normal view.

The point goes back by undoing the line the whole feature rests on, step by step in reverse:

```
p = R⁻¹ · (q − D(t)) = Rᵀ · (q − D(t))
```

The Sun's displacement comes off first, then the rotation is undone. For a rotation, the inverse is the transpose. A direction goes back with Rᵀ alone, since a direction has no position to shift.

The launch velocity needs nothing more. It's measured from the body the new one will orbit, and that body moves with the Sun too, so the Sun's motion cancels out.

The preview is computed in the simulation like any other. Each of its points is then drawn like a trail point, at the time the body will reach it: R · p + D(t). So in the galaxy view the path runs ahead of the Sun as a helix, the way the trails run behind it. At the real speed, Earth's next orbit stretches about 52 AU ahead.

## Things to try

1. Turn on the galaxy view at the real speed and set time to 10 years/s. Zoom out to a few hundred AU, and Neptune's helix appears. Zoom out further to see the whole bundle.
2. Drag the Sun's speed down to about 50 km/s and watch Earth's trail start to loop. Below about 10 km/s, Neptune loops too.
3. Set the speed to 0. You see the solar system as it is, tilted about 60° to the Galactic grid, with the Milky Way band lying along the grid.
4. Turn the galaxy view off and look around. The band now crosses the ecliptic at about 60°, as in the real sky.
5. In the galaxy view, hover near Earth. The faint grid is the planets' plane, where a new body will go. Click, and the dashed path coils off ahead of the Sun before the body follows it.

## Glossary

### Astronomy and physics

| Term | Meaning |
|---|---|
| Barycenter | The center of mass of a system. The Sun and the planets all orbit it |
| Ecliptic | The plane of Earth's orbit. J2000 pins it to its position on 1 January 2000, 12:00, because it slowly drifts |
| March equinox | Where the ecliptic and the celestial equator cross: the x axis both frames share |
| Equatorial frame, ICRS | Axes based on Earth's equator and pole. The ICRS is its modern version, fixed by distant quasars |
| Obliquity | The angle between the ecliptic and the equator, 23.44° |
| Galactic coordinates (l, b) | Longitude along the Milky Way's plane, measured from the Galactic center, and latitude above or below it |
| Local standard of rest | An imaginary point on a perfectly circular orbit at the Sun's distance |
| Peculiar motion | The Sun's velocity relative to the local standard of rest |
| Galilean invariance | Newton's laws work the same in every frame moving at a steady velocity |
| Helix | A circle stretched along its axis into a coil. Its pitch is the distance along the axis per turn |
| Trochoid | The path of a point on a rolling wheel: loops when the point moves faster than the wheel rolls, waves when slower |
| Sagitta | How far an arc bulges from the straight line between its ends, about R θ² / 2 for a small angle |

### Math

| Term | Meaning |
|---|---|
| Rotation matrix | A 3 × 3 matrix that turns vectors without stretching them |
| Orthonormal | Rows (and columns) one unit long and at right angles to each other. Every rotation matrix is |
| Transpose | The matrix flipped across its diagonal. For a rotation it's also the inverse |
| Dot product as projection | a · b, with b one unit long, is how far a reaches along b. A matrix times a vector is three dot products, one per row |
| Gram-Schmidt | Making a set of directions exactly unit length and at right angles, one at a time |

## Sources

- ESA (1997), The Hipparcos and Tycho Catalogues, vol. 1, p. 92: the ICRS to Galactic matrix.
- JPL Solar System Dynamics, "Approximate Positions of the Planets": the ecliptic to equatorial turn and the J2000 obliquity.
- M. J. Reid et al. (2019), ApJ 885, 131: R₀ = 8.15 kpc and Θ₀ + V☉ = 247 km/s.
- R. Schönrich, J. Binney & W. Dehnen (2010), MNRAS 403, 1829: the Sun's peculiar motion, (11.1, 12.24, 7.25) km/s.
