---
name: rilascio
description: Pubblica una versione di un'app della suite (per ora solo [z]f) passo per passo, insieme alle altre app il cui ultimo tag non ha il motore di dev-core (rilascio corale, D-021), dopo l'unione in dev dei rami delle aree (dev-core e i rami delle app che escono, D-023), con le verifiche: dev pulito e controllato, versione, README e NOVITA.md, build MSVC senza avvisi, copia firmata in build\, commit "Versione …", pull request dev → main con merge commit, tag annotato con il prefisso dell'app e Release su GitHub con l'exe e la firma, chiusura delle issue corrette nella versione. Si ferma e chiede conferma prima di ogni passo che va su GitHub. Argomenti: l'app (z-f) e, facoltativa, la versione (altrimenti la propone secondo il Semantic Versioning).
disable-model-invocation: true
---

# /rilascio — pubblicare una versione di un'app della suite

Parte solo quando Zyruel scrive `/rilascio` con l'app e, facoltativa, la versione:
`/rilascio z-f 1.0.0-beta.4`. Senza l'app, si chiede quale (sono quelle della tabella qui sotto,
più [z]t al suo primo rilascio). Con l'app possono uscire anche le altre (sezione "Le app che
escono"); la versione dell'argomento vale per l'app chiesta, quelle delle altre si propongono.
Ogni passo ha la sua **verifica**: se non torna, ci si ferma e lo si dice a Zyruel, senza
aggirare il problema.

Regole che valgono per tutta la procedura:

- **Prima di ogni passo che va su GitHub** (push, pull request, unione, tag, Release) ci si ferma
  e si chiede conferma a Zyruel, dicendo cosa sta per uscire. Una conferma vale per quel passo.
- **Mai `--no-verify`**, mai push diretto su `main` (lo bloccano GitHub e `.githooks/pre-push`).
  Se il pre-push ferma un commit, si corregge il commit.
- Si committano **solo i file del rilascio, per nome** (mai `git add -a` o `.`); niente stash,
  reset o cambi di branch (tranne il passaggio a `dev` del passo 2, con il sì di Zyruel): nella
  cartella possono lavorare altre sessioni.
- **Su `dev` il codice entra solo con un'unione** (D-023, `.githooks/pre-commit`): l'unico commit
  di codice fatto qui è "Versione" (passo 7, `app/<app>/id.h`). Una correzione di `core/`,
  `app/` o `build.bat` (passo 2, un avviso al passo 4) si fa sul ramo dell'area, nella sua copia
  in `.claude/worktrees/`, e quel ramo si unisce di nuovo in `dev` come nella sezione "I rami che
  entrano in `dev`".
- Repository pubblico: nei file, nei messaggi di commit, nella pull request e nelle note della
  Release niente dati personali (CLAUDE.md, "Repository pubblico").
- I comandi da Bash si danno dalla cartella del progetto, con percorsi relativi (`build/…`).

## Le app

Ogni app ha la sua versione e le sue Release nello stesso repository, riconosciute dal prefisso
del tag (D-013, D-014 in `locale/decisioni.md`): `core/update.cpp`, comune, guarda solo quelle con lo `ZF_TAG` dell'app.

| App | Versione | Prefisso del tag | File della Release | Note |
| --- | --- | --- | --- | --- |
| [z]f | `ZF_VERSION` in `app/z-f/id.h` | `ZF_TAG_RELEASE` in `app/z-f/id.h` (`v`, poi `z-f-v`; i tag: `'v*' 'z-f-v*'`) | `z-f-$V.exe`, `z-f-$V.exe.sig` | `NOVITA.md` |

Un'app nuova si aggiunge qui al suo primo rilascio, con la sua riga (i tag: `'<prefisso>*'`); i
passi sotto sono scritti per [z]f e valgono per una sola app: con più app, la sezione "Più app in
un rilascio" dice cosa si fa una volta e cosa per ogni app.

L'ultimo tag di un'app (`$U` nei comandi) è il riferimento di tutto ciò che la riguarda: le app che
escono, le note, la revisione e il controllo. Non `origin/main`, che è l'ultimo rilascio di
qualunque app: dopo un rilascio di [z]t, `origin/main..dev` non vedrebbe più le modifiche al motore
già su `main`, che [z]f però non ha ancora pubblicato.

