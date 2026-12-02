# Football Manager (C++17)

Proyecto desarrollado progresivamente desde septiembre de 2026. Esta versión reorganiza el prototipo original en clases y módulos `.h`/`.cpp` para añadir un motor de liga, draft y simulaciones. El código original está conservado en `legacy/main_original.cpp` y en el historial de commits.

## Compilar

En la carpeta raíz, con `g++` instalado:

```bash
g++ -std=c++17 main.cpp Jugador.cpp Equipo.cpp Liga.cpp Partido.cpp Draft.cpp Archivos.cpp Juego.cpp -o FootballManager.exe
```

En PowerShell de Windows: `./FootballManager.exe` (o ` .\\FootballManager.exe`); en Linux/macOS: `./FootballManager.exe`.

También puedes usar CMake: `cmake -S . -B build` y `cmake --build build`.

## Datos

Los archivos `Equipos.txt`, `Jugadores.txt` y `Draft.txt` deben estar en el directorio desde el que se ejecuta el programa. `Partida.txt` se genera al guardar y no se versiona.

## Contenido

- 19 clubes precargados más el del usuario; liga de 38 jornadas ida y vuelta.
- Draft aleatorio de 22 jugadores, titulares según media, cambios entre jugadores de igual posición.
- Simulación de partidos con Poisson, goles, asistencias, clasificación y estadísticas.
- Guardar/cargar una temporada por menú.

**Nota:** Esta es una versión de consola; la interfaz gráfica 2D y el sonido todavía no están implementados. Los datos de jugadores son datos de juego, no una lista oficial verificada.

Ver `LEEME.txt` para instrucciones adicionales.
