#ifndef DRAWFUITSAT_C
#define DRAWFUITSAT_C

#include <stdio.h>
#include <SDL.h>
#include <math.h>
#include <float.h>

#include "motion.h"

#define MAX_VERTS 8

typedef struct{
    Vector2 localVerts[MAX_VERTS];
    int vertCount;
}PolyShape;//拟合多边形结构体

/* ---- FruitSpec 类型提前声明：motion.c 里的 collisionAndPair / mergeTwoFruits 要用 ---- */
#define FRUIT_LEVEL_COUNT 11

typedef enum {
    SHAPE_CIRCLE = 0,
    SHAPE_POLY   = 1
} ShapeType;

typedef struct {
    int level;
    const char* imgPath;
    ShapeType shapeType;
    float radius;
    float mass;
    float restitution;
    PolyShape poly;
    SDL_Texture* tex;
} FruitSpec;

extern FruitSpec gFruitSpecs[FRUIT_LEVEL_COUNT];

/* 前向声明：定义在本文件后面 / picture_data.c */
float averageRadius(PolyShape shape);
int satPolyPoly(const Player* p1, const Player* p2, Vector2* outNormal, float* outDepth);
int satPolyCircle(const Player* poly, const Player* circle, Vector2* outNormal, float* outDepth);

/* 计分系统（成员B）：addScore / current_score */
#include "code/score/score.c"

#include "motion.c"

/* 连锁合成（成员B）：handleChainMerge / tryChainMerge，依赖 motion.c 的 mergeTwoFruits */
#include "code/chain/chain.c"

void drawPolygon(SDL_Renderer* renderer, PolyShape shape, float cx, float cy){
    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

    float centerx = 0.0f, centery = 0.0f;//多边形中心

    for(int i = 0; i < shape.vertCount; i++){
        centerx += shape.localVerts[i].x;
        centery += shape.localVerts[i].y;
    }
    centerx /= shape.vertCount;
    centery /= shape.vertCount;//算出多边形中心的平均值
    for(int i = 0; i < shape.vertCount; i++){
        shape.localVerts[i].x -= centerx;
        shape.localVerts[i].y -= centery;
    }//算出各点相对中心的位置

    for(int i = 0; i < shape.vertCount; i++){
        int next = (i + 1)%shape.vertCount;
        int x1 = (int)(cx + shape.localVerts[i].x);
        int y1 = (int)(cy + shape.localVerts[i].y);
        int x2 = (int)(cx + shape.localVerts[next].x);
        int y2 = (int)(cy + shape.localVerts[next].y);
        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
    }
}

float averageRadius(PolyShape shape){
    float centerx = 0.0f, centery = 0.0f;//多边形中心

    for(int i = 0; i < shape.vertCount; i++){
        centerx += shape.localVerts[i].x;
        centery += shape.localVerts[i].y;
    }
    centerx /= shape.vertCount;
    centery /= shape.vertCount;//算出多边形中心的平均值
    float r_2 = 0.0f;
    for(int i = 0; i < shape.vertCount; i++){
        float dx = shape.localVerts[i].x - centerx;
        float x_2 = dx * dx;
        float dy = shape.localVerts[i].y - centery;
        float y_2 = dy * dy;
        
        r_2 += x_2 + y_2;
    }
    r_2 /= shape.vertCount;

    float radius = sqrtf(r_2);
    return radius;
}

/* 此时 PolyShape 与 averageRadius() 已定义，picture_data.c 才可以使用它们 */
#include "picture_data.c"

void getWorldVerts(const Player* p, Vector2 outVerts[]){

    const PolyShape* shape = &gFruitSpecs[p->level].poly;

    float cos = cosf(p->angle);
    float sin = sinf(p->angle);

    for(int i = 0; i < shape->vertCount; i++){
        float lx = shape->localVerts[i].x;
        float ly = shape->localVerts[i].y;
        //坐标旋转公式
        outVerts[i].x = p->pos.x + lx * cos - ly * sin;
        outVerts[i].y = p->pos.y + lx * sin + ly * cos;
    }
}

void dotsProject(const Vector2 verts[], int count, Vector2 axis, float* outMin, float* outMax){
    float first = verts[0].x * axis.x + verts[0].y * axis.y;
    float max = first, min = first;

    for(int i = 1; i < count; i++){
        float project = verts[i].x * axis.x + verts[i].y * axis.y;
        if(project > max)max = project;
        if(project < min)min = project;
    }

    *outMin = min;
    *outMax = max;

}

#include <float.h> // 为了使用 FLT_MAX

