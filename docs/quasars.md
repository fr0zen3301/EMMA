# Quasars

This document explains what a quasar is, what makes it shine, why its jet looks one-sided and faster than light, and how EMMA shows 3C 273, the first quasar found. Pick Quasar 3C 273 in the system list: the black hole sits in the middle, and 48 gas clouds orbit it the way the GRAVITY instrument saw them. The jet shows from the start, as a beam coming toward you. Go to 3C 273 in the Black holes tab to see its disk and its jet up close, ray traced.

## 1. What a quasar is and why EMMA has one

### A star that wasn't one

3C 273 is the 273rd radio source in the Third Cambridge Catalogue, published in 1959. In visible light it looks like a faint star in Virgo, of magnitude 12.9 (Courvoisier 1998). In 1963 Maarten Schmidt recognized the lines in its spectrum as hydrogen's, shifted to longer wavelengths by 15.8% (Schmidt 1963). A shift that size comes from the expansion of the universe, so the "star" is far outside the Milky Way, and for it to look that bright from there it has to give off an enormous amount of light.

How far depends on how the distance is measured, because the universe expanded while the light was on its way. Measured by how big its features look, it's about 550 megaparsecs (Mpc) away. GRAVITY used that value, and a parallax measurement through the same features found 551.5 Mpc (Wang et al. 2020). Measured by how its light has spread out, it's 749 Mpc. EMMA uses 550 Mpc, the distance that goes with the black hole's mass below.

Its light at a wavelength of 5,100 ångströms alone is 8.43 × 10⁴⁵ erg/s (Zhang et al. 2019), 2.2 trillion times the Sun's whole output. A quasar is the brightest kind of active galactic nucleus: the center of a galaxy where a supermassive black hole is swallowing gas fast enough to outshine the galaxy's stars.

### The black hole and its disk

3C 273's black hole has 2.6 × 10⁸ solar masses, measured from the gas orbiting it (GRAVITY Collaboration 2018). Its Schwarzschild radius, 2GM/c², is 5.13 AU, about the size of Jupiter's orbit.

That's a middling mass for a quasar. 3C 273 is known for being the first found and the brightest in our sky, not the heaviest. The heaviest measured is in the quasar TON 618: 40.7 billion solar masses from the width of its C IV line, or 66 billion from an older measurement of its Hβ line, so 150 to 250 times 3C 273's. Models of holes that grew by feeding put a ceiling near 50 billion solar masses. EMMA's Add tab goes up to 100 billion.

Gas falling toward the hole can't fall straight in: it has angular momentum, so it settles into a flat, spinning disk. Each ring of the disk turns a little faster than the ring outside it, so neighboring rings rub, the gas heats up, and it slowly spirals inward as it loses energy. A thin disk like this (Shakura & Sunyaev 1973) gives off most of its light from near its inner edge, a few Schwarzschild radii out, where the gas is hottest. EMMA's Thin disk look already draws one, with the brightness and temperature that model gives across it.

Sgr A*, the black hole at the center of the Milky Way, is the same kind of object as 3C 273's, 60 times lighter, and barely eating. Its gas is thin and dim, which is EMMA's Real gas look. A quasar is a hole in its busy phase.

### The Eddington limit

A quasar can't shine arbitrarily bright for its mass. Light pushes on the electrons in the infalling gas, with the Thomson cross-section σ_T as their target size, and the electrons drag the protons along with them through their electric pull. Gravity pulls on the protons, which hold almost all the mass. The two pushes balance when the luminosity is

```
L_Edd = 4π G M m_p c / σ_T
```

with m_p the proton's mass. That's 1.26 × 10³¹ W for each solar mass. Shine brighter, and light pushes the gas away faster than gravity pulls it in, so the feeding slows down.

For 3C 273's hole the limit is 3.27 × 10³⁹ W. Its light at 5,100 Å alone is 26% of that, and that wavelength is only part of what it gives off, so 3C 273 shines near its limit.

### The broad-line region

The lines in a quasar's spectrum are broad: each is spread over a range of wavelengths thousands of kilometers per second wide by the Doppler effect. 3C 273's hydrogen line Hβ is 3,314 km/s wide at half its height (Zhang et al. 2019). The lines come from clouds of gas orbiting the hole fast enough to smear them out, called the broad-line region.

