"""Blender 4.3 • metres, +X forward, +Y left, +Z up. Export in centimetres."""

import bpy, bmesh, json, random, hashlib, sys
from mathutils import Vector as V, Matrix, Euler
from math import *
from pathlib import Path
from functools import lru_cache
from collections import Counter

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "unreal/Art"
OUT.mkdir(exist_ok=True)
SOURCE = ROOT / "assets/source"
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 0.01
random.seed(142)
materials = {}
meshes = {}
layout = []


def material(name, color, r=0.48, m=0, emission=0, opacity=1, tile=""):
    rgb = [round((int(color[i : i + 2], 16) / 255) ** 2.2, 5) for i in (0, 2, 4)]
    materials[name] = dict(
        color=rgb,
        roughness=r,
        metallic=m,
        emission=emission,
        opacity=opacity,
        tile=tile,
    )
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, opacity)
    mat.use_nodes = True
    bs = mat.node_tree.nodes.get("Principled BSDF")
    for key, value in [
        ("Base Color", (*rgb, 1)),
        ("Metallic", m),
        ("Roughness", r),
        ("Alpha", opacity),
        ("Emission Color", (*rgb, 1)),
        ("Emission Strength", emission),
    ]:
        bs.inputs[key].default_value = value
    if name == "Enamel":
        bs.inputs["Coat Weight"].default_value = 0.55
    return name


for row in [
    ("Enamel", "eeeae3", 0.22, 0.38),
    ("Rubber", "16171b", 0.63, 0, 0, 1, "grain"),
    ("Seal", "11151c", 0.34),
    ("Chrome", "bfc5c9", 0.18, 0.95),
    ("Graphite", "38393c", 0.31, 0.72),
    ("Aluminium", "949898", 0.36, 0.76),
    ("Glass", "385e69", 0.095, 0.33, 0, 0.30),
    ("Mirror", "b9c6c7", 0.055, 0.99),
    ("Scarlet", "de2815", 0.26, 0.25),
    ("Lens", "ffebbd", 0.14, 0.25, 2),
    ("Brake", "e31910", 0.16, 0.2, 0.8),
    ("Turn", "ff780c", 0.19, 0.22, 0.6),
    ("Seat", "313138", 0.83, 0, 0, 1, "weave"),
    ("Plate", "ebeae0", 0.33, 0.18),
    ("Stripe", "e5bb53", 0.5),
    ("Skin", "ac6849", 0.52, 0, 0, 1, "grain"),
    ("Iris", "422620", 0.2),
    ("Hair", "231b1b", 0.46),
    ("Cotton", "18191e", 0.85, 0, 0, 1, "weave"),
    ("Canvas", "23242b", 0.78, 0, 0, 1, "weave"),
    ("Lace", "edede5", 0.65),
    ("Asphalt", "424448", 0.86, 0, 0, 1, "stone"),
    ("Sand", "d6be94", 0.91, 0, 0, 1, "grain"),
    ("Concrete", "a69e93", 0.78, 0, 0, 1, "stone"),
    ("Basalt", "49484a", 0.53, 0, 0, 1, "stone"),
    ("Oak", "99603a", 0.43, 0, 0, 1, "timber"),
    ("Bark", "785643", 0.87, 0, 0, 1, "stone"),
    ("Frond", "476634", 0.56),
    ("Shoot", "7f9431", 0.57),
    ("Warm", "ffe5bd", 0.32, 0, 8),
    ("Blue", "3eaafc", 0.21, 0.15, 5),
    ("Ceramic", "dfdcd1", 0.29, 0, 0, 1, "grain"),
    ("Bronze", "b08b60", 0.29, 0.75),
    ("Lip", "854439", 0.55),
    ("Carbon", "1f2127", 0.31, 0.37, 0, 1, "weave"),
]:
    material(*row)


@lru_cache(None)
def block(size, r):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        v.co = V([a * b for a, b in zip(v.co, size)])
    if r:
        bmesh.ops.bevel(
            bm,
            geom=list(bm.edges),
            offset=min(r, min(size) * 0.48),
            segments=3,
            affect="EDGES",
            profile=0.5,
        )
    bm.verts.index_update()
    result = (
        [v.co.copy() for v in bm.verts],
        [tuple(v.index for v in f.verts) for f in bm.faces],
    )
    bm.free()
    return result