```
ultimo() { git tag -l "$@" --sort=-creatordate | head -1; }
U=$(ultimo 'v*' 'z-f-v*')        # [z]f
```

Nei comandi qui sotto `$V` è la versione (`1.0.0-beta.4`), senza prefisso, e `$T` il tag intero:
il prefisso dell'app più la versione (`v1.0.0-beta.14`, poi `z-f-v1.0.0-beta.15`).

**Il rilascio ponte di [z]f (D-014).** Le copie di [z]f fino alla 1.0.0-beta.13 riconoscono solo
i tag `v…`; dal prompt 070 [z]f legge anche `z-f-v…` (`tagVersion`, in `core/update.cpp` dal
prompt 081, prima in `app/z-f/update.cpp`: il controllo li guarda tutti e due). Il
primo rilascio con quel codice è il ponte ed esce ancora con `v$V`; i successivi con `z-f-v$V`.
Quale dei due è questo rilascio lo dice il codice dell'ultimo tag di [z]f:

```
last=$(git tag -l 'v*' 'z-f-v*' --sort=-creatordate | head -1)
git grep -q tagVersion "$last" -- app/z-f/update.cpp core/update.cpp && echo "ponte già uscito" || echo "questo è il ponte"
```

- **Questo è il ponte:** `$T` = `v$V`, `ZF_TAG_RELEASE` resta `ZF_TAG_OLD`, e le note della
  Release (passo 12) lo dicono.
- **Ponte già uscito:** `$T` = `z-f-v$V`; al passo 3 `ZF_TAG_RELEASE` diventa `ZF_TAG`. Una volta
  uscito il primo `z-f-v…`, questo paragrafo e il caso del ponte nei passi 3 e 12 si tolgono.

## Le app che escono (prima del passo 1)

Ogni area ha il suo ramo e la sua copia di lavoro (D-023, `CLAUDE.md` "Rami e cartelle"):

| Ramo | Area | Copia |
| --- | --- | --- |
| `dev-core` | il motore (`core/`, `build.bat`) | `.claude/worktrees/core` |
| `dev-zf` | [z]f | `.claude/worktrees/z-f` |
| `dev-zt` | [z]t | `.claude/worktrees/z-t` |

**Quali app escono (D-021).** Quella chiesta e ogni app della tabella "Le app" il cui ultimo tag
non ha il motore di `dev-core`. Un exe si fa da `core/`, `app/<app>/` e `build.bat` (Deduzione),
quindi per ogni app con un tag:

```
U=$(ultimo 'v*' 'z-f-v*')        # i tag dell'app, dalla tabella
git diff --quiet "$U" dev-core -- core/ build.bat && echo "motore uguale a $U" || echo "motore cambiato da $U"
git log --oneline "$U..dev-core" -- core/ build.bat
```

- Un'app con il motore cambiato esce anche se il suo codice è fermo. Un'app senza tag (in
  costruzione) non esce per il motore.
- **Verifica:** si mostra a Zyruel l'elenco (app, `$U`, quanti commit del motore) prima del passo
  1. Un'app che Zyruel non vuole far uscire resta indietro: D-021 vuole che escano insieme, quindi
  lo si scrive nel resoconto come scelta sua.

**I rami che entrano in `dev`.** Prima i controlli del passo 2 su `dev` (ramo, cartella pulita, non
indietro). Entrano `dev-core`, se ha commit che `dev` non ha, e il ramo di ogni app che esce. Con un
merge locale, non con una pull request verso `dev` (scelta di Zyruel, D-022, rimasta in D-023). Per
ogni ramo `R` con la sua copia `C`:

```
git -C "$C" status --porcelain                     # vuoto: il lavoro dell'area è tutto committato
git merge-base --is-ancestor dev "$R" && echo ok   # R ha già dentro dev
git merge-base --is-ancestor dev-core "$R" && echo ok   # solo per un'app: ha dentro il motore
git log --oneline "dev..$R"                        # quello che entra, da mostrare a Zyruel
```

