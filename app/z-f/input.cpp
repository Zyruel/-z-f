// [z]f — tastiera, mouse e messaggi della finestra.

// La casella a cui torna un risultato degli appunti, se è ancora aperta
static TextField* clipField(void* target) {
    if (target == &A.renameField && A.renaming) return &A.renameField;
    // La rinomina nell'anteprima ha chiesto gli appunti nel suo PaneScope: la casella era nei campi di App
    if (ListPane* p = pvPane(); target == &A.renameField && p && p->renaming) return &p->renameField;
    if (target == &GT.field && gotoIsOpen()) return &GT.field;
    if (target == &OP.search && OP.open) return &OP.search;
    if (target == &PM.field && profNaming()) return &PM.field;
    return nullptr;
}

// La casella di testo sotto il mouse, tra quelle che si vedono: della tendina dei profili, di "Vai
// a", delle opzioni o della rinomina (nella lista o nell'anteprima). Un pannello aperto copre le
// caselle sotto
static TextField* fieldAt(int x, int y) {
    if (A.menu.open) return profNaming() && PM.field.at(x, y) ? &PM.field : nullptr;
    if (gotoIsOpen()) return GT.field.at(x, y) ? &GT.field : nullptr;
    if (OP.open) return OP.search.at(x, y) ? &OP.search : nullptr;
    // La rinomina solo dentro la sua lista: una riga a metà sotto l'intestazione è coperta lì
    bool inList = x >= A.listX && x < A.listR && y >= A.listTop && y < A.listTop + A.listH;
    if (A.renaming && inList && A.renameField.at(x, y)) return &A.renameField;
    if (ListPane* p = pvPane(); p && p->renaming && pvPaneAt(x, y) == p && p->renameField.at(x, y)) return &p->renameField;
    return nullptr;
}

// Casella in cui si sta selezionando col mouse premuto (fieldMouseDown), fino al rilascio
static thread_local TextField* g_fieldDrag = nullptr;

// Pressione nella casella (dbl: secondo clic di un doppio clic, la parola): il cursore va lì e,
// trascinando, si seleziona. La tastiera resta a chi l'aveva: la casella è già quella che scrive
static bool fieldMouseDown(int x, int y, bool shift, bool dbl) {
    TextField* f = fieldAt(x, y);
    if (!f) return false;
    f->press(x, shift, dbl);
    if (!dbl) {
        g_fieldDrag = f;
        SetCapture(A.hwnd);
    }
    A.dirty = true;
    return true;
}

// Il testo della casella è cambiato senza un tasto: "Vai a" e le opzioni rifanno la ricerca
static void clipFieldChanged(TextField* f) {
    if (f == &GT.field) gotoSearch(false);
    else if (f == &OP.search) OP.scroll = 0;
}

// Testo degli appunti arrivato dal thread (clipAskText): alla casella che l'ha chiesto, se è ancora
// aperta; nullptr: Ctrl+V nella lista
static void onClipText(void* target, const std::wstring& t) {
    if (!target) { smartPasteText(t); return; }
    if (t.empty()) return;
    if (TextField* f = clipField(target)) {
        f->insert(t);
        clipFieldChanged(f);
    }
}

// Esito della scrittura negli appunti (clipSetText). Se non è riuscita, un Taglia rimette il testo
// nella casella, selezionato, purché la casella sia ancora aperta e com'era dopo il taglio, anche se
// non è più l'ultima copia chiesta (l'avviso, del motore con clipSetNotice, in quel caso no)
static void onClipSet(ClipSet* c) {
    if (!c->skipped && !c->ok) { // skipped: una copia più recente l'ha sostituita prima di provarci
        TextField* f = clipField(c->target);
        if (f && f->text == c->after && c->at <= (int)f->text.size()) {
            f->text.insert((size_t)c->at, c->text);
            f->anchor = c->at;
            f->caret = c->at + (int)c->text.size();
            clipFieldChanged(f);
        }
    }
    clipSetNotice(*c);
}

// Indietro, Avanti, Ricarica senza la tastiera normale: tasti laterali del mouse, tasti del
// browser delle tastiere multimediali, gesti del touchpad. Sotto le opzioni e "Vai a" non si naviga
static void historyCmd(int id) {
    if (OP.open || gotoIsOpen()) return;
    menuClose();
    CmdCtx c;
    c.target = A.tab;
    menuRun(id, c);
}

// Ciò che sta sotto il mouse nella lista e nell'anteprima di una cartella: voce, intestazione di
// gruppo, destinazione di un collegamento. true se è cambiato
static bool listHoverAt(int x, int y) {
    bool changed = false;
    int h = itemAt(x, y);
    if (h != A.hover) { A.hover = h; changed = true; }
    int gh = groupHeadAt(x, y);
    if (gh != A.groupHover) { A.groupHover = gh; changed = true; }
    if (ListPane* p = pvPane()) { // voce dell'anteprima sotto il mouse
        int ph = -1;
        if (ListPane* pp = pvPaneAt(x, y)) { PaneScope ps(pp); ph = itemAt(x, y); }
        if (ph != p->hover) { p->hover = ph; changed = true; }
    }
    int lh = linkHit(x, y);
    if (lh != A.linkHover) { A.linkHover = lh; changed = true; }
    if (changed) A.dirty = true;
    return changed;
}

// Ciò che sta sotto il mouse nell'intestazione delle colonne: bordo, colonna con l'imbuto del filtro
// (che si vede solo lì), imbuto stesso. true se è cambiato
static bool colHeadHoverAt(int x, int y) {
    bool changed = false;
    int cb = colBorderAt(x, y);
    if (cb != A.colHover) { A.colHover = cb; changed = true; }
    int fh = cb >= 0 ? -1 : colFilterHeadAt(x, y);
    if (fh != A.colFltHead) { A.colFltHead = fh; changed = true; }
    int fg = colGlyphAt(x, y); // dopo colFltHead: se l'imbuto si vede ne dipende (tableGlyphShown)
    if (fg != A.colFltGlyph) { A.colFltGlyph = fg; changed = true; }
    if (changed) A.dirty = true;
    return changed;
}

// Ciò che sta sotto il mouse nella barra laterale: la voce, il cestino di un preferito, il glifo di una
// voce non raggiungibile. Uscendo dalla voce la conferma del cestino si annulla (confirmHover).
// true se è cambiato
static bool sideHoverAt(int x, int y) {
    bool changed = false;
    int sh = sideHit(x, y);
    // Il posto del cestino si decide entrando nella voce, prima di favTrashAt e sideOffAt; solo al
    // cambio di voce: più movimenti prima di un frame (dissolvenza non ancora partita) perderebbero
    // il posto del cestino che esce
    if (sh != A.sidebar.hover) { A.sidebar.hover = sh; changed = true; favTrashPinAt(sh); }
    int ft = favTrashAt(x, y);
    if (ft != A.favTrashHover) { A.favTrashHover = ft; changed = true; }
    int so = sideOffAt(x, y);
    if (so != A.sideOffHover) { A.sideOffHover = so; changed = true; }
    confirmHover(favConfirmId(sh));
    if (changed) A.dirty = true;
    return changed;
}

// Il punto è nel pannello F12 (all'ultimo frame, drawStats in core/stats.cpp): come negli altri pannelli sovrapposti,
// a ciò che sta sotto non arrivano né hover, né manina, né clic, né rotellina (DESIGN comune §7, "Pannello F12").
// Menu, opzioni e "Vai a" stanno sopra di lui: con uno di loro aperto decidono loro
static bool statsAt(int x, int y) {
    return !A.menu.open && !OP.open && !gotoIsOpen() && statsCovers(x, y);
}

// Toglie l'hover da tutto ciò che lo segue: il mouse è uscito dalla finestra, o è entrato nel pannello F12
static void hoverClear() {
    tipHide();
    chromeSetHover(CH_NONE);
    if (A.colHover >= 0) { A.colHover = -1; A.dirty = true; }
    if (A.colFltHead >= 0 || A.colFltGlyph >= 0) { A.colFltHead = A.colFltGlyph = -1; A.dirty = true; }
    if (A.favTrashHover >= 0) { A.favTrashHover = -1; A.dirty = true; }
    if (A.sideOffHover >= 0) { A.sideOffHover = -1; A.dirty = true; }
    if (A.groupHover >= 0) { A.groupHover = -1; A.dirty = true; }
    if (ListPane* p = pvPane(); p && p->hover >= 0) { p->hover = -1; A.dirty = true; }
    if (PV.viewHover) { PV.viewHover = false; A.dirty = true; }
    if (PV.nodeHover >= 0) { PV.nodeHover = -1; A.dirty = true; }
    if (PV.mdHot >= 0 && PV.barDrag < 0 && !PV.selDrag) { PV.mdHot = -1; A.dirty = true; }
    if (ListPane* p = pvPane(); p && p->fltClearHover) { p->fltClearHover = false; A.dirty = true; }
    confirmHover(-1); // fuori dalla finestra la conferma sul posto si annulla
    if (A.hover != -1 || A.linkHover != -1 || A.tabHover != -1 || A.tabPlusHover || A.sidebar.hover != -1 || CB.hover != -1 || A.fltClearHover || A.viewHover) {
        A.hover = A.linkHover = A.tabHover = A.sidebar.hover = CB.hover = -1;
        A.fltClearHover = A.viewHover = false;
        A.tabPlusHover = A.tabCloseHover = false;
        A.dirty = true;
    }
}

