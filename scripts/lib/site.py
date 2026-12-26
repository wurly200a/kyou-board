"""紹介とガイドのサイトを組み立てる(scripts/tasks/site.sh から使う)。

  site.py list                pandoc で変換するページを「Markdown<TAB>断片の名前」で出す
  site.py build <src> <out>   断片とトップページ(site/index.html)をひな形に入れ、リンクを直し、使う画像を写し、リンク切れを調べる

ページの場所は docs/ からの相対のまま(README.md だけ index.html)なので、画像への相対パスは書き換えなくてよい。
"""

import html
import posixpath
import re
import shutil
import sys
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import quote, unquote

ROOT = Path(__file__).resolve().parents[2]
REPO = "https://github.com/wurly200a/kyou-board"
URL = "https://wurly200a.github.io/kyou-board/"
OG_IMAGE = "hw/photos/2026-12-26-01-enclosure-notify-evening.jpg"

# docs/ からの Markdown: (メニューでの名前, 検索や SNS に出す説明)
PAGES = {
    "guide/README.md": ("部品と準備", "kyou-board を作るための部品、参考価格、買う店、パソコンの準備。"),
    "guide/assemble.md": ("組み立てる", "ブレッドボードに線と部品を挿す手順と配置図。"),
    "guide/flash-and-try.md": ("書き込んで、試す", "Wi-Fi の設定、ビルド、書き込み、動きの確かめ方。"),
    "guide/enclosure.md": ("筐体に収める", "3D プリントの筐体の印刷と組み立て、置き方。"),
    "manual/README.md": ("使い方", "画面の見方、ボタン、知らせる時刻。"),
}
TOP = "index.html"
TOP_DESCRIPTION = "ゴミの日を、前の晩と当日の朝に画面と LED で知らせる小さなデバイス。はんだ付けなしで作れます。"


def out_name(md: str) -> str:
    return re.sub(r"\.md$", ".html", re.sub(r"README\.md$", "index.html", md))


def rel(target: str, page: str) -> str:
    return posixpath.relpath(target, posixpath.dirname(page) or ".")


def fix_links(body: str, page: str) -> str:
    """サイトにあるページへは .html、サイトにないファイルへは GitHub のページへ向ける"""

    def one(m: re.Match) -> str:
        url = html.unescape(m[1])
        if re.match(r"[a-z]+:|#", url):
            return m[0]
        path, _, anchor = url.partition("#")
        frag = f"#{anchor}" if anchor else ""
        doc = posixpath.normpath(posixpath.join(posixpath.dirname(page), unquote(path)))
        if doc in PAGES:
            new = quote(rel(out_name(doc), page)) + frag
        elif re.search(r"\.(png|jpe?g|svg)$", doc) and not doc.startswith(".."):
            return m[0]
        else:
            file = posixpath.normpath(posixpath.join("docs", doc))
            if not (ROOT / file).exists():
                raise SystemExit(f"ERROR: {page}: リンク先のファイルがない: {url}")
            kind = "tree" if (ROOT / file).is_dir() else "blob"
            new = f"{REPO}/{kind}/main/{quote(file)}{frag}"
        return f'href="{html.escape(new)}"'

    return re.sub(r'href="([^"]*)"', one, body)


def dress(body: str) -> str:
    """表だけを横に動かせるように包む。画像は、押すと元の大きさで開くようにし、見えるところまで来てから読む"""
    body = re.sub(r"<!--.*?-->", "", body, flags=re.S)
    body = body.replace("<table>", '<div class="table" tabindex="0" role="region" aria-label="表"><table>')
    body = body.replace("</table>", "</table></div>")
    body = re.sub(r'(<a [^>]*>\s*)?(<img [^>]*?src="([^"]+)"[^>]*>)', lambda m: m[0] if m[1] else f'<a href="{m[3]}">{m[2]}</a>', body)
    return body.replace("<img ", '<img loading="lazy" ')


def text(fragment: str) -> str:
    return re.sub(r"<[^>]+>", "", fragment).strip()


def menu(page: str) -> str:
    guide = page.startswith("guide/")
    items = [(TOP, "紹介", page == TOP), ("guide/index.html", "作り方", guide), ("manual/index.html", "使い方", page.startswith("manual/"))]
    links = [f'<a href="{rel(t, page)}"{" aria-current=page" if now else ""}>{n}</a>' for t, n, now in items]
    return "\n".join(links + [f'<a href="{REPO}">GitHub</a>'])


def steps(page: str) -> str:
    if not page.startswith("guide/"):
        return ""
    lis = []
    for md, (name, _) in PAGES.items():
        if md.startswith("guide/"):
            now = ' aria-current="page"' if out_name(md) == page else ""
            lis.append(f'<li><a href="{rel(out_name(md), page)}"{now}>{name}</a></li>')
    return f'<nav class="steps" aria-label="作り方の順番"><ol>{"".join(lis)}</ol></nav>'


