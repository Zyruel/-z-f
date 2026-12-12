// [z]f — pannello di anteprima (Alt+P · pulsante ◨ a destra nella riga del percorso).
//
// A destra della lista mostra la voce sotto il cursore: immagini (decodificate con WIC), testo (con
// la codifica riconosciuta), il contenuto delle cartelle; per tutto il resto l'icona grande della
// shell e le stesse informazioni del tooltip.
//
// Il thread dell'interfaccia non tocca il disco: ogni richiesta va su un thread, come per tooltip
// e "›", e il risultato torna con PostMessage e un contatore di generazione. Un risultato superato
// (il cursore si è già spostato) si scarta, e il thread che se ne accorge smette prima. Tenendo
// premuta una freccia non si accoda niente: un thread alla volta, e delle richieste in attesa vale
// solo l'ultima. Se una lettura è lenta (rete), dopo PREVIEW_SLOW la successiva parte comunque su
// un altro thread. Finché il contenuto nuovo non c'è resta il precedente; se tarda più di
// LOADING_AFTER si vedono il nome e "caricamento…".
//
// WIC (windowscodecs.dll) si carica solo alla prima immagine, sul thread. Le immagini arrivano già
// ridotte alla misura del pannello: la texture non è mai più grande del pannello e si disegna 1:1.
// Limiti espliciti: 256 KB di testo, 5000 voci o 300 ms per una cartella, 50 megapixel per
// un'immagine da decodificare intera (i JPEG si riducono già in decodifica, quindi non contano).

enum { PV_NONE, PV_TEXT, PV_IMAGE, PV_DIR, PV_INFO };

static const DWORD kPvTextMax = 256 * 1024;     // byte di testo letti
static const DWORD kPvSniff = 8192;             // byte per capire se un file sconosciuto è testo
static const int kPvLineMax = 2000;             // caratteri per riga: oltre si va a capo comunque (file minimizzati)
static const int kPvDirMax = 5000;              // voci lette di una cartella (il tempo: ui::PREVIEW_DIR_READ)
static const uint64_t kPvImgMaxPx = 50000000;   // pixel oltre cui un'immagine non si decodifica intera
static const int kPvThreads = 3;                // thread insieme, al massimo (letture lente)
static const int kPvIconSrc = 256;              // icone grandi della shell (SHIL_JUMBO)

// GUID scritti qui: le librerie che li definiscono cambiano tra MSVC e MinGW
static const GUID kClsidWic = { 0xcacaf262, 0x9370, 0x4615, { 0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a } };
static const GUID kWicBGR24 = { 0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0c } };
static const GUID kWicBGR32 = { 0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0e } };
static const GUID kWicBGRA = { 0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0f } };
static const GUID kWicPBGRA = { 0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10 } };

struct PvReq {
    HWND hwnd;
    uint64_t gen;
    std::wstring path;   // percorso completo ("C:\" per un'unità)
    uint32_t attr;
    bool drive;          // voce di Questo PC: niente letture, solo le informazioni
    int icon;            // da dove viene l'icona grande (iconSource)
    int boxW, boxH;      // spazio per un'immagine (pixel)
    int iconPx;          // lato dell'icona grande
    bool format = false; // anteprima formattata (A.prevFormat): JSON e XML con le classi della sintassi e i nodi, Markdown letto
    // La generazione più recente di chi ha chiesto (Preview::latest per l'anteprima, ThClient::latest
    // per le miniature: ogni riquadro ha le sue, e le richieste di uno non superano quelle di un
    // altro). Senza, la richiesta non è mai superata
    std::shared_ptr<volatile LONG64> latest;
    // Chi è (Preview::id), che il risultato riporta: onPreviewResult lo consegna al suo riquadro.
    // Le miniature non lo usano
    uint32_t owner = 0;
};

// Un oggetto o un array del JSON, o un elemento dell'XML, che va a capo: si chiude e si riapre col
// quadratino. line ed endLine sono righe di PvRes::lines (quella dove comincia e quella dove finisce);
// da chiuso resta il testo fino a open compreso e da close in poi: nel JSON le due parentesi, nell'XML
// il ">" del tag che apre (o l'ultimo carattere della sua prima riga, se va a capo) e il "<" di quello
// che chiude. items le voci dirette (chiavi di un oggetto, valori di un array; elementi e pezzi di
// testo di un elemento). closed lo cambia il thread UI.
struct PvNode {
    int line, endLine;
    uint32_t open, close, items;
    bool closed;
};

// Classi della sintassi (PvRes::syn): colori da pvSynColor. L'XML usa i colori del JSON (scelta con
// Zyruel, come gli editor): il nome di un tag come true/null, il nome di un attributo come una chiave,
// un'entità (&amp;) come un numero, il valore di un attributo come una stringa
enum { SYN_PUNCT, SYN_KEY, SYN_STRING, SYN_NUMBER, SYN_LITERAL, SYN_PLAIN, SYN_COMMENT,
       SYN_TAG = SYN_LITERAL, SYN_ATTR = SYN_KEY, SYN_ENTITY = SYN_NUMBER };

// Markdown letto (pvMd, DESIGN.md "Markdown letto"): il testo in blocchi (paragrafi, titoli, codice…),
// ognuno con i suoi pezzi di testo visibile, in ordine. Un pezzo è un intervallo del testo del file con
// uno stile; i segni (#, **, `, [](url), i ">" delle citazioni…) restano fuori dai pezzi, cioè non si
// vedono. Così selezione e copia lavorano sugli offset di sempre.
enum { MD_PARA, MD_HEAD, MD_CODE, MD_RAW, MD_HTML, MD_RULE, MD_TABLE }; // MD_RAW: intestazione YAML, come nel file
// Stile di un pezzo. MS_SOFT: l'a capo dentro un paragrafo, che si vede come uno spazio; MS_HARD: un a
// capo che resta (due spazi o \ alla fine della riga, le righe del codice e dei blocchi come nel file).
// MS_CELL: l'inizio di una cella di tabella, un pezzo vuoto con l'allineamento della colonna (MS_LEFT,
// MS_CENTER, MS_RIGHT; nessuno dei tre se non è scritto); le righe della tabella sono separate da MS_HARD
enum { MS_BOLD = 1, MS_ITALIC = 2, MS_CODE = 4, MS_LINK = 8, MS_STRIKE = 16, MS_DIM = 32, MS_SOFT = 64, MS_HARD = 128,
       MS_CELL = 256, MS_LEFT = 512, MS_CENTER = 1024, MS_RIGHT = 2048 };
struct MdRun { uint32_t s, e; uint16_t st; };
struct MdBlock {
    uint32_t r0, r1;     // i suoi pezzi in PvRes::mdRuns
    uint32_t mk0, mk1;   // il numero di una voce numerata nel testo ("3.")
    uint8_t kind, level; // level: da 1 a 6 per un titolo
    uint8_t list, quote; // livello dell'elenco (0: fuori) e della citazione (0: fuori)
    uint8_t gap;         // spazio sopra: 0 nessuno, 1 tra due blocchi (GAP_M), 2 sopra un titolo (GAP_L)
    uint8_t mark;        // la prima riga di una voce: 0 no, 1 col pallino, 2 numerata (mk0, mk1)
};

struct PvRes {
    uint64_t gen = 0;
    uint32_t owner = 0;                // l'anteprima che l'ha chiesta (PvReq::owner)
    int kind = PV_NONE;
    DWORD err = 0;                     // errore di lettura (file o cartella)
    // testo: com'è nel file (a capo, tabulazioni, caratteri di controllo: la copia è uguale); la
    // riga i comincia in lines[i] e finisce prima del suo a capo (pvLineEnd)
    std::wstring text;
    std::vector<uint32_t> lines;
    int lineCount = 0;                 // righe vere del file (lines conta anche quelle spezzate a kPvLineMax)
    const wchar_t* enc = L"";
    bool truncated = false;
    uint64_t fileSize = 0;
    // anteprima formattata (pvJson, pvXml): la classe della sintassi come intervalli, (inizio << 3) | classe
    // in ordine di inizio, ognuno fino al successivo (non un byte per carattere); i nodi in ordine di riga,
    // uno per riga. Vuoti: testo semplice
    std::vector<uint32_t> syn;
    std::vector<PvNode> nodes;
    bool xml = false;                  // i nodi sono elementi dell'XML (per il tooltip)
    // Markdown letto (pvMd): i blocchi in ordine e i loro pezzi. Vuoti: testo semplice
    std::vector<MdBlock> md;
    std::vector<MdRun> mdRuns;
    // immagine o icona grande: BGRA non premoltiplicato, w × h (già orientata)
    std::vector<uint32_t> px;
    int w = 0, h = 0;
    int imgW = 0, imgH = 0;            // immagine originale (orientata)
    const wchar_t* format = L"";
    bool tooBig = false;
    // cartella
    Listing* dir = nullptr;
    bool more = false;
    // informazioni come nel tooltip (e conteggi della cartella)
    TipInfo info;
    double readMs = 0, decodeMs = 0;
    PvRes() = default;
    PvRes(const PvRes&) = delete;
    PvRes& operator=(const PvRes&) = delete;
    ~PvRes() { delete dir; }
};
ZF_WORK(WM_APP_PREVIEW, PvRes)

// La richiesta r è superata: la generazione più recente di chi l'ha chiesta (anteprima o lista in
// griglia, PvReq::latest) non è più la sua: un thread superato lo vede e smette prima
static bool pvCancelled(const PvReq& r) {
    return r.latest && workGone(r.latest.get(), r.gen);
}
static bool pvCancelThunk(void* r) { return pvCancelled(*(const PvReq*)r); } // per l'estrazione da uno zip
static const uint64_t kPvZipMax = (uint64_t)128 << 20; // immagine dentro uno zip: oltre, niente estrazione in memoria
// Decodifiche intere oltre kPvBigPx: una alla volta, anche con più thread di miniature (memoria)
static const uint64_t kPvBigPx = 16000000;
static SRWLOCK g_pvBigLock = SRWLOCK_INIT;

// Riferimento COM che si rilascia da solo
template <class C> struct ComRef {
    C* p = nullptr;
    ~ComRef() { if (p) p->Release(); }
    C* operator->() const { return p; }
    C** put() { if (p) { p->Release(); p = nullptr; } return &p; }
    void** putv() { return (void**)put(); }
};

// --- tipi di file ---------------------------------------------------------------------------
static bool extIn(const wchar_t* ext, const wchar_t* const* list) {
    for (int i = 0; list[i]; i++) if (!_wcsicmp(ext, list[i])) return true;
    return false;
}

// Formati che WIC legge (WebP, HEIC, AVIF solo con il codec di Windows: senza, si vedono le informazioni)
static const wchar_t* const kImgExt[] = { L".png", L".jpg", L".jpeg", L".jpe", L".jfif", L".gif", L".bmp", L".dib",
    L".tif", L".tiff", L".ico", L".webp", L".heic", L".heif", L".avif", L".jxr", L".wdp", L".hdp", nullptr };
static const wchar_t* const kTextExt[] = { L".txt", L".log", L".ini", L".cfg",
    L".conf", L".toml", L".yaml", L".yml", L".csv", L".tsv", L".c", L".h", L".cpp", L".hpp", L".cc",
    L".cxx", L".hh", L".inl", L".cs", L".java", L".kt", L".js", L".mjs", L".cjs", L".ts", L".tsx", L".jsx", L".py", L".rb",
    L".go", L".rs", L".swift", L".php", L".pl", L".lua", L".sh", L".bash", L".ps1", L".psm1", L".bat", L".cmd", L".sql",
    L".html", L".htm", L".css", L".scss", L".less", L".hlsl", L".glsl", L".vue", L".gitignore", L".gitattributes",
    L".editorconfig", L".env", L".properties", L".reg", L".srt", L".vtt", L".nfo", L".diff", L".patch", L".tex", L".rst",
    L".asm", L".cmake", L".sln", L".inf", L".url", L".m3u", nullptr };
// Testi che l'anteprima formattata colora (A.prevFormat), anche loro testo: decide l'estensione, non il
// contenuto (un .txt con dentro un JSON resta testo semplice). Le estensioni dell'XML scelte con Zyruel
static const wchar_t* const kJsonExt[] = { L".json", L".jsonc", nullptr };
static const wchar_t* const kXmlExt[] = { L".xml", L".xaml", L".svg", L".config", L".manifest", L".csproj", L".vcxproj",
    L".vbproj", L".fsproj", L".props", L".targets", L".filters", L".resx", L".nuspec", L".natvis", L".xsd", L".xsl",
    L".xslt", L".plist", L".xlf", nullptr };
// Il Markdown con l'anteprima formattata non si colora: si legge formattato (pvMd)
static const wchar_t* const kMdExt[] = { L".md", L".markdown", nullptr };
static const wchar_t* const kBinExt[] = { L".exe", L".dll", L".sys", L".msi", L".zip", L".7z", L".rar", L".gz", L".tar",
    L".xz", L".bz2", L".zst", L".iso", L".img", L".vhd", L".vhdx", L".pdf", L".doc", L".docx", L".xls", L".xlsx", L".ppt",
    L".pptx", L".odt", L".ods", L".mp3", L".wav", L".flac", L".ogg", L".m4a", L".aac", L".mp4", L".mkv", L".avi", L".mov",
    L".wmv", L".webm", L".ttf", L".otf", L".woff", L".woff2", L".pdb", L".obj", L".lib", L".bin", L".dat", L".db",
    L".sqlite", L".jar", L".class", L".pyc", L".psd", L".lnk", L".cab", L".apk", nullptr };

// 1: testo, -1: binario, 0: da capire leggendo i primi byte
static int pvTextKind(const wchar_t* ext) {
    if (!ext) return 0;
    if (extIn(ext, kTextExt) || extIn(ext, kJsonExt) || extIn(ext, kXmlExt) || extIn(ext, kMdExt)) return 1;
    if (extIn(ext, kBinExt)) return -1;
    return 0;
}

static const wchar_t* pvFormatName(const wchar_t* ext) {
    if (!ext) return L"";
    if (!_wcsicmp(ext, L".jpg") || !_wcsicmp(ext, L".jpeg") || !_wcsicmp(ext, L".jpe") || !_wcsicmp(ext, L".jfif")) return L"JPEG";
    if (!_wcsicmp(ext, L".tif") || !_wcsicmp(ext, L".tiff")) return L"TIFF";
    if (!_wcsicmp(ext, L".heic") || !_wcsicmp(ext, L".heif")) return L"HEIF";
    if (!_wcsicmp(ext, L".jxr") || !_wcsicmp(ext, L".wdp") || !_wcsicmp(ext, L".hdp")) return L"JPEG XR";
    if (!_wcsicmp(ext, L".png")) return L"PNG";
    if (!_wcsicmp(ext, L".gif")) return L"GIF";
    if (!_wcsicmp(ext, L".bmp") || !_wcsicmp(ext, L".dib")) return L"BMP";
    if (!_wcsicmp(ext, L".ico")) return L"ICO";
    if (!_wcsicmp(ext, L".webp")) return L"WebP";
    if (!_wcsicmp(ext, L".avif")) return L"AVIF";
    return L"";
}

// --- pixel ----------------------------------------------------------------------------------
// Lato lungo nel riquadro bw × bh, senza mai ingrandire
static void pvFit(int w, int h, int bw, int bh, int& fw, int& fh) {
    double k = std::min(1.0, std::min((double)std::max(1, bw) / w, (double)std::max(1, bh) / h));
    fw = std::max(1, (int)lround(w * k));
    fh = std::max(1, (int)lround(h * k));
}

static void pvUnpremultiply(std::vector<uint32_t>& px) {
    for (uint32_t& p : px) {
        uint32_t a = p >> 24;
        if (a == 255) continue;
        if (!a) { p = 0; continue; }
        uint32_t r = std::min(255u, ((p >> 16) & 255) * 255 / a), g = std::min(255u, ((p >> 8) & 255) * 255 / a),
                 b = std::min(255u, (p & 255) * 255 / a);
        p = a << 24 | r << 16 | g << 8 | b;
    }
}

// Orientamento EXIF (1–8) applicato all'immagine già ridotta: (X, Y) nel risultato viene da (x, y)
static void pvOrient(std::vector<uint32_t>& px, int& w, int& h, int o) {
    if (o <= 1 || o > 8) return;
    int W = o >= 5 ? h : w, H = o >= 5 ? w : h;
    std::vector<uint32_t> d((size_t)W * H);
    for (int Y = 0; Y < H; Y++)
        for (int X = 0; X < W; X++) {
            int x, y;
            switch (o) {
            case 2:  x = w - 1 - X; y = Y; break;             // specchiata
            case 3:  x = w - 1 - X; y = h - 1 - Y; break;     // capovolta
            case 4:  x = X; y = h - 1 - Y; break;             // specchiata in verticale
            case 5:  x = Y; y = X; break;                     // trasposta
            case 6:  x = Y; y = h - 1 - X; break;             // ruotata di 90° in senso orario
            case 7:  x = w - 1 - Y; y = h - 1 - X; break;     // trasversa
            default: x = w - 1 - Y; y = X; break;             // 8: ruotata di 90° in senso antiorario
            }
            d[(size_t)Y * W + X] = px[(size_t)y * w + x];
        }
    px.swap(d);
    w = W; h = H;
}

// Riduzione con la media dei pixel, pesata con l'alfa (ingresso e uscita non premoltiplicati)
static void pvScaleDown(const uint32_t* src, int sw, int sh, int stride, std::vector<uint32_t>& dst, int dw, int dh) {
    dst.assign((size_t)dw * dh, 0);
    for (int y = 0; y < dh; y++) {
        int y0 = y * sh / dh, y1 = std::max(y0 + 1, (y + 1) * sh / dh);
        for (int x = 0; x < dw; x++) {
            int x0 = x * sw / dw, x1 = std::max(x0 + 1, (x + 1) * sw / dw);
            uint64_t a = 0, r = 0, g = 0, b = 0;
            for (int yy = y0; yy < y1; yy++)
                for (int xx = x0; xx < x1; xx++) {
                    uint32_t p = src[(size_t)yy * stride + xx], pa = p >> 24;
                    a += pa; r += ((p >> 16) & 255) * pa; g += ((p >> 8) & 255) * pa; b += (p & 255) * pa;
                }
            if (!a) continue;
            uint64_t n = (uint64_t)(y1 - y0) * (x1 - x0);
            dst[(size_t)y * dw + x] = (uint32_t)(a / n) << 24 | (uint32_t)(r / a) << 16 | (uint32_t)(g / a) << 8 | (uint32_t)(b / a);
        }
    }
}

// --- lavoro sul thread ----------------------------------------------------------------------
// Icona grande della shell (SHIL_JUMBO), ritagliata sul disegno e ridotta a iconPx: per i file
// senza anteprima, le unità e (in griglia) le cartelle. Le icone che non hanno la misura grande la shell le mette in un
// angolo di 256 px: il ritaglio le riporta alla loro misura (non si ingrandiscono).
static void pvBigIcon(const PvReq& r, PvRes& o) {
    // Come i thread delle icone (iconThread): finché il thread IQ_EXT non ha fatto la prima
    // SHGetFileInfo, una chiamata insieme alla sua fallisce (all'avvio con l'anteprima aperta
    // restava senza icona; prove\icona-grande-prova.cpp: 40 processi su 40 senza l'attesa, 0 con).
    WaitForSingleObject(IS.shellReady, INFINITE);
    const wchar_t* ext = fileExt(r.path);
    bool dir = r.icon == ICON_DIR, real = r.icon == ICON_REAL;
    std::wstring fake = dir ? std::wstring(L"cartella") : std::wstring(L"file") + (ext ? ext : L"");
    SHFILEINFOW sfi = {};
    if (!SHGetFileInfoW(real ? r.path.c_str() : fake.c_str(), real ? 0 : dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi),
                        SHGFI_SYSICONINDEX | (real ? 0 : SHGFI_USEFILEATTRIBUTES)))
        return;
    IImageList* il = nullptr;
    if (FAILED(SHGetImageList(SHIL_JUMBO, kIidImageList, (void**)&il)) || !il) return;
    HICON hi = nullptr;
    il->GetIcon(sfi.iIcon, ILD_TRANSPARENT, &hi);
    il->Release();
    if (!hi) return;
    const int S = kPvIconSrc;
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = S;
    bi.bmiHeader.biHeight = -S;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    uint32_t* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&bits, nullptr, 0);
    std::vector<uint32_t> big;
    if (bmp) {
        HGDIOBJ old = SelectObject(dc, bmp);
        iconRaster(dc, bits, S, hi, big);
        SelectObject(dc, old);
        DeleteObject(bmp);
    }
    DeleteDC(dc);
    DestroyIcon(hi);
    if (big.empty()) return;
    int x0 = S, y0 = S, x1 = -1, y1 = -1;
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++)
            if (big[(size_t)y * S + x] >> 24) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    if (x1 < 0) return;
    int cw = x1 - x0 + 1, ch = y1 - y0 + 1, fw, fh;
    pvFit(cw, ch, r.iconPx, r.iconPx, fw, fh);
    const uint32_t* src = big.data() + (size_t)y0 * S + x0;
    if (fw == cw && fh == ch) {
        o.px.resize((size_t)cw * ch);
        for (int y = 0; y < ch; y++) memcpy(&o.px[(size_t)y * cw], src + (size_t)y * S, (size_t)cw * 4);
    } else {
        pvScaleDown(src, cw, ch, S, o.px, fw, fh);
    }
    o.w = fw; o.h = fh;
}

// Orientamento EXIF di una foto (1 se non c'è)
static int pvOrientation(IWICBitmapFrameDecode* fr) {
    ComRef<IWICMetadataQueryReader> q;
    if (FAILED(fr->GetMetadataQueryReader(q.put()))) return 1;
    for (const wchar_t* key : { L"/app1/ifd/{ushort=274}", L"/ifd/{ushort=274}" }) { // JPEG, TIFF
        PROPVARIANT v;
        PropVariantInit(&v);
        if (SUCCEEDED(q->GetMetadataByName(key, &v))) {
            int o = v.vt == VT_UI2 ? v.uiVal : 1;
            PropVariantClear(&v);
            if (o >= 1 && o <= 8) return o;
        }
    }
    return 1;
}

