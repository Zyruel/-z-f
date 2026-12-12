@echo off
rem Compila un'app della suite [z] con MSVC.  Uso:
rem   build.bat <app>          (release: build\<app>.exe)
rem   build.bat <app> debug    (debug con simboli, in build\<app>.exe)
rem   build.bat <app> dev      (build di prova: build\<app>-dev.exe, con ZF_DEV)
rem   build.bat firma          (strumenti\firma.cpp: firma dei rilasci)
rem   build.bat prova prove\x.cpp [librerie e opzioni di cl]
rem                            (un programma di prova: build\x.exe)
rem   build.bat motore [avvio] (prove\motore-minimo.cpp, la prova del motore su dev-core: MSVC e
rem                            zig senza avvisi; con "avvio" anche --prova-avvio e le sue righe
rem                            del registro)
rem <app> e' il nome della cartella in app\ (z-f): si compila app\<app>\<app>.cpp, che include i
rem file di core\. Il nome e' obbligatorio: senza, l'uso ed esce.
rem Da Bash, nella cartella del progetto:  cmd //c '.\build.bat z-f dev'
rem (con ".\": dove la cartella corrente non e' nella ricerca dei comandi, "build.bat" da solo non
rem si trova)
setlocal
cd /d "%~dp0"

set "APP=%~1"
set "MODE=%~2"
rem prova e firma solo come prima parola: "build.bat <app> firma" e' un errore, non la firma
if /i "%APP%"=="prova" (
    set "MODE=prova"
    goto :findcl
)
if /i "%APP%"=="firma" (
    set "MODE=firma"
    goto :findcl
)
if /i "%APP%"=="motore" (
    set "MODE=motore"
    set "AVVIO=%~2"
    goto :findcl
)
if "%APP%"=="" goto :uso
if not exist "app\%APP%\%APP%.cpp" goto :uso
if "%MODE%"=="" set "MODE=release"
if /i "%MODE%"=="release" goto :findcl
if /i "%MODE%"=="dev" goto :findcl
if /i "%MODE%"=="debug" goto :findcl
goto :uso

:findcl

where cl >nul 2>nul
if %errorlevel%==0 goto :havecl

