// [z]f — lista col mouse: selezione col rettangolo e colonne ridimensionabili.
//
// Rettangolo: il trascinamento dei file parte da icona e nome di una voce già
// selezionata (drag.cpp); da tutto il resto della lista (nome di una voce non selezionata, parte
// vuota della colonna Nome, le altre colonne, margine, spazio sotto le righe) parte il
// rettangolo, oltre la soglia di trascinamento di Windows. Il clic vale subito, come sempre;
// se poi parte il rettangolo si riparte dalla selezione che c'era prima del clic.
// In Dettagli prende le righe che tocca in altezza, in Elenco e Icone le voci che tocca; senza
// tasti sostituisce la selezione, Ctrl alterna, Shift aggiunge. Il punto di partenza è in
// coordinate del contenuto: resta sulla sua voce anche quando la lista scorre (in Elenco in
// orizzontale), e quando la vista o la geometria si rifanno (mqFollow; dallo spazio vuoto, una vista
// con le linee sull'altro asse lo chiude: mqAxisLost). Esc rimette la selezione di prima.
//
// Colonne: i bordi si afferrano nell'intestazione (colBorderAt, in app.cpp); ogni bordo comanda la
// colonna alla sua destra. Doppio clic: adatta quella colonna al testo più largo. Le larghezze si
// salvano in impostazioni.txt al rilascio, mai durante il trascinamento. Lo stesso codice muove i
// bordi della barra laterale e dell'anteprima (panelEdgeAt); per loro il doppio clic torna alla
// larghezza predefinita (all'altezza, per l'anteprima in basso).

enum { MQ_REPLACE, MQ_TOGGLE, MQ_ADD };

struct Marquee {
    bool armed = false;         // tasto premuto nella lista, fuori da icona e nome
    bool active = false;        // oltre la soglia: il rettangolo c'è
    POINT down = {};            // dove è stato premuto (client)
    float x0 = 0, y0 = 0;       // inizio in coordinate del contenuto (itemRect: con lo scorrimento)
    int start = -1;             // voce di partenza (sullo spazio vuoto la più vicina): quando la vista si rifà l'inizio si sposta con lei (mqFollow)
    int startVi = -1;           // il suo indice nella vista, finché A.view non cambia (mqFollow gira a ogni layout)
    bool onItem = false;        // premuto su start, non sullo spazio vuoto
    float startX = 0, startY = 0; // dove stava la sua cella (itemRect)
    int x = 0, y = 0;           // ultima posizione del mouse (client, anche fuori dalla finestra)
    int mode = MQ_REPLACE;
    uint64_t cur = 0;           // Listing::id della cartella su cui è partito: una ricarica lo aggiorna (mqReload); se cambia (un'altra cartella, scheda) si smette. L'id, non l'indirizzo: un Listing nuovo può prendere quello di uno liberato (navigazione, schede, anteprima)
    bool lst = false;           // partito in Elenco (linee in orizzontale): dallo spazio vuoto, con la vista passata all'altro asse, il rettangolo non parte o si chiude (mqAxisLost)
    bool preview = false;       // partito nell'anteprima: si aggiorna nel suo PaneScope (mqScope)
    std::vector<uint8_t> base;  // selezione prima del clic (per indice di voce)
    int sel = 0, anchor = -1;   // cursore e ancora prima del clic
    bool lost = false;          // chiuso col tasto ancora premuto (un'altra cartella, Esc): fino al rilascio niente hover né tooltip
};
static thread_local Marquee* t_mq = nullptr; // della finestra (base.h, ZF_WIN; winStateNew)
#define MQ ZF_WIN(t_mq, "MQ")

static bool boxHit(const Box& b, float x, float y) { return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h; }

// La lista del rettangolo, per un PaneScope: quella dell'anteprima se è partito lì (nullptr: la
// principale, o si è già nello scope)
static ListPane* mqScope() { return MQ.preview ? pvPane() : nullptr; }

// La lista mostra ancora la cartella del rettangolo (nel suo PaneScope)
static bool mqSameList() { return A.cur && A.cur->id == MQ.cur && A.selFlags.size() == MQ.base.size(); }

