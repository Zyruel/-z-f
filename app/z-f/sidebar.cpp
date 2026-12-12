// [z]f — barra laterale: Preferiti, Questo PC e le sue unità.
//
// Tutto ciò che può essere lento (nomi localizzati delle cartelle, etichette e spazio libero delle
// unità) si legge su un thread a parte, avviato dopo il primo frame (caricare shell32/ole32 prima
// rallenterebbe l'avvio), e in due tempi: prima le unità locali e i preferiti su di esse, poi, su
// un altro thread, unità di rete e ottiche, percorsi di rete e preferiti su di loro, che possono
// bloccare per secondi (un server spento, un DVD che si avvia). Le voci lente intanto si vedono
// con quello che si sa senza toccarle: lettera, tipo, i valori della lettura precedente.
// All'avvio, insieme alla prima lettura della cartella, un thread leggero (solo kernel32) legge
// il file dei preferiti e le lettere delle unità: decimi di millisecondo, così il primo frame
// mostra già la barra completa. Il thread UI non tocca il disco nemmeno qui.
//
// I preferiti si salvano in %APPDATA%\z-f\preferiti.txt, una riga per preferito (UTF-8):
// il percorso, poi facoltativi un tab e il nome mostrato (così all'avvio non serve la shell), poi
// un tab e "file" se è un file (anche col nome vuoto: "percorso\t\tfile"). Una riga senza il terzo
// campo è una cartella, come nei file scritti prima che i file potessero esserci: se invece è un
// file lo dice il thread della barra, che ne legge gli attributi. Si può modificare a mano.

struct SideLoad {
    HWND hwnd;
    uint64_t gen;
    bool readFile;                 // false: usa favs così come sono (dopo una modifica)
    bool fast = false;             // lettura veloce dell'avvio
    bool fileFound = false;
    std::vector<std::wstring> settings; // righe di impostazioni.txt (solo lettura veloce)
    std::vector<SideItem> favs, drives;
    std::vector<std::wstring> recents;  // righe di recenti.txt (solo lettura veloce)
    std::vector<std::wstring> undo;     // righe di annulla.txt (solo lettura veloce; vuoto se l'opzione è spenta)
    std::vector<std::wstring> views;    // righe di viste.txt (solo lettura veloce)
    bool startTabs = false;             // lettura veloce: cercare le schede da riaprire (WM_APP_START)
    DWORD restartPid = 0;               // …in riavvio-<pid>.txt (riavvio dopo un aggiornamento)
    std::vector<std::wstring> startLines; // …o già lette (A.startLines: riavvio, crash, profilo)
    std::wstring profile;               // …o nel profilo di --profilo=<nome>, in profili.txt
    std::vector<std::wstring> profiles; // righe di profili.txt (solo lettura veloce)
    bool profilesRead = false, profilesOk = false; // letto, e letto davvero (profilesReadFile)
    double ms = 0;                      // F12: tempo del thread (non della lettura veloce)
};
ZF_WORK(WM_APP_SIDEBAR, SideLoad)

// Lettere delle unità col tipo e il nome generico ("Unità di rete (G:)"): solo kernel32, senza
// leggere i volumi
static void drivesList(std::vector<SideItem>& out) {
    DWORD mask = GetLogicalDrives();
    for (int d = 0; d < 26; d++) {
        if (!(mask & (1u << d))) continue;
        SideItem it;
        it.drive = true;
        it.path = std::wstring(1, (wchar_t)(L'A' + d)) + L":\\";
        it.driveType = GetDriveTypeW(it.path.c_str());
        it.label = std::wstring(driveKind(it.driveType)) + L" (" + it.path.substr(0, 2) + L")";
        out.push_back(std::move(it));
    }
}

static std::wstring knownFolder(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    std::wstring r;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) r = p;
    CoTaskMemFree(p);
    return r;
}

static bool readFavFile(std::vector<SideItem>& out) {
    std::vector<std::wstring> lines;
    if (!readDataLines(L"preferiti.txt", lines)) return false;
    for (const std::wstring& w : lines) {
        SideItem it;
        size_t tab = w.find(L'\t');
        it.path = w.substr(0, tab);
        if (tab != std::wstring::npos) {
            size_t tab2 = w.find(L'\t', tab + 1);
            it.label = w.substr(tab + 1, tab2 == std::wstring::npos ? std::wstring::npos : tab2 - tab - 1);
            it.file = tab2 != std::wstring::npos && w.compare(tab2 + 1, std::wstring::npos, L"file") == 0;
        }
        if (it.label.empty()) it.label = folderTitle(it.path);
        // Uno zip è un file già dal nome: i preferiti di prima non lo dicono, e su una rete o un'unità
        // ottica nessun thread lo correggerebbe (sideSlowStart non tocca gli zip)
        if (zipNameEnd(it.path, it.path.size())) it.file = true;
        if (!it.path.empty()) out.push_back(std::move(it));
    }
    return true;
}

// mpr.dll (unità di rete) si carica solo quando serve: non è tra le DLL dell'avvio
static FARPROC mprProc(const char* name) {
    static HMODULE m = LoadLibraryExW(L"mpr.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return m ? GetProcAddress(m, name) : nullptr;
}

// \\server\condivisione di un'unità di rete (anche se ora non è raggiungibile), "" altrimenti
static std::wstring netRemote(const std::wstring& root) {
    typedef DWORD(WINAPI * PFN_GetConnection)(LPCWSTR, LPWSTR, LPDWORD);
    auto get = (PFN_GetConnection)mprProc("WNetGetConnectionW");
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD n = MAX_PATH * 2;
    if (!get) return L"";
    DWORD r = get(root.substr(0, 2).c_str(), buf, &n);
    return r == NO_ERROR || r == ERROR_CONNECTION_UNAVAIL ? buf : L"";
}

// Nome di un'unità di rete: quello di Explorer ("Condivisione (\\server) (G:)", o quello dato
// dall'utente) senza il server, che sta nel tooltip. L'etichetta del volume non va: è quella del
// disco sul server, spesso uguale per tutte le condivisioni.
static std::wstring netLabel(const SideItem& it) {
    std::wstring tail = L" (" + it.path.substr(0, 2) + L")", n;
    SHFILEINFOW sfi = {};
    if (SHGetFileInfoW(it.path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_DISPLAYNAME)) n = sfi.szDisplayName;
    if (n.size() > tail.size() && n.compare(n.size() - tail.size(), tail.size(), tail) == 0) n.resize(n.size() - tail.size());
    else n.clear();
    size_t k = n.find(L" (\\\\");
    if (k != std::wstring::npos) n.resize(k);
    if (n.empty() && !it.unc.empty()) n = it.unc.substr(it.unc.find_last_of(L'\\') + 1); // nome della condivisione
    return n.empty() ? L"" : n + tail;
}

// Percorsi di rete di Windows in fondo alle unità (lettura veloce: senza la rete)
static void netPlacesAdd(std::vector<SideItem>& out) {
    for (NetPlace& np : netPlacesRead()) {
        SideItem it;
        it.place = true;
        it.label = std::move(np.name);
        it.path = it.unc = std::move(np.path);
        out.push_back(std::move(it));
    }
}

// Etichetta, file system e spazio del volume che contiene root (con la barra finale). Può
// aspettare: un'unità ottica o di rete, una condivisione che non risponde. Solo sui thread della
// barra, che non mostrano "inserire un disco" (sideNoDiskBox).
// La voce arriva con i valori della lettura prima: se questa fallisce (disco tolto, server spento)
// non devono restare, quindi si parte da zero, come un'unità vuota.
static std::wstring volumeRead(SideItem& it, const std::wstring& root) {
    wchar_t label[MAX_PATH + 1] = {}, fs[32] = {};
    it.fs.clear();
    it.free = it.total = 0;
    bool ready = GetVolumeInformationW(root.c_str(), label, MAX_PATH + 1, nullptr, nullptr, nullptr, fs, 32) != 0;
    DWORD e = ready ? 0 : GetLastError();
    if (ready) it.fs = fs;
    else label[0] = 0;
    // Radice di rete che non si legge, per qualunque motivo: non si raggiunge (il perché nel tooltip).
    // Un'unità ottica vuota invece non è scollegata.
    it.offErr = !ready && (it.place || it.driveType == DRIVE_REMOTE) ? (e ? e : ERROR_GEN_FAILURE) : 0;
    ULARGE_INTEGER fr, tot;
    if (ready && GetDiskFreeSpaceExW(root.c_str(), &fr, &tot, nullptr)) { it.free = fr.QuadPart; it.total = tot.QuadPart; }
    return label;
}

// Niente finestra di sistema "inserire un disco" per tutto il thread della barra che la chiama: non
// solo per lo spazio (volumeRead) ma anche per il nome dalla shell e l'occhiata ai preferiti, che su
// un'unità ottica o un lettore di schede vuoto la potrebbero mostrare (documentazione Microsoft,
// SetErrorMode). Per il thread solo: SetErrorMode varrebbe per tutto il processo.
static void sideNoDiskBox() { SetThreadErrorMode(SEM_FAILCRITICALERRORS, nullptr); }

// Avvio: solo operazioni economiche e senza shell (file piccolo, lettere delle unità, percorsi di rete)
static void sideFastRun(std::unique_ptr<SideLoad> L) {
    migrateLegacyData();
    readDataLines(L"impostazioni.txt", L->settings);
    // Le schede da riaprire, subito: la prima cartella le aspetta (main.cpp), il resto no
    if (L->startTabs) {
        StartTabs* s = new StartTabs;
        bool session = false; // letto schede.txt: le finestre aspettano onStartTabs (g_sessionStartWait)
        if (!L->profile.empty()) { // le righe dell'anteprima dopo quelle di impostazioni.txt: valgono loro
            // Un file che non si apre adesso (un'altra finestra lo sta sostituendo) si riprova: solo
            // qui, una finestra aperta con un profilo, l'avvio normale non aspetta
            L->profilesOk = profilesReadRetry(L->profiles);
            L->profilesRead = true;
            if (!profileFind(L->profiles, L->profile, s->lines, L->settings)) {
                s->missing = L->profile;
                s->missingUnread = !L->profilesOk;
            }
        } else if (!L->startLines.empty()) {
            // Una finestra di un profilo porta anche la sua anteprima: dopo impostazioni.txt, valgono loro
            s->lines = std::move(L->startLines);
            profSplitPrev(s->lines, L->settings);
        } else if (L->restartPid) {
            std::wstring name = L"riavvio-" + std::to_wstring(L->restartPid) + L".txt";
            readDataLines(name.c_str(), s->lines);
            DeleteFileW(zfDataPath(name.c_str()).c_str());
        } else {
            // La finestra principale: schede.txt si legge sempre, per sapere se il processo di prima
            // è finito senza chiudersi (sessionStartLines, tabs.cpp); le schede si riaprono allora,
            // o con riapri_schede
            // Un file che c'è ma non si apre (l'antivirus lo tiene, un altro processo lo sta
            // rinominando) darebbe zero righe: il crash di prima non si riconoscerebbe e la sessione si
            // sovrascriverebbe. Come profili.txt, si riprova qualche volta; senza il file, niente attesa
            double tRead = nowMs();
            int tries = 0;
            for (int t = 0; t < ui::SAVE_TRIES; t++) {
                s->lines.clear();
                SetLastError(ERROR_PATH_NOT_FOUND); // percorso dei dati vuoto: readDataLines non lo imposta, e non c'è niente da riprovare
                if (readDataLines(L"schede.txt", s->lines)) break;
                DWORD e = GetLastError();
                if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) break;
                tries++;
                if (t + 1 < ui::SAVE_TRIES) Sleep(ui::SAVE_RETRY);
            }
            if (tries) hitchLog("schede.txt non si apre: riletto", (unsigned)tries, nowMs() - tRead); // ritarda la prima cartella: sempre nel registro
            bool reopen = false;
            for (const std::wstring& l : L->settings) if (l == L"riapri_schede=1") reopen = true;
            sessionStartLines(s->lines, reopen, s->crashed, s->againCrashed, s->otherLive);
            session = true;
        }
        startPrev(s->lines, L->settings); // l'anteprima del riquadro attivo e le impostazioni della finestra, anche con un riquadro solo
        // Non consegnato: onStartTabs non arriverà, e le scritture non restano ferme per sempre
        if (!workPost<WM_APP_START>(L->hwnd, s) && session) InterlockedExchange(&g_sessionStartWait, 0);
    }
    L->fileFound = readFavFile(L->favs);
    readDataLines(L"recenti.txt", L->recents);
    readDataLines(L"annulla.txt", L->undo);
    readDataLines(L"viste.txt", L->views);
    if (!L->profilesRead) L->profilesOk = profilesReadFile(L->profiles);
    drivesList(L->drives);
    netPlacesAdd(L->drives);
    HWND h = L->hwnd;
    workPost<WM_APP_SIDEBAR>(h, L.release());
}
static void sideStartFast() {
    settingsMarkStart();
    std::unique_ptr<SideLoad> L(new SideLoad{ A.hwnd, 0, true, true, false, {}, {}, {}, {}, {}, {} });
    // La finestra principale cerca le schede da riaprire; dopo un aggiornamento ogni finestra le sue
    L->startTabs = A.mainInstance || A.restartPid || !A.startLines.empty() || !A.startProfile.empty();
    L->restartPid = A.restartPid;
    L->startLines = std::move(A.startLines);
    L->profile = A.startProfile;
    // La principale legge schede.txt (sideFastRun): fino a onStartTabs nessuna finestra lo scrive
    bool readsSession = A.mainInstance && !L->restartPid && L->startLines.empty() && L->profile.empty();
    if (readsSession) InterlockedExchange(&g_sessionStartWait, 1);
    if (!workStart<sideFastRun>(L)) {
        A.sideFastDone = true;
        A.setRead = true;
        if (readsSession) InterlockedExchange(&g_sessionStartWait, 0); // schede.txt non si legge: si può scrivere
        // impostazioni.txt non letto: i valori di adesso sono il punto di partenza, e alle altre
        // finestre vanno solo quelli cambiati dopo, non i predefiniti (settingsShare)
        A.setShared.clear();
        settingsText(&A.setShared);
        recentLoaded({});
        viewsLoaded({}); // profili.txt no: non letto, lo rilegge la tendina (profilesRefresh)
        if (A.startDeferred) { A.startDeferred = false; InterlockedExchange(&WIN_LIVE->starting, 0); navigate(A.startDefault, 0, L""); }
    }
}

