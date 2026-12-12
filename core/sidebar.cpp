// La barra laterale (docs/core/DESIGN.md §7, "Barra laterale"): la colonna a sinistra della finestra,
// dalle righe in alto fino in fondo, con titoli di sezione e voci. Il motore ha lo stato (UI.sidebar:
// aperta, larghezza scelta, scorrimento, elemento sotto il mouse con la dissolvenza), la superficie
// col bordo, il titolo con la freccia, la voce (fondo della corrente e dell'hover, pillola, icona,
// testo a destra, barra d'uso, nome) e il bordo per il gesto dei bordi del motore.
// Il contenuto è dell'app: quali sezioni e voci, in che ordine, gli indici di hover, l'hit test (con
// sidebarContentY, sidebarSectionH e UI.sidebar.itemH) e ciò che una voce ha in più, disegnato tra la
// voce e il nome (in [z]f il cestino dei preferiti, "Togli?", il glifo "non raggiungibile").
// Dopo core/table-cols.cpp (tableEdgeSet). [[maybe_unused]]: un'app può non usarle tutte (in [z]t niente
// nota né freccia di una voce), e zig avviserebbe.

// La larghezza massima: una parte della finestra e quello che lascia keep (lo spazio che serve
// all'app a destra; in [z]f il minimo dei riquadri), mai sotto SIDE_MIN. Si ferma lei, non l'app
[[maybe_unused]] static float sidebarMaxW(float keep) {
    return std::max(px(ui::SIDE_MIN), std::min(floorf(G.w * ui::SIDE_MAX), (float)G.w - keep));
}

// A ogni layout: la barra da top a bottom, le voci alte una riga; keep come in sidebarMaxW
[[maybe_unused]] static void sidebarLayout(float top, float bottom, float keep) {
    Sidebar& s = UI.sidebar;
    s.top = top;
    s.bottom = bottom;
    s.itemH = UI.rowH;
    s.maxW = sidebarMaxW(keep);
    s.w = s.visible ? std::min(px(s.width), s.maxW) : 0;
}

// Aprire o nascondere (in [z]f ▯ e la sua scorciatoia): l'app rifà poi il suo layout
[[maybe_unused]] static void sidebarShow(bool on) {
    Sidebar& s = UI.sidebar;
    if (s.visible == on) return;
    s.visible = on;
    s.hover = -1;
    hoverFadeMoved(s.fade, -1);
    settingsSave();
    UI.dirty = true;
}

[[maybe_unused]] static float sidebarSectionH() { return floorf(UI.sidebar.itemH * ui::SIDE_SECTION_H); }
// Dove comincia il contenuto, con lo scorrimento: la prima sezione dell'app sta qui
[[maybe_unused]] static float sidebarContentY() { return UI.sidebar.top - floorf(UI.sidebar.scroll); }
// La colonna delle frecce dei titoli, a destra: anche quella di una voce che apre un ramo (in [z]f
// "Questo PC") e degli elementi che l'app mette in fondo alla voce
[[maybe_unused]] static float sidebarChevronX() { return UI.sidebar.w - 1 - px(ui::SIDE_PAD) - F.lineH; }

// Il punto è sulla barra (sotto le righe in alto; a barra nascosta mai)
[[maybe_unused]] static bool sidebarIn(int x, int y) {
    const Sidebar& s = UI.sidebar;
    return x >= 0 && x < s.w && y >= s.top && y < s.bottom;
}

// --- scorrimento: contentH è l'altezza di tutto il contenuto, che conosce l'app ---------------------
[[maybe_unused]] static float sidebarScrollMax(float contentH) {
    return std::max(0.0f, contentH - (UI.sidebar.bottom - UI.sidebar.top));
}
// Il contenuto è cambiato (una sezione chiusa, voci tolte): lo scorrimento resta dentro
[[maybe_unused]] static void sidebarScrollClamp(float contentH) {
    Sidebar& s = UI.sidebar;
    s.scroll = std::max(0.0f, std::min(s.scroll, sidebarScrollMax(contentH)));
}
// La rotellina (lines scatti, in su positivi) sopra la barra la scorre: true se era sopra. L'hover
// della voce ora sotto il mouse lo rifà l'app
[[maybe_unused]] static bool sidebarWheel(int x, int y, float lines, float contentH) {
    if (!sidebarIn(x, y)) return false;
    Sidebar& s = UI.sidebar;
    s.scroll = std::min(sidebarScrollMax(contentH), std::max(0.0f, s.scroll - lines * s.itemH * ui::WHEEL_LINES));
    UI.dirty = true;
    return true;
}

