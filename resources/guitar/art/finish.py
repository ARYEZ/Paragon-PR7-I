# THE GUITAR page's ART STYLE pictures (PR7-I 0.9.0), made from guitar3d.py's render passes (GUITAR_LAYERS=1):
#
#   python3 finish.py comic <comic.exr> <out folder>
#       comic.jpg            the COMIC style: the guitar (GUITAR_STYLE=comic) on the Tron grid redrawn in comic ink
#       comic-layer.jpg/.png the same guitar alone (colour / see-through mask), for a background picture of your own
#   python3 finish.py tron-layer <tron-layer.exr> <out folder>      (rendered with GUITAR_FLOOR=0)
#       tron-layer.jpg/.png  the TRON guitar alone, for a background picture of your own
#
# The colours go through process_guitar.py's family_hues (the plugin pulls them in again as it loads). A layer's .png
# is its alpha alone (grey: white = the guitar, a soft drop shadow round it), the .jpg its colour (black where only the
# shadow is): the plugin lays colour * alpha over the picture. Needs numpy, scipy, pillow and OpenEXR.
import json, os, sys
import numpy as np
import OpenEXR
from PIL import Image, ImageDraw
from scipy import ndimage as ndi

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
MODE, EXR, OUTDIR = sys.argv[1], sys.argv[2], sys.argv[3]

def family_hues(rgb8):
    # process_guitar.py's, without running that script's file arguments
    src = open(os.path.join(os.path.dirname(HERE), "process_guitar.py")).read()
    src = src[src.index("LOW, HIGH"):src.index("picture, moved")]
    scope = {"np": np}
    exec(src, scope)
    return scope["family_hues"](rgb8)[0]

def load(path):
    f = OpenEXR.File(path, separate_channels=True)
    raw = {}
    for part in f.parts:
        for k, v in part.channels.items():
            layer, ch = k.rsplit(".", 1)
            raw.setdefault(layer.replace("ViewLayer.", ""), {})[ch] = v.pixels
    P = {"combined": np.dstack([raw["Combined"][c] for c in "RGBA"]).astype(np.float32),
         "Emission": np.dstack([raw["Emission"][c] for c in "RGB"]).astype(np.float32),
         "mat": np.round(raw["Material Index"]["X"]).astype(int)}
    return P

P = load(EXR)
names = {int(k): v for k, v in json.load(open(os.path.splitext(EXR)[0] + "-materials.json")).items()}
def mat(name): return [k for k, v in names.items() if v == name][0]
H, W = P["mat"].shape
SC = W / 1600.0
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
u, v = xx / W, yy / H
def hx(h): return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], np.float32) / 255.0
def disp(lin):
    lin = np.clip(lin, 0, None)
    return np.where(lin <= 0.0031308, lin * 12.92, 1.055 * np.power(lin, 1 / 2.4) - 0.055)
def to8(img): return np.clip(img * 255 + 0.5, 0, 255).astype(np.uint8)
def save(img, name, quality=90):
    Image.fromarray(family_hues(to8(img))).save(os.path.join(OUTDIR, name), quality=quality, subsampling=0, optimize=True)
    print("saved", name)
def save_alpha(a, name):
    Image.fromarray(to8(a), "L").save(os.path.join(OUTDIR, name), optimize=True)
    print("saved", name)
def drop_shadow(mask):
    # soft, down and to the right of the guitar, as if lit from the top left
    sh = ndi.gaussian_filter(mask.astype(np.float32), 10 * SC)
    return np.roll(np.roll(sh, int(12 * SC), 0), int(10 * SC), 1) * 0.7

