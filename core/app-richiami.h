// I richiami: ciò che il motore chiede all'app, con un nome fisso. Ogni app li definisce nella sua
// unity build; la chiamata è diretta, senza puntatori a funzione sul percorso del frame. Un'app che
// non ne definisce uno non compila. Accanto a ognuno: chi lo chiama nel motore.

// Frame (core/loop.cpp)
static void appDrawWindow(double dt, double now); // render: il contenuto della finestra, dal fondo già pulito e dai quad già mappati
static bool appAnimating();                     // animating: un'animazione dell'app vuole un altro frame (oltre a UI.animActive)
static void appAnimEnd();                       // render, GPU persa: le animazioni dell'app arrivano subito alla fine (nessun frame le porta avanti)
static bool appFrameHold();                     // render: true se l'app non può disegnare adesso (si disegna dopo, con UI.dirty)
static void appFrameBegin(double dt);           // render: prima del disegno, le animazioni e il layout dell'app

// Messaggi della finestra (core/loop.cpp, uiWindowProc)
static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // i messaggi che il motore non ha gestito (uiWndProc false)
static void appInput(UINT msg, WPARAM wp, LPARAM lp); // un messaggio di mouse o tastiera, o un clic nella barra del titolo, prima di tutto il resto
static void appResized();                       // WM_SIZE: misura nuova (menu chiuso, swapchain già alla misura), prima del frame
static void appDpiChanged();                    // WM_DPICHANGED: scala e carattere già nuovi; l'app rifà le sue misure, prima dell'icona della finestra

// Pannello F12 (core/stats.cpp)
struct StatsRows;
static void appStatsRows(StatsRows& s, int part); // drawStats: le righe dell'app nel punto part (StatsPart)
static void appStatsReset();                    // statsToggle: F12 si apre o si chiude; l'app azzera i suoi peggiori

// Cornice (core/chrome.cpp)
static bool appTitleHit(int x, int y);          // chromeNcHitTest: il punto della barra del titolo è dell'app (un suo pulsante, una scheda); false: spazio vuoto, trascina la finestra
static void appTitleNcMouse();                  // chromeNcMouse: il mouse si muove nella barra fuori dall'area client, o ne esce

// GPU (core/hybrid.cpp)
static bool appBusy();                          // onGpuReady: l'utente sta usando la finestra (in [z]f un trascinamento): il passaggio alla GPU aspetta
static void appDeviceChanged(Gfx& old, bool kept); // onGpuReady, gpuAdopt: la finestra è passata a un device nuovo (G): l'app rifà le sue risorse (glifi e icone li sistema il motore); kept: old è ancora valido e si può copiare

// Impostazioni (core/settings.cpp)
static void appSettingsText(std::string& d, std::string* shared); // settingsText: le righe dell'app in impostazioni.txt (settingsPut; con shared anche quelle che arrivano alle altre finestre)
static void appSettingsApply(const std::wstring& k, const std::wstring& v); // settingsApply: una chiave letta che non è del motore
static void appSettingsSaving();                // settingsSave: prima del testo (in [z]f le schede salvate, con l'anteprima di ogni riquadro)
static void appSettingsOtherBefore();           // settingsFromOther: arrivano impostazioni da un'altra finestra; prima di applicarle, l'app si segna quello che le serve per riconoscere cosa cambia
static void appSettingsOther(bool font);        // settingsFromOther: applicate (carattere e tema già rifatti, font: il carattere è cambiato); l'app rifà quello che le sue chiavi si portano dietro
static void appFontSize(int px);                // fontSizeStep: il testo cambia dimensione: l'app mette F.px, ricrea il carattere e rifà le sue misure

// Aggiornamento (core/update.cpp)
static bool appSlowPath(const std::wstring& p);  // updCheck, updStartup: il percorso dell'exe è su una rete o un disco lento (lì niente scambio dell'exe), senza toccare il disco
static std::string appRestartSave();            // restartKeep: lo stato della finestra che si chiude per il riavvio (in [z]f le schede), in riavvio-<pid>.txt
static std::wstring appRestartArgs();           // restartKeep: argomenti in più per il processo nuovo (" --principale"), "" se nessuno; finché la finestra c'è

// Disegno (core/draw.cpp)
static void appItemIcon(int icon, const std::wstring* path, bool dim, float x, float y, float ih, float k); // drawPanelItem: le icone 1, 2, 4 (cartella, unità, file) di una voce, alte ih da y

// Tabella (core/table-rows.cpp)
static bool appRowShowEnd(uint32_t row);        // tableEnsureVisible: la riga row, più alta della lista, si mostra dal fondo e non dalla cima (in [z]f la voce in rinomina in Icone: la casella sta sotto la miniatura)

// Menu (core/menu.cpp)
static void appMenuExec(int i);                 // menuExec: la voce i, attiva, è stata scelta
static void appMenuOpened();                    // menuPlace: il menu si apre (l'app toglie i suoi hover, si segna da dove)
static void appMenuFrame(double dt);            // drawMenu: una volta per frame, prima delle voci
static float appMenuItemDraw(int i, float y, float k, float textEnd, bool over); // drawMenu: la voce i; over false prima del fondo (< 0: l'app ha disegnato la riga), true dopo il fondo; restituisce dove finisce l'etichetta
static bool appMenuKey(WPARAM vk);              // menuKey: un tasto a menu aperto, prima del motore (true: preso)

// Scorciatoie (core/shortcuts.cpp)
struct ShortcutGroup;
static const ShortcutGroup* appShortcuts(int& n); // shortcutFor, shortcutCmd…: la tabella delle scorciatoie dell'app, n gruppi

// Tooltip (core/tooltip.cpp)
static bool appTipWait();                       // tipOnTimer: il mouse è fermo; true se l'app ha chiesto informazioni su un thread e il tooltip le aspetta (al massimo TIP_INFO_WAIT, poi tipShow)
static bool appTipBuild();                      // tipShow: titolo e righe del tooltip di T.kind (false: niente da mostrare)
static void appTipHide();                       // tipHide: il tooltip si chiude (l'app lascia i lavori che servivano solo a lui)

// Avvisi (core/notice.h)
static void notice(const std::wstring& text, bool info, uint32_t icon = 0); // l'avviso nella barra di stato: l'app sa dove si mostra (noticeSet, drawNotice); icon: IC_* prima del testo
