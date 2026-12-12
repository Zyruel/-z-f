// Il disegno comune della suite sopra le primitive (rect, rrect, drawText, drawUiIcon): pannelli
// sovrapposti, voci e barre di scorrimento degli elenchi, anello di un lavoro in corso, barre in
// fondo (docs/core/DESIGN.md).

// Un rettangolo: x, y in alto a sinistra, larghezza e altezza (px)
struct Box { float x, y, w, h; };

// Punto delle migliaia (212.388): ogni numero di voci, righe o byte che si mostra (contatori delle
// barre, selezionati, tooltip, gruppi, valori del filtro, piede dell'anteprima, suggerimento del filtro)
static std::wstring withThousands(uint64_t v) {
    std::wstring s = std::to_wstring(v);
    for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert((size_t)i, 1, L'.');
    return s;
}

// --- pannelli sovrapposti (menu, tooltip, opzioni, F12) ------------------------------------
// Un solo disegno per tutti. Compaiono con una dissolvenza e uno spostamento di ENTER_DY in
// durMs (ease-out); spariscono di colpo. k è l'opacità con cui disegnare anche il contenuto,
// dy quanto il pannello sta ancora sopra la sua posizione finale.
struct PanelEnter { float k, dy; };
static PanelEnter panelEnter(double openedAt, float durMs) {
    float k = UI.animations ? easeOut((float)(nowMs() - openedAt) / durMs) : 1.0f;
    if (k < 1) UI.animActive = true;
    return { k, floorf((1 - k) * px(ui::ENTER_DY)) };
}
// Ombra spostata di SHADOW_X/SHADOW_Y, fondo C_MENU, contorno 1 px C_LINE. r: R_M per i
// contenitori, R_S per i tooltip (DESIGN.md, "Forme").
static void drawPanel(float x, float y, float w, float h, float r, float k) {
    rrect(x + px(ui::SHADOW_X), y + px(ui::SHADOW_Y), w, h, r, fadeA(C_SHADOW, k));
    rrect(x, y, w, h, r, fadeA(C_MENU, k));
    rrect(x, y, w, h, r, fadeA(C_LINE, k), 1);
}

// Un rettangolo di selezione: fondo C_MARQUEE e contorno di 1 px C_SEL_EDGE, angoli squadrati. Lo usano il
// rettangolo del mouse nella lista (drawMarquee)
static void drawMarqueeRect(float x, float y, float w, float h) {
    rect(x, y, w, h, C_MARQUEE);
    rect(x, y, w, 1, C_SEL_EDGE);
    rect(x, y + h - 1, w, 1, C_SEL_EDGE);
    rect(x, y, 1, h, C_SEL_EDGE);
    rect(x + w - 1, y, 1, h, C_SEL_EDGE);
}

// Il cartellino col testo vicino al mouse in pt (stesso aspetto del tooltip, R_S): l'azione di un
// trascinamento di file che la sorgente non descrive da sé, e il titolo di una scheda trascinata. Resta
// dentro la finestra, sopra il mouse se sotto non c'è posto
static void drawCursorLabel(POINT pt, const std::wstring& s, float maxW) {
    float pad = px(ui::TIP_PAD), m = px(ui::GAP_S);
    float w = std::min(textWidth(s.c_str(), (int)s.size()) + pad * 2, maxW), h = (float)F.lineH + pad * 2;
    float x = pt.x + px(ui::TIP_OFFSET_X), y = pt.y + px(ui::TIP_OFFSET_Y);
    if (x + w > G.w - m) x = std::max(m, G.w - m - w);
    if (y + h > G.h - m) y = std::max(m, (float)pt.y - h - px(ui::GAP_M));
    drawPanel(floorf(x), floorf(y), w, h, px(ui::R_S), 1);
    drawText(floorf(x) + pad, floorf(y) + pad, s, C_TEXT, floorf(x) + w - pad);
}