// Nome mostrato da Windows di una cartella ("Documenti" invece di "Documents"), o "" se la shell
// non lo dà. Non per uno zip: la shell lo aprirebbe con zipfldr, lenta sugli archivi grandi.
static std::wstring favShellName(const std::wstring& path) {
    SHFILEINFOW sfi = {};
    if (zipPathLike(path) || !SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_DISPLAYNAME)) return L"";
    return sfi.szDisplayName;
}

// Le voci locali: unità fisse, rimovibili e RAM (etichetta e spazio) e i preferiti su di esse (nome
// di Windows). Quelle di rete e ottiche le lascia come sono, per il thread delle voci lente.
static void sideRun(std::unique_ptr<SideLoad> L) {
    double t0 = nowMs();
    sideNoDiskBox(); // anche un preferito su un lettore di schede vuoto
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    drivesList(L->drives); // prima di tutto: il tipo delle unità dice quali preferiti sono lenti
    if (L->readFile && !readFavFile(L->favs)) { // primo avvio: cartelle di sistema
        const KNOWNFOLDERID* ids[] = { &FOLDERID_Desktop, &FOLDERID_Downloads, &FOLDERID_Documents,
                                       &FOLDERID_Pictures, &FOLDERID_Profile };
        for (auto id : ids) {
            SideItem it;
            it.path = knownFolder(*id);
            if (!it.path.empty()) L->favs.push_back(std::move(it));
        }
    }
    for (SideItem& it : L->favs) {
        bool slow = slowDriveType(pathDriveType(it.path, L->drives));
        // File o cartella: preferiti.txt lo dice già, ma una riga scritta a mano o prima dei file no
        if (!slow) {
            DWORD a = GetFileAttributesW(longPath(it.path).c_str());
            if (a != INVALID_FILE_ATTRIBUTES) it.file = !(a & FILE_ATTRIBUTE_DIRECTORY);
            it.attr = a; // anche INVALID_FILE_ATTRIBUTES: letto, e non c'è (l'icona non aspetta più)
        }
        // Un file tiene il suo nome: quello della shell perderebbe l'estensione secondo Explorer
        std::wstring n = slow || it.file ? L"" : favShellName(it.path);
        if (!n.empty()) it.label = n;
        else if (it.label.empty()) it.label = folderTitle(it.path);
    }
    for (SideItem& it : L->drives) {
        if (slowDriveType(it.driveType)) continue;
        std::wstring label = volumeRead(it, it.path);
        if (!label.empty()) it.label = label + L" (" + it.path.substr(0, 2) + L")";
    }
    netPlacesAdd(L->drives); // lo spazio dopo, con le voci lente: il server può non rispondere per un minuto
    if (SUCCEEDED(co)) CoUninitialize();
    L->ms = nowMs() - t0;
    HWND h = L->hwnd;
    workPost<WM_APP_SIDEBAR>(h, L.release());
}

// --- voci lente: unità di rete e ottiche, percorsi di rete, preferiti su di loro -------------------
// Un server spento fa aspettare GetVolumeInformationW e SHGetFileInfoW 20–45 s, una condivisione
// lenta (provato) un minuto per lo spazio, un DVD qualche secondo per avviarsi: niente di questo
// deve trattenere le voci locali, che arrivano prima col thread della barra. Qui una voce alla
// volta, in ordine (unità per lettera, percorsi di rete, preferiti), ognuna consegnata appena letta.
// Un thread alla volta: le richieste arrivate intanto ne fanno uno alla fine. Così i risultati
// arrivano in ordine e si abbinano alle voci attuali per percorso e tipo: una voce sparita o
// cambiata nel frattempo non prende niente, e il giro dopo la rilegge.
// Un'unità ottica si rilegge solo all'avvio e quando Windows segnala un disco inserito o tolto
// (WM_DEVICECHANGE): a ogni ritorno sulla finestra il DVD si avvierebbe, e il suo spazio non cambia.

struct SlowItem {
    SideItem it;
    bool fav = false;  // preferito: se ne cercano solo il nome e se è un file
    bool done = false; // fine del giro: n voci in ms
    int n = 0;
    double ms = 0;
};
ZF_WORK(WM_APP_SIDESLOW, SlowItem)
// live: la finestra, con il suo "giro in corso" (WinLive::slowBusy), che il thread azzera alla fine:
// un giro perso non ferma i successivi
struct SideSlow { HWND hwnd; std::vector<SlowItem> items; std::shared_ptr<WinLive> live; };
static thread_local bool g_slowAgain = false, g_opticalStale = true;

static bool insidePath(const std::wstring& child, const std::wstring& dir); // fileops.cpp
static std::wstring volumeOf(const std::wstring& p);                         // fileops.cpp

// La cartella p sta sull'unità d o nel percorso di rete d (anche d stesso). Solo testo.
static bool sideHolds(const SideItem& d, const std::wstring& p) {
    if (d.drive) return p.size() >= 2 && p[1] == L':' && !_wcsnicmp(p.c_str(), d.path.c_str(), 2);
    return d.place && (samePath(p, d.path) || insidePath(p, d.path));
}

static void sideSlowRun(std::unique_ptr<SideSlow> S) {
    HWND hwnd = S->hwnd;
    std::shared_ptr<WinLive> live = S->live; // S si libera prima della fine
    double t0 = nowMs();
    int n = (int)S->items.size();
    std::vector<SideItem> down; // unità e percorsi di rete trovati scollegati in questo giro
    sideNoDiskBox(); // un preferito su un'unità ottica vuota
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    for (SlowItem& s : S->items) {
        SideItem& it = s.it;
        it.offAt = nowMs(); // quello che si saprà vale da qui: una navigazione dopo ne sa di più (slowCopy)
        if (s.fav) {
            // Su un'unità già trovata scollegata non si aspetta di nuovo la rete (20–45 s con un
            // server spento); altrimenti un'occhiata alla cartella, prima del nome dalla shell, che
            // aspetterebbe lo stesso
            it.offErr = 0;
            for (const SideItem& d : down) if (sideHolds(d, it.path)) { it.offErr = d.offErr; break; }
            if (!it.offErr) {
                DWORD a = GetFileAttributesW(longPath(it.path).c_str());
                if (a != INVALID_FILE_ATTRIBUTES) { it.file = !(a & FILE_ATTRIBUTE_DIRECTORY); it.attr = a; } // come sideRun
                else if (DWORD e = GetLastError(); netBlocked(e)) it.offErr = e;
                else it.attr = a; // non c'è: letto
            }
            std::wstring name = it.offErr || it.file ? L"" : favShellName(it.path);
            if (!name.empty()) it.label = name;
        } else if (it.place) {
            // Il percorso intero, con la barra finale (GetDiskFreeSpaceExW la vuole): su una
            // condivisione dice la cartella stessa (un collegamento DFS, un accesso negato lì). Su
            // C:\…\cartella GetVolumeInformationW vuole la radice e dà 144 (ERROR_DIR_NOT_ROOT, il
            // glifo su un percorso che si apre): allora la radice del volume
            volumeRead(it, it.path.back() == L'\\' ? it.path : it.path + L'\\');
            if (it.offErr == ERROR_DIR_NOT_ROOT) volumeRead(it, volumeOf(it.path) + L'\\');
        } else {
            std::wstring label = volumeRead(it, it.path);
            it.label = (label.empty() ? std::wstring(driveKind(it.driveType)) : label) + L" (" + it.path.substr(0, 2) + L")";
            if (it.driveType == DRIVE_REMOTE) {
                it.unc = netRemote(it.path);
                std::wstring name = netLabel(it);
                if (!name.empty()) it.label = name;
            }
        }
        if (!s.fav && it.offErr) down.push_back(it);
        workPost<WM_APP_SIDESLOW>(hwnd, new SlowItem(std::move(s)));
    }
    if (SUCCEEDED(co)) CoUninitialize();
    S.reset();
    SlowItem* e = new SlowItem;
    e->done = true;
    e->n = n;
    e->ms = nowMs() - t0;
    InterlockedExchange(&live->slowBusy, 0);
    workPost<WM_APP_SIDESLOW>(hwnd, e);
}

