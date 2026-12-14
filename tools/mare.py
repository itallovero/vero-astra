"""Build CC0 character meshes and surface layers. Needs numpy and Pillow.
Run from the root, with build/mare as the disposable source cache.
"""

from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import gzip, json, io, struct, hashlib, subprocess
import numpy as np
from PIL import Image

root = Path("build/mare")
root.mkdir(exist_ok=True, parents=True)
source = Path("assets/source")
out = Path("assets/packed")
revision = "1435345c66da752e0e7a3b6cbae2c09bb1766c98"
url = "https://raw.githubusercontent.com/"
library = f"ffunch/vrm-avatar-maker/{revision}/web/assets/"


def fetch(dest, path):
    file = root / dest
    if not file.exists():
        file.parent.mkdir(exist_ok=True, parents=True)
        subprocess.run(
            ["curl", "--retry", "3", "-fsSL", url + path, "-o", str(file) + ".part"],
            check=True,
        )
        Path(str(file) + ".part").replace(file)
    return file


def item(path):
    return fetch(path, library + path)


def get(path):
    return json.loads(item(path + ".json").read_text())


def bundle(name):
    desc = get(name)
    data = gzip.decompress(item(name + ".bin.gz").read_bytes())

    def read(start, n, dt, *packing):
        typ = np.dtype("<" + dt)
        if packing:
            raw = (
                np.frombuffer(data, np.uint8, 2 * n, start)
                .reshape(2, n)
                .T.copy()
                .view(typ)
                .reshape(-1)
            )
            return raw.reshape(3, -1).T.flatten() if packing[0] == "xyz" else raw
        return np.frombuffer(data, typ, n, start)

    return {k: read(*v) for k, v in desc["layout"].items()}


def components(names):
    parts = names.split()
    return ["low-poly", "eyebrow004"] + parts


cast = [
    ("male", "caucasian", 0.53, "male_casualsuit06 shoes02 short04 beard_short"),
    ("male", "african", 0.38, "male_casualsuit03 shoes04 short01"),
    ("female", "asian", 0.15, "female_casualsuit02 shoes02 ponytail01"),
    ("male", "caucasian", 0.30, "male_casualsuit01 shoes01 short02 beard_short"),
    ("female", "african", 0.2, "female_sportsuit01 shoes02 afro01"),
    ("male", "asian", 0.42, "male_worksuit01 shoes04 short03"),
    ("female", "caucasian", 0.12, "female_casualsuit01 shoes01 bob02"),
]


def skin(sex, kind):
    return "skin_young_" + kind + "_" + sex + ".jpg"


def pull(key):
    path = "items/" + key
    desc = get(path)
    item(path + ".bin.gz")
    item("textures/" + desc["texture"])


pins = {
    "ambientcg-materials-asphalt": "0b3aaed053f6d3e0f4cdd450841546e9e6c470a7",
    "polyhaven-textures-wood": "f05c7edfe1f7c7a88ede052ad82093f87498b760",
    "polyhaven-textures-concrete": "aec5170acc4bcfe672a09f5103e2bb5f016db73d",
    "polyhaven-textures-concrete-2": "649af73ea794f276f17806c7ba4a4cd8b3021fe4",
    "polyhaven-textures-brick-and-block": "071f628caa54b5012c4295617c25529fa49db21e",
}


def surface(name):
    category, identifier, kind = name
    if category == "asphalt":
        repo = "ambientcg-materials-asphalt"
        link = f"zuujis-cc0/{repo}/{pins[repo]}/{identifier}/1K-JPG/{identifier}_1K-JPG_{kind}.jpg"
    else:
        repo = "polyhaven-textures-" + category
        link = (
            f"zuujis-cc0/{repo}/{pins[repo]}/{identifier}/1k/{identifier}_{kind}_1k.jpg"
        )
    return fetch("maps/" + identifier + "_" + kind + ".jpg", link)


maps = [
    ("asphalt", "Asphalt009", layer) for layer in ("Color", "NormalGL", "Roughness")
]
for group, name in [
    ("concrete-2", "grey_plaster"),
    ("concrete", "brushed_concrete"),
    ("wood", "brown_planks_03"),
    ("brick-and-block", "brick_pavement_03"),
]:
    maps += [(group, name, layer) for layer in ("diff", "nor_gl", "arm")]
keys = sorted({key for *_, clothes in cast for key in components(clothes)})
with ThreadPoolExecutor(8) as pool:
    list(pool.map(pull, keys))
    list(pool.map(item, ["textures/" + skin(s, k) for s, k, *_ in cast]))
    list(pool.map(surface, maps))
