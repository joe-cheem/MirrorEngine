@echo off
setlocal

:: --- CONFIGURATION ---
set MSYS_PATH=C:\msys64

if not exist "%MSYS_PATH%\msys2_shell.cmd" (
    echo Error: Could not find MSYS2 at %MSYS_PATH%
    pause
    exit /b 1
)

echo Launching MSYS2 UCRT64 environment...

:: FORCE DELETE old executables to prevent confusion
if exist MirrorEngine_PC.exe del MirrorEngine_PC.exe
if exist MirrorEngine_DEBUG.exe del MirrorEngine_DEBUG.exe

:: Compile and Run
call "%MSYS_PATH%\msys2_shell.cmd" -ucrt64 -here -defterm -no-start -c "echo Compiling...; g++ -O2 -Iinclude src/*.cpp -o MirrorEngine_PC.exe -lmingw32 -lSDL2main -lSDL2 && echo Build Success! Launching... && ./MirrorEngine_PC.exe"

endlocal