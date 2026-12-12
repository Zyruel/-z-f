// Lo stato dell'interfaccia di una finestra: quello che serve a ogni app della suite (finestra, scala,
// tema, frame, animazioni, GPU, tempi del frame e F12, avvio, impostazioni condivise, aggiornamento,
// misure comuni del layout, menu). Il motore lo legge con UI; l'App di ogni app lo eredita, quindi il
// codice dell'app scrive questi campi con il nome del suo stato, come prima: è lo stesso oggetto
// (docs/z-f/ARCHITETTURA.md, "Struttura del codice").
// Prima di questo file l'app definisce MenuExtra: i campi suoi del menu (vuota se non ne ha).

// Evidenziazione al passaggio del mouse che sfuma: entra la voce nuova, esce la precedente
struct HoverFade { int cur = -1, prev = -1; float a = 0, pa = 0; };

// Menu contestuale nostro: disegnato come il resto dell'interfaccia, si apre in un frame
// id 0 = separatore. icon: 0 nessuna, 1 cartella, 2 unità (path in PopupMenu::paths), 3 segno di
// spunta (la scelta attuale). dim: elemento nascosto. keep: voce a spunta, il clic la cambia e il
// menu resta aperto (si sceglie più di un valore: il filtro di una colonna)
struct MenuItem { const wchar_t* label; const wchar_t* keys; int id; bool enabled; int icon = 0; bool dim = false; bool keep = false; };

// I campi dell'app (MenuExtra) sono una base: l'app li scrive menu.side, come se fossero qui
struct PopupMenu : MenuExtra {
    bool open = false, background = false, pressed = false;
    // La pressione è il secondo clic di un doppio clic (WM_LBUTTONDBLCLK): la conferma sul posto
    // dei profili non la prende per il secondo clic, come il cestino dei preferiti
    bool pressedDbl = false;
    float x = 0, y = 0, w = 0, h = 0, ih = 0, sepH = 0, pad = 0, vpad = 0;
    int hot = -1;
    HoverFade fade;      // la voce attiva entra in dissolvenza (DESIGN §5); da capo a ogni apertura
    POINT screenPt = {}; // per "Altre opzioni…"
    int kind = 0;        // il tipo di menu, dell'app (in [z]f MENU_LIST, MENU_SIDE, MENU_TAB…)
    double openedAt = 0; // per la dissolvenza d'apertura
    int target = -1;     // l'elemento a cui si riferisce (in [z]f: voce della barra laterale o scheda)
    std::vector<MenuItem> items;
    // Menu con voci dinamiche (sottocartelle): le etichette vivono qui (deque: indirizzi stabili)
    std::deque<std::wstring> labels;
    std::vector<std::wstring> paths; // percorso di ogni voce, stesso indice di items
    // Menu del filtro di una colonna (tableMenuFilter): il valore di ogni voce, stesso indice di items
    // (la prima è "Tutti"). TableValue è di core/table.h, prima di questo file
    std::vector<TableValue> vals;
    // Scorrimento, se le voci non stanno nella finestra: prima voce e quante se ne vedono; per la
    // barra (menuScrollPx), altezza di tutte le voci e della parte visibile all'ultima posizione,
    // calcolate da menuPlace
    int first = 0, visible = 0;
    float allH = 0, lastPageH = 0;
    float iconW = 0;
};

// La conferma sul posto (docs/core/DESIGN.md §7, "Conferma sul posto"): al posto di una finestra di
// dialogo, il primo gesto cambia l'elemento (id) in una domanda in C_ERR, il secondo la conferma. Una
// sola per finestra: armarne un'altra toglie la prima. id lo sceglie l'app (l'indice di una voce o di una
// riga), -1 nessuna; le funzioni sono in core/draw.cpp (confirm*)
struct Confirm { int id = -1; };

