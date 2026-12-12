// [z]f — file e comandi scritti in "Vai a": cosa si esegue e con quali parametri.
//
// Come Esegui di Windows: il testo scritto è un file (con i parametri) o un comando (`notepad`,
// `cmd /k dir`). Tocca disco e registro, quindi si usa solo da un thread. Senza lo stato della
// finestra, così lo prova anche prove\vai-a-esegue-prova.cpp. Vuole expandEnvVars e joinPath
// (app.cpp) e longPath (listing.cpp).

// Il percorso con "." e ".." risolti (\\?\ non lo fa: ".\tool.exe" non si troverebbe)
static std::wstring runFull(const std::wstring& p) {
    wchar_t buf[2048];
    DWORD n = GetFullPathNameW(p.c_str(), 2048, buf, nullptr);
    return n && n < 2048 ? std::wstring(buf) : p;
}

// 0 non c'è, 1 file, 2 cartella; p assoluto e normalizzato (runFull)
static int runKind(const std::wstring& p) {
    DWORD a = GetFileAttributesW(longPath(p).c_str());
    return a == INVALID_FILE_ATTRIBUTES ? 0 : (a & FILE_ATTRIBUTE_DIRECTORY) ? 2 : 1;
}

// App Paths: il programma che la shell trova per nome anche fuori dal PATH (`chrome`, `winword`)
static std::wstring runAppPaths(std::wstring name) {
    if (name.size() < 4 || _wcsicmp(name.c_str() + name.size() - 4, L".exe")) name += L".exe";
    std::wstring key = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\" + name;
    for (HKEY root : { HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE }) {
        wchar_t buf[2048];
        DWORD sz = sizeof(buf);
        if (RegGetValueW(root, key.c_str(), nullptr, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, nullptr, buf, &sz) != ERROR_SUCCESS) continue;
        std::wstring p = buf;
        while (!p.empty() && p.back() == L'"') p.pop_back();
        if (!p.empty() && p[0] == L'"') p.erase(0, 1);
        p = runFull(p);
        if (runKind(p) == 1) return p;
    }
    return L"";
}

// Il file che il nome o il percorso `prog` indica: 0 niente, 1 trovato (in out il percorso completo),
// 2 è una cartella. Con un percorso il file deve esistere così com'è (senza ".exe" indovinato: "C:\x\app"
// può essere la cartella app\ che si sta scrivendo); un nome senza percorso si cerca nella cartella
// aperta (com'è scritto), poi nel PATH (con le estensioni di PATHEXT) e in App Paths
static int runResolve(std::wstring prog, const std::wstring& cwd, std::wstring& out) {
    for (wchar_t& c : prog) if (c == L'/') c = L'\\';
    if (prog.empty() || prog.find_first_of(L"*?<>|\"") != std::wstring::npos) return 0;
    bool hasPath = prog.find_first_of(L"\\:") != std::wstring::npos;
    if (hasPath) {
        bool abs = (prog.size() >= 2 && prog[1] == L':') || prog[0] == L'\\';
        if (!abs && cwd.empty()) return 0;
        std::wstring full = runFull(abs ? prog : joinPath(cwd, prog.c_str()));
        int k = runKind(full);
        if (k == 1) out = full;
        return k;
    }
    if (!cwd.empty()) {
        std::wstring full = joinPath(cwd, prog.c_str());
        int k = runKind(full);
        if (k == 1) { out = full; return 1; }
        if (k == 2) return 2;
    }
    // Un comando non ha spazi nel nome: con gli spazi (i tagli a ritroso di un testo con parametri) PATH e
    // App Paths non si cercano, sono la parte cara (una decina di ms a parola)
    if (prog.find(L' ') != std::wstring::npos) return 0;
    // Solo le cartelle del PATH, e in fondo quelle di Windows (Esegui le trova anche con un PATH vuoto o
    // rovinato): con il percorso nullo SearchPathW guarderebbe prima la cartella di z-f.exe e quella
    // corrente del processo (un cmd.exe scaricato accanto a z-f.exe passerebbe davanti a quello di Windows)
    std::wstring path = envVar(L"PATH");
    auto addDir = [&](UINT (WINAPI *get)(LPWSTR, UINT)) {
        wchar_t d[MAX_PATH];
        UINT dn = get(d, MAX_PATH);
        if (!dn || dn >= MAX_PATH) return;
        if (!path.empty()) path += L';';
        path += d;
    };
    addDir(GetSystemDirectoryW);
    addDir(GetWindowsDirectoryW);
    // Il risultato vale solo se ci sta: se no SearchPathW dà la misura che servirebbe e il buffer resta da scrivere
    auto search = [&](const wchar_t* ext) {
        wchar_t buf[MAX_PATH];
        DWORD n = SearchPathW(path.c_str(), prog.c_str(), ext, MAX_PATH, buf, nullptr);
        if (!n || n >= MAX_PATH) return false;
        out = buf;
        return true;
    };
    if (prog.find(L'.') == std::wstring::npos) {
        wchar_t ext[256];
        DWORD n = GetEnvironmentVariableW(L"PATHEXT", ext, 256);
        std::wstring exts = n && n < 256 ? ext : L".COM;.EXE;.BAT;.CMD";
        for (size_t a = 0; a < exts.size();) {
            size_t b = exts.find(L';', a);
            std::wstring e = exts.substr(a, b == std::wstring::npos ? b : b - a);
            a = b == std::wstring::npos ? exts.size() : b + 1;
            if (!e.empty() && search(e.c_str())) return runKind(out) == 1 ? 1 : 0;
        }
    } else if (search(nullptr)) {
        return runKind(out) == 1 ? 1 : 0;
    }
    out = runAppPaths(prog);
    return out.empty() ? 0 : 1;
}

