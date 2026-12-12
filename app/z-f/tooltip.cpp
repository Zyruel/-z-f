// [z]f — tooltip: informazioni su ciò che sta sotto il mouse.
//
// Compaiono dopo 500 ms fermi su un elemento; passando a un elemento vicino subito dopo, in 60 ms
// (come in Windows), solo a finestra attiva. Spariscono a qualsiasi clic, tasto o rotellina e quando
// un'altra app passa davanti. Le informazioni che toccano il
// disco (data di creazione, tipo di file, contenuto di una cartella, dimensioni di un'immagine) le
// legge un thread al momento di mostrare il tooltip; il tooltip le aspetta al massimo 150 ms, così
// compare già completo invece di allargarsi sotto gli occhi.
//
// Lo stato, la chiusura e il disegno sono del motore (core/tooltip.cpp); i campi di [z]f e i tipi in
// tooltip-extra.h.

struct TipReq { HWND hwnd; uint64_t gen; std::wstring path; bool dir; bool drive; };

// --- i richiami del tooltip del motore (core/tooltip.cpp) ---------------------------------------
static void appTipHide() {
    if (T.kind == TIP_ROW) dirSizeAsk(DS_TIP, L""); // il conto della cartella non serve più
    T.preview = false;
}
static bool tipBuild();
// Niente tooltip sopra una rinomina o una barra trascinata
static bool appTipBuild() { return !listsBusy() && tipBuild(); }

// --- lettura delle informazioni (thread) --------------------------------------------------
static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

// Larghezza × altezza dalle prime centinaia di KB di un'immagine (PNG, GIF, BMP, JPEG)
static constexpr size_t kImageHead = 256 * 1024;
static void imageSizeOf(const uint8_t* p, size_t n, int& w, int& h);
static void imageSize(const std::wstring& path, int& w, int& h) {
    HANDLE f = CreateFileW(longPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    std::vector<uint8_t> b(kImageHead);
    DWORD n = 0;
    if (!ReadFile(f, b.data(), (DWORD)b.size(), &n, nullptr)) n = 0;
    CloseHandle(f);
    imageSizeOf(b.data(), n, w, h);
}
static void imageSizeOf(const uint8_t* p, size_t n, int& w, int& h) {
    if (n >= 24 && !memcmp(p, "\x89PNG", 4)) { w = (int)be32(p + 16); h = (int)be32(p + 20); return; }
    if (n >= 10 && !memcmp(p, "GIF8", 4)) { w = p[6] | p[7] << 8; h = p[8] | p[9] << 8; return; }
    if (n >= 26 && p[0] == 'B' && p[1] == 'M') { int32_t ww, hh; memcpy(&ww, p + 18, 4); memcpy(&hh, p + 22, 4); w = ww; h = hh < 0 ? -hh : hh; return; }
    if (n >= 4 && p[0] == 0xFF && p[1] == 0xD8) { // JPEG: si cerca il segmento SOF
        size_t i = 2;
        while (i + 9 < n) {
            if (p[i] != 0xFF) { i++; continue; }
            uint8_t m = p[i + 1];
            if (m == 0xFF) { i++; continue; }
            size_t len = (size_t)p[i + 2] << 8 | p[i + 3];
            if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
                h = p[i + 5] << 8 | p[i + 6];
                w = p[i + 7] << 8 | p[i + 8];
                return;
            }
            if (m == 0xD9 || m == 0xDA) return; // fine o inizio dei dati: niente SOF prima
            i += 2 + len;
        }
    }
}

static bool isImageExt(const wchar_t* ext) {
    static const wchar_t* k[] = { L".png", L".jpg", L".jpeg", L".jfif", L".gif", L".bmp" };
    for (auto e : k) if (!_wcsicmp(ext, e)) return true;
    return false;
}

// Estensione del nome (col punto), o nullptr
static const wchar_t* fileExt(const std::wstring& path) {
    const wchar_t* dot = wcsrchr(path.c_str(), L'.');
    const wchar_t* slash = wcsrchr(path.c_str(), L'\\');
    return dot && (!slash || dot > slash) ? dot : nullptr;
}

