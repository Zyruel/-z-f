// [z]f — aggiornamento in tempo reale della cartella aperta (ReadDirectoryChangesW).
//
// Un thread osserva la cartella e avvisa la finestra. La finestra raggruppa le notifiche
// (al massimo una ricarica ogni 50 ms) e rilegge la cartella in background,
// conservando selezione, scroll e filtro.

// Osserva anche la cartella superiore: ReadDirectoryChangesW non segnala lo spostamento
// della cartella osservata, ma il suo nome che sparisce dalla superiore sì.
//
// Un secondo osservatore, più semplice, segue la cartella mostrata dall'anteprima (previewWatch):
// solo la cartella, senza la superiore (se sparisce lo dice già la lista, che la contiene).
// Ogni riquadro visibile ha i suoi due osservatori (DESIGN §7, "Riquadri").
//
// Tutto il lavoro col disco è sul thread: aprire le due cartelle (su una condivisione di rete può
// costare secondi) e chiuderle. Il thread UI crea l'evento di stop, ne dà una copia al thread e per
// fermarlo lo segnala e basta: non aspetta. Ognuno chiude la propria copia dell'evento, così nessuno
// chiude un handle che l'altro sta ancora usando.
// lParam di WM_APP_DIRCHANGED. WATCH_MISSED: la cartella è cambiata tra l'inizio di una lettura e
// l'osservatore pronto (watchCheck), un cambiamento che nessuna notifica dirà
enum { WATCH_CHANGED = 0, WATCH_LOST = 1, WATCH_UNAVAILABLE = 2, WATCH_MISSED = 3 };
struct WatchCtx {
    std::wstring path; HANDLE dir = nullptr, parent = nullptr; std::wstring name; HANDLE stop; HWND hwnd; uint64_t gen;
    UINT msg = WM_APP_DIRCHANGED; // a chi lo dice: la lista (con la superiore) o l'anteprima (WM_APP_PVCHANGED, senza)
    HANDLE check = nullptr;       // solo la lista: watchCheck chiede il confronto della data
    std::shared_ptr<WatchCheck> chk; // con check: dove watchCheck scrive data e generazione (app.h)
};
// Lo stato dell'osservatore di una lista è del riquadro (ListNav: watchStop, watchThread, watchCheckEv,
// watchPath, watchChk), quello dell'anteprima della sua Preview (PvWatch): ogni riquadro visibile ha
// i suoi, e le notifiche tornano al riquadro che le ha chieste con la generazione (workGen, unica
// nella finestra: watchDeliver in panes.cpp)

// Un evento in due copie: theirs al thread, che la chiude finendo, mine a chi lo comanda. Ognuno
// chiude la sua, così nessuno chiude un handle che l'altro sta ancora usando. Se qualcosa fallisce
// sono nulli tutti e due: dopo un DuplicateHandle fallito mine non è garantito
static bool eventPair(bool manual, HANDLE* theirs, HANDLE* mine) {
    *mine = nullptr;
    *theirs = CreateEventW(nullptr, manual, FALSE, nullptr);
    if (*theirs && DuplicateHandle(GetCurrentProcess(), *theirs, GetCurrentProcess(), mine, 0, FALSE, DUPLICATE_SAME_ACCESS))
        return true;
    if (*theirs) CloseHandle(*theirs);
    *theirs = *mine = nullptr;
    return false;
}

