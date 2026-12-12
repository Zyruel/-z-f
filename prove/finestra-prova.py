# [z] — pilota la finestra di prova di un PID (z-f-dev, z-t-dev) con messaggi (PostMessage) e la cattura
# con PrintWindow: niente mouse né tastiera veri, quindi niente permesso dello schermo, la finestra può
# stare dietro ad altre e Zyruel può usare il PC. Lo stesso comando per ogni app della suite: /prova, sezione 4.
# Le finestre vere di Zyruel (classi z-f e z-t) non si toccano mai: il comando si rifiuta.
#
# Uso (da Bash, nella cartella del progetto), un comando alla volta; lo stato sta nella finestra:
#   python -I -X utf8 prove/finestra-prova.py elenco                         le finestre di prova aperte (PID, HWND, area interna)
#   python -I -X utf8 prove/finestra-prova.py <pid> misura                   area interna, suo angolo nella finestra, DPI
#   python -I -X utf8 prove/finestra-prova.py <pid> dietro                   una finestra avviata con `start /min` torna com'era e va sotto tutte le
#                                                                            altre, senza attivarsi: non prende la tastiera di chi sta scrivendo
#   python -I -X utf8 prove/finestra-prova.py <pid> foto <file.png> [--finestra] [--attesa <ms>] [--ritaglio <x> <y> <w> <h>] [--scala <n>]
#                                                                            cattura l'area interna: la x y della foto è la x y del clic;
#                                                                            con --finestra anche cornice e bordi (x y più l'angolo di misura);
#                                                                            --ritaglio tiene solo quel rettangolo (x y della cattura), --scala
#                                                                            lo ingrandisce n volte a pixel netti: per guardare antialias e bordi
#   python -I -X utf8 prove/finestra-prova.py <pid> clic <x> <y> [ctrl|maiusc]   un clic sinistro (muovi, preme, rilascia: di seguito)
#   python -I -X utf8 prove/finestra-prova.py <pid> doppio <x> <y>           un doppio clic sinistro
#   python -I -X utf8 prove/finestra-prova.py <pid> destro <x> <y>           un clic destro (apre il menu, come il mouse vero)
#   python -I -X utf8 prove/finestra-prova.py <pid> muovi <x> <y>            il mouse nel punto, un solo WM_MOUSEMOVE
#   python -I -X utf8 prove/finestra-prova.py <pid> trascina <x0> <y0> <x1> <y1>   preme in (x0, y0), si sposta in (x1, y1), rilascia
#   python -I -X utf8 prove/finestra-prova.py <pid> tasto <vk> [ripeti|alt]  un tasto (WM_KEYDOWN, WM_KEYUP); ripeti: tenuto premuto
#   python -I -X utf8 prove/finestra-prova.py <pid> testo <testo>            il testo, un WM_CHAR per carattere (il filtro)
#   python -I -X utf8 prove/finestra-prova.py <pid> msg <msg> <wp> <lp>      un messaggio qualsiasi (esadecimale o decimale)
# x y sono dell'area interna, in pixel veri (lo script è per monitor, come le app). Con più finestre dello
# stesso processo (Ctrl+N) il PID prende la prima dall'alto: `--hwnd <esadecimale>` (da `elenco`) sceglie.
# Ctrl, Maiusc e Alt dipendono da GetKeyState, che PostMessage non cambia; l'hover non resta e il tooltip
# vuole la finestra attiva e il mouse vero: i limiti sono scritti in /prova, sezione 4.
import ctypes, os, struct, sys, time, zlib
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
U = ctypes.windll.user32
G = ctypes.windll.gdi32
U.SetProcessDpiAwarenessContext.argtypes = [ctypes.c_void_p]
U.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))  # pixel veri come le finestre delle app: senza, a 175% le misure sarebbero scalate
U.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
U.SendMessageTimeoutW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM, W.UINT, W.UINT, ctypes.POINTER(ctypes.c_size_t)]
U.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.POINTER(W.DWORD)]
U.MapVirtualKeyW.argtypes = [W.UINT, W.UINT]
U.MapVirtualKeyW.restype = W.UINT
U.IsWindowVisible.argtypes = [W.HWND]
U.IsIconic.argtypes = [W.HWND]
U.GetWindow.argtypes = [W.HWND, W.UINT]
U.GetWindow.restype = W.HWND
U.GetClassNameW.argtypes = [W.HWND, W.LPWSTR, ctypes.c_int]
U.GetWindowTextW.argtypes = [W.HWND, W.LPWSTR, ctypes.c_int]
U.GetClientRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
U.GetWindowRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
U.ClientToScreen.argtypes = [W.HWND, ctypes.POINTER(W.POINT)]
U.PrintWindow.argtypes = [W.HWND, W.HDC, W.UINT]
U.GetDpiForWindow.argtypes = [W.HWND]
U.ShowWindow.argtypes = [W.HWND, ctypes.c_int]
U.SetWindowPos.argtypes = [W.HWND, W.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, W.UINT]
U.GetDC.argtypes = [W.HWND]
U.GetDC.restype = W.HDC
U.ReleaseDC.argtypes = [W.HWND, W.HDC]
G.CreateCompatibleDC.argtypes = [W.HDC]
G.CreateCompatibleDC.restype = W.HDC
G.CreateCompatibleBitmap.argtypes = [W.HDC, ctypes.c_int, ctypes.c_int]
G.CreateCompatibleBitmap.restype = W.HBITMAP
G.SelectObject.argtypes = [W.HDC, W.HGDIOBJ]
G.GetDIBits.argtypes = [W.HDC, W.HBITMAP, W.UINT, W.UINT, ctypes.c_void_p, ctypes.c_void_p, W.UINT]
G.DeleteObject.argtypes = [W.HGDIOBJ]
G.DeleteDC.argtypes = [W.HDC]

