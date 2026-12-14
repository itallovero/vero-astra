"""Author the UE seafront in Blender. Metres, +X along the road and -Y towards the sea."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atelier as a
from atelier import (
    Part,
    material,
    meshes,
    materials,
    place,
    layout,
    V,
    pi,
    tau,
    sin,
    cos,
    json,
    random,
)

a.OUT = a.OUT / "Sol"
a.OUT.mkdir(parents=True, exist_ok=True)
original = set(materials)
for item in [
    ("Porcelana", "f3e1b8", 0.34),
    ("VerdeMar", "1c9694", 0.37),
    ("Petroleo", "124b61", 0.28, 0.12),
    ("Pitanga", "ef6449", 0.41),
    ("Damasco", "ffac73", 0.55),
    ("Cobre", "c8935b", 0.31, 0.68),
    ("Ciano", "5deae7", 0.32, 0, 3.2),
    ("NeonSol", "ffb66d", 0.32, 0, 5.4),
    ("Melancia", "ff325c", 0.35, 0, 3.6),
    ("VidroSolar", "1f425d", 0.15, 0.43),
    ("Suite", "f7c388", 0.42, 0, 1.9),
    ("Nuvem", "f0eee1", 0.53),
    ("Sombra", "1b3649", 0.51),
    ("Calcario", "ddd6b9", 0.81, 0, 0, 1, "stone"),
    ("Lava", "353842", 0.74, 0, 0, 1, "stone"),
    ("Camurca", "b76443", 0.68, 0, 0, 1, "weave"),
    ("Lona", "df815e", 0.71, 0, 0, 1, "weave"),
    ("Folha", "1b6144", 0.65),
    ("Lima", "a2b95a", 0.56),
    ("AreiaFina", "e4c49a", 0.89, 0, 0, 1, "grain"),
    ("Morro", "39615a", 0.88),
    ("Mata", "2e544a", 0.85),
]:
    material(*item)
rng = random.Random(5919)


def tile():
    p = Part()
    # Hand-set black and cream Portuguese paving. One repeat per 10 m road module.
    for i in range(86):
        for j in range(58):
            x = (i + 0.5) / 86 * 10 - 5
            y = -8.2 - (j + 0.5) / 58 * 6.73
            w = 0.5 * 10 / 86
            h = 0.5 * 6.73 / 58
            shift = 0.016 * sin(j * 3.1 + i * 0.12)
            col = cos((y + 0.54 * sin(x * tau / 5 + 0.19 * y) + shift) * 3.03)
            mat = "Lava" if col > 0 else "Calcario"
            if j in [0, 1, 56, 57]:
                mat = "Lava"
            if j in [2, 55]:
                mat = "Calcario"
            p.add(
                [
                    (x + u * w, y + v * h, 0.128)
                    for u, v in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
                ],
                [(0, 1, 2, 3)],
                mat,
                False,
            )
    p.save("Calcada")
    for x in range(-115, 50, 10):
        place("Calcada", x, 0)


def hotel():
    p = Part()
    p.box((0, 6, 10.7), (21.75, 11.97, 21.4), "VerdeMar", 0.14)
    p.box((0, 6, 22.5), (10, 8, 2.2), "Porcelana", 0.085)
    for k in range(6):
        z = k * 3.42
        for j in range(-3, 4):
            x = j * 2.92
            p.box((x, -0.07, z + 1.47), (2.47, 0.13, 2.79), "Sombra", 0)
            for s in (-1, 1):
                m = "Suite" if rng.random() < 0.22 else "VidroSolar"
                p.box((x + s * 0.584, -0.151, z + 1.47), (1.11, 0.05, 2.43), m, 0)
            p.box((x, -0.197, z + 2.289), (2.37, 0.044, 0.059), "Cobre", 0)
            if j % 2:
                p.box((x + 1.36, -0.825, z + 1.81), (0.107, 1.7, 3.22), "Porcelana", 0)
        # Curved projecting balconies and narrow brass rails.
        for h, t, m in [
            (0, 0.283, "Porcelana"),
            (0.41, 0.705, "Petroleo"),
            (0.795, 0.089, "Porcelana"),
            (-0.067, 0.042, "Ciano"),
        ]:
            radius = 2.276 if h <= 0 else 2.15
            if m == "Ciano":
                radius = 2.3
            p.box((0, 0.05, z + h), (18, radius * 2, t), m, 0)
            for side in (-1, 1):
                p.rod(
                    (9 * side, 0.05, z + h - t * 0.5),
                    (9 * side, 0.05, z + h + t * 0.5),
                    radius,
                    m,
                    28,
                )
        p.rod((-9, -2.092, z + 1.209), (9, -2.092, z + 1.209), 0.031, "Cobre", 8)
        for i in range(-14, 15):
            p.rod(
                (i * 0.64, -2.092, z + 0.824),
                (i * 0.64, -2.092, z + 1.209),
                0.017,
                "Cobre",
                6,
            )
    for j in (-1, 1):
        for i in range(5):
            for k in range(6):
                v = (10.89 * j, 1.58 + i * 2.25, 1.58 + k * 3.42)
                p.box(
                    v,
                    (0.09, 1.64, 2.01),
                    "Suite" if (i + k) % 5 == 0 else "VidroSolar",
                    0,
                )
                p.box((11 * j, v[1], v[2] + 1.12), (0.47, 2.16, 0.14), "Porcelana", 0)
    for z in (20.6, 21.368):
        p.box((0, 5.1, z), (22.59, 14.48, 0.3), "Porcelana", 0.091)
        p.box((0, -2.18, z), (22.38, 0.12, 0.113), "NeonSol")
    for x in [-0.7, 0, 0.7]:
        p.box(
            (7.61 + x, -1.55, 11.125),
            (0.592, 2.32, 22.25 - abs(x) * 5),
            "Porcelana",
            0.097,
        )
    p.box((7.61, -3.16, 9.12), (0.52, 2.48, 12.74), "Petroleo", 0.128)
    for side in (-1, 1):
        for y in (-4.22, -2.1):
            p.rod(
                (7.9 if side > 0 else 7.32, y, 2.9),
                (7.9 if side > 0 else 7.32, y, 15.43),
                0.043,
                "Ciano",
            )
        for k, ch in enumerate("SOLAR"):
            p.text(
                ch,
                (7.61 + 0.289 * side, -3.16, 13.98 - k * 2.397),
                1.87,
                "NeonSol",
                (pi / 2, 0, side * pi / 2),
                0.022,
            )
    p.save("HotelSolar")
    place("HotelSolar", -26, 14.6, 6.264)


def beach():
    p = Part()
    p.rod((0, 0, -0.32), (0, 0, 2.35), 0.036, "Oak")
    for i in range(16):
        color = "Lona" if i % 2 else "Nuvem"

        def ring(k, r, h):
            a = tau * k / 16
            return (r * cos(a), r * sin(a), h)

        p.loft(
            [
                [ring(j, r, h) for j in (i, i + 1)]
                for r, h in [(0.04, 2.365), (0.8, 2.177), (1.455, 1.886), (1.48, 1.762)]
            ],
            color,
            False,
            False,
            False,
            False,
        )
        p.rod((0, 0, 2.25), ring(i, 1.453, 1.865), 0.012, "Cobre", 6)
    for s in [-1, 1]:
        x = s * 1.1
        p.box((x, 0, 0.315), (0.716, 1.34, 0.083), "Porcelana", 0.038)
        p.box((x, 0.85, 0.624), (0.716, 0.811, 0.081), "VerdeMar", 0.04, (0.911, 0, 0))
        for j in [-1, 1]:
            for h in [-1, 1]:
                p.rod(
                    (x + j * 0.296, h * 0.508, -0.24),
                    (x + j * 0.296, h * 0.596, 0.312),
                    0.021,
                    "Oak",
                )
            p.rod(
                (x + j * 0.29, -0.68, 0.301), (x + j * 0.29, 0.66, 0.301), 0.023, "Oak"
            )
    p.rod((0, 0, 0.55), (0, 0, 0.612), 0.376, "Oak", 32)
    for i in [-1, 1]:
        p.rod((i * 0.191, 0, 0.612), (i * 0.191, 0, 0.797), 0.055, "Pitanga", 12)
        p.rod(
            (i * 0.191, 0, 0.797), (i * 0.191 + 0.046, 0.04, 0.927), 0.006, "Nuvem", 6
        )
    p.save("GuardaSol")
    for x in [
        -109,
        -97,
        -90,
        -82,
        -76,
        -66,
        -59,
        -48,
        -45,
        -33,
        -25,
        -19,
        -12,
        -6,
        2,
        8,
        12,
        25,
        30,
        35,
        42,
    ]:
        y = rng.uniform(21.3, 24.2)
        place(
            "GuardaSol",
            x,
            -y,
            -0.18 - (y - 23) * 0.044,
            rng.uniform(-23, 23),
            rng.uniform(0.913, 1.085),
        )


def ferris():
    p = Part()
    # Hub is at 13.35 m, the radius of the suspension pivots is 10.6 m.
    for sign in (-1, 1):
        for direction in (-1, 1):
            p.rod(
                (2.22 * sign, 0, 13.35),
                (2.5 * sign, 4.04 * direction, 0.35),
                0.226,
                "Porcelana",
                16,
            )
            p.rod(
                (2.467 * sign, 0, 13.35),
                (2.747 * sign, 4.04 * direction, 0.35),
                0.047,
                "Ciano",
                8,
            )
        for j in range(6):
            y = 4.3 - j * 0.648
            p.rod(
                (sign * 2.444, -y, 0.45 + j * 2),
                (sign * 2.444, y, 0.45 + j * 2),
                0.094,
                "Petroleo",
                8,
            )
    p.rod((-2.47, 0, 13.35), (2.47, 0, 13.35), 0.63, "Cobre", 24)
    p.box((0, 0, 0.221), (5.52, 8.51, 0.263), "Oak")
    for x in [-2.36, 2.36]:
        for y in [-3.92, 0, 3.92]:
            p.rod((x, y, -10.5), (x, y, 0.21), 0.276, "Concrete", 16)
            p.rod((x, y, -0.54), (x, y, 0.17), 0.313, "Petroleo", 16)
        p.box((x, 0, -0.13), (0.41, 8.24, 0.48), "Cobre")
    p.save("MiranteBase")
    place("MiranteBase", 20, -51)
    p = Part()

    def v(x, r, i):
        a = i * tau / 16
        return (x, r * sin(a), -r * cos(a))

    for i in range(16):
        color = ["Melancia", "NeonSol", "Ciano", "Warm"][i % 4]
        p.rod(v(-1.83, 10.6, i), v(1.83, 10.6, i), 0.093, "Cobre")
        for s in (-1, 1):
            p.rod(v(s * 1.65, 0.49, i), v(s * 1.65, 10.6, i), 0.053, "Porcelana", 8)
            p.rod(v(s * 1.65, 1.2, i), v(s * 1.65, 9.36, i + 0.5), 0.023, "Cobre", 6)
            for k in range(4):
                step = i + k / 4
                for r in [10.6, 9.36]:
                    p.rod(
                        v(s * 1.65, r, step),
                        v(s * 1.65, r, step + 0.25),
                        0.067,
                        "Porcelana",
                        8,
                    )
                p.rod(
                    v(s * 1.65, 10.6, step),
                    v(s * 1.65, 9.36, step + 0.25),
                    0.033,
                    "Cobre",
                    6,
                )
                p.orb(v(s * 1.737, 10.6, step), (0.106, 0.106, 0.106), color, 8)
            p.rod(v(s * 1.706, 1.42, i), v(s * 1.706, 9.98, i), 0.028, color, 6)
    p.save("Roda")
    place("Roda", 20, -51, 13.35)
    p = Part()
    p.box((0, 0, -1.851), (1.94, 1.53, 0.649), "Pitanga", 0.157)
    p.box((0, 0, -1.538), (2.017, 1.62, 0.098), "Porcelana", 0.04)
    p.box((0, 0, -0.227), (2, 1.621, 0.173), "Petroleo", 0.08)
    p.box((0, 0, -0.258), (2.037, 1.664, 0.042), "NeonSol", 0.017)
    for s in [-1, 1]:
        p.box((s * 0.887, 0, -0.91), (0.037, 1.41, 1.176), "Glass", 0)
        p.box((0, s * 0.703, -0.91), (1.71, 0.041, 1.173), "Glass", 0)
        p.box((0, s * 0.511, -1.459), (1.55, 0.353, 0.144), "Camurca")
        for t in [-1, 1]:
            p.rod(
                (s * 0.894, t * 0.711, -1.49),
                (s * 0.894, t * 0.711, -0.228),
                0.043,
                "Cobre",
                8,
            )
    p.save("Cabine")
    for k in range(16):
        q = v(0, 10.6, k)
        place("Cabine", 20, -51 + q[1], 13.35 + q[2])


def circuit():
    # Return street, two radius-31 m bends and pavements. +Y here maps to -Y in UE.
    p = Part()
    p.box((-35, 62, -0.135), (170, 16, 0.27), "Asphalt", 0)
    p.box((-35, 31, -0.18), (170, 38, 0.32), "Concrete", 0)
    p.box((-35, 52, -0.1), (170, 4, 0.442), "Basalt", 0)
    p.box((-35, 72, -0.1), (170, 4, 0.442), "Basalt", 0)
    p.box((-35, 77, -0.15), (170, 6, 0.34), "Concrete", 0)
    for offset, material in [
        (-7.7, "Plate"),
        (-0.067, "Stripe"),
        (0.067, "Stripe"),
        (7.7, "Plate"),
    ]:
        p.box((-35, 62 + offset, 0.003), (170, 0.093, 0.006), material, 0)
    for i in range(34):
        for off in (-4, 4):
            p.box((-117.5 + i * 5, 62 + off, 0.003), (2.1, 0.104, 0.006), "Plate", 0)
    for side, x in [(1, 50), (-1, -120)]:

        def point(i, r, z):
            a = pi * (i / 96 - side * 0.5)
            return (x + r * cos(a), 31 + r * sin(a), z)

        def strip(r1, r2, z, m, start=0, end=96):
            p.loft(
                [[point(i, r1, z), point(i, r2, z)] for i in range(start, end + 1)],
                m,
                False,
                False,
                False,
                False,
            )

        strip(23, 39, 0, "Asphalt")
        strip(19, 23, 0.121, "Basalt")
        strip(39, 43, 0.121, "Basalt")
        # Close the inside of each semicircle with a fan.
        center = (x, 31, -0.02)
        for i in range(96):
            p.add(
                [center, point(i, 19, -0.02), point(i + 1, 19, -0.02)],
                [(0, 1, 2)],
                "Concrete",
                False,
            )
        for edge in (23, 39):
            p.loft(
                [[point(i, edge, z) for z in (-0.16, 0.121)] for i in range(97)],
                "Concrete",
                False,
                False,
                edge < 31,
            )
        for off, mat in [
            (-7.7, "Plate"),
            (-0.067, "Stripe"),
            (0.067, "Stripe"),
            (7.7, "Plate"),
        ]:
            strip(31 + off - 0.0465, 31 + off + 0.0465, 0.006, mat)
        for i in range(1, 94, 5):
            for off in [-4, 4]:
                strip(31 + off - 0.05, 31 + off + 0.05, 0.006, "Plate", i, i + 2)
        # Reflective rail and palm-lined curves.
        for i in range(0, 97, 3):
            p.rod(point(i, 42.4, 0.1), point(i, 42.4, 0.93), 0.053, "Graphite", 8)
            p.rod(point(i, 42.4, 0.87), point(i, 42.4, 0.96), 0.06, "NeonSol", 8)
        for z in (0.52, 0.78):
            p.tube([point(i, 42.4, z) for i in range(97)], 0.071, "Aluminium", 8)
        for i in range(4, 96, 8):
            place("Coqueiro", *point(i, 40.98, 0.11), i * 31, 0.86)
        for i in range(10, 96, 16):
            place("Poste", *point(i, 22, 0.12), 90 + 180 * (i / 96 - side * 0.5))
    for x in range(-115, 50, 10):
        place("Coqueiro", x, 72, 0.11, x * 15, 0.92)
        place("Poste", x + 2, 53, 0.12, 180)
    for i, x in enumerate(range(-110, 50, 20)):
        if i in (3, 4):
            continue
        place("Mirante" if i % 2 else "Solar", x, 43, 0.1, 180, 0.81)
    p.save("Contorno")
    place("Contorno", 0, 0)


def horizon():
    # Two rings of silhouetted coastal hills. One opening towards open water.
    p = Part()
    lines = []
    for i in range(501):
        phi = -0.68 + i * 0.0082
        height = (
            36
            + 34 * sin(2.315 * phi) ** 2
            + 31 * sin(8.53 * phi) ** 4
            + 9 * sin(29 * phi) ** 2
        )
        t = min(i / 54.0, (500 - i) / 60.0, 1.0)
        height *= t * t * (3.0 - 2.0 * t)
        radius = 331 + 53 * sin(phi * 3.14) + 5 * sin(phi * 16.2)
        lines.append(
            [
                (
                    (radius + r) * cos(phi),
                    (radius + r) * sin(phi),
                    (height + 2.25 * sin(i * 0.57 + r) * t) * h - 8,
                )
                for r, h in [
                    (0, 0),
                    (29, 0.44),
                    (46, 0.802),
                    (86, 1.13),
                    (181, 0.82),
                    (220, 0),
                ]
            ]
        )
    p.loft(lines, "Morro", False, False, False, True)
    p.save("Serra")
    place("Serra", 0, 0)
    p = Part()
    for x in range(-3, 4):
        width = rng.uniform(8, 15.21)
        h = rng.uniform(16, 61)
        y = rng.uniform(-5.8, 5.8)
        p.box((17 * x, y, h / 2), (width, 13, h), "Sombra", 0)
        for j in range(1, int(h / 3)):
            p.box((17 * x, y, j * 3), (width + 0.76, 13.74, 0.268), "Porcelana", 0)
            for k in range(-2, 3):
                m = "VidroSolar" if rng.random() < 0.91 else "Suite"
                p.box(
                    (17 * x + k * (width / 5), y - 6.55, j * 3 - 1.32),
                    (width * 0.174, 0.095, 1.969),
                    m,
                    0,
                )
    p.save("Bairro")
    for x, y, angle in [(-92, 88, 0), (26, 88, 0), (108, 31, -90), (-182, 31, 90)]:
        place("Bairro", x, y, -0.28, angle)


tile()
hotel()
beach()
ferris()
circuit()
horizon()
(a.OUT / "sol.json").write_text(
    json.dumps(
        dict(
            meshes=meshes,
            layout=layout,
            materials={k: v for k, v in materials.items() if k not in original},
        ),
        indent=1,
    )
)