// Immagine con WIC, ridotta a r.boxW × r.boxH. false: non decodificabile (si mostrano le informazioni)
static bool pvImage(const PvReq& r, PvRes& o, const wchar_t* ext) {
    double t0 = nowMs();
    ComRef<IWICImagingFactory> f;
    HRESULT hr = CoCreateInstance(kClsidWic, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), f.putv());
    // La prima volta nel processo si carica la DLL: si misura quella, chiunque la chieda per primo
    // (anteprima o miniature della griglia). Scritto una volta sola da quel thread, letto da F12.
    static volatile LONG wicLoaded = 0;
    if (InterlockedExchange(&wicLoaded, 1) == 0) g_wicFirstMs = nowMs() - t0;
    if (FAILED(hr)) return false;
    double t1 = nowMs();
    // Dentro uno zip: il file estratto in memoria e decodificato da lì (zip.cpp)
    size_t alen = 0;
    std::string mem;
    ComRef<IWICStream> ws;
    HANDLE fh = INVALID_HANDLE_VALUE;
    if (zipInside(r.path, alen)) {
        uint64_t size = 0;
        if (zipReadMem(r.path, alen, kPvZipMax, mem, &size, pvCancelThunk, (void*)&r) != ZE_OK || mem.size() < size)
            return false; // troppo grande o non estraibile: le informazioni
        if (FAILED(f->CreateStream(ws.put())) || FAILED(ws->InitializeFromMemory((BYTE*)&mem[0], (DWORD)mem.size()))) return false;
    } else {
        // Aperto da noi, con tutte le condivisioni: anche un file che un altro programma sta scrivendo
        fh = CreateFileW(longPath(r.path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         nullptr, OPEN_EXISTING, 0, nullptr);
        if (fh == INVALID_HANDLE_VALUE) { o.err = GetLastError(); return false; }
    }
    struct Closer { HANDLE h; ~Closer() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); } } closer{ fh }; // dopo gli oggetti WIC che lo usano
    ComRef<IWICBitmapDecoder> dec;
    HRESULT hd = ws.p ? f->CreateDecoderFromStream(ws.p, nullptr, WICDecodeMetadataCacheOnDemand, dec.put())
                      : f->CreateDecoderFromFileHandle((ULONG_PTR)fh, nullptr, WICDecodeMetadataCacheOnDemand, dec.put());
    if (FAILED(hd)) return false;
    UINT frames = 0, pick = 0;
    dec->GetFrameCount(&frames);
    if (frames > 1 && !_wcsicmp(ext, L".ico")) { // icona: la misura più grande
        UINT best = 0;
        for (UINT i = 0; i < frames && i < 32; i++) {
            ComRef<IWICBitmapFrameDecode> fi;
            UINT w = 0, h = 0;
            if (SUCCEEDED(dec->GetFrame(i, fi.put())) && SUCCEEDED(fi->GetSize(&w, &h)) && w * h > best) { best = w * h; pick = i; }
        }
    }
    ComRef<IWICBitmapFrameDecode> fr;
    if (FAILED(dec->GetFrame(pick, fr.put()))) return false;
    UINT w = 0, h = 0;
    if (FAILED(fr->GetSize(&w, &h)) || !w || !h) return false;
    int orient = pvOrientation(fr.p);
    bool swap = orient >= 5;
    o.imgW = (int)(swap ? h : w);
    o.imgH = (int)(swap ? w : h);
    o.format = pvFormatName(ext);
    int fw, fhh;
    pvFit(o.imgW, o.imgH, r.boxW, r.boxH, fw, fhh);
    UINT sw = (UINT)(swap ? fhh : fw), sh = (UINT)(swap ? fw : fhh); // misura finale, prima di orientare
    IWICBitmapSource* src = fr.p;
    UINT cw = w, ch = h;
    // JPEG: il decodificatore riduce da solo (1/2, 1/4, 1/8) senza decodificare l'immagine intera
    ComRef<IWICBitmapSourceTransform> st;
    ComRef<IWICBitmap> reduced;
    if ((w >= sw * 2 || h >= sh * 2) && SUCCEEDED(fr->QueryInterface(__uuidof(IWICBitmapSourceTransform), st.putv()))) {
        UINT d = 8;
        while (d > 1 && ((w + d - 1) / d < sw || (h + d - 1) / d < sh)) d /= 2;
        UINT tw = (w + d - 1) / d, th = (h + d - 1) / d;
        WICPixelFormatGUID pf = kWicBGRA;
        if (d > 1 && SUCCEEDED(st->GetClosestSize(&tw, &th)) && SUCCEEDED(st->GetClosestPixelFormat(&pf)) &&
            tw >= sw && th >= sh && tw < w) {
            UINT bpp = (pf == kWicBGRA || pf == kWicBGR32 || pf == kWicPBGRA) ? 4 : pf == kWicBGR24 ? 3 : 0;
            if (bpp && !pvCancelled(r)) {
                UINT stride = (tw * bpp + 3) & ~3u;
                std::vector<uint8_t> buf((size_t)stride * th);
                if (SUCCEEDED(st->CopyPixels(nullptr, tw, th, &pf, WICBitmapTransformRotate0, stride, (UINT)buf.size(), buf.data())) &&
                    SUCCEEDED(f->CreateBitmapFromMemory(tw, th, pf, stride, (UINT)buf.size(), buf.data(), reduced.put()))) {
                    src = reduced.p;
                    cw = tw; ch = th;
                }
            }
        }
    }
    if ((uint64_t)cw * ch > kPvImgMaxPx) { o.tooBig = true; return false; }
    if (pvCancelled(r)) return false;
    struct BigLock { bool on; BigLock(bool b) : on(b) { if (on) AcquireSRWLockExclusive(&g_pvBigLock); } ~BigLock() { if (on) ReleaseSRWLockExclusive(&g_pvBigLock); } }
        big((uint64_t)cw * ch > kPvBigPx);
    if (big.on && pvCancelled(r)) return false;
    ComRef<IWICFormatConverter> cv;
    if (FAILED(f->CreateFormatConverter(cv.put())) ||
        FAILED(cv->Initialize(src, kWicPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
        return false;
    IWICBitmapSource* last = cv.p;
    ComRef<IWICBitmapScaler> sc; // la riduzione si fa premoltiplicata: niente aloni scuri sui bordi trasparenti
    if (cw != sw || ch != sh) {
        if (FAILED(f->CreateBitmapScaler(sc.put())) || FAILED(sc->Initialize(cv.p, sw, sh, WICBitmapInterpolationModeFant)))
            return false;
        last = sc.p;
    }
    std::vector<uint32_t> px((size_t)sw * sh);
    if (FAILED(last->CopyPixels(nullptr, sw * 4, (UINT)(px.size() * 4), (BYTE*)px.data()))) return false;
    pvUnpremultiply(px);
    int ow = (int)sw, oh = (int)sh;
    pvOrient(px, ow, oh, orient);
    o.px.swap(px);
    o.w = ow; o.h = oh;
    o.kind = PV_IMAGE;
    o.decodeMs = nowMs() - t1;
    return true;
}

// Legge fino a want byte (a pezzi: una richiesta superata smette prima). false se superata o in errore
static bool pvReadUpTo(HANDLE f, std::string& buf, size_t want, const PvReq& r) {
    size_t have = buf.size();
    buf.resize(want);
    while (have < want) {
        if (pvCancelled(r)) return false;
        DWORD got = 0, chunk = (DWORD)std::min<size_t>(want - have, 64 * 1024);
        if (!ReadFile(f, &buf[have], chunk, &got, nullptr)) { buf.resize(have); return false; }
        if (!got) break;
        have += got;
    }
    buf.resize(have);
    return true;
}

enum { ENC_BINARY, ENC_UTF8BOM, ENC_UTF16LE, ENC_UTF16BE, ENC_UTF8, ENC_ASCII, ENC_ANSI };

// Codifica del testo, o ENC_BINARY. complete: il buffer è tutto il file (altrimenti una sequenza
// UTF-8 tagliata alla fine non conta come errore)
static int pvEncoding(const uint8_t* p, size_t n, bool complete) {
    if (n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) return ENC_UTF8BOM;
    if (n >= 2 && p[0] == 0xFF && p[1] == 0xFE) return ENC_UTF16LE;
    if (n >= 2 && p[0] == 0xFE && p[1] == 0xFF) return ENC_UTF16BE;
    size_t m = std::min(n, (size_t)kPvSniff);
    // UTF-16 senza BOM: un testo in alfabeto latino ha uno zero in quasi ogni byte dispari (o pari)
    if (m >= 16) {
        size_t z0 = 0, z1 = 0, half = m / 2;
        for (size_t i = 0; i + 1 < m; i += 2) { z0 += !p[i]; z1 += !p[i + 1]; }
        if (z1 * 10 > half * 4 && z0 * 20 < half) return ENC_UTF16LE;
        if (z0 * 10 > half * 4 && z1 * 20 < half) return ENC_UTF16BE;
    }
    // Binario: uno zero, o più del 5% di caratteri di controllo
    size_t ctl = 0;
    for (size_t i = 0; i < m; i++) {
        uint8_t c = p[i];
        if (!c) return ENC_BINARY;
        if (c < 0x20 && c != '\t' && c != '\n' && c != '\r' && c != 0x0C && c != 0x1B) ctl++;
    }
    if (ctl * 20 > m) return ENC_BINARY;
    // UTF-8 valido (sequenze più lunghe del necessario e surrogati non lo sono)? Altrimenti ANSI.
    bool ascii = true;
    for (size_t i = 0; i < n;) {
        uint8_t c = p[i];
        if (c < 0x80) { i++; continue; }
        ascii = false;
        size_t len = (c >= 0xC2 && c <= 0xDF) ? 2 : (c >= 0xE0 && c <= 0xEF) ? 3 : (c >= 0xF0 && c <= 0xF4) ? 4 : 0;
        if (!len) return ENC_ANSI;
        if (i + len > n) return complete ? ENC_ANSI : ENC_UTF8; // tagliata dalla lettura
        for (size_t j = 1; j < len; j++) if ((p[i + j] & 0xC0) != 0x80) return ENC_ANSI;
        uint8_t c1 = p[i + 1];
        if ((c == 0xE0 && c1 < 0xA0) || (c == 0xED && c1 >= 0xA0) || (c == 0xF0 && c1 < 0x90) || (c == 0xF4 && c1 >= 0x90))
            return ENC_ANSI;
        i += len;
    }
    return ascii ? ENC_ASCII : ENC_UTF8;
}

// Testo decodificato → righe: a capo di Windows, Unix e Mac; righe troppo lunghe spezzate a
// kPvLineMax (lì non c'è un a capo). Il testo resta com'è, senza copie: tabulazioni e caratteri
// di controllo li trasforma il disegno (monoAdv)
static void pvLines(std::wstring& w, PvRes& o) {
    o.text.swap(w);
    const wchar_t* t = o.text.c_str();
    size_t n = o.text.size();
    o.lines.push_back(0);
    int col = 0, newlines = 0;
    bool lastNewline = false;
    for (size_t i = 0; i < n; i++) {
        wchar_t c = t[i];
        if (c == L'\r' || c == L'\n') {
            if (c == L'\r' && i + 1 < n && t[i + 1] == L'\n') i++;
            o.lines.push_back((uint32_t)(i + 1));
            col = 0;
            newlines++;
            lastNewline = true;
            continue;
        }
        lastNewline = false;
        if (col >= kPvLineMax && !(c >= 0xDC00 && c <= 0xDFFF)) { o.lines.push_back((uint32_t)i); col = 0; } // non in mezzo a una coppia
        col++;
    }
    // "a\nb\n" sono due righe, non tre
    if (o.lines.size() > 1 && o.lines.back() == n && !o.truncated) o.lines.pop_back();
    o.lineCount = newlines + 1 - (lastNewline && newlines > 0 ? 1 : 0);
}

// Testo. known: estensione di testo; altrimenti si guarda prima l'inizio. false: non è testo
static bool pvText(const PvReq& r, PvRes& o, bool known) {
    double t0 = nowMs();
    uint64_t size = 0;
    std::string buf;
    bool ok;
    int enc;
    size_t alen = 0;
    if (zipInside(r.path, alen)) { // dentro uno zip: l'inizio del file, estratto in memoria (zip.cpp)
        ok = zipReadMem(r.path, alen, kPvTextMax, buf, &size, pvCancelThunk, (void*)&r) == ZE_OK;
        enc = ok ? pvEncoding((const uint8_t*)buf.data(), buf.size(), buf.size() >= size) : ENC_BINARY;
    } else {
        HANDLE f = CreateFileW(longPath(r.path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                               nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (f == INVALID_HANDLE_VALUE) { o.err = GetLastError(); return false; }
        LARGE_INTEGER sz = {};
        GetFileSizeEx(f, &sz);
        size = (uint64_t)sz.QuadPart;
        size_t limit = (size_t)std::min<uint64_t>(size, kPvTextMax);
        ok = pvReadUpTo(f, buf, known ? limit : std::min(limit, (size_t)kPvSniff), r);
        enc = ok ? pvEncoding((const uint8_t*)buf.data(), buf.size(), buf.size() >= size) : ENC_BINARY;
        if (ok && enc != ENC_BINARY && buf.size() < limit) { // sembra testo: il resto, fino al limite
            ok = pvReadUpTo(f, buf, limit, r);
            if (ok) enc = pvEncoding((const uint8_t*)buf.data(), buf.size(), buf.size() >= size);
        }
        CloseHandle(f);
    }
    o.readMs = nowMs() - t0;
    if (!ok || enc == ENC_BINARY) return false;
    double t1 = nowMs();
    o.truncated = buf.size() < size;
    o.fileSize = size;
    const char* p = buf.data();
    size_t n = buf.size();
    std::wstring w;
    switch (enc) {
    case ENC_UTF16LE: case ENC_UTF16BE: {
        size_t off = (n >= 2 && ((uint8_t)p[0] == 0xFF || (uint8_t)p[0] == 0xFE) && ((uint8_t)p[1] == 0xFE || (uint8_t)p[1] == 0xFF)) ? 2 : 0;
        w.resize((n - off) / 2);
        for (size_t i = 0; i < w.size(); i++) {
            uint8_t a = (uint8_t)p[off + i * 2], b = (uint8_t)p[off + i * 2 + 1];
            w[i] = (wchar_t)(enc == ENC_UTF16LE ? (a | b << 8) : (b | a << 8));
        }
        if (o.truncated && !w.empty() && w.back() >= 0xD800 && w.back() <= 0xDBFF) w.pop_back(); // coppia tagliata
        o.enc = enc == ENC_UTF16LE ? L"UTF-16 LE" : L"UTF-16 BE";
        break;
    }
    case ENC_ANSI: {
        int k = MultiByteToWideChar(CP_ACP, 0, p, (int)n, nullptr, 0);
        w.resize((size_t)k);
        if (k) MultiByteToWideChar(CP_ACP, 0, p, (int)n, &w[0], k);
        o.enc = L"ANSI";
        break;
    }
    default: { // UTF-8 (con o senza BOM) e ASCII
        size_t off = enc == ENC_UTF8BOM ? 3 : 0;
        if (o.truncated) { // una sequenza tagliata dalla lettura non diventa un carattere sbagliato
            size_t e = n, back = 0;
            while (e > off && back < 3 && ((uint8_t)p[e - 1] & 0xC0) == 0x80) { e--; back++; }
            if (e > off && (uint8_t)p[e - 1] >= 0xC0) {
                uint8_t lead = (uint8_t)p[e - 1];
                size_t len = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : 2;
                if (back + 1 < len) n = e - 1;
            }
        }
        int k = MultiByteToWideChar(CP_UTF8, 0, p + off, (int)(n - off), nullptr, 0);
        w.resize((size_t)k);
        if (k) MultiByteToWideChar(CP_UTF8, 0, p + off, (int)(n - off), &w[0], k);
        o.enc = enc == ENC_UTF8BOM ? L"UTF-8 con BOM" : enc == ENC_ASCII ? L"ASCII" : L"UTF-8";
        break;
    }
    }
    pvLines(w, o);
    o.kind = PV_TEXT;
    o.decodeMs = nowMs() - t1;
    return true;
}

// Fine della riga L di o (in PvRes::lines), prima del suo a capo (una riga spezzata a kPvLineMax non ne ha)
static uint32_t pvLineEndOf(const PvRes& o, int L) {
    const wchar_t* t = o.text.c_str();
    uint32_t s = o.lines[(size_t)L], e = L + 1 < (int)o.lines.size() ? o.lines[(size_t)L + 1] : (uint32_t)o.text.size();
    if (e > s && t[e - 1] == L'\n') e--;
    if (e > s && t[e - 1] == L'\r') e--;
    return e;
}

// L'a capo vero (non una riga spezzata a kPvLineMax) che finisce in i: \n, o \r da solo (Mac)
static bool pvNewline(const wchar_t* t, uint32_t n, uint32_t i) {
    return t[i] == L'\n' || (t[i] == L'\r' && !(i + 1 < n && t[i + 1] == L'\n'));
}

// L'uscita di un tokenizer dell'anteprima formattata (pvJson, pvXml) in o: gli intervalli della sintassi e i nodi
struct PvSynOut {
    PvRes& o;
    int L = 0; // riga di lines che contiene l'ultimo offset chiesto a lineOf (gli offset chiesti crescono)
    explicit PvSynOut(PvRes& r) : o(r) {}
    int lineOf(uint32_t i) {
        while (L + 1 < (int)o.lines.size() && o.lines[(size_t)L + 1] <= i) L++;
        return L;
    }
    // Da at vale cls; due intervalli vicini della stessa classe sono uno
    void mark(uint32_t at, int cls) {
        if (!o.syn.empty() && (o.syn.back() & 7) == (uint32_t)cls) return;
        o.syn.push_back(at << 3 | (uint32_t)cls);
    }
    // I nodi arrivano quando si chiudono (prima quelli dentro): in ordine di riga, e per ogni riga
    // quello che comincia prima (in "[{" l'array, che contiene l'oggetto)
    void done() {
        std::sort(o.nodes.begin(), o.nodes.end(), [](const PvNode& a, const PvNode& b) { return a.line != b.line ? a.line < b.line : a.open < b.open; });
        o.nodes.erase(std::unique(o.nodes.begin(), o.nodes.end(), [](const PvNode& a, const PvNode& b) { return a.line == b.line; }), o.nodes.end());
        o.nodes.shrink_to_fit();
        o.syn.shrink_to_fit();
    }
};

// JSON (e JSONC, con i commenti) già in righe → classi della sintassi e nodi richiudibili, in un
// passaggio. Non controlla che il JSON sia valido: un testo sbagliato o tagliato a kPvTextMax si colora
// fin dove si capisce (una parola che non è JSON resta SYN_PLAIN) e i nodi non chiusi non si chiudono.
static void pvJson(PvRes& o) {
    const wchar_t* t = o.text.c_str();
    uint32_t n = (uint32_t)o.text.size();
    struct Frame { uint32_t open; int line, nl; uint32_t items; bool obj, wantKey; };
    std::vector<Frame> st;
    PvSynOut out(o);
    int nl = 0; // a capo veri visti
    auto lineOf = [&](uint32_t i) { return out.lineOf(i); };
    auto mark = [&](uint32_t at, int cls) { out.mark(at, cls); };
    auto newline = [&](uint32_t i) { return pvNewline(t, n, i); };
    auto value = [&] { if (!st.empty() && !st.back().obj) st.back().items++; }; // un valore conta in un array
    for (uint32_t i = 0; i < n;) {
        wchar_t c = t[i];
        if (newline(i)) { nl++; i++; continue; }
        if (c == L' ' || c == L'\t' || c == L'\r') { i++; continue; } // gli spazi restano della classe di prima
        if (c == L'"') { // stringa o chiave, fino alle virgolette (le sequenze con \ saltate) o alla fine della riga
            bool key = !st.empty() && st.back().obj && st.back().wantKey;
            mark(i, key ? SYN_KEY : SYN_STRING);
            if (key) { st.back().items++; st.back().wantKey = false; } else value();
            for (i++; i < n && t[i] != L'"' && t[i] != L'\n' && t[i] != L'\r'; i++)
                if (t[i] == L'\\' && i + 1 < n && t[i + 1] != L'\n' && t[i + 1] != L'\r') i++;
            if (i < n && t[i] == L'"') i++;
            continue;
        }
        if (c == L'/' && i + 1 < n && (t[i + 1] == L'/' || t[i + 1] == L'*')) { // commento (JSONC)
            mark(i, SYN_COMMENT);
            if (t[i + 1] == L'/') {
                while (i < n && t[i] != L'\n' && t[i] != L'\r') i++;
            } else {
                for (i += 2; i < n && !(t[i] == L'*' && i + 1 < n && t[i + 1] == L'/'); i++)
                    if (newline(i)) nl++;
                i = std::min(n, i + 2);
            }
            continue;
        }
        if (c == L'{' || c == L'[') {
            mark(i, SYN_PUNCT);
            value();
            st.push_back({ i, lineOf(i), nl, 0, c == L'{', c == L'{' });
            i++;
            continue;
        }
        if (c == L'}' || c == L']') {
            mark(i, SYN_PUNCT);
            if (!st.empty()) {
                Frame f = st.back();
                st.pop_back();
                if (nl > f.nl) o.nodes.push_back({ f.line, lineOf(i), f.open, i, f.items, false }); // va a capo
            }
            i++;
            continue;
        }
        if (c == L',' || c == L':') {
            mark(i, SYN_PUNCT);
            if (c == L',' && !st.empty() && st.back().obj) st.back().wantKey = true;
            i++;
            continue;
        }
        // Una parola fino al prossimo separatore: numero, true/false/null o qualcosa che non è JSON
        uint32_t s = i;
        while (i < n && !wcschr(L" \t\r\n,:{}[]\"/", t[i])) i++;
        if (i == s) i++; // una / da sola
        int cls = SYN_PLAIN;
        if (c == L'-' || c == L'+' || c == L'.' || (c >= L'0' && c <= L'9')) cls = SYN_NUMBER;
        else if ((i - s == 4 && (!wcsncmp(t + s, L"true", 4) || !wcsncmp(t + s, L"null", 4))) ||
                 (i - s == 5 && !wcsncmp(t + s, L"false", 5))) cls = SYN_LITERAL;
        mark(s, cls);
        value();
    }
    out.done();
}

// XML già in righe → classi della sintassi e nodi richiudibili (gli elementi che vanno a capo), in un
// passaggio. Non controlla che l'XML sia valido: un testo sbagliato o tagliato a kPvTextMax si colora fin
// dove si capisce. Un tag che chiude chiude l'elemento aperto più vicino con lo stesso nome (quelli aperti
// dentro e mai chiusi non diventano nodi); uno senza elemento aperto si colora e basta. Dichiarazioni
// (<?xml …?>, <!DOCTYPE …>) come un tag, senza nodo; DTD e schema non si leggono.
static void pvXml(PvRes& o) {
    const wchar_t* t = o.text.c_str();
    uint32_t n = (uint32_t)o.text.size();
    o.xml = true;
    PvSynOut out(o);
    // Un elemento aperto: cut il PvNode::open, name e nameLen il nome nel testo, line e nl la riga e
    // gli a capo veri prima del suo "<"
    struct Frame { uint32_t cut, name, nameLen, items; int line, nl; };
    std::vector<Frame> st;
    uint32_t nc = 0;
    int nl = 0; // a capo veri prima di nc (gli offset chiesti crescono)
    auto nlTo = [&](uint32_t i) { for (; nc < i; nc++) if (pvNewline(t, n, nc)) nl++; return nl; };
    // Un pezzo di testo (testo, entità e CDATA tra due tag) è una voce dell'elemento: si conta una volta
    bool inText = false;
    auto textPiece = [&] { if (!inText && !st.empty()) st.back().items++; inText = true; };
    auto space = [](wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; };
    auto at = [&](uint32_t i, const wchar_t* s) { size_t k = wcslen(s); return i + k <= n && !wcsncmp(t + i, s, k); };
    auto find = [&](uint32_t i, const wchar_t* s) { // il primo s da i, o n
        size_t k = wcslen(s);
        for (; i + k <= n; i++) if (t[i] == s[0] && !wcsncmp(t + i, s, k)) return i;
        return n;
    };
    // Fine di un nome (di tag o di attributo) che comincia in i; lo zero lo ferma (wcschr lo trova)
    auto nameEnd = [&](uint32_t i) { while (i < n && !wcschr(L" \t\r\n<>/=\"'?", t[i])) i++; return i; };
    // Gli attributi di un tag da i, fino a ">" (1), "/>" o "?>" (2); 0 se il tag non finisce (un "<" o la
    // fine del testo). gt: l'offset di ">"
    auto attrs = [&](uint32_t& i, uint32_t& gt) {
        while (i < n) {
            wchar_t c = t[i];
            if (space(c)) { i++; continue; }
            if (c == L'<') return 0;
            if (c == L'>') { out.mark(i, SYN_PUNCT); gt = i++; return 1; }
            if ((c == L'/' || c == L'?') && i + 1 < n && t[i + 1] == L'>') { out.mark(i, SYN_PUNCT); gt = i + 1; i += 2; return 2; }
            if (c == L'"' || c == L'\'') { // valore, anche su più righe; non contiene "<": senza la virgoletta finisce lì
                out.mark(i, SYN_STRING);
                for (i++; i < n && t[i] != c && t[i] != L'<'; i++) {}
                if (i < n && t[i] == c) i++;
                continue;
            }
            uint32_t e = nameEnd(i);
            if (e > i) { out.mark(i, SYN_ATTR); i = e; }
            else { out.mark(i, SYN_PUNCT); i++; } // "=" e i segni fuori posto
        }
        return 0;
    };
    for (uint32_t i = 0; i < n;) {
        wchar_t c = t[i];
        if (c == L'<' && at(i, L"<!--")) { // commento, anche su più righe
            out.mark(i, SYN_COMMENT);
            i = std::min(n, find(i + 4, L"-->") + 3);
            continue;
        }
        if (c == L'<' && at(i, L"<![CDATA[")) { // testo com'è: i segni in C_DIM, il contenuto come testo
            out.mark(i, SYN_PUNCT);
            uint32_t e = find(i + 9, L"]]>");
            if (e > i + 9) out.mark(i + 9, SYN_PLAIN);
            if (e < n) out.mark(e, SYN_PUNCT);
            textPiece();
            i = std::min(n, e + 3);
            continue;
        }
        if (c == L'<' && i + 1 < n && (t[i + 1] == L'?' || t[i + 1] == L'!')) { // dichiarazione: come un tag
            out.mark(i, SYN_PUNCT);
            uint32_t e = nameEnd(i + 2), gt = 0;
            if (e > i + 2) out.mark(i + 2, SYN_TAG);
            i = e;
            attrs(i, gt);
            continue;
        }
        if (c == L'<' && i + 1 < n && t[i + 1] == L'/') { // tag che chiude
            uint32_t lt = i, s = i + 2, e = nameEnd(s);
            out.mark(lt, SYN_PUNCT);
            if (e > s) out.mark(s, SYN_TAG);
            for (i = e; i < n && space(t[i]); i++) {}
            if (i < n && t[i] == L'>') { out.mark(i, SYN_PUNCT); i++; }
            inText = false;
            size_t k = st.size();
            while (k > 0 && !(st[k - 1].nameLen == e - s && !wcsncmp(t + st[k - 1].name, t + s, e - s))) k--;
            if (k > 0) {
                Frame f = st[k - 1];
                st.resize(k - 1);
                if (nlTo(lt) > f.nl) o.nodes.push_back({ f.line, out.lineOf(lt), f.cut, lt, f.items, false }); // va a capo
            }
            continue;
        }
        if (c == L'<') {
            uint32_t lt = i, s = i + 1, e = nameEnd(s);
            if (e > s) { // tag che apre, o che si chiude da solo ("/>")
                out.mark(lt, SYN_PUNCT);
                out.mark(s, SYN_TAG);
                if (!st.empty()) st.back().items++;
                inText = false;
                int line = out.lineOf(lt), nl0 = nlTo(lt);
                uint32_t gt = 0;
                i = e;
                if (attrs(i, gt) == 1) {
                    // Da chiuso resta il tag fino a ">", o fino alla fine della sua prima riga se va a capo
                    uint32_t cut = out.lineOf(gt) == line ? gt : pvLineEndOf(o, line) - 1;
                    st.push_back({ cut, s, e - s, 0, line, nl0 });
                }
                continue;
            }
        }
        if (c == L'&') { // entità (&amp; &#169;): fino a ";", se arriva presto
            uint32_t e = i + 1;
            while (e < n && e - i < 32 && (iswalnum(t[e]) || (t[e] && wcschr(L"#_-.:", t[e])))) e++;
            if (e > i + 1 && e < n && t[e] == L';') {
                out.mark(i, SYN_ENTITY);
                textPiece();
                i = e + 1;
                continue;
            }
        }
        // Testo fino al prossimo "<" o "&" (un "<" che non apre niente, o una "&" da sola, è testo); gli
        // spazi restano della classe di prima
        uint32_t s = i++;
        while (i < n && t[i] != L'<' && t[i] != L'&') i++;
        while (s < i && space(t[s])) s++;
        if (s < i) {
            out.mark(s, SYN_PLAIN);
            textPiece();
        }
    }
    out.done();
}

// --- Markdown letto -------------------------------------------------------------------------
// Il Markdown di CommonMark e di GitHub, semplificato: blocchi a righe (citazioni, elenchi, titoli,
// codice, linee, tabelle, HTML) e poi, dentro paragrafi e titoli, gli stili in linea (codice, link e
// immagini, indirizzi, grassetto, corsivo, barrato) con le regole di CommonMark per * e _. Non
// controlla niente: un testo sbagliato o tagliato a kPvTextMax si legge fin dove si capisce.

static const int kMdDepthMax = 64; // citazioni una dentro l'altra lette, al più (oltre, i ">" sono testo)
// Due regole di CommonMark sulle colonne, non misure del disegno (la tabulazione che si vede nel testo
// dell'anteprima è ui::PREVIEW_TAB): per i blocchi una tabulazione arriva alla colonna multipla di
// kMdTab dopo, e un rientro di kMdCode colonne oltre quello del contenitore è un codice (e il rientro
// di una recinzione ``` resta sotto)
static const int kMdTab = 4, kMdCode = 4;
// Etichetta di un riferimento ([etichetta]), al più: oltre è testo (CommonMark), e un testo pieno di
// parentesi non fa confrontare etichette sempre più lunghe
static const size_t kMdLabelMax = 999;
// Caratteri che le destinazioni dei link di un paragrafo guardano in tutto, al più, per carattere del
// paragrafo (dest). In un testo vero ogni destinazione si chiude presto e si guarda una volta: il limite
// ferma solo i testi fatti apposta, che sarebbero quadratici (secondi sul thread)
static const size_t kMdDestScan = 16;

static bool mdSpace(wchar_t c) { return c == L' ' || c == L'\t'; }
// Spazio e punteggiatura di Unicode per gli stili in linea, con l'ASCII senza chiamare il CRT (si
// guardano quasi tutti i caratteri)
static bool mdWs(wchar_t c) { return c < 128 ? c == L' ' || (c >= 9 && c <= 13) : iswspace(c) != 0; }
static bool mdPunct(wchar_t c) {
    if (c < 128) return (c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126);
    return iswpunct(c) != 0;
}

// Colonne del rientro da i (la tabulazione arriva al multiplo di kMdTab dopo), da col, finché col arriva
// a upTo: restituisce dove si ferma (senza upTo, il primo non spazio)
static uint32_t mdIndent(const wchar_t* t, uint32_t i, uint32_t e, int& col, int upTo = INT32_MAX) {
    for (; i < e && col < upTo && mdSpace(t[i]); i++) col = t[i] == L'\t' ? (col / kMdTab + 1) * kMdTab : col + 1;
    return i;
}
// Salta al più cols colonne di rientro da i (il rientro di un contenitore, dalle righe di codice)
static uint32_t mdSkipCols(const wchar_t* t, uint32_t i, uint32_t e, int cols) {
    int col = 0;
    return mdIndent(t, i, e, col, cols);
}
static bool mdHas(const wchar_t* t, uint32_t p, uint32_t e, wchar_t c) {
    for (; p < e; p++) if (t[p] == c) return true;
    return false;
}
// I ">" delle citazioni all'inizio della riga, al più maxDepth: restituisce dove comincia il contenuto
static uint32_t mdQuote(const wchar_t* t, uint32_t i, uint32_t e, int maxDepth, int& depth) {
    depth = 0;
    while (depth < maxDepth) {
        uint32_t j = i;
        for (int sp = 0; j < e && t[j] == L' ' && sp < 3; sp++) j++;
        if (j >= e || t[j] != L'>') break;
        depth++;
        i = j + 1;
        if (i < e && mdSpace(t[i])) i++;
    }
    return i;
}
// Linea: tre o più dello stesso segno tra * - _, con solo spazi in mezzo
static bool mdRule(const wchar_t* t, uint32_t p, uint32_t e) {
    if (p >= e || !wcschr(L"*-_", t[p])) return false;
    int k = 0;
    for (uint32_t i = p; i < e; i++) {
        if (t[i] == t[p]) k++;
        else if (!mdSpace(t[i])) return false;
    }
    return k >= 3;
}
// Segno di una voce di elenco in p: 1 pallino (- + *), 2 numero (1. o 1)), 0 nessuno. m1: dove finisce
// il segno; after: dove comincia il contenuto; w: le colonne dal segno al contenuto
static int mdMarker(const wchar_t* t, uint32_t p, uint32_t e, uint32_t& m1, uint32_t& after, int& w) {
    int kind = 0;
    uint32_t i = p;
    if (i < e && wcschr(L"-+*", t[i])) { i++; kind = 1; }
    else {
        while (i < e && i - p < 9 && t[i] >= L'0' && t[i] <= L'9') i++;
        if (i == p || i >= e || (t[i] != L'.' && t[i] != L')')) return 0;
        i++;
        kind = 2;
    }
    if (i < e && !mdSpace(t[i])) return 0;
    m1 = i;
    int col = 0;
    after = mdIndent(t, i, e, col);
    if (after >= e) col = 1;                            // voce vuota: il contenuto nella riga dopo
    else if (col > kMdCode) { col = 1; after = i + 1; } // contenuto rientrato di 5 o più: è codice (oltre lo spazio dopo il segno)
    w = (int)(m1 - p) + col;
    return kind;
}
// Recinzione del codice: ``` o ~~~ (anche più lunghe); la parola dopo i ``` non contiene `
static int mdFence(const wchar_t* t, uint32_t p, uint32_t e, wchar_t& ch) {
    if (p >= e || (t[p] != L'`' && t[p] != L'~')) return 0;
    ch = t[p];
    uint32_t i = p;
    while (i < e && t[i] == ch) i++;
    if (i - p < 3) return 0;
    if (ch == L'`') for (uint32_t k = i; k < e; k++) if (t[k] == L'`') return 0;
    return (int)(i - p);
}
// Riga che apre un blocco HTML (CommonMark, tipi 1–7). Il 7, un tag da solo nella riga, non interrompe
// un paragrafo (inPara)
static bool mdHtml(const wchar_t* t, uint32_t p, uint32_t e, bool inPara) {
    if (p + 1 >= e || t[p] != L'<') return false;
    wchar_t c = t[p + 1];
    if (c == L'!' || c == L'?') return true; // commento, <?…?>, <!DOCTYPE>, CDATA
    uint32_t i = p + 1;
    if (t[i] == L'/') i++;
    uint32_t n0 = i;
    while (i < e && (iswalnum(t[i]) || t[i] == L'-')) i++;
    if (i == n0 || !iswalpha(t[n0])) return false;
    if (i < e && !mdSpace(t[i]) && t[i] != L'>' && !(t[i] == L'/' && i + 1 < e && t[i + 1] == L'>')) return false;
    static const wchar_t* const kBlock[] = { L"address", L"article", L"aside", L"base", L"blockquote", L"body",
        L"caption", L"center", L"col", L"colgroup", L"dd", L"details", L"dialog", L"div", L"dl", L"dt", L"fieldset",
        L"figcaption", L"figure", L"footer", L"form", L"h1", L"h2", L"h3", L"h4", L"h5", L"h6", L"head", L"header",
        L"hr", L"html", L"iframe", L"legend", L"li", L"link", L"main", L"menu", L"nav", L"ol", L"p", L"pre",
        L"script", L"section", L"style", L"summary", L"table", L"tbody", L"td", L"textarea", L"tfoot", L"th",
        L"thead", L"title", L"tr", L"ul", nullptr };
    std::wstring name(t + n0, i - n0);
    for (wchar_t& ch : name) ch = (wchar_t)towlower(ch);
    for (int k = 0; kBlock[k]; k++) if (name == kBlock[k]) return true;
    if (inPara) return false;
    uint32_t j = e; // tipo 7: la riga finisce con il tag
    while (j > p && mdSpace(t[j - 1])) j--;
    return t[j - 1] == L'>';
}
// Le celle di una riga di tabella in [p, e), come le legge GitHub: le "|" all'inizio e alla fine non
// separano, "\|" non separa (il "\" poi lo nascondono gli stili in linea, anche dentro il codice). Di
// ogni cella il contenuto senza gli spazi intorno [s, e) e la "|" prima (bar; per la prima, s)
struct MdCell { uint32_t bar, s, e; };
static void mdCells(const wchar_t* t, uint32_t p, uint32_t e, std::vector<MdCell>& out) {
    out.clear();
    while (e > p && mdSpace(t[e - 1])) e--;
    auto isBar = [&](uint32_t i) {
        uint32_t k = i;
        while (k > p && t[k - 1] == L'\\') k--;
        return t[i] == L'|' && (i - k) % 2 == 0;
    };
    uint32_t i = p, bar = p;
    if (i < e && t[i] == L'|') i++;
    if (e > i && isBar(e - 1)) e--;
    for (;;) {
        uint32_t cs = i;
        while (i < e && !isBar(i)) i++;
        uint32_t ce = i;
        while (cs < ce && mdSpace(t[cs])) cs++;
        while (ce > cs && mdSpace(t[ce - 1])) ce--;
        out.push_back({ out.empty() ? cs : bar, cs, ce });
        if (i >= e) break;
        bar = i++;
    }
}
// Riga di separazione di una tabella (con almeno una "|"): in ogni cella solo trattini, con ":"
// facoltativi ai lati. al: l'allineamento di ogni colonna (MS_LEFT, MS_CENTER, MS_RIGHT, 0 se non è scritto)
static bool mdTableSep(const wchar_t* t, uint32_t p, uint32_t e, std::vector<MdCell>& cells, std::vector<uint16_t>& al) {
    if (!mdHas(t, p, e, L'|')) return false;
    mdCells(t, p, e, cells);
    al.clear();
    for (const MdCell& c : cells) {
        uint32_t s = c.s, f = c.e;
        bool l = s < f && t[s] == L':', r = f > s && t[f - 1] == L':';
        if (l) s++;
        if (r && f > s) f--;
        if (s >= f) return false;
        for (uint32_t i = s; i < f; i++) if (t[i] != L'-') return false;
        al.push_back((uint16_t)(l && r ? MS_CENTER : r ? MS_RIGHT : l ? MS_LEFT : 0));
    }
    return true;
}
// Etichetta di un riferimento ([Nome  Lungo] e [nome lungo] sono la stessa): minuscole, spazi uniti
static std::wstring mdLabel(const wchar_t* s, size_t n) {
    std::wstring l;
    for (size_t i = 0; i < n; i++) {
        wchar_t c = s[i];
        if (iswspace(c)) { if (!l.empty() && l.back() != L' ') l += L' '; }
        else l += (wchar_t)towlower(c);
    }
    if (!l.empty() && l.back() == L' ') l.pop_back();
    return l;
}
// Definizione di un riferimento in p: "[etichetta]: indirizzo" (le note [^1] no: il loro testo si legge)
static bool mdDef(const wchar_t* t, uint32_t p, uint32_t e, uint32_t* l0 = nullptr, uint32_t* l1 = nullptr) {
    if (p + 1 >= e || t[p] != L'[' || t[p + 1] == L'^' || t[p + 1] == L']') return false;
    uint32_t k = p + 1;
    while (k < e && t[k] != L']' && t[k] != L'[') k += t[k] == L'\\' ? 2 : 1;
    if (k + 1 >= e || t[k] != L']' || t[k + 1] != L':') return false;
    if (l0) { *l0 = p + 1; *l1 = k; }
    return true;
}

struct MdParse {
    PvRes& o;
    const wchar_t* t;
    uint32_t n;
    struct Line { uint32_t s, e, nx; };          // inizio, fine prima dell'a capo, inizio della riga dopo
    std::vector<Line> ln;
    // Etichette dei riferimenti definiti nel file: raccolte riga per riga prima dei blocchi (defs, un
    // riferimento può venire prima della sua definizione), e quelle che i blocchi trovano davvero (found:
    // non nel codice, nell'intestazione YAML, dentro un paragrafo). scanDefs: la raccolta di prima
    std::unordered_set<std::wstring> defs, found;
    bool scanDefs = true;
    // Riga di un paragrafo o di un titolo: il testo visibile [s, e) e l'a capo dopo, [e, nx); hard: va
    // a capo davvero; bs: l'a capo è una \ (nell'ultima riga torna testo)
    struct Seg { uint32_t s, e, nx; bool hard, bs; };
    enum { B_NONE, B_PARA, B_FENCE, B_ICODE, B_HTML, B_TABLE };
    int open = B_NONE, openQ = 0;
    std::vector<Seg> para;
    int paraList = 0;
    // Elenchi aperti: la colonna del contenuto delle voci (dall'inizio dopo le citazioni) e la citazione
    struct Lv { int ccol, q; };
    std::vector<Lv> ls;
    // Segno della voce che aspetta il suo primo blocco
    struct Mark { int kind = 0, list = 0, q = 0; uint32_t m0 = 0, m1 = 0; } pend, paraMark;
    // Codice recintato: segno, lunghezza, colonne da togliere, citazione ed elenco in cui sta
    wchar_t fch = 0;
    int flen = 0, fstrip = 0, fcont = 0;
    size_t fls = 0;
    int icStrip = 0;
    std::vector<size_t> icBlank;                 // righe vuote dentro un codice rientrato, in attesa
    // Righe di un blocco come nel file (codice, HTML) e di una tabella: l'a capo dopo l'ultima
    bool lineAny = false;
    uint32_t lastE = 0, lastNx = 0;
    // Tabella aperta: l'allineamento delle colonne, la riga | --- | (che non si vede), le celle di una
    // riga; inCell: gli stili in linea sono di una cella (dove "\|" è una "|" anche nel codice)
    std::vector<uint16_t> talign;
    std::vector<MdCell> cells;
    std::vector<Seg> cellSeg;
    size_t tsep = 0;
    bool inCell = false;
    // Stili in linea: il testo di un paragrafo con le righe unite da \n, l'offset nel file di ogni
    // carattere, lo stile; i \n delle unioni (joins) diventano i pezzi MS_SOFT o MS_HARD
    std::vector<wchar_t> v;
    std::vector<uint32_t> map, joins;
    std::vector<uint16_t> st;
    // Le serie di ` (con la prossima lunga uguale), le [ aperte, i * _ ~ che possono aprire, e dove
    // grassetto, corsivo e barrato cominciano (+1) e finiscono (-1). Riusati da un paragrafo all'altro:
    // allocarli a ogni paragrafo costava più degli stili
    struct Bt { size_t pos; int len; int next; };
    struct Br { size_t pos; bool img; };
    struct Dl { size_t pos; int len, orig; wchar_t ch; bool open, close; };
    std::vector<Bt> bt;
    std::vector<Br> bs;
    std::vector<Dl> ds;
    std::vector<int> dB, dI, dS;
    size_t destLeft = 0; // caratteri che le destinazioni dei link del paragrafo possono ancora guardare (dest)
    enum : uint16_t { MH = 0x8000, ML = 0x4000 }; // nascosto; letterale (non è un segno)

    explicit MdParse(PvRes& r) : o(r), t(r.text.c_str()), n((uint32_t)r.text.size()) {}

    // --- blocchi ---
    size_t begin(int kind, int list, int q, const Mark& mk, int level = 0) {
        MdBlock b = {};
        b.r0 = b.r1 = (uint32_t)o.mdRuns.size();
        b.kind = (uint8_t)kind;
        b.level = (uint8_t)level;
        b.list = (uint8_t)std::min(list, 255);
        b.quote = (uint8_t)std::min(q, 255);
        b.mark = (uint8_t)mk.kind;
        b.mk0 = mk.m0;
        b.mk1 = mk.m1;
        // Le voci di un elenco senza spazio tra loro, anche se nel file c'è una riga vuota
        b.gap = o.md.empty() ? 0 : kind == MD_HEAD ? 2 : mk.kind && list && o.md.back().list ? 0 : 1;
        o.md.push_back(b);
        lineAny = false;
        return o.md.size() - 1;
    }
    void end() { o.md.back().r1 = (uint32_t)o.mdRuns.size(); }
    Mark takePend() { Mark m = pend; pend = Mark(); return m; }
    // Una voce rimasta senza contenuto (un "-" da solo) ha comunque il suo pallino
    void flushPend() {
        if (!pend.kind) return;
        Mark m = takePend();
        begin(MD_PARA, m.list, m.q, m);
        end();
    }
    // Una riga di un blocco come nel file: prima l'a capo della riga di prima
    void lineRun(uint32_t s, uint32_t e, uint32_t nx) {
        if (lineAny && lastNx > lastE) o.mdRuns.push_back({ lastE, lastNx, MS_HARD });
        if (e > s) o.mdRuns.push_back({ s, e, 0 });
        lineAny = true;
        lastE = e;
        lastNx = nx;
    }
    Seg seg(uint32_t p, const Line& L) {
        uint32_t e = L.e;
        while (e > p && mdSpace(t[e - 1])) e--;
        Seg s = { p, e, L.nx, L.e - e >= 2, false };
        if (e > p && t[e - 1] == L'\\' && !(e - 1 > p && t[e - 2] == L'\\')) { s.e = e - 1; s.hard = s.bs = true; }
        return s;
    }
    void closePara(int kind, int level) {
        Seg& last = para.back();
        if (last.bs) last.e++; // la \ alla fine dell'ultima riga è testo
        last.hard = false;
        begin(kind, paraList, openQ, paraMark, level);
        inl(para);
        end();
        para.clear();
    }
    void close() {
        if (open == B_PARA) closePara(MD_PARA, 0);
        else if (open != B_NONE) end();
        open = B_NONE;
        icBlank.clear();
    }

    void run() {
        for (uint32_t i = 0; i <= n;) { // le righe vere: un a capo spezzato a kPvLineMax non lo è
            uint32_t s = i;
            while (i < n && t[i] != L'\n' && t[i] != L'\r') i++;
            uint32_t e = i;
            if (i < n) i += t[i] == L'\r' && i + 1 < n && t[i + 1] == L'\n' ? 2 : 1;
            else i = n + 1;
            ln.push_back({ s, e, std::min(i, n) });
        }
        for (size_t k = 0; scanDefs && k < ln.size(); k++) { // prima tutte le definizioni: un riferimento può venire prima
            const Line& L = ln[k];
            int q, col = 0;
            uint32_t p = mdIndent(t, mdQuote(t, L.s, L.e, kMdDepthMax, q), L.e, col), l0, l1;
            if (mdDef(t, p, L.e, &l0, &l1)) defs.insert(mdLabel(t + l0, l1 - l0));
        }
        size_t li = 0;
        if (ln.size() > 2 && ln[0].e - ln[0].s >= 3 && !wcsncmp(t + ln[0].s, L"---", 3) && mdRule(t, ln[0].s, ln[0].e)) {
            // Intestazione YAML: da "---" a "---" o "...", come nel file
            for (size_t k = 1; k < ln.size() && k < 1000; k++) {
                const wchar_t* s = t + ln[k].s;
                uint32_t len = ln[k].e - ln[k].s;
                if (len >= 3 && (!wcsncmp(s, L"---", 3) || !wcsncmp(s, L"...", 3)) && mdRule(t, ln[k].s, ln[k].e) == (s[0] == L'-')) {
                    begin(MD_RAW, 0, 0, Mark());
                    for (size_t j = 0; j <= k; j++) lineRun(ln[j].s, ln[j].e, ln[j].nx);
                    end();
                    li = k + 1;
                    break;
                }
            }
        }
        for (; li < ln.size(); li++) line(li);
        close();
        flushPend();
        o.md.shrink_to_fit();
        o.mdRuns.shrink_to_fit();
    }

    // Una riga che comincia un blocco: titolo #, codice recintato, linea, HTML (non il tipo 7)
    bool starts(uint32_t p, uint32_t e) {
        wchar_t ch;
        if (p < e && t[p] == L'#') {
            uint32_t i = p;
            while (i < e && t[i] == L'#') i++;
            if (i - p <= 6 && (i == e || mdSpace(t[i]))) return true;
        }
        return mdFence(t, p, e, ch) || mdRule(t, p, e) || mdHtml(t, p, e, true);
    }
    // Una riga che interrompe un paragrafo invece di continuarlo
    bool interrupts(int q, uint32_t p, uint32_t e) {
        if (q > openQ) return true;
        uint32_t m1, after;
        int w;
        if (starts(p, e)) return true;
        int k = mdMarker(t, p, e, m1, after, w);
        // Dentro un elenco ogni voce comincia un blocco; fuori, un elenco interrompe un paragrafo se la
        // voce ha del testo, e se numerata comincia da 1
        return k && (paraList || (after < e && (k == 1 || (m1 - p == 2 && t[p] == L'1'))));
    }

    void line(size_t li) {
        const Line& L = ln[li];
        int q, col = 0;
        if (open == B_FENCE) {
            uint32_t c = mdQuote(t, L.s, L.e, openQ, q);
            uint32_t p = mdIndent(t, c, L.e, col);
            bool out = q < openQ || (p < L.e && fls && (ls.size() < fls || col < ls[fls - 1].ccol));
            if (!out) {
                wchar_t ch;
                int k = col - fcont < kMdCode ? mdFence(t, p, L.e, ch) : 0;
                uint32_t r = p + (uint32_t)k;
                while (r < L.e && mdSpace(t[r])) r++;
                if (k >= flen && ch == fch && r == L.e) { close(); return; }
                lineRun(mdSkipCols(t, c, L.e, fstrip), L.e, L.nx);
                return;
            }
            close();
        }
        uint32_t c = mdQuote(t, L.s, L.e, kMdDepthMax, q);
        uint32_t p = mdIndent(t, c, L.e, col);
        if (p >= L.e) { // riga vuota: chiude paragrafi e blocchi, non gli elenchi
            if (open == B_ICODE && q == openQ) { icBlank.push_back(li); return; }
            close();
            return;
        }
        if (open == B_PARA) {
            // "===" o "---" sotto un paragrafo: è un titolo
            if (q == openQ && (t[p] == L'=' || t[p] == L'-')) {
                uint32_t i = p;
                while (i < L.e && t[i] == t[p]) i++;
                while (i < L.e && mdSpace(t[i])) i++;
                if (i == L.e) { closePara(MD_HEAD, t[p] == L'=' ? 1 : 2); open = B_NONE; return; }
            }
            if (!interrupts(q, p, L.e)) { para.push_back(seg(p, L)); return; } // anche una riga "pigra"
            close();
        }
        if (open == B_HTML) {
            if (q == openQ) { lineRun(mdSkipCols(t, c, L.e, ls.empty() ? 0 : ls.back().ccol), L.e, L.nx); return; }
            close();
        }
        if (open == B_TABLE) {
            if (li == tsep) return; // la riga | --- | non si vede
            // Come su GitHub la tabella finisce a una riga vuota o dove comincia un altro blocco; una
            // riga senza "|" è una riga di una cella
            uint32_t m1, after;
            int w;
            if (q == openQ && !starts(p, L.e) && !mdMarker(t, p, L.e, m1, after, w)) { tableRow(p, L, false); return; }
            close();
        }
        // Gli elenchi di cui questa riga non fa parte: di un'altra citazione, o meno rientrati
        while (!ls.empty() && (ls.back().q != q || ls.back().ccol > col)) ls.pop_back();
        int base = ls.empty() ? 0 : ls.back().ccol;
        if (col - base >= kMdCode) { // codice rientrato
            if (open != B_ICODE) {
                close();
                begin(MD_CODE, (int)ls.size(), q, takePend());
                open = B_ICODE;
                openQ = q;
                icStrip = base + kMdCode;
            }
            for (size_t b : icBlank) lineRun(ln[b].e, ln[b].e, ln[b].nx);
            icBlank.clear();
            lineRun(mdSkipCols(t, c, L.e, icStrip), L.e, L.nx);
            return;
        }
        if (open == B_ICODE) close();
        uint32_t m1, after;
        int w;
        int mk = mdRule(t, p, L.e) ? 0 : mdMarker(t, p, L.e, m1, after, w);
        if (mk) {
            flushPend();
            ls.push_back({ col + w, q });
            pend.kind = mk;
            pend.list = (int)ls.size();
            pend.q = q;
            pend.m0 = p;
            pend.m1 = m1;
            col += w;
            p = after;
            if (p >= L.e) return; // il contenuto della voce nella riga dopo
        }
        int list = (int)ls.size();
        if (t[p] == L'#') { // titolo
            uint32_t i = p;
            while (i < L.e && t[i] == L'#') i++;
            int level = (int)(i - p);
            if (level <= 6 && (i == L.e || mdSpace(t[i]))) {
                uint32_t hs = i, he = L.e;
                while (hs < he && mdSpace(t[hs])) hs++;
                while (he > hs && mdSpace(t[he - 1])) he--;
                uint32_t j = he; // i # che chiudono, se staccati
                while (j > hs && t[j - 1] == L'#') j--;
                if (j == hs || mdSpace(t[j - 1])) { he = j; while (he > hs && mdSpace(t[he - 1])) he--; }
                begin(MD_HEAD, list, q, takePend(), level);
                std::vector<Seg> one = { { hs, he, L.nx, false, false } };
                inl(one);
                end();
                return;
            }
        }
        wchar_t ch;
        if (int k = mdFence(t, p, L.e, ch)) {
            begin(MD_CODE, list, q, takePend());
            open = B_FENCE;
            openQ = q;
            fch = ch;
            flen = k;
            fcont = base;
            fstrip = col;
            fls = ls.size();
            return;
        }
        if (mdRule(t, p, L.e)) { // un pezzo vuoto: la linea ha il suo posto nel file, per selezione e copia
            begin(MD_RULE, list, q, takePend());
            o.mdRuns.push_back({ p, p, 0 });
            end();
            return;
        }
        if (mdHtml(t, p, L.e, false)) {
            begin(MD_HTML, list, q, takePend());
            open = B_HTML;
            openQ = q;
            lineRun(p, L.e, L.nx);
            return;
        }
        if (li + 1 < ln.size() && mdHas(t, p, L.e, L'|')) { // tabella: la riga dopo è | --- |, con le stesse celle
            const Line& N = ln[li + 1];
            int q2, c2 = 0;
            uint32_t p2 = mdIndent(t, mdQuote(t, N.s, N.e, kMdDepthMax, q2), N.e, c2);
            if (q2 == q && mdTableSep(t, p2, N.e, cells, talign)) {
                mdCells(t, p, L.e, cells);
                if (cells.size() == talign.size()) {
                    begin(MD_TABLE, list, q, takePend());
                    open = B_TABLE;
                    openQ = q;
                    tsep = li + 1;
                    tableRow(p, L, true);
                    return;
                }
            }
        }
        uint32_t l0, l1;
        if (!mk && mdDef(t, p, L.e, &l0, &l1)) { found.insert(mdLabel(t + l0, l1 - l0)); return; } // la definizione di un riferimento non si vede
        open = B_PARA;
        openQ = q;
        paraList = list;
        paraMark = takePend();
        para.push_back(seg(p, L));
    }

    // Una riga della tabella: per ogni colonna un pezzo vuoto MS_CELL con l'allineamento, dove sta la "|"
    // prima della cella (per la prima dove comincia il contenuto: copiando, la tabulazione va tra le
    // celle), poi il contenuto con gli stili in linea; le celle che mancano sono vuote, alla fine della
    // riga, quelle in più non si vedono (come su GitHub). L'intestazione in grassetto. Tra due righe l'a
    // capo della prima: dopo l'intestazione la riga | --- | resta fuori dai pezzi
    void tableRow(uint32_t p, const Line& L, bool head) {
        if (lineAny && lastNx > lastE) o.mdRuns.push_back({ lastE, lastNx, MS_HARD });
        mdCells(t, p, L.e, cells);
        inCell = true;
        for (size_t c = 0; c < talign.size(); c++) {
            uint16_t cs = (uint16_t)(MS_CELL | talign[c]);
            if (c >= cells.size()) { o.mdRuns.push_back({ L.e, L.e, cs }); continue; }
            const MdCell& k = cells[c];
            o.mdRuns.push_back({ k.bar, k.bar, cs });
            size_t r0 = o.mdRuns.size();
            cellSeg.assign(1, { k.s, k.e, k.e, false, false });
            inl(cellSeg);
            if (head) for (size_t r = r0; r < o.mdRuns.size(); r++) o.mdRuns[r].st |= MS_BOLD;
        }
        inCell = false;
        lineAny = true;
        lastE = L.e;
        lastNx = L.nx;
    }

    // --- stili in linea ---
    void hide(size_t a, size_t b) { for (size_t k = a; k < b; k++) st[k] |= MH; }
    void add(size_t a, size_t b, uint16_t f) { for (size_t k = a; k < b; k++) st[k] |= f; }
    bool isFree(size_t i) const { return !(st[i] & (MH | ML)); }

    // Destinazione di un link dopo "(" in p: <indirizzo> o senza spazi con le parentesi bilanciate,
    // poi un titolo facoltativo tra "", '' o (), poi ")". end: dopo la ")"; d0, d1: l'indirizzo.
    // Guarda al più destLeft caratteri, che poi toglie: una destinazione che non si chiude si cerca fino
    // alla fine del paragrafo, e un testo fatto apposta ("[a](" ripetuto) la cercherebbe da ogni "(".
    // Finiti quelli, i link dopo restano testo. Una funzione sola, con le uscite in fondo (do/while): divisa
    // in due il tokenizer costava 0,1 ms in più su 252 KB (disposizione del codice di inl, misurata)
    bool dest(size_t p, size_t& endp, size_t& d0, size_t& d1) {
        size_t m = std::min(v.size(), p + 1 + destLeft), j = p + 1;
        bool ok = false;
        do {
            while (j < m && mdWs(v[j])) j++;
            if (j < m && v[j] == L'<') {
                d0 = ++j;
                while (j < m && v[j] != L'>' && v[j] != L'\n' && v[j] != L'<') j++;
                if (j >= m || v[j] != L'>') break;
                d1 = j++;
            } else {
                d0 = j;
                for (int depth = 0; j < m && !mdWs(v[j]); j++) {
                    if (v[j] == L'\\' && j + 1 < m) { j++; continue; }
                    if (v[j] == L'(') depth++;
                    else if (v[j] == L')') { if (!depth) break; depth--; }
                }
                d1 = j;
            }
            while (j < m && mdWs(v[j])) j++;
            if (j < m && (v[j] == L'"' || v[j] == L'\'' || v[j] == L'(')) { // titolo
                wchar_t cl = v[j] == L'(' ? L')' : v[j];
                for (j++; j < m && v[j] != cl; j++) if (v[j] == L'\\') j++;
                if (j >= m) break;
                j++;
                while (j < m && mdWs(v[j])) j++;
            }
            if (j >= m || v[j] != L')') break;
            endp = j + 1;
            ok = true;
        } while (false);
        destLeft -= std::min(destLeft, j - p);
        return ok;
    }

    void inl(std::vector<Seg>& sg) {
        v.clear();
        map.clear();
        joins.clear();
        for (size_t k = 0; k < sg.size(); k++) {
            if (k) { joins.push_back((uint32_t)v.size()); v.push_back(L'\n'); map.push_back(sg[k - 1].e); }
            for (uint32_t i = sg[k].s; i < sg[k].e; i++) { v.push_back(t[i]); map.push_back(i); }
        }
        size_t m = v.size();
        st.assign(m, 0);
        // 1. \ davanti a un segno, `codice`, <indirizzo>. Per ogni serie di ` la prossima lunga uguale
        bt.clear();
        for (size_t i = 0; i < m;) {
            if (v[i] != L'`') { i++; continue; }
            size_t j = i;
            while (j < m && v[j] == L'`') j++;
            bt.push_back({ i, (int)(j - i), -1 });
            i = j;
        }
        {
            int last[64];
            for (int& x : last) x = -1;
            for (int k = (int)bt.size() - 1; k >= 0; k--) {
                if (bt[(size_t)k].len >= 64) continue;
                bt[(size_t)k].next = last[bt[(size_t)k].len];
                last[bt[(size_t)k].len] = k;
            }
        }
        size_t bk = 0;
        for (size_t i = 0; i < m;) {
            wchar_t c = v[i];
            if (c == L'\\' && i + 1 < m && v[i + 1] < 128 && mdPunct(v[i + 1])) { st[i] |= MH; st[i + 1] |= ML; i += 2; continue; }
            if (c == L'`') {
                while (bk < bt.size() && bt[bk].pos < i) bk++;
                int L = bk < bt.size() && bt[bk].pos == i ? bt[bk].len : 1;
                int nx = bk < bt.size() && bt[bk].pos == i ? bt[bk].next : -1;
                if (nx < 0) { add(i, i + (size_t)L, ML); i += (size_t)L; continue; } // senza chiusura: testo
                size_t a = i + (size_t)L, b = bt[(size_t)nx].pos;
                hide(i, a);
                hide(b, b + (size_t)L);
                bool blank = true;
                for (size_t k = a; k < b && blank; k++) blank = v[k] == L' ' || v[k] == L'\n';
                if (!blank && b - a >= 2 && (v[a] == L' ' || v[a] == L'\n') && (v[b - 1] == L' ' || v[b - 1] == L'\n')) { st[a] |= MH; st[b - 1] |= MH; }
                add(a, b, MS_CODE | ML);
                if (inCell) for (size_t k = a; k + 1 < b; k++) if (v[k] == L'\\' && v[k + 1] == L'|') st[k] |= MH;
                i = b + (size_t)L;
                continue;
            }
            if (c == L'<') { // <https://…> o <nome@dominio>
                size_t j = i + 1;
                bool at = false, colon = false;
                while (j < m && j - i < 2000 && v[j] != L'>' && v[j] != L'<' && !mdWs(v[j])) {
                    if (v[j] == L'@') at = true;
                    if (v[j] == L':' && j - i >= 3 && j - i <= 33 && !colon) {
                        colon = iswalpha(v[i + 1]) != 0;
                        for (size_t k = i + 1; k < j && colon; k++) colon = iswalnum(v[k]) || v[k] == L'+' || v[k] == L'.' || v[k] == L'-';
                    }
                    j++;
                }
                if (j < m && v[j] == L'>' && j > i + 1 && (colon || at)) {
                    st[i] |= MH;
                    st[j] |= MH;
                    add(i + 1, j, MS_LINK | ML);
                    i = j + 1;
                    continue;
                }
            }
            i++;
        }
        // 2. Link e immagini: ogni "]" con l'ultimo "[" o "![" aperto (così un'immagine dentro un link,
        // come i badge dei README, è l'immagine e poi il link). Dopo un link le "[" ancora aperte sotto
        // di lui non fanno più link (linkOff: quelle sotto quel punto della pila), senza rigirare la pila
        // a ogni link
        bs.clear();
        size_t linkOff = 0;
        destLeft = kMdDestScan * m;
        for (size_t i = 0; i < m; i++) {
            if (!isFree(i)) continue;
            if (v[i] == L'[') { bs.push_back({ i, false }); continue; }
            if (v[i] == L'!' && i + 1 < m && v[i + 1] == L'[' && isFree(i + 1)) { bs.push_back({ i, true }); i++; continue; }
            if (v[i] != L']' || bs.empty()) continue;
            Br b = bs.back();
            bs.pop_back();
            bool under = !b.img && bs.size() < linkOff; // era aperta sotto un link già fatto: la "]" è testo
            linkOff = std::min(linkOff, bs.size());
            if (under) continue;
            size_t t0 = b.pos + (b.img ? 2 : 1), endp = 0, d0 = 0, d1 = 0;
            bool ok = i + 1 < m && v[i + 1] == L'(' && dest(i + 1, endp, d0, d1);
            if (!ok && !defs.empty() && i + 1 < m && v[i + 1] == L'[') { // [testo][etichetta], [testo][]
                size_t k = i + 2;
                while (k < m && k - (i + 2) < kMdLabelMax && v[k] != L']' && v[k] != L'[') k++;
                if (k < m && v[k] == L']' && (k > i + 2 || i - t0 <= kMdLabelMax)) {
                    std::wstring l = k == i + 2 ? mdLabel(&v[t0], i - t0) : mdLabel(&v[i + 2], k - i - 2);
                    if (defs.count(l)) { ok = true; endp = k + 1; }
                }
            } else if (!ok && !defs.empty() && !(i + 1 < m && v[i + 1] == L'(') && i > t0 && i - t0 <= kMdLabelMax &&
                       defs.count(mdLabel(&v[t0], i - t0))) {
                ok = true; // [etichetta]
                endp = i + 1;
            }
            if (!ok) continue;
            hide(b.pos, t0);
            add(i, endp, MH | ML);
            if (b.img) {
                add(t0, i, MS_DIM);
                if (t0 == i && d1 > d0) { // senza testo alternativo: il nome del file
                    size_t f = d1;
                    while (f > d0 && v[f - 1] != L'/' && v[f - 1] != L'\\') f--;
                    for (size_t k = f; k < d1; k++) st[k] = (uint16_t)((st[k] & ~MH) | MS_DIM);
                }
            } else {
                add(t0, i, MS_LINK);
                linkOff = bs.size(); // un link non ne contiene altri
            }
            i = endp - 1;
        }
        // 3. Indirizzi scritti per intero (https://…, www.…), senza la punteggiatura che li segue
        for (size_t i = 0; i < m; i++) {
            wchar_t c0 = (wchar_t)(v[i] | 0x20); // prima la lettera, che scarta quasi tutto
            if (c0 != L'h' && c0 != L'w') continue;
            if (!isFree(i) || (st[i] & MS_LINK) || (i && !mdWs(v[i - 1]) && !wcschr(L"(*_~", v[i - 1]))) continue;
            size_t pre = 0;
            if (m - i > 8 && !_wcsnicmp(&v[i], L"https://", 8)) pre = 8;
            else if (m - i > 7 && !_wcsnicmp(&v[i], L"http://", 7)) pre = 7;
            else if (m - i > 4 && !_wcsnicmp(&v[i], L"www.", 4) && iswalnum(v[i + 4])) pre = 4;
            if (!pre) continue;
            size_t j = i + pre;
            while (j < m && !mdWs(v[j]) && v[j] != L'<' && !(st[j] & MH)) j++;
            while (j > i + pre && wcschr(L"?!.,:;*_~'\"", v[j - 1])) j--;
            int bal = 0;
            for (size_t k = i; k < j; k++) bal += v[k] == L'(' ? 1 : v[k] == L')' ? -1 : 0;
            while (bal < 0 && j > i + pre && v[j - 1] == L')') { j--; bal++; }
            if (j <= i + pre) continue;
            add(i, j, MS_LINK | ML);
            i = j - 1;
        }
        // 4. Grassetto, corsivo e barrato: le serie di * _ ~ con le regole di CommonMark (chi può aprire
        // e chiudere, la regola del 3), su una pila degli apri. bottom: sotto quel punto della pila non c'è
        // un apri per quel tipo di chiudi (così un testo pieno di segni non diventa quadratico)
        ds.clear();
        int bottom[3][3][2] = {};
        bool any = false; // i vettori degli stili si azzerano solo per un paragrafo che ne ha
        auto ws = mdWs;
        auto pu = mdPunct;
        for (size_t i = 0; i < m;) {
            wchar_t c = v[i];
            if ((c != L'*' && c != L'_' && c != L'~') || !isFree(i)) { i++; continue; }
            size_t j = i;
            while (j < m && v[j] == c && isFree(j)) j++;
            wchar_t prev = i ? v[i - 1] : L' ', next = j < m ? v[j] : L' ';
            bool left = !ws(next) && (!pu(next) || ws(prev) || pu(prev));
            bool right = !ws(prev) && (!pu(prev) || ws(next) || pu(next));
            Dl d = { i, (int)(j - i), (int)(j - i), c, left, right };
            if (c == L'_') { d.open = left && (!right || pu(prev)); d.close = right && (!left || pu(next)); }
            if (c == L'~' && d.len > 2) d.open = d.close = false; // ~~~ non barra
            int ci = c == L'*' ? 0 : c == L'_' ? 1 : 2;
            while (d.close && d.len) {
                int& bot = bottom[ci][d.orig % 3][d.open ? 1 : 0];
                int lo = std::min(bot, (int)ds.size()), k = (int)ds.size() - 1;
                for (; k >= lo; k--) {
                    const Dl& op = ds[(size_t)k];
                    if (op.ch != c) continue;
                    if (c == L'~') { if (op.len == d.len) break; continue; }
                    if ((op.close || d.open) && (op.orig + d.orig) % 3 == 0 && (op.orig % 3 || d.orig % 3)) continue;
                    break;
                }
                if (k < lo) { bot = (int)ds.size(); break; }
                Dl& op = ds[(size_t)k];
                int use = c == L'~' ? d.len : op.len >= 2 && d.len >= 2 ? 2 : 1;
                size_t oe = op.pos + (size_t)op.len, cs = d.pos + (size_t)(d.orig - d.len);
                hide(oe - (size_t)use, oe);
                hide(cs, cs + (size_t)use);
                if (!any) { dB.assign(m + 1, 0); dI.assign(m + 1, 0); dS.assign(m + 1, 0); any = true; }
                std::vector<int>& df = c == L'~' ? dS : use == 2 ? dB : dI;
                df[oe]++;
                df[cs]--;
                op.len -= use;
                d.len -= use;
                ds.resize((size_t)k + (op.len ? 1 : 0)); // gli apri in mezzo non si chiudono più
                // Un bottom oltre la pila indicherebbe apri messi dopo, che non sono stati guardati:
                // `_a* b_ *c*` lascerebbe *c* con gli asterischi. Sotto la pila nuova resta vero
                for (auto& a : bottom) for (auto& b2 : a) for (int& x : b2) x = std::min(x, (int)ds.size());
            }
            if (d.len && d.open) { d.pos += (size_t)(d.orig - d.len); ds.push_back(d); }
            i = j;
        }
        int cb = 0, cit = 0, cs = 0;
        for (size_t k = 0; any && k < m; k++) {
            cb += dB[k];
            cit += dI[k];
            cs += dS[k];
            st[k] |= (cb > 0 ? MS_BOLD : 0) | (cit > 0 ? MS_ITALIC : 0) | (cs > 0 ? MS_STRIKE : 0);
        }
        // 5. I pezzi: caratteri visibili vicini nel file con lo stesso stile; gli a capo tra le righe a parte
        const uint16_t kStyle = MS_BOLD | MS_ITALIC | MS_CODE | MS_LINK | MS_STRIKE | MS_DIM;
        MdRun cur = { 0, 0, 0 };
        bool has = false;
        size_t jn = 0;
        for (size_t k = 0; k < m; k++) {
            if (jn < joins.size() && joins[jn] == k) {
                if (has) { o.mdRuns.push_back(cur); has = false; }
                const Seg& s = sg[jn++];
                if (!(st[k] & MH)) o.mdRuns.push_back({ s.e, s.nx, (uint16_t)((st[k] & kStyle) | (s.hard ? MS_HARD : MS_SOFT)) });
                continue;
            }
            if (st[k] & MH) { if (has) { o.mdRuns.push_back(cur); has = false; } continue; }
            uint16_t s = st[k] & kStyle;
            if (has && cur.st == s && cur.e == map[k]) { cur.e++; continue; }
            if (has) o.mdRuns.push_back(cur);
            cur = { map[k], map[k] + 1, s };
            has = true;
        }
        if (has) o.mdRuns.push_back(cur);
    }
};

static void pvMd(PvRes& o) {
    MdParse p(o);
    p.run();
    // Le definizioni trovate dai blocchi sono tra quelle raccolte prima (la stessa riga, lo stesso punto
    // dopo citazioni e rientro; dopo un segno d'elenco i blocchi non le cercano, `!mk`): basta il
    // conteggio, se sono tante quante sono le stesse e i link sono giusti. Se no una era nel codice,
    // nell'intestazione YAML o in un paragrafo, e il file si rilegge con quelle vere (i blocchi non
    // dipendono dalle definizioni: le ritrova uguali). Succede di rado: il costo raddoppia solo allora.
    // Chi cambia uno dei due punti della riga rivede questo confronto
    if (p.found.size() == p.defs.size()) return;
    o.md.clear();
    o.mdRuns.clear();
    MdParse q(o);
    q.defs = std::move(p.found);
    q.scanDefs = false;
    q.run();
}

// Contenuto di una cartella, ordinato come la lista (cartelle prima, ordine naturale)
static void pvDir(const PvReq& r, PvRes& o) {
    double t0 = nowMs();
    Listing* l = new Listing;
    l->path = r.path;
    l->gen = r.gen; // come la lista: un Listing nuovo allo stesso indirizzo non sembra lo stesso (le miniature, c.remote)
    o.dir = l;
    o.kind = PV_DIR;
    size_t alen = 0;
    if (zipSplit(r.path, alen)) { // uno zip, o una cartella dentro: dall'archivio in memoria (zip.cpp)
        l->zipLen = (uint32_t)alen;
        ZipRef z = zipResolve(r.path, alen);
        if (!z.z || z.err) {
            o.err = z.err ? z.err : ERROR_BAD_FORMAT;
        } else if (!z.z->isDir(z.z->nodes[z.node])) {
            // Uno zip dentro uno zip è un file dell'archivio esterno: il suo contenuto non si legge senza
            // estrarlo, e pvBuild ripiega sulle informazioni di un file (non "Cartella vuota")
            o.err = ERROR_DIRECTORY;
        } else {
            const ZipNode& n = z.z->nodes[z.node];
            zipFill(l, *z.z, z.node, kPvDirMax, &o.more);
            o.info.dirs = (int)n.dirs;
            o.info.files = (int)n.files;
            o.info.zip = true;
        }
        o.readMs = nowMs() - t0;
        double t1 = nowMs();
        buildKeys(l);
        buildLower(l); // come la lista: la selezione si ritrova per nome alla rilettura (pvPaneSet)
        sortListing(l, l->order, COL_NAME, false);
        o.decodeMs = nowMs() - t1;
        return;
    }
    std::wstring q = longPath(r.path);
    if (q.back() != L'\\') q += L'\\';
    q += L'*';
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(q.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    int dirs = 0, files = 0;
    if (h == INVALID_HANDLE_VALUE) {
        DWORD e = GetLastError();
        if (e != ERROR_FILE_NOT_FOUND) o.err = e; // radice vuota: nessun errore
    } else {
        do {
            uint32_t len = (uint32_t)wcslen(fd.cFileName);
            if (isDots(fd.cFileName, len)) continue;
            if ((int)l->e.size() >= kPvDirMax ||
                ((l->e.size() & 255) == 255 && (nowMs() - t0 > ui::PREVIEW_DIR_READ || pvCancelled(r)))) { o.more = true; break; }
            uint64_t size = ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            addEntry(l, fd.cFileName, len, fd.dwFileAttributes, size, fileTime64(fd.ftLastWriteTime), fileTime64(fd.ftCreationTime));
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) dirs++; else files++;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    o.info.dirs = dirs;
    o.info.files = files;
    o.readMs = nowMs() - t0;
    double t1 = nowMs();
    buildKeys(l);
    buildLower(l);
    sortListing(l, l->order, COL_NAME, false);
    o.decodeMs = nowMs() - t1;
}

// Tutto il resto: le informazioni del tooltip e l'icona grande
static void pvInfo(const PvReq& r, PvRes& o) {
    o.kind = PV_INFO;
    double t0 = nowMs();
    if (!r.drive) readInfo(r.path, false, false, &o.info);
    o.readMs += nowMs() - t0;
    double t1 = nowMs();
    pvBigIcon(r, o);
    o.decodeMs += nowMs() - t1;
}

static void pvBuild(const PvReq& r, PvRes& o) {
    if (r.drive) { pvInfo(r, o); return; }
    if (r.attr & FILE_ATTRIBUTE_DIRECTORY) { pvDir(r, o); return; }
    // File solo online (OneDrive e simili): leggerlo lo scaricherebbe. Solo informazioni.
    bool online = onlineOnly(r.attr);
    const wchar_t* ext = fileExt(r.path);
    if (!online && ext && !_wcsicmp(ext, L".zip")) { // uno zip: il contenuto, come una cartella
        pvDir(r, o);
        if (!o.err) return;
        delete o.dir; // non si legge: le informazioni
        o.dir = nullptr;
        o.kind = PV_NONE;
        o.err = 0;
        o.info = TipInfo();
    } else if (!online) {
        if (ext && extIn(ext, kImgExt)) {
            if (pvImage(r, o, ext)) return;
        } else {
            int t = pvTextKind(ext);
            if (t >= 0 && pvText(r, o, t > 0)) {
                if (r.format && ext && !pvCancelled(r)) { // anteprima formattata: decide l'estensione (superata: niente)
                    double t1 = nowMs();
                    if (extIn(ext, kJsonExt)) pvJson(o);
                    else if (extIn(ext, kXmlExt)) pvXml(o);
                    else if (extIn(ext, kMdExt)) pvMd(o);
                    o.decodeMs += nowMs() - t1;
                }
                return;
            }
        }
    }
    if (pvCancelled(r)) return;
    int imgW = o.imgW, imgH = o.imgH;
    pvInfo(r, o);
    if (imgW > 0 && !o.info.imgW) { o.info.imgW = imgW; o.info.imgH = imgH; } // misura letta da WIC (troppo grande)
}

static void pvRun(std::unique_ptr<PvReq> r) {
    PvRes* o = new PvRes;
    o->gen = r->gen;
    o->owner = r->owner;
    // STA senza pompa dei messaggi, a differenza dei thread delle icone e delle miniature: questo vive
    // per una richiesta sola, e le finestre nascoste che la shell crea qui spariscono con lui
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // WIC e shell
    if (!pvCancelled(*r)) pvBuild(*r, *o);
    if (SUCCEEDED(co)) CoUninitialize();
    // Anche superato, il risultato torna: la finestra conta i thread in corso
    workPost<WM_APP_PREVIEW>(r->hwnd, o);
}

// --- stato sul thread dell'interfaccia ------------------------------------------------------
struct PvItem {
    std::wstring path, name;
    uint32_t attr = 0;
    uint64_t size = 0, mtime = 0;
    bool drive = false;          // voce di Questo PC (anche un percorso di rete)
    int icon = ICON_EXT;         // iconSource: un percorso di rete ha l'icona di cartella
};

// Impaginazione del Markdown letto (mdLayout), sul thread UI: righe visive di altezze diverse, ognuna coi
// suoi pezzi (un pezzo di MdRun che sta in una riga). Le x dal bordo sinistro del testo, le y dall'inizio
// del documento. font: TF_UI, TF_MONO o SF_*; y: dall'alto della riga, 0 tranne nelle tabelle, dove una
// riga della tabella ha i pezzi di tutte le sue celle e il testo di una cella va a capo
struct MdPiece { uint32_t s, e; float x, w; uint16_t st; int8_t font; float y; };
// base: la linea di base, dall'alto della riga (in una tabella, dall'alto di una riga di testo di una
// cella). [s0, s1): dove comincia e finisce nel file il testo che si vede (una riga vuota: tutti e due
// dove sta); brk: finisce con un a capo vero (MS_HARD o la fine del blocco), non perché il testo va a capo
// da solo. Selezione e copia passano da qui
struct MdLine { float y, h, base; uint32_t p0, p1; uint32_t block; uint32_t s0, s1; bool brk; };
// Le righe di un blocco, il rientro, da dove a dove; per una tabella le nc + 1 linee verticali da c0 in
// Preview::mdC (la x come i pezzi), l'altezza di una riga di testo delle celle (sub), dove finisce la
// griglia (grid: sotto c'è lo spazio della barra) e quanto può scorrere di lato (sxMax, 0 se ci sta)
struct MdBox { uint32_t l0, l1; float left, top, bot; uint32_t c0, nc; float sub, grid, sxMax; };
// Il lavoro di mdTableLayout, riusato da una tabella all'altra: le celle (il pezzo MS_CELL, il contenuto
// [r0, r1), la parola più lunga e tutto il testo su una riga), le righe (dalla cella rows[k]), le righe
// di testo delle celle, le misure delle colonne. Si libera con l'impaginazione, quando l'anteprima passa
// a un altro contenuto (pvSetResult): statici, terrebbero per sempre la tabella più grande vista
struct MdTableWork {
    struct Cell { uint32_t cr, r0, r1; float mn, mx; };
    struct Sub { uint32_t p0, p1; float w; };
    std::vector<Cell> cells;
    std::vector<uint32_t> rows, subAt;
    std::vector<Sub> subs;
    std::vector<float> cw, cmn, cmx;
};

static volatile LONG g_pvIds = 0; // del processo, come g_tabIds
struct Preview {
    // Chi è (un riquadro ha la sua anteprima, panes.cpp) e la generazione della sua ultima richiesta,
    // condivisa con i thread (PvReq::latest)
    const uint32_t id = (uint32_t)InterlockedIncrement(&g_pvIds);
    std::shared_ptr<volatile LONG64> latest = std::shared_ptr<volatile LONG64>(new volatile LONG64(0));
    PvWatch watch;              // l'osservatore della cartella che mostra (watch.cpp)
    // Voce sotto il cursore: a ogni frame si confrontano cartella e indice (economico); solo se
    // cambiano si guarda la voce vera (percorso, data, dimensione)
    const Listing* keyList = nullptr;
    uint64_t keyGen = 0;
    int keyEntry = -2;
    bool want = false;          // c'è una voce da mostrare
    PvItem item;                // voce chiesta
    PvItem shown;               // voce di cui è il contenuto mostrato
    uint64_t gen = 0;           // ultima richiesta
    bool stale = false;         // il contenuto mostrato non è della voce chiesta
    double staleSince = 0;
    PvReq* pending = nullptr;   // in attesa di un thread (vale solo l'ultima)
    int running = 0;            // thread in corso
    double lastStart = 0;
    uint64_t refreshGen = 0;    // la richiesta (gen) di una rilettura della cartella ancora in corso…
    bool refreshAgain = false;  // …e un cambiamento arrivato intanto: si rilegge quando arriva
    PvRes* res = nullptr;       // contenuto mostrato (con la copia dei pixel della texture)
    // Scorrimento del testo: riga logica in cima e riga visiva dentro di essa
    int top = 0, topSub = 0, visRows = 0;
    float wrapW = 0, wheelAcc = 0;
    bool textShown = false;     // un testo disegnato in questo frame: il mouse lo può selezionare
    // Selezione del testo: offset in PvRes::text, da selAnchor (dove è cominciata) a selCaret
    int selAnchor = 0, selCaret = 0;
    bool selDrag = false;       // si trascina la selezione (mouse catturato, timer 20)
    int dragX = 0, dragY = 0;   // ultimo punto del trascinamento: oltre i bordi il testo scorre
    float dragAcc = 0;          // frazioni di riga dello scorrimento automatico
    double dblAt = -1e9;        // doppio clic nel testo: un terzo clic subito dopo, lì, prende la riga
    POINT dblPt = {};
    // Anteprima formattata: i nodi chiusi (indici in PvRes::nodes, in ordine di riga) e quello sotto il
    // mouse (quadratino o "… N voci"), -1 nessuno
    std::vector<int> closed;
    int nodeHover = -1;
    HoverFade nodeFade;
    // Markdown letto: l'impaginazione per la larghezza mdW, i caratteri di fontGen e il contenuto mdRes;
    // scorrimento in pixel (mdY, dall'inizio del documento, alto mdH)
    std::vector<MdPiece> mdP;
    std::vector<MdLine> mdL;
    std::vector<MdBox> mdB;
    std::vector<float> mdC;
    MdTableWork mdTW;
    const PvRes* mdRes = nullptr;
    float mdW = -1, mdH = 0, mdY = 0, mdView = 0;
    int mdGen = -1;
    // Tabelle più larghe del pannello (DESIGN.md, "Markdown letto"): lo scorrimento di lato di ognuna (per
    // blocco, in pixel: si azzera cambiando file, resta a un cambio di larghezza), quella sotto il mouse
    // (la sua barra si vede) e quella di cui si trascina la barra (barOff: il punto preso nel cursore)
    std::vector<float> mdSX;
    int mdHot = -1, barDrag = -1;
    // L'interruttore dell'anteprima formattata su un Markdown: il punto del file in cima alla vista
    // (fmtAt), che il testo semplice ritrova per riga e il Markdown letto, dopo l'impaginazione, per
    // pixel (mdAt); -1 nessuno
    int fmtAt = -1, mdAt = -1;
    HoverFade mdBarFade;
    float barOff = 0, hwheelAcc = 0, dragAccX = 0;
    // Una cartella è una lista come quella principale (ListPane: voci, selezione, vista), che si
    // scambia con App nei PaneScope per disegnarla e agirci. Possiede il Listing (preso da PvRes).
    ListPane pane;
    bool paneShown = false;     // disegnata in questo frame (non "caricamento…"): il mouse la può usare
    bool keys = false;          // la tastiera è dell'anteprima (clic nel pannello, Tab)
    std::wstring selectAfter;   // dopo un'operazione nell'anteprima: la voce su cui mettere il cursore…
    bool renameAfter = false;   // …e da rinominare (nuova cartella o nuovo file)
    std::wstring selectNote;    // …e l'avviso se c'è ma non si vede (copia "nome (2)", listReload)…
    bool selectQuiet = false;   // …e solo quello, senza cursore (selezione cambiata); conta solo con la nota
    int keepFirst = -1;         // vista cambiata: la prima voce visibile da tenere in vista
    float viewX = 0, viewW = 0; // controllo della vista nella banda (solo per una cartella)
    bool viewHover = false;
    HoverFade viewFade;
};
static thread_local Preview* t_pv = nullptr; // della finestra (base.h, ZF_WIN; winStateNew)
#define PV ZF_WIN(t_pv, "PV")
static PvWatch& pvWatchOf() { return PV.watch; } // per watch.cpp, che viene prima della Preview

// Perché l'anteprima aperta non si vede: la finestra non le lascia spazio, a destra o in basso
static const wchar_t* previewNoRoom() {
    return A.prevBottom ? L"La finestra è troppo bassa per l'anteprima in basso" : L"La finestra è troppo stretta per l'anteprima";
}

// Tab: la tastiera passa tra la lista e l'anteprima di una cartella. Nell'anteprima il cursore
// compare dov'era (la prima voce, la prima volta)
static void previewKeysToggle() {
    if (PV.keys) { PV.keys = false; A.dirty = true; return; }
    ListPane* p = PV.paneShown && !g_inPane && PV.pane.cur ? &PV.pane : nullptr;
    if (!p) {
        notice(A.prevW > 0 ? L"L'anteprima non mostra una cartella" : A.prevOpen ? previewNoRoom() : L"L'anteprima è chiusa", false);
        return;
    }
    PV.keys = true;
    PaneScope ps(p);
    if (!A.view.empty()) ensureVisible();
    tipHide();
    A.dirty = true;
}

// La lista dell'anteprima, da usare in un PaneScope: c'è una cartella e non si è già dentro uno scope
static ListPane* pvPane() { return !g_inPane && PV.pane.cur ? &PV.pane : nullptr; }
// L'altra lista è in PV.pane: fuori da uno scope l'anteprima, dentro (una voce dell'anteprima) la principale
static bool listsBusy() { return A.renaming || A.thumbDrag || PV.pane.renaming || PV.pane.thumbDrag; }
static bool previewHasKeys() { return PV.keys && !g_inPane && PV.pane.cur && A.prevW > 0; }
static void previewKeysFor(bool preview) {
    if (PV.keys != preview) A.dirty = true;
    PV.keys = preview;
}
static ListPane* previewPaneFor(const std::wstring& folder) {
    ListPane* p = pvPane();
    return p && !_wcsicmp(p->cur->path.c_str(), folder.c_str()) ? p : nullptr;
}

// Il trascinamento della selezione del testo, o della barra di una tabella, finisce: il mouse torna libero
static void pvSelDragStop() {
    if ((PV.selDrag || PV.barDrag >= 0) && GetCapture() == A.hwnd) ReleaseCapture();
    PV.selDrag = false;
    PV.barDrag = -1;
    if (!g_paneOther) KillTimer(A.hwnd, 20); // il timer è della finestra: del riquadro attivo (PaneOn)
}
// Il testo cambia (un'altra voce, il pannello chiuso): niente selezione
static void pvSelClear() {
    pvSelDragStop();
    PV.selAnchor = PV.selCaret = 0;
}

// Texture del contenuto mostrato, sul device corrente (anche dopo il passaggio WARP → GPU)
static void previewUpload() {
    safeRelease(G.prevSrv);
    safeRelease(G.prevTex);
    if (!G.dev || !PV.res || PV.res->px.empty()) return;
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)PV.res->w;
    td.Height = (UINT)PV.res->h;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = { PV.res->px.data(), (UINT)PV.res->w * 4, 0 };
    if (SUCCEEDED(G.dev->CreateTexture2D(&td, &sd, &G.prevTex))) G.dev->CreateShaderResourceView(G.prevTex, nullptr, &G.prevSrv);
}

// I nodi chiusi del contenuto mostrato, dai loro PvNode::closed
static void pvClosedRebuild() {
    PV.closed.clear();
    PV.nodeHover = -1;
    if (!PV.res) return;
    for (int i = 0; i < (int)PV.res->nodes.size(); i++)
        if (PV.res->nodes[(size_t)i].closed) PV.closed.push_back(i);
}

static void pvSetResult(PvRes* o) {
    delete PV.res;
    PV.res = o;
    pvClosedRebuild();
    // L'impaginazione del Markdown è del contenuto di prima; i suoi caratteri servono solo a un Markdown
    PV.mdRes = nullptr;
    PV.mdHot = -1; // gli indici dei blocchi e dei nodi sono del contenuto di prima
    PV.mdBarFade = PV.nodeFade = HoverFade();
    if (!o || o->md.empty()) {
        std::vector<MdPiece>().swap(PV.mdP);
        std::vector<MdLine>().swap(PV.mdL);
        std::vector<MdBox>().swap(PV.mdB);
        std::vector<float>().swap(PV.mdC);
        std::vector<float>().swap(PV.mdSX);
        PV.mdTW = MdTableWork();
        styleReset();
    }
    double t0 = nowMs();
    previewUpload();
    if (o && !o->px.empty()) A.prevTexMs = nowMs() - t0;
}

// Geometria del pannello (il rettangolo di layout, dopo il bordo di 1 px: a sinistra, o sopra in
// basso): contenuto tra x0 e x1, da bodyTop a bodyBot; banda in fondo da footY
struct PvGeom { float x0, x1, top, bodyTop, bodyBot, footY, bot; };
static PvGeom pvGeom() {
    PvGeom g;
    float edgeX = A.prevBottom ? 0.0f : 1.0f, edgeY = A.prevBottom ? 1.0f : 0.0f;
    g.x0 = A.prevX + edgeX + A.padX;
    g.x1 = A.prevX + A.prevW - A.padX;
    g.top = A.prevY + edgeY;
    g.bot = A.prevY + A.prevH; // fino in fondo, come la barra laterale: a destra la banda in fondo
                               // continua la barra di stato della lista
    g.bodyTop = g.top + A.headH + px(ui::GAP_M);
    g.footY = g.bot - A.statusH;
    g.bodyBot = g.footY - px(ui::GAP_S);
    return g;
}
static void pvBox(int& w, int& h) {
    PvGeom g = pvGeom();
    w = std::max(1, (int)(g.x1 - g.x0));
    h = std::max(1, (int)(g.bodyBot - g.bodyTop));
}

static void pvPump();
static void pvTopClamp();

// Nuova richiesta per PV.item. refresh: stessa voce in un'altra misura, il contenuto resta visibile
static void pvRequest(bool refresh) {
    PV.gen = workGen();
    InterlockedExchange64(PV.latest.get(), (LONG64)PV.gen);
    int bw, bh;
    pvBox(bw, bh);
    PvReq* r = new PvReq{ A.hwnd, PV.gen, PV.item.path, PV.item.attr, PV.item.drive, PV.item.icon, bw, bh, (int)px(ui::PREVIEW_ICON), A.prevFormat, PV.latest, PV.id };
    if (!refresh) PV.refreshAgain = false; // un'altra voce: la rilettura di quella di prima non serve più
    delete PV.pending;
    PV.pending = r;
    if (!refresh && !PV.stale) {
        PV.stale = true;
        PV.staleSince = nowMs();
        SetTimer(A.hwnd, 12, ui::LOADING_AFTER, nullptr); // poi nome e "caricamento…"
    }
    pvPump();
}

// Fa partire la richiesta in attesa se c'è un thread libero, o se quello in corso è lento
static void pvPump() {
    if (!PV.pending) return;
    double now = nowMs();
    if (PV.running > 0 && (PV.running >= kPvThreads || now - PV.lastStart < ui::PREVIEW_SLOW)) {
        if (PV.running < kPvThreads) SetTimer(A.hwnd, 11, (UINT)std::max(1.0, ui::PREVIEW_SLOW - (now - PV.lastStart)), nullptr);
        return; // altrimenti riparte quando arriva un risultato
    }
    std::unique_ptr<PvReq> r(PV.pending);
    PV.pending = nullptr;
    if (!workStart<pvRun>(r)) return;
    PV.running++;
    PV.lastStart = now;
}

static void previewOnTimer(UINT_PTR id) {
    KillTimer(A.hwnd, id);
    if (id == 11) { pvPump(); panesOthers(pvPump); } // il timer è della finestra: anche le anteprime dei riquadri non attivi
    A.dirty = true; // 12: è passato LOADING_AFTER, si mostra "caricamento…"
}

// L'anteprima sta già passando a un'altra voce (PV.item, il cursore) da quella che mostra: la sua
// lista sta per sparire
static bool pvLeaving() { return PV.stale || PV.item.path != PV.shown.path; }

// Rilegge la cartella mostrata (un'operazione fatta lì, F5, un cambiamento da fuori): il contenuto
// resta finché arriva il nuovo, e la lista tiene selezione e scorrimento (pvPaneSet)
static void previewRefresh() {
    if (g_inPane) { g_paneAfter.push_back(previewRefresh); return; } // pvRequest misura il pannello con la geometria di App
    // Uscendo senza rilettura la notifica resta senza seguito: la sua ora non deve valere per una
    // rilettura più tardi (F12 la misurerebbe da lì). Resta solo per refreshAgain, che la serve
    if (!PV.want || !PV.pane.cur) { A.prevChangeAt = 0; return; }
    // Il cursore è già su un'altra voce (un file grande che si decodifica): rifarne la richiesta la
    // annullerebbe, e con una cartella che cambia di continuo non arriverebbe mai
    if (pvLeaving()) { A.prevChangeAt = 0; return; }
    // Una rilettura in corso non si supera (una cartella lenta da leggere non si aggiornerebbe mai):
    // la prossima parte quando arriva questa, come refreshAgain della lista
    if (PV.refreshGen == PV.gen) { PV.refreshAgain = true; return; }
    A.prevRefreshStart = A.prevChangeAt > 0 ? A.prevChangeAt : nowMs(); // F12: dalla notifica, o da adesso (F5, operazioni)
    A.prevChangeAt = 0;
    pvRequest(true);
    PV.refreshGen = PV.gen;
}

// Vista delle cartelle nell'anteprima (menu della sua vista, Ctrl+rotellina e scorciatoie con la
// tastiera nell'anteprima): una per il pannello, salvata in impostazioni.txt. Dentro il PaneScope
// dell'anteprima o fuori.
static void previewZoom(int zoom) {
    zoom = std::max((int)ZOOM_DETAILS, std::min((int)ZOOM_MAX, zoom));
    if (zoom == A.prevZoom) return; // la lista dell'anteprima ha sempre questa vista (pvPaneSet)
    A.prevZoom = zoom;
    settingsSave();
    tipHide();
    A.dirty = true;
    ListPane* p = pvPane();
    if (!p && !g_inPane) return; // nessuna cartella mostrata: vale dalla prossima
    PaneScope ps(p); // fuori da uno scope ci si entra; dentro, A è già l'anteprima
    PV.keepFirst = firstVisibleItem(); // la geometria nuova la fa il prossimo frame (pvPaneLayout)
    A.zoom = zoom;
    A.hover = -1;
    A.rowFade = HoverFade();
    A.cursorFor = nullptr; // il cursore salta, non scivola da una forma all'altra
}

// La barra della lista dell'anteprima non si trascina più (la lista cambia o sparisce): il mouse,
// catturato alla pressione, torna libero
static void pvThumbDragStop() {
    tableScrollBarEnd(PV.pane, PV.pane, true);
}

// La cartella non è più mostrata: via la sua lista (e la tastiera torna alla lista principale)
static void pvPaneClear() {
    previewWatch(nullptr);
    pvThumbDragStop();
    delete PV.pane.cur;
    PV.pane = ListPane();
    PV.keys = false;
    PV.selectAfter.clear();
    PV.renameAfter = false;
    PV.selectNote.clear();
    PV.keepFirst = -1;
    dropRetarget(); // un trascinamento sopra l'anteprima non punta più a una cartella che non si vede
}

// Una cartella letta (l, dal thread) diventa la lista dell'anteprima. same: è la stessa cartella
// riletta (un'operazione, un cambiamento da fuori): restano selezione per nome, cursore, scorrimento,
// filtro e tastiera, con lo stesso codice della ricarica della lista principale (listReload).
// partial: lettura fermata prima del fondo (PvRes::more)
static void pvPaneSet(Listing* l, bool same, bool partial) {
    ListPane& p = PV.pane;
    previewWatch(l); // cambiamenti da fuori o dalle operazioni: si rilegge (stessa cartella: niente di nuovo)
    dropRetarget(); // un trascinamento fermo sopra l'anteprima: la destinazione è nella lista nuova
    p.hover = p.linkHover = -1;
    p.rowFade = HoverFade();
    p.zoom = A.prevZoom;
    if (same && p.cur) { // la geometria dell'ultimo frame resta: serve a tenere in vista il cursore
        PaneScope ps(&PV.pane);
        listReload(l, PV.selectAfter, PV.renameAfter, PV.selectNote, PV.selectQuiet);
        // La voce nuova o rinominata può stare oltre il punto dove la lettura si è fermata: non la si
        // aspetta, una rilettura molto più tardi la selezionerebbe (e aprirebbe la rinomina) senza motivo
        if (partial) { PV.selectAfter.clear(); PV.renameAfter = false; PV.selectNote.clear(); }
        return;
    }
    delete p.cur;
    p.cur = l;
    p.order.swap(l->order);
    std::vector<uint32_t>().swap(l->order); // come la lista (listReload): non resta l'ordine della cartella di prima
    p.filter.clear(); // i filtri sono della cartella mostrata
    p.colFilter.clear();
    p.view = p.order;
    p.counts.dirty = true; // l può stare all'indirizzo del Listing di prima
    p.selFlags.assign(l->e.size(), 0);
    p.sel = 0;
    p.anchor = -1;
    p.renaming = false;
    pvThumbDragStop();
    p.scrollY = p.scrollTarget = 0;
    p.cursorFor = nullptr;
    PV.keys = false;
    PV.keepFirst = -1;
    PV.selectAfter.clear();
    PV.renameAfter = false;
    PV.selectNote.clear();
}

// Niente da mostrare (cartella vuota, pannello chiuso): le richieste in corso diventano superate
static void pvClear() {
    PV.want = false;
    PV.item = PvItem();
    PV.shown = PvItem();
    PV.gen = workGen();
    InterlockedExchange64(PV.latest.get(), (LONG64)PV.gen);
    delete PV.pending;
    PV.pending = nullptr;
    PV.refreshAgain = false;
    PV.stale = false;
    if (!g_paneOther) KillTimer(A.hwnd, 12); // il timer è della finestra: serve all'anteprima del riquadro attivo
    pvSetResult(nullptr);
    pvPaneClear();
    PV.top = PV.topSub = 0;
    PV.mdY = 0;
    pvSelClear();
}

static void previewSync() {
    if (A.prevW <= 0) { // chiuso o senza spazio: niente letture, niente osservatore; torna con lo spazio
        if (PV.want) { pvClear(); PV.keyList = nullptr; PV.keyEntry = -2; }
        return;
    }
    const Listing* l = A.cur;
    int ei = (l && A.sel >= 0 && A.sel < (int)A.view.size()) ? (int)A.view[A.sel] : -1;
    if (l != PV.keyList || (l && l->gen != PV.keyGen) || ei != PV.keyEntry) {
        PV.keyList = l;
        PV.keyGen = l ? l->gen : 0;
        PV.keyEntry = ei;
        if (ei < 0) {
            if (PV.want) pvClear();
        } else {
            const Entry& e = l->e[ei];
            PvItem it;
            it.name.assign(l->name(e), e.nameLen);
            it.path = joinPath(l->path, it.name.c_str());
            it.attr = e.attr;
            it.drive = l->isDrives;
            it.icon = iconSource(it.name.c_str(), it.attr, iconDrive(l, e), l->zipLen != 0);
            it.size = l->isDrives ? 0 : e.size; // per le unità size è il tipo di unità
            it.mtime = e.mtime;
            // Una ricarica della cartella non rilegge un file che non è cambiato
            if (!PV.want || it.path != PV.item.path || it.mtime != PV.item.mtime || it.size != PV.item.size || it.attr != PV.item.attr) {
                PV.item = std::move(it);
                PV.want = true;
                pvRequest(false);
            }
        }
    }
    // Immagine ridotta per un'altra misura del pannello: la si rifà, a misura finita
    if (PV.res && PV.res->kind == PV_IMAGE && !PV.stale && A.colDrag < 0 && A.paneDrag < 0 && !A.inSizeMove && PV.gen == PV.res->gen) {
        int bw, bh, fw, fh;
        pvBox(bw, bh);
        pvFit(PV.res->imgW, PV.res->imgH, bw, bh, fw, fh);
        if (abs(fw - PV.res->w) > 2 || abs(fh - PV.res->h) > 2) pvRequest(true);
    }
}

static void onPreviewResult(PvRes* o) {
    // Dentro un PaneScope (un ciclo modale futuro) PV.pane è la lista principale: si applica all'uscita
    if (g_inPane) { g_paneAfter.push_back([o] { onPreviewResult(o); }); return; }
    // Dell'anteprima di un riquadro (panes.cpp): se non è quello attivo lo diventa per un momento; un
    // riquadro chiuso intanto non c'è più, e il suo thread nemmeno da contare
    int pane = paneOfPreview(o->owner);
    if (pane < 0) { delete o; return; }
    if (pane != A.pane) { PaneOn on(pane); onPreviewResult(o); return; }
    PV.running--;
    if (o->gen != PV.gen || !PV.want) { delete o; pvPump(); return; } // superato
    bool same = PV.shown.path == PV.item.path;
    if (!same) { PV.top = PV.topSub = 0; PV.mdY = 0; PV.mdSX.clear(); } // stessa voce (un log che cresce): si resta dove si era
    // Lo stesso testo riletto tiene selezione e tastiera (il file è cresciuto: l'inizio è quello di
    // prima); un'altra voce, o un altro contenuto, le perde
    bool sameText = same && o->kind == PV_TEXT && PV.res && PV.res->kind == PV_TEXT;
    bool textKeys = sameText && PV.keys;
    if (sameText) {
        int n = (int)o->text.size();
        PV.selAnchor = std::min(PV.selAnchor, n);
        PV.selCaret = std::min(PV.selCaret, n);
    } else {
        pvSelClear();
    }
    PV.shown = PV.item;
    // Una cartella: il suo Listing passa alla lista dell'anteprima (PvRes resta per contatori ed errore)
    if (o->kind == PV_DIR && o->dir && !o->err) { pvPaneSet(o->dir, same, o->more); o->dir = nullptr; }
    else pvPaneClear();
    // Lo stesso file riletto (un log che cresce, l'anteprima formattata accesa): i nodi chiusi restano,
    // per la riga dove cominciano. Un altro file si mostra tutto aperto
    if (same && PV.res)
        for (int k : PV.closed) {
            int line = PV.res->nodes[(size_t)k].line;
            auto it = std::lower_bound(o->nodes.begin(), o->nodes.end(), line, [](const PvNode& a, int l) { return a.line < l; });
            if (it != o->nodes.end() && it->line == line) it->closed = true;
        }
    if (textKeys) PV.keys = true; // pvPaneClear la ridà alla lista
    // L'anteprima formattata accesa o spenta su un Markdown (previewFormatChanged): il punto che era in
    // cima, ritrovato nell'altro modo; il Markdown letto lo cerca dopo l'impaginazione (drawPvMd)
    bool fmtMove = sameText && PV.fmtAt >= 0 && o->md.empty() != PV.res->md.empty();
    PV.mdAt = fmtMove && !o->md.empty() ? PV.fmtAt : -1;
    if (fmtMove && o->md.empty()) {
        PV.top = (int)(std::upper_bound(o->lines.begin(), o->lines.end(), (uint32_t)PV.fmtAt) - o->lines.begin()) - 1;
        PV.topSub = 0;
    }
    PV.fmtAt = -1;
    pvSetResult(o);
    // Il mouse (pvNodeHit, pvTextHit) legge le righe da PV.top prima del frame che lo sistema
    if (same && o->kind == PV_TEXT) pvTopClamp();
    PV.stale = false;
    KillTimer(A.hwnd, 12);
    static const wchar_t* kinds[] = { L"", L"testo", L"immagine", L"cartella", L"informazioni" };
    A.prevKind = kinds[o->kind];
    A.prevReadMs = o->readMs;
    A.prevDecodeMs = o->decodeMs;
    if (o->gen == PV.refreshGen) { // una rilettura, con selezione e scorrimento rimessi (pvPaneSet)
        A.prevRefreshCount++;
        A.prevRefreshLatency = nowMs() - A.prevRefreshStart;
    }
    A.dirty = true;
    pvPump();
    PV.refreshGen = 0;
    if (PV.refreshAgain) { PV.refreshAgain = false; previewRefresh(); }
}

static void previewToggle() {
    A.prevOpen = !A.prevOpen;
    if (!A.prevOpen) { // niente resta in memoria; riaprendo si rilegge
        pvClear();
        PV.keyList = nullptr;
        PV.keyEntry = -2;
    }
    settingsSave();
    layout();
    if (A.prevOpen && !A.prevW) notice(previewNoRoom(), true);
    A.hover = -1;
    A.dirty = true;
}

// A destra o in basso: ognuna con la sua misura. Il contenuto resta; un'immagine si rifà alla
// misura nuova (previewSync), la lista di una cartella si dispone di nuovo al frame
static void previewPlace(bool bottom) {
    if (A.prevBottom == bottom) return;
    A.prevBottom = bottom;
    settingsSave();
    layout();
    if (A.prevOpen && !A.prevW) notice(previewNoRoom(), true);
    A.hover = -1;
    A.dirty = true;
}

static int pvTopOffset();

// L'interruttore dell'anteprima formattata (opzioni): il file mostrato si rilegge, con colori e nodi
// o come testo semplice, e resta dov'era come una rilettura dello stesso file. Durante un caricamento:
// la richiesta che aspetta un thread prende l'opzione nuova; quella che si sta già leggendo ha preso
// la vecchia, e si rifà (la voce chiesta può essere un testo: non si sa ancora)
static void previewFormatChanged() {
    A.dirty = true;
    PV.fmtAt = -1;
    if (!PV.want) return;
    if (PV.pending) PV.pending->format = A.prevFormat;
    else if (PV.stale) pvRequest(false);
    else if (PV.res && PV.res->kind == PV_TEXT) {
        // Un Markdown passa tra letto (scorre in pixel) e testo semplice (scorre a righe): la posizione si
        // porta come il punto del file in cima, ritrovato quando arriva il risultato. JSON e XML hanno le
        // stesse righe nei due modi, e restano dove sono senza
        PV.fmtAt = pvTopOffset();
        pvRequest(true);
    }
}

// --- nodi richiudibili ----------------------------------------------------------------------
// Il nodo che comincia nella riga L (al più uno), o nullptr
static PvNode* pvNodeAt(int L) {
    std::vector<PvNode>& v = PV.res->nodes;
    auto it = std::lower_bound(v.begin(), v.end(), L, [](const PvNode& a, int l) { return a.line < l; });
    return it != v.end() && it->line == L ? &*it : nullptr;
}
static const PvNode* pvClosedAt(int L) {
    if (PV.closed.empty()) return nullptr;
    const PvNode* nd = pvNodeAt(L);
    return nd && nd->closed ? nd : nullptr;
}
// La riga che si vede dopo L: oltre il nodo, se L ne chiude uno
static int pvNextLine(int L) {
    const PvNode* nd = pvClosedAt(L);
    return nd ? nd->endLine + 1 : L + 1;
}
// La riga che si vede al posto di L: quella del nodo chiuso più esterno che la nasconde, o L
static int pvShownLine(int L) {
    for (int k : PV.closed) {
        const PvNode& nd = PV.res->nodes[(size_t)k];
        if (nd.line >= L) break;
        if (L <= nd.endLine) return nd.line; // in ordine di riga: il primo che la contiene è il più esterno
    }
    return L;
}
// Righe nascoste dai nodi chiusi che cominciano prima della riga L (tutte, con L oltre la fine)
static int pvHiddenBefore(int L) {
    int hidden = 0, end = -1;
    for (int k : PV.closed) {
        const PvNode& nd = PV.res->nodes[(size_t)k];
        if (nd.line >= L) break;
        if (nd.line <= end) continue; // dentro un nodo chiuso già contato
        int e = std::min(nd.endLine, L - 1);
        hidden += e - nd.line;
        end = nd.endLine;
    }
    return hidden;
}

// --- testo che va a capo --------------------------------------------------------------------
static int pvLineCount() { return (int)PV.res->lines.size(); }
static int pvLineStart(int L) { return (int)PV.res->lines[(size_t)L]; }
static int pvLineEnd(int L) { return (int)pvLineEndOf(*PV.res, L); }

// Fine della riga visiva che comincia in s (la riga logica finisce in e): a capo dopo l'ultimo
// spazio che ci sta, altrimenti dove finisce lo spazio
static int pvWrap(int s, int e, float width) {
    const wchar_t* t = PV.res->text.c_str();
    float w = 0;
    int lastSpace = -1;
    for (int i = s; i < e;) {
        int j = i;
        uint32_t cp = decodeUtf16(t, e, j);
        float a = monoAdv(cp, w);
        if (w + a > width && i > s) {
            if (lastSpace <= s) return i;
            // Una parola più lunga di una riga intera (file minimizzati) andrebbe a capo da sola
            // lasciando una riga quasi vuota: la si spezza qui. Basta misurarla fino a width.
            float ww = 0;
            for (int k = lastSpace; k < e && t[k] != L' ' && t[k] != L'\t' && ww <= width;) ww += monoAdv(decodeUtf16(t, e, k), ww);
            return ww > width ? i : lastSpace;
        }
        w += a;
        if (cp == L' ' || cp == L'\t') lastSpace = j;
        i = j;
    }
    return e;
}

static int pvRows(int L) { // righe visive della riga logica L (almeno una, anche vuota; un nodo chiuso una)
    if (pvClosedAt(L)) return 1;
    int s = pvLineStart(L), e = pvLineEnd(L), n = 0;
    do { s = pvWrap(s, e, PV.wrapW); n++; } while (s < e);
    return n;
}
// Una riga visiva giù o su, saltando le righe dei nodi chiusi
static bool pvStepDown(int& L, int& sub) {
    if (sub + 1 < pvRows(L)) { sub++; return true; }
    int nx = pvNextLine(L);
    if (nx < pvLineCount()) { L = nx; sub = 0; return true; }
    return false;
}
static bool pvStepUp(int& L, int& sub) {
    if (sub > 0) { sub--; return true; }
    if (L > 0) { L = pvShownLine(L - 1); sub = pvRows(L) - 1; return true; }
    return false;
}

// Sposta l'inizio del testo di delta righe visive; l'ultima riga non sale oltre il fondo
static void pvTextScroll(int delta) {
    int L = PV.top, sub = PV.topSub;
    for (int i = 0; i < abs(delta); i++)
        if (!(delta > 0 ? pvStepDown(L, sub) : pvStepUp(L, sub))) break;
    int mL = pvShownLine(pvLineCount() - 1), mS = pvRows(mL) - 1;
    for (int k = 1; k < PV.visRows && pvStepUp(mL, mS); k++) {}
    if (L > mL || (L == mL && sub > mS)) { L = mL; sub = mS; }
    PV.top = L;
    PV.topSub = sub;
}

// PV.top e PV.topSub dentro le righe del testo mostrato: il file riletto può essere più corto, la
// larghezza può essere cambiata
static void pvTopClamp() {
    int n = pvLineCount();
    if (n < 1) { PV.top = PV.topSub = 0; return; }
    PV.top = pvShownLine(std::max(0, std::min(PV.top, n - 1)));
    PV.topSub = std::max(0, std::min(PV.topSub, pvRows(PV.top) - 1));
}

static float pvLineH() { return (float)FM.lineH + px(ui::LINE_GAP); }

// Le righe visive nella vista, dall'alto (da PV.top e PV.topSub, come le ha sistemate drawPvText):
// per ognuna fn(L, s, q, e, y, cn), con la riga logica L, il pezzo [s, q) che sta nella riga visiva, la
// fine e della riga logica, la y e il nodo chiuso cn che comincia in L (nullptr se non c'è: allora la
// riga è una sola, il pezzo è tutta la riga L e dopo viene la riga oltre il nodo). fn restituisce
// false per fermarsi. Lo stesso giro per il disegno e per il mouse, così il carattere sotto il punto è
// quello disegnato lì. Restituisce le righe logiche finite nella vista (per la barra di scorrimento)
template <class Fn> static int pvEachRow(float y0, Fn&& fn) {
    int n = pvLineCount(), L = PV.top, s = pvLineStart(L), e = pvLineEnd(L), whole = 0;
    const PvNode* cn = pvClosedAt(L);
    if (!cn) for (int k = 0; k < PV.topSub; k++) s = pvWrap(s, e, PV.wrapW);
    float lh = pvLineH(), y = y0;
    for (int r = 0; r < PV.visRows && L < n; r++) {
        int q = cn ? e : pvWrap(s, e, PV.wrapW);
        if (!fn(L, s, q, e, y, cn)) break;
        y += lh;
        if (q >= e) {
            whole++;
            if ((L = pvNextLine(L)) < n) { s = pvLineStart(L); e = pvLineEnd(L); cn = pvClosedAt(L); }
        } else {
            s = q;
        }
    }
    return whole;
}

// Larghezza del testo da s a i, nella stessa riga visiva (tab0: dove comincia, per le tabulazioni)
static float pvRowX(int s, int i, float tab0 = 0) {
    const wchar_t* t = PV.res->text.c_str();
    float x = 0;
    for (int k = s; k < i;) x += monoAdv(decodeUtf16(t, i, k), tab0 + x);
    return x;
}

// Inizio del testo: dopo la colonna dei quadratini, se il file ha nodi
static float pvTextX(const PvGeom& g) {
    return g.x0 + (PV.res && !PV.res->nodes.empty() ? px(ui::NODE_BOX) + px(ui::GAP_M) : 0.0f);
}

// "… N voci" di un nodo chiuso, tra le due parentesi: " … 4 voci "
static std::wstring pvNodeLabel(const PvNode& nd) {
    return L" \x2026 " + withThousands(nd.items) + (nd.items == 1 ? L" voce " : L" voci ");
}
// Le parti della riga di un nodo chiuso, che comincia in s: il testo fino alla parentesi che apre
// (largo pre), "… N voci" (largo lab), poi dalla parentesi che chiude alla fine della sua riga.
// Un nodo chiuso non va a capo: se la riga non ci sta nella larghezza del testo (PV.wrapW), il testo
// prima della parentesi si taglia con "…" ([s, cut), largo cutW, poi "…" largo ell, poi da open), così
// "{ … N voci }" resta dentro il pannello, e si vede e si clicca. Nell'XML il tag che chiude può essere
// lui più largo del pannello: allora si taglia anche lui con "…" ([post, postCut), largo postW, poi
// "…" largo ell2, il resto della riga non si vede) e i due tag si dividono lo spazio a metà, o il più
// corto resta intero e l'altro prende il resto. Prima il tag che chiude usciva dal bordo e di quello
// che apre restava solo "…>". Disegno (drawPvText), mouse
// (pvNodeHit) e testo sotto il punto (pvTextHit) passano tutti da qui: la stessa geometria
struct PvClosedRow { int preEnd, post, postEnd, open, cut, postCut; float pre, lab, cutW, ell, postW, ell2; };
static PvClosedRow pvClosedRow(int s, const PvNode& nd) {
    PvClosedRow c;
    c.open = (int)nd.open;
    c.preEnd = c.open + 1;
    c.post = (int)nd.close;
    c.postEnd = pvLineEnd(nd.endLine);
    c.cut = c.open;
    c.postCut = c.postEnd;
    c.ell = c.ell2 = c.postW = 0;
    c.cutW = pvRowX(s, c.open);
    c.pre = c.cutW + pvRowX(c.open, c.preEnd, c.cutW);
    std::wstring l = pvNodeLabel(nd);
    auto labW = [&](float x0) {
        float w = 0;
        for (int k = 0; k < (int)l.size();) w += monoAdv(decodeUtf16(l.c_str(), (int)l.size(), k), x0 + w);
        return w;
    };
    c.lab = labW(c.pre);
    // La parentesi che chiude deve restare dentro: nell'XML tutto il tag che chiude, fino al ">"
    const wchar_t* t = PV.res->text.c_str();
    int ce = std::min(c.post + 1, c.postEnd);
    if (PV.res->xml) while (ce < c.postEnd && t[ce - 1] != L'>') ce++;
    float closeW = pvRowX(c.post, ce, c.pre + c.lab);
    if (PV.wrapW <= 0 || c.pre + c.lab + closeW <= PV.wrapW) return c;
    c.ell = monoAdv(0x2026, 0);
    float openW = pvRowX(c.open, c.preEnd), avail = PV.wrapW - openW - c.lab; // per il testo prima e il tag che chiude
    if (PV.res->xml && closeW > avail * ui::XML_CLOSE_SHARE && c.cutW + closeW > avail) { // il tag che chiude non ci sta con l'inizio della riga
        float b = std::max(avail * ui::XML_CLOSE_SHARE, avail - c.cutW) - c.ell, x = 0;
        int k = c.post;
        while (k < ce) {
            int j = k;
            float a = monoAdv(decodeUtf16(t, ce, j), x);
            if (x + a > b) break;
            x += a;
            k = j;
        }
        c.postCut = k;
        c.postW = x;
        c.ell2 = c.ell;
        closeW = x + c.ell2;
    }
    float budget = c.cutW <= avail - closeW ? c.cutW : avail - c.ell - closeW; // intero, o tagliato col suo "…"
    float x = 0;
    int k = s;
    while (k < c.open) {
        int j = k;
        float a = monoAdv(decodeUtf16(t, c.open, j), x);
        if (x + a > budget) break;
        x += a;
        k = j;
    }
    c.cut = k;
    c.cutW = x;
    if (k == c.open) c.ell = 0; // niente da tagliare (la riga comincia con la parentesi): niente "…" né il suo spazio
    c.pre = x + c.ell + pvRowX(c.open, c.preEnd, x + c.ell);
    c.lab = labW(c.pre);
    if (c.postCut < c.postEnd) c.postW = pvRowX(c.post, c.postCut, c.pre + c.lab); // le tabulazioni da dove si disegna
    return c;
}

// Il carattere di [s, q) prima del quale cade dx (metà carattere a sinistra o a destra), o q.
// under: quello sotto dx, per il doppio clic (sulla metà destra dell'ultima lettera di una parola il
// confine più vicino è lo spazio dopo, e si prenderebbero gli spazi)
static int pvScanHit(int s, int q, float dx, float tab0, bool under) {
    const wchar_t* t = PV.res->text.c_str();
    float cx = 0;
    for (int i = s; i < q;) {
        int j = i;
        float a = monoAdv(decodeUtf16(t, q, j), tab0 + cx);
        if (dx < cx + (under ? a : a * 0.5f)) return i;
        cx += a;
        i = j;
    }
    return q;
}

// Selezione nel Markdown letto: con la sua impaginazione, più avanti
static bool mdLaidOut();
static void previewTableHover(int x, int y);
static int mdHit(int x, int y, bool under, int* line);
static void mdSelectWord(int i, int li);
static void mdSelectPara(int li);
static std::wstring mdCopy(int a, int b);
// Il testo mostrato è il Markdown letto (drawPvMd), non il testo semplice
static bool pvIsMd() { return PV.res && !PV.res->md.empty(); }

// Il punto (x, y) nel testo: l'offset del carattere prima del quale cade (metà carattere a
// sinistra o a destra). Sopra il testo l'inizio della prima riga visibile, sotto la fine dell'ultima.
// Su un nodo chiuso: il testo prima, "… N voci" (le sue parentesi, dalla parte più vicina), il testo dopo.
// under: il carattere sotto il punto (pvScanHit)
static int pvTextHit(int x, int y, bool under = false) {
    if (pvIsMd()) return mdHit(x, y, under, nullptr);
    PvGeom g = pvGeom();
    float dx = x - pvTextX(g), lh = pvLineH();
    int hit = 0;
    pvEachRow(g.bodyTop, [&](int, int s, int q, int, float ry, const PvNode* cn) {
        if (y < ry) { hit = s; return false; }
        if (cn) {
            PvClosedRow c = pvClosedRow(s, *cn);
            hit = c.postEnd;
            if (y >= ry + lh) return true;
            if (dx < c.cutW) hit = pvScanHit(s, c.cut, dx, 0, under);
            else if (dx < c.cutW + c.ell) hit = under || dx < c.cutW + c.ell * 0.5f ? c.cut : c.open; // il "…" del testo tagliato
            else if (dx < c.pre) hit = pvScanHit(c.open, c.preEnd, dx - c.cutW - c.ell, c.cutW + c.ell, under);
            else if (dx < c.pre + c.lab) hit = dx < c.pre + c.lab * 0.5f ? c.preEnd : c.post;
            else if (float d = dx - c.pre - c.lab; c.postCut < c.postEnd && d >= c.postW) // il "…" del tag tagliato
                hit = under || d < c.postW + c.ell2 * 0.5f ? c.postCut : c.postEnd;
            else hit = pvScanHit(c.post, c.postCut, d, c.pre + c.lab, under);
            return false;
        }
        hit = q;
        if (y >= ry + lh) return true; // più in basso: intanto la fine di questa riga
        hit = pvScanHit(s, q, dx, 0, under);
        return false;
    });
    return hit;
}

// Il nodo sotto il punto, come indice in PvRes::nodes: il quadratino (tutta la sua colonna, alta
// quanto la prima riga visiva del nodo) o "… N voci" di un nodo chiuso; -1 altrimenti
static int pvNodeHit(int x, int y) {
    if (!PV.textShown || g_inPane || !PV.res || PV.res->nodes.empty()) return -1;
    PvGeom g = pvGeom();
    if (!inPreview(x, y) || y < g.bodyTop || y >= g.bodyBot) return -1;
    float tx = pvTextX(g), lh = pvLineH();
    int hit = -1;
    pvEachRow(g.bodyTop, [&](int L, int s, int, int, float ry, const PvNode* cn) {
        if (y >= ry + lh) return true;
        if (y < ry || s != pvLineStart(L)) return false; // il quadratino sta nella prima riga visiva
        PvNode* nd = pvNodeAt(L);
        if (!nd) return false;
        bool on = x >= g.x0 - A.padX && x < tx;
        if (!on && cn) {
            PvClosedRow c = pvClosedRow(s, *cn);
            on = x >= tx + c.pre && x < tx + c.pre + c.lab;
        }
        if (on) hit = (int)(nd - PV.res->nodes.data());
        return false;
    });
    return hit;
}

// Tooltip del quadratino, come quello dell'intestazione di un gruppo: cos'è, quante voci, cosa fa il
// clic. owner: il contenuto per cui l'indice valeva (un altro file, o lo stesso riletto, non è più lui)
static const void* previewNodeOwner() { return PV.res; }
static bool previewNodeTip(int k, const void* owner) {
    if (!PV.res || owner != PV.res || k < 0 || k >= (int)PV.res->nodes.size()) return false;
    const PvNode& nd = PV.res->nodes[(size_t)k];
    bool xml = PV.res->xml, obj = !xml && PV.res->text[nd.open] == L'{';
    T.title = xml ? L"Elemento" : obj ? L"Oggetto" : L"Array";
    tipRow(L"Voci", withThousands(nd.items));
    tipRow(L"", std::wstring(nd.closed ? L"Clic: apri " : L"Clic: chiudi ") + (xml ? L"l'elemento" : obj ? L"l'oggetto" : L"l'array"));
    return true;
}

// Chiude o apre un nodo (clic sul quadratino o su "… N voci"). La riga in cima resta dov'è; chiudendo
// vicino al fondo il testo scende, come la rotellina, per non lasciare spazio vuoto sotto
static void pvNodeToggle(int k) {
    PvNode& nd = PV.res->nodes[(size_t)k];
    nd.closed = !nd.closed;
    int hover = PV.nodeHover;
    pvClosedRebuild();
    PV.nodeHover = hover;
    PV.top = pvShownLine(PV.top);
    if (pvClosedAt(PV.top)) PV.topSub = 0;
    if (PV.wrapW > 0) pvTextScroll(0);
    A.dirty = true;
}

// Mouse sopra un quadratino o "… N voci": la riga si illumina, in dissolvenza (drawPvText). true se è
// cambiato
static bool previewNodeHover(int x, int y) {
    int h = PV.selDrag ? -1 : pvNodeHit(x, y);
    if (h == PV.nodeHover) return false;
    PV.nodeHover = h;
    A.dirty = true;
    return true;
}

// Classe di un carattere per il doppio clic: spazi, lettere e cifre, a capo, il resto
static int pvCharClass(wchar_t c) {
    if (c == L' ' || c == L'\t') return 0;
    if (iswalnum(c) || c == L'_' || (c >= 0xD800 && c <= 0xDFFF)) return 1;
    if (c == L'\r' || c == L'\n') return 2;
    return 3;
}

// Doppio clic: la parola (o la serie di spazi, o di segni) che contiene i; oltre la fine della
// riga, quella prima
static void pvSelectWord(int i) {
    const std::wstring& t = PV.res->text;
    int n = (int)t.size();
    if (i > 0 && (i >= n || pvCharClass(t[(size_t)i]) == 2) && pvCharClass(t[(size_t)i - 1]) != 2) i--;
    PV.selAnchor = PV.selCaret = i;
    if (i >= n || pvCharClass(t[(size_t)i]) == 2) return;
    int c = pvCharClass(t[(size_t)i]), a = i, b = i + 1;
    while (a > 0 && pvCharClass(t[(size_t)a - 1]) == c) a--;
    while (b < n && pvCharClass(t[(size_t)b]) == c) b++;
    PV.selAnchor = a;
    PV.selCaret = b;
}

// Triplo clic: la riga del file che contiene i, col suo a capo (non il pezzo spezzato a kPvLineMax)
static void pvSelectLine(int i) {
    const std::wstring& t = PV.res->text;
    int n = (int)t.size(), a = i, b = i;
    while (a > 0 && t[(size_t)a - 1] != L'\n' && t[(size_t)a - 1] != L'\r') a--;
    while (b < n && t[(size_t)b] != L'\n' && t[(size_t)b] != L'\r') b++;
    if (b < n && t[(size_t)b] == L'\r') { b++; if (b < n && t[(size_t)b] == L'\n') b++; }
    else if (b < n) b++; // \n
    PV.selAnchor = a;
    PV.selCaret = b;
}
// Il Markdown letto scorre in pixel (le righe hanno altezze diverse); il fondo non sale oltre la vista
static void mdScroll(float dy) {
    PV.mdY = floorf(std::max(0.0f, std::min(PV.mdY + dy, PV.mdH - PV.mdView)));
}
// Il passo dello scorrimento del Markdown (rotellina, selezione trascinata oltre i bordi): una riga di
// testo normale, perché le righe hanno altezze diverse
static float mdLineStep() { return (float)F.lineH + px(ui::LINE_GAP); }

static bool previewWheel(int x, int y, float lines) {
    if (!inPreview(x, y)) return false;
    if (!PV.res) return true;
    if (ListPane* p = PV.paneShown ? pvPane() : nullptr) { // una cartella: scorre come la lista
        PaneScope ps(p);
        listWheel(lines);
        return true;
    }
    PV.wheelAcc -= lines * ui::WHEEL_LINES; // righe a scatto come la lista; i touchpad danno frazioni
    int d = (int)PV.wheelAcc;
    PV.wheelAcc -= (float)d;
    if (!d) return true;
    if (pvIsMd()) {
        mdScroll(d * mdLineStep());
        previewTableHover(x, y); // sotto il mouse ora c'è un'altra riga, forse un'altra tabella
    } else if (PV.res->kind == PV_TEXT && pvLineCount() > 0 && PV.wrapW > 0) pvTextScroll(d);
    A.dirty = true;
    return true;
}

// Corpo dell'anteprima di una cartella sotto il punto (fuori da un PaneScope): la sua lista, per i
// PaneScope del mouse; nullptr altrove
static ListPane* pvPaneAt(int x, int y) {
    ListPane* p = PV.paneShown ? pvPane() : nullptr;
    if (!p || x < p->listX || x >= p->listR || y < p->listTop || y >= p->listTop + p->listH) return nullptr;
    return p;
}
// Controllo della vista nella banda dell'anteprima (solo per una cartella)
static bool pvViewAt(int x, int y) {
    return PV.viewW > 0 && inPreview(x, y) && y >= A.prevY + A.prevH - A.statusH && x >= PV.viewX && x < PV.viewX + PV.viewW;
}

// --- selezione del testo --------------------------------------------------------------------
// Il corpo di un testo disegnato è sotto il punto (dal bordo con la lista a quello della finestra)
static bool pvTextAt(int x, int y) {
    if (!PV.textShown || g_inPane) return false;
    PvGeom g = pvGeom();
    return inPreview(x, y) && y >= g.bodyTop && y < g.bodyBot;
}

// --- tabelle del Markdown che scorrono di lato (DESIGN.md, "Markdown letto", tabelle) ---
// Lo scorrimento della tabella bi, e lo spostamento entro quanto può scorrere (true se è cambiato).
// Solo con l'impaginazione del contenuto mostrato (mdLaidOut), che ha dato a mdSX un posto per blocco
static float mdSx(size_t bi) { return bi < PV.mdSX.size() ? PV.mdSX[bi] : 0.0f; }
static bool mdSetX(size_t bi, float v) {
    float was = PV.mdSX[bi];
    PV.mdSX[bi] = std::max(0.0f, std::min(floorf(v), PV.mdB[bi].sxMax));
    return PV.mdSX[bi] != was;
}
// La tabella che scorre di lato sotto il punto (l'indice del blocco), -1 nessuna: dalla prima riga a
// GAP_S sotto il posto della barra (così la barra si prende alta quanto SCROLL_W), dal rientro al bordo
// destro del testo
static int mdTableAt(int x, int y) {
    if (!pvTextAt(x, y) || !pvIsMd() || !mdLaidOut()) return -1;
    PvGeom g = pvGeom();
    float dy = (float)y - g.bodyTop + PV.mdY, gs = px(ui::GAP_S);
    const std::vector<MdBox>& B = PV.mdB;
    size_t k = (size_t)(std::upper_bound(B.begin(), B.end(), dy, [](float v, const MdBox& b) { return v < b.top; }) - B.begin());
    // L'ultimo blocco che comincia sopra dy, o quello prima, se la sua barra sporge nel blocco dopo
    for (size_t i = k; i > 0 && i + 2 > k; i--) {
        const MdBox& b = B[i - 1];
        if (b.sxMax > 0 && dy < b.bot + gs) return x >= g.x0 + b.left && x < g.x1 ? (int)(i - 1) : -1;
    }
    return -1;
}
// La riga li (indice in PV.mdL) è di una tabella che scorre: il suo blocco, se no -1
static int mdLineTable(int li) {
    if (li < 0 || !mdLaidOut()) return -1;
    uint32_t bi = PV.mdL[(size_t)li].block;
    return PV.mdB[bi].sxMax > 0 ? (int)bi : -1;
}
// La barra della tabella bi, nella finestra: il binario dal rientro al bordo destro del testo (la parte
// della tabella che si vede) e la linea sotto la griglia; il cursore come lo disegna drawPanelScrollH
struct MdBar { float x, w, above, t0, tl; };
static bool mdBar(size_t bi, MdBar& r) {
    PvGeom g = pvGeom();
    const MdBox& b = PV.mdB[bi];
    r.x = g.x0 + b.left;
    r.w = g.x1 - r.x;
    r.above = g.bodyTop - PV.mdY + b.grid;
    return panelThumb(r.w, mdSx(bi), r.w, r.w + b.sxMax, r.t0, r.tl);
}
// La barra sotto il punto: la tabella, se no -1. Sotto la griglia, alta GAP_S + EDGE + GAP_S (SCROLL_W)
static int mdBarAt(int x, int y) {
    int bi = mdTableAt(x, y);
    MdBar r;
    if (bi < 0 || !mdBar((size_t)bi, r)) return -1;
    return (float)y >= r.above && (float)y < r.above + 2 * px(ui::GAP_S) + px(ui::EDGE) ? bi : -1;
}
// Il mouse sopra una tabella che scorre: si vede la sua barra (con la dissolvenza, in drawPreviewBody).
// Mentre se ne trascina la barra resta quella
static void previewTableHover(int x, int y) {
    if (g_paneOther) return; // la rotellina su un riquadro non attivo: niente hover lì (DESIGN §7, "Riquadri")
    int h = PV.barDrag >= 0 ? PV.barDrag : mdTableAt(x, y);
    if (h != PV.mdHot) { PV.mdHot = h; A.dirty = true; }
}
// Rotellina di lato, o Maiusc+rotellina (notches: verso destra), sopra una tabella che scorre: la sposta
// di WHEEL_LINES righe di testo per scatto, come in verticale; i touchpad danno frazioni di pixel, che si
// accumulano. false altrove: lì la rotellina fa quello che faceva
static bool previewHWheel(int x, int y, float notches) {
    int bi = mdTableAt(x, y);
    if (bi < 0) return false;
    PV.hwheelAcc += notches * ui::WHEEL_LINES * mdLineStep();
    float d = (float)(int)PV.hwheelAcc;
    PV.hwheelAcc -= d;
    if (d != 0 && mdSetX((size_t)bi, PV.mdSX[(size_t)bi] + d)) A.dirty = true;
    return true;
}
// Clic sulla barra di una tabella: sul cursore lo si tiene dove lo si è preso; sul binario il cursore
// salta lì, centrato sul mouse, e si trascina da lì, come la barra della lista
static bool mdBarDown(int x, int y) {
    int bi = mdBarAt(x, y);
    MdBar r;
    if (bi < 0 || !mdBar((size_t)bi, r)) return false;
    float m = (float)x - r.x;
    if (m < r.t0 || m > r.t0 + r.tl) {
        mdSetX((size_t)bi, (m - r.tl * 0.5f) / std::max(1.0f, r.w - r.tl) * PV.mdB[(size_t)bi].sxMax);
        mdBar((size_t)bi, r);
    }
    PV.barDrag = PV.mdHot = bi;
    PV.barOff = m - r.t0;
    SetCapture(A.hwnd);
    A.dirty = true;
    return true;
}
static void mdBarMove(int x) {
    size_t bi = (size_t)PV.barDrag;
    MdBar r;
    if (!mdLaidOut() || bi >= PV.mdB.size() || !mdBar(bi, r)) { pvSelDragStop(); return; } // un altro contenuto
    if (mdSetX(bi, ((float)x - r.x - PV.barOff) / std::max(1.0f, r.w - r.tl) * PV.mdB[bi].sxMax)) A.dirty = true;
}

// Clic nel testo: dà la tastiera all'anteprima e comincia una selezione (con Shift la allunga dal
// suo inizio); subito dopo un doppio clic, nello stesso punto, prende la riga (nel Markdown letto
// il paragrafo). Sulla barra di una
// tabella la trascina
static bool previewTextDown(int x, int y, bool shift) {
    if (!pvTextAt(x, y)) return false;
    PV.keys = true;
    A.dirty = true;
    if (mdBarDown(x, y)) return true;
    if (int k = pvNodeHit(x, y); k >= 0) { pvNodeToggle(k); return true; } // quadratino o "… N voci"
    int line = -1, i = pvIsMd() ? mdHit(x, y, false, &line) : pvTextHit(x, y);
    if (nowMs() - PV.dblAt < GetDoubleClickTime() && abs(x - PV.dblPt.x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
        abs(y - PV.dblPt.y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2) {
        PV.dblAt = -1e9;
        if (pvIsMd()) mdSelectPara(line); // fino agli a capo veri
        else pvSelectLine(i);
        return true;
    }
    if (!shift) PV.selAnchor = i;
    PV.selCaret = i;
    PV.selDrag = true;
    PV.dragX = x;
    PV.dragY = y;
    PV.dragAcc = PV.dragAccX = 0;
    SetCapture(A.hwnd);
    SetTimer(A.hwnd, 20, ui::DRAG_TICK, nullptr); // oltre i bordi il testo scorre (pvSelTick)
    return true;
}

static bool previewTextDblClk(int x, int y) {
    if (!pvTextAt(x, y)) return false;
    // Sul quadratino il secondo clic non fa niente, come sull'intestazione di un gruppo: non riapre ciò
    // che il primo ha chiuso, e non è una parola da selezionare. Sulla barra di una tabella è un clic
    // come il primo (non c'è una parola da prendere)
    if (pvNodeHit(x, y) >= 0) return true;
    if (mdBarDown(x, y)) return true;
    if (pvIsMd()) {
        int line = -1, i = mdHit(x, y, true, &line); // il carattere sotto il mouse
        mdSelectWord(i, line);
    } else {
        pvSelectWord(pvTextHit(x, y, true)); // il carattere sotto il mouse, come nel Markdown
    }
    PV.keys = true;
    PV.dblAt = nowMs();
    PV.dblPt = POINT{ x, y };
    A.dirty = true;
    return true;
}

// Trascinando la selezione: la fine va al punto del mouse (PV.dragX, dragY), che il mouse si sia mosso o
// che il testo sia scorso sotto di lui; si vede la barra della tabella in cui si seleziona, anche col
// mouse oltre i suoi bordi (scorre)
static void pvDragCaret() {
    int line = -1, c = pvIsMd() ? mdHit(PV.dragX, PV.dragY, false, &line) : pvTextHit(PV.dragX, PV.dragY);
    if (c != PV.selCaret) { PV.selCaret = c; A.dirty = true; }
    if (int h = mdLineTable(line); h != PV.mdHot) { PV.mdHot = h; A.dirty = true; }
}

static bool previewTextMove(int x, int y, WPARAM wp) {
    if (PV.barDrag >= 0) { // la barra di una tabella
        if (!(wp & MK_LBUTTON) || !PV.textShown) { pvSelDragStop(); return false; }
        mdBarMove(x);
        return true;
    }
    if (!PV.selDrag) return false;
    if (!(wp & MK_LBUTTON) || !PV.textShown) { pvSelDragStop(); return false; } // il rilascio si è perso
    PV.dragX = x;
    PV.dragY = y;
    pvDragCaret();
    return true;
}

static bool previewTextUp(int x, int y) {
    if (!PV.selDrag && PV.barDrag < 0) return false;
    pvSelDragStop();
    previewTableHover(x, y); // la barra resta solo se il mouse è sulla sua tabella
    return true;
}

// Le righe intere da scorrere in questo passo del timer (dragScrollRows), con le frazioni che restano in
// acc per il passo dopo; col mouse dentro i bordi (d 0) niente, e acc si azzera
static int pvDragSteps(float d, float lh, float& acc) {
    if (d == 0) { acc = 0; return 0; }
    acc += dragScrollRows(d, lh);
    int k = (int)acc;
    acc -= (float)k;
    return k;
}

// Di lato, mentre si trascina nel Markdown: la tabella della riga sotto il mouse scorre se il mouse è
// prima del suo rientro o oltre il bordo destro del testo, come il testo in verticale. true se si è mossa
static bool mdSelTickX(const PvGeom& g, float lh) {
    int line = -1;
    mdHit(PV.dragX, PV.dragY, false, &line);
    int bi = mdLineTable(line);
    float l = bi >= 0 ? g.x0 + PV.mdB[(size_t)bi].left : 0;
    float d = bi < 0 ? 0 : PV.dragX < l ? PV.dragX - l : PV.dragX >= g.x1 ? PV.dragX - g.x1 + 1 : 0;
    int k = pvDragSteps(d, lh, PV.dragAccX);
    return k && mdSetX((size_t)bi, PV.mdSX[(size_t)bi] + k * lh);
}

// Timer 20, mentre si trascina: col mouse sopra o sotto le righe il testo scorre, più veloce quanto
// più il mouse è lontano, come il rettangolo della lista (dragScrollRows); nel
// Markdown, oltre i bordi di una tabella che scorre, anche la tabella di lato
static void pvSelTick() {
    if (!PV.selDrag || GetCapture() != A.hwnd || !PV.textShown) { pvSelDragStop(); return; }
    PvGeom g = pvGeom();
    // Il Markdown scorre in pixel, col passo della rotellina, fino al bordo del corpo
    bool md = pvIsMd();
    float lh = md ? mdLineStep() : pvLineH(), top = g.bodyTop, bot = md ? g.bodyBot : g.bodyTop + PV.visRows * lh;
    bool moved = md && mdSelTickX(g, lh);
    float d = PV.dragY < top ? PV.dragY - top : PV.dragY > bot ? PV.dragY - bot : 0;
    int k = pvDragSteps(d, lh, PV.dragAcc);
    if (k && md) {
        float y0 = PV.mdY;
        mdScroll(k * lh);
        moved |= PV.mdY != y0; // se no già in cima o in fondo
    } else if (k) {
        int top0 = PV.top, sub0 = PV.topSub;
        pvTextScroll(k);
        moved |= PV.top != top0 || PV.topSub != sub0;
    }
    if (!moved) return;
    pvDragCaret(); // il testo è scorso sotto il mouse fermo: forse un'altra tabella
    A.dirty = true;
}

// La tastiera è del testo dell'anteprima, e il testo si vede
static bool previewTextHasKeys() { return PV.keys && PV.textShown && !g_inPane; }
static bool pvTextHasSel() { return PV.selAnchor != PV.selCaret; }

// Copia (Ctrl+C e il menu del testo): la parte selezionata, com'è nel file (del Markdown letto il testo
// che si vede, mdCopy), sul thread degli appunti
static void previewTextCopy() {
    if (!PV.textShown || !pvTextHasSel()) { notice(L"Nessun testo selezionato", true); return; }
    double t0 = nowMs();
    int a = std::min(PV.selAnchor, PV.selCaret), b = std::max(PV.selAnchor, PV.selCaret);
    std::wstring s = pvIsMd() ? mdCopy(a, b) : PV.res->text.substr((size_t)a, (size_t)(b - a));
    if (s.empty()) { notice(L"Nessun testo selezionato", true); return; } // solo segni nascosti
    A.textCopyChars = (int)s.size();
    clipSetText(new ClipSet{ A.hwnd, std::move(s), L"Testo copiato", L"Impossibile copiare il testo" });
    A.textCopyMs = nowMs() - t0; // F12
}

// Seleziona tutto (Ctrl+A e il menu del testo): il testo letto, fino a 256 KB
static void previewTextAll() {
    if (!PV.textShown) return;
    pvSelDragStop();
    PV.selAnchor = 0;
    PV.selCaret = (int)PV.res->text.size();
    A.dirty = true;
}

// Tasti con la tastiera nel testo dell'anteprima: Ctrl+C copia la selezione, Ctrl+A prende tutto,
// Esc toglie la selezione e poi ridà la tastiera alla lista. Gli altri tasti restano della lista
static bool previewTextKey(WPARAM vk, bool ctrl, bool shift, bool alt) {
    if (!previewTextHasKeys() || alt || shift) return false;
    if (ctrl && vk == 'C') { previewTextCopy(); return true; }
    if (ctrl && vk == 'A') { previewTextAll(); return true; }
    if (!ctrl && vk == VK_ESCAPE) {
        pvSelDragStop();
        if (pvTextHasSel()) PV.selAnchor = PV.selCaret;
        else PV.keys = false;
        A.dirty = true;
        return true;
    }
    return false;
}

// --- disegno --------------------------------------------------------------------------------
// Banda in fondo, con le parti della barra di stato della lista (render.cpp): a destra il tipo
// di contenuto, disegnato come la vista della lista; per una cartella è la sua vista e si sceglie
// come quella (choose: fondo sotto il mouse e col menu aperto), per gli altri contenuti dipende
// dalla voce e non ha fondo. Prima i dati, se ci sono (data). Restituisce il bordo destro libero.
static float pvBar(const PvGeom& g, uint32_t icon, const wchar_t* name, bool data, bool choose = false) {
    float w = barViewW(name, kViewNames, kViewCount), right = g.x1 + px(ui::GAP_S), ha = 0;
    if (choose) {
        PV.viewX = right - w;
        PV.viewW = w;
        ha = !g_paneOther && A.menu.open && A.menu.kind == MENU_VIEW && A.menu.preview ? 1.0f : hoverAlpha(PV.viewFade, 0);
    }
    return drawBarView(right, g.footY, w, icon, name, ha, data);
}

// Geometria della lista dell'anteprima: dal bordo con la lista principale al bordo della finestra,
// sotto l'intestazione (a destra le righe sono allineate a quelle della lista), fino alla banda in
// fondo. A destra, stretto, in Dettagli ha solo Dimensione; in basso è largo come la lista e ha le
// colonne scelte (colWanted), tranne Destinazione: i collegamenti dell'anteprima non si leggono
static void pvPaneLayout() {
    PvGeom g = pvGeom();
    float x0 = g.x0 - A.padX, x1 = g.x1 + A.padX, top = g.top + A.headH, bottom = g.footY;
    PaneScope ps(&PV.pane);
    LayoutKeep k = layoutKeep();
    A.listX = x0;
    A.listR = x1;
    A.listTop = top;
    A.listH = std::max(0.0f, bottom - top);
    fltLayout(); // nella banda in fondo, come nella barra di stato della lista
    layoutItems(!A.prevBottom, k);
    if (PV.keepFirst >= 0) { scrollToItem(PV.keepFirst); PV.keepFirst = -1; }
    clampScroll();
}

// Dati prima del tipo di contenuto, in C_DIM come i contatori, allineati a destra; se non ci stanno
// finiscono in "…"
static void pvBarData(const PvGeom& g, float right, const std::wstring& t) {
    float w = (float)textWidth(t.c_str(), (int)t.size());
    drawText(std::max(g.x0, right - w), g.footY + floorf((A.statusH - F.lineH) * 0.5f), t, C_DIM, right);
}

static void pvNote(const PvGeom& g, const wchar_t* t) {
    drawText(g.x0, g.bodyTop, t, (int)wcslen(t), C_DIM, g.x1);
}

static uint32_t pvSynColor(int cls) {
    switch (cls) {
    case SYN_KEY:     return C_SYN_KEY;
    case SYN_STRING:  return C_SYN_STRING;
    case SYN_NUMBER:  return C_SYN_NUMBER;
    case SYN_LITERAL: return C_SYN_LITERAL;
    case SYN_PLAIN:   return C_TEXT;
    default:          return C_DIM; // punteggiatura e commenti
    }
}

// Il testo [s, q) a x, a pezzi coi colori della sintassi (C_TEXT senza anteprima formattata); tab0
// come in drawMono. Restituisce la larghezza disegnata
static float pvDrawRun(float x, float y, int s, int q, float maxX, float tab0) {
    const PvRes& o = *PV.res;
    const wchar_t* t = o.text.c_str();
    if (o.syn.empty()) return drawMono(x, y, t + s, q - s, C_TEXT, maxX, tab0);
    size_t k = (size_t)(std::upper_bound(o.syn.begin(), o.syn.end(), (uint32_t)s << 3 | 7) - o.syn.begin()); // il primo dopo s
    int cls = k ? (int)(o.syn[k - 1] & 7) : SYN_PLAIN;
    float w = 0;
    for (int a = s; a < q;) {
        int b = k < o.syn.size() ? std::min(q, (int)(o.syn[k] >> 3)) : q;
        if (b > a) w += drawMono(x + w, y, t + a, b - a, pvSynColor(cls), maxX, tab0 + w);
        if (b >= q) break;
        cls = (int)(o.syn[k++] & 7);
        a = b;
    }
    return w;
}

// Quadratino di un nodo nella colonna a sinistra del testo, centrato nella riga: − aperto, + chiuso.
// Lato dispari, così il segno cade al centro di un pixel.
// hot: la dissolvenza dell'hover (0 lontano dal mouse, 1 sotto), che porta bordo e segno ai colori dell'hover
static void pvDrawNodeBox(float x, float y, float lh, bool closed, float hot) {
    float b = (float)((int)px(ui::NODE_BOX) | 1), in = px(ui::GAP_XS);
    float bx = floorf(x), by = floorf(y + (lh - b) * 0.5f), m = floorf(b * 0.5f);
    auto box = [&](uint32_t edge, uint32_t sign) {
        rect(bx, by, b, 1, edge);
        rect(bx, by + b - 1, b, 1, edge);
        rect(bx, by + 1, 1, b - 2, edge);
        rect(bx + b - 1, by + 1, 1, b - 2, edge);
        rect(bx + 1 + in, by + m, b - 2 - 2 * in, 1, sign);
        if (closed) rect(bx + m, by + 1 + in, 1, b - 2 - 2 * in, sign);
    };
    box(C_FAINT, C_DIM);
    if (hot > 0) box(fadeA(C_DIM, hot), fadeA(C_TEXT, hot)); // sopra: in dissolvenza verso i colori dell'hover
}

// Banda in fondo di un testo (anche il Markdown letto): codifica, righe e dimensione, o la parte letta
static void pvTextFoot(const PvGeom& g) {
    const PvRes& o = *PV.res;
    std::wstring foot = o.enc;
    wchar_t b[64], lim[32];
    fmtSize(o.fileSize, b);
    fmtSize(kPvTextMax, lim);
    if (o.truncated) foot += L" \x00B7 primi " + std::wstring(lim) + L" di " + b;
    else if (!o.text.empty()) foot += L" \x00B7 " + withThousands((uint64_t)o.lineCount) + (o.lineCount == 1 ? L" riga" : L" righe") + L" \x00B7 " + b;
    pvBarData(g, pvBar(g, IC_TEXT, L"Testo", true), foot);
}

static void drawPvText(const PvGeom& g) {
    const PvRes& o = *PV.res;
    monoEnsure();
    float lh = pvLineH(), tx = pvTextX(g);
    int rows = std::max(1, (int)((g.bodyBot - g.bodyTop) / lh));
    PV.visRows = rows;
    PV.wrapW = g.x1 - tx;
    pvTextFoot(g);
    if (o.text.empty() && pvLineCount() <= 1) { pvNote(g, L"File vuoto"); return; }
    int n = pvLineCount();
    pvTopClamp();
    PV.textShown = true;
    // Selezione sotto il testo: C_SEL_TEXT con la tastiera nell'anteprima, C_SEL senza (come una
    // voce selezionata della lista che non ha la tastiera). Se continua oltre la fine di una riga,
    // anche il suo a capo: uno spazio in più
    int sa = std::min(PV.selAnchor, PV.selCaret), sb = std::max(PV.selAnchor, PV.selCaret);
    uint32_t selCol = PV.keys ? C_SEL_TEXT : C_SEL;
    float space = monoAdv(L' ', 0);
    // La parte selezionata di [a, b), che nella riga comincia a x (tab0 per le tabulazioni)
    auto selRun = [&](float x, float y, int a, int b, float tab0) {
        int lo = std::max(sa, a), hi = std::min(sb, b);
        if (lo >= hi) return;
        float x0 = x + pvRowX(a, lo, tab0);
        rect(x0, y, std::min(pvRowX(lo, hi, tab0 + x0 - x), g.x1 - x0), lh, selCol);
    };
    float rowL = g.x0 - A.padX, rowR = g.x1 + A.padX; // la riga di un nodo sotto il mouse, da bordo a bordo
    int whole = pvEachRow(g.bodyTop, [&](int L, int s, int q, int e, float y, const PvNode* cn) {
        const PvNode* nd = !o.nodes.empty() && s == pvLineStart(L) ? pvNodeAt(L) : nullptr; // quadratino nella prima riga visiva
        float ha = nd ? hoverAlpha(PV.nodeFade, (int)(nd - o.nodes.data())) : 0.0f;
        if (ha > 0) rect(rowL, y, rowR - rowL, lh, fadeA(C_HOVER, ha));
        if (nd) pvDrawNodeBox(g.x0, y, lh, nd->closed, ha);
        if (cn) { // nodo chiuso: il testo fino alla parentesi, "… N voci", dalla parentesi che chiude
            PvClosedRow c = pvClosedRow(s, *cn);
            selRun(tx, y, s, c.cut, 0);
            if (c.cut < c.open && sa < sb && sa < c.open && sb > c.cut) rect(tx + c.cutW, y, c.ell, lh, selCol); // il testo tagliato
            selRun(tx + c.cutW + c.ell, y, c.open, c.preEnd, c.cutW + c.ell);
            if (sa <= c.preEnd && sb >= c.post) rect(tx + c.pre, y, std::min(c.lab, g.x1 - tx - c.pre), lh, selCol);
            float px0 = tx + c.pre + c.lab; // dalla parentesi che chiude
            bool postCut = c.postCut < c.postEnd;
            selRun(px0, y, c.post, c.postCut, c.pre + c.lab);
            if (postCut && sa < sb && sa < c.postEnd && sb > c.postCut) rect(px0 + c.postW, y, c.ell2, lh, selCol); // il tag tagliato
            if (sa <= c.postEnd && sb > c.postEnd) {
                float x0 = px0 + (postCut ? c.postW + c.ell2 : pvRowX(c.post, c.postEnd, c.pre + c.lab));
                if (x0 < g.x1) rect(x0, y, std::min(space, g.x1 - x0), lh, selCol);
            }
            pvDrawRun(tx, y, s, c.cut, g.x1, 0);
            if (c.cut < c.open) drawMono(tx + c.cutW, y, L"\x2026", 1, C_DIM, g.x1, c.cutW);
            pvDrawRun(tx + c.cutW + c.ell, y, c.open, c.preEnd, g.x1, c.cutW + c.ell);
            std::wstring l = pvNodeLabel(*cn);
            drawMono(tx + c.pre, y, l.c_str(), (int)l.size(), C_DIM, g.x1, c.pre);
            pvDrawRun(px0, y, c.post, c.postCut, g.x1, c.pre + c.lab);
            if (postCut) drawMono(px0 + c.postW, y, L"\x2026", 1, C_DIM, g.x1, c.pre + c.lab + c.postW);
            return true;
        }
        int lo = std::max(sa, s), hi = std::min(sb, q);
        bool nl = q >= e && sa <= e && sb > e;
        if (lo < hi || nl) {
            float x0 = tx + (lo < hi ? pvRowX(s, lo) : pvRowX(s, q));
            float w = (lo < hi ? pvRowX(lo, hi) : 0) + (nl ? space : 0);
            rect(x0, y, std::min(w, g.x1 - x0), lh, selCol);
        }
        pvDrawRun(tx, y, s, q, g.x1, 0);
        return true;
    });
    // La barra conta le righe che si vedono: senza quelle dei nodi chiusi
    int hidden = pvHiddenBefore(n);
    drawPanelScroll(A.prevX + A.prevW, g.bodyTop, rows * lh, PV.top - pvHiddenBefore(PV.top), std::max(1, whole), n - hidden, 1);
}

// --- Markdown letto (DESIGN.md §7) ---
// Il carattere di un pezzo: codice e blocchi come nel file in quello dell'anteprima, i titoli nei loro
static int mdFontOf(const MdBlock& b, uint16_t st) {
    if (b.kind == MD_CODE || b.kind == MD_RAW || b.kind == MD_HTML || (st & MS_CODE)) return TF_MONO;
    if (b.kind == MD_HEAD) return b.level == 1 ? SF_H1 : b.level == 2 ? SF_H2 : SF_BOLD;
    bool bo = (st & MS_BOLD) != 0, it = (st & MS_ITALIC) != 0;
    return bo && it ? SF_BOLD_ITALIC : bo ? SF_BOLD : it ? SF_ITALIC : TF_UI;
}
// Codice in linea: GAP_XS di fondo a sinistra e a destra (un blocco di codice ha il suo margine)
static bool mdInlineCode(const MdBlock& b, uint16_t st) { return (st & MS_CODE) && b.kind != MD_CODE; }
// Il testo di un blocco: rientro delle citazioni (barra e spazio) e degli elenchi; il codice ha GAP_M dentro
static float mdLeft(const MdBlock& b) { return b.quote * (px(ui::EDGE) + px(ui::GAP_L)) + b.list * px(ui::MD_INDENT); }
static float mdPad(const MdBlock& b) { return b.kind == MD_CODE ? px(ui::GAP_M) : 0.0f; }
// Avanzamento di un carattere; x dall'inizio della riga, per le tabulazioni del carattere dell'anteprima.
// Negli altri caratteri un carattere di controllo, tabulazione compresa, è uno spazio (come in un
// browser): Segoe UI ha un glifo per 0x0C e un riquadro per gli altri
static float mdAdv(int f, uint32_t cp, float x) { return f == TF_MONO ? monoAdv(cp, x) : (float)fontGlyph(f, monoBlank(cp) ? L' ' : cp).adv; }

// A capo sulle parole dei pezzi [r0, r1) di un blocco, tra l e r: col carattere di ogni pezzo (un MS_SOFT
// è uno spazio dopo cui si può andare a capo, un MS_HARD va a capo); una parola più larga della riga si
// spezza dove non ci sta più, gli spazi alla fine della riga possono uscire dal margine. Per ogni riga
// line(p0, pEnd, at, brk): i suoi pezzi [p0, pEnd) in PV.mdP (dopo, quelli oltre pEnd si tolgono: si
// rifanno nella riga dopo), dove sta nel file se è vuota (at; empty per un blocco senza pezzi) e se
// finisce con un a capo vero
template <class Fn> static void mdWrap(const MdBlock& b, uint32_t r0, uint32_t r1, float l, float r, uint32_t empty, Fn&& line) {
    const PvRes& o = *PV.res;
    const wchar_t* t = o.text.c_str();
    std::vector<MdPiece>& P = PV.mdP;
    float xs = px(ui::GAP_XS);
    size_t p0 = P.size();
    float x = l;
    bool any = false, fresh = true, open = false;
    // Dopo l'ultimo spazio della riga si può andare a capo: il pezzo che lo contiene, dove ricomincia
    long brkP = -1;
    uint32_t brkR = 0, brkI = 0;
    float brkX = 0;
    auto closePiece = [&]() {
        if (!open) return;
        MdPiece& p = P.back();
        p.w = x - p.x;
        if (mdInlineCode(b, p.st)) x += xs;
        open = false;
    };
    auto emit = [&](size_t pEnd, uint32_t at, bool brk) {
        line(p0, pEnd, at, brk);
        P.resize(pEnd);
        p0 = P.size();
        x = l;
        any = open = false;
        brkP = -1;
    };
    uint32_t ri = r0, i = ri < r1 ? o.mdRuns[ri].s : 0;
    while (b.kind != MD_RULE && ri < r1) {
        const MdRun& run = o.mdRuns[ri];
        if (i >= run.e && !(run.st & (MS_SOFT | MS_HARD))) { closePiece(); if (++ri < r1) i = o.mdRuns[ri].s; continue; }
        if (run.st & MS_HARD) {
            closePiece();
            emit(P.size(), run.s, true);
            fresh = true;
            if (++ri < r1) i = o.mdRuns[ri].s;
            continue;
        }
        int f = mdFontOf(b, run.st);
        if (run.st & MS_SOFT) { // uno spazio, che non si disegna
            closePiece();
            float a = mdAdv(f, L' ', x - l);
            P.push_back({ run.s, run.e, x, a, run.st, (int8_t)f });
            x += a;
            brkP = (long)P.size() - 1; brkX = x;
            brkR = ri + 1; brkI = brkR < r1 ? o.mdRuns[brkR].s : 0;
            if (++ri < r1) i = o.mdRuns[ri].s;
            continue;
        }
        if (!open) {
            // Due pezzi di codice di seguito, con in mezzo solo segni nascosti (il "\" di "\|" in una
            // cella): un fondo solo, senza i due margini in mezzo
            if (mdInlineCode(b, run.st))
                x += P.size() > p0 && ri > r0 && mdInlineCode(b, P.back().st) && P.back().e == o.mdRuns[ri - 1].e ? -xs : xs;
            P.push_back({ i, i, x, 0, run.st, (int8_t)f });
            open = true;
        }
        bool wrapped = false;
        while (i < run.e) {
            int j = (int)i;
            uint32_t cp = decodeUtf16(t, (int)run.e, j);
            float a = mdAdv(f, cp, x - l);
            bool sp = cp == L' ' || cp == L'\t';
            if (!sp && any && x + a > r) {
                if (brkP >= 0) { // a capo dopo l'ultimo spazio: quello che c'era dopo si rifà nella riga nuova
                    MdPiece& bp = P[(size_t)brkP];
                    if (!(bp.st & MS_SOFT)) { bp.e = brkI; bp.w = brkX - bp.x; } // il pezzo finisce dopo lo spazio
                    open = false;
                    emit((size_t)brkP + 1, 0, false);
                    fresh = false;
                    ri = brkR; // si riparte da dopo lo spazio (il giro esterno salta un pezzo finito)
                    i = brkI;
                } else { // una parola più larga della riga
                    closePiece();
                    emit(P.size(), 0, false);
                    fresh = false;
                }
                wrapped = true;
                break;
            }
            x += a;
            i = (uint32_t)j;
            P.back().e = i;
            any = true;
            if (sp) { brkP = (long)P.size() - 1; brkX = x; brkR = ri; brkI = i; }
        }
        if (wrapped) continue;
        closePiece();
        if (++ri < r1) i = o.mdRuns[ri].s;
    }
    // Una riga vuota alla fine sta dove finisce l'ultimo pezzo (l'a capo del codice, il posto della linea)
    if (P.size() > p0 || fresh) emit(P.size(), r1 > r0 ? o.mdRuns[r1 - 1].e : empty, true);
}

// Una tabella (DESIGN.md, "Markdown letto"), da y: ogni sua riga è una MdLine coi pezzi di tutte le celle
// in ordine (così selezione e copia restano nell'ordine del file), ognuno con la sua y, perché il testo di
// una cella va a capo. Le colonne come in un browser: larghe quanto il loro testo se la tabella ci sta;
// se no si stringono, mai sotto la parola più lunga, di più quelle col testo più lungo; se neanche così,
// ognuna alla sua parola più lunga, e la tabella più larga del pannello scorre di lato, con sotto lo
// spazio della sua barra (le parole non si spezzano). Ogni cella ha in testa il suo MS_CELL
// (non si disegna, la x è l'inizio della cella); le righe di testo alte uguali in tutta la tabella, così
// in una riga le linee di base delle celle coincidono; in verticale il testo è a metà della riga, come su
// GitHub, e l'intestazione di una colonna senza allineamento scritto è centrata
static void mdTableLayout(size_t bi, float W, float& y, uint32_t& last) {
    const PvRes& o = *PV.res;
    const MdBlock& b = o.md[bi];
    MdBox& box = PV.mdB[bi];
    const wchar_t* t = o.text.c_str();
    std::vector<MdPiece>& P = PV.mdP;
    std::vector<MdLine>& Ls = PV.mdL;
    float one = 1.0f, padX = px(ui::GAP_M), padY = px(ui::GAP_S), gapIn = px(ui::LINE_GAP), xs = px(ui::GAP_XS);
    using Cell = MdTableWork::Cell;
    using Sub = MdTableWork::Sub;
    MdTableWork& tw = PV.mdTW;
    std::vector<Cell>& cells = tw.cells;
    std::vector<uint32_t>& rows = tw.rows;
    std::vector<uint32_t>& subAt = tw.subAt;
    std::vector<Sub>& subs = tw.subs;
    std::vector<float>& cw = tw.cw;
    std::vector<float>& cmn = tw.cmn;
    std::vector<float>& cmx = tw.cmx;
    cells.clear();
    rows.clear();
    bool newRow = true;
    for (uint32_t ri = b.r0; ri < b.r1; ri++) {
        uint16_t st = o.mdRuns[ri].st;
        if (!(st & (MS_HARD | MS_CELL))) continue;
        if (!cells.empty() && cells.back().r1 == UINT32_MAX) cells.back().r1 = ri;
        if (st & MS_HARD) { newRow = true; continue; }
        if (newRow) rows.push_back((uint32_t)cells.size());
        newRow = false;
        cells.push_back({ ri, ri + 1, UINT32_MAX, 0, 0 });
    }
    if (cells.empty()) return;
    if (cells.back().r1 == UINT32_MAX) cells.back().r1 = b.r1;
    size_t nc = (rows.size() > 1 ? rows[1] : (uint32_t)cells.size()) - rows[0]; // tutte le righe hanno le stesse celle
    rows.push_back((uint32_t)cells.size());
    // Le misure del testo: la parola più lunga e tutto su una riga, come lo manda a capo mdWrap (il codice
    // in linea col suo margine); l'altezza delle righe di testo, dai caratteri che la tabella usa
    float asc = (float)fontAscent(TF_UI), desc = (float)(fontLineH(TF_UI) - fontAscent(TF_UI));
    cmn.assign(nc, 0);
    cmx.assign(nc, 0);
    for (size_t k = 0; k < cells.size(); k++) {
        Cell& c = cells[k];
        float w = 0, word = 0;
        for (uint32_t ri = c.r0; ri < c.r1; ri++) {
            const MdRun& run = o.mdRuns[ri];
            int f = mdFontOf(b, run.st);
            asc = std::max(asc, (float)fontAscent(f));
            desc = std::max(desc, (float)(fontLineH(f) - fontAscent(f)));
            bool code = mdInlineCode(b, run.st);
            if (code) { // come in mdWrap: due pezzi di codice di seguito hanno un fondo solo
                float m = ri > c.r0 && mdInlineCode(b, o.mdRuns[ri - 1].st) ? -xs : xs;
                w += m;
                word += m;
            }
            for (int i = (int)run.s; i < (int)run.e;) {
                uint32_t cp = decodeUtf16(t, (int)run.e, i);
                float a = mdAdv(f, cp, w);
                w += a;
                if (cp == L' ' || cp == L'\t') word = 0;
                else { word += a; c.mn = std::max(c.mn, word); }
            }
            if (code) { w += xs; word += xs; c.mn = std::max(c.mn, word); }
        }
        c.mx = w;
        cmn[k % nc] = std::max(cmn[k % nc], ceilf(c.mn));
        cmx[k % nc] = std::max(cmx[k % nc], ceilf(c.mx));
    }
    float sub = asc + desc, avail = W - box.left - (float)(nc + 1) * one - (float)nc * 2 * padX, sMn = 0, sMx = 0;
    for (size_t c = 0; c < nc; c++) { sMn += cmn[c]; sMx += cmx[c]; }
    cw.resize(nc);
    for (size_t c = 0; c < nc; c++) // neanche le parole più lunghe ci stanno: ognuna la sua, e si scorre
        cw[c] = sMn > avail ? cmn[c] : sMx <= avail ? cmx[c] : floorf(cmn[c] + (cmx[c] - cmn[c]) * (avail - sMn) / (sMx - sMn));
    // Le linee verticali: la x di ognuna, larga one; tra due, il margine, il testo e il margine
    box.c0 = (uint32_t)PV.mdC.size();
    box.nc = (uint32_t)nc;
    box.sub = sub;
    float xc = box.left;
    for (size_t c = 0; c < nc; c++) {
        PV.mdC.push_back(xc);
        xc += one + 2 * padX + cw[c];
    }
    PV.mdC.push_back(xc);
    subAt.resize(nc + 1);
    for (size_t r = 0; r + 1 < rows.size(); r++) {
        size_t lp0 = P.size();
        float textH = 0;
        subs.clear();
        for (size_t c = 0; c < nc; c++) {
            const Cell& k = cells[rows[r] + c];
            const MdRun& cr = o.mdRuns[k.cr];
            float l = PV.mdC[box.c0 + c] + one + padX;
            P.push_back({ cr.s, cr.e, l, 0, cr.st, (int8_t)TF_UI });
            subAt[c] = (uint32_t)subs.size();
            // Mezzo pixel di tolleranza: qui le larghezze si sommano da l, nella misura da 0, e i float
            // possono differire di poco; senza, un testo largo quanto la colonna andrebbe a capo
            mdWrap(b, k.r0, k.r1, l, l + cw[c] + 0.5f, cr.e, [&](size_t p0, size_t pEnd, uint32_t, bool) {
                float w = 0;
                if (pEnd > p0) {
                    const MdPiece& q = P[pEnd - 1];
                    w = q.x + q.w + (mdInlineCode(b, q.st) ? xs : 0.0f) - l;
                }
                subs.push_back({ (uint32_t)p0, (uint32_t)pEnd, w });
            });
            float n = (float)(subs.size() - subAt[c]);
            textH = std::max(textH, n * sub + (n - 1) * gapIn);
        }
        subAt[nc] = (uint32_t)subs.size();
        for (size_t c = 0; c < nc; c++) {
            uint16_t al = o.mdRuns[cells[rows[r] + c].cr].st & (MS_LEFT | MS_CENTER | MS_RIGHT);
            if (!al && r == 0) al = MS_CENTER;
            float n = (float)(subAt[c + 1] - subAt[c]);
            float top = one + padY + floorf((textH - (n * sub + (n - 1) * gapIn)) * 0.5f);
            for (uint32_t j = subAt[c]; j < subAt[c + 1]; j++) {
                const Sub& s = subs[j];
                float dx = al == MS_RIGHT ? cw[c] - s.w : al == MS_CENTER ? floorf((cw[c] - s.w) * 0.5f) : 0.0f;
                for (uint32_t pi = s.p0; pi < s.p1; pi++) {
                    P[pi].x += std::max(0.0f, dx);
                    P[pi].y = top + (float)(j - subAt[c]) * (sub + gapIn);
                }
            }
        }
        float h = one + 2 * padY + textH;
        Ls.push_back({ y, h, asc, (uint32_t)lp0, (uint32_t)P.size(), (uint32_t)bi, P[lp0].s, P.back().e, true });
        last = P.back().e;
        y += h;
    }
    y += one; // la linea sotto l'ultima riga
    box.grid = y;
    // Più larga del pannello: quanto scorre (la parte che si vede va dal rientro al bordo destro del testo)
    // e sotto lo spazio della barra, che c'è anche quando la barra non si vede (se no coprirebbe l'ultima riga)
    box.sxMax = sMn > avail ? std::max(0.0f, ceilf(xc + one - W)) : 0.0f;
    if (box.sxMax > 0) y += px(ui::GAP_S) + px(ui::EDGE);
}

// Impagina tutto il documento alla larghezza W (mdWrap; le tabelle con mdTableLayout)
static void mdLayout(float W) {
    double t0 = nowMs();
    const PvRes& o = *PV.res;
    std::vector<MdPiece>& P = PV.mdP;
    std::vector<MdLine>& Ls = PV.mdL;
    P.clear();
    Ls.clear();
    PV.mdC.clear();
    PV.mdB.assign(o.md.size(), MdBox{});
    PV.mdSX.resize(o.md.size(), 0.0f); // le tabelle restano scorse dov'erano (entro il massimo nuovo, sotto)
    float y = 0, gapIn = px(ui::LINE_GAP);
    uint32_t last = 0; // dove finisce nel file la riga di prima
    for (size_t bi = 0; bi < o.md.size(); bi++) {
        const MdBlock& b = o.md[bi];
        MdBox& box = PV.mdB[bi];
        if (bi && b.gap) y += b.gap == 2 ? px(ui::GAP_L) : px(ui::GAP_M);
        box.left = mdLeft(b);
        box.top = y;
        box.l0 = (uint32_t)Ls.size();
        if (b.kind == MD_TABLE) {
            mdTableLayout(bi, W, y, last);
        } else {
            float pad = mdPad(b), l = box.left + pad, r = std::max(l + 1, W - pad);
            int f0 = mdFontOf(b, 0);
            y += pad;
            // Una riga coi pezzi da p0 a pEnd, alta quanto il carattere più grande; una riga vuota (una
            // riga vuota del codice, una linea, un blocco senza pezzi dove finiva la riga di prima) alta
            // quanto il carattere del blocco
            mdWrap(b, b.r0, b.r1, l, r, last, [&](size_t p0, size_t pEnd, uint32_t at, bool brk) {
                float asc = 0, desc = 0;
                for (size_t k = p0; k < pEnd; k++) {
                    int f = P[k].font;
                    asc = std::max(asc, (float)fontAscent(f));
                    desc = std::max(desc, (float)(fontLineH(f) - fontAscent(f)));
                }
                if (pEnd == p0) { asc = (float)fontAscent(f0); desc = (float)(fontLineH(f0) - fontAscent(f0)); }
                if (Ls.size() > box.l0) y += gapIn;
                uint32_t s0 = pEnd > p0 ? P[p0].s : at, s1 = pEnd > p0 ? P[pEnd - 1].e : at;
                Ls.push_back({ y, asc + desc, asc, (uint32_t)p0, (uint32_t)pEnd, (uint32_t)bi, s0, s1, brk });
                last = s1;
                y += asc + desc;
            });
            y += pad;
        }
        PV.mdSX[bi] = std::min(PV.mdSX[bi], box.sxMax); // 0 per gli altri blocchi
        box.l1 = (uint32_t)Ls.size();
        box.bot = y;
    }
    PV.mdH = y;
    PV.mdW = W;
    PV.mdRes = PV.res;
    PV.mdGen = F.fontGen;
    A.prevLayoutMs = nowMs() - t0;
    if (A.prevLayoutMs > ui::LOG_MSG) hitchLog("impaginazione del Markdown lenta", (unsigned)o.md.size(), A.prevLayoutMs);
}

// --- selezione nel Markdown letto ---
// La selezione resta due offset nel file (PV.selAnchor, PV.selCaret); le righe impaginate dicono cosa si
// vede tra i due. I segni nascosti non si prendono: il mouse si ferma solo sui pezzi, e la copia li salta.
// L'impaginazione è quella dell'ultimo frame, e vale solo per il contenuto che ha disegnato
static bool mdLaidOut() { return PV.res && PV.mdRes == PV.res && !PV.mdL.empty(); }

// Il punto del file in cima alla vista di un testo: nel Markdown letto l'inizio della prima riga che si
// vede, nel testo semplice quello della riga in cima; -1 se non si sa (non ancora impaginato)
static int pvTopOffset() {
    if (!PV.res || PV.res->kind != PV_TEXT) return -1;
    if (pvIsMd()) {
        if (!mdLaidOut()) return -1;
        const std::vector<MdLine>& Ls = PV.mdL;
        size_t k = (size_t)(std::upper_bound(Ls.begin(), Ls.end(), PV.mdY, [](float v, const MdLine& l) { return v < l.y + l.h; }) - Ls.begin());
        return k < Ls.size() ? (int)Ls[k].s0 : -1;
    }
    return PV.top >= 0 && PV.top < pvLineCount() ? pvLineStart(PV.top) : -1;
}

// Inizio del testo di una riga (dal bordo sinistro del testo): rientro e margine del codice
static float mdLineLeft(const MdLine& ln) { return PV.mdB[ln.block].left + mdPad(PV.res->md[ln.block]); }
// Dove finisce il testo di una riga: dopo l'ultimo pezzo (e il margine di un codice in linea)
static float mdLineEnd(const MdLine& ln) {
    if (ln.p1 == ln.p0) return mdLineLeft(ln);
    const MdPiece& p = PV.mdP[ln.p1 - 1];
    return p.x + p.w + (mdInlineCode(PV.res->md[ln.block], p.st) ? px(ui::GAP_XS) : 0.0f);
}

// La x dell'offset k nel pezzo p (l: inizio del testo della riga, per le tabulazioni del codice); un
// MS_SOFT è uno spazio intero
static float mdPieceX(const MdPiece& p, uint32_t k, float l) {
    if (k <= p.s) return p.x;
    if (k >= p.e || (p.st & MS_SOFT)) return p.x + p.w;
    const wchar_t* t = PV.res->text.c_str();
    float w = 0;
    for (int j = (int)p.s; j < (int)k;) w += mdAdv(p.font, decodeUtf16(t, (int)p.e, j), p.x + w - l);
    return p.x + w;
}

// Il carattere del pezzo p (non MS_SOFT) prima del quale cade dx: metà carattere a sinistra o a destra,
// o con edge 1 quello sotto dx; -1 oltre la sua fine. l: da dove contano le tabulazioni
static int mdPieceHit(const MdPiece& p, float dx, float l, float edge) {
    const wchar_t* t = PV.res->text.c_str();
    float cx = p.x;
    for (int i = (int)p.s; i < (int)p.e;) {
        int j = i;
        float adv = mdAdv(p.font, decodeUtf16(t, (int)p.e, j), cx - l);
        if (dx < cx + adv * edge) return i;
        cx += adv;
        i = j;
    }
    return -1;
}

// Il punto in una riga di tabella (dx dal bordo sinistro del testo, dy dall'alto della riga): la cella
// tra le linee verticali (prima della prima la prima, dopo l'ultima l'ultima), la sua riga di testo più
// vicina a dy, poi il carattere come nelle altre righe; prima del testo il suo inizio, dopo la sua fine.
// Una cella vuota: dove sta il suo MS_CELL
static int mdCellHit(const MdLine& ln, float dx, float dy, float edge) {
    const MdBox& box = PV.mdB[ln.block];
    const std::vector<MdPiece>& P = PV.mdP;
    uint32_t col = 0;
    while (col + 1 < box.nc && dx >= PV.mdC[box.c0 + col + 1]) col++;
    uint32_t a = ln.p0;
    for (uint32_t n = 0; a < ln.p1; a++) if ((P[a].st & MS_CELL) && n++ == col) break;
    if (a >= ln.p1) return (int)ln.s1;
    uint32_t e = a + 1;
    while (e < ln.p1 && !(P[e].st & MS_CELL)) e++;
    if (e == a + 1) return (int)P[a].s;
    float sy = P[a + 1].y, best = 1e30f;
    for (uint32_t k = a + 1; k < e; k++) {
        float y = P[k].y, d = dy < y ? y - dy : dy > y + box.sub ? dy - y - box.sub : 0.0f;
        if (d < best) { best = d; sy = y; }
    }
    float cl = P[a].x; // l'inizio della cella, per le tabulazioni (come in mdTableLayout)
    int end = (int)P[a].s;
    for (uint32_t k = a + 1; k < e; k++) {
        const MdPiece& p = P[k];
        if (p.y != sy) continue;
        if (dx < p.x) return (int)p.s;
        int i = mdPieceHit(p, dx, cl, edge);
        if (i >= 0) return i;
        end = (int)p.e;
    }
    return end;
}

// Il punto (x, y) nel Markdown: l'offset nel file del carattere prima del quale cade (metà carattere a
// sinistra o a destra; under: quello sotto il punto, per il doppio clic). Prima di un pezzo (rientro,
// margine del codice in linea) il suo inizio, dopo l'ultimo la fine della riga. Nel vuoto tra due righe
// la più vicina; sopra il testo l'inizio della prima riga che si vede, sotto la fine dell'ultima, come
// nel testo semplice. line: la riga (indice in PV.mdL), -1 senza impaginazione
static int mdHit(int x, int y, bool under, int* line) {
    if (line) *line = -1;
    if (!mdLaidOut()) return 0;
    const std::vector<MdLine>& Ls = PV.mdL;
    PvGeom g = pvGeom();
    bool above = y < g.bodyTop, below = y >= g.bodyBot;
    float dy = std::max(g.bodyTop, std::min((float)y, g.bodyBot - 1)) - g.bodyTop + PV.mdY; // dall'inizio del documento
    size_t k = (size_t)(std::upper_bound(Ls.begin(), Ls.end(), dy, [](float v, const MdLine& l) { return v < l.y + l.h; }) - Ls.begin());
    bool past = k == Ls.size(); // sotto l'ultima riga del documento
    if (past) k--;
    else if (k > 0 && dy < Ls[k].y && !above) { // nel vuoto sopra la riga k
        const MdLine& up = Ls[k - 1];
        if (below || dy - (up.y + up.h) < Ls[k].y - dy) k--;
    }
    const MdLine& ln = Ls[k];
    if (line) *line = (int)k;
    if (above) return (int)ln.s0;
    if (below || past) return (int)ln.s1;
    float dx = x - g.x0, l = mdLineLeft(ln), edge = under ? 1.0f : 0.5f;
    if (PV.res->md[ln.block].kind == MD_TABLE) { // il punto nella parte che si vede, con lo scorrimento di lato
        float vx = std::max(PV.mdB[ln.block].left, std::min(dx, g.x1 - g.x0 - 1));
        return mdCellHit(ln, vx + mdSx(ln.block), dy - ln.y, edge);
    }
    for (uint32_t pi = ln.p0; pi < ln.p1; pi++) {
        const MdPiece& p = PV.mdP[pi];
        if (dx < p.x) return (int)p.s;
        if (p.st & MS_SOFT) {
            if (dx < p.x + p.w * edge) return (int)p.s;
            continue;
        }
        int i = mdPieceHit(p, dx, l, edge);
        if (i >= 0) return i;
    }
    return (int)ln.s1;
}

// Doppio clic nel Markdown, sulla riga li: la parola (o la serie di spazi, o di segni) del testo che si
// vede che contiene i. I segni nascosti in mezzo non la fermano ("un**bel**lo" si vede "unbello"), gli a
// capo e la fine del blocco sì. Oltre la fine della riga la parola prima, come nel testo semplice
static void mdSelectWord(int i, int li) {
    PV.selAnchor = PV.selCaret = i;
    if (li < 0 || !mdLaidOut()) return;
    const PvRes& o = *PV.res;
    const wchar_t* t = o.text.c_str();
    const MdLine& ln = PV.mdL[(size_t)li];
    int at = -1;
    for (uint32_t pi = ln.p0; pi < ln.p1; pi++) {
        const MdPiece& p = PV.mdP[pi];
        bool in = (int)p.s <= i && i < (int)p.e;
        // In una tabella conta solo la cella di i (in una vuota niente). Il MS_CELL di una cella sta
        // sulla sua "|": se è proprio i, i è nella cella solo se è vuota (dopo viene un'altra cella o la
        // fine della riga); altrimenti è la fine del testo della cella prima, attaccato alla "|" (a|b)
        if (p.st & MS_CELL) {
            bool empty = pi + 1 >= ln.p1 || (PV.mdP[pi + 1].st & MS_CELL);
            if ((int)p.s < i || ((int)p.s == i && empty)) at = -1;
            continue;
        }
        if (p.st & MS_SOFT) { // lo spazio che unisce due righe: è lui la serie di spazi
            if (in) { PV.selAnchor = (int)p.s; PV.selCaret = (int)p.e; return; }
            continue;
        }
        if (in) { at = i; break; }
        if ((int)p.e <= i && p.e > p.s) at = (int)p.e - 1;
    }
    if (at < 0) return;
    const MdBlock& b = o.md[ln.block];
    auto r0 = o.mdRuns.begin() + b.r0, r1 = o.mdRuns.begin() + b.r1;
    int r = (int)(std::upper_bound(r0, r1, (uint32_t)at, [](uint32_t v, const MdRun& x) { return v < x.s; }) - o.mdRuns.begin()) - 1;
    if (r < (int)b.r0) return;
    auto joinable = [](const MdRun& x) { return !(x.st & (MS_SOFT | MS_HARD)) && x.e > x.s; };
    int c = pvCharClass(t[at]), ra = r, rb = r;
    uint32_t a = (uint32_t)at, e = (uint32_t)at + 1;
    for (;;) { // a sinistra, anche nel pezzo di prima
        const MdRun& x = o.mdRuns[(size_t)ra];
        if (a > x.s) { if (pvCharClass(t[a - 1]) != c) break; a--; continue; }
        if (ra == (int)b.r0) break;
        const MdRun& pr = o.mdRuns[(size_t)ra - 1];
        if (!joinable(pr) || pvCharClass(t[pr.e - 1]) != c) break;
        ra--;
        a = pr.e;
    }
    for (;;) { // a destra, anche nel pezzo dopo
        const MdRun& x = o.mdRuns[(size_t)rb];
        if (e < x.e) { if (pvCharClass(t[e]) != c) break; e++; continue; }
        if (rb + 1 >= (int)b.r1) break;
        const MdRun& nx = o.mdRuns[(size_t)rb + 1];
        if (!joinable(nx) || pvCharClass(t[nx.s]) != c) break;
        rb++;
        e = nx.s;
    }
    PV.selAnchor = (int)a;
    PV.selCaret = (int)e;
}

// Triplo clic nel Markdown, sulla riga li: il testo fino agli a capo veri, col suo a capo se dopo c'è
// altro. Un paragrafo intero anche su più righe; nel codice, nelle tabelle e dopo un a capo forzato la
// riga (DESIGN.md, "Markdown letto")
static void mdSelectPara(int li) {
    if (li < 0 || !mdLaidOut()) return;
    const std::vector<MdLine>& Ls = PV.mdL;
    int a = li, e = li, n = (int)Ls.size();
    while (a > 0 && !Ls[(size_t)a - 1].brk) a--; // l'ultima riga di un blocco ha sempre brk
    while (e + 1 < n && !Ls[(size_t)e].brk) e++;
    PV.selAnchor = (int)Ls[(size_t)a].s0;
    PV.selCaret = std::min((int)Ls[(size_t)e].s1 + (e + 1 < n ? 1 : 0), (int)PV.res->text.size());
}

// Il testo che si vede tra gli offset a e b (Ctrl+C e il menu del testo): i pezzi com'è nel file, un
// MS_SOFT come spazio, un a capo vero (MS_HARD, la fine di un blocco, la fine di una riga di tabella)
// come a capo di Windows, tra due celle una tabulazione (incollata in un foglio di calcolo, ogni cella
// va nella sua, come copiando una tabella da un browser); i segni nascosti e i segni delle voci di
// elenco no. Gli offset delle righe crescono: si parte dalla prima che arriva fino ad a
static std::wstring mdCopy(int a, int b) {
    std::wstring out;
    if (!mdLaidOut()) return out;
    const std::vector<MdLine>& Ls = PV.mdL;
    const std::wstring& t = PV.res->text;
    size_t k = (size_t)(std::lower_bound(Ls.begin(), Ls.end(), (uint32_t)a, [](const MdLine& l, uint32_t v) { return l.s1 < v; }) - Ls.begin());
    for (; k < Ls.size() && (int)Ls[k].s0 < b; k++) {
        const MdLine& ln = Ls[k];
        for (uint32_t pi = ln.p0; pi < ln.p1; pi++) {
            const MdPiece& p = PV.mdP[pi];
            if (p.st & (MS_SOFT | MS_CELL)) { // la prima cella di una riga non ha la tabulazione prima
                if (a <= (int)p.s && (int)p.s < b && !((p.st & MS_CELL) && pi == ln.p0)) out += p.st & MS_CELL ? L'\t' : L' ';
                continue;
            }
            int lo = std::max(a, (int)p.s), hi = std::min(b, (int)p.e);
            if (lo < hi) out.append(t, (size_t)lo, (size_t)(hi - lo));
        }
        if (ln.brk && k + 1 < Ls.size() && a <= (int)ln.s1 && (int)ln.s1 < b) out += L"\r\n";
    }
    return out;
}

// Il segno di una voce di elenco: pallino del suo livello, o il numero com'è nel file ("3.")
static std::wstring mdMark(const MdBlock& b) {
    if (b.mark == 2) return PV.res->text.substr(b.mk0, b.mk1 - b.mk0);
    return std::wstring(1, b.list <= 1 ? L'\x2022' : b.list == 2 ? L'\x25E6' : L'\x25AA');
}

// I bordi di una tabella che scorre di lato (bi; y0: la y 0 del documento nella finestra). L'ombra dove
// la tabella continua: C_BG sempre più fitto verso il bordo, larga GAP_L, che copre il testo tagliato e si
// vede anche senza mouse; più leggera quanto meno resta da scorrere, arrivati in fondo sparisce. Poi la
// barra, col mouse sopra la tabella (dissolvenza dell'hover)
static void drawMdTableEdges(const PvGeom& g, size_t bi, float y0) {
    const MdBox& box = PV.mdB[bi];
    float sx = mdSx(bi), sw = px(ui::GAP_L), one = 1.0f, l = g.x0 + box.left;
    float ty = std::max(g.bodyTop, y0 + box.top), th = std::min(g.bodyBot, y0 + box.grid) - ty;
    float kl = std::min(1.0f, sx / sw), kr = std::min(1.0f, (box.sxMax - sx) / sw);
    int n = (int)sw;
    for (int i = 0; i < n && th > 0; i++) {
        float a = (float)(n - i) / (float)n; // 1 al bordo
        if (kl > 0) rect(l + (float)i, ty, one, th, fadeA(C_BG, a * kl));
        if (kr > 0) rect(g.x1 - one - (float)i, ty, one, th, fadeA(C_BG, a * kr));
    }
    MdBar r;
    float k = hoverAlpha(PV.mdBarFade, (int)bi);
    if (k > 0 && mdBar(bi, r)) drawPanelScrollH(r.x, r.w, r.above, sx, r.w, r.w + box.sxMax, k);
}

static void drawPvMd(const PvGeom& g) {
    const PvRes& o = *PV.res;
    const wchar_t* t = o.text.c_str();
    pvTextFoot(g);
    float W = g.x1 - g.x0, top = g.bodyTop, viewH = g.bodyBot - g.bodyTop;
    if (PV.mdRes != PV.res || PV.mdW != W || PV.mdGen != F.fontGen) mdLayout(W);
    PV.mdView = viewH;
    if (PV.mdAt >= 0) { // dal testo semplice (l'interruttore): in cima la riga che contiene quel punto del file
        const std::vector<MdLine>& L = PV.mdL;
        size_t k = (size_t)(std::upper_bound(L.begin(), L.end(), (uint32_t)PV.mdAt, [](uint32_t v, const MdLine& l) { return v < l.s0; }) - L.begin());
        if (k) PV.mdY = L[k - 1].y;
        PV.mdAt = -1;
    }
    mdScroll(0); // la larghezza può essere cambiata
    PV.textShown = true;
    float y0 = top - PV.mdY, x0 = g.x0, one = 1.0f, xs = px(ui::GAP_XS), rs = px(ui::R_S), edge = px(ui::EDGE);
    float qStep = edge + px(ui::GAP_L);
    const std::vector<MdLine>& Ls = PV.mdL;
    // Selezione sotto il testo, come il testo semplice: C_SEL_TEXT con la tastiera nell'anteprima, C_SEL
    // senza; dentro un blocco le righe selezionate si toccano (interlinea compresa), tra due blocchi resta
    // lo spazio. Un a capo vero selezionato è largo uno spazio, dopo la fine della riga
    int sa = std::min(PV.selAnchor, PV.selCaret), sb = std::max(PV.selAnchor, PV.selCaret);
    uint32_t selCol = PV.keys ? C_SEL_TEXT : C_SEL;
    auto lineSel = [&](size_t li, const MdLine& ln, const MdBlock& bk, float ly, float h) {
        if (sa >= sb || (int)ln.s0 >= sb || (int)ln.s1 < sa) return;
        float l = mdLineLeft(ln), sx0 = -1, sx1 = 0;
        for (uint32_t pi = ln.p0; pi < ln.p1; pi++) {
            const MdPiece& p = PV.mdP[pi];
            int lo = std::max(sa, (int)p.s), hi = std::min(sb, (int)p.e);
            if ((p.st & MS_SOFT) ? !(sa <= (int)p.s && (int)p.s < sb) : lo >= hi) continue;
            if (sx0 < 0) sx0 = mdPieceX(p, (uint32_t)lo, l);
            sx1 = mdPieceX(p, (uint32_t)hi, l);
        }
        if (ln.brk && li + 1 < Ls.size() && sa <= (int)ln.s1 && (int)ln.s1 < sb) {
            float ex = mdLineEnd(ln);
            if (sx0 < 0) sx0 = ex;
            sx1 = ex + mdAdv(mdFontOf(bk, 0), L' ', 0);
        }
        if (sx0 < 0) return;
        float rx = x0 + sx0;
        rect(rx, ly, std::min(sx1 - sx0, g.x1 - rx), h, selCol);
    };
    // In una riga di tabella: il testo selezionato di ogni riga di testo di una cella, dal primo
    // all'ultimo punto, alto fino alla riga di testo dopo nella stessa cella (come in un blocco). Le
    // tabulazioni e l'a capo che la copia mette tra celle e righe non si vedono: sono il bordo
    auto cellSel = [&](const MdLine& ln, float ox, float ly, float sub) { // ox: la x 0 dei pezzi, spostata di lato
        if (sa >= sb || (int)ln.s0 >= sb || (int)ln.s1 < sa) return;
        float cl = 0, sx0 = -1, sx1 = 0, sy = 0, gap = px(ui::LINE_GAP);
        auto flush = [&](float h) {
            if (sx0 >= 0) rect(ox + sx0, ly + sy, sx1 - sx0, h, selCol);
            sx0 = -1;
        };
        for (uint32_t pi = ln.p0; pi < ln.p1; pi++) {
            const MdPiece& p = PV.mdP[pi];
            if (p.st & MS_CELL) { flush(sub); cl = p.x; continue; }
            if (p.y != sy) { flush(sub + gap); sy = p.y; }
            int lo = std::max(sa, (int)p.s), hi = std::min(sb, (int)p.e);
            if (lo >= hi) continue;
            if (sx0 < 0) sx0 = mdPieceX(p, (uint32_t)lo, cl);
            sx1 = mdPieceX(p, (uint32_t)hi, cl);
        }
        flush(sub);
    };
    // La prima riga che si vede (anche solo in parte), e il primo blocco che finisce sotto il bordo alto:
    // il margine in fondo a un codice, o lo spazio della barra di una tabella, può vedersi anche quando
    // le righe del blocco sono tutte sopra
    const std::vector<MdBox>& B = PV.mdB;
    size_t first = (size_t)(std::upper_bound(Ls.begin(), Ls.end(), PV.mdY, [](float v, const MdLine& l) { return v < l.y + l.h; }) - Ls.begin());
    size_t b0 = (size_t)(std::upper_bound(B.begin(), B.end(), PV.mdY, [](float v, const MdBox& b) { return v < b.bot; }) - B.begin());
    clipBegin(g.x0 - A.padX, top, g.x1 + A.padX, g.bodyBot);
    for (size_t bi = b0; bi < o.md.size(); bi++) {
        const MdBlock& bk = o.md[bi];
        const MdBox& box = PV.mdB[bi];
        float by0 = y0 + box.top, by1 = y0 + box.bot;
        if (by0 > g.bodyBot) break;
        // Le barre delle citazioni, unite a quelle del blocco di prima se è nella stessa citazione
        for (int k = 0; k < bk.quote; k++) {
            float qt = by0;
            if (bi && o.md[bi - 1].quote > k) qt = y0 + PV.mdB[bi - 1].bot;
            rrect(x0 + k * qStep, qt, edge, by1 - qt, edge * 0.5f, C_FAINT);
        }
        if (bk.kind == MD_CODE) rrect(x0 + box.left, by0, W - box.left, by1 - by0, rs, C_CODE);
        float pad = mdPad(bk), l = x0 + box.left + pad;
        uint32_t base = bk.quote ? C_DIM : C_TEXT;
        bool table = bk.kind == MD_TABLE, cut = table && box.sxMax > 0;
        if (bk.mark && box.l1 > box.l0 && bk.kind != MD_RULE) { // in una tabella accanto alla prima riga di testo
            const MdLine& ln = Ls[box.l0];
            std::wstring m = mdMark(bk);
            float mw = (float)textWidth(m.c_str(), (int)m.size()), my = 0;
            for (uint32_t pi = ln.p0; table && pi < ln.p1; pi++) if (!(PV.mdP[pi].st & MS_CELL)) { my = PV.mdP[pi].y; break; }
            drawText(x0 + box.left - px(ui::GAP_S) - mw, y0 + ln.y + my + ln.base - F.ascent, m, C_DIM);
        }
        // Una tabella più larga del pannello: spostata di lato (ox è la x 0 dei suoi pezzi) e ritagliata dal
        // suo rientro al bordo destro del testo, così non passa sotto il segno dell'elenco o la citazione
        float ox = x0 - mdSx(bi);
        if (cut) clipBegin(x0 + box.left, top, g.x1, g.bodyBot);
        for (uint32_t li = std::max(box.l0, (uint32_t)first); li < box.l1; li++) { // le righe sopra la vista no
            const MdLine& ln = Ls[li];
            float ly = y0 + ln.y;
            if (ly + ln.h <= top) continue;
            if (ly >= g.bodyBot) break;
            float selH = li + 1 < box.l1 ? Ls[li + 1].y - ln.y : ln.h; // fino alla riga dopo dello stesso blocco
            if (bk.kind == MD_RULE) {
                lineSel(li, ln, bk, ly, selH);
                rect(x0 + box.left, floorf(ly + ln.h * 0.5f), W - box.left, one, C_LINE);
                continue;
            }
            if (table) { // la griglia come su GitHub: righe alterne (la seconda del corpo, la quarta…) e bordi
                float tx = ox + PV.mdC[box.c0], tw = PV.mdC[box.c0 + box.nc] + one - PV.mdC[box.c0];
                uint32_t r = li - box.l0;
                if (r >= 2 && r % 2 == 0) rect(tx, ly, tw, ln.h, C_CODE);
                rect(tx, ly, tw, one, C_LINE);
                for (uint32_t c = 0; c <= box.nc; c++) rect(ox + PV.mdC[box.c0 + c], ly, one, ln.h, C_LINE);
                if (li + 1 == box.l1) rect(tx, ly + ln.h, tw, one, C_LINE);
            }
            // Prima il fondo del codice in linea, poi la selezione sopra, poi il testo
            for (uint32_t pi = ln.p0; pi < ln.p1; pi++) {
                const MdPiece& p = PV.mdP[pi];
                if (!(p.st & MS_SOFT) && mdInlineCode(bk, p.st))
                    rrect(ox + p.x - xs, floorf(ly + p.y + ln.base - fontAscent(p.font)), p.w + 2 * xs, (float)fontLineH(p.font), rs, C_CODE);
            }
            if (table) cellSel(ln, ox, ly, box.sub);
            else lineSel(li, ln, bk, ly, selH);
            float cl = l - x0; // dove cominciano le tabulazioni: la riga, o la cella (il suo MS_CELL)
            for (uint32_t pi = ln.p0; pi < ln.p1; pi++) {
                const MdPiece& p = PV.mdP[pi];
                if (p.st & MS_CELL) cl = p.x;
                if (p.st & (MS_SOFT | MS_HARD | MS_CELL)) continue;
                int f = p.font;
                float gy = floorf(ly + p.y + ln.base - fontAscent(f));
                uint32_t col = (p.st & MS_LINK) ? C_ACCENT : (p.st & (MS_DIM | MS_STRIKE)) ? C_DIM : base;
                float gx = floorf(ox + p.x), w = 0;
                if (cut && (gx >= g.x1 || gx + p.w <= x0 + box.left)) continue; // di lato, fuori dalla parte che si vede
                for (int k = (int)p.s; k < (int)p.e;) {
                    uint32_t cp = decodeUtf16(t, (int)p.e, k);
                    float a = mdAdv(f, cp, p.x + w - cl);
                    if (!monoBlank(cp) && cp != L' ') drawGlyph(gx + w, gy, fontGlyph(f, cp), col); // controlli: spazi (mdAdv)
                    w += a;
                }
                if (p.st & MS_STRIKE) rect(gx, floorf(ly + p.y + ln.base - fontXh(f) * 0.5f), p.w, one, col);
            }
        }
        if (cut) {
            clipBegin(g.x0 - A.padX, top, g.x1 + A.padX, g.bodyBot); // di nuovo il corpo
            drawMdTableEdges(g, bi, y0);
        }
    }
    clipEnd();
    drawPanelScroll(A.prevX + A.prevW, top, viewH, (int)PV.mdY, (int)viewH, std::max((int)viewH, (int)ceilf(PV.mdH)), 1);
}

static void drawPvImage(const PvGeom& g) {
    const PvRes& o = *PV.res;
    float bw = g.x1 - g.x0, bh = g.bodyBot - g.bodyTop;
    // Il pannello si è appena stretto: l'immagine si riduce in attesa di quella rifatta alla misura nuova
    float k = std::min(1.0f, std::min(bw / o.w, bh / o.h));
    float w = floorf(o.w * k), h = floorf(o.h * k);
    float x = floorf(g.x0 + (bw - w) * 0.5f), y = floorf(g.bodyTop + (bh - h) * 0.5f);
    if (G.prevSrv) quad(x, y, x + w, y + h, 2.0f, 0.0f, 3.0f, 1.0f, C_ICON); // u + 2: texture dell'anteprima
    wchar_t b[32];
    fmtSize(PV.shown.size, b);
    std::wstring foot = std::to_wstring(o.imgW) + L" \x00D7 " + std::to_wstring(o.imgH) + L" \x00B7 " + b;
    if (o.format[0]) foot += L" \x00B7 " + std::wstring(o.format);
    pvBarData(g, pvBar(g, IC_IMAGE, L"Immagine", true), foot);
}

static void drawPreviewBody(double dt);

// Una cartella: la stessa lista della finestra (drawListItems nel PaneScope dell'anteprima), nella
// vista del pannello; in Dettagli icona, nome e dimensione. Ritagliata al corpo del pannello: le
// voci che scorrono non sconfinano nell'intestazione, nella banda o (in Elenco) nella lista.
static void drawPvDir(const PvGeom& g, double dt, double now) {
    const PvRes& o = *PV.res;
    if (o.err) pvNote(g, errText(o.err));
    else if (PV.pane.cur) {
        pvPaneLayout();
        const ListPane& p = PV.pane;
        double t0 = nowMs();
        clipBegin(p.listX, p.listTop, p.listR, p.listTop + p.listH);
        {
            PaneScope ps(&PV.pane);
            A.scrollY = approach(A.scrollY, A.scrollTarget, dt, ui::TAU_SCROLL, 0.5f); // rotellina: come la lista
            clampScroll();
            drawListItems(dt, now, true, PV.keys && !g_paneOther); // il cursore solo nel riquadro attivo
        }
        clipEnd();
        PV.paneShown = true;
        A.prevPaneMs = nowMs() - t0; // F12: geometria, scambi, ritaglio, voci e miniature dell'anteprima
        A.prevPaneMax = std::max(A.prevPaneMax, A.prevPaneMs);
    }
    // Prima della vista i contatori, come la lista (il totale della cartella no: sta nella colonna
    // Dimensione e nel tooltip): con un filtro, quelli delle voci che si vedono. A sinistra il filtro
    int z = A.prevZoom;
    float right = pvBar(g, viewIcon(z), viewName(z), !o.err, !o.err);
    if (o.err || !PV.pane.cur) return;
    PaneScope ps(&PV.pane);
    int dirs = o.info.dirs, files = o.info.files; // senza filtro quelli della lettura (di uno zip, tutti)
    if (!A.filter.empty()) { dirs = viewDirs(); files = (int)A.view.size() - dirs; }
    right = drawBarCounts(right, g.footY, dirs, files, o.more);
    drawBarFilter(right, g.footY, dt, o.more);
}

static void drawPvInfo(const PvGeom& g) {
    const PvRes& o = *PV.res;
    pvBar(g, IC_INFO, L"Informazioni", false); // i dati sono già nelle righe
    float y = g.bodyTop + px(ui::GAP_L);
    if (G.prevSrv && o.w > 0) {
        float x = floorf(g.x0 + (g.x1 - g.x0 - o.w) * 0.5f);
        quad(x, y, x + o.w, y + o.h, 2.0f, 0.0f, 3.0f, 1.0f, C_ICON);
        y += o.h + px(ui::GAP_XL);
    }
    InfoRows rows;
    if (PV.shown.drive) {
        if (const SideItem* d = driveInfo(PV.shown.path)) driveRows(rows, *d);
    } else {
        fileRows(rows, PV.shown.path, PV.shown.attr, PV.shown.size, PV.shown.mtime, o.info);
        if (o.tooBig) infoRow(rows, L"", L"Immagine troppo grande per l'anteprima");
        if (onlineOnly(PV.shown.attr)) infoRow(rows, L"", L"Solo online: si legge solo aprendolo");
        if (o.err == ERROR_SHARING_VIOLATION || o.err == ERROR_LOCK_VIOLATION) infoRow(rows, L"", L"In uso da un altro programma");
        else if (o.err == ERROR_ACCESS_DENIED) infoRow(rows, L"", L"Accesso negato");
        else if (o.err) infoRow(rows, L"", L"Impossibile leggere il file (codice " + std::to_wstring(o.err) + L")");
    }
    // Come nel tooltip: etichette e note in C_DIM, valori in C_TEXT
    float lh = (float)F.lineH + px(ui::LINE_GAP), labW = 0;
    for (auto& r : rows) labW = std::max(labW, (float)textWidth(r.first.c_str(), (int)r.first.size()));
    float vx = g.x0 + labW + px(ui::TIP_COL_GAP);
    for (auto& r : rows) {
        if (y + F.lineH > g.bodyBot) break;
        if (r.first.empty()) drawText(g.x0, y, r.second, C_DIM, g.x1);
        else { drawText(g.x0, y, r.first, C_DIM); drawText(vx, y, r.second, C_TEXT, g.x1); }
        y += lh;
    }
}

static void drawPreview(double dt) {
    PV.paneShown = false;
    PV.textShown = false;
    PV.viewW = 0;
    // Il campo del filtro della cartella: lo rimette drawBarFilter se si disegna. Senza posto, o con
    // "caricamento…", tooltip e clic (tableFilterFieldAt) non lo trovano dov'era all'ultimo disegno
    PV.pane.fltW = 0;
    drawPreviewBody(dt);
    if (!PV.paneShown) thumbsPreviewIdle(); // in Icone la sua lista chiede miniature solo quando si vede
}

static void drawPreviewBody(double dt) {
    if (A.prevW <= 0) return;
    hoverFadeUpdate(PV.viewFade, PV.viewHover ? 0 : -1, dt);
    hoverFadeUpdate(PV.mdBarFade, PV.mdHot, dt); // la barra della tabella del Markdown sotto il mouse
    hoverFadeUpdate(PV.nodeFade, PV.nodeHover, dt); // la riga del nodo sotto il mouse (JSON, XML)
    float x = A.prevX, W = A.prevX + A.prevW;
    PvGeom g = pvGeom();
    // Bordo con la lista (C_SEL_EDGE mentre lo si trascina): a sinistra per tutta l'altezza, o sopra.
    // In basso il fondo copre le voci della lista che scorrono oltre la barra di stato
    uint32_t edge = !g_paneOther && A.colDrag == EDGE_PREVIEW ? C_SEL_EDGE : C_LINE;
    float bx = x;
    if (A.prevBottom) {
        rect(x, A.prevY, A.prevW, A.prevH, C_BG);
        rect(x, A.prevY, A.prevW, 1, edge);
    } else {
        rect(x, g.top, 1, g.bot - g.top, edge);
        bx = x + 1;
    }
    // Intestazione: a destra allineata a quella delle colonne
    rect(bx, g.top, W - bx, A.headH, C_HEADER);
    rect(bx, g.top + A.headH - 1, W - bx, 1, C_LINE);
    drawBarBand(bx, W, g.footY, A.statusH); // sempre, come la barra di stato; il contenuto la riempie
    if (!PV.want) return;
    // Il contenuto precedente resta finché arriva il nuovo; dopo LOADING_AFTER si vedono il nome
    // e "caricamento…". Senza contenuto precedente il nome si vede subito.
    bool late = PV.stale && nowMs() - PV.staleSince >= ui::LOADING_AFTER;
    bool showRes = PV.res && !late;
    const PvItem& it = showRes ? PV.shown : PV.item;
    std::wstring name = it.name;
    if (it.drive) {
        if (const SideItem* d = driveInfo(it.path)) name = d->label;
    }
    drawText(g.x0, g.top + floorf((A.headH - F.lineH) * 0.5f), name, C_TEXT, g.x1);
    if (!showRes) {
        if (late) pvNote(g, L"caricamento\x2026");
        return;
    }
    switch (PV.res->kind) {
    case PV_TEXT:  if (pvIsMd()) drawPvMd(g); else drawPvText(g); break;
    case PV_IMAGE: drawPvImage(g); break;
    case PV_DIR:   drawPvDir(g, dt, nowMs()); break;
    case PV_INFO:  drawPvInfo(g); break;
    }
}
