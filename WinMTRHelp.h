#pragma once

#include "WinMTRTheme.h"

// WinMTRHelp dialog

class WinMTRHelp : public CDialog
{
	DECLARE_DYNAMIC(WinMTRHelp)

public:
	WinMTRHelp(CWnd* pParent = NULL);   // standard constructor
	virtual ~WinMTRHelp();

// Dialog Data
	enum { IDD = IDD_DIALOG_HELP };
	WinMTRDarkLinkCtrl m_linkHelp;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedOk();

private:
	WinMTRThemeControls m_themeControls;
};
