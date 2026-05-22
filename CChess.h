#pragma once

enum COLOR { BLACK, WHITE }; //棋子只有两种颜色
class CDC;// MFC 前置声明（避免在头文件里引入大头）
class CChess {
    int m_Num{ -1 };         // 序号：-1 表示未使用
    int m_x{ -1 };           // 坐标：-1 表示无效
    int m_y{ -1 };
    COLOR m_Color{ BLACK };  // 默认给一个合法颜色，避免未定义

public:
    CChess() = default;
    void Set(int num, int x, int y, COLOR color); //设置棋子属性
    COLOR GetColor() const { return m_Color; }//获得棋子颜色
    int GetX() const { return m_x; }
    int GetY() const { return m_y; }
    void Show(CDC* pDC);                          //显示棋子
    static int m_dx;                              //棋盘左上角屏幕坐标x
    static int m_dy;                              //棋盘左上角屏幕坐标y
    static double m_d;                            //棋子间距离
};