// Partito dallo spazio vuoto, e la vista ha ora le linee sull'altro asse (Ctrl+rotellina tra Dettagli o
// Icone ed Elenco col tasto premuto): l'inizio segue solo lungo l'asse delle linee (mqFollow), e
// sull'altro resterebbe la coordinata della vista di prima (in Dettagli fino a migliaia di pixel più in
// basso), fuori dalla lista. Lo chiedono anche mqUpdate e mqStart: nell'anteprima la vista cambia
// subito e la geometria al frame dopo (previewZoom), e un movimento in mezzo selezionerebbe con le
// coordinate di prima
static bool mqAxisLost() { return !MQ.onItem && listView() != MQ.lst; }

// Punto della finestra in coordinate del contenuto (quelle di itemRect)
static void toContent(float x, float y, float& cx, float& cy) {
    float ox, oy;
    scrollOffset(ox, oy);
    cx = x + ox;
    cy = y - A.listTop + oy;
}

// Il tasto è stato premuto su icona e nome di una voce (Dettagli, Elenco), o su miniatura e nome
// (Icone): se è selezionata, lì parte il trascinamento dei file
static bool itemGrabHit(int r, int x, int y) {
    float cx, cy;
    toContent((float)x, (float)y, cx, cy);
    if (gridView()) {
        CellParts p = gridParts(r);
        return boxHit(p.thumb, cx, cy) || boxHit(p.name, cx, cy);
    }
    const Entry& e = A.cur->e[A.view[r]];
    int n;
    const wchar_t* nm = shownName(A.cur, e, n);
    float tw = (float)textWidth(nm, n);
    if (listView()) {
        RowParts p = listParts(r);
        return cx >= p.iconX && cx < std::min(p.nameX + tw, p.nameEnd) + px(ui::GAP_S);
    }
    float nameEnd = std::min(A.nameX + tw, A.nameEnd);
    return x >= A.iconX && x < nameEnd + px(ui::GAP_S);
}

// Voce nella cella che contiene il punto (coordinate del contenuto), riportata tra le voci che ci
// sono: con i gruppi in quello lungo l'asse (da un'intestazione, la prima linea; da un gruppo chiuso,
// la prima linea del primo aperto dopo o, se non ce ne sono, l'ultima di quello prima: la più
// vicina). Dove parte e dove arriva il rettangolo
static int cellAt(float cx, float cy) {
    int n = (int)A.view.size(), pl = A.perLine;
    if (n == 0) return 0;
    bool lst = listView();
    float along = lst ? cx - A.cellX : cy, cross = lst ? cy : cx - A.cellX;
    int first = 0, cnt = n;
    if (!A.groups.empty()) {
        int gs = (int)A.groups.size(), g = groupAtLen(along), o = g;
        while (o < gs && A.groups[o].n == 0) o++;
        if (o == gs) for (o = g; o > 0 && A.groups[o].n == 0; o--) {}
        const Group& gr = A.groups[o];
        along = o == g ? along - gr.at - groupHeadLen() : o > g ? 0 : ((float)groupLines(gr) - 0.5f) * lineLen();
        if (lst) cross -= A.rowH;
        first = gr.first;
        cnt = gr.n;
    }
    int line = std::max(0, (int)floorf(along / lineLen()));
    int k = gridView() || lst ? std::max(0, std::min(pl - 1, (int)floorf(cross / (lst ? A.cellH : A.cellW)))) : 0;
    return first + std::max(0, std::min(cnt - 1, line * pl + k));
}

// Il punto premuto in coordinate del contenuto e la voce di partenza (r: la riga premuta; -1 lo spazio
// vuoto, dove vale la voce più vicina), nella geometria di adesso
static void mqAnchor(int r) {
    toContent((float)MQ.down.x, (float)MQ.down.y, MQ.x0, MQ.y0);
    MQ.lst = listView();
    MQ.start = MQ.startVi = -1;
    MQ.onItem = r >= 0;
    if (!A.view.empty()) {
        int vi = r >= 0 ? r : cellAt(MQ.x0, MQ.y0);
        Box b = itemRect(vi);
        MQ.start = (int)A.view[vi];
        MQ.startVi = vi;
        MQ.startX = b.x;
        MQ.startY = b.y;
    }
}

