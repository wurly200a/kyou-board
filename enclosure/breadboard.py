"""docs/hw/breadboard.toml の穴の名前("c12" など)を、筐体の座標(mm)に直す。

座標は enclosure/parts.toml の先頭のとおり: ブレッドボードの左下の角(下面)が原点、X は右、Y は a 段の向き、Z は上。
"""

from __future__ import annotations

import tomllib
from pathlib import Path

from .spec import ROOT, Spec

BREADBOARD_TOML = ROOT / "docs" / "hw" / "breadboard.toml"
ROWS = "abcdefghijkl"


def load_layout(path: Path = BREADBOARD_TOML) -> dict:
    with open(path, "rb") as f:
        return tomllib.load(f)


def parts_by_ref(layout: dict) -> dict[str, dict]:
    return {p["ref"]: p for p in layout.get("part", [])}


def hole(spec: Spec, name: str) -> tuple[float, float]:
    """穴の中心の (x, y)。電源レール("rail-g:2")は扱わない。"""
    row, col = name[0], int(name[1:])
    if row not in ROWS or not 1 <= col <= 30:
        raise ValueError(f"穴の名前が違う: {name}")
    pitch = spec["breadboard.pitch"]
    i = ROWS.index(row)
    steps = i if i < 6 else i - 1 + spec["breadboard.channel"]  # g 段は f 段から channel ピッチ下
    _, depth, _ = spec["breadboard.size"]
    x = spec["breadboard.col1_x"] + (col - 1) * pitch
    y = depth - spec["breadboard.row_a_from_top"] - steps * pitch
    return x, y


def pin_holes(part: dict) -> list[str]:
    """部品の足の穴の名前をすべて(pins の値は 1 つか、リスト)。"""
    out: list[str] = []
    for v in part.get("pins", {}).values():
        out += v if isinstance(v, list) else [v]
    return out