static void sideSlowStart() {
    if (InterlockedCompareExchange(&WIN_LIVE->slowBusy, 0, 0)) { g_slowAgain = true; return; }
    std::unique_ptr<SideSlow> S(new SideSlow{ A.hwnd, {}, WIN_LIVE });
    auto wanted = [](UINT t) { return t == DRIVE_REMOTE || (t == DRIVE_CDROM && g_opticalStale); };
    for (const SideItem& d : A.drives)
        if (d.place || (d.drive && wanted(d.driveType))) S->items.push_back({ d });
    for (const SideItem& f : A.favs)
        if (!zipPathLike(f.path) && wanted(pathDriveType(f.path, A.drives))) S->items.push_back({ f, true });
    g_opticalStale = g_slowAgain = false;
    if (S->items.empty()) return;
    InterlockedExchange(&WIN_LIVE->slowBusy, 1);
    if (!workStart<sideSlowRun>(S)) InterlockedExchange(&WIN_LIVE->slowBusy, 0);
}

static void favSave();

// a e b sono la stessa voce della barra: stesso tipo (preferito, unità dello stesso tipo, percorso di
// rete) e stesso percorso. Una lettera riassegnata (G: di rete, poi una chiavetta) è un'altra voce
static bool sideSame(const SideItem& a, const SideItem& b) {
    return a.drive == b.drive && a.place == b.place && a.driveType == b.driveType && samePath(a.path, b.path);
}

// Lo stato di rete letto in from vale per to se non è più vecchio di quello che to sa già: una
// lettura partita prima che una navigazione riuscisse (o fallisse) non lo rimette com'era
static void offCopy(SideItem& to, const SideItem& from) {
    if (from.offAt >= to.offAt) { to.offErr = from.offErr; to.offAt = from.offAt; }
}

// Ciò che il thread delle voci lente legge di un'unità o di un percorso di rete, da from a to se
// sono la stessa voce; true se lo erano
static bool slowCopy(SideItem& to, const SideItem& from) {
    if (!sideSame(to, from)) return false;
    if (to.drive) { to.label = from.label; to.unc = from.unc; } // dei percorsi di rete il nome è quello di Windows
    to.fs = from.fs; to.free = from.free; to.total = from.total;
    offCopy(to, from);
    return true;
}

// Una voce lenta letta: nelle voci attuali con lo stesso percorso e tipo (la barra può essere
// cambiata intanto); dei preferiti solo il nome e se è un file, come in onSideLoaded
static void onSideSlow(SlowItem* r) {
    static thread_local bool favChanged = false; // preferiti rinominati, o diventati da file cartelle e viceversa, in questo giro: si salvano una volta, alla fine
    if (r->done) {
        A.sideSlowMs = r->ms;
        A.sideSlowN = r->n;
        if (favChanged) { favChanged = false; favSave(); }
        if (g_slowAgain) sideSlowStart();
    } else if (r->fav) {
        for (SideItem& f : A.favs)
            if (samePath(f.path, r->it.path)) {
                if (f.label != r->it.label) { f.label = r->it.label; favChanged = true; }
                if (f.file != r->it.file) { f.file = r->it.file; favChanged = true; }
                if (r->it.attr) f.attr = r->it.attr;
                offCopy(f, r->it);
                break;
            }
    } else {
        for (SideItem& d : A.drives) if (slowCopy(d, r->it)) break;
        linksDrivesFill(); // Questo PC: \\server\condivisione appena letto
    }
    delete r;
    A.dirty = true;
}

// Un thread alla volta. Ogni WM_DEVICECHANGE (più d'uno per chiavetta), il ritorno su [z]f e i
// preferiti ne chiedevano uno nuovo: con un'unità di rete appesa (GetVolumeInformationW che non
// torna) i thread si accumulavano. Le richieste arrivate intanto diventano una sola rilettura alla fine.
static thread_local bool g_sideRunning = false, g_sideAgain = false;

// media: Windows ha segnalato un'unità o un disco inserito o tolto (WM_DEVICECHANGE), quindi si
// rileggono anche le unità ottiche
static void sideLoad(bool media = false) {
    if (media) g_opticalStale = true;
    if (!A.sideStarted) return; // prima del primo frame: ci pensa il ciclo principale
    A.sideLoadedAt = nowMs();
    if (g_sideRunning) { g_sideAgain = true; return; }
    bool readFile = !A.favsReady;
    std::unique_ptr<SideLoad> L(new SideLoad{ A.hwnd, A.sideGen = workGen(), readFile, false, false, {}, {}, {}, {}, {}, {} });
    if (!readFile) L->favs = A.favs;
    if (workStart<sideRun>(L)) g_sideRunning = true;
}

// I preferiti cambiano posto o uno se ne va: la conferma del cestino (UI.confirm), che li conta per
// indice, indicherebbe un altro preferito
static void favConfirmDrop() {
    if (UI.confirm.id >= CONFIRM_FAV && UI.confirm.id < CONFIRM_PROFILE) confirmCancel();
}

// Preferiti letti (dal file o, al primo avvio, quelli predefiniti). Le cartelle aggiunte prima del
// loro arrivo (Ctrl+D o un trascinamento nei primi istanti) vanno in fondo: favSave le ha tenute
// solo in memoria, perché salvare allora avrebbe riscritto il file con loro sole. true se ce n'erano.
static bool favAdopt(std::vector<SideItem>& loaded) {
    favConfirmDrop();
    bool early = false;
    for (SideItem& f : A.favs) {
        bool dup = false;
        for (const SideItem& l : loaded) if (samePath(l.path, f.path)) { dup = true; break; }
        if (!dup) { loaded.push_back(std::move(f)); early = true; }
    }
    A.favs.swap(loaded);
    A.favsReady = true;
    return early;
}

static void onSideLoaded(SideLoad* L) {
    if (L->fast) {
        A.sideFastDone = true;
        if (settingsLoaded(L->settings)) fontCreate(A.scale);
        themeApply(); // tema scelto a mano in impostazioni.txt
        if (!A.favsReady && L->fileFound && favAdopt(L->favs)) favSave();
        if (A.drives.empty()) A.drives.swap(L->drives);
        recentLoaded(L->recents);
        undoLoaded(L->undo); // dopo le impostazioni: vale solo con "Annullamento anche dopo il riavvio"
        viewsLoaded(L->views);
        if (L->profilesOk) profilesLoaded(L->profiles); // non letto: PF.loaded resta falso, lo rilegge la tendina
        A.dirty = true;
        delete L;
        return;
    }
    bool changed = false;
    if (!A.favsReady) { // primo avvio: il file nasce con le cartelle predefinite
        favAdopt(L->favs);
        changed = true;
    } else {
        // Nel frattempo i preferiti possono essere stati riordinati o modificati: dal risultato
        // si prendono solo nomi, file o cartella e attributi, abbinati per percorso. Non quelli su unità lente, che il thread
        // non ha toccato: il nome arrivato intanto da sideSlowRun tornerebbe quello di prima.
        for (SideItem& f : A.favs)
            for (const SideItem& r : L->favs)
                if (samePath(f.path, r.path)) {
                    if (slowDriveType(pathDriveType(r.path, L->drives))) break;
                    if (f.label != r.label) { f.label = r.label; changed = true; }
                    if (f.file != r.file) { f.file = r.file; changed = true; }
                    if (r.attr) f.attr = r.attr;
                    break;
                }
    }
    if (changed) favSave();
    if (L->gen == A.sideGen) {
        bool same = A.drives.size() == L->drives.size();
        for (size_t i = 0; same && i < A.drives.size(); i++) same = A.drives[i].path == L->drives[i].path;
        // Le voci lente arrivano senza essere state toccate: resta quello che si sapeva (nome,
        // condivisione, spazio) finché sideSlowRun le rilegge
        for (SideItem& n : L->drives)
            if (n.place || slowDriveType(n.driveType))
                for (const SideItem& o : A.drives) if (slowCopy(n, o)) break;
        A.drives.swap(L->drives);
        linksDrivesFill();
        A.sideMs = L->ms;
        sideSlowStart();
        // Unità collegate o scollegate (anche di rete): "Questo PC" non ha un watcher, si rilegge
        if (!same) panesDrivesChanged();
    }
    A.dirty = true;
    delete L;
    g_sideRunning = false;
    if (g_sideAgain) { g_sideAgain = false; sideLoad(); } // chiesta mentre questo thread lavorava
}

static void favSave() {
    if (!A.favsReady) return; // il file non è ancora letto: ci pensa favAdopt
    std::string data;
    for (const SideItem& f : A.favs) {
        data += toUtf8(f.path);
        bool named = f.label != folderTitle(f.path); // il nome serve solo se diverso
        if (named || f.file) data += "\t" + (named ? toUtf8(f.label) : std::string());
        if (f.file) data += "\tfile";
        data += "\r\n";
    }
    saveDataAsync(L"preferiti.txt", std::move(data));
}

static bool samePath(const std::wstring& a, const std::wstring& b) {
    size_t na = a.size(), nb = b.size();
    while (na > 3 && a[na - 1] == L'\\') na--;
    while (nb > 3 && b[nb - 1] == L'\\') nb--;
    return na == nb && _wcsnicmp(a.c_str(), b.c_str(), na) == 0;
}

static int favIndex(const std::wstring& path) {
    for (int i = 0; i < (int)A.favs.size(); i++) if (samePath(A.favs[i].path, path)) return i;
    return -1;
}

// Preferito che si apre con la sua app: un file che non è uno zip (uno zip si apre come una cartella,
// e come una cartella va in una nuova scheda e in "Vai a"). Solo il nome, sul thread UI. Un file
// dentro uno zip (solo da una riga scritta a mano) resta un file: favOpenRun non lo trova sul
// disco e lo dice, senza arrivare alla shell (zipfldr)
static bool favPlain(const SideItem& it) {
    return it.file && !zipNameEnd(it.path, it.path.size());
}

