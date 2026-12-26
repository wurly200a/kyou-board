"""python -m enclosure build <出力先>: 部品ごとの STEP・STL を書き、大きさと体積を出す。
python -m enclosure views [出力先]: 線画の SVG を書く(既定は docs/images/enclosure/)。
python -m enclosure show [--port N]: 部品と中の部品を OCP CAD Viewer(既定はポート 3939)に送る。"""

from __future__ import annotations

import sys
from pathlib import Path

from build123d import export_step, export_stl

from . import model, proxies, scenes, views
from .spec import Spec


USAGE = "usage: python -m enclosure build <出力先> | views [出力先] | show [--port N]"

# OCP CAD Viewer での色(筐体は半透明の灰色、中の部品は線画と同じ系統の色)
COLORS = {"breadboard": "#d8d8d8", "esp32": "#1e8c3c", "oled": "#2850c8", "sw1": "#c81e1e", "sw2": "#c81e1e",
          "boot": "#c81e1e", "en": "#606060",
          "led": "#dc3c96", "resistor": "#8c28a0", "usb_plug": "#303030"}


def show(port: int) -> int:
    import socket

    from ocp_vscode import set_port, show as ocp_show

    # ビューアがなくても ocp_vscode は失敗しないので、先に接続できるかを確かめる
    try:
        socket.create_connection(("127.0.0.1", port), timeout=2).close()
    except OSError:
        print(f"enclosure: no viewer on port {port}. Open OCP CAD Viewer (VS Code: Ctrl+Alt+V) first", file=sys.stderr)
        return 1

    spec = Spec.load()
    contents = proxies.build(spec)
    parts = model.build(spec, contents)
    names = list(parts) + list(contents)
    set_port(port)
    ocp_show(*parts.values(), *contents.values(), names=names,
             colors=["#909090"] * len(parts) + [COLORS.get(n, "#000000") for n in contents],
             alphas=[0.5] * len(parts) + [1.0] * len(contents))
    print(f"enclosure: sent {', '.join(names)} to port {port}")
    return 0


def main(argv: list[str]) -> int:
    if argv[:1] == ["show"]:
        rest = argv[1:]
        if not rest:
            return show(3939)
        if len(rest) == 2 and rest[0] == "--port" and rest[1].isdigit():
            return show(int(rest[1]))
        print(USAGE, file=sys.stderr)
        return 2
    if argv[:1] == ["views"] and len(argv) <= 2:
        spec = Spec.load()
        out = Path(argv[1]) if len(argv) == 2 else views.IMAGES
        contents = proxies.build(spec)
        parts = model.build(spec, contents)
        for path in [*views.write(parts, out), *scenes.write(spec, parts, contents, out)]:
            print(f"enclosure: {path}")
        return 0
    if len(argv) != 2 or argv[0] != "build":
        print(USAGE, file=sys.stderr)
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
