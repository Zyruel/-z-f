// [z]f — profili: tutte le finestre del processo, ognuna con le sue schede, la sua anteprima e il
// suo posto, salvate con un nome, da riaprire al volo (tendina nella barra del titolo; DESIGN §7).
//
// profili.txt in %APPDATA%\z-f, modificabile a mano: un blocco per profilo che comincia con
// "profilo=<nome>"; poi una parte per finestra, la prima quella che ha salvato e le altre dall'alto
// in basso, ognuna con "finestra=<posto>" (placeText, core/windows.cpp), l'anteprima con le chiavi di
// impostazioni.txt (panePrevText) e le schede come in schede.txt ("attiva=<n>",
// "scheda=<cartella>|<voce selezionata>", tabsSerialize); una finestra con più riquadri ha l'albero
// ("riquadri=") e un blocco per riquadro, ognuno con la sua anteprima e le sue schede (formato in
// tabs.cpp, "riapertura delle schede"). I profili fino alla 1.0.0-beta.12 (una
// finestra, senza "finestra=") si leggono uguali: una finestra senza posto. Una riga sconosciuta si
// salta; un blocco senza nome, senza schede o con un nome già visto non è un profilo. Il file si legge all'avvio sul thread veloce della barra laterale (così la tendina si
// apre in un frame) e di nuovo su un thread a ogni apertura della tendina: un altro processo di
// [z]f (una finestra separata aperta da fuori, una copia di prova) può averlo cambiato. Si scrive intero, con saveDataAsync, ma dal file riletto
// sul thread di scrittura appena prima, con le sole modifiche di questo processo (profilesMake):
// riscrivere l'elenco in memoria cancellerebbe un profilo salvato intanto da un'altra finestra.
//
// Salvare chiede a ogni altra finestra la sua parte con un messaggio (WM_APP_PROFGATHER): ognuna la
// prepara sul suo thread, e l'ultima risposta fa scrivere il profilo a chi salva. Nessuna attesa.
// Aprire un profilo (opzione profili_apertura): "al posto delle schede" la finestra prende la prima
// parte (le schede entrano in attesa e si leggono quando diventano attive, tabsReplace), le altre
// finestre dall'alto le parti dopo (WM_APP_PROFAPPLY), quelle che mancano si aprono, quelle in più
// si chiudono; "in una finestra nuova" ogni parte apre una finestra nuova dello stesso processo, con
// le righe del profilo come le schede da riaprire (winOpenPlaced). Scelte di Zyruel il 8/12: posto
// e misure di ogni finestra nel profilo, le finestre in più si chiudono.

struct Profile { std::wstring name; std::vector<std::wstring> lines; }; // lines: le finestre (finestra=, anteprima, schede)
// L'elenco come lo conosce una finestra: è della finestra (base.h, winStateNew). L'elenco scritto
// arriva a tutte le finestre del processo (profilesDone); un altro processo lo rilegge dal file
// all'apertura della tendina
struct Profiles {
    std::vector<Profile> v;
    bool loaded = false; // prima del file si salverebbe un elenco parziale
    uint32_t gen = 0;    // l'ultima scrittura di questa finestra (g_profOpGen): una rilettura partita prima si scarta
    uint64_t reads = 0;  // l'ultima rilettura della tendina (workGen): vale lei, anche se arriva prima di una vecchia
    uint32_t written = 0; // l'elenco scritto più nuovo arrivato (g_profWrittenGen): una rilettura che ha letto il file di prima si scarta
};
static thread_local Profiles* t_pf = nullptr;
#define PF ZF_WIN(t_pf, "PF")

// Una modifica di una finestra in attesa di scrittura (profilesMake): salva (con le righe) o
// elimina. Resta qui finché il file non la contiene (profilesDone). gen viene da un contatore del
// processo, così le modifiche di più finestre stanno in ordine nella stessa coda
struct ProfOp { bool del; std::wstring name; std::vector<std::wstring> lines; uint32_t gen; HWND hwnd; std::shared_ptr<WinLive> live; };
static std::vector<ProfOp> g_profOps; // con g_saveLock
static volatile LONG g_profOpGen = 0;
static uint32_t g_profWrittenGen = 0; // le modifiche comprese nell'ultimo testo preparato: gen fino a questa (con g_writeLock)

// Le righe di una finestra di un profilo (come in schede.txt, tabs.cpp): l'anteprima (panePrevLine,
// le chiavi di impostazioni.txt), le schede e, con più riquadri, l'albero e i blocchi
static bool profTabLine(const std::wstring& l) { return !l.compare(0, 7, L"attiva=") || !l.compare(0, 7, L"scheda="); }
static bool profPaneLine(const std::wstring& l) { return !l.compare(0, 9, L"riquadri=") || !l.compare(0, 9, L"riquadro=") || !l.compare(0, 16, L"riquadro_attivo="); }
static bool profWinLine(const std::wstring& l) { return !l.compare(0, 9, L"finestra="); }

// Le finestre di un profilo: le righe di ognuna e il suo posto ("" se non c'è: un profilo di prima,
// che ha le righe di una finestra sola senza "finestra=")
struct ProfWin { std::wstring place; std::vector<std::wstring> lines; };
static std::vector<ProfWin> profWins(const std::vector<std::wstring>& lines) {
    std::vector<ProfWin> w;
    for (const std::wstring& l : lines) {
        if (profWinLine(l)) { w.push_back(ProfWin{ l.substr(9), {} }); continue; }
        if (w.empty()) w.push_back(ProfWin{});
        w.back().lines.push_back(l);
    }
    return w;
}

// Il nome come si salva: senza spazi ai capi, senza virgolette e senza "\" in fondo, che
// romperebbero --profilo="…" sulla riga di comando (\" è una virgoletta)
static std::wstring profName(const std::wstring& s) {
    std::wstring n;
    for (wchar_t c : s) if (c != L'"' && c >= L' ') n += c;
    size_t a = n.find_first_not_of(L' '), b = n.find_last_not_of(L" \\");
    return a == std::wstring::npos || b == std::wstring::npos || b < a ? std::wstring() : n.substr(a, b - a + 1);
}

// Lo stesso nome, con le maiuscole di qualsiasi lingua ("Èlite" ed "èlite"): _wcsicmp nel locale C
// le riconosce solo per le lettere ASCII
static bool profSame(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), (int)a.size(), b.c_str(), (int)b.size(), TRUE) == CSTR_EQUAL;
}