- Se la copia ha modifiche non committate, o il ramo non ha dentro `dev` (o, per un'app, `dev-core`),
  ci si ferma: una sessione di quell'area, nella sua copia, committa o fa `git merge dev` e
  `git merge dev-core`, e si adatta lì (i conflitti si risolvono con la build dell'app, non nel
  rilascio).
- Il ramo di un'app porta anche le sue funzioni a metà: escono con lei (costo accettato da D-023).
  Si dice a Zyruel, con `git log`, prima dell'unione: può scegliere di fermare il rilascio.
- Con la conferma di Zyruel, nella cartella principale, su `dev`, prima `dev-core` e poi le app:
  ```
  B=$(git rev-parse dev)                             # dev prima delle unioni
  git merge --no-ff dev-core -m "Motore su dev: <app> <versione>"
  git merge --no-ff dev-zf -m "[z]f su dev: la versione da pubblicare"
  cmd //c '.\build.bat z-f'                          # e ogni app che esce
  ```
- **Verifica:** ogni merge commit ha **due** genitori (`git log -1 --format=%P <commit>`);
  `git merge-base --is-ancestor <R> dev && echo unito` per ogni ramo; ogni app che esce compila
  senza avvisi su `dev`. Al primo rilascio di un'app senza tag il suo `$U` è `$B`, così le note, la
  revisione e il controllo guardano tutta `app/<app>/`.
- I merge commit sono locali finché non si pushano al passo 8, con gli altri: se il rilascio si
  ferma prima, lo si dice a Zyruel, che decide se tenerli su `dev`.

## Più app in un rilascio

I passi sotto, scritti per [z]f, si fanno così quando escono due o più app (`$W` è la versione della
seconda, qui [z]t):

- **una volta:** i controlli del passo 2 su `dev` (cartella, sincronia, prove a mano), il commit
  del passo 7 (titolo `Versioni: [z]f $V, [z]t $W`, con i file di tutte), il push del passo 8, una
  pull request sola `dev` → `main` (passo 9, titolo `Rilascio [z]f $V, [z]t $W`, le note di ogni
  app sotto il suo nome) e l'unione del passo 10;
- **per ogni app**, con i nomi della sua riga nella tabella: la versione (passo 1), le note e la
  versione nei documenti (passi 2 e 3), build, copia e firma (4–6), il tag sullo stesso
  `origin/main` (11), la Release (12), la verifica (13) e le issue (14);
- **la revisione e il controllo** (passo 2) dall'ultimo tag di ciascuna, senza guardare due volte lo
  stesso codice: l'app con il `$U` più vecchio porta il motore e i file comuni, le altre solo la
  loro cartella. Con [z]f (`$U` più vecchio) e [z]t:
  ```
  /controllo cambiati <U di [z]f> . ':!app/z-t/'
  /controllo cambiati <U di [z]t> app/z-t/
  ```
  e la revisione sugli stessi due intervalli. I risultati si presentano insieme, numerati.

## 1. La versione

- Versione attuale: `grep -n ZF_VERSION app/z-f/id.h`; ultime Release di [z]f:
  `git tag -l 'v*' 'z-f-v*' --sort=-creatordate | head -3` e `gh release list --limit 10` (ci sono
  anche le altre app).
- Con l'argomento, lo si controlla; senza, se ne propone una. Semantic Versioning (CLAUDE.md,
  "Versione"): `1.0.0-beta.N` le beta, `1.0.0-rc.N` le candidate, `1.0.0` la stabile; poi
  `1.0.1` per le correzioni, `1.1.0` per le funzioni nuove, `2.0.0` per i cambiamenti grossi.
  Durante le beta la proposta è la beta successiva; il passaggio a rc o alla stabile lo decide
  Zyruel.
- **Verifica:** la versione è più alta dell'ultima pubblicata, `$T` è deciso (ponte o no, sopra) e
  il tag non esiste (`git ls-remote --tags origin "$T"` vuoto). Si chiede a Zyruel di confermare la versione
  prima di cambiare qualsiasi file.

## 2. Verifiche prima di cominciare

