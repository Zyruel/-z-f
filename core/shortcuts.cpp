// [z] — il meccanismo delle scorciatoie: un tasto lega il suo testo a un comando, così menu,
// tooltip e pannello delle opzioni mostrano lo stesso testo e la tastiera esegue lo stesso comando
// del menu. La tabella è dell'app (appShortcuts; in [z]f kShortcuts, options.cpp), con i suoi id di
// comando; l'app esegue il comando di un tasto (shortcutCmd) come la voce di menu.

// Un tasto o gesto. cmd è la voce di menu (l'id dell'app, in [z]f MenuId) che fa la stessa cosa: il
// menu mostra questo testo accanto alla voce, così le scorciatoie sono scritte in un posto solo.
// Un tasto che esegue solo il suo comando ha anche vk e mods (K(...)): l'app lo esegue da qui
// (shortcutCmd; in [z]f onKey e menuRun) e il testo si ricava dal tasto (keyName), quindi ciò che si
// mostra e ciò che succede non possono divergere. I tasti che dipendono dal contesto (in [z]f
// frecce, Esc, Backspace, Ctrl+V, Ctrl+1…9…) hanno solo il testo e restano scritti nell'app.
enum { KC = 1, KS = 2, KA = 4 }; // Ctrl, Shift, Alt
struct ShortcutKey { const wchar_t* text; int cmd; UINT vk; int mods; };
#define K(cmd, mods, vk) { nullptr, cmd, vk, mods } // l'app la toglie (#undef K) dopo la sua tabella
// Fino a tre alternative, mostrate in una riga separate da " · "
struct Shortcut { ShortcutKey keys[3]; const wchar_t* what; };
struct ShortcutGroup { const wchar_t* title; Shortcut* items; int n; };

// La tabella dell'app (appShortcuts), per i for
struct ShortcutTable {
    const ShortcutGroup *b, *e;
    const ShortcutGroup* begin() const { return b; }
    const ShortcutGroup* end() const { return e; }
};
static ShortcutTable shortcutTable() {
    int n = 0;
    const ShortcutGroup* g = appShortcuts(n);
    return { g, g + n };
}

// Nome di un tasto come lo scrive Windows in italiano: "Ctrl+Shift+C", "Alt+↑", "Invio", "Canc"
static std::wstring keyName(UINT vk, int mods) {
    std::wstring s;
    if (mods & KC) s += L"Ctrl+"; // l'ordine di Windows: Ctrl, Alt, Shift (Alt+Shift+P)
    if (mods & KA) s += L"Alt+";
    if (mods & KS) s += L"Shift+";
    switch (vk) {
    case VK_RETURN:    s += L"Invio"; break;
    case VK_DELETE:    s += L"Canc"; break;
    case VK_UP:        s += L"↑"; break;
    case VK_DOWN:      s += L"↓"; break;
    case VK_LEFT:      s += L"←"; break;
    case VK_RIGHT:     s += L"→"; break;
    case VK_OEM_COMMA: s += L","; break;
    case VK_TAB:       s += L"Tab"; break;
    default:
        if (vk >= VK_F1 && vk <= VK_F24) s += L"F" + std::to_wstring(vk - VK_F1 + 1);
        else if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) s += (wchar_t)vk;
        else s += L"?"; // un tasto nuovo nella tabella: va aggiunto qui
    }
    return s;
}

// La prima volta: i testi dei tasti con vk, ricavati dal tasto. I testi restano in memoria per
// tutta la vita del processo (i menu e i tooltip tengono i puntatori). La tabella è del processo: la
// prima finestra che la chiede la completa, con l'inizializzazione di uno statico locale, che C++
// fa una volta sola anche se due thread arrivano insieme (le altre aspettano)
static void shortcutsReady() {
    static const bool done = [] {
        std::vector<std::wstring>* names = new std::vector<std::wstring>;
        size_t n = 0;
        for (const ShortcutGroup& g : shortcutTable())
            for (int i = 0; i < g.n; i++)
                for (const ShortcutKey& k : g.items[i].keys) n += k.vk && !k.text;
        names->reserve(n); // niente riallocazioni: i puntatori restano validi
        for (const ShortcutGroup& g : shortcutTable())
            for (int i = 0; i < g.n; i++)
                for (ShortcutKey& k : g.items[i].keys)
                    if (k.vk && !k.text) { names->push_back(keyName(k.vk, k.mods)); k.text = names->back().c_str(); }
        return true;
    }();
    (void)done;
}

// Il comando del tasto vk con esattamente questi modificatori (KC, KS, KA); 0 se nessuno
static int shortcutCmd(UINT vk, int mods) {
    for (const ShortcutGroup& g : shortcutTable())
        for (int i = 0; i < g.n; i++)
            for (const ShortcutKey& k : g.items[i].keys)
                if (k.vk == vk && k.mods == mods && k.cmd) return k.cmd;
    return 0;
}

// Il tasto che il menu mostra accanto alla voce menuId; "" se il comando non ne ha
static const wchar_t* shortcutFor(int menuId) {
    if (!menuId) return L"";
    shortcutsReady();
    for (const ShortcutGroup& g : shortcutTable())
        for (int i = 0; i < g.n; i++)
            for (const ShortcutKey& k : g.items[i].keys)
                if (k.text && k.cmd == menuId) return k.text;
    return L"";
}

// Le alternative in una riga, come le mostra il pannello: "Ctrl+C · Ctrl+X · Ctrl+V"
static std::wstring shortcutText(const Shortcut& s) {
    shortcutsReady();
    std::wstring t;
    for (const ShortcutKey& k : s.keys) {
        if (!k.text) continue;
        if (!t.empty()) t += L" · ";
        t += k.text;
    }
    return t;
}

// Tutte le alternative di un comando, per i tooltip: "Alt+← · tasto Indietro del mouse o della
// tastiera". La riga intera se il comando è il solo della riga; altrimenti (Ctrl+C · Ctrl+X ·
// Ctrl+V) il suo tasto.
static std::wstring shortcutsOf(int cmd) {
    if (!cmd) return L"";
    shortcutsReady();
    for (const ShortcutGroup& g : shortcutTable())
        for (int i = 0; i < g.n; i++) {
            const Shortcut& s = g.items[i];
            const wchar_t* mine = nullptr;
            bool shared = false;
            for (const ShortcutKey& k : s.keys) {
                if (!k.text) continue;
                if (k.cmd == cmd) mine = k.text;
                else if (k.cmd) shared = true;
            }
            if (mine) return shared ? std::wstring(mine) : shortcutText(s);
        }
    return L"";
}
