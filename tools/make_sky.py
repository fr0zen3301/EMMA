"""Builds EMMA's sky texture, textures/sky.jpg, from two downloads in tools/sky-source/.

- Deep Star Maps 2020, the whole sky in sky coordinates (ICRS), as Wikimedia Commons'
  32,768 x 16,384 JPEG copy ("Deep Star Maps 2020 - Starmap 2020 64k.jpg"). NASA/Goddard
  Space Flight Center Scientific Visualization Studio, Gaia DR2: ESA/Gaia/DPAC. Public domain.
  Centered on right ascension 0h, right ascension increasing to the left, declination +90 at the top.
- Finkbeiner (2003), the full-sky H-alpha map, Halpha_map.fits, in Galactic coordinates and
  Rayleighs. Its layout is read from its FITS header.

The result is 8192 x 4096 in Galactic coordinates, in the layout EMMA's sky map already uses:
the Galactic center in the middle, longitude increasing to the RIGHT, latitude +90 at the top.
Theory and decisions: personal/real-sky-draft.md.

Then it takes the stars within 100 pc out of the image and writes them out, so EMMA can paint
them back from wherever the camera is (personal/sky-elsewhere-draft.md), from Hipparcos-2,
hip2.dat.gz (van Leeuwen 2007, VizieR I/311):

- textures/sky_far.jpg: the sky without them
- textures/near_stars.csv: each one's Hipparcos number, Galactic position in parsecs from the Sun,
  absolute V magnitude and color, and the Sun as number 0
- textures/star_look.csv: how big and bright the image drew stars of each magnitude, so the
  repainted ones look the same

Needs Python 3 with numpy, Pillow and astropy:  pip install numpy pillow astropy
Run from the project folder:                   python tools/make_sky.py
To redo only the near stars from the last sky.jpg:  python tools/make_sky.py --reuse
"""

from pathlib import Path
import csv
import gzip
import math
import sys

import numpy as np
from PIL import Image
from astropy.io import fits
from astropy.wcs import WCS

# ---------------------------------------------------------------------------- Settings

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "tools" / "sky-source"
HALPHA_PATH = SOURCE / "Halpha_map.fits"
OUT_PATH = ROOT / "textures" / "sky.jpg"

OUT_W, OUT_H = 8192, 4096   # texels; one covers 0.044 degrees
STAR_SHRINK = 2             # read the star map at half size, 16,384 x 8,192, straight from the JPEG
SUPERSAMPLE = 2             # samples per output texel along each side, so no star falls between them
BAND_ROWS = 128             # output rows worked on at a time, to keep memory down
GAMMA = 2.2                 # screen brightness to light, and back

# H-alpha: how its glow is added. Judged by eye; change these and run again
HALPHA_FLOOR = 2.0          # Rayleighs: fainter than this adds nothing (the faint haze far from the band)
HALPHA_SCALE = 20.0         # Rayleighs: where the glow starts to level off
HALPHA_STRENGTH = 0.25      # how much glow, in light added to the picture
HALPHA_TINT = (1.0, 0.25, 0.45)  # reddish pink, as nebulae look in photographs

JPEG_QUALITY = 95

# Equatorial (ICRS) to Galactic, from the Hipparcos Catalogue (ESA 1997). The same numbers as
# ICRS_TO_GALACTIC in engine/include/emma/Galaxy.hpp: keep the two in step
ICRS_TO_GALACTIC = np.array([
    [-0.0548755604, -0.8734370902, -0.4838350155],
    [+0.4941094279, -0.4448296300, +0.7469822445],
    [-0.8676661490, -0.1980763734, +0.4559837762],
])

# Checks on the result. Sirius: l = 227.23, b = -8.89 (SIMBAD). The Magellanic Clouds: LMC at
# l = 280.5, b = -32.9, SMC at l = 302.8, b = -44.3 (NED). The Orion Nebula, M42, by its right
# ascension and declination: 5h 35.3m, -5 deg 25'
STAR_TO_CHECK = ("Sirius", 227.23, -8.89)
CLOUDS_TO_CHECK = [("Large Magellanic Cloud", 280.5, -32.9), ("Small Magellanic Cloud", 302.8, -44.3)]
ORION_RA, ORION_DEC = (5.0 + 35.3 / 60.0) * 15.0, -(5.0 + 25.0 / 60.0)

