
// FiveInARowDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "FiveInARow.h"
#include "FiveInARowDlg.h"
#include "afxdialogex.h"
#include "AboutDlg.h"
#include <cmath>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CFiveInARowDlg::CFiveInARowDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_FIVEINAROW_DIALOG, pParent)
	, m_controller(&m_Manager)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CFiveInARowDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CFiveInARowDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_LBUTTONUP()
	ON_WM_TIMER()
	ON_WM_SIZE()
	ON_WM_GETMINMAXINFO()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

// CFiveInARowDlg 消息处理程序
BOOL CFiveInARowDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO: 在此添加额外的初始化代码
	// 允许拖拽缩放 + 最大化
	ModifyStyle(0, WS_THICKFRAME | WS_MAXIMIZEBOX);

	SetWindowPos(NULL, 0, 0, 1536,1152 , SWP_NOZORDER | SWP_NOMOVE);
	//m_FontUI.CreatePointFont(240, L"等线", NULL);      
	//m_FontSmall.CreatePointFont(160, L"等线", NULL);   
	//m_FontTimer.CreatePointFont(250, L"Segoe UI Semibold", NULL);
	//m_FontOver.CreatePointFont(480, L"等线", NULL);
	UpdateLayout();
	m_uiState = UIState::Menu;

	// 主题 0：当前默认主题
	m_menuBgIds[0] = IDB_BITMAP_BK;
	m_gameBgIds[0] = IDB_BK_Game;
	m_bgThemeNames[0] = L"默认背景";

	// 主题 1
	m_menuBgIds[1] = IDB_BK_MENU_2;
	m_gameBgIds[1] = IDB_BK_GAME_2;
	m_bgThemeNames[1] = L"竹林背景";

	// 主题 2
	m_menuBgIds[2] = IDB_BK_MENU_3;
	m_gameBgIds[2] = IDB_BK_GAME_3;
	m_bgThemeNames[2] = L"雪地背景";

	// 默认加载第 0 套
	LoadBackgroundTheme(0);
	return TRUE;
}

void CFiveInARowDlg::OnGetMinMaxInfo(MINMAXINFO* lpMMI)
{
	CDialogEx::OnGetMinMaxInfo(lpMMI);

	// 演示用
	lpMMI->ptMinTrackSize.x = 900;
	lpMMI->ptMinTrackSize.y = 650;
}

void CFiveInARowDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

	// 窗口还没创建完成时 cx/cy 可能为 0，直接跳过
	if (cx <= 0 || cy <= 0) return;
	UpdateLayout();
	HidePopup();
	Invalidate(FALSE); // 触发重绘
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CFiveInARowDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CFiveInARowDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	// 1) Overlay 优先：显示浮层时只响应两个按钮
	if (m_showOverlay)
	{
		if (m_rcBtnPlayAgain.PtInRect(point))
		{
			m_controller.StartNewGame(m_mode);

			KillTimer(1);
			if (m_mode == GameMode::Timed)
				SetTimer(1, 1000, NULL);

			m_showOverlay = false;
			m_csOverText.Empty();
			Invalidate(FALSE);
			return;
		}

		if (m_rcBtnBackToMenu.PtInRect(point))
		{
			KillTimer(1);
			m_controller.StopGame();

			m_uiState = UIState::Menu;
			m_showOverlay = false;
			m_csOverText.Empty();

			Invalidate(FALSE);
			return;
		}

		// 点在浮层其它区域：不穿透
		return;
	}

	// 2) 自定义弹窗优先
	if (m_showPopup)
	{
		if (HandlePopupClick(point))
			return;
	}

	// 3) 菜单页：只处理菜单按钮，点空白处直接无事发生
	if (m_uiState == UIState::Menu)
	{
		if (NewGame(point))
			return;

		if (About(point))
			return;

		if (m_rcModeBtn.PtInRect(point))
		{
			ShowPopup(PopupKind::Mode, m_rcModeBtn);
			Invalidate(FALSE);
			return;
		}

		if (m_rcBgBtn.PtInRect(point))
		{
			ShowPopup(PopupKind::Background, m_rcBgBtn);
			Invalidate(FALSE);
			return;
		}

		// 关键：菜单页点空白处，直接结束，不再往下穿透
		return;
	}

	// 4) 游戏页按钮
	if (m_uiState == UIState::InGame)
	{
		if (m_rcBtnBack.PtInRect(point))
		{
			KillTimer(1);
			m_controller.StopGame();

			m_uiState = UIState::Menu;
			m_showOverlay = false;
			m_csOverText.Empty();

			Invalidate(FALSE);
			return;
		}

		if (m_rcBtnUndo.PtInRect(point))
		{
			int undoSteps = (m_mode == GameMode::VsAI) ? 2 : 1;
			m_Manager.Undo(undoSteps);

			m_showOverlay = false;
			m_csOverText.Empty();

			Invalidate(FALSE);
			return;
		}

		if (m_rcBtnRestart.PtInRect(point))
		{
			m_controller.StartNewGame(m_mode);

			KillTimer(1);
			if (m_mode == GameMode::Timed)
				SetTimer(1, 1000, NULL);

			m_showOverlay = false;
			m_csOverText.Empty();

			Invalidate(FALSE);
			return;
		}

		if (m_rcBtnSave.PtInRect(point))
		{
			CString filePath = L"save.txt";
			if (m_Manager.SaveToFile(filePath))
				MessageBox(L"存盘成功！", L"提示", MB_OK | MB_ICONINFORMATION);
			else
				MessageBox(L"存盘失败！", L"错误", MB_OK | MB_ICONERROR);
			return;
		}

		if (m_rcBtnLoad.PtInRect(point))
		{
			CString filePath = L"save.txt";
			if (m_Manager.LoadFromFile(filePath))
			{
				m_showOverlay = false;
				m_csOverText.Empty();

				m_uiState = UIState::InGame;

				KillTimer(1);
				if (m_mode == GameMode::Timed)
					SetTimer(1, 1000, NULL);

				Invalidate(FALSE);
				MessageBox(L"恢复成功！", L"提示", MB_OK | MB_ICONINFORMATION);
			}
			else
			{
				MessageBox(L"恢复失败！可能没有存档文件。", L"错误", MB_OK | MB_ICONERROR);
			}
			return;
		}
	}

	// 5) 游戏已经结束时，阻止继续落子
	if (!m_controller.IsRunning())
	{
		MessageBox(L"本局已结束，请点击“退出”返回首页。", L"提示", MB_OK | MB_ICONINFORMATION);
		return;
	}

	// 6) 正常落子
	int r = m_controller.TryHumanMove(point.x, point.y);
	if (r == 0)
	{
		PlayDropSound();
		Invalidate(FALSE);

		if (!m_controller.IsRunning())
		{
			if (m_controller.GetMode() == GameMode::Timed)
				KillTimer(1);

			if (m_Manager.GetWinner() == WHITE)
				m_csOverText = L"白方胜！";
			else
				m_csOverText = L"黑方胜！";

			m_showOverlay = true;
			Invalidate(FALSE);
			UpdateWindow();
		}
	}
	else if (r == 1)
	{
		MessageBox(L"请在棋盘交叉点落子！", L"提示", MB_OK | MB_ICONINFORMATION);
	}
	else if (r == 2)
	{
		MessageBox(L"不可以重复落子！", L"提示", MB_OK | MB_ICONINFORMATION);
	}

	CDialogEx::OnLButtonUp(nFlags, point);
}


bool CFiveInARowDlg::NewGame(const CPoint& pt)
{
	if (m_uiState != UIState::Menu) return false;

	if (m_rcStartBtn.PtInRect(pt))
	{
		m_uiState = UIState::InGame;

		// 交给 controller 开局（会 NewGame + 初始化倒计时）
		m_controller.StartNewGame(m_mode);

		// 定时器只在 Timed 模式启用
		KillTimer(1);
		if (m_mode == GameMode::Timed)
			SetTimer(1, 1000, NULL);
		m_showOverlay = false;
		m_csOverText.Empty();

		Invalidate(FALSE);
		return true;
	}
	return false;
}

bool CFiveInARowDlg::About(const CPoint& pt)
{
	if (m_uiState != UIState::Menu) return false;

	if (m_rcAboutBtn.PtInRect(pt))
	{
		CAboutDlg dlg;
		dlg.DoModal();
		return true;
	}
	return false;
}

void CFiveInARowDlg::PlayDropSound()
{
	PlaySound(L".\\res\\drop.wav", NULL, SND_FILENAME | SND_ASYNC);//SND_FILENAME：表示你传入的是文件路径,SND_ASYNC：异步播放，不会卡住界面

}

void CFiveInARowDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

void CFiveInARowDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 1)
	{
		if (IsGameActive() && m_controller.GetMode() == GameMode::Timed)
		{
			m_controller.OnTick1s();//逻辑层走一秒（减少剩余时间/判断超时等）
			Invalidate(FALSE);
		}
	}
	CDialogEx::OnTimer(nIDEvent);
}

BOOL CFiveInARowDlg::OnEraseBkgnd(CDC* pDC)
{
	return TRUE; // 不擦背景，避免闪烁
}