// A ogni frame, dopo scorrimento e layout: la lista può essersi spostata sotto il mouse fermo
// (rotellina, filtro, ricarica, un gruppo chiuso, la barra laterale nascosta). Senza, l'hover resta
// sulla voce di prima, che si allontana dal puntatore, finché il mouse non si muove. Lo stesso per la
// barra laterale (anche il cestino e il glifo di una voce), per il testo dell'anteprima (il
// quadratino di un nodo, la tabella del Markdown con la sua barra) e per le schede (una scheda nuova,
// la fine della tenuta, il testo o la scala le spostano). Non durante ciò che usa il mouse a
// modo suo (tasti premuti, trascinamenti, menu e pannelli), dove neanche WM_MOUSEMOVE lo aggiorna
static void hoverFollowList() {
    tipGroupFollow(); // anche col mouse fermo sulla stessa intestazione, il gruppo può essere cambiato
    if (!A.trackingMouse || A.menu.open || OP.open || gotoIsOpen() || DD.over || DD.own || GetCapture()) return;
    if (GetKeyState(VK_LBUTTON) < 0 || GetKeyState(VK_RBUTTON) < 0) return;
    POINT c;
    if (!GetCursorPos(&c) || !ScreenToClient(A.hwnd, &c)) return;
    if (statsAt(c.x, c.y)) { hoverClear(); return; } // nel pannello F12 (anche aperto col mouse fermo lì)
    // Anche l'intestazione delle colonne: dopo Esc dal menu del filtro, o con Ctrl+B e Alt+P che la
    // spostano, l'imbuto resterebbe acceso su una colonna che non è più sotto il mouse
    bool moved = colHeadHoverAt(c.x, c.y);
    moved |= listHoverAt(c.x, c.y);
    moved |= sideHoverAt(c.x, c.y);
    moved |= tabHoverAt(c.x, c.y);
    moved |= previewNodeHover(c.x, c.y);
    previewTableHover(c.x, c.y); // la barra non ha un tooltip
    if (moved || tipRowStale()) tipHide(); // il tooltip in arrivo o aperto era di ciò che c'era prima
}

static void onKey(WPARAM vk, bool alt) {
    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
    profConfirmDrop(); // la tendina dei profili si è chiusa con la conferma accesa
    if (vk == VK_ESCAPE && (tabDragEnd(false) || mqCancel() || colDragEnd(false) || paneDragEnd(false) || favMouseUp(false, false) || listThumbEnd(false) || confirmCancel())) return; // scheda in mano, rettangolo, colonna, bordo, preferito trascinato, barra di scorrimento: si torna a prima; cestino o profilo: niente conferma
    if (A.tdrag.busy()) return; // con una scheda in mano, anche solo premuta, agisce solo Esc: nessun pannello si apre e nessuna scheda si chiude sotto il gesto
    // Il cestino di un preferito non ha un tasto che conferma: ogni altro tasto annulla e prosegue,
    // uno tenuto premuto non conta (confirmKey). Nella tendina dei profili, dove Canc conferma, i
    // tasti li guarda prima profMenuKey; non i modificatori da soli, che menuKey non le passa
    bool modifier = vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU;
    bool profKeys = A.menu.open && A.menu.kind == MENU_PROFILE && !modifier;
    // Canc con "Togli?" acceso toglie solo la domanda: chi lo preme per confermare, come nella tendina
    // dei profili, manderebbe nel Cestino i file selezionati nella lista (scelta di Zyruel); nemmeno
    // le sue ripetizioni ci arrivano (g_delHeld). Nella casella di rinomina che ha i tasti (quella
    // dell'anteprima se la tastiera è lì, come più sotto) Canc resta della casella; un menu aperto
    // sopra la domanda si chiude, come con ogni altro tasto (menuKey)
    bool renameKeys = previewHasKeys() ? PV.pane.renaming : A.renaming;
    if (vk == VK_DELETE && !profKeys && !renameKeys && favArmed() >= 0) {
        if (!g_keyRepeat) { confirmCancel(); g_delHeld = true; if (A.menu.open) menuClose(); }
        return;
    }
    if (!profKeys && confirmKey((UINT)vk, g_keyRepeat ? 1 << 30 : 0)) return;
    if (A.menu.open) { menuKey(vk); return; }
    if (gotoIsOpen() && alt) return; // Alt+frecce non navigano sotto il pannello
    if (gotoKey(vk, ctrl, shift)) return;
    if (optionsKey(vk, ctrl, shift)) return;
    if (previewTextKey(vk, ctrl, shift, alt)) return; // Ctrl+C, Ctrl+A, Esc nel testo dell'anteprima
    // Con la tastiera nell'anteprima di una cartella i tasti della lista (frecce, Invio, Canc,
    // Ctrl+C/X/V, F2, la vista…) agiscono lì, nel suo PaneScope; quelli della finestra (schede,
    // cronologia, pannelli, Vai a, annulla, F12) restano della lista principale
    int mods = (ctrl ? KC : 0) | (shift ? KS : 0) | (alt ? KA : 0);
    int cmd = shortcutCmd((UINT)vk, mods);
    ListPane* kp = previewHasKeys() ? pvPane() : nullptr;
    bool window = false;
    switch (cmd) {
    case M_BACK: case M_FWD: case M_UP: case M_EDIT_PATH: case M_GOTO: case M_PREVIEW: case M_PREVIEW_SWAP: case M_SIDEBAR: case M_OPTIONS:
    case M_NEW_WINDOW: case M_TAB_NEW: case M_TAB_CLOSE: case M_FAV_TOGGLE: case M_UNDO: case M_REDO: case M_PANE_KEYS:
    case M_PROFILE_MENU: case M_SPLIT_RIGHT: case M_SPLIT_DOWN: case M_PANE_NEXT: case M_PANE_PREV:
        window = true;
        break;
    case 0:
        window = vk == VK_F12 || (ctrl && (vk == VK_TAB || (vk >= '0' && vk <= '9') || vk == VK_NUMPAD0 ||
                 vk == VK_OEM_PLUS || vk == VK_ADD || vk == VK_OEM_MINUS || vk == VK_SUBTRACT));
        break;
    }
    PaneScope ps(kp && (!window || kp->renaming) ? kp : nullptr); // mentre si rinomina, tutti i tasti alla casella
    if (A.renaming) {
        if (vk == VK_RETURN) endRename(true);
        else if (vk == VK_ESCAPE) endRename(false);
        else A.renameField.key(A.hwnd, vk, ctrl, shift);
        A.dirty = true;
        return;
    }
    // I tasti che eseguono solo un comando vengono dalla tabella delle scorciatoie (kShortcuts), con
    // esattamente quei modificatori, ed eseguono lo stesso codice della voce di menu; qui sotto
    // restano quelli che dipendono dal contesto
    if (cmd) {
        CmdCtx c;
        c.target = A.tab; // Ctrl+W: la scheda attiva
        c.shift = shift;
        menuRun(cmd, c);
        return;
    }
    if (alt) return;
    // Icone: ← → una voce, ↑ ↓ una riga. Elenco: ↑ ↓ una voce, ← → una colonna. Le linee passano
    // da un gruppo all'altro (lineStep); dalla prima o dall'ultima linea non si esce. Pagine di linee
    // intere, misurate in pixel per contare le intestazioni dei gruppi (in Dettagli una riga di contesto)
    float page = A.zoom == ZOOM_DETAILS ? std::max(1, (int)(A.listH / A.cellH) - 1) * A.cellH : std::max(1, (int)(viewLen() / lineLen())) * lineLen();
    bool lst = listView();
    auto lineMove = [](int dir) { if (int t = lineStep(A.sel, dir); t >= 0) moveSel(t - A.sel); };
    switch (vk) {
    case VK_UP:     if (lst) moveSel(-1); else lineMove(-1); break;
    case VK_DOWN:   if (lst) moveSel(1); else lineMove(1); break;
    case VK_LEFT:   if (lst) lineMove(-1); else if (gridView()) moveSel(-1); break;
    case VK_RIGHT:  if (lst) lineMove(1); else if (gridView()) moveSel(1); break;
    case VK_PRIOR:  if (!A.view.empty()) moveSel(pageStep(A.sel, -1, page) - A.sel); break;
    case VK_NEXT:   if (!A.view.empty()) moveSel(pageStep(A.sel, 1, page) - A.sel); break;
    case VK_HOME:   moveSel(-(int)A.view.size()); break;
    case VK_END:    moveSel((int)A.view.size()); break;
    case VK_BACK: // solo il filtro di chi ha la tastiera (anteprima: nel suo PaneScope); la cartella superiore è solo Alt+↑
        if (!A.filter.empty()) { A.filter.pop_back(); rebuildView(true); A.dirty = true; }
        break;
    case VK_ESCAPE: // prima toglie il filtro per nome, poi quelli delle colonne, poi la selezione (resta solo il cursore)
        if (!A.filter.empty()) { A.filter.clear(); rebuildView(true); }
        else if (A.colFilter.any()) { A.colFilter.clear(); rebuildView(true); }
        else if (g_inPane && selCount(nullptr) <= 1) PV.keys = false; // nell'anteprima, poi la tastiera torna alla lista
        else { selOnly(A.sel); }
        A.dirty = true;
        break;
    case VK_SPACE:
        if (ctrl && A.sel < (int)A.view.size()) { // Ctrl+Spazio: alterna la voce sotto il cursore
            uint32_t ei = A.view[A.sel];
            A.selFlags[ei] = !A.selFlags[ei];
            A.anchor = (int)ei;
            A.dirty = true;
        }
        break;
    case VK_APPS:
        onContextMenu(POINT{ -1, -1 });
        break;
    case VK_TAB: // Ctrl+Tab, Ctrl+Shift+Tab: scheda successiva / precedente
        if (ctrl && A.tabs.size() > 1) {
            int n = (int)A.tabs.size();
            tabActivate((A.tab + (shift ? n - 1 : 1)) % n);
        }
        break;
    case VK_F12:
        statsToggle(); // azzera i peggiori, anche quelli di [z]f (appStatsReset, render.cpp)
        break;
    default:
        if (ctrl && vk >= '1' && vk <= '9') tabActivate(vk == '9' ? (int)A.tabs.size() - 1 : (int)(vk - '1'));
        else if (ctrl && (vk == VK_OEM_PLUS || vk == VK_ADD)) fontSizeStep(1);
        else if (ctrl && (vk == VK_OEM_MINUS || vk == VK_SUBTRACT)) fontSizeStep(-1);
        else if (ctrl && (vk == '0' || vk == VK_NUMPAD0)) fontSizeStep(0);
        else if (ctrl && vk == 'A') { for (uint32_t ei : A.view) A.selFlags[ei] = 1; A.dirty = true; }
        else if (ctrl && vk == 'V') smartPaste();
        break;
    }
}

