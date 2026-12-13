"""Orla do Sol • open frontage, photo bays, a service lift, tiled sea wall."""

from atelier import *


def boulevard():
    p = Part()
    p.box((0, 0, -0.131), (10, 16, 0.262), "Asphalt", 0)
    for s in (-1, 1):
        for y in [0.067, 7.7]:
            p.box(
                (0, s * y, 0.003), (10, 0.093, 0.006), "Stripe" if y < 1 else "Plate", 0
            )
        for x in [-2.5, 2.5]:
            p.box((x, s * 4, 0.003), (2.1, 0.104, 0.006), "Plate", 0)
            p.box((x, s * 0.17, 0.012), (0.112, 0.063, 0.025), "Stripe")
        for x in range(-5, 5):
            p.box((x + 0.5, s * 8.094, -0.012), (0.995, 0.19, 0.264), "Concrete", 0.018)
        width = 6.84 if s < 0 else 3.82
        p.box((0, s * (8.18 + width / 2), -0.05), (10, width, 0.312), "Concrete", 0)
        for i in range(10):
            for j in range(7 if s < 0 else 4):
                p.box(
                    (i - 4.5, s * (8.18 + (j + 0.5) * 0.96), 0.11),
                    (0.99, 0.951, 0.022),
                    "Ceramic" if (i + int(1.45 * sin(j))) % 5 < 2 else "Basalt",
                    0.006,
                )
    p.loft(
        [
            [(-5, -y, h), (5, -y, h)]
            for y, h in [
                (14.9, 0.105),
                (17, 0),
                (23, -0.18),
                (30, -0.95),
                (34, -1.48),
                (54, -5.9),
                (114, -17),
            ]
        ],
        "Sand",
        False,
        False,
        True,
    )
    p.save("Avenida")
    for x in range(-115, 50, 10):
        place("Avenida", x, 0)
    p = Part()
    for i in range(11):
        p.box((-4.42 + i * 0.88, 0, 0.01), (0.46, 15.21, 0.009), "Plate", 0)
    p.save("Zebra")
    for x in [-91, -41, 3, 33]:
        place("Zebra", x, 0)
    p = Part()
    for i in range(7):
        p.box((0, -0.22 + i * 0.071, 0.516), (1.91, 0.063, 0.056), "Oak")
        if i < 5:
            p.box((0, 0.31, 0.63 + i * 0.076), (1.91, 0.051, 0.064), "Oak")
    for s in (-1, 1):
        p.tube(
            [
                (0.763 * s, -0.211, 0),
                (0.763 * s, -0.201, 0.422),
                (0.763 * s, -0.151, 0.463),
                (0.763 * s, 0.237, 0.463),
                (0.763 * s, 0.31, 0.566),
                (0.763 * s, 0.31, 0.99),
            ],
            0.035,
            "Graphite",
        )
        p.rod((0.763 * s, 0.237, 0.463), (0.763 * s, 0.26, 0), 0.038, "Graphite")
        p.box((s * 1.46, 0, 0.51), (0.545, 0.571, 0.99), "Graphite", 0.11)
        for j in range(7):
            p.box((s * 1.46, -0.284, 0.093 + 0.099 * j), (0.44, 0.032, 0.087), "Oak")
        p.box((s * 1.46, -0.281, 0.83), (0.363, 0.033, 0.131), "Seal")
    p.save("Banco")
    p = Part()
    p.tube(
        [
            (0, 0, 0),
            (0, 0, 0.256),
            (0, 0, 0.37),
            (0, 0, 5.91),
            (0, 0.093, 6.16),
            (0, 0.324, 6.32),
            (0, 1.917, 6.376),
        ],
        [0.19, 0.176, 0.101, 0.063, 0.06, 0.061, 0.058],
        "Graphite",
        24,
    )
    p.orb((0, 1.94, 6.34), (0.236, 0.577, 0.109), "Graphite")
    p.orb((0, 1.94, 6.291), (0.206, 0.524, 0.083), "Warm")
    for z in [0.25, 0.41, 3.13, 5.6]:
        p.rod((0, 0, z), (0, 0, z + 0.062), 0.115, "Aluminium")
    p.save("Poste")
    for x in range(-108, 42, 15):
        place("Banco", x, -13.27)
        place("Poste", x + 3, -8.65)
        place("Poste", x - 3, 8.65, 0, 180)


