// Le funzioni delle animazioni della suite (docs/core/DESIGN.md §5): avvicinamento, evidenziazione
// che sfuma, ease-out. Con le animazioni spente (UI.animations) il valore arriva subito.

// Avvicinamento esponenziale: costante di tempo tau in ms (circa 3·tau per arrivare al 95%).
static float approach(float v, float target, double dt, float tau, float eps) {
    if (!UI.animations || tau <= 0) return target;
    float d = target - v;
    if (fabsf(d) <= eps) return target;
    UI.animActive = true;
    return v + d * (1.0f - expf(-(float)dt / tau));
}

// target < 0: nessuna voce sotto il mouse
static void hoverFadeUpdate(HoverFade& h, int target, double dt) {
    if (target < 0) target = -1;
    if (target != h.cur) {
        if (target >= 0 && target == h.prev) { std::swap(h.cur, h.prev); std::swap(h.a, h.pa); } // ritorno rapido
        else { if (h.cur >= 0) { h.prev = h.cur; h.pa = h.a; } h.cur = target; h.a = 0; }
    }
    h.a = h.cur >= 0 ? approach(h.a, 1, dt, ui::TAU_HOVER_IN, 0.02f) : 0;
    h.pa = approach(h.pa, 0, dt, ui::TAU_HOVER_OUT, 0.02f);
    if (h.pa <= 0) h.prev = -1;
}
static float hoverAlpha(const HoverFade& h, int i) { return i < 0 ? 0 : i == h.cur ? h.a : i == h.prev ? h.pa : 0; }
// Le voci sono state rifatte e la voce attiva ora sta all'indice to: resta accesa com'era, senza
// rientrare, e sulle voci che hanno preso i vecchi indici non resta un fondo che sfuma
static void hoverFadeMoved(HoverFade& h, int to) {
    if (h.cur >= 0 && to >= 0) h.cur = to;
    else { h.cur = -1; h.a = 0; }
    h.prev = -1;
    h.pa = 0;
}

static float easeOut(float t) { t = t < 0 ? 0 : (t > 1 ? 1 : t); float u = 1 - t; return 1 - u * u * u; }
