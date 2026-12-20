#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <windows.h>
#include <time.h>

#include "drawFruitSAT.c"   /* 物理(motion.c) / 形状(drawFruitSAT.c) / 数据(picture_data.c) / 计分(score.c) / 连锁(chain.c) */

#define MAX_PARTS 100
#define WIDTH 800
#define HEIGHT 1000
#define THROWLINE 100
#define WARN_Y 120.0f        /* 警戒线 y：水果顶部越过并持续 3 秒判负 */
#define LOSE_TIME 3.0f       /* 越过警戒线的最大持续时间（秒） */
#define DROP_Y 64.0f         /* 初始下落位置 y：位于警戒线（WARN_Y）以上、顶部 HUD 文字行下方 */
#define GRAVITY 1200.0f

#define SAVE_FILE "highscore.dat"

typedef enum {
    ST_MENU = 0,      /* 主菜单 */
    ST_PLAYING,       /* 游戏中 */
    ST_GAMEOVER,      /* 失败 */
    ST_WIN            /* 胜利 */
} GameState;

typedef enum {
    MODE_FREE = 0,    /* 自由模式 */
    MODE_CHALLENGE,   /* 挑战模式 */
    MODE_PK           /* PK 模式 */
} GameMode;

static const char *MODE_NAME[3] = { "自由模式", "挑战模式", "PK 模式" };

/* 菜单四个按钮 */
static const SDL_Rect MENU_BTN[4] = {
    { 200, 400, 400, 76 },
    { 200, 496, 400, 76 },
    { 200, 592, 400, 76 },
    { 200, 688, 400, 76 }
};
static const char *MENU_BTN_TEXT[4] = { "自由模式", "挑战模式", "PK 模式", "退出" };
static const SDL_Color MENU_BTN_COLOR[4] = {
    { 110, 190, 120, 255 },   /* 绿：自由 */
    { 240, 170, 80, 255 },    /* 橙：挑战 */
    { 100, 150, 230, 255 },   /* 蓝：PK */
    { 190, 150, 150, 255 }    /* 灰红：退出 */
};

/* 结算界面两个按钮 */
static const SDL_Rect OVER_BTN_RESTART = { 200, 600, 400, 76 };
static const SDL_Rect OVER_BTN_MENU    = { 200, 696, 400, 76 };

/* 颜色 */
static const SDL_Color COL_BG     = { 250, 246, 238, 255 };
static const SDL_Color COL_DARK   = { 70, 55, 40, 255 };
static const SDL_Color COL_WHITE  = { 255, 255, 255, 255 };
static const SDL_Color COL_TITLE  = { 235, 120, 50, 255 };
static const SDL_Color COL_WARN   = { 220, 70, 70, 255 };
static const SDL_Color COL_HINT   = { 150, 140, 130, 255 };
static const SDL_Color COL_MODE   = { 150, 120, 90, 255 };

/* 字体（0=大 1=中 2=小） */
static TTF_Font *g_fontBig = NULL, *g_fontMid = NULL, *g_fontSmall = NULL;

/* 音效 */
static Mix_Chunk *g_dropSfx  = NULL;   /* 投放 drop.wav */
static Mix_Chunk *g_mergeSfx = NULL;   /* 合成 merge.wav */
static Mix_Chunk *g_winSfx   = NULL;   /* 胜利 win.wav */

/* ---- 文字纹理缓存：同一段文字、同一颜色只创建一次 ---- */
#define TEXT_CACHE_MAX 64
typedef struct {
    SDL_Texture *tex;
    int w, h;
    int fontId;
    SDL_Color color;
    char text[64];
} TextCacheItem;
static TextCacheItem g_tc[TEXT_CACHE_MAX];
static int g_tcCount = 0;

