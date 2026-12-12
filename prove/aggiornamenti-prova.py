# [z]f — server locale che fa da GitHub per provare l'aggiornamento (update.cpp).
#
#   python prove\aggiornamenti-prova.py <cartella> [porta] [--tag=z-f-v] [--altre=N]
#
# Nella cartella: z-f-<versione>.exe e la sua firma z-f-<versione>.exe.sig (build\firma.exe).
# Lo script scrive releases.json (con dimensione e impronta SHA-256 veri, come l'API di GitHub)
# e serve la cartella su http://127.0.0.1:<porta> (8766 se manca). Poi:
#
#   <copia della versione vecchia>\z-f.exe --new-window --aggiorna-da=http://127.0.0.1:8766
#
# Come GitHub (D-013, D-014): le Release dalla più nuova, a pagine (per_page, page; 30 se non si
# chiede); --tag è il prefisso dei tag di [z]f ("v" se manca: quello di prima e del rilascio ponte);
# --altre=N mette davanti N Release più nuove di un'altra app (z-t-v0.1.N), che [z]f deve ignorare;
# un indirizzo che comincia con /vecchio/ risponde 301 verso lo stesso senza /vecchio, come il
# repository rinominato (--aggiorna-da=http://127.0.0.1:8766/vecchio).
#
# Il controllo parte dopo 2 s; nel registro accanto all'exe compaiono "aggiornamento: controllo" e
# "aggiornamento: download" con lo stato (3 pronto, 4 a mano, 5 errore). Mai sulla copia di
# build\z-f.exe in uso: l'exe viene sostituito.
# Un server minimo e non http.server: su questo PC quello di Python mandava 3 KB al secondo.
import hashlib, json, os, re, socket, sys, threading
sys.stdout.reconfigure(encoding="utf-8")   # la console di Windows non è UTF-8, e -I ignora PYTHONUTF8

opts = {a[2:].split("=")[0]: a.split("=", 1)[1] for a in sys.argv[1:] if a.startswith("--")}
args = [a for a in sys.argv[1:] if not a.startswith("--")]
root = args[0]
port = int(args[1]) if len(args) > 1 else 8766
tag = opts.get("tag", "v")
base = "http://127.0.0.1:%d/" % port
releases = []
for name in sorted(os.listdir(root)):
    m = re.fullmatch(r"z-f-(.+)\.exe", name)
    if not m:
        continue
    data = open(os.path.join(root, name), "rb").read()
    ver = m.group(1)
    assets = [{"name": name, "size": len(data), "digest": "sha256:" + hashlib.sha256(data).hexdigest(),
               "browser_download_url": base + name}]
    if os.path.exists(os.path.join(root, name + ".sig")):
        assets.append({"name": name + ".sig", "size": 64, "digest": None, "browser_download_url": base + name + ".sig"})
    releases.append({"tag_name": tag + ver, "prerelease": "-" in ver, "draft": False,
                     "html_url": base + "pagina-" + ver, "assets": assets})
releases.reverse()  # dalla più nuova, come GitHub
others = [{"tag_name": "z-t-v0.1.%d" % n, "prerelease": True, "draft": False, "html_url": base + "z-t-%d" % n,
           "assets": [{"name": "z-t-0.1.%d.exe" % n, "size": 1, "digest": None, "browser_download_url": base + "z-t"}]}
          for n in range(int(opts.get("altre", 0)), 0, -1)]
releases = others + releases
json.dump(releases, open(os.path.join(root, "releases.json"), "w"), indent=1)
print("releases.json:", [r["tag_name"] for r in releases], flush=True)

def handle(c):
    try:
        req = b""
        while b"\r\n\r\n" not in req:
            d = c.recv(4096)
            if not d:
                return
            req += d
        target = req.split(b" ")[1].decode()
        query = dict(q.split("=", 1) for q in target.partition("?")[2].split("&") if "=" in q)
        path = os.path.basename(target.split("?")[0])
        full = os.path.join(root, path)
        if target.startswith("/vecchio/"):
            c.sendall(b"HTTP/1.1 301 Moved Permanently\r\nLocation: %s\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"
                      % (base + target[len("/vecchio/"):]).encode())
            path = "301 " + target
        elif os.path.isfile(full):
            data = open(full, "rb").read()
            if path == "releases.json":  # una pagina, come l'API
                n, page = int(query.get("per_page", 30)), int(query.get("page", 1))
                data = json.dumps(json.loads(data)[(page - 1) * n:page * n]).encode()
                path += " pagina %d da %d" % (page, n)
            c.sendall(b"HTTP/1.1 200 OK\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" % len(data) + data)
        else:
            c.sendall(b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n")
        print("GET", path, flush=True)
        # Chiusura pulita: chiudendo di colpo, Windows può mandare un reset che interrompe la
        # risposta ancora in viaggio (WinHTTP: errore 12030)
        c.shutdown(socket.SHUT_WR)
        c.settimeout(5)
        while c.recv(4096):
            pass
    finally:
        c.close()

s = socket.socket()
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("127.0.0.1", port))
s.listen(8)
print("pronto su", base, flush=True)
while True:
    conn, _ = s.accept()
    threading.Thread(target=handle, args=(conn,), daemon=True).start()
