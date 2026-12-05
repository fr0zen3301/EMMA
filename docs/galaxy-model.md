# The Milky Way away from the Sun

Near the Sun, EMMA's sky is a photograph: NASA's Deep Star Maps, with the 22,152 nearest stars painted back from wherever the camera is. Fly a few hundred parsecs away and that photograph no longer applies: it shows the Milky Way as seen from here. So between 100 and 900 pc from the Sun it fades into a Milky Way painted from where the camera is: ESA's face-on picture of the Galaxy for the disk's arms, bar and colors, a published model of the Galaxy for its thickness, its dust and the star cluster round Sgr A*, and the light of each line of sight added up through it. From outside you see the spiral; from inside the disk, its band; at Sgr A*, the inside of the star cluster there.

## 1. The model: what it is and why EMMA has it

### Why a model at all

Gaia measures where stars are in 3D well only near the Sun. Toward the center, dust hides most stars, so no measured 3D map of the center or the far side of the Galaxy exists. Away from the Sun the Galaxy has to come from a model, built the same way in every direction.

### A Galaxy in a few formulas

The model is McMillan's (2017), fitted to the Milky Way's rotation, to masers with measured distances, and to star counts. It splits the Galaxy into smooth parts, each a formula:

- **The bulge**, the swarm of old stars in the middle, a few kiloparsecs across and flattened to half as thick as it is wide:

  ```
  ρ = ρ₀ / (1 + m/r₀)^α exp(−(m/r_cut)²),   m = √(R² + (z/q)²)
  ```

  with ρ₀ = 98.4 M☉/pc³, r₀ = 75 pc, α = 1.8, r_cut = 2.1 kpc and q = 0.5. It holds 8.88 × 10⁹ M☉.

- **The thin and thick disks**, where most stars, the Sun included, live. Each thins out exponentially away from the center and away from the plane:

  ```
  ρ = Σ₀ / (2 z_d) exp(−|z|/z_d − R/R_d)
  ```

  The thin disk has Σ₀ = 896 M☉/pc², R_d = 2.5 kpc and z_d = 300 pc; the thick disk 183 M☉/pc², 3.02 kpc and 900 pc. They hold 3.52 × 10¹⁰ and 1.05 × 10¹⁰ M☉. With the bulge, the Galaxy's stars come to 5.46 × 10¹⁰ M☉, against the 5.43 × 10¹⁰ McMillan gives.

- **The gas**, atomic and molecular, in two thin layers with a hole in the middle where the bar has cleared it:

  ```
  ρ = Σ₀ / (4 z_d) exp(−R_m/R − R/R_d) sech²(z / 2z_d)
  ```

  Atomic hydrogen has Σ₀ = 53.1 M☉/pc², R_d = 7 kpc, R_m = 4 kpc and z_d = 85 pc, 1.1 × 10¹⁰ M☉ in all; molecular gas 2,180 M☉/pc², 1.5 kpc, 12 kpc and 45 pc, 1.2 × 10⁹ M☉, densest in a ring 4 kpc from the center.

Here R is the distance from the Galaxy's axis and z the height above its plane. The Sun sits R₀ = 8.15 kpc from the center, in the plane.

### The nuclear star cluster

Sgr A* sits in a dense ball of stars, the nuclear star cluster: 2.5 × 10⁷ M☉, half its light inside 4.2 pc as we see it, flattened to 0.71 toward the plane (Schödel et al. 2014). Seen in projection its light follows a Sérsic profile of index 2. EMMA uses the 3D density whose projection is that profile, from Prugniel & Simien (1997):

```
ρ = ρ₀ (m/R_e)^−p exp(−b (m/R_e)^(1/n))
```

with n = 2, b = 3.672 and p = 0.709. By the model, a parsec from Sgr A* the stars are packed about four million times more densely than round the Sun, and at 4 pc still a quarter of a million times.

### Dust from gas

Dust is mixed in with the gas, at roughly the same ratio everywhere in the disk, so EMMA's dust follows its gas. Each hydrogen atom along the line of sight dims visible light by 5.3 × 10⁻²² magnitudes per cm² (Bohlin, Savage & Drake 1978, with A_V = 3.1 E(B − V)), and the gas holds one hydrogen atom for each 1.4 hydrogen masses: Draine (2011) counts 6.7 × 10⁹ M☉ of interstellar gas for 4.9 × 10⁹ M☉ of hydrogen, 1.37, and hydrogen is about 70% of it by mass, 1.43. Blue light is dimmed more than red, 1.32 and 0.75 times as much as visible (Cardelli, Clayton & Mathis 1989). In the plane near the Sun that dims light by about 2 magnitudes per kiloparsec; toward the Galactic center it adds up to over 10 magnitudes, which is why the center can't be seen in visible light from here.