// Informazioni che toccano il disco o la shell (data di creazione, tipo, contenuto di una cartella,
// dimensioni di un'immagine). Su un thread: tooltip e anteprima.
static void readInfo(const std::wstring& path, bool dir, bool drive, TipInfo* inf) {
    size_t alen = 0;
    if (!drive && zipInside(path, alen)) { // dentro uno zip: dall'archivio in memoria (zip.cpp)
        inf->zip = true;
        if (!dir) {
            if (const wchar_t* dot = fileExt(path)) {
                SHFILEINFOW sfi = {};
                if (SHGetFileInfoW(dot, FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi), SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES))
                    inf->type = sfi.szTypeName;
                std::string head;
                if (isImageExt(dot) && zipReadMem(path, alen, kImageHead, head, nullptr, nullptr, nullptr) == ZE_OK)
                    imageSizeOf((const uint8_t*)head.data(), head.size(), inf->imgW, inf->imgH);
            }
        } else {
            ZipRef r = zipResolve(path, alen);
            if (r.z && !r.err) { inf->dirs = (int)r.z->nodes[r.node].dirs; inf->files = (int)r.z->nodes[r.node].files; }
        }
        inf->ok = true;
        return;
    }
    WIN32_FILE_ATTRIBUTE_DATA fa = {};
    std::wstring lp = longPath(path);
    bool attrs = !drive && GetFileAttributesExW(lp.c_str(), GetFileExInfoStandard, &fa);
    if (attrs) inf->created = (uint64_t)fa.ftCreationTime.dwHighDateTime << 32 | fa.ftCreationTime.dwLowDateTime;
    if (!dir) {
        if (const wchar_t* dot = fileExt(path)) {
            SHFILEINFOW sfi = {};
            if (SHGetFileInfoW(dot, FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi), SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES))
                inf->type = sfi.szTypeName;
            // Il contenuto solo se il file è davvero sul disco: un file solo online (OneDrive e simili)
            // si scaricherebbe per leggerne l'inizio
            bool local = attrs && !onlineOnly(fa.dwFileAttributes);
            if (isImageExt(dot) && local) imageSize(path, inf->imgW, inf->imgH);
            if (!_wcsicmp(dot, L".lnk") && local) { bool d; linkRead(path, inf->link, d); }
        }
    } else if (!drive) { // contenuto: al massimo 200 ms di lettura
        double t0 = nowMs();
        WIN32_FIND_DATAW fd;
        std::wstring pat = lp + (lp.back() == L'\\' ? L"*" : L"\\*");
        HANDLE h = FindFirstFileExW(pat.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (h != INVALID_HANDLE_VALUE) {
            int d = 0, f = 0;
            do {
                const wchar_t* nm = fd.cFileName;
                if (nm[0] == L'.' && (!nm[1] || (nm[1] == L'.' && !nm[2]))) continue;
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) d++; else f++;
                if (((d + f) & 1023) == 0 && nowMs() - t0 > 200) { inf->more = true; break; }
            } while (FindNextFileW(h, &fd));
            FindClose(h);
            inf->dirs = d; inf->files = f;
        }
    }
    inf->ok = true;
}

static void tipRun(std::unique_ptr<TipReq> r) {
    TipInfo* inf = new TipInfo;
    inf->gen = r->gen;
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // richiesto da SHGetFileInfo
    readInfo(r->path, r->dir, r->drive, inf);
    if (SUCCEEDED(co)) CoUninitialize();
    workPost<WM_APP_INFO>(r->hwnd, inf);
}

// --- contenuto ---------------------------------------------------------------------------
static std::wstring relTime(uint64_t ft) {
    FILETIME nf;
    GetSystemTimeAsFileTime(&nf);
    uint64_t now = (uint64_t)nf.dwHighDateTime << 32 | nf.dwLowDateTime;
    if (ft > now) return L"";
    uint64_t sec = (now - ft) / 10000000ull;
    wchar_t b[48];
    if (sec < 60) return L"adesso";
    if (sec < 3600) { _snwprintf(b, 47, L"%llu min fa", sec / 60); return b; }
    if (sec < 86400) { _snwprintf(b, 47, sec / 3600 == 1 ? L"un'ora fa" : L"%llu ore fa", sec / 3600); return b; }
    uint64_t d = sec / 86400;
    if (d == 1) return L"ieri";
    if (d < 31) { _snwprintf(b, 47, L"%llu giorni fa", d); return b; }
    if (d < 365) { _snwprintf(b, 47, d / 30 == 1 ? L"un mese fa" : L"%llu mesi fa", d / 30); return b; }
    _snwprintf(b, 47, d / 365 == 1 ? L"un anno fa" : L"%llu anni fa", d / 365);
    return b;
}

static std::wstring dateLine(uint64_t ft) {
    wchar_t b[32];
    fmtDate(ft, b);
    std::wstring r = relTime(ft);
    return r.empty() ? std::wstring(b) : std::wstring(b) + L" · " + r;
}

static std::wstring sizeLine(uint64_t bytes) {
    wchar_t b[32];
    fmtSize(bytes, b);
    return bytes < 1024 ? std::wstring(b) : std::wstring(b) + L"  (" + withThousands(bytes) + L" byte)";
}

