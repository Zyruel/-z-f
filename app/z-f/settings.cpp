// [z]f — le impostazioni di [z]f in %APPDATA%\z-f. Lettura dei file, salvataggio (saveDataAsync),
// tema e chiavi comuni sono del motore (core/settings.cpp).
//
// impostazioni.txt: righe "chiave=valore" (UTF-8), modificabili a mano. Quelle del motore
// (dimensione, carattere, tema, animazioni, aggiornamenti…) sono descritte in core/settings.cpp;
// in [z]f barra_laterale si cambia con Ctrl+B e barra_laterale_larghezza trascinando il bordo (doppio
// clic: predefinita). Quelle di [z]f:
//   barra_tempi=0          1: sopra la barra di stato, i tempi misurati (lettura, ordinamento, frame…)
//   preferiti_aperti=1     0: la sezione Preferiti della barra laterale è chiusa (clic sul titolo)
//   unita_aperte=1         0: il ramo delle unità sotto Questo PC è chiuso (clic sulla freccia)
//   colonne=destinazione,tipo,data,dimensione  colonne mostrate dopo Nome (tasto destro sull'intestazione):
//                          anche creazione e attributi; vuota, solo Nome
//   colonna_data=150       larghezza delle colonne in pixel a scala 100% (trascinando il bordo
//   colonna_dimensione=100 nell'intestazione; doppio clic: adatta al contenuto). Anche colonna_tipo,
//   colonna_destinazione=300  colonna_creazione, colonna_attributi (columns.cpp, kCols)
//   estensioni=1           0: i nomi dei file nella lista senza l'estensione
//   anteprima=0            pannello di anteprima (Alt+P)
//   anteprima_larghezza=360  in pixel a scala 100% (trascinando il bordo; doppio clic: predefinita)
//   anteprima_posizione=destra  dove sta l'anteprima: destra o basso (˅ accanto a ◨, opzioni)
//   anteprima_altezza=280  in basso, in pixel a scala 100% (trascinando il bordo; doppio clic: predefinita)
//   anteprima_vista=dettagli  vista delle cartelle nell'anteprima: dettagli, elenco, icone 40 (come viste.txt)
//   anteprima_formattata=1  0: JSON, XML e Markdown nell'anteprima come testo semplice, senza colori né nodi
//   carattere_anteprima=Cascadia Mono  testo nell'anteprima (se non è installato: Cascadia Mono, Consolas)
//   annulla_dopo_riavvio=0 1: la cronologia di Ctrl+Z si salva in annulla.txt e si ritrova al riavvio
//   menu_completo=0        1: il tasto destro apre il menu completo della shell (Shift quello di [z]f)
//   dimensione_cartelle=1  0: la colonna Dimensione non conta le cartelle (il tooltip sì)
//   dialoghi=1             0: i dialoghi Apri e Salva degli altri programmi non saltano alla cartella di [z]f
//   griglia_dimensione=1   (fino alla 1.0.0-beta.5) misura della griglia: si legge solo per le righe
//                          "griglia" di viste.txt, che diventano Icone piccole, medie o grandi
//   riapri_schede=0        1: all'avvio si riaprono tutte le finestre con le schede che avevano alla chiusura (schede.txt)
//   finestre_separate=0    1: una cartella aperta da fuori (doppio clic, altri programmi) apre una finestra nuova, non una scheda
//   profili_apertura=schede  un profilo scelto prende il posto delle finestre aperte; finestra: le sue finestre si aprono nuove
// Si leggono all'avvio sul thread veloce della barra laterale (il thread UI non tocca il disco)
// e si salvano su un thread a parte, scrivendo un file temporaneo e rinominandolo.

