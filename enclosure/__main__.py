"""python -m enclosure build <出力先>: 部品ごとの STEP・STL を書き、大きさと体積を出す。"""

from __future__ import annotations

import sys
from pathlib import Path

from build123d import export_step, export_stl

from . import model, proxies
from .spec import Spec


def main(argv: list[str]) -> int:
    if len(argv) != 2 or argv[0] != "build":
        print("usage: python -m enclosure build <出力先>", file=sys.stderr)
        return 2
    out = Path(argv[1])
    out.mkdir(parents=True, exist_ok=True)
    spec = Spec.load()
    parts = model.build(spec, proxies.build(spec))
    for name, part in parts.items():
        export_step(part, str(out / f"{name}.step"))
        export_stl(part, str(out / f"{name}.stl"))
        s = part.bounding_box().size
        print(f"enclosure: {name}: {s.X:.1f} x {s.Y:.1f} x {s.Z:.1f} mm, {part.volume / 1000:.1f} cm3 -> {out}/{name}.step, .stl")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
