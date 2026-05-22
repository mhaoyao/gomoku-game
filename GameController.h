#pragma once
#include "CChessManager.h"
#include "LocalAI.h"
#include "CChess.h"   // 为了把逻辑坐标转物理坐标

// 复用你原来 Dlg 里的模式（保持一致，后面人机/联机再扩展）
enum class GameMode { Classic, VsAI, Timed, OnlineRoom };

class GameController
{
public:
    explicit GameController(CChessManager* mgr);

    void StartNewGame(GameMode mode);
    void StopGame();

    // 人类点击落子（物理坐标 point.x/point.y 直接传进来，你的 Add 也是吃物理坐标）
    // 返回值：是否成功落子
    int TryHumanMove(int px, int py); // 0 成功，1没点中，2重复


    // 每秒调用一次（仅 Timed 生效）
    void OnTick1s();

    bool IsRunning() const { return m_running; }
    GameMode GetMode() const { return m_mode; }
    int GetRemainSec() const { return m_remainSec; } // Timed 的每手剩余秒数

private:
    void ResetMoveTimer();
    LocalAI m_ai;
    bool m_expectHumanTurn = true;   // VsAI：true=等人类点棋；false=轮到AI走
    // 逻辑坐标转物理坐标（给 Add 用）
    CPoint LogicToPhys(int lx, int ly) const;
    // AI 走一步
    void MakeAIMoveIfNeeded();

private:
    CChessManager* m_mgr = nullptr;
    GameMode m_mode = GameMode::Classic;
    bool m_running = false;

    static constexpr int kMoveTime = 10;
    int m_remainSec = 0;
};
