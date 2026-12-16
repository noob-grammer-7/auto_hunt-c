/*
 * Auto Hunt
 * ---------
 * A red hunter chases yellow food around a walled field by itself.
 * Every time it reaches the food, new food appears.
 *
 * Controls (click the graphics window first):
 *   P        pause / resume
 *   + or =   faster
 *   -        slower
 *   R        restart
 *   Esc      quit
 *
 * Built with Dev-C++ and the WinBGIm graphics library (32-bit, so -m32;
 * linker options: -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32).
 */

#include <graphics.h>
#include <stdlib.h>
#include <time.h>

#define CELL       10      /* size of hunter, food and wall, in pixels */
#define WIDTH      680     /* playing field, walls included */
#define HEIGHT     500
#define COLS       (WIDTH / CELL)
#define ROWS       (HEIGHT / CELL)

#define START_DELAY 50     /* milliseconds between steps */
#define MIN_DELAY   10
#define MAX_DELAY   200
#define DELAY_STEP  10

#define KEY_ESC    27

struct Point {
    int x, y;              /* grid coordinates, not pixels */
};

struct Game {
    struct Point hunter;
    struct Point food;
    int delayMs;
    int paused;
};

/* ---------- drawing ---------- */

static void fillBox(int left, int top, int right, int bottom, int color)
{
    setfillstyle(SOLID_FILL, color);
    bar(left, top, right + 1, bottom + 1);   /* bar() excludes right/bottom edge */
}

static void drawCell(struct Point p, int color)
{
    int px = p.x * CELL, py = p.y * CELL;
    fillBox(px, py, px + CELL - 1, py + CELL - 1, color);
}

/* The top wall shows PAUSED while the game is paused. */
static void drawStatus(const struct Game *g)
{
    fillBox(0, 0, WIDTH - 1, CELL - 1, GREEN);
    if (g->paused) {
        setbkcolor(GREEN);
        setcolor(BLACK);
        outtextxy(CELL * 2, 1, (char *)"PAUSED");
    }
}

static void drawField(const struct Game *g)
{
    setbkcolor(BLACK);
    cleardevice();
    fillBox(0, HEIGHT - CELL, WIDTH - 1, HEIGHT - 1, GREEN);   /* bottom */
    fillBox(0, 0, CELL - 1, HEIGHT - 1, GREEN);                /* left   */
    fillBox(WIDTH - CELL, 0, WIDTH - 1, HEIGHT - 1, GREEN);    /* right  */
    drawStatus(g);
    drawCell(g->food, YELLOW);
    drawCell(g->hunter, RED);
}

/* ---------- game logic ---------- */

static int samePoint(struct Point a, struct Point b)
{
    return a.x == b.x && a.y == b.y;
}

/* Random cell inside the walls that is not 'avoid'. */
static struct Point randomFood(struct Point avoid)
{
    struct Point p;

    do {
        p.x = 1 + rand() % (COLS - 2);
        p.y = 1 + rand() % (ROWS - 2);
    } while (samePoint(p, avoid));
    return p;
}

/* Move one cell toward the food, one direction at a time:
   first line up horizontally, then move vertically. */
static void stepToward(struct Point *hunter, struct Point food)
{
    if (hunter->x < food.x)      hunter->x++;
    else if (hunter->x > food.x) hunter->x--;
    else if (hunter->y < food.y) hunter->y++;
    else if (hunter->y > food.y) hunter->y--;
}

static void resetGame(struct Game *g)
{
    g->hunter.x = COLS / 3;
    g->hunter.y = ROWS / 3;
    g->food     = randomFood(g->hunter);
    g->delayMs  = START_DELAY;
    g->paused   = 0;
    drawField(g);
}

/* Handles all waiting key presses. Returns 0 when the player quits. */
static int handleKeys(struct Game *g)
{
    while (kbhit()) {
        int key = getch();

        if (key == 0) {            /* arrow / function key: discard it */
            getch();
            continue;
        }
        switch (key) {
        case KEY_ESC:
            return 0;
        case 'p': case 'P':
            g->paused = !g->paused;
            drawStatus(g);
            break;
        case '+': case '=':
            if (g->delayMs > MIN_DELAY) g->delayMs -= DELAY_STEP;
            break;
        case '-': case '_':
            if (g->delayMs < MAX_DELAY) g->delayMs += DELAY_STEP;
            break;
        case 'r': case 'R':
            resetGame(g);
            break;
        }
    }
    return 1;
}

/* Advance one step. Only the cells that change are redrawn (no flicker). */
static void update(struct Game *g)
{
    drawCell(g->hunter, BLACK);
    stepToward(&g->hunter, g->food);

    if (samePoint(g->hunter, g->food)) {
        g->food = randomFood(g->hunter);
        drawCell(g->food, YELLOW);
    }
    drawCell(g->hunter, RED);
}

/* Dev-C++'s WinBGIm counts the window frame as part of the requested size,
   so the drawing area comes out smaller and the right/bottom walls get cut off.
   Measure the shortfall and reopen the window that much bigger. */
static void openWindow(void)
{
    int dx, dy;

    initwindow(WIDTH, HEIGHT, "Auto Hunt");
    dx = WIDTH  - (getmaxx() + 1);
    dy = HEIGHT - (getmaxy() + 1);
    if (dx > 0 || dy > 0) {
        closegraph();
        initwindow(WIDTH + dx, HEIGHT + dy, "Auto Hunt");
    }
}

int main(void)
{
    struct Game game;

    openWindow();
    srand((unsigned)time(NULL));   /* different food positions every run */
    resetGame(&game);

    while (handleKeys(&game)) {
        if (!game.paused)
            update(&game);
        delay(game.delayMs);
    }

    closegraph();
    return 0;
}