// L'elemento sotto il mouse (l'indice dell'app, -1 nessuno)
[[maybe_unused]] static void sidebarHoverSet(int h) {
    if (h == UI.sidebar.hover) return;
    UI.sidebar.hover = h;
    UI.dirty = true;
}

// --- il bordo: si trascina con il gesto dei bordi del motore (tableDragStart/Move/End) -------------
// L'E dell'app, per il suo indice del bordo della barra, dà chosen = sidebarChosen(), shown =
// sidebarShown(), before = true (il bordo sta a destra di ciò che comanda), set = sidebarWidthSet e
// poi il suo layout. Per tutta l'altezza della barra, COL_GRIP per lato
[[maybe_unused]] static bool sidebarEdgeAt(int x, int y) {
    const Sidebar& s = UI.sidebar;
    float grip = px(ui::COL_GRIP);
    return s.w > 0 && y >= s.top && y < s.bottom && x >= s.w - grip && x < s.w + grip;
}
[[maybe_unused]] static float& sidebarChosen() { return UI.sidebar.width; }
[[maybe_unused]] static float sidebarShown() { return UI.sidebar.w; }
[[maybe_unused]] static void sidebarWidthSet(float w) {
    UI.sidebar.w = tableEdgeSet(UI.sidebar.width, w, px(ui::SIDE_MIN), UI.sidebar.maxW);
}
// Doppio clic sul bordo: la larghezza predefinita
[[maybe_unused]] static void sidebarEdgeReset() {
    UI.sidebar.width = ui::SIDE_W;
    settingsSave();
    UI.dirty = true;
}

// --- disegno ---------------------------------------------------------------------------------------
// La penna scende lungo la barra: ogni sezione, voce o nota la sposta in basso della sua altezza;
// lo spazio tra due gruppi l'app lo aggiunge a y (in [z]f GAP_L prima di "Questo PC")
struct SidebarPen { float y, w, pad; };

// La superficie fino in fondo, il bordo a destra (C_SEL_EDGE mentre si trascina: edgeHot) e la
// dissolvenza dell'hover. Prima di tutto il resto della barra
[[maybe_unused]] static SidebarPen sidebarDrawBegin(double dt, bool edgeHot) {
    Sidebar& s = UI.sidebar;
    float h = s.bottom - s.top;
    rect(0, s.top, s.w, h, C_TABBAR);
    rect(s.w - 1, s.top, 1, h, edgeHot ? C_SEL_EDGE : C_LINE);
    hoverFadeUpdate(s.fade, s.hover, dt);
    return SidebarPen{ sidebarContentY(), s.w - 1, px(ui::SIDE_PAD) };
}

[[maybe_unused]] static bool sidebarSeen(float y, float h) { return y + h > UI.sidebar.top && y < UI.sidebar.bottom; }

// La freccia ˅ (aperto) o › (chiuso) nella colonna delle frecce, alta h da y: C_FAINT, C_DIM sotto il mouse
[[maybe_unused]] static void sidebarChevron(float y, float h, bool open, bool hot) {
    drawFoldArrow(sidebarChevronX(), y, (float)F.lineH, h, open, hot);
}

// Il titolo di una sezione: il nome in C_DIM (C_TEXT sotto il mouse) e la freccia; il clic lo
// gestisce l'app (apre o chiude, e lo ricorda)
[[maybe_unused]] static void sidebarSection(SidebarPen& p, const wchar_t* t, bool hot, bool open) {
    float sh = sidebarSectionH();
    if (sidebarSeen(p.y, sh)) {
        float off = floorf((sh - F.lineH) * 0.5f) + px(ui::GAP_XS);
        drawFoldName(p.pad, p.y + off, t, (int)wcslen(t), hot, p.w - p.pad - UI.rowH);
        sidebarChevron(p.y + px(ui::GAP_XS), sh, open, hot);
    }
    p.y += sh;
}

// Una riga di sola nota in C_DIM (in [z]f i preferiti vuoti: la scorciatoia che li aggiunge)
[[maybe_unused]] static void sidebarNote(SidebarPen& p, const std::wstring& t, float indent = 0) {
    Sidebar& s = UI.sidebar;
    if (sidebarSeen(p.y, s.itemH)) drawText(p.pad + indent, p.y + floorf((s.itemH - F.lineH) * 0.5f), t, C_DIM, p.w - p.pad);
    p.y += s.itemH;
}

