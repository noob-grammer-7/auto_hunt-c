/*
 * Auto Hunt
 * ---------
 * A red hunter chases golden food around the field by itself.
 * Every time it reaches the food, the score goes up and new food appears.
 *
 * Controls (click the game window first):
 *   P        pause / resume
 *   + or =   faster
 *   -        slower
 *   R        restart
 *   Esc      quit
 *
 * Built with Dev-C++ (TDM-GCC 32-bit compiler set, compiled as C++)
 * and the WinBGIm graphics library
 * (linker options: -lbgi -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32).
 *
 * How it looks good with only 16 colors:
 *   - setrgbpalette() replaces the 16 standard BGI colors with a custom
 *     dark theme (see setupPalette).
 *   - Every frame is drawn on a hidden page and then shown in one go
 *     (setactivepage / setvisualpage), so nothing flickers.
 */

#include <graphics.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------- layout (pixels) ---------- */

#define CELL      16                    /* size of one grid cell */
#define COLS      38                    /* grid size, in cells */
#define ROWS      28
#define WIN_W     640
#define WIN_H     556
#define HUD_H     64                    /* score panel at the top */

#define FIELD_W   (COLS * CELL)
#define FIELD_H   (ROWS * CELL)
#define FIELD_X   ((WIN_W - FIELD_W) / 2)
#define FIELD_Y   (HUD_H + (WIN_H - HUD_H - FIELD_H) / 2)

/* ---------- timing ---------- */

#define START_DELAY 50                  /* milliseconds between steps */
#define MIN_DELAY   10
#define MAX_DELAY   200
#define DELAY_STEP  10
#define SPEED_LEVELS ((MAX_DELAY - MIN_DELAY) / DELAY_STEP + 1)

/* ---------- effects ---------- */

#define TRAIL_LEN    10                 /* cells of fading tail */
#define BURST_FRAMES 14                 /* length of the "caught it" burst */
#define BURST_PARTS  12                 /* sparks in the burst */

#define KEY_ESC 27

/* fonts that this WinBGIm build draws cleanly */
#define FONT_UI   SANS_SERIF_FONT        /* plain text */
#define FONT_BOLD GOTHIC_FONT            /* titles and numbers */

/* ---------- colors ----------
   Each name is one of the 16 palette slots; setupPalette() gives it an
   RGB value. The standard names (RED, YELLOW, ...) are not used. */
enum {
    C_BG,           /* window background        */
    C_GRID,         /* grid dots, faint lines   */
    C_PANEL,        /* score panel, pause box   */
    C_ACCENT,       /* cyan frame and details   */
    C_TEXT,         /* main text                */
    C_MUTED,        /* labels, key hints        */
    C_HUNTER,
    C_HUNTER_DARK,
    C_HUNTER_LIGHT,
    C_TRAIL_NEAR,
    C_TRAIL_FAR,
    C_FOOD,
    C_FOOD_LIGHT,
    C_FOOD_GLOW,
    C_SCORE,        /* green score and "+1"     */
    C_WHITE
};

static void setupPalette(void)
{
    static const unsigned char rgb[16][3] = {
        {  13,  16,  28 },   /* C_BG          */
        {  38,  46,  72 },   /* C_GRID        */
        {  22,  27,  46 },   /* C_PANEL       */
        {  56, 189, 248 },   /* C_ACCENT      */
        { 226, 232, 240 },   /* C_TEXT        */
        { 110, 122, 152 },   /* C_MUTED       */
        { 255,  84,  89 },   /* C_HUNTER      */
        { 150,  28,  48 },   /* C_HUNTER_DARK */
        { 255, 178, 170 },   /* C_HUNTER_LIGHT*/
        { 128,  38,  58 },   /* C_TRAIL_NEAR  */
        {  58,  26,  44 },   /* C_TRAIL_FAR   */
        { 255, 196,  48 },   /* C_FOOD        */
        { 255, 244, 190 },   /* C_FOOD_LIGHT  */
        { 110,  84,  28 },   /* C_FOOD_GLOW   */
        {  74, 222, 128 },   /* C_SCORE       */
        { 255, 255, 255 }    /* C_WHITE       */
    };
    int i;

    for (i = 0; i < 16; i++)
        setrgbpalette(i, rgb[i][0], rgb[i][1], rgb[i][2]);
}