```
git branch --show-current                         # dev
git fetch origin
git status --porcelain                            # vuoto
git rev-list --count dev..origin/dev              # 0: dev non è indietro
git merge-base --is-ancestor origin/main dev && echo ok   # main è già dentro dev
git config core.hooksPath                         # .githooks
gh auth status
```

- **La cartella su un altro ramo** (per esempio quello di una sessione, `claude/…`, già unito con
  una pull request; successo il 29/11): ci si ferma e lo si dice a Zyruel. Se la cartella è pulita
  e quel ramo è tutto dentro `origin/dev` (`git merge-base --is-ancestor HEAD origin/dev && echo
  unito`), gli si propone di passare su `dev`, mostrando quali file cambierebbero
  (`git fetch origin dev:dev`, che porta avanti `dev` locale, poi `git diff --stat HEAD dev`).
  Con il suo sì: `git switch dev`. Se `git fetch origin dev:dev` rifiuta, `dev` locale ha commit
  che `origin/dev` non ha: ci si ferma. Se il ramo non è unito, il rilascio non parte da lì.
  **Verifica:** `git branch --show-current` dà `dev` e `git status --porcelain` è vuoto.
- **`dev` pulito:** se ci sono modifiche non committate (anche di un'altra sessione), ci si ferma
  e si chiede a Zyruel cosa farne: non si committano né si mettono da parte file altrui.
- `dev` può essere **avanti** a `origin/dev` (commit non ancora pushati): vanno nel rilascio,
  quindi si elencano a Zyruel (`git log --oneline origin/dev..dev`).
- `NOVITA.md` ha la sezione della versione (`## $V (in corso)`, aperta dalla prima funzione del
  ciclo) e non è vuota; dice tutto ciò che è cambiato dall'ultimo tag (`git log --oneline
  "$U..dev"`; con più app solo i commit dell'app e del motore, `-- core/ app/z-f/ build.bat`),
  diviso in `### Novità`, `### Ottimizzazioni` e
  `### Correzioni`: una voce nella parte sbagliata si sposta qui, prima delle note.
- **Un'app che esce solo per il motore** può non avere la sezione della versione: la si apre qui,
  nelle note dell'app (colonna "Note" della tabella), con una voce scritta da `git log --oneline
  "$U..dev" -- core/` per chi la usa (cosa cambia nell'app, non i nomi dei file), in
  `### Ottimizzazioni` se la rende più veloce o leggera, in `### Correzioni` se corregge un errore;
  una funzione nuova del motore che l'app mostra va in `### Novità`. Si mostra a Zyruel con le altre
  note.
- **Revisione della correttezza:** se dall'ultima revisione del ramo ci sono commit di codice
  (`git log --oneline "$U..dev" -- core/ app/z-f/ build.bat`), `/code-review` (skill `code-review`,
  livello predefinito, senza `--fix`) sui cambiamenti da `$U` (`git diff "$U" dev -- core/ app/z-f/
  build.bat`, detto nell'argomento; come la skill prende un intervallo è Da verificare al primo
  rilascio: se non lo prende, si dice a Zyruel prima di farla sul ramo intero). **Solo nel ciclo
  della 1.0.0-beta.14** si aggiunge `src/` ai percorsi: prima del prompt 066 il codice era lì, e
  senza `src/` restano fuori 8 commit di codice del ciclo (dal 048 al 062); al rilascio dopo questa
  frase si toglie. `/controllo` guarda le regole,
  la revisione gli errori (nella 1.0.0-beta.7 ne ha trovati 7 che il controllo non cerca); due cicli
  di fila Zyruel l'ha chiesta a mano. Se Zyruel l'ha già fatta dopo l'ultimo commit di codice, la si
  salta e lo si dice.
- **`/controllo cambiati $U`** (skill `controllo`) sui file diversi dall'ultimo tag: passato, oppure
  i punti segnalati sono stati accettati da Zyruel (o corretti, con un commit a parte). Prima di un
  rilascio Zyruel può chiedere `/controllo tutto`. I risultati della revisione e del controllo si
  presentano insieme, numerati, così Zyruel sceglie in una volta cosa correggere. Le correzioni
  che non si fanno qui diventano prompt con le regole di `docs/prompt/README.md` (una sola area o
  circa 6 voci per prompt; in parallelo solo su file diversi).
- **Quali correzioni si fanno nel rilascio:** dopo la scelta di Zyruel, ogni punto scelto si
  classifica e la classe si dice accanto al punto:
  - **locale** (poche righe in una funzione, un testo, un documento): si corregge in questa
    sessione; il codice sul ramo dell'area, nella sua copia, poi di nuovo l'unione in `dev`
    (regole in cima);
  - **meccanismo nuovo** (stato nuovo, un thread o un timer, un blocco tra finestre, un formato di
    file, un nuovo tentativo): diventa un prompt da fare **prima di pubblicare**, in una sessione
    nuova; poi `/rilascio` riparte in un'altra sessione (revisione e controllo solo sui commit
    nuovi). Nella 1.0.0-beta.11 i punti 1 e 4 (profili) sono diventati qui rilettura e fusione con
    un blocco tra le finestre e una coda di tentativi: tre ricontrolli, tre volte errori veri nel
    codice appena scritto, e la sessione del rilascio è arrivata a 522k di contesto con 86 giri
    oltre i 400k. Un punto incerto fra le due classi lo decide Zyruel.
