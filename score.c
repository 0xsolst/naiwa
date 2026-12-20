#include <stdio.h>
#include "score.h"

// score_array[level] 直接代表该等级水果得分
// 等级 0~11 共 MAX_FRUIT_LEVEL+1 = 12 项
int score_array[MAX_FRUIT_LEVEL + 1];

int current_score = 0;
int highest_score = 0;

void initScoreSystem() {
    // 0 级、1 级为基础分
    score_array[0] = 1;
    score_array[1] = 2;
    // 从 2 级起，等于前两级之和 (3,5,8,13...)
    for (int i = 2; i <= MAX_FRUIT_LEVEL; i++) {
        score_array[i] = score_array[i - 1] + score_array[i - 2];
    }
    current_score = 0;
}

void addScore(int level) {
    // 0 级也是合法水果，范围 0 ~ MAX_FRUIT_LEVEL
    if (level < 0 || level > MAX_FRUIT_LEVEL) {
        return;
    }

    int gained_score = score_array[level];
    current_score += gained_score;

    if (current_score > highest_score) {
        highest_score = current_score;
    }
}