/* ---------- game state ---------- */

struct Point {
    int x, y;                           /* grid coordinates, not pixels */
};

struct Burst {
    int active;
    int frame;
    int cx, cy;                         /* pixel center */
};

struct Game {
    struct Point hunter;
    struct Point dir;                   /* last move, for the eyes */
    struct Point food;
    struct Point trail[TRAIL_LEN];      /* trail[0] is the newest */
    int trailCount;
    struct Burst burst;
    int score;
    long steps;
    int delayMs;
    int paused;
    long frame;                         /* animation clock */
};

/* ---------- drawing helpers ---------- */

static int cellX(int x) { return FIELD_X + x * CELL + CELL / 2; }
static int cellY(int y) { return FIELD_Y + y * CELL + CELL / 2; }

static void fillBox(int left, int top, int right, int bottom, int color)
{
    setfillstyle(SOLID_FILL, color);
    bar(left, top, right + 1, bottom + 1);   /* bar() excludes right/bottom edge */
}

static void disc(int x, int y, int r, int color)
{
    setcolor(color);
    setfillstyle(SOLID_FILL, color);
    fillellipse(x, y, r, r);
}

/* outtextxy() wants a non-const char*, so copy the text first. */
static void text(int x, int y, const char *s, int color,
                 int font, int size, int hjust, int vjust)
{
    char buf[128];

    strncpy(buf, s, sizeof buf - 1);
    buf[sizeof buf - 1] = '\0';
    settextstyle(font, HORIZ_DIR, size);
    settextjustify(hjust, vjust);
    setcolor(color);
    outtextxy(x, y, buf);
}

/* Small "L" shapes at the corners of a rectangle. */
static void cornerBrackets(int l, int t, int r, int b, int len, int color)
{
    setcolor(color);
    setlinestyle(SOLID_LINE, 0, THICK_WIDTH);
    line(l, t, l + len, t);  line(l, t, l, t + len);
    line(r, t, r - len, t);  line(r, t, r, t + len);
    line(l, b, l + len, b);  line(l, b, l, b - len);
    line(r, b, r - len, b);  line(r, b, r, b - len);
    setlinestyle(SOLID_LINE, 0, NORM_WIDTH);
}

/* ---------- drawing the scene ---------- */

static void drawHud(const struct Game *g)
{
    char buf[32];
    int i, level, x;

    fillBox(0, 0, WIN_W - 1, HUD_H - 1, C_PANEL);
    fillBox(0, HUD_H - 2, WIN_W - 1, HUD_H - 1, C_GRID);
    setbkcolor(C_PANEL);

    /* logo: a small hunter chasing a small food, then the title */
    disc(22, HUD_H / 2, 7, C_HUNTER);
    disc(20, HUD_H / 2 - 2, 2, C_HUNTER_LIGHT);
    disc(40, HUD_H / 2, 4, C_FOOD);
    text(54, HUD_H / 2, "AUTO HUNT", C_TEXT, FONT_BOLD, 2, LEFT_TEXT, VCENTER_TEXT);

    /* score: flashes white for a moment after a catch */
    text(290, 10, "SCORE", C_MUTED, FONT_UI, 1, LEFT_TEXT, TOP_TEXT);
    snprintf(buf, sizeof buf, "%d", g->score);
    text(290, 30, buf,
         (g->burst.active && g->burst.frame < 6) ? C_WHITE : C_SCORE,
         FONT_BOLD, 2, LEFT_TEXT, TOP_TEXT);

    text(390, 10, "STEPS", C_MUTED, FONT_UI, 1, LEFT_TEXT, TOP_TEXT);
    snprintf(buf, sizeof buf, "%ld", g->steps);
    text(390, 30, buf, C_TEXT, FONT_BOLD, 2, LEFT_TEXT, TOP_TEXT);

    /* speed: one bar per level, filled up to the current one */
    text(500, 10, "SPEED", C_MUTED, FONT_UI, 1, LEFT_TEXT, TOP_TEXT);
    level = (MAX_DELAY - g->delayMs) / DELAY_STEP + 1;
    for (i = 0; i < SPEED_LEVELS; i++) {
        x = 500 + i * 6;
        fillBox(x, 34, x + 3, 50, i < level ? C_ACCENT : C_GRID);
    }
}

