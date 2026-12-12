// [z]f — chi è l'app: versione, nome con cui le sue finestre si riconoscono, registro.
// Incluso per primo da z-f.cpp, prima di core/base.h (che usa ZF_LOG_NAME e ZF_NAME): niente tipi di Windows.

#define ZF_VERSION L"1.0.0-beta.14" // versione (SemVer) mostrata in fondo alle opzioni
#define ZF_NAME L"[z]f"  // il nome nei testi del motore ("[z]f 1.0.0 è l'ultima versione")
#define ZF_FILE L"z-f"   // il nome nei file: l'exe di una Release (z-f-1.0.0.exe), il programma per GitHub
// Dove escono le versioni (core/update.cpp, D-013 e D-014): il repository è di tutta la suite, e ogni
// app riconosce le sue Release dal prefisso del tag. [z]f legge anche i tag "v…" di prima di D-014:
// le copie già installate conoscono solo quelli, e il rilascio ponte esce ancora con "v…"
#define ZF_REPO L"Zyruel/-z-"
#define ZF_TAG L"z-f-v"
#define ZF_TAG_OLD L"v"
// Il prefisso del tag di questa versione (la sua Release nelle opzioni): ZF_TAG_OLD fino al rilascio
// ponte compreso, poi ZF_TAG. Lo cambia /rilascio
#define ZF_TAG_RELEASE ZF_TAG_OLD
// Il nome con cui le finestre di [z]f si riconoscono tra loro: classe della finestra, mutex,
// messaggi tra finestre, cartella in %APPDATA% e in %TEMP%. La build di prova (ZF_DEV) ha il suo,
// così le finestre di prova non parlano con quelle di chi usa [z]f né ne toccano i file.
// Restano in comune: build\z-f-log.txt, la memoria condivisa dei dialoghi Apri e Salva (una sola
// finestra li fa saltare, filedlg.cpp) e il registro di "[z]f al posto di Explorer", che la build
// di prova legge ma non scrive (kDefaultLocked, integration.cpp)
#ifdef ZF_DEV
#define ZF_ID L"z-f-dev"
#else
#define ZF_ID L"z-f"
#endif
// Il registro dei rallentamenti (core/base.h), accanto all'exe: uno per le due build
#define ZF_LOG_NAME L"z-f-log.txt"
