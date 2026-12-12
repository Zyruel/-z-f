// [z] — base del motore: include di sistema, misura del tempo, registro dei rallentamenti, colori
// RGBA, i messaggi interni del motore. Lo include il .cpp di ogni app subito dopo il suo id.h
// (ZF_LOG_NAME), prima di ogni altro file; nessun altro modulo include file di sistema.
// Altre macro che ogni app definisce per il motore: ZF_ID (il suo nome nelle classi delle finestre,
// in id.h) e ZF_ICON (l'id della sua icona nelle risorse, prima di core/chrome.cpp).

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
// Le funzioni C "classiche" (_snwprintf, wcscpy...) sono usate sempre con dimensioni esplicite:
// gli avvisi di deprecazione di MSVC sarebbero solo rumore che nasconde quelli veri.
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dbt.h>            // solo tipi: le unità arrivate e tolte (WM_DEVICECHANGE)
#include <shellapi.h>
#include <shlobj.h>
#include <winnetwk.h>       // solo tipi: mpr.dll si carica al primo uso (unità di rete, in [z]f app/z-f/sidebar.cpp)
#include <ole2.h>
#include <objbase.h>
#include <commctrl.h>       // solo tipi (IImageList): nessuna funzione di comctl32 è usata
#include <commoncontrols.h> // icone grandi della shell (anteprima)
#include <wincodec.h>       // WIC, caricato alla prima immagine dell'anteprima
#include <thumbcache.h>     // cache delle miniature di Windows (griglia)
#include <winhttp.h>        // aggiornamento: winhttp.dll si carica sul thread del controllo (update.cpp)
#include <bcrypt.h>         // aggiornamento: impronta SHA-256 e firma ECDSA dell'exe scaricato
#include <psapi.h>          // solo K32GetProcessMemoryInfo, che è in kernel32 (pannello F12)
#include <d3d11.h>
#include <dxgi1_3.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <vector>
#include <deque>
#include <string>
#include <string_view>   // testi contati senza copiarli (valori di una colonna, core/table.h)
#include <unordered_map>
#include <unordered_set>
#include <memory>        // shared_ptr: dati condivisi tra i thread (archivi zip letti, lo stato che i thread leggono)
#include <functional>    // lavori della lista principale rimandati alla fine di un PaneScope (app.h)
#include <algorithm>
#include <iterator>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#endif

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

// Le intestazioni mingw di zig (anche la 0.17) non dichiarano IWICBitmapSourceTransform, la
// decodifica JPEG ridotta dell'anteprima (pvImage): la dichiarazione è quella di wincodec.h del
// Windows SDK 10.0.26100
#if defined(__MINGW32__) && !defined(__IWICBitmapSourceTransform_INTERFACE_DEFINED__)
#define __IWICBitmapSourceTransform_INTERFACE_DEFINED__
MIDL_INTERFACE("3b16811b-6a43-4ec9-b713-3d5a0c13b940")
IWICBitmapSourceTransform : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CopyPixels(const WICRect* prc, UINT uiWidth, UINT uiHeight, WICPixelFormatGUID* pguidDstFormat,
                                                 WICBitmapTransformOptions dstTransform, UINT nStride, UINT cbBufferSize, BYTE* pbBuffer) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetClosestSize(UINT* puiWidth, UINT* puiHeight) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetClosestPixelFormat(WICPixelFormatGUID* pguidDstFormat) = 0;
    virtual HRESULT STDMETHODCALLTYPE DoesSupportTransform(WICBitmapTransformOptions dstTransform, BOOL* pfIsSupported) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapSourceTransform, 0x3b16811b, 0x6a43, 0x4ec9, 0xb7, 0x13, 0x3d, 0x5a, 0x0c, 0x13, 0xb9, 0x40)
#endif
#endif

// Shader precompilati da build.bat (fxc). Se mancano, si compila a runtime.
#if defined(__has_include)
#if __has_include("shader_vs.h") && __has_include("shader_ps.h")
#include "shader_vs.h"
#include "shader_ps.h"
#define ZF_PRECOMPILED_SHADERS 1
#endif
#endif

// ============================================================================
// Utilità
// ============================================================================

static double g_qpcFreq = 1.0;
static double nowMs() {
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / g_qpcFreq;
}

