"""Compile the project's centimetre FBX sources into the lightweight runtime format.
Run from repository root with Blender 4.3.2 -b --python-exit-code 1 -P tools/tropical.py
"""

import bpy, struct, json, hashlib
from pathlib import Path
from mathutils import Vector

src = Path("unreal/Art")
out = Path("assets/packed")
data = json.loads((src / "orla.json").read_text())
car = [
    "Enamel",
    "Seal",
    "Rubber",
    "Graphite",
    "Chrome",
    "Aluminium",
    "Scarlet",
    "Brake",
    "Lens",
    "Glass",
    "Mirror",
    "Turn",
    "Seat",
    "Plate",
    "Carbon",
    "Bronze",
]
costume = [
    "Skin",
    "Cotton",
    "Canvas",
    "Lace",
    "Hair",
    "Iris",
    "Graphite",
    "Seal",
    "Aluminium",
    "Plate",
    "Lip",
]


def group(name):
    i = 3 + 6 * name.endswith(".R")
    for j, parts in enumerate(
        [
            ("upperleg",),
            ("lowerleg",),
            ("foot", "toe"),
            ("upperarm",),
            ("lowerarm",),
            ("finger", "metacarpal", "wrist"),
        ]
    ):
        if name.startswith(parts):
            return i + j
    if name.startswith(("pelvis", "root", "spine04", "spine05")):
        return 0
    if name.startswith(("spine", "breast", "shoulder", "clavicle")):
        return 1
    return 2


def pack(name, ratio, filename):
    file = src / (name + ".fbx")
    assert (
        data["meshes"][name]["sha256"] == hashlib.sha256(file.read_bytes()).hexdigest()
    )
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(file.resolve()), use_anim=False)
    obj = next(o for o in bpy.context.selected_objects if o.type == "MESH")
    human = name == "Viajante"
    obj.modifiers.clear()
    if ratio < 1:
        obj.modifiers.new("Distance", "DECIMATE").ratio = ratio
    me = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    me.calc_loop_triangles()
    corners = me.corner_normals
    verts = []
    indices = []
    lookup = {}
    slots = costume if human else car

    def convert(q):
        x, y, z = q
        return (y * 0.9483 if human else -y, z, -x)

    # Emit the glass last so the upholstery is visible through it.
    for tri in sorted(
        me.loop_triangles, key=lambda t: me.materials[t.material_index].name == "Glass"
    ):
        slot = slots.index(me.materials[tri.material_index].name)
        for vi, li in zip(tri.vertices, tri.loops):
            v = me.vertices[vi]
            normal = tuple(round(n * 126) for n in convert(corners[li].vector))
            key = (vi, slot, normal)
            if key not in lookup:
                pos = tuple(round(c * 100) for c in convert(v.co))
                a = b = 0
                weight = 1
                if human:
                    w = [0.0] * 15
                    for g in v.groups:
                        w[group(obj.vertex_groups[g.group].name)] += g.weight
                    a, b = sorted(range(15), key=lambda i: -w[i])[:2]
                    weight = w[a] / max(0.00001, w[a] + w[b])
                lookup[key] = len(verts)
                verts.append(
                    struct.pack(
                        "<3h3b4B", *pos, *normal, slot, a, b, round(weight * 255)
                    )
                )
            indices.append(lookup[key])
    assert max(indices) < 200000 and len(indices) < 800000
    path = out / filename
    path.write_bytes(
        struct.pack("<II", len(verts), len(indices))
        + b"".join(verts)
        + struct.pack("<%dI" % len(indices), *indices)
    )
    print("Compiled", filename, len(verts), len(indices) // 3, path.stat().st_size)


for name, amount in [
    ("Uno", 0.74),
    ("UnoDoorL", 1),
    ("UnoDoorR", 1),
    ("UnoWheel", 0.52),
    ("Viajante", 0.48),
]:
    pack(name, amount, name)
    if name in ("Uno", "UnoWheel", "Viajante"):
        pack(name, amount * 0.52, name + "-web")
