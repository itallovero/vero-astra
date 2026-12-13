import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from atelier import *
import automotive

automotive.uno()
automotive.gt()
import cast

cast.actor()
import coast

coast.build()
coast.scratch()
import surfaces

surfaces.generate()
(OUT / "orla.json").write_text(
    json.dumps(dict(materials=materials, meshes=meshes, layout=layout), indent=1)
)
