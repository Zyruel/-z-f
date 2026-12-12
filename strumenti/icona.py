# Disegna l'icona di un'app della suite e scrive app\<app>\<app>.ico.
# Uso:  python strumenti\icona.py z-f|z-t [--anteprima cartella]
#
# "[f]" per [z]f e "[t]" per [z]t, nel blu d'accento su un quadrato arrotondato col fondo della
# suite: i colori si leggono da C_ACCENT e C_BG di core\theme.h (i valori del tema scuro), così
# stanno in un posto solo (se cambiano lì, si rigenera). Il .ico lo scrive nella cartella dell'app:
# su dev-core, che tocca solo il motore, si usa con --anteprima e il .ico non si committa.
# Disegno geometrico, senza font, così non ci sono questioni di licenza. Serve Pillow (pip install pillow): è uno strumento
# usato una volta, come strumenti\firma.cpp, non una dipendenza delle app. Il file .ico si committa.
#
# Le misure piccole (16 e 20 px) hanno un disegno a pixel fatto a mano: ridotta da quello grande,
# la lettera fra le parentesi diventerebbe una macchia. Dalla 24 in su la geometria è la stessa, con i bordi agganciati
# ai pixel della misura finale; si disegna a 4× e si riduce, così diagonali e angoli sono sfumati.
# Ci sono le misure di ogni DPI comune (100% 16/32, 125% 20/40, 150% 24/48, 175% 28/56, 200% 32/64,
# 225% 36/72): una misura che manca Windows la ricava riducendo un'altra, e i bordi agganciati ai
# pixel diventano sfumati con un alone (prove\icona-misure.cpp). Tutte in PNG: il file pesa pochi KB
# invece dei 62 in BMP a 32 bit; Windows legge i PNG a ogni misura da Vista, e la prima
# decodifica costa all'avvio circa 1,6 ms in più, dopo il primo frame (ARCHITETTURA).

import io
import os
import re
import struct
import sys

from PIL import Image, ImageDraw

QUI = os.path.dirname(os.path.abspath(__file__))

# La lettera di ogni app: quella che sta fra le parentesi
LETTERE = {"z-f": "f", "z-t": "t"}


def colore(nome):
    """Il valore scuro (l'icona è scura) di un colore di core\\theme.h, scritto lì nella tabella
    ZF_COLORS come X(nome, rgba(0xRR, 0xGG, 0xBB), <chiaro>)."""
    with open(os.path.join(QUI, "..", "core", "theme.h"), encoding="utf-8") as f:
        m = re.search(r"\bX\(\s*" + nome + r"\s*,\s*rgba\(\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\)", f.read())
    if not m:
        sys.exit(nome + " non trovato in core\\theme.h")
    return tuple(int(x, 16) for x in m.groups()) + (255,)


FONDO = colore("C_BG")
ACCENTO = colore("C_ACCENT")
MISURE = [16, 20, 24, 28, 32, 36, 40, 48, 56, 64, 72, 256]
SS = 4  # sovracampionamento (riduzione con BOX: media esatta, senza aloni scuri)

# Disegni a pixel delle misure piccole, per misura e lettera: "#" è l'accento, il resto è fondo.
# Parentesi e lettera hanno tratti di 2 px (le grazie delle parentesi di 1 px a 16), la lettera
# è centrata fra le parentesi anche in verticale.
PIXEL = {
    16: {
        "f": [
            "................",
            "................",
            ".###........###.",
            ".##...#####..##.",
            ".##...#####..##.",
            ".##...##.....##.",
            ".##..######..##.",
            ".##..######..##.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".###........###.",
            "................",
            "................",
        ],
        "t": [
            "................",
            "................",
            ".###........###.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".##..######..##.",
            ".##..######..##.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".##...##.....##.",
            ".##...#####..##.",
            ".##...#####..##.",
            ".###........###.",
            "................",
            "................",
        ],
    },
    20: {
        "f": [
            "....................",
            "....................",
            "....................",
            "..####........####..",
            "..##....######..##..",
            "..##....######..##..",
            "..##....##......##..",
            "..##..########..##..",
            "..##..########..##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..####........####..",
            "....................",
            "....................",
            "....................",
        ],
        "t": [
            "....................",
            "....................",
            "....................",
            "..####........####..",
            "..##....##......##..",
            "..##....##......##..",
            "..##..########..##..",
            "..##..########..##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....##......##..",
            "..##....######..##..",
            "..##....######..##..",
            "..####........####..",
            "....................",
            "....................",
            "....................",
        ],
    },
}


def fondo(s, inset):
    """Quadrato arrotondato a 4×, con l'angolo in proporzione alla misura."""
    S = s * SS
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    r = round(s * 0.22) * SS
    d.rounded_rectangle([inset * SS, inset * SS, S - inset * SS - 1, S - inset * SS - 1], r, fill=FONDO)
    return img, d


def piccola(s, lettera):
    img, d = fondo(s, 0)
    righe = PIXEL[s][lettera]
    for y, riga in enumerate(righe):
        for x, c in enumerate(riga):
            if c == "#":
                d.rectangle([x * SS, y * SS, (x + 1) * SS - 1, (y + 1) * SS - 1], fill=ACCENTO)
    return img.resize((s, s), Image.BOX)


