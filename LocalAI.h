#pragma once
#include "CChessManager.h"

struct AIMove { int lx = 0, ly = 0; };

class LocalAI {
public:
    bool GetMove(const CChessManager& mgr, AIMove& outMove) const;

private:
    static constexpr int N = 15;

    // 从 mgr 拷贝成轻量棋盘：-1空，0黑，1白
    void BuildBoard(const CChessManager& mgr, int b[N][N]) const;

    bool IsEmptyB(const int b[N][N], int x, int y) const;

    // 判断在 b 上 color(0/1) 落子 (x,y) 是否成五
    bool IsWinAfterMove(int b[N][N], int x, int y, int color) const;

    // 生成候选点（只取已有子附近 radius 格的空位）
    void GenCandidates(const int b[N][N], int radius, std::vector<CPoint>& out) const;

    // 单点形势评分：落在 (x,y) 对 color 的进攻价值
    int ScorePoint(const int b[N][N], int x, int y, int color) const;

    // 从 (x,y) 沿 (dx,dy) 统计连续子与两端空
    void CountLine(const int b[N][N], int x, int y, int color, int dx, int dy,
        int& outCount, int& outOpenEnds) const;
};
