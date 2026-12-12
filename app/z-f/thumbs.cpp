// [z]f — vista a griglia: miniature e vista ricordata per cartella (viste.txt).
//
// Da dove vengono le miniature (misure in ARCHITETTURA.md):
//  1. la cache delle miniature di Windows (IThumbnailCache con WTS_INCACHEONLY): 0,3 ms se c'è.
//     L'elemento della shell si crea dalla cartella già aperta (IShellFolder, una volta per thread):
//     dal percorso intero costerebbe 2,3 ms, perché la shell lo risolve livello per livello;
//  2. se non c'è, le immagini con WIC: pvImage dell'anteprima (JPEG ridotti già in decodifica, EXIF);
//  3. video e documenti con la shell (IShellItemImageFactory, SIIGBF_THUMBNAILONLY), che usa i suoi
//     gestori, quasi sempre fuori dal nostro processo: lenta (100–400 ms), quindi su un thread suo;
//  4. altrimenti l'icona grande della shell (pvBigIcon), larga metà del riquadro.
// Le miniature fatte con WIC si chiedono poi alla shell, a riposo e a bassa priorità: così entrano
// nella cache di Windows e la volta dopo costano 0,3 ms (anche in Explorer). I file solo online
// (OneDrive) non si leggono mai, per non scaricarli: per loro solo la cache di Windows.
//
// Thread: uno per la cache di Windows e le icone, metà dei core per WIC, uno per la shell, due per
// le cartelle di rete e le icone delle unità di rete e ottiche (una lettura bloccata lì non ferma le
// cartelle locali). Le code le possiede il
// thread UI e le rifà quando cambiano le voci volute: prima le visibili, poi una schermata nella
// direzione dello scorrimento, poi una dall'altra parte. Una richiesta che nessuno vuole più non
// parte; se la cartella cambia, quelle in corso smettono prima (la generazione del client, guardata
// con workGone come nell'anteprima). WIC e shell si caricano solo alla prima miniatura, sui thread.
//
// Memoria: due atlanti sulla GPU per finestra, uno per le liste e uno per le anteprime di una
// cartella, condivisi da tutti i riquadri, con posti grandi quanto il più grande tra i riquadri in
// Icone (ThAtlas::slotPx): quello delle liste (4096², 64 MB) e quello delle anteprime, di
// almeno 8 × 8 posti e 2048² (16 MB a 100%; a 175% 3584², 49 MB; al massimo 4096). Così una lista con tante
// voci piccole non lascia l'anteprima senza posti, e al 20% i posti della lista sono migliaia invece
// di quelli grandi quanto l'anteprima. Ognuno si crea al
// primo uso e si libera quando nessuna delle sue liste è più in Icone. In RAM le copie dei
// pixel, fino a kThRamMax. Se ne vanno prima quelle usate meno di recente. Il thread UI carica sulla
// GPU al massimo kThUploadMs per frame, il resto al frame dopo. Lo spazio di una voce è fisso: una
// miniatura che arriva non sposta niente, entra con la dissolvenza delle icone.

static const int kThAtlasMax = 4096;              // lato massimo di un atlante (BGRA: 64 MB); quello della lista
static const int kThPreviewPer = 8;               // posti per riga dell'atlante dell'anteprima, almeno: 64 a ogni scala
static const int kThPreviewMin = 2048;            // lato minimo dell'atlante dell'anteprima (16 MB)
static const size_t kThRamMax = (size_t)96 << 20; // copie dei pixel in RAM
static const double kThUploadMs = 0.25;           // caricamenti sulla GPU per frame, al massimo
static const size_t kThMaxEntries = 20000;        // voci ricordate (le vuote si tolgono oltre)
static const size_t kThWarmMax = 1000;            // miniature da far entrare nella cache di Windows
static const int kViewsMax = 500;                 // cartelle ricordate in viste.txt

