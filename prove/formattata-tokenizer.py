# [z]f — prova dei tokenizer dell'anteprima formattata (pvJson, pvXml, pvMd) senza interfaccia: copia
# il codice VERO di app\z-f\preview.cpp (PvNode, le classi, i tipi del Markdown, pvLines, le tabelle delle
# estensioni, da pvLineEndOf a pvMd) in build\formattata-tokenizer.cpp, con un main che lo esegue su un
# file: intervalli, nodi e tempo (mediana di 21 giri). Con --righe stampa ogni riga con [classe] dove
# cambia, e i nodi con il testo che resta da chiusi; per un Markdown ogni blocco com'è letto, con gli
# stili tra {} ({g} grassetto, {c} corsivo, {k} codice, {l} link, {b} barrato, {d} tenue, {} normale),
# "·" per l'a capo che è uno spazio e "⏎" per quello che resta. Serve quando lo schermo non c'è, e per
# misurare il tokenizer da solo.
# Uso (da Bash, nella cartella del progetto; i file finti da prove\formattata-prova.py):
#   python -I prove/formattata-tokenizer.py
#   cmd //c '.\build.bat prova build\formattata-tokenizer.cpp'
#   build/formattata-tokenizer.exe <file> [--righe]
import os, re, sys

here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, '..', 'app', 'z-f', 'preview.cpp'), encoding='utf-8').read()
out = os.path.join(here, '..', 'build', 'formattata-tokenizer.cpp')

def between(start, end):
    a = src.index(start)
    return src[a:src.index(end, a)]

node = between('struct PvNode {', '\nstruct PvRes {')
ext_in = between('static bool extIn(', '\n// Formati che WIC legge')
tables = between('static const wchar_t* const kJsonExt[]', '\nstatic const wchar_t* const kBinExt[]')
lines_fn = between('static void pvLines(std::wstring& w, PvRes& o) {', '\n// ')
toks = between('// Fine della riga L di o (in PvRes::lines)', '// Contenuto di una cartella')
assert 'static void pvXml(PvRes& o)' in toks and 'static void pvJson(PvRes& o)' in toks and 'static void pvMd(PvRes& o)' in toks
assert 'struct MdBlock {' in node and 'kMdExt' in tables
kmax = re.search(r'static const int kPvLineMax = \d+;', src).group(0)

head = r'''// Creato da prove\formattata-tokenizer.py: non si modifica a mano
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <chrono>
#include <io.h>
#include <fcntl.h>
''' + kmax + '\n' + node + r'''
struct PvRes { // solo i campi del testo
    std::wstring text;
    std::vector<uint32_t> lines;
    int lineCount = 0;
    bool truncated = false;
    std::vector<uint32_t> syn;
    std::vector<PvNode> nodes;
    bool xml = false;
    std::vector<MdBlock> md;
    std::vector<MdRun> mdRuns;
};
''' + ext_in + '\n' + tables + '\n'

