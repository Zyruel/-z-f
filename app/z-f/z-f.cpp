// [z]f — file explorer per Windows. Win32 + Direct3D 11, nessun framework UI.
//
// Unity build: questo è l'unico file che si compila; include i moduli nell'ordine in cui
// dipendono l'uno dall'altro. Compilazione veloce, ottimizzazione su tutto il programma,
// nessun costo di collegamento. Le dichiarazioni condivise stanno in app.h. I file del motore
// sono in core/, in comune con le altre app della suite.
//
// Regola d'oro: il thread dell'interfaccia non tocca mai il disco.

#include "id.h"       // versione, nome delle finestre, nome del registro (prima di core/base.h)
#include "../../core/base.h"  // include di sistema, tempo, registro dei rallentamenti, messaggi del motore
#include "messaggi.h" // messaggi interni di [z]f, i suoi campi in WinLive (WinLiveExtra)
#include "../../core/work.h"  // lavoro sui thread: avvio, consegna, liberazione alla chiusura (prima dei moduli: gfx.cpp lo usa già)
#include "../../core/theme.h" // colori, misure e tempi dell'interfaccia (regole in docs/core/DESIGN.md)
#include "theme.h"    // misure e tempi degli elementi solo di [z]f (schede, colonne dei file, anteprima…)
#include "../../core/gfx.cpp" // D3D11: device, swapchain, shader, quad
#include "../../core/text.cpp" // glifi, testo, casella di testo, appunti
#include "../../core/table.h" // la tabella, i dati: ordine, filtri, valori, gruppi su righe qualsiasi (prima di core/ui.h: il menu del filtro ha i suoi valori)
#include "listing.cpp"// lettura cartelle e ordinamento
#include "zip.cpp"    // archivi zip in sola lettura: elenco, inflate, estrazione
#include "lnk.cpp"    // lettore dei collegamenti (.lnk), senza la shell
#include "menu-extra.h" // i campi di [z]f nel menu del motore (prima di core/ui.h)
#include "../../core/ui.h" // stato dell'interfaccia di una finestra (UiState, UI), menu, px()
#include "../../core/anim.h" // animazioni: approach, evidenziazione che sfuma, easeOut
#include "../../core/app-richiami.h" // ciò che il motore chiede all'app: le dichiarazioni dei richiami
#include "../../core/icons.cpp" // icone della shell: thread, code, atlante
#include "../../core/shortcuts.cpp" // scorciatoie: testo dal tasto, tasto del comando (la tabella è dell'app)
#include "../../core/draw.cpp" // pannelli, voci e barre degli elenchi, anello di attesa, barre in fondo
#include "../../core/menu.cpp" // il menu: misura, posto, scorrimento, tastiera, disegno
#include "../../core/table-cols.cpp" // la tabella, le colonne: definizioni, disposizione, larghezze, intestazione
#include "../../core/table-rows.cpp" // la tabella, le righe: selezione, geometria a linee e gruppi, scorrimento, tastiera, fondo e cursore, barra del filtro
#include "../../core/sidebar.cpp"    // la barra laterale: stato, larghezza e bordo, scorrimento, sezioni e voci
#include "../../core/notice.h" // gli avvisi: testo, tipo, scadenza
#include "../../core/stats.cpp" // il pannello F12: righe comuni, righe dell'app, colonne
#include "../../core/chrome.cpp" // la cornice: area non client, – □ ×, menu di sistema, icona della finestra
#include "win-extra.h" // i campi di [z]f in una finestra da aprire (prima di core/windows.cpp)
#include "../../core/windows.cpp" // le finestre del processo: elenco, impostazioni alle altre, posto
#include "../../core/settings.cpp" // cartella dei dati, salvataggio su un thread, tema, impostazioni.txt con le chiavi del motore
#include "../../core/update.cpp" // aggiornamento dalle Release di GitHub, riavvio di tutte le finestre, icona di stato
#include "../../core/hybrid.cpp" // WARP all'avvio, poi GPU; GPU persa; il device di una finestra che parte
#include "../../core/loop.cpp" // il frame, il ciclo e i messaggi comuni della finestra (uiWindowProc)
#include "../../core/avvio.cpp" // l'avvio di una finestra: DPI, d3d11 in parallelo, classe, comparsa senza attivarsi, prime letture
#include "app.h"      // stato e dichiarazioni condivise
#include "columns.cpp" // colonne della lista: ordine, titoli, contenuto, quali si vedono
#include "app.cpp"    // layout, selezione, navigazione, ricariche
#include "dirsize.cpp" // dimensione totale delle cartelle (tooltip, colonna)
#include "links.cpp"  // collegamenti (.lnk): destinazione letta su un thread, colonna Destinazione
#include "watch.cpp"  // aggiornamento in tempo reale
#include "icons.cpp"  // l'icona di una voce: da dove viene, su quale coda
#include "render.cpp" // disegno di un frame
#include "shell.cpp"  // comandi e menu della shell, operazioni su disco
#include "settings.cpp" // le chiavi di [z]f in impostazioni.txt, l'anteprima del riquadro e della finestra (il salvataggio è del motore)
#include "tabs.cpp"   // schede
#include "sidebar.cpp"// barra laterale: preferiti e unità
#include "integration.cpp" // [z]f al posto di Explorer (registro HKCU)
#include "filedlg.cpp" // dialoghi Apri e Salva nella cartella di [z]f
#include "crumbs.cpp" // percorso a segmenti cliccabili
#include "chrome.cpp" // i pulsanti di [z]f nella cornice e nella riga del percorso, appTitleHit
#include "tooltip-extra.h" // i campi di [z]f nel tooltip del motore (prima di core/tooltip.cpp)
#include "../../core/tooltip.cpp" // il tooltip: stato, chiusura, disegno
#include "../../core/stato.cpp" // lo stato del motore di una finestra: coreStateNew, coreStateFree
#include "tooltip.cpp" // informazioni su ciò che sta sotto il mouse
#include "preview.cpp" // pannello di anteprima: testo, immagini, cartelle
#include "panes.cpp"  // riquadri: il riquadro attivo nei campi della finestra, gli altri a parte
#include "thumbs.cpp" // vista a griglia: miniature, vista per cartella
#include "fileops.cpp" // operazioni sui file con l'esito di ogni elemento, annulla e ripeti
#include "menu.cpp"   // menu contestuale nostro
#include "profiles.cpp" // profili: tutte le finestre, con schede, anteprima e posto, salvate con un nome
#include "options.cpp" // pannello delle opzioni, scorciatoie, versione
#include "runcmd.cpp" // file e comandi scritti in "Vai a": cosa si esegue e con quali parametri (sui thread)
#include "goto.cpp"   // "Vai a": ricerca fuzzy su cartelle recenti, preferiti, sottocartelle
#include "drag.cpp"   // trascinamento dei file, da e verso [z]f
#include "tabdrag.cpp" // scheda trascinata: cambia posto, passa a un altro riquadro, divide
#include "zipout.cpp" // dallo zip verso fuori: aprire, copiare, trascinare (estraendo su un thread)
#include "listmouse.cpp" // selezione col rettangolo, colonne ridimensionabili
#include "input.cpp"  // tastiera, mouse, messaggi
#include "main.cpp"   // avvio
#include "launcher.cpp" // il launcher: il menu dei preferiti dell'icona, in una finestra sua (dopo main.cpp: usa le sue finestre)