// Voce di un elenco in un pannello sovrapposto (menu, "Vai a"): fondo della voce attiva e icona.
// icon: 0 nessuna, 1 cartella, 2 unità (iconPath), 3 segno di spunta, 4 file (iconPath); dim: elemento
// nascosto. Le icone 1, 2 e 4 le disegna l'app (appItemIcon), la spunta il motore.
// iconW: spazio riservato alle icone (0 se l'elenco non ne ha). ha: quanto la voce è attiva, dalla
// HoverFade del pannello (il fondo entra in dissolvenza, DESIGN §5). Ritorna la x da cui comincia il testo.
static float drawPanelItem(float x, float w, float y, float ih, float pad, float ha, int icon,
                           const std::wstring* iconPath, bool dim, float iconW, float k) {
    if (ha > 0) rrect(x + px(ui::GAP_S), y, w - px(ui::GAP_M), ih, px(ui::R_S), fadeA(C_SEL, k * ha));
    float tx = x + pad;
    if (icon == 3) drawUiIcon(tx, y, (float)I.size, ih, IC_CHECK, fadeA(C_TEXT, k));
    else if (icon) appItemIcon(icon, iconPath, dim, tx, y, ih, k);
    return tx + iconW;
}

// Il cursore di una barra di scorrimento su un binario lungo trackLen: dove comincia (dall'inizio del
// binario) e quanto è lungo; first, visible, n come drawPanelScroll. false se non c'è niente da scorrere.
// Lo usa anche il mouse sulla barra di una tabella del Markdown, così si prende quello che si vede
static bool panelThumb(float trackLen, float first, float visible, float n, float& t0, float& tl) {
    if (visible >= n) return false;
    tl = std::max(px(ui::THUMB_MIN), trackLen * visible / n);
    t0 = (trackLen - tl) * first / std::max(1.0f, n - visible);
    return true;
}

// Barra di scorrimento di un pannello sovrapposto, al bordo destro right. first, visible, n: in
// voci per un elenco di voci alte uguali ("Vai a"), in pixel per le opzioni e il menu (menuScrollPx)
static void drawPanelScroll(float right, float trackY, float trackH, int first, int visible, int n, float k) {
    float t0, tl;
    if (!panelThumb(trackH, (float)first, (float)visible, (float)n, t0, tl)) return;
    rrect(right - px(ui::GAP_S) - px(ui::EDGE), floorf(trackY + t0), px(ui::EDGE), floorf(tl), px(ui::EDGE), fadeA(C_SCROLL, k));
}
// La stessa barra in orizzontale, GAP_S sotto la linea above, col binario da trackX largo trackW (una
// tabella del Markdown che scorre di lato); first, visible, n in pixel
static void drawPanelScrollH(float trackX, float trackW, float above, float first, float visible, float n, float k) {
    float t0, tl;
    if (!panelThumb(trackW, first, visible, n, t0, tl)) return;
    rrect(floorf(trackX + t0), above + px(ui::GAP_S), floorf(tl), px(ui::EDGE), px(ui::EDGE), fadeA(C_SCROLL, k));
}

// Anello di punti di un lavoro in corso, centrato in (cx, cy), diametro d: SPIN_DOTS punti fermi
// su un cerchio, ne gira solo la luminosità (l'unica animazione continua, DESIGN.md §5). Punti e
// non un glifo che ruota: i glifi sono rasterizzati diritti nell'atlante. Senza animazioni è fermo.
static void drawSpinner(float cx, float cy, float d, uint32_t col) {
    float dot = std::max(2.0f, px(ui::SPIN_DOT)), r = (d - dot) * 0.5f;
    float head = UI.animations ? (float)fmod(nowMs() / ui::SPIN_PERIOD, 1.0) : 0.0f;
    for (int i = 0; i < ui::SPIN_DOTS; i++) {
        float f = (float)i / ui::SPIN_DOTS, ang = (f - 0.25f) * 6.2831853f; // il primo punto in alto
        float behind = head - f;
        if (behind < 0) behind += 1; // 0 la testa, poi la scia che si spegne
        float a = ui::SPIN_MIN_ALPHA + (1 - ui::SPIN_MIN_ALPHA) * (1 - behind);
        rrect(floorf(cx + r * cosf(ang) - dot * 0.5f + 0.5f), floorf(cy + r * sinf(ang) - dot * 0.5f + 0.5f),
              dot, dot, dot * 0.5f, fadeA(col, a));
    }
    if (UI.animations) UI.animActive = true;
}

