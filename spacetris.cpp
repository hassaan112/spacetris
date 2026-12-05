#define _CRT_SECURE_NO_WARNINGS // allows sprintf() to compile without error
#include <iostream>
#include <fstream>
#include <ctime>
#include <windows.h>
#include "myconsole.h"
#include "mygraphics.h"
#include <cmath>
using namespace std;

const double SCALE = 1;

int S(int v) { return (int)(v * SCALE + 0.5); }

// wrappers that scale every coordinate before calling the real library function
void sRect(int x1, int y1, int x2, int y2, COLORREF b, COLORREF f) { myRect(S(x1), S(y1), S(x2), S(y2), b, f); }
void sEllipse(int x1, int y1, int x2, int y2, COLORREF b, COLORREF f) { myEllipse(S(x1), S(y1), S(x2), S(y2), b, f); }
void sLine(int x1, int y1, int x2, int y2, COLORREF c) { myLine(S(x1), S(y1), S(x2), S(y2), c); }
void sPixel(int x, int y, COLORREF c) { mySetPixel(S(x), S(y), c); }
void sText(int x, int y, int size, char* t, COLORREF f, COLORREF b) { myDrawText(S(x), S(y), S(size), t, f, b); }
void sTextFont(int x, int y, int size, char* t, COLORREF f, COLORREF b) { myDrawTextWithFont(S(x), S(y), S(size), t, f, b); }

// from here on, every call in the program goes through the scaled versions
#define myRect sRect
#define myEllipse sEllipse
#define myLine sLine
#define mySetPixel sPixel
#define myDrawText sText
#define myDrawTextWithFont sTextFont

// =====================================================================
//  CONSTANTS
// =====================================================================
const int ROWS = 20;
const int COLS = 10;

const int NUM_LEVELS = 3; // level index 0,1,2 ; index 2 is the boss stage

// console size
const int CHAR_H = 16;
const int CHAR_W = 8;
// in rows
const int WIN_COLS = 140;
const int WIN_ROWS = 64;
// in pixels
const int SCREEN_W = WIN_COLS * CHAR_W;
const int SCREEN_H = WIN_ROWS * CHAR_H;

// game board constants
const int CELL = 24; // size of one cell on board
const int BOARD_X = (SCREEN_W - COLS * CELL) / 2; // board centred horizontally
const int BOARD_Y = 282;
const int TITLE_ROW = 1;
const int SIDE_X = BOARD_X + COLS * CELL + 30; // distance of left of board from the side of window

const int NUM_STARS = 120;

// thruster constants
const int THR_W = 125;
const int THR_H = 150;
const int THR_L_X = BOARD_X - THR_W / 2;
const int THR_R_X = BOARD_X + COLS * CELL + THR_W / 2;
const int THR_Y = BOARD_Y + 485 - THR_H;
const int TITLE_BOTTOM = 135;

// fin constants
const int FIN_H = 325; // width at the bottom is FIN_H * 3 / 4
const int FIN_TOP = THR_Y - 335;
const int WING_W = 120;
const int CURVE = 100;

// level transition screen
const int PL_X[NUM_LEVELS] = { SCREEN_W * 18 / 100, SCREEN_W * 45 / 100, SCREEN_W * 80 / 100 };
const int PL_Y[NUM_LEVELS] = { SCREEN_H * 74 / 100, SCREEN_H * 36 / 100, SCREEN_H * 66 / 100 };
const int PL_R[NUM_LEVELS] = { 50, 70, 115 };
const int PL_HL[NUM_LEVELS] = { 65, 115, 160 };
const int TRAIL_DOTS = 7; // dots between two planets
const char planetNames[NUM_LEVELS][12] = { "ASTRA", "MOLETH", "INFERNIX" };

// star colour per level
const COLORREF starColors[NUM_LEVELS] = {
    RGB(200, 220, 255),
    RGB(255, 190, 120),
    RGB(255, 110, 110)
};

// piece colours
const COLORREF pieceColors[9] = {
    RGB(0, 0, 0), // empty
    RGB(0, 240, 240),
    RGB(240, 240, 0),
    RGB(160, 0, 240),
    RGB(0, 240, 0),
    RGB(240, 0, 0),
    RGB(0, 0, 240),
    RGB(240, 160, 0),
    RGB(70, 70, 70) // ghost
};

// level title colour per level
const int levelTextColors[NUM_LEVELS] = {
    FOREGROUND_GREEN + FOREGROUND_BLUE, // cyan
    FOREGROUND_RED + FOREGROUND_GREEN, // yellow
    FOREGROUND_RED // red
};

// block font for large 5x5 glyphs
const char glyph[6][5][6] = {
    { "#    ", "#    ", "#    ", "#    ", "#####" },   // L
    { "#####", "#    ", "#### ", "#    ", "#####" },   // E
    { "#   #", "#   #", "#   #", " # # ", "  #  " },   // V
    { "  #  ", " ##  ", "  #  ", "  #  ", " ### " },   // 1
    { " ### ", "#   #", "  ## ", " #   ", "#####" },   // 2
    { "#### ", "    #", " ### ", "    #", "#### " }    // 3
};

// Safety net to fix broken rows
int healRow;

// Each rotation of each piece is a 4x4 grid packed into 16 bits
const int shapes[7][4] = {
    {0x0F00, 0x2222, 0x00F0, 0x4444},   // I
    {0x6600, 0x6600, 0x6600, 0x6600},   // O
    {0x4E00, 0x4640, 0x0E40, 0x4C40},   // T
    {0x6C00, 0x4620, 0x06C0, 0x8C40},   // S
    {0xC600, 0x2640, 0x0C60, 0x4C80},   // Z
    {0x8E00, 0x6440, 0x0E20, 0x44C0},   // J
    {0x2E00, 0x4460, 0x0E80, 0xC440}    // L
};

// tuning tables 
const int levelGoal[NUM_LEVELS] = { 30, 45, 60 }; // lines cleared needed per planet (variable: travelled)
const int baseDelay[NUM_LEVELS] = { 800, 550, 350 }; // ms per gravity step
const int lineScore[5] = { 0, 100, 300, 500, 800 }; // score for clearing 0...4 lines
const int lineDist[5] = { 0, 1, 3, 5, 8 }; // distance for clearing 0...4 lines

// asteroid event (last level only)
const int AST_INTERVAL = 20000; // minimum ms between events
const int AST_RANDOM = 10000; // extra random ms wait (0..this) between asteroid events
const int AST_LINES[3] = { 2, 3, 4 };
const int AST_TIME[3] = { 15000, 20000, 30000 };
const int AST_WARN = 5000;

// alert panel during asteroid event
const int ALERT_X = BOARD_X + 15;
const int ALERT_Y = BOARD_Y + ROWS * CELL + 15;
const int ALERT_W = COLS * CELL - 30;
const int ALERT_H = 150;

// =====================================================================
//  GLOBAL GAME STATE 
// =====================================================================
int board[ROWS][COLS];
int shown[ROWS][COLS]; // current falling block included

int curType, curRot, curX, curY; // state of falling piece 
int nextType;
int holdType; // -1 = nothing held
bool holdUsed; // only one hold allowed per piece
int bag[7]; // array of current queue of pieces
int bagIdx;

