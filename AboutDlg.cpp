// AboutDlg.cpp
#include "pch.h"
#include "framework.h"
#include "FiveInARow.h"
#include "AboutDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
	m_title = L"五子棋";

	m_introTitle = L"游戏介绍";
	m_introBody =
		L"五子棋的棋具与围棋通用，是起源于中国上古时代的传统黑白棋种之一，主要流行于华人和汉字文化圈的国家以及欧美一些地区，是世界上最古老的棋之一。五子棋容易上手，老少皆宜，而且趣味横生，引人入胜；不仅能增强思维能力，提高智力，而且富含哲理，有助于修身养性。";

	m_ruleTitle = L"游戏规则";
	m_ruleBody =
		L"五子棋在15×15的棋盘上进行。\r\n"
		L"黑棋先行，玩家轮流在空的交叉点放置自己颜色的棋子。\r\n"
		L"获胜者是第一个在水平、垂直或对角线方向形成五个连续棋子的玩家。\r\n"
		L"棋子一旦落下就不能移动或移除。";

	m_strategyTitle = L"基本策略";
	m_strategyBody =
		L"攻击与防守：在防守对手威胁的同时，始终寻找创造威胁的机会。\r\n"
		L"中心控制：棋盘中央提供更多在多个方向创造胜利线的机会。\r\n"
		L"连接棋子：尽可能保持棋子连接以创造多重威胁。\r\n"
		L"识别模式：学会识别常见模式，如“活四”（两端都有空位的四子连线）等，这些都是强大的威胁。";
}


void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BOOL CAboutDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 背景图
	m_bmpBg.LoadBitmap(IDB_ABOUT_BG);

	SetWindowPos(nullptr, 0, 0, 620, 1115, SWP_NOMOVE | SWP_NOZORDER);

	LOGFONT lf{};

	// 大标题字体
	GetFont()->GetLogFont(&lf);
	wcscpy_s(lf.lfFaceName, L"等线");
	lf.lfHeight = -50;
	lf.lfWeight = FW_BOLD;
	m_fontTitle.CreateFontIndirect(&lf);

	// 二级标题字体
	GetFont()->GetLogFont(&lf);
	wcscpy_s(lf.lfFaceName, L"等线");
	lf.lfHeight = -34;
	lf.lfWeight = FW_BOLD;
	m_fontSection.CreateFontIndirect(&lf);

	// 正文字体
	GetFont()->GetLogFont(&lf);
	wcscpy_s(lf.lfFaceName, L"等线");
	lf.lfHeight = -30;
	lf.lfWeight = FW_NORMAL;
	m_fontBody.CreateFontIndirect(&lf);

	return TRUE;
}


BOOL CAboutDlg::OnEraseBkgnd(CDC* pDC)
{
	return TRUE; // 不擦背景，全部交给 OnPaint 画（防闪烁）
}

void CAboutDlg::OnPaint()
{
	CPaintDC dc(this);

	CRect rcClient;
	GetClientRect(&rcClient);

	// 画背景位图铺满
	if (m_bmpBg.GetSafeHandle())
	{
		CDC memDC;
		memDC.CreateCompatibleDC(&dc);

		BITMAP bm{};
		m_bmpBg.GetBitmap(&bm);

		CBitmap* oldBmp = memDC.SelectObject(&m_bmpBg);

		dc.StretchBlt(0, 0, rcClient.Width(), rcClient.Height(),
			&memDC, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);

		memDC.SelectObject(oldBmp);
	}
	else
	{
		dc.FillSolidRect(&rcClient, RGB(245, 245, 245));
	}

	int oldBk = dc.SetBkMode(TRANSPARENT);
	COLORREF oldColor = dc.SetTextColor(RGB(30, 30, 30));

	// ===== 1) 大标题 =====
	CRect rcTitle = rcClient;
	rcTitle.DeflateRect(20, 20, 20, 0);
	rcTitle.bottom = rcTitle.top + 70;

	CFont* oldFont = dc.SelectObject(&m_fontTitle);
	dc.DrawText(m_title, &rcTitle, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	// 内容区域
	int left = 34;
	int right = rcClient.Width() - 34;
	int y = rcTitle.bottom + 28;

	// 一个小工具：画一段文字并自动计算高度
	auto DrawBlock = [&](const CString& text, CFont* pFont, COLORREF color, bool isCenter, int extraBottom)
		{
			dc.SelectObject(pFont);
			dc.SetTextColor(color);

			CRect rc(left, y, right, y + 1);
			UINT calcFmt = isCenter
				? (DT_CENTER | DT_TOP | DT_WORDBREAK | DT_CALCRECT)
				: (DT_LEFT | DT_TOP | DT_WORDBREAK | DT_CALCRECT);

			dc.DrawText(text, &rc, calcFmt);

			UINT drawFmt = isCenter
				? (DT_CENTER | DT_TOP | DT_WORDBREAK)
				: (DT_LEFT | DT_TOP | DT_WORDBREAK);

			dc.DrawText(text, &rc, drawFmt);

			y = rc.bottom + extraBottom;
		};

	// ===== 2) 游戏介绍 =====
	DrawBlock(m_introTitle, &m_fontSection, RGB(20, 20, 20), false, 10);
	DrawBlock(m_introBody, &m_fontBody, RGB(45, 45, 45), false, 22);

	// ===== 3) 游戏规则 =====
	DrawBlock(m_ruleTitle, &m_fontSection, RGB(20, 20, 20), false, 10);
	DrawBlock(m_ruleBody, &m_fontBody, RGB(45, 45, 45), false, 22);

	// ===== 4) 基本策略 =====
	DrawBlock(m_strategyTitle, &m_fontSection, RGB(20, 20, 20), false, 10);
	DrawBlock(m_strategyBody, &m_fontBody, RGB(45, 45, 45), false, 10);

	// 还原现场
	dc.SelectObject(oldFont);
	dc.SetTextColor(oldColor);
	dc.SetBkMode(oldBk);
}


BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()
