#pragma once

#include "afxlinkctrl.h"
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
	CMFCLinkCtrl m_linkHelp;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedOk();

private:
	std::vector<WinMTRDarkButton*> m_themeButtons;
	std::vector<WinMTRDarkGroupBox*> m_themeGroupBoxes;
};
