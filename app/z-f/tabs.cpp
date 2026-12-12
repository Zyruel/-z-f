// [z]f — schede: ognuna conserva cartella, selezione, scroll, filtro e cronologia.
//
// Lo stato della scheda attiva vive nei campi di App, così il resto del codice non sa nulla
// delle schede. Cambiare scheda scambia quei campi con quelli salvati: O(1), nessuna copia.
// Solo la scheda attiva di ogni riquadro è osservata dal suo watcher; una scheda che torna attiva viene ricaricata.
// Le schede aperte in background dalla stessa scheda si accodano in ordine, come nei browser.

// La lista di App e la scheda t si scambiano la base comune (TabList) e la cronologia, che in App è
// della navigazione (ListNav): vettori e stringhe si spostano, non si copiano
static void tabSwap(TabState& t) {
    std::swap(static_cast<TabList&>(A), static_cast<TabList&>(t));
    A.back.swap(t.back);
    A.fwd.swap(t.fwd);
}

// Dove si è ora: la scheda attiva (TabState::id) e la sua cartella, da ricordare alla partenza di un
// lavoro il cui esito apre una cartella. La apre solo se si è ancora lì (stillAt): l'esito di un
// lavoro non porta via da dove si è andati nel frattempo (DESIGN §7, "Avvisi").
// Durante un caricamento (loading: A.loadPath alla partenza) si è ancora lì finché quel caricamento
// è in corso, e anche se fallisce e si resta nella cartella di prima (path); non se riesce: si è
// andati là. Un clic su un preferito di rete spento resta appeso 20–45 s, e "Ricollega…" intanto
// riuscito apriva solo l'avviso, anche senza essere andati altrove
static void hereNow(uint32_t& tab, std::wstring& path, std::wstring& loading) {
    tab = A.tabs[(size_t)A.tab].id;
    path = A.cur ? A.cur->path : L"\x1"; // prima della prima cartella: in nessun posto
    loading = A.loading ? A.loadPath : L"";
}
static bool stillAt(uint32_t tab, const std::wstring& path, const std::wstring& loading) {
    if (A.tabs[(size_t)A.tab].id != tab) return false;
    if (A.loading) return !loading.empty() && A.loadPath == loading;
    return A.cur && A.cur->path == path;
}

// Nome breve di una cartella: "Documenti", "C:\", "Questo PC"
static std::wstring folderTitle(const std::wstring& path) {
    if (path.empty()) return L"Questo PC";
    std::wstring p = path;
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    if (p.size() <= 3) return p;
    size_t k = p.find_last_of(L'\\');
    return k == std::wstring::npos ? p : p.substr(k + 1);
}

static int favIndex(const std::wstring& path); // sidebar.cpp

// Titolo: il nome del preferito se la cartella lo è ("Download", non "Downloads")
static std::wstring tabTitleFor(const std::wstring& path) {
    int f = favIndex(path);
    return f >= 0 ? A.favs[f].label : folderTitle(path);
}
static std::wstring tabTitle(int i) {
    if (i == A.tab) return A.cur ? tabTitleFor(A.cur->path) : L"…";
    const TabState& t = A.tabs[i];
    if (t.pending) return tabTitleFor(t.pendingPath);
    return t.cur ? tabTitleFor(t.cur->path) : L"…";
}

// La cartella di una scheda del suo guscio (non quella attiva, che è nei campi di App): quella che sta
// per aprire se è in attesa, vuoto per Questo PC o prima della prima lettura
static std::wstring tabPathOf(const TabState& t) {
    return t.pending ? t.pendingPath : t.cur ? t.cur->path : std::wstring();
}

static void updateTitle() {
    if (g_paneOther) { sessionTouch(); return; } // il titolo è del riquadro attivo (PaneOn, app.h)
    std::wstring t = L"[z]f";
    if (A.cur) t += L" — " + (A.cur->path.empty() ? std::wstring(L"Questo PC") : A.cur->path);
    SetWindowTextW(A.hwnd, t.c_str());
    sessionTouch(); // cartella o scheda attiva cambiata: anche schede.txt
}

static void tabActivate(int i) {
    if (g_inPane) { g_paneAfter.push_back([i] { tabActivate(i); }); return; } // App è l'anteprima (PaneScope): all'uscita
    if (i < 0 || i >= (int)A.tabs.size() || i == A.tab) return;
    A.renaming = false;
    A.menu.open = false;
    A.hover = A.groupHover = -1;
    TabState& old = A.tabs[A.tab];
    if (A.loading) { // lasciata a metà caricamento: riprende quando torna attiva
        old.pending = true;
        old.pendingPath = A.loadPath;
        old.pendingSelect = A.pendingSelect; // la sottocartella da cui si è saliti, /select da fuori…
        old.pendingHistory = A.pendingHistory;
        old.pendingMoved.swap(A.movedTo); // la cartella in cui è, spostata intanto (onDirMoved)
    }
    tabSwap(old);           // la scheda corrente torna nel suo guscio
    A.tab = i;
    A.tabOpenAfter = -1;
    tabSwap(A.tabs[i]);     // la nuova diventa viva; il suo guscio resta vuoto
    A.listFade = ui::LIST_FADE_TAB; // cambio di scheda: dissolvenza breve
    A.rowFade = HoverFade();
    A.gen = workGen();       // le letture ancora in corso della scheda precedente vanno scartate
    A.loading = false;
    A.refreshInFlight = false;
    A.refreshAgain = false; // riguardava la cartella della scheda precedente
    A.movedTo.clear();      // anche questo (una scheda lasciata a metà caricamento lo tiene nel guscio)
    selectAfterForget();    // anche la voce attesa alla rilettura: era nella cartella di prima
    A.pendingHistory = 0;
    TabState& shell = A.tabs[i];
    bool redo = shell.resort; // il flag non passa da tabSwap: resta nel guscio, si legge qui
    shell.resort = false;
    if (shell.pending) {
        shell.pending = false;
        std::wstring p, sel;
        p.swap(shell.pendingPath);
        sel.swap(shell.pendingSelect);
        // La cartella della scheda precedente non riguarda questa. Si osserva quella in cui si è,
        // come durante ogni caricamento: se la nuova non si apre ci si resta, e senza osservatore i
        // cambiamenti dopo non arriverebbero più (solo onListing riuscito lo riavvia)
        // Spostata mentre si caricava: si osserva e, se si resta qui, si rilegge al percorso nuovo
        A.movedTo.swap(shell.pendingMoved);
        if (A.cur) startWatch(A.movedTo.empty() ? A.cur->path : A.movedTo);
        else stopWatch();
        navigate(p, shell.pendingHistory, sel);
        // Se la cartella non si apre si resta in quella di prima, non osservata mentre la scheda
        // non era attiva: va riletta (onListing, ramo d'errore)
        if (A.cur) A.refreshAgain = true;
        shell.pendingHistory = 0;
    } else if (A.cur) {
        if (redo) resort(); // subito: la ricarica qui sotto arriva dopo il primo frame
        startWatch(A.cur->path);
        A.changeAt = nowMs();
        watchTimerStop(); // armato dalla scheda di prima: rileggerebbe questa una seconda volta
        requestRefresh(); // mentre non era attiva la cartella può essere cambiata
    }
    layout();
    clampScroll();
    updateTitle();
    A.dirty = true;
}