int score, level, travelled, linesThisLevel;
bool gameOver, gameWon;
bool hudDirty; // set true whenever the side panel needs redrawing

int highScores[5];

int starX[NUM_STARS], starY[NUM_STARS];
// DWORD used for time related variables throughout program, as GetTickCount() returns as this type
DWORD lastEffect;
int astState; // 0 = waiting, 1 = asteroid incoming, 2 = "avoided" message showing
DWORD astNextTime;
DWORD astDeadline;
DWORD astMsgEnd;
int astNeed, astCleared; // lines required / cleared since the event began
int astShownSecs, astShownCleared;
bool astFlashOn;

// =====================================================================
//  ENGINE
// =====================================================================

// checks if the cell (r,c) of the 4x4 box filled for this current piece/rotation
// returns 1 if filled, otherwise 0
bool cellFilled(int type, int rot, int r, int c)
{
    int v = shapes[type][rot];
    int shift = 15 - (r * 4 + c);
    for (int i = 0; i < shift; i++) v = v / 2;
    return v % 2 == 1;
}

// checks if the piece fits on the board at box position (x, y)
// returns 1 if can place, otherwise 0
bool canPlace(int type, int rot, int x, int y)
{
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (cellFilled(type, rot, r, c))
            {
                int bx = x + c, by = y + r;
                if (bx < 0 || bx >= COLS || by >= ROWS) return false;
                if (by >= 0 && board[by][bx] != 0) return false;
            }
    return true;
}

// 7-bag randomiser to assure every piece appears once per 7 draws
// returns and draws next piece
int nextFromBag()
{
    if (bagIdx >= 7)
    {
        for (int i = 0; i < 7; i++) bag[i] = i;
        for (int i = 6; i > 0; i--)
        {
            int j = rand() % (i + 1);
            int t = bag[i]; bag[i] = bag[j]; bag[j] = t;
        }
        bagIdx = 0;
    }
    return bag[bagIdx++];
}

// try to put a piece at the top, if it fails then game has ended
void spawnPiece(int type)
{
    curType = type; curRot = 0; curX = 3; curY = 0;
    if (!canPlace(curType, curRot, curX, curY)) gameOver = true;
}

// tries to move current piece by dx and dy
// returns 1 if it is possible, otherwise 0
bool tryMove(int dx, int dy)
{
    if (canPlace(curType, curRot, curX + dx, curY + dy))
    {
        curX += dx; curY += dy;
        return true;
    }
    return false;
}

// dir = +1 clockwise, -1 counter-clockwise. Tries small sideways "kicks" so you can rotate next to a wall.
// returns 1 if rotation is possible, otherwise 0
bool tryRotate(int dir)
{
    int newRot = (curRot + dir + 4) % 4;
    const int kicks[5] = { 0, -1, 1, -2, 2 };
    for (int i = 0; i < 5; i++)
        if (canPlace(curType, newRot, curX + kicks[i], curY))
        {
            curRot = newRot;
            curX += kicks[i];
            return true;
        }
    return false;
}

// permanently locks position of piece on board so it cannot be moved anymore
void lockPiece()
{
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (cellFilled(curType, curRot, r, c))
            {
                int bx = curX + c, by = curY + r;
                if (by >= 0) board[by][bx] = curType + 1;
            }
}

// sound played when a line is cleared
void lineClearSound() {

    Beep(600, 60);

    Beep(900, 60);

    Beep(1600, 60);

    Beep(2000, 60);

    Beep(2800, 60);

}

// removes completed rows on the board
// returns how many were removed
int clearLines()
{
    int count = 0;
    for (int r = ROWS - 1; r >= 0; r--)
    {
        bool full = true;
        for (int c = 0; c < COLS; c++)
            if (board[r][c] == 0) full = false;

        if (full)
        {
            for (int rr = r; rr > 0; rr--)
                for (int c = 0; c < COLS; c++)
                    board[rr][c] = board[rr - 1][c];
            for (int c = 0; c < COLS; c++) board[0][c] = 0;
            count++;
            r++; // the row that dropped into r might be full too
        }
    }
    if (count > 0)
        lineClearSound();
    return count;
}

// hooks the engine calls, prototype
void addClearRewards(int n);

// called whenever the current piece can't move down any more
void pieceLanded()
{
    lockPiece();
    int n = clearLines();
    if (n > 0) addClearRewards(n);
    holdUsed = false;
    spawnPiece(nextType);
    nextType = nextFromBag();
    hudDirty = true;
}

// ah the good old hardDrop of Tetris, block is dropped as low as it can be in its current columns
void hardDrop()
{
    int d = 0;
    while (tryMove(0, 1)) d++;
    score += 2 * d;
    pieceLanded();
}

// puts current piece in HOLD if possible and spawns next piece
void holdPiece()
{
    if (holdUsed) return;
    if (holdType == -1)
    {
        holdType = curType;
        spawnPiece(nextType);
        nextType = nextFromBag();
    }
    else
    {
        int t = holdType;
        holdType = curType;
        spawnPiece(t);
    }
    holdUsed = true;
    hudDirty = true;
}

// one gravity step: move down, or lock if blocked
void stepDown()
{
    if (!tryMove(0, 1)) pieceLanded();
}

// =====================================================================
//  GRAPHICS
// =====================================================================

// safe wrapper for myDrawText: accepts string literals, cuts at 19 chars
void drawLabel(int x, int y, const char text[], COLORREF col)
{
    char buf[20];
    int i = 0;
    while (text[i] && i < 19) { buf[i] = text[i]; i++; }
    buf[i] = 0;
    myDrawText(x, y, 16, buf, col, RGB(0, 0, 0));
}

// same idea for console text (any length up to 79 chars)
void say(int x, int y, const char* text)
{
    char buf[80];
    int i = 0;
    while (text[i] && i < 79) { buf[i] = text[i]; i++; }
    buf[i] = 0;
    OutputString(x, y, buf);
}

// adds one row of one glyph to line[] starting at pos. Each '#' becomes TWO block characters so the letters look square.
// Returns the new pos.
int addGlyphRow(char line[], int pos, int g, int r)
{
    for (int i = 0; i < 5; i++)
        for (int k = 0; k < 2; k++)
        {
            line[pos] = (glyph[g][r][i] == '#') ? (char)219 : ' ';
            pos++;
        }
    return pos;
}

// prints "LEVEL 1/2/3" in big blocks, centred, in this level's colour
void drawLevelTitle()
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    int word[6] = { 0, 1, 2, 1, 0, 3 + level }; // L E V E L <digit>

    for (int r = 0; r < 5; r++)
    {
        char line[80];
        int pos = 0;
        for (int w = 0; w < 6; w++)
        {
            pos = addGlyphRow(line, pos, word[w], r);
            if (w < 5)
            {
                int gap = (w == 4) ? 4 : 2; // wider space before the digit
                for (int k = 0; k < gap; k++) { line[pos] = ' '; pos++; }
            }
        }
        line[pos] = 0;

        int col = levelTextColors[level];
        if (r < 3) col = col + FOREGROUND_INTENSITY;
        SetConsoleTextAttribute(h, (WORD)col);
        say((WIN_COLS - pos) / 2, TITLE_ROW + r, line);
    }

    // blank row under the title so the black strip extends below the letters
    say(0, TITLE_ROW + 5, " ");

    // back to normal white text so other say() calls are unaffected
    SetConsoleTextAttribute(h, FOREGROUND_RED + FOREGROUND_GREEN + FOREGROUND_BLUE);
    PlaceCursor(0, 0);

    // rows are 16 px tall, so trim the extra height: 6 px of padding below the letters,
    // which matches the 6 px above (the navy border already trims the top)
    myRect(0, (TITLE_ROW + 5) * CHAR_H + 6, SCREEN_W, (TITLE_ROW + 6) * CHAR_H,
        RGB(5, 5, 25), RGB(5, 5, 25));
}

