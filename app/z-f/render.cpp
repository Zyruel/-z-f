// [z]f — disegno di un frame: lista virtualizzata, intestazioni, barre, pannello F12. Le parti comuni
// (pannelli, voci, barre in fondo, menu, tooltip) sono del motore, in core/.

// --- i richiami del frame del motore (core/loop.cpp) -------------------------------------------
// Lo scorrimento morbido della lista (solo rotellina): il motore disegna finché non è arrivato
static bool appAnimating() { return fabsf(A.scrollTarget - A.scrollY) > 0.5f; }
static void appAnimEnd() { A.scrollY = A.scrollTarget; } // GPU persa: lo scorrimento arriva subito dov'era diretto
// App è l'anteprima (PaneScope): si disegna all'uscita, non con lo stato scambiato
static bool appFrameHold() { return g_inPane; }
static void appFrameBegin(double dt) {
    A.scrollY = approach(A.scrollY, A.scrollTarget, dt, ui::TAU_SCROLL, 0.5f); // senza animazioni: subito
    if (A.menuWin) return; // il menu del launcher non ha lista né anteprima
    layout();
    clampScroll();
    previewSync(); // la voce sotto il cursore è cambiata: si chiede l'anteprima (su un thread)
    hoverFollowList(); // la lista si è spostata sotto il mouse fermo: l'hover la segue
}

// --- i richiami del disegno del motore (core/draw.cpp) -----------------------------------------
// Le icone di una voce di un pannello (menu, "Vai a"): cartella, unità o file (4, un file che c'è),
// la stessa icona della lista
static void appItemIcon(int icon, const std::wstring* iconPath, bool dim, float x, float y, float ih, float k) {
    const IconEntry* ie = icon == 4 && iconPath ? iconForFile(*iconPath, FILE_ATTRIBUTE_NORMAL, false)
                        : icon == 2 && iconPath ? iconForKey(*iconPath, *iconPath, 0, false, false, slowPath(*iconPath))
                                                : iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
    if (ie) drawIcon(x, y + floorf((ih - I.size) * 0.5f), *ie, fadeA(dim ? C_ICON_HIDDEN : C_ICON, k));
}

// Griglia: nome su GRID_NAME_LINES righe centrate in [x, x + w]. Va a capo dopo l'ultimo spazio,
// trattino o trattino basso che ci sta, o prima dell'ultimo punto (l'estensione va sotto);
// altrimenti dove finisce lo spazio. L'ultima riga finisce in "…".
static void drawGridName(const wchar_t* s, int n, float x, float y, float w, uint32_t col) {
    float lh = (float)F.lineH + px(ui::LINE_GAP);
    int start = 0;
    for (int line = 0; line < ui::GRID_NAME_LINES && start < n; line++, y += lh) {
        int end = n;
        if (line + 1 < ui::GRID_NAME_LINES) {
            int i = start, fit = start, brk = -1;
            float acc = 0;
            while (i < n) {
                int j = i;
                float a = (float)glyphGet(decodeUtf16(s, n, j)).adv;
                if (acc + a > w && i > start) break;
                wchar_t c = s[i];
                if (c == L'.' && i > start) brk = i;
                acc += a;
                i = fit = j;
                if (c == L' ' || c == L'-' || c == L'_') brk = i;
            }
            if (fit < n) end = brk > start ? brk : fit;
        }
        int len = end - start;
        float tw = (float)textWidth(s + start, len);
        drawText(tw <= w ? floorf(x + (w - tw) * 0.5f) : x, y, s + start, len, col, x + w);
        start = end;
        while (start < n && s[start] == L' ') start++;
    }
}

// Nome e icona della vista di un livello di zoom (barra di stato, tooltip)
static const wchar_t* viewName(int zoom) {
    return zoom == ZOOM_DETAILS ? L"Dettagli" : zoom == ZOOM_LIST ? L"Elenco" : L"Icone";
}
static uint32_t viewIcon(int zoom) { return zoom == ZOOM_DETAILS ? IC_DETAILS : zoom == ZOOM_LIST ? IC_LIST : IC_GRID; }
// Controllo della vista nella barra di stato (il disegno lo misura)
static bool viewCtlAt(int x, int y) { return A.viewW > 0 && y >= A.footY - A.statusH && y < A.footY && x >= A.viewX && x < A.viewX + A.viewW; }

// I nomi delle viste, per la larghezza del blocco della vista nelle barre in fondo (barViewW): la
// lista e l'anteprima di una cartella hanno i blocchi larghi uguali, e il nome finisce dove finiscono
// le colonne
static const wchar_t* const kViewNames[] = { viewName(ZOOM_DETAILS), viewName(ZOOM_LIST), viewName(ZOOM_ICONS) };
static const int kViewCount = (int)(sizeof kViewNames / sizeof kViewNames[0]);

// Contatori di cartelle e file nelle barre in fondo, della lista e dell'anteprima; more: la lettura
// si è fermata prima del fondo (anteprima di una cartella enorme), i numeri sono un minimo
static float drawBarCounts(float right, float y0, int dirs, int files, bool more) {
    return drawBarCount(drawBarCount(right, y0, IC_PAGE, files, more) - px(ui::GAP_L), y0, IC_FOLDER, dirs, more);
}