- **`da-sistemare.md` lungo:** dopo il controllo, se `docs/z-f/da-sistemare.md` (e quello di ogni
  altra app che esce) ha più di 15 voci aperte, si scrive un prompt di correzioni per area (motore,
  [z]f, [z]t), con le voci raggruppate per modulo e `/zw:fix` nei passi, da fare all'inizio del
  ciclo dopo; il rilascio non lo aspetta. Nella 1.0.0-beta.14 le voci sono passate da 15 a 41
  senza nessuna sessione su di loro.
- **Le prove a mano aperte** in `prove\da-verificare.md` per questa versione: prima di pubblicare
  si propone a Zyruel una sessione di prove a schermo fatta da Claude, quando lui è al PC (per
  premere "Consenti", `/prova` sezione 4), con `/prove-schermo` e quelle sezioni come argomento. Le prove che Claude non può fare (un dialogo
  Apri/Salva, una rete o un disco che non c'è) sono in `prove\solo-zyruel.md`; quante sono si dice
  a Zyruel, che decide se pubblicare lo stesso. Nella 1.0.0-beta.10 le prove aperte della versione erano 32 e il file è cresciuto del
  17% nel ciclo (2.531 righe).
- **Le prove di Zyruel che scadono:** in `prove\solo-zyruel.md`, le voci delle sezioni scritte
  prima del tag di due versioni fa (`git blame -C -C -C` sulla riga del titolo della sezione,
  che risale alla riga copiata da `da-verificare.md`; poi `git merge-base --is-ancestor <commit>
  <tag>`; la «Passata a 175%» guarda la sezione tra quadre), che non portano `importante` nella marca
  (`(Zyruel, importante)`), si tolgono: restano nella storia di git. Si mostrano prima a Zyruel
  (quante, e le sezioni) e si tolgono dopo il suo sì; una voce che vuole tenere prende
  `importante`. Vale anche per le voci della «Passata a 175%», con la sezione di origine tra
  parentesi quadre. Alla 1.0.0-beta.13 le voci erano 205 e le prove aperte in tutto 332 → 379 nel
  ciclo ("file lunghissimo, cosa da provare manualmente di urgente?").

## 3. Versione nei documenti

- `app/z-f/id.h`: `#define ZF_VERSION L"$V"`; se il ponte è già uscito e c'è ancora
  `#define ZF_TAG_RELEASE ZF_TAG_OLD`, diventa `#define ZF_TAG_RELEASE ZF_TAG` (la Release di
  questa versione, che si apre dalle opzioni, avrà il tag `z-f-v$V`).
- `docs/z-f/LEGGIMI.md`: la riga `**Versione attuale: $V.**` (il README di suite in radice non porta
  versioni: rimanda alle Release).
- `NOVITA.md`: `## $V (in corso)` (o, nei cicli di prima, `## Prossima versione (in preparazione)`)
  diventa `## $V (<mese> <anno>)`, con il mese in italiano e minuscolo
  (`## 1.0.0-beta.3 (novembre 2026)`). Non si aggiunge una sezione vuota per la versione dopo: la
  apre la prima funzione nuova, con le tre parti.
- Se `prove\da-verificare.md` parla della versione come "in preparazione" o "in corso", si aggiorna.
- **Verifica:** `git diff` mostra solo queste righe; `grep -rn "in preparazione\|$V (in corso)"
  CLAUDE.md NOVITA.md docs/z-f/LEGGIMI.md` non trova più la versione che si sta pubblicando.

## 4. Build di rilascio (MSVC)

Da Bash, nella cartella del progetto:

```
cmd //c '.\build.bat z-f'
```

- **Verifica: zero avvisi.** Nell'uscita non c'è nessun `warning` (attenzione a C4244, int →
  float, che zig non segnala) e l'ultima riga è `Fatto: build\z-f.exe  [release]`.
  Un avviso si corregge (commit a parte, sul ramo dell'area: regole in cima) e si ricompila.
- Se il link fallisce perché `build\z-f.exe` è in uso (LNK1104), sono le finestre di [z]f di
  Zyruel: ci si ferma e gli si chiede di chiuderle. Non si chiudono al posto suo.
- **Verifica:** l'exe contiene la versione nuova:
  ```
  python -c "import sys; print(sys.argv[2].encode('utf-16-le') in open(sys.argv[1],'rb').read())" build/z-f.exe "$V"
  ```
  deve stampare `True`.

## 5. Copia in `build\z-f-$V.exe`

Con Bash:

```
cp build/z-f.exe "build/z-f-$V.exe"
sha1sum build/z-f.exe "build/z-f-$V.exe"
```

- **Verifica:** i due sha1 coincidono. Se `build/z-f-$V.exe` esisteva già (un rilascio ripreso),
  prima di sovrascriverlo si guarda cos'è e lo si dice a Zyruel.

## 6. Firma

```
build/firma.exe "build/z-f-$V.exe"
ls -l --time-style=full-iso "build/z-f-$V.exe" "build/z-f-$V.exe.sig"
```

Se `build/firma.exe` non c'è, si compila prima: `cmd //c '.\build.bat firma'`.
`firma` scrive `build/z-f-$V.exe.sig` (64 byte) e la verifica subito.

- **Verifica:** il comando esce con 0; il `.sig` esiste, è di **64 byte** ed è **più nuovo**
  dell'exe (`[ "build/z-f-$V.exe.sig" -nt "build/z-f-$V.exe" ] && echo nuovo`).
- **La chiave privata è solo sul PC di Zyruel**, cifrata in `%LOCALAPPDATA%\z-f-firma\chiave.bin`
  (`strumenti\firma.cpp`). I programmi avviati dall'app desktop di Claude vedono una
  `%LOCALAPPDATA%` virtualizzata (nella cartella del pacchetto dell'app): la chiave usata per i
  rilasci è lì. Se `firma` dice "Nessuna chiave" (sessione cloud, altro PC, cartella diversa) **ci si
  ferma** e lo si dice a Zyruel. **Mai `firma nuova`:** con una chiave diversa da quella in
  `core\update.cpp` (`kUpdKey`) gli exe già distribuiti rifiutano l'aggiornamento.

## 7. Commit "Versione $V" su `dev`

```
git add app/z-f/id.h docs/z-f/LEGGIMI.md NOVITA.md        # più prove/da-verificare.md se cambiato al passo 3
git commit                                    # titolo "Versione $V"
git show --stat HEAD
```

- Messaggio: titolo `Versione $V`, poi due o tre righe su cosa porta la versione, poi la riga
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` (o quella indicata dall'attribuzione
  della sessione).
- **Verifica:** `git show --stat HEAD` contiene solo i file del rilascio; `git status --porcelain`
  è di nuovo vuoto.

## 8. Push di `dev` — **chiedere conferma**

Si mostra a Zyruel `git log --oneline origin/dev..dev` e si chiede conferma. Poi:

```
git push origin dev
```

- Il pre-push controlla i dati (email, percorsi con un nome utente, `.exe`/`.sig`/chiavi, parole
  private). **Verifica:** il push riesce e `git rev-parse dev origin/dev` dà lo stesso sha. Se il
  hook blocca, si corregge il commit indicato e si riprova (mai `--no-verify`).

## 9. Pull request `dev` → `main` — **chiedere conferma**

```
gh pr create --base main --head dev --title "Rilascio $V" --body-file <file>
```

- Corpo: i punti della sezione di `NOVITA.md` in breve, una riga su come è stata provata
  (compilata con MSVC senza avvisi, prove fatte), poi la riga
  `🤖 Generated with [Claude Code](https://claude.com/claude-code)`. Il file del corpo si scrive
  nella cartella temporanea della sessione o in `build\` (escluso da git), mai nel repository.
- **Verifica:** `gh pr view --json number,state,baseRefName,headRefName,mergeable` dice `OPEN`,
  `main` ← `dev`, unibile; i controlli, se ci sono, sono verdi (`gh pr checks`).

## 10. Unione con merge commit — **chiedere conferma**

```
gh pr merge <numero> --merge
```

- **Solo `--merge`**: mai `--squash` né `--rebase` (`dev` deve restare allineato), mai `--admin`.
- Poi `dev` si riallinea a `main` e si pusha (stessa conferma, detta prima):
  ```
  git fetch origin
  git merge --ff-only origin/main
  git push origin dev
  ```
- **Verifica:** `gh pr view <numero> --json state,mergeCommit` dice `MERGED`;
  `git rev-parse dev origin/dev origin/main` danno tre sha uguali; `git log -1 --format=%P
  origin/main` ha **due** genitori (è un merge commit).
- I rami delle aree non si toccano qui: ognuno prende il commit "Versione" e l'unione con `main`
  con il `git merge dev` della sua prossima sessione (`CLAUDE.md`, "Rami e cartelle").

## 11. Tag annotato `$T` — **chiedere conferma** prima del push

```
git tag -a "$T" origin/main -m "[z]f $V"
git rev-parse "$T^{commit}" origin/main        # stesso sha
git push origin "$T"
```

- **Verifica:** `git cat-file -t "$T"` dice `tag` (annotato, non leggero) e
  `git ls-remote --tags origin "$T"` lo trova.

## 12. Release su GitHub — **chiedere conferma**, mostrando le note

Note (in un file fuori dal repository): la sezione di `NOVITA.md` della versione, per chi la
scarica, divisa come lì in **Novità**, **Ottimizzazioni** e **Correzioni** (prima le note
erano un elenco solo, "tutto ammassato"); se cambia qualcosa per l'installazione lo si dice (la
1.0.0-beta.3 spiegava di rinominare l'exe in `z-f.exe` e che il `.sig` non serve scaricarlo). Si
mostrano a Zyruel prima di pubblicare.

**Nel rilascio ponte** le note dicono, in cima, con Edit: "Da questa versione [z]f riconosce gli
aggiornamenti con il nome nuovo delle Release. Chi aggiorna a questa versione continua a ricevere
gli aggiornamenti da solo; una copia più vecchia non vedrà le versioni successive e andrà
scaricata a mano da questa pagina." (proposta, la frase la conferma Zyruel quando vede le note).

La sezione si estrae con le righe a capo unite (GitHub mostra ogni a capo; le righe che
continuano un punto in `NOVITA.md` cominciano con degli spazi), in `build/note-$V.md`. Un
sottopunto (`  - …`) resta una riga a sé, col suo rientro; un titolo (`### Novità`…) ha una riga
vuota prima e dopo:

```
awk -v v="$V" 'index($0, "## " v " ") == 1 {f=1; next} /^## / {if (f) exit} f' NOVITA.md |
  awk '/^#/ {if (n) o[++n] = ""; o[++n] = $0; o[++n] = ""; next} /^ *- / {sub(/[[:space:]]+$/, ""); o[++n] = $0; next} /^ +[^ ]/ && n {s = $0; sub(/^ +/, "", s); sub(/[[:space:]]+$/, "", s); o[n] = o[n] " " s; next} /[^[:space:]]/ {sub(/[[:space:]]+$/, ""); o[++n] = $0} END {for (i = 1; i <= n; i++) print o[i]}' \
  > "build/note-$V.md"
```

Provato sulla 1.0.0-beta.11 con le tre parti: stesso testo delle note pubblicate a mano. Sulla
1.0.0-beta.9 con i sottopunti: la versione di prima, provata sulla 1.0.0-beta.7 che non ne aveva,
li univa al punto sopra. Il testo che in `NOVITA.md` segue una sottolista resta
attaccato all'ultimo sottopunto, come lo mostra GitHub anche in `NOVITA.md`. Un'aggiunta per
l'installazione si scrive con Edit.

Prima di pubblicare si rileggono le note contro il codice: una frase di `NOVITA.md` può essere
rimasta indietro rispetto alle correzioni dopo la revisione (nella 1.0.0-beta.9 l'avviso di
Alt+Shift+P era quello di prima).

```
gh release create "$T" "build/z-f-$V.exe" "build/z-f-$V.exe.sig" \
  --verify-tag --title "[z]f $V" --notes-file <file> --prerelease
```

- `--prerelease` per beta e rc (`-beta.`, `-rc.` nella versione); per una stabile no.
- **I nomi dei file allegati sono quelli esatti**: `z-f-$V.exe` e `z-f-$V.exe.sig`. `update.cpp`
  cerca proprio `z-f-<versione>.exe` e `z-f-<versione>.exe.sig` tra i file della Release più
  nuova del canale con un tag di [z]f (ignorando le bozze e le altre app): con nomi diversi gli
  exe distribuiti non si aggiornano.
- Mai `--draft`: una bozza non la vede nessun aggiornamento.

## 13. Verifica finale

```
gh release view "$T" --json tagName,name,isDraft,isPrerelease,assets \
  --jq '{tagName,name,isDraft,isPrerelease,assets:[.assets[]|{name,size}]}'
stat -c '%n %s' "build/z-f-$V.exe" "build/z-f-$V.exe.sig"
gh api "repos/Zyruel/-z-/releases/tags/$T" --jq '.assets[]|{name,size,digest}'
sha256sum "build/z-f-$V.exe"
```

- Due allegati con i nomi esatti; dimensioni uguali a quelle locali (il `.sig` 64 byte);
  `isDraft` falso; `isPrerelease` vero per beta e rc.
- Il `digest` dell'exe (`sha256:…`) coincide con `sha256sum`: [z]f lo controlla prima di
  scaricare, e senza `digest` rifiuta l'aggiornamento.

## 14. Issue corrette nella versione — **chiedere conferma**

GitHub non le chiude da solo: il ramo predefinito del repository è `dev`, e le parole chiave
(`Closes #N`) in una pull request verso un altro ramo sono ignorate; un semplice "(issue #N)" non
chiude niente. Nella 1.0.0-beta.12 le issue #13 e #14 sono rimaste aperte dopo la Release. Si
chiudono qui, a correzione pubblicata (scelta di Zyruel):

```
awk -v v="$V" 'index($0, "## " v " ") == 1 {f=1; next} /^## / {if (f) exit} f' NOVITA.md | grep -o '#[0-9]\+' | sort -u
gh issue list --state open --json number,title
```

- Le issue citate nella sezione della versione e ancora aperte si elencano a Zyruel con il titolo;
  con il suo sì: `gh issue close <N> --comment "Corretta nella $V: <cosa cambia, una frase>.
  https://github.com/Zyruel/-z-/releases/tag/$T"`.
- **Verifica:** `gh issue list --state all --json number,state` le dà `CLOSED`.

## 15. Resoconto

- Resoconto a Zyruel: versione, link della pull request e della Release, sha di `main`, le
  dimensioni, le issue chiuse e le prove a mano che restano in `prove\da-verificare.md`. Gli exe già distribuiti
  sul canale giusto si aggiornano da soli entro un giorno.
- In fondo al resoconto, una riga che ricorda la revisione del ciclo: `/zw:review $V`, in una
  sessione nuova.