// draws single cell on game board
void drawCell(int r, int c, int id)
{
    int x = BOARD_X + c * CELL;
    int y = BOARD_Y + r * CELL;
    myRect(x, y, x + CELL, y + CELL,
        (id == 0) ? RGB(25, 25, 45) : RGB(0, 0, 0),
        pieceColors[id]);
}

// Paints the board + ghost + falling piece, but ONLY the cells that changed since last frame. This is what keeps it from flickering.
void renderBoard()
{
    // re-validate one row per frame so anything wiped is repainted within ~20 frames instead of staying broken.
    for (int c = 0; c < COLS; c++) shown[healRow][c] = -1;
    healRow = (healRow + 1) % ROWS;

    int view[ROWS][COLS];
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            view[r][c] = board[r][c];


    // ghost piece
    int gy = curY;
    while (canPlace(curType, curRot, curX, gy + 1)) gy++;
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (cellFilled(curType, curRot, r, c))
            {
                int by = gy + r, bx = curX + c;
                if (by >= 0 && view[by][bx] == 0) view[by][bx] = 8;
            }

    // the falling piece itself
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (cellFilled(curType, curRot, r, c))
            {
                int by = curY + r, bx = curX + c;
                if (by >= 0) view[by][bx] = curType + 1;
            }

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (view[r][c] != shown[r][c])
            {
                drawCell(r, c, view[r][c]);
                shown[r][c] = view[r][c];
            }
}

// draws small preview used for NEXT and HOLD (type -1 = empty box)
void drawMiniPiece(int type, int x, int y)
{
    const int S = 16;
    myRect(x, y, x + 4 * S, y + 4 * S, RGB(0, 0, 0), RGB(0, 0, 0));
    if (type < 0) return;
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (cellFilled(type, 0, r, c))
                myRect(x + c * S, y + r * S, x + (c + 1) * S, y + (r + 1) * S,
                    RGB(0, 0, 0), pieceColors[type + 1]);
}

// side panel. Uses pad numbers (%-8d) so a shorter number fully overwrites a longer one.
void drawHUD()
{
    char buf[20];
    COLORREF white = RGB(255, 255, 255);
    int y = BOARD_Y + 90;

    sprintf(buf, "Score: %-8d", score);
    drawLabel(SIDE_X, y, buf, white);
    sprintf(buf, "Planet: %d/%d", level + 1, NUM_LEVELS);
    drawLabel(SIDE_X, y + 25, buf, white);
    sprintf(buf, "Dist: %d/%d   ", travelled, levelGoal[level]);
    drawLabel(SIDE_X, y + 50, buf, white);
    sprintf(buf, "Best: %-8d", highScores[0]);
    drawLabel(SIDE_X, y + 75, buf, white);

    drawLabel(SIDE_X, y + 120, "NEXT", white);
    drawMiniPiece(nextType, SIDE_X, y + 145);
    drawLabel(BOARD_X - 85, y, "HOLD", white);
    drawMiniPiece(holdType, BOARD_X - 85, y + 25);
}

// makes the console window WIN_COLS x WIN_ROWS with no scrollbars
// (or the biggest size this screen allows, whatever is smaller)
void setupWindow()
{
    SetConsoleOutputCP(437);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);

    CONSOLE_FONT_INFOEX f = { sizeof(f) };
    GetCurrentConsoleFontEx(h, FALSE, &f);
    f.dwFontSize.X = (SHORT)S(CHAR_W);
    f.dwFontSize.Y = (SHORT)S(CHAR_H);
    wcscpy_s(f.FaceName, L"Consolas"); // TrueType, so any size is available
    SetCurrentConsoleFontEx(h, FALSE, &f);

    // biggest window (in character cells) this screen + font can show
    COORD big = GetLargestConsoleWindowSize(h);
    int cols = (WIN_COLS < big.X) ? WIN_COLS : big.X;
    int rows = (WIN_ROWS < big.Y) ? WIN_ROWS : big.Y;

    SMALL_RECT r;
    r.Left = 0; r.Top = 0; r.Right = 1; r.Bottom = 1;
    SetConsoleWindowInfo(h, TRUE, &r); // shrink first so the buffer can change
    COORD size;
    size.X = cols;
    size.Y = rows;
    SetConsoleScreenBufferSize(h, size); // buffer = window, so no scrollbar
    SetWindowSize(cols - 1, rows - 1); // the library treats these as last index
}

// moves the cursor to a safe position and clears the console window
void clearWindow()
{
    ClearScreen(); // library has a quirk due to with it puts the cursor back where it was
    PlaceCursor(0, 0);
    CONSOLE_CURSOR_INFO ci;
    ci.dwSize = 1;
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &ci);
    Sleep(100);
}

// returns true if (x,y) is somewhere a star shouldn't go (board, HUD, thrusters)
bool starBlocked(int x, int y)
{
    if (x < 14 || x > SCREEN_W - 14 || y > SCREEN_H - 14) return true; // keep stars off the border
    if (y < TITLE_BOTTOM) return true; // title text
    if (x > BOARD_X - 130 && x < SIDE_X + 170) return true; // ship + HUD column
    return false;
}

// randomises the positions of the stars
void makeStars()
{
    for (int i = 0; i < NUM_STARS; i++)
    {
        starX[i] = rand() % (SCREEN_W - 10) + 5;
        starY[i] = rand() % (SCREEN_H - 10) + 5;
        while (starBlocked(starX[i], starY[i]))
        {
            starX[i] = rand() % (SCREEN_W - 10) + 5;
            starY[i] = rand() % (SCREEN_H - 10) + 5;
        }
    }
}

// draws single star
// pct = percentage brightness 
void drawStar(int i, int pct)
{
    COLORREF base = starColors[level];
    COLORREF col = RGB(GetRValue(base) * pct / 100, GetGValue(base) * pct / 100, GetBValue(base) * pct / 100);
    int x = starX[i], y = starY[i];

    if (i % 8 == 0) // every 8th star is a bigger "+" star
    {
        myLine(x - 3, y, x + 3, y, col);
        myLine(x, y - 3, x, y + 3, col);
    }
    else // the rest are tiny 2x2 dots
    {
        mySetPixel(x, y, col);
        mySetPixel(x + 1, y, col);
        mySetPixel(x, y + 1, col);
        mySetPixel(x + 1, y + 1, col);
    }
}

// randomises brightness of stars to give twinkle effect
void twinkleStar()
{
    drawStar(rand() % NUM_STARS, 40 + rand() % 61); // random brightness from 40..100%
}

// scaling functions for drawing thruster
int thrW(int v) { return v * THR_W / 80; } // horizontal measurement
int thrH(int v) { return v * THR_H / 150; } // vertical measurement

