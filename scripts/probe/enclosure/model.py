"""phase10 Step 0 の測定用: 仮の筐体(箱をくりぬき、窓と穴を開ける)を STEP・STL・SVG に書き出す。"""
import hashlib, sys, time
from pathlib import Path
from build123d import *

out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
t = time.perf_counter()
# 仮の寸法: ブレッドボード 83 x 52 x 9(公式)に余裕と壁を足す
W, D, H, wall = 83 + 2 * 2.5, 52 + 2 * 2.5, 30, 2.0
with BuildPart() as p:
    Box(W, D, H)
    offset(amount=-wall, openings=p.faces().sort_by(Axis.Z)[0])
    with Locations((-20, -5, H / 2)):
        Box(27, 15, 10, mode=Mode.SUBTRACT)            # OLED の窓
    with Locations((-30, 15, H / 2), (-22, 15, H / 2)):
        Cylinder(2.5, 10, mode=Mode.SUBTRACT)          # 押し棒の穴
    with Locations((W / 2, 0, -H / 2 + 8)):
        Box(10, 12, 8, mode=Mode.SUBTRACT)             # USB の口
part = p.part
build = time.perf_counter() - t
export_step(part, str(out / "case.step"))
export_stl(part, str(out / "case.stl"))
view = part.project_to_viewport((150, -150, 120), viewport_up=(0, 0, 1))
vis, hid = view
svg = ExportSVG(unit=Unit.MM, line_weight=0.3)
svg.add_layer("visible"); svg.add_layer("hidden", line_color=(160, 160, 160), line_type=LineType.ISO_DOT)
svg.add_shape(vis, layer="visible"); svg.add_shape(hid, layer="hidden")
svg.write(str(out / "case-iso.svg"))
bb = part.bounding_box()
print(f"model: build {build:.2f}s, total {time.perf_counter() - t:.2f}s, volume {part.volume:.1f} mm3, bbox {bb.size.X:.1f} x {bb.size.Y:.1f} x {bb.size.Z:.1f}")
for f in sorted(out.iterdir()):
    print(f"  {f.name}: {f.stat().st_size} bytes sha256 {hashlib.sha256(f.read_bytes()).hexdigest()[:16]}")