Two independent methods measure how big it is. Reverberation mapping watches the lines brighten after the disk's light does: the lag is how long light takes to cross from the disk to the clouds. For 3C 273, Hβ lags 146.8 days behind (Zhang et al. 2019), so the clouds are about 146.8 light-days out. GRAVITY, which combines the light of four 8-meter telescopes, measured the region directly, as a shift in the position of the line's light across its wavelengths: 46 microarcseconds on the sky, a mean radius of 145 ± 35 light-days (GRAVITY Collaboration 2018). The two methods agree.

GRAVITY's model, which fitted its data well, is a thick disk of clouds on circular orbits:

| Parameter | Value |
|---|---|
| Mean radius | 145 light-days, about 25,000 AU |
| Innermost clouds | 0.23 of the mean radius |
| Half opening angle | 45°: clouds orbit up to 45° above and below the disk |
| Inclination | 12°: the disk's axis is 12° from our line of sight |
| Black hole mass | 2.6 × 10⁸ M☉ |

At the mean radius a circular orbit moves at √(GM/r) = 3,030 km/s and takes 247 years. That speed is close to the width of the lines, which is how the clouds' motion gives the hole's mass. The axis of the clouds' rotation lines up with the radio jet on the sky.

### The jet

3C 273 fires a jet, a narrow stream of plasma moving out from near the hole at almost the speed of light. Its speed is given by the Lorentz factor, Γ = 1/√(1 − β²), with β the speed as a fraction of c. For 3C 273's jet Γ ≈ 11 (Zhang et al. 2019, from radio measurements of the jet), so β = 0.9959. Jets are thought to come out along the hole's spin axis in both directions, yet only one side of 3C 273's is seen: no counterjet has been detected (Courvoisier 1998).

The reason is relativistic beaming. A source moving fast at an angle θ to the line toward us has a Doppler factor

```
δ = 1 / (Γ (1 − β cos θ))
```

Its light arrives at δ times the frequency it was sent at, and its photons arrive bunched up in time and squeezed toward its direction of motion. For a steady jet, the brightness we see is multiplied by δ^(2 + α), where α is the spectral index: the jet's light falls with frequency as ν^−α, and for 3C 273's jet α = 0.8 (Courvoisier 1998). The two sides of a jet move in opposite directions, so one is boosted and the other dimmed, and the ratio between them is

```
R = ((1 + β cos θ) / (1 − β cos θ))^(2 + α)
```

At 12° from our line of sight, with Γ = 11, the near side has δ = 3.51 and the far side δ = 0.046. The near side looks about 190,000 times brighter than the far one. Seen side-on, at 90°, both have δ = 1/Γ = 0.091, so the jet is dimmed to about 0.1% of its brightness at rest. A jet's light is beamed forward, along its motion.

### Faster than light, apparently

Blobs in 3C 273's jet seem to cross the sky several times faster than light. One measured 6.5 times the speed of light (Savolainen et al.). Nothing moves faster than light: the jet is coming toward us, so light it sends later has less far to travel, and arrives sooner after the earlier light than the time between them. The motion across the sky gets squeezed into a shorter time. The apparent speed is (Rees 1966)

```
β_app = β sin θ / (1 − β cos θ)
```

For 3C 273's jet at 12°, that's 8.0 times the speed of light. The largest it can be is √(Γ² − 1) = 10.95, at the angle where cos θ = β, 5.2° for Γ = 11. Turned around, the apparent speed and the Doppler factor together give Γ and θ; GRAVITY quotes 7° to 15° for the jet's inclination from such measurements.

## 2. Problems and decisions

### Which numbers belong together

Problem: 3C 273 has been measured many ways, and the numbers don't all match. GRAVITY's fit gives its black hole 2.6 × 10⁸ M☉, and reverberation mapping 4.1 × 10⁸ (Zhang et al. 2019). The jet's Lorentz factor differs from one blob to the next, from 6.6 to 18 across the jet (Savolainen et al.), and its angle to us comes out anywhere from 5° to 15°.

Decision: take the mass, the distance and the broad-line region from GRAVITY's 2018 fit, since the mass was fitted with that distance assumed, like the S-stars' mass and distance. Take the jet's Lorentz factor, 11, from Zhang et al. (2019), who also put the jet at 10°, close to the region's 12°. Give the jet and the broad-line region one axis, 12° from our line of sight, since GRAVITY found the region's rotation lines up with the jet on the sky.

