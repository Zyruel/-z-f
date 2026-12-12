// Il pannello F12 della suite: le misure della finestra (frame, Present, vsync, messaggi lenti,
// memoria, avvio, GPU) in righe con titoli, in una o più colonne. Le righe dell'app (in [z]f la
// cartella, l'osservatore, l'anteprima, le miniature…) arrivano da appStatsRows, nei tre punti di
// StatsPart; il disegno lo chiama l'app dal suo appDrawWindow, dove il pannello deve stare.

// Le righe del pannello: un titolo (head) o un'etichetta con il suo valore
struct StatsRows {
    static const int MAX = 128; // con tutte le sezioni aperte [z]f ne usa una settantina
    struct Row { const wchar_t* label; wchar_t val[96]; bool head; };
    Row r[MAX];
    int n = 0;
    void head(const wchar_t* t) {
        if (n >= MAX) return;
        r[n].label = t; r[n].val[0] = 0; r[n].head = true; n++;
    }
    // Un valore scritto con fmt (_vsnwprintf), tagliato a 95 caratteri
    void rowf(const wchar_t* t, const wchar_t* fmt, ...) {
        if (n >= MAX) return;
        va_list a;
        va_start(a, fmt);
        r[n].label = t; r[n].head = false;
        _vsnwprintf(r[n].val, 95, fmt, a); r[n].val[95] = 0; n++;
        va_end(a);
    }
    // Un numero con un testo dopo: row(L"lettura", L"%.2f ms%s", ms, L"")
    void row(const wchar_t* t, const wchar_t* fmt, double v, const wchar_t* extra) { rowf(t, fmt, v, extra); }
    // Un tempo con il peggiore
    void row2(const wchar_t* t, double v, double mx) { rowf(t, L"%.2f ms · peggiore %.2f", v, mx); }
};

// Dove l'app aggiunge le sue righe: in cima (prima dei tempi del frame), dopo i messaggi lenti
// (prima di risoluzione e memoria), nell'avvio dopo l'icona della finestra
enum StatsPart { STATS_TOP, STATS_MIDDLE, STATS_STARTUP };

// Il punto (x, y) è sotto il pannello F12 com'era all'ultimo frame: a ciò che sta sotto non arriva
// niente, né clic, né hover, né tooltip (DESIGN, "Pannello F12"). L'app lo guarda prima di cercare
// l'elemento sotto il mouse (in [z]f statsAt, che con un menu o un pannello sopra F12 dà false)
static bool statsCovers(int x, int y) {
    return UI.statsW > 0 && x >= UI.statsX && x < UI.statsX + UI.statsW && y >= UI.statsY && y < UI.statsY + UI.statsH;
}

// F12 apre o chiude il pannello. I peggiori ripartono da zero a ogni apertura e chiusura: si legge
// quello che succede da quando lo si guarda, non un picco di prima (l'avvio, un cambio di DPI). Quelli
// dell'app li azzera appStatsReset
static void statsToggle() {
    UI.showStats = !UI.showStats;
    UI.statsOpenedAt = nowMs();
    UI.execMax = UI.gpuMax = UI.prepMax = UI.presentMax = UI.ctxWaitMax = 0;
    UI.slowMsgMs = UI.waitMax = 0;
    UI.slowMsg = 0;
    UI.slowMsgCount = 0;
    appStatsReset();
    UI.dirty = true;
}

