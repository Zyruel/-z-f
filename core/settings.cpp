// [z] — i file dei dati dell'app e le impostazioni comuni: la cartella %APPDATA%\<ZF_ID>, la lettura
// delle righe di un file piccolo, il salvataggio su un thread (saveDataAsync), il tema, e
// impostazioni.txt con le chiavi del motore. Le chiavi dell'app le scrive e le legge l'app
// (appSettingsText, appSettingsApply), nello stesso file.
//
// Le chiavi del motore in impostazioni.txt:
//   dimensione=13          dimensione del testo in pixel a scala 100% (Ctrl +/−, Ctrl+0)
//   carattere=Segoe UI     famiglia del testo (se non è installata si torna a Segoe UI)
//   tema=sistema           sistema (chiaro o scuro come le app di Windows), scuro, chiaro
//   animazioni=1           0: niente animazioni (tutto cambia di colpo)
//   barra_laterale=1       0: la barra laterale nascosta (della finestra, non mandata alle altre)
//   barra_laterale_larghezza=210  la sua larghezza in pixel a scala 100% (della finestra)
//   aggiornamenti=1        0: niente controllo automatico degli aggiornamenti (in [z]f il clic sull'icona accanto alla versione, nelle opzioni, controlla lo stesso)
//   aggiornamenti_beta=1   anche le beta; senza la riga: sì se la versione in uso è una beta
//   aggiornamenti_ultimo=0 ultimo controllo degli aggiornamenti (secondi dal 1970): uno al giorno
// Il file lo legge l'app su un thread (il thread UI non tocca il disco) e lo dà a settingsLoaded; si
// salva su un thread a parte, scrivendo un file temporaneo e rinominandolo.