// GUID scritti qui, come in preview.cpp: le librerie che li definiscono cambiano tra MSVC e MinGW
static const GUID kClsidThumbCache = { 0x50ef4544, 0xac9f, 0x4a8e, { 0xb2, 0x1b, 0x8a, 0x26, 0x18, 0x0d, 0xb1, 0x3f } };
static const GUID kIidThumbCache = { 0xf676c15d, 0x596a, 0x4ce2, { 0x82, 0x34, 0x33, 0x99, 0x6f, 0x44, 0x5d, 0xb1 } };
static const GUID kIidImageFactory = { 0xbcc18b79, 0xba16, 0x442f, { 0x80, 0xc4, 0x8a, 0x59, 0xc3, 0x0c, 0x46, 0x3b } };
static const GUID kIidShellItem = { 0x43826d1e, 0xe718, 0x42ee, { 0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe } };
static const GUID kIidShellFolder = { 0x000214e6, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

enum { TK_NONE, TK_IMAGE, TK_SHELL };              // che miniatura può avere un file
enum { THS_NEW, THS_READY, THS_NONE };                // stato: da fare, pronta, niente (si usa l'icona)
enum : uint8_t { SRC_CACHE, SRC_WIC, SRC_SHELL, SRC_ICON };  // fonte (anche indice delle statistiche in F12)
enum { POOL_FAST, POOL_WIC, POOL_SHELL, POOL_NET, POOL_N };
enum { TR_OK, TR_MISS, TR_FAIL, TR_DROP };         // DROP: superata, non provata

// Tipi che la shell sa rendere in miniatura, se c'è il gestore (video sempre, documenti a volte)
static const wchar_t* const kShellThumbExt[] = { L".mp4", L".m4v", L".mkv", L".avi", L".mov", L".wmv", L".webm",
    L".mpg", L".mpeg", L".3gp", L".mts", L".m2ts", L".flv", L".pdf", L".docx", L".xlsx", L".pptx", L".odt", L".psd",
    L".svg", L".epub", L".3mf", L".stl", L".dng", L".cr2", L".cr3", L".nef", L".arw", nullptr };

struct ThumbEntry {
    uint8_t state = THS_NEW;
    uint8_t src = SRC_CACHE;     // prossima fonte da provare
    uint8_t kind = TK_NONE;
    bool inZip = false;          // dentro uno zip: si comincia da WIC (thRestart)
    bool online = false;         // solo online: niente letture
    bool queued = false;         // in una coda o su un thread
    bool shown = false;          // già vista: tornando sulla GPU non rifà la dissolvenza
    int slot = -1;               // posto nell'atlante
    uint8_t atlas = 0;           // quale: quello della lista che l'ha disegnata per prima (TC_LIST, TC_PREVIEW)
    int w = 0, h = 0;
    double readyAt = 0;          // caricata sulla GPU: inizio della dissolvenza
    uint64_t lastUse = 0;        // frame dell'ultimo disegno
    uint64_t mtime = 0, size = 0;// il file è cambiato: si rifà
    std::vector<uint32_t> px;    // copia in RAM, BGRA non premoltiplicato
};

struct ThumbReq {
    std::wstring key, dir, name; // percorso = joinPath(dir, name) ("C:\" per un'unità, con dir vuota); key: thKey
    uint32_t attr = 0;
    int client = 0;              // chi la vuole: la chiave del suo ThClient (thClientKey)
    int box = 0, src = SRC_CACHE;
    bool icon = false, image = false, local = true;
    bool drive = false;          // un'unità di Questo PC (iconDrive: non un percorso di rete)
    bool slowDrive = false;      // l'unità è di rete o ottica (il tipo letto con la lista, non da A.drives)
    bool inZip = false;          // la voce è dentro uno zip: l'icona si sceglie come la chiave (thIconKeyFor)
    uint64_t gen = 0, sizeGen = 0;
    std::shared_ptr<volatile LONG64> latest; // la generazione più recente del suo client: un thread superato lo vede e smette (thGone)
    HWND hwnd = nullptr;         // la finestra che l'aspetta (thPush): il thread non legge A
    std::shared_ptr<WinLive> live; // la sua parte per i thread: il messaggio in coda, la chiusura
};

struct ThumbRes {
    std::wstring key, dir, name;
    std::shared_ptr<WinLive> live; // la finestra che l'ha chiesta: solo lei la prende (thApply)
    uint32_t attr = 0;
    int client = 0;              // la chiave del ThClient che l'ha chiesta
    bool icon = false, local = true;
    int src = SRC_CACHE, box = 0, outcome = TR_FAIL;
    uint64_t gen = 0, sizeGen = 0;
    std::vector<uint32_t> px;
    int w = 0, h = 0;
    double ms = 0;
};

struct ThumbWarm { std::wstring dir, name; int box; };
struct ThumbPool { std::deque<ThumbReq> q; HANDLE sem = nullptr; int threads = 0; };

// Più liste possono essere in Icone insieme: la lista e l'anteprima di una cartella (preview.cpp) di
// ogni riquadro (DESIGN §7, "Riquadri"). Ognuna è un client, con la sua cartella, il suo
// lato e il suo contatore di generazione (ThClient, chiave thClientKey); gli atlanti sono due per
// finestra (TC_LIST per le liste, TC_PREVIEW per le anteprime), condivisi dai client del loro tipo,
// con posti grandi quanto il più grande tra loro. La mappa è in comune (la stessa miniatura in due
// liste si fa una volta sola), e una voce sta nell'atlante della lista che l'ha disegnata per prima.
// Più finestre (DESIGN §7): code, thread e risultati sono del processo (THS), mappa, atlanti e
// copie in RAM di ogni finestra (TH), perché gli atlanti sono del suo device.
enum { TC_LIST, TC_PREVIEW, TC_N };
static_assert(TC_N == sizeof(Gfx::thumbTex) / sizeof(Gfx::thumbTex[0]), "un atlante per tipo di lista");

// Un thread superato lo vede e smette prima: la richiesta non è più l'ultima del suo client (la
// generazione più recente è condivisa, come Preview::latest; una per client, perché i riquadri sono
// quanti si vuole)
static bool thGone(const ThumbReq& r) {
    return !r.latest || workGone(r.latest.get(), r.gen);
}

struct ThClient {
    int key = 0;                     // thClientKey: il riquadro e se è la lista o l'anteprima
    int atlas = TC_LIST;             // quale atlante disegna
    std::shared_ptr<volatile LONG64> latest = std::shared_ptr<volatile LONG64>(new volatile LONG64(0));
    uint64_t gen = 0;
    const Listing* forList = nullptr;
    uint64_t forListGen = 0;
    std::wstring forPath = L"\x01";  // cartella della prima schermata (una ricarica non la rimisura)
    int box = 0;                     // lato del riquadro (A.thumbPx di questa lista)
    bool active = false, remote = false, needSync = false;
    int first = -1, last = -1, dir = 1;
    float lastScroll = 0;
    double fsStart = 0;
    bool fsDone = true;
};

// Del processo: i thread e le loro code, per tutte le finestre
static struct ThumbShared {
    CRITICAL_SECTION lock;
    volatile LONG started = 0;       // thread partiti (thStart, una volta sola)
    int threads = 0;                 // quanti (F12)
    ThumbPool pool[POOL_N];          // protetto da lock
    std::vector<ThumbRes> results;   // protetto da lock; ognuno con la sua finestra (ThumbRes::live)
    std::deque<ThumbWarm> warm;      // protetto da lock
} THS;

struct ThAtlas {
    int slotPx = 0;                  // lato dei posti: il più grande tra i riquadri delle sue liste
    int per = 0;                     // posti per riga (0: texture non creata)
    int side = 0;                    // lato della texture, in pixel
    std::vector<ThumbEntry*> owner;  // posto → voce
    std::vector<int> freeSlots;
};

// Della finestra (base.h, winStateNew): solo il suo thread UI
struct Thumbs {
    std::unordered_map<std::wstring, ThumbEntry> map;   // miniature, per percorso e lato (thKey)
    std::unordered_map<std::wstring, ThumbEntry> icons; // icone grandi, per tipo e lato
    uint64_t gen = 1, sizeGen = 1;
    std::unordered_map<int, ThClient> c; // un client per lista e per anteprima di ogni riquadro (thClientKey)
    ThAtlas at[TC_N];                // un atlante per tipo di lista (la texture è G.thumbTex[i])
    uint64_t frame = 0;
    size_t ram = 0;
    double frameUpMs = 0;
};
static thread_local Thumbs* t_th = nullptr;
#define TH ZF_WIN(t_th, "TH")

// Chiave di una miniatura o di un'icona grande: lo stesso file ha un'immagine per ogni lato ("|" non
// può stare in un percorso)
static std::wstring thKey(std::wstring k, int box) {
    k += L'|';
    k += std::to_wstring(box);
    return k;
}
static int thIconBox(int box) { return std::max(1, (int)(box * ui::THUMB_ICON)); }

// Il client della lista (preview falso) o dell'anteprima del riquadro di App: il riquadro attivo, o
// un altro dentro il suo PaneOn. Dentro il PaneScope dell'anteprima è l'anteprima (preview vero)
// La chiave dice anche il riquadro (id × 2, più 1 per l'anteprima): thClientKeyPane la rilegge
static int thClientKeyOf(uint32_t paneId, bool preview) { return (int)paneId * 2 + (preview ? 1 : 0); }
static uint32_t thClientKeyPane(int key) { return (uint32_t)key / 2; }
static int thClientKey(bool preview) { return thClientKeyOf(A.panes[(size_t)A.pane].id, preview); }
static ThClient* thClientFind(bool preview) {
    auto it = TH.c.find(thClientKey(preview));
    return it == TH.c.end() ? nullptr : &it->second;
}
static ThClient& thClientGet(bool preview) {
    int k = thClientKey(preview);
    auto it = TH.c.find(k);
    if (it == TH.c.end()) {
        it = TH.c.emplace(k, ThClient()).first;
        it->second.key = k;
        it->second.atlas = preview ? TC_PREVIEW : TC_LIST;
    }
    return it->second;
}

// --- lavoro sui thread ----------------------------------------------------------------------
// Stato di un thread: la cartella aperta nella shell (gli elementi si creano da lì) e la cache
struct ThCtx {
    std::wstring dir = L"\x01";
    IShellFolder* sf = nullptr;
    PIDLIST_ABSOLUTE pidl = nullptr;
    IThumbnailCache* tc = nullptr;
};

static IShellItem* thItem(ThCtx& c, const std::wstring& dir, const std::wstring& name) {
    if (c.dir != dir) {
        if (c.sf) { c.sf->Release(); c.sf = nullptr; }
        if (c.pidl) { CoTaskMemFree(c.pidl); c.pidl = nullptr; }
        c.dir = dir;
        if (SUCCEEDED(SHParseDisplayName(dir.c_str(), nullptr, &c.pidl, 0, nullptr)) && c.pidl &&
            FAILED(SHBindToObject(nullptr, c.pidl, nullptr, kIidShellFolder, (void**)&c.sf)))
            c.sf = nullptr;
    }
    if (!c.sf) return nullptr;
    PIDLIST_RELATIVE child = nullptr;
    if (FAILED(c.sf->ParseDisplayName(nullptr, nullptr, (LPWSTR)name.c_str(), nullptr, &child, nullptr)) || !child) return nullptr;
    IShellItem* it = nullptr;
    if (FAILED(SHCreateItemWithParent(c.pidl, nullptr, (PCUITEMID_CHILD)child, kIidShellItem, (void**)&it))) it = nullptr;
    CoTaskMemFree(child);
    return it;
}

// Pixel di una HBITMAP della shell → BGRA non premoltiplicato. alpha: può avere un'alfa vera
// (premoltiplicata); se è tutta a zero il bitmap è opaco.
static bool thBitmap(HBITMAP hb, bool alpha, std::vector<uint32_t>& px, int& w, int& h) {
    BITMAP bm = {};
    if (!GetObjectW(hb, sizeof(bm), &bm) || bm.bmWidth <= 0 || !bm.bmHeight) return false;
    w = bm.bmWidth;
    h = abs(bm.bmHeight);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h; // dall'alto, qualunque sia il verso del bitmap
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    px.resize((size_t)w * h);
    HDC dc = GetDC(nullptr);
    int got = GetDIBits(dc, hb, 0, (UINT)h, px.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    if (got != h) return false;
    bool any = false;
    if (alpha)
        for (uint32_t p : px) if (p >> 24) { any = true; break; }
    if (any) pvUnpremultiply(px);
    else for (uint32_t& p : px) p |= 0xFF000000u;
    return true;
}

// Mai più grande del riquadro (la cache di Windows può dare la misura sopra)
static void thFit(ThumbRes& o, int box) {
    if (o.w <= box && o.h <= box) return;
    int fw, fh;
    pvFit(o.w, o.h, box, box, fw, fh);
    std::vector<uint32_t> d;
    pvScaleDown(o.px.data(), o.w, o.h, o.w, d, fw, fh);
    o.px.swap(d);
    o.w = fw; o.h = fh;
}

static int thFromCache(ThCtx& c, const ThumbReq& r, ThumbRes& o) {
    if (!c.tc && FAILED(CoCreateInstance(kClsidThumbCache, nullptr, CLSCTX_INPROC_SERVER, kIidThumbCache, (void**)&c.tc))) {
        c.tc = nullptr;
        return TR_MISS;
    }
    IShellItem* it = thItem(c, r.dir, r.name);
    if (!it) return TR_MISS;
    ISharedBitmap* sb = nullptr;
    WTS_CACHEFLAGS cf;
    WTS_THUMBNAILID id;
    HRESULT hr = c.tc->GetThumbnail(it, (UINT)r.box, WTS_INCACHEONLY, &sb, &cf, &id);
    it->Release();
    if (hr != S_OK || !sb) { if (sb) sb->Release(); return TR_MISS; }
    HBITMAP hb = nullptr;
    WTS_ALPHATYPE at = WTSAT_UNKNOWN;
    sb->GetFormat(&at);
    sb->GetSharedBitmap(&hb); // resta della cache: non si cancella
    bool ok = hb && thBitmap(hb, at == WTSAT_ARGB, o.px, o.w, o.h);
    sb->Release();
    if (!ok) return TR_MISS;
    // Più piccola del riquadro (in cache c'è una misura minore): per un'immagine WIC la fa nitida
    if (r.image && o.w < r.box && o.h < r.box) { o.px.clear(); return TR_MISS; }
    thFit(o, r.box);
    return TR_OK;
}

static int thFromWic(const ThumbReq& r, ThumbRes& o) {
    PvReq pr{ nullptr, r.gen, joinPath(r.dir, r.name.c_str()), r.attr, false, ICON_EXT, r.box, r.box, 0, false, r.latest };
    const wchar_t* ext = fileExt(pr.path);
    PvRes pres;
    if (!ext || !pvImage(pr, pres, ext)) return thGone(r) ? TR_DROP : TR_FAIL;
    o.px.swap(pres.px);
    o.w = pres.w;
    o.h = pres.h;
    return TR_OK;
}

// La shell calcola la miniatura (e la mette nella sua cache). out nullptr: solo per la cache
static int thFromShell(ThCtx& c, const std::wstring& dir, const std::wstring& name, int box, ThumbRes* o) {
    IShellItem* it = thItem(c, dir, name);
    if (!it) return TR_FAIL;
    IShellItemImageFactory* f = nullptr;
    HRESULT hr = it->QueryInterface(kIidImageFactory, (void**)&f);
    it->Release();
    if (FAILED(hr) || !f) return TR_FAIL;
    HBITMAP hb = nullptr;
    hr = f->GetImage(SIZE{ box, box }, SIIGBF_THUMBNAILONLY, &hb);
    f->Release();
    bool ok = SUCCEEDED(hr) && hb;
    if (ok && o) {
        ok = thBitmap(hb, true, o->px, o->w, o->h);
        if (ok) thFit(*o, box);
    }
    if (hb) DeleteObject(hb);
    return ok ? TR_OK : TR_FAIL;
}

static int thIconWork(const ThumbReq& r, ThumbRes& o) {
    int src = iconSource(r.name.c_str(), r.attr, r.drive, r.inZip); // come la chiave (thIconKeyFor)
    PvReq pr{ nullptr, 0, joinPath(r.dir, r.name.c_str()), r.attr, r.drive, src, 0, 0, r.box };
    PvRes pres;
    pvBigIcon(pr, pres);
    if (pres.px.empty()) return TR_FAIL;
    o.px.swap(pres.px);
    o.w = pres.w;
    o.h = pres.h;
    return TR_OK;
}

static DWORD WINAPI thThread(void* p) {
    int pool = (int)(INT_PTR)p;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // shell e WIC
    ThCtx ctx;
    HANDLE sem = THS.pool[pool].sem;
    // Sotto la priorità normale: con tutti i core di WIC occupati, interfaccia e compositore passano prima
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    // Un thread STA deve smistare i messaggi (come quello delle icone): la shell può creare
    // finestre nascoste qui, e chi manda loro un messaggio resterebbe bloccato.
    auto pump = []() {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    };
    for (;;) {
        DWORD w = MsgWaitForMultipleObjectsEx(1, &sem, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        pump();
        if (w != WAIT_OBJECT_0) continue;
        for (;;) {
            pump();
            ThumbReq r;
            ThumbWarm wr;
            bool have = false, warm = false;
            EnterCriticalSection(&THS.lock);
            std::deque<ThumbReq>& q = THS.pool[pool].q;
            if (!q.empty()) { r = std::move(q.front()); q.pop_front(); have = true; }
            else if (pool == POOL_SHELL && !THS.warm.empty()) { wr = std::move(THS.warm.front()); THS.warm.pop_front(); warm = true; }
            LeaveCriticalSection(&THS.lock);
            if (warm) { // a riposo: la miniatura entra nella cache di Windows, la volta dopo costa 0,3 ms
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
                thFromShell(ctx, wr.dir, wr.name, wr.box, nullptr);
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
                continue;
            }
            if (!have) break;
            ThumbRes o;
            o.key = r.key; o.icon = r.icon; o.src = r.src; o.box = r.box; o.gen = r.gen; o.sizeGen = r.sizeGen; o.attr = r.attr;
            o.client = r.client;
            o.local = r.local; o.dir = r.dir; o.name = r.name; o.live = r.live;
            double t0 = nowMs();
            if (r.icon) o.outcome = thIconWork(r, o);
            else if (thGone(r)) o.outcome = TR_DROP;
            else if (r.src == SRC_CACHE) o.outcome = thFromCache(ctx, r, o);
            else if (r.src == SRC_WIC) o.outcome = thFromWic(r, o);
            else o.outcome = thFromShell(ctx, r.dir, r.name, r.box, &o);
            o.ms = nowMs() - t0;
            EnterCriticalSection(&THS.lock);
            bool closed = r.live->closed != 0; // nessuno lo prenderebbe più (thumbsWindowClosed)
            if (!closed) THS.results.push_back(std::move(o));
            LeaveCriticalSection(&THS.lock);
            // Un messaggio per lotto e per finestra: lo riarma thApply
            if (!closed) workPostOnce(&r.live->thPosted, r.hwnd, WM_APP_THUMB);
        }
    }
    return 0;
}

// Thread alla prima miniatura, mai all'avvio. WIC: metà dei core fisici (da 2 a 8): misurato,
// la prima schermata di foto da 12 MP passa da 1080 ms con un thread a 294 con 4 e 175 con 8.
// Una volta per processo, dalla prima finestra che apre una griglia (lo statico locale si inizializza
// una volta sola anche con due finestre insieme); ogni finestra ne copia il numero per F12
static void thStartOnce();
static void thStart() {
    static const bool once = (thStartOnce(), true);
    (void)once;
    A.th.threads = THS.threads;
}
static void thStartOnce() {
    InitializeCriticalSection(&THS.lock);
    int cores = 0;
    DWORD len = 0;
    GetLogicalProcessorInformation(nullptr, &len);
    std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> info(len / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION) + 1);
    if (len && GetLogicalProcessorInformation(info.data(), &len))
        for (DWORD i = 0; i < len / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION); i++)
            if (info[i].Relationship == RelationProcessorCore) cores++;
    int counts[POOL_N] = { 1, std::max(2, std::min(8, cores / 2)), 1, 2 };
    for (int p = 0; p < POOL_N; p++) {
        THS.pool[p].sem = CreateSemaphoreW(nullptr, 0, 0x3FFFFFFF, nullptr);
        for (int i = 0; i < counts[p]; i++) {
            HANDLE h = CreateThread(nullptr, 0, thThread, (void*)(INT_PTR)p, 0, nullptr);
            if (h) { CloseHandle(h); THS.pool[p].threads++; THS.threads++; }
        }
    }
    InterlockedExchange(&THS.started, 1);
}
static bool thStarted() { return InterlockedCompareExchange(&THS.started, 0, 0) != 0; }

// --- stato sul thread dell'interfaccia ------------------------------------------------------
// Le funzioni sulle voci ricevono la cartella: la lista principale o l'anteprima (nel suo PaneScope
// è comunque A.cur)
static int thKind(const Listing* l, const Entry& e) {
    if (l->isDrives || (e.attr & FILE_ATTRIBUTE_DIRECTORY)) return TK_NONE;
    const wchar_t* dot = wcsrchr(l->name(e), L'.');
    if (!dot) return TK_NONE;
    if (extIn(dot, kImgExt)) return TK_IMAGE;
    if (l->zipLen) return TK_NONE; // dentro uno zip la shell non vede il file: solo le immagini (WIC dalla memoria)
    if (extIn(dot, kShellThumbExt)) return TK_SHELL;
    return TK_NONE;
}

// La voce si rifà da capo, dalla prima fonte. Dentro uno zip è WIC: la cache di Windows non ha quei
// file e chiederla passerebbe dalla cartella della shell dentro lo zip (zipfldr, lenta).
static void thRestart(ThumbEntry& t) {
    t.state = THS_NEW;
    t.src = t.inZip ? SRC_WIC : SRC_CACHE;
}

static void thSlotFree(ThumbEntry& t) { // il posto nell'atlante torna libero
    if (t.slot < 0) return;
    ThAtlas& a = TH.at[t.atlas];
    a.owner[(size_t)t.slot] = nullptr;
    a.freeSlots.push_back(t.slot);
    t.slot = -1;
}

static void thForget(ThumbEntry& t) { // pixel e posto se ne vanno; la voce si rifà se serve
    thSlotFree(t);
    TH.ram -= t.px.size() * 4;
    std::vector<uint32_t>().swap(t.px);
    thRestart(t);
}

// Miniatura della voce e (creata se manca); se il file è cambiato si rifà, anche quando si è solo
// scaricato (cambiano gli attributi, non data e dimensione): prima aveva l'icona al posto della miniatura
static ThumbEntry& thEntry(const Listing* l, const Entry& e, int box) {
    std::wstring key = thKey(joinPath(l->path, l->name(e)), box);
    auto it = TH.map.find(key);
    if (it == TH.map.end()) {
        it = TH.map.emplace(std::move(key), ThumbEntry()).first;
        ThumbEntry& t = it->second;
        t.kind = (uint8_t)thKind(l, e);
        t.inZip = l->zipLen != 0;
        thRestart(t);
        t.online = onlineOnly(e.attr);
        t.mtime = e.mtime;
        t.size = e.size;
    } else if (it->second.mtime != e.mtime || it->second.size != e.size || it->second.online != onlineOnly(e.attr)) {
        ThumbEntry& t = it->second;
        thForget(t);
        t.shown = false;
        t.online = onlineOnly(e.attr);
        t.mtime = e.mtime;
        t.size = e.size;
    }
    return it->second;
}

// Icona grande della voce, larga icBox (thIconBox): la stessa scelta dell'elenco (iconSource); per
// file i tipi con un'icona propria e le unità ("C:\", con dir vuota), per tipo tutte le altre
static std::wstring thIconKeyFor(const std::wstring& dir, const wchar_t* name, DWORD attr, bool drive, bool inZip, int icBox, bool& perFile) {
    int src = iconSource(name, attr, drive, inZip);
    perFile = src == ICON_REAL;
    if (perFile) return thKey(joinPath(dir, name), icBox);
    if (src == ICON_DIR) return thKey(L"<dir>", icBox);
    const wchar_t* dot = wcsrchr(name, L'.');
    std::wstring k = dot ? dot : L".";
    for (auto& c : k) c = (wchar_t)towlower(c);
    return thKey(k, icBox);
}

static ThumbEntry& thIcon(const Listing* l, const Entry& e, int icBox, std::wstring* keyOut = nullptr, bool* perFile = nullptr) {
    bool pf;
    std::wstring key = thIconKeyFor(l->path, l->name(e), e.attr, iconDrive(l, e), l->zipLen != 0, icBox, pf);
    if (perFile) *perFile = pf;
    if (keyOut) *keyOut = key;
    return TH.icons[key];
}


// --- atlante sulla GPU ----------------------------------------------------------------------
static void thVramCount() { // F12: la memoria video degli atlanti creati
    A.th.vramMB = 0;
    for (int i = 0; i < TC_N; i++)
        if (G.thumbTex[i]) A.th.vramMB += (double)TH.at[i].side * TH.at[i].side * 4 / 1048576.0;
}

static void thAtlasForget(int ai) { // i posti non valgono più (texture rilasciata o device nuovo)
    ThAtlas& a = TH.at[ai];
    for (ThumbEntry* t : a.owner)
        if (t) {
            t->slot = -1;
            if (t->px.empty()) thRestart(*t);
        }
    a.owner.clear();
    a.freeSlots.clear();
    a.per = a.side = 0;
    // Le voci tornate da fare (senza copia in RAM) si richiedono: anche quelle delle altre liste, che
    // possono disegnare una voce di questo atlante (la stessa icona grande)
    for (auto& kv : TH.c) kv.second.first = kv.second.last = -1;
}

static void thAtlasDrop(int ai) {
    thAtlasForget(ai);
    safeRelease(G.thumbSrv[ai]);
    safeRelease(G.thumbTex[ai]);
    thVramCount();
}

static bool thAtlasEnsure(int ai) {
    ThAtlas& a = TH.at[ai];
    if (G.thumbTex[ai]) return true;
    if (!G.dev || a.slotPx <= 0) return false;
    // Quello dell'anteprima ha almeno 64 posti: con un lato fisso di 2048, a 175% (posti da 448 px)
    // sarebbero 16, meno delle voci visibili di un'anteprima larga metà finestra. Almeno 2048: al
    // 20% le voci visibili sono un centinaio, e i posti 1024
    // Condiviso da tutte le anteprime in Icone dei riquadri: alla nascita il lato cresce con quante
    // sono (la radice, perché cresce con la radice dei posti), fino al lato massimo. Non si rifà se
    // ne arrivano altre dopo: si rifà solo se cambia il lato dei posti (thumbsFrame)
    int previews = 0;
    for (const auto& kv : TH.c) if (kv.second.atlas == ai && kv.second.active) previews++;
    const int side = ai == TC_PREVIEW
        ? std::min(kThAtlasMax, std::max(kThPreviewMin, (int)ceilf(kThPreviewPer * (float)a.slotPx * sqrtf((float)std::max(1, previews)))))
        : kThAtlasMax;
    double t0 = nowMs(); // fino a 64 MB sul thread UI (con WARP in RAM): si misura, F12 e registro
    struct Measure {
        double t0;
        ~Measure() {
            A.th.atlasMs = nowMs() - t0;
            if (A.th.atlasMs > ui::LOG_FRAME) hitchLog("atlante miniature lento", 0, A.th.atlasMs);
        }
    } measure{ t0 };
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = td.Height = (UINT)side;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(G.dev->CreateTexture2D(&td, nullptr, &G.thumbTex[ai]))) { G.thumbTex[ai] = nullptr; return false; }
    if (FAILED(G.dev->CreateShaderResourceView(G.thumbTex[ai], nullptr, &G.thumbSrv[ai]))) { safeRelease(G.thumbTex[ai]); return false; }
    a.side = side;
    a.per = std::max(1, side / a.slotPx);
    int n = a.per * a.per;
    a.owner.assign((size_t)n, nullptr);
    a.freeSlots.clear();
    for (int s = n - 1; s >= 0; s--) a.freeSlots.push_back(s);
    thVramCount();
    // Nasce a metà frame (render lega le texture all'inizio): i quad già in coda vanno disegnati con
    // quella di prima, poi si lega la nuova. Senza, le copie in RAM che tornano qui (senza dissolvenza,
    // quindi senza un frame dopo) resterebbero disegnate con la texture vecchia o con nessuna
    flushQuads();
    CtxLock l(G.d); // il contesto è di tutte le finestre (nel frame è già preso: rientra)
    G.ctx->PSSetShaderResources(3 + (UINT)ai, 1, &G.thumbSrv[ai]);
    return true;
}