// Il pannello, se F12 è aperto: nel riquadro che finisce a destra in right, sotto bodyY (l'inizio del
// contenuto) e sopra barsTop (le barre in fondo). Lo dice UI.statsX/Y/W/H (statsW 0: chiuso)
static void drawStats(float right, float bodyY, float barsTop) {
    UI.statsW = 0;
    if (!UI.showStats) return;
    StatsRows s;
    appStatsRows(s, STATS_TOP);
    s.row2(L"frame: preparazione (CPU)", UI.frameMs, UI.prepMax);
    s.row2(L"frame: lavoro GPU (timestamp)", UI.gpuMs, UI.gpuMax);
    s.row2(L"frame: fine disegno (con attese)", UI.execMs, UI.execMax);
    s.row2(L"Present", UI.presentMs, UI.presentMax);
    s.row2(L"attesa del contesto (altre finestre)", UI.ctxWaitMs, UI.ctxWaitMax);
    s.rowf(L"messaggio più lento", L"0x%04X · %.2f ms · %d sopra %g ms", UI.slowMsg, UI.slowMsgMs, UI.slowMsgCount, ui::LOG_MSG_F12);
    s.row(L"attesa vsync più lunga", L"%.2f ms%s", UI.waitMax, L"");
    appStatsRows(s, STATS_MIDDLE);
    s.rowf(L"risoluzione", L"%d × %d", G.w, G.h);
    {
        // Il peso del processo, il riferimento per ogni funzione nuova (memoria e oggetti GDI e
        // USER, che Windows limita per processo). K32GetProcessMemoryInfo è in kernel32: nessuna
        // DLL in più. Costa qualche microsecondo, solo con F12 aperto.
        PROCESS_MEMORY_COUNTERS_EX pm = {};
        pm.cb = sizeof(pm);
        if (K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pm, sizeof(pm)))
            s.rowf(L"memoria: privata · working set", L"%.1f MB · %.1f MB (picco %.1f)", pm.PrivateUsage / 1048576.0,
                   pm.WorkingSetSize / 1048576.0, pm.PeakWorkingSetSize / 1048576.0);
        HANDLE self = GetCurrentProcess();
        s.rowf(L"oggetti GDI · USER", L"%lu (picco %lu) · %lu (picco %lu)", GetGuiResources(self, GR_GDIOBJECTS),
               GetGuiResources(self, GR_GDIOBJECTS_PEAK), GetGuiResources(self, GR_USEROBJECTS),
               GetGuiResources(self, GR_USEROBJECTS_PEAK));
    }
    double total = UI.startupMs;
    double stFirst = total - UI.stWait;
    s.head(L"Avvio (dalla creazione del processo)");
    s.row(L"caricamento → main", L"%.1f ms%s", UI.stMain, L"");
    s.rowf(L"GPU", L"%s (%s)", G.d->adapterName, kGpuPrefName[g_gpuPref]);
    if (UI.themeStartMs >= 0) s.row(L"tema prima della finestra", L"%.3f ms%s", UI.themeStartMs, L"");
    s.row(L"finestra visibile", L"a %.1f ms%s", UI.stWindow, L"");
    bool hybrid = g_gpuPref == GPU_HYBRID;
    if (hybrid || G.d->isWarp) {
        double d = UI.switched ? UI.warpDevMs : G.d->deviceMs, w = UI.switched ? UI.warpSwapMs : G.swapMs;
        s.row(L"WARP: device + swapchain", L"%.1f ms%s", d + w, L"");
    }
    if (!G.d->isWarp) {
        s.row(L"GPU: device (driver)", L"%.1f ms%s", G.d->deviceMs, hybrid ? L" (in parallelo)" : L"");
        s.row(L"GPU: altre risorse", L"%.1f ms%s", G.d->resMs, hybrid ? L" (in parallelo)" : L"");
        s.row(L"GPU: swapchain", L"%.1f ms%s", G.swapMs, L"");
    }
    s.row(L"shader", L"%.1f ms%s", g_shaderMs, g_shadersPrecompiled ? L" (precompilati)" : L" (a runtime)");
    s.row(L"grafica sul thread UI", L"%.1f ms%s", UI.stGfx - UI.stWindow, L"");
    s.row(L"font", L"%.1f ms%s", UI.stFont - UI.stGfx, L"");
    s.row(L"attesa prima lettura", L"%.1f ms%s", UI.stWait - UI.stFont, L"");
    s.row(L"primo frame", L"%.1f ms%s", stFirst, L"");
    {
        wchar_t ex[48];
        _snwprintf(ex, 47, L" (%d glifi)", F.rasterCount); ex[47] = 0;
        s.row(L"  di cui rasterizzare glifi", L"%.1f ms%s", F.rasterMs, ex);
    }
    s.row(L"contenuto visibile", L"a %.1f ms%s", total, L"");
    if (UI.stActivate >= 0) s.row(L"attivazione (dopo il primo frame)", L"%.1f ms%s", UI.stActivate, L"");
    if (UI.iconMs >= 0) s.row(L"icona della finestra (dopo il primo frame)", L"%.1f ms%s", UI.iconMs, L"");
    appStatsRows(s, STATS_STARTUP);
    if (hybrid) {
        if (UI.switched) {
            wchar_t ex[48];
            _snwprintf(ex, 47, L" (costo %.1f ms)", UI.switchCost); ex[47] = 0;
            s.row(L"passaggio WARP → GPU", L"a %.1f ms%s", UI.switchAt, ex);
        } else {
            s.rowf(L"passaggio WARP → GPU", L"in attesa del driver");
        }
    }
    StatsRows::Row* rows = s.r;
    int nr = s.n;

    // Il pannello resta nella finestra, tra bodyY e barsTop (le righe in alto e le barre in fondo,
    // che dice l'app): con molte righe (in [z]f gruppi, filtro, collegamenti, un trascinamento) o in
    // una finestra bassa uscirebbe in alto, e le prime, le più guardate, non si vedrebbero. Le righe
    // che non ci stanno in una colonna vanno
    // in colonne affiancate, verso sinistra; se neanche così ci stanno (finestra bassa e stretta)
    // si perdono le ultime, mai le prime. In [z]f, con più riquadri, sta in quello attivo (right)
    float R = right;
    float lh = (float)F.lineH + px(ui::GAP_S), colGap = px(ui::GAP_XL);
    float pw = std::min(px(ui::STATS_W), R - 2 * UI.padX - UI.sbW); // anche nella finestra più stretta
    float top = bodyY + px(ui::GAP_M), bottom = barsTop - px(ui::GAP_M);
    int fit = std::max(1, (int)((bottom - top - px(ui::GAP_XL) - lh) / lh)); // righe per colonna ("F12 chiude" a parte)
    int maxCols = std::max(1, (int)((R - 2 * UI.padX - UI.sbW + colGap) / (pw + colGap)));
    constexpr int kMaxCols = 8; // le righe sono al più 128: 8 colonne bastano fino a 16 righe per colonna
    int colLim = std::min(maxCols, kMaxCols);
    int cols = std::min(colLim, (nr + fit - 1) / fit);
    int per = std::min(fit, (nr + cols - 1) / cols); // colonne della stessa altezza, entro fit
    int colStart[kMaxCols] = {}, colEnd[kMaxCols] = {}, colRows = 0, nc = 0;
    // Un titolo spostato nella colonna dopo può lasciare righe in più: una colonna ancora, se c'è posto
    for (int st = 0; st < nr && nc < colLim; nc++) {
        int end = std::min(nr, st + (nc >= cols - 1 ? fit : per));
        if (end < nr && end - 1 > st && rows[end - 1].head) end--; // un titolo non resta in fondo a una colonna
        colStart[nc] = st; colEnd[nc] = end;
        colRows = std::max(colRows, end - st);
        st = end;
    }
    cols = nc;
    float ph = colRows * lh + px(ui::GAP_XL) + lh, pwAll = cols * pw + (cols - 1) * colGap;
    PanelEnter e = panelEnter(UI.statsOpenedAt, ui::DUR_MENU);
    float k = e.k;
    float sx = R - pwAll - UI.padX - UI.sbW, sy = barsTop - ph - px(ui::GAP_M) - e.dy; // sopra le barre in fondo
    drawPanel(sx, sy, pwAll, ph, px(ui::R_M), k);
    UI.statsX = sx; UI.statsY = sy; UI.statsW = pwAll; UI.statsH = ph; // a ciò che copre non arriva niente
    for (int c = 0; c < cols; c++) {
        float yy = sy + px(ui::GAP_M);
        float lx = sx + c * (pw + colGap) + px(ui::GAP_L), vx = sx + c * (pw + colGap) + pw - px(ui::GAP_L);
        for (int i = colStart[c]; i < colEnd[c]; i++, yy += lh) {
            if (rows[i].head) { drawText(lx, yy, rows[i].label, (int)wcslen(rows[i].label), fadeA(C_ACCENT, k)); continue; }
            int vn = (int)wcslen(rows[i].val);
            if (wcscmp(rows[i].label, L"GPU") != 0) decimalComma(rows[i].val, vn); // il nome della scheda video resta com'è
            float vw = (float)textWidth(rows[i].val, vn);
            // Il valore vince: un'etichetta che non ci sta finisce in "…" invece di passarci sotto
            drawText(lx + px(ui::GAP_M), yy, rows[i].label, (int)wcslen(rows[i].label), fadeA(C_DIM, k), vx - vw - px(ui::GAP_M));
            drawText(vx - vw, yy, rows[i].val, vn, fadeA(C_TEXT, k));
        }
    }
    const wchar_t* foot = L"F12 chiude";
    drawText(sx + px(ui::GAP_L), sy + px(ui::GAP_M) + colRows * lh, foot, (int)wcslen(foot), fadeA(C_DIM, k));
}
