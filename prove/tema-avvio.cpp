// Il tema all'avvio, a schermo (prompt 010, n. 30 di docs/z-f/da-sistemare.md): avvia z-f-dev in una
// finestra separata e legge dallo schermo, ogni 6 ms circa, il colore di quattro punti della
// finestra: in alto (dove poi ci sono le schede), nella lista, nella barra laterale e sul bordo di
// Windows a sinistra (la cornice, DWMWA_USE_IMMERSIVE_DARK_MODE). Scrive ogni cambio di colore col
// tempo dall'avvio del processo, poi chiude la finestra (WM_CLOSE) dopo 1,5 s.
// Con un tema scelto a mano diverso da quello di Windows (tema=chiaro con Windows in scuro, o il
// contrario) si vede se prima del primo frame la finestra ha l'altro tema, e per quanto.
// Legge lo schermo composto, cioè quello che si vede: nei primi 100 ms l'animazione d'apertura di
// Windows ingrandisce la finestra dal centro e la fa comparire in dissolvenza, mescolandone i
// colori con quelli di ciò che c'è dietro (i punti vicini ai bordi si coprono per ultimi).
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\tema-avvio.cpp user32.lib gdi32.lib dwmapi.lib'
// Uso: tema-avvio.exe [volte] [exe] [opzione]   (predefiniti: 3, build\z-f-dev.exe, --new-window)
// Con --prova-avvio il registro accanto all'exe dice anche quando arriva il primo frame
// ("prova avvio: contenuto"), ma la finestra si chiude da sola dopo la prima icona, a metà
// dell'animazione. Ogni avvio porta una finestra in primo piano: solo a PC libero. Il tema lo
// decide %APPDATA%\z-f-dev\impostazioni.txt (tema=sistema|scuro|chiaro), da preparare prima.
#define NOMINMAX
#include <windows.h>
#include <dwmapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string>

static double ageMs(HANDLE proc) { // come processAgeMs di [z]f, ma del processo avviato
    FILETIME c, e, k, u, now;
    GetProcessTimes(proc, &c, &e, &k, &u);
    GetSystemTimePreciseAsFileTime(&now);
    uint64_t a = ((uint64_t)c.dwHighDateTime << 32) | c.dwLowDateTime;
    uint64_t b = ((uint64_t)now.dwHighDateTime << 32) | now.dwLowDateTime;
    return (double)(b - a) / 10000.0;
}

struct Find { DWORD pid; HWND hwnd; };
static BOOL CALLBACK findWnd(HWND h, LPARAM lp) {
    Find* f = (Find*)lp;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    wchar_t cls[32] = {};
    GetClassNameW(h, cls, 31);
    if (pid == f->pid && !wcscmp(cls, L"z-f-dev")) { f->hwnd = h; return FALSE; }
    return TRUE;
}

// Chiaro o scuro, per leggere l'elenco a colpo d'occhio
static const char* tone(COLORREF c) {
    int l = (GetRValue(c) * 3 + GetGValue(c) * 6 + GetBValue(c)) / 10;
    return l < 80 ? "scuro " : l > 170 ? "chiaro" : "medio ";
}

static bool alike(COLORREF a, COLORREF b) { // "near" è una macro di windows.h
    return abs(GetRValue(a) - GetRValue(b)) + abs(GetGValue(a) - GetGValue(b)) + abs(GetBValue(a) - GetBValue(b)) < 24;
}

static const double kLife = 1500; // ms di lettura dall'avvio, poi la finestra si chiude (WM_CLOSE)

