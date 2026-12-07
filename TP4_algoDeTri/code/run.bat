@echo off
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
echo Compilation optimisee (-O2) de main.c ...
gcc -O2 -Wl,--stack,268435456 main.c -o main.exe
if %ERRORLEVEL% EQU 0 (
    echo.
    echo ================= Execution TP4 =================
    main.exe
) else (
    echo.
    echo [ERREUR] La compilation a echoue.
)
