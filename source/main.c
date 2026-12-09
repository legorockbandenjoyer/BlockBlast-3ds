
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BOARD 8
#define CELL 22
#define BOARD_X 72
#define BOARD_Y 12
#define PIECE_Y 202
#define PIECE_COUNT 3

typedef struct {
    int count;
    int xy[5][2];
} Shape;

static const Shape shapes[] = {
    {1, {{0,0}}},
    {2, {{0,0},{1,0}}},
    {2, {{0,0},{0,1}}},
    {3, {{0,0},{1,0},{2,0}}},
    {3, {{0,0},{0,1},{0,2}}},
    {3, {{0,0},{1,0},{0,1}}},
    {3, {{0,0},{1,0},{1,1}}},
    {4, {{0,0},{1,0},{0,1},{1,1}}},
    {4, {{0,0},{1,0},{2,0},{3,0}}},
    {4, {{0,0},{0,1},{0,2},{0,3}}},
    {4, {{0,0},{1,0},{2,0},{1,1}}},
    {5, {{0,0},{1,0},{2,0},{0,1},{1,1}}}
};

#define SHAPE_COUNT (sizeof(shapes) / sizeof(shapes[0]))

static unsigned char board[BOARD][BOARD];
static int pieces[PIECE_COUNT];
static bool used[PIECE_COUNT];
static int selected = -1;
static int score = 0;
static bool gameOver = false;

static C2D_TextBuf textBuf;

static const u32 colors[] = {
    C2D_Color32(75,190,245,255),
    C2D_Color32(245,160,65,255),
    C2D_Color32(160,115,245,255)
};

static void drawRect(float x, float y,
                     float w, float h, u32 color) {
    C2D_DrawRectSolid(x, y, 0.0f, w, h, color);
}

static void drawText(const char *str, float x, float y,
                     float scale, u32 color) {
    C2D_Text text;
    C2D_TextParse(&text, textBuf, str);
    C2D_TextOptimize(&text);
    C2D_DrawText(&text, 0, x, y, 0.0f,
                 scale, scale, color);
}

static void newPieces(void) {
    for (int i = 0; i < PIECE_COUNT; i++) {
        pieces[i] = rand() % SHAPE_COUNT;
        used[i] = false;
    }

    selected = -1;
}

static bool canPlace(int shape, int x, int y) {
    const Shape *s = &shapes[shape];

    for (int i = 0; i < s->count; i++) {
        int bx = x + s->xy[i][0];
        int by = y + s->xy[i][1];

        if (bx < 0 || bx >= BOARD ||
            by < 0 || by >= BOARD ||
            board[by][bx]) {
            return false;
        }
    }

    return true;
}

static bool hasMoves(void) {
    for (int p = 0; p < PIECE_COUNT; p++) {
        if (used[p]) continue;

        for (int y = 0; y < BOARD; y++) {
            for (int x = 0; x < BOARD; x++) {
                if (canPlace(pieces[p], x, y))
                    return true;
            }
        }
    }

    return false;
}

static void clearLines(void) {
    bool rows[BOARD] = {false};
    bool cols[BOARD] = {false};
    int cleared = 0;

    for (int y = 0; y < BOARD; y++) {
        int count = 0;

        for (int x = 0; x < BOARD; x++)
            count += board[y][x] != 0;

        rows[y] = (count == BOARD);
    }

    for (int x = 0; x < BOARD; x++) {
        int count = 0;

        for (int y = 0; y < BOARD; y++)
            count += board[y][x] != 0;

        cols[x] = (count == BOARD);
    }

    for (int y = 0; y < BOARD; y++) {
        if (!rows[y]) continue;

        for (int x = 0; x < BOARD; x++)
            board[y][x] = 0;

        cleared++;
    }

    for (int x = 0; x < BOARD; x++) {
        if (!cols[x]) continue;

        for (int y = 0; y < BOARD; y++)
            board[y][x] = 0;

        cleared++;
    }

    score += cleared * 80;
}

static void placePiece(int slot, int x, int y) {
    if (slot < 0 || slot >= PIECE_COUNT || used[slot])
        return;

    if (!canPlace(pieces[slot], x, y))
        return;

    const Shape *s = &shapes[pieces[slot]];

    for (int i = 0; i < s->count; i++) {
        int bx = x + s->xy[i][0];
        int by = y + s->xy[i][1];

        board[by][bx] = 1;
    }

    score += s->count;
    clearLines();

    used[slot] = true;
    selected = -1;

    bool allUsed = true;

    for (int i = 0; i < PIECE_COUNT; i++) {
        if (!used[i])
            allUsed = false;
    }

    if (allUsed)
        newPieces();

    if (!hasMoves())
        gameOver = true;
}

