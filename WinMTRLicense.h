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

#include "WinMTRTheme.h"
#include "WinMTRLang.h"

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

	void SetLanguage(WinMTRLanguage lang) { m_language = lang; }

	enum { IDD = IDD_DIALOG_LICENSE };
	WinMTRDarkLinkCtrl m_linkLicense;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	virtual BOOL OnInitDialog();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	
	DECLARE_MESSAGE_MAP()

private:
	WinMTRLanguage m_language;
	WinMTRThemeControls m_themeControls;
};

#endif // ifndef WINMTRLICENSE_H_