// Nuova scheda accanto a quella corrente
static void tabNew(const std::wstring& path, bool activate, const std::wstring& select) {
    TabState t;
    t.pending = true;
    t.pendingPath = path;
    t.pendingSelect = select;
    int at = (A.tabOpenAfter > A.tab && A.tabOpenAfter < (int)A.tabs.size() ? A.tabOpenAfter : A.tab) + 1;
    A.tabs.insert(A.tabs.begin() + at, std::move(t));
    A.tabOpenAfter = at;
    titleHoldRelease(); // una scheda nuova chiude la serie di chiusure
    titleLayout(); // una scheda in più: il nome del profilo può doversi accorciare
    if (activate) tabActivate(at);
    sessionTouch();
    A.dirty = true;
}

static float tabWidth();
static int tabHit(int x, int y, bool* closeHit, bool* plusHit);

// La scheda (e la sua × o il +) sotto il punto: da WM_MOUSEMOVE, da WM_LBUTTONUP (il + spostato da un
// clic) e da hoverFollowList a ogni frame, così con una scheda nuova, la fine della tenuta, il testo o
// la scala la × evidenziata resta quella sotto il mouse fermo
static bool tabHoverAt(int x, int y) {
    bool closeHit, plusHit;
    int t = tabHit(x, y, &closeHit, &plusHit);
    if (t == A.tabHover && closeHit == A.tabCloseHover && plusHit == A.tabPlusHover) return false;
    A.tabHover = t; A.tabCloseHover = closeHit; A.tabPlusHover = plusHit;
    A.dirty = true;
    return true;
}

// Chiusa una scheda col clic sulla ×, il tasto è ancora premuto e hoverFollowList aspetta: la
// scheda arrivata sotto il mouse mostra subito la sua × da qui
static void tabHoverAtCursor() {
    POINT p;
    if (!titleMouseOver() || !GetCursorPos(&p) || !ScreenToClient(A.hwnd, &p)) return;
    tabHoverAt(p.x, p.y);
}

static void tabClose(int i) {
    if (i < 0 || i >= (int)A.tabs.size()) return;
    // L'ultima scheda chiude il riquadro (panes.cpp); quella dell'ultimo riquadro, la finestra
    if (A.tabs.size() == 1) { if (!paneCloseLast()) PostMessageW(A.hwnd, WM_CLOSE, 0, 0); return; }
    if (A.tabHoldW <= 0 && titleMouseOver()) { // la prossima × resta sotto il mouse (titleHoldCheck)
        A.tabHoldW = tabWidth();
        A.profHoldW = A.profNameW;
    }
    if (i == A.tab) tabActivate(i + 1 < (int)A.tabs.size() ? i + 1 : i - 1);
    delete A.tabs[i].cur; // non è più la scheda attiva: il suo stato è nel guscio
    A.tabs.erase(A.tabs.begin() + i);
    if (A.tab > i) A.tab--;
    A.tabHover = -1;
    A.tabCloseHover = A.tabPlusHover = false;
    A.tabOpenAfter = -1;
    titleLayout(); // una scheda in meno: con la barra laterale nascosta il nome del profilo torna a starci
    if (A.tabHoldW > 0) tabHoverAtCursor(); // il mouse è fermo sulla barra
    sessionTouch();
    A.dirty = true;
}

// Ogni pressione sulla barra delle schede (sinistra o centrale, anche doppia), prima di tutto il
// resto: anche quella che chiude solo un menu o "Vai a" fa parte di una serie rapida (tabClickClose)
static void tabBarPress(int y) {
    if (y < A.tabY || y >= A.tabY + A.tabH) { A.tabClickAt = -1e18; return; } // un clic altrove interrompe la serie
    A.tabClickPrev = A.tabClickAt;
    A.tabClickAt = nowMs();
}

// Il clic ha appena reso attivo un altro riquadro: tabBarPress guardava la fila di quello di prima,
// la serie comincia ora nella fila del nuovo
static void tabBarRestart(int y) {
    A.tabClickAt = -1e18;
    tabBarPress(y);
}

// Una scheda chiusa da un clic (× o clic centrale). L'ultima chiude il riquadro (l'ultimo: la
// finestra) solo con un clic non in fretta: con clic rapidi Windows manda DOWN, DBLCLK, DOWN…, e il
// terzo arriverebbe come clic singolo sull'ultima scheda (scelta di Zyruel dell'1/12/2026). Conta il
// clic prima sulla barra, qualunque cosa abbia fatto, così una serie rapida non chiude mai l'ultima
static void tabClickClose(int i) {
    if (A.tabs.size() == 1 && A.tabClickAt - A.tabClickPrev < GetDoubleClickTime()) return;
    tabClose(i);
}

// Seleziona per nome nella scheda attiva (già caricata)
static void selectByName(const std::wstring& name) {
    if (!A.cur || name.empty()) return;
    for (int i = 0; i < (int)A.view.size(); i++)
        if (_wcsicmp(A.cur->name(A.cur->e[A.view[i]]), name.c_str()) == 0) {
            selOnly(i);
            A.sel = i;
            ensureVisible();
            A.dirty = true;
            return;
        }
}

// Una cartella aperta da fuori (seconda istanza di [z]f): diventa una scheda di questa finestra.
// Se la cartella è già aperta in una scheda si passa a quella invece di duplicarla.
static void openFromOutside(const std::wstring& path, const std::wstring& select) {
    if (IsIconic(A.hwnd)) ShowWindow(A.hwnd, SW_RESTORE);
    SetForegroundWindow(A.hwnd);
    if (path.empty() && select.empty()) return; // solo "portami [z]f davanti"
    for (int i = 0; i < (int)A.tabs.size(); i++) {
        TabState& t = A.tabs[i];
        if (i == A.tab && A.loading) { // in caricamento: la selezione si applica all'arrivo
            if (!samePath(A.loadPath, path)) continue;
            if (!select.empty()) A.pendingSelect = select;
            return;
        }
        if (i != A.tab && t.pending) { // in attesa di diventare attiva
            if (!samePath(t.pendingPath, path)) continue;
            if (!select.empty()) t.pendingSelect = select;
            tabActivate(i);
            return;
        }
        const Listing* l = i == A.tab ? A.cur : t.cur;
        if (l && samePath(l->path, path)) {
            tabActivate(i);
            // La voce da mostrare può essere nascosta dai filtri o in un gruppo chiuso: si tolgono i
            // filtri e si riaprono i gruppi, se no selectByName non la trova
            if ((!A.filter.empty() || A.colFilter.any() || !A.groupClosed.empty()) && !select.empty()) {
                A.filter.clear();
                A.colFilter.clear();
                A.groupClosed.clear();
                rebuildView(true);
            }
            selectByName(select);
            return;
        }
    }
    A.tabOpenAfter = (int)A.tabs.size() - 1; // in fondo, come una scheda nuova del browser
    tabNew(path, true, select);
}

