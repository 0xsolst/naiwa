#ifndef MOTION_C
#define MOTION_C
#include <stdio.h>
#include <SDL.h>
#include <math.h>

#include "motion.h"

#define MAX_FRUITS 128
#define MAX_FRUIT_LEVEL 10   /* 0~10 共 11 级，10=奶蛙 */

void stepMotionAndBounce(Player* ball, float deltaTime, WorldBounds bounds, float miu){
    if(!ball->active || ball->merged){
        return;
    }

    ball->vel.y += bounds.gravity * deltaTime;
    ball->pos.y += ball->vel.y * deltaTime;
    ball->pos.x += ball->vel.x * deltaTime;

    //左墙碰撞
    if(ball->pos.x - ball->radius <= bounds.left){
        ball->pos.x = bounds.left + ball->radius;
        ball->vel.x = -ball->vel.x * ball->restitution;
    }
    //右墙碰撞
    if(ball->pos.x + ball->radius >= bounds.right){
        ball->pos.x = bounds.right - ball->radius;
        ball->vel.x = -ball->vel.x * ball->restitution;
    }

    //地面碰撞
    if(ball->pos.y + ball->radius >= bounds.bottom){
        ball->pos.y = bounds.bottom - ball->radius;
        ball->vel.y = -ball->vel.y * ball->restitution;
        ball->vel.x *= miu;
    }
}

int fruitPair(Player* a, Player* b, float restitution, float e){
    if((!a->active || a->merged) || (!b->active || b->merged)){
        return 0;
    }
    float dx = a->pos.x - b->pos.x;//水平差
    float dy = a->pos.y - b->pos.y;//竖直差
    float ds_squared = dx*dx + dy*dy;//距离平方
    float p_r = a->radius + b->radius;//半径和
    if(ds_squared >= p_r * p_r){
        return 0;//没碰上
    }
    else{
        float distance = sqrtf(ds_squared);//实际距离
        if(distance <= 1e-3) distance = 1e-3;//极小误差

        //位置分离防止穿模
        //质量大的推开的少，质量少的推开的大，按照质量反比分配

        //重要的数学物理推理！！！
        /*nx,ny是单位方向向量，n = (nx, ny)是单位法向量，垂直于接触面的向量，用来判断位置很重要*/
        float nx = dx / distance;//单位法向量，其实是角度偏移量
        float ny = dy / distance;

        float overlap = p_r - distance;//重叠深度

        float invMassA = 1.0f / a->mass;//用质量倒数方便算质量反比分配
        float invMassB = 1.0f / b->mass;

        float corr = (overlap * restitution) / (invMassA + invMassB);//修正量

        a->pos.x += nx * corr * invMassA;//质量反比分配公式
        a->pos.y += ny * corr * invMassA;
        b->pos.x -= nx * corr * invMassB;
        b->pos.y -= ny * corr * invMassB;

        //碰撞公式
        //相对速度v = (vx, vy)是a相对于b的速度，单位法向量n = (nx, ny)是从b指向a的单位向量
        //点积为正，说明正在远离，点积为负说明正在靠近
        float v_x = a->vel.x - b->vel.x;
        float v_y = a->vel.y - b->vel.y;

        //点积判断是否是相撞
        float dotProduct = v_x * nx + v_y * ny;
        if(dotProduct < 0)//两个圆正在靠近
        {
            //算冲量的标量
            float j = -(1.0f + e) * dotProduct / (invMassA + invMassB);
            a->vel.x += nx * j * invMassA;
            a->vel.y += ny * j * invMassA;
            b->vel.x -= nx * j * invMassB;
            b->vel.y -= ny * j * invMassB;
        }

        if(a->level == b->level){
            a->merged = b->merged = 1;
            return 1;
        }

        return 0;
    }
}