static SDL_Texture *GetTextTexture(SDL_Renderer *ren, int fontId, const char *text,
                                   SDL_Color col, int *w, int *h) {
    if (w) *w = 0;
    if (h) *h = 0;
    if (!text) return NULL;

    for (int i = 0; i < g_tcCount; i++) {
        TextCacheItem *it = &g_tc[i];
        if (it->fontId == fontId && it->color.r == col.r && it->color.g == col.g &&
            it->color.b == col.b && strcmp(it->text, text) == 0) {
            if (w) *w = it->w;
            if (h) *h = it->h;
            return it->tex;
        }
    }

    TTF_Font *font = (fontId == 0) ? g_fontBig : (fontId == 1 ? g_fontMid : g_fontSmall);
    if (!font) return NULL;

    SDL_Surface *surf = TTF_RenderUTF8_Blended(font, text, col);
    if (!surf) return NULL;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    int tw = surf->w, th = surf->h;
    SDL_FreeSurface(surf);
    if (!tex) return NULL;

    if (g_tcCount >= TEXT_CACHE_MAX) {  /* 缓存满了：销毁重来 */
        for (int i = 0; i < g_tcCount; i++)
            if (g_tc[i].tex) SDL_DestroyTexture(g_tc[i].tex);
        g_tcCount = 0;
    }
    TextCacheItem *it = &g_tc[g_tcCount++];
    it->tex = tex;
    it->w = tw;
    it->h = th;
    it->fontId = fontId;
    it->color = col;
    snprintf(it->text, sizeof(it->text), "%s", text);
    if (w) *w = tw;
    if (h) *h = th;
    return tex;
}

static void DrawTextAt(SDL_Renderer *ren, int fontId, const char *text, int x, int y, SDL_Color col) {
    int w, h;
    SDL_Texture *t = GetTextTexture(ren, fontId, text, col, &w, &h);
    if (!t) return;
    SDL_Rect dst = { x, y, w, h };
    SDL_RenderCopy(ren, t, NULL, &dst);
}

static void DrawTextCentered(SDL_Renderer *ren, int fontId, const char *text, int cx, int cy, SDL_Color col) {
    int w, h;
    SDL_Texture *t = GetTextTexture(ren, fontId, text, col, &w, &h);
    if (!t) return;
    SDL_Rect dst = { cx - w / 2, cy - h / 2, w, h };
    SDL_RenderCopy(ren, t, NULL, &dst);
}

static void DrawTextRight(SDL_Renderer *ren, int fontId, const char *text, int right, int y, SDL_Color col) {
    int w, h;
    SDL_Texture *t = GetTextTexture(ren, fontId, text, col, &w, &h);
    if (!t) return;
    SDL_Rect dst = { right - w, y, w, h };
    SDL_RenderCopy(ren, t, NULL, &dst);
}

/* ---- 存档：最高分读写 ---- */
static int LoadHighScore(const char *path) {
    FILE *f = fopen(path, "r");
    int s = 0;
    if (f) {
        if (fscanf(f, "%d", &s) != 1) s = 0;
        fclose(f);
    }
    return s;
}

static void SaveHighScore(const char *path, int score) {
    FILE *f = fopen(path, "w");
    if (f) {
        fprintf(f, "%d\n", score);
        fclose(f);
    }
}

/* 一局结束（失败/胜利/中途退出）时结算最高分：破了就写文件并记 newRecord */
static void CommitScore(int *highScore, int *newRecord) {
    if (current_score > *highScore) {
        *highScore = current_score;
        SaveHighScore(SAVE_FILE, *highScore);
        *newRecord = 1;
    } else {
        *newRecord = 0;
    }
}

/* ---- 按钮/图标绘制 ---- */
static int IsHover(const SDL_Rect *r, int mx, int my) {
    return mx >= r->x && mx < r->x + r->w && my >= r->y && my < r->y + r->h;
}

static void DrawButton(SDL_Renderer *ren, const SDL_Rect *r, const char *label,
                       SDL_Color base, int hover) {
    SDL_Color c = base;
    if (hover) {
        c.r = (Uint8)(base.r + 25 > 255 ? 255 : base.r + 25);
        c.g = (Uint8)(base.g + 25 > 255 ? 255 : base.g + 25);
        c.b = (Uint8)(base.b + 25 > 255 ? 255 : base.b + 25);
    }
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    SDL_RenderFillRect(ren, r);
    SDL_SetRenderDrawColor(ren, (Uint8)(c.r * 3 / 4), (Uint8)(c.g * 3 / 4), (Uint8)(c.b * 3 / 4), 255);
    SDL_RenderDrawRect(ren, r);

    int w, h;
    SDL_Texture *t = GetTextTexture(ren, 1, label, COL_WHITE, &w, &h);
    if (t) {
        SDL_Rect dst = { r->x + (r->w - w) / 2, r->y + (r->h - h) / 2, w, h };
        SDL_RenderCopy(ren, t, NULL, &dst);
    }
}