// Registro dei rallentamenti: il file ZF_LOG_NAME dell'app (id.h) accanto all'exe. Scrive solo quando qualcosa supera una soglia.
// Chi registra (quasi sempre il thread UI, proprio quando è già in ritardo) formatta la riga e la
// mette in coda; il file lo apre e lo scrive un thread breve, come per saveDataAsync. All'uscita la
// coda si scrive direttamente (logFlush). In un crash no: il lock potrebbe essere preso, e le righe
// in coda sono di pochi microsecondi prima.
static SRWLOCK g_logLock = SRWLOCK_INIT;  // la coda
static SRWLOCK g_logWrite = SRWLOCK_INIT; // il file: una scrittura alla volta, in ordine
static std::string g_logQueue;
static bool g_logWriter = false;          // un thread di scrittura è in giro

static void logFlush() {
    AcquireSRWLockExclusive(&g_logWrite);
    for (;;) {
        std::string s;
        AcquireSRWLockExclusive(&g_logLock);
        s.swap(g_logQueue);
        if (s.empty()) g_logWriter = false;
        ReleaseSRWLockExclusive(&g_logLock);
        if (s.empty()) break;
        wchar_t path[MAX_PATH];
        DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
        while (n && path[n - 1] != L'\\') n--;
        wcscpy(path + n, ZF_LOG_NAME);
        HANDLE f = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) continue;
        DWORD w;
        WriteFile(f, s.data(), (DWORD)s.size(), &w, nullptr);
        CloseHandle(f);
    }
    ReleaseSRWLockExclusive(&g_logWrite);
}

static DWORD WINAPI logThread(void*) { logFlush(); return 0; }

static void hitchLog(const char* what, unsigned code, double ms) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    char buf[256];
    int len = _snprintf(buf, 255, "%02u:%02u:%02u.%03u  %-22s 0x%04X  %7.2f ms\r\n", st.wHour, st.wMinute, st.wSecond,
                        st.wMilliseconds, what, code, ms);
    AcquireSRWLockExclusive(&g_logLock);
    g_logQueue.append(buf, (size_t)std::max(0, std::min(len, 255)));
    bool start = !g_logWriter;
    g_logWriter = true;
    ReleaseSRWLockExclusive(&g_logLock);
    if (!start) return; // quello in giro la scriverà
    HANDLE h = CreateThread(nullptr, 0, logThread, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
    else logFlush(); // senza thread (non dovrebbe succedere): meglio scrivere che perdere la riga
}

// Lo stato di una finestra è del thread della finestra (DESIGN §7, "Più finestre"):
// App e le strutture dei moduli con vettori, stringhe e mappe sono puntatori thread_local,
// creati quando nasce la finestra (quelli del motore coreStateNew, core/stato.cpp; quelli dell'app
// l'app, in [z]f winStateNew), e si usano con il loro nome di sempre
// (A, F, PV…) attraverso ZF_WIN. Puntatori e non oggetti thread_local: MSVC costruirebbe gli oggetti
// in ogni thread del processo, anche in quelli della shell e di COM che non li usano, e un thread
// di lavoro troverebbe una copia vuota senza errori (prove\tls-prova.cpp). I valori semplici (bool,
// numeri, handle) sono thread_local diretti: inizializzazione costante, niente costruttori.
// Nella build di prova lo stato usato fuori dal thread di una finestra ferma [z]f: il nome nel
// registro, un messaggio, poi la fine del processo. Non FatalAppExit: chiamata da un thread di
// lavoro ferma solo quel thread, e la finestra va avanti (provato: prova d'avvio finita da sola).
#ifdef ZF_DEV
[[noreturn]] static void winStateMissing(const char* what) {
    char line[64];
    _snprintf(line, 63, "fuori finestra: %s", what);
    line[63] = 0;
    hitchLog(line, GetCurrentThreadId(), 0);
    logFlush();
    wchar_t msg[200];
    _snwprintf(msg, 199, L"%hs usato fuori dal thread di una finestra (thread %lu). " ZF_NAME L" si chiude.", what, GetCurrentThreadId());
    msg[199] = 0;
    MessageBoxW(nullptr, msg, ZF_NAME L", build di prova", MB_ICONERROR); // non in primo piano sulle altre app (DESIGN §1.7)
    TerminateProcess(GetCurrentProcess(), 3);
    for (;;) Sleep(INFINITE); // TerminateProcess non torna
}
template <class T> static inline T& winState(T* p, const char* what) {
    if (!p) winStateMissing(what);
    return *p;
}
#define ZF_WIN(p, name) (winState(p, name))
#else
#define ZF_WIN(p, name) (*(p))
#endif