// --- aprire un preferito-file ----------------------------------------------------------------
// Su un thread: prima un'occhiata al file, poi la shell. Il file può essere sparito (rinominato da
// fuori) o su una rete spenta, che fa aspettare 20–45 s: l'esito torna alla finestra e lo dice come
// per una cartella (listErrNotice: il glifo della voce, o l'avviso). Mentre aspetta, dopo
// LOADING_AFTER, la voce mostra l'anello nella colonna del glifo, con o senza glifo (favOpening).
struct FavOpen {
    HWND hwnd; std::wstring path;
    uint64_t gen = 0;          // per ritrovarla in g_favPending
    // Superata da un'apertura dello stesso file chiesta dopo (Ricollega…): la scrive il thread UI, la
    // legge il thread prima della shell, che altrimenti aprirebbe il file una seconda volta quando la
    // rete torna. Condivisa con FavPending: vive finché vive l'ultimo dei due
    std::shared_ptr<LONG> stale = std::make_shared<LONG>(0); // letta e scritta solo con Interlocked*
    DWORD err = 0;             // il file non si legge (sparito, rete)
    DWORD shellErr = 0;        // la shell non l'ha aperto: solo F12 (Windows lo dice da sé; annullato non è un errore)
    bool dir = false;          // intanto è diventato una cartella: si apre come tale
    uint32_t tab = 0;          // scheda e cartella al clic (hereNow): la cartella si apre solo se si è
    std::wstring from;         // ancora lì
    std::wstring fromLoading;  // la cartella che si stava aprendo al clic (hereNow)
    double t0 = 0, ms = 0;    // F12: dal clic all'esito, sul thread (attesa della rete e della shell)
};
ZF_WORK(WM_APP_FAVOPEN, FavOpen)
// Aperture in corso, una per file: un altro clic sullo stesso file mentre aspetta non lo riapre una
// seconda volta. L'anello compare dopo LOADING_AFTER dal clic (spin: da quando si vede), come
// "caricamento…" di una cartella: un file che si apre subito non lampeggia, uno che aspetta la rete
// lo dice. Dopo l'esito l'anello che si è visto fa almeno un giro: la voce resta qui, finita, fino a
// end; per ogni file, non solo per l'ultimo cliccato. Una superata (stale) resta qui fino al suo
// esito, che si scarta, ma non conta più: né per l'anello né come apertura in corso
struct FavPending {
    std::wstring path; uint64_t gen; double spin; std::shared_ptr<LONG> stale;
    double end = -1; // >= 0: esito arrivato, l'anello finisce il giro fino a qui
    // Partita durante "Ricollega…", che poi è riuscito: il suo GetFileAttributes può essere partito
    // prima della connessione, e un errore di rete all'esito non vale (onFavOpen riprova)
    bool reconnected = false;
};
static thread_local std::vector<FavPending>* t_favPending = nullptr;
#define g_favPending ZF_WIN(t_favPending, "g_favPending") // della finestra (base.h; winStateNew)
// "Ricollega…" su un preferito-file in corso (sideReconnect → onNetDone): i file che intanto un clic
// ha già aperto (esito senza errore, anche se la voce non è più in g_favPending). L'esito di
// Ricollega non li riapre: sarebbe la seconda volta
static thread_local bool g_favReconnectFile = false;
static thread_local std::vector<std::wstring>* t_favOpenedInReconnect = nullptr;
#define g_favOpenedInReconnect ZF_WIN(t_favOpenedInReconnect, "g_favOpenedInReconnect") // della finestra (base.h; winStateNew)

static void favOpenRun(std::unique_ptr<FavOpen> o) {
    sideNoDiskBox();
    DWORD a = GetFileAttributesW(longPath(o->path).c_str());
    if (a == INVALID_FILE_ATTRIBUTES) o->err = GetLastError();
    else if (a & FILE_ATTRIBUTE_DIRECTORY) o->dir = true;
    else if (!InterlockedCompareExchange(o->stale.get(), 0, 0)) o->shellErr = shellOpenNow(o->path.c_str());
    o->ms = nowMs() - o->t0;
    HWND h = o->hwnd;
    workPost<WM_APP_FAVOPEN>(h, o.release());
}

static bool favPendingLive(const FavPending& f) { return f.end < 0 && !InterlockedCompareExchange(f.stale.get(), 0, 0); }

// Il giro finale di un anello è finito: la voce non serve più
static void favPendingPrune() {
    double now = nowMs();
    g_favPending.erase(std::remove_if(g_favPending.begin(), g_favPending.end(),
                                      [&](const FavPending& f) { return f.end >= 0 && now >= f.end; }), g_favPending.end());
}

// Timer 21: un frame quando il prossimo anello deve comparire (il più vicino tra le aperture in
// corso), così ogni file ha il suo LOADING_AFTER anche con più clic di fila. Anche da WM_TIMER
static void favSpinTimer() {
    double now = nowMs(), next = -1;
    for (const FavPending& f : g_favPending)
        if (favPendingLive(f) && f.spin > now && (next < 0 || f.spin < next)) next = f.spin;
    if (next >= 0) SetTimer(A.hwnd, 21, (UINT)std::max(1.0, ceil(next - now)), nullptr);
}
static bool favOpenLive(const std::wstring& path) {
    for (const FavPending& f : g_favPending) if (favPendingLive(f) && samePath(f.path, path)) return true;
    return false;
}

// Le aperture in corso del file diventano superate: non chiamano la shell e il loro esito si scarta.
// Da "Ricollega…" già al clic, non all'esito: la rete torna proprio con la ricollegatura, e l'attesa
// dell'apertura vecchia finirebbe prima che la nuova parta, aprendo il file due volte
static void favOpenSupersede(const std::wstring& path) {
    for (const FavPending& f : g_favPending)
        if (samePath(f.path, path)) InterlockedExchange(f.stale.get(), 1);
}

// again: chiesta di nuovo da un esito (Ricollega… riuscito): parte anche se un clic sullo stesso file
// aspetta ancora la rete, e quella apertura diventa superata: non apre il file e il suo esito si scarta
// prev: il tentativo che questa riprova (onFavOpen), di cui tiene il clic: scheda e cartella di
// allora (stillAt) e l'ora per F12
static void favOpenStart(const std::wstring& path, bool again = false, const FavOpen* prev = nullptr) {
    for (const FavPending& f : g_favPending)
        if (samePath(f.path, path) && favPendingLive(f) && !again) return; // già in corso: un'apertura sola
    std::unique_ptr<FavOpen> o(new FavOpen{ A.hwnd, path, workGen() });
    o->t0 = prev ? prev->t0 : nowMs();
    if (prev) { o->tab = prev->tab; o->from = prev->from; o->fromLoading = prev->fromLoading; }
    else hereNow(o->tab, o->from, o->fromLoading);
    // Prima di workStart: il thread può finire e liberare o prima che si torni qui
    uint64_t gen = o->gen;
    std::shared_ptr<LONG> stale = o->stale;
    if (!workStart<favOpenRun>(o)) { notice(L"Impossibile aprire " + path, false); return; }
    favOpenSupersede(path); // quelle di prima (again): la nuova non è ancora in g_favPending
    favPendingPrune();
    // L'anello che si vede già (dopo Ricollega, o il giro finale dell'apertura di prima) continua:
    // senza, sparirebbe per LOADING_AFTER e tornerebbe, un lampo. La voce finita lascia il posto
    double now = nowMs();
    bool shown = again;
    for (size_t i = g_favPending.size(); i-- > 0;)
        if (g_favPending[i].end >= 0 && samePath(g_favPending[i].path, path)) { shown = true; g_favPending.erase(g_favPending.begin() + i); }
    g_favPending.push_back({ path, gen, shown ? now : now + ui::LOADING_AFTER, std::move(stale) });
    if (!shown) favSpinTimer();
    A.dirty = true;
}

// La voce si sta aprendo da più di LOADING_AFTER, o ha appena finito e l'anello completa il giro
// (end; solo con le animazioni, che chiedono i frame fino lì): l'anello nella colonna del glifo
static bool favOpening(const SideItem& it) {
    if (it.drive || it.place) return false;
    double now = nowMs();
    for (const FavPending& f : g_favPending)
        if (samePath(f.path, it.path) && (favPendingLive(f) ? now >= f.spin : A.animations && now < f.end)) return true;
    return false;
}

static void onFavOpen(FavOpen* o) {
    // Superata: una più recente sullo stesso file è partita dopo (e dice lei, anche se ha già finito).
    // Altrimenti, se l'anello si è visto, almeno un giro; senza animazioni (o senza anello) l'esito subito
    bool stale = InterlockedCompareExchange(o->stale.get(), 0, 0) != 0, reconnected = false;
    double now = nowMs();
    for (size_t i = 0; i < g_favPending.size(); i++) {
        FavPending& f = g_favPending[i];
        if (f.gen != o->gen) continue;
        reconnected = f.reconnected;
        if (!stale && A.animations && now >= f.spin && f.spin + ui::SPIN_PERIOD > now) f.end = f.spin + ui::SPIN_PERIOD;
        else g_favPending.erase(g_favPending.begin() + i);
        break;
    }
    favPendingPrune();
    if (stale) { delete o; A.dirty = true; return; }
    // Rete giù per un controllo partito prima della ricollegatura riuscita: un tentativo nuovo, che
    // continua l'anello; se fallisce anche lui, il suo esito lo dice
    if (o->err && reconnected && netDown(o->err)) {
        favOpenStart(o->path, true, o);
        delete o;
        return;
    }
    A.favOpenMs = o->ms;
    A.favOpenErr = o->err ? o->err : o->shellErr;
    if (!o->err && g_favReconnectFile) g_favOpenedInReconnect.push_back(o->path);
    if (o->err) {
        listErrNotice(o->path, o->err, true); // il glifo della voce, se la rete non risponde; altrimenti l'avviso
    } else {
        sideNetResult(o->path, 0); // il file c'è: la sua rete risponde, via il glifo
        if (o->dir) { // era un file, ora è una cartella: si corregge e la si apre
            int i = favIndex(o->path);
            if (i >= 0 && A.favs[i].file) { A.favs[i].file = false; A.favs[i].attr = FILE_ATTRIBUTE_DIRECTORY; favSave(); }
            // Se intanto si è andati altrove si resta lì (DESIGN §7, "Avvisi"), ma la correzione si
            // dice: il clic non ha aperto niente. Non se intanto il preferito è stato tolto: non
            // c'è più niente da cliccare
            if (stillAt(o->tab, o->from, o->fromLoading)) navigate(o->path, 1, L"");
            else if (i >= 0) notice(L"Il preferito " + A.favs[i].label + L" ora è una cartella: si apre con un altro clic", true);
        }
    }
    delete o;
    A.dirty = true;
}

// Apre la voce della barra: la cartella (newTab: in una nuova scheda); un preferito-file con la sua
// app, come il doppio clic nella lista, e in una nuova scheda la cartella che lo contiene, con il
// file selezionato (scelta di Zyruel: "nuova scheda" vuol dire la stessa cosa ovunque)
static void sideOpen(const SideItem& it, bool newTab) {
    if (favPlain(it)) {
        if (newTab) linkReveal(it.path, true);
        else favOpenStart(it.path);
    } else if (newTab) tabNew(it.path, false);
    else navigate(it.path, 1, L"");
}

// Mette la cartella o il file tra i preferiti alla posizione at; se c'è già, la sposta lì.
// Chi chiama salva (favSave) e avvisa: così più cartelle insieme fanno un salvataggio solo.
static void favPut(const std::wstring& path, int at, bool file = false) {
    if (path.empty()) return;
    favConfirmDrop();
    int i = favIndex(path);
    at = std::max(0, std::min(at, (int)A.favs.size()));
    if (i >= 0) {
        SideItem it = std::move(A.favs[i]);
        A.favs.erase(A.favs.begin() + i);
        if (i < at) at--; // la posizione era contata con la voce ancora al suo posto
        A.favs.insert(A.favs.begin() + at, std::move(it));
    } else {
        SideItem it;
        it.path = path;
        it.file = file;
        it.label = folderTitle(path); // il nome localizzato arriva col prossimo caricamento
        A.favs.insert(A.favs.begin() + at, std::move(it));
        sideLoad();
    }
    A.dirty = true;
}

