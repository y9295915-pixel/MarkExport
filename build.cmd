@echo off
cd /d "%~dp0"
g++ -std=c++17 -O2 -Wall -static -shared MarkExport.cpp -o MarkExport.dll -lcomdlg32 -luser32 || exit /b 1
g++ -std=c++17 -O2 -Wall -static test.cpp -o test.exe -lcomdlg32 -luser32 || exit /b 1
test.exe
