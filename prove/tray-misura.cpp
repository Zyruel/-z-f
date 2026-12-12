// Quanto pesa un processo con la sola icona nell'area di notifica e un menu di Windows (prompt 031).
// Domanda: un processo "launcher" sempre acceso (o il processo unico che resta senza finestre) con
// Shell_NotifyIcon e TrackPopupMenu quanto costa in memoria, thread, handle e tempo, e quanto in più
// il menu con sottomenu e con le icone della shell?
// Modi (primo argomento):
//   solo    la finestra nascosta e l'icona, niente menu;
//   menu    in più il menu (12 voci, un sottomenu di 6, "Configurazione…", "Chiudi"), solo testo;
//   icone   come "menu", con l'icona della shell (SHGetFileInfo) bitmap accanto a ogni voce.
// Sequenza: icona aggiunta (tempo dalla creazione del processo), dopo 1,5 s la prima misura; nei modi
// con menu lo costruisce (tempo e memoria), lo mostra 1,2 s in basso a destra (misura a metà) e lo
// chiude con EndMenu; ultima misura; con "resta N" tiene l'icona N secondi per prove\memoria.ps1.
// Toglie l'icona (NIM_DELETE) prima di uscire. Non scrive nel registro.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\tray-misura.cpp user32.lib shell32.lib gdi32.lib psapi.lib'
// Uso: build\tray-misura.exe solo|menu|icone [resta N] [mostra]
// Senza "mostra" il menu si costruisce e si distrugge senza aprirlo (niente primo piano rubato).
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <string>

static double freq;
static double nowMs() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1000.0 / freq; }

enum { WM_TRAY = WM_APP + 1, ID_TIMER = 1, ID_CONF = 9001, ID_CHIUDI = 9002 };
static int g_mode = 0;      // 0 solo, 1 menu, 2 icone
static int g_stage = 0;
static int g_resta = 0;
static bool g_show = false; // "mostra": il menu si apre davvero (prende il primo piano per 1,2 s)
static HWND g_hwnd;
static double g_t0;
static NOTIFYICONDATAW g_nid;
static std::vector<HBITMAP> g_bmps;

static int threadCount() {
    int n = 0;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (s == INVALID_HANDLE_VALUE) return -1;
    THREADENTRY32 t = { sizeof(t) };
    DWORD me = GetCurrentProcessId();
    for (BOOL ok = Thread32First(s, &t); ok; ok = Thread32Next(s, &t)) if (t.th32OwnerProcessID == me) n++;
    CloseHandle(s);
    return n;
}

static void report(const char* what) {
    PROCESS_MEMORY_COUNTERS_EX pm = { sizeof(pm) };
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pm, sizeof(pm));
    DWORD handles = 0;
    GetProcessHandleCount(GetCurrentProcess(), &handles);
    HMODULE mods[512];
    DWORD need = 0;
    EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need);
    printf("%-34s privata %6.2f MB  working set %6.2f MB  thread %2d  handle %4lu  DLL %3lu\n", what,
           pm.PrivateUsage / 1048576.0, pm.WorkingSetSize / 1048576.0, threadCount(), handles,
           need / (DWORD)sizeof(HMODULE));
    fflush(stdout);
}

// L'icona della shell di un percorso come bitmap 32 bit (alpha premoltiplicata) per il menu
static HBITMAP shellBitmap(const wchar_t* path, DWORD attrs) {
    SHFILEINFOW fi = {};
    UINT flags = SHGFI_ICON | SHGFI_SMALLICON | (attrs ? SHGFI_USEFILEATTRIBUTES : 0);
    if (!SHGetFileInfoW(path, attrs, &fi, sizeof(fi), flags) || !fi.hIcon) return nullptr;
    int w = GetSystemMetrics(SM_CXSMICON), h = GetSystemMetrics(SM_CYSMICON);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(dc, bmp);
    DrawIconEx(dc, 0, 0, fi.hIcon, w, h, 0, nullptr, DI_NORMAL);
    SelectObject(dc, old);
    DeleteDC(dc);
    DestroyIcon(fi.hIcon);
    return bmp;
}