// draws the thruster body for one side. cx = centre x, ty = y of the start of the cone body.
void drawThrusterBody(int cx, int ty)
{
    int bot = ty + THR_H;// bottom of the body = where the nozzle starts

    // body: vertical strips = cylinder shading
    for (int i = 0; i < 8; i++)
    {
        int g = 220 - abs(i - 2) * 30;
        myRect(cx - thrW(40) + thrW(i * 10), ty, cx - thrW(40) + thrW(i * 10 + 10), bot,
            RGB(g, g, g + 25), RGB(g, g, g + 25));
    }
    // rings (always 8 px thick)
    myRect(cx - thrW(40), ty + thrH(20), cx + thrW(40), ty + thrH(20) + 8, RGB(60, 60, 80), RGB(30, 30, 40));
    myRect(cx - thrW(40), ty + thrH(115), cx + thrW(40), ty + thrH(115) + 8, RGB(60, 60, 80), RGB(30, 30, 40));

    // glowing blue energy strip
    myRect(cx - thrW(9), ty + thrH(42), cx + thrW(9), ty + thrH(105), RGB(0, 120, 255), RGB(0, 60, 160));
    myRect(cx - thrW(4), ty + thrH(47), cx + thrW(4), ty + thrH(100), RGB(150, 220, 255), RGB(150, 220, 255));

    // nozzle: flares outward, darker toward the bottom
    for (int i = 0; i < 12; i++)
    {
        int half = thrW(40 + i);
        int g = 150 - i * 6;
        myRect(cx - half, bot + i * 2, cx + half, bot + i * 2 + 2,
            RGB(g, g, g + 20), RGB(g, g, g + 20));
    }
    // glowing opening
    myEllipse(cx - thrW(50), bot + 18, cx + thrW(50), bot + 32, RGB(255, 120, 0), RGB(60, 60, 70));

    // highlight
    myLine(cx - thrW(32), ty + 10, cx - thrW(32), bot - 5, RGB(255, 255, 255));
}

// draws static nose cone. cx = centre x, ty = y of the start of the cone body.
void drawNoseCone(int cx, int ty)
{
    const int W = 120; // half-width at the base (board is 240 wide)

    // base rim (drawn first so the cone covers its top half)
    myEllipse(cx - W, ty + 88, cx + W, ty + 118, RGB(60, 60, 80), RGB(30, 30, 40));

    // cone body: 1 row per step, getting wider toward the bottom
    for (int i = 0; i < 100; i++)
    {
        int y = ty + i;
        int half = (int)(W * sqrt(i / 100.0)); // rounded nose profile
        if (half < 4) half = 4;

        int g = 110 + i; // lighter toward the bottom

        // red stripe band
        if (i >= 76 && i < 84)
        {
            myRect(cx - half, y, cx + half, y + 2, RGB(200, 20, 20), RGB(200, 20, 20));
            continue;
        }

        // dark base colour (right side shadow)
        myRect(cx - half, y, cx + half, y + 2,
            RGB(g - 60, g - 60, g - 35), RGB(g - 60, g - 60, g - 35));

        // mid tone (covers most of the width)
        myRect(cx - half, y, cx + half * 4 / 10, y + 2,
            RGB(g - 20, g - 20, g + 5), RGB(g - 20, g - 20, g + 5));

        // bright highlight strip on the left
        if (half > 12)
        {
            myRect(cx - half * 7 / 10, y, cx - half * 3 / 10, y + 2,
                RGB(g + 20, g + 20, 255), RGB(g + 20, g + 20, 255));
        }
    }

    // tip
    myEllipse(cx - 8, ty - 4, cx + 8, ty + 8, RGB(40, 40, 60), RGB(20, 20, 30));

    // glowing blue window
    myEllipse(cx - 36, ty + 25, cx + 36, ty + 65, RGB(0, 60, 160), RGB(20, 20, 30));
    myEllipse(cx - 29, ty + 30, cx + 29, ty + 60, RGB(0, 120, 255), RGB(0, 60, 160));
    myEllipse(cx - 22, ty + 34, cx + 6, ty + 50, RGB(150, 220, 255), RGB(150, 220, 255));

    // panel lines
    myLine(cx, ty + 10, cx, ty + 75, RGB(40, 40, 60));
    myLine(cx - 48, ty + 15, cx - 72, ty + 75, RGB(40, 40, 60));
    myLine(cx + 48, ty + 15, cx + 72, ty + 75, RGB(40, 40, 60));

    // outline highlight on the left edge
    myLine(cx - 115, ty + 95, cx - 60, ty + 25, RGB(255, 255, 255));
}

// ax = x where the fin attaches to the ship, ty = top y,
// dir = -1 for the left fin, +1 for the right fin
void drawFin(int ax, int ty, int dir)
{
    for (int i = 0; i < FIN_H; i++)
    {
        int y = ty + i;
        int w;
        if (i < CURVE)
            w = WING_W - (CURVE - i) * (CURVE - i) * WING_W / (CURVE * CURVE);  // rounded top
        else
            w = WING_W; // straight side

        int xl, xr;
        if (dir < 0) { xl = ax - w; xr = ax; }
        else { xl = ax;     xr = ax + w; }
        int g = 110 + i / 3;

        // red stripe near the bottom
        if (i >= FIN_H - 6)
        {
            myRect(xl, y, xr, y + 2, RGB(200, 20, 20), RGB(200, 20, 20));
            continue;
        }

        // dark base
        myRect(xl, y, xr, y + 2, RGB(g - 60, g - 60, g - 35), RGB(g - 60, g - 60, g - 35));

        // mid tone
        myRect(xl, y, xr - w * 3 / 10, y + 2, RGB(g - 20, g - 20, g + 5), RGB(g - 20, g - 20, g + 5));

        // highlight strip
        if (w > 12)
            myRect(xl + w * 5 / 100, y, xl + w * 20 / 100, y + 2,
                RGB(g + 20, g + 20, g + 40), RGB(g + 20, g + 20, g + 40));
    }

    // mounting rail
    myRect(ax - 3, ty, ax + 3, ty + FIN_H + 4, RGB(90, 90, 110), RGB(30, 30, 40));

    // glowing blue strip
    int sx = (dir < 0) ? ax - 9 : ax + 3;
    myRect(sx, ty + 20, sx + 6, ty + FIN_H - 10, RGB(0, 120, 255), RGB(0, 60, 160));
    myRect(sx + 2, ty + 25, sx + 4, ty + FIN_H - 15, RGB(150, 220, 255), RGB(150, 220, 255));

    // flat bottom edge
    if (dir < 0) myRect(ax - WING_W, ty + FIN_H, ax + 3, ty + FIN_H + 4, RGB(90, 90, 110), RGB(30, 30, 40));
    else         myRect(ax - 3, ty + FIN_H, ax + WING_W, ty + FIN_H + 4, RGB(90, 90, 110), RGB(30, 30, 40));

    // shine line down the straight outer edge
    COLORREF shine = (dir < 0) ? RGB(255, 255, 255) : RGB(120, 120, 150);
    myLine(ax + dir * WING_W, ty + CURVE, ax + dir * WING_W, ty + FIN_H - 4, shine);
}

