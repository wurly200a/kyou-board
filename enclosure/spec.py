"""寸法の TOML(enclosure/parts.toml)を読む。値にはすべて出どころ(source)が要る。

`Spec.load()["esp32.pcb_z"]` のように、表の名前と値の名前を点でつないで読む。
"""

from __future__ import annotations

import tomllib
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PARTS_TOML = ROOT / "enclosure" / "parts.toml"
SOURCE_PREFIXES = ("datasheet:", "measured:", "estimate:", "design:")

Value = float | tuple[float, ...]


@dataclass(frozen=True)
class Dim:
    value: Value
    source: str


def parse(data: dict) -> dict[str, Dim]:
    dims: dict[str, Dim] = {}
    for table, entries in data.items():
        if not isinstance(entries, dict):
            raise ValueError(f"{table}: 値は表の中に書く")
        for name, raw in entries.items():
            key = f"{table}.{name}"
            if not isinstance(raw, dict) or "value" not in raw:
                raise ValueError(f"{key}: {{ value = ..., source = ... }} で書く")
            source = str(raw.get("source", ""))
            if not source.startswith(SOURCE_PREFIXES) or source.endswith(":"):
                raise ValueError(f"{key}: source は {SOURCE_PREFIXES} のどれかで始め、中身を書く")
            v = raw["value"]
            dims[key] = Dim(tuple(float(x) for x in v) if isinstance(v, list) else float(v), source)
    return dims


class Spec:
    def __init__(self, dims: dict[str, Dim]):
        self.dims = dims

    @classmethod
    def load(cls, path: Path = PARTS_TOML) -> "Spec":
        with open(path, "rb") as f:
            return cls(parse(tomllib.load(f)))

    def __getitem__(self, key: str) -> Value:
        return self.dims[key].value
