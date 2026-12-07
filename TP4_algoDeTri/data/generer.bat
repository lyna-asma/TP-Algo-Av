@echo off
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
echo Compilation de generateur.c ...
gcc -O2 generateur.c -o generateur.exe
if %ERRORLEVEL% NEQ 0 (
    echo [ERREUR] La compilation de generateur.c a echoue.
    exit /b 1
)
echo Generation des fichiers de donnees en cours...
generateur.exe %*
echo.
echo [TERMINE] Fichiers generes dans le dossier data/ !
