// Il grafico degli ultimi secondi (docs/core/DESIGN.md §7): gli ultimi N campioni di una o due serie,
// con il loro disegno. Lo stato è dell'app (GraphHist, uno per grafico) e si usa solo dal thread
// dell'interfaccia: il thread che legge i valori consegna il campione nuovo con un messaggio e la
// finestra lo aggiunge con graphPush. Il tooltip del grafico è in core/tooltip.cpp (graphTip).
// Usa solo le primitive di core/gfx.cpp (rect, rrect, graphQuad), i colori e px().

struct GraphHist {
    std::vector<float> s[2]; // un anello di n campioni per serie
    int n = 0, series = 1;
    int count = 0;           // i campioni che ci sono (fino a n): prima di n il grafico cresce da destra
    int next = 0;            // dove va il prossimo
};

// Un grafico vuoto di n campioni (almeno 2) e una o due serie
static void graphInit(GraphHist& g, int n, int series) {
    g.n = std::max(2, n);
    g.series = series == 2 ? 2 : 1;
    for (int i = 0; i < 2; i++) g.s[i].assign(i < g.series ? (size_t)g.n : 0, 0.0f);
    g.count = g.next = 0;
}

// Il campione nuovo: a della prima serie, b della seconda (se c'è). Il più vecchio esce. Un valore
// non finito (una divisione per un intervallo nullo) vale 0: un infinito bloccherebbe graphTop
static void graphPush(GraphHist& g, float a, float b = 0) {
    if (!g.n) return;
    if (!std::isfinite(a)) a = 0;
    if (!std::isfinite(b)) b = 0;
    g.s[0][(size_t)g.next] = a;
    if (g.series == 2) g.s[1][(size_t)g.next] = b;
    g.next = (g.next + 1) % g.n;
    if (g.count < g.n) g.count++;
}

// Il campione della serie s di age passi fa (0: l'ultimo); age < count
static float graphAt(const GraphHist& g, int s, int age) {
    return g.s[s][(size_t)((g.next - 1 - age + g.n * 2) % g.n)];
}

// Il massimo dei campioni a vista, di tutte le serie
static float graphMax(const GraphHist& g) {
    float m = 0;
    for (int s = 0; s < g.series; s++)
        for (int a = 0; a < g.count; a++) m = std::max(m, graphAt(g, s, a));
    return m;
}

// v arrotondato in su a 1, 2 o 5 × 10ⁿ (v > 0)
static float graphRound(float v) {
    float p = powf(10.0f, floorf(log10f(v)));
    float m = v / p;
    const float eps = 1.0001f; // 2,0000001 per gli arrotondamenti di log10f resta 2
    return (m <= eps ? 1.0f : m <= 2 * eps ? 2.0f : m <= 5 * eps ? 5.0f : 10.0f) * p;
}

// La cima della scala (DESIGN §7): fixed > 0 è la scala fissa (100 per le percentuali, o un totale
// dell'app); altrimenti il massimo dei campioni a vista arrotondato in su a 1, 2 o 5 × 10ⁿ, così
// non salta a ogni campione, e mai sotto minTop (in [z]t 1 KB/s: la rete quasi ferma non diventa un
// picco). unit (1024 per i byte): l'arrotondamento si fa nell'unità in cui l'app scrive il valore,
// così la scala si legge tonda ("su 5 MB/s", non "su 4,8 MB/s"); a 1000 di un'unità si passa a 1
// della dopo
static float graphTop(const GraphHist& g, float fixed, float minTop, float unit = 0) {
    if (fixed > 0) return fixed;
    float v = std::max(graphMax(g), minTop);
    if (v <= 0) return 1;
    if (unit <= 1) return graphRound(v);
    float p = 1;
    while (v >= p * unit) p *= unit;
    float r = graphRound(v / p);
    return r >= 1000 ? p * unit : r * p;
}

// I dati stanno dentro il fondo a GAP_XS dal bordo (theme.h, GRAPH_LINE): lì dentro i campioni, il
// più nuovo sul bordo destro e un passo l'uno dall'altro
struct GraphPlot { float x, y, w, h, step; };
static GraphPlot graphPlot(const GraphHist& g, float x, float y, float w, float h) {
    float in = px(ui::GAP_XS);
    GraphPlot p = { x + in, y + in, w - in * 2, h - in * 2, 0 };
    p.step = g.n > 1 ? p.w / (float)(g.n - 1) : p.w;
    return p;
}
// Il riquadro è troppo piccolo per i dati: graphDraw disegna solo il fondo, graphAgeAt non trova niente
static bool graphPlotEmpty(const GraphPlot& p) { return p.w <= 0 || p.h <= 0; }

