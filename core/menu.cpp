// Il menu della suite: disegnato come il resto dell'interfaccia, si apre in un frame (UI.menu,
// docs/core/DESIGN.md, "Menu"). Il motore lo misura, lo mette nella finestra, lo scorre, lo disegna e
// ne segue mouse e tastiera; le voci le mette l'app (menuAdd, menuSep, poi menuPlace) e la scelta la
// esegue l'app (appMenuExec). Le voci con una parte disegnata dall'app: appMenuItemDraw.

static thread_local bool g_menuByKey = false; // la voce che si sta eseguendo è stata scelta da tastiera (menuKey)

static void menuClose() {
    if (!UI.menu.open) return;
    UI.menu.open = false;
    UI.menu.pressed = false;
    UI.dirty = true;
    if (UI.menuWin) PostMessageW(UI.hwnd, WM_CLOSE, 0, 0); // una finestra che è solo un menu: chiuso il menu, chiude
}

// Un menu che scorre mostra le voci che stanno nella sua altezza. I separatori sono più bassi delle
// voci, così quante voci si vedono dipende da dove si è scorso: si contano a ogni passo
static float menuItemH(int i) { const PopupMenu& m = UI.menu; return m.items[i].id ? m.ih : m.sepH; }
static int menuFitFrom(int first) { // quante voci da first stanno nel menu
    const PopupMenu& m = UI.menu;
    float room = m.h - m.vpad * 2 + 0.5f, h = 0;
    int i = first;
    for (; i < (int)m.items.size() && h + menuItemH(i) <= room; i++) h += menuItemH(i);
    return std::max(1, i - first);
}
static int menuFirstFor(int last) { // la prima voce da cui si vede fino a last compresa
    const PopupMenu& m = UI.menu;
    float room = m.h - m.vpad * 2 + 0.5f, h = menuItemH(last);
    int first = last;
    while (first > 0 && h + menuItemH(first - 1) <= room) h += menuItemH(--first);
    return first;
}

// Un menu scorso non comincia con un separatore (una linea come prima riga): si va alla voce dopo,
// o, salendo (up), a quella prima, altrimenti la rotellina in su si fermerebbe sul separatore
static int menuTopAt(int first, bool up) {
    const PopupMenu& m = UI.menu;
    int n = (int)m.items.size();
    if (first <= 0 || first >= n || m.items[first].id) return first;
    return up ? first - 1 : std::min(first + 1, n - 1); // due separatori di fila non ci sono (menuSep)
}
static int menuMaxFirst() { return menuTopAt(menuFirstFor((int)UI.menu.items.size() - 1), false); }

// Altezza in pixel delle voci da a (compresa) a b (esclusa)
static float menuSpanH(int a, int b) {
    float h = 0;
    for (int i = a; i < b; i++) h += menuItemH(i);
    return h;
}

// La barra di scorrimento (drawMenu) in pixel: le voci visibili cambiano scorrendo, perché i
// separatori sono più bassi, e contate in voci il cursore cambierebbe lunghezza. La parte visibile è
// quella dell'ultima posizione, così il cursore è lungo sempre uguale e in fondo arriva in fondo.
// Totale e ultima pagina li calcola menuPlace (menuScrollMeasure): non cambiano scorrendo
static void menuScrollMeasure() {
    PopupMenu& m = UI.menu;
    m.allH = menuSpanH(0, (int)m.items.size());
    m.lastPageH = m.allH - menuSpanH(0, menuMaxFirst());
}
static void menuScrollPx(float& first, float& visible, float& n) {
    const PopupMenu& m = UI.menu;
    n = m.allH;
    first = m.visible < (int)m.items.size() ? menuSpanH(0, m.first) : 0; // solo un menu che scorre
    visible = m.lastPageH;
}

// La voce sotto il cursore da tastiera resta nella parte visibile di un menu che scorre
static void menuEnsureVisible() {
    PopupMenu& m = UI.menu;
    if (m.items.empty()) return;
    if (m.hot >= 0 && m.hot < m.first) m.first = m.hot;
    else if (m.hot >= m.first + m.visible) m.first = menuTopAt(menuFirstFor(m.hot), false);
    m.first = std::max(0, std::min(m.first, menuMaxFirst()));
    m.visible = menuFitFrom(m.first);
}

// Rotellina sopra un menu che scorre
static void menuScroll(int lines) {
    PopupMenu& m = UI.menu;
    int maxFirst = menuMaxFirst();
    m.first = std::min(maxFirst, menuTopAt(std::max(0, std::min(maxFirst, m.first + lines)), lines < 0));
    m.visible = menuFitFrom(m.first);
    UI.dirty = true;
}