// --- riapertura delle schede ----------------------------------------------------
// schede.txt (la sessione del processo principale, sotto) e riavvio-<pid>.txt (riavvio dopo un
// aggiornamento, uno per processo), con lo stesso formato: le schede della prima finestra, poi le
// altre finestre dopo la loro riga "finestra=". Le schede di un riquadro: "attiva=<n>" e una riga
// per scheda, "scheda=<cartella>|<voce selezionata>". Cartella vuota: Questo PC. Un nome di file non
// contiene mai '|'. schede.txt si scrive mentre si lavora (sessionTouch), riavvio-<pid>.txt a fine
// processo (restartQueue); si leggono sul thread veloce dell'avvio. Lo schede.txt della versione
// di prima (una finestra sola, senza "aperto=") si legge uguale.
//
// Una finestra con più riquadri (DESIGN §7, "Finestre riaperte") scrive, al posto delle
// sole schede, l'albero delle divisioni e un blocco per riquadro, nell'ordine in cui si leggono
// (da sinistra a destra, dall'alto in basso):
//   riquadri=A500 R S400 R R   l'albero in pre-ordine: R un riquadro; A<n> due affiancati, S<n> uno
//                              sopra l'altro, con n per mille dello spazio al primo dei due figli
//   riquadro_attivo=2          il riquadro attivo (numero d'ordine, da 1)
//   riquadro=1                 comincia il blocco del riquadro 1: le quattro righe della sua anteprima
//   anteprima=1                (stesse chiavi di impostazioni.txt, panePrevText; nel blocco del riquadro
//                              attivo anche le cinque della finestra, winPrevText), poi "attiva=" e
//   …                          le sue "scheda="
//   riquadro=2 …
// Un riquadro solo si scrive come prima (senza "riquadri=" né blocchi), così le versioni di prima lo
// leggono; un file di prima si legge come un riquadro solo. Un albero che non torna con i blocchi
// (scritto a mano, o troncato) non si perde: le schede di tutti i riquadri vanno in uno solo.

struct StartTabs { // WM_APP_START
    bool crashed = false;      // schede.txt con "aperto=": il processo di prima non si è chiuso (sessionStartLines)…
    bool againCrashed = false; // …o "riaperto=": è caduto riaprendo le finestre, che non si riaprono
    bool otherLive = false;    // il segno è di un altro processo principale ancora vivo: questo non salva
    std::vector<std::wstring> lines;
    std::wstring missing; // --profilo=<nome> di un profilo che in profili.txt non c'è…
    bool missingUnread = false; // …o perché profili.txt non si è letto (profilesReadFile)
};
ZF_WORK(WM_APP_START, StartTabs)

// Cartella e voce selezionata della scheda i del riquadro s, come le ritroverebbe chi la riapre.
// La scheda attiva di un riquadro vive nei suoi campi (quello attivo, quelli di App)
static bool tabPlace(const PaneState& s, int i, std::wstring& path, std::wstring& select) {
    auto selName = [](const Listing* l, const std::vector<uint32_t>& view, int sel) {
        if (!l || sel < 0 || sel >= (int)view.size() || view[sel] >= l->e.size()) return std::wstring();
        const Entry& e = l->e[view[sel]];
        return std::wstring(l->name(e), e.nameLen);
    };
    if (i == s.tab) {
        if (s.loading) { path = s.loadPath; select = s.pendingSelect; return true; }
        if (!s.cur) return false;
        path = s.cur->path;
        select = selName(s.cur, s.view, s.sel);
        return true;
    }
    const TabState& t = s.tabs[i];
    if (t.pending) { path = t.pendingPath; select = t.pendingSelect; return true; }
    if (!t.cur) return false;
    path = t.cur->path;
    select = selName(t.cur, t.view, t.sel);
    return true;
}

// Le righe di un riquadro: la sua anteprima e le schede
static std::string paneTabsText(const PaneState& s) {
    std::string tabs;
    int active = 0, n = 0;
    for (int i = 0; i < (int)s.tabs.size(); i++) {
        std::wstring path, select;
        if (!tabPlace(s, i, path, select)) continue;
        if (i == s.tab) active = n;
        tabs += "scheda=" + toUtf8(path) + "|" + toUtf8(select) + "\r\n";
        n++;
    }
    // con l'anteprima del riquadro attivo anche le impostazioni della finestra (winPrevText)
    std::string head = panePrevText(s) + (&s == static_cast<const PaneState*>(&A) ? winPrevText() : std::string());
    return head + "attiva=" + std::to_string(active) + "\r\n" + tabs;
}

// L'albero dal nodo n in pre-ordine (formato in testa alla sezione); le foglie, per id, nell'ordine
static void paneTreeText(int n, std::string& t, std::vector<uint32_t>& leaves) {
    const PaneNode& d = A.paneTree[(size_t)n];
    if (!t.empty()) t += ' ';
    if (d.a < 0) { t += 'R'; leaves.push_back(d.pane); return; }
    t += (d.down ? 'S' : 'A') + std::to_string(lroundf(d.frac * 1000.0f));
    paneTreeText(d.a, t, leaves);
    paneTreeText(d.b, t, leaves);
}

// Le righe di questa finestra: un riquadro solo come prima, più riquadri con l'albero e un blocco
// ciascuno, sempre con l'anteprima di ogni riquadro e le impostazioni della finestra (profili,
// schede.txt e riavvio)
static std::string tabsSerialize() {
    if (A.paneTree.empty()) return paneTabsText(A);
    std::string t, d;
    std::vector<uint32_t> leaves;
    paneTreeText(0, t, leaves);
    int act = 1;
    for (size_t k = 0; k < leaves.size(); k++) if (leaves[k] == A.panes[(size_t)A.pane].id) act = (int)k + 1;
    d = "riquadri=" + t + "\r\nriquadro_attivo=" + std::to_string(act) + "\r\n";
    for (size_t k = 0; k < leaves.size(); k++) {
        int i = paneIndex(leaves[k]);
        if (i < 0) continue; // un albero che non torna con i riquadri non si scrive: il blocco manca e chi legge lo vede
        d += "riquadro=" + std::to_string(k + 1) + "\r\n" + paneTabsText(paneSt(i));
    }
    return d;
}

// Le schede da riaprire, con il profilo in uso ("profilo=<nome>", profiles.cpp), che torna con loro
static std::string tabsSaveText() {
    std::string pre = A.profile.empty() ? std::string() : "profilo=" + toUtf8(A.profile) + "\r\n";
    return pre + tabsSerialize();
}

// Il riavvio dopo un aggiornamento (core/update.cpp, restartKeep): le schede della finestra; il
// processo che riceveva le cartelle da fuori (aveva il mutex) lo resta (--principale), anche se la
// finestra principale era già chiusa
static std::string appRestartSave() { return tabsSaveText(); }
static std::wstring appRestartArgs() { return g_instanceMutex ? L" --principale" : L""; }

