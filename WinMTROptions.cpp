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
	ON_CBN_SELCHANGE(IDC_COMBO_LANGUAGE, OnLanguageChanged)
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
	language = WinMTRLang::Instance().GetLanguage();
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
	DDX_Control(pDX, IDC_COMBO_LANGUAGE, m_comboLanguage);
	DDX_Control(pDX, IDC_MFCLINK1, m_linkAuthor);
}


//*****************************************************************************
// WinMTROptions::ApplyLanguage
//
// 
//*****************************************************************************
void WinMTROptions::ApplyLanguage(WinMTRLanguage lang)
{
	WinMTRLang &L = WinMTRLang::Instance();
	SetWindowText(L.GetFor(lang, STR_OPT_CAPTION));
	SetDlgItemText(IDOK, L.GetFor(lang, STR_OPT_OK));
	SetDlgItemText(IDCANCEL, L.GetFor(lang, STR_OPT_CANCEL));
	SetDlgItemText(IDC_STATIC_OPT_TITLE, L.GetFor(lang, STR_OPT_TITLE));
	SetDlgItemText(IDC_STATIC_OPT_DESC, L.GetFor(lang, STR_OPT_DESC));
	SetDlgItemText(ID_LICENSE, L.GetFor(lang, STR_OPT_LICENSE_BTN));
	SetDlgItemText(IDC_STATIC_OPT_INTERVAL, L.GetFor(lang, STR_OPT_INTERVAL));
	SetDlgItemText(IDC_STATIC_OPT_SIZE, L.GetFor(lang, STR_OPT_PING_SIZE));
	SetDlgItemText(IDC_STATIC_OPT_MAXLRU, L.GetFor(lang, STR_OPT_MAX_LRU));
	SetDlgItemText(IDC_CHECK_DNS, L.GetFor(lang, STR_OPT_RESOLVE_NAMES));
	SetDlgItemText(IDC_CHECK_DARKMODE, L.GetFor(lang, STR_OPT_DARK_MODE));
	SetDlgItemText(IDC_STATIC_OPT_LANG, L.GetFor(lang, STR_OPT_LANGUAGE));
	RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}


//*****************************************************************************
// WinMTROptions::OnInitDialog
//
// 
//*****************************************************************************
BOOL WinMTROptions::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	wchar_t strtmp[32];
	
	swprintf_s(strtmp, L"%.2f", interval);
	m_editInterval.SetWindowText(strtmp);
	
	swprintf_s(strtmp, L"%d", pingsize);
	m_editSize.SetWindowText(strtmp);
	
	swprintf_s(strtmp, L"%d", maxLRU);
	m_editMaxLRU.SetWindowText(strtmp);

	m_checkDNS.SetCheck(useDNS ? BST_CHECKED : BST_UNCHECKED);
	m_checkDarkMode.SetCheck(darkMode ? BST_CHECKED : BST_UNCHECKED);

	int idxEn = m_comboLanguage.AddString(WinMTRLang::Instance().GetFor(WINMTR_LANG_EN, STR_LANG_NAME_EN));
	if (idxEn != CB_ERR) {
		m_comboLanguage.SetItemData(idxEn, (DWORD_PTR)WINMTR_LANG_EN);
	}
	int idxTr = m_comboLanguage.AddString(WinMTRLang::Instance().GetFor(WINMTR_LANG_TR, STR_LANG_NAME_TR));
	if (idxTr != CB_ERR) {
		m_comboLanguage.SetItemData(idxTr, (DWORD_PTR)WINMTR_LANG_TR);
	}
	m_comboLanguage.SetCurSel((language == WINMTR_LANG_TR) ? idxTr : idxEn);

	m_linkAuthor.SetURL(WINMTR_HOMEPAGE);
	m_linkAuthor.SetWindowText(_T("kutuk0"));

	ApplyLanguage(language);
	m_comboLanguage.UpdateDroppedWidth();

	WinMTRTheme &theme = WinMTRTheme::Instance();
	theme.ApplyDialogTheme(this, m_themeControls, true);
	m_editSize.SetDarkMode(theme.IsDarkMode());
	m_editInterval.SetDarkMode(theme.IsDarkMode());
	m_editMaxLRU.SetDarkMode(theme.IsDarkMode());
	m_checkDNS.SetDarkMode(theme.IsDarkMode());
	m_checkDarkMode.SetDarkMode(theme.IsDarkMode());
	m_comboLanguage.SetDarkMode(theme.IsDarkMode());
	theme.StyleLinkControl(m_linkAuthor, theme.BgColor());
	
	m_editInterval.SetFocus();
	return FALSE;
}


//*****************************************************************************
// WinMTROptions::OnLanguageChanged
//
// 
//*****************************************************************************
void WinMTROptions::OnLanguageChanged()
{
	int sel = m_comboLanguage.GetCurSel();
	if (sel != CB_ERR) {
		WinMTRLanguage selected = (WinMTRLanguage)m_comboLanguage.GetItemData(sel);
		ApplyLanguage(selected);
	}
}


//*****************************************************************************
// WinMTROptions::OnOK
//
// 
//*****************************************************************************
void WinMTROptions::OnOK() 
{
	wchar_t tmpstr[32];
	
	useDNS = (m_checkDNS.GetCheck() == BST_CHECKED) ? TRUE : FALSE;
	darkMode = (m_checkDarkMode.GetCheck() == BST_CHECKED) ? TRUE : FALSE;

	int sel = m_comboLanguage.GetCurSel();
	if (sel != CB_ERR) {
		language = (WinMTRLanguage)m_comboLanguage.GetItemData(sel);
	}

	m_editInterval.GetWindowText(tmpstr, _countof(tmpstr));
	for (wchar_t *p = tmpstr; *p; ++p) {
		if (*p == L',') {
			*p = L'.';
		}
	}
	interval = _wtof(tmpstr);
	if (interval <= 0.0) {
		interval = DEFAULT_INTERVAL;
	} else if (interval < 0.01) {
		interval = 0.01;
	} else if (interval > 3600.0) {
		interval = 3600.0;
	}

	m_editSize.GetWindowText(tmpstr, _countof(tmpstr));
	pingsize = _wtoi(tmpstr);
	if (pingsize < 1) {
		pingsize = DEFAULT_PING_SIZE;
	} else if (pingsize > 8192) {
		pingsize = 8192;
	}
	
	m_editMaxLRU.GetWindowText(tmpstr, _countof(tmpstr));
	maxLRU = _wtoi(tmpstr);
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
	int sel = m_comboLanguage.GetCurSel();
	if (sel != CB_ERR) {
		mtrlicense.SetLanguage((WinMTRLanguage)m_comboLanguage.GetItemData(sel));
	}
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
