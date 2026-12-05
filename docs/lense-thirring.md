# Frame dragging: the Lense-Thirring effect

A spinning mass drags space round with it. An orbit near it slowly turns about the spin axis, in the direction of the spin, as if the space it sits in were being stirred. Josef Lense and Hans Thirring worked this out from general relativity in 1918. Round the Earth it turns a satellite's orbit by about 31 thousandths of an arcsecond a year, and laser ranging to the LAGEOS satellites has measured it. Round a spinning black hole it's far stronger. In EMMA, every black hole with spin drags the orbits round it.

## 1. Frame dragging: what it is and why EMMA has it

### A mass that moves pulls sideways

An electric charge at rest pushes and pulls along the line to it. Set the charge moving and it makes a magnetic field too, which pushes on other moving charges sideways, square to their motion. Gravity has the same pattern. A mass at rest pulls along the line to it, as Newton said. A mass that moves, or spins, adds a sideways pull on other moving masses, sometimes called gravitomagnetism. A spinning ball is to gravity roughly what a bar magnet is to electricity.

The sideways pull is tiny next to Newton's: it carries an extra factor of about v/c from the body's motion and another from the spinning mass's. Round a black hole spinning near its limit, the factors aren't small any more.

### The pull

For a light body at r from a spinning mass M, moving at v relative to it, the pull is (IERS Conventions 2010, equation 10.12, with general relativity's γ = 1)

```
a = 2 G M / (c² r³) [ 3/r² (r × v)(r · j) + v × j ]
```

where j is the mass's angular momentum per unit of its mass, J/M. For the Earth, j is about 9.8 × 10⁸ m²/s. For a black hole of spin a*, J = a* G M²/c, so j = a* G M/c.

Both terms are cross products with v, so the pull is always square to the body's velocity. Like a magnetic force, it turns the body's path and never speeds it up or slows it down. It does no work, and the energy of an orbit stays the same.

### What it does to an orbit

Averaged over an orbit, the pull turns the orbit's plane about the spin axis. The line where the orbit crosses the mass's equator, its line of nodes, goes round at

```
dΩ/dt = 2 G J / (c² a³ (1 − e²)^(3/2))
```

in the direction of the spin, the same for every tilt of the orbit (Lense & Thirring 1918). Within the plane it also turns the pericenter, at

```
dω/dt = −6 G J cos i / (c² a³ (1 − e²)^(3/2))
```

with i the orbit's tilt to the equator. For an orbit that goes round the way the mass spins, cos i is positive and the pericenter turns backward, against general relativity's main turn. An orbit in the equator has no line of nodes to turn: its plane stays put, and only its pericenter moves.

### How strong it is

For LAGEOS, 12,270 km from the Earth's center on a nearly circular orbit tilted 110°, the node turns at about 31 milliarcseconds a year and the pericenter at about 31.6 (Ciufolini 1986, as quoted in arXiv gr-qc/0210065). The formulas above give 30.6 and 31.4 with the IERS value of j. Ciufolini and Pavlis (2004) combined the nodes of LAGEOS and LAGEOS 2 to cancel the much larger turn from the Earth's flattening, and measured 99% of general relativity's prediction, to about 10%.

Gravity Probe B measured the same field another way, with gyroscopes in a 642 km polar orbit: their spin axes were dragged by 37.2 ± 7.2 milliarcseconds a year, against general relativity's 39.2 (Everitt et al. 2011).

Round a black hole, frame dragging is the next effect after general relativity's main turn of the pericenter. Their ratio grows as the orbit gets closer, as the square root of GM/(c² a). For S2 round Sgr A*, a spin of 1 would turn the node by about 6.7″ a lap by the formula above, against the 12′ GRAVITY measured for the main turn: about a hundred times smaller, and out of reach so far. Published estimates for S2 differ by a factor of a few, depending on what is counted.

## 2. Problems and decisions

### Which bodies drag

Problem: every spinning body drags space, the Sun and the planets included, but EMMA only knows the spin of its black holes.

Decision: only black holes with spin drag, with j = a* G M/c along their spin axis. The Sun's and the planets' drag is far too small to show, and EMMA has no Earth satellites, whose orbits show the Earth's. The LAGEOS numbers are still checked, by putting the formula through a satellite in the test.

### Sgr A*

Problem: EMMA's Sgr A* doesn't spin, in either scene.

Decision: it stays that way, so the S-stars don't change. The real one's spin hasn't been measured from stars' orbits.

### A light body round a heavy hole

Problem: the pull above is for a body much lighter than the spinning mass. A heavy partner, or two spinning holes, would need the full spin-orbit terms.

Decision: use it for every pair with a spinning hole in it, and give the hole the opposite pull, scaled by the two masses, so the pair's momentum stays the same. The hole's spin doesn't change in return, as it should, so the angular momentum readout drifts a little when a spinning hole drags something heavy.

### Speed dependence

Problem: the pull depends on velocity, which Verlet doesn't handle exactly.

Decision: the same as the gravitational waves' pull. Verlet guesses each body's speed at the end of a piece while it works out the new pull, and IAS15 moves the speeds along its curve. Since the pull does no work, the energy readout doesn't change.

### The Exaggerate slider

Decision: frame dragging scales with the relativity term, and goes off with it. Above 64 bodies, like the relativity term, it only acts on pairs that include one of the 16 heaviest bodies.

### Gargantua

Miller's planet follows its exact orbit and isn't moved by any pull, and that orbit lies in Gargantua's equator anyway. Frame dragging there is already in the orbit's speed and clock, which come from the Kerr solution. Anything else added near Gargantua is dragged.

### Where it shows in the app

A hole from the Add tab spins about the grid's pole, and a click puts a body in the grid's plane, which is the hole's equator. There the plane can't turn, and the drag only slows the pericenter's turn a little. So for now frame dragging shows in the tests, more than on screen.

### Checking it against a real orbit

Problem: the first run of the orbit test came out 2% faster than the formula for a = 100 AU and e = 0.5.

Decision: the test checks against the orbit's own size. EMMA's relativity term pulls harder near pericenter, so a star started with Newton's speed for a = 100 AU binds about 1% more tightly: its orbit comes out at a = 99.0 AU and e = 0.495. The drag goes as 1/a³, so that orbit turns 2% faster, and the simulation matches the formula for it.

## Things to try

1. Run `physics_tests lense_thirring_lageos` to see LAGEOS's 31 milliarcseconds a year come out of the pull.
2. Run `physics_tests lense_thirring_orbit` to see a star's node turn round a spinning hole at Lense and Thirring's rate, and stay put round one that doesn't spin.

## Glossary

| Term | Meaning |
|---|---|
| Frame dragging | Space being dragged round by a spinning mass, so nearby orbits and gyroscopes turn with it |
| Lense-Thirring effect | Frame dragging's turn of an orbit, worked out by Lense and Thirring in 1918 |
| Gravitomagnetism | The sideways part of gravity from moving or spinning masses, like magnetism from moving charges |
| Angular momentum per unit mass (j) | A spinning body's J divided by its mass; for a black hole a* G M / c |
| Line of nodes | The line where a tilted orbit crosses the spinning mass's equator |
| Ascending node (Ω) | Where the orbit crosses the equator going up; its longitude measures the line of nodes |
| Pericenter (ω) | The orbit's closest point, measured in its own plane from the ascending node |
| LAGEOS | Two geodesy satellites tracked by laser ranging; LAGEOS 2 went up in October 1992 |
| Post-Newtonian order | How many factors of v²/c² a correction to Newton carries: frame dragging is 1.5 |

## Sources

- J. Lense & H. Thirring (1918), Physikalische Zeitschrift 19, 156: the turn of the node and the pericenter.
- G. Petit & B. Luzum (eds.) (2010), IERS Conventions (2010), IERS Technical Note 36, chapter 10, equation 10.12: the pull, and the Earth's j of 9.8 × 10⁸ m²/s.
- I. Ciufolini & E. C. Pavlis (2004), Nature 431, 958: the LAGEOS measurement, 99% of the prediction.
- I. Ciufolini et al., arXiv gr-qc/9704065, and arXiv gr-qc/0210065: LAGEOS's orbit (a = 12,270 km, e = 0.0045, i = 110°) and its 31 and 31.6 milliarcseconds a year.
- C. W. F. Everitt et al. (2011), Physical Review Letters 106, 221101: Gravity Probe B's 37.2 ± 7.2 milliarcseconds a year, against 39.2.
- GRAVITY Collaboration (2020), A&A 636, L5: S2's 12′ a lap. GRAVITY Collaboration (2018), A&A 615, L15, appendix A.10, and arXiv 2404.03522: estimates of frame dragging on S2.
