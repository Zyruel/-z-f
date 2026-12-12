// [z]f — i pulsanti di [z]f nella cornice: le schede stanno nella barra del titolo.
//
//   [⚙][▤ profilo ˅][▯]│[scheda][scheda][+]   ·····trascina·····   [–][□][×]
//    [←][→][↑]  Questo PC › Disco locale (C:) › Users               [☆][˅][◨]
//
// La barra del titolo è della finestra (opzioni, profili, barra laterale, schede, pulsanti di
// sistema); la riga del percorso di quello che si guarda (navigazione, preferito, anteprima). ◨ apre
// e chiude l'anteprima dove sta; ˅ accanto, come la metà di un pulsante doppio, apre il menu della
// posizione (a destra o in basso).
//
// La cornice (area non client, pulsanti di sistema – □ ×, menu di sistema, icona della finestra) è
// del motore: core/chrome.cpp. Qui i pulsanti di [z]f e ciò che dice al motore quali punti della
// barra del titolo sono suoi (appTitleHit).

// La vista (Dettagli, Elenco, Icone) non è qui: sta nella barra di stato, accanto ai contatori
enum ChromeId { CH_OPTIONS = CH_APP,                                    // barra del titolo (CH_MIN, CH_MAX, CH_CLOSE: del motore)
               CH_SIDEBAR,                                              // barra del titolo, dopo i profili: la barra laterale
               CH_BACK, CH_FWD, CH_UP,                                  // riga del percorso, a sinistra
               CH_STAR, CH_PREVIEW_POS, CH_PREVIEW,                     // a destra
               CH_PROFILE };                                            // barra del titolo, dopo ⚙: i profili

// Rettangoli dei pulsanti (coordinate client). Quelli della barra del titolo (⚙, profili, ▯, – □ ×)
// sono della finestra: in alto a sinistra e in alto a destra, in qualunque riquadro. Quelli della
// riga del percorso sono del riquadro di App (DESIGN §7)
static bool chromeRect(int id, float& x, float& y, float& w, float& h) {
    float X1 = A.rowX1;
    switch (id) {
    case CH_OPTIONS: x = 0;                y = 0; w = A.btnW; h = A.tabH; return true;
    case CH_PROFILE: x = A.btnW;           y = 0; w = A.profW; h = A.tabH; return true;
    case CH_SIDEBAR: x = A.btnW + A.profW; y = 0; w = A.btnW; h = A.tabH; return true; // dopo i profili
    case CH_BACK: case CH_FWD: case CH_UP: // a sinistra: ← → ↑
        x = A.rowX0 + px(ui::GAP_S) + (id - CH_BACK) * A.navW; y = A.pathY + floorf((A.topH - A.rowH) * 0.5f);
        w = A.navW; h = A.rowH; return true;
    case CH_STAR: case CH_PREVIEW_POS: case CH_PREVIEW: // a destra: ☆ ˅ ◨ (˅ più stretto)
        y = A.pathY + floorf((A.topH - A.rowH) * 0.5f);
        h = A.rowH;
        w = id == CH_PREVIEW_POS ? A.navMenuW : A.navW;
        x = X1 - px(ui::GAP_S) - A.navW;
        if (id != CH_PREVIEW) x -= A.navMenuW;
        if (id == CH_STAR) x -= A.navW;
        return true;
    }
    return chromeSysRect(id, x, y, w, h); // – □ ×
}

static int chromeHit(int px_, int py) {
    for (int id = CH_MIN; id <= CH_PROFILE; id++) {
        float x, y, w, h;
        if (chromeRect(id, x, y, w, h) && px_ >= x && px_ < x + w && py >= y && py < y + h) return id;
    }
    return CH_NONE;
}

static bool chromeEnabled(int id) {
    switch (id) {
    case CH_BACK: return !A.back.empty();
    case CH_FWD:  return !A.fwd.empty();
    case CH_UP:   return A.cur && !A.cur->path.empty() && !uncShareRoot(A.cur->path);
    case CH_STAR: return A.cur && !A.cur->path.empty();
    }
    return true;
}

static int favIndex(const std::wstring& path); // sidebar.cpp

// ▯, Ctrl+B, opzioni: mostra o nasconde la barra laterale (la lista si sposta: niente hover vecchio)
static void sidebarToggle() {
    A.hover = -1;
    // sidebarShow salva e toglie l'hover della barra; una finestra stretta non ha posto per la barra e
    // per la fila di schede: si allarga
    sidebarShow(!A.sidebar.visible);
    if (A.sidebar.visible && !g_inPane && !g_paneOther) panesFit();
}

static void chromeExec(int id) {
    if (!chromeEnabled(id)) return;
    switch (id) {
    case CH_OPTIONS: optionsOpen(); break;
    case CH_PROFILE: profMenuOpen(false); break;
    case CH_SIDEBAR: sidebarToggle(); break;
    case CH_MIN: case CH_MAX: case CH_CLOSE: chromeSysExec(id); break;
    case CH_BACK:    goBack(); break;
    case CH_FWD:     goForward(); break;
    case CH_UP:      goUp(); break;
    case CH_STAR:    favToggle(A.cur->path); break;
    case CH_PREVIEW: previewToggle(); break;
    case CH_PREVIEW_POS: { // sotto il pulsante, allineato al suo bordo destro
        float x, y, w, h;
        chromeRect(id, x, y, w, h);
        menuOpenPreview(x + w, y + h);
        break;
    }
    }
    A.dirty = true;
}

