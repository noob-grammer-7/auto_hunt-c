@echo off
rem Builds and runs Auto Hunt with Dev-C++'s bundled compiler.
rem libbgi.a (graphics.h) shipped with Dev-C++ is 32-bit, so -m32 is required.
set "PATH=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin;%PATH%"
g++ -m32 main.cpp -o auto_hunt.exe -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -static-libgcc -static-libstdc++
if errorlevel 1 (
    echo Build failed.
    pause
    exit /b 1
)
start "" auto_hunt.exe