PROVA = ("z-f-dev", "z-t-dev", "z-motore-minimo")  # le classi delle finestre di prova (ZF_ID con ZF_DEV; il programma minimo del motore)
VERE = ("z-f", "z-t")           # quelle di Zyruel: mai
WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP, WM_LBUTTONDBLCLK = 0x200, 0x201, 0x202, 0x203
WM_RBUTTONDOWN, WM_RBUTTONUP = 0x204, 0x205
WM_KEYDOWN, WM_KEYUP, WM_CHAR, WM_SYSKEYDOWN, WM_SYSKEYUP = 0x100, 0x101, 0x102, 0x104, 0x105
MK_LBUTTON, MK_RBUTTON, MK_SHIFT, MK_CONTROL = 1, 2, 4, 8
COMANDI = ("misura", "dietro", "foto", "clic", "doppio", "destro", "muovi", "trascina", "tasto", "testo", "msg")


def uso():
    """L'intestazione del file (i commenti in cima) come testo d'uso."""
    righe = []
    for r in open(__file__, encoding="utf-8"):
        if not r.startswith("#"):
            break
        righe.append(r[2:].rstrip())
    return "\n".join(righe)


def classe(h):
    b = ctypes.create_unicode_buffer(64)
    U.GetClassNameW(h, b, 64)
    return b.value


def titolo(h):
    b = ctypes.create_unicode_buffer(256)
    U.GetWindowTextW(h, b, 256)
    return b.value


def pid_di(h):
    p = W.DWORD()
    U.GetWindowThreadProcessId(h, ctypes.byref(p))
    return p.value


def finestre(classi=PROVA + VERE):
    """Le finestre di primo livello delle classi date, dall'alto in basso: (hwnd, pid, classe)."""
    trovate = []
    CB = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)

    def cerca(h, _):
        if U.IsWindowVisible(h) and not U.GetWindow(h, 4):  # GW_OWNER: non le finestre di un'altra
            c = classe(h)
            if c in classi:
                trovate.append((h, pid_di(h), c))
        return True
    U.EnumWindows(CB(cerca), 0)
    return trovate