// Modificatori di un tasto premuto con Alt (WM_SYSKEYDOWN, WM_SYSCHAR), come li vuole shortcutCmd
static int altMods() {
    return KA | (GetKeyState(VK_CONTROL) < 0 ? KC : 0) | (GetKeyState(VK_SHIFT) < 0 ? KS : 0);
}

static void onChar(wchar_t c) {
    if (c < 32 || c == 127 || A.tdrag.busy()) return; // con la scheda in mano nessun carattere agisce (come onKey)
    if (A.menu.open) { profMenuChar(c); return; } // solo la casella del nome di un profilo prende caratteri
    if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) return; // scorciatoie Ctrl
    if (gotoChar(c)) return;
    if (optionsChar(c)) return;
    PaneScope ps(previewHasKeys() ? pvPane() : nullptr); // con la tastiera nell'anteprima: la rinomina o il filtro lì
    if (A.renaming) A.renameField.insert(std::wstring(1, c));
    else if (A.cur) { A.filter += c; rebuildView(false); }
    A.dirty = true;
}

// --- i richiami dei messaggi del motore (core/loop.cpp, uiWndProc) ----------------------------
// Il DPI della finestra è cambiato (scala, carattere e misura delle icone della shell li ha già rifatti
// il motore; l'icona della finestra la rifà dopo)
static void appDpiChanged() {
    titleHoldRelease(); // larghezze tenute in pixel della scala di prima
    layout(); // in griglia il riquadro delle miniature cambia: si rifanno alla misura nuova
}

// La finestra ha una misura nuova (menu chiuso, swapchain già alla misura nuova; il frame viene dopo)
static void appResized() {
    titleHoldRelease(); // ingrandita o ridimensionata: le larghezze tenute non valgono più
    if (!A.inSizeMove) sessionTouch(); // ingrandita o ridotta (col bordo: WM_EXITSIZEMOVE)
}

// Un clic o un tasto (non un modificatore tenuto premuto) mentre il menu della shell si costruisce
static void appInput(UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_LBUTTONDOWN || msg == WM_MBUTTONDOWN || msg == WM_NCLBUTTONDOWN ||
        (msg == WM_KEYDOWN && !(lp & (1 << 30)) && wp != VK_SHIFT && wp != VK_CONTROL && wp != VK_MENU))
        shellMenuCancel();
}

// Rotellina per gli elenchi che scorrono a righe intere (menu, "Vai a"). I touchpad di
// precisione e le rotelle libere mandano frazioni di scatto: sommate, arrivano a una riga invece
// di perdersi una per una nell'arrotondamento.
static int wheelSteps(float lines) {
    static thread_local float acc = 0;
    acc += lines;
    int n = (int)acc; // verso lo zero: il resto resta per il messaggio successivo
    acc -= (float)n;
    return n;
}

// Fine del trascinamento della barra di scorrimento (core/table-rows.cpp), della lista o
// dell'anteprima di una cartella: keep tiene lo scorrimento, false (Esc) torna a quello di prima.
// true se ce n'era uno
static bool listThumbEnd(bool keep) {
    if (tableScrollBarEnd(A, lines(), keep)) return true;
    ListPane* p = pvPane();
    if (!p || !p->thumbDrag) return false;
    PaneScope ps(p);
    return tableScrollBarEnd(A, lines(), keep);
}

// Un clic altrove conferma la rinomina in corso, nella lista o nell'anteprima
static void renameCommitAll() {
    if (A.renaming) endRename(true);
    if (ListPane* p = pvPane(); p && p->renaming) { PaneScope ps(p); endRename(true); }
}

// Un clic su un altro riquadro durante una rinomina la conferma; con un nome non valido la casella
// resta aperta (endRename, con l'avviso) e il riquadro resta quello: true, il clic non fa altro
static bool paneRenameHolds(int x, int y) {
    if (!paneOutside(x, y)) return false;
    renameCommitAll();
    return A.renaming || PV.pane.renaming;
}

// I tempi delle parti di WM_DESTROY, per WM_CLOSE che li scrive nel registro se la chiusura è lenta
struct DestroyParts { static const int N = 5; double ms[N] = {}; double total = 0; };
static thread_local DestroyParts t_destroy; // della finestra: una per thread (DESIGN §7)