static void DrawFruitIcon(SDL_Renderer *ren, int level, int cx, int cy, int size) {
    SDL_Rect dst = { cx - size / 2, cy - size / 2, size, size };
    SDL_Texture *t = (level >= 0 && level < FRUIT_LEVEL_COUNT) ? gFruitSpecs[level].tex : NULL;
    if (t) {
        SDL_RenderCopy(ren, t, NULL, &dst);
    } else {
        SDL_SetRenderDrawColor(ren, 120, 190, 120, 255);
        SDL_RenderFillRect(ren, &dst);
    }
}

/* ---- 菜单界面 ---- */
static void DrawMenu(SDL_Renderer *ren, int mx, int my, int highScore) {
    SDL_SetRenderDrawColor(ren, COL_BG.r, COL_BG.g, COL_BG.b, 255);
    SDL_RenderClear(ren);

    DrawTextCentered(ren, 0, "合成大奶蛙", WIDTH / 2, 150, COL_TITLE);

    char buf[64];
    snprintf(buf, sizeof(buf), "最高分：%d", highScore);
    DrawTextCentered(ren, 2, buf, WIDTH / 2, 285, COL_DARK);

    for (int i = 0; i < 4; i++) {
        DrawButton(ren, &MENU_BTN[i], MENU_BTN_TEXT[i], MENU_BTN_COLOR[i],
                   IsHover(&MENU_BTN[i], mx, my));
    }

    DrawTextCentered(ren, 2, "鼠标点击按钮开始", WIDTH / 2, 805, COL_HINT);
}

/* ---- 游戏中 HUD（顶部一行：得分 / 模式 / 最高分 / 下一个预览；下方留给当前水果预览） ---- */
static void DrawHUD(SDL_Renderer *ren, int mode, int score, int highScore,
                    int curLevel, int nextLevel, int previewX, float warnTimer) {
    char buf[96];

    /* 顶部一行，互不重叠 */
    snprintf(buf, sizeof(buf), "得分：%d", score);
    DrawTextAt(ren, 2, buf, 16, 4, COL_DARK);
    snprintf(buf, sizeof(buf), "模式：%s", MODE_NAME[mode]);
    DrawTextAt(ren, 2, buf, 190, 4, COL_MODE);
    snprintf(buf, sizeof(buf), "最高分：%d", highScore);
    DrawTextAt(ren, 2, buf, 390, 4, COL_DARK);

    /* 右上：下一个预览（小方框，在顶行内） */
    DrawTextAt(ren, 2, "下一个", 668, 4, COL_DARK);
    SDL_Rect box = { 744, 1, 38, 38 };
    SDL_SetRenderDrawColor(ren, 235, 225, 210, 255);
    SDL_RenderFillRect(ren, &box);
    SDL_SetRenderDrawColor(ren, 190, 170, 150, 255);
    SDL_RenderDrawRect(ren, &box);
    DrawFruitIcon(ren, nextLevel, box.x + box.w / 2, box.y + box.h / 2, 34);

    /* 红色铅垂虚线：当前水果的下落轨迹（跟随鼠标 x 垂直向下） */
    SDL_SetRenderDrawColor(ren, COL_WARN.r, COL_WARN.g, COL_WARN.b, 255);
    for (int y = (int)DROP_Y; y < HEIGHT; y += 16)
        SDL_RenderDrawLine(ren, previewX, y, previewX, y + 8);

    /* 当前待投放水果（跟随鼠标 x，位于警戒线以上、顶部文字行下方） */
    DrawFruitIcon(ren, curLevel, previewX, (int)DROP_Y, 52);

    /* 警戒线（红色虚线） */
    SDL_SetRenderDrawColor(ren, COL_WARN.r, COL_WARN.g, COL_WARN.b, 255);
    for (int x = 0; x < WIDTH; x += 16)
        SDL_RenderDrawLine(ren, x, (int)WARN_Y, x + 8, (int)WARN_Y);
    DrawTextAt(ren, 2, "警戒线", 10, 126, COL_WARN);

    /* 警戒线倒计时提示（危险时） */
    if (warnTimer > 0.0f) {
        float remain = LOSE_TIME - warnTimer;
        if (remain < 0.0f) remain = 0.0f;
        snprintf(buf, sizeof(buf), "危险！%.1f 秒", remain);
        DrawTextAt(ren, 2, buf, WIDTH / 2 - 40, 126, COL_WARN);
    }

    /* 底部提示 */
    DrawTextAt(ren, 2, "ESC 返回菜单", 20, HEIGHT - 36, COL_HINT);
}