// --- la sessione in schede.txt -------------------------------------------------------------------
// Il processo principale tiene in schede.txt tutte le sue finestre mentre si lavora (DESIGN §7, "Finestre
// riaperte"), con winsSerialize e in testa "aperto=<pid>,<creazione>" finché il processo vive.
// L'ultima finestra che chiude lo riscrive senza quella riga; se all'avvio c'è ancora e quel
// processo non c'è più (sessionStartLines), il processo è finito senza chiudersi (crash, chiusura
// forzata) e si riaprono tutte, anche con riapri_schede spento. Il processo che le riapre scrive
// "riaperto=" per SESSION_REOPEN_GRACE: se cade anche lui, l'avvio dopo non le riapre (una cartella
// che fa cadere [z]f non lo farebbe cadere a ogni avvio).
// Le parti del processo, con g_sessionLock: le finestre le aggiornano dai loro thread
// hwnd nullo: una finestra del riavvio non ancora aperta (sessionAddRest), le sue schede già nel file.
// hidden: chiusa ma in attesa di un'operazione sui file (closeDeferred). gone: uscita mentre le altre
// non erano ancora partite (sessionLeave), tenuta finché una nuova non entra
// hideSeq: l'ordine in cui le finestre nascoste sono state chiuse (sessionHidden): resta nel file
// l'ultima chiusa, non la prima che finisce la sua operazione
struct SessionWin { HWND hwnd; bool main; std::wstring place; std::string tabs; bool hidden = false; bool gone = false; int hideSeq = 0; };
static std::vector<SessionWin> g_session; // la principale per prima
static int g_sessionHideSeq = 0;          // ultimo hideSeq dato
static std::string g_sessionLast;         // l'ultimo testo mandato a saveDataAsync: uguale, non si scrive
static bool g_sessionClean = false;       // ultima finestra chiusa o Windows che si spegne: senza "aperto="
static ULONGLONG g_sessionEndedAt = 0;    // WM_ENDSESSION (sessionEnd): se il processo continua, il salvataggio dopo toglie g_sessionClean
static ULONGLONG g_sessionReopenUntil = 0; // finestre riaperte dopo un crash: "riaperto=" fino a qui (GetTickCount64)
static int g_sessionWrites = 0;           // quante scritture (nel registro alla chiusura)
static SRWLOCK g_sessionLock = SRWLOCK_INIT;
// Il processo principale (main.cpp): gli altri non salvano niente. Lo spegne onStartTabs se un altro
// processo principale è ancora vivo (sessionStartLines): i due si sovrascriverebbero il file
static volatile LONG g_sessionProc = 0;
// La finestra principale non ha ancora letto schede.txt (sideStartFast → onStartTabs): finché non
// l'ha letto nessuna finestra lo scrive, o la lettura troverebbe la sessione nuova al posto della vecchia
static volatile LONG g_sessionStartWait = 0;

// Quando è nato il processo: con il PID dice se il segno è proprio di quel processo (un PID si riusa)
static uint64_t procCreated(HANDLE p) {
    FILETIME c, e, k, u;
    return GetProcessTimes(p, &c, &e, &k, &u) ? ((uint64_t)c.dwHighDateTime << 32) | c.dwLowDateTime : 0;
}

// La prima riga di schede.txt mentre il processo vive
static std::string sessionMark(bool reopen) {
    return (reopen ? "riaperto=" : "aperto=") + std::to_string(GetCurrentProcessId()) + ","
         + std::to_string(procCreated(GetCurrentProcess())) + "\r\n";
}

// Con g_sessionLock: il testo del file e la scrittura, se è cambiato. Anche senza finestre (la sola
// rimasta non ha ancora salvato): resta il segno, e il file non tiene una finestra già chiusa
static void sessionWriteLocked() {
    bool reopen = GetTickCount64() < g_sessionReopenUntil;
    std::string d = (g_sessionClean ? std::string() : sessionMark(reopen)) + winsSerialize(g_session);
    if (d == g_sessionLast) return;
    g_sessionLast = d;
    g_sessionWrites++;
    // Dentro il lock: due finestre che salvano insieme mettono in coda le versioni nell'ordine giusto
    saveDataAsync(L"schede.txt", std::move(d));
}

// Con g_sessionLock: toglie le finestre già distrutte (chiuse dall'utente, finite dopo la loro attesa):
// restano nel file solo quelle che esistono ancora. L'hwnd nullo è una finestra del riavvio non ancora aperta
static void sessionDropDeadLocked() {
    g_session.erase(std::remove_if(g_session.begin(), g_session.end(), [](const SessionWin& s) { return s.hwnd && !IsWindow(s.hwnd); }),
                    g_session.end());
}

// Con g_sessionLock: la voce di questa finestra, aggiornata (aggiunta la prima volta: true)
static bool sessionUpdateLocked() {
    WINDOWPLACEMENT p = { sizeof(p) };
    GetWindowPlacement(A.hwnd, &p);
    // Primo piano 0: dopo un crash la prima finestra resta davanti, le altre si aprono dietro
    double t0 = nowMs();
    SessionWin w{ A.hwnd, A.mainInstance, placeText(p, false), tabsSaveText() };
    double d = nowMs() - t0;
    if (d > ui::LOG_MSG) hitchLog("sessione: testo lento", (unsigned)A.panes.size(), d); // schede di tutti i riquadri, sul thread UI
    for (SessionWin& s : g_session) if (s.hwnd == A.hwnd) { w.hidden = s.hidden; w.hideSeq = s.hideSeq; s = std::move(w); return false; }
    w.hidden = A.closePending; // nascosta prima della sua prima voce (o voce tolta dall'uscita di un'altra): torna com'è
    // Una finestra nuova: prende il posto di quelle uscite prima che lei partisse e, se non è la
    // principale, della prima finestra del riavvio ancora da aprire (la voce provvisoria)
    g_session.erase(std::remove_if(g_session.begin(), g_session.end(), [](const SessionWin& s) { return s.gone; }), g_session.end());
    if (!w.main) {
        auto prov = std::find_if(g_session.begin(), g_session.end(), [](const SessionWin& s) { return !s.hwnd; });
        if (prov != g_session.end()) g_session.erase(prov);
    }
    g_session.insert(w.main ? g_session.begin() : g_session.end(), std::move(w));
    return true;
}

// Dopo un aggiornamento, un crash o con un profilo: le altre finestre del processo di prima non sono
// ancora aperte (si aprono dopo il passaggio alla GPU, anche più di 1 s) e il primo salvataggio
// avrebbe solo questa. Ognuna ha subito la sua voce, con le righe lette, finché non parte la sua
static void sessionAddRest(const std::vector<RestartRest>& rest) {
    if (!g_sessionProc || rest.empty()) return;
    AcquireSRWLockExclusive(&g_sessionLock);
    for (const RestartRest& r : rest) {
        std::string tabs;
        for (const std::wstring& l : r.lines) tabs += toUtf8(l) + "\r\n";
        g_session.push_back(SessionWin{ nullptr, false, r.place, std::move(tabs) });
    }
    ReleaseSRWLockExclusive(&g_sessionLock);
}

// Questa finestra è chiusa ma aspetta un'operazione sui file (closeDeferred: on, e prende il suo
// posto nell'ordine delle chiuse), o è tornata visibile (off). Una nascosta non salva più: la sua voce
// l'ha tolta o la tiene sessionLeave, e un salvataggio la rimetterebbe nel file dopo l'ultima visibile
static void sessionHidden(bool on) {
    if (!g_sessionProc) return;
    if (on) KillTimer(A.hwnd, 23);
    AcquireSRWLockExclusive(&g_sessionLock);
    for (SessionWin& s : g_session) if (s.hwnd == A.hwnd) { s.hidden = on; if (on) s.hideSeq = ++g_sessionHideSeq; }
    ReleaseSRWLockExclusive(&g_sessionLock);
}

// Una finestra chiusa in attesa è tornata visibile (una cartella da fuori, onCopyData): il processo
// continua, quindi il file torna quello di un processo vivo (con "aperto=") e senza le finestre che
// l'utente aveva chiuso e che sono già finite. Dopo winHidden(false), che ha già tolto "hidden"
static void sessionReshown() {
    if (!g_sessionProc) return;
    AcquireSRWLockExclusive(&g_sessionLock);
    g_sessionClean = false;
    sessionDropDeadLocked();
    ReleaseSRWLockExclusive(&g_sessionLock);
    sessionTouch();
}

