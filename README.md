# [z]

Una suite di app per Windows, veloci e leggere: C++ con Win32 e Direct3D 11, senza framework e
senza dipendenze. L'obiettivo è che ogni operazione sembri istantanea. È gratuita e il codice è
libero, con [licenza MIT](LICENSE).

## Le app

| App | Cos'è | Stato |
|---|---|---|
| **[z]f** | File explorer: schede, riquadri affiancati, anteprima, viste con lo zoom, zip come cartelle. | Disponibile, in beta: [README di [z]f](docs/z-f/LEGGIMI.md) |
| **[z]t** | Task manager: processi, servizi, app di avvio e prestazioni, con la stessa interfaccia di [z]f. | In sviluppo, non ancora uscito |

## Scaricare

Le versioni sono nelle [Release](https://github.com/Zyruel/-z-/releases): ogni app ha il suo
eseguibile (`z-f-<versione>.exe`), che si avvia senza installazione. Serve Windows a 64 bit
(provato su Windows 11). Cosa cambia in ogni versione è in [`NOVITA.md`](NOVITA.md).

## Come è fatta

- **Leggera:** nessuna dipendenza e niente processi o DLL in più all'avvio.
- **Veloce, e misurata:** un frame si disegna in meno di un millisecondo, e quando non succede
  niente non usa CPU. L'interfaccia non tocca mai il disco e non aspetta mai niente.
- **Coerente:** le app condividono lo stesso motore (`core/`) e le stesse regole di interfaccia
  ([`DESIGN.md`](docs/core/DESIGN.md)).

## Compilare

Da Visual Studio (MSVC) o da zig, dalla radice del repository; il nome dell'app è obbligatorio:

```bat
build.bat z-f               :: MSVC, consigliato  -> build\z-f.exe
build_zig.bat z-f           :: senza Visual Studio (winget install zig.zig)
```

Come sono fatti il motore e le app è in [`docs/`](docs/README.md): l'indice dice a cosa serve ogni
documento.
