// [z]f — integrazione con Windows: [z]f al posto di Explorer per aprire cartelle e unità.
//
// Tutto in HKCU (solo l'utente corrente, nessun permesso di amministratore):
//   Classes\Directory\shell, Classes\Drive\shell  → verbo "z-f" reso predefinito
//       (doppio clic sulle cartelle del desktop, programmi che aprono una cartella con ShellExecute)
//   Classes\CompressedFolder\shell → lo stesso verbo per gli zip: è la classe con cui Windows li
//       apre in Esplora file (cartella compressa). Se gli zip sono associati a un altro programma
//       (7-Zip, WinRAR) la classe non si usa e il verbo resta lì inerte
//   Classes\CLSID\{52205fd8-…}\shell\opennewwindow\command → Win+E e avvio di explorer.exe
// Il verbo "open" di Windows non viene toccato, né la classe Folder (Cestino, Pannello di
// controllo e simili restano a Explorer). Prima di scrivere si salvano i valori che c'erano in
// HKCU\Software\z-f\Ripristino; disattivando si torna esattamente allo stato precedente.
// Non sostituisce: i dialoghi Apri/Salva, e "Mostra nella cartella" dei programmi che parlano
// direttamente con Explorer (SHOpenFolderAndSelectItems).
// In fondo, a parte: la voce di HKCU\...\Run che avvia l'icona del launcher a ogni accesso a Windows.

static const wchar_t* kVerb = L"z-f";
static const wchar_t* kWinEKey = L"Software\\Classes\\CLSID\\{52205fd8-5dfb-447d-801a-d0b52f2e83e1}";
static const wchar_t* kWinECmd = L"Software\\Classes\\CLSID\\{52205fd8-5dfb-447d-801a-d0b52f2e83e1}\\shell\\opennewwindow\\command";
static const wchar_t* kBackup = L"Software\\z-f\\Ripristino";
static const wchar_t* kShellKeys[3] = { L"Software\\Classes\\Directory\\shell", L"Software\\Classes\\Drive\\shell",
                                        L"Software\\Classes\\CompressedFolder\\shell" };
static const wchar_t* kBackupNames[3] = { L"Directory", L"Drive", L"CompressedFolder" };
static const int kShellZip = 2; // gli zip: aggiunti nella 1.0.0-beta.6, prima l'integrazione non li aveva

static bool regGet(const wchar_t* sub, const wchar_t* name, std::wstring& out) {
    DWORD size = 0;
    if (RegGetValueW(HKEY_CURRENT_USER, sub, name, RRF_RT_REG_SZ, nullptr, nullptr, &size) != ERROR_SUCCESS) return false;
    std::wstring b(size / sizeof(wchar_t) + 1, L'\0');
    size = (DWORD)(b.size() * sizeof(wchar_t));
    if (RegGetValueW(HKEY_CURRENT_USER, sub, name, RRF_RT_REG_SZ, nullptr, &b[0], &size) != ERROR_SUCCESS) return false;
    out.assign(b.c_str());
    return true;
}

static bool regSet(const wchar_t* sub, const wchar_t* name, const std::wstring& v) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, sub, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS) return false;
    LONG r = RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(k);
    return r == ERROR_SUCCESS;
}

static std::wstring zfCommand(bool withArg) {
    std::wstring c = L"\"" + exePath() + L"\"";
    return withArg ? c + L" \"%1\"" : c;
}

