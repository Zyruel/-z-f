@echo off
rem Alternativa senza Visual Studio: zig come compilatore C++ (winget install zig.zig)
rem Scrive la build di prova (<app>-dev.exe), non <app>.exe: quella è la build MSVC, con shell32 e
rem ole32 a caricamento ritardato, che zig non fa. Gli shader precompilati da build.bat
rem (build\shader_*.h) si usano se ci sono; altrimenti si compilano all'avvio. app\<app>\<app>.rc
rem (l'icona) lo compila zig stesso (dalla 0.12).
rem <app> è il nome della cartella in app\ (z-f), obbligatorio come in build.bat.
rem Uso:  build_zig.bat <app>                        build\<app>-dev.exe, con ZF_DEV
rem       build_zig.bat <app> <file.exe> [senza-dev]  un'uscita a scelta (lo scratchpad, per non
rem                                                   sostituire l'exe MSVC da misurare), con o senza ZF_DEV
rem       build_zig.bat <app> verifica                le due varianti (con e senza ZF_DEV) solo
rem                                                   compilate, senza exe: dice gli avvisi ed esce
rem                                                   con 1 se ce ne sono
rem       build_zig.bat motore                        prove\motore-minimo.cpp solo compilato,
rem                                                   come la verifica (lo usa build.bat motore)
rem Gli avvisi sono quelli della skill /prova (-Wall -Wextra): zero, come con MSVC.
rem -Wno-missing-field-initializers perché il codice inizializza le strutture solo in parte apposta
rem ({ L"Shift+F10", M_MORE } in kShortcuts). La verifica compila con -O0: gli avvisi di clang
rem vengono dall'analisi del codice, non dall'ottimizzazione, e così costa meno della metà.
setlocal
cd /d "%~dp0"
where zig >nul 2>nul
if not %errorlevel%==0 (
    echo zig non trovato. Installalo con:  winget install zig.zig
    exit /b 1
)
if not exist build mkdir build
set "OPZ=-target x86_64-windows-gnu -std=c++17 -municode -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-date-time -DUNICODE -D_UNICODE -Ibuild"
set "LIBS=-Wl,--subsystem,windows -luser32 -lgdi32 -ld3d11 -lshell32 -lole32 -luuid -ladvapi32 -lwinhttp -lbcrypt"
set "APP=%~1"
if /i "%APP%"=="motore" goto :motore
if "%APP%"=="" goto :uso
if not exist "app\%APP%\%APP%.cpp" goto :uso
set "SRC=app\%APP%\%APP%.cpp"
if /i "%~2"=="verifica" goto :verifica
if /i "%~2"=="senza-dev" goto :uso

set "OUT=%~2"
if "%OUT%"=="" set "OUT=build\%APP%-dev.exe"
rem l'uscita deve essere un .exe: "build_zig.bat z-f dev", scritto come build.bat, scriverebbe un
rem file "dev" nella cartella del progetto
if /i not "%OUT:~-4%"==".exe" goto :uso
rem build\<app>.exe e' la build MSVC che Zyruel usa: zig non la riscrive mai
if /i "%~nx2"=="%APP%.exe" goto :uso
set "DEV=-DZF_DEV"
if /i "%~3"=="senza-dev" set "DEV="
rem senza ZF_DEV col nome della build di prova: prove\dev.bat la avvierebbe sui dati veri
if /i "%~3"=="senza-dev" if /i "%~nx2"=="%APP%-dev.exe" goto :uso
zig c++ %OPZ% -O2 %DEV% %SRC% app\%APP%\%APP%.rc -o "%OUT%" %LIBS% || exit /b 1
echo Fatto: %OUT%
exit /b 0

:verifica
set "TMPV=%TEMP%\%APP%-verifica-%RANDOM%"
set "ERR=0"
echo con ZF_DEV
zig c++ %OPZ% -O0 -DZF_DEV -c %SRC% -o "%TMPV%-dev.obj" 2> "%TMPV%-dev.txt" || set "ERR=1"
type "%TMPV%-dev.txt"
echo senza ZF_DEV
zig c++ %OPZ% -O0 -c %SRC% -o "%TMPV%.obj" 2> "%TMPV%.txt" || set "ERR=1"
type "%TMPV%.txt"
findstr /c:"warning:" "%TMPV%-dev.txt" "%TMPV%.txt" >nul && set "ERR=1"
del /q "%TMPV%-dev.obj" "%TMPV%.obj" "%TMPV%-dev.txt" "%TMPV%.txt" 2>nul
if "%ERR%"=="1" (
    echo Verifica: avvisi o errori, sopra.
    exit /b 1
)
echo Verifica: zero avvisi, con e senza ZF_DEV.
exit /b 0

:motore
rem Il programma minimo del motore, solo compilato (lo chiama "build.bat motore", dopo MSVC).
rem -Wno-unused-function perche' include tutto core\ e ne usa solo una parte
set "TMPV=%TEMP%\motore-verifica-%RANDOM%"
set "ERR=0"
zig c++ %OPZ% -O0 -Wno-unused-function -c prove\motore-minimo.cpp -o "%TMPV%.obj" 2> "%TMPV%.txt" || set "ERR=1"
type "%TMPV%.txt"
findstr /c:"warning:" "%TMPV%.txt" >nul && set "ERR=1"
del /q "%TMPV%.obj" "%TMPV%.txt" 2>nul
exit /b %ERR%

:uso
echo uso: build_zig.bat ^<app^> ^| build_zig.bat ^<app^> ^<file.exe^> [senza-dev] ^| build_zig.bat ^<app^> verifica
echo      (^<app^> una cartella di app\, come z-f; mai ^<app^>.exe: e' la build MSVC; senza-dev mai
echo      su ^<app^>-dev.exe; un percorso relativo vale dalla cartella del progetto)
exit /b 1
