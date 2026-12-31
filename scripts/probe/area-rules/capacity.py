# ゴミ出しのルールを 2 年分置けるか(phase13 Step 0)。QEMU を並べて測る。 capacity.py <作業ディレクトリ>
import concurrent.futures, http.client, shutil, subprocess, sys, time
b = sys.argv[1]
# 済み, 取ってきた予定, 画面の設定, ルール(今年度), ルール(来年度), ローカル版の予定(phase16)
CASES = {"rules 3900 x1": "20,300,2000,3900,3900", "rules 3900 x2": "20,300,2000,3900,3900,3900",
         "rules 3000 x2": "20,300,2000,3000,3000,3900", "rules 3000 x2, settings 500": "20,300,500,3000,3000,3900"}
def run(i, name, sizes):
    img, port = f"{b}/sizes{i}.bin", 8130 + i
    shutil.copy(f"{b}/l1/flash.bin", img)
    p = subprocess.Popen(["qemu-system-xtensa", "-machine", "esp32", "-display", "none", "-serial", "null",
        "-nic", f"user,model=open_eth,hostfwd=tcp:127.0.0.1:{port}-:80", "-drive", f"file={img},if=mtd,format=raw"], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL)
    try:
        for _ in range(100):
            try:
                c = http.client.HTTPConnection("127.0.0.1", port, timeout=100); c.request("GET", "/probe/heap"); c.getresponse().read(); break
            except (OSError, http.client.HTTPException): time.sleep(0.3)
        t = time.time(); c = http.client.HTTPConnection("127.0.0.1", port, timeout=100)
        c.request("GET", f"/probe/sizes?rounds=6&sizes={sizes}"); return f"{name} ({sizes}): {c.getresponse().read().decode()} ({time.time() - t:.0f} s)"
    finally: p.kill()
with concurrent.futures.ThreadPoolExecutor() as ex:
    for f in [ex.submit(run, i, *c) for i, c in enumerate(CASES.items())]: print(f.result())
