#!/usr/bin/env bash
# [z] — confronto di un programma di prove\ prima e dopo un cambio: compilato sul codice di un commit
# e sul codice della cartella, eseguito a giri alternati, con le mediane di ogni misura e, se il
# programma sa fare "verifica", le sue righe confrontate.
# Uso (da Bash, nella cartella del progetto):
#   bash prove/confronto.sh <prove/programma.cpp> [ref, predefinito HEAD] [giri, predefinito 5]
# Prima: una copia di lavoro temporanea sul ref (git worktree, in build\confronto-prima), con il
# programma della cartella, il build.bat della cartella (le stesse opzioni di cl per tutti e due),
# gli shader di build\ e, se il programma compila [z]f senza wWinMain (ZF_NO_MAIN) e il ref non ha
# ancora la guardia, app\z-f\main.cpp della cartella. La copia si toglie alla fine, anche se la
# compilazione o un'esecuzione falliscono.
# Le opzioni di cl (librerie, /Ibuild) sono quelle scritte in cima al programma, nella riga
# "build.bat prova prove\<programma>.cpp …": un posto solo.
# I due exe vanno in build\misura\ (<programma>-prima.exe e -dopo.exe), dove si eseguono: il registro
# dei rallentamenti va accanto all'exe e non in build\z-f-log.txt.
# Misure: ogni riga dell'uscita con "<etichetta>  <numero> ms" (la prima coppia numero-ms della
# riga). I giri si alternano prima-dopo, dopo-prima…, perché un PC che si scalda o si libera non
# favorisca sempre lo stesso exe. Per ogni etichetta: mediana, minimo e massimo dei due, differenza
# delle mediane in percento; "*" dove gli intervalli minimo–massimo non si toccano.
# Verifica: se il sorgente nomina "verifica", ogni exe si esegue una volta con quell'argomento e si
# confrontano, riga per riga nell'ordine, solo numero e impronta (gli ultimi due campi, "n  impronta
# esadecimale"): le etichette possono cambiare tra le due versioni.
# Perché: nel prompt 069 il confronto si è fatto a mano due volte (copia di lavoro, 5 giri, mediane
# con uno script del momento); il 079 e l'080 chiedono lo stesso (CLAUDE.md, principio 2).
set -euo pipefail

