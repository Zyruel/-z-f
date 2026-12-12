# [z]f — i casi della prova degli aggiornamenti, uno dopo l'altro, con il server di prova.
#
#   python -I -X utf8 prove\aggiornamenti-casi.py <exe> <cartella> [caso…] [--prima] [--giri=N]
#
# <exe>: una build di prova (z-f-dev, con ZF_DEV) con una versione più bassa di quella servita
# (ZF_VERSION abbassata in app/z-f/id.h, in un worktree). Si usa sempre una sua copia, una per
# caso, in %TEMP%\z-f-prova\aggiornamenti\<caso>: la copia viene sostituita dall'aggiornamento.
# <cartella>: quella di prove\aggiornamenti-prova.py, con z-f-<versione>.exe (e la firma, se c'è
# la chiave: senza firma l'esito atteso è 4, "a mano", invece di 3, "pronto").
#
# Per ogni caso: il server con le sue opzioni, la copia avviata con --new-window e --aggiorna-da,
# l'esito letto dal registro accanto alla copia ("aggiornamento: controllo", "pagine chieste"), la
# finestra chiusa per PID, il server fermato. Esce con 1 se un caso non dà l'esito atteso.
#   una        Release di un'altra app e di [z]f, tag z-f-v: trova, 1 pagina
#   due-app    12 Release di un'altra app davanti a quella di [z]f: trova, 2 pagine
#   ponte      tag "v…" come il rilascio ponte (D-014): trova
#   301        come due-app, dall'indirizzo vecchio con il 301 (D-013): trova, 2 pagine
# --prima: la copia è di prima del prompt 070 (legge solo "v…", una pagina): trova solo il ponte,
# negli altri casi è "aggiornato" (il costo accettato in D-014).
# --giri=N ripete ogni caso N volte (l'errore 12030 di docs/z-f/da-sistemare.md, circa 1 su 10).
# Il canale stabile non è qui: vuole aggiornamenti_beta=0 in %APPDATA%\z-f-dev\impostazioni.txt,
# da salvare e rimettere con prove/dati-dev.sh.
import os, re, shutil, socket, subprocess, sys, time

sys.stdout.reconfigure(encoding="utf-8")
PORT = 8766
BASE = "http://127.0.0.1:%d" % PORT
SERVER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "aggiornamenti-prova.py")
# nome: (opzioni del server, indirizzo, pagine attese col codice nuovo, trova anche --prima)
CASI = {
    "una": (["--tag=z-f-v", "--altre=3"], BASE, 1, False),
    "due-app": (["--tag=z-f-v", "--altre=12"], BASE, 2, False),
    "ponte": (["--tag=v", "--altre=3"], BASE, 1, True),
    "301": (["--tag=z-f-v", "--altre=12"], BASE + "/vecchio", 2, False),
}
ESITI = {2: "aggiornato", 3: "pronto", 4: "a mano", 5: "errore"}

opts = [a for a in sys.argv[1:] if a.startswith("--")]
args = [a for a in sys.argv[1:] if not a.startswith("--")]
if len(args) < 2:
    sys.exit(__doc__ or "uso: aggiornamenti-casi.py <exe> <cartella> [caso…] [--prima] [--giri=N]")
exe, folder, chosen = os.path.abspath(args[0]), os.path.abspath(args[1]), args[2:] or list(CASI)
prima = "--prima" in opts
giri = next((int(o.split("=", 1)[1]) for o in opts if o.startswith("--giri=")), 1)
for c in chosen:
    if c not in CASI:
        sys.exit("caso sconosciuto: %s (casi: %s)" % (c, ", ".join(CASI)))
# Solo la build di prova: z-f.exe scriverebbe l'ora del controllo nei dati veri di %APPDATA%\z-f
if "z-f-dev".encode("utf-16-le") not in open(exe, "rb").read():
    sys.exit("%s non è una build di prova (ZF_DEV): si usa solo z-f-dev" % exe)