// Interruttore (DESIGN §7): pillola come in Windows 11, spenta un contorno off e accesa piena onC, con il
// pallino che scorre; x è il suo bordo sinistro, centrato in altezza nella riga [y, y + h). anim è dello
// stato di chi la disegna (uno per interruttore): sotto zero arriva subito allo stato, così un
// interruttore che compare non anima uno stato che non è cambiato. off e onC li cambia l'app per una
// voce selezionata o che non c'è più (in [z]t off C_DIM_SEL sulla selezionata, tutti e due C_FAINT su
// quella che non c'è più); il pallino acceso resta C_KNOB_ON. Il contorno è spesso quanto la scala,
// almeno 1 px
[[maybe_unused]] static void drawSwitch(float x, float y, float h, bool on, float& anim, double dt, float k,
                       uint32_t off = C_DIM, uint32_t onC = C_ACCENT) {
    float target = on ? 1.0f : 0.0f;
    anim = anim < 0 ? target : approach(anim, target, dt, ui::TAU_SWITCH, 0.01f);
    float a = anim, tw = px(ui::SWITCH_W), th = px(ui::SWITCH_H), ty = y + floorf((h - th) * 0.5f);
    rrect(x, ty, tw, th, th * 0.5f, fadeA(off, k * (1 - a)), std::max(1.0f, floorf(UI.scale)));
    if (a > 0) rrect(x, ty, tw, th, th * 0.5f, fadeA(onC, k * a));
    float in = px(ui::SWITCH_KNOB_INSET), kn = th - in * 2, kx = x + in + floorf((tw - kn - in * 2) * a);
    rrect(kx, ty + floorf((th - kn) * 0.5f), kn, kn, kn * 0.5f, fadeA(a > 0.5f ? C_KNOB_ON : off, k));
}

// Il titolo che apre e chiude qualcosa (DESIGN §7): il gruppo di una tabella, la sezione della barra
// laterale, "File aperti" di [z]t. La freccia ˅ (aperto) o › (chiuso) è C_FAINT, C_DIM sotto il mouse; il
// nome C_DIM, C_TEXT sotto il mouse (hot). Il clic è dell'app, che ricorda se è aperto. Le colonne
// dove stanno freccia e nome le decide chi li mette (la tabella: icone e nomi; la barra laterale: la
// freccia a destra); drawFold è il caso semplice, freccia e nome affiancati.
// La freccia, centrata in [x, x + w) × [y, y + h)
[[maybe_unused]] static void drawFoldArrow(float x, float y, float w, float h, bool open, bool hot) {
    drawUiIcon(x, y, w, h, open ? IC_CHEVRON_DOWN : IC_CHEVRON_RIGHT, hot ? C_DIM : C_FAINT);
}
// Il nome da x, con y il bordo alto del testo, accorciato con "…" a maxX; dice dove finisce
[[maybe_unused]] static float drawFoldName(float x, float y, const wchar_t* t, int n, bool hot, float maxX) {
    return drawText(x, y, t, n, hot ? C_TEXT : C_DIM, maxX);
}
// Freccia larga una riga e nome a GAP_XS, centrati nell'altezza h da y; dice dove finisce il nome, e
// x..fine è la larghezza per il clic
[[maybe_unused]] static float drawFold(float x, float y, float h, bool open, bool hot, const std::wstring& t, float maxX) {
    float aw = (float)F.lineH;
    drawFoldArrow(x, y, aw, h, open, hot);
    return drawFoldName(x + aw + px(ui::GAP_XS), y + floorf((h - F.lineH) * 0.5f), t.c_str(), (int)t.size(), hot, maxX);
}

