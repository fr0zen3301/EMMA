# Quasar drift: the Sun's acceleration, seen on the sky

Every quasar on the sky is creeping toward Sagittarius, about five millionths of an arcsecond a year. The quasars aren't doing anything: they're billions of light-years away and as good as fixed. We're the ones moving, and the Sun's velocity keeps changing as the Galaxy pulls it round its center. Gaia measured the effect from millions of quasars, and EMMA works it out from the same orbit its galaxy view draws.

In the quasar scene, Go to 3C 273 and hover over the hole: its tooltip says how fast it drifts on our sky.

## 1. Quasar drift: what it is and why EMMA has it

### Moving changes where things appear

Run through vertical rain and it seems to fall at a slant, toward you. Light does the same. An observer moving at speed v sees every source shifted toward the direction of motion, by about v/c times the sine of the angle between the two. This is aberration. James Bradley found it in the 1720s, in stars that shifted back and forth over the year by about 20.5″ as Earth's 30 km/s orbital velocity swung round.

The Sun's velocity round the Galaxy, 247 km/s, shifts every source by up to 247/299,792 of a radian, about 2.8′. Nobody can see that shift, because nobody knows where the sources would be without it: the whole sky is moved at once, and stays moved.

### A velocity that turns

The Sun goes round the Galactic center, so the direction of its velocity keeps turning. In EMMA's galaxy view it moves on a circle of radius R₀ = 8.15 kpc at 247 km/s (Reid et al. 2019), so the Galaxy pulls it toward the center with an acceleration of

```
a = v² / R₀ = 2.426 × 10⁻¹⁰ m/s²
```

That's tiny. In one second it bends the Sun's path by half a t², about 10⁻¹⁰ m, the width of an atom. In a year it changes the Sun's velocity by 7.7 mm/s. But the aberration follows the velocity, so as the velocity turns, the 2.8′ shift turns with it, and every source creeps across the sky.

### From acceleration to drift

Aberration moves a source toward the observer's velocity by v/c. When the velocity changes at rate a, the shift changes at rate a/c, toward the direction of the acceleration. For a source in direction u (unit length) the drift is

```
μ = g − (g · u) u,     g = a / c
```

g points at the Galactic center, and its length is the fastest any source drifts. Taking away (g · u) u keeps only the part across the line of sight, since a source can't drift along it. So a source straight toward the Galactic center, or straight away from it, doesn't drift at all, and one 90° from it drifts at the full rate. Every source drifts along the great circle through the Galactic center, the way lines of longitude run to a pole.

One microarcsecond a year is an acceleration of 4.60566 × 10⁻¹¹ m/s² (Gaia Collaboration et al. 2021). EMMA's 2.426 × 10⁻¹⁰ m/s² is a drift of 5.27 microarcseconds a year. 3C 273, 81.5° from the Galactic center, drifts at 5.21.

The drift is the same for every source in a given direction, near or far. Parallax and a star's own motion both shrink with distance; this doesn't, because it comes from us. That's why it shows up best in the most distant objects there are: quasars have no motion across the sky of their own worth mentioning.

### How small that is

A microarcsecond is the size of a 2 mm grain of sand on the Moon, seen from Earth. Each year, every quasar 90° from the Galactic center moves about five of those grains: a centimeter at the distance of the Moon.

### What Gaia measured

No single quasar can show this. Each one's position wobbles far more, from its own changing structure and from measurement noise, so the pattern only appears when a fit to the whole sky averages over hundreds of thousands of them.

Gaia's Early Data Release 3 found it first: 5.05 ± 0.35 microarcseconds a year, from the quasars Gaia had measured by then (Gaia Collaboration et al. 2021). Gaia DR4, released on 2 December 2026, fitted 2,827,696 quasars and found 5.83 ± 0.14, a detection at 40σ. That's an acceleration of (2.69 ± 0.06) × 10⁻¹⁰ m/s² toward right ascension 268.5° ± 2.3° and declination −32.2° ± 1.6°, about 3.7° from the Galactic center (Gaia Collaboration et al. 2026). The DR4 team puts the difference from EDR3 down mainly to systematic errors in the EDR3 proper motions, and notes that the direction is off from what simple models of the Galaxy predict.