// Transizione dal vecchio nome: %APPDATA%\zx (fino alla 0.15) diventa %APPDATA%\z-f.
// Si chiama dal thread d'avvio, prima di leggere preferiti e impostazioni.
static void migrateLegacyData() {
#ifndef ZF_DEV // la cartella vecchia è di chi usa [z]f, non della build di prova
    std::wstring nw = zfDataPath(L"");
    if (nw.size() < 4) return;
    nw.pop_back();                                      // ...\z-f
    std::wstring old = nw.substr(0, nw.size() - 3) + L"zx"; // ...\zx
    if (GetFileAttributesW(nw.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW(old.c_str()) != INVALID_FILE_ATTRIBUTES)
        MoveFileW(old.c_str(), nw.c_str());
#endif
}

// L'anteprima di un riquadro (aperta, posizione, misure): quattro chiavi di impostazioni.txt, che
// con i riquadri tornano anche nel blocco di ognuno in schede.txt e nei profili (tabsSerialize). Un
// posto solo per il testo e per la lettura, così il file delle impostazioni e le schede salvate
// restano d'accordo. Con loro viaggiano le cinque chiavi della finestra (winPrevText: barra laterale,
// Preferiti e Unità, vista dell'anteprima), scritte nel blocco del riquadro attivo: panePrevLine le
// riconosce tutte, così profili, schede.txt e riavvio le portano senza altri elenchi
static bool panePrevLine(const std::wstring& l) {
    size_t eq = l.find(L'=');
    if (eq == std::wstring::npos) return false;
    static const wchar_t* const keys[] = { L"anteprima", L"anteprima_posizione", L"anteprima_larghezza", L"anteprima_altezza",
        L"barra_laterale", L"barra_laterale_larghezza", L"preferiti_aperti", L"unita_aperte", L"anteprima_vista" };
    for (const wchar_t* k : keys) if (!l.compare(0, eq, k)) return true;
    return false;
}
static std::string panePrevText(const PaneState& s) {
    return std::string("anteprima=") + (s.prevOpen ? "1" : "0") + "\r\n"
         + "anteprima_larghezza=" + std::to_string(lroundf(s.prevWidth)) + "\r\n"
         + "anteprima_posizione=" + (s.prevBottom ? "basso" : "destra") + "\r\n"
         + "anteprima_altezza=" + std::to_string(lroundf(s.prevHeight)) + "\r\n";
}
// Le cinque chiavi della finestra (non del riquadro), nel testo di un profilo o di schede.txt. Le due
// della barra laterale in impostazioni.txt le scrive il motore (settingsText): lì sidebar false
static std::string winPrevText(bool sidebar = true) {
    std::string t;
    if (sidebar)
        t = std::string("barra_laterale=") + (A.sidebar.visible ? "1" : "0") + "\r\n"
          + "barra_laterale_larghezza=" + std::to_string(lroundf(A.sidebar.width)) + "\r\n";
    return t + "preferiti_aperti=" + (A.favOpen ? "1" : "0") + "\r\n"
             + "unita_aperte=" + (A.drvOpen ? "1" : "0") + "\r\n"
             + "anteprima_vista=" + viewText(A.prevZoom) + "\r\n";
}
// Una chiave letta (k, v): true se era una delle cinque della finestra, applicata a A. Da
// impostazioni.txt quelle della barra le legge il motore (settingsApply) e non arrivano qui; qui da
// un riquadro di schede.txt o di un profilo (panePrevApply), con gli stessi limiti del motore
static bool winPrevKey(const std::wstring& k, const std::wstring& v) {
    if (k == L"barra_laterale") A.sidebar.visible = v != L"0";
    else if (k == L"barra_laterale_larghezza") {
        int n = _wtoi(v.c_str()); // il massimo lo decide la finestra (sidebarLayout)
        if (n >= (int)ui::SIDE_MIN && n <= (int)ui::COL_MAX) A.sidebar.width = (float)n;
    }
    else if (k == L"preferiti_aperti") A.favOpen = v != L"0";
    else if (k == L"unita_aperte") A.drvOpen = v != L"0";
    else if (k == L"anteprima_vista") {
        int z = viewParse(v);
        if (z >= 0) A.prevZoom = z;
    }
    else return false;
    return true;
}
// Una chiave letta (k, v): true se era una delle quattro, applicata a s
static bool panePrevKey(PaneState& s, const std::wstring& k, const std::wstring& v) {
    if (k == L"anteprima") s.prevOpen = v != L"0";
    else if (k == L"anteprima_posizione") s.prevBottom = v == L"basso";
    else if (k == L"anteprima_larghezza") {
        int n = _wtoi(v.c_str()); // il massimo lo decide la finestra (layout)
        if (n >= (int)ui::PREVIEW_MIN && n <= 8000) s.prevWidth = (float)n;
    }
    else if (k == L"anteprima_altezza") {
        int n = _wtoi(v.c_str());
        if (n >= (int)ui::PREVIEW_HMIN && n <= 8000) s.prevHeight = (float)n;
    }
    else return false;
    return true;
}
// Le righe dell'anteprima di lines applicate a s, le altre saltate (un riquadro nuovo, senza i
// ritocchi di previewToggle e previewPlace)
static void panePrevApply(PaneState& s, const std::vector<std::wstring>& lines) {
    for (const std::wstring& l : lines) {
        size_t eq = l.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = l.substr(0, eq), v = l.substr(eq + 1);
        // quelle della finestra solo per il riquadro che è nei campi di App: gli altri non le hanno
        if (!panePrevKey(s, k, v) && &s == static_cast<PaneState*>(&A)) winPrevKey(k, v);
    }
}

// --- le chiavi di [z]f in impostazioni.txt (core/settings.cpp: settingsText, settingsApply) ------

// Le righe di [z]f, tra quelle del motore (dopo animazioni, prima degli aggiornamenti). Con shared, a parte anche quelle che arrivano alle altre
// finestre: con più finestre nel processo (DESIGN §7) barra laterale e anteprima (aperte, misure,
// posizione, sezioni della barra, vista delle cartelle nell'anteprima) sono di ogni finestra: le
// scrivono solo panePrevText e winPrevText (le due della barra laterale, qui, il motore), così una
// chiave nuova non si dimentica altrove, e vanno anche nel suo profilo e in schede.txt; le altre sono di [z]f e arrivano a tutte (settingsShare)
static void appSettingsText(std::string& d, std::string* shared) {
    auto put = [&](const std::string& k, const std::string& v) { settingsPut(d, shared, k, v); };
    auto b = [](bool v) { return std::string(v ? "1" : "0"); };
    put("barra_tempi", b(A.timesBar));
    std::string cols;
    for (int c : kColOrder)
        if (A.colOn >> c & 1) cols += std::string(cols.empty() ? "" : ",") + kCols[c].key;
    put("colonne", cols);
    tableColsSettingsText(kCols, A, d, shared);
    put("estensioni", b(A.showExt));
    d += panePrevText(A); // della finestra, non di [z]f: non vanno a `shared`
    d += winPrevText(false); // la barra laterale la scrive il motore
    put("anteprima_formattata", b(A.prevFormat));
    put("carattere_anteprima", toUtf8(FM.face));
    put("annulla_dopo_riavvio", b(A.undoPersist));
    put("menu_completo", b(A.shellMenu));
    put("dimensione_cartelle", b(A.dirSizes));
    put("dialoghi", b(A.dialogJump));
    put("riapri_schede", b(A.reopenTabs));
    put("finestre_separate", b(A.separateWindows));
    put("profili_apertura", A.profileNewWindow ? "finestra" : "schede");
}

// Una chiave letta che non è del motore
static void appSettingsApply(const std::wstring& k, const std::wstring& v) {
    if (winPrevKey(k, v)) {}
    else if (k == L"barra_tempi") A.timesBar = v == L"1";
    else if (k == L"colonne") {
        A.colOn = 0;
        for (size_t i = 0; i <= v.size();) {
            size_t e = v.find(L',', i);
            if (e == std::wstring::npos) e = v.size();
            size_t a = i, b = e; // scritta a mano, "tipo, data": senza gli spazi ai capi Data sparirebbe
            while (a < b && (v[a] == L' ' || v[a] == L'\t')) a++;
            while (b > a && (v[b - 1] == L' ' || v[b - 1] == L'\t')) b--;
            int c = colByKey(v.substr(a, b - a));
            if (c > 0) A.colOn |= 1u << c;
            i = e + 1;
        }
    }
    else if (tableColsSettingsApply(kCols, A, k, v)) {} // il massimo lo decide la finestra (layout), qui solo i valori assurdi
    else if (k == L"estensioni") A.showExt = v != L"0";
    else if (panePrevKey(A, k, v)) {}
    else if (k == L"anteprima_formattata") A.prevFormat = v != L"0";
    else if (k == L"annulla_dopo_riavvio") A.undoPersist = v == L"1";
    else if (k == L"menu_completo") A.shellMenu = v == L"1";
    else if (k == L"dimensione_cartelle") A.dirSizes = v != L"0";
    else if (k == L"dialoghi") A.dialogJump = v != L"0";
    else if (k == L"griglia_dimensione") { // fino alla 1.0.0-beta.5: non si riscrive, decide solo le righe "griglia" di viste.txt
        static const int kOld[] = { ZOOM_SMALL, ZOOM_MEDIUM, ZOOM_LARGE };
        int n = _wtoi(v.c_str());
        if (n >= 0 && n <= 2) A.gridLegacyZoom = kOld[n];
    }
    else if (k == L"riapri_schede") A.reopenTabs = v == L"1";
    else if (k == L"finestre_separate") A.separateWindows = v == L"1";
    else if (k == L"profili_apertura") A.profileNewWindow = v == L"finestra";
    else if (k == L"carattere_anteprima" && !v.empty() && v.size() < LF_FACESIZE && v != FM.face) { FM.face = v; monoReset(); }
}

// settingsSave, prima del testo: l'anteprima di ogni riquadro torna con le sue schede
// (tabsSerialize), schede.txt solo se è cambiato
static void appSettingsSaving() { sessionTouch(); }

// fontSizeStep: il testo a px, con in vista la stessa voce
static void appFontSize(int px) {
    int first = firstVisibleItem();
    F.px = px;
    fontCreate(A.scale);
    titleHoldRelease(); // larghezze tenute misurate col testo di prima
    layout();
    scrollToItem(first);
    clampScroll();
}