// Il campione sotto il mouse (x, y) in passi fa, -1 se non è sul grafico o lì non ci sono ancora campioni
static int graphAgeAt(const GraphHist& g, float x, float y, float w, float h, float mx, float my) {
    if (mx < x || mx >= x + w || my < y || my >= y + h || !g.count) return -1;
    GraphPlot p = graphPlot(g, x, y, w, h);
    if (graphPlotEmpty(p)) return -1;
    int age = (int)lroundf((p.x + p.w - mx) / p.step);
    return age >= 0 && age < g.count ? age : -1;
}

// La serie s di g in p, su una scala da 0 a top: la linea in c, spessa th, e se area > 0 l'area sotto.
// Un tratto dello shader per ogni coppia di campioni vicini (graphQuad): la linea obliqua in
// antialias e pochi quadrati; le strisce verticali di rect erano a gradini e costavano di più
// (DESIGN §7, "costo")
static void graphSeries(const GraphHist& g, const GraphPlot& p, int s, float top, float th, float area, uint32_t c) {
    float right = p.x + p.w, bottom = p.y + p.h;
    // La riga della linea per il valore v: dentro il piano anche a 0 e a top, e su pixel interi, così
    // una linea piatta è netta
    auto rowOf = [&](float v) { return p.y + roundf((p.h - th) * (1 - std::min(std::max(v / top, 0.0f), 1.0f))); };
    if (g.count == 1) { // un campione solo: un punto sul bordo destro
        float r = rowOf(graphAt(g, s, 0));
        if (area > 0) rect(right - th, r + th, th, bottom - r - th, fadeA(c, area));
        rect(right - th, r, th, th, c);
        return;
    }
    // Dal più vecchio: il centro della linea sta a metà dello spessore sotto la sua riga. Il
    // rettangolo esce di hw + 1 per lato (graphQuad)
    float hw = th * 0.5f, e = hw + 1;
    for (int a = g.count - 1; a >= 1; a--) {
        float ax = right - a * p.step, bx = right - (a - 1) * p.step;
        float ay = rowOf(graphAt(g, s, a)) + hw, by = rowOf(graphAt(g, s, a - 1)) + hw;
        float y0 = std::max(p.y, std::min(ay, by) - e), y1 = area > 0 ? bottom : std::min(bottom, std::max(ay, by) + e);
        graphQuad(std::max(p.x, ax - e), y0, std::min(right, bx + e), y1, ax, ay, bx, by, hw, area, c);
    }
}

// Il grafico nel riquadro (x, y, w, h), su una scala da 0 a top (graphTop): fondo C_INPUT arrotondato,
// le righe a 25, 50 e 75%, la prima serie con area e linea in C_ACCENT, la seconda solo linea in
// C_GRAPH_2 sopra. hoverAge (graphAgeAt; -1 niente): la linea verticale sul campione sotto il mouse.
// k: l'opacità di tutto (un pannello che compare)
static void graphDraw(const GraphHist& g, float x, float y, float w, float h, float top, int hoverAge, float k = 1) {
    rrect(x, y, w, h, px(ui::R_S), fadeA(C_INPUT, k));
    GraphPlot p = graphPlot(g, x, y, w, h);
    if (graphPlotEmpty(p)) return;
    for (int i = 1; i < ui::GRAPH_GRID; i++) rect(p.x, floorf(p.y + p.h * i / ui::GRAPH_GRID), p.w, 1, fadeA(C_LINE, k));
    if (g.count && top > 0) {
        float th = std::max(1.0f, px(ui::GRAPH_LINE));
        graphSeries(g, p, 0, top, th, ui::GRAPH_AREA_ALPHA, fadeA(C_ACCENT, k));
        if (g.series == 2) graphSeries(g, p, 1, top, th, 0, fadeA(C_GRAPH_2, k));
    }
    if (hoverAge >= 0 && hoverAge < g.count)
        rect(std::min(floorf(p.x + p.w - hoverAge * p.step), p.x + p.w - 1), p.y, 1, p.h, fadeA(C_DIM, k));
}
