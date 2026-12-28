# QEMU で 1 つの場面を動かし、行ごとに経過秒を付けて出す(phase11c Step 0)。使い方は scripts/tasks/probe-hang.sh
import os, shutil, socket, subprocess, sys, threading, time
name, image = sys.argv[1], sys.argv[2]
img = "/tmp/flash.bin"; shutil.copy(image, img)
T0 = time.monotonic()
lines = []
def say(s): print(f"[{time.monotonic() - T0:6.1f}] {s}", flush=True)
def server(*a): return subprocess.Popen([sys.executable, "-I", *a], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
def sntp(): say("scenario: sntp up"); return server("scripts/lib/sntp_server.py", "123", "1797418800")
def mock(): say("scenario: go-han mock up"); return server("scripts/lib/gohan_mock.py", "8080", "/tmp/state")
def stop(p, what): p.kill(); p.wait(); say(f"scenario: {what} down")
def wait_for(text, limit, count=1):
    end = time.monotonic() + limit
    while time.monotonic() < end:
        if sum(text in l for l in lines) >= count: return True
        time.sleep(0.1)
    say(f"scenario: TIMEOUT waiting for {text!r} x{count}"); return False
def monitor(cmd):
    s = socket.socket(socket.AF_UNIX); s.connect("/tmp/mon"); time.sleep(0.3); s.sendall(cmd.encode() + b"\n"); time.sleep(0.3); s.close(); say("scenario: monitor " + cmd)
procs = []
if name != "recover": procs += [sntp(), mock()]
time.sleep(1)
def boot(*extra):
  return subprocess.Popen(["qemu-system-xtensa", "-machine", "esp32", "-display", "sdl", "-serial", "stdio", "-monitor", "unix:/tmp/mon,server,nowait",
                      "-nic", "user,model=open_eth,id=n0", "-drive", f"file={img},if=mtd,format=raw", *extra],
                     stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=dict(os.environ, SDL_VIDEODRIVER="offscreen"))
q = boot(*(["-no-reboot"] if name == "noreboot" else []))
def reader():
    for raw in q.stdout:
        l = raw.decode("utf-8", "replace").rstrip(); lines.append(l); say(l)
threading.Thread(target=reader, daemon=True).start()
def send(s): say("scenario: send " + s); q.stdin.write(s.encode() + b"\n"); q.stdin.flush()
if name == "recover":
    wait_for("got ip", 20); time.sleep(5)
    procs.append(sntp()); wait_for("time: synced", 60)          # 時刻のサーバが後から戻る
    wait_for("gohan: failed (no connection)", 30)
    m = mock(); wait_for("gohan: fetched", 80)                  # 取り直し(1 分後)を待つ。コマンドは使わない
    stop(m, "go-han mock")
else:
    wait_for("time: synced", 30); wait_for("gohan: fetched", 30)
    if name == "normal":
        time.sleep(35)
    elif name == "link":
        monitor("set_link n0 off"); time.sleep(5); send("gohan fetch"); wait_for("gohan: failed", 60)
        send("btn plus press"); time.sleep(2); send("btn enter press"); wait_for("reminder: done", 5)
        monitor("set_link n0 on"); wait_for("gohan: fetched", 200, 2)
    else:
        if name in ("hang", "noreboot"):
            send("btn plus press"); time.sleep(2); send("btn enter press"); wait_for("reminder: done", 5)
        send({"hang": "hang 1", "spin": "hang 2", "input": "hang 3", "gohan": "hang 4", "restart": "hang 5", "noreboot": "hang 1"}[name])
        if name == "gohan": send("gohan fetch"); time.sleep(45)
        elif name == "noreboot":
            try: q.wait(45); say("scenario: qemu exited by itself")
            except subprocess.TimeoutExpired: say("scenario: qemu still running")
            q.kill(); q.wait(); time.sleep(1); q = boot("-no-reboot")
            threading.Thread(target=reader, daemon=True).start(); wait_for("storage: restored", 15); wait_for("time: synced", 20, 2)
        else: wait_for("probe reset reason", 45, 2); wait_for("time: synced", 20, 2)
time.sleep(1); q.kill()
for p in procs: p.kill()
say("scenario: end")
