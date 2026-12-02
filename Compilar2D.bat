@echo off
cd /d "%~dp0"
cl /EHsc /std:c++17 /utf-8 /MD /I"raylib\include" Grafico.cpp Jugador.cpp Equipo.cpp Liga.cpp Partido.cpp Draft.cpp Archivos.cpp /Fe:FootballManager2D.exe /link /LIBPATH:"raylib\lib" raylib.lib opengl32.lib gdi32.lib winmm.lib user32.lib shell32.lib
if errorlevel 1 exit /b 1
FootballManager2D.exe
