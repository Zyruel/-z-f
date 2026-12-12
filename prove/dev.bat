@echo off
rem z-f-dev in una finestra separata, anche se [z]f e' gia' aperto (istanza unica)
cd /d "%~dp0.."
start "" build\z-f-dev.exe --new-window %*
rem il nome per il controllo dello schermo: "z-f-dev" da solo lo ferma regole.sh (7 volte nella 1.0.0-beta.13)
echo Controllo dello schermo: request_access con ["z-f-dev.exe", "File Explorer"] (/prova, sezione 4)