// Una voce. id è l'indice dell'app (hover e dissolvenza); right, dove finisce lo spazio del testo (0:
// fino al margine; in [z]f "Questo PC" lo ferma prima della sua freccia). La corrente ha il fondo
// C_SEL e la pillola; parent (la voce contiene la corrente: in [z]f l'unità della cartella aperta)
// solo la pillola, attenuata. rightText in C_DIM a destra (in [z]f lo spazio libero), used da 0 a 1:
// la barra d'uso sotto il nome (C_ERR oltre USE_FULL; < 0 nessuna). keepTail: le lettere finali del nome
// che restano anche quando non ci sta (drawTextKeepTail; in [z]f " (C:)")
struct SidebarRow {
    int id = -1;
    const IconEntry* icon = nullptr;
    uint32_t iconCol = 0;       // 0: C_ICON
    float indent = 0, right = 0;
    bool current = false, parent = false;
    std::wstring rightText;
    float used = -1;
    int keepTail = 0;
};
// Dove l'app disegna ciò che la voce ha in più: y della voce, il testo da textOff, il nome finisce
// a right (l'app lo sposta a sinistra di ciò che mette in fondo)
struct SidebarRowAt { float y, textOff, right; };

// extra(SidebarRowAt&) disegna ciò che è dell'app, dopo la voce e prima del nome (non chiamato per
// una voce fuori vista)
template <class Extra> static void sidebarRow(SidebarPen& p, const SidebarRow& r, const std::wstring& label, Extra&& extra) {
    Sidebar& s = UI.sidebar;
    float ih = s.itemH;
    if (!sidebarSeen(p.y, ih)) { p.y += ih; return; }
    float y = p.y, textOff = floorf((ih - F.lineH) * 0.5f);
    float bx = px(ui::GAP_S), bw = p.w - px(ui::GAP_M), br = px(ui::R_S);
    float ha = hoverAlpha(s.fade, r.id);
    if (r.current) rrect(bx, y, bw, ih, br, C_SEL);
    else if (ha > 0) rrect(bx, y, bw, ih, br, fadeA(C_HOVER, ha));
    if (r.current || r.parent) { // la pillola, come la navigazione di Windows 11
        float pw = px(ui::PILL_W), ph = floorf(ih * 0.5f);
        rrect(bx, y + floorf((ih - ph) * 0.5f), pw, ph, pw * 0.5f, r.current ? C_SEL_EDGE : C_SEL_EDGE_PARENT);
    }
    float iconS = (float)I.size;
    if (r.icon) drawIcon(p.pad + r.indent, y + floorf((ih - iconS) * 0.5f), *r.icon, r.iconCol ? r.iconCol : C_ICON);
    float tx = p.pad + r.indent + iconS + px(ui::GAP_M);
    SidebarRowAt at{ y, textOff, r.right > 0 ? r.right : p.w - p.pad };
    bool bar = r.used >= 0;
    float lift = bar ? px(ui::GAP_XS) : 0; // il testo sale per lasciare posto alla barra d'uso
    if (!r.rightText.empty()) {
        int n = (int)r.rightText.size();
        float fw = (float)textWidth(r.rightText.c_str(), n);
        drawText(at.right - fw, y + textOff - lift, r.rightText.c_str(), n, r.current ? C_DIM_SEL : C_DIM);
        at.right -= fw + px(ui::GAP_M);
    }
    if (bar) { // dal nome al margine, estremità arrotondate
        float bw2 = p.w - p.pad - tx, bh = std::max(1.0f, px(ui::EDGE)), by = y + ih - bh - px(ui::GAP_XS);
        float used = std::min(1.0f, r.used);
        rrect(tx, by, bw2, bh, bh * 0.5f, C_LINE);
        rrect(tx, by, std::max(bh, floorf(bw2 * used)), bh, bh * 0.5f, used > ui::USE_FULL ? C_ERR : C_SCROLL);
    }
    extra(at);
    drawTextKeepTail(tx, y + textOff - lift, label, r.keepTail, r.current ? C_TEXT : C_DIM, at.right);
    p.y += ih;
}
[[maybe_unused]] static void sidebarRow(SidebarPen& p, const SidebarRow& r, const std::wstring& label) {
    sidebarRow(p, r, label, [](SidebarRowAt&) {});
}
