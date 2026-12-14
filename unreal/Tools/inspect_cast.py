"""Studio diagnostic. Read exported FBX files back, attach their real UV maps and sample the walk cycle."""

import bpy
from pathlib import Path
from mathutils import Vector
from math import radians

root = Path(__file__).resolve().parents[2]
folder = root / "unreal/Art/Mare"
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 16
scene.cycles.use_denoising = False
scene.render.resolution_x = 1550
scene.render.resolution_y = 630
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "JPEG"
scene.render.image_settings.quality = 94
scene.world = bpy.data.worlds.new("Studio")
scene.world.color = (0.27, 0.34, 0.45)
slots = {}
for i in range(7):
    bpy.ops.import_scene.fbx(filepath=str(folder / f"Morador{i}.fbx"), use_anim=True)
    obj = next(o for o in bpy.context.selected_objects if o.type == "MESH")
    base = bpy.data.objects.new(f"Stage{i}", None)
    scene.collection.objects.link(base)
    obj.parent.parent = base
    base.location.y = (3 - i) * 0.795
    base.rotation_euler.z = radians(9 * (-1) ** i)
    for slot in obj.material_slots:
        name = slot.name.split(".")[0]
        if name not in slots:
            material = slot.material
            material.use_nodes = True
            nt = material.node_tree
            bs = nt.nodes.get("Principled BSDF")
            node = nt.nodes.new("ShaderNodeTexImage")
            node.image = bpy.data.images.load(str(folder / (name + "_D.png")))
            nt.links.new(node.outputs["Color"], bs.inputs["Base Color"])
            nt.links.new(node.outputs["Alpha"], bs.inputs["Alpha"])
            bs.inputs["Roughness"].default_value = 0.63
            slots[name] = material
        slot.material = slots[name]
scene.frame_set(37)
bpy.ops.mesh.primitive_plane_add(size=260)
floor = bpy.context.object
mat = bpy.data.materials.new("Floor")
mat.diffuse_color = (0.16, 0.20, 0.24, 1.0)
floor.data.materials.append(mat)
for pos, power, color in [
    ((3.6, 3.5, 5.2), 420, (1, 0.86, 0.68)),
    ((2.8, -3.6, 3.4), 265, (0.82, 0.91, 1)),
    ((-2, 0, 4), 700, (1, 0.76, 0.53)),
]:
    bpy.ops.object.light_add(type="AREA", location=pos)
    lamp = bpy.context.object
    lamp.data.size = 4.5
    lamp.data.energy = power
    lamp.data.color = color
    lamp.rotation_euler = (
        (Vector((0, 0, 1)) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
    )
bpy.ops.object.camera_add(location=(8.8, 0, 1.21))
cam = bpy.context.object
cam.rotation_euler = (
    (Vector((0, 0, 0.95)) - cam.location).to_track_quat("-Z", "Y").to_euler()
)
cam.data.lens = 54
scene.camera = cam
(root / "build").mkdir(exist_ok=True)
scene.render.filepath = str(root / "build/inspecao.jpg")
bpy.ops.render.render(write_still=True)
