#include <math.h>
#include "chain.h"

/**
 * 判断接触：圆心距 <= 半径和 + 1.0f 容差
 */
static int isTouching(const Player* a, const Player* b) {
    float dx = a->pos.x - b->pos.x;
    float dy = a->pos.y - b->pos.y;
    float rsum = a->radius + b->radius + 1.0f;
    return (dx * dx + dy * dy) <= (rsum * rsum);
}

/**
 * 连锁核心：从 start_slot 开始不断找同级邻居合成
 * 跳过 merged==1 的邻居（那是 fruitPair 标记待合成的，由主循环处理）
 */
int tryChainMerge(Player p[], int max_count, int start_slot) {
    if (start_slot < 0 || start_slot >= max_count) return 0;
    if (!p[start_slot].active || p[start_slot].merged) return 0;

    int chain_count = 0;
    int cur_slot = start_slot;

    for (int depth = 0; depth < MAX_CHAIN_DEPTH; depth++) {
        if (!p[cur_slot].active) break;

        int cur_level = p[cur_slot].level;
        int target = -1;

        for (int i = 0; i < max_count; i++) {
            if (i == cur_slot || !p[i].active) continue;
            if (p[i].merged) continue;
            if (p[i].level != cur_level) continue;
            if (isTouching(&p[cur_slot], &p[i])) {
                target = i;
                break;
            }
        }

        if (target == -1) break;

        int new_slot = mergeTwoFruits(p, max_count, cur_slot, target);
        if (new_slot == -1) break;

        chain_count++;
        cur_slot = new_slot;

        // 合成到最高级 11 级，终止
        if (p[cur_slot].level >= MAX_FRUIT_LEVEL) break;
    }

    return chain_count;
}

/**
 * 首次合成 + 自动连锁
 * 允许 idx_a/idx_b 是 merged==1 的球
 * 返回连锁结束后最终存活槽位（不是可能被清空的 first_slot）
 */
int handleChainMerge(Player p[], int max_count, int idx_a, int idx_b) {
    int cur_slot = mergeTwoFruits(p, max_count, idx_a, idx_b);
    if (cur_slot == -1) return -1;

    int chain_count = tryChainMerge(p, max_count, cur_slot);

    if (chain_count == 0) {
        return cur_slot;   // 无连锁，新果还活着
    }

    // 有连锁：cur_slot 可能已被后续合并清空，重新定位最终存活的新果
    // 连锁每成功一次等级 +1，最终等级 = 初始新果等级 + chain_count
    // 初始新果等级在 mergeTwoFruits 里已是 a->level+1，这里从当前活跃果中
    // 找"未 merged 且等级最高"的槽作为最终果（链尾必是最高级）
    int best_slot = -1;
    int best_level = -1;
    for (int i = 0; i < max_count; i++) {
        if (p[i].active == SLOT_OCCUPIED && !p[i].merged &&
            p[i].level > best_level) {
            best_level = p[i].level;
            best_slot = i;
        }
    }
    return best_slot;
}