rem cl.exe non e' nel PATH: cerco Visual Studio con vswhere e carico vcvars64.
rem "call" serve: il percorso contiene (x86) e senza, cmd toglierebbe le virgolette al comando.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :novs
rem vcvars64 chiama vswhere per nome: senza la sua cartella nel PATH scrive "vswhere.exe non e'
rem riconosciuto" (innocuo, ma rumore nell'uscita, dove si cercano gli avvisi)
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
for /f "usebackq tokens=*" %%i in (`call "%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH goto :nocpp
if not exist "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" goto :nocpp
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
where cl >nul 2>nul
if not %errorlevel%==0 goto :nocpp

:havecl
if not exist build mkdir build
rem Le opzioni dei programmi di prova, uguali per tutti (anche per il programma minimo del motore)
set "PROVA=/nologo /std:c++17 /utf-8 /EHsc /W3 /O2 /MT /DUNICODE /D_UNICODE /Fo:build\ /Fe:build\"
if /i "%MODE%"=="prova" goto :prova
if /i "%MODE%"=="firma" (
    cl /nologo /std:c++17 /utf-8 /EHsc /W3 /O2 /DUNICODE /D_UNICODE /Fo:build\ /Fe:build\firma.exe strumenti\firma.cpp || goto :fail
    echo Fatto: build\firma.exe
    exit /b 0
)

rem Shader precompilati: avvio piu' rapido. Senza fxc si compilano a runtime.
where fxc >nul 2>nul
if not %errorlevel%==0 goto :nofxc
fxc /nologo /T vs_4_0 /E vs /O3 /Fh build\shader_vs.h /Vn g_vs core\shader.hlsl >nul || goto :fail
fxc /nologo /T ps_4_0 /E ps /O3 /Fh build\shader_ps.h /Vn g_ps core\shader.hlsl >nul || goto :fail
goto :compile
:nofxc
echo [avviso] fxc non trovato: gli shader saranno compilati all'avvio.
del /q build\shader_vs.h build\shader_ps.h 2>nul

:compile
rem Il programma minimo usa gli shader appena compilati di questa cartella (in una copia di lavoro
rem build\ e' sua)
if /i "%MODE%"=="motore" goto :motore
rem Risorse dell'exe (l'icona): rc e' nel Windows SDK, come fxc, ma non e' facoltativo: senza, la
rem compilazione si ferma (l'exe resterebbe senza icona)
rc /nologo /fo build\%APP%.res app\%APP%\%APP%.rc || goto :fail
rem shell32 e ole32 si caricano solo al primo uso (icone, menu, appunti), winhttp e bcrypt al primo
rem controllo degli aggiornamenti: avvio piu' leggero. d3d11.dll (e con lei dxgi.dll) si carica alla
rem prima finestra: il processo con la sola icona (--icona) non le carica mai
set "DELAY=delayimp.lib /DELAYLOAD:shell32.dll /DELAYLOAD:ole32.dll /DELAYLOAD:winhttp.dll /DELAYLOAD:bcrypt.dll /DELAYLOAD:d3d11.dll"
rem La build di prova (dev) e' quella di rilascio con ZF_DEV, che non si aggiorna da sola, scritta
rem in <app>-dev.exe: si compila anche mentre Zyruel usa <app>.exe
set "OUT=build\%APP%.exe"
set "DEV="
if /i "%MODE%"=="dev" set "OUT=build\%APP%-dev.exe"
if /i "%MODE%"=="dev" set "DEV=/DZF_DEV"
set "COMMON=/nologo /std:c++17 /utf-8 /EHsc /W3 /DUNICODE /D_UNICODE /Ibuild /Fo:build\ /Fe:%OUT%"
if /i "%MODE%"=="debug" (
    cl %COMMON% /Od /Zi /MTd /Fd:build\ app\%APP%\%APP%.cpp build\%APP%.res /link /SUBSYSTEM:WINDOWS /DEBUG %DELAY% || goto :fail
) else (
    cl %COMMON% %DEV% /O2 /Oi /GS- /Gy /MT /DNDEBUG app\%APP%\%APP%.cpp build\%APP%.res /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF %DELAY% || goto :fail
)
echo.
echo Fatto: %OUT%  [%MODE%]
exit /b 0

:prova
rem Gli argomenti dopo "prova": il sorgente e cio' che gli serve (librerie, /Icore...). Oggetti ed
rem exe vanno in build\ (escluso da git), con le stesse opzioni per tutti i programmi di prova
set "ARGS=%*"
call set "ARGS=%%ARGS:*prova=%%"
if "%ARGS%"=="" (
    echo Uso: build.bat prova prove\x.cpp [librerie e opzioni di cl]
    exit /b 1
)
cl %PROVA% %ARGS% || goto :fail
echo.
echo Fatto: programma di prova in build\
exit /b 0

:motore
rem Su dev-core le app possono non compilare: il motore si prova con il programma minimo, che
rem include solo core\. Zero avvisi con tutti e due i compilatori; l'uscita di cl si tiene per
rem cercarli (cl non cambia l'esito per un avviso)
set "ERR=0"
set "OUTM=%TEMP%\motore-msvc-%RANDOM%.txt"
echo MSVC
cl %PROVA% /Ibuild prove\motore-minimo.cpp /link /SUBSYSTEM:WINDOWS > "%OUTM%" 2>&1 || set "ERR=1"
type "%OUTM%"
findstr /c:": warning " "%OUTM%" >nul && set "ERR=1"
del /q "%OUTM%" 2>nul
echo zig
where zig >nul 2>nul
if %errorlevel%==0 (
    call "%~dp0build_zig.bat" motore || set "ERR=1"
) else (
    echo [avviso] zig non trovato: controllati solo gli avvisi di MSVC. winget install zig.zig
)
if not "%ERR%"=="0" (
    echo.
    echo Motore: avvisi o errori, sopra.
    exit /b 1
)
echo.
echo Motore: zero avvisi. build\motore-minimo.exe
if /i not "%AVVIO%"=="avvio" exit /b 0
rem La prova apre una finestra per qualche secondo e si chiude da sola (PROBE_FRAME_WAIT al piu'):
rem le misure sono le ultime righe "prova avvio" del registro
start "" /wait build\motore-minimo.exe --prova-avvio
powershell -NoProfile -Command "Select-String -Path build\z-motore-minimo-log.txt -Pattern 'prova avvio' | Select-Object -Last 2 | ForEach-Object { $_.Line }"
exit /b 0

:uso
echo Uso: build.bat ^<app^> [dev^|debug]  ^|  build.bat firma  ^|  build.bat prova prove\x.cpp [...]  ^|  build.bat motore [avvio]
echo      ^<app^> e' una cartella di app\ con ^<app^>.cpp:
for /d %%d in (app\*) do if exist "%%d\%%~nxd.cpp" echo        %%~nxd
exit /b 1

:novs
echo Visual Studio non trovato.
echo Installa "Build Tools per Visual Studio 2022" con "Sviluppo di applicazioni desktop con C++",
echo oppure usa build_zig.bat.
exit /b 1

:nocpp
echo Visual Studio c'e', ma senza il compilatore C++ (cl.exe).
echo Apri "Visual Studio Installer" ^> Modifica ^> spunta "Sviluppo di applicazioni desktop con C++".
echo In alternativa: build_zig.bat.
for /f "usebackq tokens=*" %%i in (`call "%VSWHERE%" -products * -property displayName`) do echo   trovato: %%i
exit /b 1

:fail
echo.
echo Compilazione fallita.
exit /b 1
