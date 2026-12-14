"""Summarize actual viewport intervals from -OrlaCapture, never substitute Blender frames."""

import csv, json, math, statistics, struct, sys
from pathlib import Path


def timings(values):
    if not values or not all(math.isfinite(v) and v > 0 for v in values):
        raise ValueError("Missing or nonpositive frame intervals")
    slow = sorted(values, reverse=True)[: math.ceil(len(values) / 100)]
    return {
        "samples": len(values),
        "mean_ms": statistics.fmean(values),
        "fps": 1000 / statistics.fmean(values),
        "min_fps": 1000 / max(values),
        "slowest_one_percent_fps": 1000 / statistics.fmean(slow),
    }


def report(folder):
    with (folder / "frames.csv").open(encoding="utf-8-sig", newline="") as file:
        rows = list(csv.DictReader(file))
    out = {}
    labels = [
        "start",
        "uno",
        "showroom",
        "ocean",
        "garage",
        "night",
        "cockpit",
        "drive",
    ]
    for index, label in enumerate(labels):
        frames = [r for r in rows if int(r["scene"]) == index]
        if len(frames) < 2:
            raise ValueError("Incomplete route: " + label)
        shot = folder / f"Orla_{index:02}.png"
        with shot.open("rb") as image:
            header = image.read(24)
        if not header.startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError(shot)
        size = struct.unpack(">II", header[16:])
        if any((int(r["width"]), int(r["height"])) != size for r in frames):
            raise ValueError("Viewport size changed in " + label)
        out[label] = dict(
            timings([float(r["frame_ms"]) for r in frames]),
            png=shot.name,
            resolution=size,
            peak_process_ram_mib=max(float(r["ram_mib"]) for r in frames),
            peak_kmh=max(float(r["km_h"]) for r in frames),
            settings={
                k: sorted(set(int(r[k]) for r in frames))
                for k in ["preset", "scale", "limit", "vsync"]
            },
        )
    if out["drive"]["peak_kmh"] < 2:
        raise ValueError("The car did not move")
    return out


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    result = json.dumps(report(folder), indent=2)
    if "--save" in sys.argv[2:]:
        (folder / "relatorio.json").write_text(result + "\n", encoding="utf-8")
    print(result)
