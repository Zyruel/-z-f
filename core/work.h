// work.h — il lavoro sui thread: avvio, consegna alla finestra, liberazione alla chiusura,
// generazioni. Solo Win32 e <memory>: niente stato dell'interfaccia (UI) né tipi dell'app; di una
// finestra solo WinLive, la parte che leggono i thread.
//
// Lo schema di una trentina di punti: una richiesta con la finestra, un thread, il risultato nel
// lParam di un messaggio, liberato dal thread se la finestra non c'è più e alla chiusura se è
// ancora in coda. Il tipo del dato e come si libera stanno in una riga accanto alla struttura
// (ZF_WORK); workPost con un altro tipo non compila, e la chiusura non ha un case da tenere allineato.
//
//   ZF_WORK(WM_APP_CRUMB, CrumbRes)                 // il tipo del messaggio e come si libera
//   static void crumbRun(std::unique_ptr<CrumbReq> r) {
//       ...
//       workPost<WM_APP_CRUMB>(r->hwnd, res);       // un tipo diverso non compila
//   }
//   std::unique_ptr<CrumbReq> r(new CrumbReq{ ... });
//   if (!workStart<crumbRun>(r)) { ... }            // non partito: r è ancora di chi chiama
//
// Perché così: workStart e workPost sono template per tipo, quindi la stessa new, lo stesso
// CreateThread e lo stesso PostMessage di prima, senza funzioni virtuali né puntatori a funzione
// chiamati sul thread; la tabella delle liberazioni si legge solo alla chiusura di una finestra.
// Una classe base virtuale per i risultati metterebbe un puntatore in più in ognuno e una chiamata
// indiretta a ogni delete. Chi decide se un risultato è superato resta il gestore del modulo (le
// condizioni sono diverse: menu ancora aperto, riquadro, stessa cartella).

// I messaggi della tabella: da WM_APP a WM_APP + WORK_MSGS - 1
static const UINT WORK_MSGS = 64;
// workDrain e la finestra del menu del launcher arrivano fino a WM_APP_LAST (base.h): la tabella
// e quel limite vanno cambiati insieme
static_assert(WM_APP_LAST == WM_APP + WORK_MSGS - 1, "WM_APP_LAST e WORK_MSGS non coincidono");

// Il dato che un messaggio porta nel lParam: solo ZF_WORK lo dichiara, quindi workPost di un
// messaggio senza ZF_WORK non compila (e il dato non può restare senza chi lo libera alla chiusura)
template <UINT M> struct WorkMsg;

// Come si libera il dato di ogni messaggio (wParam, lParam), per workDrain. Riempita all'avvio dalle
// variabili di ZF_WORK, una per messaggio; vuota: il messaggio porta numeri
static void (*g_workFree[WORK_MSGS])(WPARAM, LPARAM) = {};
struct WorkReg {
    WorkReg(UINT m, void (*f)(WPARAM, LPARAM)) { g_workFree[m - WM_APP] = f; }
};

// ZF_WORK(messaggio, tipo): il dato è un "new tipo", liberato con delete.
// ZF_WORK_FREE(messaggio, tipo, funzione(WPARAM, LPARAM)): una liberazione diversa (un riferimento
// da rendere, malloc, un passo da fare anche quando il messaggio non arriva). La stessa funzione
// libera il dato quando workPost non riesce a consegnarlo, quindi i due casi non si separano: con
// workPost gira sul thread di lavoro, e non può toccare la finestra (WM_APP_PROFILES, che lo fa
// solo per i messaggi col timer, li manda dal thread UI con PostMessage).
// Una riga a livello del file, dopo la struttura e prima del primo workPost di quel messaggio
#define ZF_WORK(M, T) ZF_WORK_DEF(g_workReg_##M, M, T, [](WPARAM, LPARAM p) { delete (T*)p; })
#define ZF_WORK_FREE(M, T, ...) ZF_WORK_DEF(g_workReg_##M, M, T, __VA_ARGS__)
#define ZF_WORK_DEF(reg, M, T, ...)                                                                  \
    static_assert((M) >= WM_APP && (M) < WM_APP + WORK_MSGS, "messaggio fuori dalla tabella");     \
    template <> struct WorkMsg<M> {                                                                  \
        using Type = T;                                                                              \
        static void release(WPARAM wp, LPARAM lp) { (__VA_ARGS__)(wp, lp); }                         \
    };                                                                                               \
    [[maybe_unused]] static WorkReg reg(M, &WorkMsg<M>::release);