struct Voce { const wchar_t* nome; const wchar_t* percorso; DWORD attrs; };

static void addVoce(HMENU m, UINT id, const Voce& v) {
    MENUITEMINFOW mi = { sizeof(mi) };
    mi.fMask = MIIM_ID | MIIM_STRING;
    mi.wID = id;
    mi.dwTypeData = (LPWSTR)v.nome;
    if (g_mode == 2) {
        HBITMAP b = shellBitmap(v.percorso, v.attrs);
        if (b) { g_bmps.push_back(b); mi.fMask |= MIIM_BITMAP; mi.hbmpItem = b; }
    }
    InsertMenuItemW(m, GetMenuItemCount(m), TRUE, &mi);
}

// Percorsi che esistono su ogni Windows (nessun dato dell'utente)
static HMENU buildMenu() {
    static const Voce top[] = {
        { L"Windows", L"C:\\Windows", FILE_ATTRIBUTE_DIRECTORY },
        { L"System32", L"C:\\Windows\\System32", FILE_ATTRIBUTE_DIRECTORY },
        { L"Program Files", L"C:\\Program Files", FILE_ATTRIBUTE_DIRECTORY },
        { L"Blocco note", L"C:\\Windows\\System32\\notepad.exe", FILE_ATTRIBUTE_NORMAL },
        { L"Prompt dei comandi", L"C:\\Windows\\System32\\cmd.exe", FILE_ATTRIBUTE_NORMAL },
        { L"Calcolatrice", L"C:\\Windows\\System32\\calc.exe", FILE_ATTRIBUTE_NORMAL },
        { L"Paint", L"C:\\Windows\\System32\\mspaint.exe", FILE_ATTRIBUTE_NORMAL },
        { L"Esplora risorse", L"C:\\Windows\\explorer.exe", FILE_ATTRIBUTE_NORMAL },
        { L"Temp", L"C:\\Windows\\Temp", FILE_ATTRIBUTE_DIRECTORY },
        { L"Fonts", L"C:\\Windows\\Fonts", FILE_ATTRIBUTE_DIRECTORY },
        { L"Registro eventi", L"C:\\Windows\\System32\\eventvwr.msc", FILE_ATTRIBUTE_NORMAL },
        { L"Informazioni di sistema", L"C:\\Windows\\System32\\msinfo32.exe", FILE_ATTRIBUTE_NORMAL },
    };
    static const Voce sub[] = {
        { L"Cartella 1", L"C:\\Windows\\System32", FILE_ATTRIBUTE_DIRECTORY },
        { L"Cartella 2", L"C:\\Windows\\Fonts", FILE_ATTRIBUTE_DIRECTORY },
        { L"Programma 1", L"C:\\Windows\\System32\\notepad.exe", FILE_ATTRIBUTE_NORMAL },
        { L"Programma 2", L"C:\\Windows\\System32\\cmd.exe", FILE_ATTRIBUTE_NORMAL },
        { L"File 1", L"C:\\Windows\\win.ini", FILE_ATTRIBUTE_NORMAL },
        { L"File 2", L"C:\\Windows\\System32\\drivers\\etc\\hosts", FILE_ATTRIBUTE_NORMAL },
    };
    HMENU m = CreatePopupMenu();
    UINT id = 100;
    for (const Voce& v : top) addVoce(m, id++, v);
    HMENU s = CreatePopupMenu();
    for (const Voce& v : sub) addVoce(s, id++, v);
    AppendMenuW(m, MF_POPUP | MF_STRING, (UINT_PTR)s, L"Gruppo");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_CONF, L"Configurazione\u2026");
    AppendMenuW(m, MF_STRING, ID_CHIUDI, L"Chiudi");
    return m;
}