// clears the flame area, then draws a flame of random length
void drawFlame(int cx, int ty)
{
    int fy = ty + THR_H + 26; // flame starts just under the nozzle
    int f = rand() % 25; // flicker amount

    // erase the old flame
    myRect(cx - thrW(55), fy, cx + thrW(55), fy + 140, RGB(5, 5, 25), RGB(5, 5, 25));
    // create new flame
    myEllipse(cx - thrW(35), fy - 6, cx + thrW(35), fy + 95 + f, RGB(255, 60, 0), RGB(255, 60, 0));
    myEllipse(cx - thrW(26), fy - 6, cx + thrW(26), fy + 75 + f, RGB(255, 140, 0), RGB(255, 140, 0));
    myEllipse(cx - thrW(16), fy - 6, cx + thrW(16), fy + 55 + f, RGB(255, 230, 80), RGB(255, 230, 80));
    myEllipse(cx - thrW(8), fy - 6, cx + thrW(8), fy + 35 + f, RGB(255, 255, 255), RGB(255, 255, 255));
    // streaks
    myLine(cx - thrW(20), fy + 50, cx - thrW(24), fy + 90 + f, RGB(255, 120, 0));
    myLine(cx + thrW(20), fy + 50, cx + thrW(24), fy + 90 + f, RGB(255, 120, 0));
}

// called every frame from runGame, animates every effect once per 80 milliseconds so animations are 12.5 fps
void animateEffects()
{
    DWORD now = GetTickCount();
    if (now - lastEffect < 80) return;
    lastEffect = now;

    drawFlame(THR_L_X, THR_Y);
    drawFlame(THR_R_X, THR_Y);
    twinkleStar();
    twinkleStar();
}

// prototype, will draw the borders on screen during asteroid alert
void drawAlertBorder(bool on);

// wipes the window and draws everything that never changes
// (ship frame, stars, planet, labels...). Call at game start and every new level.
void drawStaticScreen()
{
    clearWindow();
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            shown[r][c] = -1; // force renderBoard to repaint everything
    hudDirty = true;

    // background
    myRect(0, 0, 1920, 1080, RGB(5, 5, 25), RGB(5, 5, 25));

    makeStars();
    for (int i = 0; i < NUM_STARS; i++) drawStar(i, 100);
    drawThrusterBody(THR_L_X, THR_Y);
    drawThrusterBody(THR_R_X, THR_Y);

    drawNoseCone(BOARD_X + COLS * CELL / 2, BOARD_Y - 100);

    drawFin(BOARD_X - 3, FIN_TOP, -1); // left fin
    drawFin(BOARD_X + COLS * CELL + 3, FIN_TOP, +1); // right fin

    drawLevelTitle();
    drawAlertBorder(false);

}

// ---------------------------------------------------------------------
//  LEVEL TRANSITION SCREEN
// ---------------------------------------------------------------------

// filled circle (centre + radius instead of a bounding box)
void disc(int cx, int cy, int r, COLORREF col)
{
    myEllipse(cx - r, cy - r, cx + r, cy + r, col, col);
}

// a ball made of 3 circles: dark body, lighter middle, small bright spot
void drawBall(int cx, int cy, int r, COLORREF dark, COLORREF mid, COLORREF light)
{
    disc(cx, cy, r, dark);
    disc(cx - r / 8, cy - r / 8, r * 3 / 4, mid);
    disc(cx - r / 4, cy - r / 4, r * 2 / 5, light);
}

// planet 1: simple icy-blue ball
void drawPlanet1(int cx, int cy, int r)
{
    drawBall(cx, cy, r, RGB(20, 60, 150), RGB(70, 130, 220), RGB(170, 220, 255));
}

// planet 2: purple, glowing, with an orange ring and a glowing "eye"
void drawPlanet2(int cx, int cy, int r)
{
    COLORREF orange = RGB(255, 190, 80);
    int rx = r * 3 / 2; // ring half-width
    int ry = r / 3; // ring half-height 

    disc(cx, cy, r + 20, RGB(30, 8, 55)); // purple glow

    // ring behind the planet: only the two ends stick out past the ball
    myEllipse(cx - rx, cy - ry, cx + rx, cy + ry, orange, RGB(200, 110, 40));

    drawBall(cx, cy, r, RGB(40, 0, 80), RGB(110, 30, 170), RGB(200, 100, 255));

    // ring in front of the planet
    for (int t = 0; t < 3; t++)
    {
        myLine(cx - rx, cy + t, cx - rx / 2, cy + ry * 87 / 100 + t, orange);
        myLine(cx - rx / 2, cy + ry * 87 / 100 + t, cx, cy + ry + t, orange);
        myLine(cx, cy + ry + t, cx + rx / 2, cy + ry * 87 / 100 + t, orange);
        myLine(cx + rx / 2, cy + ry * 87 / 100 + t, cx + rx, cy + t, orange);
    }

    disc(cx + r / 3, cy - r / 4, r / 6, orange); // glowing eye
    disc(cx + r / 3, cy - r / 4, r / 12, RGB(60, 0, 90));
}

// planet 3: big, dark red, lava cracks, spikes
void drawPlanet3(int cx, int cy, int r)
{
    disc(cx, cy, r + 14, RGB(70, 5, 5)); // red glow

    // 8 spikes, one for every direction 
    for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++)
            if (dx != 0 || dy != 0)
            {
                int len = (dx != 0 && dy != 0) ? 90 : 125; // % of the radius (diagonals need less)
                int tx = cx + dx * r * len / 100;
                int ty = cy + dy * r * len / 100;
                myLine(cx + dx * r / 2, cy + dy * r / 2, tx, ty, RGB(200, 20, 10));
                disc(tx, ty, 6, RGB(255, 60, 30));
            }

    drawBall(cx, cy, r, RGB(25, 0, 0), RGB(120, 15, 10), RGB(210, 50, 20));

    COLORREF lava = RGB(255, 150, 0); // lava cracks
    myLine(cx - r * 6 / 10, cy - r / 5, cx - r / 10, cy + r / 20, lava);
    myLine(cx - r / 10, cy + r / 20, cx + r * 4 / 10, cy + r / 4, lava);
    myLine(cx - r / 10, cy + r / 20, cx - r / 5, cy + r / 2, lava);
    disc(cx + r / 3, cy - r / 3, r / 7, RGB(50, 5, 5)); // craters
    disc(cx - r / 2, cy + r / 3, r / 9, RGB(50, 5, 5));
}

// draws dot k on the trail from planet seg to planet seg+1
// (starts 27% of the way along and moves 6% per dot, so dots never land on a planet)
void trailDot(int seg, int k, int size, COLORREF col)
{
    int pct = 27 + k * 6;
    int x = PL_X[seg] + (PL_X[seg + 1] - PL_X[seg]) * pct / 100;
    int y = PL_Y[seg] + (PL_Y[seg + 1] - PL_Y[seg]) * pct / 100;
    disc(x, y, size, col);
}

