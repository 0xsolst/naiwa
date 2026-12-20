#ifndef SCORE_H
#define SCORE_H

#include "../merge/merge.h"   // 复用 MAX_FRUIT_LEVEL（=10），等级范围 0~10

// score_array[level] = 该等级水果的得分，level ∈ [0, MAX_FRUIT_LEVEL]
extern int score_array[MAX_FRUIT_LEVEL + 1];
extern int current_score;
extern int highest_score;

void initScoreSystem();
void addScore(int level);

#endif