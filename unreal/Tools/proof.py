"""Offline inspection of exported geometry only. Does not run the game."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from atelier import *

mode = sys.argv[-1]
book = json.loads((OUT / "orla.json").read_text())
scene.unit_settings.scale_length = 1
cache = {}


def add(name, pos=(0, 0, 0), rot=0, scale=1, paint=None):
    if name not in cache:
        bpy.ops.import_scene.fbx(filepath=str(OUT / (name + ".fbx")), use_anim=True)
        o = next(o for o in bpy.context.selected_objects if o.type == "MESH")
        for slot in o.material_slots:
            slot.material = bpy.data.materials[slot.name.split(".")[0]]
        if not o.parent:
            print("RELOAD", name, list(o.dimensions))
            for a, b in zip(o.dimensions, book["meshes"][name]["bounds_cm"]):
                assert abs(a * 100 - b) < 0.05, name
        cache[name] = (o, o.scale.copy())
        if o.parent:
            scene.frame_set(1)
    else:
        o = cache[name][0].copy()
        scene.collection.objects.link(o)
    o.location = pos
    o.rotation_euler.z = radians(rot)
    o.scale = cache[name][1] * scale
    if paint:
        for slot in o.material_slots:
            if slot.name == "Enamel" or slot.link == "OBJECT":
                slot.link = "OBJECT"
                slot.material = bpy.data.materials[paint]
    return o


def auto(gt=False, pos=(0, 0, 0), yaw=0, paint=None):
    name = "GT" if gt else "Uno"

    def part(suffix, local, rot=0):
        add(
            name + suffix,
            V(pos) + Euler((0, 0, radians(yaw))).to_matrix() @ V(local),
            yaw + rot,
            paint=paint,
        )

    part("", (0, 0, 0))
    part("Steer", (0.93, 0, 0.64) if gt else (0.27, 0.354, 0.85))
    for s in (-1, 1):
        part(
            "Door" + ("L" if s == 1 else "R"),
            (1, s * 1.09, 0.64) if gt else (0.747, s * 0.757, 0.82),
        )
        for x in ([1.49, -1.31] if gt else [-1.16, 1.16]):
            part(
                "Wheel",
                (x, s * (0.98 if gt else 0.701), 0.38 if gt else 0.292),
                180 if s < 0 else 0,
            )


scene.world = bpy.data.worlds.new("Sky")
scene.world.use_nodes = True
nodes = scene.world.node_tree.nodes
env = nodes.new("ShaderNodeTexEnvironment")
env.image = bpy.data.images.load(str(SOURCE / "venice_sunset_1k.hdr"))
scene.world.node_tree.links.new(
    env.outputs["Color"], nodes.get("Background").inputs["Color"]
)
nodes.get("Background").inputs[1].default_value = 1.3
material("Tangerine", "f36612", 0.18, 0.44)
material("Cobalt", "155cb9", 0.19, 0.49)
if mode not in ("street", "shop", "garage"):
    bpy.ops.mesh.primitive_plane_add(size=200, location=(0, 0, -0.004))
    bpy.context.object.data.materials.append(bpy.data.materials["Basalt"])
if mode == "uno":
    auto()
    eye = (5.3, 4.17, 1.41)
    focus = (0, 0, 0.77)
elif mode == "gt":
    auto(True, paint="Tangerine")
    eye = (6.4, 4.87, 1.41)
    focus = (0.20, 0, 0.61)
elif mode == "human":
    add("Viajante")
    eye = (2.9, 1.6, 1.45)
    focus = (0, 0, 1.0)
elif mode in ("street", "shop", "garage"):
    for name, x, y, z, yaw, s in book["layout"]:
        add(name, (x * 0.01, -y * 0.01, z * 0.01), -yaw, s)
    auto(False, (-49.2, -6.04, 0))
    for x, p in zip([-33, -24, -15], ["Tangerine", "Scarlet", "Cobalt"]):
        auto(True, (x, 5.7, 0), 180, p)
    auto(True, (-31.51, 18.25, 0.24), -68, "Cobalt")
    auto(True, (-20.49, 18.25, 0.24), -112, "Tangerine")
    auto(False, (-57.53, 18.1, 0.41), -90)
    eye = (-55, -9.3, 1.65)
    focus = (-37, -2.8, 4.4)
    if mode != "street":
        garage = mode == "garage"
        x = -52 if garage else -26
        eye = (x + 1, 12.1, 1.51)
        focus = (x - 3, 18.73, 1.48)
        for j in (-1, 1):
            bpy.ops.object.light_add(type="AREA", location=(x + j * 4.4, 17, 5.1))
            panel = bpy.context.object
            panel.data.energy = 540
            panel.data.size = 6.2
else:
    raise ValueError(mode)
bpy.ops.object.light_add(type="SUN", location=(0, 0, 4))
sun = bpy.context.object
sun.data.energy = 2.1
sun.data.angle = 0.12
sun.rotation_euler = (1, 0.4, -1.1)
sun.data.color = (1, 0.77, 0.59)
bpy.ops.object.camera_add(location=eye)
cam = bpy.context.object
cam.rotation_euler = (V(focus) - V(eye)).to_track_quat("-Z", "Y").to_euler()
cam.data.lens = {"street": 22, "human": 36, "garage": 19, "shop": 19}.get(mode, 53)
scene.camera = cam
scene.render.engine = "CYCLES"
scene.cycles.samples = (
    72 if mode in ("garage", "shop") else 20 if mode == "street" else 40
)
scene.cycles.use_denoising = False
scene.render.resolution_x = 1200
scene.render.resolution_y = 720 if mode != "human" else 1080
scene.render.image_settings.file_format = "JPEG"
scene.render.image_settings.quality = 92
scene.render.filepath = str(ROOT / f"build/{mode}.jpg")
bpy.ops.render.render(write_still=True)
# Verify the encoded result, including final colour management and alpha.
proof = bpy.data.images.load(scene.render.filepath, check_existing=False)
values = proof.pixels[:]
if max(values[0::4]) - min(values[0::4]) < 0.08:
    raise RuntimeError("Blank inspection render: " + mode)