// Le schede o il posto della finestra sono cambiati: si salva poco dopo (timer 23), una volta sola
// per una serie di cambi; il testo uguale all'ultimo non si scrive. Solo da quando la finestra ha il
// suo device (A.sessionOn, winRun): una prima finestra che non parte non lascia un falso crash
static void sessionTouch() {
    if (g_sessionProc && A.sessionOn && !g_inPane && !A.closePending) SetTimer(A.hwnd, 23, ui::SESSION_SAVE_DELAY, nullptr);
}

static void sessionOnTimer() {
    if (InterlockedCompareExchange(&g_sessionStartWait, 0, 0)) return; // il timer resta: si riprova
    KillTimer(A.hwnd, 23);
    if (!g_sessionProc || A.closePending) return; // una nascosta non salva (sessionHidden)
    AcquireSRWLockExclusive(&g_sessionLock);
    // Un WM_ENDSESSION con ENDSESSION_CLOSEAPP (un installer che chiede di chiudere le app) non è detto
    // che finisca il processo: se dopo qualche secondo si salva ancora, il processo vive e un crash
    // dopo va riconosciuto. Il salvataggio di un'altra finestra subito dopo il messaggio no: il
    // processo sta per finire davvero
    if (g_sessionEndedAt && GetTickCount64() - g_sessionEndedAt > ui::SESSION_END_GRACE) {
        g_sessionClean = false;
        g_sessionEndedAt = 0; // il processo vive: una chiusura pulita dopo di questa torna a valere
    }
    // Una finestra nuova mentre il file dice "uscita pulita" (l'ultima che si vedeva è chiusa e un'altra
    // aspetta un'operazione sui file): il processo vive di nuovo, come in sessionReshown
    bool wasClean = g_sessionClean && !g_sessionEndedAt;
    if (sessionUpdateLocked() && wasClean) {
        g_sessionClean = false;
        sessionDropDeadLocked();
    }
    sessionWriteLocked();
    ReleaseSRWLockExclusive(&g_sessionLock);
}

// Ogni finestra aperta mentre il file dice "riaperto=" arma il timer 24 per la fine di quel tempo:
// allora salva, e il file torna "aperto=" anche se la principale si è chiusa prima
static void sessionReopenArm() {
    AcquireSRWLockShared(&g_sessionLock);
    ULONGLONG until = g_sessionReopenUntil, now = GetTickCount64();
    ReleaseSRWLockShared(&g_sessionLock);
    if (until > now) SetTimer(A.hwnd, 24, (UINT)(until - now) + 1, nullptr);
}

// Subito, non con il secondo di sessionTouch: un crash in quel secondo non farebbe riaprire niente
static void sessionReopenOver() {
    KillTimer(A.hwnd, 24);
    sessionOnTimer();
}

// WM_ENDSESSION: Windows si spegne o l'utente esce, il processo può finire senza WM_DESTROY. Non è
// un crash: il file resta con tutte le finestre e senza "aperto="; lo scrive saveFlush, subito dopo
static void sessionEnd() {
    if (!g_sessionProc || !A.sessionOn) return;
    KillTimer(A.hwnd, 23);
    AcquireSRWLockExclusive(&g_sessionLock);
    g_sessionClean = true;
    g_sessionEndedAt = GetTickCount64();
    if (!A.closePending) sessionUpdateLocked(); // una nascosta non rientra nel file (sessionHidden)
    // Come in sessionLeave: resta l'ultima che si vedeva; se sono tutte nascoste, l'ultima chiusa
    bool shown = false;
    int newest = 0;
    for (const SessionWin& s : g_session) { if (!s.hidden) shown = true; newest = std::max(newest, s.hideSeq); }
    g_session.erase(std::remove_if(g_session.begin(), g_session.end(),
                                   [&](const SessionWin& s) { return s.hidden && (shown || s.hideSeq != newest); }),
                    g_session.end());
    sessionWriteLocked();
    ReleaseSRWLockExclusive(&g_sessionLock);
}

// WM_DESTROY: una finestra che chiude esce dal file; l'ultima ci resta e il file diventa quello di
// un'uscita pulita, che riapri_schede riapre. Prima di saveFlush, che lo scrive. Una finestra che
// chiude insieme all'ultima ne esce dopo, sempre senza "aperto=". Nel riavvio dopo un aggiornamento
// (A.restartOnExit) restano tutte e resta "aperto=": il processo nuovo legge riavvio-<pid>.txt e
// riscrive schede.txt appena salva; se non parte, l'avvio dopo le riapre come dopo un crash
// last: l'ultima del processo. shownLast: l'ultima che l'utente vedeva (le altre sono chiuse e aspettano
// la fine di un'operazione sui file, closeDeferred): è lei che resta nel file. Quella che finisce dopo
// di lei, nascosta, ne esce senza cambiare niente. Una che esce mentre un'altra sta partendo (e non ha
// ancora la sua voce) resta nel file come "gone", finché la nuova non entra: se non parte, il file
// ha ancora le finestre di prima, con l'uscita pulita
static void sessionLeave(bool last, bool shownLast) {
    KillTimer(A.hwnd, 23);
    KillTimer(A.hwnd, 24);
    // Chiusa prima di aver letto schede.txt: le altre finestre non aspettano più
    if (A.mainInstance) InterlockedExchange(&g_sessionStartWait, 0);
    if (!g_sessionProc) return;
    AcquireSRWLockExclusive(&g_sessionLock);
    // Con più finestre nascoste resta l'ultima chiusa dall'utente (hideSeq), non la prima che finisce
    bool latest = true;
    if (A.closePending) {
        int mine = 0;
        for (const SessionWin& s : g_session) if (s.hwnd == A.hwnd) mine = s.hideSeq;
        for (const SessionWin& s : g_session) if (s.hwnd != A.hwnd && s.hidden && s.hideSeq > mine) latest = false;
    }
    bool final = shownLast && latest && !(A.closePending && g_sessionClean); // l'ultima che si vedeva; non una nascosta dopo di lei
    if (A.restartOnExit || final) {
        if (!A.restartOnExit) g_sessionClean = true;
        if (A.sessionOn) sessionUpdateLocked();
        if (!A.restartOnExit) // le finestre nascoste chiuse prima di questa non tornano
            g_session.erase(std::remove_if(g_session.begin(), g_session.end(), [](const SessionWin& s) { return s.hidden && s.hwnd != A.hwnd; }),
                            g_session.end());
    } else {
        bool others = false; // un'altra finestra già in schede.txt
        for (const SessionWin& s : g_session) if (s.hwnd != A.hwnd && !s.gone) others = true;
        if (!others && A.sessionOn) { // le altre stanno ancora partendo: si resta nel file (anche se nascosta)
            sessionUpdateLocked();
            for (SessionWin& s : g_session) if (s.hwnd == A.hwnd) { s.gone = true; s.hwnd = (HWND)(intptr_t)-1; } // l'hwnd sparisce con la finestra
        } else {
            g_session.erase(std::remove_if(g_session.begin(), g_session.end(), [](const SessionWin& s) { return s.hwnd == A.hwnd; }),
                            g_session.end());
        }
    }
    // Una finestra che non è mai partita (Direct3D, CreateWindowEx) come ultima non ha niente da dire:
    // il file resta com'è, senza riscriverlo vuoto e pulito
    if (!(final && !A.sessionOn && g_session.empty())) sessionWriteLocked();
    if (last) hitchLog("sessione: scritture", (unsigned)g_sessionWrites, 0);
    ReleaseSRWLockExclusive(&g_sessionLock);
}