// Righe di profili.txt → profili. Anche su un thread (profileFind): non tocca lo stato
static std::vector<Profile> profilesParse(const std::vector<std::wstring>& lines) {
    std::vector<Profile> out;
    for (const std::wstring& l : lines) {
        if (!l.compare(0, 8, L"profilo=")) out.push_back(Profile{ profName(l.substr(8)), {} });
        else if (!out.empty() && (panePrevLine(l) || profTabLine(l) || profPaneLine(l) || profWinLine(l))) out.back().lines.push_back(l);
    }
    std::vector<Profile> ok;
    for (Profile& p : out) {
        bool tabs = false, seen = false;
        for (const std::wstring& l : p.lines) if (!l.compare(0, 7, L"scheda=")) tabs = true;
        for (const Profile& q : ok) if (profSame(q.name, p.name)) seen = true;
        if (!p.name.empty() && tabs && !seen) ok.push_back(std::move(p));
    }
    return ok;
}

// Le righe da riaprire di un profilo (A.startLines di una finestra nuova): la prima finestra, poi le
// altre come in schede.txt, ognuna dopo la sua riga "finestra=", e ognuna con "profilo=<nome>" col
// nome com'è salvato, quello che mostra il pulsante. Le apre a catena la prima finestra: ognuna, dopo
// il suo primo frame, apre la successiva con le righe che restano (onStartTabs, restartOpenRest);
// l'anteprima di ognuna la separa il suo thread veloce (profSplitPrev)
static std::vector<std::wstring> profStartLines(const std::wstring& name, const std::vector<ProfWin>& w) {
    std::vector<std::wstring> lines;
    for (size_t k = 0; k < w.size(); k++) {
        if (k) lines.push_back(L"finestra=" + w[k].place);
        lines.push_back(L"profilo=" + name);
        lines.insert(lines.end(), w[k].lines.begin(), w[k].lines.end());
    }
    return lines;
}

// Le righe dell'anteprima della prima finestra (prima di un "finestra="), tolte da lines e messe in
// prev: vanno dopo quelle di impostazioni.txt e valgono loro. Quelle delle altre finestre restano,
// per le loro finestre; e quelle dei blocchi di una finestra con più riquadri (dopo "riquadri="),
// che ognuno si applica al suo riquadro (panesRestore). Sul thread veloce dell'avvio (sideFastRun)
static void profSplitPrev(std::vector<std::wstring>& lines, std::vector<std::wstring>& prev) {
    std::vector<std::wstring> rest;
    bool first = true;
    for (std::wstring& l : lines) {
        if (profWinLine(l) || profPaneLine(l)) first = false;
        (first && panePrevLine(l) ? prev : rest).push_back(std::move(l));
    }
    lines.swap(rest);
}

// Il profilo name tra le righe di profili.txt, come righe da riaprire (profStartLines) e anteprima
// della prima finestra. Dal thread veloce dell'avvio di una finestra aperta con --profilo, che
// resta dove la mette Windows
static bool profileFind(const std::vector<std::wstring>& lines, const std::wstring& name,
                        std::vector<std::wstring>& tabs, std::vector<std::wstring>& prev) {
    for (const Profile& p : profilesParse(lines)) {
        if (!profSame(p.name, name)) continue;
        tabs = profStartLines(p.name, profWins(p.lines));
        profSplitPrev(tabs, prev);
        return true;
    }
    return false;
}

static int profIndex(const std::wstring& name);

// profili.txt letto: all'avvio (onSideLoaded) e a ogni apertura della tendina (WM_APP_PROFILES).
// Il profilo in uso che non c'è più (eliminato da un'altra finestra, o a mano) lascia il pulsante:
// le schede restano com'erano (scelta di Zyruel)
static void profilesLoaded(const std::vector<std::wstring>& lines) {
    PF.v = profilesParse(lines);
    PF.loaded = true;
    if (!A.profile.empty() && profIndex(A.profile) < 0) { A.profile.clear(); layout(); sessionTouch(); }
    A.dirty = true;
}

// profili.txt, su un thread. Vero se letto o se non c'è (nessun profilo); falso se c'è e non si è
// aperto (un'altra finestra lo sta sostituendo, un antivirus): righe vuote prese per "nessun
// profilo" svuoterebbero l'elenco, e il salvataggio dopo riscriverebbe il file senza gli altri
static bool profilesReadFile(std::vector<std::wstring>& lines) {
    bool whole = true;
    if (readDataLines(L"profili.txt", lines, &whole)) return whole; // letto solo in parte: non vale
    DWORD e = GetLastError();
    return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
}

// Lo stesso, riprovato SAVE_TRIES volte a SAVE_RETRY: dove serve il file e si può aspettare un
// attimo (la scrittura, profilesMake; una finestra aperta con --profilo, sideFastRun)
static bool profilesReadRetry(std::vector<std::wstring>& lines) {
    for (int t = 0; t < ui::SAVE_TRIES; t++) {
        if (profilesReadFile(lines)) return true;
        lines.clear();
        if (t + 1 < ui::SAVE_TRIES) Sleep(ui::SAVE_RETRY);
    }
    return false;
}

// profili.txt è nella coda del thread di scrittura (con g_saveLock)
static bool profilesQueued() {
    for (const PendingWrite& w : g_pendingWrites) if (w.name == L"profili.txt") return true;
    return false;
}

// WM_APP_PROFILES: una rilettura della tendina (read, PF.reads alla partenza; gen, PF.gen alla
// partenza), l'elenco appena scritto da profilesDone (read 0; gen, l'ultima modifica compresa), o
// retry, l'esito di una scrittura non riuscita (profilesRequeue): timer, questa finestra arma il
// tentativo dopo; mine, la finestra ha modifiche in attesa; skip, troppi tentativi (l'avviso);
// handOff, solo il timer, da una finestra che si chiude (profilesTimerHandOff). written: per una
// rilettura, l'ultimo elenco scritto quando ha letto il file (g_profWrittenGen)
struct ProfRead {
    HWND hwnd; uint32_t gen; uint64_t read = 0; uint32_t written = 0; // read: 0 per una scrittura
    bool skip = false, retry = false, timer = false, mine = false, handOff = false;
    std::vector<std::wstring> lines;
};
static void profilesTimerHandOff();
// Non arrivato (finestra chiusa, o in coda alla chiusura): il timer dei tentativi che portava passa a
// un'altra finestra. profilesTimerHandOff legge la finestra (A): un ProfRead con il timer parte solo
// dal thread UI (profilesRequeue, profilesTimerHandOff, con PostMessage); da un thread si consegna solo
// la rilettura (profilesReadRun), senza timer
ZF_WORK_FREE(WM_APP_PROFILES, ProfRead, [](WPARAM, LPARAM p) {
    ProfRead* r = (ProfRead*)p;
    if (r->retry && r->timer && !r->skip) profilesTimerHandOff();
    delete r;
})

