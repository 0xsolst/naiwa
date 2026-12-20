#ifndef FRUIT_DATA_C
#define FRUIT_DATA_C

#include <SDL.h>
#include <math.h>
#include "motion.c"       // 需要 Vector2 和 Player
#include "drawFruitSAT.c" // 需要 PolyShape 和 radius()

// 全局手感微调系数
#define FRUIT_SCALE        2.0f  // 整体放大 1.35 倍
#define FRUIT_MASS_SCALE   0.20f  // 整体质量缩到 45%
#define FRUIT_RESTITUTION  0.60f  // 统一弹性系数：0.4~0.55 会很 Q 弹

/* 类型定义（FRUIT_LEVEL_COUNT / ShapeType / FruitSpec）已提前到 drawFruitSAT.c 顶部，
 * 这里只保留数据定义和函数实现 */

// 集中存放 11 个等级的数据（先放示例，换完新图后微调数值即可）
FruitSpec gFruitSpecs[FRUIT_LEVEL_COUNT] = {
    // level 0：圆形示例
    {
        .level = 0,
        .imgPath = "res/fruits/00.png",
        .shapeType = SHAPE_CIRCLE,
        .radius = 16.0f,
        .mass = 5.0f,
        .restitution = 0.2f,
        .poly = { {{0}}, 0 },
        .tex = NULL
    },
    { 1, "res/fruits/01.png", SHAPE_CIRCLE, 21.0f,  8.0f, 0.2f, {{{0}}, 0}, NULL },
    {
    .level = 2,
    .imgPath = "res/fruits/02.png",
    .shapeType = SHAPE_POLY,
    .radius = 0.0f, // initFruitSpecs() 会自动计算
    .mass = 12.0f,
    .restitution = 0.2f,
    .poly = {
        {
            {-19, -28}, // 左耳左上
            { 19, -28}, // 右耳右上
            { 28, -16}, // 右耳右侧
            { 21,  10}, // 右手外尖
            { 11,  29}, // 右脚底
            {-14,  29}, // 左脚底
            {-25,  -1}  // 左手外尖
        },
        7
    },
    .tex = NULL
    },
    // level 3：03.png（黄兔，顺时针 6 边形）
    {
        .level = 3,
        .imgPath = "res/fruits/03.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 16.0f,
        .restitution = 0.2f,
        .poly = {
            {
                {-10, -34}, // 左耳尖
                { 18, -32}, // 右耳尖
                { 19,  12}, // 右手外缘
                { 12,  34}, // 右脚底
                {-12,  34}, // 左脚底
                {-20,  10}  // 左手外缘
            },
            6
        },
        .tex = NULL
    },

    // level 4：04.png（黄公鸡，顺时针 7 边形）
    {
        .level = 4,
        .imgPath = "res/fruits/04.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 20.0f,
        .restitution = 0.2f,
        .poly = {
            {
                {  8, -34}, // 红鸡冠顶
                { 24, -18}, // 鸡头/胸上
                { 34,  10}, // 右侧胸腹
                { 18,  34}, // 右脚底
                {-10,  34}, // 左脚底
                {-34,  12}, // 尾羽下部
                {-30, -20}  // 尾羽上部
            },
            7
        },
        .tex = NULL
    },

    // level 5：05.png（趴着的黄猫，顺时针 6 边形）
    {
        .level = 5,
        .imgPath = "res/fruits/05.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 26.0f,
        .restitution = 0.18f,
        .poly = {
            {
                {-16, -30}, // 左耳尖
                { 18, -34}, // 右耳尖
                { 36,  14}, // 右侧身体
                { 32,  36}, // 右前爪底
                {-12,  36}, // 左前爪底
                {-38,  20}  // 左侧后腿
            },
            6
        },
        .tex = NULL
    },

    // level 6：06.png（大笑黄狗，顺时针 7 边形，舍弃悬空细尾巴）
    {
        .level = 6,
        .imgPath = "res/fruits/06.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 34.0f,
        .restitution = 0.18f,
        .poly = {
            {
                {-28, -38}, // 左耳外缘
                { 12, -38}, // 右耳外缘
                { 38,   2}, // 背部/臀部右侧
                { 36,  38}, // 右后脚底
                { -6,  42}, // 前脚底中偏右
                {-36,  38}, // 左前脚底
                {-34, -10}  // 脸侧/左耳下
            },
            7
        },
        .tex = NULL
    },

    // level 7：07.png（张嘴黄恐龙，顺时针 7 边形）
    {
        .level = 7,
        .imgPath = "res/fruits/07.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 44.0f,
        .restitution = 0.15f,
        .poly = {
            {
                {  0, -44}, // 头顶
                { 26, -30}, // 右额/脸侧
                { 38,  10}, // 右手外尖
                { 26,  44}, // 右脚底
                {-26,  44}, // 左脚底
                {-38,  24}, // 左侧小尾巴尖
                {-30, -16}  // 左手上方/头侧
            },
            7
        },
        .tex = NULL
    },

    // level 8：08.jpg（粉色怪兽，顺时针 7 边形；建议转透明底 PNG）
    {
        .level = 8,
        .imgPath = "res/fruits/08.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 56.0f,
        .restitution = 0.15f,
        .poly = {
            {
                { -4, -48}, // 头顶
                { 24, -36}, // 背部上方
                { 42,   6}, // 大肚子/臀部右侧
                { 26,  48}, // 右脚底
                {-22,  48}, // 左脚底
                {-34,   8}, // 肚子/手左侧
                {-18, -32}  // 头部左侧
            },
            7
        },
        .tex = NULL
    },

    // level 9：09.jpg（张臂黄胖子，顺时针 8 边形；建议转透明底 PNG）
    {
        .level = 9,
        .imgPath = "res/fruits/09.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 70.0f,
        .restitution = 0.12f,
        .poly = {
            {
                { -16, -50}, // 头顶左
                {  16, -50}, // 头顶右
                {  52, -10}, // 右手外尖
                {  38,  26}, // 右腹侧
                {  24,  50}, // 右脚底
                { -24,  50}, // 左脚底
                { -38,  26}, // 左腹侧
                { -52, -10}  // 左手外尖
            },
            8
        },
        .tex = NULL
    },
    // level 10：10.jpg（黄色站立怪兽，顺时针 7 边形，复用 08 比例放大；建议转透明底 PNG）
    {
        .level = 10,
        .imgPath = "res/fruits/10.png",
        .shapeType = SHAPE_POLY,
        .radius = 0.0f,
        .mass = 90.0f,
        .restitution = 0.10f,
        .poly = {
            {
                { -5, -56}, // 头顶
                { 28, -42}, // 背部上方
                { 49,   7}, // 大肚子/臀部右侧
                { 30,  56}, // 右脚底
                {-26,  56}, // 左脚底
                {-40,   9}, // 肚子/手左侧
                {-21, -37}  // 头部左侧
            },
            7
        },
        .tex = NULL
    }};