// Ctrl+D: aggiunge la cartella corrente ai preferiti, o la toglie se c'è già; file: è un file
// (dal menu della lista; uno zip lo è sempre, anche aperto come una cartella con Ctrl+D). L'avviso
// concorda: la cartella, il file
static void favToggle(const std::wstring& path, bool file = false) {
    if (path.empty()) return;
    file = file || zipNameEnd(path, path.size());
    int i = favIndex(path);
    if (i >= 0) {
        favConfirmDrop();
        file = A.favs[i].file;
        A.favs.erase(A.favs.begin() + i);
        notice(file ? L"Tolto dai preferiti" : L"Tolta dai preferiti", true);
    } else {
        favPut(path, (int)A.favs.size(), file);
        notice(file ? L"Aggiunto ai preferiti" : L"Aggiunta ai preferiti", true);
    }
    favSave();
    A.dirty = true;
}

static void favMove(int i, int d) {
    int j = i + d;
    if (i < 0 || j < 0 || i >= (int)A.favs.size() || j >= (int)A.favs.size()) return;
    favConfirmDrop();
    std::swap(A.favs[i], A.favs[j]);
    favSave();
    A.dirty = true;
}

// --- disegno e hit test -------------------------------------------------------
// Struttura verticale: [titolo Preferiti] voci… [spazio] Questo PC [˅], unità rientrate…
// "Questo PC" è un nodo dell'albero, come nella navigazione di Explorer: il nome apre Questo PC,
// la freccia a destra apre e chiude il ramo delle unità.

// "Questo PC": indice nf in sideHit (le unità seguono)
static const SideItem& sidePc() {
    static SideItem pc = [] { SideItem it; it.label = L"Questo PC"; return it; }();
    return pc;
}

// La geometria è del motore (sidebarContentY, sidebarSectionH, UI.sidebar.itemH, sidebarChevronX):
// qui solo quella del contenuto di [z]f.
// Preferiti aperti: le voci, o una riga per il suggerimento se non ce ne sono
static float sideFavH() {
    if (!A.favOpen) return 0;
    return A.favs.empty() ? A.sidebar.itemH : A.favs.size() * A.sidebar.itemH;
}
static float sideContentH() {
    size_t n = 1 + (A.drvOpen ? A.drives.size() : 0); // Questo PC e le unità
    return sidebarSectionH() + sideFavH() + px(ui::GAP_L) + n * A.sidebar.itemH + px(ui::GAP_M);
}

// Posizioni verticali (schermo): prima voce dei preferiti e "Questo PC" (le unità seguono)
static float sideFavY() { return sidebarContentY() + sidebarSectionH(); }
static float sidePcY() { return sideFavY() + sideFavH() + px(ui::GAP_L); }
// Bordo superiore della voce i (favs, poi Questo PC e drives), come la indicizza sideHit
static float sideItemY(int i) {
    int nf = (int)A.favs.size();
    return i < nf ? sideFavY() + i * A.sidebar.itemH : sidePcY() + (i - nf) * A.sidebar.itemH;
}
// Indice della voce (favs, poi Questo PC e drives); -3 titolo "Preferiti", -2 freccia di Questo PC
// (nella colonna delle frecce dei titoli, sidebarChevronX); -1 niente
static int sideHit(int x, int y) {
    if (!sidebarIn(x, y)) return -1;
    float fy = sideFavY(), py = sidePcY();
    int nf = (int)A.favs.size(), nd = (int)A.drives.size();
    if (y >= fy - sidebarSectionH() && y < fy) return -3;
    if (A.favOpen && y >= fy && y < fy + nf * A.sidebar.itemH) return (int)((y - fy) / A.sidebar.itemH);
    if (y >= py && y < py + A.sidebar.itemH) return x >= sidebarChevronX() - px(ui::GAP_S) ? -2 : nf;
    if (A.drvOpen && y >= py + A.sidebar.itemH && y < py + (nd + 1) * A.sidebar.itemH) return nf + (int)((y - py) / A.sidebar.itemH);
    return -1;
}

// Clic sul titolo dei preferiti o sulla freccia di Questo PC: apre o chiude
static void sideToggleSection(int hit) {
    if (hit == -3) A.favOpen = !A.favOpen;
    else if (hit == -2) A.drvOpen = !A.drvOpen;
    else return;
    sidebarScrollClamp(sideContentH());
    settingsSave();
    A.dirty = true;
}

static const SideItem* sideItem(int i) {
    if (i < 0) return nullptr;
    if (i < (int)A.favs.size()) return &A.favs[i];
    i -= (int)A.favs.size() + 1;
    if (i < 0) return &sidePc();
    return i < (int)A.drives.size() ? &A.drives[i] : nullptr;
}

// --- preferiti col mouse: riordinare e togliere ----------------------------------------
// Un preferito si trascina tra gli altri (solo nella barra: non sposta la cartella vera); per
// questo il clic vale al rilascio, come nella navigazione di Explorer. Sotto il mouse ha a destra
// un cestino, nella colonna delle frecce dei titoli (o alla sua sinistra, se lì c'è il glifo "non
// raggiungibile" o l'anello: favTrashX): il primo clic chiede conferma sul posto
// ("Togli?" in C_ERR), il secondo, sul cestino o sulla domanda, toglie. È la conferma del motore
// (confirm*, core/draw.cpp), con le sue regole: niente dialoghi.

static float favTrashX(int i);
static int favArmed();
static float favTogliW();
static float favTogliRight(int i);

// Cestino del preferito sotto il mouse: indice, o -1. Nella colonna delle frecce fino al bordo; con
// il glifo "non raggiungibile" o l'anello alla sua destra, solo fino a loro (favTrashX, sideOffAt).
// Il glifo arrivato dopo, alla sinistra del cestino (sideGlyphX), resta fuori da GAP_S in giù.
// Armato comprende anche "Togli?" e lo spazio fino al cestino, che confermano come lui (manina,
// tooltip e clic insieme, come "Elimina?" nella tendina dei profili)
static int favTrashAt(int x, int y) {
    int si = sideHit(x, y);
    if (si < 0 || si >= (int)A.favs.size()) return -1;
    float tx = favTrashX(si), chx = sidebarChevronX();
    float left = favArmed() == si ? favTogliRight(si) - favTogliW() : tx - px(ui::GAP_S);
    if (x < left || panelEdgeAt(x, y) == EDGE_SIDE) return -1; // la fascia del bordo allarga la barra
    return tx < chx && x >= chx - px(ui::GAP_XS) ? -1 : si;
}

// Posizione d'inserimento (0…n) più vicina al punto y, tra le voci dei preferiti
static int favGapAt(int y) {
    int at = (int)floorf((y - sideFavY()) / A.sidebar.itemH + 0.5f);
    return std::max(0, std::min((int)A.favs.size(), at));
}

// Linea d'inserimento tra i preferiti: trascinando un preferito o dei file da fuori (drag.cpp)
static void drawFavGap(int at) {
    float ly = sideFavY() + (A.favOpen ? at * A.sidebar.itemH : 0), eh = std::max(1.0f, px(ui::EDGE));
    rrect(px(ui::GAP_S), floorf(ly - eh * 0.5f), A.sidebar.w - 1 - px(ui::GAP_M), eh, eh * 0.5f, C_SEL_EDGE);
}

// Il preferito con il cestino cliccato una volta (la conferma del motore), o -1
static int favArmed() {
    int i = UI.confirm.id - CONFIRM_FAV;
    return UI.confirm.id >= CONFIRM_FAV && UI.confirm.id < CONFIRM_PROFILE && i < (int)A.favs.size() ? i : -1;
}

// L'id della conferma del preferito sotto il mouse (sideHit), o -1 fuori dai preferiti
static int favConfirmId(int si) { return si >= 0 && si < (int)A.favs.size() ? CONFIRM_FAV + si : -1; }

static const wchar_t kFavTogli[] = L"Togli?";

// Una pressione del tasto sinistro nella finestra con una conferma accesa (WM_LBUTTONDOWN), prima di
// ogni altra cosa sotto il mouse: sul cestino o su "Togli?" del preferito armato toglie il preferito
// (true: il clic è finito qui), altrove annulla e il clic prosegue (confirmPress)
static bool favConfirmPress(int x, int y) {
    int si = x < A.sidebar.w ? sideHit(x, y) : -1, armed = favArmed();
    bool onAsk = armed >= 0 && favTrashAt(x, y) == armed; // con "Togli?"
    if (!confirmPress(favConfirmId(si), onAsk, false)) return false;
    A.favTrashHover = -1;
    favToggle(A.favs[armed].path); // salva e avvisa ("Tolta dai preferiti", "Tolto" per un file)
    return true;
}

// Pressione nella barra laterale: true se riguarda un preferito (cestino o voce). Il secondo clic
// sul cestino l'ha già preso favConfirmPress
static bool favMouseDown(int x, int y) {
    int t = favTrashAt(x, y);
    if (t >= 0) { confirmSet(CONFIRM_FAV + t); return true; } // il primo clic chiede conferma
    int si = sideHit(x, y);
    if (si < 0 || si >= (int)A.favs.size()) return false;
    A.favPress = si;
    A.favPressX = x;
    A.favPressY = y;
    A.favDropAt = -1;
    SetCapture(A.hwnd);
    return true;
}

// Oltre la soglia di trascinamento di Windows parte il riordino; true finché il tasto è premuto
static bool favMouseMove(int x, int y) {
    if (A.favPress < 0) return false;
    if (A.favDropAt < 0) {
        if (abs(x - A.favPressX) < GetSystemMetrics(SM_CXDRAG) && abs(y - A.favPressY) < GetSystemMetrics(SM_CYDRAG)) return true;
        tipHide();
    }
    int at = favGapAt(y);
    if (at != A.favDropAt) { A.favDropAt = at; A.dirty = true; }
    return true;
}

// Rilascio: trascinato → nuova posizione; altrimenti clic → sideOpen (Ctrl: nuova scheda).
// keep false (Esc, mouse preso da un'altra finestra): non succede niente.
static bool favMouseUp(bool keep, bool ctrl) {
    if (A.favPress < 0) return false;
    int i = A.favPress, at = A.favDropAt;
    A.favPress = A.favDropAt = -1;
    if (GetCapture() == A.hwnd) ReleaseCapture();
    A.dirty = true;
    if (!keep || i >= (int)A.favs.size()) return true;
    SideItem it = A.favs[i];
    if (at >= 0) {
        favPut(it.path, at);
        if (favIndex(it.path) != i) favSave();
    } else sideOpen(it, ctrl);
    return true;
}

// --- voci non raggiungibili ------------------------------------------------------------------
// Un'unità o un percorso di rete che non si apre (server spento, credenziali rifiutate), o un
// preferito lì sopra o su una lettera che non c'è più, lo dice la sua voce: glifo a destra al posto
// dello spazio libero, il motivo nel tooltip. Lo stato arriva dal thread delle voci lente e
// dall'esito di ogni navigazione (sideNetResult): niente letture in più.

static bool sideNetItem(const SideItem& d) { return d.place || (d.drive && d.driveType == DRIVE_REMOTE); }