def palm():
    p = Part()

    def center(t):
        return V((0.78 * t * t, 0.32 * sin(pi * t), 8.3 * t))

    p.tube(
        [center(i / 48) for i in range(49)],
        [0.138 + 0.112 * (1 - i / 48) ** 4 for i in range(49)],
        "Bark",
        20,
    )
    for i in range(65):
        t = i / 65
        r = 0.138 + 0.112 * (1 - t) ** 4
        p.tube(
            [center(t), center(t + 0.009), center(t + 0.012)],
            [r, r + 0.019, r + 0.006],
            "Bark",
            13,
        )
    for i in range(22):
        a = i * 2.39996
        d = V((cos(a), sin(a), 0))
        v = V((-sin(a), cos(a), 0))
        up = V((0, 0, 1))

        def leaf(t):
            return (
                center(1)
                + d * ((3.54 - 0.073 * i) * t)
                + up * ((1.15 + 0.132 * i) * t - (2.8 - 0.059 * i) * t**2)
            )

        p.tube(
            [leaf(j / 16) for j in range(17)],
            [0.052 - 0.05 * j / 16 for j in range(17)],
            "Frond",
            7,
        )
        for j in range(32):
            t = 0.087 + j * 0.028
            for s in (-1, 1):
                start = leaf(t)
                end = start + (v * s - up * 0.69 + d * (0.26 + t * 0.81)) * (
                    0.53 * sin(t * pi) ** 0.59 + random.random() * 0.09
                )
                mid = (start + end) / 2 + up * 0.081
                width = d * (0.032 + 0.014 * (1 - t))
                patch = [start, mid - width, end, mid + width, mid + up * 0.02]
                p.add(
                    patch,
                    [(k, (k + 1) % 4, 4) for k in range(4)],
                    "Shoot" if i > 15 or random.random() < 0.16 else "Frond",
                )
    for i in range(8):
        p.orb(
            center(0.961)
            + V((0.186 * sin(i * 2.47), 0.186 * cos(i * 2.47), random.random() * 0.22)),
            (0.107, 0.114, 0.164),
            "Shoot",
            12,
        )
    p.save("Coqueiro")
    for x in range(-115, 47, 9):
        place(
            "Coqueiro",
            x,
            -14.33,
            0.1,
            random.randrange(360),
            round(random.uniform(0.72, 1.31), 3),
        )
        if x % 4:
            place(
                "Coqueiro",
                x + 1,
                -17.72,
                -0.04,
                random.randrange(360),
                round(random.uniform(0.51, 0.8), 3),
            )