// Dimensione di una cartella (dirsize.cpp): "12,3 GB  (13.245.123.456 byte) · 1.234 file";
// mentre conta "almeno 1,2 GB…"
static std::wstring dirSizeLine(const DirSize& d, bool computing) {
    if (!computing && d.denied && !d.files) return L"accesso negato";
    wchar_t b[32];
    fmtSize(d.bytes, b);
    std::wstring files = L" \x00B7 " + withThousands(d.files) + L" file";
    if (computing) return L"almeno " + std::wstring(b) + L"\x2026" + files;
    std::wstring t = sizeLine(d.bytes) + files;
    if (d.denied) t += L" \x00B7 alcune cartelle non leggibili";
    return t;
}

static std::wstring attrLine(DWORD a) {
    std::wstring r;
    auto add = [&](const wchar_t* t) { if (!r.empty()) r += L", "; r += t; };
    if (a & FILE_ATTRIBUTE_HIDDEN) add(L"nascosto");
    if (a & FILE_ATTRIBUTE_SYSTEM) add(L"di sistema");
    if (a & FILE_ATTRIBUTE_READONLY) add(L"sola lettura");
    if (a & FILE_ATTRIBUTE_COMPRESSED) add(L"compresso");
    if (a & FILE_ATTRIBUTE_ENCRYPTED) add(L"crittografato");
    if (a & FILE_ATTRIBUTE_REPARSE_POINT) add(L"collegamento (reparse point)");
    if (onlineOnly(a)) add(L"solo online");
    return r;
}

// Unità ("C:\") o percorso di rete (dove porta) di una voce di Questo PC
static const SideItem* driveInfo(const std::wstring& path) {
    for (const SideItem& d : A.drives)
        // Un'unità solo dalla sua radice: un percorso di rete verso C:\…\cartella ha la stessa lettera
        if (d.place ? samePath(d.path, path)
                    : d.drive && path.size() >= 2 && path.size() <= 3 && path[1] == L':' && !_wcsnicmp(d.path.c_str(), path.c_str(), 2)) return &d;
    return nullptr;
}

// Voce della barra laterale non raggiungibile (sideOff): il perché del glifo che ha al posto dello spazio
static void offlineRows(InfoRows& rows, const SideItem& it) {
    DWORD e = sideOff(it);
    if (!e) return;
    std::wstring s = e == ERROR_DEV_NOT_EXIST ? L"scollegato: l'unità " + it.path.substr(0, 2) + L" non c'è"
                   : e == ERROR_BAD_NET_NAME  ? L"non raggiungibile: condivisione non trovata" // il server risponde
                   : netDown(e)               ? L"scollegato: il server non risponde"
                   : e == ERROR_LOGON_FAILURE ? L"non raggiungibile: il server non accetta le credenziali"
                   : e == ERROR_ACCESS_DENIED ? L"non raggiungibile: accesso negato"
                                              : L"non raggiungibile (codice " + std::to_wstring(e) + L")";
    infoRow(rows, L"Stato", s);
}

static void driveRows(InfoRows& rows, const SideItem& d) {
    offlineRows(rows, d);
    infoRow(rows, L"Tipo", d.place ? driveKind(DRIVE_NETPLACE) : d.label.find(L'(') != std::wstring::npos ? driveKind(d.driveType) : L"");
    infoRow(rows, L"Percorso di rete", d.unc);
    infoRow(rows, L"File system", d.fs);
    if (d.total && !d.offErr) { // scollegata: lo spazio della lettura prima non vale più
        wchar_t a[32], b[32], c[64];
        fmtSize(d.total, a);
        infoRow(rows, L"Capacità", a);
        fmtSize(d.total - d.free, b);
        _snwprintf(c, 63, L"%s  (%.0f%%)", b, 100.0 * (double)(d.total - d.free) / (double)d.total);
        c[63] = 0;
        infoRow(rows, L"Usato", c);
        fmtSize(d.free, a);
        infoRow(rows, L"Libero", a);
    }
}

// Contenuto di una cartella: "3 cartelle, 1.204 file"; "più di …" se la lettura si è fermata prima
// del fondo; "vuota". Nel tooltip (l'anteprima mostra i contatori, come la barra di stato).
static std::wstring contentLine(int dirs, int files, bool more) {
    if (!dirs && !files && !more) return L"vuota";
    return std::wstring(more ? L"più di " : L"") + withThousands((uint64_t)dirs) + (dirs == 1 ? L" cartella, " : L" cartelle, ") +
           withThousands((uint64_t)files) + L" file";
}