static void profilesReadRun(std::unique_ptr<ProfRead> r) {
    // Con la scrittura bloccata: un salvataggio di questo processo ancora in coda (o non riuscito,
    // con le sue modifiche in g_profOps) è più nuovo del file, e la memoria resta com'è. Così anche
    // se il file non si legge
    EnterCriticalSection(&g_writeLock);
    EnterCriticalSection(&g_saveLock);
    if (profilesQueued() || !g_profOps.empty()) r->skip = true;
    LeaveCriticalSection(&g_saveLock);
    if (!r->skip && !profilesReadFile(r->lines)) r->skip = true;
    // Con g_writeLock il file e la generazione scritta vanno insieme: una scrittura (profilesMake →
    // profilesDone) è tutta prima o tutta dopo questa lettura
    r->written = g_profWrittenGen;
    LeaveCriticalSection(&g_writeLock);
    HWND h = r->hwnd;
    workPost<WM_APP_PROFILES>(h, r.release());
}

// Apertura della tendina: il file di nuovo, se un'altra finestra l'ha cambiato, o se all'avvio non
// si è letto (PF.loaded falso)
static void profilesRefresh() {
    if (!A.sideFastDone) return; // la lettura dell'avvio non è ancora arrivata: sarebbe più vecchia
    std::unique_ptr<ProfRead> r(new ProfRead{ A.hwnd, PF.gen, PF.reads = workGen() });
    workStart<profilesReadRun>(r);
}

static void profMenuRebuild();

static void onProfilesRead(ProfRead* r) {
    if (r->retry) { // profili.txt non scritto: un altro tentativo fra poco (timer 22, profilesRetry)
        if (!r->skip && r->timer) SetTimer(A.hwnd, 22, ui::PROFILE_RETRY, nullptr);
        if (r->handOff) { delete r; return; } // nessun esito nuovo: solo il timer
        if (r->skip && r->mine) notice(L"Impossibile salvare i profili in profili.txt: si riprova alla chiusura di [z]f", false);
        delete r;
        return;
    }
    // Superata da una scrittura di questa finestra, o da una rilettura partita dopo (due aperture
    // della tendina: quella vecchia, arrivata per ultima, rimetterebbe l'elenco di prima). L'elenco
    // scritto vale se comprende l'ultima modifica di questa finestra: le generazioni sono del processo,
    // e una finestra senza modifiche nel lotto (PF.gen più piccolo) lo prende anche lei. Una rilettura
    // che ha letto il file prima di una scrittura e arriva dopo il suo elenco (il thread posta dopo
    // aver lasciato g_writeLock) rimetterebbe l'elenco di prima: si scarta
    if (!r->read) PF.written = std::max(PF.written, r->gen);
    bool current = r->read ? r->gen == PF.gen && r->read == PF.reads && r->written >= PF.written : PF.gen <= r->gen;
    if (!r->skip && current) {
        std::vector<Profile> before = PF.v;
        profilesLoaded(r->lines);
        bool same = before.size() == PF.v.size();
        for (size_t i = 0; same && i < before.size(); i++) same = before[i].name == PF.v[i].name;
        if (!same) profMenuRebuild(); // un'altra finestra li ha cambiati mentre la tendina si apriva
    }
    delete r;
}

static std::string profilesText(const std::vector<Profile>& v) {
    std::string d;
    for (const Profile& p : v) {
        d += "profilo=" + toUtf8(p.name) + "\r\n";
        for (const std::wstring& l : p.lines) d += toUtf8(l) + "\r\n";
    }
    return d;
}

// --- scrittura (sul thread di scrittura, saveThread, con g_writeLock) --------------------------
// Il file com'è adesso, con sopra le modifiche di questo processo in attesa, così un profilo salvato
// intanto da un'altra finestra resta. Tra la rilettura (profilesMake) e la rinomina (profilesDone)
// un mutex con nome tiene fuori gli altri processi; le modifiche delle finestre dello stesso processo
// stanno insieme in g_profOps e si scrivono con g_writeLock. Le modifiche si tolgono
// da g_profOps solo a file scritto: se la scrittura non riesce (o il file non si rilegge) restano
// per la prossima, al più tardi all'uscita (saveFlush), e intanto nessuna rilettura le cancella
// dalla memoria (profilesReadRun). L'elenco scritto va a tutte le finestre del processo, che così
// vedono anche i profili delle altre senza riaprire la tendina; anche a quelle senza modifiche: la
// loro rilettura della tendina si salta mentre un'altra finestra ha una modifica in attesa
static HANDLE g_profMutex = nullptr;    // tenuto da profilesMake a profilesDone
// Scritture non riuscite di fila: oltre PROFILE_RETRY_MAX si smette e si avvisa. Scritto dal thread
// di scrittura (profilesDone, profilesRequeue): con Interlocked*
static volatile LONG g_profRetries = 0;
// La finestra che chiude (WM_DESTROY, WM_ENDSESSION, prima di saveFlush) non riceve più messaggi,
// che le arriverebbero distrutta: WinLive::profClosing della sua, nella modifica (ProfOp::live).
// Scritto dal thread UI, letto dai thread di scrittura
static bool profClosing(const std::shared_ptr<WinLive>& live) {
    return !live || InterlockedCompareExchange(&live->profClosing, 0, 0);
}
static std::vector<std::wstring> g_profWritten; // l'elenco del testo preparato, per le finestre a file scritto
static void profilesRequeue();

static void profilesUnlock() {
    if (!g_profMutex) return;
    ReleaseMutex(g_profMutex);
    CloseHandle(g_profMutex);
    g_profMutex = nullptr;
}

static std::string profilesMake(bool& write) {
    double t0 = nowMs();
    std::vector<ProfOp> ops;
    EnterCriticalSection(&g_saveLock);
    ops = g_profOps;
    LeaveCriticalSection(&g_saveLock);
    if (ops.empty()) { write = false; return std::string(); } // le ha già scritte una scrittura partita prima
    g_profMutex = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-profili");
    // Un'altra finestra ferma col mutex oltre l'attesa (non dovrebbe: è una lettura e una rinomina)
    // non blocca il salvataggio: si scrive lo stesso, come senza mutex
    if (g_profMutex && WaitForSingleObject(g_profMutex, ui::PROFILE_LOCK_WAIT) == WAIT_TIMEOUT) {
        CloseHandle(g_profMutex);
        g_profMutex = nullptr;
    }
    // Un file che non si apre adesso (un'altra finestra lo sta sostituendo, un antivirus) si
    // riprova; se non si apre mai, niente scrittura: scriverci l'elenco di questa finestra
    // cancellerebbe i profili salvati dalle altre
    std::vector<std::wstring> lines;
    if (!profilesReadRetry(lines)) {
        profilesUnlock();
        profilesRequeue();
        write = false;
        return std::string();
    }
    std::vector<Profile> v = profilesParse(lines);
    for (ProfOp& op : ops) {
        auto it = std::find_if(v.begin(), v.end(), [&](const Profile& p) { return profSame(p.name, op.name); });
        if (op.del) { if (it != v.end()) v.erase(it); }
        else if (it != v.end()) it->lines = std::move(op.lines);
        else v.push_back(Profile{ op.name, std::move(op.lines) });
    }
    g_profWrittenGen = ops.back().gen;
    g_profWritten.clear();
    for (const Profile& p : v) {
        g_profWritten.push_back(L"profilo=" + p.name);
        g_profWritten.insert(g_profWritten.end(), p.lines.begin(), p.lines.end());
    }
    InterlockedExchange64(&g_profMergeUs, (LONG64)((nowMs() - t0) * 1000)); // F12: attese comprese
    return profilesText(v);
}

