# 111 · "Vai a": Invio aspetta l'esito della verifica del comando
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
In "Vai a" lo stesso testo e lo stesso Invio danno sempre lo stesso risultato: se la verifica del
comando è in corso per il testo di adesso, Invio aspetta l'esito e poi lancia o naviga; la riga
"Esegui:" non sfarfalla mentre si scrivono i parametri.

## Perché
Controllo del rilascio 1.0.0-beta.14 (fetta B e D). La riga "Esegui:" compare solo quando arriva
l'esito del thread (`goto.cpp`, `gotoSearch`, `GT.ex.forText == t`): premendo Invio prima, o
incollando `notepad C:\x\a.txt` e premendo subito Invio, si apre la prima cartella trovata (o
"Percorso non trovato"); una parola che è comando e cartella (`code`, `tree`) dà due risultati
secondo i tempi. Scelta di Zyruel (12/12/2026): Invio aspetta l'esito.

## Da leggere
- `app/z-f/goto.cpp`: `GoExec`, `gotoRunAsk`, `gotoRunKick`, `onGotoRun`, `gotoSearch`, `gotoExec`, `gotoKey`.
- `docs/z-f/DESIGN.md` §7 "Vai a", file e comandi; `docs/z-f/ARCHITETTURA.md` "Eseguire un file o un comando".

## Da fare
1. Invio (e Ctrl+Invio, clic) con `X.busy && X.asked == t`: si ricorda la scelta (voce, nuova scheda)
   e si esegue in `onGotoRun` all'arrivo dell'esito: "Esegui:" se c'è, altrimenti la voce scelta.
   Esc o un tasto dopo annullano l'attesa. Un tetto all'attesa (in `theme.h`), oltre il quale si
   esegue la voce senza "Esegui:" e lo si scrive nel registro.
2. Finché il nuovo esito non arriva, la riga dell'esito di prima resta se il programma è lo stesso
   (si scrivono i parametri), così non sfarfalla.
3. Misura: il tempo di attesa nel registro oltre una soglia `LOG_*`.

## Fuori dal compito
La ricerca dei comandi in `runcmd.cpp`.

## Da chiedere a Zyruel
- Si vede qualcosa durante l'attesa (l'anello sulla riga, dopo `LOADING_AFTER`), o niente?

## Fatto quando
- `build.bat z-f dev` senza avvisi; `prove\vai-a-esegue-prova.cpp` ancora a 0 casi sbagliati.
- Incollando `notepad C:\Windows\win.ini` e premendo subito Invio parte Blocco note.
- Scrivendo `cmd /k dir` a tasti veloci la riga "Esegui:" non sparisce e ricompare.