// CreateWindowEx non riesce (winRun): niente WM_DESTROY, e se era l'ultima il file resta con "aperto="
// e le finestre di prima, come dopo un crash. Se ne ha già, l'uscita pulita
static void sessionAbandon() {
    if (!g_sessionProc) return;
    AcquireSRWLockExclusive(&g_sessionLock);
    if (!g_session.empty()) {
        g_sessionClean = true;
        sessionWriteLocked();
    }
    ReleaseSRWLockExclusive(&g_sessionLock);
}

// Sul thread veloce dell'avvio della finestra principale (sideFastRun), con le righe di
// schede.txt: dice se il processo di prima è finito senza chiudersi (crashed) e lascia le righe da
// riaprire (anche con riapri_schede: reopen), o nessuna. Il segno di un processo ancora vivo è una
// sessione in corso (un secondo processo principale, quando la consegna della cartella non è
// riuscita): non si riapre niente e questo processo non salva (otherLive). "riaperto=" di un
// processo finito: è caduto riaprendo le finestre, e non si riaprono (againCrashed). Lo schede.txt
// della versione di prima, senza segno, vale come allora
static void sessionStartLines(std::vector<std::wstring>& lines, bool reopen, bool& crashed, bool& againCrashed, bool& otherLive) {
    crashed = againCrashed = otherLive = false;
    for (const std::wstring& l : lines) {
        bool re = !l.compare(0, 9, L"riaperto=");
        if (!re && l.compare(0, 7, L"aperto=")) continue;
        wchar_t* e = nullptr;
        DWORD pid = (DWORD)wcstoul(l.c_str() + (re ? 9 : 7), &e, 10);
        uint64_t made = *e == L',' ? _wcstoui64(e + 1, nullptr, 10) : 0;
        // Vivo davvero: OpenProcess riesce anche con un processo finito di cui qualcuno tiene un
        // handle (la segnalazione degli errori di Windows dopo un crash); il PID può essere stato
        // riusato da un altro programma, o da questo processo
        HANDLE p = pid && pid != GetCurrentProcessId() ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : nullptr;
        if (p) {
            DWORD code = 0;
            otherLive = GetExitCodeProcess(p, &code) && code == STILL_ACTIVE && (!made || procCreated(p) == made);
            CloseHandle(p);
        }
        if (!otherLive) (re ? againCrashed : crashed) = true;
        break;
    }
    if (otherLive || againCrashed || (!crashed && !reopen)) lines.clear();
}

// Quanti riquadri può avere l'albero di un file: uno schermo grande ne dà molti (340 × 240 px ciascuno),
// più di così è scritto male e si legge come un riquadro solo. I blocchi "riquadro=" si leggono fino a
// kSavedBlocksMax, perché in quel caso le schede di tutti vanno comunque nel riquadro solo
static const int kSavedPanesMax = 64;
static const int kSavedBlocksMax = 256;

// L'albero scritto da paneTreeText, in nodi nello stesso ordine; false se non è un albero (token che
// non si capiscono, troppo grande, avanzano token)
static bool savedTreeParse(const std::wstring& text, std::vector<SavedNode>& tree) {
    std::vector<std::wstring> tok;
    for (size_t i = 0; i < text.size();) {
        while (i < text.size() && text[i] == L' ') i++;
        size_t e = text.find(L' ', i);
        if (e == std::wstring::npos) e = text.size();
        if (e > i) tok.push_back(text.substr(i, e - i));
        i = e;
    }
    size_t at = 0;
    int leaves = 0;
    std::function<bool()> node = [&]() -> bool {
        if (at >= tok.size() || (int)tree.size() > 2 * kSavedPanesMax) return false;
        const std::wstring t = tok[at++];
        SavedNode n;
        size_t me = tree.size();
        if (t == L"R") {
            if (++leaves > kSavedPanesMax) return false;
            tree.push_back(n);
            return true;
        }
        if ((t[0] != L'A' && t[0] != L'S') || t.size() < 2) return false;
        wchar_t* end = nullptr;
        long f = wcstol(t.c_str() + 1, &end, 10);
        if (*end || f < 0 || f > 1000) return false;
        n.down = t[0] == L'S';
        n.frac = (float)f / 1000.0f;
        tree.push_back(n);
        int a = (int)tree.size();
        if (!node()) return false;
        int b = (int)tree.size();
        if (!node()) return false;
        tree[me].a = a;
        tree[me].b = b;
        return true;
    };
    return node() && at == tok.size();
}

// Le righe di una finestra (schede.txt, riavvio-<pid>.txt, un profilo) come riquadri salvati. true se
// c'è almeno una scheda. Le righe di anteprima, di "attiva=" e "scheda=" prima di ogni "riquadro="
// sono del primo riquadro: un file di prima è un riquadro solo
static bool layoutParse(const std::vector<std::wstring>& lines, SavedLayout& L) {
    L = SavedLayout();
    L.panes.resize(1);
    bool hasTree = false;
    int cur = 0, activeNo = 0;
    for (const std::wstring& l : lines) {
        if (!l.compare(0, 9, L"riquadri=")) {
            std::vector<SavedNode> t;
            if (savedTreeParse(l.substr(9), t)) { L.tree.swap(t); hasTree = true; }
        }
        else if (!l.compare(0, 16, L"riquadro_attivo=")) activeNo = _wtoi(l.c_str() + 16);
        else if (!l.compare(0, 9, L"riquadro=")) {
            int n = _wtoi(l.c_str() + 9);
            cur = n >= 1 && n <= kSavedBlocksMax ? n - 1 : -1; // un numero senza senso: le sue righe si saltano
            if (cur >= (int)L.panes.size()) L.panes.resize((size_t)cur + 1);
        }
        else if (cur < 0) continue;
        else if (!l.compare(0, 7, L"attiva=")) L.panes[(size_t)cur].active = _wtoi(l.c_str() + 7);
        else if (!l.compare(0, 7, L"scheda=")) {
            size_t bar = l.find(L'|', 7);
            SavedTab t;
            t.path = l.substr(7, bar == std::wstring::npos ? std::wstring::npos : bar - 7);
            if (bar != std::wstring::npos) t.select = l.substr(bar + 1);
            L.panes[(size_t)cur].tabs.push_back(std::move(t));
        }
        else if (panePrevLine(l)) L.panes[(size_t)cur].prev.push_back(l);
    }
    int leaves = 0;
    for (const SavedNode& n : L.tree) if (n.a < 0) leaves++;
    bool whole = hasTree && leaves == (int)L.panes.size();
    for (const SavedPane& p : L.panes) if (p.tabs.empty()) whole = false;
    if (whole) {
        for (SavedPane& p : L.panes) if (p.active < 0 || p.active >= (int)p.tabs.size()) p.active = 0;
        L.active = activeNo >= 1 && activeNo <= (int)L.panes.size() ? activeNo - 1 : 0;
        return true;
    }
    // Un riquadro solo: com'era, o le schede di tutti in uno (l'albero non torna con i blocchi). Quello
    // attivo resta il suo, con la sua scheda attiva
    int act = activeNo >= 1 && activeNo <= (int)L.panes.size() ? activeNo - 1 : 0;
    SavedPane one;
    for (size_t k = 0; k < L.panes.size(); k++) {
        SavedPane& p = L.panes[k];
        if (!p.tabs.empty() && p.active >= 0 && p.active < (int)p.tabs.size() && (int)k == act) one.active = (int)one.tabs.size() + p.active;
        if ((int)k == act) one.prev = p.prev;
        for (SavedTab& t : p.tabs) one.tabs.push_back(std::move(t));
    }
    if (one.active >= (int)one.tabs.size()) one.active = 0;
    L = SavedLayout();
    L.panes.push_back(std::move(one));
    return !L.panes[0].tabs.empty();
}

