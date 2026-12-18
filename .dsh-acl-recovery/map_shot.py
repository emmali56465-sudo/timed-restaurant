from PIL import Image
import numpy as np

src = r"C:\Users\huawei\.dsh\attachments\v1\objects\91\91c6aae3de957ece681a3345221d3e8a30958f6cea6adfd2e98dd08562b280dc"
im = Image.open(src).convert("RGB")
a = np.asarray(im).astype(int)
h, w, _ = a.shape

def bbox(mask, label):
    ys, xs = np.where(mask)
    if len(xs) == 0:
        print(label, "none")
        return
    print(f"{label}: x {xs.min()}..{xs.max()} (w={xs.max()-xs.min()+1})  y {ys.min()}..{ys.max()} (h={ys.max()-ys.min()+1})")

white = (a.min(axis=2) >= 230)
black = (a.max(axis=2) <= 4)
navy = (a[:, :, 0] >= 8) & (a[:, :, 0] <= 60) & (a[:, :, 2] > a[:, :, 0])

# mask out title bar (top 56 rows)
white2 = white.copy(); white2[:56, :] = False
bbox(white2, "white (below titlebar)")
bbox(black, "black")
bbox(navy, "navy-ish")

# horizontal profile at y=300 and y=1200
for y in (300, 900, 1200, 1600):
    row = a[y]
    runs = []
    prev = None
    start = 0
    for x in range(w):
        c = tuple(row[x])
        q = ("W" if min(c) >= 230 else "K" if max(c) <= 4 else "N" if c[2] > c[0] and c[0] <= 60 else "o")
        if q != prev:
            if prev is not None:
                runs.append((prev, start, x - 1))
            prev = q; start = x
    runs.append((prev, start, w - 1))
    runs = [r for r in runs if r[2] - r[1] >= 3]
    print(f"y={y}:", runs[:10])

for x in (50, 150, 300, 700, 1284, 1400, 2500):
    col = a[:, x]
    runs = []
    prev = None
    start = 56
    for y in range(56, h):
        c = tuple(col[y])
        q = ("W" if min(c) >= 230 else "K" if max(c) <= 4 else "N" if c[2] > c[0] and c[0] <= 60 else "o")
        if q != prev:
            if prev is not None:
                runs.append((prev, start, y - 1))
            prev = q; start = y
    runs.append((prev, start, h - 1))
    runs = [r for r in runs if r[2] - r[1] >= 3]
    print(f"x={x}:", runs[:10])
