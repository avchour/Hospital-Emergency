@echo off
setlocal

REM Build using the same Qt/MinGW kit used by the project.
set "QT_BIN=C:\Qt\6.12.0\mingw_64\bin"
set "MINGW_BIN=C:\Qt\Tools\mingw1510_64\bin"

if not exist "%QT_BIN%\qmake.exe" (
    echo ERROR: qmake.exe was not found at %QT_BIN%.
    pause
    exit /b 1
)
if not exist "%MINGW_BIN%\mingw32-make.exe" (
    echo ERROR: mingw32-make.exe was not found at %MINGW_BIN%.
    pause
    exit /b 1
)
if not exist "hospital.pro" (
    echo ERROR: hospital.pro must be in this project root.
    pause
    exit /b 1
)

set "PATH=%MINGW_BIN%;%QT_BIN%;%PATH%"

REM Remove stale generated Makefiles and objects before reconfiguring.
if exist Makefile del /q Makefile
if exist Makefile.Debug del /q Makefile.Debug
if exist Makefile.Release del /q Makefile.Release
if exist debug rmdir /s /q debug
if exist release rmdir /s /q release

 echo [1/3] Running QMake...
"%QT_BIN%\qmake.exe" hospital.pro CONFIG+=release
if errorlevel 1 goto :failed

 echo [2/3] Compiling Release build...
"%MINGW_BIN%\mingw32-make.exe" -f Makefile.Release -j4
if errorlevel 1 goto :failed

if not exist "release\HospitalSystem.exe" (
    echo ERROR: release\HospitalSystem.exe was not generated.
    goto :failed
)

 echo [3/3] Deploying Qt runtime libraries...
"%QT_BIN%\windeployqt.exe" --compiler-runtime "release\HospitalSystem.exe"
if errorlevel 1 goto :failed

echo.
echo BUILD SUCCESSFUL: release\HospitalSystem.exe
start "" "release\HospitalSystem.exe"
pause
exit /b 0

:failed
echo.
echo BUILD FAILED. Read the first compiler or linker error above.
pause
exit /b 1