// shows the 3 planets, the trail and where we are.
void showTransitionScreen(int lvl)
{
    char buf[20];
    COLORREF navy = RGB(5, 5, 25);
    COLORREF gold = RGB(255, 220, 80);

    clearWindow();
    myRect(0, 0, 1920, 1080, navy, navy);
    for (int i = 0; i < 120; i++) // stars
        disc(rand() % SCREEN_W, rand() % (SCREEN_H - TITLE_BOTTOM) + TITLE_BOTTOM, 1, starColors[lvl]);

    // trail
    // gold = already travelled, grey-blue = still ahead
    for (int seg = 0; seg < NUM_LEVELS - 1; seg++)
        for (int k = 0; k < TRAIL_DOTS; k++)
            trailDot(seg, k, 3, (seg < lvl - 1) ? gold : RGB(90, 110, 160));

    // yellow ring
    // a yellow disc with a navy disc on top of it, then the planet goes on top of both
    disc(PL_X[lvl], PL_Y[lvl], PL_HL[lvl], gold);
    disc(PL_X[lvl], PL_Y[lvl], PL_HL[lvl] - 5, navy);

    drawPlanet1(PL_X[0], PL_Y[0], PL_R[0]);
    drawPlanet2(PL_X[1], PL_Y[1], PL_R[1]);
    drawPlanet3(PL_X[2], PL_Y[2], PL_R[2]);

    for (int p = 0; p < NUM_LEVELS; p++) // labels (yellow = current planet)
    {
        COLORREF col = (p == lvl) ? RGB(255, 235, 0) : RGB(130, 150, 200);
        sprintf(buf, "PLANET %d", p + 1);
        drawLabel(PL_X[p] - 25, PL_Y[p] + PL_HL[p] + 10, buf, col);
        drawLabel(PL_X[p] - 25, PL_Y[p] + PL_HL[p] + 30, planetNames[p], col);
    }

    drawLevelTitle();
    drawAlertBorder(false);

    Sleep(250); // short delay before ship starts travelling along trail 

    // the ship flies along the trail from the previous planet 
    int seg = (lvl > 0) ? lvl - 1 : 0;
    int last = (lvl > 0) ? TRAIL_DOTS - 1 : 0;
    for (int k = 0; k <= last; k++)
    {
        if (k > 0)
        {
            trailDot(seg, k - 1, 9, navy); // wipe the ship's old spot
            trailDot(seg, k - 1, 3, gold); // that dot is now travelled
        }
        trailDot(seg, k, 7, RGB(255, 255, 255)); // the ship
        Beep(1200 + 100 * k, 120);
        //Sleep(120);
    }

    drawLabel(SCREEN_W / 2 - 45, SCREEN_H - 60, "Press any key", RGB(150, 170, 220));
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE)); // ignore keys still held from gameplay
    CheckKeyPressed(3000); // wait up to 3 s, or until a key
}

// red border around the whole window (on = red, off = background colour)
void drawAlertBorder(bool on)
{
    COLORREF col = on ? RGB(255, 0, 0) : RGB(5, 5, 25);
    const int T = 10;
    myRect(0, 0, SCREEN_W, T, col, col); // top
    myRect(0, SCREEN_H - T, SCREEN_W, SCREEN_H, col, col); // bottom
    myRect(0, 0, T, SCREEN_H, col, col); // left
    myRect(SCREEN_W - T, 0, SCREEN_W, SCREEN_H, col, col); // right
}

// the text inside the alert panel
void drawAsteroidPanel(int secsLeft, bool on)
{
    char buf[20];
    COLORREF white = RGB(255, 255, 255);
    COLORREF red = RGB(255, 40, 40);
    COLORREF edge = on ? RGB(255, 0, 0) : RGB(120, 0, 0);

    // frame (lines only, so the text does not blink)
    int x2 = ALERT_X + ALERT_W, y2 = ALERT_Y + ALERT_H;
    myLine(ALERT_X, ALERT_Y, x2, ALERT_Y, edge);
    myLine(x2, ALERT_Y, x2, y2, edge);
    myLine(x2, y2, ALERT_X, y2, edge);
    myLine(ALERT_X, y2, ALERT_X, ALERT_Y, edge);

    drawLabel(ALERT_X + 12, ALERT_Y + 10, "ASTEROID INCOMING", red);
    sprintf(buf, "Clear %d lines", astNeed);
    drawLabel(ALERT_X + 12, ALERT_Y + 36, buf, white);
    sprintf(buf, "Cleared: %d/%d  ", astCleared, astNeed);
    drawLabel(ALERT_X + 12, ALERT_Y + 60, buf, white);

    // big countdown; blinks white in the last seconds
    COLORREF numCol = (secsLeft <= AST_WARN / 1000 && !on) ? white : red;
    sprintf(buf, "%d:%02d", secsLeft / 60, secsLeft % 60);
    myDrawTextWithFont(ALERT_X + 65, ALERT_Y + 88, 48, buf, numCol, RGB(0, 0, 0));
}

// draws text for successfully clearing an asteroid event
void drawAsteroidAvoided()
{
    drawAlertBorder(false);
    myRect(ALERT_X, ALERT_Y, ALERT_X + ALERT_W, ALERT_Y + ALERT_H, RGB(0, 160, 0), RGB(0, 0, 0));
    drawLabel(ALERT_X + 12, ALERT_Y + 60, "ASTEROID AVOIDED", RGB(0, 255, 0));
}
// black panel
void clearAsteroidPanel()
{
    myRect(ALERT_X - 2, ALERT_Y - 2, ALERT_X + ALERT_W + 2, ALERT_Y + ALERT_H + 2,
        RGB(5, 5, 25), RGB(5, 5, 25));
}

// full-screen explosion, uses dramatic flash effects
void explodeShip()
{
    int cx = BOARD_X + COLS * CELL / 2;
    for (int f = 0; f < 30; f++)
    {
        for (int k = 0; k < 5; k++)
        {
            int x = cx + rand() % 900 - 450;
            int y = 100 + rand() % 800;
            int s = 15 + rand() % (20 + f * 3); // fireballs get bigger over time
            int pick = rand() % 3;
            COLORREF col;
            if (pick == 0) col = RGB(255, 60, 0);
            else if (pick == 1) col = RGB(255, 160, 0);
            else col = RGB(255, 240, 120);
            myEllipse(x - s, y - s, x + s, y + s, col, col);
        }
        if (f % 10 == 9) // white flash at frames 9, 19, 29
        {
            myRect(0, 0, 1920, 1080, RGB(255, 255, 255), RGB(255, 255, 255));
            Sleep(70);
        }
        Sleep(40);
    }
    for (int i = 0; i < 8; i++) // red glow fading out
    {
        int v = 220 - i * 30;
        myRect(0, 0, 1920, 1080, RGB(v, v / 8, 0), RGB(v, v / 8, 0));
        Sleep(70);
    }
    myRect(0, 0, 1920, 1080, RGB(0, 0, 0), RGB(0, 0, 0));
}

// =====================================================================
//  GAME FLOW
// =====================================================================

// comedy :P
char roasts[6][48] = {
    "Houston, we have a skill issue.",
    "The asteroid didn't even try that hard.",
    "Even a black hole stacks better than you.",
    "Mission control is writing your resignation.",
    "That crash was visible from the ISS.",
    "Maybe try Pong?"
};

// load highscores (top 5) from scores.txt
void loadHighScores()
{
    ifstream in("scores.txt");
    for (int i = 0; i < 5; i++)
    {
        highScores[i] = 0;
        if (in) in >> highScores[i];
    }
}

