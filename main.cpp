/*
 * Auto Hunt
 * ---------
 * A red hunter chases yellow food by itself inside a green border.
 * Every time it reaches the food, new food appears.
 * Close the window to quit.
 *
 * Built with Dev-C++ and the WinBGIm graphics library (32-bit, so -m32;
 * linker options: -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32).
 */

#include <graphics.h>
#include <stdlib.h>
#include <time.h>

#define CELL 10   /* size of hunter, food and border, in pixels */
#define WIDTH 680 /* window drawing area, border included */
#define HEIGHT 500
#define COLS (WIDTH / CELL)
#define ROWS (HEIGHT / CELL)
#define DELAY_MS 50 /* milliseconds between steps */

struct Point
{
    int x, y; /* grid coordinates, not pixels */
};

static void drawCell(struct Point p, int color)
{
    int px = p.x * CELL, py = p.y * CELL;

    setfillstyle(SOLID_FILL, color);
    bar(px, py, px + CELL, py + CELL); /* bar() excludes right/bottom edge */
}

/* Green frame, one cell thick, along the edge of the window. */
static void drawBorder(void)
{
    setfillstyle(SOLID_FILL, GREEN);
    bar(0, 0, WIDTH, CELL);               /* top    */
    bar(0, HEIGHT - CELL, WIDTH, HEIGHT); /* bottom */
    bar(0, 0, CELL, HEIGHT);              /* left   */
    bar(WIDTH - CELL, 0, WIDTH, HEIGHT);  /* right  */
}

static int samePoint(struct Point a, struct Point b)
{
    return a.x == b.x && a.y == b.y;
}

/* Random cell inside the border that is not 'avoid'. */
static struct Point randomFood(struct Point avoid)
{
    struct Point p;

    do
    {
        p.x = 1 + rand() % (COLS - 2); /* skip the border cells */
        p.y = 1 + rand() % (ROWS - 2);
    } while (samePoint(p, avoid));
    return p;
}

/* Move one cell toward the food, one direction at a time:
   first line up horizontally, then move vertically. */
static void stepToward(struct Point *hunter, struct Point food)
{
    if (hunter->x < food.x)
        hunter->x++;
    else if (hunter->x > food.x)
        hunter->x--;
    else if (hunter->y < food.y)
        hunter->y++;
    else if (hunter->y > food.y)
        hunter->y--;
}

/* Dev-C++'s WinBGIm counts the window frame as part of the requested size,
   so the drawing area comes out smaller and the right/bottom border gets cut off.
   Measure the shortfall and reopen the window that much bigger. */
static void openWindow(void)
{
    int dx, dy;

    initwindow(WIDTH, HEIGHT, "Auto Hunt");
    dx = WIDTH - (getmaxx() + 1);
    dy = HEIGHT - (getmaxy() + 1);
    if (dx > 0 || dy > 0)
    {
        closegraph();
        initwindow(WIDTH + dx, HEIGHT + dy, "Auto Hunt");
    }
}

int main(void)
{
    struct Point hunter = {COLS / 3, ROWS / 3};
    struct Point food;

    openWindow();
    srand((unsigned)time(NULL)); /* different food positions every run */
    drawBorder();
    food = randomFood(hunter);
    drawCell(food, YELLOW);
    drawCell(hunter, RED);

    /* Runs until the window is closed. Only the cells that change are redrawn. */
    for (;;)
    {
        drawCell(hunter, BLACK);
        stepToward(&hunter, food);
        if (samePoint(hunter, food))
        {
            food = randomFood(hunter);
            drawCell(food, YELLOW);
        }
        drawCell(hunter, RED);
        delay(DELAY_MS);
    }
}
