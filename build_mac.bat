#!/bin/bash
set -e
cd "$(dirname "$0")"

if ! command -v qmake >/dev/null 2>&1; then
    if command -v brew >/dev/null 2>&1 && [ -d "$(brew --prefix qt 2>/dev/null)/bin" ]; then
        export PATH="$(brew --prefix qt)/bin:$PATH"
    else
        echo "ERROR: Qt not found. Run: brew install qt"
        exit 1
    fi
fi

[ -f hospital.pro ] || { echo "ERROR: hospital.pro not found here."; exit 1; }

rm -f Makefile Makefile.Debug Makefile.Release .qmake.stash

echo "[1/3] qmake..."
qmake hospital.pro CONFIG+=release

echo "[2/3] compiling..."
make -j"$(sysctl -n hw.ncpu)"

echo "[3/3] deploying Qt..."
macdeployqt HospitalSystem.app

echo "BUILD SUCCESSFUL"
open HospitalSystem.app