// La scorciatoia accanto alla voce viene dalla tabella delle scorciatoie dell'app (shortcutFor). note:
// testo al posto della scorciatoia, per uno stato ("attivo")
static void menuAdd(const wchar_t* label, int id, bool enabled = true, const wchar_t* note = nullptr) {
    UI.menu.items.push_back(MenuItem{ label, note ? note : shortcutFor(id), id, enabled });
}
static void menuSep() {
    if (!UI.menu.items.empty() && UI.menu.items.back().id != 0) UI.menu.items.push_back(MenuItem{ L"", L"", 0, false });
}

// Le voci sono pronte: il menu si misura e si apre in (cx, cy), nella finestra. fromKeyboard: la voce
// attiva è quella scelta da chi apre il menu, o la prima attiva. t0: quando è cominciata l'apertura (F12)
static void menuPlace(float cx, float cy, bool fromKeyboard, double t0) {
    PopupMenu& m = UI.menu;
    m.ih = UI.rowH;
    m.sepH = px(ui::MENU_SEP);
    m.pad = px(ui::MENU_PAD_X);
    m.vpad = px(ui::MENU_PAD_Y);
    float lw = 0, kw = 0, h = m.vpad * 2;
    bool icons = false, seps = false;
    for (const MenuItem& it : m.items) {
        if (!it.id) { h += m.sepH; seps = true; continue; }
        lw = std::max(lw, (float)textWidth(it.label, (int)wcslen(it.label)));
        kw = std::max(kw, (float)textWidth(it.keys, (int)wcslen(it.keys)));
        if (it.icon) icons = true;
        h += m.ih;
    }
    m.iconW = icons ? (float)I.size + px(ui::GAP_M) : 0;
    m.w = floorf(std::min((float)G.w - px(ui::GAP_S), lw + kw + m.iconW + m.pad * 2 + (kw > 0 ? px(ui::MENU_KEYS_GAP) : 0)));
    // Troppe voci per la finestra: si mostrano quelle che stanno e si scorre (voce per voce). Senza
    // separatori il menu è alto un numero intero di voci; con i separatori quante se ne vedono cambia
    // scorrendo (menuFitFrom) e il menu prende tutta l'altezza che ha
    m.first = 0;
    m.visible = (int)m.items.size();
    float below = G.h - px(ui::GAP_S) - cy, above = cy - px(ui::GAP_S), avail = std::max(below, above);
    if (h > avail) h = seps ? floorf(avail) : std::max(1, (int)((avail - m.vpad * 2) / m.ih)) * m.ih + m.vpad * 2;
    m.h = h;
    m.visible = menuFitFrom(0);
    menuScrollMeasure();
    // Dentro la finestra: se non c'è spazio sotto si apre verso l'alto, a destra verso sinistra
    float edge = px(ui::GAP_XS); // mai a filo del bordo della finestra
    m.x = cx + m.w > G.w - edge ? std::max(edge, cx - m.w) : cx;
    m.y = cy + m.h > G.h - edge ? std::max(edge, cy - m.h) : cy;
    m.x = floorf(m.x);
    m.y = floorf(m.y);
    // Da tastiera resta la voce scelta da chi apre il menu; m.hot = -1 per la prima attiva
    if (!fromKeyboard) m.hot = -1;
    if (fromKeyboard && m.hot < 0)
        for (int i = 0; i < (int)m.items.size(); i++) if (m.items[i].id && m.items[i].enabled) { m.hot = i; break; }
    menuEnsureVisible();
    m.open = true;
    m.openedAt = nowMs();
    m.fade = HoverFade(); // le voci del menu di prima non sono queste
    m.pressed = false;
    appMenuOpened();
    UI.dirty = true;
    UI.ourMenuMs = nowMs() - t0;
}

static bool menuInside(int x, int y) {
    const PopupMenu& m = UI.menu;
    return x >= m.x && x < m.x + m.w && y >= m.y && y < m.y + m.h;
}

// Indice della voce sotto il punto (solo voci attive), -1 altrimenti
static int menuHit(int x, int y) {
    const PopupMenu& m = UI.menu;
    if (!menuInside(x, y)) return -1;
    float yy = m.y + m.vpad;
    for (int i = m.first; i < m.first + m.visible && i < (int)m.items.size(); i++) {
        float hh = m.items[i].id ? m.ih : m.sepH;
        if (y >= yy && y < yy + hh) return (m.items[i].id && m.items[i].enabled) ? i : -1;
        yy += hh;
    }
    return -1;
}

// La voce i è stata scelta (clic o Invio): se è una voce attiva, la esegue l'app
static void menuExec(int i) {
    const PopupMenu& m = UI.menu;
    if (i < 0 || i >= (int)m.items.size() || !m.items[i].id || !m.items[i].enabled) return;
    appMenuExec(i);
}

