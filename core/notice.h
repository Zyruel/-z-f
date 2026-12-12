// Gli avvisi della suite: una riga di testo in basso, al posto di una finestra di dialogo (principio
// 6, docs/core/DESIGN.md, "Avvisi"), che scade da sola. Dove si mostra e chi la tiene lo sa l'app:
// notice(), il suo richiamo (core/app-richiami.h), scrive con noticeSet nel Notice giusto.

struct Notice {
    std::wstring text;   // vuoto: nessun avviso
    bool info = false;   // un'informazione (C_ACCENT), non un errore (C_ERR)
    double until = 0;    // quando scade (nowMs)
    uint32_t icon = 0;   // 0, o un'icona (IC_*) prima del testo: ciò che il font del testo non ha (lo scudo)
};

static void noticeSet(Notice& n, const std::wstring& text, bool info, uint32_t icon = 0) {
    n.text = text;
    n.info = info;
    n.icon = icon;
    n.until = nowMs() + (info ? ui::NOTICE_INFO : ui::NOTICE_ERROR);
}

// L'avviso n da x in una barra [y0, y0 + h), fino a maxX: l'icona, se c'è, larga quanto l'altezza del
// testo come quelle della barra di stato (drawBarCount) e dello stesso colore del testo, che la segue a
// GAP_S. Se è vuoto non disegna niente; se è scaduto lo dice l'app, che sa quando lo toglie
[[maybe_unused]] static void drawNotice(float x, float y0, float h, float maxX, const Notice& n) {
    if (n.text.empty()) return;
    uint32_t c = n.info ? C_ACCENT : C_ERR;
    if (n.icon) {
        float iw = (float)F.lineH;
        if (x + iw > maxX) return;
        drawUiIcon(x, y0, iw, h, n.icon, c);
        x += iw + px(ui::GAP_S);
    }
    drawText(x, y0 + floorf((h - F.lineH) * 0.5f), n.text, c, maxX);
}

// L'avviso dell'esito di una scrittura negli appunti (clipSetText, core/text.cpp), da chiamare con
// l'esito che arriva alla finestra (WM_APP_CLIPSET). Riuscita: l'avviso di c.done, se c'è. Non riuscita:
// l'errore, con chi tiene aperti gli appunti se si sa, ma solo se è ancora l'ultima copia chiesta: un
// tentativo vecchio che scade dopo una copia più recente non deve dire che gli appunti non hanno il
// testo. Una copia superata da una più recente (skipped) non dice niente. Un Taglia che non è riuscito
// rimette il testo nella casella prima di chiamarlo: è dell'app, che sa dov'è la casella.
[[maybe_unused]] static void clipSetNotice(const ClipSet& c) {
    if (c.skipped) return;
    if (c.ok) {
        if (c.done) notice(c.done, true);
        return;
    }
    if (c.gen != g_clipSetGen) return;
    std::wstring m = c.fail;
    if (!c.holder.empty()) m += L": gli appunti sono aperti da " + c.holder;
    else if (c.err == ERROR_ACCESS_DENIED) m += L": gli appunti sono aperti da un altro programma";
    if (c.err) m += L" (codice " + std::to_wstring(c.err) + L")";
    notice(m, false);
}
