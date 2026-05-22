#include "pch.h"
#include "LocalAI.h"
#include <vector>
#include <algorithm>

static inline int ToIntColor(COLOR c) { return (c == BLACK) ? 0 : 1; }

void LocalAI::BuildBoard(const CChessManager& mgr, int b[N][N]) const {
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            auto q = mgr.GetQz(x, y);
            if (!q) b[y][x] = -1;
            else    b[y][x] = (q->GetColor() == BLACK) ? 0 : 1;
        }
}

bool LocalAI::IsEmptyB(const int b[N][N], int x, int y) const {
    return x >= 0 && x < N && y >= 0 && y < N && b[y][x] == -1;
}

void LocalAI::CountLine(const int b[N][N], int x, int y, int color, int dx, int dy,
    int& outCount, int& outOpenEnds) const
{
    // 注意：这里假设 (x,y) 已经放了 color
    int cnt = 1;
    int open = 0;

    // 正向
    int nx = x + dx, ny = y + dy;
    while (nx >= 0 && nx < N && ny >= 0 && ny < N && b[ny][nx] == color) { cnt++; nx += dx; ny += dy; }
    if (nx >= 0 && nx < N && ny >= 0 && ny < N && b[ny][nx] == -1)  open++;

    // 反向
    nx = x - dx; ny = y - dy;
    while (nx >= 0 && nx < N && ny >= 0 && ny < N && b[ny][nx] == color) { cnt++; nx -= dx; ny -= dy; }
    if (nx >= 0 && nx < N && ny >= 0 && ny < N && b[ny][nx] == -1) open++;

    outCount = cnt;
    outOpenEnds = open;
}

bool LocalAI::IsWinAfterMove(int b[N][N], int x, int y, int color) const {
    b[y][x] = color;
    const int dirs[4][2] = { {1,0},{0,1},{1,1},{1,-1} };
    for (auto& d : dirs) {
        int cnt, open;
        CountLine(b, x, y, color, d[0], d[1], cnt, open);
        if (cnt >= 5) { b[y][x] = -1; return true; }
    }
    b[y][x] = -1;
    return false;
}

void LocalAI::GenCandidates(const int b[N][N], int radius, std::vector<CPoint>& out) const {
    out.clear();
    bool hasStone = false;

    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x)
        if (b[y][x] != -1) { hasStone = true; break; }

    if (!hasStone) { out.push_back(CPoint(7, 7)); return; }

    bool mark[N][N] = {};
    for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) if (b[y][x] != -1) {
        for (int dy = -radius; dy <= radius; ++dy)
            for (int dx = -radius; dx <= radius; ++dx) {
                int nx = x + dx, ny = y + dy;
                if (nx < 0 || nx >= N || ny < 0 || ny >= N) continue;
                if (b[ny][nx] == -1 && !mark[ny][nx]) {
                    mark[ny][nx] = true;
                    out.push_back(CPoint(nx, ny));
                }
            }
    }
}

int LocalAI::ScorePoint(const int b0[N][N], int x, int y, int color) const {
    // 在副本上落子计分
    int b[N][N];
    memcpy(b, b0, sizeof(b));
    b[y][x] = color;

    // 形状映射（你可以继续调参）
    auto lineScore = [](int cnt, int open)->int {
        if (cnt >= 5) return 1000000;
        if (cnt == 4 && open == 2) return 100000; // 活四
        if (cnt == 4 && open == 1) return 10000;  // 冲四
        if (cnt == 3 && open == 2) return 2000;   // 活三
        if (cnt == 3 && open == 1) return 500;    // 眠三
        if (cnt == 2 && open == 2) return 200;    // 活二
        if (cnt == 2 && open == 1) return 50;
        return 0;
        };

    const int dirs[4][2] = { {1,0},{0,1},{1,1},{1,-1} };
    int s = 0;
    for (auto& d : dirs) {
        int cnt, open;
        CountLine(b, x, y, color, d[0], d[1], cnt, open);
        s += lineScore(cnt, open);
    }
    return s;
}

bool LocalAI::GetMove(const CChessManager& mgr, AIMove& outMove) const
{
    int b[N][N];
    BuildBoard(mgr, b);

    int my = ToIntColor(mgr.GetTurnColor());          // 轮到 AI 走的颜色
    int opp = 1 - my;

    std::vector<CPoint> cand;
    GenCandidates(b, /*radius=*/2, cand);

    // 1) 必杀：我方下一手成五
    for (auto& p : cand)
        if (IsWinAfterMove(b, p.x, p.y, my)) { outMove = { p.x,p.y }; return true; }

    // 2) 必防：对手下一手成五
    for (auto& p : cand)
        if (IsWinAfterMove(b, p.x, p.y, opp)) { outMove = { p.x,p.y }; return true; }

    // 3) 评分选择（进攻 + 防守威胁）
    int bestScore = -1;
    CPoint best = cand[0];

    for (auto& p : cand) {
        int sMy = ScorePoint(b, p.x, p.y, my);
        int sOpp = ScorePoint(b, p.x, p.y, opp);
        int s = sMy + (int)(1.2 * sOpp);
        if (s > bestScore) { bestScore = s; best = p; }
    }

    outMove = { best.x, best.y };
    return true;
}