### The clouds

Problem: GRAVITY's model spreads the clouds over a range of radii with a shape it fitted to the data, and that shape isn't in EMMA's sources.

Decision: an exponential spread, starting from 0.23 of the mean radius and cut off at 4 of it, with 48 clouds placed at its quantiles. Evenly spaced quantiles keep the clouds' average radius within 1.5% of the mean radius, without depending on random numbers. Each cloud's orbit is tipped from the disk by an amount spread evenly up to 45°, toward a random direction, and starts at a random point on it. The clouds weigh nothing in EMMA: their real masses are tiny next to 2.6 × 10⁸ M☉.

### Two very different scales

Problem: the broad-line region's clouds are about 4,900 Schwarzschild radii out from the hole. The disk that makes most of the light and the base of the jet are a few to a few tens of Schwarzschild radii. Nothing has resolved 3C 273's disk or the base of its jet.

Decision: the clouds are bodies at their measured distances, so they orbit at their real speeds and periods. The disk and the jet are drawn by the ray tracer up close. The disk is EMMA's Thin disk look, the same one any hole gets: its shape follows the thin-disk model, but its colors are chosen to look good, and a real quasar's disk gives off much of its light in the ultraviolet. The jet's beaming is real: its brightness on each side is multiplied by δ^(2 + α) along each ray, with each ray's own direction. Its shape, a tube 0.5 Rs in radius at 3 Rs from the hole that widens as it goes, and how bright it is at rest, are drawing choices. Up close it's drawn out to 60 Rs. From farther out it becomes a beam, below.

### Where to look from

Problem: Go to looks at other holes from just above their disk. From there 3C 273's jet is side-on and almost invisible, dimmed a thousandfold by its own motion.

Decision: Go to looks at 3C 273 from Earth's direction, the view we have, 12° off the jet, from 20 Rs, about 100 AU. That's what a person floating there would see: the shadow about 15° across, a third of the view, and the disk filling the frame round it. How big a hole looks depends only on how many of its own Schwarzschild radii away you are, so from 20 Rs any hole looks this big. The jet's near part streaks past beside the camera. Turning the view to the side shows the jet fade, and scrolling in goes as close as 6.5 Rs, where the shadow fills the view.

### Seeing it from far away

Problem: the ray tracer only runs once the hole's shadow is big enough on screen. From the scene's starting view the shadow is a speck, so the disk and the jet only showed after Go to.

Decision: while the hole isn't ray traced, EMMA draws the quasar's light as a glow round the hole, and the jet as a beam each way along its axis, 0.5 parsecs long. Each side is as bright as δ^(2 + α) makes it at its angle to where you're looking from, with Γ = 11 and α = 0.8, as up close. A screen can't show a range of 190,000, so the brightness goes on a logarithmic curve six factors of ten deep, measured down from the jet seen head-on. From Earth's direction the near side shows at about 63% of full, from 45° off at about 13%, and the counterjet and the side-on view not at all. The jet points 12° from our line of sight, so in the starting view the beam runs from the hole almost straight toward you, off the edge of the screen.

The length, the curve and the width are drawing choices. The beam is a cone that widens at about 2° for its glow and 0.5° for its bright core, wider than the real jet so it reads as a beam, and its width is a real length, so the end coming toward you looks wider. The real jet runs on for more than 100 kpc (Marchenko et al. 2016).

### The sky there

3C 273 is 550 Mpc away. From there the Sun's sky would have faded out completely, and the sky of 3C 273's own galaxy isn't mapped. EMMA shows the sky as seen from the Sun in every scene, so behind 3C 273 you see our Milky Way. In the solar system, the names on the sky mark where 3C 273 is, in Virgo.

### Time

The innermost clouds go round in about 29 years and the outermost in about 1,500. The scene runs at five years a second, so a cloud at the mean radius goes round in 49 seconds, with a step of 10 days.

## Things to try

1. Pick Quasar 3C 273 and let it run. The inner clouds go round several times while the outer ones barely move. Hover over a cloud to see its speed, a few thousand km/s.
2. Before going anywhere, right-drag to turn the view. The beam fades as you turn away from its line and is gone side-on; turn back and it returns. Untick Jet in the Black holes tab to hide it.
3. Go to 3C 273. The disk is almost face-on and the jet points nearly at you. Right-drag to turn the view to the side and watch the jet fade.
4. Turn Doppler off. The far side of the jet appears, as bright as the near side, which is how the jet would look if it weren't moving. The disk loses its bright side too.
5. Turn Bend light off to see the disk without gravity bending its far side into view.
6. In the solar system, find 3C 273's name on the sky, in Virgo.