// Il testo scritto, diviso in programma e parametri come Esegui: tra virgolette il primo elemento;
// altrimenti il testo intero, poi sempre più corto a ogni spazio ("C:\Program Files\x\a.exe -v" è un
// percorso con un parametro). Vero se c'è qualcosa da eseguire; una cartella (il testo intero) no.
// slow: il testo o la cartella aperta sono su un'unità lenta (slowPath, chiesto dal thread UI): ogni
// taglio sarebbe una prova in rete, quindi solo il testo intero e il primo elemento, come per "\\"
static bool runAnalyze(const std::wstring& text, const std::wstring& cwd, std::wstring& prog, std::wstring& params,
                       bool slow = false) {
    std::wstring t = expandEnvVars(text);
    if (t.empty()) return false;
    struct Cand { std::wstring prog, params; };
    std::vector<Cand> cand;
    if (t[0] == L'"') {
        size_t e = t.find(L'"', 1);
        std::wstring rest = e == std::wstring::npos ? L"" : t.substr(e + 1);
        size_t a = rest.find_first_not_of(L' ');
        cand.push_back({ t.substr(1, e == std::wstring::npos ? e : e - 1), a == std::wstring::npos ? L"" : rest.substr(a) });
    } else {
        cand.push_back({ t, L"" });
        // I tagli: l'ultimo spazio di ogni gruppo di spazi, dal fondo
        std::vector<size_t> cuts;
        for (size_t i = t.size(); i-- > 0;)
            if (t[i] == L' ' && (i + 1 >= t.size() || t[i + 1] != L' ') && t.find_last_not_of(L' ', i) != std::wstring::npos)
                cuts.push_back(i);
        if (slow || (t.size() > 2 && (t[0] == L'\\' || t[0] == L'/') && (t[1] == L'\\' || t[1] == L'/') && t[2] != L'?')) {
            // Un percorso di rete, o testo e cartella su un'unità lenta (slow): un server spento fa
            // aspettare decine di secondi a prova, e slowPath vale solo sul thread UI. Il testo intero e il
            // taglio al primo spazio; con spazi nel percorso servono le virgolette
            size_t sp = t.find(L' ');
            cuts.clear();
            if (sp != std::wstring::npos) cuts.push_back(sp);
        } else if (cuts.size() > 15) { // le 14 più lunghe e il primo elemento: il comando si prova sempre
            size_t first = cuts.back();
            cuts.resize(14);
            cuts.push_back(first);
        }
        for (size_t i : cuts) {
            size_t e = t.find_last_not_of(L' ', i), a = t.find_first_not_of(L' ', i);
            if (e == std::wstring::npos) continue;
            cand.push_back({ t.substr(0, e + 1), a == std::wstring::npos ? L"" : t.substr(a) });
        }
    }
    for (size_t i = 0; i < cand.size(); i++) {
        std::wstring full;
        int k = runResolve(cand[i].prog, cwd, full);
        if (k == 2 && i == 0) return false; // il testo intero è una cartella: si naviga
        if (k != 1) continue;
        prog = full;
        params = cand[i].params;
        return true;
    }
    return false;
}
