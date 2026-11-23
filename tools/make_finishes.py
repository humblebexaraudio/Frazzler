# Builds the three clean brushed-metal faceplates (Silver, Gunmetal Blue, Burnt Orange, Vintage, Glacier Blue,
# Pecan, Polished Enamel Cream, Polished Enamel Black) from the master artwork.
# Only the lettering, pointers, divider line and screws are taken from the artwork; the metal is generated fresh.
#   python3 tools/make_finishes.py Resources/source/panel.png Resources
# (needs: pip install opencv-python numpy)
import cv2, numpy as np, sys
src = cv2.imread(sys.argv[1]).astype(np.float32) / 255.0
out_dir = sys.argv[2]
H, W = src.shape[:2]
L = src.mean(2)
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)

# --- lettering mask (engraved black text, pointers, divider) --------------------------------
regions = [(70,20,935,104), (1488,28,1540,102), (70,104,1616,117),
           (130,136,330,195),(437,136,640,195),(742,136,945,195),(1048,136,1250,195),(1360,136,1550,195),
           (68,474,150,502),(68,611,205,639),(862,611,1018,639),(68,754,345,782)]
region = np.zeros((H,W), np.float32)
for x0,y0,x1,y1 in regions: region[y0:y1, x0:x1] = 1
ink = np.clip((0.33 - L) / 0.17, 0, 1) * region
ink[ink < 0.08] = 0
# drop specks: keep letters and pointers; on the divider row keep only the long rule itself
n, lab, st, _ = cv2.connectedComponentsWithStats((ink > 0.25).astype(np.uint8), connectivity=8)
keep = np.zeros(n, bool)
for i in range(1, n):
    x, y, w, h, a = st[i]
    on_divider_row = 104 <= y and y + h <= 118
    keep[i] = (w > 1000) if on_divider_row else (a >= 30)
core = keep[lab]
near = cv2.dilate(core.astype(np.uint8), np.ones((5,5), np.uint8)) > 0
ink = ink * near
ink = cv2.GaussianBlur(ink, (0,0), 0.5)

# --- screws: chrome discs from the artwork -----------------------------------------------------
screw_centres = [(38,42),(1650,40),(38,887),(1650,887)]
screw = np.zeros((H,W), np.float32)
for cx, cy in screw_centres:
    d = np.sqrt((xx-cx)**2 + (yy-cy)**2)
    screw = np.maximum(screw, np.clip((19.5 - d) / 1.5, 0, 1))

# --- clean brushed metal -------------------------------------------------------------------------
def brushed(seed):
    r = np.random.default_rng(seed)
    acc = np.zeros((H,W), np.float32)
    for kx, ky, amp in ((301, 1, 0.55), (121, 1, 0.35), (41, 1, 0.25), (9, 1, 0.15)):
        n = r.standard_normal((H, W)).astype(np.float32)
        n = cv2.blur(n, (kx, ky))
        acc += amp * n / (n.std() + 1e-6)
    acc = cv2.GaussianBlur(acc, (0,0), sigmaX=0.6, sigmaY=0.35)
    return acc / acc.std()

def plate(base_rgb, brush_amt, light_amt, seed):
    base = np.array(base_rgb[::-1], np.float32) / 255
    b = brushed(seed)
    # soft light from the top left, gently falling off to the bottom right
    light = 1.0 + light_amt * (0.55 - (0.6*xx/W + 0.4*yy/H))
    hot = np.exp(-(((xx - 0.28*W)/(0.55*W))**2 + ((yy + 0.05*H)/(0.55*H))**2))
    lum = light * (1.0 + brush_amt * b) + 0.10 * light_amt * hot
    img = base[None,None,:] * lum[...,None]
    return np.clip(img, 0, 1)

def plate_enamel(base_rgb, seed):
    # Smooth, glossy painted plate: no brushing, a soft sheen and a broad window reflection.
    base = np.array(base_rgb[::-1], np.float32) / 255
    r = np.random.default_rng(seed)
    peel = cv2.GaussianBlur(r.standard_normal((H, W)).astype(np.float32), (0,0), 3.0)
    peel = 0.006 * peel / (peel.std() + 1e-6)                                   # faint orange-peel texture
    light = 1.0 + 0.10 * (0.5 - (0.55*xx/W + 0.45*yy/H))                        # soft overall falloff
    img = base[None,None,:] * (light + peel)[...,None]
    # gloss: a wide diagonal reflection band plus a soft highlight along the top
    u = (xx / W) * 0.8 + (yy / H) * 0.55
    band = np.exp(-((u - 0.42) / 0.10)**2) * 0.9 + np.exp(-((u - 0.62) / 0.035)**2) * 0.35
    top = np.exp(-(yy / (0.18*H))**2) * 0.5
    gloss = np.clip((band + top) * (0.55 + 0.45 * (1 - yy / H)), 0, 1.2)
    lum = float(base.mean())
    strength = 0.16 if lum < 0.3 else 0.10                                      # reflections show more on black
    img = img + (strength * gloss)[...,None] * (1.0 - img * (0.3 if lum > 0.5 else 0.0))
    return np.clip(img, 0, 1)