// 返回 1 表示撞上了，并通过 outNormal（从 p2 指向 p1）和 outDepth 带回结果
int satPolyPoly(const Player* p1, const Player* p2, Vector2* outNormal, float* outDepth) {
    // 1. 取出两个水果的顶点数，并算出各自的世界顶点
    int count1 = gFruitSpecs[p1->level].poly.vertCount;
    int count2 = gFruitSpecs[p2->level].poly.vertCount;

    Vector2 verts1[MAX_VERTS];
    Vector2 verts2[MAX_VERTS];
    //得到两个的真实坐标
    getWorldVerts(p1, verts1);
    getWorldVerts(p2, verts2);

    float minOverlap = FLT_MAX;//为了找到最小值，把最大值设置地极大
    Vector2 bestAxis = {0.0f, 0.0f};

    // 2. 两轮循环：pass=0 检查 p1 的所有边，pass=1 检查 p2 的所有边
    for (int pass = 0; pass < 2; pass++) {
        const Vector2* verts = (pass == 0) ? verts1 : verts2;//三目运算符
        int count = (pass == 0) ? count1 : count2;

        for (int i = 0; i < count; i++) {
            int next = (i + 1) % count;

            // 3. 用 float 算边法向量并单位化
            float nx = verts[i].y - verts[next].y;
            float ny = verts[next].x - verts[i].x;
            float len = sqrtf(nx * nx + ny * ny);
            if (len < 1e-6f) continue;

            Vector2 axis = { nx / len, ny / len };

            // 4. 分别把两个多边形投影到 axis 上
            float min1, max1, min2, max2;
            dotsProject(verts1, count1, axis, &min1, &max1);
            dotsProject(verts2, count2, axis, &min2, &max2);

            // 只要有一条轴上存在缝隙，就没撞上，立刻返回 0
            if (max1 < min2 || max2 < min1) {
                return 0;
            }

            // 5. 计算重叠深度，保留最小的那一条轴
            float overlap = fminf(max1, max2) - fmaxf(min1, min2);//取两个浮点数的最值
            if (overlap < minOverlap) {
                minOverlap = overlap;
                bestAxis = axis;
            }
        }
    }

    // 6. 统一方向：让 bestAxis 始终从 p2 指向 p1（方便后面直接做位置分离）
    float dirX = p1->pos.x - p2->pos.x;
    float dirY = p1->pos.y - p2->pos.y;
    if (dirX * bestAxis.x + dirY * bestAxis.y < 0.0f) {//反方向要变号！
        bestAxis.x = -bestAxis.x;
        bestAxis.y = -bestAxis.y;
    }

    *outNormal = bestAxis;
    *outDepth = minOverlap;
    return 1;
}

// 返回 1 表示撞上了，并输出最小重叠深度 outDepth 和从 circle 指向 poly 的单位法线 outNormal
int satPolyCircle(const Player* poly, const Player* circle, Vector2* outNormal, float* outDepth) {
    int count = gFruitSpecs[poly->level].poly.vertCount;
    Vector2 verts[MAX_VERTS];
    getWorldVerts(poly, verts);

    float minOverlap = FLT_MAX;
    Vector2 bestAxis = {0.0f, 0.0f};

    //检查多边形的每一条法线
    for (int i = 0; i < count; i++) {
        int next = (i + 1) % count;
        float nx = verts[i].y - verts[next].y;
        float ny = verts[next].x - verts[i].x;
        float len = sqrtf(nx * nx + ny * ny);
        if (len < 1e-6f) continue;

        Vector2 axis = { nx / len, ny / len };

        float minP, maxP;
        dotsProject(verts, count, axis, &minP, &maxP);

        float cProj = circle->pos.x * axis.x + circle->pos.y * axis.y;
        float minC = cProj - circle->radius;
        float maxC = cProj + circle->radius;

        if (maxP < minC || maxC < minP) {
            return 0; // 有缝隙，没撞上
        }

        float overlap = fminf(maxP, maxC) - fmaxf(minP, minC);
        if (overlap < minOverlap) {
            minOverlap = overlap;
            bestAxis = axis;
        }
    }

    //多测 1 条轴：圆心到离圆心最近的多边形顶点
    int closestIdx = 0;
    float minDistSq = FLT_MAX;
    for (int i = 0; i < count; i++) {
        float dx = verts[i].x - circle->pos.x;
        float dy = verts[i].y - circle->pos.y;
        float distSq = dx * dx + dy * dy;
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestIdx = i;
        }
    }

    float dx = verts[closestIdx].x - circle->pos.x;
    float dy = verts[closestIdx].y - circle->pos.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len >= 1e-6f) {
        Vector2 axis = { dx / len, dy / len };

        float minP, maxP;
        dotsProject(verts, count, axis, &minP, &maxP);

        float cProj = circle->pos.x * axis.x + circle->pos.y * axis.y;
        float minC = cProj - circle->radius;
        float maxC = cProj + circle->radius;

        if (maxP < minC || maxC < minP) {
            return 0; // 尖角方向有缝隙，没撞上
        }

        float overlap = fminf(maxP, maxC) - fmaxf(minP, minC);
        if (overlap < minOverlap) {
            minOverlap = overlap;
            bestAxis = axis;
        }
    }

    //统一法线方向
    float dirX = poly->pos.x - circle->pos.x;
    float dirY = poly->pos.y - circle->pos.y;
    if (dirX * bestAxis.x + dirY * bestAxis.y < 0.0f) {
        bestAxis.x = -bestAxis.x;
        bestAxis.y = -bestAxis.y;
    }

    *outNormal = bestAxis;
    *outDepth = minOverlap;
    return 1;
}

#endif /* DRAWFUITSAT_C */