// La barra laterale (docs/core/DESIGN.md §7, "Barra laterale"; le funzioni sidebar* in
// core/sidebar.cpp): aperta e larghezza scelta sono della finestra, in impostazioni.txt; il resto si
// rifà a ogni layout (sidebarLayout). Il contenuto è dell'app, che sceglie anche gli indici di hover:
// le voci da 0 (hanno il fondo in dissolvenza), i titoli e le frecce con numeri negativi
struct Sidebar {
    bool visible = true;        // barra_laterale
    float width = ui::SIDE_W;   // larghezza scelta, px a scala 100% (barra_laterale_larghezza)
    float w = 0;                // larghezza mostrata, il bordo compreso (l'ultima colonna); 0: nascosta
    float top = 0, bottom = 0;  // dall'alto della barra al fondo
    float itemH = 0, maxW = 0;  // altezza di una voce; larghezza massima adesso (sidebarMaxW)
    float scroll = 0;           // scorrimento del contenuto (px)
    int hover = -1;             // elemento sotto il mouse, con gli indici dell'app
    HoverFade fade;             // il fondo della voce sotto il mouse entra in dissolvenza (DESIGN §5)
};

// Base dell'App di ogni app. Ogni campo ha il suo valore iniziale: il motore non dipende da come
// l'app crea il suo stato (le misure del layout servono già a un WM_NCHITTEST prima del primo layout)
struct UiState {
    // Finestra
    HWND hwnd = nullptr;      // finestra principale (riceve tutto l'input)
    HWND viewWnd = nullptr;   // finestra figlia su cui disegna la swapchain corrente
    HINSTANCE inst = nullptr;
    bool menuWin = false;     // la finestra è solo un menu (in [z]f quello del launcher): disegna solo il menu, niente lista né barre

    // Scala e tema
    float scale = 1.0f;
    int theme = THEME_SYSTEM;         // tema scelto (tema=sistema|scuro|chiaro); quello in uso è g_themeLight (theme.h)
    // F12: themeApply (UI, lettura del registro compresa) prima della finestra e l'ultima volta dopo; se ha cambiato tema
    double themeStartMs = -1, themeMs = -1;
    bool themeChanged = false;
    int themeLight = -1;              // tema della cornice e del fondo di questa finestra (themeApply); -1 prima della finestra

    // Frame
    bool dirty = true;
    // Animazioni: brevi (≈ 60–150 ms) e solo con uno scopo. Disattivabili (animazioni=0).
    bool animations = true;
    bool animActive = false;          // qualcosa si sta ancora muovendo: serve un altro frame
    bool prevAnimating = false;       // il frame di prima animava: il prossimo avanza del tempo trascorso (render)
    double lastFrame = 0;
    bool firstFrameDone = false;
    bool trackingMouse = false;
    bool inSizeMove = false;  // la finestra si sta spostando o ridimensionando
    double lastInputAt = 0;

    // GPU
    bool switched = false;    // ibrido: già passati alla GPU?
    bool gpuLost = false;     // device perso (driver reimpostato): non si disegna finché non c'è il nuovo
    int gpuRegainTries = 0;   // tentativi falliti di tornare alla GPU da un WARP suo (GPU_REGAIN_TRIES)
    bool warpPending = false; // il WARP suo si sta creando su un thread (WM_APP_WARP)
    bool ownWarp = false;    // dopo una perdita (la swapchain non si crea sul device nuovo) o all'avvio (il device del processo non va per questa finestra): la finestra ha un WARP suo e un timer riprova la GPU
    bool firstGpuPresent = false; // il prossimo Present è il primo su una swapchain nuova della GPU (log)
    int gpuRecoveries = 0;    // device ricreati dopo una perdita (F12)
    double gpuReadyAt = 0;
    double warpDevMs = 0, warpSwapMs = 0, switchAt = 0, switchCost = 0;

    // Tempi del frame e F12
    double frameMs = 0;
    double execMs = 0, presentMs = 0, execMax = 0; // misurati solo con F12 aperto
    double gpuMs = 0, gpuMax = 0, prepMax = 0, presentMax = 0;
    double ctxWaitMs = 0, ctxWaitMax = 0; // attesa del contesto D3D, preso da un'altra finestra (render)
#ifdef ZF_DEV
    std::vector<float> devFrames, devWaits; // frame e attese del contesto, riassunti alla chiusura (devFrameStats)
#endif
    double slowMsgMs = 0, waitMax = 0; UINT slowMsg = 0; int slowMsgCount = 0;
    bool showStats = false;       // F12
    double statsOpenedAt = 0;     // per la dissolvenza d'apertura del pannello F12
    float statsX = 0, statsY = 0, statsW = 0, statsH = 0; // pannello F12 all'ultimo frame (drawStats in core/stats.cpp; statsW 0: chiuso)