def bevel_and_corners(img):
    # rounded plate edge with a thin highlight on top/left and shade on bottom/right
    r = 14.0
    dx = np.maximum(np.maximum(r - xx, xx - (W-1-r)), 0); dy = np.maximum(np.maximum(r - yy, yy - (H-1-r)), 0)
    inside = np.clip(r - np.sqrt(dx**2 + dy**2) + 0.5, 0, 1)
    edge = np.minimum(np.minimum(xx, W-1-xx), np.minimum(yy, H-1-yy))
    rim = np.clip(1 - edge / 3.0, 0, 1)
    top_left = ((yy < 3) | (xx < 3)).astype(np.float32)
    img = img * (1 + 0.35 * rim * top_left)[...,None] * (1 - 0.40 * rim * (1 - top_left))[...,None]
    bg = np.array([0x14, 0x17, 0x1b], np.float32) / 255
    return img * inside[...,None] + bg * (1 - inside[...,None])

def finish(name, base_rgb, ink_rgb, highlight, brush_amt=0.035, light_amt=0.22, seed=1, worn=0.0, enamel=False):
    img = plate_enamel(base_rgb, seed) if enamel else plate(base_rgb, brush_amt, light_amt, seed)
    if worn > 0:
        # darker, handled edges (a soft falloff over the outer ~90 px), no patina
        edge = np.minimum(np.minimum(xx, W-1-xx), np.minimum(yy, H-1-yy))
        img = img * (1 - worn * np.exp(-edge / 45.0))[...,None]
    # engraved lettering: a faint edge under each stroke (light under dark ink, dark under light ink)
    hl = np.roll(ink, 1, axis=0) * (1 - ink)
    edge = np.ones(3, np.float32) if sum(ink_rgb) < 300 else np.zeros(3, np.float32)
    img = img * (1 - hl[...,None] * highlight) + edge * hl[...,None] * highlight
    inkc = np.array(ink_rgb[::-1], np.float32) / 255
    img = img * (1 - ink[...,None]) + inkc * ink[...,None]
    # chrome screws: the artwork's screws with its copper tint removed, lightly tinted to the finish
    grey = src.mean(2, keepdims=True)
    chrome = np.clip(grey * 1.08 * (0.85 + 0.15 * np.array(base_rgb[::-1], np.float32)[None,None,:] / 200.0), 0, 1)
    img = img * (1 - screw[...,None]) + chrome * screw[...,None]
    img = bevel_and_corners(img)
    cv2.imwrite(f"{out_dir}/{name}.jpg", (np.clip(img,0,1)*255).astype(np.uint8), [cv2.IMWRITE_JPEG_QUALITY, 94])

finish("silver",   (196, 199, 204), (16, 16, 18),    0.45, seed=7)                    # brushed aluminium, black lettering
finish("gunmetal", (54, 70, 90),    (222, 228, 236), 0.55, brush_amt=0.05, seed=5)   # dark blued steel, white lettering
finish("orange",   (182, 76, 18),   (240, 236, 228), 0.55, seed=3)                    # burnt orange, white lettering
finish("vintage",  (200, 180, 136), (54, 34, 16),    0.40, seed=9, worn=0.32)         # champagne brass, dark brown lettering, darker edges
finish("glacier",  (168, 200, 222), (14, 30, 46),    0.45, seed=11)                   # pale icy blue aluminium, dark navy lettering
finish("pecan",    (112, 70, 42),   (240, 228, 210), 0.55, brush_amt=0.045, seed=13)  # warm brown anodised metal, cream lettering
finish("cream",    (236, 226, 202), (40, 28, 18),    0.0, seed=15, enamel=True)       # polished cream enamel, dark brown lettering
finish("black",    (20, 20, 22),    (236, 230, 216), 0.0, seed=17, enamel=True)       # polished black enamel, cream lettering

if len(sys.argv) > 3:
    names = ("silver","gunmetal","orange","vintage","glacier","pecan","cream","black")
    ims = [cv2.resize(cv2.imread(f"{out_dir}/{n}.jpg"), (844, 466), interpolation=cv2.INTER_AREA) for n in names]
    cv2.imwrite(sys.argv[3], np.vstack([np.hstack(ims[i:i+2]) for i in range(0, 8, 2)]))