// Perché la voce non si raggiunge: l'errore di Windows, ERROR_DEV_NOT_EXIST per un preferito su una
// lettera che non c'è (chiavetta tolta), 0 se si raggiunge. Solo voci in memoria: si chiede a ogni frame.
static DWORD sideOff(const SideItem& it) {
    if (it.offErr) return it.offErr;
    if (it.drive || it.place || it.path.empty()) return 0;
    for (const SideItem& d : A.drives) if (d.offErr && sideHolds(d, it.path)) return d.offErr;
    // prima della lettura veloce le unità non si sanno
    if (!A.sideFastDone || it.path.size() < 2 || it.path[1] != L':') return 0;
    for (const SideItem& d : A.drives) if (d.drive && towupper(d.path[0]) == towupper(it.path[0])) return 0;
    return ERROR_DEV_NOT_EXIST;
}

// Stato di rete della voce, saputo all'istante at
static void sideOffSet(SideItem& it, DWORD e, double at) {
    if (it.offErr != e) { it.offErr = e; A.dirty = true; }
    it.offAt = at;
}

// Le due cartelle stanno sulla stessa unità o condivisione (G:, \\server\condivisione). Solo testo.
static bool sameShare(const std::wstring& a, const std::wstring& b) {
    std::wstring va = volumeOf(a), vb = volumeOf(b);
    return !va.empty() && _wcsicmp(va.c_str(), vb.c_str()) == 0;
}

// La riga della voce i (come sideHit) si vede tutta, nella parte della barra scorsa fin lì
static bool sideRowShown(int i) {
    float y = sideItemY(i);
    return y >= A.sidebar.top && y + A.sidebar.itemH <= A.sidebar.bottom;
}

// Esito della lettura della cartella p (err 0: letta). Se la condivisione non si è aperta, le voci
// di rete che contengono p, i preferiti che la contengono e quelli in p diventano non raggiungibili;
// se è letta, la condivisione risponde: tornano a posto le voci che contengono p e i preferiti sulla
// stessa condivisione (G:\foto, aprendo G:). Un altro errore (cartella sparita, accesso negato) non
// dice niente della condivisione e non cambia niente. true se una voce visibile (sezione aperta,
// riga nella parte scorsa) che contiene p spiega l'errore: l'avviso non serve.
static bool sideNetResult(const std::wstring& p, DWORD err) {
    DWORD mark = netBlocked(err) ? err : 0;
    if (!err || mark) {
        double now = nowMs();
        for (SideItem& d : A.drives)
            if (sideNetItem(d) && sideHolds(d, p)) sideOffSet(d, mark, now);
        for (SideItem& f : A.favs)
            if (mark ? samePath(f.path, p) || insidePath(p, f.path) || insidePath(f.path, p) : sameShare(f.path, p))
                sideOffSet(f, mark, now);
    }
    if (!err || A.sidebar.w <= 0) return false;
    // La spiega il glifo che mostra ora proprio questo errore di rete, o quello di una lettera che non
    // c'è più (ogni errore lì viene da quello). Il glifo di prima, con un altro errore, no: "percorso
    // non trovato" su G: si dice anche se G: aveva ancora il glifo
    auto explains = [&](const SideItem& it) { DWORD s = sideOff(it); return s && (mark || s == ERROR_DEV_NOT_EXIST); };
    int nf = (int)A.favs.size();
    if (A.favOpen)
        for (int i = 0; i < nf; i++)
            if ((samePath(A.favs[i].path, p) || insidePath(p, A.favs[i].path)) && explains(A.favs[i]) && sideRowShown(i)) return true;
    if (A.drvOpen)
        for (int i = 0; i < (int)A.drives.size(); i++)
            if (sideHolds(A.drives[i], p) && explains(A.drives[i]) && sideRowShown(nf + 1 + i)) return true;
    return false;
}

// Quanto è entrato il cestino del preferito i (1: tutto; 0: niente, o non è un preferito): segue
// l'hover in dissolvenza, e armato resta; non mentre si riordina
static float favTrashIn(int i) {
    if (i < 0 || i >= (int)A.favs.size() || A.favDropAt >= 0) return 0;
    return favArmed() == i ? 1.0f : hoverAlpha(A.sidebar.fade, i);
}

// La conferma del cestino armato, kFavTogli, accanto al cestino (drawSidebar, sideGlyphX)
static float favTogliW() { return (float)textWidth(kFavTogli, (int)wcslen(kFavTogli)); }

// Il glifo o l'anello occupano la colonna delle frecce del preferito
static bool favGlyphShown(const SideItem& f) { return sideOff(f) || favOpening(f); }

// Il posto deciso per il cestino del preferito i, se il cestino si vede ancora: dopo che è uscito il
// posto scade da solo, e un preferito spostato o tolto non lo lascia a chi prende il suo indice
// (per percorso, non per indice). nullptr: niente posto deciso
static App::FavTrashPin* favTrashPinOf(int i) {
    if (i < 0 || i >= (int)A.favs.size() || favTrashIn(i) <= 0) return nullptr;
    for (auto& p : A.favTrashPins)
        if (!p.path.empty() && samePath(p.path, A.favs[i].path)) return &p;
    return nullptr;
}

// Il mouse entra nel preferito i (sideHoverAt, e un trascinamento da fuori, dropUpdate): il posto
// del cestino si decide ora e resta finché il cestino si vede, anche mentre esce; rientrando a
// cestino ancora visibile (il ritorno rapido di hoverFadeUpdate) si riprende quello di prima
static void favTrashPinAt(int i) {
    if (i < 0 || i >= (int)A.favs.size()) return;
    if (App::FavTrashPin* p = favTrashPinOf(i)) {
        if (p != &A.favTrashPins[0]) std::swap(A.favTrashPins[0], A.favTrashPins[1]);
        return;
    }
    A.favTrashPins[1] = std::move(A.favTrashPins[0]); // il cestino che esce tiene il suo posto
    A.favTrashPins[0] = { A.favs[i].path, favGlyphShown(A.favs[i]) };
}

// Il cestino del preferito i sta a sinistra della colonna delle frecce
static bool favTrashLeft(int i) {
    if (i < 0 || i >= (int)A.favs.size()) return false;
    if (const App::FavTrashPin* p = favTrashPinOf(i)) return p->left;
    return favGlyphShown(A.favs[i]);
}

// Il posto a sinistra della colonna delle frecce, a GAP_M: del cestino o del glifo che gli cede la colonna
static float sideLeftSlotX() { return sidebarChevronX() - ((float)F.lineH + px(ui::GAP_M)); }

// Dove sta il cestino del preferito i: nella colonna delle frecce; se lì c'è il glifo "non
// raggiungibile" (o l'anello di un preferito-file che si apre), che resta fermo, alla sua sinistra.
// Niente si sposta sotto il mouse: il clic arrivato sul glifo mentre il cestino entra apre il menu
// del glifo (DESIGN §7). Il posto si decide all'ingresso del mouse (favTrashPinAt): se glifo o anello
// compaiono dopo (rete lenta, LOADING_AFTER), si mettono loro alla sinistra del cestino
// (sideGlyphX), che sotto il mouse non salta
static float favTrashX(int i) { return favTrashLeft(i) ? sideLeftSlotX() : sidebarChevronX(); }
static float favTogliRight(int i) { return favTrashX(i) - px(ui::GAP_M); }

// Dove stanno il glifo "non raggiungibile" e l'anello della voce i (come sideHit): nella colonna
// delle frecce; in un preferito con il cestino già lì (favTrashPinAt), alla sinistra del cestino, e
// con il cestino armato anche di "Togli?", che resta accanto al cestino che ha cliccato
static float sideGlyphX(int i) {
    if (i < 0 || i >= (int)A.favs.size() || favTrashIn(i) <= 0 || favTrashLeft(i)) return sidebarChevronX();
    float x = sideLeftSlotX();
    if (favArmed() == i) x -= favTogliW() + px(ui::GAP_M);
    return x;
}

// Glifo "non raggiungibile" sotto il mouse (sideGlyphX): indice della voce (come sideHit), o -1
static int sideOffAt(int x, int y) {
    int si = sideHit(x, y);
    if (si < 0 || si == (int)A.favs.size()) return -1; // Questo PC
    const SideItem* it = sideItem(si);
    if (!it || !sideOff(*it)) return -1;
    float gx = sideGlyphX(si), g = px(ui::GAP_XS);
    return x >= gx - g && x < gx + F.lineH + g ? si : -1;
}

// Indice attuale (come sideHit) della voce it, ritrovata per percorso e tipo; -1 se non c'è più.
// Per i menu della barra: tra l'apertura e il clic la barra può essere stata riletta
static int sideFind(const SideItem& it) {
    int nf = (int)A.favs.size();
    if (it.path.empty()) return nf; // Questo PC
    if (!it.drive && !it.place) {
        for (int i = 0; i < nf; i++) if (samePath(A.favs[i].path, it.path)) return i;
        return -1;
    }
    for (int i = 0; i < (int)A.drives.size(); i++) if (sideSame(A.drives[i], it)) return nf + 1 + i;
    return -1;
}

static bool sideReconnecting(const SideItem& it);