static void mqEnd() {
    bool was = MQ.armed || MQ.active;
    MQ.armed = MQ.active = false;
    if (!was) return;
    // Col tasto ancora premuto il WM_MOUSEMOVE che segue ReleaseCapture rimetterebbe hover e tooltip
    // a metà del gesto (mqMouseMove li tiene fermi fino al rilascio)
    MQ.lost = GetKeyState(VK_LBUTTON) < 0;
    KillTimer(A.hwnd, 10);
    std::vector<uint8_t>().swap(MQ.base);
    if (GetCapture() == A.hwnd) ReleaseCapture();
    A.dirty = true;
}

// Tasto sinistro premuto nella lista fuori da icona e nome (r: riga, -1 = spazio vuoto: sotto le
// righe, tra i gruppi o sull'intestazione di un gruppo)
static void mqPress(int x, int y, int r, bool shift, bool ctrl) {
    MQ.base = A.selFlags;
    MQ.sel = A.sel;
    MQ.anchor = A.anchor;
    MQ.cur = A.cur ? A.cur->id : 0;
    MQ.preview = g_inPane > 0;
    MQ.armed = true;
    MQ.down = { x, y };
    MQ.x = x; MQ.y = y;
    mqAnchor(r);
    MQ.mode = shift ? MQ_ADD : ctrl ? MQ_TOGGLE : MQ_REPLACE;
    if (r >= 0) {
        if (ctrl && !shift) { // Ctrl+clic: alterna
            uint32_t ei = A.view[r];
            A.selFlags[ei] = !A.selFlags[ei];
            A.anchor = (int)ei;
            A.sel = r;
        } else {
            moveCursorTo(r, shift, ctrl);
        }
    } else if (!shift && !ctrl && groupHeadAt(x, y) < 0) {
        selClear(); // clic sullo spazio vuoto: toglie la selezione, il cursore resta (come Explorer). Sull'intestazione di un gruppo il clic chiude o apre e basta
    }
    SetCapture(A.hwnd);
    A.dirty = true;
}

// Ricalcola la selezione dal rettangolo: base (prima del clic) combinata con le righe toccate.
// O(voci) con memset/memcpy più O(righe toccate): misurato in F12.
static void mqUpdate() {
    if (!MQ.active) return;
    if (!mqSameList() || mqAxisLost()) { mqEnd(); return; } // la cartella è cambiata, o la vista ha cambiato asse
    double t0 = nowMs();
    float xc, yc; // il mouse, dentro la lista, in coordinate del contenuto
    toContent(std::min(std::max((float)MQ.x, A.listX), itemsRight()),
              std::min(std::max((float)MQ.y, A.listTop), A.listTop + A.listH), xc, yc);
    float top = std::min(MQ.y0, yc), bot = std::max(MQ.y0, yc);
    float left = std::min(MQ.x0, xc), right = std::max(MQ.x0, xc);
    int n = (int)A.view.size();
    if (MQ.mode == MQ_REPLACE) selClear();
    else memcpy(A.selFlags.data(), MQ.base.data(), MQ.base.size());
    auto take = [&](int i) {
        uint32_t ei = A.view[i];
        A.selFlags[ei] = MQ.mode == MQ_TOGGLE ? !MQ.base[ei] : 1;
    };
    // Le voci delle linee che il rettangolo tocca lungo l'asse (itemsInSpan: anche con i gruppi, che
    // le intestazioni e lo spazio tra loro non prendono), poi quelle che tocca davvero
    bool lst = listView(), any = false;
    int i0, i1;
    if (lst) itemsInSpan(left - A.cellX, right - A.cellX, i0, i1);
    else itemsInSpan(top, bot, i0, i1);
    i1 = std::min(i1, n);
    for (int i = i0; i < i1; i++) {
        bool hit;
        if (gridView()) { // le voci di cui tocca miniatura o nome
            CellParts p = gridParts(i);
            float x0 = std::min(p.thumb.x, p.name.x), x1 = std::max(p.thumb.x + p.thumb.w, p.name.x + p.name.w);
            hit = x0 < right && x1 > left && p.thumb.y < bot && p.name.y + p.name.h > top;
        } else if (lst) { // le voci di cui tocca il fondo in larghezza e la cella in altezza
            Box b = itemBg(i), c = itemRect(i);
            hit = b.x < right && b.x + b.w > left && c.y <= bot && c.y + c.h > top;
        } else hit = true; // Dettagli: le righe che tocca in altezza
        if (hit) { take(i); any = true; }
    }
    if (any) { // ancora dove è partito, cursore dove è il mouse: Shift+frecce continua da qui
        A.anchor = (int)A.view[cellAt(MQ.x0, MQ.y0)];
        A.sel = std::min(std::max(i0, cellAt(xc, yc)), i1 - 1);
    }
    A.dirty = true;
    A.mqMs = nowMs() - t0;
    if (A.mqMs > A.mqMax) A.mqMax = A.mqMs;
}