def kuwahara(im, r):
    # a painterly smoothing: each pixel takes the mean of whichever of its four neighbouring squares is flattest
    lum = im.mean(axis=2)
    k = r + 1
    means, vars_ = [], []
    for dy, dx in ((-r, -r), (-r, 0), (0, -r), (0, 0)):
        m = np.stack([ndi.uniform_filter(im[..., i], k) for i in range(3)], -1)
        l = ndi.uniform_filter(lum, k)
        l2 = ndi.uniform_filter(lum * lum, k)
        sh = (-(dy + r // 2), -(dx + r // 2))
        means.append(np.roll(m, sh, (0, 1)))
        vars_.append(np.roll(l2 - l * l, sh, (0, 1)))
    idx = np.argmin(np.stack(vars_), axis=0)
    return np.take_along_axis(np.stack(means), idx[None, ..., None].repeat(3, -1), 0)[0]

def grad(t):
    # the family's gradient: pink, red, orange
    t = np.clip(t, 0, 1)[..., None]
    pink, red, orange = hx("ff2d6e"), hx("ff2a2e"), hx("ff6a24")
    return np.where(t < 0.5, pink + (red - pink) * (t * 2), red + (orange - red) * ((t - 0.5) * 2))

os.makedirs(OUTDIR, exist_ok=True)

if MODE == "tron-layer":
    alpha = np.clip(P["combined"][..., 3], 0, 1)
    colour = disp(P["combined"][..., :3] / np.maximum(alpha, 1e-4)[..., None])
    lum = colour.mean(axis=2, keepdims=True)
    colour = np.clip(colour * np.clip(lum / 0.5, 0.3, 1.0) ** 1.3 * 1.1, 0, 1)   # the lacquer as black as guitar.jpg's
    # the neon's glow (guitar.jpg's comes from Blender 4's compositor), carried past the guitar's edge
    pre = colour * alpha[..., None]
    bright = np.clip(pre - 0.45, 0, None)
    glow = np.clip(ndi.gaussian_filter(bright, (4 * SC, 4 * SC, 0)) * 1.2 + ndi.gaussian_filter(bright, (12 * SC, 12 * SC, 0)) * 0.8, 0, 1)
    pre = 1 - (1 - pre) * (1 - 0.4 * glow * alpha[..., None])                    # on the guitar: screened over it
    shadow = drop_shadow(alpha > 0.5) * (1 - alpha)
    pre = pre + glow * (1 - alpha[..., None])
    a = np.clip(np.maximum(alpha + shadow, glow.max(axis=2) * (1 - alpha)), 0, 1)
    save(np.where(a[..., None] > 1e-3, pre / np.maximum(a, 1e-3)[..., None], 0), "tron-layer.jpg")
    save_alpha(a, "tron-layer.png")
    sys.exit()

# COMIC: the guitar treated as a painted poster's, on the Tron grid redrawn in comic ink
floor = (P["mat"] == mat("grid floor")) | (P["combined"][..., 3] < 0.5)
guitar = ~floor
g = disp(P["combined"][..., :3])
gg = np.clip((g - 0.02) * 1.25, 0, 1.4)                                   # a little more contrast
lum = gg.mean(axis=2, keepdims=True)
gg = np.clip(gg * np.clip(lum / 0.5, 0.25, 1.0) ** 1.2, 0, 1)            # the lacquer black, the metal keeps its shine
gtr = kuwahara(gg, max(1, int(round(2 * SC))))

# the accent stripes across the upper body, in the family's gradient, inked
lac = P["mat"] == mat("onyx lacquer")
sl = (xx * 0.55 + yy) / W
stripe = (((sl > 0.215) & (sl < 0.245)) | ((sl > 0.262) & (sl < 0.272))) & lac & (yy < 0.48 * H)
if stripe.any():
    xs = np.where(stripe.any(axis=0))[0]
    tcol = grad((xx - xs.min()) / max(1, xs.max() - xs.min()))
    edge = ndi.binary_dilation(stripe, iterations=max(1, int(round(1 * SC)))) & ~stripe & lac
    gtr[stripe] = tcol[stripe] * 0.9 + 0.1
    gtr[edge] = 0

# the grid redrawn bold: ink edges, a lit core, fading out to the window's edges; halftone dots where the light pools
em = disp(P["Emission"]).max(axis=2) * floor
lines = em > 0.12
fade = np.clip(1.15 - np.hypot((u - 0.5) * 1.0, (v - 0.55) * 1.3) * 1.25, 0.18, 1.0)
fat = ndi.binary_dilation(lines, iterations=max(1, int(round(0.75 * SC))))
ink = ndi.binary_dilation(fat, iterations=max(1, int(round(1 * SC)))) & ~fat
bg = np.tile(hx("0b0608"), (H, W, 1))
pool = np.clip(np.exp(-(((u - 0.86) / 0.25) ** 2 + ((v - 0.58) / 0.35) ** 2))
               + 0.7 * np.exp(-(((u - 0.18) / 0.3) ** 2 + ((v - 0.15) / 0.3) ** 2)), 0, 1)
dot = 8.0 * SC
gx, gy = (xx % dot) - dot / 2, (yy % dot) - dot / 2
bg[np.hypot(gx, gy) < pool * dot * 0.5] = hx("4a0a14")
bg[ink] = 0
f3 = fade[..., None]
bg = np.where(fat[..., None], hx("0b0608") * (1 - f3 * 0.75) + hx("9a1222") * f3 * 0.75, bg)
bg = np.where(lines[..., None], hx("0b0608") * (1 - f3) + (hx("ff5a3a") * 0.6 + hx("ff2a3a") * 0.4) * f3 * 0.85, bg)
off = int(12 * SC)                                                         # the guitar's hard drop shadow on the grid
hard = np.zeros_like(guitar)
hard[off:, off:] = guitar[:-off, :-off]
bg[hard & floor] *= 0.25

# the guitar inked round its outline
outline = ndi.binary_dilation(guitar ^ ndi.binary_erosion(guitar, iterations=1), iterations=int(round(1.5 * SC)))
outline &= ndi.binary_dilation(floor, iterations=int(round(2 * SC)))

def strings(img):
    # every string drawn bold from the geometry (nut to bridge), inked either side, a light core: the played
    # ones light up on top of these in the plugin
    geo = json.load(open(os.path.join(os.path.dirname(HERE), "guitar-geometry.json")))
    s = W / geo["width"]
    im8 = Image.fromarray(to8(img))
    d8 = ImageDraw.Draw(im8)
    for n, st in enumerate(geo["strings"]):
        (bx, by), (nx, ny) = st["bridge"], st["nut"]
        pts = [(bx * s, by * s), (nx * s, ny * s)]
        w = (3.4 - n * 0.17) * SC
        c = tuple(int(x * 255) for x in grad(np.array([n / max(1, len(geo["strings"]) - 1)]))[0])
        d8.line(pts, fill=(8, 4, 6), width=int(round(w + 1.6 * SC)))
        d8.line(pts, fill=c, width=int(round(w)))
        d8.line(pts, fill=tuple(min(255, x + 120) for x in c), width=max(1, int(round(w * 0.4))))
    return np.asarray(im8).astype(np.float32) / 255.0

full = np.where(floor[..., None], bg, gtr)
full[outline] = 0
full = strings(full)
full = full * np.clip(1.2 - np.hypot(u - 0.5, (v - 0.5) * 1.2) * 0.7, 0.6, 1)[..., None]   # a vignette
save(full, "comic.jpg", 90)

# the guitar alone, its ink outline in the mask, a soft shadow round it
layer = np.where(floor[..., None], 0.0, gtr)
layer[outline] = 0
layer = strings(layer)
body = guitar | outline
a = np.maximum(body.astype(np.float32), drop_shadow(guitar) * (~body))
layer[~body] = 0
save(layer, "comic-layer.jpg")
save_alpha(a, "comic-layer.png")
