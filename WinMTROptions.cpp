//*****************************************************************************
// FILE:            WinMTROptions.cpp
//
//
//*****************************************************************************

#include "WinMTRGlobal.h"
#include "WinMTROptions.h"
#include "WinMTRLicense.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


//*****************************************************************************
// BEGIN_MESSAGE_MAP
//
// 
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTROptions, CDialog)
	ON_BN_CLICKED(ID_LICENSE, OnLicense)
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()


//*****************************************************************************
// WinMTROptions::WinMTROptions
//
// 
//*****************************************************************************
WinMTROptions::WinMTROptions(CWnd* pParent) : CDialog(WinMTROptions::IDD, pParent)
{
	interval = DEFAULT_INTERVAL;
	pingsize = DEFAULT_PING_SIZE;
	maxLRU = DEFAULT_MAX_LRU;
	useDNS = DEFAULT_DNS;
	darkMode = TRUE;
}

WinMTROptions::~WinMTROptions()
{
	m_themeControls.Cleanup();
}


//*****************************************************************************
// WinMTROptions::DoDataExchange
//
// 
//*****************************************************************************
void WinMTROptions::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_SIZE, m_editSize);
	DDX_Control(pDX, IDC_EDIT_INTERVAL, m_editInterval);
	DDX_Control(pDX, IDC_EDIT_MAX_LRU, m_editMaxLRU);
	DDX_Control(pDX, IDC_CHECK_DNS, m_checkDNS);
	DDX_Control(pDX, IDC_CHECK_DARKMODE, m_checkDarkMode);
	DDX_Control(pDX, IDC_MFCLINK1, m_linkAuthor);
}


//*****************************************************************************
// WinMTROptions::OnInitDialog
//
// 
//*****************************************************************************
BOOL WinMTROptions::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	char strtmp[32];
	
	sprintf(strtmp, "%.2f", interval);
	m_editInterval.SetWindowText(strtmp);
	
	sprintf(strtmp, "%d", pingsize);
	m_editSize.SetWindowText(strtmp);
	
	sprintf(strtmp, "%d", maxLRU);
	m_editMaxLRU.SetWindowText(strtmp);

	m_checkDNS.SetCheck(useDNS);
	m_checkDarkMode.SetCheck(darkMode);

	m_linkAuthor.SetURL(WINMTR_HOMEPAGE);
	m_linkAuthor.SetWindowText(_T("kutuk0"));

	WinMTRTheme &theme = WinMTRTheme::Instance();
	theme.ApplyDialogTheme(this, m_themeControls, true);
	m_editSize.SetDarkMode(theme.IsDarkMode());
	m_editInterval.SetDarkMode(theme.IsDarkMode());
	m_editMaxLRU.SetDarkMode(theme.IsDarkMode());
	m_checkDNS.SetDarkMode(theme.IsDarkMode());
	m_checkDarkMode.SetDarkMode(theme.IsDarkMode());
	theme.StyleLinkControl(m_linkAuthor, theme.BgColor());
	
	m_editInterval.SetFocus();
	return FALSE;
}


//*****************************************************************************
// WinMTROptions::OnOK
//
// 
//*****************************************************************************
void WinMTROptions::OnOK() 
{
	char tmpstr[32];
	
	useDNS = m_checkDNS.GetCheck();
	darkMode = m_checkDarkMode.GetCheck();

	m_editInterval.GetWindowText(tmpstr, sizeof(tmpstr));
	interval = atof(tmpstr);
	if (interval <= 0.0) {
		interval = DEFAULT_INTERVAL;
	} else if (interval < 0.01) {
		interval = 0.01;
	} else if (interval > 3600.0) {
		interval = 3600.0;
	}

	m_editSize.GetWindowText(tmpstr, sizeof(tmpstr));
	pingsize = atoi(tmpstr);
	if (pingsize < 1) {
		pingsize = DEFAULT_PING_SIZE;
	} else if (pingsize > 8192) {
		pingsize = 8192;
	}
	
	m_editMaxLRU.GetWindowText(tmpstr, sizeof(tmpstr));
	maxLRU = atoi(tmpstr);
	if (maxLRU < 0) {
		maxLRU = 0;
	} else if (maxLRU > 256) {
		maxLRU = 256;
	}

	CDialog::OnOK();
}

//*****************************************************************************
// WinMTROptions::OnLicense
//
// 
//*****************************************************************************
void WinMTROptions::OnLicense() 
{
	WinMTRLicense mtrlicense(this);
	mtrlicense.DoModal();
}

BOOL WinMTROptions::OnEraseBkgnd(CDC* pDC)
{
	if (WinMTRTheme::Instance().HandleEraseBkgnd(this, pDC)) {
		return TRUE;
	}
	return CDialog::OnEraseBkgnd(pDC);
}

HBRUSH WinMTROptions::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	return WinMTRTheme::Instance().HandleCtlColor(pDC, pWnd, nCtlColor, hbr);
}