// Cartelle tra le voci della vista della lista di App (anche l'anteprima, nel suo PaneScope), per i
// contatori: contate solo quando cambiano (ViewCounts), non a ogni frame
static int viewDirs() {
    ViewCounts& c = A.counts;
    if (c.forList != A.cur || c.n != A.view.size() || c.dirty) {
        c.dirs = 0;
        for (uint32_t ei : A.view) if (A.cur->e[ei].attr & FILE_ATTRIBUTE_DIRECTORY) c.dirs++;
        c.forList = A.cur; c.n = A.view.size(); c.dirty = false;
    }
    return c.dirs;
}

// Fondo di una voce (finestra): selezione e hover, del motore (core/table-rows.cpp)
static void drawItemBg(int vi, float x, float y, float w, float h) { tableItemBgDraw(A, lines(), vi, x, y, w, h); }

// Icona di una voce in Dettagli ed Elenco, in (x, y): finché non arriva il segnaposto (cartella o
// foglio), poi l'icona vera che lo sostituisce con una dissolvenza incrociata
static void drawRowIcon(const Entry& e, float x, float y, double now) {
    float iconS = (float)I.size;
    bool dir = (e.attr & FILE_ATTRIBUTE_DIRECTORY) != 0, hidden = (e.attr & FILE_ATTRIBUTE_HIDDEN) != 0;
    const IconEntry* ie = iconFor(A.cur, e);
    float ia = ie ? (A.animations ? easeOut((float)(now - ie->readyAt) / ui::DUR_ICON) : 1.0f) : 0.0f;
    if (ie && ia < 1) A.animActive = true;
    if (ia < 1) {
        float pa = 1 - ia;
        if (dir) {
            rect(x, y + floorf(iconS * ui::PH_TAB_Y), floorf(iconS * ui::PH_TAB_W), floorf(iconS * ui::PH_TAB_H), fadeA(C_FOLDER, pa));
            rect(x, y + floorf(iconS * ui::PH_BODY_Y), iconS, iconS - floorf(iconS * ui::PH_BODY_CUT), fadeA(C_FOLDER, pa));
        } else {
            rect(x + floorf(iconS * ui::PH_FILE_X), y, floorf(iconS * ui::PH_FILE_W), iconS, fadeA(C_FILE, pa));
        }
    }
    if (ie) drawIcon(x, y, *ie, fadeA(hidden ? C_ICON_HIDDEN : C_ICON, ia));
}

// Intestazioni dei gruppi visibili (s0: inizio dello scorrimento lungo l'asse; ox, oy: di quanto si
// spostano le voci), del motore (core/table-rows.cpp) con il nome del valore di [z]f; sotto il mouse
// (A.groupHover) solo nel riquadro attivo. In Elenco la riga in alto finisce come il nome in una
// colonna (listParts)
static void drawGroupHeads(float s0, float ox, float oy) {
    tableGroupHeadsDraw(A, lines(), s0, ox, oy, g_paneOther ? -1 : A.groupHover, [](const Group& g) { return colValueLabel(A.groupCol, g.v); });
}