void CFiveInARowDlg::LoadBackgroundTheme(int index)
{
	if (index < 0 || index >= kBgThemeCount)
		return;

	m_bgThemeIndex = index;
	m_bgThemeText = m_bgThemeNames[index];

	// 先释放旧位图，避免 GDI 资源泄漏
	if (m_bmpMenu.GetSafeHandle())
		m_bmpMenu.DeleteObject();

	if (m_bmpGame.GetSafeHandle())
		m_bmpGame.DeleteObject();

	// 加载菜单背景
	m_bmpMenu.LoadBitmap(m_menuBgIds[index]);
	m_bmpMenu.GetObject(sizeof(BITMAP), &m_bmMenu);

	// 加载游戏背景
	m_bmpGame.LoadBitmap(m_gameBgIds[index]);
	m_bmpGame.GetObject(sizeof(BITMAP), &m_bmGame);
}

CString CFiveInARowDlg::GetPopupItemText(int index) const
{
	if (m_popupKind == PopupKind::Mode)
	{
		switch (index)
		{
		case 0: return L"经典模式";
		case 1: return L"人机对战";
		case 2: return L"限时模式";
		default: return L"";
		}
	}

	if (m_popupKind == PopupKind::Background)
	{
		switch (index)
		{
		case 0: return L"默认背景";
		case 1: return L"竹林背景";
		case 2: return L"雪地背景";
		default: return L"";
		}
	}

	return L"";
}

void CFiveInARowDlg::ShowPopup(PopupKind kind, const CRect& anchorBtn)
{
	m_popupKind = kind;
	m_showPopup = true;

	auto S = [&](int px) { return (int)std::lround(px * m_scale); };

	CRect rcClient;
	GetClientRect(&rcClient);

	const int panelW = S(300);     // 整个弹窗宽度：想更大就改这里
	const int itemH = S(64);       // 每一项高度：想更大就改这里
	const int padX = S(16);
	const int padY = S(12);
	const int itemGap = S(6);
	const int sideGap = S(12);

	int panelH = padY * 2 + itemH * kPopupItemCount + itemGap * (kPopupItemCount - 1);

	int left = anchorBtn.right + sideGap;
	int top = anchorBtn.top;

	// 右侧放不下，就放到按钮左侧
	if (left + panelW > rcClient.right - S(10))
		left = anchorBtn.left - sideGap - panelW;

	// 再不行就贴着右边界
	if (left < S(10))
		left = rcClient.right - S(10) - panelW;

	// 下边放不下就上移
	if (top + panelH > rcClient.bottom - S(10))
		top = rcClient.bottom - S(10) - panelH;

	if (top < S(10))
		top = S(10);

	m_rcPopupPanel = CRect(left, top, left + panelW, top + panelH);

	int itemLeft = left + padX;
	int itemRight = left + panelW - padX;
	int y = top + padY;

	for (int i = 0; i < kPopupItemCount; ++i)
	{
		m_rcPopupItems[i] = CRect(itemLeft, y, itemRight, y + itemH);
		y += itemH + itemGap;
	}
}

void CFiveInARowDlg::HidePopup()
{
	m_showPopup = false;
	m_popupKind = PopupKind::None;
}

bool CFiveInARowDlg::HandlePopupClick(const CPoint& pt)
{
	if (!m_showPopup)
		return false;

	// 点到弹窗外面：关闭弹窗，不穿透
	if (!m_rcPopupPanel.PtInRect(pt))
	{
		HidePopup();
		Invalidate(FALSE);
		return true;
	}

	for (int i = 0; i < kPopupItemCount; ++i)
	{
		if (m_rcPopupItems[i].PtInRect(pt))
		{
			if (m_popupKind == PopupKind::Mode)
			{
				switch (i)
				{
				case 0:
					m_mode = GameMode::Classic;
					m_modeText = L"经典模式";
					break;
				case 1:
					m_mode = GameMode::VsAI;
					m_modeText = L"人机对战";
					break;
				case 2:
					m_mode = GameMode::Timed;
					m_modeText = L"限时模式";
					break;
				default:
					break;
				}
			}
			else if (m_popupKind == PopupKind::Background)
			{
				LoadBackgroundTheme(i);
			}

			HidePopup();
			Invalidate(FALSE);
			return true;
		}
	}

	// 点到弹窗内部空白区域，也算已处理
	return true;
}

