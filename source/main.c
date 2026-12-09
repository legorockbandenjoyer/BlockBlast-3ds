
#include <3ds.h>
#include <citro2d.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#define N 8
#define CELL 24
#define BX 64
#define BY 8

typedef struct {
    int count;
    int cells[5][2];
    u32 color;
} Piece;

static unsigned char board[N][N];
static Piece pieces[3];
static int selected = 0;
static int score = 0;
static int gameOver = 0;

static const int shapes[][5][2] = {
    {{0,0}},
    {{0,0},{1,0}},
    {{0,0},{0,1}},
    {{0,0},{1,0},{2,0}},
    {{0,0},{0,1},{0,2}},
    {{0,0},{1,0},{0,1},{1,1}},
    {{0,0},{1,0},{2,0},{0,1}},
    {{0,0},{0,1},{0,2},{1,2}},
    {{0,0},{1,0},{2,0},{1,1}},
    {{1,0},{0,1},{1,1},{2,1}},
    {{0,0},{1,0},{1,1},{2,1}},
    {{0,0},{1,0},{2,0},{2,1}}
};

static const int shapeCount[] =
    {1,2,2,3,3,4,4,4,4,4,4,4};

static const u32 colors[] = {
    0xFF6D4DEB,
    0xFF45B8F0,
    0xFF55C987,
    0xFFFFC34D,
    0xFFFF7B72,
    0xFFB77BEB,
    0xFF4DD0C8
};

static void newPiece(Piece *p) {
    int s = rand() % 12;

    p->count = shapeCount[s];
    p->color = colors[rand() % 7];

    for (int i = 0; i < p->count; i++) {
        p->cells[i][0] = shapes[s][i][0];
        p->cells[i][1] = shapes[s][i][1];
    }
}

static void resetGame(void) {
    memset(board, 0, sizeof(board));

    score = 0;
    selected = 0;
    gameOver = 0;

    for (int i = 0; i < 3; i++)
        newPiece(&pieces[i]);
}

static int canPlace(Piece *p, int x, int y) {
    for (int i = 0; i < p->count; i++) {
        int xx = x + p->cells[i][0];
        int yy = y + p->cells[i][1];

        if (xx < 0 || yy < 0 || xx >= N || yy >= N)
            return 0;

        if (board[yy][xx])
            return 0;
    }

    return 1;
}

static void clearLines(void) {
    int rows[N] = {0};
    int cols[N] = {0};
    int cleared = 0;

    for (int y = 0; y < N; y++) {
        rows[y] = 1;

        for (int x = 0; x < N; x++)
            if (!board[y][x])
                rows[y] = 0;
    }

    for (int x = 0; x < N; x++) {
        cols[x] = 1;

        for (int y = 0; y < N; y++)
            if (!board[y][x])
                cols[x] = 0;
    }

    for (int y = 0; y < N; y++) {
        if (rows[y]) {
            cleared++;

            for (int x = 0; x < N; x++)
                board[y][x] = 0;
        }
    }

    for (int x = 0; x < N; x++) {
        if (cols[x]) {
            cleared++;

            for (int y = 0; y < N; y++)
                board[y][x] = 0;
        }
    }

    score += cleared * 10;
}

static int hasMoves(void) {
    for (int p = 0; p < 3; p++) {
        for (int y = 0; y < N; y++) {
            for (int x = 0; x < N; x++) {
                if (canPlace(&pieces[p], x, y))
                    return 1;
            }
        }
    }

    return 0;
}

static void placePiece(int x, int y) {
    Piece *p = &pieces[selected];

    if (!canPlace(p, x, y))
        return;

    for (int i = 0; i < p->count; i++) {
        int xx = x + p->cells[i][0];
        int yy = y + p->cells[i][1];

        board[yy][xx] = 1;
    }

    score += p->count;

    clearLines();
    newPiece(p);

    if (!hasMoves())
        gameOver = 1;
}