Radio astronomers see the same effect in their own quasar positions. The radio reference frame, ICRF3, takes it out with an amplitude of 5.8 microarcseconds a year (Charlot et al. 2020; MacMillan et al. 2019).

### EMMA's number against Gaia's

EMMA's 5.27 agrees with EDR3's 5.05 ± 0.35 to within one sigma. DR4's 5.83 ± 0.14 is four sigma above it.

EMMA's number rests on two things: a Sun on a perfect circle, and Reid et al.'s 247 ± 4 km/s and 8.15 ± 0.15 kpc. Getting DR4's acceleration from v²/R₀ would take 260 km/s at 8.15 kpc, or 7.35 kpc at 247 km/s, and neither fits those error bars. The real Sun doesn't move on a circle, and the Galaxy has a bar and spiral arms that pull it off the plain inward direction, which DR4's tilted direction hints at. EMMA doesn't model any of that, so it shows its own number and Gaia's side by side.

## 2. Problems and decisions

### Which acceleration to draw

Problem: EMMA could use its own model, a circle at 247 km/s, or Gaia DR4's measurement, and the two disagree by four sigma.

Decision: EMMA's model, so the drift matches the galaxy view's orbit. The test checks EMMA's number exactly and prints Gaia's two beside it.

### Which way it points

Problem: EMMA's acceleration points straight at the Galactic center; DR4's is 3.7° away.

Decision: straight at the center, to match EMMA's orbit. The test checks that DR4's direction is within a few degrees of it, and prints the angle.

### Too small to draw

Problem: at 5 microarcseconds a year, a quasar would take about 3 billion years to move 4° across the sky, and the Sun would go round the Galaxy about 13 times on the way. Arrows on the sky, exaggerated to be seen, came out cluttered and broken up, and said little the formula doesn't.

Decision: no picture. The drift is a number: 3C 273's tooltip gives its own, and the test checks the pattern over the whole sky.

## Things to try

1. Open the quasar scene, Go to 3C 273 and hover over the hole: it drifts 5.2 microarcseconds a year on our sky, toward Sagittarius.
2. Run `physics_tests quasar_drift` to see EMMA's 5.27 next to Gaia's 5.05 and 5.83, and how far DR4's direction is from the Galactic center.

## Glossary

| Term | Meaning |
|---|---|
| Aberration | Sources looking shifted toward the observer's direction of motion, by about v/c |
| Secular aberration drift | The slow drift of every source as the observer's velocity, and so the aberration, changes |
| Apex | The direction the drift converges on: the direction of the acceleration |
| Galactic anticenter | The direction straight away from the Galactic center, in Auriga |
| Proper motion | A source's motion across the sky, in angle per year |
| Microarcsecond (µas) | A millionth of an arcsecond, a 2 mm grain of sand on the Moon seen from Earth |
| Quasar | A distant, very bright galaxy core; far enough to have no motion across our sky of its own |
| Gaia-CRF4 | The 2,827,696 quasars that fix Gaia DR4's reference frame |
| ICRF3 | The radio reference frame, from quasar positions measured with VLBI |

## Sources

- Gaia Collaboration, S. A. Klioner et al. (2026), "Gaia Data Release 4: Global patterns in the quasar proper motions", A&A, in press, arXiv 2612.06165: 2,827,696 quasars; 5.83 ± 0.14 µas/yr; (2.69 ± 0.06) × 10⁻¹⁰ m/s² toward α = 268.5° ± 2.3°, δ = −32.2° ± 1.6°; 40σ; the EDR3 difference and the direction.
- Gaia Collaboration, S. A. Klioner et al. (2021), A&A 649, A9: EDR3's 5.05 ± 0.35 µas/yr, the formula for the drift, and 1 µas/yr = 4.60566 × 10⁻¹¹ m/s².
- ESA, "Gaia EDR3: Acceleration of the solar system": the 0.1 nm a second.
- M. J. Reid et al. (2019), ApJ 885, 131: R₀ = 8.15 ± 0.15 kpc and the Sun's 247 ± 4 km/s.
- P. Charlot et al. (2020), A&A 644, A159, and D. S. MacMillan et al. (2019), A&A 630, A93: ICRF3's 5.8 µas/yr, as quoted in arXiv 2612.04810.
- J. Bradley (1729), Philosophical Transactions 35, 637: aberration.
