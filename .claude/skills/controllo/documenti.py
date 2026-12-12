"""Storia e voci lunghe in tutti i DESIGN.md e ARCHITETTURA.md di docs/*/ (core, z-f, z-t…), per /controllo.

I documenti dicono com'è l'app (o il motore), non come ci si è arrivati: la storia sta in git e in
NOVITA.md, data e motivo delle regole di DESIGN in locale/scelte-design.md (docs/README.md).
Scritta e basta, la regola non bastava: ARCHITETTURA è raddoppiata in tre rilasci. Questo
script trova la parte meccanica; il resto ("prima…" che racconta il codice vecchio, il
confronto con la build di prima) lo giudica chi controlla, sulle righe segnate come indizio.

Uso (dalla radice del repository):
  python .claude/skills/controllo/documenti.py            righe cambiate rispetto a HEAD
  python .claude/skills/controllo/documenti.py origin/main righe cambiate rispetto a un ref
  python .claude/skills/controllo/documenti.py tutto       i file interi
  python .claude/skills/controllo/documenti.py riallinea [ref]
Senza "riallinea" legge e basta: non cambia nessun file.

Con "riallinea" SCRIVE i file: le voci di elenco la cui prima riga è cambiata rispetto al
ref (HEAD se manca) si riscrivono a 100 caratteri, con le continuazioni al rientro del testo
della voce. Serve dopo aver diviso le voci lunghe con Edit, che lascia righe spezzate a caso.
Codice, tabelle, titoli, citazioni e paragrafi non si toccano; i fine riga (CRLF o LF) restano
quelli del file. Prima di scrivere controlla che le parole siano le stesse e che nessuna riga
riscritta finisca con due spazi (a capo forzato): se no non scrive niente e dice dove.
"""
import glob
import re
import subprocess
import sys
import textwrap

def find_files():
    """DESIGN.md e ARCHITETTURA.md di ogni cartella di docs/ (core, z-f, z-t, e le app che verranno):
    un elenco scritto a mano dimenticava chi arrivava dopo (docs/z-t non c'era). Le cartelle si
    cercano nella copia di lavoro in cui si lancia lo script: in una che non ha una cartella
    (per esempio docs/z-t su dev) quei file semplicemente non ci sono."""
    out = []
    for name in ('DESIGN.md', 'ARCHITETTURA.md'):
        out += sorted(glob.glob('docs/*/' + name))
    return tuple(p.replace('\\', '/') for p in out)


FILES = find_files()

# Oltre questa soglia una voce o un paragrafo si segnala (scelta di Zyruel; misurata sui file
# appena asciugati, è il 95° percentile delle voci di DESIGN e l'86° di ARCHITETTURA).
MAX_WORDS = 100

MONTHS = 'gennaio|febbraio|marzo|aprile|maggio|giugno|luglio|agosto|settembre|ottobre|novembre|dicembre'
# Una data seguita da un'ora è un esempio di testo dell'interfaccia ("25/11/2026 14:18").
# Anche senza anno ("2/12"), ma non le frazioni: "1/2", "1/4" e "1/8" sono scale.
DATE = re.compile(r'\b\d{1,2}/\d{1,2}/20\d\d\b(?! \d{1,2}:\d\d)|\b20\d\d-\d\d-\d\d\b|\b(?:%s) 20\d\d\b'
                  r'|(?<![\d/.,])(?!1/[248]\b)(?:[12]?\d|3[01])/(?:1[0-2]|0?[1-9])(?![\d/])' % MONTHS, re.I)