for entry in Path("assets/mare.sha256").read_text().splitlines():
    sha, raw = entry.split("  ")
    f = item(raw)
    if hashlib.sha256(f.read_bytes()).hexdigest() != sha:
        raise ValueError(f"Unexpected input: {raw}")
base = bundle("base")
macro = bundle("macros")

tex = [skin(s, k) for s, k, *_ in cast]
tex += [get("items/" + k)["texture"] for k in keys]
tex = list(dict.fromkeys(tex))
layers = [item("textures/" + n) for n in tex]
print("materials", enumerate(tex), list(enumerate(tex)))
rig = json.loads((source / "default.mhskel").read_text())
links = ["spine05", "spine02", "head"] + [
    j + "." + side
    for side in "LR"
    for j in ("upperleg01", "lowerleg01", "foot", "upperarm01", "lowerarm01", "wrist")
]
# Retain the complete deformation rig for offline FBX export.
bone_names = list(rig["bones"])
full = np.zeros((19158, len(bone_names)), dtype=np.float32)
weights = np.zeros((19158, 15))
for bone, ws in json.loads((source / "default_weights.mhw").read_text())[
    "weights"
].items():
    group = (
        0
        if bone.startswith(("pelvis", "root", "spine04", "spine05"))
        else 1 if bone.startswith(("spine", "breast", "clavicle", "shoulder")) else 2
    )
    for b, names in enumerate(
        [
            ("upperleg",),
            ("lowerleg",),
            ("foot", "toe"),
            ("upperarm",),
            ("lowerarm",),
            ("wrist", "finger", "metacarpal"),
        ]
    ):
        if bone.startswith(names):
            group = 3 + 6 * bone.endswith(".R") + b
    for j, a in ws:
        weights[j, group] += a
        if bone in bone_names:
            full[j, bone_names.index(bone)] += a