static void drawField(void)
{
    int x, y;

    /* a faint dot at every grid corner */
    for (y = 1; y < ROWS; y++)
        for (x = 1; x < COLS; x++)
            putpixel(FIELD_X + x * CELL, FIELD_Y + y * CELL, C_GRID);

    setcolor(C_GRID);
    rectangle(FIELD_X - 3, FIELD_Y - 3, FIELD_X + FIELD_W + 2, FIELD_Y + FIELD_H + 2);
    cornerBrackets(FIELD_X - 4, FIELD_Y - 4,
                   FIELD_X + FIELD_W + 3, FIELD_Y + FIELD_H + 3, 18, C_ACCENT);
}

static void drawFood(const struct Game *g)
{
    int cx = cellX(g->food.x), cy = cellY(g->food.y);
    int pulse = (int)(g->frame % 16);   /* ring grows, then starts again */

    setcolor(pulse < 12 ? C_FOOD_GLOW : C_GRID);
    circle(cx, cy, 7 + pulse / 2);
    disc(cx, cy, 6, C_FOOD);
    disc(cx - 2, cy - 2, 2, C_FOOD_LIGHT);
}

static void drawTrail(const struct Game *g)
{
    int i, r;

    /* oldest first, so newer pieces are drawn on top */
    for (i = g->trailCount - 1; i >= 0; i--) {
        r = 6 - (i * 5) / TRAIL_LEN;
        disc(cellX(g->trail[i].x), cellY(g->trail[i].y), r,
             i < TRAIL_LEN / 2 ? C_TRAIL_NEAR : C_TRAIL_FAR);
    }
}

static void drawHunter(const struct Game *g)
{
    int cx = cellX(g->hunter.x), cy = cellY(g->hunter.y);
    int dx = g->dir.x, dy = g->dir.y;
    int px = -dy, py = dx;              /* sideways from the move direction */

    disc(cx, cy, 8, C_HUNTER_DARK);
    disc(cx, cy, 7, C_HUNTER);
    disc(cx - 2, cy - 3, 2, C_HUNTER_LIGHT);

    /* two eyes looking where it is going */
    disc(cx + dx * 3 + px * 3, cy + dy * 3 + py * 3, 2, C_WHITE);
    disc(cx + dx * 3 - px * 3, cy + dy * 3 - py * 3, 2, C_WHITE);
    putpixel(cx + dx * 4 + px * 3, cy + dy * 4 + py * 3, C_BG);
    putpixel(cx + dx * 4 - px * 3, cy + dy * 4 - py * 3, C_BG);
}

/* Sparks flying out of the spot where the food was caught, plus "+1". */
static void drawBurst(const struct Game *g)
{
    const struct Burst *b = &g->burst;
    int i, dist, r, color;
    double a;

    if (!b->active)
        return;

    dist  = 6 + b->frame * 2;
    r     = b->frame < BURST_FRAMES / 2 ? 2 : 1;
    color = b->frame < BURST_FRAMES / 2 ? C_FOOD : C_FOOD_GLOW;
    for (i = 0; i < BURST_PARTS; i++) {
        a = i * (2 * 3.14159265 / BURST_PARTS);
        disc(b->cx + (int)(cos(a) * dist), b->cy + (int)(sin(a) * dist), r, color);
    }

    setbkcolor(C_BG);
    text(b->cx, b->cy - 14 - b->frame * 2, "+1",
         b->frame < BURST_FRAMES - 4 ? C_SCORE : C_GRID,
         FONT_BOLD, 1, CENTER_TEXT, BOTTOM_TEXT);
}

static void drawPauseBox(void)
{
    int cx = WIN_W / 2, cy = FIELD_Y + FIELD_H / 2;

    fillBox(cx - 130, cy - 44, cx + 130, cy + 44, C_PANEL);
    setcolor(C_GRID);
    rectangle(cx - 130, cy - 44, cx + 130, cy + 44);
    cornerBrackets(cx - 131, cy - 45, cx + 131, cy + 45, 14, C_ACCENT);

    setbkcolor(C_PANEL);
    text(cx, cy - 8, "PAUSED", C_TEXT, FONT_BOLD, 3, CENTER_TEXT, VCENTER_TEXT);
    text(cx, cy + 22, "press P to resume", C_MUTED, FONT_UI, 1,
         CENTER_TEXT, VCENTER_TEXT);
}

