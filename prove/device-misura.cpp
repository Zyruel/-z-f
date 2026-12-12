// Quanto costa un device Direct3D in più nello stesso processo (prompt 029).
// Compilare:  cmd //c '.\build.bat prova prove\device-misura.cpp d3d11.lib dxgi.lib user32.lib'
// Uso:
//   build\device-misura.exe        i tre casi uno dopo l'altro: Invio passa al caso dopo
//   build\device-misura.exe B      solo un caso (A, B o C), in un processo nuovo: è il modo per
//                                  misurare, perché il driver non libera tutto tra un caso e l'altro
// Casi:
//   A  un device GPU, una finestra con la sua swapchain
//   B  due device GPU, due finestre, una swapchain ciascuna
//   C  un device GPU, due finestre, due swapchain sullo stesso device
// Device e swapchain hanno gli stessi flag e lo stesso formato di core/gfx.cpp. Ogni finestra
// disegna due frame (clear e Present), così il driver ha fatto il suo lavoro. Il programma stampa
// il PID e i tempi; la memoria si legge con prove\memoria.ps1. Le finestre si aprono senza prendere
// il fuoco e si chiudono per PID (taskkill /PID).
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <cstdio>
#include <vector>

// Area client delle finestre di prova, in pixel fisici: le swapchain hanno questa misura
static const int kW = 1600, kH = 1000;
static const UINT WM_NEXT = WM_APP + 1;

static double nowMs() {
    static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}

struct Dev { ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr; };
struct Win { HWND hwnd = nullptr; IDXGISwapChain1* swap = nullptr; ID3D11RenderTargetView* rtv = nullptr; Dev* d = nullptr; };

static std::vector<Dev*> g_devs;
static std::vector<Win*> g_wins;

static bool createDevice(Dev& d, double& ms) {
    D3D_FEATURE_LEVEL fls[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
    D3D_FEATURE_LEVEL got;
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT | D3D11_CREATE_DEVICE_SINGLETHREADED;
    double t0 = nowMs();
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, fls, 3,
                                   D3D11_SDK_VERSION, &d.dev, &got, &d.ctx);
    ms = nowMs() - t0;
    if (FAILED(hr)) return false;
    // Su un PC con due schede (integrata e dedicata) si stampa quale ha scelto Windows
    static bool told = false;
    IDXGIDevice* dxdev = nullptr;
    IDXGIAdapter* adapter = nullptr;
    DXGI_ADAPTER_DESC ad;
    if (!told && SUCCEEDED(d.dev->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxdev)) &&
        SUCCEEDED(dxdev->GetAdapter(&adapter)) && SUCCEEDED(adapter->GetDesc(&ad))) {
        printf("scheda: %ls\n", ad.Description);
        told = true;
    }
    if (adapter) adapter->Release();
    if (dxdev) dxdev->Release();
    return true;
}

static HWND createWindow(int n) {
    RECT rc = { 0, 0, kW, kH };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    wchar_t title[64];
    swprintf(title, 64, L"device-misura %d", n);
    HWND h = CreateWindowExW(0, L"device-misura", title, WS_OVERLAPPEDWINDOW, 40 + 60 * n, 40 + 60 * n,
                             rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr,
                             GetModuleHandleW(nullptr), nullptr);
    ShowWindow(h, SW_SHOWNOACTIVATE); // non toglie il fuoco a chi sta usando il PC
    return h;
}

static bool createSwapchain(Win& w, double& ms) {
    double t0 = nowMs();
    IDXGIDevice* dxdev = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory2* factory = nullptr;
    if (SUCCEEDED(w.d->dev->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxdev)) &&
        SUCCEEDED(dxdev->GetAdapter(&adapter)))
        adapter->GetParent(__uuidof(IDXGIFactory2), (void**)&factory);
    if (!factory) return false;
    DXGI_SWAP_CHAIN_DESC1 sd = {};
    sd.Width = kW;
    sd.Height = kH;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    HRESULT hr = factory->CreateSwapChainForHwnd(w.d->dev, w.hwnd, &sd, nullptr, nullptr, &w.swap);
    factory->Release(); adapter->Release(); dxdev->Release();
    if (FAILED(hr)) return false;
    IDXGISwapChain2* sc2 = nullptr;
    if (SUCCEEDED(w.swap->QueryInterface(__uuidof(IDXGISwapChain2), (void**)&sc2))) {
        sc2->SetMaximumFrameLatency(1);
        sc2->Release();
    }
    ID3D11Texture2D* bb = nullptr;
    w.swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    w.d->dev->CreateRenderTargetView(bb, nullptr, &w.rtv);
    bb->Release();
    ms = nowMs() - t0;
    return true;
}

