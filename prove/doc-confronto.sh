#!/usr/bin/env bash
# Dopo una riscrittura di un documento (DESIGN.md, ARCHITETTURA.md): elenca ciò che c'era nella
# versione di riferimento e non c'è più. Serve a vedere a colpo d'occhio se asciugando si è perso
# un nome di codice, un valore o un tasto; ogni riga si guarda a mano: può essere storia tolta di
# proposito (una data, un prompt) o un contenuto perso.
#
# Uso: prove/doc-confronto.sh docs/z-f/DESIGN.md [riferimento git, predefinito HEAD]
# Confronta: i testi tra apici inversi (`itemRect`, `C_DIM`), i numeri con l'unità (64 ms, 1 MB,
# 0,05–0,10 ms), le scorciatoie (Ctrl+Shift+P, Alt+↑) e i titoli in grassetto delle voci.
# Si legge riga per riga: un testo tra apici o in grassetto spezzato da un a capo non si trova, quindi
# una voce "sparita" (o un "2 voci" nato da apici spezzati nella versione vecchia) va cercata nel file.
# Lo stesso per un nome tra apici dentro un titolo in grassetto (**Tabelle (`MD_TABLE`):**): conta il
# grassetto intero, e il nome risulta sparito se prima stava fuori dal grassetto.
set -euo pipefail
file=${1:?"uso: $0 <file.md> [riferimento]"}
ref=${2:-HEAD}

estrai() {
  grep -oE '`[^`]+`|[0-9][0-9.,–-]*[[:space:]]?(ms|s|MB|KB|GB|px|%|righe|voci|file)\b|(Ctrl|Alt|Shift|Win)\+[^ ,;:)]+|\*\*[^*]+\*\*' \
    | sort | uniq -c | awk '{n=$1; $1=""; sub(/^ /,""); print n "\t" $0}'
}

prima=$(mktemp); dopo=$(mktemp)
trap 'rm -f "$prima" "$dopo"' EXIT
git show "$ref:$file" | estrai > "$prima"
estrai < "$file" > "$dopo"

echo "== Spariti (c'erano in $ref, ora non ci sono)"
awk -F'\t' 'NR==FNR{d[$2]=1; next} !($2 in d){print "  " $2}' "$dopo" "$prima"
echo "== Parole: $(git show "$ref:$file" | wc -w) in $ref, $(wc -w < "$file") ora"