// --- i richiami della cornice del motore (core/chrome.cpp) -----------------------------------
// Un punto della barra del titolo che è di [z]f (il resto è spazio vuoto, per trascinare la finestra):
// i suoi pulsanti; nelle file in alto di tutti i riquadri, le schede di quello sotto il punto, anche
// non attivo (le guarda nel suo PaneOn), e il bordo tra due riquadri, che si trascina
static bool appTitleHit(int x, int y) {
    if (chromeHit(x, y) != CH_NONE) return true;
    if (paneEdgeAt(x, y) >= 0) return true;
    int k = paneAt(x, y);
    bool closeHit, plusHit;
    PaneOn on(k);
    return tabHit(x, y, &closeHit, &plusHit) >= 0 || plusHit;
}

// Il mouse si muove nella barra del titolo fuori dall'area client, o ne esce: le schede tornano alla
// loro larghezza quando il mouse lascia la barra (dai pulsanti di sistema al bordo destro nessuna uscita in mezzo)
static void appTitleNcMouse() { titleHoldCheck(); }

// --- disegno ---------------------------------------------------------------------------
// Il fondo di un pulsante della barra sotto il mouse (a, dissolvenza): arrotondato e rientrato di
// GAP_XS; ⚙, profili, "+" delle schede, i pulsanti della barra degli strumenti e i glifi della
// tendina dei profili. Quelli di sistema sono a filo (drawChromeSys)
static void drawChromeBg(float x, float y, float w, float h, uint32_t col, float a) {
    float g = px(ui::GAP_XS);
    rrect(x + g, y + g, w - g * 2, h - g * 2, px(ui::R_S), fadeA(col, a));
}

static void drawChromeButton(int id, bool toolbar) {
    float x, y, w, h;
    if (!chromeRect(id, x, y, w, h)) return;
    bool en = chromeEnabled(id);
    // Nella riga del percorso di un riquadro non attivo niente hover né menu: sono del riquadro attivo
    bool live = !toolbar || !g_paneOther;
    float a = en && live ? hoverAlpha(CH.fade, id) : 0;
    if (CH.pressed == id && en && live) a = 1;
    if (id == CH_PREVIEW_POS && live && A.menu.open && A.menu.kind == MENU_PREVIEW_POS) a = 1; // col suo menu aperto, come "›" nel percorso
    if (a > 0) drawChromeBg(x, y, w, h, toolbar ? C_HOVER : C_HOVER_STRONG, a);
    uint32_t col = !en ? C_FAINT : (toolbar ? C_DIM : C_TEXT);
    uint32_t cp = 0;
    switch (id) {
    case CH_OPTIONS: cp = IC_SETTINGS; break;
    case CH_SIDEBAR: cp = IC_SIDEBAR; col = A.sidebar.visible ? C_TEXT : C_DIM; break; // aperta: come ◨ con l'anteprima
    case CH_BACK:    cp = IC_BACK; break;
    case CH_FWD:     cp = IC_FORWARD; break;
    case CH_UP:      cp = IC_UP; break;
    case CH_STAR: {
        bool fav = A.cur && favIndex(A.cur->path) >= 0;
        cp = fav ? IC_STAR_FILL : IC_STAR;
        if (fav) col = C_ACCENT;
        break;
    }
    case CH_PREVIEW: // il lato dove sta; aperta: come ▯ con la barra laterale (nella barra del titolo)
        cp = A.prevBottom ? IC_PREVIEW_BOTTOM : IC_PREVIEW;
        if (A.prevOpen) col = C_TEXT;
        break;
    case CH_PREVIEW_POS: cp = IC_CHEVRON_DOWN; break;
    }
    drawUiIcon(x, y, w, h, cp, col);
    if (id == CH_OPTIONS && updBadge()) { // versione nuova pronta: un pallino su ⚙, le opzioni dicono "Aggiorna"
        float b = px(ui::BADGE), in = px(ui::BADGE_INSET);
        rrect(floorf(x + w - in - b * 0.5f), floorf(y + in - b * 0.5f), b, b, b * 0.5f, C_ACCENT);
    }
}

// Profili: [icona nome ˅], con il fondo dei pulsanti sotto il mouse e a tendina aperta (come ˅
// accanto a ◨). Senza profilo in uso (o senza spazio per il nome), solo icona e ˅
static void drawChromeProfile() {
    float x, y, w, h;
    chromeRect(CH_PROFILE, x, y, w, h);
    float a = hoverAlpha(CH.fade, CH_PROFILE);
    if (A.menu.open && A.menu.kind == MENU_PROFILE) a = 1;
    if (a > 0) drawChromeBg(x, y, w, h, C_HOVER_STRONG, a);
    float iw = (float)F.lineH, cx = x + px(ui::GAP_S);
    drawUiIcon(cx, y, iw, h, IC_PROFILE, C_TEXT);
    cx += iw;
    if (A.profNameW > 0) { // la larghezza la decide titleLayout, con lo spazio della barra laterale (e le schede aperte, se è nascosta)
        cx += px(ui::GAP_S);
        drawText(cx, y + floorf((h - F.lineH) * 0.5f), A.profile.c_str(), (int)A.profile.size(), C_TEXT, cx + A.profNameW);
        cx += A.profNameW;
    }
    drawUiIcon(cx + px(ui::GAP_XS), y, iw, h, IC_CHEVRON_DOWN, C_DIM);
}

static void drawChromeTitle(double dt) {
    chromeFrame(dt); // la dissolvenza dell'hover, di tutti i pulsanti della cornice
    drawChromeButton(CH_OPTIONS, false);
    drawChromeProfile();
    drawChromeButton(CH_SIDEBAR, false);
    drawChromeSys(); // – □ ×
}

static void drawChromeToolbar() {
    drawChromeButton(CH_BACK, true);
    drawChromeButton(CH_FWD, true);
    drawChromeButton(CH_UP, true);
    drawChromeButton(CH_STAR, true);
    drawChromeButton(CH_PREVIEW_POS, true);
    drawChromeButton(CH_PREVIEW, true);
}
