# [z]t — architettura

Com'è fatto [z]t. Il codice non c'è ancora (prima fase: prompt 071): per ora questo file dice
cosa si può leggere di Windows e quanto costa, e cosa [z]t chiede al motore della suite.
L'interfaccia è in `docs/z-t/DESIGN.md`.

## Cosa si legge dei processi

Tutte le misure con `prove\processi-prova.cpp` (`build.bat prova prove\processi-prova.cpp
advapi32.lib user32.lib shell32.lib ole32.lib iphlpapi.lib rstrtmgr.lib`, poi
`build\processi-prova.exe [sezione]`), senza diritti di amministratore, su Windows 11 (build
26300), Ryzen 9 7900 a 24 processori logici, con 272 processi. Il programma non chiude né cambia
niente: apre processi, servizi e chiavi solo per sapere se l'accesso c'è.

- **Elenco** (sezione `elenco`): `NtQuerySystemInformation(SystemProcessInformation)` in un
  buffer di 1 MB dà in una chiamata nome, PID, padre, sessione, thread, handle, tempi di CPU,
  working set privato, commit, contatori di I/O. *Misurato:* 0,98 ms di mediana (0,77–1,29), anche
  copiando le righe (0,96); Toolhelp32 3,97 ms, e solo nome, PID, padre e thread. Si usa la prima.
- **CPU** (`cpu`): differenza dei tempi (utente più kernel) tra due letture, diviso tempo trascorso
  per numero di processori; un processo si riconosce da PID più ora di avvio, perché i PID si
  riusano. *Misurato:* la differenza per 272 processi 0,015 ms; la somma dei processi (6,0%)
  coincide con `GetSystemTimes` (5,9%).
- **Memoria** (`memoria`): il working set privato è nella stessa lettura, senza aprire i processi.
  *Misurato:* nessun processo a zero; il commit coincide con `GetProcessMemoryInfo` entro il 5% in
  127 su 128.
- **Percorso dell'exe** (`percorsi`): `SystemProcessIdInformation` lo dà per PID senza aprire il
  processo (`\Device\HarddiskVolumeN\…`, da tradurre con `QueryDosDevice`). *Misurato:* 269 su 271
  in 0,13 ms in tutto (i due senza sono System e Registry); `OpenProcess` più
  `QueryFullProcessImageName` 128 su 271 in 2,3 ms. 107 exe diversi.
- **Icone** (`icone`): `SHGetFileInfo` come `icons.cpp`. *Misurato:* la prima chiamata 18 ms, poi
  1,1 ms di mediana a icona (0,4–3,9), 301 ms per 105 exe: su un thread, mai prima del primo frame.
- **Accesso senza diritti** (`accesso`): nella sessione dell'utente 126 processi su 134 si aprono
  (lettura limitata, token, riga di comando, chiusura); non si aprono csrss, winlogon, fontdrvhost,
  dwm e i servizi di schede video e altri programmi. Dei 135 processi delle altre sessioni (i
  servizi) nessuno. Tre processi elevati dell'utente si chiudono lo stesso: dipende da come sono
  stati avviati, quindi una chiusura si prova e un errore si dice. Tutte le aperture: 2,2 ms.
- **Disco e rete per processo** (`io`): i contatori di I/O della lettura contano letture e
  scritture di file, comprese la cache e le condivisioni di rete, non il disco fisico: la colonna si
  chiama I/O. `GetExtendedTcpTable` dà le connessioni per processo (100 di 29 processi, 0,52 ms),
  non i byte. I byte di rete per processo chiedono ETW, gli eventi del kernel: senza diritti
  l'avvio della sessione dà accesso negato (errore 5), sia il logger del kernel sia una sessione
  privata. **Rete per processo: non fattibile senza diritti**; con i diritti, da misurare.