// Transizione dal vecchio nome (zx, fino alla 0.15): l'integrazione scritta da zx si toglie,
// rimettendo i valori che c'erano prima, prima di scrivere o togliere quella di [z]f. zx scriveva
// solo cartelle e unità (le prime due chiavi).
static void cleanupLegacyZx() {
    const wchar_t* oldBackup = L"Software\\zx\\Ripristino";
    std::wstring v;
    bool wasOn = regGet(kShellKeys[0], nullptr, v) && v == L"zx";
    for (int i = 0; i < 2; i++) {
        std::wstring verb = std::wstring(kShellKeys[i]) + L"\\zx";
        RegDeleteTreeW(HKEY_CURRENT_USER, verb.c_str());
        RegDeleteKeyW(HKEY_CURRENT_USER, verb.c_str());
        std::wstring cur, prev;
        if (regGet(kShellKeys[i], nullptr, cur) && cur == L"zx") {
            if (regGet(oldBackup, kBackupNames[i], prev)) regSet(kShellKeys[i], nullptr, prev);
            else RegDeleteKeyValueW(HKEY_CURRENT_USER, kShellKeys[i], nullptr);
        }
    }
    if (wasOn) {
        std::wstring had, cmd, de;
        if (regGet(oldBackup, L"WinE", had)) {
            RegDeleteKeyValueW(HKEY_CURRENT_USER, kWinECmd, nullptr);
            RegDeleteKeyValueW(HKEY_CURRENT_USER, kWinECmd, L"DelegateExecute");
            if (regGet(oldBackup, L"WinE.command", cmd)) regSet(kWinECmd, nullptr, cmd);
            if (regGet(oldBackup, L"WinE.DelegateExecute", de)) regSet(kWinECmd, L"DelegateExecute", de);
        } else {
            RegDeleteTreeW(HKEY_CURRENT_USER, kWinEKey);
            RegDeleteKeyW(HKEY_CURRENT_USER, kWinEKey);
        }
    }
    RegDeleteTreeW(HKEY_CURRENT_USER, oldBackup);
    RegDeleteKeyW(HKEY_CURRENT_USER, oldBackup);
    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\zx"); // solo se vuota
}

// Il verbo di [z]f è il predefinito nella chiave i; otherExe: col comando di un altro eseguibile
static bool verbIsOurs(int i, bool& otherExe) {
    std::wstring v, cmd;
    std::wstring sub = std::wstring(kShellKeys[i]) + L"\\z-f\\command";
    if (!regGet(kShellKeys[i], nullptr, v) || v != kVerb || !regGet(sub.c_str(), nullptr, cmd)) return false;
    otherExe = _wcsicmp(cmd.c_str(), zfCommand(true).c_str()) != 0;
    return true;
}

// 0 = Explorer, 1 = [z]f (questo eseguibile), 2 = [z]f ma un altro eseguibile (es. z-f-dev, o il
// vecchio zx), 3 = [z]f ma senza gli zip (attivato prima della 1.0.0-beta.6): un clic li aggiunge
static int defaultState() {
    std::wstring v;
    if (regGet(kShellKeys[0], nullptr, v) && v == L"zx") return 2; // integrazione del vecchio zx
    bool other = false, zipOther = false;
    if (!verbIsOurs(0, other)) return 0;
    if (other) return 2;
    return verbIsOurs(kShellZip, zipOther) && !zipOther ? 1 : 3;
}

static void notifyAssocChanged() {
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr); // Explorer rilegge le associazioni
}

// La build di prova non scrive nel registro. Verbo e chiave di ripristino sono quelli di z-f.exe
// (ZF_ID non li cambia: Windows ha un solo "al posto di Explorer"): registrerebbe z-f-dev.exe al
// posto di z-f.exe, o spegnendolo toglierebbe l'integrazione di chi usa [z]f
#ifdef ZF_DEV
static constexpr bool kDefaultLocked = true;
#else
static constexpr bool kDefaultLocked = false;
#endif