// Testo allineato a destra in [left, right]; se non ci sta, da left con "…"
static void drawTextRight(float left, float right, float y, const wchar_t* s, int n, uint32_t c) {
    float w = (float)textWidth(s, n);
    drawText(w <= right - left ? right - w : left, y, s, n, c, right);
}

// --- la conferma sul posto ---------------------------------------------------------------------
// Lo stato è UI.confirm; l'app dice dove sta la domanda (confirmDraw, confirmAt) e che cosa fa il
// secondo gesto. Le regole sono del motore e uguali in ogni app (docs/core/DESIGN.md §7): la conferma
// si annulla uscendo dall'elemento o dalla finestra (confirmHover), con Esc o con un altro tasto
// (confirmKey), premendo altro (confirmPress). Un tasto tenuto premuto non conta; il secondo clic di
// un doppio clic non conferma. confirmCancel per ciò che l'app sa annullare da sé.

[[maybe_unused]] static bool confirmOn() { return UI.confirm.id >= 0; }
[[maybe_unused]] static bool confirmIs(int id) { return id >= 0 && UI.confirm.id == id; }

// Il primo gesto: id aspetta il secondo (armarne un'altra toglie la prima)
[[maybe_unused]] static void confirmSet(int id) {
    if (UI.confirm.id == id) return;
    UI.confirm.id = id;
    UI.dirty = true;
}

// true se c'era una conferma da annullare
[[maybe_unused]] static bool confirmCancel() {
    if (!confirmOn()) return false;
    UI.confirm = Confirm();
    UI.dirty = true;
    return true;
}

// Il mouse è sull'elemento id (-1: su nessuno, o fuori dalla finestra): un altro elemento annulla
[[maybe_unused]] static void confirmHover(int id) {
    if (confirmOn() && UI.confirm.id != id) confirmCancel();
}

// Un tasto premuto (lp è il lParam di WM_KEYDOWN). Il tasto che conferma lo guarda l'app prima: qui
// arrivano gli altri. true: il tasto è consumato, Esc (che annulla, un livello alla volta) o la
// ripetizione di un tasto tenuto premuto (la conferma vuole una pressione nuova: non annulla e non
// conferma). Ogni altro tasto annulla e prosegue (false): un tasto che deve annullare senza far
// altro (come Invio nei profili, che aprirebbe il profilo) lo consuma l'app prima di chiamare
[[maybe_unused]] static bool confirmKey(UINT vk, LPARAM lp) {
    if (!confirmOn()) return false;
    if (vk == VK_ESCAPE) { confirmCancel(); return true; }
    if (lp & (1 << 30)) return true;
    confirmCancel();
    return false;
}

// Una pressione del mouse: hit è l'elemento colpito (-1 nessuno), onAsk se il punto è sulla domanda
// (confirmAt). true: è il secondo gesto, la conferma è finita e l'app esegue. Altrimenti annulla.
// dbl: è il secondo clic di un doppio clic (WM_LBUTTONDBLCLK): il primo ha armato, questo non conferma
// e non annulla, anche se scivola fuori dalla domanda
[[maybe_unused]] static bool confirmPress(int hit, bool onAsk, bool dbl) {
    if (!confirmOn() || dbl) return false;
    bool yes = hit == UI.confirm.id && onAsk;
    confirmCancel();
    return yes;
}

// La domanda in C_ERR a destra, fino a xRight (il bordo destro libero: l'app accorcia il nome fino a
// lì); alpha per la dissolvenza d'ingresso di una riga. Restituisce l'x da cui comincia, meno GAP_M: il
// nuovo bordo destro
[[maybe_unused]] static float confirmDraw(float xRight, float y, const wchar_t* text, float alpha = 1.0f) {
    int n = (int)wcslen(text);
    float w = (float)textWidth(text, n);
    drawText(xRight - w, y, text, n, fadeA(C_ERR, alpha));
    return xRight - w - px(ui::GAP_M);
}

