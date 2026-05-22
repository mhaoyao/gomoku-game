
// FiveInARowDlg.h: 头文件
//

#pragma once
#include "CChessManager.h"
#include "GameController.h"
#include <array>

// CFiveInARowDlg 对话框
class CFiveInARowDlg : public CDialogEx
{
	// 构造
public:
	CFiveInARowDlg(CWnd* pParent = nullptr);	// 标准构造函数

	// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_FIVEINAROW_DIALOG };
#endif

private:
	// ===== Layout (all rects are computed in one place) =====
	void UpdateLayout();              // 统一计算：菜单/顶栏/棋盘/Overlay 的所有矩形
	CRect GetBoardRect() const;       // 网格棋盘矩形（用于 DrawBoard/棋子坐标）
	
	// ===== DPI/Resize scale =====
	const int kBaseW = 1536;
	const int kBaseH = 1152;
	double m_scale = 1.0;
	void RebuildFonts();   // 根据 m_scale 重建字体（声明）

	// ===== Menu Rects =====
	CRect m_rcAboutBtn;
	CRect m_rcStartBtn;
	CRect m_rcModeBtn;
	CRect m_rcModeHint;               // “当前：xxx”的文本区域（开始按钮下方）
	CRect m_rcBgBtn;                 // 背景切换按钮
	
	// ===== Game Mode =====
	CString  m_modeText = L"经典模式";
	GameMode m_mode = GameMode::Classic;

	// ===== Background Theme =====
	static const int kBgThemeCount = 3;

	std::array<UINT, kBgThemeCount> m_menuBgIds{};
	std::array<UINT, kBgThemeCount> m_gameBgIds{};
	std::array<CString, kBgThemeCount> m_bgThemeNames{};

	int     m_bgThemeIndex = 0;
	CString m_bgThemeText = L"默认背景";

	void LoadBackgroundTheme(int index);

	// ===== UI State =====
	enum class UIState { Menu, InGame };
	UIState m_uiState = UIState::Menu;

	bool IsGameActive() const
	{
		return m_uiState == UIState::InGame && m_controller.IsRunning();
	}

	// ===== Top Bar (InGame) =====
	CRect m_rcTopBar;                 // 顶栏区域
	CRect m_rcBtnBack;                // 左：返回菜单
	CRect m_rcBtnUndo;                // 右：悔棋
	CRect m_rcBtnRestart;             // 右：重开
	CRect m_rcBtnSave;
	CRect m_rcBtnLoad;
	CRect m_rcTopCenterText;          // 中：回合/模式提示
	CRect m_rcTopTimer;               // 顶栏倒计时区域（Timed）

	// ===== Bottom Bar (InGame) =====
	CRect m_rcBottomBar;              // 底部按钮栏区域
	void  DrawBottomBar(CDC* pDC);    // 画底部三按钮

	// ===== Board Panel (card) =====
	CRect m_rcBoardPanel;             // 棋盘底板卡片（略大于网格）

	// ===== Overlay (GameOver / Pause) =====
	bool   m_showOverlay = false;     // 用它替代“直接在棋盘中心画大字”
	CRect  m_rcOverlay;               // 全屏客户区
	CRect  m_rcOverlayCard;           // 中间卡片
	CRect  m_rcBtnPlayAgain;          // 再来一局
	CRect  m_rcBtnBackToMenu;         // 返回菜单
	CString m_csOverText;             // Overlay 显示的文字（例：白方胜！）

	// ===== Render =====
	void  DrawTopBar(CDC* pDC);
	void  DrawBoard(CDC* pDC);
	void  DrawTimer(CDC* pDC);
	void  DrawOverlay(CDC* pDC);
	void  DrawLastMoveMark(CDC* pDC); 
	void RenderScene(CDC* pDC);         // 所有界面统一先画到内存DC


	// ===== Input Helpers =====
	bool NewGame(const CPoint& pt);   // 判断是否点击“开始游戏”
	bool About(const CPoint& pt);     // 判断是否点击“说明”
	
	// ===== Sound =====
	void PlayDropSound();

	// ===== Core Objects =====
	CChessManager m_Manager;
	GameController m_controller;

	// ===== Fonts =====
	CFont m_FontUI;                   // 常规 UI：按钮/顶栏/提示
	CFont m_FontSmall;
	CFont m_FontTimer;                // 计时显示字体
	CFont m_FontOver;                 // Overlay 标题字体

	// ===== Background bitmaps =====
	CBitmap m_bmpMenu;
	CBitmap m_bmpGame;
	BITMAP  m_bmMenu{};
	BITMAP  m_bmGame{};
	void DrawBackground(CDC* pDC);

	// ===== Custom Popup =====
	enum class PopupKind { None, Mode, Background };

	PopupKind m_popupKind = PopupKind::None;
	bool m_showPopup = false;

	static const int kPopupItemCount = 3;
	CRect m_rcPopupPanel;
	CRect m_rcPopupItems[kPopupItemCount];

	CFont m_FontPopup;

	void ShowPopup(PopupKind kind, const CRect& anchorBtn);
	void HidePopup();
	bool HandlePopupClick(const CPoint& pt);
	void DrawPopup(CDC* pDC);
	CString GetPopupItemText(int index) const;

protected:
	HICON m_hIcon;
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point); // 鼠标左键抬起
	afx_msg void OnTimer(UINT_PTR nIDEvent);             // 定时器消息
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpMMI);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	DECLARE_MESSAGE_MAP()
};