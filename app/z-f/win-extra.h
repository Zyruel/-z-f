// [z]f — i campi di [z]f in una finestra da aprire (WinStart del motore, core/windows.cpp): cosa apre
// e da dove arriva. Incluso da z-f.cpp prima di core/windows.cpp. La prima arriva dalla riga di
// comando, le altre da winOpenNew, winOpenPlaced o restartOpenRest (main.cpp)
struct WinStartExtra {
    std::wstring start, select, profile; // cartella (vuota: schede da riaprire o cartella utente), voce, --profilo
    DWORD restartPid = 0;                // dopo un aggiornamento (--riavvio): la prima
    std::vector<std::wstring> lines;     // le schede da riaprire, già lette: le altre finestre dopo un aggiornamento o un crash, o un profilo
    bool mainInstance = false;           // la prima del processo principale: schede.txt, aggiornamenti
    bool probe = false;                  // --prova-avvio
    bool thisPc = false;                 // start vuoto: Questo PC (una scheda lasciata fuori dalla finestra), non la cartella utente
    bool options = false;                // dal menu del launcher: dopo il primo frame il pannello delle opzioni (--opzioni)
    std::wstring notice;                 // …o un avviso (--avviso=): un file del menu del launcher che non si è aperto
    // Il menu del launcher (launcher.cpp, menuWinRun): una finestra senza cornice che disegna solo il menu
    bool menu = false, menuOnly = false; // menuOnly: il processo è partito solo per lui (--menu=), con WARP, e finisce con lui
    int menuX = 0, menuY = 0;            // dove si apre, in coordinate dello schermo
    double menuT0 = 0;                   // nowMs() del comando, per il tempo fino al primo frame
};