// Sul thread veloce dell'avvio: l'anteprima del riquadro attivo e le impostazioni della finestra (winPrevText)
// della prima finestra di lines vanno dopo le righe di impostazioni.txt, che arrivano dopo le schede
// (onSideLoaded) e altrimenti le coprirebbero. Un file di prima non le ha: resta impostazioni.txt. Per
// un profilo con un riquadro solo le ha già separate profSplitPrev (profiles.cpp). Gli altri riquadri
// nascono con la loro anteprima (panesRestore)
static void startPrev(const std::vector<std::wstring>& lines, std::vector<std::wstring>& settings) {
    std::vector<std::wstring> first;
    for (const std::wstring& l : lines) {
        if (!l.compare(0, 9, L"finestra=")) break;
        first.push_back(l);
    }
    SavedLayout L;
    if (!layoutParse(first, L)) return;
    for (const std::wstring& l : L.panes[(size_t)L.active].prev) settings.push_back(l);
}

// Le schede lette diventano schede di questa finestra, in attesa come quelle aperte in background:
// si caricano quando diventano attive. replace: la finestra non ha ancora una cartella (avvio
// senza cartella), quindi le schede salvate sono tutte e si apre quella che era attiva. Altrimenti
// (avvio su una cartella) vanno prima della scheda aperta, che resta attiva; una scheda sulla
// stessa cartella non si ripete.
static void tabsRestore(const std::vector<SavedTab>& saved, int active, bool replace) {
    if (replace) {
        A.tabs = std::vector<TabState>(saved.size()); // costruite una per una: ognuna col suo id
        for (int i = 0; i < (int)saved.size(); i++) {
            if (i == active) continue;
            A.tabs[i].pending = true;
            A.tabs[i].pendingPath = saved[i].path;
            A.tabs[i].pendingSelect = saved[i].select;
        }
        A.tab = active;
        A.tabOpenAfter = -1;
        navigate(saved[active].path, 0, saved[active].select);
    } else {
        std::wstring cur = A.loading ? A.loadPath : A.cur ? A.cur->path : L"";
        std::vector<TabState> add;
        for (const SavedTab& s : saved) {
            if (samePath(s.path, cur)) continue;
            TabState t;
            t.pending = true;
            t.pendingPath = s.path;
            t.pendingSelect = s.select;
            add.push_back(std::move(t));
        }
        A.tabs.insert(A.tabs.begin(), std::make_move_iterator(add.begin()), std::make_move_iterator(add.end()));
        A.tab += (int)add.size();
        A.tabOpenAfter = -1;
    }
    titleHoldRelease();
    titleLayout(); // altre schede: il nome del profilo può doversi accorciare
    sessionTouch();
    A.dirty = true;
}

// Un profilo aperto nella finestra (profiles.cpp): le sue schede al posto di quelle aperte. Entrano
// in attesa in fondo, la sua scheda attiva diventa quella della finestra (tabActivate la carica e
// rimette la vecchia nel suo guscio), poi le vecchie si chiudono: sono tutte prima di lei, quindi
// la scheda attiva non è mai la prima finché ne resta una
static void tabsReplace(const std::vector<SavedTab>& saved, int active) {
    int old = (int)A.tabs.size();
    for (const SavedTab& s : saved) {
        TabState t;
        t.pending = true;
        t.pendingPath = s.path;
        t.pendingSelect = s.select;
        A.tabs.push_back(std::move(t));
    }
    tabActivate(old + active);
    while (old-- > 0) tabClose(0);
    titleHoldRelease(); // schede di un profilo, non chiuse una a una: niente da tenere
    titleLayout();
}

// Dal thread veloce dell'avvio: le schede da riaprire (anche nessuna), con il profilo in uso
static void onStartTabs(StartTabs* s) {
    if (s->otherLive) InterlockedExchange(&g_sessionProc, 0); // il file è di un altro processo vivo
    // Dopo un crash, prima di aprire le cartelle: "riaperto=" con le finestre di prima, così se questo
    // processo cade riaprendole l'avvio dopo lo sa. Solo con il device (A.sessionOn): se Direct3D non
    // parte (il suo MessageBox serve anche questo messaggio) il file resta com'era, e l'avvio dopo
    // riapre le finestre come adesso
    if (s->crashed && A.sessionOn) {
        std::string d = sessionMark(true);
        for (const std::wstring& l : s->lines)
            if (l.compare(0, 7, L"aperto=")) d += toUtf8(l) + "\r\n";
        AcquireSRWLockExclusive(&g_sessionLock);
        g_sessionReopenUntil = GetTickCount64() + ui::SESSION_REOPEN_GRACE;
        g_sessionLast = d;
        saveDataAsync(L"schede.txt", std::move(d));
        ReleaseSRWLockExclusive(&g_sessionLock);
        sessionReopenArm();
    }
    if (A.mainInstance) InterlockedExchange(&g_sessionStartWait, 0); // schede.txt letto: si può scrivere
    // Dopo un aggiornamento, un crash o con riapri_schede il file ha anche le altre finestre del
    // processo di prima, ognuna dopo la sua riga "finestra=" (restartQueue, sessionWriteLocked): le
    // apre questa dopo il suo primo frame e il passaggio alla GPU (winRun, restartOpenRest), e si
    // tiene le righe prima
    {
        size_t k = 0;
        while (k < s->lines.size() && s->lines[k].compare(0, 9, L"finestra=")) k++;
        while (k < s->lines.size()) {
            std::wstring place = s->lines[k].substr(9);
            size_t end = k + 1;
            while (end < s->lines.size() && s->lines[end].compare(0, 9, L"finestra=")) end++;
            std::vector<std::wstring> lines(s->lines.begin() + (ptrdiff_t)(k + 1), s->lines.begin() + (ptrdiff_t)end);
            s->lines.erase(s->lines.begin() + (ptrdiff_t)k, s->lines.begin() + (ptrdiff_t)end);
            A.restartRest.push_back(RestartRest{ std::move(place), std::move(lines) });
        }
        if (A.mainInstance) sessionAddRest(A.restartRest); // il primo salvataggio le ha già tutte
    }
    SavedLayout lay;
    bool ok = layoutParse(s->lines, lay);
    for (const std::wstring& l : s->lines) if (!l.compare(0, 8, L"profilo=")) { A.profile = l.substr(8); layout(); }
    if (!s->missing.empty()) {
        notice(s->missingUnread ? L"Impossibile aprire il profilo " + s->missing + L": profili.txt non si legge"
                                : L"Profilo " + s->missing + L" non trovato", false);
        // La prima cartella che arriva (la cartella utente, o una della riga di comando ancora in
        // lettura) altrimenti lo cancellerebbe; se è già arrivata, resterebbe acceso per il cambio dopo
        A.noticeKeep = !A.cur;
    } else if (s->crashed) {
        notice(L"[z]f non si era chiuso bene: finestre e schede riaperte", false);
        A.noticeKeep = !A.cur; // come sopra
    } else if (s->againCrashed) {
        notice(L"[z]f si era chiuso di nuovo riaprendo le finestre: non riaperte", false);
        A.noticeKeep = !A.cur;
    }
    delete s;
    if (A.startDeferred) {
        A.startDeferred = false;
        InterlockedExchange(&WIN_LIVE->starting, 0); // ora ha le sue schede: entra nei profili (profOthers)
        if (ok) panesRestore(lay, PR_REPLACE);
        else navigate(A.startDefault, 0, L"");
    } else if (ok) {
        panesRestore(lay, PR_ADD);
    }
}

