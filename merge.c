#include <math.h>
#include "merge.h"

// 0~11 级水果半径表，下标即等级
// 必须全部非 0，否则 fruitPair 里 p_r=0 永远检测不到碰撞
static const float FRUIT_RADIUS[MAX_FRUIT_LEVEL + 1] = {
    0.0f,   // level 0  （最小水果）
    0.0f,   // level 1
    0.0f,   // level 2
    0.0f,   // level 3
    0.0f,   // level 4
    0.0f,   // level 5
    0.0f,   // level 6
    0.0f,   // level 7
    0.0f,   // level 8
    0.0f,   // level 9
    0.0f,   // level 10
    0.0f    // level 11 （最大水果）
};

/**
 * 合成两个同级水果：
 *  - 等级x的 a、b 合成出等级x+1的新果
 *  - 允许入参 merged==1（fruitPair 碰撞后已标记），合成时清除 merged
 *  - 新果位置取中点、速度取平均
 *  - 计分 addScore(new_level)，new_level ∈ [1, MAX_FRUIT_LEVEL]
 * 返回新果下标；失败返回 -1
 */
int mergeTwoFruits(Player p[], int max_count, int idx_a, int idx_b) {
    if (idx_a < 0 || idx_b < 0 || idx_a >= max_count || idx_b >= max_count) return -1;
    if (idx_a == idx_b) return -1;

    Player *a = &p[idx_a];
    Player *b = &p[idx_b];

    if (a->active != 1 || b->active != 1) return -1;
    if (a->level != b->level) return -1;

    int new_level = a->level + 1;
    if (new_level > MAX_FRUIT_LEVEL) return -1;  // 已是最高级 11，不能再合成

    int slot = -1;
    for (int i = 0; i < max_count; i++) {
        if (p[i].active == 0) {
            slot = i;
            break;
        }
    }
    if (slot == -1) return -1;

    Vector2 new_pos = {
        (a->pos.x + b->pos.x) * 0.5f,
        (a->pos.y + b->pos.y) * 0.5f
    };
    Vector2 new_vel = {
        (a->vel.x + b->vel.x) * 0.5f,
        (a->vel.y + b->vel.y) * 0.5f
    };

    a->active = 0;
    a->merged = 0;
    b->active = 0;
    b->merged = 0;

    p[slot].id          = slot;
    p[slot].level       = new_level;
    p[slot].pos         = new_pos;
    p[slot].vel         = new_vel;
    p[slot].radius      = FRUIT_RADIUS[new_level];
    p[slot].mass        = p[slot].radius * p[slot].radius;
    p[slot].restitution = 0;
    p[slot].angle       = 0;
    p[slot].angVel      = 0;
    p[slot].active      = 1;
    p[slot].merged      = 0;

    addScore(new_level);   // new_level 最小为 1（0 级合并出 1 级）

    return slot;
}