// Posto libero, o quello della voce usata meno di recente (non disegnata in questo frame)
static int thSlotAlloc(int ai) {
    ThAtlas& a = TH.at[ai];
    if (!a.freeSlots.empty()) { int s = a.freeSlots.back(); a.freeSlots.pop_back(); return s; }
    int best = -1;
    uint64_t bu = UINT64_MAX;
    for (size_t s = 0; s < a.owner.size(); s++) {
        ThumbEntry* t = a.owner[s];
        if (t && t->lastUse < TH.frame && t->lastUse < bu) { bu = t->lastUse; best = (int)s; }
    }
    if (best < 0) return -1;
    ThumbEntry* t = a.owner[(size_t)best];
    t->slot = -1;
    if (t->px.empty()) thRestart(*t);
    a.owner[(size_t)best] = nullptr;
    return best;
}

// Sulla GPU, nell'atlante ai della lista che la disegna, entro il limite del frame (altrimenti al
// frame dopo). Già in quello di un'altra lista (la stessa icona grande in più) resta lì
static bool thUpload(ThumbEntry& t, int ai) {
    if (TH.frameUpMs >= kThUploadMs) { A.animActive = true; return false; }
    ThAtlas& a = TH.at[ai];
    if (t.w <= 0 || t.h <= 0 || t.w > a.slotPx || t.h > a.slotPx || !thAtlasEnsure(ai)) return false;
    int s = thSlotAlloc(ai);
    if (s < 0) return false;
    double t0 = nowMs();
    UINT x = (UINT)((s % a.per) * a.slotPx), y = (UINT)((s / a.per) * a.slotPx);
    D3D11_BOX b = { x, y, 0, x + (UINT)t.w, y + (UINT)t.h, 1 };
    {
        CtxLock l(G.d); // il contesto è di tutte le finestre
        G.ctx->UpdateSubresource(G.thumbTex[ai], 0, &b, t.px.data(), (UINT)t.w * 4, 0);
    }
    t.slot = s;
    t.atlas = (uint8_t)ai;
    a.owner[(size_t)s] = &t;
    t.readyAt = t.shown ? 0 : nowMs();
    t.shown = true;
    TH.frameUpMs += nowMs() - t0;
    return true;
}

