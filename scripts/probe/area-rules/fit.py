# 自治体の収集日のデータを書式ごとに書き表し、例外の行の数と大きさを比べる(phase13 Step 0)。約 1 分
#   git clone --depth 1 https://github.com/tecolicom/japan-gomi-data <場所>    (CC BY 4.0。2026-12-31 に e1f6001 で測った)
#   python3 scripts/probe/area-rules/fit.py <場所>    (PyYAML が要る)
import multiprocessing as mp, yaml,glob,collections,sys,datetime as dt,calendar,itertools,json,statistics as st
B=sys.argv[1]+'/municipalities/'
L=getattr(yaml,'CSafeLoader',yaml.SafeLoader)
W=['MO','TU','WE','TH','FR','SA','SU']
day=dt.timedelta(1)
def pdate(s): return dt.date.fromisoformat(str(s))
nth=lambda d:(d.day-1)//7+1
last=lambda d:d.day+7>calendar.monthrange(d.year,d.month)[1]
def expand(f):
    d=yaml.load(open(f),Loader=L); a,b=d['metadata']['period'].split('--')
    s=dt.date(int(a[:4]),int(a[5:]),1); y,m=int(b[:4]),int(b[5:]); e=dt.date(y,m,calendar.monthrange(y,m)[1])
    days=[s+day*i for i in range((e-s).days+1)]; out=collections.defaultdict(set); kinds=collections.Counter()
    for r in d['rules']:
        c=r['category']; wd={W.index(x) for x in r.get('days',[])}
        if r['pattern']=='monthly_specific': out[c]|={pdate(x) for x in r['dates']}
        else:
            oc=r.get('occurrences')
            out[c]|={x for x in days if x.weekday() in wd and (r['pattern']=='weekly' or nth(x) in oc)}
        out.setdefault(c,set())
    canc=0
    for o in d.get('overrides',[]):
        x=pdate(o['date']); c=o.get('category')
        if o.get('cancelled'):
            canc+=1
            for k in ([c] if c else list(out)): out[k].discard(x)
        elif c: out[c].add(x)
    unk=set()
    for u in d.get('unknown_periods',[]):
        a,b=pdate(u['from']),pdate(u['to']); unk|={a+day*i for i in range((b-a).days+1)}
    for c in out: out[c]-=unk
    return days,out
EX=19   # "skip 2026-12-31 K\n" 前後
def rules_for(days,ds,ext,allow):
    """曜日ごとに (バイト, 種類, 規則の集合) を選ぶ"""
    chosen=[]; left=set(ds)
    for w in range(7):
        D=sorted(x for x in ds if x.weekday()==w)
        if not D: continue
        al=[x for x in days if x.weekday()==w]
        cand=[(0,'dates',frozenset())]
        cand.append((13,'weekly',frozenset(al)))
        cn=collections.Counter(nth(x) for x in D); tot=collections.Counter(nth(x) for x in al)
        for ns in {frozenset(n for n in cn if cn[n]*2>tot[n]), frozenset(n for n in cn if cn[n]*4>tot[n]), frozenset(cn), frozenset(n for n in cn if cn[n]*2>tot[n] and n<5)}:
            if ns: cand.append((12+2*len(ns),'nth',frozenset(x for x in al if nth(x) in ns)))
        for k in range(2,9):
            for ph in range(k):
                s=frozenset(x for i,x in enumerate(al) if i%k==ph)
                if len(s&set(D))*2>=len(D): cand.append((34,f'every{k}',s))
        if ext:
            cand.append((12,'last',frozenset(x for x in al if last(x))))
            base=list(cand)
            for by,k,s in base:
                if not s: continue
                ms=collections.Counter(x.month for x in s); h=collections.Counter(x.month for x in D if x in s)
                keep={m for m in ms if h[m]*2>=ms[m]}
                if keep and len(keep)<len(ms): cand.append((by+4+3*len(keep),k+'+months',frozenset(x for x in s if x.month in keep)))
            # 期間で区切った n 週ごと(休みで週がずれる)
            for k in range(1,9):
                segs=[];cur=[D[0]]
                for x in D[1:]:
                    if (x-cur[-1]).days==7*k: cur.append(x)
                    else: segs.append(cur);cur=[x]
                segs.append(cur); good=[s for s in segs if len(s)>=4]
                if 1<=len(good)<=4 and (len(good)>1 or good[0][0]-days[0]>dt.timedelta(7*k) or days[-1]-good[0][-1]>dt.timedelta(7*k)):
                    cand.append(((58 if k>1 else 38)*len(good),f'{"weekly" if k==1 else "every"+str(k)}+period x{len(good)}',frozenset(itertools.chain(*good))))
        cand=[c for c in cand if allow(c[1])]
        best=min(cand,key=lambda c:(c[0]+EX*len(c[2]^set(D)),c[0]))
        chosen.append((best[0],best[1],best[2],len(best[2]^set(D))))
    return chosen

V={'current':(),'+last':('last',),'+months':('months',),'+period':('period',),'months+period':('months','period'),'all':('last','months','period')}
def one(f):
    days,o=expand(f); r={}
    for name,al in V.items():
        allow=lambda k:all((w not in k) or (w in al) for w in('last','months','period'))
        add=by=0; sk=set()
        for c,ds in o.items():
            if not ds: continue
            by+=45; got=set()
            for b,k,s,_ in rules_for(days,ds,1,allow):
                if s: by+=b; got|=s
            for x in got-ds: sk.add(x); by+=2
            add+=len(ds-got)
        r[name]=(add+len(sk),by+16*len(sk)+EX*add)
    return f.split('/')[-3],r
if __name__=='__main__':
    files=sorted(glob.glob(B+'*/*/*/course-*.yaml'))
    with mp.Pool(max(1,mp.cpu_count()-1)) as p: res=p.map(one,files,16)
    print('courses',len(res),'municipalities',len({h for h,_ in res}))
    for n in V:
        e=sorted(r[n][0] for _,r in res); m=collections.defaultdict(int)
        for h,r in res: m[h]=max(m[h],r[n][0])
        print(f"{n:14} exceptions: median {e[len(e)//2]} 90% {e[int(len(e)*.9)]} 99% {e[int(len(e)*.99)]} max {e[-1]} | bytes max {max(r[n][1] for _,r in res)} | worst course <=10: {sum(v<=10 for v in m.values())} <=20: {sum(v<=20 for v in m.values())} <=40: {sum(v<=40 for v in m.values())} of {len(m)}")
