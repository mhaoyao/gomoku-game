#include "pch.h"
#include "CChessManager.h"
#include <cmath>
#include <fstream>

CChessManager::CChessManager()
    : m_nChess(0),
    m_Color(BLACK)
{
    ResetBoard();
}

CChessManager::~CChessManager() {
}

void CChessManager::ResetBoard()
{
    for (int y = 0; y < MAX_ROWS; ++y)
        for (int x = 0; x < MAX_COLS; ++x)
            m_board[y][x] = -1;
}

bool CChessManager::IsInside(int x, int y) const
{
    return x >= 0 && x < MAX_COLS && y >= 0 && y < MAX_ROWS;
}

void CChessManager::NewGame()
{
    m_nChess = 0;
    m_Color = BLACK;
    m_history.clear();
    ResetBoard();
}

bool CChessManager::Xy2Xy(int x0, int y0, int& x1, int& y1) {
    int x, y;
    // 遍历15x15棋盘所有逻辑坐标（0~14）
    for (int i = 0; i < 15; i++)
        for (int j = 0; j < 15; j++) {
            // 计算每个逻辑坐标对应的物理坐标（和CChess::Show一致）
            x = (int)std::lround(CChess::m_dx + (i + 0.5) * CChess::m_d);
            y = (int)std::lround(CChess::m_dy + (j + 0.5) * CChess::m_d);
            // 计算点击区域半径（棋子大小的45%，避免点到格子间隙）
            int r = (int)(CChess::m_d * 0.45);
            if (r < 10) r = 10;
            if (r > 18) r = 18;
            // 判断鼠标点击的物理坐标是否在该逻辑坐标的棋子范围内
            if (sqrt((x - x0) * (x - x0) + (y - y0) * (y - y0)) < r) {
                x1 = i, y1 = j;
                return true;
            }
        }
    return false;
}

int CChessManager::Add(int x, int y)
{
    int x1, y1;

    if (!Xy2Xy(x, y, x1, y1))
        return 1;

    if (m_board[y1][x1] != -1)
        return 2;

    m_aChess[m_nChess].Set(m_nChess, x1, y1, m_Color);
    m_board[y1][x1] = m_nChess;

    m_history.push_back({ false, x1, y1, m_Color });

    ++m_nChess;
    m_Color = (m_Color == WHITE) ? BLACK : WHITE;

    return 0;
}

void CChessManager::Show(CDC* pDC) {
    for (int i = 0; i < m_nChess; i++)
        m_aChess[i].Show(pDC);
}
CChess* CChessManager::GetQz(int x, int y)
{
    if (!IsInside(x, y))
        return nullptr;

    int idx = m_board[y][x];
    if (idx < 0 || idx >= m_nChess)
        return nullptr;

    return &m_aChess[idx];
}

const CChess* CChessManager::GetQz(int x, int y) const
{
    if (!IsInside(x, y))
        return nullptr;

    int idx = m_board[y][x];
    if (idx < 0 || idx >= m_nChess)
        return nullptr;

    return &m_aChess[idx];
}

bool CChessManager::CheckDirection(int x, int y, int dx, int dy, COLOR color) const
{
    int count = 1;

    for (int step = 1; step < WIN_NUM; ++step)
    {
        int nx = x + dx * step;
        int ny = y + dy * step;
        const CChess* p = GetQz(nx, ny);
        if (!p || p->GetColor() != color)
            break;
        ++count;
    }

    for (int step = 1; step < WIN_NUM; ++step)
    {
        int nx = x - dx * step;
        int ny = y - dy * step;
        const CChess* p = GetQz(nx, ny);
        if (!p || p->GetColor() != color)
            break;
        ++count;
    }

    return count >= WIN_NUM;
}



bool CChessManager::GetLastMove(int& lx, int& ly) const
{
    for (int i = (int)m_history.size() - 1; i >= 0; --i)
    {
        if (!m_history[i].isPass)
        {
            lx = m_history[i].x;
            ly = m_history[i].y;
            return true;
        }
    }
    return false;
}

