// Lo stato del motore di una finestra (base.h, ZF_WIN): i puntatori thread_local dei file di core/,
// creati e liberati qui e solo qui, così un'app non deve ricopiarne l'elenco e uno nuovo del motore
// arriva a tutte. Dopo core/tooltip.cpp, l'ultimo file del motore (la struttura del tooltip vuole i
// campi dell'app, TooltipExtra). Lo stato dell'app (con dentro UiState, t_ui) lo crea l'app.

// La finestra nasce, sul suo thread (in [z]f winStateNew). Con le parentesi: i campi senza
// inizializzatore partono da zero
static void coreStateNew() {
    t_f = new GlyphCache();
    t_fi = new IconFont();
    t_fm = new MonoFont();
    t_fs = new StyleFonts();
    t_tip = new Tooltip();
    t_live = new std::shared_ptr<WinLive>(std::make_shared<WinLive>());
    t_icons = new IconSys();
}

// Uno stato della finestra liberato e azzerato; anche per quelli dell'app
template <class X> static void stateDelete(X*& p) { delete p; p = nullptr; } // non T: è la macro del tooltip

// La finestra ha finito, dopo il suo ciclo dei messaggi (in [z]f winStateFree): prima ciò che tiene
// qualcosa fuori dalla memoria della finestra (le richieste di icone nelle code del processo, gli
// oggetti GDI dei caratteri, il device, le icone della finestra), poi lo stato. L'app la chiama dopo
// aver lasciato ciò che è suo e usa il device (in [z]f le texture dei riquadri), e prima di liberare
// il suo stato
static void coreStateFree() {
    iconsWindowClosed();
    textRelease();
    gfxRelease(G);
    winIconRelease();
    stateDelete(t_f);
    stateDelete(t_fi);
    stateDelete(t_fm);
    stateDelete(t_fs);
    stateDelete(t_tip);
    stateDelete(t_live);
    stateDelete(t_icons);
}