// Voci della lista di App (virtualizzate: solo quelle visibili), cursore, rettangolo e barra di
// scorrimento: la lista principale e, nel suo PaneScope, l'anteprima di una cartella (preview:
// niente copertura a destra in Elenco, il ritaglio lo fa chi chiama; le colonne le decide
// pvPaneLayout, a destra solo Dimensione). cursor: si
// disegna il cursore (solo nella lista che ha la tastiera).
static void drawListItems(double dt, double now, bool preview, bool cursor) {
    float s = A.scale;
    float textOff = floorf((A.rowH - F.lineH) * 0.5f);
    float LX = A.listX;            // la lista inizia dopo la barra laterale
    float listRight = A.listR - A.sbW; // a destra della barra di scorrimento può esserci l'anteprima
    float iconS = (float)I.size;
    float iconX = LX + A.padX;
    float bpX = LX + px(ui::GAP_S), bpW = listRight - LX - px(ui::GAP_S) * 2, bpR = px(ui::R_S); // sfondo delle righe
    float nameX = iconX + iconS + px(ui::GAP_M);
    A.iconX = iconX; A.nameX = nameX; // per il mouse: il trascinamento dei file parte da icona e nome

    hoverFadeUpdate(A.rowFade, A.hover, dt);
    hoverFadeUpdate(A.linkFade, A.linkHover, dt);
    A.listFade = approach(A.listFade, 1, dt, ui::TAU_LIST_IN, 0.01f);
    float enterDy = floorf((1 - A.listFade) * px(ui::LIST_ENTER_DY)); // la lista nuova sale di qualche pixel mentre entra
    if (!A.cur) return;

    float ox, oy; // scorrimento: le voci si spostano in y, in Elenco in x
    scrollOffset(ox, oy);
    oy -= enterDy;
    float s0 = listView() ? ox : oy; // voci visibili lungo l'asse
    int first, last;
    itemsInSpan(s0, s0 + viewLen(), first, last);
    drawGroupHeads(s0, ox, oy);
    double ts = nowMs();
    thumbsFrame(gridView() ? first : -1, gridView() ? last : -1, preview); // miniature: richieste di questa lista
    wchar_t buf[64];
    if (gridView()) {
        if (!preview) {
            A.th.syncMs = nowMs() - ts + A.th.beginMs; // più i risultati e le potature del frame (thumbsBeginFrame)
            A.th.syncMax = std::max(A.th.syncMax, A.th.syncMs);
        }
        ts = nowMs();
        for (int i = first; i < last; i++) {
            const Entry& e = A.cur->e[A.view[i]];
            bool hidden = (e.attr & FILE_ATTRIBUTE_HIDDEN) != 0;
            Box bg = itemBg(i);
            drawItemBg(i, bg.x, A.listTop + bg.y - oy, bg.w, bg.h);
            CellParts p = gridParts(i);
            float dy = A.listTop - oy;
            drawThumb(i, Box{ p.thumb.x, p.thumb.y + dy, p.thumb.w, p.thumb.h }, hidden, now, preview);
            if (A.renaming && (int)A.view[i] == A.renameEntry)
                drawField(A.renameField, p.name.x, p.name.y + dy, p.name.w, A.rowH, s);
            else {
                int n;
                const wchar_t* nm = shownName(A.cur, e, n);
                drawGridName(nm, n, p.name.x, p.name.y + dy, p.name.w, hidden ? C_FAINT : C_TEXT);
            }
        }
        if (!preview) {
            A.th.cellsMs = nowMs() - ts;
            A.th.cellsMax = std::max(A.th.cellsMax, A.th.cellsMs);
        }
    } else if (listView()) { // Elenco: icona e nome, in colonne che scorrono in orizzontale
        for (int i = first; i < last; i++) {
            const Entry& e = A.cur->e[A.view[i]];
            bool hidden = (e.attr & FILE_ATTRIBUTE_HIDDEN) != 0;
            Box bg = itemBg(i);
            float y = A.listTop + bg.y - oy;
            drawItemBg(i, bg.x - ox, y, bg.w, bg.h);
            RowParts p = listParts(i);
            float nx = p.nameX - ox, ne = p.nameEnd - ox;
            drawRowIcon(e, p.iconX - ox, y + floorf((A.rowH - iconS) * 0.5f), now);
            if (A.renaming && (int)A.view[i] == A.renameEntry)
                drawField(A.renameField, nx - px(ui::FIELD_PAD), y + 1, ne + px(ui::GAP_S) - nx, A.rowH - 2, s);
            else {
                int n, keep;
                const wchar_t* nm = shownName(A.cur, e, n, &keep);
                if (keep) drawTextKeepTail(nx, y + textOff, std::wstring(nm, n), keep, hidden ? C_FAINT : C_TEXT, ne);
                else drawText(nx, y + textOff, nm, n, hidden ? C_FAINT : C_TEXT, ne);
            }
        }
    } else {
        for (int i = first; i < last; i++) {
            float y = A.listTop + itemRect(i).y - oy;
            const Entry& e = A.cur->e[A.view[i]];
            bool dir = (e.attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
            // Sfondo della riga: rettangolo arrotondato con un margine, come le liste di Windows 11
            drawItemBg(i, bpX, y, bpW, A.rowH);
            drawRowIcon(e, iconX, y + floorf((A.rowH - iconS) * 0.5f), now);
            bool hidden = (e.attr & FILE_ATTRIBUTE_HIDDEN) != 0;
            uint32_t dimC = isSel(A.view[i]) ? C_DIM_SEL : C_DIM; // sul blu della selezione C_DIM non si legge
            if (A.renaming && (int)A.view[i] == A.renameEntry)
                drawField(A.renameField, nameX - px(ui::FIELD_PAD), y + 1, A.nameEnd + A.padX - nameX, A.rowH - 2, s);
            else {
                int n, keep;
                const wchar_t* nm = shownName(A.cur, e, n, &keep);
                if (keep) drawTextKeepTail(nameX, y + textOff, std::wstring(nm, n), keep, hidden ? C_FAINT : C_TEXT, A.nameEnd);
                else drawText(nameX, y + textOff, nm, n, hidden ? C_FAINT : C_TEXT, A.nameEnd);
            }
            for (int c : kColOrder) { // le altre colonne (columns.cpp), quelle che si vedono
                if (A.colWd[c] <= 0) continue;
                float cx = colStart(c), ce = colEnd(c);
                if (c == COL_LINK) {
                    // Destinazione di un collegamento (links.cpp): si clicca, quindi sotto il mouse ha il
                    // fondo dei controlli piccoli dentro un elemento già evidenziato
                    const LinkTarget* t = linkOf(A.cur, A.view[i]);
                    if (!t) continue;
                    int n = (int)t->path.size();
                    float la = hoverAlpha(A.linkFade, i), lp = px(ui::GAP_S), m = px(ui::GAP_XS);
                    if (la > 0) {
                        float w = std::min((float)textWidth(t->path.c_str(), n), ce - cx);
                        rrect(cx - lp, y + m, w + lp * 2, A.rowH - m * 2, bpR, fadeA(C_HOVER_STRONG, la));
                    }
                    drawText(cx, y + textOff, t->path.c_str(), n, dimC, ce);
                } else if (c == COL_SIZE) {
                    if (!dir || (A.cur->zipLen && A.dirSizes)) { // zip: le cartelle hanno già il totale (zip.cpp)
                        int n = fmtSize(e.size, buf);
                        drawTextRight(cx, ce, y + textOff, buf, n, dimC);
                    } else if (A.dirSizes) { // totale contato in background (dirsize.cpp); mentre conta, attenuato
                        DirSize d;
                        bool computing = false;
                        if (dirSizeGet(joinPath(A.cur->path, A.cur->name(e)), d, computing) && (d.files || !d.denied)) { // illeggibile: niente
                            int n = fmtSize(d.bytes, buf);
                            drawTextRight(cx, ce, y + textOff, buf, n, computing ? C_FAINT : dimC);
                        }
                    }
                } else if (int n = colText(A.cur, c, e, buf)) {
                    drawText(cx, y + textOff, buf, n, dimC, ce);
                }
            }
        }
    }

    // Cursore (core/table-rows.cpp): pillola a sinistra, contorno se la voce non è selezionata.
    // Scivola tra le voci; con una cartella nuova o un salto lungo si sposta e basta
    bool cursorOn = cursor && A.sel >= 0 && A.sel < (int)A.view.size();
    tableCursorDraw(A, lines(), cursor, cursorOn ? itemBg(A.sel) : Box{}, A.cur, ox, oy, dt);
    drawMarquee(preview);
    float itemsR = itemsRight(); // in Elenco fino al bordo della lista: niente barra verticale
    if (A.listFade < 1) rect(LX, A.listTop, itemsR - LX, A.listH, fadeA(C_BG, (1 - A.listFade) * ui::LIST_ENTER_COVER));

    // Elenco: le colonne tagliate a destra non entrano nell'anteprima, che non ridipinge il suo
    // fondo (a sinistra le copre la barra laterale, disegnata dopo)
    if (listView() && !preview) rect(itemsR, A.listTop, A.paneX + A.paneW - itemsR, A.listH, C_BG);
    // Barra di scorrimento: verticale a destra, in Elenco orizzontale in fondo alla lista
    tableScrollBarDraw(A, lines());
    if (A.view.empty() && A.groups.empty()) { // con i gruppi tutti chiusi restano le intestazioni
        const wchar_t* msg = !filtering() ? L"Cartella vuota" : L"Nessun risultato per il filtro";
        drawText(iconX, A.listTop + A.rowH * 0.5f, msg, (int)wcslen(msg), C_DIM);
    }
}

// Campo del filtro della lista di App (anche l'anteprima, nel suo PaneScope) nella barra in fondo
// a partire da fltX, alto la barra in y0: sempre visibile (si scrive ovunque nella lista, qui si
// vede), largo quanto vuole il layout ma mai oltre right (i contatori, a GAP_L); troppo stretto per
// servire, non si disegna. more: cartella letta in parte (anteprima), il numero è un minimo. Il campo
// è del motore (core/table-rows.cpp)
static void drawBarFilter(float right, float y0, double dt, bool more) { tableFilterBarDraw(A, A, lines(), right, y0, dt, A.cur != nullptr, more); }

// Un riquadro, quello di App (il riquadro attivo, o un altro nel suo PaneOn: panesDraw): lista,
// intestazione, anteprima, fila di schede, riga del percorso, barre in fondo
static void paneDraw(double dt, double now) {
    // Quello che è della finestra (un mouse, un menu, i bordi trascinati, gli avvisi) si vede solo nel
    // riquadro attivo: negli altri niente hover, menu aperti né cursore (DESIGN §7, "Riquadro attivo")
    bool act = !g_paneOther;
    float textOff = floorf((A.rowH - F.lineH) * 0.5f);
    // --- voci (virtualizzate: solo quelle visibili) ---
    drawListItems(dt, now, false, act && !previewHasKeys());
    float LX = A.listX;            // la lista inizia dopo la barra laterale
    float listRight = A.listR - A.sbW; // a destra della barra di scorrimento può esserci l'anteprima

    // --- intestazione colonne (disegnata dopo le righe, le copre) ---
    float headY = A.bodyY;
    rect(LX, headY, A.listR - LX, A.headH, C_HEADER);
    rect(LX, headY + A.headH - 1, A.listR - LX, 1, C_LINE);
    if (A.zoom != ZOOM_DETAILS) { // solo le etichette per ordinare, a sinistra (le colonne non ci sono)
        A.sortN = 0;
        A.sortC[A.sortN++] = COL_NAME;
        for (int c : kColOrder) if (colSortLabel(c)) A.sortC[A.sortN++] = c;
        int arrow = colArrow();
        float x = LX + A.padX, y = headY + textOff, xMax = listRight - A.padX;
        for (int i = 0; i < A.sortN; i++) {
            A.sortX[i] = x;
            int c = A.sortC[i];
            bool f = A.colFilter.on(c); // filtrata: in C_ACCENT, con l'imbuto dopo il titolo
            x = drawText(x, y, colTitle(c, c == arrow), f ? C_ACCENT : C_DIM, xMax);
            if (f && x + px(ui::GAP_XS) + F.lineH <= xMax) {
                drawUiIcon(x + px(ui::GAP_XS), headY, (float)F.lineH, A.headH - 1, IC_FILTER, C_ACCENT);
                x += px(ui::GAP_XS) + F.lineH;
            }
            x += px(ui::GAP_XL);
        }
        A.sortX[A.sortN] = x;
    } else { // titoli, freccia, imbuto del filtro e bordo sotto il mouse: il motore (i bordi dei pannelli non sono qui)
        tableHeadDraw(kCols, A, A, A, colHead(), A.padX, act, colFltMenu(), dt);
    }

    drawPreview(dt);

    drawTabs(dt); // prima della riga del percorso: la scheda attiva ci sconfina e la riga ne copre il fondo

    // --- riga del percorso: [←][→][↑] percorso a segmenti [☆][˅][◨] ---
    float rx0 = A.rowX0, rw = A.rowX1 - A.rowX0;
    rect(rx0, A.pathY, rw, A.topH, C_BAR);
    rect(rx0, A.pathY + A.topH - 1, rw, 1, C_LINE);
    {
        float bx = rx0 + px(ui::GAP_S) + A.navW * 3 + px(ui::GAP_M); // a sinistra ← → ↑
        float bw = A.rowX1 - px(ui::GAP_S) - A.navW * 2 - A.navMenuW - px(ui::GAP_M) - bx; // a destra ☆ ˅ ◨
        float by = A.pathY + floorf((A.topH - A.rowH) * 0.5f), bh = A.rowH;
        float ty = by + textOff;
        drawCrumbs(bx, bx + bw, by, bh, ty, dt);
        drawChromeToolbar();
    }

    // --- in basso: barra dei tempi e barra di stato (con il filtro) ---
    // Barra laterale e anteprima arrivano in fondo alla finestra: queste stanno tra le due, sotto la
    // lista, perché parlano della lista (filtro, contatori, vista). Con l'anteprima in basso stanno
    // sopra di lei (footY).
    float sy0 = A.footY - A.statusH, bx0 = A.listX, bx1 = A.listR;
    drawBarBand(bx0, bx1, sy0, A.statusH);
    if (A.timesH > 0) { // tempi misurati, solo con l'opzione (barra_tempi)
        float ty0 = sy0 - A.timesH;
        drawBarBand(bx0, bx1, ty0, A.timesH);
        if (A.cur) {
            wchar_t t[256];
            int n = _snwprintf(t, 255,
                L"lettura %.2f ms · chiavi %.2f · ordinamento %.2f · filtro %.2f · frame %.2f · avvio %.0f ms · F12",
                A.cur->enumMs, A.cur->keyMs, A.sortMs, A.filterMs, A.frameMs, A.startupMs);
            decimalComma(t, n);
            drawText(bx0 + A.padX, ty0 + textOff, t, n, C_DIM, bx1 - A.padX);
        }
    }
    {
        wchar_t buf[256];
        float y = sy0 + textOff;
        float fx = A.fltX;
        // A destra la vista con lo zoom; prima, dopo una barretta, contatori di cartelle e file (della
        // vista, quindi rispettano il filtro) e la selezione; dopo il filtro avvisi e
        // "caricamento…", che si fermano prima della parte destra. Si calcola prima la parte destra:
        // con la lista stretta il filtro si accorcia per lasciarle posto.
        float rightX = bx1 - A.padX + px(ui::GAP_S); // il fondo del controllo della vista sporge di GAP_S
        {
            // Vista: si clicca (menu delle viste) e ci si gira la rotellina (zoom). Sotto il mouse, e col
            // suo menu aperto, ha il fondo dei pulsanti della barra del percorso. Largo come nella
            // banda dell'anteprima (barViewW)
            float w = barViewW(viewName(A.zoom), kViewNames, kViewCount);
            A.viewX = rightX - w; A.viewW = w;
            float ha = 0;
            if (act) {
                hoverFadeUpdate(A.viewFade, A.viewHover ? 0 : -1, dt);
                ha = A.menu.open && A.menu.kind == MENU_VIEW && !A.menu.preview ? 1.0f : hoverAlpha(A.viewFade, 0);
            }
            rightX = drawBarView(rightX, sy0, w, viewIcon(A.zoom), viewName(A.zoom), ha, true);
        }
        if (A.cur) {
            int dirs = viewDirs();
            rightX = drawBarCounts(rightX, sy0, dirs, (int)A.view.size() - dirs, false);
        }
        drawBarFilter(rightX, sy0, dt, false);
        float leftX = fx + A.fltW + px(ui::GAP_L);
        if (A.cur) {
            uint64_t bytes = 0;
            int k = selCount(&bytes);
            if (k > 1) {
                wchar_t sz[32];
                fmtSize(bytes, sz);
                int n = _snwprintf(buf, 255, L"%s selezionati%s%s   \x00B7   ", withThousands((uint64_t)k).c_str(),
                                   bytes ? L"  " : L"", bytes ? sz : L"");
                float sx = std::max(leftX, rightX - textWidth(buf, n));
                drawText(sx, y, buf, n, C_ACCENT, rightX);
                rightX = sx;
            }
        }
        float leftMax = rightX - px(ui::GAP_L);
        // L'avviso è del riquadro: si legge nella sua barra, anche se non è attivo (DESIGN §7)
        if (!A.note.text.empty()) drawNotice(leftX, sy0, A.statusH, leftMax, A.note);
        else if (A.loading && nowMs() - A.loadStart > ui::LOADING_AFTER) drawText(leftX, y, L"caricamento\x2026", 12, C_DIM, leftMax);
    }
}

// F12 si apre o si chiude (statsToggle): i peggiori di [z]f ripartono da zero, come quelli del motore
static void appStatsReset() {
    A.prevPaneMax = A.dropUiMax = A.mqMax = A.crumbMax = 0;
    A.th.texMax = A.th.syncMax = A.th.cellsMax = 0;
}

// Le righe di [z]f nel pannello F12 (core/stats.cpp): la cartella corrente in cima, poi
// osservatore, menu, trascinamento, operazioni sui file, anteprima, miniature, icone; nell'avvio la
// prima icona
static void appStatsRows(StatsRows& s, int part) {
    if (part == STATS_TOP) {
        s.head(L"Cartella corrente");
        s.row(L"elementi", L"%.0f%s", (double)A.cur->e.size(), L"");
        s.row(L"lettura", L"%.2f ms%s", A.cur->enumMs, L"");
        s.row(L"chiavi di ordinamento", L"%.2f ms%s", A.cur->keyMs, L"");
        s.row(L"ordinamento", L"%.2f ms%s", A.sortMs, L"");
        s.row(L"filtro", L"%.2f ms%s", A.filterMs, L"");
        if (A.groups.empty()) s.rowf(L"gruppi", L"—");
        else s.rowf(L"gruppi", L"%.2f ms · %d %s", A.groupMs, (int)A.groups.size(), A.groups.size() == 1 ? L"gruppo" : L"gruppi");
        return;
    }
    if (part == STATS_STARTUP) {
        if (I.firstAt > 0) s.row(L"prima icona", L"a %.1f ms%s", I.firstAt, L"");
        return;
    }
    if (A.cur && A.cur->path.empty()) s.rowf(L"aggiornamento automatico", L"—");
    else s.rowf(L"aggiornamento automatico", L"%s · %d notifiche · %d ricariche", A.watching ? L"attivo" : L"non attivo",
                A.notifyCount, A.refreshCount);
    // Cambiamenti tra la lettura e l'osservatore pronto (watch.cpp, WATCH_MISSED)
    if (A.watchMissed) s.row(L"cambiamenti prima dell'osservatore", L"%.0f%s", (double)A.watchMissed, L"");
    if (A.refreshCount) s.row(L"ultima ricarica (da notifica a schermo)", L"%.1f ms%s", A.refreshLatency, L"");
    if (A.ourMenuMs > 0) s.row(L"menu contestuale: apertura", L"%.3f ms%s", A.ourMenuMs, L"");
    if (A.colFltMenuMs > 0) s.row(L"menu del filtro di una colonna: apertura, con i conteggi", L"%.2f ms%s", A.colFltMenuMs, L"");
    if (A.dropRegisterMs > 0) s.row(L"trascinamento: registrazione (OLE)", L"%.1f ms%s", A.dropRegisterMs, L"");
    if (A.dropMs > 0) s.row(L"trascinamento: rilascio e operazione (thread)", L"%.1f ms%s", A.dropMs, L"");
    if (A.dropUiMax > 0) s.row(L"trascinamento: chiamata più lenta (UI)", L"%.2f ms%s", A.dropUiMax, L"");
    if (A.fileOpMs > 0) s.row(L"copia, spostamento, Cestino (thread)", L"%.1f ms%s", A.fileOpMs, L"");
    if (A.copyNamesN > 0) {
        wchar_t ex[32];
        _snwprintf(ex, 31, A.copyNamesN == 1 ? L" (%d nome)" : L" (%d nomi)", A.copyNamesN); ex[31] = 0;
        s.row(L"copia nella stessa cartella: nomi liberi (thread)", L"%.2f ms%s", A.copyNamesMs, ex);
    }
    if (g_zipLastMs > 0) {
        wchar_t ex[48];
        _snwprintf(ex, 47, L" (%ld voci)", (long)g_zipLastEntries); ex[47] = 0;
        s.row(L"zip: directory centrale (thread)", L"%.1f ms%s", (double)g_zipLastMs, ex);
    }
    if (A.zipMs > 0) {
        wchar_t ex[48];
        _snwprintf(ex, 47, L" (%.1f MB)", A.zipBytes / 1048576.0); ex[47] = 0;
        s.row(L"zip: ultima estrazione (thread)", L"%.1f ms%s", A.zipMs, ex);
    }
    if (DS.wake) {
        EnterCriticalSection(&DS.lock);
        double ms = DS.busyMs;
        wchar_t ex[64];
        _snwprintf(ex, 63, L" · %llu cartelle · %zu in memoria", (unsigned long long)DS.counted, DS.cache.size()); ex[63] = 0;
        LeaveCriticalSection(&DS.lock);
        s.row(L"dimensione cartelle (thread)", L"%.0f ms%s", ms, ex);
    }
    if (LK.wake) {
        EnterCriticalSection(&LK.lock);
        double ms = LK.busyMs;
        wchar_t ex[64];
        _snwprintf(ex, 63, L" · %llu letti · peggiore %.1f ms", (unsigned long long)LK.read, LK.maxMs); ex[63] = 0;
        LeaveCriticalSection(&LK.lock);
        s.row(L"collegamenti (thread)", L"%.1f ms%s", ms, ex);
    }
    if (A.sideMs > 0) s.row(L"barra laterale: voci locali (thread)", L"%.1f ms%s", A.sideMs, L"");
    if (A.sideSlowN) {
        wchar_t ex[48];
        _snwprintf(ex, 47, L" · %d voci", A.sideSlowN); ex[47] = 0;
        s.row(L"barra laterale: rete e ottiche (thread)", L"%.1f ms%s", A.sideSlowMs, ex);
    }
    if (A.netReconnectMs >= 0) {
        wchar_t ex[64];
        _snwprintf(ex, 63, L" · esito UI %.2f ms · codice %lu", A.netDoneMs, (unsigned long)A.netReconnectErr); ex[63] = 0;
        s.row(L"Ricollega (dal clic, thread)", L"%.1f ms%s", A.netReconnectMs, ex);
    }
    if (A.favOpenMs >= 0) {
        wchar_t ex[32];
        _snwprintf(ex, 31, L" · codice %lu", (unsigned long)A.favOpenErr); ex[31] = 0;
        s.row(L"preferito-file aperto (thread)", L"%.1f ms%s", A.favOpenMs, A.favOpenErr ? ex : L"");
    }
    if (g_profMergeUs > 0) s.row(L"profili: rilettura e unione (thread)", L"%.2f ms%s", (double)g_profMergeUs / 1000, L"");
    if (A.themeMs >= 0) s.row(L"tema: ultima applicazione (UI)", L"%.3f ms%s", A.themeMs, A.themeChanged ? L" (cambiato)" : L" (uguale)");
    if (A.fdHookMs > 0) s.row(L"dialoghi: notifica più lenta (UI)", L"%.3f ms%s", A.fdHookMs, L"");
    if (g_fdJumpUs > 0) s.row(L"dialoghi: ultimo salto (thread)", L"%.1f ms%s", (double)g_fdJumpUs / 1000, L"");
    int nUndo = 0, nRedo = 0;
    undoCounts(nUndo, nRedo);
    if (A.undoRecMs > 0 || nUndo || nRedo) {
        s.rowf(L"annulla: cronologia", L"%d da annullare · %d da ripetere", nUndo, nRedo);
        s.row(L"annulla: registrazione (UI)", L"%.3f ms%s", A.undoRecMs, L"");
    }
    if (A.undoMs > 0) s.row(L"annulla o ripeti: esecuzione (thread)", L"%.1f ms%s", A.undoMs, L"");
    if (A.shellObjMs > 0) s.row(L"copia, taglia, trascina, menu (UI)", L"%.2f ms%s", A.shellObjMs, L"");
    if (A.gotoCands) {
        wchar_t ex[48];
        _snwprintf(ex, 47, L" (%d candidati)", A.gotoCands); ex[47] = 0;
        s.row(L"Vai a: apertura", L"%.2f ms%s", A.gotoOpenMs, ex);
        s.row2(L"Vai a: ricerca a ogni tasto", A.gotoSearchMs, A.gotoSearchMax);
        if (A.gotoReadMs > 0) {
            _snwprintf(ex, 47, L" (%d cartelle)", A.gotoReadDirs); ex[47] = 0;
            s.row(L"Vai a: sottocartelle (sul thread)", L"%.1f ms%s", A.gotoReadMs, ex);
        }
    }
    if (A.mqMax > 0) s.row2(L"rettangolo: aggiornamento", A.mqMs, A.mqMax);
    s.row2(L"percorso: segmenti (UI, per frame)", A.crumbMs, A.crumbMax);
    if (A.colFitMs > 0) s.row(L"colonne: adatta al contenuto", L"%.2f ms%s", A.colFitMs, L"");
    if (A.prevKind) {
        wchar_t ex[48];
        _snwprintf(ex, 47, L" (%s)", A.prevKind); ex[47] = 0;
        s.row(L"anteprima: lettura (thread)", L"%.1f ms%s", A.prevReadMs, ex);
        s.row(L"anteprima: decodifica (thread)", L"%.1f ms%s", A.prevDecodeMs, L"");
        s.row(L"anteprima: texture (thread UI)", L"%.2f ms%s", A.prevTexMs, L"");
        if (A.prevLayoutMs >= 0) s.row(L"anteprima: impaginazione del Markdown (UI)", L"%.2f ms%s", A.prevLayoutMs, L"");
        if (A.textCopyMs >= 0) {
            _snwprintf(ex, 47, L" (%d caratteri)", A.textCopyChars); ex[47] = 0;
            s.row(L"anteprima: copia del testo (UI)", L"%.2f ms%s", A.textCopyMs, ex);
        }
        s.row(L"atlante dei glifi: svuotato perché pieno", L"%.0f%s", (double)F.fullCount, L" volte"); // row prende un double
        if (A.prevPaneMax > 0) s.row2(L"anteprima: voci di una cartella (UI, per frame)", A.prevPaneMs, A.prevPaneMax);
        if (previewWatching() || A.prevNotifyCount || A.prevRefreshCount) { // come l'aggiornamento della lista
            s.rowf(L"anteprima: aggiornamento automatico", L"%s · %d notifiche · %d riletture", previewWatching() ? L"attivo" : L"non attivo",
                   A.prevNotifyCount, A.prevRefreshCount);
            if (A.prevRefreshCount) s.row(L"anteprima: ultima rilettura (da notifica a schermo)", L"%.1f ms%s", A.prevRefreshLatency, L"");
        }
    }
    if (g_wicFirstMs > 0) s.row(L"primo caricamento di WIC", L"%.1f ms%s", (double)g_wicFirstMs, L" (thread: anteprima o miniature)");
    if (A.th.threads) { // griglia: fonti delle miniature, texture, memoria, prima schermata
        static const wchar_t* src[4] = { L"miniature: cache di Windows (thread)", L"miniature: WIC (thread)",
                                         L"miniature: shell (thread)", L"miniature: icone grandi (thread)" };
        for (int k = 0; k < 4; k++)
            if (A.th.n[k]) {
                wchar_t ex[48];
                _snwprintf(ex, 47, L" (%d)", A.th.n[k]); ex[47] = 0;
                s.row(src[k], L"media %.2f ms%s", A.th.ms[k] / A.th.n[k], ex);
            }
        s.row2(L"miniature: texture (thread UI, per frame)", A.th.texMs, A.th.texMax);
        if (A.th.atlasMs > 0) s.row(L"miniature: creazione dell'atlante (UI)", L"%.2f ms%s", A.th.atlasMs, L"");
        s.row2(L"griglia: risultati e richieste (UI)", A.th.syncMs, A.th.syncMax);
        s.row2(L"griglia: disegno delle voci (UI)", A.th.cellsMs, A.th.cellsMax);
        s.rowf(L"miniature: in memoria", L"%d in RAM (%.0f MB) · %d sulla GPU (%.0f MB)", A.th.inRam, A.th.ramMB,
               A.th.onGpu, A.th.vramMB);
        if (A.th.firstMs > 0) s.row(L"miniature: prima schermata completa", L"%.0f ms%s", A.th.firstMs, L"");
    }
    if (A.menuItems) {
        wchar_t ex[32];
        _snwprintf(ex, 31, L" (%d voci)", A.menuItems); ex[31] = 0;
        s.row(L"menu della shell: costruzione (thread)", L"%.1f ms%s", A.menuMs, ex);
    }
    if (A.verbItems) {
        wchar_t ex[32];
        _snwprintf(ex, 31, L" (%d voci)", A.verbItems); ex[31] = 0;
        s.row(L"comando della shell: preparazione (thread)", L"%.1f ms%s", A.verbMs, ex);
    }
    s.rowf(L"icone", L"%d px · %d caricate · %d fallite · media %.2f ms", I.size, I.loaded, I.failed,
           (I.loaded + I.failed) ? I.totalMs / (I.loaded + I.failed) : 0.0);
}

// Il contenuto della finestra di [z]f: riquadri, barra laterale, cornice, pannello F12 e pannelli sovrapposti,
// dal fondo già pulito e dai quad già mappati (render). Il menu del launcher non lo disegna (A.menuWin)
static void appDrawWindow(double dt, double now) {
    thumbsBeginFrame(); // risultati arrivati e potature delle miniature: della finestra, una volta per frame
    panesDraw(dt, now); // i riquadri non attivi, poi quello attivo (panes.cpp, paneDraw)
    drawSidebar(dt);
    panesDrawEdges();
    drawChromeTitle(dt); // ⚙, profili, ▯ e pulsanti di sistema: della finestra

    // Il pannello F12 (core/stats.cpp) nel riquadro attivo, fino al suo bordo destro (con uno solo,
    // la finestra). Con l'anteprima in basso scende fino alle barre dell'anteprima (pvGeom): sopra
    // quelle della lista, con la lista bassa, restano poche righe
    if (A.cur) drawStats(A.paneX + A.paneW, A.bodyY, A.prevBottom && A.prevW > 0 ? A.prevY + A.prevH - A.statusH : A.footY - A.footH);
    else A.statsW = 0;

    drawDrop(); // destinazione del trascinamento, sopra liste e barre
    drawTabDrag(dt); // la scheda trascinata: dove sta, le guide e il suo cartellino
    drawOptions(dt);
    drawGoto(dt);
    if (A.menu.open) drawMenu(dt); // sopra a tutto
    else drawTooltip();
}