// --- barra delle schede -------------------------------------------------------

static float tabWidth() {
    float n = (float)A.tabs.size();
    // Chiusura col mouse qui: ferma. La tenuta è della fila del riquadro attivo
    if (!g_paneOther && A.tabHoldW > 0 && A.tabHoldW * n <= A.tabStripW) return A.tabHoldW;
    return floorf(std::max(px(ui::TAB_MIN), std::min(px(ui::TAB_MAX), A.tabStripW / n)));
}

// Indice della scheda sotto il punto, nella fila del riquadro di App (le file degli altri riquadri
// non sono sue: x >= rowX1 o fuori dalla sua altezza dà -1); -1 se nessuna. closeHit: sopra
// la ×. plusHit: sopra il +.
static int tabHit(int x, int y, bool* closeHit, bool* plusHit) {
    *closeHit = *plusHit = false;
    if (A.tabH <= 0 || y < A.tabY || y >= A.tabY + A.tabH || x >= A.rowX1) return -1; // y < 0: il mouse sopra la finestra
    float tw = tabWidth(), x0 = A.tabStripX;
    int n = (int)A.tabs.size();
    if (x >= x0 + n * tw && x < x0 + n * tw + A.rowH * ui::TAB_PLUS_W) { *plusHit = true; return -1; }
    int i = (int)((x - x0) / tw);
    if (x < x0 || i < 0 || i >= n) return -1;
    float cx = x0 + (i + 1) * tw - A.rowH * ui::TAB_CLOSE_W;
    *closeHit = x >= cx;
    return i;
}

// La fila di schede del riquadro di App, da rowX0 a rowX1 in tabY. Hover, + e × sotto il mouse e la
// barra C_ACCENT della scheda attiva solo nel riquadro attivo: negli altri la scheda attiva resta C_BAR
// senza barra (DESIGN §7, "Riquadro attivo"). ⚙, profili e pulsanti di sistema li disegna render
// (drawChromeTitle), della finestra
static void drawTabs(double dt) {
    if (A.tabH <= 0) return;
    bool pact = !g_paneOther;
    float x1 = A.rowX1, tw = tabWidth(), x0 = A.tabStripX, t0 = px(ui::TAB_TOP), top = A.tabY + t0, th = A.tabH - t0;
    float textY = top + floorf((th - F.lineH) * 0.5f);
    rect(A.rowX0, A.tabY, x1 - A.rowX0, A.tabH, C_TABBAR);
    int hover = pact ? A.tabHover : -1;
    if (pact) {
        hoverFadeUpdate(A.tabFade, A.tabHover, dt);
        // + e × in dissolvenza come ogni hover: 0 è il +, i + 1 la × della scheda i
        hoverFadeUpdate(A.tabBtnFade, A.tabPlusHover ? 0 : A.tabCloseHover && A.tabHover >= 0 ? A.tabHover + 1 : -1, dt);
    }
    // Indicatore della scheda attiva: scorre fino alla nuova posizione
    float lx = x0 + A.tab * tw;
    if (A.tabLineX < 0 || fabsf(A.tabLineW - (tw - 1)) > 0.5f) { A.tabLineX = lx; A.tabLineW = tw - 1; }
    else A.tabLineX = approach(A.tabLineX, lx, dt, ui::TAU_TAB_LINE, 0.5f);
    for (int i = 0; i < (int)A.tabs.size(); i++) {
        float x = x0 + i * tw;
        bool act = i == A.tab, hov = i == hover;
        // Scheda attiva: angoli superiori da 8 px, si fonde con la riga del percorso (che la copre sotto)
        if (act) rrect(x, top, tw - 1, th + px(ui::R_M), px(ui::R_M), C_BAR);
        float ha = act || !pact ? 0 : hoverAlpha(A.tabFade, i);
        if (ha > 0) rrect(x + px(ui::GAP_XS), top + px(ui::GAP_XS), tw - 1 - px(ui::GAP_XS) * 2, th - px(ui::GAP_S), px(ui::R_S), fadeA(C_HOVER, ha));
        if (!act && i + 1 != A.tab) rect(x + tw - 1, top + px(ui::TAB_SEP_INSET), 1, th - px(ui::TAB_SEP_INSET) * 2, C_LINE);
        std::wstring t = tabTitle(i);
        float closeW = A.rowH * ui::TAB_CLOSE_W;
        drawText(x + px(ui::TAB_TEXT_X), textY, t, act ? C_TEXT : C_DIM, x + tw - closeW);
        if (act || hov) { // × per chiudere
            float cx = x + tw - closeW;
            float ca = pact ? hoverAlpha(A.tabBtnFade, i + 1) : 0;
            if (ca > 0) rrect(cx + px(ui::GAP_XS), top + px(ui::TAB_CLOSE_INSET_Y), closeW - px(ui::GAP_XS) - px(ui::GAP_S),
                              th - px(ui::TAB_CLOSE_INSET_Y) * 2, px(ui::R_S), fadeA(C_HOVER_STRONG, ca));
            drawUiIcon(cx, top, closeW, th, IC_CLOSE, C_DIM);
        }
    }
    if (pact) { // indicatore della scheda attiva: pillola in alto, lontana dagli angoli arrotondati
        float in = px(ui::R_M), eh = std::max(1.0f, px(ui::EDGE));
        rrect(floorf(A.tabLineX) + in, top, A.tabLineW - in * 2, eh, eh * 0.5f, C_ACCENT);
    }
    float plusX = x0 + A.tabs.size() * tw;
    float pa = pact ? hoverAlpha(A.tabBtnFade, 0) : 0;
    if (pa > 0) drawChromeBg(plusX, top, A.rowH * ui::TAB_PLUS_W, th, C_HOVER, pa);
    drawUiIcon(plusX, top, A.rowH * ui::TAB_PLUS_W, th, IC_ADD, C_DIM);
    // linea sotto la fila, interrotta sotto la scheda attiva
    float ax = x0 + A.tab * tw, ly = A.tabY + A.tabH - 1;
    rect(A.rowX0, ly, ax - A.rowX0, 1, C_LINE);
    rect(ax + tw - 1, ly, x1 - (ax + tw - 1), 1, C_LINE);
}
