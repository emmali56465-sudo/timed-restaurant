import sys
from PIL import Image
import numpy as np

src = r"C:\Users\huawei\.dsh\attachments\v1\objects\91\91c6aae3de957ece681a3345221d3e8a30958f6cea6adfd2e98dd08562b280dc"
im = Image.open(src).convert("RGB")
a = np.asarray(im)
h, w, _ = a.shape
print("size", w, h)

# Ignore the title bar area (top ~60px) which is light gray
body = a[60:, :, :]
nz = (body.max(axis=2) > 12)
rows = np.where(nz.any(axis=1))[0]
cols = np.where(nz.any(axis=0))[0]
print("non-black bbox (body coords)", cols.min(), rows.min() + 60, cols.max(), rows.max() + 60)
print("bbox size", cols.max() - cols.min() + 1, rows.max() - rows.min() + 1)
print("aspect", (cols.max() - cols.min() + 1) / (rows.max() - rows.min() + 1))

white = (a.min(axis=2) > 200)
wr = np.where(white.any(axis=1))[0]
wc = np.where(white.any(axis=0))[0]
print("white bbox", wc.min(), wr.min(), wc.max(), wr.max(), "size", wc.max() - wc.min() + 1, wr.max() - wr.min() + 1)

# scan a horizontal line through the middle of the content
midy = (wr.min() + wr.max()) // 2
line = a[midy]
print("row", midy, "first 6 color changes:")
prev = None
changes = []
for x in range(w):
    c = tuple(int(v) for v in line[x])
    if c != prev:
        changes.append((x, c))
        prev = c
print(changes[:12])
print("...")
print(changes[-6:])

midx = (wc.min() + wc.max()) // 2
col = a[:, midx]
prev = None
changes = []
for y in range(60, h):
    c = tuple(int(v) for v in col[y])
    if c != prev:
        changes.append((y, c))
        prev = c
print("col", midx, "changes:", changes[:14])
print("...", changes[-8:])