static void drawFrame(Win& w) {
    const float c[4] = { 0.12f, 0.12f, 0.14f, 1.0f };
    w.d->ctx->OMSetRenderTargets(1, &w.rtv, nullptr);
    w.d->ctx->ClearRenderTargetView(w.rtv, c);
    w.swap->Present(1, 0);
}

static void teardown() {
    for (Win* w : g_wins) {
        if (w->rtv) w->rtv->Release();
        if (w->swap) w->swap->Release();
        DestroyWindow(w->hwnd);
        delete w;
    }
    for (Dev* d : g_devs) {
        d->ctx->ClearState();
        d->ctx->Flush();
        d->ctx->Release();
        d->dev->Release();
        delete d;
    }
    g_wins.clear();
    g_devs.clear();
}

// Prepara un caso: devices = quanti device, windows = quante finestre (la finestra i usa il
// device i se c'è, altrimenti il primo)
static bool runCase(char name, int devices, int windows) {
    double devMs[2] = {}, swMs[2] = {};
    for (int i = 0; i < devices; i++) {
        Dev* d = new Dev;
        if (!createDevice(*d, devMs[i])) { printf("caso %c: device %d non creato\n", name, i + 1); return false; }
        g_devs.push_back(d);
    }
    for (int i = 0; i < windows; i++) {
        Win* w = new Win;
        w->d = g_devs[i < devices ? i : 0];
        w->hwnd = createWindow(i + 1);
        g_wins.push_back(w);
        if (!createSwapchain(*w, swMs[i])) { printf("caso %c: swapchain %d non creata\n", name, i + 1); return false; }
    }
    for (int f = 0; f < 2; f++)
        for (Win* w : g_wins) drawFrame(*w);
    printf("caso %c  pid %lu  device: %d  finestre: %d  |  device 1 %.1f ms", name, GetCurrentProcessId(),
           devices, windows, devMs[0]);
    if (devices > 1) printf("  device 2 %.1f ms", devMs[1]);
    printf("  |  swapchain 1 %.1f ms", swMs[0]);
    if (windows > 1) printf("  swapchain 2 %.1f ms", swMs[1]);
    printf("\npronto\n");
    fflush(stdout);
    return true;
}

static bool startCase(char c) {
    switch (c) {
        case 'A': return runCase('A', 1, 1);
        case 'B': return runCase('B', 2, 2);
        case 'C': return runCase('C', 1, 2);
    }
    return false;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_CLOSE) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, wp, lp);
}

// Legge gli Invio dalla console e li manda al thread delle finestre
static DWORD WINAPI inputThread(LPVOID p) {
    DWORD tid = (DWORD)(UINT_PTR)p;
    char line[64];
    while (fgets(line, sizeof line, stdin)) PostThreadMessageW(tid, WM_NEXT, 0, 0);
    return 0;
}

int main(int argc, char** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"device-misura";
    RegisterClassW(&wc);

    const char* cases = "ABC";
    char one[2] = {};
    if (argc > 1) { one[0] = (char)(argv[1][0] & ~0x20); cases = one; }
    bool interactive = argc <= 1;
    int idx = 0;
    if (!startCase(cases[idx])) return 1;
    if (interactive) {
        printf("Invio: caso dopo\n");
        fflush(stdout);
        CreateThread(nullptr, 0, inputThread, (LPVOID)(UINT_PTR)GetCurrentThreadId(), 0, nullptr);
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_NEXT) {
            teardown();
            if (!cases[++idx]) break;
            if (!startCase(cases[idx])) return 1;
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    teardown();
    return 0;
}
