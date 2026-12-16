# Auto Hunt

A small graphics program written in C with Dev-C++ and `graphics.h` (WinBGIm).
A red hunter moves by itself inside a green border and chases yellow food.
When it reaches the food, new food appears at a random spot, and the chase goes on.

![Auto Hunt running](screenshots/running.png)

## Using it

There are no key controls. The hunter starts chasing as soon as the window opens.
Close the window to quit.

## Requirements

- Windows
- [Dev-C++ 5.11](https://sourceforge.net/projects/orwelldevcpp/), which comes with the TDM-GCC 4.9.2 compiler
- The WinBGIm graphics library installed into Dev-C++:
  - `graphics.h` and `winbgim.h` in `Dev-Cpp\MinGW64\x86_64-w64-mingw32\include`
  - `libbgi.a` in `Dev-Cpp\MinGW64\x86_64-w64-mingw32\lib`

## How to build and run

### Option 1: Dev-C++

1. Open `auto_hunt.dev` in Dev-C++.
2. Press **F11** (Compile & Run).

The project already has the needed settings. If the build still fails, pick
**TDM-GCC 4.9.2 32-bit Release** from the compiler drop-down in the toolbar.

### Option 2: build.bat

Double-click `build.bat`. It builds `auto_hunt.exe` with Dev-C++'s compiler and starts it.
It expects Dev-C++ in the default folder, `C:\Program Files (x86)\Dev-Cpp`.
If yours is somewhere else, change the path on the `set "PATH=..."` line.

### Option 3: command line

```bat
g++ -m32 main.cpp -o auto_hunt.exe -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -static-libgcc -static-libstdc++
```

## Important things to know

- **It must be built as 32-bit (`-m32`).** The `libbgi.a` that comes with WinBGIm is 32-bit,
  but Dev-C++ builds 64-bit programs by default. Without `-m32` the linker fails with
  `skipping incompatible ... libbgi.a` and `cannot find -lbgi`.
- **All the linker libraries are needed:** `-lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32`.
  If one is missing, the build fails with `undefined reference` errors.
- **Window size fix.** This WinBGIm version counts the window frame as part of the size
  you ask for, so the drawing area comes out smaller and the right and bottom sides of the
  border get cut off. `openWindow()` measures how much is missing and reopens the window
  that much bigger. The window may flash once at startup because of this.
- **Rounded corners on Windows 11.** Windows 11 rounds the bottom corners of every window,
  so the two bottom corners of the green border are clipped by a few pixels. The graphics
  library has no way to change this.
- **Don't maximize or resize the window.** The drawing area keeps its size, so a bigger
  window just adds empty space on the right and bottom.
- **The window title shows "Windows BGI".** This WinBGIm build ignores the title passed to
  `initwindow()`.
- **The source file is `main.cpp`** because Dev-C++ graphics projects are built as C++.
  The code itself is plain C and uses only basic graphics functions.
- **Close a running game before rebuilding.** Windows locks `auto_hunt.exe` while it runs,
  and the build fails with `Permission denied`.

## Changing the game

All settings are `#define`s at the top of `main.cpp`:

| Setting           | Meaning                                                    |
|-------------------|------------------------------------------------------------|
| `CELL`            | Size of the hunter, food and border, in pixels             |
| `WIDTH`, `HEIGHT` | Size of the window's drawing area in pixels, border included |
| `DELAY_MS`        | Milliseconds between steps (lower is faster)               |

Keep `WIDTH` and `HEIGHT` multiples of `CELL` so everything lines up with the grid.

## How it works

The window is a grid of `CELL`-sized squares. The outer ring of cells is the green border,
and food always appears inside it. Each step, the hunter moves one cell toward the food:
first left or right until it is in the same column, then up or down. Only the cells that
change are redrawn, so the screen does not flicker.

| Function       | What it does                                                  |
|----------------|---------------------------------------------------------------|
| `openWindow()` | Opens the window at the right size (see the window size fix above) |
| `drawBorder()` | Draws the green border along the window edge                  |
| `drawCell()`   | Fills one grid cell with a color                              |
| `randomFood()` | Picks a random cell inside the border that the hunter is not on |
| `stepToward()` | Moves the hunter one cell toward the food                     |
| `samePoint()`  | Checks whether two cells are the same                         |
| `main()`       | Sets everything up, then runs the chase until the window is closed |

Graphics functions used: `initwindow`, `getmaxx`, `getmaxy`, `closegraph`,
`setfillstyle`, `bar` and `delay`.

## Project files

| File            | Purpose                                              |
|-----------------|------------------------------------------------------|
| `main.cpp`      | The whole program                                    |
| `auto_hunt.dev` | Dev-C++ project with the compiler and linker settings |
| `build.bat`     | Builds and runs the game without opening Dev-C++     |
| `screenshots/`  | Images used in this README                           |
| `.gitignore`    | Keeps build output and editor files out of git       |

Building creates `auto_hunt.exe`. Dev-C++ also creates `main.o`, `Makefile.win` and
`auto_hunt.layout`. All of these are recreated as needed and are ignored by git.
