// WinMTRHelp.cpp : implementation file
//

#include "WinMTRGlobal.h"
#include "WinMTRHelp.h"
#include "WinMTRLang.h"
#include "afxdialogex.h"


// WinMTRHelp dialog

IMPLEMENT_DYNAMIC(WinMTRHelp, CDialog)

WinMTRHelp::WinMTRHelp(CWnd* pParent /*=NULL*/)
	: CDialog(WinMTRHelp::IDD, pParent)
{

}

WinMTRHelp::~WinMTRHelp()
{
	m_themeControls.Cleanup();
}

void WinMTRHelp::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_MFCLINK1, m_linkHelp);
}


BEGIN_MESSAGE_MAP(WinMTRHelp, CDialog)
	ON_BN_CLICKED(IDOK, &WinMTRHelp::OnBnClickedOk)
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()


// WinMTRHelp message handlers

BOOL WinMTRHelp::OnInitDialog()
{
	CDialog::OnInitDialog();
	SetDlgItemText(IDC_STATIC_HELP_HEADER, MTR_TR(STR_HELP_HEADER));
	SetDlgItemText(IDC_STATIC_HELP_USAGE, MTR_TR(STR_HELP_USAGE));
	SetDlgItemText(IDC_STATIC_HELP_OPTIONS, MTR_TR(STR_HELP_OPTIONS));
	SetDlgItemText(IDC_STATIC_HELP_OPT_INT, MTR_TR(STR_HELP_OPT_INTERVAL));
	SetDlgItemText(IDC_STATIC_HELP_OPT_SIZE, MTR_TR(STR_HELP_OPT_SIZE));
	SetDlgItemText(IDC_STATIC_HELP_OPT_LRU, MTR_TR(STR_HELP_OPT_MAXLRU));
	SetDlgItemText(IDC_STATIC_HELP_OPT_NUM, MTR_TR(STR_HELP_OPT_NUMERIC));
	SetDlgItemText(IDC_STATIC_HELP_OPT_DARK, MTR_TR(STR_HELP_OPT_DARK));
	SetDlgItemText(IDC_STATIC_HELP_OPT_LIGHT, MTR_TR(STR_HELP_OPT_LIGHT));
	SetDlgItemText(IDC_STATIC_HELP_OPT_LANG, MTR_TR(STR_HELP_OPT_LANG));
	SetDlgItemText(IDC_STATIC_HELP_OPT_HELP, MTR_TR(STR_HELP_OPT_HELP));
	SetDlgItemText(IDOK, MTR_TR(STR_COMMON_OK));

	m_linkHelp.SetURL(WINMTR_HOMEPAGE);
	m_linkHelp.SetWindowText(_T("kutuk0"));
	WinMTRTheme::Instance().ApplyDialogTheme(this, m_themeControls, true);
	WinMTRTheme::Instance().StyleLinkControl(m_linkHelp, WinMTRTheme::Instance().BgColor());
	return TRUE;
}

BOOL WinMTRHelp::OnEraseBkgnd(CDC* pDC)
{
	if (WinMTRTheme::Instance().HandleEraseBkgnd(this, pDC)) {
		return TRUE;
	}
	return CDialog::OnEraseBkgnd(pDC);
}

HBRUSH WinMTRHelp::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	return WinMTRTheme::Instance().HandleCtlColor(pDC, pWnd, nCtlColor, hbr);
}

void WinMTRHelp::OnBnClickedOk()
{
	CDialog::OnOK();
}
