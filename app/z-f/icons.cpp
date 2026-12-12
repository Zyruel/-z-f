// [z]f — l'icona di una voce della lista o di un preferito: da dove viene (il tipo, la cartella, il
// file stesso) e su quale coda del motore va (core/icons.cpp).

// Da dove viene l'icona di una voce, la stessa in elenco (qui), in griglia (thIconKeyFor) e
// nell'anteprima (pvBigIcon): ICON_REAL dal percorso vero (le unità e i tipi con un'icona per file),
// ICON_DIR quella di cartella, ICON_EXT quella del tipo. Dentro uno zip il file non c'è sul disco:
// per estensione. Un file solo online anche: la shell gli darebbe comunque l'icona generica, e con
// la chiave per tipo, quando il file si scarica e gli attributi cambiano, cambia anche la chiave e
// l'icona vera arriva da sola (con la chiave per percorso resterebbe quella generica in cache).
enum { ICON_EXT, ICON_DIR, ICON_REAL };
static int iconSource(const wchar_t* name, DWORD attr, bool drive, bool inZip) {
    if (drive) return ICON_REAL;
    if (attr & FILE_ATTRIBUTE_DIRECTORY) return ICON_DIR;
    const wchar_t* dot = wcsrchr(name, L'.');
    return dot && iconPerFile(dot) && !inZip && !onlineOnly(attr) ? ICON_REAL : ICON_EXT;
}

// Un'unità di Questo PC, con l'icona sua (in background: può toccare l'unità). Un percorso di rete
// lì è una cartella, come in Explorer: niente rete per chiederne l'icona.
static bool iconDrive(const Listing* l, const Entry& e) { return l->isDrives && e.size != DRIVE_NETPLACE; }

// Icona per una voce della lista (accodando la richiesta se manca), o nullptr
static const IconEntry* iconFor(const Listing* l, const Entry& e) {
    const wchar_t* name = l->name(e);
    bool drive = iconDrive(l, e);
    int src = iconSource(name, e.attr, drive, l->zipLen != 0);
    if (src == ICON_REAL) // come la griglia (thPoolFor)
        return iconReal(joinPath(l->path, name), drive ? slowDriveType((UINT)e.size) : slowPath(l->path));
    if (src == ICON_DIR) return iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
    return iconExt(name);
}

// Icona di un file dal percorso completo (un preferito-file), con le regole della lista: attr sono gli
// attributi letti dai thread della barra (0: non ancora; INVALID_FILE_ATTRIBUTES: il file non c'è,
// anche perché è dentro uno zip). Un tipo con l'icona per file aspetta gli attributi senza icona (un
// file solo online non si legge, e l'icona del tipo prima di quella vera sarebbe un cambio a vista);
// off: la sua rete non risponde, la shell aspetterebbe 20–45 s
static const IconEntry* iconForFile(const std::wstring& path, DWORD attr, bool off) {
    const wchar_t* name = path.c_str() + (path.find_last_of(L'\\') + 1);
    const wchar_t* dot = wcsrchr(name, L'.');
    if (!off && attr != INVALID_FILE_ATTRIBUTES && dot && iconPerFile(dot)) {
        if (!attr) return nullptr;
        if (iconSource(name, attr, false, false) == ICON_REAL) return iconReal(path, slowPath(path));
    }
    return iconExt(name);
}
