// [z]f — lettura delle cartelle su thread di lavoro, chiavi di ordinamento naturale e confronti
// (l'ordinamento è in columns.cpp, sortListing).

struct Entry {
    uint32_t nameOff;
    uint32_t nameLen;
    uint32_t keyOff;  // chiave di ordinamento in Listing::keys
    uint32_t keyLen;
    uint32_t attr;
    uint16_t extOff; // inizio dell'estensione nel nome (dopo l'ultimo punto), 0 = nessuna; sta nel padding prima di size
    uint64_t size;  // per le unità: tipo di unità (GetDriveTypeW)
    uint64_t mtime; // FILETIME come uint64
    uint64_t ctime; // creazione, FILETIME come uint64 (0: non nota, come dentro uno zip)
};

// Destinazione di un collegamento (.lnk), letta su un thread (links.cpp). path vuoto: nessun
// percorso su disco (app dello Store, Pannello di controllo) o file illeggibile
struct LinkTarget { std::wstring path; bool dir = false; bool known = false; };

static volatile LONG64 g_listingIds = 0; // Listing::id, dai thread di lettura (lista e anteprima)

struct Listing {
    // Unico per processo: chi ricorda una cartella oltre la vita del suo Listing (il rettangolo,
    // MQ.cur; il clic su una destinazione, A.linkPressFor) confronta questo, non l'indirizzo, che un
    // Listing nuovo può riprendere
    const uint64_t        id = (uint64_t)InterlockedIncrement64(&g_listingIds);
    std::wstring          path;   // "" = Questo PC (elenco unità)
    std::vector<Entry>    e;
    std::vector<wchar_t>  names;  // tutti i nomi, terminati da 0
    std::vector<uint16_t> keys;   // chiavi di ordinamento (token big-endian, confrontabili con memcmp)
    std::vector<wchar_t>  lower;  // i nomi in minuscolo, stessi offset di names: per il filtro
    std::vector<uint32_t> order;  // indici ordinati
    DWORD                 err = 0;
    double                enumMs = 0, keyMs = 0, sortMs = 0;
    uint64_t              gen = 0;
    bool                  isDrives = false;
    uint32_t              zipLen = 0;   // dentro uno zip: lunghezza del percorso dell'archivio in path (zip.cpp)
    bool                  refresh = false; // ricarica automatica: conserva selezione, scroll e filtro
    // Data di modifica della cartella all'inizio della lettura (la voce "."): l'osservatore che parte
    // dopo la confronta con la sua (watch.cpp, WATCH_MISSED). 0: nessuna (radice di un'unità, zip)
    uint64_t              dirTime = 0;
    // Collegamenti (links.cpp): le voci .lnk in ordine di indice e la loro destinazione. Se ce n'è
    // almeno uno, l'elenco ha la colonna Destinazione.
    std::vector<uint32_t>   lnk;
    std::vector<LinkTarget> lnkTo;
    const wchar_t* name(const Entry& x) const { return names.data() + x.nameOff; }
    const wchar_t* lowerName(const Entry& x) const { return lower.data() + x.nameOff; }
};
ZF_WORK(WM_APP_LISTING, Listing)

// Colonne della lista, anche come campo di ordinamento. I numeri non sono l'ordine sullo schermo
// (kColOrder, columns.cpp): i primi quattro sono quelli di prima delle colonne nuove.
enum { COL_NAME = 0, COL_DATE = 1, COL_SIZE = 2, COL_LINK = 3, COL_TYPE = 4, COL_CTIME = 5, COL_ATTR = 6, COL_COUNT = 7 };

// Estensione: dopo l'ultimo punto, se non è il primo carattere (".gitignore" non ne ha) né l'ultimo
static inline uint16_t extOffOf(const wchar_t* name, uint32_t len) {
    for (uint32_t i = len; i-- > 1;)
        if (name[i] == L'.') return i + 1 < len && i + 1 <= 0xFFFF ? (uint16_t)(i + 1) : 0;
    return 0;
}

static void dirSizeFill(Listing* l); // dirsize.cpp: per ordinare per dimensione, le cartelle col totale noto
static void linksFind(Listing* l);   // links.cpp: voci .lnk, con le destinazioni già lette
// Percorso di rete di Windows (lnk.cpp): nome mostrato e cartella a cui porta
struct NetPlace { std::wstring name, path; };
static std::vector<NetPlace> netPlacesRead(); // lnk.cpp, solo su un thread
// In Questo PC il tipo di unità di una voce (Entry::size) è quello di GetDriveTypeW; un percorso
// di rete ne ha uno nostro, fuori dai valori di Windows
constexpr UINT DRIVE_NETPLACE = 100;

