# 天気の取得元を比べる(phase14 Step 0)。気象庁の予報 JSON(58 の予報区)と Open-Meteo(13 都市)を取り、大きさと降水確率を並べる。
# 手で 1 回だけ動かす(CI では動かさない)。 python3 survey.py <出力先のディレクトリ>
import json,sys,os,time,urllib.request
from concurrent.futures import ThreadPoolExecutor as T
D=sys.argv[1]
def get(u,f):
    t=time.time()
    try:
        b=urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'weather-probe'}),timeout=20).read(); open(f,'wb').write(b); return len(b),round(time.time()-t,2)
    except Exception as e: return str(e)[:40],0
os.makedirs(D+'/jma',exist_ok=True); os.makedirs(D+'/om',exist_ok=True)
get('https://www.jma.go.jp/bosai/common/const/area.json',D+'/jma_area.json')
a=json.load(open(D+'/jma_area.json'))
def j(o): time.sleep(.2); return o,get(f'https://www.jma.go.jp/bosai/forecast/data/forecast/{o}.json',f'{D}/jma/{o}.json')
with T(3) as p: r=list(p.map(j,a['offices']))
ok=[x for x in r if isinstance(x[1][0],int)]; print('jma ok',len(ok),'size max',max(x[1][0] for x in ok),'min',min(x[1][0] for x in ok),'fail',[x for x in r if x not in ok])
C={'sapporo':('016000','石狩地方',43.06,141.35),'akita':('050000','沿岸',39.72,140.10),'sendai':('040000','東部',38.27,140.87),'niigata':('150000','下越',37.90,139.02),'kanazawa':('170000','加賀',36.56,136.65),'tokyo':('130000','東京地方',35.68,139.77),'nagoya':('230000','西部',35.18,136.91),'osaka':('270000','大阪府',34.69,135.50),'matsue':('320000','東部',35.47,133.05),'hiroshima':('340000','南部',34.39,132.46),'fukuoka':('400000','福岡地方',33.59,130.40),'kagoshima':('460100','薩摩地方',31.60,130.56),'naha':('471000','本島中南部',26.21,127.68)}
def o(k): c=C[k]; return k,get(f'https://api.open-meteo.com/v1/forecast?latitude={c[2]}&longitude={c[3]}&timezone=Asia%2FTokyo&forecast_days=3&hourly=precipitation_probability,precipitation',f'{D}/om/{k}.json')
with T(3) as p: print(list(p.map(o,C)))
print('feed',get('https://www.data.jma.go.jp/developer/xml/feed/regular.xml',D+'/feed.xml'),get('https://www.data.jma.go.jp/developer/xml/feed/regular_l.xml',D+'/feedl.xml'))
for k,c in C.items():
    d=json.load(open(f'{D}/jma/{c[0]}.json'))[0]['timeSeries'][1]
    ar=next((x for x in d['areas'] if x['area']['name']==c[1]),None)
    if not ar: print(k,'area?',[x['area']['name'] for x in d['areas']]); continue
    h=json.load(open(f'{D}/om/{k}.json'))['hourly']; row=[]
    for t,p in zip(d['timeDefines'],ar['pops']):
        i=h['time'].index(t[:16]); n=6
        row.append(f"{t[8:13]} {p}/{max(h['precipitation_probability'][i:i+n])}%/{sum(h['precipitation'][i:i+n]):.1f}mm")
    print(k,' | '.join(row))
