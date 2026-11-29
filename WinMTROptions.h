//*****************************************************************************
// FILE:            WinMTROptions.h
//
//
// DESCRIPTION:
//   
//
// NOTES:
//    
//
//*****************************************************************************

#ifndef WINMTROPTIONS_H_
#define WINMTROPTIONS_H_

#include "WinMTRTheme.h"

//*****************************************************************************
// CLASS:  WinMTROptions
//
//
//*****************************************************************************

class WinMTROptions : public CDialog
{
public:
	WinMTROptions(CWnd* pParent = NULL);
	~WinMTROptions();

	void SetUseDNS(BOOL udns)		{ useDNS = udns;     };
	void SetDarkMode(BOOL dm)		{ darkMode = dm;     };
	void SetInterval(double i)		{ interval = i;      };
	void SetPingSize(int ps)		{ pingsize = ps;     };
	void SetMaxLRU(int mlru)		{ maxLRU = mlru;     };

	double GetInterval()			{ return interval;   };
	int GetPingSize()				{ return pingsize;   };
	int GetMaxLRU()					{ return maxLRU;     };
	BOOL GetUseDNS()				{ return useDNS;     };
	BOOL GetDarkMode()				{ return darkMode;   };

	enum { IDD = IDD_DIALOG_OPTIONS };
	WinMTRDarkEdit		m_editSize;
	WinMTRDarkEdit		m_editInterval;
	WinMTRDarkEdit		m_editMaxLRU;
	WinMTRDarkCheckBox	m_checkDNS;
	WinMTRDarkCheckBox	m_checkDarkMode;
	WinMTRDarkLinkCtrl	m_linkAuthor;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	virtual BOOL OnInitDialog();
	virtual void OnOK();

	afx_msg void OnLicense();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

	DECLARE_MESSAGE_MAP()
	
private:
	double   interval;
	int      pingsize;
	int		 maxLRU;
	BOOL     useDNS;
	BOOL     darkMode;

	WinMTRThemeControls m_themeControls;
};

#endif // ifndef WINMTROPTIONS_H_