progetto="$(cd "$(dirname "$0")/.." && pwd)"
cd "$progetto"
uso="uso: bash prove/confronto.sh <prove/programma.cpp> [ref, predefinito HEAD] [giri, predefinito 5]"
[ $# -ge 1 ] && [ $# -le 3 ] || { echo "$uso" >&2; exit 1; }
sorgente="${1//\\//}"
nome="$(basename "$sorgente" .cpp)"
ref="${2:-HEAD}"
giri="${3:-5}"
[ -f "prove/$nome.cpp" ] || { echo "non c'è prove/$nome.cpp" >&2; echo "$uso" >&2; exit 1; }
[[ "$giri" =~ ^[1-9][0-9]*$ ]] || { echo "giri non validi: $giri" >&2; exit 1; }
commit="$(git rev-parse --verify -q "$ref^{commit}")" || { echo "ref sconosciuto: $ref" >&2; exit 1; }

# Le opzioni di cl dalla riga di compilazione in cima al programma (fino all'apice di chiusura)
opzioni="$(awk -v p="prove\\\\$nome.cpp" '
    /build\.bat prova / && (i = index($0, p)) { s = substr($0, i + length(p)); sub(/'"'"'.*$/, "", s); print s; exit }' "prove/$nome.cpp")"
opzioni="$(echo "$opzioni" | sed 's/^ *//; s/ *$//')"

wt="build/confronto-prima"
misura="build/misura"
tmp="$(mktemp -d)"
# vctip.exe (la telemetria di MSVC) resta vivo qualche secondo dopo cl con la cartella corrente nella
# copia, che intanto non si può togliere: subito dopo una compilazione fallita succedeva sempre
togli_copia() {
    local i
    for i in $(seq 1 30); do
        [ -d "$wt" ] || break
        git worktree remove --force "$wt" 2>/dev/null || rm -rf -- "$wt" 2>/dev/null || sleep 1
    done
    git worktree prune
    [ ! -d "$wt" ] || echo "la copia $wt non si è potuta togliere: la tiene un processo; toglila con rm -rf e git worktree prune" >&2
    rm -rf -- "$tmp"
}
# Una copia rimasta da un'esecuzione interrotta si toglie solo se è davvero una copia di lavoro di git
if [ -e "$wt" ]; then
    git worktree list --porcelain | grep -qx "worktree $(cygpath -m "$progetto")/$wt" ||
        { echo "$wt esiste e non è una copia di lavoro di git: guardala e toglila a mano" >&2; exit 1; }
    git worktree remove --force "$wt"
fi
trap togli_copia EXIT

# Compila prove\<nome>.cpp nella cartella data (quella del progetto o la copia): l'uscita di cl
# si mostra tutta solo se fallisce; se riesce, solo gli avvisi (CLAUDE.md: zero avvisi)
compila() {
    local dove="$1" chi="$2" out="$tmp/cl-$2.txt"
    if ! (cd "$dove" && cmd //c ".\\build.bat prova prove\\$nome.cpp $opzioni") > "$out" 2>&1; then
        echo "compilazione $chi fallita:" >&2
        cat "$out" >&2
        exit 1
    fi
    if grep -qi 'warning' "$out"; then echo "avvisi nella compilazione $chi:"; grep -i 'warning' "$out"; fi
}

echo "prima: $(git log -1 --format='%h %s' "$commit")"
echo "dopo:  la cartella ($(git log -1 --format='%h' HEAD)$( [ -z "$(git status --porcelain -uno)" ] || echo ' con modifiche non committate'))"
echo "opzioni di cl: ${opzioni:-nessuna}"
git worktree add --detach -q "$wt" "$commit"
mkdir -p "$wt/prove" "$wt/build" "$misura"
cp "prove/$nome.cpp" "$wt/prove/"
cp build.bat "$wt/"
for s in build/shader_vs.h build/shader_ps.h; do [ -f "$s" ] && cp "$s" "$wt/build/"; done
if grep -q '^#define ZF_NO_MAIN' "prove/$nome.cpp" && [ -f "$wt/app/z-f/main.cpp" ] && ! grep -q 'ZF_NO_MAIN' "$wt/app/z-f/main.cpp"; then
    echo "il ref non ha la guardia ZF_NO_MAIN: app/z-f/main.cpp della cartella"
    cp app/z-f/main.cpp "$wt/app/z-f/"
fi
compila "$wt" prima
cp "$wt/build/$nome.exe" "$misura/$nome-prima.exe"
compila . dopo
cp "build/$nome.exe" "$misura/$nome-dopo.exe"
exe=("$misura/$nome-prima.exe" "$misura/$nome-dopo.exe")
quale=(prima dopo)

# Esegue un exe da build\misura (il registro accanto all'exe); un'uscita diversa da 0 ferma tutto
esegui() {
    local b="$1" out="$2"
    shift 2
    if ! (cd "$misura" && "./$(basename "${exe[$b]}")" "$@") > "$out" 2>&1; then
        echo "l'exe ${quale[$b]} è uscito con un errore; le ultime righe:" >&2
        tail -n 20 "$out" >&2
        exit 1
    fi
}

# Le misure: "b<TAB>etichetta<TAB>valore"; un'etichetta ripetuta nello stesso giro prende "#2", "#3"…
for i in $(seq 1 "$giri"); do
    ordine="0 1"
    [ $((i % 2)) = 0 ] && ordine="1 0"
    for b in $ordine; do
        esegui "$b" "$tmp/giro.txt"
        tr -d '\r' < "$tmp/giro.txt" | awk -v b="$b" '
            match($0, / +-?[0-9]+(\.[0-9]+)? ms( |$)/) {
                et = substr($0, 1, RSTART - 1); sub(/^ +/, "", et)
                v = substr($0, RSTART, RLENGTH); sub(/ ms.*$/, "", v); sub(/^ +/, "", v)
                if (et == "") next
                k = ++visto[et]; if (k > 1) et = et " #" k
                print b "\t" et "\t" v
            }' >> "$tmp/misure.txt"
    done
    printf '.'
done
echo

if [ ! -s "$tmp/misure.txt" ]; then
    echo "misure: nessuna riga \"<etichetta>  <numero> ms\" nell'uscita"
else
    awk -F'\t' -v giri="$giri" '
        function ordina(a, n,   i, j, t) { for (i = 2; i <= n; i++) { t = a[i]; for (j = i - 1; j >= 1 && a[j] > t; j--) a[j + 1] = a[j]; a[j + 1] = t } }
        function mediana(a, n) { return n % 2 ? a[(n + 1) / 2] : (a[n / 2] + a[n / 2 + 1]) / 2 }
        {
            if (!(($2) in noto)) { noto[$2] = 1; et[++ne] = $2; if (length($2) > w) w = length($2) }
            n[$1, $2]++; val[$1, $2, n[$1, $2]] = $3 + 0
        }
        END {
            if (w < 8) w = 8
            printf "%-" w "s  %-29s   %-29s\n", "", "prima", "dopo"
            printf "%-" w "s  %9s %9s %9s   %9s %9s %9s  %8s\n", "", "mediana", "min", "max", "mediana", "min", "max", "diff."
            sep = 0
            for (e = 1; e <= ne; e++) {
                k = et[e]
                for (b = 0; b <= 1; b++) {
                    m = n[b, k]; delete a
                    for (i = 1; i <= m; i++) a[i] = val[b, k, i]
                    ordina(a, m)
                    if (m) { med[b] = mediana(a, m); lo[b] = a[1]; hi[b] = a[m]; c[b] = sprintf("%9.3f %9.3f %9.3f", med[b], lo[b], hi[b]) }
                    else c[b] = sprintf("%9s %9s %9s", "-", "-", "-")
                    cnt[b] = m
                }
                d = "-"; segno = ""
                if (cnt[0] && cnt[1]) {
                    if (med[0] != 0) d = sprintf("%+.1f%%", 100 * (med[1] - med[0]) / med[0])
                    if (hi[1] < lo[0] || lo[1] > hi[0]) { segno = " *"; sep++ }
                }
                printf "%-" w "s  %s   %s  %8s%s\n", k, c[0], c[1], d, segno
            }
            printf "ms, %d giri alternati; ", giri
            if (sep) printf "* gli intervalli min–max non si toccano: %d righe su %d\n", sep, ne
            else printf "tutti gli intervalli si toccano: uguali entro il rumore\n"
        }' "$tmp/misure.txt"
fi

# La verifica: solo se il programma la prevede
if grep -q '"verifica"' "prove/$nome.cpp"; then
    for b in 0 1; do
        esegui "$b" "$tmp/v$b.txt" verifica
        # "etichetta  n  impronta": numero e impronta per il confronto, la riga intera per mostrarla
        tr -d '\r' < "$tmp/v$b.txt" | awk '$NF ~ /^[0-9a-f]+$/ && $(NF - 1) ~ /^[0-9]+$/ { print $(NF - 1) " " $NF "\t" $0 }' > "$tmp/r$b.txt"
    done
    n0="$(wc -l < "$tmp/r0.txt")"
    n1="$(wc -l < "$tmp/r1.txt")"
    [ "$n0" -gt 0 ] || { echo "verifica: nessuna riga \"etichetta  n  impronta\" dall'exe di prima"; exit 1; }
    diverse="$(paste -d'\n' "$tmp/r0.txt" "$tmp/r1.txt" | awk -F'\t' '
        NR % 2 { k0 = $1; r0 = $2; next }
        $1 != k0 { printf "  riga %d\n    prima: %s\n    dopo:  %s\n", NR / 2, r0, $2; d++ }
        END { exit d > 0 }')" && uguali=1 || uguali=0
    if [ "$n0" != "$n1" ]; then
        echo "verifica: righe diverse di numero (prima $n0, dopo $n1)"
        [ -n "$diverse" ] && echo "$diverse"
        exit 1
    elif [ "$uguali" = 1 ]; then
        echo "verifica: uguali ($n0 righe)"
    else
        echo "verifica: diverse"
        echo "$diverse"
        exit 1
    fi
fi