// Passaggio WARP → GPU: il device nuovo non ha gli atlanti; le miniature tornano dalle copie in RAM
static void thumbsDeviceChanged() {
    for (int i = 0; i < TC_N; i++) thAtlasForget(i);
    thVramCount();
    A.dirty = true;
}

// --- code -----------------------------------------------------------------------------------
// Il thread UI si riprende le richieste non ancora partite (quelle sui thread arrivano comunque):
// di una lista (la chiave del client, thClientKey), o di tutte (-1), di questa finestra. Quelle delle
// altre liste e delle altre finestre restano in coda. taken: le voci riprese (icona, chiave), per chi deve sapere quali non
// sono state richieste di nuovo
static void thQueuesTakeBack(int client = -1, std::vector<std::pair<bool, std::wstring>>* taken = nullptr) {
    if (!thStarted()) return;
    std::deque<ThumbReq> all[POOL_N]; // la coda intera, quando è tutta da riprendere
    std::vector<ThumbReq> some[POOL_N];
    const WinLive* me = WIN_LIVE.get();
    EnterCriticalSection(&THS.lock);
    auto mine = [&](const ThumbReq& r) { return r.live.get() == me && (client < 0 || r.client == client); };
    for (int p = 0; p < POOL_N; p++) {
        std::deque<ThumbReq>& q = THS.pool[p].q;
        // Il caso comune (una finestra sola, cambio di zoom): tutte le richieste sono da riprendere
        // e basta lo scambio; il controllo è un confronto di puntatori per voce, senza spostare niente.
        // Con richieste di altre finestre (o di altre liste): le nostre in un vector riservato una
        // volta, le altre compattate sul posto. Una deque nuova costava un'allocazione per voce
        // (MSVC): con 3000 + 3000 richieste 0,53 ms sotto il lock, 0,15 così
        // (prove\coda-miniature-misura.cpp)
        size_t n = (size_t)std::count_if(q.begin(), q.end(), mine);
        if (n == 0) continue;
        if (n == q.size()) { all[p].swap(q); continue; }
        some[p].reserve(n);
        size_t w = 0;
        for (size_t i = 0; i < q.size(); i++) {
            if (mine(q[i])) some[p].push_back(std::move(q[i]));
            else { if (w != i) q[w] = std::move(q[i]); w++; }
        }
        q.erase(q.begin() + (ptrdiff_t)w, q.end());
    }
    LeaveCriticalSection(&THS.lock);
    auto back = [&](const ThumbReq& r) {
        auto& m = r.icon ? TH.icons : TH.map;
        auto it = m.find(r.key);
        if (it != m.end()) it->second.queued = false;
        if (taken) taken->emplace_back(r.icon, r.key);
    };
    for (int p = 0; p < POOL_N; p++) {
        for (const ThumbReq& r : all[p]) back(r);
        for (const ThumbReq& r : some[p]) back(r);
    }
}

