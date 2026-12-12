// Prova di app\z-f\runcmd.cpp (l'analisi di ciò che "Vai a" esegue), senza schermo: include il file vero,
// con le sole tre funzioni di app.cpp e listing.cpp che usa (copiate qui sotto: expandEnvVars,
// joinPath, longPath). Crea una cartella di prova nel Temp, la prova è una tabella testo → cosa si
// esegue e con quali parametri; esce con 1 se un caso non torna.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\vai-a-esegue-prova.cpp user32.lib advapi32.lib'
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>

// --- da app.cpp e listing.cpp (copiate) ----------------------------------------------------------
static std::wstring expandEnvVars(const std::wstring& p) {
    if (p.find(L'%') == std::wstring::npos) return p;
    wchar_t buf[2048];
    DWORD n = ExpandEnvironmentStringsW(p.c_str(), buf, 2048);
    return n && n <= 2048 ? std::wstring(buf) : p;
}
static std::wstring envVar(const wchar_t* name) {
    DWORD n = GetEnvironmentVariableW(name, nullptr, 0);
    if (!n) return {};
    std::wstring v(n, L'\0');
    DWORD got = GetEnvironmentVariableW(name, &v[0], n);
    v.resize(got < n ? got : 0);
    return v;
}
static std::wstring joinPath(const std::wstring& dir, const wchar_t* name) {
    if (dir.empty()) return name;
    if (dir.back() == L'\\') return dir + name;
    return dir + L'\\' + name;
}
static std::wstring longPath(const std::wstring& p) {
    if (p.size() >= 2 && p[0] == L'\\' && p[1] == L'\\') {
        if (p.size() >= 4 && (p[2] == L'?' || p[2] == L'.')) return p;
        return L"\\\\?\\UNC\\" + p.substr(2);
    }
    return L"\\\\?\\" + p;
}

#include "../app/z-f/runcmd.cpp"

static int fails = 0;

// want: il file che si deve eseguire ("" se niente), params: i parametri attesi
static void caso(const std::wstring& text, const std::wstring& cwd, const std::wstring& want, const std::wstring& params = L"") {
    std::wstring prog, par;
    bool ok = runAnalyze(text, cwd, prog, par);
    bool good = want.empty() ? !ok : (ok && !_wcsicmp(prog.c_str(), want.c_str()) && par == params);
    if (!good) fails++;
    // Una riga sola, scritta in UTF-8 (la console di Windows non lo è, ma Bash sì)
    std::wstring riga = std::wstring(good ? L"ok        " : L"SBAGLIATO ") + L"[" + text + L"] -> " +
                        (ok ? L"[" + prog + L"] parametri [" + par + L"]" : std::wstring(L"niente"));
    if (!good) riga += L"   (atteso: " + (want.empty() ? std::wstring(L"niente") : want + L" + [" + params + L"]") + L")";
    char u[4096];
    int n = WideCharToMultiByte(CP_UTF8, 0, riga.c_str(), (int)riga.size(), u, sizeof(u) - 2, nullptr, nullptr);
    u[n] = '\n'; u[n + 1] = 0;
    fputs(u, stdout);
}

static void scrivi(const std::wstring& p, const char* t = "x") {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD n;
    if (h != INVALID_HANDLE_VALUE) { WriteFile(h, t, (DWORD)strlen(t), &n, nullptr); CloseHandle(h); }
}

