from atelier import *


def wheel():
    w = Part()

    # Turned tyre cross-section with water grooves and curved shoulders.
    def lathe(profile, m):
        w.loft(
            [
                [(r * cos(i * tau / 96), y, r * sin(i * tau / 96)) for i in range(96)]
                for y, r in profile
            ],
            m,
            cap=False,
            reverse=True,
        )

    lathe(
        [
            (-0.081, 0.192),
            (-0.099, 0.22),
            (-0.099, 0.255),
            (-0.088, 0.282),
            (-0.079, 0.289),
        ]
        + [
            (y + dy, r)
            for y in (-0.057, -0.02, 0.02, 0.057)
            for dy, r in [
                (-0.012, 0.291),
                (-0.005, 0.291),
                (-0.003, 0.284),
                (0.003, 0.284),
                (0.005, 0.291),
                (0.012, 0.291),
            ]
        ]
        + [
            (0.079, 0.289),
            (0.088, 0.282),
            (0.099, 0.255),
            (0.099, 0.222),
            (0.081, 0.192),
            (-0.081, 0.192),
        ],
        "Rubber",
    )
    lathe(
        [
            (-0.087, 0.183),
            (-0.09, 0.195),
            (0.09, 0.195),
            (0.095, 0.19),
            (0.091, 0.182),
            (-0.087, 0.183),
        ],
        "Aluminium",
    )
    w.rod((0, -0.046, 0), (0, 0.046, 0), 0.149, "Graphite", 64)
    for s in [-1, 1]:
        w.rod((0, s * 0.055, 0), (0, s * 0.093, 0), 0.051, "Graphite", 48)
        for j in range(10):
            a = tau * j / 10
            w.box(
                (cos(a) * 0.113, s * 0.071, sin(a) * 0.113),
                (0.15, 0.036, 0.024),
                "Chrome",
                0.006,
                (0, -a + 0.09, 0),
            )
            if j % 2 == 0:
                w.rod(
                    (0.035 * cos(a), s * 0.091, 0.035 * sin(a)),
                    (0.035 * cos(a), s * 0.101, 0.035 * sin(a)),
                    0.007,
                    "Aluminium",
                    6,
                )
        for j in range(56):
            a = tau * j / 56
            w.box(
                (0.288 * cos(a), s * 0.077, 0.288 * sin(a)),
                (0.007, 0.033, 0.018),
                "Rubber",
                0,
                (s * 0.48, -a, 0),
            )
    w.save("UnoWheel")