// La finestra chiude (winStateFree): le sue richieste non partite e i suoi risultati non presi
// lasciano le code del processo (con i pixel che portano); quelli in lavorazione su un thread non ci
// entrano più (WinLive::closed)
static void thumbsWindowClosed() {
    if (!thStarted()) return;
    thQueuesTakeBack();
    WinLive* me = WIN_LIVE.get();
    EnterCriticalSection(&THS.lock);
    me->closed = 1;
    THS.results.erase(std::remove_if(THS.results.begin(), THS.results.end(), [&](const ThumbRes& r) { return r.live.get() == me; }),
                      THS.results.end());
    LeaveCriticalSection(&THS.lock);
}

// Le richieste del riquadro attivo vanno davanti a quelle degli altri riquadri (la coda del riquadro
// attivo prima, DESIGN §7): in cima alla coda, nel loro ordine; le altre in fondo
static void thPush(std::vector<ThumbReq>* add) {
    const std::shared_ptr<WinLive>& live = WIN_LIVE;
    const uint32_t activeId = paneActiveId();
    EnterCriticalSection(&THS.lock);
    for (int p = 0; p < POOL_N; p++) {
        std::deque<ThumbReq>& q = THS.pool[p].q;
        std::vector<ThumbReq> front; // un solo insert in cima: uno a uno sposterebbe tutta la coda degli altri riquadri
        for (ThumbReq& r : add[p]) {
            r.hwnd = A.hwnd;
            r.live = live;
            if (thClientKeyPane(r.client) == activeId) front.push_back(std::move(r));
            else q.push_back(std::move(r));
        }
        if (!front.empty()) q.insert(q.begin(), std::make_move_iterator(front.begin()), std::make_move_iterator(front.end()));
    }
    LeaveCriticalSection(&THS.lock);
    for (int p = 0; p < POOL_N; p++)
        if (!add[p].empty()) ReleaseSemaphore(THS.pool[p].sem, (LONG)add[p].size(), nullptr);
}

// Icone: quelle chieste al file vero (per file, o un'unità) toccano il disco, e su un'unità di rete
// o ottica vanno sui thread della rete; in Questo PC (remote della lista falso) decide il tipo dell'unità,
// quello letto con la lista (un'unità appena connessa può non essere ancora in A.drives).
static int thPoolFor(const ThumbReq& r, bool perFile) {
    auto cl = TH.c.find(r.client);
    bool remote = cl != TH.c.end() && cl->second.remote;
    if (r.icon) return perFile && (r.drive ? r.slowDrive : remote) ? POOL_NET : POOL_FAST;
    return r.src == SRC_SHELL ? POOL_SHELL : remote ? POOL_NET : r.src == SRC_WIC ? POOL_WIC : POOL_FAST;
}

// Una voce ripresa alla lista me e non più voluta da lei può servire a un'altra, che non l'aveva
// chiesta perché era già in coda: solo allora le altre si risincronizzano (sempre, le liste si
// risincronizzerebbero a vicenda a ogni frame). Le chiavi hanno il lato: in comune solo a pari lato
static void thOthersResync(const ThClient& me, const std::vector<std::pair<bool, std::wstring>>& taken) {
    bool dropped = false;
    for (const auto& k : taken) {
        auto& m = k.first ? TH.icons : TH.map;
        auto it = m.find(k.second);
        if (it != m.end() && it->second.state == THS_NEW && !it->second.queued) { dropped = true; break; }
    }
    if (!dropped) return;
    for (auto& kv : TH.c)
        if (kv.first != me.key && kv.second.active && kv.second.box == me.box) kv.second.needSync = true;
    A.animActive = true; // le altre liste richiedono nel prossimo frame: A.dirty no, siamo dentro render() che alla fine lo azzera
}

// La lista c smette di chiedere miniature (non è più in Icone, l'anteprima non mostra più una
// cartella): le sue richieste in coda tornano indietro, e quelle in comune le richiedono le altre
// liste (le icone per tipo, come .pdf, altrimenti restano vuote finché non si scorre)
static void thClientStop(ThClient& c) {
    std::vector<std::pair<bool, std::wstring>> taken;
    thQueuesTakeBack(c.key, &taken);
    thOthersResync(c, taken);
    c.active = false;
    c.first = c.last = -1;
}

// Un riquadro si chiude (paneCloseLast): i suoi client se ne vanno, con le richieste non partite;
// quelle in corso sui thread smettono (la generazione) e i loro risultati non hanno più a chi tornare
static void thPaneClosed(uint32_t paneId) {
    for (int preview = 0; preview < 2; preview++) {
        auto it = TH.c.find(thClientKeyOf(paneId, preview != 0));
        if (it == TH.c.end()) continue;
        thClientStop(it->second);
        InterlockedExchange64(it->second.latest.get(), 0);
        TH.c.erase(it);
    }
}

// Richieste per le voci volute, in ordine: visibili, una schermata avanti nella direzione dello
// scorrimento, una dall'altra parte
// (della lista c, che è quella in A: la principale o l'anteprima nel suo PaneScope)
static void thSync(ThClient& c, int first, int last) {
    const int ci = c.key;
    std::vector<std::pair<bool, std::wstring>> taken;
    thQueuesTakeBack(ci, &taken);
    int n = (int)A.view.size(), span = std::max(1, last - first);
    int a0 = c.dir >= 0 ? last : first - span, a1 = c.dir >= 0 ? last + span : first;
    int b0 = c.dir >= 0 ? first - span : last, b1 = c.dir >= 0 ? first : last + span;
    int ranges[3][2] = { { first, last }, { a0, a1 }, { b0, b1 } };
    std::vector<ThumbReq> add[POOL_N];
    for (auto& rg : ranges)
        for (int vi = std::max(0, rg[0]); vi < std::min(n, rg[1]); vi++) {
            const Entry& e = A.cur->e[A.view[(size_t)vi]];
            std::wstring name(A.cur->name(e), e.nameLen);
            int kind = thKind(A.cur, e);
            if (kind != TK_NONE) {
                ThumbEntry& t = thEntry(A.cur, e, c.box);
                if (t.state == THS_NEW && !t.queued) {
                    ThumbReq r;
                    r.key = thKey(joinPath(A.cur->path, name.c_str()), c.box);
                    r.dir = A.cur->path; r.name = name; r.attr = e.attr; r.box = c.box; r.src = t.src; r.client = ci;
                    r.image = kind == TK_IMAGE; r.local = !c.remote && !A.cur->zipLen; r.gen = c.gen; r.sizeGen = TH.sizeGen; // zip: niente cache di Windows da riempire
                    r.latest = c.latest;
                    t.queued = true;
                    int pool = thPoolFor(r, false);
                    add[pool].push_back(std::move(r));
                }
                if (t.state != THS_NONE) continue;
            }
            std::wstring key;
            bool perFile;
            ThumbEntry& ic = thIcon(A.cur, e, thIconBox(c.box), &key, &perFile);
            if (ic.state == THS_NEW && !ic.queued) {
                ThumbReq r;
                r.key = key; r.dir = A.cur->path; r.name = name; r.attr = e.attr; r.drive = iconDrive(A.cur, e);
                r.slowDrive = r.drive && slowDriveType((UINT)e.size); r.inZip = A.cur->zipLen != 0; r.client = ci;
                r.box = thIconBox(c.box); r.icon = true; r.sizeGen = TH.sizeGen;
                r.latest = c.latest;
                ic.queued = true;
                int pool = thPoolFor(r, perFile);
                add[pool].push_back(std::move(r));
            }
        }
    thPush(add);
    thOthersResync(c, taken);
}