// ---------------------------------------------------------------------------
// Ordinamento naturale con chiavi precalcolate
//
// StrCmpLogicalW rianalizza le due stringhe a ogni confronto (≈ N·log N volte).
// Qui ogni nome viene trasformato UNA volta in una sequenza di token da 16 bit:
//   punteggiatura/spazi   0x01..0x21   (rango ASCII compattato: prima di tutto il resto)
//   numero                0x40 + numero di cifre significative (max 32), poi 0x30+cifra per ogni cifra
//                         → "2" < "10" perché ha meno cifre; gli zeri iniziali sono ignorati
//   lettere               carattere minuscolo, accenti rimossi (è → e)
// I token sono salvati big-endian, quindi il confronto è un semplice memcmp (vettorizzato dalla CRT).
// A parità di chiave decide il confronto ordinale del nome originale (maiuscole, zeri iniziali).
// ---------------------------------------------------------------------------

static uint16_t g_punctRank[128];
static void initPunctRank() {
    uint16_t r = 1;
    for (int c = 0; c < 128; c++) {
        bool alnum = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        g_punctRank[c] = alnum ? 0 : (c < 0x20 ? 1 : r++);
    }
}

static inline uint16_t be16(uint32_t v) { return (uint16_t)(((v & 0xFF) << 8) | ((v >> 8) & 0xFF)); }

// Scrive i token in out e ne ritorna il numero. Il chiamante garantisce kKeyMax token di spazio:
// dopo la scomposizione (FoldStringW, al massimo 1024 caratteri) il nome può essere più lungo
// dell'originale (Hangul: una sillaba diventa 2–3 lettere), e una cifra isolata vale 2 token.
static constexpr int kKeyFold = 1024, kKeyMax = 2 * kKeyFold;
static uint32_t buildKey(const wchar_t* s, int n, uint16_t* out) {
    wchar_t buf[kKeyFold];
    const wchar_t* src = s;
    int m = n;
    for (int i = 0; i < n; i++) {
        if (s[i] >= 0x80) {
            // Scompone i caratteri accentati (è → e + accento) e porta tutto in minuscolo
            int r = FoldStringW(MAP_COMPOSITE, s, n, buf, kKeyFold);
            if (r <= 0) { r = std::min(n, kKeyFold); memcpy(buf, s, r * sizeof(wchar_t)); }
            CharLowerBuffW(buf, (DWORD)r);
            src = buf;
            m = r;
            break;
        }
    }
    uint16_t* o = out;
    for (int i = 0; i < m;) {
        uint32_t c = src[i];
        if (c >= L'0' && c <= L'9') {
            int j = i;
            while (j < m && src[j] == L'0') j++;
            int k = j;
            while (k < m && src[k] >= L'0' && src[k] <= L'9') k++;
            *o++ = be16(0x40u + (uint32_t)std::min(k - j, 32));
            for (int p = j; p < k; p++) *o++ = be16((uint32_t)src[p]); // '0'..'9' = 0x30..0x39
            i = k;
            continue;
        }
        i++;
        if (c < 0x80) {
            if (c >= 'A' && c <= 'Z') c += 32;
            *o++ = be16((c >= 'a' && c <= 'z') ? c : g_punctRank[c]);
        } else if (c < 0x300 || c > 0x36F) { // gli accenti combinanti vengono ignorati
            *o++ = be16(c);
        }
    }
    return (uint32_t)(o - out);
}

// Spazio vuoto tollerato in un vettore della lista: oltre, lo si restituisce con una copia (circa
// 0,15 ms per MB, sul thread di lettura). La lista resta in memoria finché la cartella è aperta.
static constexpr size_t kListSlackMax = 1 << 20;

template <class V> static void listTrim(V& v) {
    if ((v.capacity() - v.size()) * sizeof(v[0]) > kListSlackMax) v.shrink_to_fit();
}

static void buildKeys(Listing* l) {
    // Di solito 1,1 token per carattere (WinSxS: 6,2 MB di chiavi per 5,6 di nomi). La stima di
    // prima, il doppio, lasciava vuoti 5 MB in WinSxS; una stima che basta evita anche la copia
    l->keys.resize(l->names.size() * 5 / 4 + kKeyMax);
    uint32_t pos = 0;
    for (Entry& x : l->e) {
        size_t need = pos + kKeyMax;
        if (l->keys.size() < need) l->keys.resize(std::max(need, l->keys.size() * 2));
        x.keyOff = pos;
        x.keyLen = buildKey(l->name(x), (int)x.nameLen, l->keys.data() + pos);
        pos += x.keyLen;
    }
    l->keys.resize(pos);
    listTrim(l->keys); // solo dopo un raddoppio (nomi pieni di cifre)
}