// Il punto x è sulla domanda disegnata da confirmDraw con lo stesso text e xRight
[[maybe_unused]] static bool confirmAt(float x, float xRight, const wchar_t* text) {
    return x >= xRight - (float)textWidth(text, (int)wcslen(text)) && x < xRight;
}

// --- barre in fondo (in [z]f: della lista, la barra di stato, e dell'anteprima) ----------------
// Le stesse parti in ogni pannello, così si leggono allo stesso modo. Si disegnano da destra: ogni
// funzione riceve il bordo destro libero e restituisce quello per la parte prima. Alte UI.statusH.

// Fondo C_BAR con la linea C_LINE in alto
static void drawBarBand(float x0, float x1, float y, float h) {
    rect(x0, y, x1 - x0, h, C_BAR);
    rect(x0, y, x1 - x0, 1, C_LINE);
}

// Larghezza del blocco della vista: quanto il più largo tra name e i nomi delle viste dell'app (names,
// n). Così cambiando vista le parti prima non si spostano, e due barre una sopra l'altra hanno le parti
// allineate. Un nome più largo (in [z]f "Informazioni", nell'anteprima) allarga solo il suo blocco
static float barViewW(const wchar_t* name, const wchar_t* const* names, int n) {
    float tw = (float)textWidth(name, (int)wcslen(name));
    for (int i = 0; i < n; i++) tw = std::max(tw, (float)textWidth(names[i], (int)wcslen(names[i])));
    float pad = px(ui::GAP_S);
    return pad + (float)F.lineH + px(ui::GAP_S) + tw + pad;
}

// La vista: icona in C_FAINT e nome in C_DIM, largo w; hover > 0 ne disegna il fondo (solo dove si
// clicca). Prima, a GAP_M, la barretta verticale che la separa dai dati (sep: solo se ci sono)
static float drawBarView(float right, float y0, float w, uint32_t icon, const wchar_t* name, float hover, bool sep) {
    float fy = y0 + px(ui::GAP_XS), fh = UI.statusH - px(ui::GAP_XS) * 2;
    float iw = (float)F.lineH, pad = px(ui::GAP_S), x = right - w;
    if (hover > 0) rrect(x, fy, w, fh, px(ui::R_S), fadeA(C_HOVER, hover));
    drawUiIcon(x + pad, y0, iw, UI.statusH, icon, C_FAINT);
    drawText(x + pad + iw + px(ui::GAP_S), y0 + floorf((UI.statusH - F.lineH) * 0.5f), name, (int)wcslen(name), C_DIM);
    float bar = x - px(ui::GAP_M);
    if (sep) rect(bar, fy + px(ui::GAP_XS), 1, fh - px(ui::GAP_XS) * 2, C_LINE);
    return bar - px(ui::GAP_L);
}

// Un contatore: l'icona (IC_*) in C_FAINT e il numero in C_DIM, con il punto delle migliaia; more:
// il conto si è fermato prima della fine, il numero è un minimo e ha un "+". Due contatori di fila
// (in [z]f cartelle e file) stanno a GAP_L: right del secondo è il valore restituito meno GAP_L
static float drawBarCount(float right, float y0, uint32_t icon, int n, bool more) {
    wchar_t s[24];
    int sn = _snwprintf(s, 23, L"%s%s", withThousands((uint64_t)n).c_str(), more ? L"+" : L"");
    float iw = (float)F.lineH, ig = px(ui::GAP_S), y = y0 + floorf((UI.statusH - F.lineH) * 0.5f);
    float x = right - (iw + ig + textWidth(s, sn));
    drawUiIcon(x, y0, iw, UI.statusH, icon, C_FAINT);
    drawText(x + iw + ig, y, s, sn, C_DIM);
    return x;
}
