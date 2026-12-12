#!/usr/bin/env bash
# [z]f — confronto dei tempi d'avvio di due build, a giri alternati, con le mediane in fondo.
# Uso (da Bash, nella cartella del progetto):
#   bash prove/avvio-confronto.sh [-n giri] [--senza file.txt] <exe prima> <exe nuova> [-- argomenti]
#     -n giri            avvii per build (predefinito 10), alternati: prima, nuova, prima, nuova…
#     --subito           senza aspettare che il PC sia fermo da 2 minuti: solo quando Zyruel ha detto
#                        che lo lascia fermo
#     --senza file.txt   toglie quel file di %APPDATA%\z-f-dev prima di ogni avvio (si ripete per
#                        più file); alla fine i dati di prima tornano (prove/dati-dev.sh)
#     -- argomenti       passati a tutte e due (per esempio -- --profilo=Lavoro)
# Ogni avvio è "--prova-avvio" (main.cpp): dopo la prima icona vera la finestra disegna 120 frame di
# seguito e si chiude da sola; scrive nel registro accanto al suo exe "prova avvio: contenuto",
# "primo fuoco", "icone", e "frame" e "frame 90%" (tempo CPU di un frame, mediana e 90%: le build
# senza questa misura, prima del prompt 032, danno "-"). Si
# leggono solo le righe aggiunte da quell'avvio, così le due build possono stare nella stessa
# cartella e condividere il registro. La build di prima si fa come in /prova sezione 7
# (git worktree nello scratchpad, build.bat z-f dev lì; build.bat dev per un commit di prima del
# prompt 066).
# Ogni avvio porta una finestra in primo piano: lo script parte solo se il PC è fermo da almeno
# 2 minuti (prove/libero.ps1), salvo --subito.
# Perché: fino al prompt 013 i giri alternati e le mediane li faceva ogni volta uno script scritto
# sul momento nello scratchpad.
set -euo pipefail

progetto="$(cd "$(dirname "$0")/.." && pwd)"
cd "$progetto"
giri=10
subito=0
senza=()
while [ $# -gt 0 ]; do
    case "$1" in
        -n) giri="${2:-}"; shift 2 ;;
        --subito) subito=1; shift ;;
        --senza) senza+=("${2:-}"); shift 2 ;;
        *) break ;;
    esac
done
[[ "$giri" =~ ^[1-9][0-9]*$ ]] || { echo "giri non validi: $giri" >&2; exit 1; }
[ $# -ge 2 ] || { echo "uso: bash prove/avvio-confronto.sh [-n giri] [--subito] [--senza file.txt] <exe prima> <exe nuova> [-- argomenti]" >&2; exit 1; }
exe=("$(cygpath -u "$1")" "$(cygpath -u "$2")")
shift 2
[ "${1:-}" = "--" ] && shift
argomenti=("$@")
for e in "${exe[@]}"; do
    [ -f "$e" ] || { echo "non c'è $e" >&2; exit 1; }
    # z-f.exe userebbe i dati veri di Zyruel (%APPDATA%\z-f), e --senza toglierebbe quelli di z-f-dev
    [[ "$(basename "$e")" == z-f-dev*.exe ]] || { echo "solo build di prova (z-f-dev*.exe): $e" >&2; exit 1; }
done
for f in "${senza[@]}"; do
    [[ "$f" =~ ^[a-z0-9-]+\.txt$ ]] || { echo "file non valido: \"$f\" (un nome come profili.txt)" >&2; exit 1; }
done

if [ "$subito" = 0 ]; then
    fermo="$(powershell -NoProfile -File prove/libero.ps1 | tr -d '\r')"
    [ "${fermo:-0}" -ge 120 ] || { echo "il PC è stato usato $fermo s fa: le finestre in primo piano disturberebbero; riprova a PC libero (o --subito, se Zyruel ha detto che lo lascia fermo)" >&2; exit 1; }
fi

dati="$(cygpath -u "$APPDATA")/z-f-dev"
esiti="$(mktemp)"
trap 'rm -f -- "$esiti"' EXIT
if [ ${#senza[@]} -gt 0 ]; then
    # Con una finestra di z-f-dev aperta il ripristino della fine non si farebbe, e i file tolti resterebbero tolti
    aperte="$(tasklist //FI "IMAGENAME eq z-f-dev.exe" //FO CSV //NH | cut -d'"' -f4 | grep -E '^[0-9]+$' | tr '\n' ' ' || true)"
    [ -z "$aperte" ] || { echo "finestre di z-f-dev aperte (PID $aperte): chiudile per PID, poi riprova" >&2; exit 1; }
    bash prove/dati-dev.sh salva avvio-confronto > /dev/null
    trap 'rm -f -- "$esiti"; bash prove/dati-dev.sh rimetti avvio-confronto' EXIT
fi

for i in $(seq 1 "$giri"); do
    for b in 0 1; do
        e="${exe[$b]}"
        log="$(dirname "$e")/z-f-log.txt"
        for f in "${senza[@]}"; do rm -f -- "$dati/$f"; done
        righe=0
        [ -f "$log" ] && righe="$(wc -l < "$log")"
        "$e" --prova-avvio "${argomenti[@]}" || true # aspetta che si chiuda da sola
        # "hh:mm:ss.mmm  prova avvio: contenuto 0x0001     77.7 ms": la voce e il numero prima di "ms"
        tail -n +"$((righe + 1))" "$log" | tr -d '\r' | awk -v b="$b" '
            /prova avvio: (contenuto|primo fuoco|icone|frame|frame 90%) / {
                v = $(NF - 1); sub(/^.*prova avvio: /, ""); sub(/ +0x.*$/, ""); print b "\t" $0 "\t" v
            }' >> "$esiti"
        sleep 0.3
    done
    printf '.'
done
echo

# Mediane per build e voce
printf '%-14s %10s %10s %10s\n' "" "prima" "nuova" "differenza"
for voce in "contenuto" "primo fuoco" "icone" "frame" "frame 90%"; do
    m=()
    for b in 0 1; do
        m[$b]="$(awk -F'\t' -v b="$b" -v v="$voce" '$1 == b && $2 == v { print $3 }' "$esiti" | sort -g |
            awk '{ a[NR] = $1 } END { if (!NR) print "-"; else if (NR % 2) print a[(NR + 1) / 2]; else printf "%.2f\n", (a[NR / 2] + a[NR / 2 + 1]) / 2 }')"
    done
    n="$(awk -F'\t' -v v="$voce" '$1 == 1 && $2 == v' "$esiti" | wc -l)"
    d="-"
    [ "${m[0]}" != "-" ] && [ "${m[1]}" != "-" ] && d="$(awk -v a="${m[0]}" -v c="${m[1]}" 'BEGIN { printf "%+.2f", c - a }')"
    printf '%-14s %10s %10s %10s   (%s avvii)\n' "$voce" "${m[0]}" "${m[1]}" "$d" "$n"
done
echo "tempi in ms: dall'avvio del processo, frame per frame; mediane di $giri giri alternati"