/* ---- 结算界面（失败 / 胜利共用） ---- */
static void DrawEndScreen(SDL_Renderer *ren, int mx, int my,
                          int win, int score, int highScore, int newRecord) {
    SDL_SetRenderDrawColor(ren, COL_BG.r, COL_BG.g, COL_BG.b, 255);
    SDL_RenderClear(ren);

    if (win)
        DrawTextCentered(ren, 0, "合成大奶蛙！", WIDTH / 2, 160, COL_TITLE);
    else
        DrawTextCentered(ren, 0, "游戏结束", WIDTH / 2, 160, COL_WARN);

    /* 分数面板 */
    SDL_Rect panel = { 120, 250, 560, 290 };
    SDL_SetRenderDrawColor(ren, 255, 252, 246, 255);
    SDL_RenderFillRect(ren, &panel);
    SDL_SetRenderDrawColor(ren, 215, 200, 180, 255);
    SDL_RenderDrawRect(ren, &panel);

    char buf[96];
    snprintf(buf, sizeof(buf), "得分：%d", score);
    DrawTextCentered(ren, 1, buf, WIDTH / 2, 330, COL_DARK);
    snprintf(buf, sizeof(buf), "最高分：%d", highScore);
    DrawTextCentered(ren, 1, buf, WIDTH / 2, 390, COL_DARK);
    if (newRecord)
        DrawTextCentered(ren, 2, "新纪录！", WIDTH / 2, 455, COL_TITLE);

    DrawButton(ren, &OVER_BTN_RESTART, "再来一局", (SDL_Color){ 110, 190, 120, 255 },
               IsHover(&OVER_BTN_RESTART, mx, my));
    DrawButton(ren, &OVER_BTN_MENU, "返回菜单", (SDL_Color){ 120, 150, 200, 255 },
               IsHover(&OVER_BTN_MENU, mx, my));
}

/* ---- 警戒线判定辅助 ----
 * 只有"从地面往上连成堆"的水果顶到警戒线才算危险；
 * 空中正在下落的水果不参与判定（避免快速连续点击被误判成失败）。 */
static int FruitTouching(const Player *a, const Player *b) {
    float dx = a->pos.x - b->pos.x;
    float dy = a->pos.y - b->pos.y;
    float rs = a->radius + b->radius + 3.0f;
    return dx * dx + dy * dy <= rs * rs;
}

