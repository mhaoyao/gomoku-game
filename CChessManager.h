#pragma once
#include "CChess.h"
#include <afxwin.h>
#include <vector>

#define MAX_ROWS      15                      //棋盘行数
#define MAX_COLS      15                      //棋盘列数
#define MAX_CHESS     MAX_ROWS*MAX_COLS       //最多落子数
#define WIN_NUM       5                       //赢棋标准（连续五子）

class CChessManager {
    struct Move {
        bool  isPass;
        int   x;
        int   y;
        COLOR color;   // 该步执行时的落子方（或 Pass 方）
    };
    bool IsInside(int x, int y) const;
    void ResetBoard();
    bool CheckDirection(int x, int y, int dx, int dy, COLOR color) const;
    CChess        m_aChess[MAX_CHESS];        //保存落子信息对象数组
    int           m_board[MAX_ROWS][MAX_COLS];   // [y][x]，-1 表示空
    int           m_nChess;                   //已落子的数量
    COLOR         m_Color;                    //当前将要落子的颜色
    std::vector<Move> m_history;
    
public:
    CChessManager();
    ~CChessManager();
    void NewGame(); //开始新的一局
    bool Xy2Xy(int x0, int y0, int& x1, int& y1);     //物理坐标转成逻辑坐标,成功返回true
    int Add(int x, int y);                            //在物理坐标(x,y)处落子，成功返回0，没点中返回1，重复返回2
    void Show(CDC* pDC);                              //显示所有棋子
    bool GameOver();                                  //判断游戏是否结束
    COLOR GetWinner();
    CChess* GetQz(int x, int y);// 非 const：允许外部修改棋子（如果你确实需要）
    const CChess* GetQz(int x, int y) const;// const：只读查询
    bool Undo(int steps = 1);
    void Pass(); 
    COLOR GetTurnColor() const { return m_Color; }          // 当前轮到谁走（下一手）
    bool GetLastMove(int& lx, int& ly) const;               // 最近一次“真正落子”的逻辑坐标
    bool SaveToFile(const CString& filePath) const;
    bool LoadFromFile(const CString& filePath);

};