# ---------------------------------------------------------------------------- Reading the sources


def find_star_map():
    # The Commons file name has an en dash in it, so look for it by its ending
    matches = [p for p in SOURCE.glob("*Starmap_2020_64k.jpg") if "gal" not in p.name]
    if not matches:
        sys.exit(f"No '*Starmap_2020_64k.jpg' in {SOURCE}")
    return matches[0]


def read_star_map(path):
    Image.MAX_IMAGE_PIXELS = None  # Pillow refuses images this big unless told
    image = Image.open(path)
    print(f"star map: {path.name}, {image.width} x {image.height}")
    # The JPEG decoder can shrink by 2, 4 or 8 as it reads, which also averages the pixels
    image.draft("RGB", (image.width // STAR_SHRINK, image.height // STAR_SHRINK))
    image = image.convert("RGB")
    print(f"  read at {image.width} x {image.height}")
    return np.asarray(image)


def read_halpha(path):
    with fits.open(path) as hdul:
        hdu = next(h for h in hdul if h.data is not None and h.data.ndim == 2)
        header = hdu.header
        data = np.nan_to_num(np.asarray(hdu.data, dtype=np.float32), nan=0.0)
        wcs = WCS(header)
    print(f"H-alpha map: {data.shape[1]} x {data.shape[0]}, "
          f"{header.get('CTYPE1')} / {header.get('CTYPE2')}, "
          f"CDELT {header.get('CDELT1')} / {header.get('CDELT2')}, "
          f"from {data.min():.2f} to {data.max():.1f} R")
    if "GLON" not in str(header.get("CTYPE1", "")) or "GLAT" not in str(header.get("CTYPE2", "")):
        sys.exit("The H-alpha map's header doesn't say it's in Galactic longitude and latitude")
    # Degrees per pixel along longitude, whether the header gives CDELT or a CD matrix
    span = abs(data.shape[1] * float(wcs.pixel_scale_matrix[0, 0]))
    if abs(span - 360.0) > 0.5:
        sys.exit(f"The H-alpha map spans {span:.2f} degrees of longitude, not 360")
    return data, wcs


# ---------------------------------------------------------------------------- Sampling


def bilinear(image, x, y, lut=None):
    """image at the continuous pixel position (x, y), where pixel k's center is at k.
    Wraps around in x (longitude), stops at the edges in y. lut turns 8-bit values into light"""
    h, w = image.shape[0], image.shape[1]
    x0 = np.floor(x).astype(np.int64)
    y0 = np.floor(y).astype(np.int64)
    fx, fy = x - x0, y - y0
    x1 = (x0 + 1) % w
    x0 %= w
    y1 = np.clip(y0 + 1, 0, h - 1)
    y0 = np.clip(y0, 0, h - 1)

    def at(yy, xx):
        v = image[yy, xx]
        return lut[v] if lut is not None else v

    if image.ndim == 3:
        fx, fy = fx[..., None], fy[..., None]
    top = at(y0, x0) * (1 - fx) + at(y0, x1) * fx
    bottom = at(y1, x0) * (1 - fx) + at(y1, x1) * fx
    return top * (1 - fy) + bottom * fy


def galactic_to_icrs(l, b):
    """Unit vectors for Galactic longitude l and latitude b (radians), turned to ICRS"""
    g = np.stack([np.cos(b) * np.cos(l), np.cos(b) * np.sin(l), np.sin(b)], axis=-1)
    return g @ ICRS_TO_GALACTIC  # the inverse of a rotation is its transpose


def icrs_to_galactic_deg(ra_deg, dec_deg):
    ra, dec = math.radians(ra_deg), math.radians(dec_deg)
    q = np.array([math.cos(dec) * math.cos(ra), math.cos(dec) * math.sin(ra), math.sin(dec)])
    g = ICRS_TO_GALACTIC @ q
    return math.degrees(math.atan2(g[1], g[0])) % 360.0, math.degrees(math.asin(g[2]))


# ---------------------------------------------------------------------------- Building


def build():
    stars = read_star_map(find_star_map())
    star_h, star_w = stars.shape[0], stars.shape[1]
    halpha, halpha_wcs = read_halpha(HALPHA_PATH)
    halpha_w = halpha.shape[1]

    lut = ((np.arange(256, dtype=np.float32) / 255.0) ** GAMMA).astype(np.float32)
    tint = np.array(HALPHA_TINT, dtype=np.float32)
    out = np.empty((OUT_H, OUT_W, 3), dtype=np.uint8)
    samples = SUPERSAMPLE * SUPERSAMPLE

    for row0 in range(0, OUT_H, BAND_ROWS):
        rows = min(BAND_ROWS, OUT_H - row0)
        light = np.zeros((rows, OUT_W, 3), dtype=np.float32)
        for sy in range(SUPERSAMPLE):
            for sx in range(SUPERSAMPLE):
                # Where each sample sits, in output pixels from the top left corner
                j = row0 + np.arange(rows, dtype=np.float64)[:, None] + (sy + 0.5) / SUPERSAMPLE
                i = np.arange(OUT_W, dtype=np.float64)[None, :] + (sx + 0.5) / SUPERSAMPLE
                l = (i / OUT_W - 0.5) * 2.0 * math.pi   # EMMA's layout: longitude increases to the right
                b = (0.5 - j / OUT_H) * math.pi
                l, b = np.broadcast_arrays(l, b)

                # The star map: right ascension 0h in the middle, increasing to the left
                q = galactic_to_icrs(l, b)
                ra = np.arctan2(q[..., 1], q[..., 0])
                dec = np.arcsin(np.clip(q[..., 2], -1.0, 1.0))
                x = (0.5 - ra / (2.0 * math.pi)) * star_w - 0.5
                y = (0.5 - dec / math.pi) * star_h - 0.5
                light += bilinear(stars, x, y, lut)

                # The H-alpha map, placed by its own header
                hx, hy = halpha_wcs.wcs_world2pix(np.degrees(l), np.degrees(b), 0)
                hx = np.mod(hx, halpha_w)  # the same longitude can come back a whole turn away
                rayleighs = bilinear(halpha, hx, hy)
                glow = np.log1p(np.maximum(rayleighs - HALPHA_FLOOR, 0.0) / HALPHA_SCALE)
                light += (HALPHA_STRENGTH * glow)[..., None] * tint

        light /= samples
        out[row0:row0 + rows] = (np.clip(light, 0.0, 1.0) ** (1.0 / GAMMA) * 255.0 + 0.5).astype(np.uint8)
        print(f"\r  {min(row0 + rows, OUT_H)} of {OUT_H} rows", end="", flush=True)
    print()
    return out


# ---------------------------------------------------------------------------- Checking


def texel(l_deg, b_deg):
    """The output texel at Galactic longitude and latitude, in degrees"""
    l = (l_deg + 180.0) % 360.0 - 180.0
    i = int((l / 360.0 + 0.5) * OUT_W) % OUT_W
    j = min(OUT_H - 1, max(0, int((0.5 - b_deg / 180.0) * OUT_H)))
    return i, j


def brightest(out, l_deg, b_deg, half=0.3):
    """The brightest texel within half a degree-box of a point, as mean of R, G and B"""
    i, j = texel(l_deg, b_deg)
    r = max(1, int(half / 360.0 * OUT_W))
    box = out[max(0, j - r):j + r + 1, [(i + k) % OUT_W for k in range(-r, r + 1)]]
    return float(box.astype(np.float32).mean(axis=2).max())


def average(out, l_deg, b_deg, half=1.0):
    """The average brightness within a box around a point, as mean of R, G and B"""
    i, j = texel(l_deg, b_deg)
    r = max(1, int(half / 360.0 * OUT_W))
    box = out[max(0, j - r):j + r + 1, [(i + k) % OUT_W for k in range(-r, r + 1)]]
    return float(box.astype(np.float32).mean())


def redness(out, l_deg, b_deg, half=0.5):
    """How much redder than green and blue the area around a point is, on average"""
    i, j = texel(l_deg, b_deg)
    r = max(1, int(half / 360.0 * OUT_W))
    box = out[max(0, j - r):j + r + 1, [(i + k) % OUT_W for k in range(-r, r + 1)]].astype(np.float32)
    return float((box[..., 0] - 0.5 * (box[..., 1] + box[..., 2])).mean())


def check(out):
    print("checks (where it should be, and the mirror image across l = 0):")
    ok = True
    # A star: the brightest texel near it. A cloud: the average over a degree around its middle
    name, l, b = STAR_TO_CHECK
    here, mirror = brightest(out, l, b), brightest(out, -l, b)
    good = here > 2.0 * mirror and here > 60.0
    ok &= good
    print(f"  {name:24s} {here:6.1f} there, {mirror:6.1f} mirrored   {'ok' if good else 'WRONG'}")
    for name, l, b in CLOUDS_TO_CHECK:
        here, mirror = average(out, l, b), average(out, -l, b)
        good = here > 2.0 * mirror
        ok &= good
        print(f"  {name:24s} {here:6.1f} there, {mirror:6.1f} mirrored   {'ok' if good else 'WRONG'}")
    l, b = icrs_to_galactic_deg(ORION_RA, ORION_DEC)
    here, mirror = redness(out, l, b), redness(out, -l, b)
    good = here > mirror + 5.0
    ok &= good
    print(f"  {'Orion Nebula (red)':24s} {here:6.1f} there, {mirror:6.1f} mirrored   {'ok' if good else 'WRONG'}"
          f"   (l = {l:.2f}, b = {b:.2f})")
    return ok


# ---------------------------------------------------------------------------- The near stars

HIP_PATH = SOURCE / "hip2.dat.gz"
FAR_PATH = ROOT / "textures" / "sky_far.jpg"
NEAR_PATH = ROOT / "textures" / "near_stars.csv"
LOOK_PATH = ROOT / "textures" / "star_look.csv"

NEAR_PC = 100.0                         # stars closer than this come out of the image
MIN_PARALLAX_SNR = 5.0                  # if their parallax is at least 5 times its error
MAX_RADIUS = 10                         # texels: the biggest star spot looked for
BACKGROUND_FROM, BACKGROUND_TO = 8, 12  # texels: the ring the sky around a star is measured in
EDGE = 0.004                            # light above the sky around it where a spot ends, at least
EDGE_SHARE = 0.1                        # or this share of the spot's peak, whichever is more
LOOK_FROM, LOOK_TO, LOOK_STEP = -2.0, 13.0, 0.5  # magnitudes in star_look.csv
COLOR_FROM, COLOR_TO = 2.0, 6.5         # V: stars bright enough to show their color, not so bright they saturate
BV_STEP = 0.1                           # B - V per row of the color table
SUN_BV = 0.656                          # the Sun's B - V (Wikipedia, "Color index")
SUN_ABS_MAG = 4.83                      # V (Binney & Merrifield; Willmer 2018 gives 4.81)
SIRIUS_HIP, RIGEL_HIP = 32349, 24436    # for the checks: Sirius is near, Rigel isn't


def hp_to_v(hp, bv):
    """Johnson V from Hipparcos' Hp and B - V (ESA SP-1200, Vol. 1, Table 1.3.5), for -0.2 < B-V < 1.8"""
    bv = np.clip(bv, -0.2, 1.8)
    return hp - (0.304 * bv - 0.202 * bv ** 2 + 0.107 * bv ** 3 - 0.045 * bv ** 4)


def read_near_stars(path):
    """Hipparcos-2's stars within NEAR_PC with a good parallax, brightest first. Bytes from the ReadMe:
    HIP 1-6, RArad 16-28, DErad 30-42, Plx 44-50, e_Plx 84-89, Hpmag 130-136, B-V 153-158"""
    rows = []
    with gzip.open(path, "rt") as f:
        for line in f:
            try:
                hip, ra, dec = int(line[0:6]), float(line[15:28]), float(line[29:42])
                plx, eplx, hp = float(line[43:50]), float(line[83:89]), float(line[129:136])
            except ValueError:
                continue
            if plx < 1000.0 / NEAR_PC or plx < MIN_PARALLAX_SNR * eplx:
                continue
            text = line[152:158].strip()
            bv = float(text) if text else 0.65  # a missing color counts as Sun-like
            rows.append((hip, ra, dec, plx, hp, bv))
    hip, ra, dec, plx, hp, bv = (np.array(c) for c in zip(*rows))
    v = hp_to_v(hp, bv)
    order = np.argsort(v)
    hip, ra, dec, plx, v, bv = hip[order], ra[order], dec[order], plx[order], v[order], bv[order]
    q = np.stack([np.cos(dec) * np.cos(ra), np.cos(dec) * np.sin(ra), np.sin(dec)], axis=-1)
    g = q @ ICRS_TO_GALACTIC.T
    pc = 1000.0 / plx
    return {"hip": hip, "dir": g, "pc": pc, "v": v, "bv": bv, "abs": v - 5.0 * np.log10(pc / 10.0)}


def star_texel(d):
    """The texel a Galactic direction falls in, in EMMA's layout, and its latitude in radians"""
    l, b = math.atan2(d[1], d[0]), math.asin(max(-1.0, min(1.0, d[2])))
    i = int((l / (2.0 * math.pi) + 0.5) * OUT_W) % OUT_W
    j = min(OUT_H - 1, max(0, int((0.5 - b / math.pi) * OUT_H)))
    return i, j, b


def ellipse(i, j, b, reach):
    """The texels within reach of (i, j), measured on the sky: the map is stretched across by
    1 / cos(latitude), so the patch is wider there. Returns rows, columns and each one's distance"""
    cosb = max(math.cos(b), 0.05)
    rx = min(int(math.ceil(reach / cosb)), OUT_W // 4)
    rows = np.arange(max(0, j - reach), min(OUT_H, j + reach + 1))
    across = np.arange(-rx, rx + 1)
    cols = (i + across) % OUT_W
    dy = (rows - j).astype(np.float64)[:, None]
    dx = (across * cosb)[None, :]
    return rows, cols, np.sqrt(dy * dy + dx * dx)


def take_out(img, lut, i, j, b):
    """Measures a star's spot near texel (i, j) and fills it with the sky around it. Returns its
    light above the sky (R, G, B), its peak and its radius in texels, in light, not 8-bit values"""
    # The map's spot can sit a texel or two from Hipparcos' 1991 position: find its brightest texel
    rows, cols, rho = ellipse(i, j, b, 2)
    near = lut[img[np.ix_(rows, cols)]].mean(axis=2)
    near = np.where(rho <= 2.0, near, -1.0)
    k = np.unravel_index(int(np.argmax(near)), near.shape)
    j, i = int(rows[k[0]]), int(cols[k[1]])

    rows, cols, rho = ellipse(i, j, b, BACKGROUND_TO)
    patch = lut[img[np.ix_(rows, cols)]]
    ring = (rho >= BACKGROUND_FROM) & (rho <= BACKGROUND_TO)
    if not ring.any():
        return None
    sky = np.median(patch[ring], axis=0)
    above = patch.mean(axis=2) - sky.mean()
    peak = float(above[rho <= 1.0].max())
    edge = max(EDGE, EDGE_SHARE * peak)
    radius = MAX_RADIUS
    for r in range(1, MAX_RADIUS + 1):
        shell = (rho >= r - 0.5) & (rho < r + 0.5)
        if shell.any() and above[shell].mean() < edge:
            radius = r
            break
    spot = rho <= radius
    light = (patch[spot] - sky).sum(axis=0)

    fill = (np.clip(sky, 0.0, 1.0) ** (1.0 / GAMMA) * 255.0 + 0.5).astype(np.uint8)
    sub = img[np.ix_(rows, cols)]
    sub[spot] = fill
    img[np.ix_(rows, cols)] = sub
    return light, peak, radius


def star_look(v, light, peak):
    """How bright and big the image drew stars of each magnitude: the median light and peak in
    each half-magnitude bin, filled in where a bin is empty and made to fall with magnitude"""
    mags = np.arange(LOOK_FROM, LOOK_TO + 0.5 * LOOK_STEP, LOOK_STEP)
    lum = light.mean(axis=1)
    good = lum > 0.0
    flux = np.full(mags.shape, np.nan)
    top = np.full(mags.shape, np.nan)
    count = np.zeros(mags.shape, dtype=int)
    for k, m in enumerate(mags):
        sel = good & (np.abs(v - m) < 0.5 * LOOK_STEP)
        count[k] = int(sel.sum())
        if count[k] >= 3:
            flux[k], top[k] = np.median(lum[sel]), np.median(peak[sel])
    known = ~np.isnan(flux)
    # Empty bins: straight lines in log light between their neighbors, flat past the ends
    flux = 10.0 ** np.interp(mags, mags[known], np.log10(flux[known]))
    top = 10.0 ** np.interp(mags, mags[known], np.log10(np.maximum(top[known], 1e-6)))
    # Fainter is never brighter
    flux, top = np.minimum.accumulate(flux), np.minimum.accumulate(top)
    return mags, flux, top, count


def colors_by_bv(bv, v, light, peak):
    """The color the image gives stars of each B - V, from the stars bright enough to show one: a
    faint star adds the same level or two to R, G and B, and looks grey. Returns the table and a
    color for every star from its B - V. Colors average 1 across R, G and B"""
    lum = light.mean(axis=1)
    own = light / np.maximum(lum, 1e-12)[:, None]
    usable = (v >= COLOR_FROM) & (v <= COLOR_TO) & (peak < 0.9) & (lum > 1e-3)
    bins = np.arange(-0.3, 2.0 + 0.5 * BV_STEP, BV_STEP)
    table = np.full((len(bins), 3), np.nan)
    count = np.zeros(len(bins), dtype=int)
    for k, c in enumerate(bins):
        sel = usable & (np.abs(bv - c) < 0.5 * BV_STEP)
        count[k] = int(sel.sum())
        if count[k] >= 3:
            table[k] = np.median(own[sel], axis=0)
            table[k] /= table[k].mean()
    known = ~np.isnan(table[:, 0])
    for ch in range(3):
        table[:, ch] = np.interp(bins, bins[known], table[known, ch])
    colors = np.stack([np.interp(bv, bins, table[:, ch]) for ch in range(3)], axis=-1)
    return bins, table, count, colors


def near_stars(sky_img):
    if not HIP_PATH.exists():
        sys.exit(f"No {HIP_PATH.name} in {SOURCE}: Hipparcos-2, VizieR I/311")
    stars = read_near_stars(HIP_PATH)
    n = len(stars["hip"])
    print(f"near stars: {n} within {NEAR_PC:.0f} pc with parallax >= {MIN_PARALLAX_SNR:.0f} x its error")

    lut = ((np.arange(256, dtype=np.float32) / 255.0) ** GAMMA).astype(np.float32)
    far = sky_img.copy()
    texels = [star_texel(d) for d in stars["dir"]]
    sirius = None
    k_sirius = int(np.where(stars["hip"] == SIRIUS_HIP)[0][0]) if SIRIUS_HIP in stars["hip"] else -1
    if k_sirius >= 0:
        i, j, _ = texels[k_sirius]
        sirius = float(lut[far[j, i]].mean())

    light = np.zeros((n, 3))
    peak = np.zeros(n)
    radius = np.zeros(n, dtype=int)
    for k, (i, j, b) in enumerate(texels):  # brightest first, so a faint star in a bright one's spot goes with it
        got = take_out(far, lut, i, j, b)
        if got is not None:
            light[k], peak[k], radius[k] = got
        if k % 2000 == 0:
            print(f"\r  {k} of {n}", end="", flush=True)
    print(f"\r  {n} of {n} taken out")

    mags, flux, top, count = star_look(stars["v"], light, peak)
    bins, table, used, color = colors_by_bv(stars["bv"], stars["v"], light, peak)
    sun_color = np.array([np.interp(SUN_BV, bins, table[:, ch]) for ch in range(3)])

    # Checks: Sirius is gone, Rigel (260 pc, not near) is still there
    ok = True
    if k_sirius >= 0:
        i, j, _ = texels[k_sirius]
        after = float(lut[far[j, i]].mean())
        good = after < 0.2 * sirius
        ok &= good
        print(f"  Sirius taken out: {sirius:.4f} before, {after:.4f} after   {'ok' if good else 'WRONG'}")
    else:
        ok = False
        print("  Sirius isn't among the near stars   WRONG")
    print(f"  Rigel {'is' if RIGEL_HIP in stars['hip'] else 'is not'} among the near stars (it shouldn't be)")
    ok &= RIGEL_HIP not in stars["hip"]
    print(f"  colors from {int(used.sum())} stars of V {COLOR_FROM} to {COLOR_TO} (B-V, stars, R G B):")
    for c, n_used, rgb in zip(bins, used, table):
        if abs(c * 2 - round(c * 2)) < 1e-6 and -0.2 <= c <= 1.6:  # every 0.5
            print(f"    {c:5.1f} {n_used:5d}  {rgb.round(3)}")
    good = table[-1, 0] > table[0, 0] and table[-1, 2] < table[0, 2]
    ok &= good
    print(f"  red stars redder than blue ones: {'ok' if good else 'WRONG'}")
    print(f"  the Sun's color, B-V {SUN_BV}: {sun_color.round(3)}")
    print("  how the image drew stars (V, stars, light, peak):")
    for m, c, f, t in zip(mags, count, flux, top):
        if c > 0 and abs(m - round(m)) < 1e-9:
            print(f"    {m:5.1f} {c:6d} {f:9.4f} {t:7.4f}")

    FAR_PATH.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(far).save(FAR_PATH, quality=JPEG_QUALITY, subsampling=0, optimize=True)
    print(f"wrote {FAR_PATH.relative_to(ROOT)}: {FAR_PATH.stat().st_size / 1e6:.1f} MB")
    with open(NEAR_PATH, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["hip", "x_pc", "y_pc", "z_pc", "abs_v", "r", "g", "b"])
        w.writerow([0, 0, 0, 0, SUN_ABS_MAG, *(f"{c:.3f}" for c in sun_color)])
        for k in range(n):
            p = stars["dir"][k] * stars["pc"][k]
            w.writerow([int(stars["hip"][k]), f"{p[0]:.4f}", f"{p[1]:.4f}", f"{p[2]:.4f}",
                        f"{stars['abs'][k]:.3f}", *(f"{c:.3f}" for c in color[k])])
    print(f"wrote {NEAR_PATH.relative_to(ROOT)}: {n + 1} stars, the Sun first")
    with open(LOOK_PATH, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["v", "light", "peak"])
        for m, fl, t in zip(mags, flux, top):
            w.writerow([f"{m:.1f}", f"{fl:.6g}", f"{t:.6g}"])
    print(f"wrote {LOOK_PATH.relative_to(ROOT)}")
    return ok


def main():
    reuse = "--reuse" in sys.argv[1:]
    if reuse and OUT_PATH.exists():
        Image.MAX_IMAGE_PIXELS = None
        out = np.array(Image.open(OUT_PATH).convert("RGB"))
        print(f"reusing {OUT_PATH.relative_to(ROOT)}")
        ok = True
    else:
        out = build()
        ok = check(out)
        OUT_PATH.parent.mkdir(parents=True, exist_ok=True)
        Image.fromarray(out).save(OUT_PATH, quality=JPEG_QUALITY, subsampling=0, optimize=True)
        size = OUT_PATH.stat().st_size / 1e6
        print(f"wrote {OUT_PATH.relative_to(ROOT)}: {OUT_W} x {OUT_H}, {size:.1f} MB")
        if size > 25.0:
            print("  over 25 MB: think about Git LFS before committing it")
    if not ok:
        sys.exit("Some checks failed: the sky may be mirrored or shifted. Don't commit it yet")
    if not near_stars(out):
        sys.exit("Some near-star checks failed. Don't commit sky_far.jpg or the CSV files yet")


if __name__ == "__main__":
    main()