void CFiveInARowDlg::DrawPopup(CDC* pDC)
{
	if (!m_showPopup)
		return;

	auto S = [&](int px) { return (int)std::lround(px * m_scale); };

	// 阴影
	CRect rcShadow = m_rcPopupPanel;
	rcShadow.OffsetRect(S(5), S(5));

	CPen penShadow(PS_NULL, 0, RGB(0, 0, 0));
	CPen* oldPen = pDC->SelectObject(&penShadow);
	CBrush brShadow(RGB(210, 210, 210));
	CBrush* oldBr = pDC->SelectObject(&brShadow);

	pDC->RoundRect(&rcShadow, CPoint(S(12), S(12)));

	// 主面板
	CPen penPanel(PS_SOLID, 1, RGB(170, 170, 170));
	CBrush brPanel(RGB(248, 248, 248));
	pDC->SelectObject(&penPanel);
	pDC->SelectObject(&brPanel);
	pDC->RoundRect(&m_rcPopupPanel, CPoint(S(12), S(12)));

	// 文本
	pDC->SetBkMode(TRANSPARENT);
	CFont* oldFont = pDC->SelectObject(&m_FontPopup);

	for (int i = 0; i < kPopupItemCount; ++i)
	{
		bool selected = false;

		if (m_popupKind == PopupKind::Mode)
		{
			if (i == 0 && m_mode == GameMode::Classic) selected = true;
			if (i == 1 && m_mode == GameMode::VsAI)    selected = true;
			if (i == 2 && m_mode == GameMode::Timed)   selected = true;
		}
		else if (m_popupKind == PopupKind::Background)
		{
			selected = (i == m_bgThemeIndex);
		}

		CPen penItem(PS_SOLID, 1, RGB(190, 190, 190));
		CBrush brItem(selected ? RGB(232, 232, 232) : RGB(245, 245, 245));

		pDC->SelectObject(&penItem);
		pDC->SelectObject(&brItem);
		pDC->RoundRect(&m_rcPopupItems[i], CPoint(S(8), S(8)));

		CString text = GetPopupItemText(i);
		pDC->DrawText(text, &m_rcPopupItems[i], DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	}

	pDC->SelectObject(oldFont);
	pDC->SelectObject(oldPen);
	pDC->SelectObject(oldBr);
}

void CFiveInARowDlg::DrawBackground(CDC* pDC)
{
	CBitmap* pBmp = nullptr;
	BITMAP* pBm = nullptr;

	if (m_uiState == UIState::InGame) {
		pBmp = &m_bmpGame;
		pBm = &m_bmGame;
	}
	else {
		pBmp = &m_bmpMenu;
		pBm = &m_bmMenu;
	}

	CDC memDC;
	memDC.CreateCompatibleDC(pDC);

	CBitmap* old = memDC.SelectObject(pBmp);

	CRect rc;
	GetClientRect(&rc);
	pDC->SetStretchBltMode(HALFTONE);

	pDC->StretchBlt(0, 0, rc.Width(), rc.Height(),
		&memDC, 0, 0, pBm->bmWidth, pBm->bmHeight, SRCCOPY);

	memDC.SelectObject(old);
}

void CFiveInARowDlg::RenderScene(CDC* pDC)
{
	// 先画完整背景
	DrawBackground(pDC);

	// 菜单界面
	if (m_uiState == UIState::Menu)
	{
		int r = (int)std::lround(10 * m_scale);
		pDC->RoundRect(&m_rcAboutBtn, CPoint(r, r));
		pDC->RoundRect(&m_rcModeBtn, CPoint(r, r));
		pDC->RoundRect(&m_rcBgBtn, CPoint(r, r));
		pDC->RoundRect(&m_rcStartBtn, CPoint(r, r));

		pDC->SetBkMode(TRANSPARENT);

		CFont* oldFont = pDC->SelectObject(&m_FontUI);
		pDC->DrawText(L"游戏说明", &m_rcAboutBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		pDC->DrawText(L"模式选择", &m_rcModeBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		pDC->DrawText(L"更换背景", &m_rcBgBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		pDC->DrawText(L"开始游戏", &m_rcStartBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

		pDC->SelectObject(&m_FontSmall);

		CString line1, line2;
		line1.Format(L"当前模式：%s", m_modeText.GetString());
		line2.Format(L"当前背景：%s", m_bgThemeText.GetString());

		CRect rcLine1 = m_rcModeHint;
		CRect rcLine2 = m_rcModeHint;

		int halfH = m_rcModeHint.Height() / 2;
		rcLine1.bottom = rcLine1.top + halfH;
		rcLine2.top = rcLine1.bottom;

		pDC->DrawText(line1, &rcLine1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		pDC->DrawText(line2, &rcLine2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

		DrawPopup(pDC);

		pDC->SelectObject(oldFont);
		return;
	}

	// 游戏界面
	if (m_uiState == UIState::InGame)
	{
		DrawTopBar(pDC);
		DrawBottomBar(pDC);
		DrawBoard(pDC);
		m_Manager.Show(pDC);
		DrawLastMoveMark(pDC);
		DrawTimer(pDC);
		DrawOverlay(pDC);
	}
}

void CFiveInARowDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this);
		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);

		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;
		dc.DrawIcon(x, y, m_hIcon);
		return;
	}

	CPaintDC dc(this);
	CRect rcClient;
	GetClientRect(&rcClient);

	// 1) 创建内存DC
	CDC memDC;
	memDC.CreateCompatibleDC(&dc);

	// 2) 创建与窗口兼容的位图作为“后台画布”
	CBitmap memBmp;
	memBmp.CreateCompatibleBitmap(&dc, rcClient.Width(), rcClient.Height());
	CBitmap* pOldBmp = memDC.SelectObject(&memBmp);

	// 3) 先把整帧画到内存里
	memDC.FillSolidRect(&rcClient, RGB(255, 255, 255)); // 可留可不留，保险起见
	RenderScene(&memDC);

	// 4) 一次性拷到屏幕，避免看到中间过程
	dc.BitBlt(0, 0, rcClient.Width(), rcClient.Height(), &memDC, 0, 0, SRCCOPY);

	// 5) 恢复对象
	memDC.SelectObject(pOldBmp);
}

void CFiveInARowDlg::DrawBoard(CDC* pDC)
{
	const int N = MAX_ROWS;          // 15
	const double d = CChess::m_d;
	const double x0d = CChess::m_dx + d * 0.5;
	const double y0d = CChess::m_dy + d * 0.5;

	CPen gridPen(PS_SOLID, 1, RGB(0, 0, 0)); //网格线用 1px 黑色画笔。
	CPen borderPen(PS_SOLID, 2, RGB(0, 0, 0)); //外框用 2px 黑色画笔（更粗）
	CPen* oldPen = pDC->SelectObject(&gridPen);//画笔切换成网格线画笔并保存旧画笔

	// 画横线
	for (int i = 0; i < N; ++i)
	{
		int y = (int)std::lround(y0d + i * d); //算第 i 条横线的 y 像素位置
		//算这条线从左到右的 x 像素范围
		int xL = (int)std::lround(x0d);
		int xR = (int)std::lround(x0d + (N - 1) * d);
		//MoveTo 起点，LineTo 终点
		pDC->MoveTo(xL, y);
		pDC->LineTo(xR, y);
	}
	// 画竖线
	for (int i = 0; i < N; ++i)
	{
		int x = (int)std::lround(x0d + i * d);
		int yT = (int)std::lround(y0d);
		int yB = (int)std::lround(y0d + (N - 1) * d);
		pDC->MoveTo(x, yT);
		pDC->LineTo(x, yB);
	}
	// 画外框（同样用 round）
	pDC->SelectObject(&borderPen); //切换成外框画笔
	//算外框四边的像素坐标
	int left = (int)std::lround(x0d);
	int top = (int)std::lround(y0d);
	int right = (int)std::lround(x0d + (N - 1) * d);
	int bottom = (int)std::lround(y0d + (N - 1) * d);
	//画四条边
	pDC->MoveTo(left, top);    pDC->LineTo(right, top);
	pDC->MoveTo(left, top);    pDC->LineTo(left, bottom);
	pDC->MoveTo(right, top);   pDC->LineTo(right, bottom);
	pDC->MoveTo(left, bottom); pDC->LineTo(right, bottom);
	//还原旧画笔
	pDC->SelectObject(oldPen);
	// ===== 画天元 / 星位 =====
	int star[5][2] =
	{
		{3,3},
		{3,11},
		{11,3},
		{11,11},
		{7,7}     // 天元
	};

	int r = (int)std::lround(d * 0.15);   // 星位半径

	CBrush br(RGB(0, 0, 0));
	CBrush* oldBr = pDC->SelectObject(&br);

	for (int i = 0; i < 5; i++)
	{
		int gx = star[i][0];
		int gy = star[i][1];

		int cx = (int)std::lround(x0d + gx * d);
		int cy = (int)std::lround(y0d + gy * d);

		pDC->Ellipse(cx - r, cy - r, cx + r, cy + r);
	}

	pDC->SelectObject(oldBr);

}

void CFiveInARowDlg::DrawTopBar(CDC* pDC)
{
	// 可选：如果你想顶部有一条淡淡的条，可以取消注释
	// pDC->FillSolidRect(&m_rcTopBar, RGB(245, 245, 245));

	pDC->SetBkMode(TRANSPARENT);
	CFont* oldFont = pDC->SelectObject(&m_FontUI);

	// 你想要的：当前：颜色  模式：模式
	COLOR c = m_Manager.GetTurnColor();
	CString info;
	info.Format(L"当前：%s    模式：%s",
		(c == BLACK) ? L"黑方" : L"白方",
		m_modeText.GetString());

	pDC->DrawText(info, &m_rcTopCenterText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->SelectObject(oldFont);
}

void CFiveInARowDlg::DrawBottomBar(CDC* pDC)
{
	pDC->SetBkMode(TRANSPARENT);
	CFont* oldFont = pDC->SelectObject(&m_FontUI);

	int r = (int)std::lround(12 * m_scale);

	pDC->RoundRect(&m_rcBtnUndo, CPoint(r, r));
	pDC->DrawText(L"悔棋", &m_rcBtnUndo, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->RoundRect(&m_rcBtnRestart, CPoint(r, r));
	pDC->DrawText(L"重来", &m_rcBtnRestart, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->RoundRect(&m_rcBtnSave, CPoint(r, r));
	pDC->DrawText(L"存盘", &m_rcBtnSave, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->RoundRect(&m_rcBtnLoad, CPoint(r, r));
	pDC->DrawText(L"恢复", &m_rcBtnLoad, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->RoundRect(&m_rcBtnBack, CPoint(r, r));
	pDC->DrawText(L"退出", &m_rcBtnBack, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->SelectObject(oldFont);
}

void CFiveInARowDlg::DrawLastMoveMark(CDC* pDC)
{
	int lx, ly;
	if (!m_Manager.GetLastMove(lx, ly)) return;

	// 逻辑坐标 -> 像素中心
	int cx = (int)std::lround(CChess::m_dx + (lx + 0.5) * CChess::m_d);
	int cy = (int)std::lround(CChess::m_dy + (ly + 0.5) * CChess::m_d);

	// 小红框/小红圈都行：这里画一个小红圈
	CPen pen(PS_SOLID, 2, RGB(220, 50, 50));
	CPen* oldPen = pDC->SelectObject(&pen);
	pDC->SelectStockObject(HOLLOW_BRUSH);

	int r = (int)std::lround(CChess::m_d * 0.18);
	pDC->Ellipse(cx - r, cy - r, cx + r, cy + r);

	pDC->SelectObject(oldPen);
}

void CFiveInARowDlg::DrawTimer(CDC* pDC)
{
	if (!IsGameActive()) return;
	if (m_controller.GetMode() != GameMode::Timed) return;
	//格式化剩余秒数为字符串
	CString csTemp;
	csTemp.Format(L"%2d", m_controller.GetRemainSec());
	CRect rc = m_rcTopTimer;
	CFont* pOldFont = pDC->SelectObject(&m_FontTimer);//切换到计时字体 m_FontTimer，保存旧字体
	int oldBk = pDC->SetBkMode(TRANSPARENT);
	COLORREF oldColor = pDC->SetTextColor(RGB(150, 50, 50));
	pDC->DrawText(csTemp, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);//把计时数字画到指定区域
	//恢复颜色/背景/字体
	pDC->SetTextColor(oldColor);
	pDC->SetBkMode(oldBk);
	pDC->SelectObject(pOldFont);
}

void CFiveInARowDlg::DrawOverlay(CDC* pDC)
{
	if (!m_showOverlay) return;

	// 1) 遮罩（先用浅灰覆盖实现“浮层感”，不依赖透明）
	pDC->FillSolidRect(&m_rcOverlay, RGB(235, 235, 235));

	// 2) 中间卡片
	CBrush cardBrush(RGB(250, 250, 250));
	CBrush* oldBrush = pDC->SelectObject(&cardBrush);
	CPen cardPen(PS_SOLID, 1, RGB(180, 180, 180));
	CPen* oldPen = pDC->SelectObject(&cardPen);

	pDC->RoundRect(&m_rcOverlayCard, CPoint(16, 16));

	pDC->SelectObject(oldPen);
	pDC->SelectObject(oldBrush);

	// 3) 标题文字：单独划区域，真正居中，不再用重阴影
	auto S = [&](int px) { return (int)std::lround(px * m_scale); };

	CRect rcTitle = m_rcOverlayCard;
	rcTitle.left += S(28);
	rcTitle.right -= S(28);
	rcTitle.top += S(26);
	rcTitle.bottom = m_rcBtnPlayAgain.top - S(20);   // 标题区域到按钮上方为止
	if (m_csOverText == L"黑方胜！")
	{
		rcTitle.OffsetRect(S(30), 0);   // 往右移 
	}
	if (m_csOverText == L"白方胜！")
	{
		rcTitle.OffsetRect(S(30), 0);   // 往右移 
	}

	CFont* pOldFont = pDC->SelectObject(&m_FontOver);
	int oldBk = pDC->SetBkMode(TRANSPARENT);

	// 更高级一点的颜色：不再用大红
	COLORREF titleColor = RGB(38, 50, 56);   // 默认：青墨灰

	if (m_csOverText.Find(L"黑方") != -1)
	{
		titleColor = RGB(32, 32, 32);          // 黑方胜：墨黑
	}
	else if (m_csOverText.Find(L"白方") != -1)
	{
		titleColor = RGB(120, 120, 120);       // 白方胜：高级灰
	}

	COLORREF oldColor = pDC->SetTextColor(titleColor);
	pDC->DrawText(m_csOverText, &rcTitle, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->SetTextColor(oldColor);
	pDC->SetBkMode(oldBk);
	pDC->SelectObject(pOldFont);


	// 4) 两个按钮（对称）
	CBrush btnBrush(RGB(245, 245, 245));
	oldBrush = pDC->SelectObject(&btnBrush);
	CPen btnPen(PS_SOLID, 1, RGB(120, 120, 120));
	oldPen = pDC->SelectObject(&btnPen);

	pDC->RoundRect(&m_rcBtnPlayAgain, CPoint(12, 12));
	pDC->RoundRect(&m_rcBtnBackToMenu, CPoint(12, 12));

	pDC->SetBkMode(TRANSPARENT);
	pDC->DrawText(L"再来一局", &m_rcBtnPlayAgain, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	pDC->DrawText(L"返回菜单", &m_rcBtnBackToMenu, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	pDC->SelectObject(oldPen);
	pDC->SelectObject(oldBrush);
}

void CFiveInARowDlg::RebuildFonts()
{
	// 1) 删之前先判空，避免 wingdi.cpp 断言
	if (m_FontUI.GetSafeHandle())    m_FontUI.DeleteObject();
	if (m_FontSmall.GetSafeHandle()) m_FontSmall.DeleteObject();
	if (m_FontTimer.GetSafeHandle()) m_FontTimer.DeleteObject();
	if (m_FontOver.GetSafeHandle())  m_FontOver.DeleteObject();
	if (m_FontPopup.GetSafeHandle()) m_FontPopup.DeleteObject();


	auto SPt = [&](int pt10) {
		int v = (int)lround(pt10 * m_scale);
		if (v < 60) v = 60;
		if (v > 900) v = 900;  // 90pt 上限（十分之一点）
		return v;
		};

	m_FontUI.CreatePointFont(SPt(240), L"等线");
	m_FontSmall.CreatePointFont(SPt(160), L"等线");
	m_FontTimer.CreatePointFont(SPt(250), L"Segoe UI Semibold");
	m_FontOver.CreatePointFont(SPt(420), L"等线");
	m_FontPopup.CreatePointFont(SPt(190), L"等线");

}

void CFiveInARowDlg::UpdateLayout()
{
	CRect rcClient;
	GetClientRect(&rcClient);

	// ---------- 1) 缩放 ----------
	double sx = (double)rcClient.Width() / (double)kBaseW;
	double sy = (double)rcClient.Height() / (double)kBaseH;
	m_scale = min(sx, sy);
	if (m_scale < 0.5) m_scale = 0.5;
	if (m_scale > 2.5) m_scale = 2.5;

	static double lastScale = -1.0;
	if (lastScale < 0 || fabs(m_scale - lastScale) > 0.03) {
		RebuildFonts();
		lastScale = m_scale;
	}

	auto S = [&](int px) { return (int)std::lround(px * m_scale); };

	// ---------- 2) 菜单布局 ----------
	{
		const int btnW = S(230);
		const int btnH = S(70);
		const int gap = S(18);

		int cx = rcClient.Width() / 2;
		int cy = rcClient.Height() / 2;

		int totalH = btnH * 4 + gap * 3;
		const int menuOffsetY = S(40);
		int top = cy - totalH / 2 + menuOffsetY;

		m_rcAboutBtn = CRect(cx - btnW / 2, top, cx + btnW / 2, top + btnH);
		m_rcModeBtn = CRect(cx - btnW / 2, top + (btnH + gap) * 1, cx + btnW / 2, top + (btnH + gap) * 1 + btnH);
		m_rcBgBtn = CRect(cx - btnW / 2, top + (btnH + gap) * 2, cx + btnW / 2, top + (btnH + gap) * 2 + btnH);
		m_rcStartBtn = CRect(cx - btnW / 2, top + (btnH + gap) * 3, cx + btnW / 2, top + (btnH + gap) * 3 + btnH);

		const int hintW = S(420);
		const int hintH = S(90);
		const int hintTopGap = S(12);

		m_rcModeHint = CRect(
			cx - hintW / 2,
			m_rcStartBtn.bottom + hintTopGap,
			cx + hintW / 2,
			m_rcStartBtn.bottom + hintTopGap + hintH
		);


	}

	// ---------- 3) InGame 顶部栏 / 底部栏 ----------
	const int margin = S(16);
	const int topBarH = S(64);
	const int bottomBarH = S(72);
	const int gapTB = S(12);   // 顶部/底部与棋盘区域之间的间隔

	// 顶部栏
	m_rcTopBar = CRect(margin, margin, rcClient.right - margin, margin + topBarH);

	// 顶部中间文字区域（这就是你之前缺失导致“顶部没东西”的关键）
	// 左右给计时留一点空间
	const int timerW = S(120);
	m_rcTopTimer = CRect(m_rcTopBar.right - timerW, m_rcTopBar.top, m_rcTopBar.right, m_rcTopBar.bottom);

	m_rcTopCenterText = m_rcTopBar;
	m_rcTopCenterText.right = m_rcTopTimer.left - S(10);
	m_rcTopCenterText.left = m_rcTopBar.left + S(10);

	// 底部栏
	m_rcBottomBar = CRect(
		margin,
		rcClient.bottom - margin - bottomBarH,
		rcClient.right - margin,
		rcClient.bottom - margin
	);

	// 底部五个按钮：居中排布（悔棋 / 重来 / 存盘 / 恢复 / 退出）
	{
		const int btnW = S(140);
		const int btnH = S(56);
		const int btnGap = S(20);

		int totalW = btnW * 5 + btnGap * 4;
		int cx = rcClient.Width() / 2;

		int left = cx - totalW / 2;
		int top = m_rcBottomBar.top + (bottomBarH - btnH) / 2;

		m_rcBtnUndo = CRect(left, top, left + btnW, top + btnH);
		m_rcBtnRestart = CRect(m_rcBtnUndo.right + btnGap, top, m_rcBtnUndo.right + btnGap + btnW, top + btnH);
		m_rcBtnSave = CRect(m_rcBtnRestart.right + btnGap, top, m_rcBtnRestart.right + btnGap + btnW, top + btnH);
		m_rcBtnLoad = CRect(m_rcBtnSave.right + btnGap, top, m_rcBtnSave.right + btnGap + btnW, top + btnH);
		m_rcBtnBack = CRect(m_rcBtnLoad.right + btnGap, top, m_rcBtnLoad.right + btnGap + btnW, top + btnH);
	}

	// ---------- 4) 棋盘可用区域：在“顶栏下方”和“底栏上方”之间 ----------
	CRect rcPlay = rcClient;
	rcPlay.DeflateRect(margin, margin, margin, margin);
	rcPlay.top = m_rcTopBar.bottom + gapTB;
	rcPlay.bottom = m_rcBottomBar.top - gapTB;

	// ---------- 5) 计算棋盘尺度（保持你现有逻辑，只是区域更合理） ----------
	const int N = MAX_ROWS;

	int availW = rcPlay.Width();
	int availH = rcPlay.Height();

	const int panelPad = S(26);
	const int outerSafe = S(10);

	int boardSize = min(availW, availH) - 2 * (panelPad + outerSafe);
	if (boardSize < S(320)) boardSize = S(320);

	int boardLeft = rcPlay.left + (availW - boardSize) / 2;
	int boardTop = rcPlay.top + (availH - boardSize) / 2;

	double d = (double)boardSize / (N - 1);
	CChess::m_d = d;
	CChess::m_dx = (int)std::lround(boardLeft - 0.5 * d);
	CChess::m_dy = (int)std::lround(boardTop - 0.5 * d);

	m_rcBoardPanel = GetBoardRect();
	m_rcBoardPanel.InflateRect(panelPad, panelPad);
	m_rcBoardPanel.IntersectRect(m_rcBoardPanel, rcPlay);

	// ---------- 6) Overlay ----------
	m_rcOverlay = rcClient;

	const int cardW = S(420);
	const int cardH = S(240);
	int ccx = rcClient.Width() / 2;
	int ccy = rcClient.Height() / 2;

	m_rcOverlayCard = CRect(ccx - cardW / 2, ccy - cardH / 2, ccx + cardW / 2, ccy + cardH / 2);

	const int obtnW = S(160);
	const int obtnH = S(44);
	const int obtnGap = S(16);
	int obtnY = m_rcOverlayCard.bottom - S(24) - obtnH;

	m_rcBtnPlayAgain = CRect(ccx - obtnGap / 2 - obtnW, obtnY, ccx - obtnGap / 2, obtnY + obtnH);
	m_rcBtnBackToMenu = CRect(ccx + obtnGap / 2, obtnY, ccx + obtnGap / 2 + obtnW, obtnY + obtnH);
}

CRect CFiveInARowDlg::GetBoardRect() const
{
	const int N = MAX_ROWS;
	const int d = (int)(CChess::m_d + 0.5);
	const int x0 = (int)(CChess::m_dx + d * 0.5);
	const int y0 = (int)(CChess::m_dy + d * 0.5);
	const int x1 = x0 + (N - 1) * d;
	const int y1 = y0 + (N - 1) * d;
	return CRect(x0, y0, x1, y1);
}













