#include "pch.h"
#include "CChess.h"
#include "resource.h"
#include <cmath>

//初始化棋盘信息
int CChess::m_dx = 271;                
int CChess::m_dy = 68;                 
double CChess::m_d = 36.5;              

void CChess::Set(int num, int x, int y, COLOR color) {
    m_Num = num;                        //设置落子序号
    m_x = x;                            //设置落子逻辑坐标x
    m_y = y;                            //设置落子逻辑坐标y
    m_Color = color;                    //设置落子颜色
}

void CChess::Show(CDC* pDC)
{
    // 静态缓存：程序运行期间只加载一次
    static bool s_loaded = false;
    static CBitmap s_bmpMask;
    static CBitmap s_bmpWhite;
    static CBitmap s_bmpBlack;

    if (!s_loaded)
    {
        s_bmpMask.LoadBitmap(IDB_BITMAP_MASK);
        s_bmpWhite.LoadBitmap(IDB_BITMAP_BZ);
        s_bmpBlack.LoadBitmap(IDB_BITMAP_HZ);
        s_loaded = true;
    }

    CBitmap* pBmpQz = (m_Color == WHITE) ? &s_bmpWhite : &s_bmpBlack;

    BITMAP bm{};
    pBmpQz->GetObject(sizeof(BITMAP), &bm);

    CDC dcMask;
    dcMask.CreateCompatibleDC(pDC);
    CBitmap* pOldBitmapMask = dcMask.SelectObject(&s_bmpMask);

    CDC dcChess;
    dcChess.CreateCompatibleDC(pDC);
    CBitmap* pOldBitmapQz = dcChess.SelectObject(pBmpQz);

    // 逻辑坐标 -> 像素中心点
    int cx = (int)std::lround(m_dx + (m_x + 0.5) * m_d);
    int cy = (int)std::lround(m_dy + (m_y + 0.5) * m_d);

    // 中心点 -> 位图左上角
    int left = cx - bm.bmWidth / 2;
    int top = cy - bm.bmHeight / 2;

    // 掩码 + 图像
    pDC->BitBlt(left, top, bm.bmWidth, bm.bmHeight, &dcMask, 0, 0, SRCAND);
    pDC->BitBlt(left, top, bm.bmWidth, bm.bmHeight, &dcChess, 0, 0, SRCPAINT);

    dcChess.SelectObject(pOldBitmapQz);
    dcMask.SelectObject(pOldBitmapMask);
}