static inline int keyCmp(const Listing* l, const Entry& x, const Entry& y) {
    const uint16_t* K = l->keys.data();
    uint32_t n = std::min(x.keyLen, y.keyLen);
    int c = memcmp(K + x.keyOff, K + y.keyOff, n * sizeof(uint16_t));
    if (c) return c;
    if (x.keyLen != y.keyLen) return x.keyLen < y.keyLen ? -1 : 1;
    return wcscmp(l->name(x), l->name(y));
}

// Nomi in minuscolo: ciclo semplice per l'ASCII (quasi tutti i nomi), CharLowerBuffW solo
// per i nomi che contengono altri caratteri. Su 30k nomi: circa 1 ms invece di 4,5.
static void buildLower(Listing* l) {
    l->lower.resize(l->names.size());
    const wchar_t* src = l->names.data();
    wchar_t* dst = l->lower.data();
    for (const Entry& x : l->e) {
        bool ascii = true;
        for (uint32_t i = 0; i < x.nameLen; i++) {
            wchar_t c = src[x.nameOff + i];
            if (c >= 0x80) ascii = false;
            dst[x.nameOff + i] = (c >= L'A' && c <= L'Z') ? (wchar_t)(c + 32) : c;
        }
        dst[x.nameOff + x.nameLen] = 0;
        if (!ascii) CharLowerBuffW(dst + x.nameOff, x.nameLen);
    }
}

// Per Tipo: l'estensione in minuscolo (i nomi minuscoli ci sono già); senza estensione prima
static inline int extCmp(const Listing* l, const Entry& x, const Entry& y) {
    const wchar_t* a = x.extOff ? l->lowerName(x) + x.extOff : L"";
    const wchar_t* b = y.extOff ? l->lowerName(y) + y.extOff : L"";
    return wcscmp(a, b);
}

// Attributi come li mostra la colonna (columns.cpp): l'ordine delle lettere, R H S A C E
static constexpr DWORD kAttrBits[] = { FILE_ATTRIBUTE_READONLY, FILE_ATTRIBUTE_HIDDEN, FILE_ATTRIBUTE_SYSTEM,
                                       FILE_ATTRIBUTE_ARCHIVE, FILE_ATTRIBUTE_COMPRESSED, FILE_ATTRIBUTE_ENCRYPTED };
static constexpr wchar_t kAttrLetters[] = L"RHSACE";
static inline int attrText(uint32_t a, wchar_t* buf) { // buf: almeno 7 caratteri
    int n = 0;
    for (int i = 0; i < 6; i++) if (a & kAttrBits[i]) buf[n++] = kAttrLetters[i];
    buf[n] = 0;
    return n;
}

// L'ordine delle voci per una colonna: columns.cpp, con il confronto di FileRows e tableSort del motore
static void sortListing(const Listing* l, std::vector<uint32_t>& o, int col, bool desc);

// Prefisso \\?\ per superare MAX_PATH
static std::wstring longPath(const std::wstring& p) {
    if (p.size() >= 2 && p[0] == L'\\' && p[1] == L'\\') {
        if (p.size() >= 4 && (p[2] == L'?' || p[2] == L'.')) return p;
        return L"\\\\?\\UNC\\" + p.substr(2);
    }
    return L"\\\\?\\" + p;
}

static bool zipSplit(const std::wstring& path, size_t& alen); // zip.cpp
static void zipList(Listing* l, size_t alen);                 // zip.cpp

struct ListRequest { HWND hwnd; uint64_t gen; std::wstring path; int sortCol; bool sortDesc; bool refresh; };

static void addEntry(Listing* l, const wchar_t* name, uint32_t len, uint32_t attr, uint64_t size, uint64_t mtime,
                     uint64_t ctime = 0) {
    Entry x;
    x.nameLen = len;
    x.nameOff = (uint32_t)l->names.size();
    x.keyOff = x.keyLen = 0;
    x.attr = attr; x.size = size; x.mtime = mtime; x.ctime = ctime;
    x.extOff = (attr & FILE_ATTRIBUTE_DIRECTORY) ? 0 : extOffOf(name, len);
    l->names.insert(l->names.end(), name, name + len);
    l->names.push_back(0);
    l->e.push_back(x);
}

static inline uint64_t fileTime64(const FILETIME& t) { return ((uint64_t)t.dwHighDateTime << 32) | t.dwLowDateTime; }

static inline bool isDots(const wchar_t* n, uint32_t len) {
    return (len == 1 && n[0] == L'.') || (len == 2 && n[0] == L'.' && n[1] == L'.');
}

