"""Independent round trip. Run with Blender, without importing the authoring modules."""

import bpy, json, math, hashlib
from pathlib import Path
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
data = json.loads((root / "Art/orla.json").read_text())
added = json.loads((root / "Art/Mare/mare.json").read_text())["meshes"]
added.update(json.loads((root / "Art/Mare/porto.json").read_text())["meshes"])
data["meshes"].update(added)
total = 0
for name, record in data["meshes"].items():
    path = root / "Art" / ("Mare" if name in added else "") / (name + ".fbx")
    assert hashlib.sha256(path.read_bytes()).hexdigest() == record["sha256"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path), use_anim=True)
    (obj,) = [ob for ob in bpy.context.selected_objects if ob.type == "MESH"]
    mesh = obj.data
    assert mesh.uv_layers.active and mesh.has_custom_normals, name
    assert all(math.isfinite(k) for v in mesh.vertices for k in v.co)
    assert all(math.isfinite(k) for uv in mesh.uv_layers.active.data for k in uv.uv)
    materials = [slot.name for slot in obj.material_slots]
    assert set(materials) == set(record["slots"]), (name, materials, record["slots"])
    assert len(mesh.vertices) == record["vertices"], name
    tris = sum(len(p.vertices) - 2 for p in mesh.polygons)
    assert tris == record["triangles"]
    total += tris
    mesh.calc_loop_triangles()
    tiny = sum(t.area < 1e-11 for t in mesh.loop_triangles)
    assert tiny == 0, (name, tiny)
    if obj.parent:
        rig = obj.parent
        assert len(rig.data.bones) == record["bones"] == 163
        assert all(
            v.groups and abs(sum(g.weight for g in v.groups) - 1) < 0.005
            for v in mesh.vertices
        )
        action = rig.animation_data.action
        assert action and action.frame_range[1] - action.frame_range[0] >= 119
        mats = []
        for k in range(5):
            bpy.context.scene.frame_set(
                int(
                    action.frame_range[0]
                    + (k + 0.29) * (action.frame_range[1] - action.frame_range[0]) / 5
                )
            )
            mats.append(
                tuple(round(v, 4) for b in rig.pose.bones for v in b.matrix.translation)
            )
        assert len(set(mats)) == 5
        print(
            "CHECK rig",
            len(rig.data.bones),
            "bones, 5 poses, frames",
            list(action.frame_range),
        )
    else:
        assert all(
            abs(a * 100 - b) < 0.05 for a, b in zip(obj.dimensions, record["bounds_cm"])
        ), name
    print("CHECK", name, tris, "triangles", tiny, "near-zero")
print("CHECK OK", len(data["meshes"]), "FBX", total, "triangles")