static void drawHints(void)
{
    setbkcolor(C_BG);
    text(WIN_W / 2, WIN_H - 3,
         "P pause    + / - speed    R restart    Esc quit",
         C_MUTED, FONT_UI, 1, CENTER_TEXT, BOTTOM_TEXT);
}

static void render(const struct Game *g)
{
    setbkcolor(C_BG);
    cleardevice();
    drawHud(g);
    drawField();
    drawTrail(g);
    drawFood(g);
    drawBurst(g);
    drawHunter(g);
    drawHints();
    if (g->paused)
        drawPauseBox();
}

/* ---------- game logic ---------- */

static int samePoint(struct Point a, struct Point b)
{
    return a.x == b.x && a.y == b.y;
}

/* Random cell in the field that is not 'avoid'. */
static struct Point randomFood(struct Point avoid)
{
    struct Point p;

    do {
        p.x = rand() % COLS;
        p.y = rand() % ROWS;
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
    g->hunter.x     = COLS / 3;
    g->hunter.y     = ROWS / 3;
    g->dir.x        = 1;
    g->dir.y        = 0;
    g->food         = randomFood(g->hunter);
    g->trailCount   = 0;
    g->burst.active = 0;
    g->score        = 0;
    g->steps        = 0;
    g->delayMs      = START_DELAY;
    g->paused       = 0;
    g->frame        = 0;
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

/* Advance the game by one step. */
static void update(struct Game *g)
{
    struct Point old = g->hunter;
    int i;

    stepToward(&g->hunter, g->food);
    g->dir.x = g->hunter.x - old.x;
    g->dir.y = g->hunter.y - old.y;
    g->steps++;

    /* the cell just left becomes the newest piece of the trail */
    for (i = TRAIL_LEN - 1; i > 0; i--)
        g->trail[i] = g->trail[i - 1];
    g->trail[0] = old;
    if (g->trailCount < TRAIL_LEN)
        g->trailCount++;

    if (samePoint(g->hunter, g->food)) {
        g->score++;
        g->burst.active = 1;
        g->burst.frame  = 0;
        g->burst.cx     = cellX(g->food.x);
        g->burst.cy     = cellY(g->food.y);
        g->food = randomFood(g->hunter);
    }

    if (g->burst.active && ++g->burst.frame >= BURST_FRAMES)
        g->burst.active = 0;
}

/* The WinBGIm build that comes with Dev-C++ ignores initwindow()'s title
   and position arguments, and counts the title bar as part of the height,
   which hides the bottom of the picture. Fix all three through the
   Windows API. "BGIlibrary" is the class name of the window it creates. */
static void placeWindow(void)
{
    HWND wnd = FindWindowA("BGIlibrary", NULL);
    RECT outer, inner;
    int w, h;

    if (wnd == NULL)
        return;
    SetWindowTextA(wnd, "Auto Hunt");

    /* grow the window until its inside is exactly WIN_W x WIN_H */
    GetWindowRect(wnd, &outer);
    GetClientRect(wnd, &inner);
    w = (outer.right - outer.left) + (WIN_W - inner.right);
    h = (outer.bottom - outer.top) + (WIN_H - inner.bottom);

    SetWindowPos(wnd, NULL,
                 (GetSystemMetrics(SM_CXSCREEN) - w) / 2,
                 (GetSystemMetrics(SM_CYSCREEN) - h) / 2,
                 w, h, SWP_NOZORDER);
}

int main(void)
{
    struct Game game;
    int page = 0;

    initwindow(WIN_W, WIN_H);
    placeWindow();
    setupPalette();
    srand((unsigned)time(NULL));   /* different food positions every run */
    resetGame(&game);

    while (handleKeys(&game)) {
        if (!game.paused)
            update(&game);
        game.frame++;

        /* draw on the hidden page, then show it */
        setactivepage(page);
        render(&game);
        setvisualpage(page);
        page = 1 - page;

        delay(game.delayMs);
    }

    closegraph();
    return 0;
}