if not any(re.fullmatch(r"z-f-.+\.exe", n) for n in os.listdir(folder)):
    sys.exit("nella cartella manca z-f-<versione>.exe da servire")
with socket.socket() as s:
    if s.connect_ex(("127.0.0.1", PORT)) == 0:
        sys.exit("la porta %d è già occupata: un altro server di prova è acceso" % PORT)

def port_ready(timeout):
    end = time.time() + timeout
    while time.time() < end:
        with socket.socket() as s:
            if s.connect_ex(("127.0.0.1", PORT)) == 0:
                return True
        time.sleep(0.1)
    return False

def run(name, giro):
    srv_opts, base, pages_new, ponte = CASI[name]
    # Una cartella per giro: l'exe di una copia appena chiusa resta bloccato per un attimo
    work = os.path.join(os.environ["TEMP"], "z-f-prova", "aggiornamenti", name if giri == 1 else "%s-%d" % (name, giro))
    os.makedirs(work, exist_ok=True)
    copy = os.path.join(work, os.path.basename(exe))
    for n in os.listdir(work):  # la copia di prima, la sua .old, il registro
        for t in range(20):
            try:
                os.remove(os.path.join(work, n))
                break
            except PermissionError:
                time.sleep(0.25)
    shutil.copy2(exe, copy)
    log = os.path.join(work, "z-f-log.txt")
    out = open(os.path.join(work, "server.txt"), "w", encoding="utf-8")
    srv = subprocess.Popen([sys.executable, "-I", "-X", "utf8", SERVER, folder] + srv_opts, stdout=out, stderr=out)
    win = None
    try:
        if not port_ready(5):
            return False, "il server non parte (server.txt)"
        # Senza ereditare l'uscita: Bash aspetterebbe la finestra (/prova)
        win = subprocess.Popen([copy, "--new-window", "--aggiorna-da=" + base],
                               stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        st = pages = ms = None
        end = time.time() + 15  # il controllo parte 2 s dopo il primo frame (UPD_DELAY_TEST)
        while time.time() < end and st is None:
            time.sleep(0.25)
            text = open(log, encoding="utf-8", errors="replace").read() if os.path.exists(log) else ""
            m = re.search(r"aggiornamento: controllo +0x([0-9a-f]+) +([\d.]+) ms", text)
            if m:
                time.sleep(0.3)  # le righe dopo (pagine, motivo) arrivano subito
                text = open(log, encoding="utf-8", errors="replace").read()
                st, ms = int(m.group(1), 16), float(m.group(2))
                p = re.search(r"aggiornamento: pagine chieste +0x([0-9a-f]+)", text)
                pages = int(p.group(1), 16) if p else 1
                why = re.findall(r"aggiornamento: (?!controllo|download|pagine)(.+?) +0x", text)
        if st is None:
            return False, "nessun controllo nel registro entro 15 s"
        finds = ponte if prima else True
        ok = (st in (3, 4)) if finds else st == 2
        if ok and finds and not prima:
            ok = pages == pages_new
        detail = "%s (%d), %d pagine, %.0f ms" % (ESITI.get(st, "?"), st, pages, ms)
        if why:
            detail += ", " + why[-1]
        return ok, detail
    finally:
        if win:  # per PID, mai per nome: le altre finestre di z-f-dev non si toccano
            subprocess.run(["taskkill", "/PID", str(win.pid)], capture_output=True)
            try:
                win.wait(10)  # la prossima copia non parte con questa ancora in chiusura
            except subprocess.TimeoutExpired:
                subprocess.run(["taskkill", "/F", "/PID", str(win.pid)], capture_output=True)
        srv.terminate()
        srv.wait(5)
        out.close()

failed = 0
for name in chosen:
    for g in range(1, giri + 1):
        ok, detail = run(name, g)
        failed += not ok
        print("%-3s %-8s%s %s" % ("ok" if ok else "NO", name, " giro %d" % g if giri > 1 else "", detail), flush=True)
print("casi non riusciti: %d" % failed)
sys.exit(1 if failed else 0)
