// Misura del disegno dei grafici degli ultimi secondi (core/graph.cpp, prompt 100), con il codice del
// motore: 8 grafici da 60 campioni con due serie (Prestazioni di [z]t) e 32 grafici piccoli da 60
// campioni con una serie (un processore ciascuno), a scala 175%. Disegna su una texture fuori schermo
// della GPU, senza finestra; per ogni caso il tempo CPU per preparare i quadrati e il tempo della GPU
// (timestamp), mediana e 90% su REPS frame.
// Dicembre 2026 (Ryzen 9 7900, RTX 5070 Ti), mediane: i numeri sono in docs/core/DESIGN.md §7,
// "Grafico degli ultimi secondi", alla voce "costo" (con le strisce di rect, il modo scartato).
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\grafico-misura.cpp /Ibuild user32.lib'
// (/Ibuild: gli shader precompilati da build.bat; senza, si compilano all'avvio da kShaderSrc)
// Uso: build\grafico-misura.exe [--warp]   (--warp: il rendering software al posto della GPU)
#define ZF_VERSION L"0.0.0"
#define ZF_NAME L"[z] misura del grafico"
#define ZF_FILE L"z-grafico-misura"
#define ZF_REPO L"Zyruel/-z-"
#define ZF_TAG L"z-grafico-misura-v"
#define ZF_TAG_OLD ZF_TAG
#define ZF_TAG_RELEASE ZF_TAG
#define ZF_ID L"z-grafico-misura"
#define ZF_LOG_NAME L"z-grafico-misura-log.txt"
#define ZF_ICON 1

#include "../core/base.h"
struct WinLiveExtra {};
#include "../core/work.h"
#include "../core/theme.h"
#include "../core/gfx.cpp"
#include "../core/text.cpp"
#include "../core/table.h"
struct MenuExtra {};
#include "../core/ui.h"
#include "../core/anim.h"
#include "../core/graph.cpp"

static const int REPS = 300, W = 1750, H = 1190;

// Un caso: count grafici w × h in una griglia, con series serie ciascuno
struct Case { const char* name; int count, cols, series; float w, h; };

static double quantile(std::vector<double> v, int q) {
    std::sort(v.begin(), v.end());
    return v.empty() ? 0 : v[std::min(v.size() - 1, v.size() * (size_t)q / 100)];
}