static int PileAboveWarn(const Player fruits[]) {
    unsigned char reached[MAX_FRUITS];
    int queue[MAX_FRUITS];
    int head = 0, tail = 0;
    memset(reached, 0, sizeof(reached));

    /* 1. 贴地水果 = 堆的根 */
    for (int i = 0; i < MAX_FRUITS; i++) {
        if (fruits[i].active != SLOT_OCCUPIED) continue;
        if (fruits[i].pos.y + fruits[i].radius >= HEIGHT - 2.0f) {
            reached[i] = 1;
            queue[tail++] = i;
        }
    }
    /* 2. 按接触关系扩散：和堆接触的水果都属于这一堆 */
    while (head < tail) {
        int i = queue[head++];
        for (int j = 0; j < MAX_FRUITS; j++) {
            if (j == i || reached[j] || fruits[j].active != SLOT_OCCUPIED) continue;
            if (FruitTouching(&fruits[i], &fruits[j])) {
                reached[j] = 1;
                queue[tail++] = j;
            }
        }
    }
    /* 3. 堆里有水果顶部越过警戒线 → 危险 */
    for (int i = 0; i < MAX_FRUITS; i++) {
        if (reached[i] && fruits[i].pos.y - fruits[i].radius < WARN_Y) return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    srand((unsigned)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        return 1;
    }
    if (TTF_Init() < 0) {
        fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        return 1;
    }
    g_fontBig   = TTF_OpenFont("res/fonts/simhei.ttf", 56);
    g_fontMid   = TTF_OpenFont("res/fonts/simhei.ttf", 28);
    g_fontSmall = TTF_OpenFont("res/fonts/simhei.ttf", 22);
    if (!g_fontBig || !g_fontMid || !g_fontSmall) {
        fprintf(stderr, "字体加载失败(res/fonts/simhei.ttf): %s\n", TTF_GetError());
    }

    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
        fprintf(stderr, "IMG_Init failed: %s\n", IMG_GetError());
        return 1;
    }

    /* 音频：初始化 mixer 并加载 投放/合成/胜利 音效 */
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        fprintf(stderr, "Mix_OpenAudio 失败: %s\n", Mix_GetError());
    } else {
        g_dropSfx  = Mix_LoadWAV("res/sfx/drop.wav");
        g_mergeSfx = Mix_LoadWAV("res/sfx/merge.wav");
        g_winSfx   = Mix_LoadWAV("res/sfx/win.wav");
        if (!g_dropSfx)  fprintf(stderr, "音效加载失败(res/sfx/drop.wav): %s\n", Mix_GetError());
        if (!g_mergeSfx) fprintf(stderr, "音效加载失败(res/sfx/merge.wav): %s\n", Mix_GetError());
        if (!g_winSfx)   fprintf(stderr, "音效加载失败(res/sfx/win.wav): %s\n", Mix_GetError());
    }

    SDL_Window *window = SDL_CreateWindow("合成大西瓜",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    /* 11 级水果：计算多边形参考半径 + 加载 res/fruits/00.png~10.png 纹理 */
    initFruitSpecs(renderer);
    for (int i = 0; i < FRUIT_LEVEL_COUNT; i++) {
        if (!gFruitSpecs[i].tex)
            fprintf(stderr, "水果图加载失败(%s)\n", gFruitSpecs[i].imgPath);
    }

    /* 计分系统（成员B） */
    initScoreSystem();

    int highScore = LoadHighScore(SAVE_FILE);

    GameState state = ST_MENU;
    GameMode mode = MODE_FREE;
    int running = 1;
    int curLevel = 0;
    int nextLevel = 1;
    int newRecord = 0;
    float warnTimer = 0.0f;      /* 越过警戒线的持续时间 */
    static Player fruits[MAX_FRUITS];   /* 场上所有水果槽（active=0 表示空） */
    memset(fruits, 0, sizeof(fruits));

    int wantShot = (argc > 1 && strcmp(argv[1], "--shot") == 0);
    if (wantShot && argc > 2) {
        /* 截图辅助：--shot play / over / win 直接渲染对应状态 */
        if (strcmp(argv[2], "play") == 0) {
            state = ST_PLAYING; mode = MODE_CHALLENGE; current_score = 12;
            spawnFruit(&fruits[0], 0, 0, 280.0f, 870.0f);
            spawnFruit(&fruits[1], 1, 1, 360.0f, 880.0f);
            spawnFruit(&fruits[2], 2, 4, 470.0f, 850.0f);
        } else if (strcmp(argv[2], "over") == 0) {
            state = ST_GAMEOVER; current_score = 25; highScore = 25; newRecord = 1;
        } else if (strcmp(argv[2], "win") == 0) {
            state = ST_WIN; current_score = 100; highScore = 100; newRecord = 1;
        }
    }

    Uint32 lastTime = SDL_GetTicks();
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        int mx, my;
        SDL_GetMouseState(&mx, &my);

        SDL_Event e;
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                running = 0;
            } else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
                int cx = e.button.x, cy = e.button.y;
                if (state == ST_MENU) {
                    for (int i = 0; i < 4; i++) {
                        if (IsHover(&MENU_BTN[i], cx, cy)) {
                            if (i == 3) {
                                running = 0;                    /* 退出 */
                            } else {
                                mode = (GameMode)i;             /* 0自由 1挑战 2PK */
                                initScoreSystem();
                                memset(fruits, 0, sizeof(fruits));
                                warnTimer = 0.0f;
                                curLevel = rand() % 2;
                                nextLevel = rand() % 3;
                                newRecord = 0;
                                state = ST_PLAYING;
                            }
                            break;
                        }
                    }
                } else if (state == ST_GAMEOVER || state == ST_WIN) {
                    if (IsHover(&OVER_BTN_RESTART, cx, cy)) {
                        initScoreSystem();
                        memset(fruits, 0, sizeof(fruits));
                        warnTimer = 0.0f;
                        curLevel = rand() % 2;
                        nextLevel = rand() % 3;
                        newRecord = 0;
                        state = ST_PLAYING;
                    } else if (IsHover(&OVER_BTN_MENU, cx, cy)) {
                        state = ST_MENU;
                    }
                } else if (state == ST_PLAYING) {
                    /* 点击投放：在鼠标 x 顶部生成当前水果，交给物理引擎下落 */
                    int slot = -1;
                    for (int i = 0; i < MAX_FRUITS; i++) {
                        if (fruits[i].active == SLOT_EMPTY) { slot = i; break; }
                    }
                    if (slot >= 0) {
                        float r = gFruitSpecs[curLevel].radius;
                        float px = (float)cx;
                        if (px < r + 2) px = r + 2;
                        if (px > WIDTH - r - 2) px = WIDTH - r - 2;
                        spawnFruit(&fruits[slot], slot, curLevel, px, DROP_Y);
                        if (g_dropSfx) Mix_PlayChannel(-1, g_dropSfx, 0);
                        curLevel = nextLevel;
                        nextLevel = rand() % 3;
                    }
                }
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        if (state == ST_PLAYING) {
                            CommitScore(&highScore, &newRecord);
                            state = ST_MENU;
                        }
                        break;
                    case SDLK_EQUALS:   /* 调试：得分 +1 */
                    case SDLK_PLUS:
                        if (state == ST_PLAYING) current_score += 1;
                        break;
                    case SDLK_g:        /* 调试：模拟失败 */
                        if (state == ST_PLAYING) {
                            CommitScore(&highScore, &newRecord);
                            state = ST_GAMEOVER;
                        }
                        break;
                    case SDLK_w:        /* 调试：模拟胜利 */
                        if (state == ST_PLAYING) {
                            CommitScore(&highScore, &newRecord);
                            if (g_winSfx) Mix_PlayChannel(-1, g_winSfx, 0);
                            state = ST_WIN;
                        }
                        break;
                    default:
                        break;
                }
            }
        }

        /* ================= 游戏中：物理 + 碰撞 + 合成（成员A/B 的模块） ================= */
        if (state == ST_PLAYING) {
            WorldBounds wb = { 0.0f, WIDTH, HEIGHT, GRAVITY };

            /* 1. 每个水果：重力 + 墙/地反弹 */
            for (int i = 0; i < MAX_FRUITS; i++) {
                if (fruits[i].active == SLOT_OCCUPIED)
                    stepMotionAndBounce(&fruits[i], deltaTime, wb, 0.3f);
            }

            /* 2. 两两碰撞检测 + 位置分离 + 同级标记 merged */
            for (int i = 0; i < MAX_FRUITS; i++) {
                if (fruits[i].active != SLOT_OCCUPIED || fruits[i].merged) continue;
                for (int j = i + 1; j < MAX_FRUITS; j++) {
                    if (fruits[j].active != SLOT_OCCUPIED || fruits[j].merged) continue;
                    collisionAndPair(&fruits[i], &fruits[j], 1.0f, 0.5f);
                }
            }

            /* 3. 处理被标记 merged 的同级对：合成 + 连锁 + 计分 */
            for (int guard = 0; guard < MAX_FRUITS; guard++) {
                int mi = -1, mj = -1;
                for (int i = 0; i < MAX_FRUITS && mi < 0; i++) {
                    if (fruits[i].active != SLOT_OCCUPIED || !fruits[i].merged) continue;
                    for (int j = i + 1; j < MAX_FRUITS; j++) {
                        if (fruits[j].active == SLOT_OCCUPIED && fruits[j].merged &&
                            fruits[j].level == fruits[i].level) {
                            mi = i; mj = j; break;
                        }
                    }
                }
                if (mi < 0) break;

                int res = handleChainMerge(fruits, MAX_FRUITS, mi, mj);
                if (res < 0) {
                    fruits[mi].merged = 0;
                    fruits[mj].merged = 0;
                    continue;
                }
                if (g_mergeSfx) Mix_PlayChannel(-1, g_mergeSfx, 0);

                /* 合成出最高级（奶蛙）→ 胜利 */
                if (fruits[res].level >= MAX_FRUIT_LEVEL) {
                    if (g_winSfx) Mix_PlayChannel(-1, g_winSfx, 0);
                    CommitScore(&highScore, &newRecord);
                    state = ST_WIN;
                    break;
                }
            }

            if (state == ST_PLAYING) {
                /* 清掉本帧残留的 merged 标记，避免水果卡死不动物理 */
                for (int i = 0; i < MAX_FRUITS; i++) {
                    if (fruits[i].active == SLOT_OCCUPIED) fruits[i].merged = 0;
                }

                /* 4. 警戒线判定：从地面往上堆到警戒线并持续 3 秒 → 失败（空中下落的水果不算） */
                int above = PileAboveWarn(fruits);
                if (above) warnTimer += deltaTime; else warnTimer = 0.0f;
                if (warnTimer >= LOSE_TIME) {
                    CommitScore(&highScore, &newRecord);
                    warnTimer = 0.0f;
                    state = ST_GAMEOVER;
                }
            }
        }

        /* ================= 渲染 ================= */
        if (state == ST_MENU) {
            DrawMenu(renderer, mx, my, highScore);
        } else if (state == ST_PLAYING) {
            SDL_SetRenderDrawColor(renderer, COL_BG.r, COL_BG.g, COL_BG.b, 255);
            SDL_RenderClear(renderer);

            /* 画所有存活水果 */
            for (int i = 0; i < MAX_FRUITS; i++) {
                if (fruits[i].active != SLOT_OCCUPIED) continue;
                int lv = fruits[i].level;
                float r = fruits[i].radius;
                SDL_Rect dst = {
                    (int)(fruits[i].pos.x - r), (int)(fruits[i].pos.y - r),
                    (int)(2 * r), (int)(2 * r)
                };
                SDL_Texture *t = (lv >= 0 && lv < FRUIT_LEVEL_COUNT) ? gFruitSpecs[lv].tex : NULL;
                if (t) {
                    SDL_RenderCopy(renderer, t, NULL, &dst);
                } else {
                    SDL_SetRenderDrawColor(renderer, (Uint8)(90 + lv * 12), 170, 90, 255);
                    SDL_RenderFillRect(renderer, &dst);
                }
            }

            /* HUD */
            int previewX = mx;
            if (previewX < 40) previewX = 40;
            if (previewX > WIDTH - 40) previewX = WIDTH - 40;
            DrawHUD(renderer, (int)mode, current_score, highScore, curLevel, nextLevel,
                    previewX, warnTimer);
        } else {
            DrawEndScreen(renderer, mx, my, state == ST_WIN, current_score, highScore, newRecord);
        }

        SDL_RenderPresent(renderer);

        if (wantShot) {     /* --shot：截一帧存 selftest.bmp 后退出，方便验证界面 */
            SDL_Surface *ss = SDL_CreateRGBSurfaceWithFormat(0, WIDTH, HEIGHT, 32,
                                                             SDL_PIXELFORMAT_ARGB8888);
            if (ss) {
                SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888, ss->pixels, ss->pitch);
                SDL_SaveBMP(ss, "selftest.bmp");
                SDL_FreeSurface(ss);
            }
            running = 0;
        }

        SDL_Delay(16);
    }

    /* 清理资源 */
    freeFruitSpecs();
    for (int i = 0; i < g_tcCount; i++)
        if (g_tc[i].tex) SDL_DestroyTexture(g_tc[i].tex);
    if (g_dropSfx)  Mix_FreeChunk(g_dropSfx);
    if (g_mergeSfx) Mix_FreeChunk(g_mergeSfx);
    if (g_winSfx)   Mix_FreeChunk(g_winSfx);
    Mix_CloseAudio();
    Mix_Quit();
    if (g_fontBig)   TTF_CloseFont(g_fontBig);
    if (g_fontMid)   TTF_CloseFont(g_fontMid);
    if (g_fontSmall) TTF_CloseFont(g_fontSmall);
    TTF_Quit();
    IMG_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