// I risultati di questa finestra, tolti da quelli del processo; quelli delle altre restano. Il
// messaggio si riarma prima di prenderli: un risultato che arriva dopo ne manda un altro
static void thTakeResults(std::vector<ThumbRes>& out) {
    const std::shared_ptr<WinLive>& live = WIN_LIVE;
    InterlockedExchange(&live->thPosted, 0);
    EnterCriticalSection(&THS.lock);
    size_t keep = 0;
    for (size_t i = 0; i < THS.results.size(); i++) {
        if (THS.results[i].live == live) out.push_back(std::move(THS.results[i]));
        else if (keep != i) THS.results[keep++] = std::move(THS.results[i]);
        else keep++;
    }
    THS.results.resize(keep);
    LeaveCriticalSection(&THS.lock);
}

// Risultati arrivati dai thread: pronti, o si prova la fonte successiva, o l'icona. Il passo
// successivo si accoda subito (rifare tutte le code a ogni risultato costava fino a 1 ms per frame).
static void thApply() {
    if (!thStarted()) return;
    std::vector<ThumbRes> res;
    thTakeResults(res);
    if (res.empty()) return;
    std::vector<ThumbWarm> warm;
    std::vector<ThumbReq> add[POOL_N];
    // Passo successivo della stessa voce (la cartella è ancora quella: le voci sono ancora volute)
    auto next = [&](const ThumbRes& r, ThumbEntry& t, bool icon) {
        auto cl = TH.c.find(r.client);
        if (cl == TH.c.end()) return; // il riquadro si è chiuso
        ThClient& c = cl->second;
        // Cartella cambiata, o la stessa a un'altra misura (zoom): la fonte dopo non la vuole nessuno
        // Tutte le liste si risincronizzano: un'altra può volere la stessa voce (stessa chiave),
        // che per lei era in coda e ora non lo è più
        if (r.gen != c.gen || r.box != c.box) { for (auto& k : TH.c) k.second.needSync = true; return; }
        ThumbReq q;
        q.dir = r.dir; q.name = r.name; q.attr = r.attr; q.local = r.local; q.gen = r.gen; q.sizeGen = r.sizeGen;
        q.client = r.client;
        q.latest = c.latest;
        bool perFile = false;
        if (icon) { // la stessa chiave del disegno: i .ico, per esempio, hanno l'icona per file
            q.box = thIconBox(r.box);
            q.key = thIconKeyFor(r.dir, r.name.c_str(), r.attr, false, t.inZip, q.box, perFile);
            ThumbEntry& ic = TH.icons[q.key];
            if (ic.state != THS_NEW || ic.queued) return;
            ic.queued = true;
            q.icon = true;
            q.inZip = t.inZip;
        } else {
            q.key = r.key; q.src = t.src; q.box = r.box; q.image = t.kind == TK_IMAGE;
            t.queued = true;
        }
        int pool = thPoolFor(q, perFile);
        add[pool].push_back(std::move(q));
    };
    for (ThumbRes& r : res) {
        if (r.sizeGen != TH.sizeGen) continue; // chiesto prima che si liberasse tutto (thReset)
        auto& m = r.icon ? TH.icons : TH.map;
        auto it = m.find(r.key);
        if (it == m.end()) continue;
        ThumbEntry& t = it->second;
        t.queued = false;
        if (r.outcome == TR_DROP) { // superata: si richiede se torna voluta, anche da un'altra lista
            for (auto& k : TH.c) k.second.needSync = true; // (stessa chiave: per lei era in coda)
            continue;
        }
        int st = r.icon ? SRC_ICON : r.src;
        A.th.ms[st] += r.ms;
        A.th.n[st]++;
        if (t.state != THS_NEW) continue;
        if (r.outcome == TR_OK) {
            thSlotFree(t);
            TH.ram -= t.px.size() * 4;
            t.px.swap(r.px);
            TH.ram += t.px.size() * 4;
            t.w = r.w; t.h = r.h;
            t.state = THS_READY;
            if (!r.icon && r.src == SRC_WIC && r.local) warm.push_back(ThumbWarm{ r.dir, r.name, r.box });
        } else if (r.outcome == TR_MISS && !r.icon) {
            A.th.miss++;
            if (t.online) { t.state = THS_NONE; next(r, t, true); } // solo online: niente letture, l'icona
            else { t.src = (uint8_t)(t.kind == TK_IMAGE ? SRC_WIC : SRC_SHELL); next(r, t, false); }
        } else {
            t.state = THS_NONE;
            if (!r.icon) { A.th.failed++; next(r, t, true); }
        }
    }
    thPush(add);
    if (!warm.empty()) {
        EnterCriticalSection(&THS.lock);
        for (ThumbWarm& w : warm) {
            if (THS.warm.size() >= kThWarmMax) THS.warm.pop_front();
            THS.warm.push_back(std::move(w));
        }
        LeaveCriticalSection(&THS.lock);
        ReleaseSemaphore(THS.pool[POOL_SHELL].sem, 1, nullptr);
    }
    A.dirty = true;
}

static void onThumbResults() { A.dirty = true; } // si applicano nel prossimo frame (thumbsBeginFrame)

// Le potature girano all'inizio del frame, dopo TH.frame++: le voci sullo schermo sono quelle
// disegnate nel frame precedente (lastUse == TH.frame - 1), e non si toccano. Togliere quelle
// rimetterebbe in THS_NEW celle visibili senza richiederle, che resterebbero vuote fino allo scorrimento.
static bool thOnScreen(const ThumbEntry& t) { return t.lastUse + 1 >= TH.frame; }

// Oltre il limite di RAM si tolgono le copie usate meno di recente (sulla GPU restano)
static void thTrimRam() {
    if (TH.ram <= kThRamMax) return;
    std::vector<ThumbEntry*> v;
    for (auto* m : { &TH.map, &TH.icons })
        for (auto& kv : *m)
            if (!kv.second.px.empty() && !thOnScreen(kv.second)) v.push_back(&kv.second);
    std::sort(v.begin(), v.end(), [](const ThumbEntry* a, const ThumbEntry* b) { return a->lastUse < b->lastUse; });
    for (ThumbEntry* t : v) {
        if (TH.ram <= kThRamMax / 100 * 85) break;
        TH.ram -= t->px.size() * 4;
        std::vector<uint32_t>().swap(t->px);
        if (t->slot < 0) thRestart(*t);
    }
}

// Troppe voci ricordate (cartelle enormi visitate una dopo l'altra): via quelle vuote
static void thTrimEntries() {
    if (TH.map.size() <= kThMaxEntries) return;
    for (auto it = TH.map.begin(); it != TH.map.end();) {
        const ThumbEntry& t = it->second;
        if (t.slot < 0 && t.px.empty() && !t.queued && !thOnScreen(t)) it = TH.map.erase(it);
        else ++it;
    }
}

static void thReset() { // nessuna lista in Icone: si libera tutto, e i risultati ancora in viaggio si buttano (sizeGen)
    thQueuesTakeBack();
    for (int i = 0; i < TC_N; i++) thAtlasDrop(i);
    TH.map.clear();
    TH.icons.clear();
    TH.ram = 0;
    TH.sizeGen++;
    for (auto& kv : TH.c) kv.second.first = kv.second.last = -1;
}

// Prima schermata della lista c (quella in A): tutte le voci visibili hanno la loro immagine sulla GPU
static bool thVisibleDone(const ThClient& c) {
    int n = (int)A.view.size();
    for (int vi = std::max(0, c.first); vi < std::min(n, c.last); vi++) {
        const Entry& e = A.cur->e[A.view[(size_t)vi]];
        if (thKind(A.cur, e) != TK_NONE) {
            const ThumbEntry& t = thEntry(A.cur, e, c.box);
            if (t.state == THS_READY) { if (t.slot < 0) return false; continue; }
            if (t.state == THS_NEW) return false;
        }
        const ThumbEntry& ic = thIcon(A.cur, e, thIconBox(c.box));
        if (ic.state == THS_NEW || (ic.state == THS_READY && ic.slot < 0)) return false;
    }
    return true;
}