### ESA's picture for the disk

A smooth model has no spiral arms, no bar and no dust lanes. Nobody has measured those across the whole Galaxy either. ESA's January 2025 face-on impression of the Milky Way, by Stefan Payne-Wardenaar for the Gaia team, draws them as the last decade of Gaia results have them: the bar, more inclined to the Sun than older pictures had it, the arms, the dust and the clusters. EMMA uses it for the disk's light and color seen from above.

To lay it on the Galaxy it needs a scale and a center. ESA's labelled version has distance rings round the Sun, 5 and 10 kpc: they give 3.98 pc per pixel of the 10,000 px original, the whole picture 39.8 kpc across, to about 2%. The center is the middle of the bar, at the middle of the picture, and the Sun sits straight below it, at 6 o'clock, 8.15 kpc out. The picture is seen from the north Galactic pole: the near end of the bar is on the side the Sun moves toward, which is where Galactic longitude 90° lies from the north. EMMA's copy is 4096 px, 9.7 pc a texel.

The picture is flat, so its light is spread above and below the plane, as exp(−|z|/h) / 2h: McMillan's thin disk's 300 pc, thickening to 800 pc at the center where the bulge puffs up. Its total light is set to McMillan's 5.43 × 10¹⁰ M☉ of stars, in the same units as the model, so the nuclear cluster, too small to show in the picture, keeps its share.

### Adding up a line of sight

For each direction, EMMA follows the line of sight from the camera through the Galaxy. Each step adds the light of the stars there, in their color, dimmed in each color by the dust between them and the camera. A step is the shortest of: a tenth of the distance to the center, so the bulge's and the cluster's cusps are followed down to about 20 AU; a quarter of the height above the plane over how steeply the line crosses it, so the thin disk and the dust layers are never stepped over; enough to dim the light by a quarter of a magnitude; and 2 kpc. A line stops once it's past the Galaxy's edge, 40 kpc out or 15 kpc above or below, and heading away.

### Matching the photograph

The model's light has no natural brightness on the screen, so it's scaled to the photograph's: from the Sun, the median of the photo's light over the model's along the band, within 20° of the plane. With that, the model takes over from the photo between 100 and 900 pc without a jump. Where the whole sky is brighter than ours, near Sgr A* above all, the exposure is turned down so its average matches the photo's, the way an eye adjusts, and its shape still shows.

## 2. Problems and decisions

### Why not Gaia's simulated Galaxy

Problem: Gaia DR4 comes with a simulated Milky Way of 3.9 billion stars.

Decision: not used. It holds only the stars Gaia could see from the Sun, down to magnitude 21 with dust applied (Robin et al. 2012), so most bulge stars behind the dust are missing from it. Seen from Sgr A* it would show stars mostly in the directions back toward the Sun.

### A picture where nothing is measured

Problem: the arms, the bar and the dust lanes seen from above are an artist's work, built on Gaia's results but not a map.

Decision: use it for the disk's light and color, and say so. The model gives everything a picture can't: how thick the disk is, the dust between the camera and the light, the cluster round Sgr A*, and the light's total. The picture's thickness profile is a drawing choice, and so are the colors of the model's own parts when it's drawn without the picture.

### The bulge's mass

Problem: McMillan's Table 3 lists the bulge at 9.23 × 10⁹ M☉ with ρ₀ = 98.4 M☉/pc³, but that density gives 8.88 × 10⁹ when the formula is added up. His own section 2.1 pairs 8.9 × 10⁹ M☉ with 99.3 M☉/pc³, which matches the sum.

Decision: keep Table 3's density, so the bulge holds 8.88 × 10⁹ M☉, 4% under Table 3's mass, and the test checks it against the section's pairing. The total of all the stars is still within 0.5% of McMillan's.

### McMillan's gas mass formula

Problem: the paper gives a gas disk's mass as 2π Σ₀ R_d R_m K₂(2√(R_m/R_d)), half the masses in its own Table 1.

Decision: the integral of the density has a factor 2 more, and adding up the density gives Table 1's masses: 1.07 × 10¹⁰ and 1.23 × 10⁹ M☉ against 1.1 × 10¹⁰ and 1.2 × 10⁹.