def finestra(pid, hwnd=None):
    """La finestra di prova del PID (o quella dell'HWND dato, se è di quel PID). Mai una di Zyruel."""
    tutte = [t for t in finestre() if t[1] == pid]
    if not tutte:
        sys.exit("nessuna finestra di prova (%s) con PID %d (`elenco` dice quelle aperte)" % (", ".join(PROVA), pid))
    if hwnd is not None:
        tutte = [t for t in tutte if t[0] == hwnd]
        if not tutte:
            sys.exit("il PID %d non ha la finestra 0x%X" % (pid, hwnd))
    h, _, c = tutte[0]
    if c in VERE:
        sys.exit("il PID %d è una finestra vera di Zyruel (classe %s): non si tocca; la prova va in z-f-dev o z-t-dev" % (pid, c))
    return h


def origine(h):
    """L'angolo dell'area interna rispetto all'angolo della finestra, e la sua misura."""
    r, pt, c = W.RECT(), W.POINT(0, 0), W.RECT()
    U.GetWindowRect(h, ctypes.byref(r))
    U.ClientToScreen(h, ctypes.byref(pt))
    U.GetClientRect(h, ctypes.byref(c))
    return pt.x - r.left, pt.y - r.top, c.right, c.bottom


def lp(x, y):
    return ((y & 0xFFFF) << 16) | (x & 0xFFFF)