static void drawSidebar(double dt) {
    if (A.sidebar.w <= 0) return;
    // Superficie, bordo (acceso mentre si trascina) e dissolvenza dell'hover sono del motore
    SidebarPen pen = sidebarDrawBegin(dt, A.colDrag == EDGE_SIDE);
    std::wstring curPath = A.cur ? A.cur->path : L"\x1";
    // Il fondo del glifo sotto il mouse entra in dissolvenza anche passando dalla voce al glifo
    // (DESIGN §5); quello del cestino già cliccato è pieno, senza bisogno del mouse sopra
    hoverFadeUpdate(A.sideGlyphFade, A.favTrashHover >= 0 ? A.favTrashHover * 2
                                     : A.sideOffHover >= 0 ? A.sideOffHover * 2 + 1 : -1, dt);

    // Una voce con il componente del motore (fondo, pillola, icona, spazio libero, barra d'uso, nome);
    // qui cosa mostra e, nel lambda, ciò che è solo di [z]f: cestino, "Togli?", glifo e anello.
    // indent: rientro sotto il titolo o sotto Questo PC; right: dove finisce lo spazio del testo
    auto item = [&](const SideItem& it, int idx, float indent = 0, float right = 0) {
        SidebarRow r;
        r.id = idx;
        r.indent = indent;
        r.right = right;
        r.current = samePath(it.path, curPath);
        // Unità o percorso di rete che contiene la cartella aperta: la sua voce, o Questo PC se il
        // ramo è chiuso
        if (it.drive || it.place) r.parent = sideHolds(it, curPath);
        else if (it.path.empty() && !A.drvOpen)
            for (const SideItem& d : A.drives) if (sideHolds(d, curPath)) { r.parent = true; break; }
        bool off = sideOff(it) != 0; // non raggiungibile: il glifo al posto dello spazio (che sarebbe vecchio)
        r.icon = it.drive ? iconForKey(it.path, it.path, 0, false, false, slowDriveType(it.driveType))
               : it.path.empty() ? iconForKey(L"<questo-pc>", kThisPc, 0, false, false)
               : it.file         ? iconForFile(it.path, it.attr, off) // come nella lista: del tipo, o sua (.exe, .lnk)
                                 : iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
        // Un preferito nascosto (file o cartella) ha l'icona attenuata, come nella lista
        if (!it.drive && !it.place && it.attr != INVALID_FILE_ATTRIBUTES && (it.attr & FILE_ATTRIBUTE_HIDDEN)) r.iconCol = C_ICON_HIDDEN;
        if (it.total && !off) { // unità e percorsi di rete: spazio libero a destra, barra d'uso sotto
            wchar_t b[32];
            r.rightText.assign(b, (size_t)fmtSize(it.free, b));
            r.used = (float)(1.0 - (double)it.free / (double)it.total);
        }
        // Unità: il nome finisce con " (C:)" (vedi sopra), che resta anche quando il nome non ci sta
        const std::wstring& lb = it.label;
        r.keepTail = it.drive && lb.size() > 5 && lb.compare(lb.size() - 2, 2, L":)") == 0 ? 5 : 0;
        sidebarRow(pen, r, lb, [&](SidebarRowAt& at) {
            float y = at.y, ih = A.sidebar.itemH;
            // Preferito sotto il mouse: cestino nella colonna delle frecce (o alla sinistra del glifo,
            // favTrashX), in dissolvenza con l'hover
            // (non mentre si riordina); cliccato una volta resta, in C_ERR, con "Togli?" accanto
            float ta = favTrashIn(idx), g = px(ui::GAP_XS);
            bool armed = ta > 0 && favArmed() == idx;
            if (ta > 0) {
                bool hot = armed || A.favTrashHover == idx;
                float ga = armed ? ta : ta * hoverAlpha(A.sideGlyphFade, idx * 2);
                float tx = favTrashX(idx);
                if (ga > 0) rrect(tx - g, y + g, (float)F.lineH + g * 2, ih - g * 2, px(ui::R_S), fadeA(C_HOVER_STRONG, ga));
                drawUiIcon(tx, y, (float)F.lineH, ih, IC_DELETE, fadeA(armed ? C_ERR : hot ? C_TEXT : C_DIM, ta));
                at.right = favTogliRight(idx);
            }
            // "Togli?" subito a sinistra del cestino che l'ha chiesto, prima del glifo che gli ha ceduto la
            // colonna (sideGlyphX ne tiene conto)
            if (armed) at.right = confirmDraw(at.right, y + at.textOff, kFavTogli);
            // Non raggiungibile: fermo nella colonna delle frecce; in un preferito il cestino entra alla
            // sua sinistra (favTrashX), o, se il glifo è arrivato a cestino già entrato, il glifo alla
            // sinistra del cestino (sideGlyphX). Si clicca: fondo come il cestino.
            // Un preferito-file che si sta aprendo ha l'anello allo stesso posto, glifo o no: con la rete
            // appena caduta il glifo arriverebbe solo dopo l'attesa
            bool opening = favOpening(it);
            if (off || opening) {
                float gx = sideGlyphX(idx);
                float ga = off ? hoverAlpha(A.sideGlyphFade, idx * 2 + 1) : 0;
                if (ga > 0) rrect(gx - g, y + g, (float)F.lineH + g * 2, ih - g * 2, px(ui::R_S), fadeA(C_HOVER_STRONG, ga));
                if (opening || sideReconnecting(it)) drawSpinner(gx + F.lineH * 0.5f, y + ih * 0.5f, floorf(FI.lineH * ui::SPIN_SIZE), C_DIM);
                else drawUiIcon(gx, y, (float)F.lineH, ih, IC_OFFLINE, C_ERR);
                at.right = std::min(at.right, gx - px(ui::GAP_M));
            }
        });
    };

    sidebarSection(pen, L"Preferiti", A.sidebar.hover == -3, A.favOpen);
    if (A.favOpen) {
        // Rientrati sotto il titolo come le unità sotto Questo PC: un livello dell'albero
        for (int i = 0; i < (int)A.favs.size(); i++) item(A.favs[i], i, px(ui::SIDE_INDENT));
        // Nessun preferito: la scorciatoia da kShortcuts, come nei menu
        if (A.favs.empty()) sidebarNote(pen, std::wstring(shortcutFor(M_FAV_TOGGLE)) + L" aggiunge", px(ui::SIDE_INDENT));
    }
    pen.y += px(ui::GAP_L);
    float pcY = pen.y;
    item(sidePc(), (int)A.favs.size(), 0, sidebarChevronX() - px(ui::GAP_M));
    if (sidebarSeen(pcY, A.sidebar.itemH)) sidebarChevron(pcY, A.sidebar.itemH, A.drvOpen, A.sidebar.hover == -2);
    if (A.drvOpen)
        for (int i = 0; i < (int)A.drives.size(); i++) item(A.drives[i], (int)A.favs.size() + 1 + i, px(ui::SIDE_INDENT));
    // Preferito trascinato: dove andrà (niente linea nei due punti che lo lasciano dov'è)
    if (A.favDropAt >= 0 && A.favDropAt != A.favPress && A.favDropAt != A.favPress + 1) drawFavGap(A.favDropAt);
}

// --- unità di rete: connetti e disconnetti; percorsi di rete: aggiungi -------------------------
// mpr.dll può aspettare la rete: tutto gira su un thread. Il dialogo di Windows "Connetti unità
// di rete" ha la nostra finestra come proprietaria, così resta davanti e la blocca come in Explorer.

enum NetOp { NET_CONNECT, NET_DISCONNECT, NET_PLACE, NET_RECONNECT };
struct NetJob {
    HWND hwnd; NetOp op; std::wstring drive; DWORD err; std::vector<HANDLE> watchers; // i thread degli osservatori da aspettare (un riquadro ciascuno)
    std::wstring remote, open; // ricollega: la condivisione e la voce da aprire dopo
    bool openFile = false;     // …che è un preferito-file: si apre con la sua app (favPlain)
    bool prompt = false;       // ricollega: Windows chiede comunque nome utente e password (erano stati rifiutati)
    uint32_t tab = 0;          // ricollega: scheda e cartella al clic (hereNow): la voce si apre solo
    std::wstring from;         // se si è ancora lì
    std::wstring fromLoading;  // la cartella che si stava aprendo al clic (hereNow)
};
ZF_WORK(WM_APP_NET, NetJob)
static thread_local bool g_netBusy = false; // connetti, disconnetti o ricollega in corso (la procedura dei percorsi di rete no)
// La condivisione che si sta ricollegando: le sue voci hanno l'anello fino a g_netReconnectEnd
// (almeno un giro, DESIGN §5: un rifiuto immediato sarebbe solo un lampo)
static thread_local std::wstring* t_netReconnect = nullptr;
#define g_netReconnect ZF_WIN(t_netReconnect, "g_netReconnect") // della finestra (base.h; winStateNew)
static thread_local double g_netReconnectAt = 0, g_netReconnectEnd = 0;

// "Aggiungi percorso di rete": la procedura è di Windows e gira in un suo processo, che si aspetta
// qui finché la si chiude. Il comando è quello di Explorer, letto da dove lo legge Explorer
// (CommandStore): il punto d'ingresso in shwebsvc.dll non è documentato, così se Windows lo cambia
// lo si segue.
static DWORD netPlaceWizard() {
    static const wchar_t kKey[] =
        L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\CommandStore\\shell\\Windows.AddNetworkLocation\\command";
    wchar_t cmd[2 * MAX_PATH];
    DWORD size = sizeof(cmd);
    // RRF_RT_REG_SZ accetta anche REG_EXPAND_SZ e lo espande (%SystemRoot%)
    LSTATUS r = RegGetValueW(HKEY_LOCAL_MACHINE, kKey, nullptr, RRF_RT_REG_SZ, nullptr, cmd, &size);
    if (r != ERROR_SUCCESS) return (DWORD)r;
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return GetLastError();
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    return NO_ERROR;
}

static void netRun(std::unique_ptr<NetJob> j) {
    HWND h = j->hwnd;
    if (j->op == NET_PLACE) {
        j->err = netPlaceWizard();
        workPost<WM_APP_NET>(h, j.release());
        return;
    }
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // il dialogo usa la shell
    if (j->op == NET_CONNECT) {
        typedef DWORD(WINAPI * PFN_Dialog)(LPCONNECTDLGSTRUCTW);
        auto dlg = (PFN_Dialog)mprProc("WNetConnectionDialog1W");
        NETRESOURCEW nr = {};
        nr.dwType = RESOURCETYPE_DISK;
        CONNECTDLGSTRUCTW c = {};
        c.cbStructure = sizeof(c);
        c.hwndOwner = j->hwnd;
        c.lpConnRes = &nr;
        c.dwFlags = CONNDLG_USE_MRU;
        j->err = dlg ? dlg(&c) : ERROR_PROC_NOT_FOUND;
        // Chiudendosi, il dialogo (di un altro thread) passa il fuoco alla finestra successiva, non
        // a [z]f. L'ultimo clic è stato nostro, quindi Windows ci lascia tornare davanti.
        SetForegroundWindow(j->hwnd);
        if (j->err == NO_ERROR && c.dwDevNum >= 1 && c.dwDevNum <= 26)
            j->drive = std::wstring(1, (wchar_t)(L'A' + c.dwDevNum - 1)) + L":\\";
    } else if (j->op == NET_RECONNECT) {
        // Interattivo: se le credenziali mancano o sono sbagliate Windows le chiede con la sua finestra,
        // che ha la nostra come proprietaria; con prompt le offre anche se ne ha di salvate, per
        // cambiarle (WNetAddConnection3W, documentazione Microsoft)
        typedef DWORD(WINAPI * PFN_Add3)(HWND, LPNETRESOURCEW, LPCWSTR, LPCWSTR, DWORD);
        auto add = (PFN_Add3)mprProc("WNetAddConnection3W");
        NETRESOURCEW nr = {};
        nr.dwType = RESOURCETYPE_DISK;
        nr.lpRemoteName = &j->remote[0];
        DWORD fl = CONNECT_INTERACTIVE | (j->prompt ? CONNECT_PROMPT : 0);
        j->err = ERROR_PROC_NOT_FOUND;
        if (add && !j->drive.empty()) { // un'unità con la lettera: la sua connessione ricordata
            nr.lpLocalName = &j->drive[0];
            j->err = add(j->hwnd, &nr, nullptr, nullptr, fl);
        }
        // Senza lettera, o se Windows la dà per già assegnata: la sola condivisione, che poi la
        // lettera usa
        if (add && (j->drive.empty() || j->err == ERROR_ALREADY_ASSIGNED || j->err == ERROR_DEVICE_ALREADY_REMEMBERED)) {
            nr.lpLocalName = nullptr;
            j->err = add(j->hwnd, &nr, nullptr, nullptr, fl);
        }
        SetForegroundWindow(j->hwnd); // come dopo il dialogo di Connetti: si torna su [z]f
    } else {
        // I watcher delle cartelle che erano aperte sull'unità (una per riquadro) chiudono i loro handle
        // da sé: si aspetta qui, sul thread, che l'abbiano fatto (in pratica pochi millisecondi), poi si disconnette
        // L'attesa è una sola per tutti i riquadri, non una per riquadro in fila
        const ULONGLONG until = GetTickCount64() + ui::NET_WATCH_WAIT;
        for (HANDLE w : j->watchers) {
            ULONGLONG now = GetTickCount64();
            WaitForSingleObject(w, now < until ? (DWORD)(until - now) : 0);
            CloseHandle(w);
        }
        j->watchers.clear();
        typedef DWORD(WINAPI * PFN_Cancel)(LPCWSTR, DWORD, BOOL);
        auto cancel = (PFN_Cancel)mprProc("WNetCancelConnection2W");
        // senza forzare: con file aperti sull'unità Windows rifiuta, e lo si dice
        j->err = cancel ? cancel(j->drive.substr(0, 2).c_str(), CONNECT_UPDATE_PROFILE, FALSE) : ERROR_PROC_NOT_FOUND;
    }
    if (SUCCEEDED(co)) CoUninitialize();
    workPost<WM_APP_NET>(h, j.release());
}

