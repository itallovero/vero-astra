"""Maré Alta pier and beachfront kiosks in the UE promenade's own coordinates."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atelier
from atelier import Part, ROOT, place, meshes, layout, json, pi, sin, cos

atelier.OUT = ROOT / "unreal/Art/Mare"
p = Part()
# Origin on shore. Start at the edge of the mosaic and rise via four steps.
for j in range(4):
    p.box((0, -0.225 - 0.45 * j, 0.065 * j + 0.04), (5.6, 0.448, 0.16), "Oak")
for j in range(91):
    p.box((0, -1.96 - j * 0.32, 0.295), (5.56, 0.316, 0.125), "Oak", 0.011)
for sign in (-1, 1):
    x = 2.66 * sign
    p.box((x, -16, 0.102), (0.24, 29.2, 0.32), "Graphite")
    for k in range(12):
        y = -2.1 - k * 2.54
        p.rod((x, y, -7), (x, y, 1.35), 0.136, "Oak", 16)
        p.rod((x, y, 1.315), (x, y, 1.431), 0.148, "Bronze", 16)
        for z in (0.77, 1.18):
            p.rod((x, y, z), (x, y - 2.54, z), 0.03, "Aluminium", 10)
        if k % 3 == 0:
            p.rod((x, y, 1.432), (x, y, 1.782), 0.095, "Warm", 16)
            p.rod((x, y, 1.782), (x, y, 1.856), 0.141, "Graphite", 16)
    for k in range(5):
        y = -17.87 - k * 2.3
        p.rod((x, y, -2), (x, y, 0.135), 0.185, "Rubber")
        for j in range(2):
            p.rod((x, y, -0.59 - 0.76 * j), (x, y, -0.8 - 0.76 * j), 0.191, "Plate")
    for k in range(4):
        x1 = x * 0.72
        y = -19.45 - k * 0.463
        p.box((x1, y, 0.567), (0.61, 0.442, 0.41), "Basalt", 0.031)
        p.box((x1, y, 0.768), (0.628, 0.452, 0.09), "Ceramic", 0.017)
        for side in (-1, 1):
            p.box((x1 + side * 0.166, y, 0.585), (0.024, 0.461, 0.455), "Stripe")
for k in range(4):
    p.rod(
        (-2.68 + 1.78 * k, -30.75, -6), (-2.68 + 1.78 * k, -30.75, 1.32), 0.134, "Oak"
    )
for h in (0.78, 1.23):
    p.rod((-2.68, -30.75, h), (2.68, -30.75, h), 0.038, "Aluminium")
p.save("Trapiche")
place("Trapiche", 20, -14.94)
for i, name in enumerate(("Coco", "Gelo")):
    p = Part()
    stripe = "Scarlet" if i else "Blue"
    p.box((0, 0, 0.012), (6.2, 4.12, 0.26), "Oak")
    p.box((0, -1.91, 1.51), (6.06, 0.127, 2.91), "Concrete")
    for x in (-2.85, 2.85):
        for y in (-1.8, 1.55):
            p.box((x, y, 1.783), (0.142, 0.142, 3.45), "Oak", 0.028)
        p.box((x, 0, 0.667), (0.25, 3.76, 1.053), "Ceramic")
    p.box((0, 1.42, 0.69), (5.68, 0.537, 1.123), "Basalt")
    for j in range(31):
        p.box(((j - 15) * 0.18, 1.695, 0.674), (0.134, 0.064, 1.031), "Oak")
    p.box((0, 1.46, 1.227), (6.12, 0.836, 0.13), "Oak", 0.046)
    for j in range(4):
        p.box((0, -1.65, 0.887 + j * 0.45), (5.768, 0.54, 0.05), "Oak")
        for k in range(-8, 9):
            x = k * 0.303
            h = 0.91 + j * 0.45
            bottle = ["Shoot", "Bronze", "Glass", "Scarlet"][(j + k) % 4]
            p.tube(
                [
                    (x, -1.56, h),
                    (x, -1.56, h + 0.18),
                    (x, -1.56, h + 0.21),
                    (x, -1.56, h + 0.277),
                ],
                [0.046, 0.046, 0.024, 0.021],
                bottle,
                9,
            )
            p.rod((x, -1.56, h + 0.082), (x, -1.56, h + 0.154), 0.048, "Plate", 9)
    for j in range(16):
        mat = "Plate" if j % 2 else stripe
        for s in (-1, 1):
            p.box(
                ((j - 7.5) * 0.424, 1.202 * s, 3.531),
                (0.424, 2.56, 0.082),
                mat,
                0.008,
                (-s * 0.29, 0, 0),
            )
            p.box(((j - 7.5) * 0.424, 2.416 * s, 3.053), (0.424, 0.073, 0.276), mat)
        u = (j - 7.5) / 7.5
        p.orb(
            (2.82 * u, 1.96, 2.907 + 0.222 * u * u), (0.061, 0.061, 0.078), "Warm", 10
        )
    for j in range(10):
        p.orb(
            (1.86 + 0.302 * (j % 3), 1.39 + 0.202 * (j // 3), 1.455),
            (0.138, 0.122, 0.163),
            "Shoot" if j % 3 else "Stripe",
            10,
        )
    p.box((0, 2.09, 3.965), (4.71, 0.165, 0.956), "Graphite", 0.042)
    p.text("GELO" if i else "COCO", (0, 2.185, 3.971), 0.814, "Warm", (pi / 2, 0, pi))
    p.save(name)
    place(name, 39 if i else -39, -20.15, -0.064)
(atelier.OUT / "porto.json").write_text(
    json.dumps(dict(meshes=meshes, layout=layout), indent=1)
)