int main(int argc, char** argv) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    setvbuf(stdout, nullptr, _IONBF, 0); // le righe escono subito, anche in una pipe
    bool warp = argc > 1 && !strcmp(argv[1], "--warp");
    t_ui = new UiState();
    UI.scale = 1.75f; // il monitor di Zyruel
    themeColors(false);

    GDev* d = gdevCreate(warp);
    if (!d || !gfxAttach(G, d)) { printf("Direct3D 11 non parte\n"); return 1; }
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = W; td.Height = H; td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D* rt = nullptr;
    if (FAILED(G.dev->CreateTexture2D(&td, nullptr, &rt)) || FAILED(G.dev->CreateRenderTargetView(rt, nullptr, &G.rtv))) { printf("niente render target\n"); return 1; }
    G.w = W; G.h = H;
    printf("%ls, scala %.2f, %d frame per caso\n", d->adapterName, UI.scale, REPS);

    // I dati: come quelli finti di prove\motore-minimo.cpp, picchi e raffiche
    uint32_t seed = 1;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
    std::vector<GraphHist> gs(32);
    for (int i = 0; i < 32; i++) {
        graphInit(gs[i], 60, 2);
        for (int k = 0; k < 60; k++) graphPush(gs[i], 4 + rnd() * 10 + (rnd() < 0.15f ? rnd() * 80 : 0), rnd() * 40);
    }
    std::vector<GraphHist> one(32);
    for (int i = 0; i < 32; i++) {
        graphInit(one[i], 60, 1);
        for (int k = 0; k < 60; k++) graphPush(one[i], graphAt(gs[i], 0, k));
    }

    const Case cases[] = {
        { "8 grafici, 2 serie, 800 x 240", 8, 2, 2, 800, 240 },
        { "32 grafici, 1 serie, 200 x 110", 32, 8, 1, 200, 110 },
    };
    for (const Case& c : cases) {
        std::vector<double> cpu, gpu;
        // I quadrati, contati in un buffer della CPU (senza la GPU): se quello della GPU si riempisse
        // a metà frame, il suo conto ripartirebbe da zero
        int quads = 0;
        std::vector<Vtx> scratch((size_t)MAXQ * 4);
        for (int i = 0; i < c.count; i++) {
            const GraphHist& g = c.series == 2 ? gs[i] : one[i];
            G.mapped = scratch.data();
            G.base = G.nq = 0;
            graphDraw(g, 10, 10, c.w, c.h, graphTop(g, 100, 0), i == 0 ? 20 : -1);
            quads += G.nq;
        }
        G.mapped = nullptr;
        G.nq = 0;
        for (int r = 0; r < REPS + 10; r++) { // i primi 10 scaldano driver e cache
            G.ctx->OMSetRenderTargets(1, &G.rtv, nullptr);
            D3D11_VIEWPORT vp = { 0, 0, (float)W, (float)H, 0, 1 };
            G.ctx->RSSetViewports(1, &vp);
            float clear[4] = { 0.1f, 0.1f, 0.1f, 1 };
            G.ctx->ClearRenderTargetView(G.rtv, clear);
            float cb[4] = { 1.0f / W, 1.0f / H, 0, 0 };
            G.ctx->UpdateSubresource(d->cb, 0, nullptr, cb, 0, 0);
            UINT stride = sizeof(Vtx), off = 0;
            G.ctx->IASetInputLayout(d->il);
            G.ctx->IASetVertexBuffers(0, 1, &G.vb, &stride, &off);
            G.ctx->IASetIndexBuffer(d->ib, DXGI_FORMAT_R16_UINT, 0);
            G.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            G.ctx->VSSetShader(d->vs, nullptr, 0);
            G.ctx->VSSetConstantBuffers(0, 1, &d->cb);
            G.ctx->PSSetShader(d->ps, nullptr, 0);
            G.ctx->PSSetShaderResources(0, 1, &G.atlasSrv);
            G.ctx->PSSetSamplers(0, 1, &d->samp);
            float bf[4] = { 0, 0, 0, 0 };
            G.ctx->OMSetBlendState(d->blend, bf, 0xffffffff);
            G.ctx->RSSetState(d->rs);
            G.ctx->Begin(d->tsDisjoint);
            G.ctx->End(d->tsBegin);
            mapVB();
            double t0 = nowMs();
            for (int i = 0; i < c.count; i++) {
                const GraphHist& g = c.series == 2 ? gs[i] : one[i];
                float x = 10 + (i % c.cols) * (c.w + 10), y = 10 + (i / c.cols) * (c.h + 10);
                graphDraw(g, x, y, c.w, c.h, graphTop(g, 100, 0), i == 0 ? 20 : -1);
            }
            flushQuads(false);
            double ms = nowMs() - t0;
            G.ctx->End(d->tsEnd);
            G.ctx->End(d->tsDisjoint);
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj;
            UINT64 b = 0, e = 0;
            HRESULT hr;
            while ((hr = G.ctx->GetData(d->tsDisjoint, &dj, sizeof(dj), 0)) == S_FALSE) YieldProcessor();
            if (hr != S_OK) { printf("GPU persa (0x%08lx)\n", (unsigned long)hr); return 1; }
            G.ctx->GetData(d->tsBegin, &b, sizeof(b), 0);
            G.ctx->GetData(d->tsEnd, &e, sizeof(e), 0);
            if (r < 10) continue;
            cpu.push_back(ms);
            if (!dj.Disjoint && dj.Frequency) gpu.push_back((double)(e - b) * 1000.0 / (double)dj.Frequency);
        }
        printf("%-32s quadrati %6d  CPU %.3f ms (90%% %.3f)  GPU %.3f ms (90%% %.3f)\n", c.name, quads,
               quantile(cpu, 50), quantile(cpu, 90), quantile(gpu, 50), quantile(gpu, 90));
    }
    return 0;
}