// updates highscores if s is greater than any highscore
void addHighScore(int s)
{
    for (int i = 0; i < 5; i++)
        if (s > highScores[i])
        {
            for (int j = 4; j > i; j--) highScores[j] = highScores[j - 1];
            highScores[i] = s;
            break;
        }
}

// saves curent score to the scores.txt file
void saveHighScores()
{
    ofstream out("scores.txt");
    for (int i = 0; i < 5; i++) out << highScores[i] << endl;
}

// assigns line clear rewards, called by the engine every time lines are cleared
void addClearRewards(int n)
{
    score += lineScore[n] * (level + 1);
    travelled += lineDist[n];
    linesThisLevel += n;
    hudDirty = true;

    if (astState == 1) astCleared += n; // count lines toward the asteroid
}

// returns current gravity delay in ms, gets faster for every line cleared in current level
int fallDelay()
{
    int d = baseDelay[level] - 10 * linesThisLevel;
    if (d < 100) d = 100;
    return d;
}

// waits the minimum gap plus a random extra before the next asteroid
void scheduleAsteroid()
{
    astState = 0;
    astNextTime = GetTickCount() + AST_INTERVAL + rand() % AST_RANDOM;
}

// transition, set up and begin the next level
void startLevel(int lvl)
{
    level = lvl;
    travelled = 0;
    linesThisLevel = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = 0;

    showTransitionScreen(lvl);
    drawStaticScreen();
    scheduleAsteroid();
}

// starts next level if current is finished
void checkLevelProgress()
{
    if (travelled < levelGoal[level]) return;

    if (level == NUM_LEVELS - 1)
    {
        gameWon = true;
        gameOver = true;
    }
    else
    {
        startLevel(level + 1);
    }
}

// handles asteroid event
void updateBossEvents()
{
    if (level != NUM_LEVELS - 1) return; // asteroids only on the last level
    DWORD now = GetTickCount();

    // waiting -> start a new asteroid
    if (astState == 0 && now >= astNextTime)
    {
        int tier = rand() % 3;
        astNeed = AST_LINES[tier];
        astDeadline = now + AST_TIME[tier];
        astCleared = 0;
        astState = 1;
        astFlashOn = false;
        astShownSecs = -1;
        astShownCleared = -1;
        myRect(ALERT_X, ALERT_Y, ALERT_X + ALERT_W, ALERT_Y + ALERT_H,
            RGB(120, 0, 0), RGB(0, 0, 0)); // the panel's black box
    }

    if (astState == 1)
    {
        if (astCleared >= astNeed) // event survived
        {
            astState = 2;
            astMsgEnd = now + 2000;
            drawAsteroidAvoided();
        }
        else if (now >= astDeadline) // failed, hit my asteroid
        {
            explodeShip();
            gameOver = true;
        }
        else
        {
            int left = (int)(astDeadline - now); // ms remaining
            int secs = (left + 999) / 1000;
            int period = (left <= AST_WARN) ? 120 : 400; // flash faster in the last seconds
            bool on = (now / period) % 2 == 0;
            bool changed = false;

            if (on != astFlashOn)
            {
                drawAlertBorder(on);
                astFlashOn = on;
                changed = true;
            }
            if (secs != astShownSecs || astCleared != astShownCleared) changed = true;

            if (changed)
            {
                astShownSecs = secs;
                astShownCleared = astCleared;
                drawAsteroidPanel(secs, on);
            }
        }
    }
    else if (astState == 2 && now >= astMsgEnd) // message done, go back to waiting for next event
    {
        clearAsteroidPanel();
        scheduleAsteroid();
    }
}

// determines what action to perform using ascii value of currently pressed key
void handleInput(int key)
{
    if (key == LEFTKEY) tryMove(-1, 0);
    else if (key == RIGHTKEY) tryMove(1, 0);
    else if (key == DOWNKEY) { if (tryMove(0, 1)) { score++; hudDirty = true; } }
    else if (key == 'X') tryRotate(1);
    else if (key == 'Z') tryRotate(-1);
    else if (key == ' ') hardDrop();
    else if (key == 'C') holdPiece();
}

// initializes the main game state
void initGame()
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = 0;
    score = 0;
    gameOver = false;
    gameWon = false;
    holdType = -1;
    holdUsed = false;
    healRow = 0;
    lastEffect = 0;
    bagIdx = 7; // forces a shuffle on first draw
    spawnPiece(nextFromBag());
    nextType = nextFromBag();
    startLevel(2);
}

// actual game loop, handles every frame of the actual gameplay
void runGame()
{
    DWORD lastFall = GetTickCount();

    while (!gameOver)
    {
        int key = CheckKeyPressed(10); // waits up to 10ms, doubles as frame delay
        if (key == ESCKEY) break;
        handleInput(key);

        DWORD now = GetTickCount();
        if (now - lastFall >= (DWORD)fallDelay())
        {
            stepDown();
            lastFall = now;
        }

        updateBossEvents();
        if (gameOver) break; // to prevent drawing flames and pieces over the black screen after the explosion
        checkLevelProgress();

        animateEffects();
        renderBoard();
        if (hudDirty) { drawHUD(); hudDirty = false; }
    }
}

// =====================================================================
//  MENU SCREENS: title, game over, win
// =====================================================================
const int ENTERKEY = 13; // ascii value

// controls listed under the title menu
const char helpLines[6][20] = { "LEFT/RIGHT : move", "DOWN : soft drop", "X / Z : rotate", "SPACE : hard drop", "C : hold piece", "ESC : quit to title" };

// block font for the big headings: 5x5 glyphs, 
const char bigLetters[17] = "SPACERITGMOVYUD!";
const char bigGlyph[16][5][6] = {
    { " ####", "#    ", " ### ", "    #", "#### " },   // S
    { "#### ", "#   #", "#### ", "#    ", "#    " },   // P
    { " ### ", "#   #", "#####", "#   #", "#   #" },   // A
    { " ####", "#    ", "#    ", "#    ", " ####" },   // C
    { "#####", "#    ", "#### ", "#    ", "#####" },   // E
    { "#### ", "#   #", "#### ", "#  # ", "#   #" },   // R
    { "#####", "  #  ", "  #  ", "  #  ", "#####" },   // I
    { "#####", "  #  ", "  #  ", "  #  ", "  #  " },   // T
    { " ####", "#    ", "# ###", "#   #", " ### " },   // G
    { "#   #", "## ##", "# # #", "#   #", "#   #" },   // M
    { " ### ", "#   #", "#   #", "#   #", " ### " },   // O
    { "#   #", "#   #", "#   #", " # # ", "  #  " },   // V
    { "#   #", " # # ", "  #  ", "  #  ", "  #  " },   // Y
    { "#   #", "#   #", "#   #", "#   #", " ### " },   // U
    { "#### ", "#   #", "#   #", "#   #", "#### " },   // D
    { "  #  ", "  #  ", "  #  ", "     ", "  #  " }    // !
};

// returns number of characters in a string
int textLen(const char* s)
{
    int n = 0;
    while (s[n]) n++;
    return n;
}

// draws label centred on the screen 
void drawCentered(int y, const char* text, COLORREF col)
{
    drawLabel(SCREEN_W / 2 - textLen(text) * 7 / 2, y, text, col);
}

