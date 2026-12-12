// [z]f — i campi di [z]f nel menu del motore (MenuExtra, base di PopupMenu in core/ui.h) e il tipo
// che gli serve. Prima di core/ui.h nella unity build; il resto delle dichiarazioni è in app.h.

// Voce della barra laterale (preferito, unità o percorso di rete). Unità e percorsi di rete stanno
// insieme in A.drives, sotto Questo PC: le unità hanno drive, i percorsi di rete place.
struct SideItem {
    std::wstring label, path;
    std::wstring fs;              // file system dell'unità (NTFS, exFAT, ...)
    std::wstring unc;             // unità o percorso di rete: \\server\condivisione
    bool drive = false;
    bool place = false;           // percorso di rete di Windows (netPlacesRead): path è dove porta
    // Preferito che è un file (uno zip compreso): scritto in preferiti.txt quando si aggiunge, così il
    // primo frame lo sa senza il disco; i thread della barra lo correggono con gli attributi che leggono
    bool file = false;
    // Preferito: attributi letti dai thread della barra, per l'icona (0: non ancora;
    // INVALID_FILE_ATTRIBUTES: letti, e il file non c'è)
    DWORD attr = 0;
    DWORD offErr = 0;             // di rete e non raggiungibile: l'errore dell'ultima lettura (sideOff)
    // Quando si è saputo offErr (nowMs): una lettura delle voci lente partita prima di una navigazione
    // non lo cambia più (sideOffSet, offCopy)
    double offAt = 0;
    UINT driveType = 0;
    uint64_t total = 0, free = 0;
};

// I campi di [z]f del menu: A.menu.side e gli altri si scrivono come se fossero di PopupMenu
struct MenuExtra {
    // MENU_SIDE: la voce stessa, ritrovata per percorso e tipo quando si esegue (sideFind): una
    // rilettura della barra a menu aperto (un'unità collegata, un'altra disconnessa) sposta gli indici
    SideItem side;
    bool preview = false; // della lista dell'anteprima (voci, sfondo, vista): si esegue nel suo PaneScope
    std::wstring forPath;  // …e di questa sua cartella: se intanto è cambiata, non si esegue
};