static void showMenu() {
    report("prima del menu");
    double a = nowMs();
    HMENU m = buildMenu();
    double b = nowMs();
    printf("menu costruito in %.2f ms (%d bitmap)\n", b - a, (int)g_bmps.size());
    report("menu costruito");
    if (!g_show) { // senza "mostra" non si prende il primo piano a chi sta lavorando
        DestroyMenu(m);
        for (HBITMAP bm : g_bmps) DeleteObject(bm);
        g_bmps.clear();
        report("dopo la distruzione del menu");
        return;
    }
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    SetForegroundWindow(g_hwnd); // senza, il menu non si chiude cliccando fuori (documentato per Shell_NotifyIcon)
    SetTimer(g_hwnd, ID_TIMER, 600, nullptr); // a metà: la misura; poi EndMenu
    g_stage = 10;
    UINT f = TPM_RIGHTALIGN | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD;
    double c = nowMs();
    int cmd = (int)TrackPopupMenu(m, f, wa.right, wa.bottom, 0, g_hwnd, nullptr);
    printf("menu chiuso dopo %.0f ms (scelta %d)\n", nowMs() - c, cmd);
    DestroyMenu(m);
    for (HBITMAP bm : g_bmps) DeleteObject(bm);
    g_bmps.clear();
    report("dopo la chiusura del menu");
}

static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER) {
        if (g_stage == 0) { // prima misura, poi il menu o la fine
            KillTimer(h, ID_TIMER);
            report("icona sola, dopo 1,5 s");
            if (g_mode == 0) { g_stage = 20; SetTimer(h, ID_TIMER, 100, nullptr); }
            else { showMenu(); g_stage = 20; SetTimer(h, ID_TIMER, 100, nullptr); }
        } else if (g_stage == 10) { // il menu è aperto da 600 ms
            report("menu aperto");
            g_stage = 11;
            SetTimer(h, ID_TIMER, 600, nullptr);
        } else if (g_stage == 11) {
            KillTimer(h, ID_TIMER);
            EndMenu();
        } else if (g_stage == 20) {
            static double t = nowMs();
            if (nowMs() - t >= g_resta * 1000.0) {
                KillTimer(h, ID_TIMER);
                Shell_NotifyIconW(NIM_DELETE, &g_nid);
                PostQuitMessage(0);
            }
        }
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int wmain(int argc, wchar_t** argv) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    freq = (double)f.QuadPart;
    g_t0 = nowMs();
    if (argc < 2) { printf("Uso: tray-misura solo|menu|icone [resta N]\n"); return 1; }
    g_mode = !wcscmp(argv[1], L"menu") ? 1 : !wcscmp(argv[1], L"icone") ? 2 : 0;
    for (int i = 2; i < argc; i++) {
        if (!wcscmp(argv[i], L"resta") && i + 1 < argc) g_resta = _wtoi(argv[++i]);
        else if (!wcscmp(argv[i], L"mostra")) g_show = true;
    }
    SetProcessDPIAware();
    printf("modo %ls, pid %lu\n", argv[1], GetCurrentProcessId());
    report("avvio");

    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.lpszClassName = L"z-f-tray-misura";
    RegisterClassW(&wc);
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);

    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAY;
    g_nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wcscpy_s(g_nid.szTip, L"[z]f misura");
    double a = nowMs();
    BOOL ok = Shell_NotifyIconW(NIM_ADD, &g_nid);
    double b = nowMs();
    // Dalla creazione del processo (non dall'inizio di wmain: include il caricamento dell'exe e del CRT)
    FILETIME cr, ex, kr, us, now;
    GetProcessTimes(GetCurrentProcess(), &cr, &ex, &kr, &us);
    GetSystemTimeAsFileTime(&now);
    double dalProc = (((ULARGE_INTEGER&)now).QuadPart - ((ULARGE_INTEGER&)cr).QuadPart) / 10000.0;
    printf("Shell_NotifyIcon(NIM_ADD) %s in %.2f ms; dalla creazione del processo %.1f ms\n", ok ? "ok" : "FALLITA", b - a, dalProc);
    report("icona aggiunta");

    SetTimer(g_hwnd, ID_TIMER, 1500, nullptr);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    report("fine");
    return 0;
}
