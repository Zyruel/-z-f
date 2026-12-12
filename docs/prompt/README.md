# Prompt

> La coda del lavoro pronto da lanciare: un file per prompt, una sessione per prompt. Si legge per scegliere la prossima sessione (`/zw:next`). Chi lancia un prompt lo mette "in corso"; chi lo chiude toglie il file (resta in git) e la sua riga da questa tabella (`/zw:close`). La coda vive su `dev`, nella cartella principale (D-023): da una copia di lavoro si cambia con `git -C <cartella principale>`, o si apre lì.

## La coda

| Prompt | Stato | Dopo | In parallelo con |
| --- | --- | --- | --- |
| [045 · Confronto tra cartelle e navigazione collegata: design e piano](045-confronto-cartelle-design.md) | bozza | 044 | — |
| [058 · I gruppi di preferiti: design e piano](058-gruppi-preferiti-design.md) | bozza | — | — |
| [102 · README e descrizione del repository per la suite](102-readme-suite.md) | pronto | — | — |
| [103 · Icone della suite: lo script disegna "[f]" e "[t]"](103-icone-suite-script.md) | pronto · ramo `dev-core` | — | — |
| [104 · [z]f: l'icona "[f]"](104-zf-icona-f.md) | pronto · ramo `dev-zf` | 103 | 105 |
| [105 · [z]t: l'icona "[t]"](105-zt-icona-t.md) | pronto · ramo `dev-zt` | 103 (101 chiuso) | 104 |
| [106 · Il motore: il titolo con la freccia che apre e chiude](106-motore-titolo-freccia.md) | in corso · ramo `dev-core` | — | — |
| [107 · [z]t: la barra di scorrimento di Prestazioni](107-zt-prestazioni-scorrimento.md) | pronto · ramo `dev-zt` | — (101 chiuso) | — |

Il prossimo passo si sceglie con Zyruel da `docs/z-f/idee.md` e diventa un prompt qui.

## Il modello

Un prompt contiene solo ciò che è specifico del compito. Lingua, formato delle domande e chiusura li porta la base; come si compila, si prova e si aggiornano i documenti lo dicono `CLAUDE.md` e le skill di [z]f.

```text
# NNN · Titolo
Stato: bozza | pronto | in corso · Dopo: NNN · In parallelo con: NNN · Esecuzione: modello, sforzo [· Ramo: ramo, in cartella]

## Obiettivo
Una frase: cosa è vero a fine sessione che oggi non lo è.

## Perché
Da dove nasce (idea, voce da sistemare, decisione, revisione del ciclo) e cosa sblocca.

## Da leggere
Solo i file o le sezioni che servono (di DESIGN.md e ARCHITETTURA.md, la parte dell'area).

## Da fare
Passi numerati, solo quelli che non si ricavano dalle skill.

## Fuori dal compito
Cosa non si tocca, cosa si propone senza farlo.

## Da chiedere a Zyruel
Le scelte che spettano a Zyruel, se si conoscono già.

## Fatto quando
Criteri verificabili.
```

Esecuzione: il modello e lo sforzo della sessione che esegue il prompt (D-028 di -z-w). Un prompt che cambia file di codice dice `Sonnet, sforzo alto` e lo esegue una sessione diversa da quella che l'ha scritto; gli altri (solo documenti, design, piano) dicono `—`, cioè il modello di chi lo lancia. Codice vuol dire solo file di codice. Una sessione si avvia con Sonnet a sforzo alto così: nell'app desktop, prima del primo messaggio, dal selettore del modello sotto la casella (Sonnet, e sotto Effort il livello alto); da terminale `claude --model sonnet --effort high`.

Ramo: il ramo dell'area e la sua copia di lavoro (CLAUDE.md, "Rami e cartelle", D-023): `dev-core` in `-z-\.claude\worktrees\core` per il motore, `dev-zf` in `-z-\.claude\worktrees\z-f` per [z]f, `dev-zt` in `-z-\.claude\worktrees\z-t` per [z]t. La sessione si apre in quella cartella e comincia con `git merge dev` se `dev` è avanti; un conflitto sui file di `docs/prompt/` si risolve con la versione di `dev` (`git checkout --theirs`), e un prompt chiuso su `dev` che l'unione lascia nel ramo si toglie (089: il 073, la tabella e il file del 086 cambiati su `dev-zt`). Un prompt che tocca solo la coda, le skill, gli hook, `CLAUDE.md` o `docs/README.md` scrive `Ramo: dev, nella cartella principale`. Un prompt che tocca più aree si divide, un prompt per ramo, con le dipendenze ("Dopo"). Lo stato "in corso" e la chiusura (file e riga tolti) si scrivono sempre su `dev`, nella cartella principale, con un commit "Coda: …": la tabella resta una sola, vista da ogni cartella.

Regole: un prompt è una sessione; se non ci sta, diventa due prompt con la loro dipendenza. Soglia indicativa: circa 40 righe. Il file si chiama `NNN-nome.md`, con un numero mai usato (anche nella storia di git). Due prompt girano insieme solo se uno elenca l'altro in "In parallelo con".

- **Correzioni:** un prompt di correzioni tiene una sola area di codice (anteprima, barra laterale, tastiera…) o al massimo circa 6 voci; di più diventano più prompt. Nella 1.0.0-beta.10 i prompt 008 (14 voci) e 009 (11) hanno fatto 118 dei 200 giri del ciclo oltre i 400k token di contesto, le funzioni divise in prompt sono rimaste sotto i 431k.
- **Lavoro in sospeso:** una sessione che finisce con modifiche non committate (sue, o di
  un'altra lasciate lì) aggiunge alla tabella una riga "in sospeso: cosa, file, cosa manca" (una
  prova, lo sguardo di Zyruel, il commit); il commit che le prende toglie la riga (`/zw:close`).
  Nella 1.0.0-beta.11 sei correzioni sono rimaste non committate e non provate per 13 ore, tre
  sessioni sono partite sopra, e Zyruel: "non so più dove siamo arrivati".
- **In parallelo solo su file diversi:** due prompt che toccano gli stessi file, documenti compresi (`NOVITA.md`, `ARCHITETTURA.md`, questa tabella), stanno uno "Dopo" l'altro e il secondo parte dopo il commit del primo. Nella 1.0.0-beta.10 le sessioni dei prompt 008 e 010 si sono fermate ad aspettare il lavoro non committato di un'altra.