int wmain(int argc, wchar_t** argv) {
    int runs = argc > 1 ? _wtoi(argv[1]) : 3;
    std::wstring exe = argc > 2 ? argv[2] : L"build\\z-f-dev.exe";
    std::wstring opt = argc > 3 ? argv[3] : L"--new-window"; // --prova-avvio: i tempi nel registro, chiusa presto
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); // pixel veri, come [z]f
    HDC screen = GetDC(nullptr);
    static const char* kName[4] = { "alto", "lista", "barra", "bordo" };
    for (int r = 0; r < runs; r++) {
        std::wstring cmd = L"\"" + exe + L"\" " + opt;
        STARTUPINFOW si = { sizeof(si) };
        PROCESS_INFORMATION pi = {};
        if (!CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            printf("avvio non riuscito (%lu)\n", GetLastError());
            return 1;
        }
        printf("--- avvio %d (pid %lu)\n", r + 1, pi.dwProcessId);
        Find f = { pi.dwProcessId, nullptr };
        COLORREF last[4] = {};
        bool have = false, shown = false;
        double prev = 0, worst = 0;
        int samples = 0;
        POINT pt[4] = {};
        RECT box = {}; // il rettangolo copiato dallo schermo a ogni lettura: la finestra col bordo
        HDC mem = CreateCompatibleDC(screen);
        HBITMAP bmp = nullptr;
        uint32_t* bits = nullptr;
        while (WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT && ageMs(pi.hProcess) < kLife) {
            if (!f.hwnd) EnumWindows(findWnd, (LPARAM)&f);
            if (!f.hwnd || !IsWindowVisible(f.hwnd)) { Sleep(0); continue; }
            if (!shown) {
                shown = true;
                // Punti nell'area interna (dall'angolo in alto a sinistra) e sul bordo visibile di Windows
                RECT c;
                GetClientRect(f.hwnd, &c);
                POINT o = { 0, 0 };
                ClientToScreen(f.hwnd, &o);
                int w = c.right, h = c.bottom;
                if (DwmGetWindowAttribute(f.hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &box, sizeof(box)) != S_OK)
                    box = { o.x, o.y, o.x + w, o.y + h };
                pt[0] = { o.x + w / 2, o.y + h / 50 };
                pt[1] = { o.x + w - w / 8, o.y + h - h / 4 };
                pt[2] = { o.x + w / 30, o.y + h - h / 4 };
                pt[3] = { box.left, (box.top + box.bottom) / 2 };
                BITMAPINFO bi = {};
                bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
                bi.bmiHeader.biWidth = box.right - box.left;
                bi.bmiHeader.biHeight = -(box.bottom - box.top); // dall'alto
                bi.bmiHeader.biPlanes = 1;
                bi.bmiHeader.biBitCount = 32;
                bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, (void**)&bits, nullptr, 0);
                SelectObject(mem, bmp);
                printf("%8.1f ms  visibile (area interna %d x %d)\n", ageMs(pi.hProcess), w, h);
            }
            // Una copia sola per lettura: ogni lettura dello schermo composto costa (GetPixel per punto
            // ne faceva due per avvio)
            double t = ageMs(pi.hProcess);
            BitBlt(mem, 0, 0, box.right - box.left, box.bottom - box.top, screen, box.left, box.top, SRCCOPY);
            GdiFlush();
            COLORREF now[4];
            int bw = box.right - box.left;
            for (int i = 0; i < 4; i++) {
                uint32_t v = bits[(pt[i].y - box.top) * bw + (pt[i].x - box.left)]; // BGRA
                now[i] = RGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
            }
            if (samples++ && t - prev > worst) worst = t - prev;
            prev = t;
            bool changed = !have;
            for (int i = 0; i < 4 && have; i++) if (!alike(now[i], last[i])) changed = true;
            if (changed) {
                printf("%8.1f ms ", t);
                for (int i = 0; i < 4; i++)
                    printf(" %s %02X%02X%02X %s", kName[i], GetRValue(now[i]), GetGValue(now[i]), GetBValue(now[i]), tone(now[i]));
                printf("\n");
                for (int i = 0; i < 4; i++) last[i] = now[i];
                have = true;
            }
        }
        printf("  %d letture, la più distante dalla precedente %.1f ms\n", samples, worst);
        DeleteDC(mem);
        if (bmp) DeleteObject(bmp);
        if (f.hwnd) PostMessageW(f.hwnd, WM_CLOSE, 0, 0); // la finestra del processo avviato qui
        WaitForSingleObject(pi.hProcess, 3000);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        Sleep(500);
    }
    ReleaseDC(nullptr, screen);
    return 0;
}