def shop(garage):
    p = Part()
    # Lobby is open along the central axis. Each architectural mesh retains its own materials.
    skin = "Graphite" if garage else "Basalt"
    edge = "Scarlet" if garage else "Bronze"
    light = "Warm" if garage else "Blue"
    p.box((0, 8.5, -0.062), (23, 17, 0.124), "Basalt" if garage else "Ceramic")
    p.box((0, 16.89, 3), (23, 0.22, 6), skin)
    for s in [-1, 1]:
        p.box((s * 11.4, 8.49, 3.0), (0.2, 16.97, 6), skin)
        for i in range(3):
            x = s * (5.34 + i * 2.33)
            p.box((x, 0, 2.35), (2.301, 0.042, 4.7), "Glass", 0)
            p.box((x + s * 1.151, 0, 2.35), (0.072, 0.126, 4.71), "Aluminium")
            p.box((x, 0, 3.71), (2.31, 0.123, 0.064), "Aluminium")
        p.box((s * 4.11, 0, 2.35), (0.155, 0.25, 4.71), edge)
        for j in range(12):
            p.box((s * 11.221, 0.75 + j * 1.35, 2.49), (0.124, 0.128, 4.98), edge)
        for j in range(5):
            p.box((s * (0.95 + j * 2.18), 8.63, 5.43), (0.092, 15.2, 0.091), "Warm")
        p.box((s * 10.6, 4.13, 0.353), (0.82, 5.5, 0.705), "Concrete", 0.089)
        for j in range(32):
            x = s * 10.6 + random.uniform(-0.239, 0.239)
            y = 1.8 + j * 0.143
            for k in range(4):
                p.tube(
                    [
                        (x, y, 0.69),
                        (x + 0.08 * cos(k * 1.7), y + 0.08 * sin(k * 1.7), 1),
                        (
                            x + 0.26 * cos(k * 1.7),
                            y + 0.25 * sin(k * 1.7),
                            random.uniform(1.12, 1.52),
                        ),
                    ],
                    [0.038, 0.046, 0.001],
                    "Frond",
                    5,
                )
    for x in range(-11, 12, 2):
        p.box((x, 8.5, 5.67), (0.123, 16.76, 0.34), "Graphite")
    p.box((0, 8.2, 5.91), (23.53, 18.19, 0.364), skin)
    p.box((0, -0.234, 5.27), (23.44, 1.618, 1.32), skin, 0.106)
    p.box((0, -1.064, 4.77), (23.21, 0.067, 0.042), light)
    p.text(
        "GARAGEM   /   SOL" if garage else "V E R O    M O T O R S",
        (0, -1.083, 5.349),
        0.78,
        "Warm",
        depth=0.041,
    )
    for j in range(27):
        p.box((-10.4 + j * 0.8, 16.634, 2.65), (0.11, 0.154, 5.316), edge)
    p.text(
        "01    /    SERVICO" if garage else "ASTRA",
        (0, 16.363, 3.432),
        1.066,
        light,
        depth=0.057,
    )
    p.box((0, 13.93, 0.585), (5.9, 1.021, 1.17), skin, 0.093)
    p.box((0, 13.93, 1.2), (6.015, 1.115, 0.087), "Oak")
    p.box((0, 13.401, 0.827), (5.57, 0.017, 0.038), light)
    for s in [-1, 1]:
        p.rod((s * 1.812, 13.89, 1.2), (s * 1.812, 13.89, 1.5), 0.046, "Aluminium")
        p.box((s * 1.812, 13.887, 1.57), (0.719, 0.081, 0.417), "Seal", 0.034)
        if garage:
            x = s * 5.53
            for dy in [-1, 1]:
                a = x + dy * 1.623
                p.box((a, 6.1, 1.751), (0.374, 0.531, 3.5), "Scarlet", 0.033)
                p.box((a, 6.1, 0.131), (0.84, 0.9, 0.259), "Graphite")
                for k in (-1, 1):
                    p.rod(
                        (a, 6.1, 0.28),
                        (a - dy * 0.883, 6.1 + k * 1.121, 0.28),
                        0.078,
                        "Stripe",
                    )
                    p.rod(
                        (a - dy * 0.883, 6.1 + k * 1.121, 0.24),
                        (a - dy * 0.883, 6.1 + k * 1.121, 0.48),
                        0.112,
                        "Seal",
                    )
            p.box((x, 11.21, 0.674), (2.35, 0.841, 1.35), "Scarlet", 0.042)
            for i in range(8):
                p.box((x, 10.76, 0.224 + i * 0.142), (2.17, 0.087, 0.049), "Chrome")
            for j in range(3):
                p.rod(
                    (x + 1.723, 11, j * 0.222),
                    (x + 1.723, 11, j * 0.222 + 0.218),
                    0.331,
                    "Rubber",
                    36,
                )
        else:
            x = s * 5.51
            p.rod((x, 6.25, 0), (x, 6.25, 0.12), 3.046, "Graphite", 96)
            p.rod((x, 6.25, 0.051), (x, 6.25, 0.082), 3.062, "Blue", 96)
            p.box((x, 11.91, 0.363), (2.781, 0.912, 0.724), "Seat", 0.192)
            for j in range(-1, 2):
                p.box(
                    (x + j * 0.871, 11.87, 0.656),
                    (0.857, 0.772, 0.171),
                    "Canvas",
                    0.082,
                )
                p.box(
                    (x + j * 0.871, 12.246, 0.899),
                    (0.857, 0.282, 0.712),
                    "Canvas",
                    0.119,
                    (0.139, 0, 0),
                )
            p.rod((x, 10.572, 0), (x, 10.572, 0.48), 0.123, "Bronze")
            p.rod((x, 10.572, 0.481), (x, 10.572, 0.527), 0.639, "Oak", 48)
    name = "Oficina" if garage else "Loja"
    p.save(name)
    place(name, -52 if garage else -26, 12, 0.12)