static bool setDefault(bool on) {
    if (kDefaultLocked) return false; // anche con --predefinito
    // Senza il percorso dell'exe il comando sarebbe "" "%1": tutte le cartelle smetterebbero di aprirsi
    if (on && exePath().empty()) return false;
    bool ok = true;
    cleanupLegacyZx();
    if (on) {
        bool already = defaultState() != 0; // già attivo (anche da un altro exe): il backup c'è già
        for (int i = 0; i < 3; i++) {
            // Si salva solo ciò che non è nostro: con [z]f già attivo può restare la chiave degli zip
            std::wstring prev;
            if (regGet(kShellKeys[i], nullptr, prev) && prev != kVerb) regSet(kBackup, kBackupNames[i], prev);
            std::wstring verb = std::wstring(kShellKeys[i]) + L"\\z-f";
            ok &= regSet(verb.c_str(), nullptr, L"Apri in [z]f");
            ok &= regSet((verb + L"\\command").c_str(), nullptr, zfCommand(true));
            ok &= regSet(kShellKeys[i], nullptr, kVerb);
        }
        if (!already) {
            HKEY k;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, kWinEKey, 0, KEY_READ, &k) == ERROR_SUCCESS) { // personalizzato da prima
                RegCloseKey(k);
                std::wstring cmd, de;
                regSet(kBackup, L"WinE", L"1");
                if (regGet(kWinECmd, nullptr, cmd)) regSet(kBackup, L"WinE.command", cmd);
                if (regGet(kWinECmd, L"DelegateExecute", de)) regSet(kBackup, L"WinE.DelegateExecute", de);
            }
        }
        ok &= regSet(kWinECmd, nullptr, zfCommand(false));
        ok &= regSet(kWinECmd, L"DelegateExecute", L""); // vuoto: Windows esegue il comando invece di Explorer
    } else {
        bool wasOn = defaultState() != 0;
        for (int i = 0; i < 3; i++) {
            std::wstring verb = std::wstring(kShellKeys[i]) + L"\\z-f";
            RegDeleteTreeW(HKEY_CURRENT_USER, verb.c_str());
            RegDeleteKeyW(HKEY_CURRENT_USER, verb.c_str());
        }
        // Se [z]f non era attivo, il resto appartiene a qualcun altro (un altro file manager): non si tocca
        if (!wasOn) { notifyAssocChanged(); return true; }
        for (int i = 0; i < 3; i++) {
            std::wstring cur, prev; // non scritta da [z]f (gli zip, se attivato prima della 1.0.0-beta.6): non si tocca
            if (!regGet(kShellKeys[i], nullptr, cur) || cur != kVerb) continue;
            if (regGet(kBackup, kBackupNames[i], prev)) regSet(kShellKeys[i], nullptr, prev);
            else RegDeleteKeyValueW(HKEY_CURRENT_USER, kShellKeys[i], nullptr); // il valore predefinito non c'era
        }
        std::wstring had, cmd, de;
        if (regGet(kBackup, L"WinE", had)) {
            RegDeleteKeyValueW(HKEY_CURRENT_USER, kWinECmd, nullptr);
            RegDeleteKeyValueW(HKEY_CURRENT_USER, kWinECmd, L"DelegateExecute");
            if (regGet(kBackup, L"WinE.command", cmd)) regSet(kWinECmd, nullptr, cmd);
            if (regGet(kBackup, L"WinE.DelegateExecute", de)) regSet(kWinECmd, L"DelegateExecute", de);
        } else {
            RegDeleteTreeW(HKEY_CURRENT_USER, kWinEKey); // non esisteva: si toglie tutto
            RegDeleteKeyW(HKEY_CURRENT_USER, kWinEKey);
        }
        RegDeleteTreeW(HKEY_CURRENT_USER, kBackup);
        RegDeleteKeyW(HKEY_CURRENT_USER, kBackup);
        RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\z-f"); // solo se vuota
        ok = defaultState() == 0;
    }
    notifyAssocChanged();
    return ok;
}

// Scrittura del registro e SHChangeNotify (che avvisa Explorer e può aspettarlo) su un thread. Una
// alla volta nel processo, da qualsiasi finestra: il registro è uno
static volatile LONG g_defaultBusy = 0;

struct DefaultJob { HWND hwnd; bool on; }; // la finestra che aspetta l'esito: il thread non legge A

static void defaultRun(std::unique_ptr<DefaultJob> p) {
    DefaultJob j = *p;
    p.reset();
    double t0 = nowMs();
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // SHChangeNotify
    bool ok = setDefault(j.on);
    if (SUCCEEDED(co)) CoUninitialize();
    hitchLog("al posto di Explorer", j.on, nowMs() - t0); // raro: il tempo si registra sempre
    InterlockedExchange(&g_defaultBusy, 0); // qui e non all'esito: la finestra può chiudersi prima
    // A tutte le finestre, che rileggono l'interruttore (una può aver avuto "Modifica del registro in
    // corso"); l'avviso dell'esito solo a chi l'ha chiesto (bit 1 di lParam)
    winsEach([&](HWND h, const std::shared_ptr<WinLive>&) {
        PostMessageW(h, WM_APP_DEFAULT, j.on, (ok ? 1 : 0) | (h == j.hwnd ? 2 : 0));
    });
}

static void toggleDefault() {
    if (kDefaultLocked) { notice(L"Nella build di prova l'interruttore non cambia il registro: lo cambia z-f.exe", true); return; }
    // Il secondo clic (anche da un'altra finestra) non cambia niente, e lo dice (DESIGN §7, "Avvisi")
    if (InterlockedCompareExchange(&g_defaultBusy, 1, 0)) { notice(L"Modifica del registro in corso", true); return; }
    bool on = defaultState() != 1; // lettura del registro: microsecondi
    std::unique_ptr<DefaultJob> j(new DefaultJob{ A.hwnd, on });
    if (workStart<defaultRun>(j)) return;
    InterlockedExchange(&g_defaultBusy, 0);
    notice(L"Impossibile modificare il registro", false);
}