// La procedura dei percorsi di rete è una finestra a sé, come in Explorer: non blocca
// connetti e disconnetti, e se ne possono aprire più d'una.
static void netStart(NetOp op, const std::wstring& drive) {
    if (g_netBusy && op != NET_PLACE) return;
    std::vector<HANDLE> watchers;
    if (op == NET_DISCONNECT) {
        if (drive.size() < 2) return;
        // La cartella aperta è sull'unità: il watcher la tiene aperta e Windows rifiuterebbe.
        // Si va subito su "Questo PC", con l'unità selezionata. In ogni riquadro: ognuno ha il suo
        // osservatore (DESIGN §7)
        std::vector<uint32_t> ids;
        for (const Pane& p : A.panes) ids.push_back(p.id);
        for (uint32_t id : ids) {
            int k = paneIndex(id);
            if (k < 0) continue;
            PaneOn on(k);
            if (A.cur && A.cur->path.size() >= 2 && !_wcsnicmp(A.cur->path.c_str(), drive.c_str(), 2)) {
                HANDLE w = nullptr;
                stopWatch(&w);
                if (w) watchers.push_back(w);
                navigate(L"", 1, drive.substr(0, 2) + L"\\");
            }
        }
    }
    std::unique_ptr<NetJob> j(new NetJob{ A.hwnd, op, drive, 0, std::move(watchers) });
    if (workStart<netRun>(j)) { if (op != NET_PLACE) g_netBusy = true; }
    else for (HANDLE w : j->watchers) CloseHandle(w);
}

// Cosa ricollegare per la voce it: la condivisione (\\server\condivisione) e, per un'unità di rete,
// la lettera ("G:"). Un preferito usa la voce di rete che lo contiene, o la sua condivisione. false
// se non c'è niente da ricollegare (una lettera che non c'è, un'unità di cui non si sa la condivisione).
static bool sideNetTarget(const SideItem& it, std::wstring& remote, std::wstring& local) {
    const SideItem* d = &it;
    if (!it.drive && !it.place)
        for (const SideItem& x : A.drives) if (sideNetItem(x) && sideHolds(x, it.path)) { d = &x; break; }
    local.clear();
    if (d->drive) {
        if (d->driveType != DRIVE_REMOTE) return false;
        remote = d->unc;
        local = d->path.substr(0, 2);
    } else remote = volumeOf(d->path);
    return remote.size() > 2 && remote[0] == L'\\' && remote[1] == L'\\';
}

// Il "togli" della voce: dai preferiti, la connessione di un'unità di rete, il percorso di rete di
// Windows (nel Cestino). In un posto solo per i due menu della voce, il tooltip del glifo e il menu
// di un'unità nella lista di Questo PC. label nullptr: non c'è (Questo PC, un'unità locale). on: si può ora; "Disconnetti" aspetta, come
// "Ricollega…", che finisca un'altra operazione di rete (netStart la rifiuterebbe senza dirlo)
struct SideRemove { const wchar_t* label; int id; bool on; };
static SideRemove sideRemove(const SideItem& it) {
    if (it.place) return { L"Elimina percorso di rete", M_NET_PLACE_DEL, true };
    if (it.drive) return { it.driveType == DRIVE_REMOTE ? L"Disconnetti" : nullptr, M_NET_DISCONNECT, !g_netBusy };
    if (it.path.empty()) return { nullptr, 0, false }; // Questo PC
    return { L"Togli dai preferiti", M_SIDE_REMOVE, true };
}

// La voce si sta ricollegando: al posto del glifo l'anello di un lavoro in corso
static bool sideReconnecting(const SideItem& it) {
    std::wstring r, l;
    return nowMs() < g_netReconnectEnd && sideNetTarget(it, r, l) && samePath(r, g_netReconnect);
}

// "Ricollega…": la condivisione su un thread (può aspettare la rete, o la finestra delle credenziali
// di Windows), poi si apre la voce: una cartella se intanto non si è andati altrove, un file sempre
static void sideReconnect(const SideItem& it) {
    std::wstring remote, local;
    if (g_netBusy || !sideNetTarget(it, remote, local)) return;
    std::unique_ptr<NetJob> j(new NetJob{ A.hwnd, NET_RECONNECT, local, 0 });
    j->remote = remote;
    j->open = it.path;
    j->openFile = favPlain(it);
    hereNow(j->tab, j->from, j->fromLoading);
    DWORD e = sideOff(it);
    j->prompt = e == ERROR_LOGON_FAILURE || e == ERROR_ACCESS_DENIED;
    bool openFile = j->openFile; // j è del thread da qui in poi
    if (!workStart<netRun>(j)) return;
    if (openFile) favOpenSupersede(it.path); // la riapre l'esito, se riesce
    g_favReconnectFile = openFile;
    g_favOpenedInReconnect.clear();
    g_netBusy = true;
    g_netReconnect = remote;
    g_netReconnectAt = nowMs();
    g_netReconnectEnd = 1e300; // finché non torna
    A.dirty = true;
}

static void onNetDone(NetJob* j) {
    double t0 = nowMs();
    NetOp op = j->op;
    if (j->op != NET_PLACE) g_netBusy = false;
    std::wstring d = j->drive.substr(0, std::min<size_t>(2, j->drive.size()));
    if (j->op == NET_RECONNECT) {
        A.netReconnectMs = t0 - g_netReconnectAt; // F12: dal clic, finestra delle credenziali compresa
        A.netReconnectErr = j->err;
        // Almeno un giro d'anello; senza animazioni l'anello è fermo e nessun frame lo toglierebbe
        // allo scadere: l'esito si mostra subito (come l'icona dell'aggiornamento)
        g_netReconnectEnd = A.animations ? std::max(nowMs(), g_netReconnectAt + ui::SPIN_PERIOD) : 0;
        bool openedByClick = false; // un clic sul file durante Ricollega l'ha già aperto
        for (const std::wstring& p : g_favOpenedInReconnect) openedByClick = openedByClick || samePath(p, j->open);
        g_favReconnectFile = false;
        g_favOpenedInReconnect.clear();
        if (j->err == NO_ERROR) {
            // La condivisione risponde: via il glifo subito, non quando la cartella sarà letta
            sideNetResult(j->open, 0);
            sideLoad(); // spazio libero, e le altre voci sulla stessa condivisione
            // Le aperture di preferiti-file in corso dentro la condivisione (anche da Ricollega
            // sull'unità o sul percorso di rete, non sul file): il loro controllo può essere partito
            // prima della connessione, e un errore di rete all'esito non vale (onFavOpen riprova).
            // Dentro: la stessa regola dell'anello (sideReconnecting), che porta G:\… alla sua
            // condivisione anche da un percorso di rete; o lo stesso volume, se il preferito non c'è più
            for (FavPending& f : g_favPending) {
                if (!favPendingLive(f)) continue;
                std::wstring r, l;
                int fi = favIndex(f.path);
                if ((fi >= 0 && sideNetTarget(A.favs[fi], r, l) && samePath(r, j->remote)) ||
                    sameShare(f.path, j->remote) || (!d.empty() && sameShare(f.path, d)))
                    f.reconnected = true;
            }
            // Una cartella si apre solo se la scheda è ancora dov'era al clic: l'esito di un lavoro
            // non porta via da dove si è andati nel frattempo (DESIGN §7, "Avvisi"). Altrimenti lo si dice
            if (j->openFile) {
                // Un file si apre anche se intanto si è andati altrove: un'app non porta via dalla
                // cartella, e il clic di prima sulla voce, superato da Ricollega, non lo apre più.
                // Un clic sulla voce durante la ricollegatura ha un'apertura partita dopo il clic su
                // Ricollega: in corso apre lei (segnata qui sopra), finita l'ha già aperto; una
                // seconda aprirebbe il file due volte
                if (!favOpenLive(j->open) && !openedByClick) favOpenStart(j->open, true);
            } else if (stillAt(j->tab, j->from, j->fromLoading)) navigate(j->open, 1, L"");
            else notice(d.empty() ? L"Condivisione " + j->remote + L" ricollegata" : L"Unità " + d + L" ricollegata", true);
        } else if (j->err != ERROR_CANCELLED) { // annullata nella finestra di Windows: niente da dire
            // Chiesto dall'utente: l'esito si dice anche se la voce mostra già il glifo
            sideNetResult(j->open, j->err);
            notice(std::wstring(errText(j->err)) + L": " + j->remote + L" (codice " + std::to_wstring(j->err) + L")", false);
        }
    } else if (j->op == NET_PLACE) {
        // La procedura non dice se ha creato qualcosa: si rilegge comunque. Il percorso nuovo
        // compare sotto Questo PC (e lo apre Windows, se lo si sceglie nell'ultima pagina).
        if (j->err == NO_ERROR) sideLoad();
        else notice(L"Impossibile aprire la procedura per aggiungere un percorso di rete (codice " + std::to_wstring(j->err) + L")", false);
    } else if (j->op == NET_CONNECT) {
        if (j->err == NO_ERROR) {
            sideLoad();
            if (!j->drive.empty()) navigate(j->drive, 1, L""); // come Explorer: si apre l'unità appena connessa
        } else if (j->err != (DWORD)-1 && j->err != ERROR_CANCELLED) { // -1: dialogo chiuso senza connettere
            notice(L"Impossibile connettere l'unità di rete (codice " + std::to_wstring(j->err) + L")", false);
        }
    } else if (j->err == NO_ERROR || j->err == ERROR_NOT_CONNECTED) {
        notice(L"Unità " + d + L" disconnessa", true);
        sideLoad();
    } else {
        const wchar_t* why = j->err == ERROR_OPEN_FILES || j->err == ERROR_DEVICE_IN_USE ? L"ci sono file aperti"
                           : j->err == ERROR_ACCESS_DENIED ? L"accesso negato" : L"errore";
        notice(L"Impossibile disconnettere " + d + L": " + why + L" (codice " + std::to_wstring(j->err) + L")", false);
    }
    delete j;
    if (op == NET_RECONNECT) A.netDoneMs = nowMs() - t0;
    A.dirty = true;
}

// Proprietà di "Questo PC": Impostazioni › Sistema › Informazioni, come in Explorer. Il verbo
// "properties" sul CLSID non apre niente (provato). Su un thread: sul thread UI costava 222 ms.
static void thisPcProperties() {
    shellOpenStart(L"ms-settings:about");
}
