# − と + の長押しで Wi-Fi の設定を消す操作を QEMU で確かめる(REQ-013。phase12a)。sim-test が、ほかの確認と並べて、コンテナの中で動かす。
#   python3 -I scripts/lib/sim_reset.py <QEMU のコマンド> <その中のフラッシュイメージ> <代わりに使う写し> <ログの置き場所>
# 「済み」にし、途中で離すと消えないこと、5 秒押すと wifi_cfg の領域が丸ごと消えて再起動し、「済み」は残ることを見る
import shutil, subprocess, sys, time

run, original, img, out = sys.argv[1:5]
START, SIZE, MARK = 0x210000, 0x4000, b"mock-secret-value"  # partitions.csv の wifi_cfg
shutil.copy(original, img)
with open(img, "r+b") as f:  # 消えたことが分かるように、領域の中ほどに印を置く
    f.seek(START + 0x2100); f.write(MARK)
log_path = f"{out}/reset-qemu.log"
log = open(log_path, "wb")

def boot():  # 再起動のところで QEMU を終わらせる(-no-reboot。理由は sim_hang.sh と同じ)
    return subprocess.Popen(["bash", "-c", f"exec env {run.replace(original, img)} -no-reboot"], stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT)
q = boot()

def fail(why):
    q.kill()
    print(f"sim-reset: FAIL ({why})")
    raise SystemExit(1)

def text(): return open(log_path, "rb").read().decode(errors="replace")

def wait_for(s):
    for _ in range(80):
        if s in text(): return
        if q.poll() is not None: fail(f"qemu stopped before '{s}'")
        time.sleep(0.5)
    fail(f"no '{s}'")

def send(s): q.stdin.write(f"btn {s}\n".encode()); q.stdin.flush()
def area():
    with open(img, "rb") as f: f.seek(START); return f.read(SIZE)

wait_for("kyou-board led: blink")
time.sleep(2)
send("enter press")
wait_for("kyou-board reminder: done 2026-12-17")
send("minus press"); send("plus press")
wait_for("kyou-board wifi: erasing after a longer hold")
send("plus release"); send("minus release")
wait_for("kyou-board wifi: erase cancelled")
if MARK not in area(): fail("erased although cancelled")
send("minus press"); send("plus press")
wait_for("kyou-board wifi: erased, restarting")
try: q.wait(20)
except subprocess.TimeoutExpired: fail("not restarted")
if area() != b"\xff" * SIZE: fail("something is left in the Wi-Fi area")
q = boot()
wait_for("kyou-board storage: restored done 2026-12-17")
q.kill()
print("sim-reset: PASS (letting go cancels; holding wipes the whole Wi-Fi area and restarts; done survived)")
