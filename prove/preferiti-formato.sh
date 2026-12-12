#!/usr/bin/env bash
# [z]f — prova di preferiti.txt senza schermo: righe vecchie e nuove lette e riscritte da z-f-dev.
# Uso (da Bash, nella cartella del progetto, con build\z-f-dev.exe compilata):
#   bash prove/preferiti-formato.sh
# Scrive in %APPDATA%\z-f-dev\preferiti.txt una riga per caso su una cartella di prova
# (prove/cartella.sh preferiti), avvia z-f-dev ridotta a icona e senza attivarla (non prende la
# tastiera), aspetta che riscriva il file, la chiude per PID e confronta il file con quello atteso.
# Alla fine rimette i dati di prima (prove/dati-dev.sh) e toglie la cartella di prova.
# I casi: cartella e file scritti come prima della 1.0.0-beta.11 (senza il terzo campo), uno zip
# (file già dal nome), una cartella segnata `file` per sbaglio, un nome dato a mano a una
# cartella, un file col nome (con una lettera accentata, per l'UTF-8), un nome uguale a quello
# della cartella (non si scrive), un file che non c'è (resta com'è: niente dice al disco che cosa sia).
# Perché: nei prompt 012 e dopo questa prova si è fatta a mano tre volte.
set -euo pipefail

progetto="$(cd "$(dirname "$0")/.." && pwd)"
cd "$progetto"
dati="$(cygpath -u "$APPDATA")/z-f-dev"
exe="build/z-f-dev.exe"
[ -f "$exe" ] || { echo "manca $exe: prima cmd //c '.\\build.bat z-f dev'" >&2; exit 1; }

pids() { tasklist //FI "IMAGENAME eq z-f-dev.exe" //FO CSV //NH | cut -d'"' -f4 | grep -E '^[0-9]+$' || true; }
# Un'altra finestra di z-f-dev riscriverebbe preferiti.txt coi suoi preferiti, e il ripristino
# della fine non si potrebbe fare.
aperte="$(pids | tr '\n' ' ')"
[ -z "$aperte" ] || { echo "finestre di z-f-dev aperte (PID $aperte): chiudile per PID, poi riprova" >&2; exit 1; }

bash prove/dati-dev.sh salva preferiti-formato > /dev/null
w="$(bash prove/cartella.sh preferiti | tail -1)"
copia="$(cygpath -u "$LOCALAPPDATA")/Temp/z-f-prova/dati-preferiti-formato"
pid=""
viva() { tasklist //FI "PID eq $1" //NH | grep -q z-f-dev; }
fine() {
    set +e # il ripristino va fino in fondo anche se un passo fallisce
    if [ -n "$pid" ] && viva "$pid"; then
        taskkill //F //PID "$pid" > /dev/null
        for _ in $(seq 1 20); do viva "$pid" || break; sleep 0.25; done
    fi
    bash prove/dati-dev.sh rimetti preferiti-formato
    # rimetti lascia i file che prima non c'erano: senza preferiti.txt prima, si toglie quello della prova
    [ -e "$copia/preferiti.txt" ] || rm -f -- "$dati/preferiti.txt"
    bash prove/cartella.sh --via preferiti > /dev/null
}
trap fine EXIT

T=$'\t'
# Le righe scritte e quelle attese, in coppia: "scritta|attesa" (| non c'è nei percorsi)
casi=(
    "$w\\lavoro|$w\\lavoro"
    "$w\\nota.txt|$w\\nota.txt${T}${T}file"
    "$w\\archivio.zip|$w\\archivio.zip${T}${T}file"
    "$w\\foto${T}${T}file|$w\\foto"
    # Una cartella locale prende il nome della shell anche se il file ne dà un altro (sideRun):
    # il nome dato a mano si perde. Domanda aperta in docs/z-f/da-sistemare.md
    "$w\\documenti${T}Carte|$w\\documenti"
    "$w\\dati.json${T}Dati è${T}file|$w\\dati.json${T}Dati è${T}file"
    "$w\\lavoro\\sotto${T}sotto|$w\\lavoro\\sotto"
    "$w\\manca.txt${T}${T}file|$w\\manca.txt${T}${T}file"
)
scritto=""; atteso=""
for c in "${casi[@]}"; do
    scritto+="${c%%|*}"$'\r\n'
    atteso+="${c#*|}"$'\n'
done
printf '%s' "$scritto" > "$dati/preferiti.txt"
prima="$(stat -c %Y.%s "$dati/preferiti.txt" 2>/dev/null || true)"
sleep 1.1 # la data del file ha il secondo: una riscrittura nello stesso secondo non si vedrebbe

# start /min: SW_SHOWMINNOACTIVE, e z-f-dev ridotta a icona non si attiva dopo il primo frame (main.cpp).
# Senza il titolo "": da Bash le sue virgolette arrivano a cmd come \"\" e start resta fermo
prima_pid="$(pids)"
cmd //c "start /min build\\z-f-dev.exe --new-window $w"
# La finestra nuova è il PID che prima non c'era (un'altra sessione può aprirne una intanto)
for _ in $(seq 1 20); do
    pid="$(comm -13 <(echo "$prima_pid" | sort) <(pids | sort) | head -1)"
    [ -n "$pid" ] && break
    sleep 0.25
done
[ -n "$pid" ] || { echo "z-f-dev non è partita" >&2; exit 1; }

riscritto=0
for _ in $(seq 1 40); do
    [ "$(stat -c %Y.%s "$dati/preferiti.txt")" != "$prima" ] && { riscritto=1; break; }
    sleep 0.25
done
sleep 0.5 # la rinomina del file temporaneo è l'ultimo passo, ma un secondo giro (voci lente) può seguire
taskkill //PID "$pid" > /dev/null
for _ in $(seq 1 20); do viva "$pid" || break; sleep 0.25; done

letto="$(tr -d '\r' < "$dati/preferiti.txt")"$'\n'
[ "$riscritto" = 1 ] || echo "preferiti.txt non riscritto in 10 s"
if [ "$letto" = "$atteso" ]; then
    echo "preferiti.txt: ${#casi[@]} casi giusti"
    esito=0
else
    echo "preferiti.txt diverso da quello atteso (< atteso, > riscritto; i tab come ^I):"
    diff <(printf '%s' "$atteso" | cat -A) <(printf '%s' "$letto" | cat -A) || true
    esito=1
fi
exit $esito