    // Avvio: istanti misurati dalla creazione del processo (ms)
    double startupMs = 0;
    double stMain = 0, stWindow = 0, stGfx = 0, stFont = 0, stWait = 0, stFirst = 0;
    double stActivate = -1;      // attivazione dopo il primo frame (primo fuoco: Windows avvia il Text Input Framework)
    bool activateLater = false;  // la finestra è comparsa senza attivarsi: si attiva dopo il primo frame (winShowFirst, loopStep), poi torna false
    double iconMs = -1;          // ultima icona della finestra caricata (winIconSet: dopo il primo frame, cambio di DPI)

    // impostazioni.txt prima del suo arrivo (settings.cpp, settingsSave): le impostazioni all'avvio e
    // le chiavi cambiate intanto. Della finestra: ognuna legge il file al suo avvio
    std::string setStart;
    std::vector<std::string> setEarly;
    std::string setShared;            // le impostazioni dell'app come le conoscono le altre finestre (settingsShare)
    // Per chiave, il numero d'ordine (winsShare) dell'ultimo cambio fatto qui: una riga da un'altra
    // finestra con un numero più piccolo è più vecchia e non vale (settingsFromOther)
    std::unordered_map<std::string, uint64_t> setSeq;
    bool setRead = false;             // impostazioni.txt arrivato, o non letto (settingsLoaded): da qui settingsSave lo scrive

    // Aggiornamento (update.cpp), in impostazioni.txt
    bool updAuto = true;       // aggiornamenti: controllo automatico una volta al giorno
    int updBeta = -1;          // aggiornamenti_beta: 1 anche le beta, 0 solo le stabili, -1 come la versione in uso
    long long updLast = 0;     // ultimo controllo riuscito, secondi Unix
    bool mainInstance = false; // finestra principale, la prima del processo principale: controlla gli aggiornamenti (in [z]f legge anche schede.txt)
    DWORD restartPid = 0;      // avviata da un aggiornamento (--riavvio=<pid>): lo stato delle finestre è in riavvio-<pid>.txt
    bool restartOnExit = false; // aggiornamento: uscendo, l'app si riapre con l'exe nuovo (restartBegin)
    bool restartActive = false; // …ed era la finestra in primo piano: quella nuova lo sarà
    WINDOWPLACEMENT restartPlace = {};
    bool closePending = false; // chiusa ma non ancora distrutta: nascosta finché un lavoro non finisce (in [z]f un'operazione sui file); non si riavvia

    // Misure comuni del layout (pixel, aggiornate a ogni frame)
    float rowH = 0, statusH = 0, sbW = 0, padX = 0;
    float tabH = 0, capW = 0;  // barra del titolo (in [z]f la fila delle schede): altezza, larghezza di – □ × (core/chrome.cpp)

    // Il menu nostro e le sue misure (F12: apertura del menu della shell e del nostro, voci)
    PopupMenu menu;
    double menuMs = 0, ourMenuMs = 0;
    int menuItems = 0;

    Confirm confirm; // la conferma sul posto in corso (confirm* in core/draw.cpp)
    Sidebar sidebar; // la barra laterale (sidebar* in core/sidebar.cpp)
};

// Lo stato dell'interfaccia della finestra di questo thread (base.h, ZF_WIN). Punta alla base UiState
// dello stato dell'app: lo imposta l'app quando lo crea, prima di coreStateNew (in [z]f winStateNew)
static thread_local UiState* t_ui = nullptr;
#define UI ZF_WIN(t_ui, "UI")

// Misura del tema (px a scala 100%) → pixel interi alla scala DPI corrente
static inline float px(float v) { return floorf(v * UI.scale); }

// L'altezza di una riga (e di una voce di menu) col corpo del testo e la scala di adesso: la misura di
// UI.rowH nel layout di ogni app. Non px(): vedi ROW_EXTRA in theme.h
static inline float rowHeightNow() { return (float)(F.lineH + (int)lroundf(ui::ROW_EXTRA * UI.scale)); }