// La finestra chiude (WM_DESTROY): DestroyWindow toglie dalla coda i messaggi rimasti per lei, e i
// dati che portano resterebbero in memoria per sempre (con più finestre in un processo, a ogni
// finestra chiusa). Si prendono prima e si liberano senza eseguirli. Un thread che consegna dopo
// questo momento trova la finestra già distrutta e libera da sé (workPost), tranne nell'istante tra
// qui e la distruzione
static void workDrain(HWND hwnd, UINT first, UINT last) {
    MSG m;
    while (PeekMessageW(&m, hwnd, first, last, PM_REMOVE | PM_NOYIELD)) {
        UINT i = m.message - WM_APP; // sotto WM_APP diventa grande: fuori dalla tabella
        if (m.lParam && i < WORK_MSGS && g_workFree[i]) g_workFree[i](m.wParam, m.lParam);
    }
}

// Consegna p alla finestra h col messaggio M. Finestra già chiusa: p si libera qui, come in
// workDrain. false se non consegnato
template <UINT M>
static bool workPost(HWND h, typename WorkMsg<M>::Type* p, WPARAM wp = 0) {
    if (PostMessageW(h, M, wp, (LPARAM)p)) return true;
    WorkMsg<M>::release(wp, (LPARAM)p);
    return false;
}

template <auto Run, class R>
static DWORD WINAPI workThread(void* p) {
    Run(std::unique_ptr<R>((R*)p));
    return 0;
}

// Esegue Run(r) su un thread nuovo. La richiesta è di chi chiama finché il thread non parte: se non
// parte torna false, r resta intatta (chi chiama la usa ancora o la lascia liberare) e GetLastError
// è quello di CreateThread. Run la riceve e la consegna con workPost, o la lascia liberare
template <auto Run, class R>
static bool workStart(std::unique_ptr<R>& r) {
    HANDLE h = CreateThread(nullptr, 0, workThread<Run, R>, r.get(), 0, nullptr);
    if (!h) return false;
    r.release();
    CloseHandle(h);
    return true;
}

// --- lavoro periodico ----------------------------------------------------------------------------
// Un thread che fa Run(ctx) a giri: il primo subito, il secondo dopo second ms, poi ogni period ms
// (in [z]t la lettura dei processi: la seconda presto, perché la CPU è la differenza tra due letture,
// poi una al secondo). Run consegna con workPost, come un lavoro qualsiasi (un giro senza dati, solo
// un messaggio: PostMessage). Il contesto C è solo del thread (in [z]t la lettura di prima, per le
// differenze): la finestra non lo legge mai.
// La finestra lo mette in pausa (ridotta a icona non si legge niente) e lo riprende: la ripresa fa un
// giro subito e il secondo dopo second ms, come all'inizio. Alla chiusura lo ferma; il thread non si
// aspetta: finisce il giro in corso, e il suo workPost a una finestra chiusa libera il risultato.
// Un evento e non un timer della finestra: il giro non passa dal thread dell'interfaccia, che non
// aspetta niente (CLAUDE.md, principio 3)
struct WorkEvery {
    HANDLE wake = nullptr;      // un giro subito: ripresa, chiusura
    volatile LONG second = 0, period = 0;
    volatile LONG paused = 0, restart = 0, stop = 0;
    ~WorkEvery() { if (wake) CloseHandle(wake); }
};
template <class C> struct WorkEveryArg { std::shared_ptr<WorkEvery> w; std::unique_ptr<C> ctx; };
static inline void workEveryStop(WorkEvery& w); // più sotto: workEveryStart ferma il lavoro di prima

template <auto Run, class C>
static void workEveryRun(std::unique_ptr<WorkEveryArg<C>> a) {
    WorkEvery& w = *a->w;
    for (bool first = true, run = true; !InterlockedCompareExchange(&w.stop, 0, 0);) {
        if (run) Run(*a->ctx);
        DWORD ms = InterlockedCompareExchange(&w.paused, 0, 0) ? INFINITE
                 : (DWORD)InterlockedCompareExchange(first ? &w.second : &w.period, 0, 0);
        first = false;
        WaitForSingleObject(w.wake, ms);
        run = !InterlockedCompareExchange(&w.paused, 0, 0); // messo in pausa durante l'attesa: niente giro
        if (InterlockedExchange(&w.restart, 0)) first = true; // ripreso dalla pausa: il secondo giro presto
    }
}

