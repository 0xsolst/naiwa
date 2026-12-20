#ifndef MERGE_H
#define MERGE_H

/* 统一的 Vector2 / Player 定义在 motion.h，这里不再重复定义 */
#include "../../motion.h"

#define MAX_FRUIT_LEVEL 10        // 最高等级：10 = 奶蛙（等级范围 0 ~ 10，共 11 级）
#define MAX_FRUITS 128

#define SLOT_EMPTY 0
#define SLOT_OCCUPIED 1

extern void addScore(int level);

// 合成两个同级水果，生成 level+1 的新果；允许入参 merged==1
int mergeTwoFruits(Player p[], int max_count, int idx_a, int idx_b);

#endif