static HANDLE watchOpen(const std::wstring& path) {
    HANDLE h = CreateFileW(longPath(path).c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
    return h == INVALID_HANDLE_VALUE ? nullptr : h;
}

// Il percorso vero di una cartella aperta, senza il prefisso \\?\ ("" se Windows non lo dà). Solo su
// un thread: in rete è una domanda al server
static std::wstring finalPathOf(HANDLE h) {
    wchar_t np[2048];
    DWORD r = GetFinalPathNameByHandleW(h, np, 2048, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    if (!r || r >= 2048) return L"";
    std::wstring n = np;
    if (n.compare(0, 8, L"\\\\?\\UNC\\") == 0) n = L"\\\\" + n.substr(8);
    else if (n.compare(0, 4, L"\\\\?\\") == 0) n = n.substr(4);
    return n;
}

// Windows dà il percorso vero: su un'unità di rete collegata (Z: → \\server\condivisione) o su una
// subst quello UNC o quello della cartella sostituita, non Z:\…. La lista invece mostra il percorso
// con cui la cartella si è aperta. Dal percorso vero all'avvio e da quello mostrato si ricavano le
// due radici (la parte prima delle cartelle uguali in fondo), e il percorso dopo uno spostamento
// riprende la radice mostrata: altrimenti la lista passerebbe a \\server\… e una rinomina di sole
// maiuscole sembrerebbe uno spostamento ("Cartella spostata in")
struct PathRoots { std::wstring real, shown; };
static PathRoots pathRoots(std::wstring real, std::wstring shown) {
    // Anche la barra di una radice ("Z:\" → "Z:"): il resto del percorso comincia con la sua
    while (!real.empty() && real.back() == L'\\') real.pop_back();
    while (!shown.empty() && shown.back() == L'\\') shown.pop_back();
    size_t a = real.size(), b = shown.size();
    while (a > 0 && b > 0) { // una cartella alla volta dalla fine, finché sono uguali (senza contare le maiuscole)
        size_t ka = real.find_last_of(L'\\', a - 1), kb = shown.find_last_of(L'\\', b - 1);
        if (ka == std::wstring::npos || kb == std::wstring::npos || a - ka != b - kb ||
            _wcsnicmp(real.c_str() + ka, shown.c_str() + kb, a - ka) != 0)
            break;
        a = ka; b = kb;
    }
    return { real.substr(0, a), shown.substr(0, b) };
}
// L'ultimo nome di un percorso, senza la barra finale ("C:\" → "C:")
static std::wstring lastName(std::wstring p) {
    while (!p.empty() && p.back() == L'\\') p.pop_back();
    size_t k = p.find_last_of(L'\\');
    return k == std::wstring::npos ? p : p.substr(k + 1);
}
// false se path non apre più la stessa cartella dell'handle h (stesso volume e stesso id). Se l'id
// non si può leggere (un server che non lo dà) true: le radici restano come prima. Solo su un thread
static bool sameDir(HANDLE h, const std::wstring& path) {
    HANDLE o = CreateFileW(longPath(path).c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (o == INVALID_HANDLE_VALUE) return false;
    bool same = true;
    FILE_ID_INFO a, b;
    BY_HANDLE_FILE_INFORMATION x, y;
    if (GetFileInformationByHandleEx(h, FileIdInfo, &a, sizeof a) && GetFileInformationByHandleEx(o, FileIdInfo, &b, sizeof b))
        same = a.VolumeSerialNumber == b.VolumeSerialNumber && memcmp(&a.FileId, &b.FileId, sizeof a.FileId) == 0;
    else if (GetFileInformationByHandle(h, &x) && GetFileInformationByHandle(o, &y))
        same = x.dwVolumeSerialNumber == y.dwVolumeSerialNumber && x.nFileIndexHigh == y.nFileIndexHigh &&
               x.nFileIndexLow == y.nFileIndexLow;
    CloseHandle(o);
    return same;
}
static std::wstring pathShown(const std::wstring& real, const PathRoots& r) {
    size_t n = r.real.size();
    if (!n || real.size() < n || _wcsnicmp(real.c_str(), r.real.c_str(), n) != 0 || (real.size() > n && real[n] != L'\\'))
        return real;
    std::wstring s = r.shown + real.substr(n);
    if (s.size() == 2 && s[1] == L':') s += L'\\';
    return s;
}

// WM_APP_DIRMOVED: il percorso nuovo, allocato con _wcsdup (malloc)
ZF_WORK_FREE(WM_APP_DIRMOVED, wchar_t, [](WPARAM, LPARAM p) { free((void*)p); })

static DWORD WINAPI watchThread(void* p) {
    WatchCtx* c = (WatchCtx*)p;
    c->dir = watchOpen(c->path);
    if (!c->dir) { // non osservabile: come prima, niente ricarica
        PostMessageW(c->hwnd, c->msg, (WPARAM)c->gen, WATCH_UNAVAILABLE);
        CloseHandle(c->stop);
        if (c->check) CloseHandle(c->check);
        delete c;
        return 0;
    }
    // Cartella superiore (non per la radice di un'unità)
    std::wstring pth = c->path;
    while (pth.size() > 3 && pth.back() == L'\\') pth.pop_back();
    size_t k = pth.find_last_of(L'\\');
    std::wstring par;
    if (c->msg == WM_APP_DIRCHANGED && k != std::wstring::npos && k + 1 < pth.size() && pth.size() > 3) {
        c->name = pth.substr(k + 1);
        par = pth.substr(0, k);
        if (par.size() == 2 && par[1] == L':') par += L'\\';
        if (par.size() > 2) c->parent = watchOpen(par);
    }
    const DWORD BUF = 64 * 1024;
    void* buf = malloc(BUF);
    void* pbuf = c->parent ? malloc(BUF) : nullptr;
    OVERLAPPED ov = {}, pov = {};
    ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    pov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    const DWORD filter = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_SIZE |
                         FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_ATTRIBUTES;
    bool ok = ReadDirectoryChangesW(c->dir, buf, BUF, FALSE, filter, nullptr, &ov, nullptr) != 0;
    bool pok = c->parent &&
               ReadDirectoryChangesW(c->parent, pbuf, BUF, FALSE, FILE_NOTIFY_CHANGE_DIR_NAME, nullptr, &pov, nullptr);
    if (!ok) PostMessageW(c->hwnd, c->msg, (WPARAM)c->gen, WATCH_LOST);
    // Le radici servono solo a seguire uno spostamento. Dopo le due letture armate: in rete è una
    // domanda al server, e prima ritarderebbe l'osservatore pronto. Dalla cartella sopra, che non
    // si muove con questa: rinominata proprio in quell'istante, il suo nome nuovo non sarebbe più
    // uguale a quello mostrato e le radici verrebbero sbagliate. Per questo, quando gli ultimi nomi
    // differiscono (una radice collegata, Z:\ → \\server\condivisione, una cartella sopra che è una
    // giunzione, o la rinomina in quell'istante), si controlla che il percorso mostrato apra ancora
    // la stessa cartella; se no niente radici, e uno spostamento si segue col percorso vero. Nel caso
    // comune gli ultimi nomi sono uguali e il controllo (una domanda in più, in rete al server) non c'è
    PathRoots roots;
    // Il percorso vero della cartella sopra. Si calcola una volta: finché i due handle sono aperti
    // Windows non lascia rinominare né la cartella sopra né una più in alto (accesso negato, provato
    // su NTFS locale; altrove non è garantito), quindi di norma non cambia
    std::wstring real;
    if (pok) {
        real = finalPathOf(c->parent);
        if (_wcsicmp(lastName(real).c_str(), lastName(par).c_str()) == 0 || sameDir(c->parent, par))
            roots = pathRoots(real, par);
    }
    while (ok) {
        // Il confronto (check) prima della cartella sopra, così i suoi indici restano fissi
        HANDLE hs[4];
        DWORD n = 0, iCheck = MAXDWORD;
        hs[n++] = c->stop;
        hs[n++] = ov.hEvent;
        if (c->check) { iCheck = n; hs[n++] = c->check; }
        if (pok) hs[n++] = pov.hEvent;
        DWORD w = WaitForMultipleObjects(n, hs, FALSE, INFINITE);
        if (w == WAIT_OBJECT_0) break; // richiesta di stop
        if (w == WAIT_FAILED) { // un handle non valido (un evento non creato): girerebbe a vuoto. Perso, come gli altri errori: F5 riprova
            PostMessageW(c->hwnd, c->msg, (WPARAM)c->gen, WATCH_LOST);
            break;
        }
        DWORD bytes = 0;
        if (c->check && w == WAIT_OBJECT_0 + iCheck) {
            // Qui l'osservatore è pronto: da adesso ogni cambiamento arriva come notifica. Quelli tra
            // l'inizio della lettura e adesso (la lettura finita, onListing, l'apertura della cartella
            // qui sopra: in rete anche secondi) li dice la data della cartella: diversa da quella
            // della lettura, si rilegge una volta. Non vede i file che cambiano solo dentro
            // (dimensione, data), che di solito continuano a cambiare e avvisano
            uint64_t since = (uint64_t)InterlockedCompareExchange64(&c->chk->since, 0, 0);
            FILE_BASIC_INFO bi;
            if (since && GetFileInformationByHandleEx(c->dir, FileBasicInfo, &bi, sizeof bi) &&
                (uint64_t)bi.LastWriteTime.QuadPart != since)
                PostMessageW(c->hwnd, c->msg, (WPARAM)c->gen, WATCH_MISSED);
            continue;
        }
        if (w == WAIT_OBJECT_0 + 1) {
            if (!GetOverlappedResult(c->dir, &ov, &bytes, FALSE)) { // cartella eliminata o non più accessibile
                PostMessageW(c->hwnd, c->msg, (WPARAM)c->gen, WATCH_LOST);
                ok = false;
                break;
            }
            // bytes == 0: troppi eventi per il buffer. Non importa: ricarichiamo comunque tutto.
            PostMessageW(c->hwnd, c->msg, (WPARAM)c->gen, WATCH_CHANGED);
            ResetEvent(ov.hEvent);
            if (!ReadDirectoryChangesW(c->dir, buf, BUF, FALSE, filter, nullptr, &ov, nullptr)) {
                PostMessageW(c->hwnd, c->msg, (WPARAM)c->gen, WATCH_LOST);
                ok = false;
            }
        } else {
            if (!GetOverlappedResult(c->parent, &pov, &bytes, FALSE)) { pok = false; continue; }
            bool hit = false, renamed = false;
            std::wstring newName; // il nome nuovo nella cartella sopra, se è una rinomina lì dentro
            if (bytes) {
                const uint8_t* q = (const uint8_t*)pbuf;
                for (;;) {
                    const FILE_NOTIFY_INFORMATION* fi = (const FILE_NOTIFY_INFORMATION*)q;
                    if (renamed && fi->Action == FILE_ACTION_RENAMED_NEW_NAME) // subito dopo il nome vecchio
                        newName.assign(fi->FileName, fi->FileNameLength / sizeof(wchar_t));
                    renamed = false;
                    if ((fi->Action == FILE_ACTION_REMOVED || fi->Action == FILE_ACTION_RENAMED_OLD_NAME) &&
                        fi->FileNameLength / sizeof(wchar_t) == c->name.size() &&
                        _wcsnicmp(fi->FileName, c->name.c_str(), c->name.size()) == 0) {
                        hit = true;
                        renamed = fi->Action == FILE_ACTION_RENAMED_OLD_NAME;
                        newName.clear();
                    }
                    if (!fi->NextEntryOffset) break;
                    q += fi->NextEntryOffset;
                }
            }
            if (hit) {
                // L'handle segue la cartella: chiediamo a Windows dove si trova adesso
                std::wstring np = finalPathOf(c->dir);
                std::wstring shown = np.empty() ? np : pathShown(np, roots);
                // Aperta da una giunzione (C:\Users\utente\Documenti → D:\Documenti) l'handle è della
                // destinazione, che non si muove: rinominata la giunzione, il percorso vero non è
                // nella cartella sopra. Allora si segue il nome nuovo lì, non la destinazione. Si
                // guarda la cartella e non il nome: il nome nuovo può essere uguale a quello della
                // destinazione, e la notifica può dare il nome breve (8.3) di una cartella normale.
                // Non coperta: una giunzione verso una cartella della stessa cartella sopra
                std::wstring npParent, npName;
                if (!np.empty() && !newName.empty() && !real.empty() && parentOf(np, npParent, npName) &&
                    _wcsicmp(npParent.c_str(), real.c_str()) != 0)
                    shown = joinPath(par, newName.c_str());
                wchar_t* out = shown.empty() ? nullptr : _wcsdup(shown.c_str());
                if (!PostMessageW(c->hwnd, WM_APP_DIRMOVED, (WPARAM)c->gen, (LPARAM)out)) free(out);
            }
            ResetEvent(pov.hEvent);
            pok = ReadDirectoryChangesW(c->parent, pbuf, BUF, FALSE, FILE_NOTIFY_CHANGE_DIR_NAME, nullptr, &pov, nullptr);
        }
    }
    DWORD b;
    if (ok) { CancelIoEx(c->dir, &ov); GetOverlappedResult(c->dir, &ov, &b, TRUE); }
    if (pok) { CancelIoEx(c->parent, &pov); GetOverlappedResult(c->parent, &pov, &b, TRUE); }
    CloseHandle(ov.hEvent);
    CloseHandle(pov.hEvent);
    free(buf);
    free(pbuf);
    CloseHandle(c->dir);
    if (c->parent) CloseHandle(c->parent);
    CloseHandle(c->stop);
    if (c->check) CloseHandle(c->check);
    delete c;
    return 0;
}

// Non aspetta il thread: chiudere gli handle (e annullare le letture in corso su una cartella di
// rete) è lavoro suo. Le sue notifiche ancora in coda hanno una generazione vecchia e si scartano.
// Con thread non nullo restituisce l'handle del thread che si sta fermando, per chi deve aspettare
// che la cartella sia davvero chiusa (la disconnessione di un'unità di rete, sul suo thread).
static void stopWatch(HANDLE* thread) {
    if (A.watchStop) {
        SetEvent(A.watchStop);
        CloseHandle(A.watchStop);
        A.watchStop = nullptr;
    }
    if (A.watchThread) {
        if (thread) *thread = A.watchThread;
        else CloseHandle(A.watchThread);
        A.watchThread = nullptr;
    }
    if (A.watchCheckEv) { CloseHandle(A.watchCheckEv); A.watchCheckEv = nullptr; }
    A.watchChk.reset();
    A.watching = false;
    A.watchChecked = false;
    A.watchPath.clear();
    A.watchGen = workGen(); // le notifiche ancora in coda del vecchio watcher vengono ignorate
}

// Chiede all'osservatore di confrontare la data della cartella con quella della lettura l, appena
// è pronto (o subito, se lo è già): i cambiamenti tra l'inizio di l e quel momento non hanno avuto
// notifica (WATCH_MISSED). Una volta per osservatore: poi ha visto tutto (A.watchChecked)
static void watchCheck(const Listing* l) {
    A.watchChecked = true;
    if (!A.watchCheckEv || !A.watchChk || !l->dirTime) return; // niente "." (radice di un'unità): niente da confrontare
    InterlockedExchange64(&A.watchChk->since, (LONG64)l->dirTime);
    SetEvent(A.watchCheckEv);
}

// from: la lettura appena arrivata di path, da confrontare (watchCheck). Senza (nullptr: cambio di
// scheda, F5 dopo un osservatore perso, spostamento seguito) il confronto lo chiede la lettura che
// arriva dopo (onListing, watchingPath)
static void startWatch(const std::wstring& path, const Listing* from) {
    stopWatch();
    if (path.empty()) return; // "Questo PC": niente da osservare
    if (A.cur && A.cur->zipLen && !_wcsicmp(path.c_str(), A.cur->path.c_str())) return; // dentro uno zip: F5 rilegge l'archivio se è cambiato
    HANDLE stop, mine, check, myCheck;
    if (!eventPair(true, &stop, &mine)) return;
    eventPair(false, &check, &myCheck); // il confronto: senza, niente confronto
    WatchCtx* c = new WatchCtx;
    c->path = path; c->stop = stop; c->hwnd = A.hwnd; c->gen = A.watchGen; c->check = check;
    if (check) c->chk = std::make_shared<WatchCheck>();
    std::shared_ptr<WatchCheck> chk = c->chk; // il thread può finire e liberare c prima che qui si arrivi a usarlo
    HANDLE th = CreateThread(nullptr, 0, watchThread, c, 0, nullptr);
    if (!th) { CloseHandle(stop); CloseHandle(mine); if (check) { CloseHandle(check); CloseHandle(myCheck); } delete c; return; }
    A.watchThread = th;
    A.watchStop = mine;
    A.watchCheckEv = myCheck;
    A.watchChk = chk;
    A.watchPath = path;
    A.watching = true; // se la cartella non si può osservare, il thread lo dice (WATCH_UNAVAILABLE)
    A.watchChecked = false;
    if (from) watchCheck(from);
}

// L'osservatore guarda già path (e non si è perso): riavviarlo scarterebbe le sue notifiche ancora
// in coda (uno spostamento appena visto, un file appena creato) e riaprirebbe la cartella
static bool watchingPath(const std::wstring& path) { return A.watching && samePath(A.watchPath, path); }

// --- cartella dell'anteprima ----------------------------------------------------------------
// Lo stato è della Preview del riquadro (PvWatch, PV.watch): pvWatchOf, definita dopo la Preview.
// Anche dentro il PaneScope dell'anteprima è quella di PV, il riquadro di cui è l'anteprima

// Osserva la cartella path dell'anteprima ("": nessuna). Solo locali: su una condivisione aprire la
// cartella può costare secondi e tenerla aperta la blocca; lì si rilegge con F5 e dopo le operazioni
// fatte da [z]f (onFileJob, onFsDone). retry: F5, anche sulla stessa cartella
static void previewWatchPath(std::wstring path, bool retry) {
    PvWatch& w = pvWatchOf();
    if (path == w.path && !(retry && w.off)) return;
    w.path = path;
    w.off = false;
    if (w.stop) { SetEvent(w.stop); CloseHandle(w.stop); w.stop = nullptr; }
    w.gen = workGen(); // le notifiche in coda della cartella di prima si scartano
    w.changePending = false;
    if (!panesWatchPending(true)) KillTimer(A.hwnd, 17); // il timer è della finestra: serve anche agli altri riquadri
    A.prevChangeAt = 0;
    if (path.empty() || slowPath(path)) return;
    HANDLE stop, mine;
    if (!eventPair(true, &stop, &mine)) return;
    WatchCtx* c = new WatchCtx;
    c->path = path; c->stop = stop; c->hwnd = A.hwnd; c->gen = w.gen; c->msg = WM_APP_PVCHANGED;
    HANDLE th = CreateThread(nullptr, 0, watchThread, c, 0, nullptr);
    if (!th) { CloseHandle(stop); CloseHandle(mine); delete c; return; }
    CloseHandle(th);
    w.stop = mine;
}
// La cartella mostrata dall'anteprima (nullptr: nessuna). Dentro uno zip niente: l'archivio non
// avvisa (lo dice zipLen, non il nome: una vera cartella "Backup.zip" si osserva)
static void previewWatch(const Listing* l, bool retry = false) {
    previewWatchPath(l && !l->zipLen ? l->path : L"", retry);
}

static bool previewWatching() { const PvWatch& w = pvWatchOf(); return w.stop && !w.off; } // F12

// Il bit della lettera di unità di p nella maschera delle unità arrivate (DEV_BROADCAST_VOLUME, bit 0
// è A:); 0 senza lettera (\\server\…, "Questo PC")
static DWORD driveBit(const std::wstring& p) {
    if (p.size() < 2 || p[1] != L':') return 0;
    wchar_t c = (wchar_t)towupper(p[0]);
    return c >= L'A' && c <= L'Z' ? 1u << (c - L'A') : 0;
}

// L'anteprima di una cartella che non è più osservata riparte, con la rilettura: con F5 (units 0) e
// quando torna la sua unità (panesDriveArrived), come la lista (watchRetry)
static void previewWatchRetry(DWORD units) {
    PvWatch& w = pvWatchOf();
    if (!w.off || (units && !(units & driveBit(w.path)))) return;
    previewWatchPath(w.path, true);
    previewRefresh();
}

// Come per la lista, le notifiche si raggruppano: una rilettura ogni WATCH_BATCH al massimo (timer 17,
// uno per la finestra: scattando rilegge le anteprime di tutti i riquadri che l'aspettano)
static void onPreviewDirChanged(uint64_t gen, int what) {
    PvWatch& w = pvWatchOf();
    if (gen != w.gen) return;
    // Non più osservata (cancellata e ricreata, inaccessibile): non riparte da sola, perché su un file
    // system che la perde subito rileggerebbe ogni WATCH_BATCH. Riparte con F5, con un'altra cartella
    // o al ritorno della sua unità (previewWatchRetry)
    if (what != WATCH_CHANGED) w.off = true;
    if (what == WATCH_UNAVAILABLE) return;
    A.prevNotifyCount++;
    if (w.changePending) return;
    const bool armed = panesWatchPending(true); // un altro riquadro aspetta già: il timer 17 sta contando
    w.changePending = true;
    A.prevChangeAt = nowMs(); // F12: la rilettura si misura da qui
    if (!armed) SetTimer(A.hwnd, 17, ui::WATCH_BATCH, nullptr); // uno per la finestra: vedi onDirChanged
}

static void requestRefresh() {
    if (g_inPane) { previewRefresh(); return; } // dall'anteprima (PaneScope): si rilegge quella
    if (!A.cur) return;
    if (A.loading) { A.refreshAgain = true; return; } // si rilegge solo se la navigazione in corso fallisce
    if (A.refreshInFlight) { A.refreshAgain = true; return; }
    A.refreshStart = A.changeAt > 0 ? A.changeAt : nowMs();
    A.changeAt = 0;
    navigate(A.cur->path, 0, L"", true);
}

// F5, "Aggiorna": ricarica subito; se la cartella non era osservata (watcher fallito) si riprova.
// Dalla lista vale anche per l'anteprima di una cartella che non era più osservata: F5 è "rileggi
// tutto", e l'utente non deve sapere quale delle due liste ha perso le notifiche
static void refreshNow() {
    // F5 fa scadere anche i totali delle sottocartelle dirette: "rileggi tutto" vale anche per quello
    // che l'osservatore non vede. Li riconta la coda alla rilettura (dirSizeQueueCurrent), o il
    // prossimo tooltip (in rete, nell'anteprima); fino ad allora resta il vecchio
    dirSizeExpireSubs(A.cur);
    if (g_inPane) { previewWatch(A.cur, true); previewRefresh(); return; } // F5 o "Aggiorna" nell'anteprima
    previewWatchRetry(0);
    if (!A.cur) return;
    if (!A.watching) startWatch(A.cur->path);
    A.changeAt = nowMs();
    requestRefresh();
}

// Il timer 3 di onDirChanged non serve più: una lettura che parte ora (o appena arrivata) copre le
// notifiche arrivate finora. Senza, scattando dopo rileggerebbe una seconda volta
static void watchTimerStop() {
    A.changePending = false;
    if (!panesWatchPending(false)) KillTimer(A.hwnd, 3); // il timer è della finestra: serve anche agli altri riquadri
}

// L'osservatore perso della lista (unità tolta, cartella non osservabile) riparte, con la rilettura
// (come F5): quando si attiva il riquadro (paneActivate, units 0) e quando tornano delle unità
// (panesDriveArrived), solo se la sua è tra quelle: una cartella su un'unità che manca ancora,
// riletta, ridarebbe i suoi avvisi d'errore all'arrivo di ogni altra chiavetta
static void watchRetry(DWORD units) {
    if (!A.cur || A.loading || A.watching) return;
    // "Questo PC" e uno zip non si osservano apposta (startWatch): rileggerli a ogni attivazione è inutile
    if (A.cur->path.empty() || A.cur->zipLen) return;
    if (units && !(units & driveBit(A.cur->path))) return;
    startWatch(A.cur->path);
    A.changeAt = nowMs();
    watchTimerStop();
    requestRefresh();
}

static void onDirChanged(uint64_t gen, int what) {
    if (gen != A.watchGen) return;
    if (what == WATCH_UNAVAILABLE) { A.watching = false; return; } // F5 riprova
    A.notifyCount++;
    if (what == WATCH_MISSED) A.watchMissed++; // F12: se sono tante, la data della cartella non vale qui
    A.changeLast = nowMs();
    if (what == WATCH_LOST) A.watching = false;
    if (!A.changePending) {
        const bool armed = panesWatchPending(false); // un altro riquadro aspetta già: il timer 3 sta contando
        A.changePending = true;
        A.changeAt = A.changeLast;
        // Il timer è uno per la finestra: ripartirebbe anche per i riquadri già in attesa, e con
        // modifiche a giro tra due riquadri nessuno scatterebbe prima di 2 × WATCH_BATCH
        if (!armed) SetTimer(A.hwnd, 3, ui::WATCH_BATCH, nullptr); // raggruppa le notifiche: una ricarica ogni WATCH_BATCH al massimo
    }
}

// La cartella corrente non esiste più: si risale alla superiore
static void folderGone(std::wstring p) {
    stopWatch();
    recentForget(p); // non va più proposta da "Vai a"
    notice(L"La cartella è stata eliminata o spostata", false);
    A.noticeKeep = true; // altrimenti la cartella superiore, arrivando, lo cancellerebbe subito
    if (A.cur && A.cur->zipLen && !_wcsnicmp(p.c_str(), A.cur->path.c_str(), A.cur->zipLen))
        p.resize(A.cur->zipLen); // dentro uno zip sparito o illeggibile: si va dove stava l'archivio
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    size_t k = p.find_last_of(L'\\');
    if (uncShareRoot(p)) {
        navigate(L"", 0, L""); // condivisione sparita: sopra c'è solo \\server, che non si elenca
    } else if (k != std::wstring::npos && k >= 2) {
        std::wstring parent = p.substr(0, k);
        if (parent.size() == 2 && parent[1] == L':') parent += L'\\';
        navigate(parent, 0, p.substr(k + 1));
    }
    A.dirty = true;
}

static void onDirMoved(uint64_t gen, wchar_t* np) {
    std::wstring n = np ? np : L"";
    free(np);
    if (gen != A.watchGen || !A.cur) return; // n: già col prefisso tolto e la radice mostrata (watchThread)
    std::wstring low = n;
    CharLowerBuffW(&low[0], (DWORD)low.size());
    bool gone = n.empty() || low.find(L"\\$recycle.bin\\") != std::wstring::npos;
    // Si sta aprendo un'altra cartella: questa sta per andarsene. Seguire lo spostamento (una
    // rilettura che cambia A.gen) scarterebbe quella lettura, con "caricamento…" senza fine; la
    // cartella sparita (folderGone) sostituirebbe quella chiesta con la cartella sopra. Se non si
    // apre e si resta qui, la sparita la trova la rilettura (refreshAgain → folderGone), la spostata
    // la segue onListing (movedTo)
    if (A.loading) {
        if (gone) A.movedTo.clear();
        else if (n == A.cur->path) A.movedTo.clear(); // tornata al suo nome (solo le maiuscole cambiate: si segue)
        else A.movedTo = n;
        // Un cambiamento anche per la cartella sopra, se è lei che si sta aprendo (Backspace), sia con
        // una rinomina sia con uno spostamento altrove: la sua lettura può aver già elencato il nome
        // vecchio, e onListing la rilegge (late, refreshAgain). Non se si apre proprio lei o una
        // cartella dentro di lei: onListing ne cambia solo il percorso (rebased) e il confronto della
        // data dell'osservatore copre il resto, e rileggerla sarebbe una lettura in più (in rete secondi)
        if (gone || !(samePath(A.loadPath, A.cur->path) || insidePath(A.loadPath, A.cur->path))) {
            A.refreshAgain = true;
            A.changeLast = nowMs();
        }
        // L'osservatore guarda ancora il nome di prima nella cartella sopra di prima: un secondo
        // spostamento durante la stessa attesa non arriverebbe e movedTo resterebbe il primo. Lo si
        // riavvia dov'è adesso (cambia watchGen, non A.gen: la lettura in corso resta valida). Una
        // cartella nel Cestino non si segue: l'osservatore si ferma, o riaprendo lo stesso percorso
        // (ricreato intanto) onListing lo terrebbe, e guarderebbe la cartella nel Cestino
        if (gone) stopWatch();
        else startWatch(n);
        return;
    }
    if (gone) { folderGone(A.cur->path); return; }
    // Tornata al nome che la lista mostra. Basta solo se nessuna rilettura è in corso: quella di uno
    // spostamento di prima (A → A0 e subito A0 → A) leggerebbe A0, che non c'è più (folderGone)
    if (n == A.cur->path && !A.refreshInFlight) return;
    // Spostata o rinominata: la seguiamo, conservando selezione, scroll e filtro. L'osservatore riparte
    // subito dov'è adesso, come sopra: guardava il nome di prima, e un secondo spostamento prima che
    // arrivi la rilettura (A → A0 → A) non arrivava e la lista restava su A0, che non c'è più. La
    // rilettura gli chiede il confronto della data, senza riavviarlo (onListing, watchingPath).
    // Cambiate solo le maiuscole ("Foto" → "foto") si segue lo stesso, perché titolo e percorso
    // mostrino il nome vero, ma senza avviso: la cartella non è andata da nessuna parte. Il confronto
    // è con l'ultimo percorso seguito (quello che l'osservatore guardava), non con A.cur: con A → A0
    // → A prima della rilettura A.cur è ancora A, e il ritorno lascerebbe l'avviso di A0
    bool moved = _wcsicmp(n.c_str(), A.watchPath.c_str()) != 0;
    startWatch(n);
    if (moved) notice(L"Cartella spostata in " + n, true);
    A.refreshStart = nowMs();
    if (A.refreshInFlight) A.gen = workGen(); // scarta la ricarica in corso del vecchio percorso
    navigate(n, 0, L"", true);
}
