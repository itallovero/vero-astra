#!/bin/bash
set -euo pipefail
cp -r licenses tools/LEIA-ME.txt build/windows/
(cd build/windows && zip -q -9r ../VERO-CITY-Windows-x64-Portable.zip VERO-CITY.exe LEIA-ME.txt licenses/)
python tools/resources.py
x86_64-w64-mingw32-windres build/setup.rc -o build/setup.o
${MINGW:-x86_64-w64-mingw32-g++-posix} -std=c++17 -Os -s -static -mwindows -Ibuild tools/setup.cpp build/setup.o -o build/VERO-CITY-Windows-x64-Setup.exe -lole32 -luuid -lshell32
cp -r site/. build/web/
cp -r docs/mare/antes build/web/
cp -r licenses build/web/
touch build/web/.nojekyll
python tools/size.py
python tools/offline.py
cp build/VERO-CITY-Jogar.html build/web/
(cd build/web && zip -q -9r ../VERO-CITY-Web.zip .)
(cd build && sha256sum VERO-CITY-Web.zip VERO-CITY-Windows-x64* > SHA256SUMS.txt)
