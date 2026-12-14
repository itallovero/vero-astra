"""Fast data checks. Does not pretend to run the Unreal Editor."""

import math, ast, hashlib, json, struct, wave, sys, subprocess
from pathlib import Path

base = Path(__file__).resolve().parents[1]
art = base / "Art"
data = json.loads((art / "orla.json").read_text())
project = json.loads((base / "VeroCity.uproject").read_text())
assert project["EngineAssociation"] == "5.9"
assert set(p["Name"] for p in project["Plugins"] if p["Enabled"]) == {
    "Water",
    "PythonScriptPlugin",
    "EditorScriptingUtilities",
}
for folder in ["Tools", "Tests", "Content/Python"]:
    for py in (base / folder).glob("*.py"):
        ast.parse(py.read_text(encoding="utf-8"), feature_version=(3, 11))
subprocess.run(
    [sys.executable, "-X", "utf8", str(base / "Tools/catalog.py"), "--check"],
    check=True,
)
for entry in (base.parent / "docs/v3/ARTE.sha256").read_text().splitlines():
    expected, filename = entry.split("  ")
    file = base.parent / filename
    assert (
        file.parent == art and hashlib.sha256(file.read_bytes()).hexdigest() == expected
    ), filename
for model in ("Uno", "GT"):
    for part in ("", "DoorL", "DoorR", "Wheel", "Steer"):
        assert model + part in data["meshes"]
assert data["meshes"]["Viajante"]["bones"] == 163
assert 380 < data["meshes"]["Uno"]["bounds_cm"][0] < 400
assert 420 < data["meshes"]["GT"]["bounds_cm"][0] < 460
assert len(list(art.glob("*.fbx"))) == len(data["meshes"])
for name, entry in data["meshes"].items():
    blob = (art / (name + ".fbx")).read_bytes()
    assert blob[:18] == b"Kaydara FBX Binary"
    assert hashlib.sha256(blob).hexdigest() == entry["sha256"], name
    assert all(slot in data["materials"] for slot in entry["slots"])
for material in data["materials"].values():
    if material["tile"]:
        for texture in ["N", "M"]:
            png = (art / (material["tile"] + "_" + texture + ".png")).read_bytes()
            assert struct.unpack(">II", png[16:24]) == (512, 512)
with wave.open(str(art / "Motor.wav")) as audio:
    assert (
        audio.getframerate() == 44100
        and audio.getnframes() == 88200
        and audio.getnchannels() == 1
    )
for name, x, y, z, yaw, s in data["layout"]:
    assert s > 0 and name in data["meshes"]
for target in ["Loja", "Oficina", "Avenida", "Coqueiro", "Banco", "Poste"]:
    assert any(row[0] == target for row in data["layout"])
assert sum(n[0] == "Avenida" for n in data["layout"]) == 17
print(
    "OK",
    len(data["meshes"]),
    "FBX,",
    len(data["materials"]),
    "materials,",
    len(data["layout"]),
    "placements, audio, PNG, UE descriptor, Python AST, shared tunings",
)

# Statistics use unit inputs with known answers. No simulated benchmark files.
sys.path.insert(0, str(base / "Tools"))
from report import timings

assert timings([10.0] * 98 + [20.0, 40.0])["slowest_one_percent_fps"] == 25.0
assert timings([10.0, 30.0])["fps"] == 50.0
for invalid in ([], [-1], [0], [float("nan")]):
    try:
        timings(invalid)
    except ValueError:
        continue
    raise AssertionError("Invalid sample accepted")
print("OK interval calculations")

extra = art / "Mare"
bundle = json.loads((extra / "mare.json").read_text())
assert set(bundle["meshes"]) == {"Morador" + str(i) for i in range(7)}
for name, entry in bundle["meshes"].items():
    assert (
        hashlib.sha256((extra / (name + ".fbx")).read_bytes()).hexdigest()
        == entry["sha256"]
    )
    assert entry["bones"] == 163 and entry["triangles"] > 25000
    assert all(key + "_D.png" in bundle["textures"] for key in entry["slots"])
for name, digest in bundle["textures"].items():
    assert hashlib.sha256((extra / name).read_bytes()).hexdigest() == digest
assert len(bundle["textures"]) == 41
print("PASS 7 new FBX, 41 textures")

port = json.loads((extra / "porto.json").read_text())
assert (
    set(port["meshes"])
    == {i[0] for i in port["layout"]}
    == {"Coco", "Gelo", "Trapiche"}
)
for name, entry in port["meshes"].items():
    assert (
        hashlib.sha256((extra / (name + ".fbx")).read_bytes()).hexdigest()
        == entry["sha256"]
    )
    assert set(entry["slots"]) <= data["materials"].keys()
total = len(port["meshes"]) + len(bundle["meshes"]) + len(data["meshes"])

sol = json.loads((art / "Sol/sol.json").read_text())
from win64 import index_assets

models = index_assets()
assert len(models) == total + len(sol["meshes"]) == 40
assert not set(sol["materials"]) & set(data["materials"])
assert set(sol["meshes"]) == {m.stem for m in (art / "Sol").glob("*.fbx")}
for name, entry in sol["meshes"].items():
    f = art / "Sol" / (name + ".fbx")
    assert hashlib.sha256(f.read_bytes()).hexdigest() == entry["sha256"], name
    assert set(entry["slots"]) <= (sol["materials"].keys() | data["materials"].keys())
for name, x, y, z, yaw, scale in sol["layout"]:
    assert (
        name in models
        and scale > 0
        and all(math.isfinite(v) for v in (x, y, z, yaw, scale))
    )
assert set(sol["meshes"]) <= {row[0] for row in sol["layout"]}
assert sum(row[0] == "Calcada" for row in sol["layout"]) == 17
(wheel,) = [row[1:4] for row in sol["layout"] if row[0] == "Roda"]
cabins = [row[1:4] for row in sol["layout"] if row[0] == "Cabine"]
assert wheel == [2000, 5100, 1335] and len(cabins) == 16
for i, point in enumerate(cabins):
    assert point[0] == wheel[0]
    assert abs(math.dist(point, wheel) - 1060.0) < 0.01
    assert abs(math.dist(point, cabins[i - 1]) - 2120 * math.sin(math.pi / 16)) < 0.01
    for j, other in enumerate(cabins):
        if i != j:
            assert math.dist(point, other) > 400
assert wheel[2] - 1060 - 218 > 36
print(
    "OK",
    len(models),
    "FBX,",
    sum(m["triangles"] for m in models.values()),
    "triangles, circuit and wheel",
)