class Part:
    def __init__(self):
        self.vertices = []
        self.faces = []
        self.labels = []
        self.smooth = []

    def add(self, v, f, mat, smooth=True):
        start = len(self.vertices)
        self.vertices.extend(map(V, v))
        for face in f:
            self.faces.append(tuple(start + k for k in face))
            self.labels.append(mat)
            self.smooth.append(smooth)

    def box(self, c, size, mat, r=0.009, rot=(0, 0, 0)):
        verts, f = block(tuple(size), r)
        M = Euler(rot).to_matrix()
        self.add([V(c) + M @ p for p in verts], f, mat, r > 0)

    def loft(self, loops, mat, closed=True, cap=True, reverse=False, smooth=True):
        n = len(loops[0])
        a = n * (len(loops) - 1)
        faces = [
            (k + j, k + (j + 1) % n, k + n + (j + 1) % n, k + n + j)
            for k in range(0, a, n)
            for j in range(n if closed else n - 1)
        ]
        if cap:
            faces.extend([tuple(reversed(range(n))), tuple(range(a, a + n))])
        self.add(
            [p for loop in loops for p in loop],
            [f[::-1] if reverse else f for f in faces],
            mat,
            smooth,
        )

    def tube(self, pts, r, mat, n=12):
        pts = list(map(V, pts))
        loops = []
        u = None
        for i, p in enumerate(pts):
            d = (pts[min(i + 1, len(pts) - 1)] - pts[max(0, i - 1)]).normalized()
            u = (
                d.orthogonal().normalized()
                if u is None
                else (u - d * u.dot(d)).normalized()
            )
            v = d.cross(u)
            R = r[i] if isinstance(r, list) else r
            loops.append(
                [
                    p + R * (u * cos(j * tau / n) + v * sin(j * tau / n))
                    for j in range(n)
                ]
            )
        self.loft(loops, mat)

    def rod(self, a, b, r, mat, n=12):
        self.tube([a, b], r, mat, n)

    def orb(self, c, s, mat, n=20):
        self.loft(
            [
                [
                    (
                        c[0] + s[0] * cos(i) * cos(j * tau / n),
                        c[1] + s[1] * cos(i) * sin(j * tau / n),
                        c[2] + s[2] * sin(i),
                    )
                    for j in range(n)
                ]
                for i in [(k / n - 0.25) * tau for k in range(1, n // 2)]
            ],
            mat,
        )

    def text(self, label, p, size, mat, rot=(pi / 2, 0, 0), depth=0.002):
        cr = bpy.data.curves.new("letter", "FONT")
        cr.body = label
        cr.size = size
        cr.align_x = "CENTER"
        cr.align_y = "CENTER"
        cr.extrude = depth
        cr.resolution_u = 6
        obj = bpy.data.objects.new("letter", cr)
        scene.collection.objects.link(obj)
        me = bpy.data.meshes.new_from_object(
            obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
        )
        self.add(
            [V(p) + Euler(rot).to_matrix() @ u.co for u in me.vertices],
            [f.vertices[:] for f in me.polygons],
            mat,
            False,
        )
        bpy.data.objects.remove(obj, do_unlink=True)
        bpy.data.meshes.remove(me)
        bpy.data.curves.remove(cr)

    def mesh(self, name, origin=(0, 0, 0)):
        me = bpy.data.meshes.new(name)
        me.from_pydata(
            [tuple((v - V(origin)) * 100) for v in self.vertices], [], self.faces
        )
        slots = list(dict.fromkeys(self.labels))
        for m in slots:
            me.materials.append(bpy.data.materials[m])
        for f, m, sm in zip(me.polygons, self.labels, self.smooth):
            f.material_index = slots.index(m)
            f.use_smooth = sm
        me.validate(verbose=False)
        me.update()
        if name in ("Loja", "Oficina", "Coco", "Gelo", "HotelSolar"):
            # The outlines of glyphs can introduce collinear triangles.
            bm = bmesh.new()
            bm.from_mesh(me)
            bmesh.ops.triangulate(bm, faces=list(bm.faces))
            bmesh.ops.delete(
                bm,
                geom=[
                    f
                    for f in bm.faces
                    if f.calc_area() < max(e.calc_length() for e in f.edges) * 0.0002
                ],
                context="FACES",
            )
            bm.to_mesh(me)
            bm.free()
            me.update()
        # Metre-scale planar islands. Hard boundaries at profile creases.
        layer = me.uv_layers.new(name="UVMap")
        for f in me.polygons:
            k = max(range(3), key=lambda i: abs(f.normal[i]))
            for i in f.loop_indices:
                p = me.vertices[me.loops[i].vertex_index].co
                layer.data[i].uv = (p[(k + 1) % 3] * 0.01, p[(k + 2) % 3] * 0.01)
        me.set_sharp_from_angle(angle=radians(48))
        obj = bpy.data.objects.new(name, me)
        scene.collection.objects.link(obj)
        return obj

    def save(self, name, origin=(0, 0, 0)):
        export(self.mesh(name, origin), name)


def export(o, name, rig=None, animate=False):
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    if rig:
        rig.select_set(True)
    bpy.context.view_layer.objects.active = rig or o
    file = OUT / (name + ".fbx")
    bpy.ops.export_scene.fbx(
        filepath=str(file),
        use_selection=True,
        object_types={"MESH", "ARMATURE"},
        add_leaf_bones=False,
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
        bake_anim=animate,
        bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,
        bake_anim_simplify_factor=0,
        path_mode="STRIP",
        use_mesh_modifiers=True,
    )
    me = o.data
    meshes[name] = dict(
        vertices=len(me.vertices),
        triangles=sum(len(f.vertices) - 2 for f in me.polygons),
        slots=[m.name for m in me.materials],
        bounds_cm=[round(x, 2) for x in o.dimensions],
        sha256=hashlib.sha256(file.read_bytes()).hexdigest(),
    )
    print("SAVED", name, meshes[name]["triangles"], list(o.dimensions))


def place(name, x, y, z=0, yaw=0, scale=1):
    layout.append(
        [name, round(x * 100, 3), round(-y * 100, 3), round(z * 100, 3), -yaw, scale]
    )
