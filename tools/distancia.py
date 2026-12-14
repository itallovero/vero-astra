"""Build the two crowd LODs with meshoptimizer 0.2.30a0 and numpy."""

from pathlib import Path
import struct
import meshoptimizer as mo
import numpy as np

directory = Path("assets/packed")
fmt = np.dtype("3<i2,3i1,4u1,2<u2")
with (directory / "Elenco").open("rb") as fp, (directory / "Distancia").open(
    "wb"
) as dst:
    for role in range(7):
        fp.read(15 * 12)
        n, j = struct.unpack("<II", fp.read(8))
        v = np.fromfile(fp, fmt, n)
        ix = np.fromfile(fp, "<u4", j)
        points = np.ascontiguousarray(v["f0"] * 0.0001, dtype="f")
        for target in (3900, 1100):
            data = np.empty_like(ix)
            count = mo.simplify(
                data,
                ix,
                points,
                target_index_count=target * 3,
                target_error=0.15,
                options=mo.SIMPLIFY_PRUNE,
            )
            kept, indices = np.unique(data[:count], return_inverse=True)
            assert count % 3 == 0 and len(kept) > 100
            print(role, target, count // 3, len(kept))
            dst.write(struct.pack("<II", len(kept), count))
            dst.write(v[kept].tobytes())
            dst.write(indices.astype("<u4").tobytes())
    assert not fp.read()