def lettera_rett(lettera, s, t, bx1):
    """I rettangoli (x0, y0, x1, y1) della lettera, in pixel della misura finale. Una "f" e una
    "t" minuscole con l'asta dello spessore dei tratti, la traversa all'altezza della x e un
    gancio in cima (f) o un piede in fondo (t); centrate fra le parentesi."""
    R = lambda f: round(f * s)
    # Altezza con l'ascendente, un po' più della "z" di prima: la lettera sta fra le grazie. La "f" è
    # più alta e ha la traversa più in basso: con 0,42 e 0,32 il gancio e la traversa distavano
    # mezzo pixel a 32 px, si fondevano e la lettera sembrava una "T" (Zyruel, 12 dicembre 2026)
    f = lettera == "f"
    lh = R(0.46) if f else R(0.42)
    ly0 = (s - lh) // 2
    ly1 = ly0 + lh
    lx0 = bx1 + max(1, R(0.03))   # a destra della grazia sinistra, senza toccarla
    lx1 = s - lx0
    # Asta un po' a sinistra del centro: la traversa sporge di più a destra, come in una f e in una t
    ax0 = lx0 + R(0.05)
    ax1 = ax0 + t
    xbar = ly1 - (R(0.26) if f else R(0.32))   # cima della traversa: l'altezza della x
    if f:
        return [(ax0, ly0, ax1, ly1),                    # asta
                (ax0, ly0, lx1, ly0 + t),                # gancio
                (lx0, xbar, lx1, xbar + t)]              # traversa
    return [(ax0, ly0 + R(0.03), ax1, ly1),              # asta, un po' più bassa dell'ascendente della f
            (lx0, xbar, lx1, xbar + t),                  # traversa
            (ax0, ly1 - t, lx1, ly1)]                    # piede


def grande(s, lettera):
    inset = round(s / 32) if s >= 32 else 0
    img, d = fondo(s, inset)
    R = lambda f: round(f * s)  # agganciato ai pixel della misura finale
    t = max(2, R(0.085))        # spessore dei tratti
    # Parentesi: asta verticale e due grazie orizzontali
    bx0, bx1 = R(0.20), R(0.20) + R(0.16)
    by0, by1 = R(0.20), s - R(0.20)
    rett = []
    for sx in (False, True):  # sinistra, poi la speculare a destra
        m = (lambda x: s - x) if sx else (lambda x: x)
        xa, xb = sorted((m(bx0), m(bx1)))
        xs = sorted((m(bx0), m(bx0 + t)))
        rett += [(xs[0], by0, xs[1], by1), (xa, by0, xb, by0 + t), (xa, by1 - t, xb, by1)]
    rett += lettera_rett(lettera, s, t, bx1)
    for x0, y0, x1, y1 in rett:
        d.rectangle([x0 * SS, y0 * SS, x1 * SS - 1, y1 * SS - 1], fill=ACCENTO)
    return img.resize((s, s), Image.BOX)


def png(img):
    b = io.BytesIO()
    img.save(b, "PNG", optimize=True)
    return b.getvalue()


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    cartella_anteprima = None
    if "--anteprima" in sys.argv:
        cartella_anteprima = sys.argv[sys.argv.index("--anteprima") + 1]
        args = [a for a in args if a != cartella_anteprima]
    if len(args) != 1 or args[0] not in LETTERE:
        sys.exit("uso: python strumenti\\icona.py " + "|".join(LETTERE) + " [--anteprima cartella]")
    app = args[0]
    lettera = LETTERE[app]

    uscita = os.path.join(QUI, "..", "app", app, app + ".ico")
    immagini = {s: (piccola(s, lettera) if s in PIXEL else grande(s, lettera)) for s in MISURE}
    dati = [png(immagini[s]) for s in MISURE]
    voci, pos = b"", 6 + 16 * len(MISURE)
    for s, b in zip(MISURE, dati):
        voci += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(b), pos)
        pos += len(b)
    # Con --anteprima il .ico non si scrive: sul ramo del motore non si committano i file delle app
    if cartella_anteprima is None:
        with open(uscita, "wb") as f:
            f.write(struct.pack("<HHH", 0, 1, len(MISURE)) + voci + b"".join(dati))
        print("scritto", os.path.normpath(uscita), pos, "byte")
    else:
        # Anteprima: ogni misura ingrandita a pixel pieni, una accanto all'altra
        os.makedirs(cartella_anteprima, exist_ok=True)
        k = 6
        larg = sum(min(s, 64) * k + 24 for s in MISURE) + 24
        tela = Image.new("RGBA", (larg, 64 * k + 48), (0x80, 0x80, 0x80, 255))
        x = 24
        for s in MISURE:
            im = immagini[s] if s <= 64 else immagini[s].resize((64, 64), Image.BOX)
            im = im.resize((im.size[0] * k, im.size[1] * k), Image.NEAREST)
            tela.alpha_composite(im, (x, 24))
            x += im.size[0] + 24
        tela.save(os.path.join(cartella_anteprima, app + "-anteprima.png"))
        immagini[256].save(os.path.join(cartella_anteprima, app + "-256.png"))
        print("anteprima in", cartella_anteprima, "(.ico non scritto: sarebbe", pos, "byte)")


if __name__ == "__main__":
    main()