static void drawText(
    C2D_TextBuf buf,
    C2D_Text *text,
    float x,
    float y,
    float scale,
    u32 color,
    const char *str
) {
    C2D_TextParse(text, buf, str);
    C2D_TextOptimize(text);

    C2D_DrawText(
        text,
        C2D_WithColor,
        x, y, 0.5f,
        scale, scale,
        color
    );
}

static void drawTop(
    C2D_TextBuf buf,
    C2D_Text *text
) {
    C2D_TargetClear(
        C2D_ScreenTarget(GFX_TOP, GFX_LEFT),
        C2D_Color32(18,22,34,255)
    );

    C2D_SceneBegin(
        C2D_ScreenTarget(GFX_TOP, GFX_LEFT)
    );

    drawText(
        buf,text,25,28,1.0f,
        C2D_Color32(255,255,255,255),
        "BLOCK BLAST"
    );

    char scoreText[64];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "SCORE: %d",
        score
    );

    drawText(
        buf,text,25,90,0.9f,
        C2D_Color32(255,210,100,255),
        scoreText
    );

    drawText(
        buf,text,25,150,0.55f,
        C2D_Color32(190,205,225,255),
        "Select a piece and tap the grid."
    );

    drawText(
        buf,text,25,175,0.55f,
        C2D_Color32(190,205,225,255),
        "Complete rows and columns."
    );

    if (gameOver) {
        drawText(
            buf,text,25,225,0.8f,
            C2D_Color32(255,100,100,255),
            "GAME OVER - PRESS START"
        );
    }
}

static void drawBottom(void) {
    C2D_TargetClear(
        C2D_ScreenTarget(GFX_BOTTOM,GFX_LEFT),
        C2D_Color32(12,16,27,255)
    );

    C2D_SceneBegin(
        C2D_ScreenTarget(GFX_BOTTOM,GFX_LEFT)
    );

    for (int y = 0; y < N; y++) {
        for (int x = 0; x < N; x++) {
            float px = BX + x * CELL;
            float py = BY + y * CELL;

            u32 color = board[y][x]
                ? C2D_Color32(75,185,230,255)
                : C2D_Color32(39,48,65,255);

            C2D_DrawRectSolid(
                0,
                px + 1,
                py + 1,
                0,
                CELL - 2,
                CELL - 2,
                3,
                color
            );
        }
    }

    for (int p = 0; p < 3; p++) {
        float ox = 27 + p * 105;
        float oy = 211;

        u32 border = p == selected
            ? C2D_Color32(255,220,120,255)
            : C2D_Color32(100,115,140,255);

        C2D_DrawRectSolid(
            0,
            ox - 7,
            oy - 7,
            0,
            88,
            27,
            4,
            border
        );

        for (int i = 0; i < pieces[p].count; i++) {
            float x = ox + pieces[p].cells[i][0] * 9;
            float y = oy + pieces[p].cells[i][1] * 9;

            C2D_DrawRectSolid(
                0,
                x,y,0,
                8,8,1,
                pieces[p].color
            );
        }
    }
}

int main(void) {
    srand((unsigned int)time(NULL));

    gfxInitDefault();

    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(4096);
    C2D_Prepare();

    C2D_TextBuf textBuf =
        C2D_TextBufNew(4096);

    C2D_Text text;

    resetGame();

    while (aptMainLoop()) {
        hidScanInput();

        u32 keys = hidKeysDown();

        if ((keys & KEY_START) && gameOver)
            resetGame();

        if (!gameOver && (keys & KEY_TOUCH)) {
            touchPosition touch;

            hidTouchRead(&touch);

            int tx = touch.px;
            int ty = touch.py;

            if (ty >= 202) {
                int which = tx / 106;

                if (which >= 0 && which < 3)
                    selected = which;
            }
            else if (
                tx >= BX &&
                tx < BX + N * CELL &&
                ty >= BY &&
                ty < BY + N * CELL
            ) {
                int gx = (tx - BX) / CELL;
                int gy = (ty - BY) / CELL;

                placePiece(gx, gy);
            }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        drawTop(textBuf,&text);
        drawBottom();

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(textBuf);

    C2D_Fini();
    C3D_Fini();
    gfxExit();

    return 0;
}
