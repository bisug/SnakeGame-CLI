# Terminal Snake (C++17)

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=c%2B%2B&logoColor=white)
![CMake](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-2EA44F)
![License](https://img.shields.io/badge/license-MIT-green)

A cross-platform Snake game that runs entirely in the terminal.

## Build

### Windows (MSVC)
```
cl /EHsc /O2 /std:c++17 main.cpp game.cpp terminal.cpp /Fe:snake.exe
```

### Windows (MinGW)
```
g++ -std=c++17 -O2 main.cpp game.cpp terminal.cpp -o snake.exe
```

### Linux / macOS
```
g++   -std=c++17 -O2 main.cpp game.cpp terminal.cpp -o snake
clang++ -std=c++17 -O2 main.cpp game.cpp terminal.cpp -o snake
```

### CMake (all platforms)
```
cmake -S . -B build
cmake --build build
```

### Run
```
./snake      # or snake.exe on Windows
```

> On Windows, ANSI escape sequences need Windows 10 or later. Virtual-terminal
> processing is enabled automatically at startup, and the system timer
> resolution is raised to 1 ms so movement timing stays accurate.

## Controls

| Key | Action |
|-----|--------|
| `W` `A` `S` `D` / Arrows / `H` `J` `K` `L` | Move |
| `Space` / `P` | Pause / resume |
| `+` / `-`     | Faster / slower |
| `R`           | Restart (works any time) |
| `Q`           | Quit |

## Tech stack

| Area | Choice |
|------|--------|
| Language | C++17 |
| Build | CMake (also plain `cl` / `g++` / `clang++`) |
| Terminal I/O | Raw mode + ANSI escapes — `conio.h` on Windows, `termios` + `poll` on POSIX |
| Random | `std::mt19937` |
| Timing | `std::chrono::steady_clock` (fixed-step loop) |
| Platforms | Windows 10+, Linux, macOS |

## How it works

```
main.cpp        Entry point. Creates the Terminal (RAII) and the Game, then runs.

terminal.h/.cpp The only file that touches platform APIs. Hides all the
                #ifdef _WIN32 behind a small class: raw mode for the program
                lifetime, non-blocking key polling, and ANSI drawing helpers.

game.h/.cpp     Platform-independent game logic: snake stored as a
                std::deque<Point>, food placed with std::mt19937, collision /
                growth / scoring, and timed steps drawn to a single buffer.
```

Notes:
- `Game` uses `Terminal`; there are no class hierarchies and the game code knows
  nothing about Windows vs POSIX.
- `Terminal` restores the original console or terminal state in its destructor,
  so the terminal is never left broken, even on an error.
- Steps run on a fixed `stepMs_` timer; the screen redraws only when something
  changed.
- A turn is queued and committed once per step, which prevents the classic
  "press up then left in one frame = instant death" reversal bug.
- When the board fills up, the game switches to a win instead of looping forever.

## Credits

Crafted by **Bisu G** - https://github.com/bisug.
