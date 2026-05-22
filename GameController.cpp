#include "pch.h"   // 如果你工程没有 pch，就改成 #include "stdafx.h" 或者删掉
#include "GameController.h"
#include <cmath>
GameController::GameController(CChessManager* mgr)
    : m_mgr(mgr)
{
}

void GameController::ResetMoveTimer()
{
    m_remainSec = kMoveTime;
}

void GameController::StartNewGame(GameMode mode)
{
    m_mode = mode;
    m_running = true;

    if (m_mgr) m_mgr->NewGame();

    if (m_mode == GameMode::Timed)
        ResetMoveTimer();
    else
        m_remainSec = 0;
    // VsAI：默认人类先手（黑）
    m_expectHumanTurn = true;


}

void GameController::StopGame()
{
    m_running = false;
}

int GameController::TryHumanMove(int px, int py)
{
    if (!m_running || !m_mgr) return 1;

    // VsAI：不允许“AI回合”时人乱点
    if (m_mode == GameMode::VsAI && !m_expectHumanTurn)
        return 1;

    int r = m_mgr->Add(px, py);
    if (r != 0) return r;

    // Timed：人成功落子才重置倒计时
    if (m_mode == GameMode::Timed)
        ResetMoveTimer();

    if (m_mgr->GameOver())
    {
        m_running = false;
        return 0;
    }

    // VsAI：人走完轮到 AI
    if (m_mode == GameMode::VsAI)
    {
        m_expectHumanTurn = false;
        MakeAIMoveIfNeeded(); // AI 立即走一步
        // AI 走完如果结束，m_running 会在里面置 false
    }

    return 0;
}



void GameController::OnTick1s()
{
    if (!m_running || !m_mgr) return;
    if (m_mode != GameMode::Timed) return;

    m_remainSec--;

    if (m_remainSec <= 0)
    {
        // 超时：跳过 + 重置
        m_mgr->Pass();
        ResetMoveTimer();
    }
}
CPoint GameController::LogicToPhys(int lx, int ly) const
{
    // 跟 CChessManager::Xy2Xy 使用的中心点计算保持一致
    int px = (int)std::lround(CChess::m_dx + (lx + 0.5) * CChess::m_d);
    int py = (int)std::lround(CChess::m_dy + (ly + 0.5) * CChess::m_d);
    return CPoint(px, py);
}

void GameController::MakeAIMoveIfNeeded()
{
    if (!m_running || !m_mgr) return;
    if (m_mode != GameMode::VsAI) return;
    if (m_expectHumanTurn) return;      // 还轮不到AI
    if (m_mgr->GameOver()) { m_running = false; return; }

    AIMove mv;
    if (!m_ai.GetMove(*m_mgr, mv))
        return; // 满盘

    CPoint p = LogicToPhys(mv.lx, mv.ly);

    // 这里 Add 理论上必定成功（因为我们挑的是空位），失败就不走
    int r = m_mgr->Add(p.x, p.y);
    if (r == 0)
    {
        if (m_mgr->GameOver())
            m_running = false;
    }

    // AI 走完轮到人
    m_expectHumanTurn = true;
}