## Glossary

### Astronomy

| Term | Meaning |
|---|---|
| Quasar | A very bright active galactic nucleus, often outshining its whole galaxy. Short for quasi-stellar radio source |
| Active galactic nucleus (AGN) | The center of a galaxy where a supermassive black hole is swallowing gas and shining |
| Redshift | How much the expansion of the universe has stretched light's wavelength: z = 0.158 means 15.8% longer |
| Accretion disk | The flat, spinning disk of gas around a black hole, heated as its rings rub against each other |
| Broad-line region | The clouds orbiting a quasar's hole fast enough to broaden its spectral lines |
| Reverberation mapping | Measuring the broad-line region's size from how long its lines take to respond to changes in the disk's light |
| GRAVITY | An instrument at ESO's Very Large Telescope that combines the light of four 8-meter telescopes |
| Jet | A narrow stream of plasma fired from near a black hole at nearly the speed of light |
| Counterjet | The side of a jet that points away from us |
| Position angle | A direction on the sky, measured from north through east |
| Inclination | The angle between an axis and our line of sight |
| Angular-size distance | Distance worked out from how big something of known size looks |
| Luminosity distance | Distance worked out from how bright something of known brightness looks |

### Physics

| Term | Meaning |
|---|---|
| Eddington luminosity | The brightest something can shine before its light pushes infalling gas away: 4π G M m_p c / σ_T |
| Thomson cross-section | How big a target an electron is for light: σ_T = 6.65 × 10⁻²⁹ m² |
| Lorentz factor | Γ = 1/√(1 − β²): 1 at rest, growing without limit near the speed of light |
| Doppler factor | δ = 1/(Γ (1 − β cos θ)): how much a moving source's frequencies are multiplied by on arrival |
| Relativistic beaming | A fast source's light brightened toward its direction of motion and dimmed away from it |
| Spectral index | α in a spectrum that falls as ν^−α |
| Superluminal motion | Motion across the sky that looks faster than light, from a fast source coming nearly toward us |

## Sources

- M. Schmidt (1963), Nature 197, 1040: 3C 273's redshift.
- T. J.-L. Courvoisier (1998), Astronomy and Astrophysics Review 9, 1: 3C 273's magnitude and Galactic position, the missing counterjet, the jet to counterjet ratio and the jet's spectral index.
- GRAVITY Collaboration (2018), Nature 563, 657: the broad-line region's size, shape and inclination, the hole's mass, and the jet's position angle.
- Z.-X. Zhang et al. (2019), ApJ 876, 49: the Hβ lag and width, the light at 5,100 Å, and the jet's Lorentz factor and angle.
- J.-M. Wang et al. (2020), Nature Astronomy 4, 517: the parallax distance, 551.5 Mpc.
- T. Savolainen et al., arXiv 0708.0144: Lorentz factors across the jet, and a blob at 6.5 times the speed of light.
- V. Marchenko et al. (2016), arXiv 1602.01654: the large-scale jet, longer than 100 kpc.
- M. J. Rees (1966), Nature 211, 468: apparent faster-than-light motion.
- K. R. Lind & R. D. Blandford (1985), ApJ 295, 358: beaming in a steady jet.
- N. I. Shakura & R. A. Sunyaev (1973), A&A 24, 337: the thin disk.
- The Eddington luminosity, 1.26 × 10³⁸ erg/s per solar mass: lecture notes on black hole binary astrophysics, arXiv 1807.11489, equation 5.18.
- 3C 273's coordinates and redshift, 0.158339: the Whole Earth Blazar Telescope's 3C 273 page. Its luminosity distance, 749 Mpc, and the Third Cambridge Catalogue's date: Wikipedia's 3C 273 article, which takes the distance from NED.
- TON 618's two mass estimates, and the ceiling near 50 billion solar masses: Wikipedia's TON 618 article and its list of the most massive black holes.
- Constants: CODATA 2018 for the proton's mass and the Thomson cross-section, and the IAU 2015 nominal values for the Sun.