bool CChessManager::GameOver()
{
    int lx, ly;
    if (!GetLastMove(lx, ly))
        return false;

    const CChess* pLast = GetQz(lx, ly);
    if (!pLast)
        return false;

    COLOR color = pLast->GetColor();

    return CheckDirection(lx, ly, 1, 0, color)   // 横向
        || CheckDirection(lx, ly, 0, 1, color)   // 纵向
        || CheckDirection(lx, ly, 1, 1, color)   // 主对角
        || CheckDirection(lx, ly, 1, -1, color); // 副对角
}


bool CChessManager::Undo(int steps)
{
    if (steps < 1) steps = 1;
    if ((int)m_history.size() <= 0) return false;
    if (steps > (int)m_history.size()) steps = (int)m_history.size();

    for (int k = 0; k < steps; ++k)
    {
        Move last = m_history.back();
        m_history.pop_back();

        m_Color = last.color;

        if (!last.isPass)
        {
            if (IsInside(last.x, last.y))
                m_board[last.y][last.x] = -1;

            if (m_nChess > 0)
                --m_nChess;
        }
    }
    return true;
}


void CChessManager::Pass()
{
    // 记录一步（跳过）
    m_history.push_back({ true, -1, -1, m_Color });

    // 换手
    m_Color = (m_Color == WHITE) ? BLACK : WHITE;
}

COLOR CChessManager::GetWinner() {
    for (int i = (int)m_history.size() - 1; i >= 0; --i) {
        if (!m_history[i].isPass) return m_history[i].color;
    }
    return BLACK;
}

bool CChessManager::SaveToFile(const CString& filePath) const
{
#ifdef UNICODE
    std::wofstream ofs(filePath);
#else
    std::ofstream ofs(filePath);
#endif
    if (!ofs.is_open())
        return false;

    // 第一行：已落子数、当前轮到谁、历史记录数
    ofs << m_nChess << L' ' << (int)m_Color << L' ' << (int)m_history.size() << L'\n';

    // 第二部分：保存所有棋子
    for (int i = 0; i < m_nChess; ++i)
    {
        ofs << m_aChess[i].GetX() << L' '
            << m_aChess[i].GetY() << L' '
            << (int)m_aChess[i].GetColor() << L'\n';
    }

    // 第三部分：保存历史记录（为了恢复后还能悔棋）
    for (const auto& mv : m_history)
    {
        ofs << (int)mv.isPass << L' '
            << mv.x << L' '
            << mv.y << L' '
            << (int)mv.color << L'\n';
    }

    return true;
}

bool CChessManager::LoadFromFile(const CString& filePath)
{
#ifdef UNICODE
    std::wifstream ifs(filePath);
#else
    std::ifstream ifs(filePath);
#endif
    if (!ifs.is_open())
        return false;

    int chessCount = 0;
    int color = 0;
    int historyCount = 0;

    ifs >> chessCount >> color >> historyCount;
    if (!ifs.good())
        return false;

    if (chessCount < 0 || chessCount > MAX_CHESS)
        return false;

    m_nChess = 0;
    m_history.clear();
    m_Color = (COLOR)color;
    ResetBoard();

    for (int i = 0; i < chessCount; ++i)
    {
        int x, y, c;
        ifs >> x >> y >> c;
        if (!ifs.good())
            return false;

        if (!IsInside(x, y))
            return false;

        if (m_board[y][x] != -1)
            return false;

        m_aChess[i].Set(i, x, y, (COLOR)c);
        m_board[y][x] = i;
    }
    m_nChess = chessCount;

    for (int i = 0; i < historyCount; ++i)
    {
        Move mv;
        int isPass = 0;
        int c = 0;

        ifs >> isPass >> mv.x >> mv.y >> c;
        if (!ifs.good())
            return false;

        mv.isPass = (isPass != 0);
        mv.color = (COLOR)c;
        m_history.push_back(mv);
    }

    return true;
}