main = r'''
static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static const char* kCls = "PKSNLTC"; // punteggiatura, chiave/attributo, stringa, numero/entità, letterale/tag, testo, commento

// Il file come lo legge l'anteprima: al massimo 256 KB (kPvTextMax), UTF-8 con o senza BOM
static bool load(const wchar_t* path, PvRes& o) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rb") || !f) return false;
    std::string b;
    char buf[65536];
    size_t k;
    while ((k = fread(buf, 1, sizeof buf, f)) > 0) b.append(buf, k);
    fclose(f);
    if (b.size() > 256 * 1024) { b.resize(256 * 1024); o.truncated = true; }
    size_t off = b.size() >= 3 && (uint8_t)b[0] == 0xEF ? 3 : 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, b.data() + off, (int)(b.size() - off), nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    if (n) MultiByteToWideChar(CP_UTF8, 0, b.data() + off, (int)(b.size() - off), &w[0], n);
    pvLines(w, o);
    return true;
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { fwprintf(stderr, L"uso: formattata-tokenizer <file> [--righe]\n"); return 2; }
    _setmode(_fileno(stdout), _O_U8TEXT); // wprintf in UTF-8 (altrimenti le lettere accentate diventano ?)
    bool dump = argc > 2 && !wcscmp(argv[2], L"--righe");
    const wchar_t* ext = wcsrchr(argv[1], L'.');
    bool json = ext && extIn(ext, kJsonExt), xml = ext && extIn(ext, kXmlExt), md = ext && extIn(ext, kMdExt);
    if (!json && !xml && !md) { wprintf(L"né JSON né XML né Markdown per l'anteprima: resta testo semplice\n"); return 0; }
    std::vector<double> ms;
    PvRes o;
    for (int r = 0; r < 21; r++) {
        PvRes x;
        if (!load(argv[1], x)) { wprintf(L"non si apre\n"); return 1; }
        double t0 = now();
        if (json) pvJson(x); else if (xml) pvXml(x); else pvMd(x);
        ms.push_back(now() - t0);
        if (r == 20) {
            o.text.swap(x.text); o.lines.swap(x.lines); o.syn.swap(x.syn); o.nodes.swap(x.nodes); o.xml = x.xml; o.truncated = x.truncated;
            o.md.swap(x.md); o.mdRuns.swap(x.mdRuns);
        }
    }
    std::sort(ms.begin(), ms.end());
    if (md) {
        wprintf(L"%zu caratteri%ls, %zu blocchi, %zu pezzi, tokenizer %.3f ms (min %.3f, max %.3f)\n", o.text.size(),
                o.truncated ? L" (tagliato)" : L"", o.md.size(), o.mdRuns.size(), ms[10], ms[0], ms[20]);
        if (!dump) return 0;
        static const wchar_t* kKind[] = { L"P", L"H", L"CODICE", L"COME NEL FILE", L"HTML", L"LINEA", L"TABELLA" };
        static const wchar_t kSt[] = L"gcklbd"; // grassetto, corsivo, codice, link, barrato, tenue
        for (size_t b = 0; b < o.md.size(); b++) {
            const MdBlock& k = o.md[b];
            std::wstring head = kKind[k.kind];
            if (k.kind == MD_HEAD) head += std::to_wstring(k.level);
            if (k.list) head += L" elenco " + std::to_wstring(k.list);
            if (k.quote) head += L" citazione " + std::to_wstring(k.quote);
            if (k.mark == 1) head += L" \x2022";
            if (k.mark == 2) head += L" " + o.text.substr(k.mk0, k.mk1 - k.mk0);
            wprintf(L"%ls[%ls]%ls ", k.gap == 2 ? L"\n\n" : k.gap ? L"\n" : L"", head.c_str(), k.gap ? L"" : L"");
            int cur = 0;
            std::wstring row;
            for (uint32_t r = k.r0; r < k.r1; r++) {
                const MdRun& x = o.mdRuns[r];
                int s = x.st & 63;
                if (s != cur) {
                    row += L'{';
                    for (int i = 0; i < 6; i++) if (s & (1 << i)) row += kSt[i];
                    row += L'}';
                    cur = s;
                }
                if (x.st & MS_SOFT) row += L'\x00B7';
                else if (x.st & MS_HARD) row += L"\x23CE\n    ";
                else if (x.st & MS_CELL) // inizio di una cella, con l'allineamento: | < ^ > (nessuno, sinistra, centro, destra)
                    row += x.st & MS_CENTER ? L"|^ " : x.st & MS_RIGHT ? L"|> " : x.st & MS_LEFT ? L"|< " : L"| ";
                else row += o.text.substr(x.s, x.e - x.s);
            }
            wprintf(L"%ls\n", row.c_str());
        }
        return 0;
    }
    wprintf(L"%zu caratteri, %zu righe%ls, %zu intervalli, %zu nodi, tokenizer %.3f ms (min %.3f, max %.3f)\n",
            o.text.size(), o.lines.size(), o.truncated ? L" (tagliato)" : L"", o.syn.size(), o.nodes.size(), ms[10], ms[0], ms[20]);
    if (!dump) return 0;
    size_t k = 0;
    for (size_t L = 0; L < o.lines.size(); L++) {
        uint32_t s = o.lines[L], e = pvLineEndOf(o, (int)L);
        std::wstring row;
        for (uint32_t i = s; i < e; i++) {
            while (k < o.syn.size() && (o.syn[k] >> 3) <= i) {
                if ((o.syn[k] >> 3) == i) { row += L'['; row += (wchar_t)kCls[o.syn[k] & 7]; row += L']'; }
                k++;
            }
            row += o.text[i];
        }
        wprintf(L"%3zu %ls\n", L, row.c_str());
    }
    for (const PvNode& nd : o.nodes) {
        std::wstring pre = o.text.substr(o.lines[(size_t)nd.line], nd.open + 1 - o.lines[(size_t)nd.line]);
        std::wstring post = o.text.substr(nd.close, pvLineEndOf(o, nd.endLine) - nd.close);
        wprintf(L"nodo righe %d-%d: %ls ... %u voc%ls %ls\n", nd.line, nd.endLine, pre.c_str(), nd.items, nd.items == 1 ? L"e" : L"i", post.c_str());
    }
    return 0;
}
'''
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, 'w', encoding='utf-8') as f:
    f.write(head + '\n' + lines_fn + '\n' + toks + main)
print('ok:', os.path.normpath(out))
