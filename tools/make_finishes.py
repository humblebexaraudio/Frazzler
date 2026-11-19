# Regenerates the four faceplate finishes from the master artwork:
#   python3 tools/make_finishes.py Resources/source/panel.png Resources
# (needs: pip install opencv-python numpy)
import cv2, numpy as np, sys
src = cv2.imread(sys.argv[1]).astype(np.float32) / 255.0
out_dir = sys.argv[2]
H, W = src.shape[:2]
hsv = cv2.cvtColor((src*255).astype(np.uint8), cv2.COLOR_BGR2HSV).astype(np.float32)
sat = hsv[...,1] / 255.0
L = src.mean(2)
rng = np.random.default_rng(7)

# How "copper" each pixel is (saturated orange metal); screws/black parts stay as they are.
hue = hsv[...,0]
copper = np.clip((sat - 0.25) / 0.25, 0, 1) * ((hue < 30) | (hue > 170)).astype(np.float32)
copper = cv2.GaussianBlur(copper, (0,0), 1.2)

# Engraved lettering, pointers and the divider line (dark pixels inside the label areas)
regions = [(70,20,935,112), (1488,28,1540,102), (70,104,1616,117),
           (130,136,330,195),(437,136,640,195),(742,136,945,195),(1048,136,1250,195),(1360,136,1550,195),
           (68,474,150,502),(68,611,205,639),(862,611,1018,639),(68,754,345,782)]
region = np.zeros((H,W), np.float32)
for x0,y0,x1,y1 in regions: region[y0:y1, x0:x1] = 1
text = np.clip((0.30 - L) / 0.18, 0, 1) * region
text = np.maximum(text, cv2.GaussianBlur(text,(0,0),0.6))

# Brushed-metal detail = luminance relative to its local average
lum_smooth = cv2.GaussianBlur(L, (0,0), 18)
detail = L - lum_smooth

def noise(scale, octaves=4, seed=0):
    r = np.random.default_rng(seed); acc = np.zeros((H,W), np.float32); amp = 1.0; tot = 0
    for o in range(octaves):
        s = max(2, int(scale / (2**o)))
        small = r.random((H//s + 2, W//s + 2)).astype(np.float32)
        acc += amp * cv2.resize(small, (W, H), interpolation=cv2.INTER_CUBIC)[:H,:W]
        tot += amp; amp *= 0.5
    return acc / tot

def recolor(lo, hi, gamma=1.0, detail_gain=1.0):
    """Map the copper's lighting to a new metal: lo = colour of the darkest metal, hi = brightest."""
    t = np.clip((L - 0.12) / 0.75, 0, 1) ** gamma
    lo = np.array(lo, np.float32)[::-1] / 255; hi = np.array(hi, np.float32)[::-1] / 255
    metal = lo + (hi - lo) * t[...,None]
    metal += (detail * detail_gain)[...,None]
    return np.clip(metal, 0, 1)

def compose(metal, text_colour=None):
    out = src * (1 - copper[...,None]) + metal * copper[...,None]
    if text_colour is not None:
        tc = np.array(text_colour, np.float32)[::-1] / 255
        out = out * (1 - text[...,None]) + tc * text[...,None]
    return np.clip(out, 0, 1)

def save(name, img):
    cv2.imwrite(f"{out_dir}/{name}.jpg", (img*255).astype(np.uint8), [cv2.IMWRITE_JPEG_QUALITY, 93])

# 1. Copper (as drawn)
save("copper", src)

# 2. Silver: brushed aluminium, slightly cool
silver = recolor((70,72,76), (238,240,244), gamma=0.85, detail_gain=1.3)
save("silver", compose(silver))

# 3. Gunmetal blue: dark blued steel, light engraved lettering
gun = recolor((14,20,30), (112,132,158), gamma=1.1, detail_gain=0.9)
save("gunmetal", compose(gun, text_colour=(214,222,232)))

# 4. Aged patina: darker, browner copper + verdigris collecting at edges, screws and around controls
aged = src.copy()
aged = aged * np.array([0.72, 0.80, 0.86], np.float32)            # deepen / brown the copper (BGR)
grime = noise(90, 5, 3)
aged *= (0.85 + 0.25 * grime)[...,None]
# where patina grows: panel edges, screws, and the crevices/shadows around controls
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
edge = np.exp(-np.minimum(np.minimum(xx, W-1-xx), np.minimum(yy, H-1-yy)) / 30.0)
screws = np.zeros((H,W), np.float32)
for cx, cy in ((38,42),(1650,40),(38,887),(1650,887)):
    screws = np.maximum(screws, np.exp(-((xx-cx)**2 + (yy-cy)**2) / (2*30.0**2)))
crevice = np.clip((cv2.GaussianBlur(L,(0,0),25) - cv2.GaussianBlur(L,(0,0),3)) * 6, 0, 1)
crevice = cv2.GaussianBlur(crevice, (0,0), 6)
growth = 0.55*edge + 0.6*screws + 0.45*crevice + 0.42*noise(70, 5, 11)
blotch = noise(45, 5, 21)
patina = np.clip((growth + 0.6*blotch - 0.86) * 2.2, 0, 0.9) * copper
speck = (noise(6, 2, 31) > 0.80).astype(np.float32) * np.clip(growth*1.2, 0, 1) * 0.4 * copper
patina = np.clip(np.maximum(patina, cv2.GaussianBlur(speck,(0,0),0.8)), 0, 1)
tone = noise(30, 4, 41)[...,None]
verd_a = np.array([104,128,66], np.float32)/255   # BGR: dark teal-green
verd_b = np.array([118,150,104], np.float32)/255  # soft verdigris
verdigris = verd_a + (verd_b - verd_a) * tone
verdigris = verdigris * (0.55 + 0.5 * (L / (lum_smooth + 1e-3)))[...,None]   # keep brushed texture
aged = aged * (1 - patina[...,None]) + verdigris * patina[...,None]
# keep the lettering crisp (paint fill sits on top of the patina)
aged = aged * (1 - text[...,None]) + src * text[...,None]
save("patina", np.clip(aged, 0, 1))

# preview grid
imgs = [cv2.imread(f"{out_dir}/{n}.jpg") for n in ("copper","patina","silver","gunmetal")]
small = [cv2.resize(i, (844, 466), interpolation=cv2.INTER_AREA) for i in imgs]
grid = np.vstack([np.hstack(small[:2]), np.hstack(small[2:])])
cv2.imwrite(f"{out_dir}/preview.png", grid)  # side-by-side preview, not used by the build