def png(out, w, hh, raw):
    """Il PNG (RGB) dai byte BGRA di GetDIBits, senza librerie."""
    righe = []
    for y in range(hh):
        linea = raw[y * w * 4:(y + 1) * w * 4]
        rgb = bytearray(w * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = linea[2::4], linea[1::4], linea[0::4]
        righe.append(b"\0" + bytes(rgb))

    def pezzo(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    dati = b"\x89PNG\r\n\x1a\n" + pezzo(b"IHDR", struct.pack(">IIBBBBB", w, hh, 8, 2, 0, 0, 0)) \
        + pezzo(b"IDAT", zlib.compress(b"".join(righe), 6)) + pezzo(b"IEND", b"")
    with open(out, "wb") as f:
        f.write(dati)


def ritaglia(raw, w, hh, rit, scala):
    """Il rettangolo rit (x, y, w, h, tenuto dentro la cattura) dei byte BGRA, ingrandito scala volte
    ripetendo i pixel (niente sfumature: si vedono quelli veri)."""
    x, y, rw, rh = rit if rit else (0, 0, w, hh)
    x, y = max(0, min(x, w - 1)), max(0, min(y, hh - 1))
    rw, rh = max(1, min(rw, w - x)), max(1, min(rh, hh - y))
    righe = []
    for yy in range(y, y + rh):
        riga = raw[(yy * w + x) * 4:(yy * w + x + rw) * 4]
        larga = b"".join(riga[i:i + 4] * scala for i in range(0, len(riga), 4))
        righe.extend([larga] * scala)
    return b"".join(righe), rw * scala, rh * scala


def foto(h, out, intera, attesa_ms, rit=None, scala=1):
    """PW_RENDERFULLCONTENT: la swapchain di Direct3D. Senza PW_CLIENTONLY la finestra ha anche i bordi
    trasparenti di DWM: la x di un punto è quella dell'area interna più l'origine che dà `misura`."""
    if U.IsIconic(h):
        print("attenzione: la finestra è ridotta a icona, la cattura può essere vuota")
    time.sleep(attesa_ms / 1000.0)  # il frame dopo l'ultimo messaggio
    r = W.RECT()
    U.GetWindowRect(h, ctypes.byref(r)) if intera else U.GetClientRect(h, ctypes.byref(r))
    w, hh = (r.right - r.left, r.bottom - r.top) if intera else (r.right, r.bottom)
    dc = U.GetDC(None)
    mdc = G.CreateCompatibleDC(dc)
    bmp = G.CreateCompatibleBitmap(dc, w, hh)
    G.SelectObject(mdc, bmp)
    ok = U.PrintWindow(h, mdc, 2 if intera else 1 | 2)
    bi = struct.pack("<IiiHHIIiiII", 40, w, -hh, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * hh * 4)
    G.GetDIBits(mdc, bmp, 0, hh, buf, bi, 0)
    raw = buf.raw
    G.DeleteObject(bmp)
    G.DeleteDC(mdc)
    U.ReleaseDC(None, dc)
    if not ok or not raw.strip(b"\0"):
        sys.exit("cattura vuota (PrintWindow %s): la finestra è ridotta a icona o non ha ancora disegnato" % ("riuscita" if ok else "fallita"))
    dove = "(finestra intera)" if intera else "(area interna)"
    if rit or scala > 1:
        raw, w2, h2 = ritaglia(raw, w, hh, rit, scala)
        dove += ", ritaglio %d x %d ingrandito %d volte" % (w2 // scala, h2 // scala, scala)
        w, hh = w2, h2
    png(out, w, hh, raw)
    print(out, w, "x", hh, dove)


def clic(h, x, y, wp):
    U.PostMessageW(h, WM_MOUSEMOVE, 0, lp(x, y))  # di seguito, senza pause: l'hover e l'imbuto compaiono sotto il mouse solo per il tempo di un frame
    U.PostMessageW(h, WM_LBUTTONDOWN, wp, lp(x, y))
    U.PostMessageW(h, WM_LBUTTONUP, 0, lp(x, y))


def main():
    a = sys.argv[1:]
    hwnd = None
    if "--hwnd" in a:
        i = a.index("--hwnd")
        hwnd = int(a[i + 1], 0)
        del a[i:i + 2]
    if a and a[0] == "elenco":
        for h, pid, c in finestre():
            ox, oy, cw, ch = origine(h)
            print("pid %d  hwnd 0x%X  %s%s  area interna %d x %d  origine %d,%d  dpi %d  %s" % (
                pid, h, c, "  (di Zyruel: non si tocca)" if c in VERE else "", cw, ch, ox, oy, U.GetDpiForWindow(h), titolo(h)))
        return
    if len(a) < 2 or a[1] not in COMANDI:
        sys.exit(uso())
    try:
        pid = int(a[0])
    except ValueError:
        sys.exit("il primo argomento è il PID (`elenco` dice quelli aperti): niente nomi di exe, che prenderebbero anche le finestre di altri")
    cmd, p = a[1], a[2:]
    h = finestra(pid, hwnd)
    ox, oy, cw, ch = origine(h)
    try:
        if cmd == "misura":
            print("area interna %d x %d, origine %d,%d nella finestra, dpi %d, classe %s" % (cw, ch, ox, oy, U.GetDpiForWindow(h), classe(h)))
        elif cmd == "dietro":  # ridotta a icona la finestra non ha area interna e PrintWindow non cattura niente
            if U.IsIconic(h):
                U.ShowWindow(h, 4)  # SW_SHOWNOACTIVATE: il suo posto di prima, senza attivarla
            U.SetWindowPos(h, W.HWND(1), 0, 0, 0, 0, 0x0001 | 0x0002 | 0x0010)  # HWND_BOTTOM; SWP_NOSIZE, SWP_NOMOVE, SWP_NOACTIVATE
            time.sleep(0.3)
            print("dietro; area interna %d x %d" % origine(h)[2:])
        elif cmd == "foto":
            attesa = 400
            if "--attesa" in p:
                i = p.index("--attesa")
                attesa = int(p[i + 1])
                del p[i:i + 2]
            intera = "--finestra" in p
            if intera:
                p.remove("--finestra")
            rit, scala = None, 1
            if "--ritaglio" in p:
                i = p.index("--ritaglio")
                rit = tuple(int(v) for v in p[i + 1:i + 5])
                del p[i:i + 5]
            if "--scala" in p:
                i = p.index("--scala")
                scala = max(1, min(int(p[i + 1]), 16))  # oltre 16 la foto di una finestra intera passa il centinaio di MB
                del p[i:i + 2]
            foto(h, p[0], intera, attesa, rit, scala)
        elif cmd == "clic":
            x, y = int(p[0]), int(p[1])
            mk = MK_LBUTTON | {"ctrl": MK_CONTROL, "maiusc": MK_SHIFT}.get(p[2] if len(p) > 2 else "", 0)  # i modificatori dal parametro, non da GetKeyState
            clic(h, x, y, mk)
        elif cmd == "doppio":  # come Windows: DOWN, UP, DBLCLK, UP
            x, y = int(p[0]), int(p[1])
            U.PostMessageW(h, WM_MOUSEMOVE, 0, lp(x, y))
            for m in (WM_LBUTTONDOWN, WM_LBUTTONUP, WM_LBUTTONDBLCLK, WM_LBUTTONUP):
                U.PostMessageW(h, m, 0 if m == WM_LBUTTONUP else MK_LBUTTON, lp(x, y))
        elif cmd == "destro":  # DOWN e UP: DefWindowProc ne ricava WM_CONTEXTMENU, e un menu aperto altrove si chiude come col mouse vero
            x, y = int(p[0]), int(p[1])
            U.PostMessageW(h, WM_MOUSEMOVE, 0, lp(x, y))
            U.PostMessageW(h, WM_RBUTTONDOWN, MK_RBUTTON, lp(x, y))
            U.PostMessageW(h, WM_RBUTTONUP, 0, lp(x, y))
        elif cmd == "muovi":
            U.PostMessageW(h, WM_MOUSEMOVE, 0, lp(int(p[0]), int(p[1])))
        elif cmd == "trascina":
            x0, y0, x1, y1 = (int(v) for v in p[:4])
            U.PostMessageW(h, WM_MOUSEMOVE, 0, lp(x0, y0))
            U.PostMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, lp(x0, y0))
            time.sleep(0.1)
            U.PostMessageW(h, WM_MOUSEMOVE, MK_LBUTTON, lp(x1, y1))
            time.sleep(0.1)
            U.PostMessageW(h, WM_LBUTTONUP, 0, lp(x1, y1))
        elif cmd == "tasto":
            vk = int(p[0], 0)
            if len(p) > 1 and p[1] == "alt":
                # Alt+tasto: WM_SYSKEYDOWN con il bit "Alt premuto" di lParam, mandato (non messo in coda) così non passa
                # da TranslateMessage: con GetKeyState(VK_MENU) falso ne farebbe un WM_CHAR, e la lettera finirebbe nel filtro
                for m in (WM_SYSKEYDOWN, WM_SYSKEYUP):
                    U.SendMessageTimeoutW(h, m, vk, 1 << 29, 2, 2000, ctypes.byref(ctypes.c_size_t()))  # SMTO_ABORTIFHUNG, 2 s
                return
            # lParam come quello di una tastiera vera: una ripetizione, il codice di scansione (bit 16-23) e il bit
            # "esteso" (24) per frecce, Ins, Canc. Il rilascio ha i bit 30 e 31 accesi: con lParam 0 TranslateMessage
            # lo prendeva per un tasto ancora premuto e ne faceva un secondo WM_CHAR (uno spazio in più nel filtro)
            sc = U.MapVirtualKeyW(vk, 4)  # MAPVK_VK_TO_VSC_EX: 0xE0xx per i tasti estesi
            base = 1 | (sc & 0xFF) << 16 | (1 << 24 if (sc & 0xFF00) in (0xE000, 0xE100) else 0)
            U.PostMessageW(h, WM_KEYDOWN, vk, base)
            if len(p) > 1 and p[1] == "ripeti":  # il tasto tenuto premuto: tre ripetizioni automatiche (bit 30 di lParam)
                for _ in range(3):
                    U.PostMessageW(h, WM_KEYDOWN, vk, base | 1 << 30)
            U.PostMessageW(h, WM_KEYUP, vk, base | 0xC0000000)
        elif cmd == "testo":
            for c in p[0]:
                U.PostMessageW(h, WM_CHAR, ord(c), 0)
        elif cmd == "msg":
            U.PostMessageW(h, int(p[0], 0), int(p[1], 0), int(p[2], 0))
    except (IndexError, ValueError):
        sys.exit(uso())


if __name__ == "__main__":  # come libreria (`runpy.run_path(…)` da zt-prova.py o da uno script) le funzioni sono qui sopra
    main()
