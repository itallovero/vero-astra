"""Adapt the CC0 MakeHuman body, bind all bones and bake five motion intervals."""

from atelier import *


def actor():
    verts = []
    faces = []
    for line in (SOURCE / "base.obj").read_text().splitlines():
        if line.startswith("g "):
            group = line[2:]
        if line.startswith("v "):
            x, y, z = map(float, line.split()[1:])
            verts.append(V((z * 0.107, x * 0.116, (y + 8.17) * 0.107)))
        if line.startswith("f ") and group == "body":
            faces.append([int(i.split("/")[0]) - 1 for i in line.split()[1:]])
    spec = json.loads((SOURCE / "default.mhskel").read_text())
    defs = spec["bones"]

    def pivot(name, attr="head"):
        indices = spec["joints"][defs[name][attr]]
        return sum((verts[k] for k in indices), V()) / len(indices)

    n = max(map(max, faces)) + 1
    weights = [{} for v in verts[:n]]
    for name, ws in json.loads((SOURCE / "default_weights.mhw").read_text())[
        "weights"
    ].items():
        for j, a in ws:
            if j < n and name in defs and a > 0:
                weights[j][name] = a

    def cover(j):
        x, y, z = verts[j]
        arm = max(weights[j], key=weights[j].get, default="").startswith(
            ("upperarm", "lowerarm", "finger", "wrist", "metacarpal")
        )
        if arm:
            return "Cotton" if z > 1.30 else "Skin"
        if z < 0.163:
            return "Lace"
        if z < 1.01:
            return "Canvas"
        if z < 1.492:
            return "Cotton"
        if z > 1.705 + 0.39 * x or z > 1.59 and x < -0.015:
            return "Hair"
        if x > 0.115 and abs(y) < 0.03 and 1.588 < z < 1.603:
            return "Lip"
        return "Skin"

    p = Part()
    p.add(verts[:n], faces, "Skin")
    p.labels = [Counter(cover(j) for j in f).most_common(1)[0][0] for f in faces]
    base = p.mesh("Normals")
    for j, v in enumerate(p.vertices):
        x, y, z = v
        mat = cover(j)
        amount = {
            "Canvas": 0.024
            + 0.006 * sin(73 * z + 28 * x + 32 * y) ** 3
            + 0.004 * cos(96 * z - 14 * x),
            "Cotton": 0.021
            + 0.006 * sin(42 * z + 19 * y) ** 3
            + 0.02 * max(0, 1 - abs(1.09 - z) * 6),
            "Lace": 0.014,
            "Hair": 0.006,
        }.get(mat, 0)
        v += base.data.vertices[j].normal * amount
        if mat == "Lace":
            v.z = max(0.01, v.z)
        if mat == "Cotton" and x > 0.103 and abs(y) < 0.19:
            v.x = 0.103 + (x - 0.103) * 0.5
    bpy.data.objects.remove(base, do_unlink=True)

    def bind(name):
        weights.extend([{name: 1.0} for _ in range(len(p.vertices) - len(weights))])

    for s in (-1, 1):
        side = ".L" if s > 0 else ".R"
        eye = pivot("eye" + side)
        p.orb(eye, (0.015, 0.015, 0.014), "Plate")
        p.orb(eye + V((0.014, 0, 0)), (0.002, 0.006, 0.006), "Iris")
        p.orb(eye + V((0.016, 0, 0)), (0.001, 0.003, 0.003), "Seal")
        p.tube(
            [
                (0.16, s * 0.015, 1.676),
                (0.157, s * 0.04, 1.68),
                (0.143, s * 0.062, 1.673),
            ],
            [0.003, 0.005, 0.001],
            "Hair",
        )
        bind("head")
        # Side bellows with an overlapping flap and press-stud
        p.box((0.024, s * 0.205, 0.743), (0.14, 0.078, 0.169), "Canvas", 0.024)
        p.box((0.021, s * 0.241, 0.80), (0.143, 0.014, 0.056), "Cotton")
        p.rod((0.021, s * 0.25, 0.797), (0.021, s * 0.254, 0.797), 0.006, "Graphite")
        bind("upperleg02" + side)
        ankle = pivot("foot" + side)
        x, y, _ = ankle
        p.box(
            (x + 0.088, y, 0.026), (0.288, 0.13, 0.049), "Lace", 0.022, (0, 0, s * 0.15)
        )
        for i in range(5):
            p.rod(
                (x + 0.05 + i * 0.016, y - 0.036, 0.115 - i * 0.006),
                (x + 0.06 + i * 0.016, y + 0.04, 0.114 - i * 0.006),
                0.004,
                "Lace",
                8,
            )
        bind("foot" + side)
    for k in range(3):
        p.tube(
            [
                (
                    0.008 + 0.153 * cos(t * tau / 48),
                    0.204 * sin(t * tau / 48),
                    1.010 + 0.009 * k + 0.014 * sin(t * tau / 24),
                )
                for t in range(49)
            ],
            0.011,
            "Cotton",
        )
    bind("spine05")
    # Combed locks sampled along the crown.
    for i in range(440):
        a = random.random() * tau
        t = random.uniform(0.16, 1.43)
        delta = random.uniform(0.18, 0.42)

        def point(q):
            u = t + q * delta
            return (
                0.03 + 0.109 * cos(a + q * 0.29) * sin(u),
                0.104 * sin(a + q * 0.29) * sin(u),
                1.672 + 0.125 * cos(u) + 0.009 * sin(q * pi),
            )

        p.tube(
            [point(k / 6) for k in range(7)],
            [0.005, 0.009, 0.01, 0.009, 0.007, 0.004, 0.0006],
            "Hair",
            6,
        )
    bind("head")
    p.box((-0.197, 0, 1.283), (0.216, 0.356, 0.474), "Canvas", 0.10)
    p.box((-0.295, 0, 1.208), (0.098, 0.303, 0.235), "Cotton", 0.046)
    p.box((-0.346, 0, 1.262), (0.017, 0.084, 0.027), "Graphite")
    for s in [-1, 1]:
        p.tube(
            [
                (-0.21, s * 0.113, 1.395),
                (-0.066, s * 0.148, 1.485),
                (0.024, s * 0.152, 1.49),
                (0.146, s * 0.157, 1.396),
                (0.145, s * 0.158, 1.29),
                (-0.065, s * 0.174, 1.127),
                (-0.196, s * 0.137, 1.117),
            ],
            0.027,
            "Cotton",
        )
        p.tube(
            [
                (-0.275, s * 0.153, 1.15),
                (-0.273, s * 0.15, 1.415),
                (-0.25, s * 0.115, 1.478),
                (-0.234, 0, 1.49),
            ],
            0.005,
            "Graphite",
        )
        p.box((-0.284, s * 0.157, 1.36), (0.014, 0.012, 0.047), "Aluminium")
    bind("spine02")
    o = p.mesh("Viajante")
    bind_motion(o, weights, defs, pivot, "Viajante")