// Esito di toggleDefault (WM_APP_DEFAULT)
static void onDefaultDone(bool on, bool ok) {
    if (!ok) notice(L"Impossibile modificare il registro", false);
    else notice(on ? L"[z]f apre cartelle, unità e zip al posto di Explorer (anche Win+E)" : L"Ripristinato Explorer", true);
}

// --- L'icona all'avvio di Windows (opzione "Icona di [z]f all'avvio di Windows", DESIGN §7, "Launcher") --------
// Una voce di HKCU\...\Run con `z-f.exe --icona`: Windows la avvia a ogni accesso. La voce è lo stato
// dell'opzione (niente in impostazioni.txt): si legge all'apertura del pannello. La build di prova scrive
// in una chiave di prova che Windows non legge (come kDefaultLocked, ma qui si può provare davvero)
// kIconAutoShown: il launcher non esce con la 1.0.0-beta.14 (scelta di Zyruel al rilascio): l'opzione,
// l'unico modo di accenderlo dall'interfaccia, si vede solo nella build di prova. Il codice resta
#ifdef ZF_DEV
static const wchar_t* kRunKey = L"Software\\" ZF_ID L"\\ProvaRun";
static constexpr bool kIconAutoTest = true;
static constexpr bool kIconAutoShown = true;
#else
static const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static constexpr bool kIconAutoTest = false;
static constexpr bool kIconAutoShown = false;
#endif

static std::wstring iconRunCommand() { return L"\"" + exePath() + L"\" --icona"; }

// 0 = spenta, 1 = accesa (questo eseguibile), 2 = accesa ma con un altro eseguibile (un [z]f spostato o
// un'altra copia): un clic la assegna a questo
static int iconAutoState() {
    std::wstring v;
    if (!regGet(kRunKey, ZF_ID, v)) return 0;
    return _wcsicmp(v.c_str(), iconRunCommand().c_str()) == 0 ? 1 : 2;
}

static bool iconAutoSet(bool on) {
    if (!on) { // senza la voce Windows risponde "non trovata": è già com'è voluto
        LONG r = RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, ZF_ID);
        return r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND || r == ERROR_PATH_NOT_FOUND;
    }
    if (exePath().empty()) return false; // senza il percorso la voce non avvierebbe niente
    return regSet(kRunKey, ZF_ID, iconRunCommand());
}

static volatile LONG g_iconAutoBusy = 0;

struct IconAutoJob { HWND hwnd; bool on; };

static void iconAutoRun(std::unique_ptr<IconAutoJob> p) {
    IconAutoJob j = *p;
    p.reset();
    double t0 = nowMs();
    bool ok = iconAutoSet(j.on), started = true;
    if (ok) { if (j.on) started = iconStart(); else iconStop(); } // accesa parte subito, spenta si toglie subito (e aspettano)
    hitchLog("icona all'avvio di Windows", j.on, nowMs() - t0); // raro: il tempo si registra sempre
    InterlockedExchange(&g_iconAutoBusy, 0);
    winsEach([&](HWND h, const std::shared_ptr<WinLive>&) {
        PostMessageW(h, WM_APP_ICONAUTO, j.on, (ok ? 1 : 0) | (h == j.hwnd ? 2 : 0) | (started ? 0 : 4));
    });
}

static void toggleIconAuto() {
    if (InterlockedCompareExchange(&g_iconAutoBusy, 1, 0)) { notice(L"Modifica del registro in corso", true); return; }
    bool on = iconAutoState() != 1; // lettura del registro: microsecondi; con un altro eseguibile il clic lo assegna a questo
    std::unique_ptr<IconAutoJob> j(new IconAutoJob{ A.hwnd, on });
    if (workStart<iconAutoRun>(j)) return;
    InterlockedExchange(&g_iconAutoBusy, 0);
    notice(L"Impossibile modificare il registro", false);
}

// Esito di toggleIconAuto (WM_APP_ICONAUTO); notStarted: la voce è scritta ma l'icona non è comparsa
static void onIconAutoDone(bool on, bool ok, bool notStarted) {
    if (!ok) notice(L"Impossibile modificare il registro", false);
    else if (notStarted) notice(L"Icona di [z]f non partita (la voce di avvio è scritta: parte al prossimo accesso)", false);
    else notice(on ? L"Icona di [z]f accesa a ogni avvio di Windows" : L"Icona di [z]f tolta dall'avvio di Windows", true);
}