static void profilesDone(bool ok) {
    if (ok) {
        InterlockedExchange(&g_profRetries, 0);
        EnterCriticalSection(&g_saveLock);
        g_profOps.erase(std::remove_if(g_profOps.begin(), g_profOps.end(),
                                       [](const ProfOp& op) { return op.gen <= g_profWrittenGen; }), g_profOps.end());
        LeaveCriticalSection(&g_saveLock);
        winsEach([](HWND h, const std::shared_ptr<WinLive>& live) {
            if (profClosing(live)) return;
            ProfRead* r = new ProfRead{ h, g_profWrittenGen };
            r->lines = g_profWritten;
            workPost<WM_APP_PROFILES>(h, r); // senza timer: non consegnata, si libera e basta
        });
    } else {
        profilesRequeue();
    }
    std::vector<std::wstring>().swap(g_profWritten);
    profilesUnlock();
}

static const MergeWrite kProfWrite = { profilesMake, profilesDone };

// Non scritto: profili.txt torna in coda senza un thread nuovo (siamo nel thread di scrittura), e la
// finestra arma un nuovo tentativo fra PROFILE_RETRY (profilesRetry). Lo scrive anche un salvataggio
// che arriva prima, o saveFlush all'uscita. Dopo PROFILE_RETRY_MAX tentativi di fila (disco pieno,
// cartella non scrivibile) niente più timer, che girerebbe per sempre: la finestra lo dice una
// volta, e resta il tentativo di un altro salvataggio o della chiusura. In coda resta anche durante
// la chiusura: un tentativo già partito che fallisce lì lo lascia al saveFlush che segue.
// L'esito va a ogni finestra del processo: quelle con una modifica in attesa (mine) dicono delle
// loro. Il timer lo arma una sola: con un timer per finestra i tentativi
// sarebbero uno ogni PROFILE_RETRY per finestra, e il limite di un minuto (PROFILE_RETRY_MAX)
// arriverebbe prima (con due finestre in 30 s, provato). Se quella si chiude, il timer passa a
// un'altra (profilesTimerHandOff)
static void profilesRequeue() {
    std::vector<HWND> mine;
    EnterCriticalSection(&g_saveLock);
    if (!profilesQueued()) g_pendingWrites.push_back(PendingWrite{ L"profili.txt", std::string(), &kProfWrite });
    for (const ProfOp& op : g_profOps) mine.push_back(op.hwnd);
    LeaveCriticalSection(&g_saveLock);
    if (mine.empty()) return;
    LONG n = InterlockedIncrement(&g_profRetries);
    if (n > ui::PROFILE_RETRY_MAX + 1) return; // già detto: niente timer, niente altri avvisi
    // I messaggi partono con il lock delle finestre preso (winsEach): una finestra che intanto si
    // chiude o è già fuori, o libera il suo messaggio con il timer passandolo a un'altra
    // (workDrain). Il timer alla prima finestra che riceve: se un PostMessage fallisce, alla dopo.
    // PostMessage e non workPost, che con un messaggio non consegnato passerebbe il timer da sé
    // (profilesTimerHandOff), mentre qui va alla finestra seguente del giro
    bool timerSent = false;
    winsEach([&](HWND h, const std::shared_ptr<WinLive>& live) {
        if (profClosing(live)) return;
        ProfRead* r = new ProfRead{ h, 0 };
        r->retry = true;
        r->mine = std::find(mine.begin(), mine.end(), h) != mine.end();
        r->timer = !timerSent;
        r->skip = n > ui::PROFILE_RETRY_MAX; // skip: troppi tentativi, l'avviso invece del timer
        if (PostMessageW(h, WM_APP_PROFILES, 0, (LPARAM)r)) timerSent = true;
        else delete r;
    });
}

// La finestra che aveva il timer dei tentativi si chiude (WM_DESTROY, anche con il timer ancora in
// un messaggio in coda: workDrain) e il processo resta: il timer passa a un'altra, altrimenti
// le modifiche in attesa aspetterebbero il prossimo salvataggio o la fine del processo. PostMessage,
// come in profilesRequeue: non consegnato, il timer va alla finestra seguente
static void profilesTimerHandOff() {
    HWND me = A.hwnd;
    bool done = false;
    winsEach([&](HWND h, const std::shared_ptr<WinLive>& live) {
        if (done || h == me || profClosing(live)) return;
        ProfRead* r = new ProfRead{ h, 0 };
        r->retry = r->timer = r->handOff = true;
        done = PostMessageW(h, WM_APP_PROFILES, 0, (LPARAM)r) != 0;
        if (!done) delete r;
    });
}

// Timer 22: profili.txt ancora da scrivere
static void profilesRetry() {
    EnterCriticalSection(&g_saveLock);
    bool pending = !g_profOps.empty();
    LeaveCriticalSection(&g_saveLock);
    if (pending) saveDataAsync(L"profili.txt", std::string(), &kProfWrite);
}

// Una modifica da scrivere. L'elenco in memoria è già quello nuovo (tendina, pulsante); il file lo
// prepara profilesMake
static void profilesWrite(ProfOp op) {
    op.hwnd = A.hwnd;
    op.live = WIN_LIVE;
    EnterCriticalSection(&g_saveLock);
    // Dentro il lock: due finestre che salvano insieme entrano in g_profOps nell'ordine delle
    // generazioni, e profilesDone (gen fino a quella scritta) non toglie una modifica non scritta
    op.gen = PF.gen = (uint32_t)InterlockedIncrement(&g_profOpGen);
    g_profOps.push_back(std::move(op));
    LeaveCriticalSection(&g_saveLock);
    saveDataAsync(L"profili.txt", std::string(), &kProfWrite);
}

static int profIndex(const std::wstring& name) {
    for (int i = 0; i < (int)PF.v.size(); i++) if (profSame(PF.v[i].name, name)) return i;
    return -1;
}

// La parte di un profilo di questa finestra com'è ora: il posto ("finestra=", placeText), poi
// anteprima, schede ed eventuali riquadri da tabsSerialize (lo stesso testo di schede.txt)
static std::vector<std::wstring> profileCapture() {
    WINDOWPLACEMENT wp = { sizeof(wp) };
    GetWindowPlacement(A.hwnd, &wp);
    std::vector<std::wstring> out{ L"finestra=" + placeText(wp, false) };
    std::string d = tabsSerialize(); // l'anteprima è di ogni riquadro, nel suo blocco
    for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) out.push_back(fromUtf8(d.substr(i, e - i)));
    return out;
}