PROMPT = re.compile(r'\bprompt \d{3}\b', re.I)
# Chi ha scelto e da dove viene la scelta: in DESIGN tutto è già deciso (ci entra solo con un sì).
ORIGIN = re.compile(r'\bZyruel\b|\bClaude\b|\bproposto da\b|idee\.md|\bissue #\d+', re.I)
# "Provato" come esito (maiuscolo o in corsivo); "non provato", "riprovato" non sono storia.
TRIED = re.compile(r'\*[Pp]rovat[oi]\*|(?<![\w*])Provat[oi]\b')
# Una data dentro una misura è il quando della misura: si tiene.
MEASURE = re.compile(r'isurat|\d[\d.,–-]*\s?(?:ms|µs|s|KB|MB|GB|%)(?!\w)')
# Indizi da guardare a mano, solo sulle righe cambiate: troppo comuni per essere regole.
# "prima di…" è l'ordine nel codice, e "→" senza numeri un percorso nei menu: non contano.
# Anche il lavoro da fare ("da portare su dev-core", "quando serve una terza copia"): ARCHITETTURA dice
# com'è, il lavoro da fare sta in un prompt, in idee.md o in da-sistemare.md (docs/README.md).
HINT = re.compile(r"\bprima (?:si|era|erano|c'era|c'erano|veniva|faceva|usava|serviva|bastava|non)\b"
                  r'|\bora invece\b|\bnon più\b|\bda quando\b|build di prima|\b(?:era|erano) \d'
                  r'|\d\s?(?:ms|µs|KB|MB|GB|%)?\s?→\s?\d'
                  r'|\bda portare\b|\bda fare\b|\bquando serve\b|\bnon ancora fatt[oi]\b|\bda sistemare\b', re.I)

# Riallineamento: la larghezza delle righe dei due documenti.
WIDTH = 100
ITEM = re.compile(r'^ *(?:[-*]|\d+\.) +')
# Solo gli spazi ASCII separano le parole: uno spazio non separabile (in "64 ms") resta dov'è.
SPACES = re.compile(r'[ \t]+')
# Una continuazione che cominciasse così diventerebbe un'altra cosa (sottovoce, titolo, tabella,
# citazione, codice): la parola resta attaccata a quella prima.
RISKY = re.compile(r'^(?:[-*+]$|\d+[.)]$|[#|>]|```)')
GLUE = '\x00'


def git(*args):
    return subprocess.run(('git',) + args, capture_output=True, text=True, encoding='utf-8',
                          check=True).stdout


def added_lines(base, fn):
    """Numeri delle righe del file di oggi aggiunte o cambiate rispetto a base."""
    out = set()
    for m in re.finditer(r'^@@ -\S+ \+(\d+)(?:,(\d+))? @@', git('diff', '-U0', base, '--', fn), re.M):
        start, count = int(m.group(1)), int(m.group(2) or 1)
        out.update(range(start, start + count))
    return out


def blocks(lines):
    """Voci di elenco e paragrafi: (prima riga, ultima riga, testo). Niente titoli, tabelle, codice."""
    out = []
    cur = None
    code = False

    def close():
        nonlocal cur
        if cur:
            out.append(tuple(cur))
        cur = None

    for i, line in enumerate(lines, 1):
        if line.startswith('```'):
            close()
            code = not code
            continue
        if code or not line.strip() or line.lstrip().startswith(('#', '|', '>')):
            close()
            continue
        m = re.match(r'^\s*(?:[-*]|\d+\.)\s+(.*)', line)
        if m:
            close()
            cur = [i, i, m.group(1)]
        elif cur:
            cur[1] = i
            cur[2] += ' ' + line.strip()
        else:
            cur = [i, i, line.strip()]
    close()
    return out


def check(fn, changed):
    lines = open(fn, encoding='utf-8').read().split('\n')
    design = fn.endswith('DESIGN.md')
    found = []
    hints = []
    long_blocks = []
    for first, last, text in blocks(lines):
        span = range(first, last + 1)
        touched = changed is None or any(n in changed for n in span)
        if not touched:
            continue
        words = len(text.split())
        if words > MAX_WORDS:
            long_blocks.append((words, first))
        in_measure = bool(MEASURE.search(text))
        for n in span:
            if changed is not None and n not in changed:
                continue
            line = lines[n - 1]
            for m in DATE.finditer(line):
                if design:
                    found.append((n, 'data', m.group(0)))
                elif not in_measure:
                    found.append((n, 'data fuori da una misura', m.group(0)))
            for m in PROMPT.finditer(line):
                found.append((n, 'numero di prompt', m.group(0)))
            if design:
                for m in ORIGIN.finditer(line):
                    found.append((n, 'provenienza della scelta', m.group(0)))
            else:
                for m in TRIED.finditer(line):
                    found.append((n, '"Provato"', m.group(0)))
                if changed is not None and HINT.search(line):
                    hints.append((n, line.strip()))
    return found, hints, long_blocks


def words(lines):
    return [w for w in SPACES.split(' '.join(lines)) if w]


