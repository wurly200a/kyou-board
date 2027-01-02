# 天気予報の取得、画面、雨の知らせを QEMU で確かめる(REQ-017、REQ-021。phase14)。sim-test が、コンテナの中で動かす。
#   python3 -I scripts/lib/sim_weather.py <QEMU のコマンド> <その中のフラッシュイメージ> <地域を保存したイメージ> <go-han も有効なイメージ> <ログの置き場所> <模擬サーバの状態のファイル>
# 取って画面と雨の知らせに出す → Enter で確認 → 失敗しても前の予報を使う → 形が変わった → 再起動のあとも確認したまま、古い予報は出さない → 戻る
# スナップショットの時刻は 2026-12-16 20:00(固定の時刻)。この画面には時計がないので、時間がかかってもずれない
import os, re, socket, subprocess, sys, time

run, original, img, img_both, out, state = sys.argv[1:7]
monitor, log_path = f"{out}/weather-mon.sock", f"{out}/weather-qemu.log"
log = open(log_path, "wb")
since = 0  # 今の起動のログの始まり
def boot(img=img):
    global since
    since = os.path.getsize(log_path)
    return subprocess.Popen(["bash", "-c", f"exec env {run.replace(original, img)} -monitor unix:{monitor},server,nowait"], stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT)
q = boot(img_both)

def fail(why):
    q.kill()
    print(f"sim-weather: FAIL ({why})")
    raise SystemExit(1)

def text(start=None): return open(log_path, "rb").read()[since if start is None else start:].decode(errors="replace")

def wait_for(s, count=1):
    for _ in range(80):
        if text().count(s) >= count: return
        if q.poll() is not None: fail(f"qemu stopped before '{s}'")
        time.sleep(0.5)
    fail(f"no '{s}' x{count}")

def send(s): q.stdin.write(s.encode() + b"\n"); q.stdin.flush()

def serve(s, expect, count=1):  # 模擬サーバの答えを変えて、すぐ取る
    with open(state + "-weather", "w") as f: f.write(s)
    send("weather fetch")
    wait_for(expect, count)

def screen_is(name):
    ppm = f"{out}/weather-{name}.ppm"
    for _ in range(8):
        if os.path.exists(ppm): os.remove(ppm)
        with socket.socket(socket.AF_UNIX) as m:
            m.connect(monitor); m.sendall(f"screendump {ppm}\n".encode())
            for _ in range(20):
                if os.path.exists(ppm) and os.path.getsize(ppm): break
                time.sleep(0.1)
        if subprocess.run(["python3", "-I", "scripts/lib/screen_compare.py", ppm, f"docs/images/screens/{name}.png", f"{out}/weather-{name}.png"],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0: return
        time.sleep(0.5)
    fail(f"screen differs from {name}.png")

FETCHED = "kyou-board weather: fetched in "
# 1 つのタスクが、go-han と天気を順番に取る。go-han の答えは、ほかの確認が同時に変えているので、成功でも失敗でもよい
wait_for("kyou-board features: v1 weather=on meals=on garbage=on")
wait_for("kyou-board gohan: f")
wait_for(FETCHED)
q.kill(); q.wait()
q = boot()
wait_for("kyou-board features: v1 weather=on meals=off garbage=on")
wait_for(FETCHED)
wait_for("kyou-board led: blink")
screen_is("weather-rain")
time.sleep(2)  # 知らせが出てから 1 秒は、Enter を受けない
send("btn enter press"); send("btn enter release")
wait_for("kyou-board weather: confirmed")
wait_for("kyou-board led: off")
screen_is("weather")
serve("down", "kyou-board weather: failed (http 503)")
screen_is("weather")
serve("broken", "kyou-board weather: failed (unreadable, http 200)")
screen_is("weather")
serve("old", FETCHED, 2)
screen_is("weather-failed")
q.kill(); q.wait()
q = boot()
wait_for(FETCHED)
screen_is("weather-failed")
serve("plan", FETCHED, 2)
screen_is("weather")
if "kyou-board led: blink" in text(): fail("the confirmed rain was noticed again after a restart")
q.kill(); q.wait()
if re.search("130010|130000|44132|東京", text(0)): fail("the log shows the area")
stack = min(int(n) for n in re.findall(r"kyou-board stack: free .* gohan ([1-9]\d*)", text(0)))
if stack < 2048: fail(f"fetch stack below the floor (2048): {stack}")
heap = min(int(n) for n in re.findall(r"heap min (\d+)", text(0)))
print(f"sim-weather: PASS (fetched after go-han in one task; rain noticed and confirmed, also after a restart; a failure kept the last forecast; an old one was not shown; no area in the log; fetch stack free {stack}, heap min {heap})")