// Le altre finestre del processo che fanno parte di un profilo, dall'alto in basso (FindWindowExW le
// dà nell'ordine dello schermo): l'ordine delle parti, salvato e aperto. Non ci sono quelle nascoste,
// cioè chiuse e in attesa della fine di una copia (closeDeferred): una ridotta a icona è visibile;
// né quelle che aspettano ancora le schede da riaprire (WinLive::starting), che avrebbero la cartella
// utente, e le cui schede arriverebbero sopra quelle del profilo
static std::vector<HWND> profOthers() {
    std::vector<HWND> live, out;
    HWND me = A.hwnd;
    winsEach([&](HWND h, const std::shared_ptr<WinLive>& l) {
        if (h != me && !profClosing(l) && !InterlockedCompareExchange(&l->starting, 0, 0)) live.push_back(h);
    });
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, ZF_ID, nullptr)) != nullptr;)
        if (IsWindowVisible(w) && std::find(live.begin(), live.end(), w) != live.end()) out.push_back(w);
    return out;
}

// Un messaggio a un'altra finestra del processo, con il lock delle finestre (winsEach): una che sta
// chiudendo o è già fuori (falso) o lo trova in coda e lo libera workDrain. Senza il lock il
// messaggio potrebbe arrivare dopo workDrain e perdersi, e con lui una parte del profilo
static bool profPostRaw(HWND to, UINT msg, WPARAM wp, LPARAM lp) {
    bool ok = false;
    winsEach([&](HWND h, const std::shared_ptr<WinLive>& l) {
        if (h == to && !profClosing(l)) ok = PostMessageW(h, msg, wp, lp) != 0;
    });
    return ok;
}
// Un dato a un'altra finestra: come workPost, con il lock. Non consegnato si libera con la funzione
// di ZF_WORK, fuori dal lock (quella di WM_APP_PROFGATHER può mandare un altro messaggio)
template <UINT M>
static bool profPost(HWND to, typename WorkMsg<M>::Type* p, WPARAM wp = 0) {
    if (profPostRaw(to, M, wp, (LPARAM)p)) return true;
    WorkMsg<M>::release(wp, (LPARAM)p);
    return false;
}

// Il nome del profilo in uso è cambiato: sul pulsante e con le schede riaperte
static void profileShow(const std::wstring& name) {
    A.profile = name;
    titleHoldRelease(); // un nome nuovo si vede intero, e la barra si ridispone una volta sola
    layout(); // il nome sul pulsante della barra del titolo
    sessionTouch(); // il nome del profilo torna con le schede riaperte
}

// Un salvataggio che raccoglie le parti delle finestre (WM_APP_PROFGATHER, lParam
// std::shared_ptr<ProfGather>*): wParam l'indice della parte da preparare; PROF_GATHERED a chi salva
// quando ci sono tutte; PROF_NAMED a ogni finestra che ha dato la sua, a profilo in coda di
// scrittura: solo allora il nome va sul pulsante, che altrimenti mostrerebbe un profilo che non c'è
// (chi salva chiude prima della fine) o lo perderebbe alla prossima rilettura del file. Una finestra
// che chiude prima di rispondere lascia la sua parte vuota (workDrain); chi salva e chiude
// prima della fine non salva niente
struct ProfGather {
    std::wstring name;
    HWND saver;
    std::vector<std::vector<std::wstring>> parts; // 0 chi salva, poi le altre dall'alto; ognuna scrive la sua
    std::vector<HWND> wins;                       // le finestre delle parti, nello stesso ordine
    volatile LONG left;                           // parti ancora da preparare
    double t0;                                    // la partenza: nel registro il tempo della raccolta
};
static const WPARAM PROF_GATHERED = (WPARAM)-1, PROF_NAMED = (WPARAM)-2;
static bool profGatherIsPart(WPARAM wp) { return wp != PROF_GATHERED && wp != PROF_NAMED; }

static void profGatherPart(const std::shared_ptr<ProfGather>& g);
// Una parte non preparata (la finestra chiude con il messaggio in coda, o è già chiusa): il
// salvataggio va avanti senza
ZF_WORK_FREE(WM_APP_PROFGATHER, std::shared_ptr<ProfGather>, [](WPARAM wp, LPARAM p) {
    auto* g = (std::shared_ptr<ProfGather>*)p;
    if (profGatherIsPart(wp)) profGatherPart(*g);
    delete g;
})
// Una parte pronta (o persa): l'ultima manda a chi salva l'esito. Da qualunque finestra
static void profGatherPart(const std::shared_ptr<ProfGather>& g) {
    if (InterlockedDecrement(&g->left)) return;
    profPost<WM_APP_PROFGATHER>(g->saver, new std::shared_ptr<ProfGather>(g), PROF_GATHERED);
}

// Tutte le parti ci sono: il profilo name, nuovo o aggiornato se il nome c'è già; il nome passa alle
// finestre che hanno dato la loro parte
static void profileSaveDone(const std::shared_ptr<ProfGather>& g) {
    std::vector<std::wstring> lines;
    unsigned n = 0;
    for (const std::vector<std::wstring>& p : g->parts) {
        lines.insert(lines.end(), p.begin(), p.end());
        if (!p.empty()) n++;
    }
    hitchLog("profilo: finestre raccolte", n, nowMs() - g->t0); // una volta per salvataggio
    int i = profIndex(g->name);
    if (i >= 0) PF.v[i].lines = lines;
    else PF.v.push_back(Profile{ g->name, lines });
    profileShow(i >= 0 ? PF.v[i].name : g->name);
    profilesWrite(ProfOp{ false, A.profile, std::move(lines), 0, nullptr });
    for (size_t k = 1; k < g->parts.size(); k++) {
        if (g->parts[k].empty()) continue;
        profPost<WM_APP_PROFGATHER>(g->wins[k], new std::shared_ptr<ProfGather>(g), PROF_NAMED);
    }
    notice(L"Profilo " + A.profile + (i >= 0 ? L" aggiornato" : L" salvato"), true);
}

