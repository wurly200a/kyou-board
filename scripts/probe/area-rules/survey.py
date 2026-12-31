# 自治体の収集日のデータから、品目のまとまり・可変要素・プリセットとの近さ・例外の中身を測り、CSV に出す(phase13)。約 10 秒
#   python3 scripts/probe/area-rules/survey.py <japan-gomi-data の場所> <出力先>    (データは CC BY 4.0。fit.py を参照)
import csv, itertools, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fit import *  # noqa: F403  書式への当てはめ(B は sys.argv[1] から)
OUT = sys.argv[2]
JA = dict(MO='月', TU='火', WE='水', TH='木', FR='金', SA='土', SU='日')
allow = lambda k: 'last' not in k   # 採用した書式(特定の月 + 期間)

def label(days, ds):
    """1 つのまとまりの出し方の名前と、書いた規則から外れる日"""
    ch = rules_for(days, ds, 1, allow); got = set().union(*(c[2] for c in ch)); ks = [c[1] for c in ch if c[2]]
    if not ks: return '日付', set(), set(ds)
    base = {k.split('+')[0] for k in ks}; sea = any('months' in k for k in ks) or any('period x1' in k for k in ks)
    if base == {'weekly'}: n = f'週{len(ks)}'
    elif base == {'nth'}: n = f'月{round(len(got) / max(1, len({(x.year, x.month) for x in got})))}'
    elif len(base) == 1 and next(iter(base)).startswith('every'): n = f'{next(iter(base))[5:]}週ごと'
    else: n = '混合'
    return n + ('(時期限定)' if sea else ''), got - ds, ds - got

def one(f):
    raw = yaml.load(open(f), Loader=L); days, o = expand(f); p, h, per = f[len(B):].split('/')[:3]
    g = collections.defaultdict(list)
    for c, ds in o.items():
        if ds: g[frozenset(ds)].append(c)
    groups = []; ex = collections.Counter()
    for ds, cs in g.items():
        n, skip, add = label(days, set(ds)); groups.append((n, '+'.join(sorted(cs)), len(ds), len(skip), len(add)))
        left = set(add)
        ny = lambda x: (x.month, x.day) >= (12, 28) or (x.month, x.day) <= (1, 5)
        for x in sorted(skip):
            m = next((y for y in sorted(left, key=lambda y: abs((y - x).days)) if abs((y - x).days) <= 7), None)
            if m: left.discard(m); ex['年末年始の振替' if ny(x) or ny(m) else '振替(7 日以内)'] += 1
            else: ex['年末年始の休み' if ny(x) else 'そのほかの休み'] += 1
        ex['日付だけの品目' if n == '日付' else 'そのほかの追加'] += len(left)
    b = [r for r in raw['rules'] if r['category'] == 'burnable']
    pair = ''.join(JA[d] for d in sorted(b[0]['days'], key=W.index)) if len(b) == 1 and b[0]['pattern'] == 'weekly' else ''
    closed = {str(x['date']) for x in raw.get('overrides', []) if x.get('cancelled')}
    src = raw['metadata']['source']
    return dict(pref=p, handle=h, period=per, course=raw['metadata']['course'], items=len([1 for x in o.values() if x]), groups=groups, ex=ex, burnable=pair,
                closed=sorted(closed), url=src.get('pdf_url') or src.get('source_url') or '')

def write(name, head, rows):
    with open(f'{OUT}/{name}', 'w', newline='', encoding='utf-8') as f: w = csv.writer(f); w.writerow(head); w.writerows(rows)

