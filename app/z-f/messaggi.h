// [z]f — i messaggi interni di [z]f e la parte dello stato di una finestra che leggono i thread.
// Incluso da z-f.cpp dopo core/base.h: i numeri da WM_APP + 1 a WM_APP + 47 (quelli del motore sono
// in core/base.h).

#include "risorse.h" // ID delle risorse (ZF_ICON), in comune con app\z-f\z-f.rc

#define WM_APP_LISTING (WM_APP + 1)
// WM_APP + 2, 5, 26, 27 e 33: liberi (WM_APP_GPU, WM_APP_ICON, WM_APP_UPDATE, WM_APP_UPDCLEAN e
// WM_APP_SETTINGS sono passati al motore, core/base.h)
#define WM_APP_DIRCHANGED (WM_APP + 3)
#define WM_APP_DIRMOVED   (WM_APP + 4)
#define WM_APP_FSDONE     (WM_APP + 6)
#define WM_APP_SIDEBAR    (WM_APP + 7)
#define WM_APP_INFO       (WM_APP + 8)
#define WM_APP_CRUMB      (WM_APP + 9)
#define WM_APP_FAVDROP    (WM_APP + 10)
#define WM_APP_DROPDONE   (WM_APP + 11)
#define WM_APP_GOTO       (WM_APP + 12)
#define WM_APP_PREVIEW    (WM_APP + 13)
#define WM_APP_FILEOP     (WM_APP + 14)
#define WM_APP_THUMB      (WM_APP + 15)
#define WM_APP_NET        (WM_APP + 16)
#define WM_APP_DIRSIZE    (WM_APP + 17)
#define WM_APP_OPENTAB    (WM_APP + 18) // lParam: new std::wstring, cartella da aprire in una scheda
#define WM_APP_DEFAULT    (WM_APP + 19) // "[z]f al posto di Explorer" scritto, a tutte le finestre: wParam acceso; lParam bit 0 riuscito, bit 1 la finestra che l'ha chiesto (solo lei dà l'avviso)
// WM_APP + 20 e 28: liberi (WM_APP_CLIPTEXT e WM_APP_CLIPSET sono passati al motore, core/base.h)
#define WM_APP_SHELLMENU  (WM_APP + 21) // menu completo della shell chiuso (shell.cpp): lParam SmRes*
#define WM_APP_ZIP        (WM_APP + 22) // estrazione da uno zip finita (zip.cpp): lParam ZipJob*
#define WM_APP_LINKS      (WM_APP + 23) // destinazioni dei collegamenti lette (links.cpp)
#define WM_APP_SIDESLOW   (WM_APP + 24) // voce lenta della barra laterale letta, o fine del giro (sidebar.cpp): lParam SlowItem*
#define WM_APP_START      (WM_APP + 25) // schede da riaprire all'avvio lette (tabs.cpp): lParam StartTabs*
#define WM_APP_PVCHANGED  (WM_APP + 29) // cartella dell'anteprima cambiata (watch.cpp): wParam generazione, lParam WATCH_*
#define WM_APP_FAVOPEN    (WM_APP + 30) // preferito-file aperto, o no (sidebar.cpp): lParam FavOpen*
#define WM_APP_PROFILES   (WM_APP + 31) // profili.txt riletto all'apertura della tendina (profiles.cpp): lParam ProfRead*
#define WM_APP_STARTFAIL  (WM_APP + 32) // processo nuovo o finestra nuova non partiti (menu.cpp, main.cpp): wParam codice di Windows, lParam ProcStart*
#define WM_APP_PROFGATHER (WM_APP + 34) // salvataggio di un profilo: la parte di una finestra, o tutte a chi salva (profiles.cpp): lParam std::shared_ptr<ProfGather>*
#define WM_APP_PROFAPPLY  (WM_APP + 35) // un profilo aperto in un'altra finestra: la parte di questa (profiles.cpp): lParam ProfApply*
// WM_APP + 36: libero (WM_APP_WARP è passato al motore, core/base.h)
#define WM_APP_GORUN      (WM_APP + 37) // "Vai a": un testo verificato come file o comando, o un lancio finito (goto.cpp): lParam GoRun*
#define WM_APP_ICONAUTO   (WM_APP + 38) // "Icona di [z]f all'avvio di Windows" scritta, a tutte le finestre (integration.cpp): wParam acceso; lParam bit 0 riuscito, bit 1 la finestra che l'ha chiesto (solo lei dà l'avviso), bit 2 l'icona non è partita

// I campi di [z]f nella parte della finestra che leggono i thread (WinLive, core/work.h): una base,
// così si scrivono live->slowBusy come quelli del motore
struct WinLiveExtra {
    volatile LONG slowBusy = 0;          // giro lento della barra laterale (sidebar.cpp)
    volatile LONG profClosing = 0;       // finestra che chiude: niente più messaggi dei profili (profiles.cpp)
    volatile LONG starting = 0;          // aspetta ancora le schede da riaprire (A.startDeferred): non entra in un profilo (profOthers)
    // WM_APP_THUMB, WM_APP_DIRSIZE, WM_APP_LINKS già in coda: un messaggio per lotto
    volatile LONG thPosted = 0, dsPosted = 0, lkPosted = 0;
};