// Salva tutte le finestre di adesso come profilo name: questa per prima, le altre le preparano i loro
// thread (onProfGather), e scrive quando arriva l'ultima
static void profileSave(const std::wstring& raw) {
    std::wstring name = profName(raw);
    if (name.empty()) return;
    if (!PF.loaded) { // l'elenco non si è letto: salvando si perderebbero gli altri profili
        notice(L"Impossibile salvare il profilo " + name + L": profili.txt non si legge, riprova", false);
        return;
    }
    int i = profIndex(name);
    if (i >= 0) name = PF.v[i].name; // com'è salvato, anche sul pulsante delle altre finestre
    std::vector<HWND> others = profOthers();
    auto g = std::make_shared<ProfGather>();
    g->name = name;
    g->saver = A.hwnd;
    g->t0 = nowMs();
    g->parts.resize(others.size() + 1);
    g->wins.push_back(A.hwnd);
    g->wins.insert(g->wins.end(), others.begin(), others.end());
    g->parts[0] = profileCapture();
    g->left = (LONG)others.size();
    if (others.empty()) { profileSaveDone(g); return; }
    // Chiusa intanto: senza la sua parte (la liberazione di ZF_WORK la conta come persa)
    for (size_t k = 0; k < others.size(); k++)
        profPost<WM_APP_PROFGATHER>(others[k], new std::shared_ptr<ProfGather>(g), k + 1);
}

// WM_APP_PROFGATHER: la parte di questa finestra in un salvataggio di un'altra; a profilo scritto il
// suo nome, che diventa il profilo in uso; o, a chi salva, tutte le parti
static void onProfGather(WPARAM part, std::shared_ptr<ProfGather>* m) {
    std::shared_ptr<ProfGather> g = std::move(*m);
    delete m;
    if (part == PROF_GATHERED) { profileSaveDone(g); return; }
    if (part == PROF_NAMED) { profileShow(g->name); return; }
    if (part < g->parts.size()) g->parts[part] = profileCapture();
    profGatherPart(g);
}

static void profileDelete(int i) {
    if (i < 0 || i >= (int)PF.v.size()) return;
    std::wstring name = PF.v[i].name;
    PF.v.erase(PF.v.begin() + i);
    if (profSame(A.profile, name)) { A.profile.clear(); layout(); sessionTouch(); }
    profilesWrite(ProfOp{ true, name, {}, 0, nullptr });
    notice(L"Profilo " + name + L" eliminato", true);
}

// L'anteprima del profilo e le impostazioni della finestra: aperta, posizione, misure, barra laterale,
// vista delle cartelle. settingsApply legge le righe come quelle di impostazioni.txt; apertura,
// posizione e vista passano poi da previewToggle, previewPlace e previewZoom, che sanno cosa
// liberare e cosa ridisporre (e salvano)
static void profilePreview(const std::vector<std::wstring>& prev) {
    bool open = A.prevOpen, bottom = A.prevBottom, side = A.sidebar.visible;
    int zoom = A.prevZoom;
    settingsApply(prev);
    bool wantOpen = A.prevOpen, wantBottom = A.prevBottom;
    int wantZoom = A.prevZoom;
    A.prevOpen = open;
    A.prevBottom = bottom;
    A.prevZoom = zoom;
    if (A.sidebar.visible != side) { // la lista si sposta: niente hover vecchio
        // Come ▯ (sidebarToggle): sidebarShow toglie l'hover della barra con la sua dissolvenza e salva
        bool wantSide = A.sidebar.visible;
        A.sidebar.visible = side;
        sidebarShow(wantSide);
        A.hover = -1;
        if (A.sidebar.visible && !g_inPane && !g_paneOther) panesFit(); // una finestra stretta si allarga, come in sidebarToggle
    }
    if (wantZoom != zoom) previewZoom(wantZoom);
    if (wantBottom != bottom) previewPlace(wantBottom);
    if (wantOpen != open) previewToggle();
    settingsSave(); // le misure, anche se apertura e posizione non sono cambiate
    layout();
    A.dirty = true;
}

// Una parte del profilo in questa finestra, al posto di quello che ha: posto, anteprima, schede.
// behind: la finestra dove si è scelto il profilo, che resta davanti; nullptr se è questa
static void profileApply(const std::wstring& name, const ProfWin& w, HWND behind) {
    SavedLayout lay;
    if (!layoutParse(w.lines, lay)) return; // una finestra senza schede (scritta a mano) resta com'è
    if (!w.place.empty()) winPlaceSet(w.place, behind);
    A.profile = name;
    panesCollapse(); // i riquadri di prima se ne vanno: resta quello attivo, che prende il posto di quello del profilo
    profilePreview(lay.panes[(size_t)lay.active].prev); // prima delle schede: la cartella si dispone già alla misura giusta
    panesRestore(lay, PR_APPLY); // schede del riquadro che c'è, poi gli altri riquadri
}

// Una parte da applicare in un'altra finestra (WM_APP_PROFAPPLY, lParam ProfApply*); opener resta davanti
struct ProfApply { std::wstring name; ProfWin w; HWND opener; };
ZF_WORK(WM_APP_PROFAPPLY, ProfApply)
static void onProfApply(ProfApply* a) {
    profileApply(a->name, a->w, a->opener);
    delete a;
}

// Le finestre del profilo, in una finestra nuova al posto della prima: le altre la seguono dopo le
// loro righe "finestra=", e si aprono a catena, ognuna dopo il primo frame della precedente e sotto
// di lei (onStartTabs, restartOpenRest)
static void profileOpenNew(const std::wstring& name, const std::vector<ProfWin>& w) {
    winOpenPlaced(w[0].place, profStartLines(name, w), nullptr);
}

// Le finestre del profilo: "in una finestra nuova" tutte nuove, accanto a quelle aperte; "al posto
// delle schede" questa prende la prima parte, le altre finestre dall'alto le parti dopo, quelle che
// mancano si aprono e quelle in più si chiudono. Le righe sono quelle in memoria, anche di un
// salvataggio non ancora scritto in profili.txt
static void profileOpen(int i) {
    if (i < 0 || i >= (int)PF.v.size()) return;
    const std::wstring name = PF.v[i].name;
    std::vector<ProfWin> w = profWins(PF.v[i].lines);
    if (w.empty()) return;
    if (A.profileNewWindow) { profileOpenNew(name, w); return; }
    // Ognuna sotto la precedente: le altre sono già in quest'ordine (profOthers), le nuove le apre
    // una dopo l'altra la prima di loro, sotto l'ultima già aperta (restartOpenRest)
    std::vector<HWND> others = profOthers();
    std::vector<ProfWin> missing;
    HWND last = A.hwnd;
    for (size_t k = 1; k < w.size(); k++) {
        if (k - 1 < others.size()) {
            if (profPost<WM_APP_PROFAPPLY>(others[k - 1], new ProfApply{ name, w[k], last })) { last = others[k - 1]; continue; }
            // chiusa intanto: al suo posto una nuova
        }
        missing.push_back(w[k]);
    }
    for (size_t k = w.size() - 1; k < others.size(); k++) profPostRaw(others[k], WM_CLOSE, 0, 0);
    profileApply(name, w[0], nullptr);
    if (!missing.empty()) winOpenPlaced(missing[0].place, profStartLines(name, missing), last);
}

