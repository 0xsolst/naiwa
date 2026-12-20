#ifndef MOTION_H
#define MOTION_H

typedef struct{
    float x;
    float y;
}Vector2;
//二维向量

typedef struct{
    int id;//编号
    int level;//等级
    Vector2 pos;//坐标
    Vector2 vel;//速度
    float radius;//半径
    float mass;//质量
    float restitution;//弹性恢复系数
    float angle;//角度
    float angVel;//角速度
    int active;//是否在场
    int merged;//是否已合成
}Player;

typedef struct{
    float left, right, bottom;
    float gravity;
}WorldBounds;

#endif