// I messaggi della finestra di [z]f, dopo quelli comuni del motore (uiWindowProc, che misura anche
// il tempo di ognuno: core/loop.cpp)
static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_msgSeparate && msg) { A.separateWindows = wp != 0; A.dirty = true; return 0; } // l'interruttore in un altro processo
    if (msg == g_msgMenu && msg) { winOpenMenu((int)(short)LOWORD(lp), (int)(short)HIWORD(lp)); return 0; } // il menu del launcher (l'icona, --menu)
    if (msg == g_msgLaunch && msg) { launcherCommand((int)wp); return 0; } // una voce fissa del menu del launcher: Nuova finestra, Opzioni…
    switch (msg) {
    case WM_COPYDATA: // cartella aperta da una seconda istanza di [z]f
        return onCopyData((const COPYDATASTRUCT*)lp);
    case WM_SETCURSOR: // manina sulla versione e sulle destinazioni, ↔ sui bordi (la finestra figlia è trasparente al mouse)
        if (LOWORD(lp) == HTCLIENT) { // sopra una casella di testo il cursore di Windows per scrivere: si clicca
            POINT c;
            GetCursorPos(&c);
            ScreenToClient(hwnd, &c);
            if (!statsAt(c.x, c.y) && fieldAt(c.x, c.y)) { SetCursor(LoadCursorW(nullptr, IDC_IBEAM)); return TRUE; }
        }
        if (LOWORD(lp) == HTCLIENT && OP.open && OP.hover == OPT_VERSION) { // la versione porta alla sua Release
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        if (LOWORD(lp) == HTCLIENT && A.menu.open && A.menu.kind == MENU_PROFILE && PM.glyph != PG_NONE) { // salva, elimina:
            SetCursor(LoadCursorW(nullptr, IDC_HAND));                                                     // come il cestino
            return TRUE;                                                                                  // dei preferiti
        }
        if (LOWORD(lp) == HTCLIENT && !A.menu.open && !OP.open && !gotoIsOpen()) {
            POINT c;
            GetCursorPos(&c);
            ScreenToClient(hwnd, &c);
            // Nel pannello F12 la freccia: niente manina né ↔ di ciò che sta sotto (non durante un
            // gesto già cominciato, come un bordo trascinato)
            if (A.colDrag < 0 && !MQ.active && !DD.armed && statsAt(c.x, c.y)) { SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE; }
            // Bordo tra due riquadri: ↔, o ↕ tra uno sopra e uno sotto
            if (int pd = A.paneDrag >= 0 ? A.paneDrag : A.colDrag < 0 ? paneEdgeAt(c.x, c.y) : -1; pd >= 0) {
                SetCursor(LoadCursorW(nullptr, paneEdgeVertical(pd) ? IDC_SIZENS : IDC_SIZEWE));
                return TRUE;
            }
            // Un riquadro non attivo: la freccia (il clic lo rende attivo); non sul bordo della barra
            // laterale, che è della finestra e sporge nel riquadro
            if (A.colDrag < 0 && paneOutside(c.x, c.y) && panelEdgeAt(c.x, c.y) != EDGE_SIDE) break;
            int pe = A.colDrag >= 0 ? A.colDrag : panelEdgeAt(c.x, c.y);
            if (pe >= 0 || colBorderAt(c.x, c.y) >= 0) {
                SetCursor(LoadCursorW(nullptr, edgeVertical(pe) ? IDC_SIZENS : IDC_SIZEWE)); // ↕ per l'anteprima in basso
                return TRUE;
            }
            // Destinazione di un collegamento: la manina dice che è un collegamento da seguire
            // (non durante il rettangolo o un trascinamento, quando conta il gesto in corso)
            // Lo stesso sui glifi della barra laterale che al clic fanno qualcosa: il cestino di un
            // preferito e il glifo di una voce non raggiungibile; e sul quadratino di un nodo
            // nell'anteprima formattata (o su "… N voci"), che non seleziona ma chiude e apre
            bool sideGlyph = (A.favPress < 0 && (favTrashAt(c.x, c.y) >= 0 || sideOffAt(c.x, c.y) >= 0)) ||
                             (!PV.selDrag && pvNodeHit(c.x, c.y) >= 0);
            if (!MQ.active && !DD.armed && (linkHit(c.x, c.y) >= 0 || sideGlyph)) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;
    case WM_CAPTURECHANGED: // un'altra finestra ha preso il mouse (Alt+Tab): rettangolo, colonna, bordo, scheda in mano e barra di scorrimento si fermano dove sono (la scheda torna dov'era)
        if ((HWND)lp != hwnd) {
            g_fieldDrag = nullptr; // la selezione nella casella resta com'è
            mqEnd(); colDragEnd(true); paneDragEnd(true); favMouseUp(false, false); zipDragCancel();
            tabDragEnd(false); // la scheda trascinata torna dov'era
            listThumbEnd(true); // senza, lo scorrimento seguirebbe il mouse senza tasto premuto
            pvSelDragStop(); // la selezione del testo resta com'è
        }
        break;
    case WM_CONTEXTMENU:
        if (OP.open || gotoIsOpen() || A.tdrag.busy()) return 0;
        if (lp != -1) { // dal mouse (da tastiera lp è -1): nel pannello F12 niente menu di ciò che copre
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            if (statsAt(c.x, c.y)) return 0;
        }
        onContextMenu(POINT{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) });
        return 0;
    case WM_APP_FSDONE:
        onFsDone((DWORD)wp, (FsJob*)lp);
        return 0;
    case WM_APP_LISTING:
        onListing((Listing*)lp);
        return 0;
    case WM_APP_CRUMB:
        onCrumbResult((CrumbRes*)lp);
        return 0;
    case WM_APP_INFO:
        onTipInfo((TipInfo*)lp);
        return 0;
    case WM_APP_SIDEBAR:
        onSideLoaded((SideLoad*)lp);
        return 0;
    case WM_APP_SIDESLOW:
        onSideSlow((SlowItem*)lp);
        return 0;
    case WM_APP_START:
        onStartTabs((StartTabs*)lp);
        return 0;
    case WM_APP_PROFILES:
        onProfilesRead((ProfRead*)lp);
        return 0;
    case WM_APP_PROFGATHER:
        onProfGather(wp, (std::shared_ptr<ProfGather>*)lp);
        return 0;
    case WM_APP_PROFAPPLY:
        onProfApply((ProfApply*)lp);
        return 0;
    case WM_APP_NET:
        onNetDone((NetJob*)lp);
        return 0;
    case WM_APP_OPENTAB: {
        std::wstring* p = (std::wstring*)lp;
        tabNew(*p, true);
        delete p;
        return 0;
    }
    case WM_APP_DIRSIZE:
        onDirSize();
        return 0;
    case WM_APP_CLIPTEXT: {
        ClipText* c = (ClipText*)lp;
        if (c->gen == g_clipGen) onClipText(c->target, c->text); // una richiesta più recente la sostituisce
        delete c;
        A.dirty = true;
        return 0;
    }
    case WM_APP_CLIPSET: {
        ClipSet* c = (ClipSet*)lp;
        onClipSet(c);
        delete c;
        A.dirty = true;
        return 0;
    }
    case WM_APP_SHELLMENU:
        onShellMenu((SmRes*)lp);
        return 0;
    case WM_APP_ZIP:
        onZipJob((ZipJob*)lp);
        return 0;
    case WM_APP_LINKS:
        onLinks();
        return 0;
    case WM_APP_STARTFAIL:
        onStartFail((DWORD)wp, (ProcStart*)lp);
        return 0;
    case WM_APP_DEFAULT:
        if (lp & 2) onDefaultDone(wp != 0, (lp & 1) != 0); // le altre finestre rileggono solo lo stato
        if (OP.open) OP.defaultState = defaultState();
        A.dirty = true;
        return 0;
    case WM_APP_ICONAUTO:
        if (lp & 2) onIconAutoDone(wp != 0, (lp & 1) != 0, (lp & 4) != 0);
        if constexpr (kIconAutoShown) if (OP.open) OP.iconAuto = iconAutoState();
        A.dirty = true;
        return 0;
    case WM_APP_DROPDONE:
        onShellDrop((ShellDrop*)lp);
        return 0;
    case WM_APP_FILEOP:
        onFileJob((FileJob*)lp);
        return 0;
    case WM_APP_FAVDROP:
        onFavDrop((FavDrop*)lp);
        return 0;
    case WM_APP_FAVOPEN:
        onFavOpen((FavOpen*)lp);
        return 0;
    case WM_APP_GOTO:
        onGotoDir((GoDirRes*)lp);
        return 0;
    case WM_APP_GORUN:
        onGotoRun((GoRun*)lp);
        return 0;
    case WM_APP_PREVIEW:
        onPreviewResult((PvRes*)lp);
        return 0;
    case WM_APP_THUMB:
        onThumbResults();
        return 0;
    case WM_DEVICECHANGE: // unità collegata o scollegata, disco inserito o tolto
        if (wp == DBT_DEVICEARRIVAL || wp == DBT_DEVICEREMOVECOMPLETE) {
            sideLoad(true);
            // Le lettere arrivate: ripartono solo gli osservatori persi su quelle unità
            if (wp == DBT_DEVICEARRIVAL && lp && ((const DEV_BROADCAST_HDR*)lp)->dbch_devicetype == DBT_DEVTYP_VOLUME)
                panesDriveArrived(((const DEV_BROADCAST_VOLUME*)lp)->dbcv_unitmask);
        }
        return TRUE;
    case WM_SETTINGCHANGE: // modalità chiaro/scuro delle app cambiata in Windows: con "Come Windows" la si segue
        if (lp && !wcscmp((const wchar_t*)lp, L"ImmersiveColorSet") && A.theme == THEME_SYSTEM) themeApply();
        break;
    case WM_TIMECHANGE: // ora di sistema cambiata: "Oggi", "Ieri"… dei filtri e dei gruppi per data
        onDayChange(true);
        return 0;
    case WM_POWERBROADCAST: // ritorno dalla sospensione: la mezzanotte può essere passata mentre il PC dormiva
        if (wp == PBT_APMRESUMEAUTOMATIC) onDayChange(false);
        break;
    case WM_ACTIVATE: // tra finestre dello stesso processo non arriva WM_ACTIVATEAPP
        if (LOWORD(wp) != WA_INACTIVE) {
            bgQueuesActivated();
            fdActivated(); // i dialoghi Apri e Salva guardano questa finestra
        }
        break;
    case WM_ACTIVATEAPP: // tornando su [z]f lo spazio libero può essere cambiato (al massimo ogni 5 s)
        if (wp && nowMs() - A.sideLoadedAt > ui::SIDE_RELOAD) sideLoad();
        if (!wp) { // un'altra app davanti (Alt+Tab): il mouse non tornerà a dirlo
            titleHoldRelease();
            tipHide(); // resterebbe disegnato sopra la finestra dietro fino al ritorno
            // Rinomina di una voce appena creata, rimasta aperta: altrove la voce può essere scritta
            // (un file salvato dal Blocco note), e unita alla creazione non si annullerebbe più
            A.renameMerge = false;
            if (ListPane* p = pvPane()) p->renameMerge = false;
        }
        break;
    case WM_EXITSIZEMOVE: // A.inSizeMove e il frame li ha già rimessi il motore (uiWndProc)
        sessionTouch(); // la finestra si riapre dove è adesso
        break;
    case WM_APP_DIRCHANGED:
        watchDeliver(WM_APP_DIRCHANGED, (uint64_t)wp, lp);
        return 0;
    case WM_APP_DIRMOVED:
        watchDeliver(WM_APP_DIRMOVED, (uint64_t)wp, lp);
        return 0;
    case WM_APP_PVCHANGED:
        watchDeliver(WM_APP_PVCHANGED, (uint64_t)wp, lp);
        return 0;
    case WM_MOVE: // anche spostata senza trascinarla (Win+Maiusc+freccia su un altro monitor)
        if (!A.inSizeMove) sessionTouch();
        break;
    // WM_SIZE, WM_PAINT, WM_ERASEBKGND, WM_DPICHANGED: del motore (uiWndProc, con appResized e appDpiChanged)
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = (MINMAXINFO*)lp;
        float pw, ph;
        panesMinSize(&pw, &ph);
        // I minimi dei riquadri sono dell'area interna: più i bordi della finestra (ridotta a icona i
        // due rettangoli non dicono i bordi: quelli dell'ultima volta)
        static thread_local LONG frameW = 0, frameH = 0;
        RECT wr, cr;
        if (!IsIconic(hwnd) && GetWindowRect(hwnd, &wr) && GetClientRect(hwnd, &cr)) {
            frameW = (wr.right - wr.left) - cr.right;
            frameH = (wr.bottom - wr.top) - cr.bottom;
        }
        if (pw > 0) { pw += (float)frameW; ph += (float)frameH; }
        // Non più dell'area di lavoro: riquadri salvati su uno schermo più grande non devono portare la
        // finestra fuori da questo; quello che manca lo stringe paneSplitLen
        MONITORINFO mi{ sizeof(mi) };
        if (pw > 0 && GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi)) {
            pw = std::min(pw, (float)(mi.rcWork.right - mi.rcWork.left));
            ph = std::min(ph, (float)(mi.rcWork.bottom - mi.rcWork.top));
        }
        mm->ptMinTrackSize.x = (LONG)std::max(ui::WINDOW_MIN_W * A.scale * minScaleK(), pw);
        mm->ptMinTrackSize.y = (LONG)std::max(ui::WINDOW_MIN_H * A.scale * minScaleK(), ph);
        return 0;
    }
    case WM_TIMER:
        if (wp == 7) { crumbOnTimer(); return 0; }
        if (wp == 8) { dragTick(); return 0; }
        if (wp == 10) { mqTick(); return 0; }
        if (wp == 20) { pvSelTick(); return 0; } // selezione del testo dell'anteprima trascinata oltre i bordi
        if (wp == 11 || wp == 12) { previewOnTimer(wp); return 0; }
        if (wp == 1) panesNoticeTimer(); // un avviso scaduto, in qualunque riquadro
        if (wp == 2) { KillTimer(hwnd, 2); panesLoadingTimer(); } // un altro riquadro che carica: anche il suo "caricamento…"
        if (wp == 9) KillTimer(hwnd, 9); // "Vai a": cartella lenta da leggere, si mostra "caricamento…"
        if (wp == 21) { KillTimer(hwnd, 21); favSpinTimer(); } // preferito-file che non si è ancora aperto: l'anello (favOpening), e il prossimo
        if (wp == 22) { KillTimer(hwnd, 22); profilesRetry(); return 0; } // profili.txt non ancora scritto
        if (wp == 23) { sessionOnTimer(); return 0; } // schede.txt dopo una serie di cambi
        if (wp == 24) { sessionReopenOver(); return 0; } // finestre riaperte dopo un crash: di nuovo "aperto="
        if (wp == 3) panesWatchTimer(3); // le liste che aspettano una rilettura, in ogni riquadro
        // dal 101 (TIMER_GPU, TIMER_TIP, TIMER_UPD…): del motore, li gestisce uiWndProc (core/base.h)
        if (wp == 18) { KillTimer(hwnd, 18); g_sizeRefilter = false; if (viewUsesDirTotals()) refilterQuiet(); return 0; } // totali di cartelle arrivati, col filtro o i gruppi per Dimensione
        if (wp == 19) { onDayChange(false); return 0; } // mezzanotte: filtri e gruppi per data
        if (wp == 14) { zipOnTimer(); return 0; } // estrazione da uno zip che dura
        if (wp == 17) { panesWatchTimer(17); return 0; } // cartella dell'anteprima cambiata: al massimo una rilettura ogni WATCH_BATCH
        if (wp == 16) return 0; // --prova-avvio (main.cpp): sveglia solo il ciclo, finché la prova chiude la finestra; niente frame
        A.dirty = true;
        return 0;
    case WM_KEYDOWN:
        tipHide();
        // Tasti del browser e multimediali (li mandano anche i gesti del touchpad "Spostamento
        // indietro/avanti"): DefWindowProc li trasforma in WM_APPCOMMAND, qui sotto
        if (wp >= VK_BROWSER_BACK && wp <= VK_LAUNCH_APP2) break;
        g_keyRepeat = (lp & (1 << 30)) != 0; // la conferma sul posto (onKey, profiles.cpp): Canc tenuto premuto nella tendina
        if (!g_keyRepeat) g_delHeld = false;
        else if (wp == VK_DELETE && g_delHeld) return 0; // ha confermato o tolto una conferma: non manda la lista nel Cestino
        onKey(wp, false);
        return 0;
    case WM_SYSKEYDOWN:
        tipHide();
        // Alt+frecce, Alt+Invio, Alt+P (il riquadro di anteprima di Explorer)…: quelli della tabella.
        // Gli altri (Alt+F4, Alt+Spazio) restano a Windows.
        if (shortcutCmd((UINT)wp, altMods())) {
            g_keyRepeat = (lp & (1 << 30)) != 0; // per la conferma sul posto (onKey, confirmKey)
            onKey(wp, true);
            return 0;
        }
        // F10 non passa da DefWindowProc: al rilascio entrerebbe nella modalità menu (SC_KEYMENU) di una
        // barra dei menu che non c'è, invisibile, fino a Esc. Con il menu della shell aperto da
        // Maiusc+F10 quell'Esc chiudeva la modalità e il menu restava a schermo. Il menu lo apre [z]f,
        // alla pressione (non quando il tasto si ripete)
        if (wp == VK_F10) {
            if (GetKeyState(VK_SHIFT) < 0 && GetKeyState(VK_MENU) >= 0 && !(lp & (1 << 30)))
                SendMessageW(hwnd, WM_CONTEXTMENU, (WPARAM)hwnd, MAKELPARAM(-1, -1));
            return 0;
        }
        break;
    case WM_SYSKEYUP:
        // F10 (vedi WM_SYSKEYDOWN) e Alt rilasciato da solo: DefWindowProc entrerebbe nella stessa modalità
        // menu invisibile, e i tasti dopo non arriverebbero a [z]f fino a Esc. Il menu di sistema resta
        // con Alt+Spazio, che passa da WM_SYSCHAR
        if (wp == VK_F10 || wp == VK_MENU) return 0;
        break;
    case WM_SYSCHAR: // un tasto Alt della tabella: niente segnale acustico di Windows
        if (wp < 128 && shortcutCmd((UINT)towupper((wint_t)wp), altMods())) return 0;
        break;
    case WM_CHAR:
        onChar((wchar_t)wp);
        return 0;
    case WM_MOUSEWHEEL: {
        if (A.tdrag.busy()) return 0; // una scheda in mano: né la lista né lo zoom si muovono sotto
        tipHide();
        float lines = (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
        if (A.menu.open) {
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            // Sopra il menu la rotellina è sua: scorre quello che scorre, sugli altri non fa niente
            // (chiuderlo e andare avanti agirebbe su ciò che il menu copre, senza che si veda)
            if (menuInside(c.x, c.y)) {
                if (A.menu.visible < (int)A.menu.items.size()) {
                    menuScroll(-wheelSteps(lines * ui::WHEEL_LINES));
                    // Nei profili anche il glifo e la conferma: un'altra voce sotto il mouse fermo è
                    // uscire dalla voce, e "Elimina?" non resta su una voce che non si vede
                    if (A.menu.kind == MENU_PROFILE) profMenuMove(c.x, c.y);
                    else A.menu.hot = menuHit(c.x, c.y);
                }
                return 0;
            }
        }
        menuClose();
        if (gotoIsOpen()) {
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            gotoWheel(c.x, c.y, wheelSteps(lines));
            return 0;
        }
        // Con le opzioni aperte la rotellina è loro; Ctrl+rotellina non fa niente (lo zoom
        // cambierebbe la lista nascosta sotto il pannello, senza che si veda)
        if (OP.open) { if (!(GET_KEYSTATE_WPARAM(wp) & MK_CONTROL)) optionsWheel(lines); return 0; }
        POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; // coordinate schermo
        ScreenToClient(hwnd, &c);
        if (statsAt(c.x, c.y)) return 0; // sopra il pannello F12 non scorre ciò che copre
        // Sopra un riquadro non attivo la rotellina scorre lui (lista o anteprima), che resta non attivo;
        // Ctrl+rotellina no: lo zoom cambierebbe la vista di un riquadro senza la tastiera
        if (paneOutside(c.x, c.y)) {
            if (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) return 0;
            PaneOn on(paneAt(c.x, c.y));
            if ((GET_KEYSTATE_WPARAM(wp) & MK_SHIFT) && previewHWheel(c.x, c.y, -lines)) return 0; // come sotto
            if (!previewWheel(c.x, c.y, lines)) listWheel(lines);
            return 0;
        }
        // Ctrl+rotellina, o la rotellina sul controllo della vista: zoom della lista (Dettagli,
        // Elenco, Icone da 20 a 100%), un livello per scatto intero. Il resto della finestra non cambia
        // Sopra l'anteprima di una cartella (o sulla sua vista) è la vista dell'anteprima
        if ((GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) || viewCtlAt(c.x, c.y) || pvViewAt(c.x, c.y)) {
            bool pv = pvViewAt(c.x, c.y) || (inPreview(c.x, c.y) && PV.paneShown);
            if (!pv && inPreview(c.x, c.y)) return 0; // sopra un testo o un'immagine: niente vista da cambiare (la lista non è sotto il mouse)
            A.wheelAcc += GET_WHEEL_DELTA_WPARAM(wp);
            while (A.wheelAcc >= WHEEL_DELTA) { A.wheelAcc -= WHEEL_DELTA; pv ? previewZoom(A.prevZoom + 1) : zoomStep(1); }
            while (A.wheelAcc <= -WHEEL_DELTA) { A.wheelAcc += WHEEL_DELTA; pv ? previewZoom(A.prevZoom - 1) : zoomStep(-1); }
            return 0;
        }
        // Maiusc+rotellina sopra una tabella del Markdown più larga del pannello: di lato (in giù verso
        // destra, come nei browser)
        if ((GET_KEYSTATE_WPARAM(wp) & MK_SHIFT) && previewHWheel(c.x, c.y, -lines)) return 0;
        if (previewWheel(c.x, c.y, lines)) return 0; // sopra l'anteprima: scorre quella
        if (sidebarWheel(c.x, c.y, lines, sideContentH())) { // sopra la barra laterale: scorre quella
            sideHoverAt(c.x, c.y);
            return 0;
        }
        listWheel(lines);
        return 0;
    }
    case WM_MOUSEHWHEEL: { // rotellina di lato (o il touchpad): per ora solo le tabelle del Markdown che scorrono
        tipHide();
        if (A.tdrag.busy()) return 0; // la scheda in mano: niente scorre di lato sotto
        if (A.menu.open || OP.open || gotoIsOpen()) return 0;
        POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; // coordinate schermo
        ScreenToClient(hwnd, &c);
        if (statsAt(c.x, c.y)) return 0;
        PaneOn on(paneOutside(c.x, c.y) ? paneAt(c.x, c.y) : A.pane); // anche in un riquadro non attivo, come la rotellina
        previewHWheel(c.x, c.y, (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA); // positivo: verso destra
        return 0;
    }
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        titleHoldCheck(); // uscito dalla barra del titolo: le schede tornano alla loro larghezza
        if (g_fieldDrag) { // selezione col mouse in una casella: finché si vede e il tasto è premuto
            if ((wp & MK_LBUTTON) && g_fieldDrag->frame == g_frame) { g_fieldDrag->dragTo(x); A.dirty = true; return 0; }
            g_fieldDrag = nullptr;
            ReleaseCapture();
        }
        // Anche con un menu aperto: uscendo una seconda volta dalla finestra la conferma sul posto
        // nella tendina dei profili deve togliersi (hoverClear, WM_MOUSELEAVE)
        if (!A.trackingMouse) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            A.trackingMouse = true;
        }
        if (A.menu.open) {
            if (A.menu.kind == MENU_PROFILE) { profMenuMove(x, y); return 0; } // voce e glifo, casella del nome
            int h = menuHit(x, y);
            if (h != A.menu.hot) { A.menu.hot = h; A.dirty = true; }
            return 0;
        }
        if (A.colDrag >= 0) { colDragMove(x, y); return 0; }
        if (tabDragMove(x, y, wp)) return 0; // scheda trascinata
        if (paneDragMove(x, y)) return 0; // bordo tra due riquadri
        if (previewTextMove(x, y, wp)) return 0; // selezione del testo dell'anteprima
        if (favMouseMove(x, y)) return 0;
        if (gotoMouseMove(x, y)) { tipMouseMove(x, y); return 0; }
        if (optionsMouseMove(x, y)) { tipMouseMove(x, y); return 0; }
        if (dragCheck(x, y, wp)) return 0;
        if (mqMouseMove(x, y, wp)) return 0;
        colHeadHoverAt(x, y);
        if (A.thumbDrag) { tableScrollBarMove(A, lines(), x, y); return 0; }
        if (ListPane* p = pvPane(); p && p->thumbDrag) { PaneScope ps(p); tableScrollBarMove(A, lines(), x, y); return 0; }
        if (statsAt(x, y)) { hoverClear(); return 0; } // nel pannello F12: niente hover su ciò che copre
        if (paneOutside(x, y)) { // un riquadro non attivo: hover e tooltip solo per ⚙, profili e ▯, della finestra
            int ch = chromeHit(x, y);
            if (ch == CH_NONE || ch != CH.hover) hoverClear(); // entrando su ⚙: via l'hover di prima
            chromeSetHover(ch);
            if (ch != CH_NONE) tipMouseMove(x, y); // tipTarget dà solo quelli; il tooltip già aperto resta
            return 0;
        }
        listHoverAt(x, y);
        previewNodeHover(x, y); // quadratino o "… N voci" di un nodo nel testo dell'anteprima
        previewTableHover(x, y); // una tabella del Markdown che scorre: la sua barra
        if (pvViewAt(x, y) != PV.viewHover) { PV.viewHover = !PV.viewHover; A.dirty = true; }
        tabHoverAt(x, y);
        sideHoverAt(x, y);
        int ch = crumbHit(x, y);
        if (ch != CB.hover) { CB.hover = ch; A.dirty = true; }
        chromeSetHover(chromeHit(x, y));
        bool fc = tableFilterClearAt(A, x, y);
        if (fc != A.fltClearHover) { A.fltClearHover = fc; A.dirty = true; }
        if (ListPane* p = pvPane()) { // la × del filtro dell'anteprima (non disegnata: fltW 0, drawPreview)
            bool pfc = tableFilterClearAt(*p, x, y);
            if (pfc != p->fltClearHover) { p->fltClearHover = pfc; A.dirty = true; }
        }
        bool vc = viewCtlAt(x, y);
        if (vc != A.viewHover) { A.viewHover = vc; A.dirty = true; }
        tipMouseMove(x, y);
        return 0;
    }
    case WM_MOUSELEAVE:
        A.trackingMouse = false;
        titleHoldCheck(); // fuori dalla finestra, o sullo spazio vuoto della barra (lì resta)
        hoverClear();
        return 0;
    case WM_LBUTTONDOWN: {
        tipHide();
        MQ.lost = false; // una pressione nuova: il rettangolo chiuso prima non tiene più fermo il mouse
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tabBarPress(y);
        if (statsAt(x, y)) { SetFocus(hwnd); return 0; } // nel pannello F12 il clic non va a ciò che copre
        if (fieldMouseDown(x, y, (wp & MK_SHIFT) != 0, false)) { SetFocus(hwnd); return 0; } // anche nella tendina dei profili
        if (A.menu.open) { // clic fuori: chiude e basta, come i menu di Windows
            if (menuInside(x, y)) { A.menu.pressed = true; A.menu.pressedDbl = false; return 0; }
            // eccezione: da un menu del percorso si passa direttamente a quello di un altro "›"
            int id = A.menu.kind == MENU_CRUMB ? crumbHit(x, y) : -1;
            bool other = (id == CRUMB_ELL || (id >= 0 && (id & 1))) && !(id & 1 && id / 2 == CB.menuFor);
            menuClose();
            g_menuClickAt = nowMs();
            if (other) crumbClick(x, y);
            return 0;
        }
        // Il glifo "non raggiungibile" di un preferito armato sta a sinistra di "Togli?": si cerca prima
        // che favConfirmPress annulli la conferma e lo rimetta al suo posto, via da sotto il mouse
        int sideOffHit = x < A.sidebar.w ? sideOffAt(x, y) : -1;
        float sideOffX = sideOffHit >= 0 ? sideGlyphX(sideOffHit) : 0;
        if (favConfirmPress(x, y)) return 0; // il secondo clic sul cestino o su "Togli?"; altrove la conferma si annulla
        SetFocus(hwnd);
        if (gotoMouseDown(x, y, false, (wp & MK_CONTROL) != 0)) return 0;
        if (optionsMouseDown(x, y)) return 0;
        renameCommitAll();
        if (paneRenameHolds(x, y)) return 0;
        if (paneEdgeDown(x, y, false)) return 0; // bordo tra due riquadri: le loro misure
        // Un clic in un riquadro non attivo lo rende attivo, e vale lì: anche per la serie di clic
        // sulle schede, che riparte dalla sua fila. Il bordo della barra laterale è della finestra
        if (panelEdgeAt(x, y) != EDGE_SIDE && paneClickActivate(x, y)) tabBarRestart(y);
        bool onPath = onPathBar(x, y);
        int chId = chromeHit(x, y);
        if (chId != CH_NONE) { chromeExec(chId); return 0; } // ⚙, profili, ▯, ← → ↑, ☆, ◨, ˅
        if (tableFilterClearAt(A, x, y)) {
            A.filter.clear(); // × del filtro
            rebuildView(true);
            PV.keys = false;
            A.dirty = true;
            return 0;
        }
        if (ListPane* p = pvPane(); p && inPreview(x, y)) { // filtro dell'anteprima: × o clic nel campo
            PaneScope ps(p);
            if (tableFilterClearAt(A, x, y)) { A.filter.clear(); rebuildView(true); }
            if (tableFilterFieldAt(A, x, y)) {
                PV.keys = true; // si scrive lì
                A.dirty = true;
                return 0;
            }
        }
        if (viewCtlAt(x, y)) { menuOpenView(A.viewX + A.viewW, barTop()); return 0; } // vista: menu sopra il controllo
        if (pvViewAt(x, y)) { PaneScope ps(pvPane()); menuOpenView(PV.viewX + PV.viewW, barTop()); return 0; } // vista dell'anteprima
        if (y >= A.tabY && y < A.pathY && x >= A.rowX0 && x < A.rowX1) { // fila delle schede
            bool closeHit, plusHit;
            int t = tabHit(x, y, &closeHit, &plusHit);
            if (plusHit) tabNew(A.cur ? A.cur->path : L"", true);
            else if (t >= 0 && closeHit) tabClickClose(t);
            else if (t >= 0) { tabActivate(t); tabDragArm(x, y, t); } // si attiva subito; oltre la soglia si trascina
            return 0;
        }
        if (onPath) { // segmento → ci va; "›" → sottocartelle; spazio vuoto → "Vai a" dalla cartella aperta
            if (!crumbClick(x, y)) gotoOpenHere();
            return 0;
        }
        if (int pe = panelEdgeAt(x, y); pe >= 0) { colDragStart(pe, x, y); return 0; } // bordo di un pannello: larghezza (altezza)
        if (x < A.sidebar.w) { // voce non raggiungibile: il suo glifo chiede se ricollegare o togliere
            if (sideOffHit >= 0) { tipHide(); menuOpenSideOff(sideOffHit, sideOffX); return 0; }
        }
        if (x < A.sidebar.w && favMouseDown(x, y)) return 0; // preferito: cestino, o clic che vale al rilascio (si può trascinare)
        if (x < A.sidebar.w) { // barra laterale
            int si = sideHit(x, y);
            if (si == -2 || si == -3) sideToggleSection(si);
            else if (const SideItem* it = sideItem(si)) sideOpen(SideItem(*it), (wp & MK_CONTROL) != 0); // unità, percorsi di rete, Questo PC
            return 0;
        }
        // Le voci dell'anteprima di una cartella si usano come quelle della lista: lo stesso codice qui
        // sotto, nel suo PaneScope. Il clic dà la tastiera alla lista o all'anteprima
        if (previewTextDown(x, y, (wp & MK_SHIFT) != 0)) return 0; // nel testo: la selezione, e la tastiera all'anteprima
        ListPane* pp = pvPaneAt(x, y);
        if (inPreview(x, y) && !pp) return 0; // nell'anteprima, fuori dalle voci di una cartella e dal testo, niente da cliccare
        PV.keys = pp != nullptr;
        if (!pp && inListFoot(x, y)) return 0; // barra dei tempi e di stato: niente da cliccare oltre la × del filtro
        if (!pp && y < A.listTop) { // intestazione: bordo → larghezza della colonna; altrove → ordinamento
            int b = colBorderAt(x, y);
            if (b >= 0) { colDragStart(b, x, y); return 0; }
            if (int fc = colGlyphAt(x, y); fc >= 0) { menuOpenFilter(fc, colGlyphBox(fc).x); return 0; } // imbuto: il filtro della colonna
            int col = colAt(x);
            if (col < 0) return 0; // Elenco e Icone: fuori dalle etichette
            if (col == A.sortCol) A.sortDesc = !A.sortDesc;
            else { A.sortCol = col; A.sortDesc = kCols[col].desc; } // date e dimensioni dal più recente e dal più grande, il resto dalla A
            resort();
            A.dirty = true;
            return 0;
        }
        PaneScope ps(pp);
        // Barra di scorrimento (verticale a destra, in Elenco in fondo): il cursore si prende, la traccia
        // lo fa saltare lì. A destra delle voci il clic non va oltre, anche fuori dalla barra
        if (tableScrollBarDown(A, lines(), x, y) || x >= itemsRight()) return 0;
        if (!A.cur || y >= A.listTop + A.listH) return 0;
        int r = itemAt(x, y);
        bool shift = (wp & MK_SHIFT) != 0, ctrl = (wp & MK_CONTROL) != 0;
        // Da icona o nome di una voce già selezionata si trascinano i file (il clic
        // vale al rilascio, così si può trascinare tutta la selezione); da ogni altro punto, nome
        // di una voce non selezionata compreso, il clic vale subito e trascinando parte il rettangolo.
        if (r >= 0 && !shift && isSel(A.view[r]) && itemGrabHit(r, x, y)) {
            A.sel = r;
            DD.deferRow = r;
            DD.deferToggle = ctrl;
            A.dirty = true;
            dragArm(x, y, MK_LBUTTON);
            return 0;
        }
        // Destinazione di un collegamento: il clic seleziona la riga come sempre e, se al rilascio non
        // è partito il rettangolo, apre la cartella della destinazione (WM_LBUTTONUP)
        A.linkPress = shift || ctrl ? -1 : linkHit(x, y);
        A.linkPressFor = A.cur ? A.cur->id : 0;
        // Intestazione di un gruppo: chiude o apre al rilascio, se non è partito il rettangolo
        // (che da lì parte come dallo spazio vuoto)
        int gp = r < 0 ? groupHeadAt(x, y) : -1;
        A.groupPressed = gp >= 0;
        if (gp >= 0) { A.groupPressV = A.groups[gp].v; A.groupPressPath = A.cur->path; A.groupPressCol = A.groupCol; }
        mqPress(x, y, r, shift, ctrl);
        return 0;
    }
    case WM_MBUTTONDOWN: { // clic centrale: cartella in nuova scheda, scheda chiusa
        if (A.tdrag.busy()) return 0; // la scheda in mano non si chiude da sotto
        tipHide();
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tabBarPress(y);
        // Un menu aperto: il clic serve a chiuderlo e basta, come col tasto sinistro e come "Vai a"
        // (DESIGN §7): non chiude la scheda sotto (con una sola, la finestra) né apre in una nuova
        // scheda la cartella che c'è sotto (scelta di Zyruel dell'1/12/2026)
        if (A.menu.open) { menuClose(); g_menuClickAt = nowMs(); return 0; }
        if (gotoMouseDown(x, y, true, false)) return 0;
        if (OP.open || statsAt(x, y)) return 0;
        if (fieldAt(x, y)) return 0; // la casella della rinomina copre la voce: niente scheda su un nome che sta cambiando
        if (paneRenameHolds(x, y)) return 0;
        if (paneClickActivate(x, y)) tabBarRestart(y); // in un riquadro non attivo: la scheda nuova o chiusa è sua
        bool closeHit, plusHit;
        int t = tabHit(x, y, &closeHit, &plusHit);
        if (t >= 0) { tabClickClose(t); return 0; }
        if (crumbMiddle(x, y)) return 0;
        if (const SideItem* it = sideItem(sideHit(x, y))) { sideOpen(SideItem(*it), true); return 0; }
        if (int lh = linkHit(x, y); lh >= 0) { linkOpen(lh, true); return 0; } // destinazione di un collegamento
        PaneScope ps(pvPaneAt(x, y)); // una cartella dell'anteprima: anche lei in una nuova scheda
        int r = itemAt(x, y);
        if (r >= 0 && A.cur && (A.cur->e[A.view[r]].attr & FILE_ATTRIBUTE_DIRECTORY))
            tabNew(joinPath(A.cur->path, A.cur->name(A.cur->e[A.view[r]])), false);
        return 0;
    }
    case WM_MBUTTONDBLCLK: { // clic centrali in fretta sulle schede: chiude anche quella arrivata sotto il mouse
        if (A.tdrag.busy()) return 0; // la scheda in mano non si chiude da sotto
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tabBarPress(y);
        // Se il primo clic ha chiuso "Vai a" o un menu, il secondo non chiude la scheda (come
        // gotoDblClk e g_menuClickAt col tasto sinistro); l'ultima scheda resta (tabClickClose)
        if (y >= A.tabY && y < A.tabY + A.tabH && A.tabHoldW > 0 && !A.menu.open && !OP.open) {
            bool closeHit, plusHit;
            int t = tabHit(x, y, &closeHit, &plusHit);
            double now = nowMs();
            if (t >= 0 && !gotoIsOpen() && now - GT.closedAt >= GetDoubleClickTime() &&
                now - g_menuClickAt >= GetDoubleClickTime())
                tabClickClose(t);
            return 0;
        }
        break; // altrove il secondo clic centrale non fa niente (DefWindowProc)
    }
    case WM_RBUTTONDOWN:
        if (A.tdrag.busy()) return 0; // niente selezione né menu con una scheda in mano (WM_CONTEXTMENU sotto)
        tipHide();
        if (!(A.menu.open && menuInside(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) && anyEdgeAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) {
            menuClose(); // la fascia di un bordo: niente riquadro attivato, selezione né menu (onContextMenu)
            return 0;
        }
        if (A.menu.open && !menuInside(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) {
            menuClose(); // poi WM_CONTEXTMENU lo riapre qui, nel riquadro toccato
            if (!A.renaming && !PV.pane.renaming && !statsAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)))
                paneClickActivate(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        } else if (OP.open || gotoIsOpen() || statsAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) {} // sotto il pannello niente menu (WM_CONTEXTMENU) né tastiera che passa alla lista
        else {
            int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
            // Il menu che segue è del riquadro toccato; non su un menu aperto che sporge in un altro
            // riquadro (attivarlo lo chiuderebbe, e si aprirebbe quello di ciò che sta sotto)
            if (!A.renaming && !PV.pane.renaming && !A.menu.open) paneClickActivate(x, y);
            ListPane* pp = pvPaneAt(x, y);
            // Sopra un menu aperto la tastiera resta dov'è; durante una rinomina anche (il tasto destro lì
            // non apre menu, onContextMenu): Invio, Esc e Ctrl+A restano della casella
            if (A.menu.open || A.renaming || PV.pane.renaming) {}
            else if (pp || pvTextAt(x, y)) PV.keys = true; // come il clic: la tastiera a chi si è toccato (la selezione del testo resta)
            else if (x >= A.listX && x < A.listR && y >= A.listTop && y < A.listTop + A.listH) PV.keys = false;
            PaneScope ps(pp);
            dragPressRight(x, y);
        }
        return 0;
    case WM_RBUTTONUP: // senza trascinamento: DefWindowProc manda WM_CONTEXTMENU
        if (DD.armed) { DD.armed = false; ReleaseCapture(); }
        zipDragCancel();
        break;
    case WM_KILLFOCUS:
        tipHide();
        menuClose();
        break;
    case WM_LBUTTONUP:
        MQ.lost = false; // rilasciato: hover e tooltip tornano
        if (g_fieldDrag) { g_fieldDrag = nullptr; ReleaseCapture(); return 0; } // la pressione era nella casella
        if (tabDragUp()) return 0; // una scheda trascinata: rilasciata (un clic sulla scheda prosegue sotto)
        // Il cursore della barra rilasciato, anche se intanto si è aperto un menu (tasto destro):
        // senza, dopo il menu la lista seguirebbe il mouse senza tasto, ed Esc tornerebbe indietro
        listThumbEnd(true);
        if (A.menu.open) {
            if (A.menu.pressed) {
                g_menuClickAt = nowMs();
                // Profili: voce e glifo dal punto del clic, non dall'ultimo movimento (aperta da
                // tastiera, col mouse fermo su un glifo, il clic aprirebbe il profilo invece di salvarlo)
                if (A.menu.kind == MENU_PROFILE) profMenuMove(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                menuExec(menuHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
            }
            A.menu.pressed = false;
            return 0;
        }
        // Il + ha aperto una scheda e si è spostato: col tasto premuto hoverFollowList aspettava, e
        // dopo il rilascio un frame può non arrivare più. Non con un pannello aperto: lì neanche
        // WM_MOUSEMOVE e hoverFollowList toccano l'hover, e resterebbe acceso
        if (!OP.open && !gotoIsOpen()) tabHoverAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (previewTextUp(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) return 0;
        if (colDragEnd(true) || paneDragEnd(true) || favMouseUp(true, (wp & MK_CONTROL) != 0)) return 0;
        {
            // Clic sulla destinazione di un collegamento: premuto e rilasciato lì, senza rettangolo
            int pressed = A.linkPress;
            A.linkPress = -1;
            bool linkClick = pressed >= 0 && MQ.armed && A.cur && A.cur->id == A.linkPressFor &&
                             linkHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) == pressed;
            // Clic sull'intestazione di un gruppo: premuto e rilasciato lì, senza rettangolo
            int head = A.groupPressed && MQ.armed && !MQ.preview ? groupHeadAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) : -1;
            bool headClick = head >= 0 && A.cur && A.groupCol == A.groupPressCol && tableValueSame(A.groups[head].v, A.groupPressV) &&
                             !_wcsicmp(A.cur->path.c_str(), A.groupPressPath.c_str());
            A.groupPressed = false;
            mqEnd(); // il clic è già stato applicato alla pressione
            zipDragCancel();
            dragRelease();
            if (linkClick) { A.linkClickAt = nowMs(); linkOpen(pressed, false); }
            if (headClick) { A.groupClickAt = nowMs(); groupToggle(head); }
        }
        return 0;
    case WM_LBUTTONDBLCLK: {
        int y = GET_Y_LPARAM(lp), x = GET_X_LPARAM(lp);
        tabBarPress(y);
        if (statsAt(x, y)) return 0; // nel pannello F12, come il clic
        // Doppio clic nella casella: la parola. Non se il primo clic era su una voce di menu che l'ha
        // fatta comparire lì sotto ("Rinomina" sopra il nome, in Icone): il secondo non va a lei
        if (nowMs() - g_menuClickAt >= GetDoubleClickTime() && fieldMouseDown(x, y, false, true)) return 0;
        if (gotoDblClk(x, y, (wp & MK_CONTROL) != 0)) return 0;
        // Un menu rimasto aperto dopo il primo clic (voci a spunta): il secondo conta come un clic, al
        // rilascio. Senza, finirebbe alla voce della lista che il menu copre
        if (A.menu.open && menuInside(x, y)) { A.menu.pressed = A.menu.pressedDbl = true; return 0; }
        // Il primo clic era su una voce di menu: il secondo non va a ciò che c'è sotto, anche se la voce
        // ha aperto un altro menu più corto al suo posto ("Raggruppa per…") e il clic cade fuori
        if (nowMs() - g_menuClickAt < GetDoubleClickTime()) return 0;
        int chId = chromeHit(x, y);
        bool nav = chId >= CH_BACK && chId <= CH_UP;
        // ⚙, profili, ▯ ☆ ˅ ◨: il secondo clic non riapre né richiude. Prima delle opzioni: su ⚙, appena
        // aperte, sarebbe un clic fuori dal pannello e le richiuderebbe
        if (chId != CH_NONE && !nav) return 0;
        if (optionsMouseDown(x, y, true)) return 0; // nel pannello il secondo clic conta come un clic
        if (nav) { chromeExec(chId); return 0; } // doppio clic rapido su ← → ↑: due passi
        if (paneEdgeDown(x, y, true)) return 0; // bordo tra due riquadri: i due lati uguali
        if (y >= A.tabY && y < A.tabY + A.tabH && A.tabHoldW > 0) { // × cliccate in fretta: sotto il mouse c'è già la × della scheda dopo
            bool closeHit, plusHit;
            int t = tabHit(x, y, &closeHit, &plusHit);
            if (t >= 0 && closeHit) tabClickClose(t); // l'ultima solo con un clic non in fretta
            return 0;
        }
        if (y >= A.tabY && y < A.pathY && x >= A.rowX0 && x < A.rowX1) return 0;
        if (x < A.sidebar.w && sideOffAt(x, y) >= 0) return 0; // il primo clic ha aperto il menu del glifo: il secondo non lo richiude
        if (int pe = panelEdgeAt(x, y); pe >= 0) { panelEdgeReset(pe); return 0; } // bordo di un pannello: larghezza (o altezza) predefinita
        int b = colBorderAt(x, y);
        if (b >= 0) { colFit(b); return 0; } // bordo tra due colonne: adatta al contenuto
        // Il primo clic ha aperto la destinazione di un collegamento: il secondo non apre la voce
        // che intanto è finita sotto il mouse (o il collegamento stesso, se la cartella è lenta)
        if (nowMs() - A.linkClickAt < GetDoubleClickTime()) { A.linkClickAt = -1e9; return 0; }
        // Intestazione di un gruppo: il primo clic l'ha già chiuso o aperto al rilascio, il secondo non
        // lo riapre né lo richiude (come ˅ della barra laterale: il doppio clic conta come un clic), né
        // apre la voce che intanto è finita sotto il mouse (chiudendo, in fondo la lista scorre)
        if (nowMs() - A.groupClickAt < GetDoubleClickTime()) { A.groupClickAt = -1e9; return 0; }
        if (groupHeadAt(x, y) >= 0) return 0;
        // Nell'anteprima: un file si apre; una cartella (o uno zip) in una nuova scheda in background
        // (navigate, dal PaneScope)
        if (previewTextDblClk(x, y)) return 0; // nel testo dell'anteprima: la parola
        PaneScope ps(pvPaneAt(x, y));
        if (itemAt(x, y) >= 0 && !(wp & (MK_SHIFT | MK_CONTROL))) { A.sel = itemAt(x, y); openSelected(); }
        return 0;
    }
    case WM_XBUTTONDOWN:
        if (A.tdrag.busy()) return TRUE; // Indietro e Avanti non cambiano cartella sotto la scheda in mano
        if (paneRenameHolds(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) return TRUE;
        if (!OP.open && !gotoIsOpen() && !A.menu.open && !statsAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) paneClickActivate(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); // Indietro e Avanti del riquadro sotto il mouse
        historyCmd(GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? M_BACK : M_FWD);
        return TRUE;
    case WM_XBUTTONUP: // già eseguito alla pressione: niente WM_APPCOMMAND da DefWindowProc, si navigherebbe due volte
        return TRUE;
    case WM_APPCOMMAND: { // tasti del browser, gesti del touchpad, tasti laterali sopra la barra del titolo
        int c = GET_APPCOMMAND_LPARAM(lp);
        int id = c == APPCOMMAND_BROWSER_BACKWARD ? M_BACK : c == APPCOMMAND_BROWSER_FORWARD ? M_FWD
               : c == APPCOMMAND_BROWSER_REFRESH ? M_REFRESH : 0;
        if (!id) break; // volume, musica…: a Windows, anche con la scheda in mano
        if (A.tdrag.busy()) return TRUE; // la cartella non cambia sotto la scheda in mano
        PaneScope ps(id == M_REFRESH && previewHasKeys() ? pvPane() : nullptr); // Aggiorna come F5: con la tastiera nell'anteprima rilegge quella
        historyCmd(id);
        return TRUE;
    }
    case WM_CLOSE: {
        if (closeDeferred()) return 0; // operazioni sui file in corso: si chiude quando finiscono
        // Come DefWindowProc, ma misurata: la chiusura di una finestra costava 30–55 ms senza che
        // WM_DESTROY risultasse lento (da-sistemare, 3–4/12). Se lo è, il registro divide in parti
        // il totale, che uiWindowProc scrive già come "messaggio lento 0x0010"
        double t = nowMs();
        t_destroy = DestroyParts();
        DestroyWindow(hwnd);
        double all = nowMs() - t;
        if (all > ui::LOG_MSG) {
            const DestroyParts& p = t_destroy;
            hitchLog("chiusura: WM_DESTROY", 0, p.total);
            static const char* const kNames[] = { "chiusura: schede", "chiusura: appunti", "chiusura: dialoghi",
                                                  "chiusura: trascinamento", "chiusura: salvati e coda" };
            static_assert(sizeof(kNames) / sizeof(*kNames) == DestroyParts::N, "un nome per parte");
            for (int i = 0; i < DestroyParts::N; i++)
                if (p.ms[i] > ui::LOG_CLOSE_PART) hitchLog(kNames[i], 0, p.ms[i]);
            hitchLog("chiusura: resto di DestroyWindow", 0, all - p.total); // finestre figlie (swapchain), DWM
        }
        return 0;
    }
    case WM_ENDSESSION:
        // Windows si spegne o l'utente esce: dopo questo messaggio il processo può finire senza
        // WM_DESTROY. Le schede e i salvataggi in coda si scrivono adesso: nessuno sta aspettando
        if (wp) { InterlockedExchange(&WIN_LIVE->profClosing, 1); sessionEnd(); saveFlush(); logFlush(); }
        return 0;
    case WM_DESTROY: {
        DestroyParts& dp = t_destroy;
        double t0 = nowMs(), t = t0;
        auto part = [&](int i) { double n = nowMs(); dp.ms[i] = n - t; t = n; };
        // Per prima cosa: OleFlushClipboard, qui sotto, può servire i messaggi di altri processi, e
        // una cartella da fuori arrivata intanto finirebbe in una finestra che sparisce (findMainInstance)
        RemovePropW(hwnd, kInstanceProp);
#ifdef ZF_DEV
        devFrameStats(); // core/loop.cpp: i tempi dei frame di ogni finestra, anche l'ultima
#endif
        winsRemove(hwnd); // niente più messaggi dalle altre finestre; quelli già in coda li libera workDrain
        InterlockedExchange(&WIN_LIVE->profClosing, 1); // profili.txt: niente più messaggi a questa finestra
        restartKeep();    // le schede per il riavvio dopo un aggiornamento: il processo le scrive alla fine
        // Dopo un aggiornamento, chiusa prima di aver aperto le altre finestre: le apre adesso, o si
        // perderebbero (il file è già cancellato). Prima di winsClosing: contano, il processo resta
        restartOpenRest();
        bool last = winsClosing();
        if (A.closePending) winHidden(false); // chiusa in attesa e ora finita: non conta più tra le nascoste (A.closePending resta, lo guarda sessionLeave)
        sessionLeave(last, winsShownLast()); // schede.txt: lo scrive saveFlush (qui sotto l'ultima finestra, o a fine processo)
        part(0);
        // I dati messi negli appunti vivono in questo processo: prima di uscire vanno consegnati
        // a Windows, altrimenti un "Incolla" successivo riceve solo l'elenco dei file e perde
        // l'informazione copia/taglia.
        if (g_clipboardOwner) OleFlushClipboard();
        part(1);
        fdRelease();
        part(2);
        dropUnregister();
        if (KillTimer(hwnd, 22)) profilesTimerHandOff(); // tentativi di profili.txt: li continua un'altra finestra
        part(3);
        if (last && g_instanceMutex) { // l'ultima finestra del processo principale
            // Prima i file in coda (schede.txt, impostazioni…): liberato il mutex, un processo
            // principale nuovo può partire subito e leggerli, e senza questa scrittura troverebbe
            // quelli di prima. La finestra non c'è più e nessuno aspetta, come in saveFlush a fine
            // processo. Una volta per chiusura: il tempo va sempre nel registro.
            double ts = nowMs();
            saveFlush();
            hitchLog("chiusura: file salvati", 0, nowMs() - ts);
            CloseHandle(g_instanceMutex);
            g_instanceMutex = nullptr;
        }
        // I dati dei messaggi rimasti in coda (ZF_WORK): dopo saveFlush, che dura decine di ms, anche
        // quello arrivato intanto
        workDrain(hwnd, WM_APP_LISTING, WM_APP_LAST);
        PostQuitMessage(0);
        part(4);
        dp.total = t - t0;
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