// --- tendina dei profili (barra del titolo) ----------------------------------------------------
// Un menu (MENU_PROFILE): i profili, con la spunta su quello in uso, e in fondo "Crea profilo…".
// Sulla voce attiva, al posto della scorciatoia, due glifi: salva (il profilo prende le finestre di
// adesso) ed elimina, con la conferma sul posto del motore, come il cestino dei preferiti ("Elimina?"
// in C_ERR, poi il secondo clic; confirm*, CONFIRM_PROFILE). "Crea profilo…" diventa una casella per il nome nella tendina
// stessa: Invio salva, Esc torna alla voce. Niente finestre di dialogo (principio 6).
enum { PG_NONE, PG_SAVE, PG_DEL };
// L'ultimo tasto premuto è una ripetizione automatica (bit 30 di lParam di WM_KEYDOWN e WM_SYSKEYDOWN;
// lo scrive input.cpp): un tasto tenuto premuto non conta per la conferma sul posto (confirmKey in
// onKey e qui), e Canc tenuto non deve confermare l'eliminazione, né poi andare alla lista come
// "Sposta nel Cestino"
static thread_local bool g_keyRepeat = false;
// Canc premuto nella tendina, o con "Togli?" acceso (onKey), e non ancora rilasciato: le sue
// ripetizioni, anche a tendina chiusa o a domanda tolta, non vanno alla lista (input.cpp, WM_KEYDOWN)
static thread_local bool g_delHeld = false;
struct ProfileMenu {
    int glyph = PG_NONE; // glifo sotto il mouse, sulla voce attiva
    HoverFade glyphFade; // il suo fondo in dissolvenza (DESIGN §5): voce i, glifo g → i * 4 + g
    bool naming = false; // "Crea profilo…" è la casella del nome
    TextField field;
};
static thread_local ProfileMenu* t_pm = nullptr; // della finestra (base.h, ZF_WIN; winStateNew)
#define PM ZF_WIN(t_pm, "PM")

static bool profNaming() { return A.menu.open && A.menu.kind == MENU_PROFILE && PM.naming; }

// La voce con l'eliminazione da confermare (la conferma del motore), o -1
static int profArmed() {
    int i = UI.confirm.id - CONFIRM_PROFILE;
    return i >= 0 && i < (int)PF.v.size() ? i : -1;
}

// L'id della conferma della voce i della tendina, o -1 se non è un profilo ("Crea profilo…", fuori)
static int profConfirmId(int i) {
    return i >= 0 && i < (int)PF.v.size() && i < (int)A.menu.items.size() && A.menu.items[i].id == M_PROFILE ? CONFIRM_PROFILE + i : -1;
}

// La conferma di un profilo vive nella tendina: chiusa la tendina da fuori (un clic altrove, la
// finestra che perde il fuoco) si toglie, prima che il tasto dopo la trovi accesa (onKey)
static void profConfirmDrop() {
    if (UI.confirm.id >= CONFIRM_PROFILE && !(A.menu.open && A.menu.kind == MENU_PROFILE)) confirmCancel();
}

// Glifi di una voce: elimina in fondo a destra, salva prima; quadrati alti una riga
static void profGlyphs(float& saveX, float& delX, float& gw) {
    const PopupMenu& m = A.menu;
    gw = m.ih;
    delX = m.x + m.w - floorf(m.pad * 0.5f) - gw;
    saveX = delX - gw;
}
static const wchar_t kProfArmed[] = L"Elimina?";

static void profMenuBuild(double t0, bool fromKeyboard) {
    PopupMenu& m = A.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    m.kind = MENU_PROFILE;
    m.target = -1;
    for (const Profile& p : PF.v) {
        m.labels.push_back(p.name); // deque: l'indirizzo dell'etichetta resta
        menuAdd(m.labels.back().c_str(), M_PROFILE, true, L"");
        if (profSame(p.name, A.profile)) m.items.back().icon = 3;
    }
    // Senza separatore: con molti profili il menu scorre voce per voce, alto un numero intero di voci (menuPlace)
    menuAdd(L"Crea profilo\x2026", M_PROFILE_NEW, true, L"");
    float x, y, w, h;
    chromeRect(CH_PROFILE, x, y, w, h);
    if (fromKeyboard) m.hot = -1; // la prima voce attiva (menuPlace)
    menuPlace(x, y + h, fromKeyboard, t0);
    // Lo spazio dei glifi, e quello della casella del nome; sempre dentro la finestra
    float edge = px(ui::GAP_XS);
    m.w = floorf(std::min((float)G.w - px(ui::GAP_S), std::max(px(ui::PROFILE_MENU_W), m.w + m.ih * 2 + px(ui::GAP_M))));
    if (m.x + m.w > G.w - edge) m.x = floorf(std::max(edge, G.w - edge - m.w));
}

// Dal pulsante o da Ctrl+Shift+P (fromKeyboard: la prima voce già attiva)
static void profMenuOpen(bool fromKeyboard) {
    double t0 = nowMs();
    PM = ProfileMenu();
    profConfirmDrop(); // una conferma rimasta da una tendina chiusa da fuori, senza un tasto dopo
    profilesRefresh(); // se un'altra finestra li ha cambiati, la tendina si rifà all'arrivo
    profMenuBuild(t0, fromKeyboard);
}

// I profili riletti sono cambiati con la tendina aperta: le voci nuove, senza rifare la dissolvenza
static void profMenuRebuild() {
    if (!A.menu.open || A.menu.kind != MENU_PROFILE) return;
    PopupMenu& m = A.menu;
    double opened = m.openedAt;
    HoverFade fade = m.fade; // la voce attiva non rientra in dissolvenza (hoverFadeMoved, sotto)
    bool onNew = m.hot >= 0 && m.hot < (int)m.items.size() && m.items[m.hot].id == M_PROFILE_NEW;
    int hot = m.hot, first = m.first;
    bool pressed = m.pressed; // un clic già premuto vale al rilascio
    if (UI.confirm.id >= CONFIRM_PROFILE) confirmCancel(); // le voci cambiano: l'indice armato non è più quello
    PM.glyph = PG_NONE;
    PM.glyphFade = HoverFade(); // le voci cambiano posto: il fondo di un glifo non resta su un'altra
    profMenuBuild(nowMs(), false); // menuPlace rimette in cima un menu che scorre
    m.openedAt = opened;
    m.fade = fade;
    m.pressed = pressed;
    m.hot = onNew ? (int)m.items.size() - 1 : hot < (int)PF.v.size() ? hot : -1;
    hoverFadeMoved(m.fade, m.hot);
    m.first = std::max(0, std::min(first, (int)m.items.size() - m.visible));
    menuEnsureVisible();
}