static void menuKey(WPARAM vk) {
    // Un modificatore da solo non è una scelta: Shift premuto per "Sposta nel Cestino" al clic
    // chiudeva il menu, e il clic finiva nella lista come Shift+clic. Alt da solo arriva qui solo
    // con Ctrl (WM_KEYDOWN); senza, è WM_SYSKEYDOWN e non passa da qui
    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU) return;
    PopupMenu& m = UI.menu;
    if (appMenuKey(vk)) return; // un menu con una parte dell'app (in [z]f la casella del nome di un profilo)
    int n = (int)m.items.size();
    if (vk == VK_UP || vk == VK_DOWN) {
        int d = vk == VK_DOWN ? 1 : -1, i = m.hot;
        for (int k = 0; k < n; k++) {
            i = (i + d + n) % n;
            if (m.items[i].id && m.items[i].enabled) { m.hot = i; break; }
        }
        menuEnsureVisible();
        UI.dirty = true;
    } else if (vk == VK_PRIOR || vk == VK_NEXT || vk == VK_HOME || vk == VK_END) {
        int step = vk == VK_PRIOR ? -m.visible : vk == VK_NEXT ? m.visible : vk == VK_HOME ? -n : n;
        int i = std::max(0, std::min(n - 1, (m.hot < 0 ? 0 : m.hot) + step));
        // Su un separatore o una voce spenta: la prima voce attiva nella direzione del passo, se no
        // in quella opposta (all'estremo del menu). Senza, PagGiù lì non faceva niente
        int d = step > 0 ? 1 : -1, j = i;
        while (j >= 0 && j < n && !(m.items[j].id && m.items[j].enabled)) j += d;
        if (j < 0 || j >= n) for (j = i; j >= 0 && j < n && !(m.items[j].id && m.items[j].enabled); j -= d) {}
        if (j >= 0 && j < n) m.hot = j;
        menuEnsureVisible();
        UI.dirty = true;
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        g_menuByKey = true;
        menuExec(m.hot);
        g_menuByKey = false;
    } else {
        menuClose(); // Esc o qualsiasi altro tasto che non sia un modificatore
    }
}

static void drawMenu(double dt) {
    PopupMenu& m = UI.menu;
    hoverFadeUpdate(m.fade, m.hot, dt);
    appMenuFrame(dt);
    PanelEnter e = panelEnter(m.openedAt, ui::DUR_MENU);
    float k = e.k;
    float textOff = floorf((m.ih - F.lineH) * 0.5f);
    float my = m.y - e.dy;
    drawPanel(m.x, my, m.w, m.h, px(ui::R_M), k);
    float y = my + m.vpad;
    int end = std::min((int)m.items.size(), m.first + m.visible);
    for (int i = m.first; i < end; i++) {
        const MenuItem& it = m.items[i];
        if (!it.id) {
            rect(m.x + m.pad * 0.5f, y + floorf(m.sepH * 0.5f), m.w - m.pad, 1, fadeA(C_LINE, k));
            y += m.sepH;
            continue;
        }
        int kn = (int)wcslen(it.keys);
        float keysX = m.x + m.w - m.pad - (kn ? textWidth(it.keys, kn) : 0);
        float textEnd = kn ? keysX - px(ui::GAP_M) : m.x + m.w - m.pad;
        if (appMenuItemDraw(i, y, k, textEnd, false) < 0) { y += m.ih; continue; } // la riga l'ha disegnata l'app
        float tx = drawPanelItem(m.x, m.w, y, m.ih, m.pad, hoverAlpha(m.fade, i), it.icon,
                                 i < (int)m.paths.size() ? &m.paths[i] : nullptr, it.dim, m.iconW, k);
        textEnd = appMenuItemDraw(i, y, k, textEnd, true);
        uint32_t tc = !it.enabled ? C_FAINT : it.dim ? C_FAINT : C_TEXT;
        drawText(tx, y + textOff, it.label, (int)wcslen(it.label), fadeA(tc, k), textEnd);
        if (kn) drawText(keysX, y + textOff, it.keys, kn, fadeA(!it.enabled ? C_FAINT : i == m.hot ? C_DIM_SEL : C_DIM, k));
        y += m.ih;
    }
    float sFirst, sVisible, sN; // in pixel (menuScrollPx)
    menuScrollPx(sFirst, sVisible, sN);
    drawPanelScroll(m.x + m.w, my + m.vpad, m.h - m.vpad * 2, (int)lroundf(sFirst), (int)lroundf(sVisible), (int)lroundf(sN), k);
}