// 初始化所有等级：把多边形顶点中心归零、自动算参考半径，并加载图片纹理
void initFruitSpecs(SDL_Renderer* renderer) {
    for (int i = 0; i < FRUIT_LEVEL_COUNT; i++) {
        FruitSpec* s = &gFruitSpecs[i];

        // 1. 统一放大形状、减轻质量、提高弹性
        s->mass *= FRUIT_MASS_SCALE;
        if (s->mass < 1.0f) s->mass = 1.0f; // 防止质量太小导致异常
        s->restitution = FRUIT_RESTITUTION; // 如果你想保留大小水果的弹性差异，可以改成 s->restitution += 0.25f;

        if (s->shapeType == SHAPE_POLY && s->poly.vertCount > 0) {
            float cx = 0.0f, cy = 0.0f;
            for (int v = 0; v < s->poly.vertCount; v++) {
                // 先等比放大每个顶点，再算中心归零
                s->poly.localVerts[v].x *= FRUIT_SCALE;
                s->poly.localVerts[v].y *= FRUIT_SCALE;
                cx += s->poly.localVerts[v].x;
                cy += s->poly.localVerts[v].y;
            }
            cx /= s->poly.vertCount;
            cy /= s->poly.vertCount;
            for (int v = 0; v < s->poly.vertCount; v++) {
                s->poly.localVerts[v].x -= cx;
                s->poly.localVerts[v].y -= cy;
            }
            s->radius = averageRadius(s->poly);
        } else {
            // 圆形等级也同步放大半径
            s->radius *= FRUIT_SCALE;
        }

        // 2. 加载对应的 PNG/JPG 纹理（保持你原来的代码）
        SDL_Surface* surf = IMG_Load(s->imgPath);
        if (surf != NULL) {
            s->tex = SDL_CreateTextureFromSurface(renderer, surf);
            SDL_FreeSurface(surf);
        }
    }
}

// 退出程序前统一释放所有纹理
void freeFruitSpecs(void) {
    for (int i = 0; i < FRUIT_LEVEL_COUNT; i++) {
        if (gFruitSpecs[i].tex != NULL) {
            SDL_DestroyTexture(gFruitSpecs[i].tex);
            gFruitSpecs[i].tex = NULL;
        }
    }
}

// 根据等级生成/初始化一个水果实例
void spawnFruit(Player* p, int id, int level, float x, float y) {
    if (level < 0) level = 0;
    if (level >= FRUIT_LEVEL_COUNT) level = FRUIT_LEVEL_COUNT - 1;

    FruitSpec* s = &gFruitSpecs[level];
    p->id = id;
    p->level = level;
    p->pos.x = x;
    p->pos.y = y;
    p->vel.x = 0.0f;
    p->vel.y = 0.0f;
    p->radius = s->radius;
    p->mass = s->mass;
    p->restitution = s->restitution;
    p->angle = 0.0f;
    p->angVel = 0.0f;
    p->active = 1;
    p->merged = 0;
}

#endif