static void profMenuMove(int x, int y) {
    PopupMenu& m = A.menu;
    int h = menuHit(x, y), g = PG_NONE;
    if (h >= 0 && m.items[h].id == M_PROFILE) {
        float saveX, delX, gw;
        profGlyphs(saveX, delX, gw);
        // Con la conferma, "Elimina?" sta al posto di salva e si clicca come il cestino
        // (anche lo spazio tra la domanda e il glifo)
        bool armed = profArmed() == h;
        float delL = armed ? delX - px(ui::GAP_XS) - (float)textWidth(kProfArmed, (int)wcslen(kProfArmed)) : delX;
        if (x >= delL && x < delX + gw) g = PG_DEL;
        else if (!armed && x >= saveX && x < saveX + gw) g = PG_SAVE;
    }
    confirmHover(profConfirmId(h)); // uscendo dalla voce la conferma si annulla
    if (h != m.hot || g != PM.glyph) { m.hot = h; PM.glyph = g; A.dirty = true; }
}

// Una voce scelta (clic o Invio): un profilo si apre, si salva o si elimina secondo il glifo sotto
// il mouse; "Crea profilo…" diventa la casella del nome
static void profMenuExec(int i) {
    PopupMenu& m = A.menu;
    int id = m.items[i].id;
    // Il secondo clic di un doppio clic (il primo non ha chiuso il menu: ha armato il cestino) non
    // apre, salva né elimina, anche se scivola fuori dal glifo o sulla voce accanto; né apre la
    // casella del nome, se la voce accanto è "Crea profilo…"
    if (A.menu.pressedDbl && !g_menuByKey) return;
    if (id == M_PROFILE_NEW) {
        if (!PM.naming) { PM.naming = true; PM.field.set(L"", 0, 0); }
        m.hot = i;
        A.dirty = true;
        return;
    }
    PM.naming = false;
    if (id != M_PROFILE || i >= (int)PF.v.size()) return;
    int g = g_menuByKey ? PG_NONE : PM.glyph;
    // Un clic nuovo, anche in fretta ma fuori dal rettangolo del doppio clic (WM_LBUTTONDOWN),
    // conferma: il secondo clic di un doppio clic si è già fermato sopra. Il clic della tendina vale
    // al rilascio: confirmPress qui, non alla pressione
    if (confirmPress(profConfirmId(i), g == PG_DEL, false)) {
        menuClose();
        profileDelete(i);
        return;
    }
    if (g == PG_DEL) { confirmSet(profConfirmId(i)); return; }
    std::wstring name = PF.v[i].name;
    menuClose();
    if (g == PG_SAVE) profileSave(name);
    else profileOpen(i);
}

// true se il tasto è della tendina e non va a menuKey
static bool profMenuKey(WPARAM vk) {
    PopupMenu& m = A.menu;
    if (PM.naming) {
        if (vk == VK_RETURN) {
            std::wstring name = profName(PM.field.text);
            if (name.empty()) return true; // senza nome niente profilo: la casella resta
            PM.naming = false;
            menuClose();
            profileSave(name);
            return true;
        }
        if (vk == VK_ESCAPE) { PM.naming = false; A.dirty = true; return true; } // torna la voce, il menu resta
        if (vk == VK_UP || vk == VK_DOWN) { PM.naming = false; return false; }  // si torna alle voci
        PM.field.key(A.hwnd, vk, GetKeyState(VK_CONTROL) < 0, GetKeyState(VK_SHIFT) < 0);
        A.dirty = true;
        return true; // anche i tasti che la casella non usa: non chiudono il menu mentre si scrive
    }
    PM.glyph = PG_NONE; // da tastiera Invio apre, non salva né elimina
    // Canc è il tasto che chiede e conferma: lo guarda [z]f, prima di confirmKey
    if (vk == VK_DELETE && g_keyRepeat) return true; // la conferma vuole una pressione nuova
    if (vk == VK_DELETE) g_delHeld = true;
    if (int id = profConfirmId(m.hot); vk == VK_DELETE && id >= 0) {
        if (!confirmIs(id)) { confirmSet(id); return true; }
        int i = m.hot;
        confirmCancel();
        menuClose();
        profileDelete(i);
        return true;
    }
    // Invio e Spazio con la conferma accesa la tolgono e basta: aprirebbero il profilo, cioè
    // sostituirebbero le schede, a chi voleva confermare (scelta di Zyruel: si elimina con Canc)
    if ((vk == VK_RETURN || vk == VK_SPACE) && confirmCancel()) return true;
    // Esc l'ha già tolta onKey (un livello alla volta); ogni altro tasto la toglie e prosegue
    return confirmKey((UINT)vk, g_keyRepeat ? 1 << 30 : 0);
}

static void profMenuChar(wchar_t c) {
    if (!profNaming()) return;
    PM.field.insert(std::wstring(1, c));
    A.dirty = true;
}

// Una volta per frame, prima delle voci (drawMenu)
static void profMenuFade(double dt) {
    int hot = A.menu.hot;
    hoverFadeUpdate(PM.glyphFade, PM.glyph != PG_NONE && hot >= 0 ? hot * 4 + PM.glyph : -1, dt);
}

// Disegno di una voce (drawMenu): la casella al posto di "Crea profilo…" (-1: la riga è fatta);
// sulla voce attiva i glifi. Restituisce dove finisce l'etichetta
static float profMenuItem(int i, float y, float k, float textEnd) {
    const PopupMenu& m = A.menu;
    if (m.items[i].id == M_PROFILE_NEW) {
        if (!PM.naming) return textEnd;
        float in = floorf(m.pad * 0.5f);
        drawField(PM.field, m.x + in, y, m.w - in * 2, m.ih, A.scale, L"Nome del profilo", k);
        return -1;
    }
    if (i != m.hot) return textEnd;
    float saveX, delX, gw;
    profGlyphs(saveX, delX, gw);
    k *= hoverAlpha(m.fade, i); // i glifi entrano con la voce
    auto glyph = [&](float gx, uint32_t cp, int g, uint32_t col) {
        float ga = hoverAlpha(PM.glyphFade, i * 4 + g);
        if (ga > 0) drawChromeBg(gx, y, gw, m.ih, C_HOVER_STRONG, k * ga);
        drawUiIcon(gx, y, gw, m.ih, cp, fadeA(col, k));
    };
    bool armed = profArmed() == i;
    glyph(delX, IC_DELETE, PG_DEL, armed ? C_ERR : PM.glyph == PG_DEL ? C_TEXT : C_DIM_SEL);
    if (armed) return std::min(textEnd, confirmDraw(delX - px(ui::GAP_XS), y + floorf((m.ih - F.lineH) * 0.5f), kProfArmed, k));
    glyph(saveX, IC_SAVE, PG_SAVE, PM.glyph == PG_SAVE ? C_TEXT : C_DIM_SEL);
    return std::min(textEnd, saveX - px(ui::GAP_M));
}