int main() {
    wchar_t tmp[MAX_PATH], win[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    GetWindowsDirectoryW(win, MAX_PATH);
    std::wstring T = std::wstring(tmp) + L"z-f-prova-vai-a-esegue", W = win, S = W + L"\\System32";
    CreateDirectoryW(T.c_str(), nullptr);
    CreateDirectoryW((T + L"\\cartella").c_str(), nullptr);
    CreateDirectoryW((T + L"\\dir con spazi").c_str(), nullptr);
    scrivi(T + L"\\prova.bat", "@echo off\r\n");
    scrivi(T + L"\\file con spazi.txt");
    scrivi(T + L"\\dir con spazi\\x.bat", "@echo off\r\n");
    scrivi(T + L"\\app.exe");           // un file con ".exe" accanto a una cartella "appunti" che si sta scrivendo
    CreateDirectoryW((T + L"\\appunti").c_str(), nullptr);

    wprintf(L"cartella di prova: %ls\n\n", T.c_str());
    // percorsi assoluti
    caso(W + L"\\notepad.exe", T, W + L"\\notepad.exe");
    caso(W + L"\\notepad.exe -v x", T, W + L"\\notepad.exe", L"-v x");
    caso(L"\"" + W + L"\\notepad.exe\" a  b", T, W + L"\\notepad.exe", L"a  b");
    caso(L"%WINDIR%\\notepad.exe", T, W + L"\\notepad.exe");
    caso(T + L"\\dir con spazi\\x.bat -v", T, T + L"\\dir con spazi\\x.bat", L"-v");   // spazi senza virgolette
    caso(T + L"\\file con spazi.txt", T, T + L"\\file con spazi.txt");
    // nomi: cartella aperta, PATH, PATHEXT
    caso(L"notepad", T, S + L"\\notepad.exe");
    caso(L"cmd /k dir", T, S + L"\\cmd.exe", L"/k dir");
    caso(L"prova.bat", T, T + L"\\prova.bat");
    caso(L"prova.bat x y", T, T + L"\\prova.bat", L"x y");
    caso(L"prova.bat   x  y", T, T + L"\\prova.bat", L"x  y");    // spazi doppi: un taglio per gruppo
    caso(L"cmd /c a b c d e f g h i j k l m n o p q r", T, S + L"\\cmd.exe", L"/c a b c d e f g h i j k l m n o p q r"); // oltre 16 tagli: il primo elemento si prova sempre
    caso(L".\\prova.bat", T, T + L"\\prova.bat");
    caso(L"file con spazi.txt", T, T + L"\\file con spazi.txt");
    caso(L"cartella\\..\\prova.bat", T, T + L"\\prova.bat");
    caso(L"prova.bat", L"", L"");                       // in uno zip o in Questo PC: niente cartella
    // niente da eseguire: cartelle, testo che si sta scrivendo
    caso(L"cartella", T, L"");
    caso(W, T, L"");
    caso(L"C:\\", T, L"");
    caso(T + L"\\appunti", T, L"");                      // la cartella, non app.exe
    caso(T + L"\\app", T, L"");                          // con un percorso niente ".exe" indovinato
    caso(S + L"\\cmd", T, L"");
    caso(W + L"\\notepa", T, L"");
    caso(L"inesistente", T, L"");
    caso(L"dl", T, L"");
    caso(L"", T, L"");
    caso(L"\"", T, L"");
    caso(L"a*b?", T, L"");
    // App Paths (dipende dal PC: solo si guarda)
    { std::wstring p, q; bool ok = runAnalyze(L"chrome", T, p, q); wprintf(L"(non conta) chrome: %ls\n", ok ? p.c_str() : L"niente"); }

    // Il caso peggiore: 16 prove a vuoto (nome inesistente con molte parole). Prima chiamata a freddo, poi la media
    {
        std::wstring p, q, peggio = L"zzqq a b c d e f g h i j k l m n o p q r s";
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&a);
        runAnalyze(peggio, T, p, q);
        QueryPerformanceCounter(&b);
        double freddo = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart;
        QueryPerformanceCounter(&a);
        for (int i = 0; i < 100; i++) runAnalyze(peggio, T, p, q);
        QueryPerformanceCounter(&b);
        wprintf(L"\ncaso peggiore (16 prove a vuoto): a freddo %.2f ms, a regime %.3f ms\n", freddo, (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 100);
        runAnalyze(L"notepad", T, p, q);
        QueryPerformanceCounter(&a);
        for (int i = 0; i < 100; i++) runAnalyze(L"dl", T, p, q);
        QueryPerformanceCounter(&b);
        wprintf(L"una parola (dl): a regime %.3f ms\n", (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 100);
    }

    DeleteFileW((T + L"\\prova.bat").c_str());
    DeleteFileW((T + L"\\file con spazi.txt").c_str());
    DeleteFileW((T + L"\\dir con spazi\\x.bat").c_str());
    DeleteFileW((T + L"\\app.exe").c_str());
    RemoveDirectoryW((T + L"\\cartella").c_str());
    RemoveDirectoryW((T + L"\\dir con spazi").c_str());
    RemoveDirectoryW((T + L"\\appunti").c_str());
    RemoveDirectoryW(T.c_str());
    wprintf(L"\n%d casi sbagliati\n", fails);
    fflush(stdout);
    return fails ? 1 : 0;
}