static void drawBottom(void) {
    drawRect(0, 0, 320, 240,
             C2D_Color32(22,25,38,255));

    for (int y = 0; y < BOARD; y++) {
        for (int x = 0; x < BOARD; x++) {
            float px = BOARD_X + x * CELL;
            float py = BOARD_Y + y * CELL;

            u32 color = board[y][x]
                ? C2D_Color32(75,190,245,255)
                : C2D_Color32(49,55,73,255);

            drawRect(px, py, CELL - 2, CELL - 2, color);
        }
    }

    char scoreLine[48];

    snprintf(scoreLine, sizeof(scoreLine),
             "SCORE: %d", score);

    drawText(scoreLine, 8, 190, 0.55f,
             C2D_Color32(255,255,255,255));

    drawText("Tap a piece, then tap the board",
             8, 215, 0.42f,
             C2D_Color32(205,210,225,255));

    for (int p = 0; p < PIECE_COUNT; p++) {
        float ox = 22 + p * 105;

        u32 panel = used[p]
            ? C2D_Color32(35,38,48,255)
            : (selected == p
                ? C2D_Color32(95,105,145,255)
                : C2D_Color32(65,72,95,255));

        drawRect(ox - 5, PIECE_Y - 5, 88, 32, panel);

        if (!used[p]) {
            const Shape *s = &shapes[pieces[p]];

            for (int i = 0; i < s->count; i++) {
                drawRect(
                    ox + s->xy[i][0] * 13,
                    PIECE_Y + s->xy[i][1] * 13,
                    11, 11, colors[p]
                );
            }
        }
    }

    if (gameOver) {
        drawRect(35, 85, 250, 65,
                 C2D_Color32(10,12,20,235));

        drawText("NO MORE MOVES", 75, 95, 0.65f,
                 C2D_Color32(255,220,120,255));

        drawText("Press START to restart",
                 65, 120, 0.5f,
                 C2D_Color32(255,255,255,255));
    }
}

static void drawTop(void) {
    drawRect(0, 0, 400, 240,
             C2D_Color32(22,25,38,255));

    drawText("BLOCK PUZZLE", 115, 42, 1.0f,
             C2D_Color32(255,255,255,255));

    char scoreLine[48];

    snprintf(scoreLine, sizeof(scoreLine),
             "SCORE: %d", score);

    drawText(scoreLine, 145, 100, 0.8f,
             C2D_Color32(100,210,255,255));

    drawText("Complete rows and columns",
             80, 155, 0.55f,
             C2D_Color32(220,225,240,255));

    drawText("Use the lower screen to play",
             75, 180, 0.55f,
             C2D_Color32(220,225,240,255));
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    srand((unsigned int)time(NULL));

    gfxInitDefault();

    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget *top =
        C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);

    C3D_RenderTarget *bottom =
        C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    textBuf = C2D_TextBufNew(4096);

    newPieces();

    while (aptMainLoop()) {
        hidScanInput();

        u32 down = hidKeysDown();

        if (down & KEY_START) {
            memset(board, 0, sizeof(board));
            score = 0;
            gameOver = false;
            newPieces();
        }

        if (!gameOver && (down & KEY_TOUCH)) {
            touchPosition touch;
            hidTouchRead(&touch);

            int tx = touch.px;
            int ty = touch.py;

            if (ty >= PIECE_Y - 8 && ty < 239) {
                int slot = tx / 106;

                if (slot >= 0 &&
                    slot < PIECE_COUNT &&
                    !used[slot]) {
                    selected = slot;
                }
            }
            else if (selected >= 0 &&
                     tx >= BOARD_X &&
                     tx < BOARD_X + BOARD * CELL &&
                     ty >= BOARD_Y &&
                     ty < BOARD_Y + BOARD * CELL) {

                int x = (tx - BOARD_X) / CELL;
                int y = (ty - BOARD_Y) / CELL;

                placePiece(selected, x, y);
            }
        }

        C2D_TextBufClear(textBuf);

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top,
            C2D_Color32(22,25,38,255));

        C2D_SceneBegin(top);
        drawTop();

        C2D_TargetClear(bottom,
            C2D_Color32(22,25,38,255));

        C2D_SceneBegin(bottom);
        drawBottom();

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(textBuf);

    C2D_Fini();
    C3D_Fini();
    gfxExit();

    return 0;
}
