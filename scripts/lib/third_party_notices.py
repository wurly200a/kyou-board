"""ファームウェアに入る第三者のライセンス表示を作る(scripts/run.sh notices。ビルダーの中で動かす)。

  third_party_notices.py <表の toml> <出力> <.map>...

リンカの .map の「Archive member included」の節から、実際にリンクされたアーカイブ(*.a)を拾い、表と突き合わせる。
表にないアーカイブ、見つからないライセンス文があれば、出力を作らずに失敗する。
"""
import glob, os, pathlib, re, sys, tomllib

table, out, maps = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), sys.argv[3:]
spec = tomllib.loads(table.read_text())
errors = []

linked = {}
for m in maps:
    text = pathlib.Path(m).read_text(errors="replace")
    head = "Archive member included"
    section = text[text.index(head):text.index("Memory Configuration")] if head in text else ""
    found = re.findall(r"^(\S+\.a)\(", section, re.M)
    if not found:
        errors.append(f"{m}: リンクされたアーカイブが読めない(.map の形が変わった?)")
    for path in found:
        linked.setdefault(path.rsplit("/", 1)[-1], m)

known = set(spec["own"])
for c in spec["component"]:
    known |= set(c.get("archives", []))
for a in sorted(set(linked) - known):
    errors.append(f"{a}: {table} にない({linked[a]})。どの部品か調べ、ライセンス文と一緒に足す")
for a in sorted(known - set(linked)):
    print(f"note: {a}: 表にあるが、今のビルドではリンクされていない")


def locate(f):
    if f.startswith("idf:"):
        return pathlib.Path(os.environ["IDF_PATH"], f[4:])
    if f.startswith("toolchain:"):
        hit = glob.glob(f"/opt/espressif/tools/xtensa-esp-elf/*/xtensa-esp-elf/share/licenses/{f[10:]}")
        return pathlib.Path(hit[0]) if len(hit) == 1 else pathlib.Path(f)
    return pathlib.Path(f)


rule = "=" * 78
used = [c for c in spec["component"] if c.get("always") or set(c.get("archives", [])) & set(linked)]
parts = ["kyou-board firmware: third-party notices\n\n"
         "The kyou-board sources are MIT-0. The firmware binaries also contain the software below,\n"
         "each under its own license. Version numbers: see src/firmware/dependencies.lock in the repository.\n"]
parts += [f"- {c['name']}: {c['license']}" for c in used]
for c in used:
    parts.append(f"\n{rule}\n{c['name']}\nLicense: {c['license']}\n{rule}")
    for f in c["files"]:
        p = locate(f)
        if not p.is_file():
            errors.append(f"{c['name']}: ライセンス文がない: {f}")
            continue
        parts.append(f"\n--- {f.split(':', 1)[-1]}\n\n{p.read_text(errors='replace').rstrip()}")

if errors:
    out.unlink(missing_ok=True)
    print("\n".join("ERROR " + e for e in errors))
    sys.exit(1)
out.write_text("\n".join(parts) + "\n")
print(f"notices: {out}: {len(used)} components, {len(linked)} linked archives, {out.stat().st_size} bytes")