// draws centred text split into lines.
// lines are broken at spaces.
void drawWrapped(int y, const char text[], COLORREF col)
{
    int len = textLen(text);
    int start = 0;
    int lines = 0;

    while (start < len)
    {
        int end = start + 19;
        if (end >= len) end = len;
        else
        {
            while (end > start && text[end] != ' ') end--; // walk back to a space
            if (end == start) end = start + 19; // one huge word: just cut it
        }

        char buf[20];
        int n = 0;
        for (int i = start; i < end; i++) { buf[n] = text[i]; n++; }
        buf[n] = 0;
        drawCentered(y + lines * 22, buf, col);
        lines++;

        start = end;
        while (start < len && text[start] == ' ') start++; // skip the space we broke at
    }
}

// big heading made of small squares (like Tetris blocks). size is pixels per square.
// rainbow = true means every letter gets a different piece colour instead of `base`.
void drawBigText(const char* text, int y, int size, COLORREF base, bool rainbow)
{
    int n = textLen(text);
    int x0 = (SCREEN_W - (n * 6 * size - size)) / 2; // 5 squares per letter + 1 square gap

    for (int i = 0; i < n; i++)
    {
        int g = -1;
        for (int k = 0; k < 16; k++)
            if (bigLetters[k] == text[i]) g = k;
        if (g < 0) continue;

        COLORREF col = base;
        if (rainbow) col = pieceColors[1 + i % 7];

        for (int r = 0; r < 5; r++)
        {
            int pct = 100 - r * 10; // top rows bright, bottom rows darker
            COLORREF shade = RGB(GetRValue(col) * pct / 100, GetGValue(col) * pct / 100,
                GetBValue(col) * pct / 100);
            for (int c = 0; c < 5; c++)
                if (bigGlyph[g][r][c] == '#')
                    myRect(x0 + i * 6 * size + c * size, y + r * size,
                        x0 + i * 6 * size + (c + 1) * size, y + (r + 1) * size,
                        RGB(5, 5, 25), shade);
        }
    }
}

// space background for the menu screens
void drawMenuBackground()
{
    clearWindow();
    myRect(0, 0, 1920, 1080, RGB(5, 5, 25), RGB(5, 5, 25));
    makeStars();
    for (int i = 0; i < NUM_STARS; i++) drawStar(i, 100);
    drawPlanet1(150, 560, PL_R[0]);
    drawPlanet2(975, 380, PL_R[1]);
    drawPlanet3(900, 790, PL_R[2]);
}

// draws a 280 x 40 px button. Golden when selected.
void drawButton(int y, const char* text, bool on)
{
    COLORREF edge = on ? RGB(255, 220, 80) : RGB(70, 90, 140);
    COLORREF txt = on ? RGB(255, 235, 0) : RGB(130, 150, 200);

    myRect(420, y, 700, y + 40, edge, RGB(0, 0, 0));
    drawCentered(y + 12, text, txt);
    if (on)
    {
        drawLabel(435, y + 12, ">", txt);
        drawLabel(678, y + 12, "<", txt);
    }
}

// draws two buttons, one above the other. UP/DOWN (or W/S) switches, ENTER picks.
// returns 0 for the first button, 1 for the second.
int runMenu(const char* first, const char* second, int y)
{
    int sel = 0;
    bool chosen = false;

    drawButton(y, first, true);
    drawButton(y + 56, second, false);
    Sleep(300); // ignore keys still mashed from the game
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));

    while (!chosen)
    {
        int key = CheckKeyPressed(10);
        if (key == UPKEY || key == DOWNKEY || key == 'W' || key == 'S')
        {
            sel = 1 - sel;
            drawButton(y, first, sel == 0);
            drawButton(y + 56, second, sel == 1);
        }
        else if (key == ENTERKEY)
        {
            chosen = true;
            Beep(1800, 80);
        }
    }
    return sel;
}

// draws menu navigation hints
void drawMenuHints(int y)
{
    drawCentered(y, "UP / DOWN : choose", RGB(90, 110, 160));
    drawCentered(y + 20, "ENTER : select", RGB(90, 110, 160));
}

// handles drawing the title screen and its text
void drawTitleScreen()
{
    char buf[40];
    level = 0; // icy-blue stars, like planet 1
    drawMenuBackground();

    drawBigText("SPACETRIS", 150, 16, RGB(255, 255, 255), true);
    drawCentered(255, "Stack. Clear. Fly!", RGB(255, 235, 0));
    sprintf(buf, "Best: %d", highScores[0]);
    drawCentered(320, buf, RGB(130, 150, 200));

    drawMenuHints(500);
    for (int i = 0; i < 6; i++) drawCentered(580 + i * 20, helpLines[i], RGB(130, 150, 200));
}

// game over OR win screen (depends on gameWon). Saves the score.
// returns 0 = play again, 1 = main menu
int showResultScreen()
{
    char buf[40];
    COLORREF edge = gameWon ? RGB(255, 220, 80) : RGB(255, 40, 40);
    int reached = level; // planet we got to (before level is changed below)
    bool newBest = (score > highScores[0]);

    Sleep(600); // let the player see how the run ended
    addHighScore(score);
    saveHighScores();

    if (gameWon) level = 0; // icy stars for the happy ending
    drawMenuBackground(); // (game over keeps the colour of the level you died on)

    if (gameWon)
        drawBigText("YOU MADE IT!", 150, 13, edge, false);
    else
        drawBigText("GAME OVER", 150, 16, edge, false);

    // black panel with a coloured border, like the asteroid alert panel
    myRect(360, 280, 760, 570, edge, RGB(0, 0, 0));
    if (gameWon) drawWrapped(300, "Mission complete! The crew is safe.", RGB(0, 255, 0));
    else         drawWrapped(300, roasts[rand() % 6], RGB(255, 130, 60));
    myLine(380, 380, 740, 380, edge);

    drawCentered(395, "FINAL SCORE", RGB(130, 150, 200));
    sprintf(buf, "%d", score);
    myDrawTextWithFont(SCREEN_W / 2 - textLen(buf) * 23 / 2, 418, 48, buf, edge, RGB(0, 0, 0));

    sprintf(buf, "Best: %d", highScores[0]);
    drawCentered(485, buf, RGB(255, 255, 255));
    sprintf(buf, "Planet: %d/%d", reached + 1, NUM_LEVELS);
    drawCentered(510, buf, RGB(255, 255, 255));
    if (newBest) drawCentered(538, "NEW HIGH SCORE!", RGB(255, 220, 80));

    drawMenuHints(715);
    return runMenu("PLAY AGAIN", "MAIN MENU", 600);
}

// main function of the spacetris program
// returns.... 0
int main()
{
    srand((unsigned)time(0));
    setupWindow(); // tune to your screen
    loadHighScores();

    bool quit = false;
    while (!quit)
    {
        drawTitleScreen();
        if (runMenu("START GAME", "QUIT", 380) == 1)
        {
            quit = true;
            clearWindow();
        }
        else
        {
            bool playAgain = true;
            while (playAgain)
            {
                initGame();
                runGame();
                if (!gameOver || showResultScreen() == 1) playAgain = false;
            }
        }
    }
    return 0;
}