def uno():
    b = Part()
    # Longitudinal section. The lower return follows each wheel arch.
    rings = []
    for i in range(221):
        x = -1.787 + i * 3.568 / 220
        dx = min(abs(x - 1.16), abs(x + 1.16))
        floor = 0.19 if dx > 0.353 else 0.295 + sqrt(0.353**2 - dx**2)
        y = 0.779 - 0.021 * (x / 1.8) ** 4 - 0.08 * max(0, abs(x) - 1.62) ** 0.5
        h = 0.938 - 0.13 * max(0, x - 0.69) - 0.036 * max(0, -x - 1.4)
        edge = [
            (y - 0.11, 0.145),
            (y - 0.043, floor),
            (y - 0.012, floor + 0.02),
            (y, 0.71),
            (y - 0.011, h - 0.042),
            (y - 0.026, h - 0.009),
            (y - 0.058, h),
        ]
        # Undercarriage stays inside tyre track.
        if dx < 0.46:
            edge[0] = (0.523, 0.145)
        ring = (
            [(x, t, z) for t, z in edge]
            + [(x, 0.32, h + 0.014), (x, 0, h + 0.017), (x, -0.32, h + 0.014)]
            + [(x, -t, z) for t, z in edge[::-1]]
        )
        rings.append(ring)
    # Leave the passenger compartment and dashboard open above the beltline.
    for i, (a, c) in enumerate(zip(rings, rings[1:])):
        if -0.47 < a[0][0] < 0.732:
            b.loft([a[15:] + a[:2], c[15:] + c[:2]], "Enamel", False, False)
        elif -1.64 < a[0][0] < 0.744:
            b.loft([a[10:] + a[:7], c[10:] + c[:7]], "Enamel", False, False)
        else:
            b.loft([a, c], "Enamel", True, False)
    b.add(rings[0], [tuple(reversed(range(len(rings[0]))))], "Enamel", False)
    b.add(rings[-1], [tuple(range(len(rings[-1])))], "Enamel", False)
    # Shallow crowned roof and bowed glazing.
    roof = []
    for i in range(31):
        u = i / 30
        x = -1.61 + 1.91 * u
        roof.append(
            [
                (x, 0.696 * v, 1.389 + 0.028 * sin(pi * u) - 0.033 * v**4)
                for v in [k / 12 for k in range(-12, 13)]
            ]
        )
    b.loft(roof, "Enamel", False, False, reverse=True)
    for front, lo, hi in [(True, 0.794, 0.29), (False, -1.757, -1.60)]:
        sheets = []
        for k in range(15):
            t = k / 14
            sheets.append(
                [
                    (
                        lo + (hi - lo) * t + (0.043 if front else -0.021) * (1 - v * v),
                        v * (0.731 - 0.06 * t),
                        0.935 + 0.44 * t - 0.017 * v * v,
                    )
                    for v in [j / 16 for j in range(-16, 17)]
                ]
            )
        b.loft(sheets, "Glass", False, False, reverse=not front)
        for line in [sheets[0], sheets[-1]]:
            b.tube(line, 0.018, "Seal")
        if not front:
            for line in sheets[2:-2]:
                b.tube(line, 0.0017, "Bronze", 6)
        else:
            for y in (-0.01, 0.64):
                b.rod((0.82, y - 0.39, 0.953), (0.728, y, 1.025), 0.011, "Seal")
                b.rod((0.733, y - 0.38, 1.03), (0.721, y + 0.026, 1.032), 0.013, "Seal")
    for s in (-1, 1):
        d = Part()
        for x in [-1.16, 1.16]:
            arc = [
                (
                    x + 0.342 * cos(i * pi / 40),
                    s * 0.781,
                    0.292 + 0.342 * sin(i * pi / 40),
                )
                for i in range(41)
            ]
            b.tube(
                [(x + 0.342, s * 0.78, 0.18)] + arc + [(x - 0.342, s * 0.78, 0.18)],
                0.022,
                "Seal",
            )
        b.tube(
            [
                (-1.76, s * 0.71, 0.902),
                (-1.60, s * 0.658, 1.35),
                (-1.52, s * 0.648, 1.372),
                (0.24, s * 0.649, 1.372),
                (0.311, s * 0.655, 1.351),
                (0.79, s * 0.72, 0.923),
            ],
            0.037,
            "Enamel",
        )
        b.tube([(-1.65, s * 0.71, 0.90), (-1.52, s * 0.65, 1.35)], 0.074, "Enamel")
        b.rod((-0.495, s * 0.749, 0.915), (-0.495, s * 0.665, 1.37), 0.054, "Seal")
        for ob, left, right, topL, topR in [
            (b, -1.62, -0.542, -1.49, -0.542),
            (d, -0.45, 0.744, -0.45, 0.278),
        ]:
            a = [
                (left, s * 0.747, 0.927),
                (right, s * 0.747, 0.927),
                (topR, s * 0.661, 1.345),
                (topL, s * 0.661, 1.345),
            ]
            ob.add(a, [(3, 2, 1, 0) if s == 1 else (0, 1, 2, 3)], "Glass")
            for i in range(4):
                ob.rod(a[i], a[(i + 1) % 4], 0.019, "Seal")
        for x in [-0.47, 0.738]:
            d.tube(
                [
                    (x, s * 0.768, 0.91),
                    (x, s * 0.788, 0.69),
                    (x, s * 0.781, 0.32),
                    (x, s * 0.759, 0.235),
                ],
                0.005,
                "Seal",
                8,
            )
        d.box((0.138, s * 0.778, 0.567), (1.19, 0.024, 0.665), "Enamel", 0.011)
        d.box((0.136, s * 0.796, 0.535), (1.196, 0.021, 0.066), "Graphite")
        d.box((-0.314, s * 0.796, 0.805), (0.178, 0.031, 0.047), "Seal")
        d.box((-0.32, s * 0.817, 0.81), (0.131, 0.022, 0.019), "Graphite")
        d.rod((0.614, s * 0.744, 0.952), (0.59, s * 0.883, 1.015), 0.024, "Seal")
        d.box((0.60, s * 0.901, 1.017), (0.098, 0.174, 0.102), "Seal", 0.04)
        d.box((0.549, s * 0.9, 1.017), (0.008, 0.142, 0.079), "Mirror")
        # Inner trim, grab and map pocket
        d.box((0.135, s * 0.716, 0.645), (1.181, 0.05, 0.487), "Seat", 0.023)
        d.box((0.12, s * 0.675, 0.714), (0.474, 0.056, 0.047), "Graphite")
        d.save("UnoDoor" + ("L" if s > 0 else "R"), (0.747, 0.757 * s, 0.82))
        for x in [-1.13, 0.22]:
            b.box((x, s * 0.616, 1.431), (0.13, 0.095, 0.137), "Seal")
            b.box((x, 0, 1.494), (0.072, 1.42, 0.043), "Graphite")
        # Ladder extrusions and reflective strips
        for h in [1.575, 1.664]:
            b.box((-0.12, 0.12 + s * 0.244, h), (3.692, 0.046, 0.079), "Scarlet")
            for x in (-1.959, 1.722):
                b.box((x, 0.12 + s * 0.244, h), (0.049, 0.056, 0.09), "Seal")
            for i in range(8):
                b.box(
                    (-1.75 + i * 0.45, 0.12 + s * 0.269, h),
                    (0.147, 0.003, 0.022),
                    "Plate",
                    0,
                )
        for x in (-1.20, 0.282):
            b.box((x, 0.12 + s * 0.244, 1.618), (0.086, 0.052, 0.18), "Rubber")
        # Seats, fluted inserts and stitching
        y = s * 0.369
        for x in [0.00, -0.864]:
            b.box((x, y, 0.483), (0.51, 0.561, 0.153), "Seat", 0.073)
            b.box(
                (x - 0.237, y, 0.782),
                (0.143, 0.54, 0.56),
                "Seat",
                0.066,
                (0, -0.194, 0),
            )
            for j in range(-3, 4):
                b.box(
                    (x - 0.175, y + j * 0.055, 0.785),
                    (0.038, 0.052, 0.484),
                    "Carbon",
                    0.017,
                    (0, -0.194, 0),
                )
            for dy in [-0.095, 0.095]:
                b.rod(
                    (x - 0.29, y + dy, 1.02), (x - 0.29, y + dy, 1.135), 0.009, "Chrome"
                )
            b.box((x - 0.299, y, 1.15), (0.125, 0.325, 0.19), "Seat", 0.054)
        b.box((1.779, s * 0.491, 0.718), (0.054, 0.357, 0.177), "Chrome", 0.025)
        b.box((1.807, s * 0.487, 0.722), (0.03, 0.322, 0.149), "Lens", 0.013)
        for i in range(-8, 9):
            b.box(
                (1.823, s * 0.487 + 0.017 * i, 0.722), (0.003, 0.003, 0.127), "Plate", 0
            )
        b.box((1.799, s * 0.701, 0.717), (0.045, 0.073, 0.151), "Turn", 0.011)
        b.box((-1.788, s * 0.639, 0.725), (0.041, 0.178, 0.319), "Seal")
        for i, m in enumerate(["Brake", "Plate", "Turn", "Brake"]):
            b.box((-1.811, s * 0.639, 0.608 + i * 0.078), (0.022, 0.154, 0.071), m)
    for i in range(13):
        for h in (1.574, 1.661):
            b.rod(
                (-1.83 + 0.287 * i, -0.117, h),
                (-1.83 + 0.287 * i, 0.358, h),
                0.018,
                "Scarlet",
                16,
            )
    for s in (-1, 1):
        b.box((1.737 * s, 0, 0.368), (0.232, 1.577, 0.268), "Graphite", 0.057)
        b.box((1.822 * s, 0, 0.438), (0.087, 1.536, 0.049), "Seal")
        b.box((1.873 * s, 0, 0.345), (0.019, 0.418, 0.123), "Plate")
        b.text(
            "VERO LABS", (1.885 * s, 0, 0.343), 0.068, "Seal", (pi / 2, 0, s * pi / 2)
        )
        b.box((1.847, s * 0.549, 0.302), (0.024, 0.171, 0.068), "Lens")
    b.box((1.79, 0, 0.581), (0.066, 1.45, 0.054), "Graphite", 0.018)
    b.box((1.787, 0, 0.82), (0.052, 1.401, 0.019), "Seal", 0.008)
    b.box((1.824, 0, 0.205), (0.091, 1.47, 0.048), "Seal", 0.02)
    for y in [-0.74, 0.74]:
        b.rod((1.706, y, 0.12), (1.81, y, 0.20), 0.021, "Seal")
        b.tube(
            [(0.743, y, 0.917), (1.62, y * 0.96, 0.805), (1.755, y * 0.892, 0.788)],
            0.004,
            "Seal",
            8,
        )
    b.box((1.79, 0, 0.729), (0.058, 0.61, 0.211), "Seal")
    for i in range(6):
        b.box((1.824, 0, 0.649 + i * 0.032), (0.021, 0.615, 0.013), "Graphite", 0.005)
    b.text("Uno", (1.842, 0, 0.732), 0.085, "Chrome", (pi / 2, 0, pi / 2))
    b.box((0.592, 0, 0.797), (0.315, 1.43, 0.233), "Seal", 0.046)
    b.box((0.473, 0.355, 0.903), (0.18, 0.491, 0.148), "Graphite", 0.033)
    for y in [0.26, 0.439]:
        b.rod((0.37, y, 0.899), (0.40, y, 0.899), 0.068, "Seal", 48)
        for i in range(19):
            a = tau * (i / 24 - 0.116)
            b.rod(
                (0.366, y + 0.052 * cos(a), 0.899 + 0.052 * sin(a)),
                (0.366, y + 0.061 * cos(a), 0.899 + 0.061 * sin(a)),
                0.002,
                "Plate",
                6,
            )
        b.rod((0.365, y, 0.899), (0.365, y + 0.035, 0.868), 0.003, "Scarlet")
    b.box((0.045, 0, 0.422), (0.673, 0.151, 0.139), "Seal", 0.038)
    b.rod((0.166, 0, 0.473), (0.118, 0, 0.65), 0.016, "Chrome")
    b.orb((0.118, 0, 0.65), (0.039, 0.038, 0.044), "Seal")
    b.box((0.39, 0, 1.272), (0.055, 0.235, 0.072), "Mirror")
    b.save("Uno")
    a = Part()
    a.tube(
        [(0, 0.167 * cos(i * tau / 64), 0.167 * sin(i * tau / 64)) for i in range(65)],
        0.017,
        "Seal",
        14,
    )
    a.rod((-0.026, 0, 0), (0.025, 0, 0), 0.059, "Graphite", 32)
    for i in [0, pi, 1.5 * pi]:
        a.rod((0, 0, 0), (0, 0.163 * cos(i), 0.163 * sin(i)), 0.024, "Seal")
    a.save("UnoSteer")
    wheel()