// La lista in Icone in qualche scheda di qualche riquadro (non l'anteprima)
static bool tabsGrid() {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const PaneState& s = paneSt(k);
        if (s.zoom >= ZOOM_ICONS) return true; // la scheda attiva del riquadro
        for (int i = 0; i < (int)s.tabs.size(); i++)
            if (i != s.tab && s.tabs[(size_t)i].zoom >= ZOOM_ICONS) return true;
    }
    return false;
}
// Un'anteprima aperta in Icone, anche mentre mostra un file
static bool previewGrid() {
    if (A.prevZoom < ZOOM_ICONS) return false;
    for (int k = 0; k < (int)A.panes.size(); k++)
        if (paneSt(k).prevOpen) return true;
    return false;
}

static bool anyTabGrid() {
    // Se nessuna lista è in Icone si libera anche la RAM (thReset). L'anteprima aperta in Icone conta
    // anche mentre mostra un file: passando dal file alla cartella le miniature non si rifanno ogni volta
    return tabsGrid() || previewGrid();
}

// Una volta per frame, prima di disegnare i riquadri (render): numero del frame, caricamenti sulla
// GPU, atlanti che non servono più, risultati arrivati, potature. Il lavoro è della finestra, non di
// un riquadro: quelli lo chiedono dopo, ognuno per la sua lista (thumbsFrame).
static void thumbsBeginFrame() {
    TH.frame++;
    if (TH.frameUpMs > 0) { A.th.texMs = TH.frameUpMs; A.th.texMax = std::max(A.th.texMax, TH.frameUpMs); }
    TH.frameUpMs = 0;
    // Un atlante si libera quando nessuna delle sue liste è più in Icone. Quello delle anteprime resta
    // finché una è aperta in Icone, anche se per un momento mostra un file: scorrendo tra
    // cartelle e file si rifarebbe a ogni passo, con le miniature di nuovo in dissolvenza
    if (G.thumbTex[TC_PREVIEW] && !previewGrid()) thAtlasDrop(TC_PREVIEW);
    if (G.thumbTex[TC_LIST] && !tabsGrid()) thAtlasDrop(TC_LIST);
    if (anyTabGrid()) {
        double t0 = nowMs();
        thApply();
        thTrimRam();
        thTrimEntries();
        A.th.beginMs = nowMs() - t0; // in F12 dentro "risultati e richieste" (render)
        return;
    }
    A.th.beginMs = 0;
    // Nessuna griglia aperta: tornano liberi la VRAM e anche la RAM (fino a 96 MB di pixel). Le
    // miniature si rifanno se si torna in griglia: dalla cache di Windows costano meno di 1 ms l'una.
    if (G.thumbTex[TC_LIST] || G.thumbTex[TC_PREVIEW] || !TH.map.empty() || !TH.icons.empty()) {
        thReset();
        for (ThAtlas& a : TH.at) a.slotPx = 0;
        if (thStarted()) {
            std::vector<ThumbRes> old; // risultati arrivati intanto: hanno la misura vecchia, si buttano
            thTakeResults(old);
        }
    }
}

// Una volta per frame per ogni lista di ogni riquadro, prima di disegnarne le voci [first, last)
// (fuori da Icone: -1, -1): la lista di App (quella attiva, o di un riquadro nel suo PaneOn) e poi,
// nel suo PaneScope, la sua anteprima (preview). Ogni lista ha il suo client (thClientKey)
static void thumbsFrame(int first, int last, bool preview) {
    if (!gridView() || !A.cur) {
        ThClient* old = thClientFind(preview);
        if (old && old->active) thClientStop(*old);
        return;
    }
    if (!A.th.threads) thStart();
    ThClient& c = thClientGet(preview);
    const int ai = c.atlas;
    if (!c.active) { c.fsStart = nowMs(); c.fsDone = false; c.first = c.last = -1; } // griglia appena aperta
    c.active = true;
    if ((int)A.thumbPx != c.box) {
        c.box = (int)A.thumbPx;
        c.first = c.last = -1;
        c.fsStart = nowMs();
        c.fsDone = false;
    }
    // I posti dell'atlante sono grandi quanto il più grande tra i suoi riquadri: se cambia l'atlante si
    // rifà (le copie in RAM restano, e tornano sulla GPU senza rileggere). Quando cresce, o quando
    // scende almeno alla metà: con posti grandi il doppio l'atlante ne ha un quarto, e a uno zoom
    // piccolo le voci visibili non ci starebbero (al 175%, da 100 a 20%: 81 posti invece di 1296).
    // Le differenze minori restano. Con più riquadri in Icone vale il più grande: una lista a zoom
    // piccolo accanto a una a zoom grande non fa rifare l'atlante a ogni frame
    ThAtlas& at = TH.at[ai];
    int want = 0;
    for (const auto& kv : TH.c) if (kv.second.atlas == ai && kv.second.active) want = std::max(want, kv.second.box);
    if (want > at.slotPx || want * 2 <= at.slotPx) { thAtlasDrop(ai); at.slotPx = want; }
    if (A.cur != c.forList || A.cur->gen != c.forListGen) { // cartella nuova o ricaricata
        c.forList = A.cur;
        c.forListGen = A.cur->gen;
        c.gen = ++TH.gen;
        InterlockedExchange64(c.latest.get(), (LONG64)c.gen); // quelle in corso per la cartella di prima smettono
        c.remote = slowPath(A.cur->path);
        c.first = c.last = -1;
        if (A.cur->path != c.forPath) { c.forPath = A.cur->path; c.fsStart = nowMs(); c.fsDone = false; }
    }
    if (A.scrollY != c.lastScroll) { c.dir = A.scrollY > c.lastScroll ? 1 : -1; c.lastScroll = A.scrollY; }
    if (first != c.first || last != c.last || c.needSync) {
        c.first = first;
        c.last = last;
        c.needSync = false;
        thSync(c, first, last);
    }
    if (preview) return; // il resto è delle liste (F12, prima schermata)
    // Anche un riquadro non attivo la chiude, ma il numero di F12 è del riquadro attivo: attivandolo
    // dopo non mostra il tempo da quando la sua griglia si è aperta
    if (!c.fsDone && thVisibleDone(c)) { c.fsDone = true; if (!g_paneOther) A.th.firstMs = nowMs() - c.fsStart; }
    if (g_paneOther) return;
    if (A.showStats) {
        A.th.inRam = 0;
        for (auto* m : { &TH.map, &TH.icons })
            for (auto& kv : *m) if (!kv.second.px.empty()) A.th.inRam++;
        A.th.onGpu = 0;
        for (const ThAtlas& a : TH.at) for (ThumbEntry* t : a.owner) if (t) A.th.onGpu++;
        A.th.ramMB = TH.ram / 1048576.0;
    }
}

// L'anteprima non ha disegnato una cartella in questo frame (testo, immagine, pannello chiuso): le
// sue richieste non servono più. Il suo atlante resta finché lei è aperta in Icone (previewGrid)
static void thumbsPreviewIdle() {
    ThClient* c = thClientFind(true); // quella del riquadro di App: l'attivo, o un altro nel suo PaneOn
    if (!c || !c->active) return;
    thClientStop(*c);
    c->forList = nullptr; // un Listing nuovo allo stesso indirizzo non deve sembrare la stessa cartella
}

static void thQuad(float x, float y, const ThumbEntry& t, float a, uint32_t tint) {
    const ThAtlas& at = TH.at[t.atlas];
    float k = 1.0f / at.side;
    float u = (float)((t.slot % at.per) * at.slotPx), v = (float)((t.slot / at.per) * at.slotPx);
    // u + 3 e u + 4: nello shader indicano l'atlante della lista e quello dell'anteprima
    float o = 3.0f + t.atlas;
    quad(x, y, x + t.w, y + t.h, o + u * k, v * k, o + (u + t.w) * k, (v + t.h) * k, fadeA(tint, a));
}

static float thFade(const ThumbEntry& t, double now) {
    if (!A.animations || t.readyAt <= 0) return 1;
    float a = easeOut((float)(now - t.readyAt) / ui::DUR_ICON);
    if (a < 1) A.animActive = true;
    return a;
}