def actor(sex, kind, muscle, clothes):
    pose = base["positions"].copy().reshape(-1, 3)
    for name, value in [
        (kind + "-" + sex + "-young", 1),
        ("universal-" + sex + "-young-averagemuscle-averageweight", 1 - muscle),
        ("universal-" + sex + "-young-maxmuscle-averageweight", muscle),
    ]:
        if name + ":d" in macro:
            inds = macro[name + ":g"].cumsum().astype(int) - 1
            pose[inds] += macro[name + ":d"].reshape(-1, 3) * (
                get("macros")["quant"] * value
            )
    items = []
    hide = np.zeros(len(pose), bool)
    for key in components(clothes):
        info = get("items/" + key)
        mesh = bundle("items/" + key)
        wh = mesh["weights"].reshape(-1, 3, 1)
        r = mesh["refs"].reshape(-1, 3)
        delta = mesh["offsets"].reshape(-1, 3)
        for k, axis in enumerate("xyz"):
            a, b, normal = info["scale"][axis]
            deltaScale = abs(pose[a, k] - pose[b, k]) / normal
            if not k:
                adjust = delta.copy()
            adjust[:, k] *= deltaScale
        fitted = (pose[r] * wh).sum(1) + adjust
        ws = (weights[r] * wh).sum(1)
        if info["kind"] in ["hair", "beard", "eyebrows", "eyes", "eyebrow"]:
            ws[:] = 0
            ws[:, 2] = 1
        items.append((info["texture"], mesh, fitted, ws))
        hide[mesh["delete"]] = True
    items.insert(0, (skin(sex, kind), base, pose, weights))

    ground = min(points[:, 1].min() for _, _, points, _ in items)
    factor = 1.8 / (pose[:13380, 1].max() - ground)

    def adapt(p):
        return (p - [0, ground, 0]) * [factor, factor, -factor]

    pivots = np.array(
        [
            adapt(pose[rig["joints"][rig["bones"][key]["head"]]].mean(axis=0))
            for key in links
        ]
    )
    results = []
    native = []
    bind = adapt(pose)
    for part, (layer, mesh, points, ws) in enumerate(items):
        # Keep the UV seam while sharing normals over the source topology.
        faces = mesh["indices"].reshape(-1, 3)
        src = mesh["source"]
        if not part:
            faces = faces[~hide[src[faces]].any(axis=1)]
        raw = src[faces]
        pts = adapt(points)
        n = np.zeros_like(pts)
        a, b, c = pts[raw].transpose((1, 0, 2))
        normals = np.cross(c - a, b - a)
        for k in range(3):
            np.add.at(n, raw[:, k], normals)
        n /= np.maximum(1e-10, np.linalg.norm(n, axis=1, keepdims=True))
        used, indices = np.unique(faces[:, ::-1].reshape(-1), return_inverse=True)
        source_id = src[used]
        uv = mesh["uv"].reshape(-1, 2)[used].copy()
        uv[:, 1] = 1 - uv[:, 1]
        w = ws[source_id]
        major = np.argsort(-w, axis=1)[:, :2]
        val = np.take_along_axis(w, major, axis=1)
        f = val[:, 0] / np.maximum(1.0e-6, val.sum(1))
        v = np.zeros(len(used), dtype="3<i2,3i1,4u1,2<u2")
        v["f0"] = np.rint(pts[source_id] * 10000)
        v["f1"] = np.rint(n[source_id] * 126)
        v["f2"][:, 0] = tex.index(layer)
        v["f2"][:, 1:3] = major
        v["f2"][:, 3] = np.rint(np.clip(f, 0, 1) * 255)
        v["f3"] = np.rint(np.clip(uv, 0, 1) * 65535)
        results.append((v, indices))
        if not part:
            skinning = full[source_id]
        elif not np.any(ws[:, :2]) and np.all(ws[:, 2] == 1):
            skinning = np.zeros((len(used), len(bone_names)))
            skinning[:, bone_names.index("head")] = 1.0
        else:
            refs = mesh["refs"].reshape(-1, 3)[source_id]
            skinning = (full[refs] * mesh["weights"].reshape(-1, 3, 1)[source_id]).sum(
                1
            )
        best = np.argsort(-skinning, axis=1)[:, :4]
        native.append(
            (
                pts[source_id],
                n[source_id],
                best,
                np.take_along_axis(skinning, best, axis=1),
                uv,
            )
        )
    faces = []
    verts = []
    offset = 0
    for v, ix in results:
        verts.append(v)
        faces.append(ix + offset)
        offset += len(v)
    vertices = np.concatenate(verts)
    tris = np.concatenate(faces).astype("<u4")
    np.savez(
        "build/" + clothes.split()[0] + ".npz",
        bind=bind,
        indices=tris,
        slots=vertices["f2"][:, 0],
        **{
            k: np.concatenate(v)
            for k, v in zip(
                ("points", "normals", "groups", "weights", "uv"), zip(*native)
            )
        },
    )
    print(clothes, len(vertices), len(tris) // 3, pivots[[3, 5, 6, 8], 1].round(3))
    return (
        pivots.astype("<f4").tobytes()
        + struct.pack("<II", len(vertices), len(tris))
        + vertices.tobytes()
        + tris.tobytes()
    )


(out / "Elenco").write_bytes(b"".join(actor(*a) for a in cast))


def compress(img, quality):
    buf = io.BytesIO()
    img.save(buf, "JPEG", quality=quality, subsampling=0, optimize=True)
    return struct.pack("<I", buf.tell()) + buf.getvalue()


def textures(paths, size):
    data = struct.pack("<II", size, len(paths))
    for f in paths:
        image = (
            Image.open(f).convert("RGBA").resize((size, size), Image.Resampling.LANCZOS)
        )
        alpha = image.getchannel("A")
        data += compress(image.convert("RGB"), 87)
        data += (
            compress(alpha, 90)
            if alpha.getextrema()[0] != 255
            else struct.pack("<I", 0)
        )
    return data


for suffix, csize, ssize in [("-web", 384, 512), ("", 768, 1024)]:
    (out / ("Tecidos" + suffix)).write_bytes(
        textures(layers, csize) + textures([surface(m) for m in maps], ssize)
    )
(root / "materials.json").write_text(json.dumps(tex))
(root / "origins.sha256").write_text(
    "".join(
        hashlib.sha256(p.read_bytes()).hexdigest()
        + "  "
        + str(p.relative_to(root))
        + "\n"
        for p in sorted(root.rglob("*"))
        if p.is_file() and p.name not in ("materials.json", "origins.sha256")
    )
)

# Unreal imports loose sources in the commandlet. Keep the full-size masks.
directory = Path("unreal/Art/Mare")
directory.mkdir(exist_ok=True)
for i, file in enumerate(layers):
    im = Image.open(file)
    im.thumbnail((1024, 1024), Image.Resampling.LANCZOS)
    im.convert("RGBA").save(directory / f"L{i:02d}_D.png", optimize=True)
for i, m in enumerate(maps):
    name = ["Road", "Plaster", "Cement", "Wood", "Pavers"][i // 3]
    suffix = ["D", "N", "M"][i % 3]
    img = Image.open(surface(m)).convert("RGB")
    if suffix == "N":  # OpenGL to Unreal's tangent convention
        r, g, b = img.split()
        img = Image.merge("RGB", (r, g.point(lambda v: 255 - v), b))
    if i == 2:
        img = Image.merge(
            "RGB",
            (
                Image.new("L", img.size, 255),
                img.getchannel("G"),
                Image.new("L", img.size, 0),
            ),
        )
    img.save(directory / (name + "_" + suffix + ".png"), optimize=True)