static void mqStart() {
    MQ.active = true;
    MQ.armed = false;
    if (!mqSameList() || mqAxisLost()) { mqEnd(); return; }
    A.selFlags = MQ.base; // si riparte dalla selezione di prima del clic
    A.sel = MQ.sel;
    A.anchor = MQ.anchor;
    A.hover = A.linkHover = A.groupHover = -1;
    tipHide();
    SetTimer(A.hwnd, 10, ui::DRAG_TICK, nullptr); // scorrimento vicino ai bordi
}

// Movimento col tasto premuto. true se il rettangolo prende il mouse
static bool mqMouseMove(int x, int y, WPARAM wp) {
    if (MQ.lost) {
        if (wp & MK_LBUTTON) return true; // il gesto del rettangolo chiuso non è finito
        MQ.lost = false;
    }
    if (!MQ.armed && !MQ.active) return false;
    if (!(wp & MK_LBUTTON)) { mqEnd(); return false; }
    if (MQ.preview && !mqScope()) { mqEnd(); return false; } // l'anteprima non mostra più una cartella
    PaneScope ps(mqScope());
    MQ.x = x; MQ.y = y;
    if (!MQ.active) {
        if (abs(x - MQ.down.x) <= GetSystemMetrics(SM_CXDRAG) && abs(y - MQ.down.y) <= GetSystemMetrics(SM_CYDRAG)) return true;
        mqStart();
    }
    mqUpdate();
    return true;
}

// Timer: vicino ai bordi (una riga di testo, anche in Icone: con le miniature grandi una fascia
// alta una cella farebbe partire lo scorrimento da mezzo schermo) o oltre, la lista scorre; più il
// mouse è lontano, più veloce. In Elenco i bordi sono quelli a sinistra e a destra
static void mqTick() {
    if (!MQ.active) { KillTimer(A.hwnd, 10); return; }
    if (MQ.preview && !mqScope()) { mqEnd(); return; }
    PaneScope ps(mqScope());
    bool lst = listView();
    float m = (float)(lst ? MQ.x : MQ.y);
    float edgeLo = (lst ? A.listX : A.listTop) + A.rowH, edgeHi = (lst ? itemsRight() : A.listTop + A.listH) - A.rowH;
    float d = m < edgeLo ? m - edgeLo : m > edgeHi ? m - edgeHi : 0;
    if (d != 0 && maxScroll() > 0) {
        A.scrollTarget += A.rowH * dragScrollRows(d, A.rowH);
        clampScroll();
        A.scrollY = A.scrollTarget;
    }
    mqUpdate(); // anche senza scorrere: la rotellina può aver spostato la lista sotto il rettangolo
}

// Una ricarica della cartella del rettangolo col tasto premuto (un file arrivato da fuori, Download
// durante uno scaricamento): il Listing è nuovo e gli indici delle voci cambiano. La selezione di prima
// del clic, l'ancora e la voce di partenza si rifanno per nome (remapByName, come in listReload) e il
// rettangolo continua: prima si chiudeva col tasto ancora premuto. Il cursore di prima del clic è una
// posizione nella vista: resta lì, come in listReload una voce eliminata. Da listReload, nel PaneScope
// della lista ricaricata, con la vista e i gruppi nuovi (applyFilter) e il Listing vecchio ancora vivo
static void mqReload(const Listing* o, const Listing* l) {
    if ((!MQ.armed && !MQ.active) || MQ.cur != o->id || MQ.preview != (g_inPane > 0) || MQ.base.size() != o->e.size()) return;
    remapByName(o, l, MQ.base, { &MQ.anchor, &MQ.start });
    MQ.sel = std::max(0, std::min(MQ.sel, (int)A.view.size() - 1));
    MQ.cur = l->id;
    mqFollow(true); // applyFilter l'ha saltata: MQ.start era ancora un indice del Listing vecchio
}