### Stepping through the Galaxy

Problem: the first version stepped from the camera in steps growing by the same factor, out to 60 kpc. From outside the Galaxy its steps were kiloparsecs long, stepped right over the 300 pc disk and the 45 to 85 pc dust layers, and drew them as straight stripes; and from 64 kpc away it never reached the far side.

Decision: steps sized to the Galaxy round them, as above.

### Sharp from outside

Problem: the sky map the model is first painted into is 1024 × 512 texels, a third of a degree each, too coarse for the arms seen from outside.

Decision: the Milky Way is also drawn straight onto the screen, one line of sight per pixel at half the screen's size, and drawn again only when the camera or the exposure changes. The sky map stays for the ray tracer, so black holes bend the same Milky Way.

### The Sun's orbit

Problem: the galaxy view's straight arrow for the Sun's direction looks wrong once the whole Galaxy is in view, and the grid lies over it.

Decision: past about 400 pc the galaxy view draws the Sun's whole orbit instead, the circle it carries the Sun along round Sgr A*, with an arrow along it at the Sun and the time for a lap, 203 million years at 247 km/s and 8.15 kpc. The grid fades out between 400 pc and 1.6 kpc.

### What's left out

The Sagittarius dwarf galaxy, painted into ESA's picture, sits flat in EMMA's disk, though the real one is about 14° below the plane on the far side. The dust is the model's smooth layers, so it doesn't follow the picture's lanes. Stars beyond the 22,152 near ones aren't points, so the sky inside the cluster round Sgr A* is an even glow where the real one would be packed with stars. The flat disk of stars round the cluster, about 230 pc across (Launhardt et al. 2002), isn't in the model. The Sun sits in the plane, though it's about 20 pc above it.

## Things to try

1. In the solar system, turn on the galaxy view and zoom all the way out, then press T: ESA's spiral, with Sgr A* on the bar and the Sun's orbit through the Orion Arm.
2. Tilt the view toward edge-on and watch the bulge stand up from the disk and the dust layer cut across it.
3. Go to Sgr A*: the sky from inside the nuclear star cluster.
4. Run `physics_tests galaxy_model_masses`, `galaxy_model_shape`, `galaxy_sky_light` and `galaxy_face_map`.

## Glossary

| Term | Meaning |
|---|---|
| Bulge | The swarm of old stars in the Galaxy's middle, a bar about 5 kpc long seen from above |
| Thin and thick disk | The flat disks most stars live in, about 300 and 900 pc thick |
| Nuclear star cluster | The dense ball of stars round Sgr A*, half its light within about 4 pc |
| Sérsic profile | How a galaxy's or cluster's light falls off with radius, seen in projection |
| Extinction (A_V) | How much dust dims light, in magnitudes |
| Face-on | Seen from straight above the disk |
| Exposure | How bright the picture is made, like a camera's or an eye's setting |

## Sources

- ESA's face-on impression of the Milky Way, January 2025, and its labelled version: ESA/Gaia/DPAC, Stefan Payne-Wardenaar, CC BY-SA 3.0 IGO. EMMA's `textures/milky_way_face_on.jpg` is a resized copy under the same license.
- P. J. McMillan (2017), MNRAS 465, 76, arXiv 1608.00971: the bulge, the disks and the gas (Tables 1 and 3).
- R. Schödel et al. (2014), A&A 566, A47: the nuclear star cluster.
- P. Prugniel & F. Simien (1997), A&A 321, 111; L. Ciotti & G. Bertin (1999), A&A 352, 447; G. B. Lima Neto, D. Gerbal & I. Márquez (1999), MNRAS 309, 481: the density behind a Sérsic profile.
- R. C. Bohlin, B. D. Savage & J. F. Drake (1978), ApJ 224, 132: hydrogen per unit of reddening.
- J. A. Cardelli, G. C. Clayton & J. S. Mathis (1989), ApJ 345, 245: A_V = 3.1 E(B − V), and the dimming in red and blue.
- B. T. Draine (2011), Physics of the Interstellar and Intergalactic Medium, Table 1.2: the gas's mass against its hydrogen's.
- A. C. Robin et al. (2012), A&A 543, A100: what Gaia's simulated Galaxy holds.
- R. Launhardt, R. Zylka & P. G. Mezger (2002), A&A 384, 112: the nuclear stellar disk.
- M. J. Reid et al. (2019), ApJ 885, 131: R₀ and the Sun's 247 km/s.
