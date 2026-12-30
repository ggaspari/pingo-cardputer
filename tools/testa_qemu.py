"""Roda o firmware no QEMU da Espressif: um roteiro aperta as teclas, e o áudio do S3 é comparado com o do motor de PC.
  tools/compila.sh emu; . ~/esp/esp-idf/export.sh; python tools/testa_qemu.py
Mostra que o programa funciona; não mede a velocidade do chip nem testa tela, teclado e alto-falante."""
import array, binascii, math, os, re, subprocess, sys, tempfile, time, wave
RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
IDF = os.environ.get("IDF_PATH", os.path.expanduser("~/esp/esp-idf"))
FRASES = [("pt-br", 0, "Olá, está 25% mais frio."), ("pt-br", 1, "São 14h30 em Curitiba."),
          ("en", 1, "It is 2:30 p.m. and 25% colder."), None, ("pt-br", 0, "Olá, está 25% mais frio.")]  # None: a cortada
def efuse():
    t = open(IDF + "/tools/idf_py_actions/qemu_ext.py").read()
    m = re.search(r"QemuTarget\(\s*'esp32s3',.*?unhexlify\((.*?)\),", t, re.S)
    return binascii.unhexlify("".join(re.findall(r"'([0-9a-fA-F]+)'", m.group(1))))
def referencia(lingua, voz, texto, tmp):
    c = f"{RAIZ}/third_party/pingo/{lingua}/c"; saida = f"{tmp}/say-{lingua}"
    if not os.path.exists(saida):
        frente = "pt_text.c" if lingua == "pt-br" else "en_text.c"
        subprocess.run(["gcc", "-std=gnu11", "-O3", "-march=native", "-ffast-math", f"-I{c}", f"-I{c}/../common", f"-I{c}/../weights",
                        "-o", saida] + [f"{c}/{f}" for f in ("say.c", "pingo.c", "acoustic.c", "hn.c", "../common/" + frente)] + ["-lm"], check=True)
    subprocess.run([saida, texto, tmp + "/r.wav", str(voz)], check=True, stdout=subprocess.DEVNULL)
    return array.array("h", wave.open(tmp + "/r.wav").readframes(1 << 30))
def main():
    tmp = tempfile.mkdtemp(); img = tmp + "/flash.bin"
    open(img, "wb").write(open(RAIZ + "/build-emu/flash.bin", "rb").read()); open(tmp + "/ef", "wb").write(efuse())
    q = subprocess.Popen(["qemu-system-xtensa", "-M", "esp32s3", "-m", "32M", "-nographic", "-monitor", "none",
        "-drive", f"file={img},if=mtd,format=raw", "-serial", f"file:{tmp}/log", "-serial", f"file:{tmp}/pcm",
        "-drive", f"file={tmp}/ef,if=none,format=raw,id=efuse", "-global", "driver=nvram.esp32s3.efuse,property=drive,value=efuse",
        "-global", "driver=timer.esp32s3.timg,property=wdt_disable,value=true"], stdin=subprocess.DEVNULL)
    log = ""
    try:
        for _ in range(300):
            time.sleep(1); log = open(tmp + "/log", errors="replace").read() if os.path.exists(tmp + "/log") else ""
            if "ROTEIRO FIM" in log or "Guru" in log or "abort()" in log or q.poll() is not None: break
        time.sleep(1)
    finally: q.kill(); q.wait()
    print("\n".join(l for l in log.splitlines() if re.match(r"PINGO|FALA|PARA|ROTEIRO|Guru|abort|assert", l)))
    if "ROTEIRO FIM" not in log: print(log[-1500:]); return 1
    pcm = array.array("h", open(tmp + "/pcm", "rb").read()); at = ruim = 0
    partes = [(m[1], int(m[2])) for m in re.finditer(r"^(FALA|PARA) amostras=(\d+)", log, re.M)]
    if [p[0] for p in partes] != ["PARA" if f is None else "FALA" for f in FRASES]: print("FALHOU: sequência", partes); return 1
    for f, (_, n) in zip(FRASES, partes):
        a = pcm[at:at + n]; at += n
        if f is None: print(f"ok     cortada depois de {n / 24000:.2f} s"); continue
        r = referencia(*f, tmp); igual = sum(x * y for x, y in zip(a, r)) / math.sqrt(sum(x * x for x in a) * sum(y * y for y in r) or 1)
        bom = len(a) == len(r) and igual > 0.98; ruim |= not bom
        print("ok    " if bom else "FALHOU", f, len(a), "amostras, PC", len(r), f"correlação {igual:.4f}")
    ruim |= at != len(pcm); print("sobra de áudio:", len(pcm) - at)
    return int(ruim)
sys.exit(main())
