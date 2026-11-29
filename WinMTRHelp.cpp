// WinMTRHelp.cpp : implementation file
//

#include "WinMTRGlobal.h"
#include "WinMTRHelp.h"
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