// La vista si è rifatta (applyFilter: ricarica, filtro, gruppi, totale di una cartella arrivato) o la
// geometria è cambiata (layoutItems: zoom, finestra, anteprima) con un rettangolo in questa lista:
// l'inizio segue la sua voce, di quanto si è spostata la sua cella. Da una voce su tutti e due gli assi
// (in Icone ed Elenco una voce in più prima la porta anche alla cella accanto); dallo spazio vuoto solo
// lungo l'asse delle linee: la voce più vicina che va a capo porterebbe il punto di là dalla riga, e il
// rettangolo prenderebbe voci mai toccate. Con l'inizio fermo un file nuovo in cima faceva partire il
// rettangolo dalla voce sopra; con la cella ricordata nella geometria vecchia il primo applyFilter dopo
// uno zoom lo faceva saltare. Sparita o nascosta dal filtro: resta dov'era. viewChanged: A.view è
// cambiata (applyFilter, mqReload) e l'indice si ricerca; da layoutItems, a ogni frame, la vista è la
// stessa e basta startVi: O(1), anche con la voce nascosta.
// Dallo spazio vuoto con la vista passata all'altro asse (mqAxisLost) il rettangolo partito si chiude,
// e la selezione fatta fin lì resta. Quello solo armato (tasto premuto, mouse fermo) resta armato: il
// clic al rilascio (l'intestazione di un gruppo) vale ancora, ma il rettangolo non parte più (mqStart).
// Riprendere qui il punto premuto non va: layoutItems gira prima che chi cambia la vista fissi lo
// scorrimento (viewRelayout, pvPaneLayout), e il punto finirebbe lontano quanto lo scorrimento di prima
static void mqFollow(bool viewChanged) {
    if ((!MQ.armed && !MQ.active) || !A.cur || A.cur->id != MQ.cur || MQ.preview != (g_inPane > 0)) return;
    if (mqAxisLost()) {
        if (MQ.active) mqEnd();
        return;
    }
    if (viewChanged) MQ.startVi = viewIndexOf(MQ.start);
    int vi = MQ.startVi;
    if (vi < 0 || vi >= (int)A.view.size() || (int)A.view[vi] != MQ.start) return;
    Box b = itemRect(vi);
    bool lst = listView();
    if (MQ.onItem || lst) MQ.x0 += b.x - MQ.startX;
    if (MQ.onItem || !lst) MQ.y0 += b.y - MQ.startY;
    MQ.startX = b.x;
    MQ.startY = b.y;
}

// Esc: rimette la selezione di prima del clic
static bool mqCancel() {
    if (!MQ.active) return false;
    PaneScope ps(mqScope());
    if (mqSameList()) {
        A.selFlags = MQ.base;
        A.sel = MQ.sel;
        A.anchor = MQ.anchor;
    }
    mqEnd();
    return true;
}

// Contorno 1 px C_SEL_EDGE, fondo C_MARQUEE, angoli squadrati come in Windows; dentro la lista in
// cui è partito (preview: si sta disegnando l'anteprima)
static void drawMarquee(bool preview) {
    if (!MQ.active || MQ.preview != preview || g_paneOther) return; // MQ è della finestra: del riquadro attivo
    float top = A.listTop, bot = A.listTop + A.listH, l0 = A.listX, r0 = itemsRight();
    float ox, oy;
    scrollOffset(ox, oy);
    float ya = std::min(std::max(A.listTop + MQ.y0 - oy, top), bot);
    float yb = std::min(std::max((float)MQ.y, top), bot);
    float xa = std::min(std::max(MQ.x0 - ox, l0), r0), xb = std::min(std::max((float)MQ.x, l0), r0);
    float x = floorf(std::min(xa, xb)), y = floorf(std::min(ya, yb));
    float w = std::max(1.0f, floorf(std::max(xa, xb)) - x), h = std::max(1.0f, floorf(std::max(ya, yb)) - y);
    drawMarqueeRect(x, y, w, h);
}

