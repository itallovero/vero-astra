"""Blender 4.3 after tools/mare.py. Each person has an individual bind pose."""

import sys
from pathlib import Path
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import atelier
from atelier import bpy, json, ROOT, SOURCE, V, scene, meshes, hashlib
import cast

atelier.OUT = ROOT / "unreal/Art/Mare"
spec = json.loads((SOURCE / "default.mhskel").read_text())
bones = list(spec["bones"])
wardrobe = [
    "male_casualsuit06",
    "male_casualsuit03",
    "female_casualsuit02",
    "male_casualsuit01",
    "female_sportsuit01",
    "male_worksuit01",
    "female_casualsuit01",
]


def convert(source):
    return source[:, [2, 0, 1]] * [-1.0, 1.0, 1.0]


for role, garment in enumerate(wardrobe):
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    data = np.load(ROOT / ("build/" + garment + ".npz"))
    name = "Morador" + str(role)
    points = convert(data["points"]) * 100
    triangles = data["indices"].reshape(-1, 3)[:, ::-1]
    a, b, c = points[triangles].transpose((1, 0, 2))
    triangles = triangles[np.linalg.norm(np.cross(b - a, c - a), axis=1) > 1.0e-6]
    geo = bpy.data.meshes.new(name)
    geo.from_pydata(points.tolist(), [], triangles.tolist())
    geo.update()
    uv = geo.uv_layers.new(name="UVMap")
    coords = data["uv"][triangles.flatten()]
    coords[:, 1] = 1 - coords[:, 1]
    uv.data.foreach_set("uv", np.ascontiguousarray(coords, dtype="f").ravel())
    geo.polygons.foreach_set("use_smooth", np.ones(len(triangles), dtype=bool))
    geo.normals_split_custom_set_from_vertices(convert(data["normals"]).tolist())
    tags, idx = np.unique(data["slots"][triangles[:, 0]], return_inverse=True)
    for layer in tags:
        key = f"L{layer:02d}"
        geo.materials.append(bpy.data.materials.get(key) or bpy.data.materials.new(key))
    geo.polygons.foreach_set("material_index", idx.astype("i"))
    o = bpy.data.objects.new(name, geo)
    scene.collection.objects.link(o)
    joints = convert(data["bind"])

    def pivot(bone, attr="head"):
        return V(joints[spec["joints"][spec["bones"][bone][attr]]].mean(axis=0))

    weights = [
        {bones[k]: float(w) for k, w in zip(keys, values) if w > 0.00001}
        for keys, values in zip(data["groups"], data["weights"])
    ]
    cast.bind_motion(o, weights, spec["bones"], pivot, name)
files = {
    f.name: hashlib.sha256(f.read_bytes()).hexdigest()
    for f in sorted(atelier.OUT.glob("*.png"))
}
(atelier.OUT / "mare.json").write_text(
    json.dumps(dict(meshes=meshes, textures=files), indent=1)
)