def build():
    boulevard()
    palm()
    shop(False)
    shop(True)
    skyline()


def skyline():
    # Offset loggias, screens, pergolas and roof gardens behind the storefronts.
    for side in [-1, 1]:
        p = Part()
        count = 6 if side < 0 else 10
        for k in range(count):
            z = k * 3.174
            p.box((0, 5, z + 0.093), (17.45, 13.61, 0.215), "Ceramic", 0.087)
            p.box((0, 11.38, z + 1.59), (17.23, 0.58, 3.172), "Concrete")
            p.box((0.23, 6.11, z + 1.59), (16.35, 10.17, 3.17), "Basalt")
            for s in [-1, 1]:
                p.box((8.38 * s, 5.09, z + 1.59), (0.17, 12.24, 3.17), "Concrete")
                p.box((s * 5.86, -1.51, z + 0.661), (5.01, 0.034, 0.983), "Glass", 0)
                p.rod(
                    (s * 3.29, -1.51, z + 1.151),
                    (s * 8.37, -1.51, z + 1.151),
                    0.031,
                    "Chrome",
                )
                for j in range(3):
                    x = s * (3.26 + j * 1.72)
                    p.box(
                        (x, 0.79, z + 1.642),
                        (1.668, 0.043, 2.898),
                        "Glass" if (k + j) % 5 else "Lens",
                        0,
                    )
                    p.box(
                        (x + s * 0.855, 0.741, z + 1.642),
                        (0.045, 0.103, 3.071),
                        "Aluminium",
                        0,
                    )
                if k % 3 == 0:
                    p.box(
                        (s * 4.98, -0.894, z + 0.543),
                        (2.82, 0.793, 0.72),
                        "Concrete",
                        0.047,
                    )
                    for j in range(5):
                        p.orb(
                            (s * (3.86 + 0.536 * j), -0.9, z + 0.98),
                            (0.406, 0.34, random.uniform(0.34, 0.826)),
                            "Frond",
                            10,
                        )
        for j in range(-8, 9):
            p.box(
                (j * 0.294, -0.703, count * 1.61),
                (0.097, 0.413, count * 3.232),
                "Oak" if side < 0 else "Bronze",
                0,
            )
        p.box((0, 5, count * 3.174), (18.3, 14.1, 0.41), "Ceramic")
        for j in range(13):
            p.box(
                (-8 + j * 1.34, 3.44, count * 3.174 + 0.47),
                (0.146, 11.27, 0.46),
                "Oak",
                0,
            )
        name = "Mirante" if side < 0 else "Solar"
        p.save(name)
        for x in ([-93, -51, -8, 32] if side < 0 else [-72, -28, 11]):
            place(
                name,
                x,
                32 if -64 < x < -14 else 15,
                0.11,
                0,
                round(random.uniform(0.87, 1.12), 3),
            )


def scratch():
    p = Part()
    for i in range(12):
        y = random.uniform(-0.118, 0.005)
        z = random.uniform(-0.033, 0.031)
        p.tube(
            [
                (0, y, z),
                (0.003, y + 0.053, z + 0.005),
                (0, y + random.uniform(0.076, 0.192), z + random.uniform(0.006, 0.027)),
            ],
            [0.0004, random.uniform(0.001, 0.003), 0.0003],
            "Aluminium" if i % 3 else "Seal",
            5,
        )
    p.save("Risco")
