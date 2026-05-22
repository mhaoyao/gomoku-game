#pragma once

#include "afxdialogex.h"

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);

private:
	CBitmap m_bmpBg;          // 背景位图
	CFont   m_fontTitle;      // 大标题字体
	CFont   m_fontSection;    // 二级标题字体
	CFont   m_fontBody;       // 正文字体

	CString m_title;          // 大标题

	CString m_introTitle;     // 游戏介绍
	CString m_introBody;      // 介绍正文

	CString m_ruleTitle;      // 游戏规则
	CString m_ruleBody;       // 规则正文

	CString m_strategyTitle;  // 基本策略
	CString m_strategyBody;   // 策略正文

	DECLARE_MESSAGE_MAP()
};