def contents(body: str) -> str:
    heads = re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', body, flags=re.S)
    if len(heads) < 3:
        return ""
    lis = "".join(f'<li><a href="#{i}">{text(t)}</a></li>' for i, t in heads)
    return f'<details class="contents"><summary>このページの目次</summary><ul>{lis}</ul></details>'


def cost() -> dict[str, str]:
    """トップページの費用は、ガイドの「部品」から読む(2 か所に書かない)"""
    s = (ROOT / "docs/guide/README.md").read_text(encoding="utf-8")
    m = re.search(r"送料を入れて(約 [\d,]+ 円)です\*\*\((\d{4}-\d\d-\d\d) の参考価格\)", s)
    if not m:
        raise SystemExit("ERROR: docs/guide/README.md から合計の目安を読めない")
    return {"cost": m[1], "cost_date": m[2]}


def render(page: str, title: str, description: str, body: str, kind: str) -> str:
    values = {
        "title": html.escape(title), "description": html.escape(description), "kind": kind, "body": body,
        "url": URL + re.sub(r"index\.html$", "", page), "og_image": URL + OG_IMAGE,
        "root": rel(".", page), "menu": menu(page), "steps": steps(page), "repo": REPO,
    }
    template = (ROOT / "site/template.html").read_text(encoding="utf-8")
    return re.sub(r"\{\{(\w+)\}\}", lambda m: values[m[1]], template)


class Refs(HTMLParser):
    def __init__(self, source: str):
        super().__init__()
        self.ids: set[str] = set()
        self.refs: list[str] = []
        self.feed(source)

    def handle_starttag(self, tag, attrs):
        for k, v in attrs:
            if k == "id":
                self.ids.add(v)
            elif k in ("href", "src") and v and not re.match(r"[a-z]+:", v):
                self.refs.append(v)


def build(src: Path, out: Path) -> int:
    pages = {}
    for md, (name, description) in PAGES.items():
        page = out_name(md)
        body = fix_links((src / (md.replace("/", "_") + ".html")).read_text(encoding="utf-8"), page)
        head = re.search(r"<h1[^>]*>(.*?)</h1>", body, flags=re.S)
        body = dress(body).replace("</h1>", "</h1>" + contents(body), 1)
        pages[page] = render(page, f"{text(head[1]) if head else name} | kyou-board", description, body, "page")
    top = (ROOT / "site/index.html").read_text(encoding="utf-8")
    top = re.sub(r"\{\{(\w+)\}\}", lambda m: cost()[m[1]], top)
    pages[TOP] = render(TOP, "kyou-board(今日ボード)", TOP_DESCRIPTION, fix_links(top, TOP), "top")

    for page, source in pages.items():
        (out / page).parent.mkdir(parents=True, exist_ok=True)
        (out / page).write_text(source, encoding="utf-8")
    for name in ("style.css", "favicon.svg"):
        shutil.copyfile(ROOT / "site" / name, out / name)

    # ページが使う画像だけを docs/ から写し、サイトの中のリンクと見出しを確かめる
    parsed = {page: Refs(source) for page, source in pages.items()}
    errors, images = [], {OG_IMAGE}
    for page, p in parsed.items():
        for ref in p.refs:
            path, _, anchor = ref.partition("#")
            target = posixpath.normpath(posixpath.join(posixpath.dirname(page), unquote(path))) if path else page
            if target == "." or path.endswith("/"):
                target = posixpath.normpath(posixpath.join(target, "index.html"))
            if target in parsed:
                if anchor and unquote(anchor) not in parsed[target].ids:
                    errors.append(f"{page}: 見出しがない: {ref}")
            elif re.search(r"\.(png|jpe?g|svg)$", target) and (ROOT / "docs" / target).is_file():
                images.add(target)
            elif not (out / target).is_file():
                errors.append(f"{page}: リンク先がない: {ref}")
    for image in sorted(images):
        (out / image).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / "docs" / image, out / image)
    for e in errors:
        print(f"ERROR: {e}")
    size = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
    refs = sum(len(p.refs) for p in parsed.values())
    print(f"site: {len(pages)} pages, {len(images)} images, {refs} links, {size / 1e6:.1f} MB, {len(errors)} error(s) -> {out}")
    return 1 if errors else 0


if __name__ == "__main__":
    if sys.argv[1:] == ["list"]:
        for md in PAGES:
            print(f"docs/{md}\t{md.replace('/', '_')}.html")
    elif len(sys.argv) == 4 and sys.argv[1] == "build":
        sys.exit(build(Path(sys.argv[2]), Path(sys.argv[3])))
    else:
        sys.exit(__doc__)
