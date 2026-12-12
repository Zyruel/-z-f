# 102 · README e descrizione del repository per la suite
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: — · Ramo: `dev`, nella cartella principale

## Obiettivo
Il README in radice e la descrizione del repository su GitHub presentano [z] come suite ([z]f,
[z]t), non più solo [z]f, e i file che leggono il README funzionano ancora.

## Perché
Richiesta di Zyruel (12/12/2026). Oggi il README comincia con `# [z]f` ed è tutto di [z]f; la
descrizione su GitHub è "[z]f: file explorer per Windows, veloce e leggero. C++17, Win32,
Direct3D 11, senza dipendenze.", senza argomenti (topics). Ma il repository è la suite (CLAUDE.md:
`core/`, `app/z-f/`, `app/z-t/`), [z]t è in sviluppo su `dev-zt` (101 in corso) e dal rilascio
dopo la 1.0.0-beta.13 i tag hanno il prefisso dell'app (`z-f-v…`, NOVITA.md).

## Da leggere
- `README.md` e la sua riga in `docs/README.md` ("Per chi usa [z]f… Breve").
- `docs/z-t/DESIGN.md`, primo paragrafo (cos'è [z]t).
- Chi legge il README: `.claude/skills/rilascio/SKILL.md` (riga `**Versione attuale: …**`, passi
  intorno alle righe 254-316) e `.claude/skills/controllo/documenti.py`.

## Da fare
1. Chiedere a Zyruel le scelte sotto, poi scrivere il README (in italiano, breve).
2. Se il testo di [z]f si sposta, aggiornare i link e i percorsi in `rilascio` e `documenti.py`, e
   la riga di `docs/README.md`.
3. Mostrare a Zyruel il testo della descrizione e i topics; solo con il suo sì cambiarli con
   `gh repo edit Zyruel/-z- --description … --add-topic …` (va in pubblico).

## Fuori dal compito
- `NOVITA.md` in radice resta di [z]f: se serve dividerlo per app, si propone in `docs/z-f/idee.md`.
- Il codice e i rami delle aree.

## Da chiedere a Zyruel
- Struttura: un README di suite breve con un paragrafo per app che rimanda ai README delle app
  (quello di [z]f spostato, per esempio in `app/z-f/README.md`; consigliato) oppure un README
  solo, con la sezione [z]f com'è e [z]t sotto.
- [z]t prima della sua prima uscita: citarlo come "in sviluppo" o non citarlo.
- La versione nel README: una riga per app, o il rimando alle Release.
- Il testo della descrizione e i topics (per esempio `windows`, `file-explorer`, `task-manager`,
  `win32`, `direct3d11`, `cpp`).

## Fatto quando
- Il README in radice comincia dalla suite e dice per ogni app cos'è e dove scaricarla.
- `grep -rn "README" .claude/skills` non punta a una sezione o a un file che non esiste più, e
  `/controllo` sui documenti non segnala il README.
- `gh repo view Zyruel/-z- --json description` dà il testo scelto da Zyruel (o è scritto che non
  l'ha voluto cambiare).
