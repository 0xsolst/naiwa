#ifndef CHAIN_H
#define CHAIN_H

#include "../merge/merge.h"

// 最大连锁深度（0 级一路合成到 11 级最多 11 次）
#define MAX_CHAIN_DEPTH 11

// 从 start_slot 开始连锁合成，返回连锁次数（不含首次）
int tryChainMerge(Player p[], int max_count, int start_slot);

// 首次合成 + 连锁，返回最终存活槽位；失败 -1
int handleChainMerge(Player p[], int max_count, int idx_a, int idx_b);

#endif