// Righe di un file o di una cartella; quelle lette dal disco (info) solo se sono arrivate
// path: per la dimensione totale di una cartella (dirsize.cpp), chiesta da chi mostra le righe
static void fileRows(InfoRows& rows, const std::wstring& path, uint32_t attr, uint64_t size, uint64_t mtime, const TipInfo& info) {
    bool dir = (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    infoRow(rows, L"Tipo", dir ? L"Cartella" : (info.ok ? info.type : L""));
    if (info.ok) infoRow(rows, L"Destinazione", info.link);
    if (!dir || info.zip) infoRow(rows, L"Dimensione", sizeLine(size));
    else if (!(attr & FILE_ATTRIBUTE_REPARSE_POINT)) {
        DirSize d;
        bool computing = false;
        infoRow(rows, L"Dimensione", dirSizeGet(path, d, computing) ? dirSizeLine(d, computing) : L"conto\x2026");
    }
    if (dir && info.ok && info.dirs >= 0) infoRow(rows, L"Contenuto", contentLine(info.dirs, info.files, info.more));
    if (info.imgW > 0 && info.imgH > 0) infoRow(rows, L"Immagine", std::to_wstring(info.imgW) + L" × " + std::to_wstring(info.imgH) + L" pixel");
    infoRow(rows, L"Modificato", dateLine(mtime));
    if (info.ok && info.created) infoRow(rows, L"Creato", dateLine(info.created));
    infoRow(rows, L"Attributi", attrLine(attr));
}

// Ritorna false se l'elemento non esiste più (la vista è cambiata)
static bool tipBuild() {
    T.title.clear();
    T.rows.clear();
    // Nello scope dell'anteprima (dentro uno già aperto pvPane() è nullptr e g_inPane è vero)
    PaneScope ps(T.preview ? pvPane() : nullptr);
    if (T.preview && !ps.p && !g_inPane) return false; // l'anteprima non mostra più quella cartella
    switch (T.kind) {
    case TIP_ROW: {
        if (T.owner != (const void*)A.cur || !A.cur || T.index < 0 || T.index >= (int)A.cur->e.size()) return false;
        const Entry& e = A.cur->e[T.index];
        T.title.assign(A.cur->name(e), e.nameLen);
        if (A.cur->isDrives) {
            std::wstring p(A.cur->name(e), e.nameLen);
            if (const SideItem* d = driveInfo(p)) { T.title = d->label; driveRows(T.rows, *d); }
            break;
        }
        fileRows(T.rows, joinPath(A.cur->path, A.cur->name(e)), e.attr, e.size, e.mtime, T.info);
        if (isSel((uint32_t)T.index)) {
            uint64_t bytes = 0;
            int k = selCount(&bytes);
            if (k > 1) {
                wchar_t b[32];
                fmtSize(bytes, b);
                tipRow(L"Selezione", std::to_wstring(k) + L" elementi" + (bytes ? L" · " + std::wstring(b) : L""));
            }
        }
        break;
    }
    case TIP_LINK: {
        if (T.owner != (const void*)A.cur || !A.cur || T.index < 0) return false;
        const LinkTarget* t = linkOf(A.cur, (uint32_t)T.index);
        if (!t) return false;
        T.title = t->path;
        // In Questo PC la destinazione è la condivisione stessa: si apre lei, non la cartella che la contiene
        tipRow(L"", A.cur->isDrives ? L"Clic: apri \x00B7 clic centrale: nuova scheda" : L"Clic: apri percorso file \x00B7 clic centrale: nuova scheda");
        break;
    }
    case TIP_SIDE: {
        const SideItem* it = sideItem(T.index);
        if (!it) return false;
        T.title = it->label;
        bool off = sideOff(*it) != 0; // un clic ci riprova: la rete può essere tornata
        if (it->drive || it->place) {
            driveRows(T.rows, *it);
            if (off) tipRow(L"", L"Clic: riprova");
        } else {
            offlineRows(T.rows, *it);
            tipRow(L"Percorso", it->path);
            if (favPlain(*it)) // un file: il clic lo apre, la nuova scheda è della sua cartella
                tipRow(L"", off ? L"Clic: riprova \x00B7 clic centrale: la sua cartella in nuova scheda"
                                : L"Clic: apri \x00B7 clic centrale: la sua cartella in nuova scheda");
            else tipRow(L"", off ? L"Clic: riprova \x00B7 clic centrale: nuova scheda" : L"Clic centrale: nuova scheda");
        }
        break;
    }
    case TIP_TAB: {
        if (T.index < 0 || T.index >= (int)A.tabs.size()) return false;
        std::wstring p;
        if (T.index == A.tab) p = A.cur ? A.cur->path : A.loadPath;
        else p = A.tabs[T.index].pending ? A.tabs[T.index].pendingPath : (A.tabs[T.index].cur ? A.tabs[T.index].cur->path : L"");
        T.title = p.empty() ? L"Questo PC" : p;
        if (T.index < 8) tipRow(L"Scorciatoia", L"Ctrl+" + std::to_wstring(T.index + 1));
        tipRow(L"", L"Clic centrale: chiude");
        tipRow(L"", L"Trascina: riordina, altro riquadro, dividi, finestra nuova");
        break;
    }
    case TIP_TABPLUS:  T.title = L"Nuova scheda"; tipRow(L"Scorciatoia", shortcutsOf(M_TAB_NEW)); break;
    case TIP_TABCLOSE: T.title = L"Chiudi scheda"; tipRow(L"Scorciatoia", shortcutsOf(M_TAB_CLOSE)); break;
    case TIP_FAVDEL: T.title = L"Togli dai preferiti"; tipRow(L"", L"Clic, poi un altro clic per confermare"); break;
    case TIP_SIDEOFF: { // come il menu che apre: senza condivisione da ricollegare c'è solo "togli"
        const SideItem* it = sideItem(T.index);
        if (!it || !sideOff(*it)) return false;
        std::wstring remote, local;
        const wchar_t* rl = sideRemove(*it).label;
        T.title = sideNetTarget(*it, remote, local) ? L"Ricollega o togli" : rl ? rl : L"";
        offlineRows(T.rows, *it);
        tipRow(L"", L"Clic: scegli");
        break;
    }
    case TIP_TABLE_SORT: // il menu delle colonne, in ogni vista, ha i gruppi con una cartella (menuOpenHeader)
        return tableTipSort(kCols, A, T.index, A.cur ? TIP_MENU_GROUPS : TIP_MENU_COLS);
    case TIP_GROUP: { // intestazione di un gruppo: chiude o apre
        if (T.index < 0 || T.index >= (int)A.groups.size() || T.owner != (const void*)A.cur) return false;
        const Group& g = A.groups[T.index];
        T.title = colValueLabel(A.groupCol, g.v);
        tipRow(L"Voci", withThousands((uint64_t)g.total));
        tipRow(L"", g.closed ? L"Clic: apri il gruppo" : L"Clic: chiudi il gruppo");
        T.group = g; // ciò che mostra, per tipGroupFollow
        T.groupCol = A.groupCol;
        break;
    }
    case TIP_NODE: // quadratino di un nodo del JSON o dell'XML: chiude o apre
        if (!previewNodeTip(T.index, T.owner)) return false;
        break;
    case TIP_TABLE_COLFILTER: // imbuto del filtro di una colonna
        return colFilterable(T.index) && tableTipColFilter(kCols, A, FileRows(A.cur), T.index, shortcutsOf(M_FILTER_CLEAR));
    case TIP_PATH: {
        int id = T.index;
        if (id == CRUMB_ELL) { T.title = L"Livelli superiori"; break; }
        if (id >= 0 && id / 2 < (int)CB.segs.size()) {
            const Crumb& c = CB.segs[id / 2];
            if (id & 1) { T.title = c.path.empty() ? L"Unità" : L"Sottocartelle di " + c.label; break; }
            T.title = c.path.empty() ? L"Questo PC" : c.path;
            if (id / 2 + 1 < (int)CB.segs.size()) tipRow(L"", L"Clic: apri · clic centrale: nuova scheda");
            break;
        }
        T.title = A.cur && !A.cur->path.empty() ? A.cur->path : L"Questo PC";
        tipRow(L"Modifica", shortcutsOf(M_EDIT_PATH));
        if (filtering()) tipRow(L"Togli il filtro", shortcutsOf(M_FILTER_CLEAR));
        break;
    }
    case TIP_GOTO:
        if (!gotoTipBuild(T.index)) return false;
        break;
    case TIP_OPTIONS:
        if (!optionsTipBuild(T.index)) return false;
        break;
    case TIP_DRIVES:
        T.title = (T.index == -3 ? A.favOpen : A.drvOpen) ? L"Comprimi" : L"Espandi";
        tipRow(L"", T.index == -3 ? L"Preferiti" : L"Unità di Questo PC");
        break;
    case TIP_CHROME:
        switch (T.index) {
        case CH_OPTIONS:
            T.title = L"Opzioni";
            tipRow(L"Scorciatoia", shortcutsOf(M_OPTIONS));
            if (updBadge()) tipRow(L"", updMenuLabel()); // il pallino: cosa c'è da fare nelle opzioni
            break;
        case CH_SIDEBAR: T.title = A.sidebar.visible ? L"Nascondi la barra laterale" : L"Mostra la barra laterale"; tipRow(L"Scorciatoia", shortcutsOf(M_SIDEBAR)); break;
        case CH_BACK:
            T.title = L"Indietro";
            if (!A.back.empty()) tipRow(L"Va a", A.back.back().path.empty() ? L"Questo PC" : A.back.back().path);
            tipRow(L"Scorciatoia", shortcutsOf(M_BACK));
            break;
        case CH_FWD:
            T.title = L"Avanti";
            if (!A.fwd.empty()) tipRow(L"Va a", A.fwd.back().path.empty() ? L"Questo PC" : A.fwd.back().path);
            tipRow(L"Scorciatoia", shortcutsOf(M_FWD));
            break;
        case CH_UP:      T.title = L"Cartella superiore"; tipRow(L"Scorciatoia", shortcutsOf(M_UP)); break;
        case CH_STAR:
            T.title = A.cur && favIndex(A.cur->path) >= 0 ? L"Togli dai preferiti" : L"Aggiungi ai preferiti";
            tipRow(L"Scorciatoia", shortcutFor(M_FAV_TOGGLE));
            break;
        case CH_PREVIEW:
            T.title = A.prevOpen ? L"Nascondi l'anteprima" : L"Mostra l'anteprima";
            tipRow(L"Scorciatoia", shortcutFor(M_PREVIEW));
            tipRow(L"Posizione", A.prevBottom ? L"in basso" : L"a destra");
            if (A.prevOpen && !A.prevW) tipRow(L"", previewNoRoom());
            break;
        case CH_PREVIEW_POS:
            T.title = L"Posizione dell'anteprima";
            tipRow(L"Adesso", A.prevBottom ? L"in basso" : L"a destra");
            tipRow(L"", L"Clic per scegliere: a destra o in basso");
            tipRow(L"Scorciatoia", shortcutFor(M_PREVIEW_SWAP));
            break;
        case CH_PROFILE: // il nome intero: sul pulsante può essere troncato
            T.title = L"Profili";
            if (!A.profile.empty()) tipRow(L"In uso", A.profile);
            tipRow(L"", L"Le finestre aperte, con schede e anteprima, salvate con un nome");
            tipRow(L"Aprire un profilo", A.profileNewWindow ? L"in una finestra nuova" : L"al posto delle schede");
            tipRow(L"Sulla voce", L"salva (aggiorna) \x00B7 elimina (due clic, o Canc due volte)"); // i glifi non hanno un tooltip loro: sono in un menu
            tipRow(L"Scorciatoia", shortcutsOf(M_PROFILE_MENU));
            break;
        default: return false;
        }
        break;
    case TIP_VIEW:
        if (T.index == 1) { // quella dell'anteprima: una per tutte le cartelle che mostra
            T.title = std::wstring(L"Vista dell'anteprima: ") + viewName(A.prevZoom);
            tipRow(L"", L"Clic per scegliere la vista delle cartelle nell'anteprima");
            tipRow(L"Zoom", L"Ctrl+rotellina sull'anteprima, o la rotellina qui");
            break;
        }
        T.title = std::wstring(L"Vista: ") + viewName(A.zoom);
        tipRow(L"", L"Clic per scegliere la vista");
        tipRow(L"Zoom", L"Ctrl+rotellina sulla lista, o la rotellina qui");
        break;
    case TIP_TABLE_FILTER:
        if (g_inPane) { // nel suo PaneScope (tipBuild)
            InfoRows keys;
            infoRow(keys, L"Tastiera qui", shortcutsOf(M_PANE_KEYS));
            tableTipFilter(A, L"Con la tastiera nell'anteprima scrivi per filtrare i nomi", shortcutsOf(M_FILTER_CLEAR), &keys);
        } else tableTipFilter(A, L"Scrivi in qualsiasi punto della lista per filtrare i nomi", shortcutsOf(M_FILTER_CLEAR));
        break;
    case TIP_STATS:
        T.title = L"Tempi misurati";
        tipRow(L"lettura", L"elenco dei file dal disco");
        tipRow(L"chiavi", L"preparazione dell'ordinamento naturale");
        tipRow(L"ordinamento", L"ordinamento della lista");
        tipRow(L"filtro", L"ultimo filtro applicato");
        tipRow(L"frame", L"preparazione dell'ultimo frame (CPU)");
        tipRow(L"avvio", L"dalla creazione del processo al contenuto visibile");
        tipRow(L"", L"F12: tutti i dettagli");
        break;
    default: return false;
    }
    return true;
}

// Il mouse è fermo da abbastanza (tipOnTimer del motore): per file e cartelle si chiedono prima le
// informazioni su un thread (true: il tooltip le aspetta, al massimo TIP_INFO_WAIT). Il contenuto lo
// fa appTipBuild, che entra da sé nello scope dell'anteprima
static bool appTipWait() {
    PaneScope ps(T.preview ? pvPane() : nullptr);
    if (T.kind == TIP_ROW && A.cur && !A.cur->isDrives && T.owner == (const void*)A.cur &&
        T.index >= 0 && T.index < (int)A.cur->e.size()) {
        const Entry& e = A.cur->e[T.index];
        T.info = TipInfo();
        std::unique_ptr<TipReq> r(new TipReq{ A.hwnd, T.gen = workGen(), joinPath(A.cur->path, A.cur->name(e)),
                                              (e.attr & FILE_ATTRIBUTE_DIRECTORY) != 0, false });
        if (r->dir && !(e.attr & FILE_ATTRIBUTE_REPARSE_POINT) && !A.cur->zipLen) dirSizeAsk(DS_TIP, r->path); // il totale arriva mentre cresce
        return workStart<tipRun>(r);
    }
    return false;
}

// Dimensioni delle cartelle aggiornate (dirsize.cpp): tooltip e colonna
static thread_local bool g_sizeRefilter = false; // timer 18 armato: la vista si rifiltra coi totali arrivati
static void onDirSize() {
    InterlockedExchange(&WIN_LIVE->dsPosted, 0);
    dirSizeRefill(); // il thread del conto può aspettare il pezzo successivo della coda
    if (T.visible && T.kind == TIP_ROW && !tipBuild()) tipHide(); // voce sparita (ricarica): niente riquadro vuoto
    // Filtro o gruppi per Dimensione: una cartella appena contata può entrare o uscire dalla vista, o
    // cambiare gruppo. Al più una volta ogni DS_REFILTER: i totali arrivano anche a centinaia al
    // secondo (il timer non si riarma finché non scatta: arrivando di continuo, i totali lo
    // rimanderebbero sempre)
    if (viewUsesDirTotals() && A.cur && colNeedsTotals(A.cur) && !g_sizeRefilter) {
        g_sizeRefilter = true;
        SetTimer(A.hwnd, 18, ui::DS_REFILTER, nullptr);
    }
    A.dirty = true;
}

static void onTipInfo(TipInfo* inf) {
    if (inf->gen == T.gen && T.kind == TIP_ROW) {
        T.info = *inf;
        if (T.waiting) tipShow();
        else if (T.visible) { // arrivate dopo: si aggiorna, o si chiude se la voce non c'è più
            if (!tipBuild()) tipHide();
            A.dirty = true;
        }
    }
    delete inf;
}

// Elemento sotto il mouse: (tipo, indice); preview: una voce dell'anteprima di una cartella
static void tipTarget(int x, int y, int& kind, int& index, bool& preview) {
    kind = TIP_NONE; index = -1;
    preview = false;
    if (gotoIsOpen()) { if (gotoTipTarget(x, y, index)) kind = TIP_GOTO; return; } // sopra il resto
    if (optionsIsOpen()) { if (optionsTipTarget(x, y, index)) kind = TIP_OPTIONS; return; } // copre la finestra
    // Pannello F12: il tooltip della voce che sta sotto si disegnerebbe sopra i valori che si leggono
    if (statsAt(x, y)) return;
    bool closeHit, plusHit;
    int t = tabHit(x, y, &closeHit, &plusHit);
    if (plusHit) { kind = TIP_TABPLUS; return; }
    int chId = chromeHit(x, y);
    if (chId != CH_NONE && chId != CH_MIN && chId != CH_MAX && chId != CH_CLOSE) { kind = TIP_CHROME; index = chId; return; }
    if (paneOutside(x, y)) return; // un riquadro non attivo: il tooltip è del riquadro attivo (il clic lo rende attivo)
    if (tableFilterFieldAt(A, x, y)) { kind = TIP_TABLE_FILTER; return; }
    if (ListPane* p = pvPane(); p && tableFilterFieldAt(*p, x, y)) { kind = TIP_TABLE_FILTER; preview = true; return; } // quello dell'anteprima
    if (viewCtlAt(x, y)) { kind = TIP_VIEW; return; }
    if (pvViewAt(x, y)) { kind = TIP_VIEW; index = 1; return; }
    if (A.timesH > 0 && inListFoot(x, y) && y < A.footY - A.statusH) { kind = TIP_STATS; return; }
    if (t >= 0) { kind = closeHit ? TIP_TABCLOSE : TIP_TAB; index = t; return; }
    if (int ft = favTrashAt(x, y); ft >= 0) { kind = TIP_FAVDEL; index = ft; return; }
    if (int so = sideOffAt(x, y); so >= 0) { kind = TIP_SIDEOFF; index = so; return; }
    int si = sideHit(x, y);
    if (si >= 0) { kind = TIP_SIDE; index = si; return; }
    if (si == -2 || si == -3) { kind = TIP_DRIVES; index = si; return; }
    if (onPathBar(x, y)) { kind = TIP_PATH; index = crumbHit(x, y); return; }
    if (int nd = pvNodeHit(x, y); nd >= 0) { kind = TIP_NODE; index = nd; return; }
    if (ListPane* pp = pvPaneAt(x, y)) { // anteprima di una cartella: le sue voci, come quelle della lista
        PaneScope ps(pp);
        int r = itemAt(x, y);
        if (r >= 0) { kind = TIP_ROW; index = (int)A.view[r]; preview = true; }
        return;
    }
    if (x < A.listX || x >= itemsRight()) return;
    // L'intestazione: in Dettagli quella del motore (titoli e imbuti; sul bordo il clic non ordina:
    // niente "Ordina per…"), in Elenco e Icone le etichette di [z]f per ordinare (colAt)
    if (y >= A.bodyY && y < A.listTop) {
        if (A.zoom == ZOOM_DETAILS) tableTipHeadAt(kCols, A, A, A, colHead(), x, y, A.padX, colFltMenu(), kind, index);
        else if (A.colDrag < 0) { kind = TIP_TABLE_SORT; index = colAt(x); }
        return;
    }
    if (int lh = linkHit(x, y); lh >= 0) { kind = TIP_LINK; index = (int)A.view[lh]; return; }
    if (int g = groupHeadAt(x, y); g >= 0) { kind = TIP_GROUP; index = g; return; }
    int r = itemAt(x, y);
    if (r >= 0) { kind = TIP_ROW; index = (int)A.view[r]; }
}

// Un tooltip di gruppo è legato all'indice del gruppo, e i gruppi si rifanno anche col mouse fermo:
// una ricarica (che può riusare l'indirizzo del Listing, quindi T.owner non basta), i totali delle
// cartelle che arrivano coi gruppi per Dimensione, un altro raggruppamento. Se a quell'indice ora
// c'è un altro gruppo si chiude; se è lo stesso con altre voci o chiuso, il testo si rifà. A ogni
// frame, da hoverFollowList. Solo se si vede: uno in arrivo si costruisce coi gruppi di quel momento
static void tipGroupFollow() {
    if (T.kind != TIP_GROUP || !T.visible) return;
    if (T.index < 0 || T.index >= (int)A.groups.size() || A.groupCol != T.groupCol || !tableValueSame(A.groups[T.index].v, T.group.v)) {
        tipHide();
        return;
    }
    const Group& g = A.groups[T.index];
    T.owner = A.cur; // lo stesso gruppo, anche in un Listing nuovo
    if (g.total != T.group.total || g.closed != T.group.closed) {
        if (!tipBuild()) tipHide();
        A.dirty = true;
    }
}

// Il tooltip di una voce è legato alla voce, l'hover alla posizione nella vista: una ricarica col
// mouse fermo (un file nuovo sopra) mette sotto il puntatore un'altra voce, o un Listing nuovo,
// senza cambiare l'hover, e il tooltip resterebbe col nome di prima. Da hoverFollowList, dopo
// l'hover ricalcolato. Se sotto il mouse c'è ancora la stessa voce (per nome) in un Listing nuovo,
// il tooltip la segue, con i dati riletti: in Download durante uno scaricamento le ricariche
// arrivano di continuo, e chiuderlo a ognuna lo farebbe sparire, o non arrivare mai
static bool tipRowStale() {
    if (T.kind != TIP_ROW) return false;
    {
        PaneScope ps(T.preview ? pvPane() : nullptr);
        if (T.preview && !ps.p) return true; // l'anteprima non mostra più una cartella
        if (!A.cur || A.hover < 0 || A.hover >= (int)A.view.size()) return true;
        int ei = (int)A.view[A.hover];
        if (T.owner == (const void*)A.cur && ei == T.index) return false;
        // La stessa voce: stesso nome nella stessa cartella (un'altra cartella con un file omonimo
        // sotto il mouse avrebbe i dati del thread, T.info, dell'altro)
        if (T.rowName != A.cur->lowerName(A.cur->e[ei]) || !samePath(T.rowDir, A.cur->path)) return true;
        T.owner = A.cur;
        T.index = ei;
    }
    if (T.visible) { // fuori dal PaneScope: tipBuild prende il suo
        if (!tipBuild()) return true;
        A.dirty = true;
    }
    return false;
}

// A ogni movimento del mouse: l'elemento sotto il mouse al tooltip del motore (tipAllowed, tipTrack;
// DESIGN comune, "Tooltip"), con l'owner di [z]f: la cartella per voci, collegamenti e gruppi, il file
// mostrato per un nodo dell'anteprima
static void tipMouseMove(int x, int y) {
    if (!tipAllowed()) return; // menu aperto o finestra non attiva: prima degli hit test, che costano
    int kind, index;
    bool preview;
    tipTarget(x, y, kind, index, preview);
    const void* owner = kind == TIP_ROW || kind == TIP_LINK ? (preview ? (const void*)pvPane()->cur : (const void*)A.cur)
                      : kind == TIP_GROUP ? (const void*)A.cur // un gruppo è della cartella
                      : kind == TIP_NODE ? previewNodeOwner() : nullptr; // un nodo, del file mostrato
    if (!tipTrack(x, y, kind, index, owner)) return;
    T.preview = preview;
    T.rowName.clear();
    T.rowDir.clear();
    if (kind == TIP_ROW) { // per ritrovarla dopo una ricarica (tipRowStale)
        PaneScope ps(preview ? pvPane() : nullptr);
        if (A.cur) { T.rowName = A.cur->lowerName(A.cur->e[index]); T.rowDir = A.cur->path; }
    }
}
