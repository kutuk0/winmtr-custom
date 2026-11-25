//*****************************************************************************
// FILE:            WinMTRLicense.h
//
//
// DESCRIPTION:
//   
//
// NOTES:
//    
//
//*****************************************************************************

#ifndef WINMTRLICENSE_H_
#define WINMTRLICENSE_H_

#include "afxlinkctrl.h"
#include "WinMTRTheme.h"

//*****************************************************************************
// CLASS:  WinMTRLicense
//
//
//*****************************************************************************

class WinMTRLicense : public CDialog
{
public:
	WinMTRLicense(CWnd* pParent = NULL);
	~WinMTRLicense();

	
	enum { IDD = IDD_DIALOG_LICENSE };
	CMFCLinkCtrl m_linkLicense;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	virtual BOOL OnInitDialog();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	
	DECLARE_MESSAGE_MAP()

private:
	std::vector<WinMTRDarkButton*> m_themeButtons;
	std::vector<WinMTRDarkGroupBox*> m_themeGroupBoxes;
};

#endif // ifndef WINMTRLICENSE_H_