def gt():
    glb = ROOT / "build/CarConcept.glb"
    assert (
        hashlib.sha256(glb.read_bytes()).hexdigest()
        == "c272098089d78c5cd9fd9f24ff50ee8acf8d932c55f2d55fc10adb6c8998966b"
    )
    bpy.ops.import_scene.gltf(filepath=str(glb))
    parts = {k: Part() for k in ["GT", "GTSteer", "GTDoorL", "GTDoorR", "GTWheel"]}
    for ob in list(bpy.context.selected_objects):
        if ob.type != "MESH" or any(
            s in ob.name.lower() for s in ["emblem", "license", "logo"]
        ):
            continue
        me = ob.data
        for i, m in enumerate(me.materials):
            mat = next(
                (
                    value
                    for key, value in [
                        ("Paint 1", "Enamel"),
                        ("Paint 2", "Carbon"),
                        ("Glass", "Glass"),
                        ("BrakeLight", "Brake"),
                        ("Brakelight", "Brake"),
                        ("Headlight", "Lens"),
                        ("Signallight", "Turn"),
                        ("Rim1", "Chrome"),
                        ("Rim2", "Graphite"),
                        ("Tire", "Rubber"),
                        ("Disc", "Aluminium"),
                        ("Brake", "Scarlet"),
                        ("Mirror", "Mirror"),
                        ("Interior 3", "Seat"),
                        ("Interior 2", "Canvas"),
                    ]
                    if m.name.startswith(key)
                ),
                "Seal",
            )
            wheel = ob.name.startswith("Wheel") or m.name.startswith(
                ("Tire", "Rim", "Disc")
            )
            key = "GT"
            x, y, z = ob.matrix_world.translation
            if wheel:
                if x < 0 or y < 0:
                    continue
                key += "Wheel"
            elif "Door" in ob.name:
                key += "Door" + ("L" if "DoorL" in ob.name else "R")
            elif "SteeringWheel" in ob.name:
                key += "Steer"
            vertices = []
            for v in me.vertices:
                x, y, z = (ob.matrix_world @ v.co) * 0.01
                vertices.append((-y, x, z))
            parts[key].add(
                vertices,
                [f.vertices[:] for f in me.polygons if f.material_index == i],
                mat,
            )
    for name, part in parts.items():
        # Blender +Y is driver's left. All local pivots are stored in metres.
        origin = {
            "GTWheel": (-1.31, 0.98, 0.384),
            "GTDoorL": (1.0, 1.09, 0.64),
            "GTDoorR": (1.0, -1.09, 0.64),
            "GTSteer": (0.93, 0, 0.64),
        }.get(name, (0, 0, 0))
        part.save(name, origin)