// --- colonne --------------------------------------------------------------------------------
// Larghezza w (pixel) per la colonna comandata dal bordo b: tra il minimo e lo spazio che lascia
// al nome il suo minimo (Destinazione anche non più larga di Nome, linkMax). Pannelli: tra il
// minimo e la frazione massima della finestra (l'anteprima: del riquadro); l'anteprima anche entro
// quello che la lista lascia con le colonne al minimo (in basso: con PREVIEW_LIST_ROWS righe; lì w è
// l'altezza)
static void colSetWidth(int b, float w) {
    if (b == EDGE_SIDE) {
        sidebarWidthSet(w);
        return;
    }
    if (b == EDGE_PREVIEW) {
        if (edgeVertical(b)) tableEdgeSet(colChosen(b), w, px(ui::PREVIEW_HMIN), std::min(floorf(A.paneH * ui::PREVIEW_MAX), previewRoomH()));
        else tableEdgeSet(colChosen(b), w, px(ui::PREVIEW_MIN), std::min(floorf(A.paneW * ui::PREVIEW_MAX), previewRoom()));
        return;
    }
    float mn = px(ui::COL_MIN), mx = tableColMax(kCols, A, b, colRoom(), COL_LINK); // Destinazione esclusa
    if (b == COL_LINK) mx = std::min(mx, linkMax(A.colX[COL_LINK] + A.colWd[COL_LINK])); // si ferma dove sarebbe più larga di Nome
    else if (A.colWd[COL_LINK] > 0) mx -= mn; // le altre prendono spazio a Destinazione, che cede fino al minimo (layout)
    w = tableColSetWidth(A, b, w, mx);
    // Allargando un'altra colonna lo spazio lo cede Destinazione, fino al suo minimo, e solo dopo
    // Nome (DESIGN, colonne di Dettagli): Nome non si muove. Si conta dalla larghezza di partenza
    // (trascinando, quella alla pressione), così tornando indietro Destinazione si riprende lo spazio.
    // Solo se Destinazione era mostrata alla larghezza scelta: ristretta dal layout (finestra
    // stretta, linkMax) la stretta è temporanea e non diventa la scelta salvata
    if (b != COL_LINK && A.colWd[COL_LINK] > 0) {
        bool drag = A.colDrag == b;
        float w0 = drag ? A.colDragW0 : A.colWd[b], l0 = drag ? A.colDragLinkW0 : A.colWd[COL_LINK];
        float lsaved = drag ? A.colDragLinkSaved : A.colW[COL_LINK];
        if (l0 > 0 && l0 >= px(lsaved) && w > w0) A.colW[COL_LINK] = (std::max(mn, l0 - (w - w0)) + 0.5f) / A.scale;
        else A.colW[COL_LINK] = lsaved;
    }
}

// I bordi di [z]f per il gesto del motore (tableDragStart/Move/End, tableColFit): le colonne di
// Dettagli, con Destinazione che cede lo spazio (colSetWidth), e i pannelli: la barra laterale, che
// sta a sinistra del suo bordo, e l'anteprima, il cui bordo in basso si trascina in verticale
struct FileEdges {
    float& chosen(int b) { return colChosen(b); }
    float shown(int b) { return colShown(b); }
    bool vertical(int b) { return edgeVertical(b); }
    bool before(int b) { return b == EDGE_SIDE; }
    void set(int b, float w) { colSetWidth(b, w); }
    // Trascinando una colonna Destinazione può cedere lo spazio: la sua misura alla pressione e il
    // valore scelto prima, che Esc e il ritorno al punto di partenza rimettono
    void aside(int) { A.colDragLinkW0 = A.colWd[COL_LINK]; A.colDragLinkSaved = A.colW[COL_LINK]; }
    void back(int b) { if (b < COL_COUNT) A.colW[COL_LINK] = A.colDragLinkSaved; }
    bool moved(int b) { return b < COL_COUNT && A.colW[COL_LINK] != A.colDragLinkSaved; }
};

static void colDragStart(int b, int x, int y) { FileEdges e; tableDragStart(A, e, b, x, y); }
static void colDragMove(int x, int y) { FileEdges e; tableDragMove(A, e, x, y); }
// keep false (Esc): rimette la larghezza di prima
static bool colDragEnd(bool keep) { FileEdges e; return tableDragEnd(A, e, keep); }

static void panelEdgeReset(int b) { // doppio clic sul bordo di un pannello
    if (b == EDGE_SIDE) { sidebarEdgeReset(); return; }
    colChosen(b) = edgeVertical(b) ? ui::PREVIEW_H : ui::PREVIEW_W;
    settingsSave();
    A.dirty = true;
}