HOL = {'2026-04-29','2026-05-03','2026-05-04','2026-05-05','2026-05-06','2026-07-20','2026-08-11','2026-09-21','2026-09-22','2026-09-23','2026-10-12','2026-11-03','2026-11-23','2027-01-11','2027-02-11','2027-02-23','2027-03-21','2027-03-22'}
if __name__ == '__main__':
    with mp.Pool(max(1, mp.cpu_count() - 1)) as p: R = p.map(one, sorted(glob.glob(B + '*/*/*/course-*.yaml')), 16)
    town = collections.defaultdict(list)
    for r in R: town[r['handle']].append(r)
    T = len(town); wt = lambda r: 1 / len(town[r['handle']]) / T   # 自治体ごとの重みを同じにする
    write('courses.csv', ['都道府県', '自治体', '期間', 'コース', '品目の数', '同じ日にまとめた数', '出し方', '可燃の曜日', '例外の日数', '出典'],
          [[r['pref'], r['handle'], r['period'], r['course'], r['items'], len(r['groups']), ' / '.join(sorted(x[0] for x in r['groups'])), r['burnable'], sum(r['ex'].values()), r['url']] for r in R])
    write('groups.csv', ['都道府県', '自治体', '期間', 'コース', '同じ日に出す品目', '出し方', '1 期間の回数', '規則から外れる休み', '規則にない追加'], [[r['pref'], r['handle'], r['period'], r['course'], g[1], g[0], *g[2:]] for r in R for g in r['groups']])
    rows = []
    for h, v in sorted(town.items()):
        m = yaml.load(open(glob.glob(f'{B}*/{h}/meta.yaml')[0]), Loader=L); c = set().union(*(r['closed'] for r in v))
        rows.append([v[0]['pref'], h, m.get('name_ja'), ' '.join(sorted({r['period'] for r in v})), len(v), min(r['items'] for r in v), max(r['items'] for r in v), max(len(r['groups']) for r in v),
                     max(sum(r['ex'].values()) for r in v), 'あり' if c & HOL else 'なし', 'あり' if any(d[5:] >= '12-28' or d[5:] <= '01-05' for d in c) else 'なし', (m.get('source') or {}).get('index_url') or (m.get('source') or {}).get('schedule_url') or ''])
    write('municipalities.csv', ['都道府県', 'handle', '自治体名', '期間', 'コース数', '品目の最少', '品目の最多', 'まとまりの最多', '例外の最多', '祝日の日付の休み', '年末年始の休み', '出典'], rows)
    kinds = collections.Counter(); kt = collections.defaultdict(set); ex = collections.Counter()
    for r in R:
        for g in r['groups']: kinds[g[0]] += wt(r) / len(r['groups']); kt[g[0]].add(r['handle'])
        for k, n in r['ex'].items(): ex[k] += n
    write('kinds.csv', ['出し方', '割合(自治体の重みを同じに)', '見つかった自治体'], [[k, round(n, 4), len(kt[k])] for k, n in kinds.most_common()])
    write('exceptions.csv', ['例外の中身', '件数', '割合'], [[k, n, round(n / sum(ex.values()), 4)] for k, n in ex.most_common()])
    pairs = collections.Counter(r['burnable'] for r in R); write('burnable_weekdays.csv', ['曜日', 'コース数'], pairs.most_common())
    st = sorted(len(r['groups']) for r in R); it = sorted(r['items'] for r in R)
    print(f"courses {len(R)} municipalities {T}; items median {it[len(it)//2]}, groups median {st[len(st)//2]}, groups mean by town {sum(wt(r)*len(r['groups']) for r in R):.2f}")
    print('kinds', [(k, round(n, 3), len(kt[k])) for k, n in kinds.most_common(16)]); print('exceptions', ex.most_common(), sum(ex.values()))
    two = {k: n for k, n in pairs.items() if len(k) == 2}; print('burnable pairs', sorted(two.items(), key=lambda x: -x[1]))
    sh = collections.Counter()
    for r in R: sh[tuple(sorted(g[0].replace('(時期限定)', '') for g in r['groups']))] += wt(r)
    def dist(a, b): a, b = collections.Counter(a), collections.Counter(b); return max((a - b).total(), (b - a).total())
    dm = {(a, b): dist(a, b) for a in sh for b in sh}; cand = [s for s in sh if '日付' not in s and '混合' not in s]; ch = []; pr = []
    for n in range(8):
        ch.append(min((x for x in cand if x not in ch), key=lambda x: sum(w * min(dm[s, y] for y in ch + [x]) for s, w in sh.items())))
        d = {s: min(dm[s, y] for y in ch) for s in sh}; q = [round(sum(w for s, w in sh.items() if d[s] <= t), 3) for t in (0, 1, 2)]
        pr.append([n + 1, ' / '.join(ch[-1]), round(sum(w * d[s] for s, w in sh.items()), 2), *q]); print('preset', *pr[-1])
    write('presets.csv', ['数', '足したプリセット', '直す箇所の平均', '直さず一致', '1 か所まで', '2 か所まで'], pr)