// Miniatura della voce vi nel riquadro (coordinate della finestra): centrata e appoggiata al fondo.
// Senza miniatura l'icona grande, centrata; per i tipi che ne avranno una, finché arriva, niente.
static void drawThumb(int vi, const Box& box, bool hidden, double now, bool preview) {
    const ThClient* cp = thClientFind(preview); // di questo riquadro (anche non attivo, nel suo PaneOn)
    if (!cp || !cp->active) return;
    const ThClient& c = *cp;
    const int ci = c.atlas;
    const Entry& e = A.cur->e[A.view[(size_t)vi]];
    uint32_t tint = hidden ? C_ICON_HIDDEN : C_ICON;
    if (thKind(A.cur, e) != TK_NONE) {
        ThumbEntry& t = thEntry(A.cur, e, c.box);
        t.lastUse = TH.frame;
        if (t.state == THS_NEW) return;
        if (t.state == THS_READY) {
            if (t.slot < 0) thUpload(t, ci);
            if (t.slot >= 0) thQuad(box.x + floorf((box.w - t.w) * 0.5f), box.y + box.h - t.h, t, thFade(t, now), tint);
            return;
        }
    }
    ThumbEntry& ic = thIcon(A.cur, e, thIconBox(c.box));
    ic.lastUse = TH.frame;
    if (ic.state != THS_READY) return;
    if (ic.slot < 0) thUpload(ic, ci);
    if (ic.slot >= 0)
        thQuad(box.x + floorf((box.w - ic.w) * 0.5f), box.y + floorf((box.h - ic.h) * 0.5f), ic, thFade(ic, now), tint);
}

// --- vista per cartella (viste.txt) -------------------------------------------------------------
// Una riga per cartella non in Dettagli o raggruppata: "percorso<TAB>elenco" o "percorso<TAB>icone
// 40" (zoom in percento), con i gruppi "<TAB>" e la chiave della colonna ("percorso<TAB>dettagli<TAB>
// data"). Le righe "percorso<TAB>griglia" delle versioni di prima valgono la misura che aveva la
// griglia (griglia_dimensione, A.gridLegacyZoom), e il file si riscrive nella forma nuova.
static std::wstring viewKey(const std::wstring& path) {
    std::wstring k = path;
    if (!k.empty()) CharLowerBuffW(&k[0], (DWORD)k.size());
    return k;
}

static int viewZoomOf(const std::wstring& path, int* group) {
    auto it = A.viewFolders.find(viewKey(path));
    if (group) *group = it == A.viewFolders.end() ? -1 : it->second.group;
    if (it == A.viewFolders.end()) return ZOOM_DETAILS;
    it->second.use = ++A.viewUse; // usata di recente: resta tra le kViewsMax
    return it->second.zoom;
}

// Zoom di una riga di viste.txt (dopo il TAB); -1 se non si capisce
static int viewParse(const std::wstring& v) {
    if (v == L"dettagli") return ZOOM_DETAILS; // anteprima_vista; in viste.txt solo con i gruppi
    if (v == L"elenco") return ZOOM_LIST;
    if (v == L"griglia") return A.gridLegacyZoom; // versioni di prima: la misura che aveva la griglia
    if (v.compare(0, 6, L"icone ") == 0) {
        int z = _wtoi(v.c_str() + 6) / 10;
        if (z >= ZOOM_ICONS && z <= ZOOM_MAX) return z;
    }
    return -1;
}

// Il testo di una vista, come lo legge viewParse (viste.txt; anteprima_vista in impostazioni.txt)
static std::string viewText(int zoom) {
    return zoom == ZOOM_DETAILS ? "dettagli" : zoom == ZOOM_LIST ? "elenco" : "icone " + std::to_string(zoom * 10);
}

static void viewsSave() {
    if (!A.viewsReady) return; // prima della lettura si riscriverebbe il file con le sole viste nuove: ci pensa viewsLoaded
    std::vector<std::pair<uint32_t, const std::wstring*>> v;
    for (auto& kv : A.viewFolders) v.push_back({ kv.second.use, &kv.first });
    std::sort(v.begin(), v.end(), [](const std::pair<uint32_t, const std::wstring*>& a, const std::pair<uint32_t, const std::wstring*>& b) { return a.first > b.first; });
    if ((int)v.size() > kViewsMax) {
        for (size_t i = kViewsMax; i < v.size(); i++) A.viewFolders.erase(*v[i].second);
        v.resize(kViewsMax);
    }
    std::string d;
    for (auto& p : v) {
        const App::FolderView& f = A.viewFolders[*p.second];
        d += toUtf8(*p.second) + "\t" + viewText(f.zoom); // Dettagli solo con i gruppi: è la vista di partenza
        if (f.group > 0 && f.group < COL_COUNT) d += std::string("\t") + kCols[f.group].key;
        d += "\r\n";
    }
    saveDataAsync(L"viste.txt", std::move(d));
}

// Geometria nuova (vista o dimensione): resta in vista la prima voce, poi il cursore
static void viewRelayout(int first) {
    A.cursorFor = nullptr; // il cursore salta, non scivola da una forma all'altra
    A.hover = A.groupHover = -1;
    A.rowFade = HoverFade();
    tipHide();
    layout();
    scrollToItem(first);
    clampScroll();
    ensureVisible();
    A.dirty = true;
}

// Vista o gruppi nuovi per la cartella corrente: con i gruppi nuovi la vista si riordina, e resta in
// vista la stessa voce in cima (poi il cursore)
static void viewApply(int zoom, int group) {
    int fv = firstVisibleItem();
    uint32_t top = fv < (int)A.view.size() ? A.view[fv] : UINT32_MAX;
    bool regroup = group != A.groupCol;
    A.zoom = zoom;
    if (regroup) {
        A.groupCol = group;
        A.groupClosed.clear();
        rebuildView(true);
    }
    viewRelayout(regroup ? std::max(0, viewIndexOf(top == UINT32_MAX ? -1 : (int)top)) : fv);
}

// viste.txt letto all'avvio. Le viste scelte prima del suo arrivo restano, come le più recenti, e si salvano.
static void viewsLoaded(const std::vector<std::wstring>& lines) {
    std::vector<std::wstring> early;
    for (auto& kv : A.viewFolders) early.push_back(kv.first);
    uint32_t n = (uint32_t)lines.size();
    bool old = false; // righe "griglia": il file si riscrive nella forma nuova
    for (uint32_t i = 0; i < n; i++) { // dalla più recente: le prime hanno il numero più alto
        const std::wstring& l = lines[i];
        size_t tab = l.find(L'\t');
        if (tab == std::wstring::npos) continue;
        size_t tab2 = l.find(L'\t', tab + 1); // la colonna dei gruppi, se c'è
        int z = viewParse(l.substr(tab + 1, tab2 == std::wstring::npos ? std::wstring::npos : tab2 - tab - 1));
        if (z < 0) continue;
        int g = tab2 == std::wstring::npos ? -1 : colByKey(l.substr(tab2 + 1)); // se non vale per la cartella, grouped() la ignora
        if (z == ZOOM_DETAILS && g < 0) continue; // Dettagli senza gruppi (una colonna che non c'è più) è la vista di partenza
        old = old || l.compare(tab + 1, std::wstring::npos, L"griglia") == 0;
        std::wstring k = viewKey(l.substr(0, tab));
        if (!A.viewFolders.count(k)) A.viewFolders[k] = { n - i, z, g };
    }
    A.viewUse = std::max(A.viewUse, n);
    A.viewsReady = true;
    for (const std::wstring& k : early) A.viewFolders[k].use = ++A.viewUse;
    if (!early.empty() || old) viewsSave();
    if (A.cur && A.zoom == ZOOM_DETAILS && A.groupCol < 0) { // la prima cartella è arrivata prima del file
        int g, z = viewZoomOf(A.cur->path, &g);
        if (z != ZOOM_DETAILS || g >= 0) viewApply(z, g);
    }
}

// La vista e i gruppi della cartella corrente in viste.txt; Dettagli senza gruppi, la vista di
// partenza, non si scrive
static void viewRemember() {
    if (!A.cur) return;
    std::wstring k = viewKey(A.cur->path);
    int g = grouped() ? A.groupCol : -1; // una colonna che qui non raggruppa non si scrive
    if (A.zoom == ZOOM_DETAILS && g < 0) A.viewFolders.erase(k);
    else A.viewFolders[k] = { ++A.viewUse, A.zoom, g };
    viewsSave();
}

// Livello di zoom della cartella corrente: Dettagli, Elenco o Icone (menu, scorciatoie,
// Ctrl+rotellina). Si ricorda per cartella
static void viewZoom(int zoom) {
    if (g_inPane) { previewZoom(zoom); return; } // la lista dell'anteprima ha la sua vista (menu, scorciatoie)
    zoom = std::max((int)ZOOM_DETAILS, std::min((int)ZOOM_MAX, zoom));
    if (zoom == A.zoom) return;
    viewApply(zoom, A.groupCol);
    viewRemember();
}

// Gruppi della cartella corrente ("Raggruppa per…"): col una colonna di colGroupable, -1 nessuno.
// Si ricordano per cartella, come la vista; i gruppi chiusi si riaprono tutti
static void viewGroup(int col) {
    if (g_inPane || !A.cur) return; // l'anteprima di una cartella non ha gruppi
    if (!colGroupable(col, A.cur)) col = -1;
    if (col == A.groupCol) return;
    viewApply(A.zoom, col);
    viewRemember();
}

// Ctrl+rotellina: un livello per scatto (Dettagli ↔ Elenco ↔ Icone 20% … 100%)
static void zoomStep(int delta) { viewZoom(A.zoom + delta); }