static inline uint32_t rgba(int r, int g, int b, int a = 255) {
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)a << 24);
}

// Stesso colore con l'alfa moltiplicato per a (0..1): dissolvenze
static inline uint32_t fadeA(uint32_t c, float a) {
    float k = a <= 0 ? 0 : (a >= 1 ? 1 : a);
    return (c & 0x00FFFFFF) | ((uint32_t)((c >> 24) * k + 0.5f) << 24);
}

// Messaggi interni (thread di lavoro → finestra). La tabella di work.h ne tiene 64 (WORK_MSGS):
// le app da WM_APP + 1 a WM_APP + 47 (messaggi.h di ogni app), il motore da WM_APP + 48 a
// WM_APP + 63. Non passano tra processi: tra processi vanno solo i messaggi registrati
#define WM_APP_CLIPTEXT   (WM_APP + 48) // testo degli appunti letto da un thread: lParam ClipText*
#define WM_APP_CLIPSET    (WM_APP + 49) // testo scritto negli appunti da un thread, o no (text.cpp): lParam ClipSet*
#define WM_APP_WARP       (WM_APP + 50) // WARP suo di una finestra creato su un thread (hybrid.cpp): lParam GDev* (con un riferimento) o nullptr
#define WM_APP_SETTINGS   (WM_APP + 51) // impostazioni cambiate in un'altra finestra del processo (winsShare, windows.cpp): lParam std::string*
#define WM_APP_GPU        (WM_APP + 52) // il device del processo è cambiato: driver pronto, GPU persa e ricreata (hybrid.cpp)
#define WM_APP_UPDATE     (WM_APP + 53) // controllo o download dell'aggiornamento finito (update.cpp): lParam UpdJob*
#define WM_APP_UPDCLEAN   (WM_APP + 54) // exe della versione precedente tolto dopo un aggiornamento (update.cpp)
#define WM_APP_ICON       (WM_APP + 55) // icone della shell pronte per la finestra (icons.cpp): un messaggio per lotto
#define WM_APP_LAST       (WM_APP + 63) // l'ultimo, del motore e delle app: workDrain libera quelli fino a qui

// I timer di una finestra: l'app usa i numeri da 1 a 99, il motore da 101. Li gestisce uiWndProc
// (core/loop.cpp), prima dell'app
enum {
    TIMER_GPU = 101,  // GPU pronta da riprovare: passaggio da WARP, o WARP suo (hybrid.cpp)
    TIMER_GPU_LOST,   // GPU persa da ricontrollare (hybrid.cpp)
    TIMER_TIP,        // tooltip: il mouse fermo abbastanza (tooltip.cpp)
    TIMER_TIP_INFO,   // tooltip: le informazioni lette su un thread che tardano (tooltip.cpp)
    TIMER_UPD,        // aggiornamento: il primo controllo dopo l'avvio, poi uno all'ora per vedere se è passato un giorno (update.cpp)
};

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

static double processAgeMs() {
    typedef void(WINAPI * PFN)(LPFILETIME);
    static PFN precise = (PFN)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetSystemTimePreciseAsFileTime");
    FILETIME c, e, k, u, now;
    GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u);
    if (precise) precise(&now); else GetSystemTimeAsFileTime(&now);
    uint64_t a = ((uint64_t)c.dwHighDateTime << 32) | c.dwLowDateTime;
    uint64_t b = ((uint64_t)now.dwHighDateTime << 32) | now.dwLowDateTime;
    return (double)(b - a) / 10000.0;
}

// Età della finestra (ms): per la prima dalla creazione del processo, come le misure d'avvio di
// sempre; per le altre (Nuova finestra, nello stesso processo) dalla partenza del loro thread
static thread_local double t_winBorn = 0;
static double winAgeMs() { return processAgeMs() - t_winBorn; }

// UTF-16 <-> UTF-8: i file dei dati, la rete, i messaggi tra le finestre
static std::string toUtf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    if (n) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

static std::wstring fromUtf8(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