// I testi da misurare per adattare la colonna c (tableColFit). Le date hanno tutte la stessa forma;
// per le dimensioni basta il valore più grande di ogni unità (con e senza decimale); Tipo e
// Attributi si misurano una volta per estensione e per combinazione di lettere: niente
// formattazione di ogni voce, quindi pochi ms anche con 30k voci. Le destinazioni dei collegamenti
// una per una (sono poche, e solo i .lnk). Le dimensioni delle cartelle dipendono da A.dirSizes: si
// chiama solo dal thread dell'interfaccia
template <class Fn> void FileRows::fitTexts(int b, const std::vector<uint32_t>& view, Fn&& fn) const {
    if (!l) return;
    wchar_t buf[64];
    if (b == COL_LINK) {
        for (uint32_t ei : view)
            if (const LinkTarget* t = linkOf(l, ei)) fn(t->path.c_str(), (int)t->path.size(), false);
    } else if (b == COL_DATE || b == COL_CTIME) {
        for (uint32_t ei : view) // la prima data che c'è (dentro uno zip la creazione non c'è)
            if (int n = colText(l, b, l->e[ei], buf)) { fn(buf, n, true); break; }
    } else if (b == COL_ATTR) {
        bool seen[64] = {};
        for (uint32_t ei : view) {
            uint32_t a = l->e[ei].attr;
            int key = 0;
            for (int i = 0; i < 6; i++) if (a & kAttrBits[i]) key |= 1 << i;
            if (!seen[key]) { seen[key] = true; fn(buf, attrText(a, buf), false); }
        }
    } else if (b == COL_TYPE) {
        // Una misura per testo diverso: le estensioni in minuscolo, i tipi di unità (Questo PC) per
        // numero, "Cartella" una volta sola (in WinSxS sono tutte cartelle: niente stringhe per voce)
        std::unordered_set<std::wstring> seen;
        bool dirDone = false, kindDone[DRIVE_NETPLACE + 1] = {};
        for (uint32_t ei : view) {
            const Entry& e = l->e[ei];
            bool fresh;
            if (l->isDrives) {
                UINT k = (UINT)std::min<uint64_t>(e.size, DRIVE_NETPLACE);
                fresh = !kindDone[k];
                kindDone[k] = true;
            } else if (e.attr & FILE_ATTRIBUTE_DIRECTORY) {
                fresh = !dirDone;
                dirDone = true;
            } else {
                fresh = e.extOff && seen.insert(std::wstring(l->lowerName(e) + e.extOff)).second;
            }
            if (fresh) fn(buf, colText(l, b, e, buf), false);
        }
    } else if (b == COL_SIZE && !l->isDrives) {
        uint64_t rep[5][2] = {}; // per unità (B, KB, MB, GB, TB): il più grande sotto 10 e da 10 in su
        bool has[5][2] = {};
        for (uint32_t ei : view) {
            const Entry& e = l->e[ei];
            uint64_t size = e.size;
            if ((e.attr & FILE_ATTRIBUTE_DIRECTORY) && l->zipLen) {
                if (!A.dirSizes) continue; // zip: il totale è già nella voce
            } else if (e.attr & FILE_ATTRIBUTE_DIRECTORY) {
                // Con le dimensioni delle cartelle la colonna mostra anche i loro totali (render.cpp)
                DirSize d;
                bool computing = false;
                if (!A.dirSizes || !dirSizeGet(joinPath(l->path, l->name(e)), d, computing) || (!d.files && d.denied))
                    continue;
                size = d.bytes;
            }
            int u = 0, c = 1; // stessi passaggi di fmtSize
            if (size >= 1024) {
                double v = (double)size / 1024.0;
                u = 1;
                while (v >= 1024.0 && u < 4) { v /= 1024.0; u++; }
                c = v < 10 ? 0 : 1;
            }
            if (!has[u][c] || size > rep[u][c]) { rep[u][c] = size; has[u][c] = true; }
        }
        for (int u = 0; u < 5; u++)
            for (int c = 0; c < 2; c++)
                if (has[u][c]) fn(buf, fmtSize(rep[u][c], buf), true);
    }
}

// Doppio clic sul bordo b: la colonna alla sua destra si adatta al contenuto (tableColFit)
static void colFit(int b) { FileEdges e; tableColFit(kCols, A, A, A, FileRows(A.cur), e, b, A.padX); }
