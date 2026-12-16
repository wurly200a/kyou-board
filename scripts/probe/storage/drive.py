"""QEMU を同じフラッシュイメージで起動し直す: drive.py <イメージ> <base|nvs|littlefs> <ログの置き場>"""
import os, pathlib, queue, re, subprocess, sys, threading, time

img, kind, out = sys.argv[1], sys.argv[2], pathlib.Path(sys.argv[3])
env = {**os.environ, "SDL_VIDEODRIVER": "offscreen"}


def boot(name, steps, settle=4):
    t0 = time.time()
    p = subprocess.Popen(["qemu-system-xtensa", "-machine", "esp32", "-display", "sdl", "-serial", "stdio",
                          "-monitor", "none", "-nic", "user,model=open_eth", "-drive", f"file={img},if=mtd,format=raw"],
                         stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env)
    lines, log, ok = queue.Queue(), [], True
    threading.Thread(target=lambda: [lines.put(x.decode(errors="replace").rstrip()) for x in p.stdout], daemon=True).start()

    def wait(s, sec=30):
        end = time.time() + sec
        while time.time() < end:
            try:
                log.append(lines.get(timeout=0.2))
            except queue.Empty:
                continue
            if s and s in log[-1]:
                return True
        return False

    for send, expect in steps:
        if send:
            p.stdin.write(send.encode() + b"\n"); p.stdin.flush()
        if not wait(expect):
            ok = False; print(f"  MISSING: {expect}"); break
    t1 = time.time() - t0
    if settle:
        wait(None, settle)
    p.kill(); p.wait()
    (out / f"{kind}-{name}.log").write_text("\n".join(log) + "\n")
    print(f"[{kind}] {name}: {'ok' if ok else 'NG'} ({t1:.1f} s)")
    for x in log:
        if re.search(r"PROBE|reminder:|led:|panic|abort|Guru|overflow|rst:|nvs|littlefs", x):
            print("   ", x)
    return ok


SYNC = (None, "kyou-board time: synced ")
BLINK, OFF = "kyou-board led: blink", "kyou-board led: off"
if kind == "base":
    boot("stack", [SYNC, (None, BLINK), ("btn press", OFF), ("btn2 press", BLINK), ("x" * 100, "unknown")], 6)
    sys.exit()
# 保存のログが出た直後に切る(settle=0)
boot("1-done", [SYNC, (None, BLINK), ("btn press", "PROBE saved [2026-12-17] ok=1")], 0)
boot("2-restored", [(None, "PROBE restored [2026-12-17]"), SYNC])
boot("3-undo", [SYNC, ("btn2 press", "PROBE saved [] ok=1"), (None, BLINK)])
boot("4-after-undo", [(None, "PROBE restored []"), SYNC, (None, BLINK)])
off, size = (0x9000, 0x6000) if kind == "nvs" else (0x210000, 0x10000)
for name, data in (("5-random", os.urandom(size)), ("6-zero", bytes(size))):
    with open(img, "r+b") as f:
        f.seek(off); f.write(data)
    boot(name, [(None, "PROBE init"), SYNC, (None, BLINK), ("btn press", "PROBE saved")], 2)
