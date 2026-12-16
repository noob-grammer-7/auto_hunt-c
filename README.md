# Auto Hunt

A small animated graphics program written in C with Dev-C++ and `graphics.h` (WinBGIm).
A red hunter chases golden food around the field by itself. Every time it reaches the
food, the score goes up, a burst of sparks appears, and new food shows up somewhere else.

![Auto Hunt gameplay](screenshots/gameplay.png)

## Features

- The hunter moves on its own; you just watch (and control the speed).
- Score, step counter and speed bar in a panel at the top.
- The hunter has eyes that look where it is going and leaves a fading trail.
- The food pulses, and catching it shows a ring of sparks and a floating "+1".
- A custom dark color theme, even though BGI only has 16 colors.
- Smooth, flicker-free animation.

![Catching the food](screenshots/catch.png)

## Controls

Click the game window first so it receives your key presses.

| Key        | Action                     |
|------------|----------------------------|
| `P`        | Pause / resume             |
| `+` or `=` | Faster                     |
| `-`        | Slower                     |
| `R`        | Restart (score back to 0)  |
| `Esc`      | Quit                       |

![Paused](screenshots/paused.png)

## Requirements

- Windows
- [Dev-C++ 5.11](https://sourceforge.net/projects/orwelldevcpp/), which comes with the TDM-GCC 4.9.2 compiler
- The WinBGIm graphics library installed into Dev-C++:
  - `graphics.h` and `winbgim.h` in `Dev-Cpp\MinGW64\x86_64-w64-mingw32\include`
  - `libbgi.a` in `Dev-Cpp\MinGW64\x86_64-w64-mingw32\lib`

## How to build and run

### In Dev-C++

1. Open `auto_hunt.dev`.
2. Check that the compiler drop-down in the toolbar shows **TDM-GCC 4.9.2 32-bit Release**
   (the project is already set to it).
3. Press **F11** (Compile & Run).

### From the command line

```bat
set "PATH=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin;%PATH%"
g++ -m32 main.cpp -o auto_hunt.exe -mwindows -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -static-libgcc -static-libstdc++
auto_hunt.exe
```

## Important things to know

- **It must be built as 32-bit.** The `libbgi.a` that comes with WinBGIm is 32-bit, but
  Dev-C++ builds 64-bit programs by default. With the wrong compiler set the linker fails
  with `skipping incompatible ... libbgi.a` and `cannot find -lbgi`. Use the
  **32-bit Release** compiler set in Dev-C++, or `-m32` on the command line.
- **All the linker libraries are needed:** `-lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32`.
  If one is missing, the build fails with `undefined reference` errors.
- **The file is `main.cpp`** because Dev-C++ graphics projects are built as C++.
  The code itself is written in plain C style.
- **Window fix (`placeWindow()`).** The WinBGIm build that comes with Dev-C++ ignores the
  window title, places the window at the top-left corner, and counts the title bar as part
  of the height, which hides the bottom of the picture. `placeWindow()` fixes all three with
  a few Windows API calls: it sets the title to "Auto Hunt", resizes the window so the
  drawing area is exactly 640 x 556, and centers it on the screen.
- **Custom colors (`setupPalette()`).** BGI has only 16 colors. `setrgbpalette()` gives each
  of the 16 palette slots a new RGB value, so the program uses its own names (`C_BG`,
  `C_HUNTER`, `C_FOOD`, ...) instead of `RED`, `YELLOW` and so on.
- **No flicker (double buffering).** Each frame is drawn on a hidden page with
  `setactivepage()` and then shown in one go with `setvisualpage()`.
- **Fonts.** Only `SANS_SERIF_FONT` and `GOTHIC_FONT` are used, because they are the ones
  this WinBGIm build draws cleanly.
- **Close a running game before rebuilding.** Windows locks `auto_hunt.exe` while it runs,
  and the build fails with `Permission denied`.

## Changing the game

The main settings are `#define`s at the top of `main.cpp`:

| Setting                  | Meaning                                         |
|--------------------------|-------------------------------------------------|
| `CELL`                   | Size of one grid cell, in pixels                |
| `COLS`, `ROWS`           | Size of the field, in cells                     |
| `WIN_W`, `WIN_H`         | Size of the window's drawing area, in pixels    |
| `HUD_H`                  | Height of the score panel at the top            |
| `START_DELAY`            | Milliseconds between steps when a game starts   |
| `MIN_DELAY`, `MAX_DELAY` | Fastest and slowest speed allowed               |
| `DELAY_STEP`             | How much `+` and `-` change the delay           |
| `TRAIL_LEN`              | Length of the hunter's fading trail, in cells   |
| `BURST_FRAMES`, `BURST_PARTS` | How long the catch burst lasts, and how many sparks it has |

If you make the field bigger, make `WIN_W` and `WIN_H` bigger too so it still fits.
The colors are set in the `rgb` table in `setupPalette()`.

## How it works

Each pass of the main loop:

1. `handleKeys()` reads any key presses.
2. `update()` moves the hunter one cell toward the food (first left or right until it
   is in the same column, then up or down), adds the cell it left to the trail, and
   checks for a catch. A catch adds a point, starts the burst and places new food.
3. `render()` draws the whole scene on the hidden page: score panel, field, trail, food,
   burst, hunter, key hints and, when paused, the pause box. Then that page is shown.
4. `delay()` waits, which sets the speed.

## Project files

| File / folder         | Purpose                                                  |
|-----------------------|----------------------------------------------------------|
| `main.cpp`            | The whole program                                        |
| `auto_hunt.dev`       | Dev-C++ project with the compiler and linker settings    |
| `screenshots/`        | Images used in this README                               |
| `releases/`           | Earlier versions of the project                          |
| `.gitignore`          | Keeps build output and editor files out of git           |

Dev-C++ also creates `auto_hunt.exe`, `main.o`, `Makefile.win` and `auto_hunt.layout`
when you build. They are recreated every time.