- **Totali** (`sistema`): memoria (`GlobalMemoryStatusEx`, 0,003 ms), rete (`GetIfTable2`, 1,1 ms),
  disco fisico (`IOCTL_DISK_PERFORMANCE` su `\\.\PhysicalDrive0` aperto senza accesso: funziona
  senza diritti, 0,025 ms). GPU: da misurare nella fase delle prestazioni (D3DKMT o i contatori
  "GPU Engine").
- **File aperti** (`aperti [file]`):
  - chi tiene aperto un file: il Restart Manager (`RmGetList`), 37–52 ms a domanda; trova anche
    processi di altri utenti (System e Registry su `NTUSER.DAT`, Vivaldi sulla sua cronologia). Su
    `kernel32.dll` risponde con l'errore 6: le DLL di sistema sono da capire;
  - i file aperti da un processo: l'elenco di tutti gli handle del sistema
    (`SystemExtendedHandleInformation`, 117.000 handle in 7–8 ms, 8 MB), poi una copia di ogni
    handle di tipo File dei processi che si aprono con `PROCESS_DUP_HANDLE` (121 su 266) e il suo
    percorso solo se è un file su disco (`GetFileType`, perché su una pipe la domanda del nome può
    bloccarsi). *Misurato:* 6.970 handle di file, 3.680 copiati, 2.374 con il percorso, 60–64 ms. Su
    un thread, a richiesta.
- **Servizi** (`servizi`): `EnumServicesStatusEx` 292 servizi, 131 avviati in 121 processi, 1,3 ms;
  avviare o fermare chiede i diritti (accesso negato su Spooler).
- **App di avvio** (`avvio`): le chiavi `Run` e `StartupApproved\Run` dell'utente e di tutti, e le
  due cartelle Esecuzione automatica, in 0,5 ms. Senza diritti si cambiano solo quelle dell'utente.

## Cosa chiede al motore

Per il piano del motore (prompt 065): ciò che [z]t usa di [z]f, oltre a finestra, cornice, tema,
ciclo dei messaggi, F12, registro dei rallentamenti, impostazioni con `saveDataAsync`, `notice` e
aggiornamento con il prefisso `z-t-v`.

- **Tabella generica**, il pezzo più grande:
  - colonne con una funzione che dà il valore della riga, una che dà il testo e il confronto per
    l'ordine; numeri a destra; menu delle colonne, larghezze trascinabili, virtualizzazione;
  - righe riconosciute da una chiave (PID più ora di avvio), non dalla posizione: selezione,
    cursore e hover seguono la riga a ogni aggiornamento (come `remapByName` per i nomi);
  - valori che cambiano ogni secondo senza rifare la tabella, e **ordine fermo**: la permutazione
    resta finché la tabella non la libera, le righe nuove in fondo, quelle finite in `C_FAINT`;
  - filtro per testo e per colonna con le fasce di valori (`TableFilter`, `tableValues`, in
    `core/table.h`); gruppi con i totali delle colonne dei numeri nell'intestazione.
- **Barra laterale** generica: voci con conteggio, e la barra d'uso delle unità per i totali.
- **Pannello di dettaglio** a destra come l'anteprima: righe etichetta e valore (`tipRow`,
  `fileRows`), collegamenti, sezioni che si aprono e leggono a richiesta.
- **Menu** con sottomenu, scelta sola e voci a spunta che non chiudono (`MenuItem::keep`).
- **Conferma sul posto** (oggi nel cestino dei preferiti e nei profili) come componente: una riga
  in `C_ERR` con la domanda, il secondo gesto conferma, uscire o Esc annulla.
- **Lavoro periodico** nel componente dei thread (`work.h`): una lettura al secondo con la
  generazione, sospesa con la finestra ridotta a icona.
- **Icone degli exe** da `icons.cpp` per percorso, e la descrizione dalla versione dell'exe, letta
  sullo stesso thread.
- **Aprire un percorso** nel file explorer predefinito con il file selezionato (`shellOpenStart`
  e la forma `/select,`).
- **Grafici** (fase delle prestazioni): un componente nuovo, linee degli ultimi 60 secondi.
