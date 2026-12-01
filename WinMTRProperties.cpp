//*****************************************************************************
// FILE:            WinMTRProperties.cpp
//
//
//*****************************************************************************

#include "WinMTRGlobal.h"
#include "WinMTRProperties.h"
#include "WinMTRLang.h"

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
BEGIN_MESSAGE_MAP(WinMTRProperties, CDialog)
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()


//*****************************************************************************
// WinMTRProperties::WinMTRProperties
//
// 
//*****************************************************************************
WinMTRProperties::WinMTRProperties(CWnd* pParent) : CDialog(WinMTRProperties::IDD, pParent)
{
	host[0] = L'\0';
	ip[0] = L'\0';
	comment[0] = L'\0';
	ping_last = ping_best = ping_avrg = ping_worst = 0.0f;
	pck_sent = pck_recv = pck_loss = 0;
}

WinMTRProperties::~WinMTRProperties()
{
	m_themeControls.Cleanup();
}


//*****************************************************************************
// WinMTRProperties::DoDataExchange
//
// 
//*****************************************************************************
void WinMTRProperties::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_PHOST, m_editHost);
	DDX_Control(pDX, IDC_EDIT_PIP, m_editIP);
	DDX_Control(pDX, IDC_EDIT_PCOMMENT, m_editComment);

	DDX_Control(pDX, IDC_EDIT_PLOSS, m_editLoss);
	DDX_Control(pDX, IDC_EDIT_PSENT, m_editSent);
	DDX_Control(pDX, IDC_EDIT_PRECV, m_editRecv);

	DDX_Control(pDX, IDC_EDIT_PLAST, m_editLast);
	DDX_Control(pDX, IDC_EDIT_PBEST, m_editBest);
	DDX_Control(pDX, IDC_EDIT_PWORST, m_editWorst);
	DDX_Control(pDX, IDC_EDIT_PAVRG, m_editAvrg);
}


//*****************************************************************************
// WinMTRProperties::OnInitDialog
//
// 
//*****************************************************************************
BOOL WinMTRProperties::OnInitDialog() 
{
	CDialog::OnInitDialog();
	wchar_t buf[64];

	SetWindowText(MTR_TR(STR_PROP_CAPTION));
	SetDlgItemText(IDC_STATIC_PROP_HOST_GRP, MTR_TR(STR_PROP_GROUP_HOST));
	SetDlgItemText(IDC_STATIC_PROP_NAME, MTR_TR(STR_PROP_NAME));
	SetDlgItemText(IDC_STATIC_PROP_IP, MTR_TR(STR_PROP_IP));
	SetDlgItemText(IDC_STATIC_PROP_PKT_GRP, MTR_TR(STR_PROP_GROUP_PACKETS));
	SetDlgItemText(IDC_STATIC_PROP_SENT, MTR_TR(STR_PROP_SENT));
	SetDlgItemText(IDC_STATIC_PROP_RECV, MTR_TR(STR_PROP_RECV));
	SetDlgItemText(IDC_STATIC_PROP_LOSS, MTR_TR(STR_PROP_LOSS));
	SetDlgItemText(IDC_STATIC_PROP_PING_GRP, MTR_TR(STR_PROP_GROUP_PING));
	SetDlgItemText(IDC_STATIC_PROP_LAST, MTR_TR(STR_PROP_LAST));
	SetDlgItemText(IDC_STATIC_PROP_BEST, MTR_TR(STR_PROP_BEST));
	SetDlgItemText(IDC_STATIC_PROP_AVRG, MTR_TR(STR_PROP_AVRG));
	SetDlgItemText(IDC_STATIC_PROP_WORST, MTR_TR(STR_PROP_WORST));
	SetDlgItemText(IDOK, MTR_TR(STR_COMMON_OK));
	
	m_editIP.SetWindowText(ip);
	m_editHost.SetWindowText(host);
	m_editComment.SetWindowText(comment);

	swprintf_s(buf, L"%d", pck_loss);
	m_editLoss.SetWindowText(buf);
	swprintf_s(buf, L"%d", pck_sent);
	m_editSent.SetWindowText(buf);
	swprintf_s(buf, L"%d", pck_recv);
	m_editRecv.SetWindowText(buf);

	swprintf_s(buf, L"%.1f", ping_last);
	m_editLast.SetWindowText(buf);
	swprintf_s(buf, L"%.1f", ping_best);
	m_editBest.SetWindowText(buf);
	swprintf_s(buf, L"%.1f", ping_worst);
	m_editWorst.SetWindowText(buf);
	swprintf_s(buf, L"%.1f", ping_avrg);
	m_editAvrg.SetWindowText(buf);

	WinMTRTheme &theme = WinMTRTheme::Instance();
	theme.ApplyDialogTheme(this, m_themeControls, true);
	bool dark = theme.IsDarkMode();
	m_editHost.SetDarkMode(dark);
	m_editIP.SetDarkMode(dark);
	m_editComment.SetDarkMode(dark);
	m_editSent.SetDarkMode(dark);
	m_editRecv.SetDarkMode(dark);
	m_editLoss.SetDarkMode(dark);
	m_editLast.SetDarkMode(dark);
	m_editBest.SetDarkMode(dark);
	m_editWorst.SetDarkMode(dark);
	m_editAvrg.SetDarkMode(dark);

	if (CWnd *pOk = GetDlgItem(IDOK)) {
		pOk->SetFocus();
	}
	return FALSE;
}

BOOL WinMTRProperties::OnEraseBkgnd(CDC* pDC)
{
	if (WinMTRTheme::Instance().HandleEraseBkgnd(this, pDC)) {
		return TRUE;
	}
	return CDialog::OnEraseBkgnd(pDC);
}

HBRUSH WinMTRProperties::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	return WinMTRTheme::Instance().HandleCtlColor(pDC, pWnd, nCtlColor, hbr);
}