def bind_motion(o, weights, defs, pivot, label):
    data = bpy.data.armatures.new("Orla")
    rig = bpy.data.objects.new("Armature", data)
    scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    for name in defs:
        bone = data.edit_bones.new(name)
        bone.head = pivot(name) * 100
        bone.tail = pivot(name, "tail") * 100
    for name, d in defs.items():
        if d["parent"]:
            data.edit_bones[name].parent = data.edit_bones[d["parent"]]
    bpy.ops.object.mode_set(mode="OBJECT")
    groups = {name: o.vertex_groups.new(name=name) for name in defs}
    for j, ws in enumerate(weights):
        best = sorted(ws.items(), key=lambda t: -t[1])[:4] or [("root", 1)]
        for b, w in best:
            groups[b].add([j], w / sum(k for _, k in best), "REPLACE")
    mod = o.modifiers.new("Skin", "ARMATURE")
    mod.object = rig
    o.parent = rig
    scene.render.fps = 30
    scene.frame_start = 0
    scene.frame_end = 150

    def pose(name, x=0, y=0, z=0):
        bone = rig.pose.bones[name]
        m = bone.bone.matrix_local.to_3x3()
        bone.rotation_quaternion = (
            m.inverted() @ Euler((x, y, z)).to_matrix() @ m
        ).to_quaternion()
        bone.keyframe_insert("rotation_quaternion", frame=f)

    fitted = label.startswith("Morador")
    for f in range(151):
        cycle = f * tau / 30
        mode = min(4, (max(0, f - 1)) // 30)
        gait = [0, 0.51, 0.87, 0, 0][mode]
        drive = mode == 3
        squat = mode == 4
        for s in [-1, 1]:
            side = ".L" if s > 0 else ".R"
            step = gait * s * sin(cycle)
            lateral = 0.59 + 0.033 * sin(cycle) * s if fitted else 0.56
            sweep = (step * 0.73 + 0.205 - 0.08 * gait) if fitted else step + 0.27
            pose(
                "upperarm01" + side,
                -s * (lateral if not drive else 0.48),
                -0.72 if drive else sweep,
            )
            pose("lowerarm01" + side, 0, -0.42 if drive else -0.14 - 0.47 * gait)
            if fitted:
                pose("wrist" + side, 0.08 * s, 0.051, s * 0.155)
                for digit in range(2, 6):
                    for joint in (1, 2, 3):
                        name = f"finger{digit}-{joint}" + side
                        if name in defs:
                            pose(name, s * 0.136, -0.137, 0)

            pose(
                "upperleg01" + side,
                -s * 0.124,
                -1.47 if drive else (-0.93 if squat else -step - 0.095),
            )
            pose(
                "lowerleg01" + side,
                0,
                (
                    1.14
                    if drive
                    else (1.63 if squat else 0.18 + gait * max(0, s * cos(cycle)) ** 2)
                ),
            )
            pose("foot" + side, 0, -0.71 if squat else -0.12)
        pose(
            "spine02",
            0,
            0.011 * sin(cycle) + gait * 0.22 + (0.31 if squat else 0),
            0.11 * gait * sin(cycle),
        )
        pose("head", 0, -gait * 0.16, 0.04 * sin(cycle))
        bone = rig.pose.bones["root"]
        bone.location = bone.bone.matrix_local.to_3x3().inverted() @ V(
            (0, 0, (-32 if squat else -40 if drive else 2 + gait * cos(cycle * 2) * 3))
        )
        bone.keyframe_insert("location", frame=f)
    if fitted:
        # Find the support height using the fully deformed footwear, in centimetres.
        import numpy as np

        floor_offsets = []
        for f in range(151):
            if 90 < f <= 120:
                continue  # seated, no planted foot
            scene.frame_set(f)
            mesh = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
            positions = np.empty(len(mesh.vertices) * 3, dtype=np.float32)
            mesh.vertices.foreach_get("co", positions)
            lift = 0.0
            if 60 < f <= 90:
                lift = 3.6 * max(0.0, cos(f * tau / 15)) ** 2
            offset = 0.25 + lift - float(positions[2::3].min())
            floor_offsets.append((f, offset))
        bone = rig.pose.bones["root"]
        inv = bone.bone.matrix_local.to_3x3().inverted()
        # Key every sample so walk contacts are not reconstructed by the FBX interpolator.
        for f, offset in floor_offsets:
            scene.frame_set(f)
            bone.location += inv @ V((0, 0, offset))
            bone.keyframe_insert("location", frame=f)
    scene.frame_set(0)
    export(o, label, rig, True)
    meshes[label]["bones"] = len(data.bones)
