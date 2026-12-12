// Quanto ci mette un processo appena partito a disegnare il primo frame di un menu nostro (prompt 031):
// il caso "l'icona leggera chiede a [z]f di disegnare il menu e [z]f è spento".
// Dalla creazione del processo (GetProcessTimes) a: finestra creata, device e swapchain pronti, primo
// Present tornato. Il menu è una finestra senza cornice, senza focus (WS_EX_NOACTIVATE), 280x420
// pixel fisici, con un clear e basta: il costo del disegno delle voci è di un frame normale di [z]f
// (0,09 ms, ARCHITETTURA.md), qui conta l'avvio.
// Modi: warp (come l'avvio di [z]f: nessun driver) | hw (la GPU). Posizione: "fuori" (predefinita,
// -32000,-32000: la finestra è mostrata ma non si vede, niente da disturbare chi lavora) | "vista" (in
// basso a destra, per quando l'utente non c'è).
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\menu-freddo-misura.cpp user32.lib gdi32.lib d3d11.lib dxgi.lib'
// Uso: build\menu-freddo-misura.exe warp|hw [vista]   (una riga di numeri; per più giri prove\menu-freddo.sh)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <stdio.h>
#include <string.h>

static double freq;
static double nowMs() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1000.0 / freq; }
static double sinceProc() {
    FILETIME cr, ex, kr, us, now;
    GetProcessTimes(GetCurrentProcess(), &cr, &ex, &kr, &us);
    GetSystemTimeAsFileTime(&now);
    return (((ULARGE_INTEGER&)now).QuadPart - ((ULARGE_INTEGER&)cr).QuadPart) / 10000.0;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    return DefWindowProcW(h, m, w, l);
}

int wmain(int argc, wchar_t** argv) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    freq = (double)f.QuadPart;
    bool hw = argc >= 2 && !wcscmp(argv[1], L"hw");
    bool vista = argc >= 3 && !wcscmp(argv[2], L"vista");
    SetProcessDPIAware();
    double tMain = sinceProc();

    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"z-f-menu-freddo";
    RegisterClassW(&wc);
    const int W = 280, H = 420;
    int x = -32000, y = -32000;
    if (vista) {
        RECT wa;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        x = wa.right - W; y = wa.bottom - H;
    }
    HWND hwnd = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, wc.lpszClassName, L"", WS_POPUP,
                                x, y, W, H, nullptr, nullptr, inst, nullptr);
    double tWin = sinceProc();

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = W;
    sd.BufferDesc.Height = H;
    sd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* sc = nullptr;
    D3D_FEATURE_LEVEL fl;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, hw ? D3D_DRIVER_TYPE_HARDWARE : D3D_DRIVER_TYPE_WARP, nullptr,
                                               D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &sd,
                                               &sc, &dev, &fl, &ctx);
    if (FAILED(hr)) { printf("device fallito 0x%08lx\n", hr); return 1; }
    double tDev = sinceProc();

    ID3D11Texture2D* bb = nullptr;
    sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    ID3D11RenderTargetView* rtv = nullptr;
    dev->CreateRenderTargetView(bb, nullptr, &rtv);
    ShowWindow(hwnd, SW_SHOWNA);
    float col[4] = { 0.12f, 0.12f, 0.14f, 1 };
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    ctx->ClearRenderTargetView(rtv, col);
    sc->Present(0, 0);
    double tPres = sinceProc();
    printf("%s  main %.1f  finestra %.1f  device+swapchain %.1f  primo Present %.1f   (ms dalla creazione del processo)\n",
           hw ? "hw  " : "warp", tMain, tWin, tDev, tPres);
    rtv->Release(); bb->Release(); sc->Release(); ctx->Release(); dev->Release();
    DestroyWindow(hwnd);
    return 0;
}
