// I campi di [z]f nel tooltip del motore (core/tooltip.cpp, struct Tooltip : TooltipExtra): che cosa
// mostra, le informazioni lette dal thread, il gruppo. Prima di core/tooltip.cpp.

// Quelli della tabella (titolo di una colonna, imbuto, campo del filtro) sono del motore, da TIP_TABLE
// (0x1000) in su: questi stanno sotto
enum TipKind { TIP_NONE, TIP_ROW, TIP_SIDE, TIP_TAB, TIP_TABPLUS, TIP_TABCLOSE, TIP_STATS, TIP_PATH, TIP_DRIVES,
               TIP_CHROME, TIP_GOTO, TIP_FAVDEL, // cestino di un preferito (sidebar.cpp)
               TIP_SIDEOFF, // glifo di una voce non raggiungibile della barra laterale (sideOffAt)
               TIP_LINK,  // destinazione di un collegamento nella colonna Destinazione (links.cpp)
               TIP_VIEW,   // vista e zoom nella barra di stato
               TIP_OPTIONS, // pannello delle opzioni: scorciatoia troncata, o riga con una scorciatoia (options.cpp)
               TIP_GROUP,    // intestazione di un gruppo nella lista (indice in A.groups)
               TIP_NODE };    // quadratino di un nodo del JSON o dell'XML nell'anteprima (indice in PvRes::nodes, preview.cpp)

struct TipInfo {           // risultato del thread
    uint64_t gen = 0;
    bool ok = false;
    uint64_t created = 0;
    std::wstring type;
    int dirs = -1, files = -1; bool more = false; // contenuto di una cartella
    int imgW = 0, imgH = 0;
    bool zip = false;      // voce dentro uno zip: una cartella ha già il totale come dimensione
    std::wstring link;     // collegamento (.lnk): destinazione (links.cpp)
};
ZF_WORK(WM_APP_INFO, TipInfo)

// Il tipo (Tooltip::kind) è un TipKind; TIP_NONE è 0, il "nessuno" del motore. Tooltip::owner, del
// motore, è la cartella a cui si riferisce l'indice di riga
struct TooltipExtra {
    std::wstring rowName, rowDir; // TIP_ROW: il nome della voce, minuscolo, e la sua cartella (tipRowStale)
    bool preview = false;        // la riga è dell'anteprima di una cartella: si legge nel suo PaneScope
    uint64_t gen = 0;
    TipInfo info;
    Group group;                 // TIP_GROUP: il gruppo mostrato (valore, voci, chiuso) e la colonna dei gruppi
    int groupCol = -1;
};