// %APPDATA%\<ZF_ID>: in [z]f z-f, o z-f-dev per la build di prova
static std::wstring zfDataPath(const wchar_t* name) {
    wchar_t buf[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    if (!n || n >= MAX_PATH) return L"";
    return std::wstring(buf) + L"\\" ZF_ID L"\\" + name;
}

// Righe di un file UTF-8 piccolo della cartella dei dati (senza fine riga e spazi finali). false se non esiste.
// FILE_SHARE_DELETE: un'altra finestra (un altro processo) che intanto salva lo stesso file lo
// sostituisce con MoveFileEx; se la rinomina fallisce lo stesso, saveThread la riprova
// (in [z]f profili.txt si rilegge a ogni apertura della tendina)
// whole, se dato: falso se il file c'è ma non si è letto tutto (lettura fermata, oltre 1 MB). Chi
// riscrive il file da quello che legge (in [z]f profili.txt) non deve prendere un pezzo per il tutto
static bool readDataLines(const wchar_t* name, std::vector<std::wstring>& out, bool* whole = nullptr) {
    std::wstring fp = zfDataPath(name);
    if (fp.empty()) return false;
    HANDLE h = CreateFileW(fp.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    std::string data;
    LARGE_INTEGER sz;
    bool all = GetFileSizeEx(h, &sz) && sz.QuadPart < (1 << 20);
    if (all && sz.QuadPart > 0) {
        data.resize((size_t)sz.QuadPart);
        DWORD got = 0;
        if (!ReadFile(h, &data[0], (DWORD)data.size(), &got, nullptr)) got = 0;
        all = got == data.size();
        data.resize(got);
    }
    if (whole) *whole = all;
    CloseHandle(h);
    size_t i = (data.size() >= 3 && (unsigned char)data[0] == 0xEF) ? 3 : 0; // BOM
    while (i < data.size()) {
        size_t e = data.find('\n', i);
        if (e == std::string::npos) e = data.size();
        size_t len = e - i;
        while (len && (data[i + len - 1] == '\r' || data[i + len - 1] == ' ')) len--;
        if (len) {
            int n = MultiByteToWideChar(CP_UTF8, 0, data.data() + i, (int)len, nullptr, 0);
            std::wstring w(n, 0);
            MultiByteToWideChar(CP_UTF8, 0, data.data() + i, (int)len, &w[0], n);
            out.push_back(std::move(w));
        }
        i = e + 1;
    }
    return true;
}

// --- salvataggio asincrono: per ogni file vale l'ultima versione richiesta ----------------------
// Due lock: g_saveLock protegge solo la coda (il thread UI lo tiene per uno scambio di puntatori),
// g_writeLock tiene in ordine le scritture (mai due insieme). Con un lock solo, tenuto durante
// CreateFile/WriteFile/MoveFile, un disco lento o l'antivirus bloccavano il thread UI al salvataggio successivo.
static CRITICAL_SECTION g_saveLock, g_writeLock;
// merge: il testo lo prepara il thread di scrittura, con g_writeLock, appena prima di scrivere (al
// posto di data): per un file che scrivono anche le altre finestre, che sono altri processi, da
// rileggere per non cancellare le loro modifiche (in [z]f profili.txt). make mette write a false se non c'è
// niente da scrivere (e allora done non si chiama); altrimenti done dice se il file è stato scritto,
// così chi ha preparato il testo tiene le sue modifiche per la prossima volta se non lo è
struct MergeWrite { std::string (*make)(bool& write); void (*done)(bool ok); };
struct PendingWrite { std::wstring name; std::string data; const MergeWrite* merge = nullptr; };
static std::vector<PendingWrite> g_pendingWrites;

// Temporanei di un file lasciati da un processo finito a metà scrittura (<file>.<pid>.tmp): li toglie
// la prima scrittura di quel file in questo processo, sul thread di scrittura (all'avvio sarebbe una
// lettura in più della cartella; saveFlush, sul thread UI, la salta). Quello di un processo vivo, un'altra finestra che sta scrivendo,
// resta; anche quello di un PID riusato da un altro programma, che resta piccolo e innocuo
static void saveTmpSweep(const std::wstring& fp) {
    static std::vector<std::wstring> swept; // con g_writeLock
    for (const std::wstring& s : swept) if (s == fp) return;
    swept.push_back(fp);
    size_t slash = fp.find_last_of(L'\\');
    std::wstring dir = fp.substr(0, slash + 1), name = fp.substr(slash + 1) + L".";
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileExW((fp + L".*.tmp").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (_wcsnicmp(fd.cFileName, name.c_str(), name.size())) continue; // un nome breve 8.3 che corrisponde per caso
        wchar_t* end = nullptr;
        DWORD pid = wcstoul(fd.cFileName + name.size(), &end, 10);
        if (!pid || _wcsicmp(end, L".tmp") || pid == GetCurrentProcessId()) continue;
        if (HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) { CloseHandle(p); continue; }
        if (GetLastError() == ERROR_INVALID_PARAMETER) DeleteFileW((dir + fd.cFileName).c_str()); // nessun processo con quel PID
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}

// flush (non nullo): saveFlush, sul thread UI all'uscita: lì niente pulizia dei temporanei, una
// lettura della cartella in più (ARCHITETTURA, "Regole comuni del codice"); la fa la prossima scrittura, in un altro processo
static DWORD WINAPI saveThread(void* flush) {
    EnterCriticalSection(&g_writeLock);
    std::vector<PendingWrite> todo;
    EnterCriticalSection(&g_saveLock);
    todo.swap(g_pendingWrites);
    LeaveCriticalSection(&g_saveLock);
    for (const PendingWrite& w : todo) {
        std::wstring fp = zfDataPath(w.name.c_str());
        if (fp.empty()) continue;
        bool write = true;
        std::string merged = w.merge ? w.merge->make(write) : std::string();
        if (!write) continue;
        const std::string& data = w.merge ? merged : w.data;
        CreateDirectoryW(fp.substr(0, fp.find_last_of(L'\\')).c_str(), nullptr);
        // Il temporaneo è di questo processo: due finestre che salvano insieme lo stesso file
        // (in [z]f profili.txt) non si contendono lo stesso .tmp
        std::wstring tmp = fp + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD n = 0;
        bool ok = h != INVALID_HANDLE_VALUE && WriteFile(h, data.data(), (DWORD)data.size(), &n, nullptr) && n == data.size();
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        // Mai un file a metà. Se un'altra finestra lo sta leggendo proprio adesso la rinomina può
        // fallire: si riprova (è un thread, l'attesa non tocca l'interfaccia)
        for (int t = 0; ok && !MoveFileExW(tmp.c_str(), fp.c_str(), MOVEFILE_REPLACE_EXISTING); t++) {
            DWORD e = GetLastError();
            if (t + 1 >= ui::SAVE_TRIES || (e != ERROR_ACCESS_DENIED && e != ERROR_SHARING_VIOLATION)) ok = false;
            else Sleep(ui::SAVE_RETRY);
        }
        if (!ok) DeleteFileW(tmp.c_str());
        if (w.merge) w.merge->done(ok);
        if (!flush) saveTmpSweep(fp);
    }
    LeaveCriticalSection(&g_writeLock);
    return 0;
}

// All'uscita, dopo il ciclo dei messaggi (la finestra non c'è più, nessuno aspetta): il ritorno da
// wWinMain chiuderebbe il processo con i thread di salvataggio appena partiti, e l'ultima modifica
// (un'operazione sui file finita mentre la finestra si chiudeva) andrebbe persa.
static void saveFlush() {
    saveThread((void*)1); // g_writeLock aspetta la scrittura in corso; poi scrive quello che resta
}

// Una volta per processo, prima della prima finestra
static void saveInit() {
    InitializeCriticalSection(&g_saveLock);
    InitializeCriticalSection(&g_writeLock);
}

static void saveDataAsync(const wchar_t* name, std::string data, const MergeWrite* merge = nullptr) {
    EnterCriticalSection(&g_saveLock);
    bool found = false;
    for (PendingWrite& w : g_pendingWrites)
        if (w.name == name) { w.data.swap(data); w.merge = merge; found = true; break; }
    if (!found) g_pendingWrites.push_back(PendingWrite{ name, std::move(data), merge });
    LeaveCriticalSection(&g_saveLock);
    HANDLE h = CreateThread(nullptr, 0, saveThread, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// --- tema -----------------------------------------------------------------------------------
// I colori dei due temi sono in theme.h (ZF_COLORS); qui si sceglie quale vale. "Come Windows"
// segue l'impostazione delle app (Personalizzazione → Colori → "Scegli la modalità app
// predefinita"), che Windows tiene nel registro e annuncia con WM_SETTINGCHANGE "ImmersiveColorSet".
static const wchar_t* const kThemeKeys[THEME_COUNT] = { L"sistema", L"scuro", L"chiaro" };    // impostazioni.txt
static const wchar_t* const kThemeNames[THEME_COUNT] = { L"Come Windows", L"Scuro", L"Chiaro" }; // opzioni

// Le app di Windows in chiaro? Il registro di HKCU è in memoria: è una lettura di qualche
// microsecondo, non un accesso al disco, e si fa sul thread UI all'avvio e al cambio di tema.
// Senza il valore (Windows 10 prima della 1809) resta lo scuro, il tema di sempre di [z]f.
static bool themeSystemLight() {
    DWORD v = 0, size = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &size) != ERROR_SUCCESS) return false;
    return v != 0;
}

static bool themeWanted() {
    return UI.theme == THEME_LIGHT || (UI.theme == THEME_SYSTEM && themeSystemLight());
}

// Cornice di Windows (bordo, ombra, colori della finestra mentre non è attiva) come il tema
static void themeWindow(HWND hwnd) {
    static HMODULE dwm = LoadLibraryW(L"dwmapi.dll"); // resta caricata: serve anche a DwmFlush
    if (!dwm) return;
    typedef HRESULT(WINAPI * PFN)(HWND, DWORD, LPCVOID, DWORD);
    static PFN set = (PFN)GetProcAddress(dwm, "DwmSetWindowAttribute");
    BOOL dark = !g_themeLight;
    if (set) set(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
}

// Fondo che GDI disegna prima che D3D sia pronto (e in un ridimensionamento prima del frame).
// Uno per tema, creato al primo uso e mai cancellato: un'altra finestra del processo può avere
// appena letto dalla classe quello di prima per disegnare il suo fondo
static HBRUSH g_bgBrush[2];
static HBRUSH themeBrush() {
    HBRUSH& b = g_bgBrush[g_themeLight ? 1 : 0];
    if (!b) b = CreateSolidBrush((COLORREF)(C_BG & 0xFFFFFF));
    return b;
}

// Prima della prima finestra (wWinMain, senza lo stato di una finestra): "Come Windows", il tema
// predefinito; un tema scelto a mano arriva con impostazioni.txt. Il tempo va in F12 (winRun)
static double g_themeStartMs = -1;
static void themeStart() {
    double t0 = nowMs();
    themeColors(themeSystemLight());
    g_themeStartMs = nowMs() - t0;
}

// Mette in uso il tema voluto, se non lo è già: colori, cornice, fondo delle due classi di finestra.
// Il tempo va in F12, anche quando il tema resta (con "Come Windows" è la lettura del registro).
// Colori e fondo delle classi sono del processo, la cornice di Windows è della finestra: con più
// finestre la prima che cambia tema cambia i colori, le altre (UI.themeLight) solo la loro cornice.
// "Come Windows" avvisa tutte le finestre insieme: il lock fa cambiare i colori a una sola. Chi
// disegna intanto in un'altra finestra può avere un frame con i colori mescolati, poi ridisegna
// con il suo themeApply
static SRWLOCK g_themeLock = SRWLOCK_INIT;
static void themeApply() {
    double t0 = nowMs();
    bool light = themeWanted();
    AcquireSRWLockExclusive(&g_themeLock);
    bool change = light != (g_themeLight != 0);
    if (change) themeColors(light);
    if (change && UI.hwnd) {
        LONG_PTR b = (LONG_PTR)themeBrush();
        SetClassLongPtrW(UI.hwnd, GCLP_HBRBACKGROUND, b);
        if (UI.viewWnd) SetClassLongPtrW(UI.viewWnd, GCLP_HBRBACKGROUND, b);
    }
    ReleaseSRWLockExclusive(&g_themeLock);
    if (UI.hwnd && UI.themeLight != (int)light) { // UI.themeLight lo mette winRun con la prima cornice
        themeWindow(UI.hwnd);
        UI.themeLight = light;
        UI.dirty = true;
    }
    UI.themeMs = nowMs() - t0;
    UI.themeChanged = change;
}

// --- impostazioni -------------------------------------------------------------------------
// impostazioni.txt arriva da un thread dell'app (in [z]f quello veloce della barra laterale), e
// l'attesa all'avvio è breve: con il disco lento (antivirus, avvio a freddo) l'utente può cambiare
// un'impostazione prima (Ctrl +/−, un bordo). Salvare allora riscriverebbe il file con i valori
// predefiniti. Così si ricordano solo le chiavi cambiate rispetto all'avvio; arrivato il file, i loro
// valori si rimettono sopra quelli letti e si salva (settingsLoaded).
// I due elenchi sono della finestra (UI.setStart, UI.setEarly): ogni finestra legge il file al suo avvio.
// Un'impostazione arrivata da un'altra finestra prima del file (settingsFromOther) conta come
// cambiata qui: il file letto dopo può essere più vecchio.

// Una riga "chiave=valore" in d; con shared, anche lì: le impostazioni che arrivano alle altre
// finestre del processo (settingsShare). Le chiavi della finestra (la barra laterale del motore; in
// [z]f anche l'anteprima, DESIGN §7) si scrivono solo in d
static void settingsPut(std::string& d, std::string* shared, const std::string& k, const std::string& v) {
    std::string l = k + "=" + v + "\r\n";
    d += l;
    if (shared) *shared += l;
}

// Le righe di impostazioni.txt: quelle del motore, in mezzo quelle dell'app (appSettingsText).
// impostazioni.txt le tiene tutte, come le ha salvate l'ultima finestra
static std::string settingsText(std::string* shared = nullptr) {
    std::string d;
    auto b = [](bool v) { return std::string(v ? "1" : "0"); };
    settingsPut(d, shared, "dimensione", std::to_string(F.px));
    settingsPut(d, shared, "carattere", toUtf8(F.face));
    settingsPut(d, shared, "tema", toUtf8(kThemeKeys[UI.theme]));
    settingsPut(d, shared, "animazioni", b(UI.animations));
    // La barra laterale è della finestra (DESIGN §7): solo in d, non alle altre finestre
    settingsPut(d, nullptr, "barra_laterale", b(UI.sidebar.visible));
    settingsPut(d, nullptr, "barra_laterale_larghezza", std::to_string(lroundf(UI.sidebar.width)));
    appSettingsText(d, shared);
    settingsPut(d, shared, "aggiornamenti", b(UI.updAuto));
    if (UI.updBeta >= 0) settingsPut(d, shared, "aggiornamenti_beta", b(UI.updBeta != 0));
    settingsPut(d, shared, "aggiornamenti_ultimo", std::to_string(UI.updLast));
    return d;
}

// Prima di avviare la lettura del file: i valori predefiniti, per riconoscere poi quelli cambiati
static void settingsMarkStart() {
    UI.setStart = "\r\n" + settingsText();
}

// Mette le righe di lines in into, al posto di quelle con la stessa chiave
static void settingsMerge(std::string& into, const std::string& lines) {
    for (size_t i = 0, e; (e = lines.find("\r\n", i)) != std::string::npos; i = e + 2) {
        size_t eq = lines.find('=', i);
        if (eq == std::string::npos || eq > e) continue;
        std::string key = "\r\n" + lines.substr(i, eq + 1 - i);
        size_t at = ("\r\n" + into).find(key); // in into la riga comincia proprio a at
        if (at != std::string::npos) into.erase(at, into.find("\r\n", at) + 2 - at);
        into.append(lines, i, e + 2 - i);
    }
}

// Un'impostazione dell'app cambiata qui va alle altre finestre del processo (WM_APP_SETTINGS,
// winsShare): solo le righe cambiate, così due cambi che si incrociano in due finestre arrivano tutti
// e due a tutte. Un messaggio invece di un lock sulle impostazioni: il thread di ogni finestra legge
// le sue impostazioni a ogni frame, e lì un lock costerebbe sempre; il messaggio solo quando cambiano.
// Prima di impostazioni.txt (UI.setRead falso) no: le altre hanno già il file, e questa manderebbe i
// valori predefiniti; le chiavi cambiate intanto partono con settingsLoaded
static void settingsShare(const std::string& shared) {
    std::string old = "\r\n" + UI.setShared, changed;
    for (size_t i = 0, e; (e = shared.find("\r\n", i)) != std::string::npos; i = e + 2)
        if (old.find("\r\n" + shared.substr(i, e + 2 - i)) == std::string::npos) changed.append(shared, i, e + 2 - i);
    UI.setShared = shared;
    if (changed.empty()) return; // cambiata un'impostazione della finestra, o niente
    uint64_t seq = winsShare(changed);
    for (size_t i = 0, e; (e = changed.find("\r\n", i)) != std::string::npos; i = e + 2)
        UI.setSeq[changed.substr(i, changed.find('=', i) - i)] = seq;
}

static void settingsSave() {
    appSettingsSaving();
    std::string shared, d = settingsText(&shared);
    if (UI.setRead) { settingsShare(shared); saveDataAsync(L"impostazioni.txt", std::move(d)); return; }
    for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) {
        std::string line = d.substr(i, e - i);
        if (UI.setStart.find("\r\n" + line + "\r\n") != std::string::npos) continue; // come all'avvio
        std::string key = line.substr(0, line.find('='));
        if (std::find(UI.setEarly.begin(), UI.setEarly.end(), key) == UI.setEarly.end()) UI.setEarly.push_back(key);
    }
}

// Applica le righe lette (il file, o quelle arrivate da un'altra finestra): le chiavi del motore qui,
// le altre all'app (appSettingsApply). true se il carattere è cambiato (va ricreato)
static bool settingsApply(const std::vector<std::wstring>& lines) {
    int px = F.px;
    std::wstring face = F.face;
    for (const std::wstring& l : lines) {
        size_t eq = l.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = l.substr(0, eq), v = l.substr(eq + 1);
        if (k == L"dimensione") { int n = _wtoi(v.c_str()); if (n >= ui::FONT_MIN && n <= ui::FONT_MAX) px = n; }
        else if (k == L"carattere") { if (!v.empty() && v.size() < LF_FACESIZE) face = v; }
        else if (k == L"tema") {
            for (int t = 0; t < THEME_COUNT; t++) if (v == kThemeKeys[t]) UI.theme = t;
        }
        else if (k == L"animazioni") UI.animations = v != L"0";
        else if (k == L"barra_laterale") UI.sidebar.visible = v != L"0";
        else if (k == L"barra_laterale_larghezza") { // oltre COL_MAX, un numero scritto a mano sbagliato
            int n = _wtoi(v.c_str());
            if (n >= (int)ui::SIDE_MIN && n <= (int)ui::COL_MAX) UI.sidebar.width = (float)n;
        }
        else if (k == L"aggiornamenti") UI.updAuto = v != L"0";
        else if (k == L"aggiornamenti_beta") UI.updBeta = v == L"1" ? 1 : v == L"0" ? 0 : -1;
        else if (k == L"aggiornamenti_ultimo") UI.updLast = _wtoi64(v.c_str());
        else appSettingsApply(k, v);
    }
    bool changed = px != F.px || face != F.face;
    F.px = px;
    F.face = face;
    return changed;
}

// impostazioni.txt letto (o non letto: lines vuoto): i valori del file, con sopra quelli cambiati
// dall'utente prima del suo arrivo. Da qui settingsSave scrive il file. true se il carattere è
// cambiato (va ricreato)
static bool settingsLoaded(const std::vector<std::wstring>& lines) {
    UI.setRead = true;
    std::vector<std::wstring> early; // prima di settingsApply, che li sovrascrive
    if (!UI.setEarly.empty()) {
        std::string d = settingsText();
        for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) {
            std::string line = d.substr(i, e - i);
            if (std::find(UI.setEarly.begin(), UI.setEarly.end(), line.substr(0, line.find('='))) != UI.setEarly.end())
                early.push_back(fromUtf8(line));
        }
    }
    bool font = settingsApply(lines);
    UI.setShared.clear();
    settingsText(&UI.setShared); // come le altre finestre: dal file (le chiavi cambiate prima, sotto, partono)
    if (!early.empty()) {
        font = settingsApply(early) || font;
        settingsSave();
    }
    UI.setEarly.clear();
    std::string().swap(UI.setStart);
    return font;
}

static void tipHide(); // core/tooltip.cpp, dopo (la sua struttura vuole i campi dell'app)

// WM_APP_SETTINGS (core/loop.cpp, uiWndProc): le impostazioni cambiate in un'altra finestra del
// processo (settingsShare). Non si salvano: impostazioni.txt l'ha già scritto quella finestra. seq è il
// numero d'ordine del cambio (winsShare): una riga di una chiave cambiata qui dopo (UI.setSeq) è più
// vecchia e si salta, così la stessa impostazione cambiata insieme in due finestre finisce uguale in
// tutte e due. Qui carattere e tema; quello che si portano dietro le chiavi dell'app, come quando
// l'utente le cambia qui, lo fa l'app (appSettingsOtherBefore, appSettingsOther)
static void settingsFromOther(std::string* s, uint64_t seq) {
    std::vector<std::wstring> lines;
    for (size_t i = 0, e; (e = s->find("\r\n", i)) != std::string::npos; i = e + 2) {
        auto mine = UI.setSeq.find(s->substr(i, s->find('=', i) - i));
        if (mine == UI.setSeq.end() || mine->second < seq) lines.push_back(fromUtf8(s->substr(i, e - i)));
    }
    delete s;
    if (!UI.setRead) // il file letto dopo può essere più vecchio: queste valgono sopra (settingsLoaded)
        for (const std::wstring& l : lines) {
            std::string k = toUtf8(l.substr(0, l.find(L'=')));
            if (std::find(UI.setEarly.begin(), UI.setEarly.end(), k) == UI.setEarly.end()) UI.setEarly.push_back(k);
        }
    int theme = UI.theme;
    appSettingsOtherBefore();
    bool font = settingsApply(lines);
    UI.setShared.clear();
    settingsText(&UI.setShared); // arrivano solo le righe cambiate: le altre restano quelle di qui
    // Un menu o un tooltip aperti qui mostrerebbero il prima: si chiudono, come quando l'utente fa altro
    if (font || UI.theme != theme) { menuClose(); tipHide(); }
    if (font) fontCreate(UI.scale);
    if (UI.theme != theme) themeApply();
    appSettingsOther(font);
    UI.dirty = true;
}

// Ctrl +/−: dimensione del testo; delta 0 = predefinita. La mette l'app (appFontSize), che sa cosa
// tenere in vista
static void fontSizeStep(int delta) {
    int px = delta ? std::min(ui::FONT_MAX, std::max(ui::FONT_MIN, F.px + delta)) : ui::FONT_PX;
    if (px == F.px) return;
    appFontSize(px);
    wchar_t b[48];
    _snwprintf(b, 47, L"Testo %d px%s", px, px == ui::FONT_PX ? L" (predefinito)" : L"");
    b[47] = 0;
    notice(b, true);
    settingsSave();
    UI.dirty = true;
}