int collisionAndPair(Player* p1, Player* p2, float restitution, float e) {

    if ((!p1->active || p1->merged) || (!p2->active || p2->merged)) {
    return 0;
    }

    Vector2 normal;
    float depth;

    int isPoly1 = (gFruitSpecs[p1->level].shapeType == SHAPE_POLY);
    int isPoly2 = (gFruitSpecs[p2->level].shapeType == SHAPE_POLY);

    if (isPoly1 && isPoly2) {
        // 多边形 vs 多边形
        if (!satPolyPoly(p1, p2, &normal, &depth)) {
            return 0;
        }
    } else if (isPoly1 && !isPoly2) {
        // p1 是多边形，p2 是圆 -> normal 从 p2 指向 p1
        if (!satPolyCircle(p1, p2, &normal, &depth)) {
            return 0;
        }
    } else if (!isPoly1 && isPoly2) {
        // p1 是圆，p2 是多边形 -> 调用时对调参数，再把 normal 取反，让它变回从 p2 指向 p1
        if (!satPolyCircle(p2, p1, &normal, &depth)) {
            return 0;
        }
        normal.x = -normal.x;
        normal.y = -normal.y;
    } else {
        // 圆 vs 圆
        return fruitPair(p1, p2, restitution, e);
    }

    float invMassA = 1.0f / p1->mass;//用质量倒数方便算质量反比分配
    float invMassB = 1.0f / p2->mass;

    float corr = (depth * restitution) / (invMassA + invMassB);//修正量

    p1->pos.x += normal.x * corr * invMassA;//质量反比分配公式
    p1->pos.y += normal.y * corr * invMassA;
    p2->pos.x -= normal.x * corr * invMassB;
    p2->pos.y -= normal.y * corr * invMassB;

    //碰撞公式
    //相对速度v = (vx, vy)是a相对于b的速度，单位法向量n = (nx, ny)是从b指向a的单位向量
    //点积为正，说明正在远离，点积为负说明正在靠近
    float v_x = p1->vel.x - p2->vel.x;
    float v_y = p1->vel.y - p2->vel.y;

    //点积判断是否是相撞
    float dotProduct = v_x * normal.x + v_y * normal.y;
    if(dotProduct < 0)//两个圆正在靠近
    {
        //算冲量的标量
        float j = -(1.0f + e) * dotProduct / (invMassA + invMassB);
        p1->vel.x += normal.x * j * invMassA;
        p1->vel.y += normal.y * j * invMassA;
        p2->vel.x -= normal.x * j * invMassB;
        p2->vel.y -= normal.y * j * invMassB;
    }

    if(p1->level == p2->level){
        p1->merged = p2->merged = 1;
        return 1;
    }
    return 0;
}


int mergeTwoFruits(Player p[], int max_count, int idx_a, int idx_b) {
    if (idx_a < 0 || idx_b < 0 || idx_a >= max_count || idx_b >= max_count) return -1;
    if (idx_a == idx_b) return -1;

    Player *a = &p[idx_a];
    Player *b = &p[idx_b];

    // 必须都在场且同级
    if (!a->active || !b->active) return -1;
    if (a->level != b->level) return -1;

    int new_level = a->level + 1;
    if (new_level > MAX_FRUIT_LEVEL) return -1;

    // 先找空槽，防止槽满把旧水果删了却没地方放新果
    int slot = -1;
    for (int i = 0; i < max_count; i++) {
        if (p[i].active==0) {
            slot = i;
            break;
        }
    }
    if (slot == -1) return -1;

    // 新果位置与速度：中点、平均速度
    Vector2 new_pos = {
        (a->pos.x + b->pos.x) * 0.5f,
        (a->pos.y + b->pos.y) * 0.5f
    };
    Vector2 new_vel = {
        (a->vel.x + b->vel.x) * 0.5f,
        (a->vel.y + b->vel.y) * 0.5f
    };

    // 清除两个旧水果
    a->active = 0;
    a->merged = 0;
    b->active = 0;
    b->merged = 0;

    // 生成高一级新水果
    p[slot].id          = slot;
    p[slot].level       = new_level;
    p[slot].pos         = new_pos;
    p[slot].vel         = new_vel;
    p[slot].radius      = gFruitSpecs[new_level].radius;
    p[slot].mass        = p[slot].radius * p[slot].radius;
    p[slot].restitution = gFruitSpecs[new_level].restitution;
    p[slot].angle       = 0;
    p[slot].angVel      = 0;
    p[slot].active      = 1;
    p[slot].merged      = 0;

    // 计分
    addScore(new_level);

    return slot;
}

#endif /* MOTION_C */