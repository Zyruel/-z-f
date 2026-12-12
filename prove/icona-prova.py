"""[z]f — manda alla finestra nascosta del processo con l'icona (z-f-dev.exe --icona) i messaggi che
manderebbe Explorer, senza muovere mouse né tastiera: prova il processo dell'icona (prompt 056) a PC
libero. Il clic vero sull'icona (la consegna di NIN_SELECT e WM_CONTEXTMENU da parte di Windows) non
si può simulare: sta in prove\\solo-zyruel.md.
Uso (da Bash, nella cartella del progetto; prima prove\\libero.ps1: il menu prende il fuoco):
  (build/z-f-dev.exe --icona &)
  python -I -X utf8 prove/icona-prova.py clic X Y [n]   n clic sinistri di fila (doppio clic: 2)
  python -I -X utf8 prove/icona-prova.py destro X Y     clic destro (WM_CONTEXTMENU)
  python -I -X utf8 prove/icona-prova.py chiudi         "Chiudi" del menu: l'icona e il processo finiscono
  python -I -X utf8 prove/icona-prova.py taskbar        TaskbarCreated (Explorer riavviato)
X e Y sono le coordinate dello schermo dove si apre il menu. Il risultato si legge dall'elenco dei
processi (con [z]f spento un solo z-f-dev.exe --menu= in più, anche con più clic) e da build\\z-f-log.txt
("menu del launcher: primo frame", codice 0 processo solo menu, 1 menu nel [z]f acceso).
"""
import ctypes, sys
from ctypes import wintypes

u = ctypes.windll.user32
u.FindWindowW.restype = wintypes.HWND
u.FindWindowW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR]
u.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
u.RegisterWindowMessageW.argtypes = [wintypes.LPCWSTR]

if len(sys.argv) < 2 or sys.argv[1] not in ("clic", "destro", "chiudi", "taskbar") or \
        (sys.argv[1] in ("clic", "destro") and len(sys.argv) < 4):
    print(__doc__)
    sys.exit(1)

h = u.FindWindowW("z-f-dev-icona", None)  # classe di kIconClass con ZF_ID della build di prova
print("finestra dell'icona:", hex(h) if h else "NON TROVATA")
if not h:
    sys.exit(1)

WM_APP = 0x8000
NIN_SELECT = 0x400
WM_CONTEXTMENU = 0x7B
cmd = sys.argv[1]
if cmd in ("clic", "destro"):
    x, y = int(sys.argv[2]), int(sys.argv[3])
    n = int(sys.argv[4]) if len(sys.argv) > 4 else 1
    ev = NIN_SELECT if cmd == "clic" else WM_CONTEXTMENU
    wp = (x & 0xFFFF) | ((y & 0xFFFF) << 16)  # versione 4: x e y dello schermo in wParam
    lp = ev | (1 << 16)                       # l'evento, e l'id dell'icona
    for _ in range(n):
        print("post", cmd, x, y, u.PostMessageW(h, WM_APP + 1, wp, lp))
elif cmd == "chiudi":
    print("post chiudi", u.PostMessageW(h, u.RegisterWindowMessageW("z-f-dev.icona-chiudi"), 0, 0))
elif cmd == "taskbar":
    print("post TaskbarCreated", u.PostMessageW(h, u.RegisterWindowMessageW("TaskbarCreated"), 0, 0))
else:
    print(__doc__)
    sys.exit(1)