// Parte il thread; ctx passa al thread solo se parte (altrimenti resta a chi chiama, w resta vuoto, e
// false con GetLastError di CreateEventW o di CreateThread). L'errore si prende subito e si rimette
// dopo aver liberato l'argomento: liberare memoria di solito non lo cambia, ma Windows non lo
// garantisce. Chi chiama lo legge prima dei suoi distruttori, per la stessa ragione.
// Un lavoro di prima su w si ferma, ma non si aspetta: il suo ultimo giro può consegnare dopo il primo
// del nuovo. Chi riparte un lavoro che consegna dati mette una workGen nel contesto e scarta i vecchi
template <auto Run, class C>
static bool workEveryStart(std::shared_ptr<WorkEvery>& w, std::unique_ptr<C>& ctx, DWORD second, DWORD period) {
    if (w) workEveryStop(*w); // un lavoro di prima su w: senza, il suo thread girerebbe per sempre
    w = std::make_shared<WorkEvery>();
    w->wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!w->wake) {
        DWORD err = GetLastError();
        w.reset();
        SetLastError(err);
        return false;
    }
    w->second = (LONG)second;
    w->period = (LONG)period;
    std::unique_ptr<WorkEveryArg<C>> a(new WorkEveryArg<C>{ w, std::move(ctx) });
    if (workStart<workEveryRun<Run, C>>(a)) return true;
    DWORD err = GetLastError();
    ctx = std::move(a->ctx);
    a.reset();
    w.reset();
    SetLastError(err);
    return false;
}
// In pausa (pause) o di nuovo al lavoro, con un giro subito; niente se non cambia. inline: un'app
// che non ha lavori periodici (in [z]f) non le usa, e zig non avvisa per le inline
static inline void workEveryPause(WorkEvery& w, bool pause) {
    if (InterlockedExchange(&w.paused, pause ? 1 : 0) == (pause ? 1 : 0) || pause) return;
    InterlockedExchange(&w.restart, 1);
    SetEvent(w.wake);
}
static inline void workEveryStop(WorkEvery& w) {
    InterlockedExchange(&w.stop, 1);
    SetEvent(w.wake);
}

// Una generazione nuova, unica nel processo (quindi anche nella finestra, tra i riquadri): il valore
// di "l'ultima richiesta" di un modulo, che il gestore confronta con quello del risultato
static inline uint64_t workGen() {
    static volatile LONG64 last = 0;
    return (uint64_t)InterlockedIncrement64(&last);
}

// Un messaggio senza dati per lotto (le code del processo: i risultati stanno nella coda): parte solo
// se *posted era 0, e il gestore lo rimette a 0 quando prende il lotto. Non consegnato: di nuovo 0
static inline void workPostOnce(volatile LONG* posted, HWND h, UINT msg) {
    if (InterlockedExchange(posted, 1) == 0 && !PostMessageW(h, msg, 0, 0)) InterlockedExchange(posted, 0);
}

// Il lavoro gen è superato: la generazione più recente di chi l'ha chiesto (latest, condivisa col
// thread) non è più la sua. Il thread lo guarda per smettere prima
static inline bool workGone(volatile LONG64* latest, uint64_t gen) {
    return (uint64_t)InterlockedCompareExchange64(latest, 0, 0) != gen;
}

// La parte dello stato di una finestra che leggono i thread di lavoro: i "lavoro in corso" che il
// thread azzera alla fine (le generazioni con cui una richiesta capisce di essere superata sono di chi
// l'ha chiesta; in [z]f Preview::latest, ThClient::latest, WatchCheck). Una richiesta ne tiene una
// copia del shared_ptr (WIN_LIVE): una finestra chiusa lascia vivere la struttura finché l'ultimo
// thread che la legge non ha finito, invece di fargli leggere memoria liberata. Il resto dello stato
// della finestra i thread non lo vedono mai. Le generazioni confrontate con un "ultimo" del processo
// (appunti; in [z]f menu della shell, estrazioni da uno zip) non stanno qui: una tastiera e un mouse
// soli, l'ultima richiesta di qualsiasi finestra supera le altre.
// Prima di questo file l'app definisce WinLiveExtra: i campi suoi (vuota se non ne ha)
struct WinLive : WinLiveExtra {
    // Finestra chiusa: i risultati di icone (e in [z]f miniature) finiti dopo non entrano più nelle
    // code del processo. Si scrive e si legge con il lock della coda (iconsWindowClosed)
    volatile LONG closed = 0;
    volatile LONG iconPosted = 0; // WM_APP_ICON già in coda: un messaggio per lotto (icons.cpp)
};
static thread_local std::shared_ptr<WinLive>* t_live = nullptr;
#define WIN_LIVE ZF_WIN(t_live, "WIN_LIVE") // il shared_ptr della finestra, da copiare nella richiesta