def rewrap(prefix, ws):
    glued = []
    for w in ws:
        if glued and RISKY.match(w):
            glued[-1] += GLUE + w
        else:
            glued.append(w)
    out = textwrap.wrap(' '.join(glued), WIDTH, initial_indent=prefix,
                        subsequent_indent=' ' * len(prefix), break_long_words=False,
                        break_on_hyphens=False)
    return [line.replace(GLUE, ' ') for line in out]


def realign(base):
    """Riscrive le voci toccate rispetto a base; scrive solo se ogni controllo passa."""
    todo = []
    problems = []
    for fn in FILES:
        changed = added_lines(base, fn)
        with open(fn, encoding='utf-8', newline='') as f:
            raw = f.read().splitlines(keepends=True)
        body = [line.rstrip('\r\n') for line in raw]
        ends = [line[len(b):] for line, b in zip(raw, body)]
        nl = '\r\n' if '\r\n' in ends else '\n'
        done = []
        long_lines = []
        # Dal fondo, così i numeri delle voci sopra restano giusti dopo ogni sostituzione.
        for first, last, _ in reversed(blocks(body)):
            m = ITEM.match(body[first - 1])
            if first not in changed or not m:
                continue
            span = body[first - 1:last]
            for n, line in enumerate(span, first):
                if line.endswith('  '):
                    problems.append('%s:%d — riga che finisce con due spazi (a capo forzato)' % (fn, n))
            before = words([span[0][m.end():]] + span[1:])
            if not before:
                continue
            new = rewrap(m.group(0), before)
            if not new[0].startswith(m.group(0)) or words([new[0][m.end():]] + new[1:]) != before:
                problems.append('%s:%d — il testo della voce cambierebbe' % (fn, first))
                continue
            if new == span:
                continue
            if any(len(line) > WIDTH for line in new):
                long_lines.append(first)
            body[first - 1:last] = new
            ends[first - 1:last] = [ends[first - 1] or nl] * (len(new) - 1) + [ends[last - 1]]
            done.append(first)
        if done:
            todo.append((fn, ''.join(b + e for b, e in zip(body, ends)), sorted(done), long_lines))
    if problems:
        for p in problems:
            print('  ' + p)
        print('Nessun file scritto.')
        return 1
    if not todo:
        print('Niente da riallineare rispetto a %s.' % base)
    for fn, text, done, long_lines in todo:
        with open(fn, 'w', encoding='utf-8', newline='') as f:
            f.write(text)
        print('%s: %d voci riallineate (righe di prima %s)' % (fn, len(done), ', '.join(map(str, done))))
        for n in sorted(long_lines):
            print('  voce alla riga %d di prima: una riga resta oltre %d caratteri (una parola sola '
                  'più lunga)' % (n, WIDTH))
    return 0


def main():
    # La console di Windows non è UTF-8: "→" e "—" la farebbero fermare.
    sys.stdout.reconfigure(encoding='utf-8')
    if len(sys.argv) > 1 and sys.argv[1] == 'riallinea':
        sys.exit(realign(sys.argv[2] if len(sys.argv) > 2 else 'HEAD'))
    arg = sys.argv[1] if len(sys.argv) > 1 else 'HEAD'
    everything = arg == 'tutto'
    total = 0
    for fn in FILES:
        changed = None if everything else added_lines(arg, fn)
        if changed is not None and not changed:
            print('%s: nessuna riga cambiata rispetto a %s' % (fn, arg))
            continue
        found, hints, long_blocks = check(fn, changed)
        scope = 'tutto il file' if everything else '%d righe cambiate rispetto a %s' % (len(changed), arg)
        print('== %s (%s)' % (fn, scope))
        for n, what, text in found:
            print('  %s:%d — %s: "%s"' % (fn, n, what, text))
        long_blocks.sort(reverse=True)
        shown = long_blocks[:10] if everything else long_blocks
        for words, n in shown:
            print('  %s:%d — voce di %d parole (soglia %d)' % (fn, n, words, MAX_WORDS))
        if everything and len(long_blocks) > len(shown):
            print('  … e altre %d voci oltre %d parole' % (len(long_blocks) - len(shown), MAX_WORDS))
        if hints:
            print('  da guardare ("prima…" sul codice vecchio, confronto con la build di prima, lavoro da fare):')
            for n, line in hints:
                print('    %s:%d  %s' % (fn, n, line[:150]))
        if not found and not long_blocks and not hints:
            print('  niente')
        total += len(found) + len(long_blocks)
    print('Segnalazioni: %d' % total)


if __name__ == '__main__':
    main()