static void enumFindFirst(Listing* l, const std::wstring& lp) {
    std::wstring q = lp;
    if (q.back() != L'\\') q += L'\\';
    q += L'*';
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(q.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr,
                                FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) {
        l->err = GetLastError();
        if (l->err == ERROR_FILE_NOT_FOUND) l->err = 0; // radice vuota
        return;
    }
    do {
        uint32_t len = (uint32_t)wcslen(fd.cFileName);
        if (isDots(fd.cFileName, len)) {
            // "." è la prima voce: la cartella com'era quando la lettura è cominciata. Una voce
            // creata, rinominata o tolta dopo cambia la data (prove\osservatore-prova.cpp)
            if (len == 1) l->dirTime = fileTime64(fd.ftLastWriteTime);
            continue;
        }
        uint64_t size = ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        addEntry(l, fd.cFileName, len, fd.dwFileAttributes, size, fileTime64(fd.ftLastWriteTime), fileTime64(fd.ftCreationTime));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
#ifdef ZF_DEV
    // Prove: ZF_LETTURA_LENTA=<ms> allunga ogni lettura dopo l'ultima voce, come una rete lenta, per
    // provare i cambiamenti tra la lettura e l'osservatore (watch.cpp, WATCH_MISSED) e la cartella
    // spostata durante un'apertura (onDirMoved, onListing). Non prima: FindNextFileW leggerebbe anche
    // le voci arrivate intanto, e con la cartella aperta Windows non rinomina quelle che la contengono
    if (wchar_t ms[16]; GetEnvironmentVariableW(L"ZF_LETTURA_LENTA", ms, 16) - 1u < 15u) Sleep((DWORD)_wtoi(ms));
#endif
}

static void listRun(std::unique_ptr<ListRequest> r) {
    Listing* l = new Listing;
    l->path = r->path;
    l->gen = r->gen;
    l->refresh = r->refresh;
    double t0 = nowMs();

    if (r->path.empty()) {
        l->isDrives = true;
        wchar_t buf[512];
        DWORD n = GetLogicalDriveStringsW(511, buf);
        // Unità e percorsi di rete portano dove vanno nella colonna Destinazione, che si clicca come
        // quella dei collegamenti (links.cpp). Il posto c'è da subito, così la lista non cambia
        // forma; \\server\condivisione di un'unità lo mette il thread UI dalla barra laterale
        // (linksDrivesFill), quello di un percorso di rete è già qui
        auto dest = [l](std::wstring to) {
            l->lnk.push_back((uint32_t)l->e.size() - 1);
            l->lnkTo.push_back(LinkTarget{ std::move(to), true, true });
        };
        for (wchar_t* d = buf; d < buf + n && *d; d += wcslen(d) + 1) {
            UINT t = GetDriveTypeW(d);
            addEntry(l, d, (uint32_t)wcslen(d), FILE_ATTRIBUTE_DIRECTORY, t, 0);
            if (t == DRIVE_REMOTE) dest(L"");
        }
        for (const NetPlace& np : netPlacesRead()) { // come in Explorer, dopo le unità
            addEntry(l, np.path.c_str(), (uint32_t)np.path.size(), FILE_ATTRIBUTE_DIRECTORY, DRIVE_NETPLACE, 0);
            dest(np.path);
        }
    } else if (size_t alen = 0; zipSplit(r->path, alen)) { // uno zip, o una cartella dentro uno zip
        zipList(l, alen);
    } else {
        // Misurato: GetFileInformationByHandleEx con buffer da 1 MB non è più veloce
        // (WinSxS, 30k voci: 29,3 ms contro 27,9 ms). Il costo è in NTFS, non nelle chiamate.
        l->names.reserve(1 << 15);
        l->e.reserve(1 << 10);
        enumFindFirst(l, longPath(r->path));
        linksFind(l); // con le destinazioni già lette: in una ricarica la colonna non lampeggia
    }
    l->enumMs = nowMs() - t0;

    double t1 = nowMs();
    // La crescita dei vettori durante la lettura lascia spazio vuoto: in WinSxS 2,5 MB nei nomi
    listTrim(l->names);
    listTrim(l->e);
    buildKeys(l);
    // Minuscole preparate una volta qui: il filtro diventa una ricerca di sottostringa semplice
    // (StrStrIW su 30k nomi lunghi costava circa 100 ms a ogni tasto)
    buildLower(l);
    l->keyMs = nowMs() - t1;

    t1 = nowMs();
    if (r->sortCol == COL_SIZE) dirSizeFill(l);
    sortListing(l, l->order, r->sortCol, r->sortDesc);
    l->sortMs = nowMs() - t1;

    workPost<WM_APP_LISTING>(r->hwnd, l);
}
