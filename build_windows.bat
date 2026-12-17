@echo off
setlocal EnableDelayedExpansion

REM Always run from the folder where this .bat file is located
cd /d "%~dp0"

echo ============================================
echo   Building & Running HospitalSystem (Qt6)
echo ============================================

REM 1. Use the Qt 6.12.0 MinGW toolchain bundled for this project.
set "QT_BIN=C:\Qt\6.12.0\mingw_64\bin"
set "MINGW_BIN=C:\Qt\Tools\mingw1510_64\bin"

if not exist "%QT_BIN%\qmake.exe" (
    echo [ERROR] Qt 6.12.0 was not found at %QT_BIN%.
    pause
    exit /b 1
)
if not exist "%MINGW_BIN%\mingw32-make.exe" (
    echo [ERROR] MinGW 15.1 was not found at %MINGW_BIN%.
    pause
    exit /b 1
)

set "PATH=%QT_BIN%;%MINGW_BIN%;%PATH%"

REM Remove stale QMake output so a Qt kit or build configuration change is honored
if exist Makefile del /f /q Makefile
if exist Makefile.Debug del /f /q Makefile.Debug
if exist Makefile.Release del /f /q Makefile.Release
if exist .qmake.stash del /f /q .qmake.stash

where qmake >nul 2>&1
if errorlevel 1 (
    for /d %%Q in ("C:\Qt\6.*") do (
        if exist "%%Q\mingw_64\bin\qmake.exe" (
            set "PATH=%%Q\mingw_64\bin;!PATH!"
        )
    )
)

where mingw32-make >nul 2>&1
if errorlevel 1 (
    for /d %%M in ("C:\Qt\Tools\mingw*") do (
        if exist "%%M\bin\mingw32-make.exe" (
            set "PATH=%%M\bin;!PATH!"
        )
    )
)

where qmake >nul 2>&1
if errorlevel 1 (
    echo [ERROR] qmake.exe not found. Add your Qt bin folder ^(e.g. C:\Qt\6.x.x\mingw_64\bin^) to PATH.
    pause
    exit /b 1
)

where mingw32-make >nul 2>&1
if errorlevel 1 (
    echo [ERROR] mingw32-make.exe not found. Add your MinGW bin folder ^(e.g. C:\Qt\Tools\mingw1310_64\bin^) to PATH.
    pause
    exit /b 1
)

REM 2. Generate Makefiles from hospital.pro and compile Release build
echo [1/3] Running qmake...
qmake hospital.pro "CONFIG+=release"
if errorlevel 1 (
    echo [ERROR] qmake failed. Check hospital.pro for syntax or missing file paths.
    pause
    exit /b 1
)

echo [2/3] Compiling Release executable...
mingw32-make -f Makefile.Release -j%NUMBER_OF_PROCESSORS%
if errorlevel 1 (
    echo [ERROR] Compilation failed. Fix the C++ compiler errors above and try again.
    pause
    exit /b 1
)

REM 3. Ensure Qt6 runtime DLLs & platform plugins exist in release\
if exist "release\HospitalSystem.exe" (
    where windeployqt >nul 2>&1
    if not errorlevel 1 (
        windeployqt --release --compiler-runtime --no-translations "release\HospitalSystem.exe" >nul 2>&1
    )

    echo [3/3] Launching HospitalSystem.exe...
    pushd release
    start "" "HospitalSystem.exe"
    popd
) else (
    echo [ERROR] release\HospitalSystem.exe was not produced.
    pause
    exit /b 1
)

exit /b 0