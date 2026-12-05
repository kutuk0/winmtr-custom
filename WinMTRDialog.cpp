//*****************************************************************************
// FILE:            WinMTRDialog.cpp
//
//
//*****************************************************************************

#include "WinMTRGlobal.h"
#include "WinMTRDialog.h"
#include "WinMTROptions.h"
#include "WinMTRProperties.h"
#include "WinMTRNet.h"
#include <iostream>
#include <sstream>
#include <string>

#ifdef _DEBUG
#define TRACE_MSG(msg)										\
	do {													\
		std::ostringstream dbg_msg(std::ostringstream::out);\
		dbg_msg << msg << std::endl;						\
		OutputDebugStringA(dbg_msg.str().c_str());			\
	} while (0)
#else
#define TRACE_MSG(msg) do {} while (0)
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static	 char THIS_FILE[] = __FILE__;
#endif

namespace {

void AppendHtmlEscaped(std::wstring &dest, const wchar_t *src)
{
	if (!src) return;
	for (const wchar_t *p = src; *p; ++p) {
		switch (*p) {
			case L'&':  dest += L"&amp;"; break;
			case L'<':  dest += L"&lt;"; break;
			case L'>':  dest += L"&gt;"; break;
			case L'"':  dest += L"&quot;"; break;
			default:    dest += *p; break;
		}
	}
}

void AppendRightAligned(std::wstring &dest, const wchar_t *text, int width)
{
	int dispLen = WinMTRLang::DisplayLength(text);
	for (int i = dispLen; i < width; i++) {
		dest += L' ';
	}
	if (text) {
		dest += text;
	}
}

void AppendCentered(std::wstring &dest, const wchar_t *text, int width)
{
	int dispLen = WinMTRLang::DisplayLength(text);
	int padTotal = (width > dispLen) ? (width - dispLen) : 0;
	int padLeft = padTotal / 2;
	int padRight = padTotal - padLeft;
	for (int i = 0; i < padLeft; i++) dest += L' ';
	if (text) dest += text;
	for (int i = 0; i < padRight; i++) dest += L' ';
}

__int64 RoundTenths(double ms)
{
	return (__int64)floor(ms * 10.0 + 0.5);
}

void FormatHopHostname(const s_nethost &h, wchar_t *buf, size_t bufCount)
{
	if (!buf || bufCount == 0) return;
	if (h.addr == 0 && h.lastError != 0) {
		wcsncpy(buf, WinMTRLang::Instance().GetIcmpErrorMessage(h.lastError), bufCount - 1);
		buf[bufCount - 1] = L'\0';
		return;
	}
	if (h.name[0] != '\0') {
		std::wstring wname = WinMTRLang::Utf8ToWide(h.name);
		wcsncpy(buf, wname.c_str(), bufCount - 1);
		buf[bufCount - 1] = L'\0';
		return;
	}
	char ipBuf[64];
	WinMTRNet::FormatIPv4(h.addr, ipBuf, sizeof(ipBuf));
	if (ipBuf[0] == '\0') {
		wcsncpy(buf, MTR_TR(STR_HOST_NO_RESPONSE), bufCount - 1);
		buf[bufCount - 1] = L'\0';
		return;
	}
	std::wstring wip = WinMTRLang::Utf8ToWide(ipBuf);
	wcsncpy(buf, wip.c_str(), bufCount - 1);
	buf[bufCount - 1] = L'\0';
}

} // namespace

unsigned __stdcall PingThread(void *p);

//*****************************************************************************
// BEGIN_MESSAGE_MAP
//
// 
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDialog, CDialog)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_QUERYDRAGICON()
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(ID_RESTART, OnRestart)
	ON_BN_CLICKED(ID_OPTIONS, OnOptions)
	ON_BN_CLICKED(ID_CTTC, OnCTTC)
	ON_BN_CLICKED(ID_CHTC, OnCHTC)
	ON_BN_CLICKED(ID_EXPT, OnEXPT)
	ON_BN_CLICKED(ID_EXPH, OnEXPH)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_MTR, OnDblclkList)
	ON_NOTIFY(LVN_KEYDOWN, IDC_LIST_MTR, OnLvnKeydownList)
	ON_NOTIFY(NM_CUSTOMDRAW, IDC_LIST_MTR, &WinMTRDialog::OnNMCustomdrawListMtr)
	ON_CBN_SELCHANGE(IDC_COMBO_HOST, &WinMTRDialog::OnCbnSelchangeComboHost)
	ON_CBN_SELENDOK(IDC_COMBO_HOST, &WinMTRDialog::OnCbnSelendokComboHost)
	ON_MESSAGE(WM_WINMTR_CLEAR_HISTORY, &WinMTRDialog::OnClearHistoryRequest)
	ON_WM_TIMER()
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDCANCEL, &WinMTRDialog::OnBnClickedCancel)
	ON_MESSAGE(WM_WINMTR_UPDATE, &WinMTRDialog::OnWinMtrUpdate)
END_MESSAGE_MAP()


//*****************************************************************************
// WinMTRDialog::WinMTRDialog
//
// 
//*****************************************************************************
WinMTRDialog::WinMTRDialog(CWnd* pParent) 
			: CDialog(WinMTRDialog::IDD, pParent),
			state(IDLE),
			transition(IDLE_TO_IDLE)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_autostart = 0;
	msz_defaulthostname[0] = L'\0';
	m_pendingHost[0] = '\0';
	useDNS = DEFAULT_DNS;
	darkMode = TRUE;
	language = WinMTRLang::Instance().GetLanguage();
	interval = DEFAULT_INTERVAL;
	pingsize = DEFAULT_PING_SIZE;
	maxLRU = DEFAULT_MAX_LRU;
	nrLRU = 0;

	hasIntervalFromCmdLine = false;
	hasPingsizeFromCmdLine = false;
	hasMaxLRUFromCmdLine = false;
	hasUseDNSFromCmdLine = false;
	hasDarkModeFromCmdLine = false;
	hasLanguageFromCmdLine = false;

	resolvedTargetAddr = 0;
	hasResolvedTargetAddr = false;

	memset(m_cachedHosts, 0, sizeof(m_cachedHosts));
	m_cachedCount = 0;
	m_hasCachedDisplay = false;
	m_userResized = false;
	m_autoResizing = false;
	m_lastAutoHopCount = 0;
	m_lastAutoHostColWidth = 0;
	m_timerTickCount = 0;

	traceThreadMutex = CreateMutex(NULL, FALSE, NULL);
	hTraceDoneEvent = CreateEvent(NULL, TRUE, TRUE, NULL);
	wmtrnet = new WinMTRNet(this);
}

WinMTRDialog::~WinMTRDialog()
{
	m_themeControls.Cleanup();
	if (::IsWindow(m_listHeader.GetSafeHwnd())) {
		m_listHeader.UnsubclassWindow();
	}
	if (m_listRowHeightImg.GetSafeHandle()) {
		m_listRowHeightImg.DeleteImageList();
	}
	delete wmtrnet;
	CloseHandle(traceThreadMutex);
	if (hTraceDoneEvent) {
		CloseHandle(hTraceDoneEvent);
	}
}

//*****************************************************************************
// WinMTRDialog::DoDataExchange
//
// 
//*****************************************************************************
void WinMTRDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, ID_OPTIONS, m_buttonOptions);
	DDX_Control(pDX, IDCANCEL, m_buttonExit);
	DDX_Control(pDX, ID_RESTART, m_buttonStart);
	DDX_Control(pDX, ID_CTTC, m_buttonCopyText);
	DDX_Control(pDX, ID_CHTC, m_buttonCopyHtml);
	DDX_Control(pDX, ID_EXPT, m_buttonExpT);
	DDX_Control(pDX, ID_EXPH, m_buttonExpH);
	DDX_Control(pDX, IDC_COMBO_HOST, m_comboHost);
	DDX_Control(pDX, IDC_LIST_MTR, m_listMTR);
	DDX_Control(pDX, IDC_STATIC_HOST_GRP, m_staticHost);
	DDX_Control(pDX, IDC_STATICS, m_staticS);
	DDX_Control(pDX, IDC_STATICJ, m_staticJ);
	DDX_Control(pDX, IDC_STATIC_HOST, m_staticHostLabel);
}

BOOL WinMTRDialog::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg && pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN) {
		if (::IsWindow(m_listMTR.m_hWnd) && ::GetFocus() == m_listMTR.m_hWnd) {
			POSITION pos = m_listMTR.GetFirstSelectedItemPosition();
			if (pos != NULL) {
				int nItem = m_listMTR.GetNextSelectedItem(pos);
				ShowHopProperties(nItem);
				return TRUE;
			}
		}
	}
	return CDialog::PreTranslateMessage(pMsg);
}


//*****************************************************************************
// WinMTRDialog::OnInitDialog
//
// 
//*****************************************************************************
BOOL WinMTRDialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	ModifyStyle(0, WS_CLIPCHILDREN);

	#ifndef  _WIN64
	const wchar_t caption[] = L"WinMTR v1.1.0 (32-bit) by kutuk0";
	#else
	const wchar_t caption[] = L"WinMTR v1.1.0 (64-bit) by kutuk0";
	#endif

	SetTimer(1, WINMTR_DIALOG_TIMER, NULL);
	SetWindowText(caption);

	SetIcon(m_hIcon, TRUE);			
	SetIcon(m_hIcon, FALSE);
	
	if(!statusBar.Create( this ))
		AfxMessageBox(MTR_TR(STR_ERR_STATUSBAR_CREATE));
	statusBar.GetStatusBarCtrl().SetMinHeight(WinMTRTheme::ScaleDpi(m_hWnd, 26));
		
	UINT sbi[1];
	sbi[0] = IDS_STRING_SB_NAME;	
	statusBar.SetIndicators( sbi,1);
	statusBar.SetPaneInfo(0, statusBar.GetItemID(0),SBPS_STRETCH, NULL );
	{ // Add developer GitHub URL
		if (!m_linkStatus.Create(_T("kutuk0"), WS_CHILD|WS_VISIBLE|WS_TABSTOP, CRect(0,0,0,0), &statusBar, 1234)) {
			TRACE(_T("Failed to create button control.\n"));
			return FALSE;
		}

		m_linkStatus.SetURL(WINMTR_HOMEPAGE);
			
		if(!statusBar.AddPane(1234,1)) {
			AfxMessageBox(MTR_TR(STR_ERR_STATUSBAR_PANE), MB_ICONERROR);
			return FALSE;
		}
			
		statusBar.SetPaneWidth(statusBar.CommandToIndex(1234), WinMTRTheme::ScaleDpi(m_hWnd, 90));
		statusBar.AddPaneControl(&m_linkStatus, 1234, FALSE);
	}

#ifndef LVS_EX_DOUBLEBUFFER
#define LVS_EX_DOUBLEBUFFER 0x00010000
#endif

	m_listMTR.SetExtendedStyle(m_listMTR.GetExtendedStyle() | LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);

	int rowH = WinMTRTheme::ScaleDpi(m_hWnd, 24);
	if (rowH < 20) rowH = 20;
	if (m_listRowHeightImg.Create(1, rowH, ILC_COLOR4, 1, 0)) {
		m_listMTR.SetImageList(&m_listRowHeightImg, LVSIL_SMALL);
	}

	for(int i = 0; i< MTR_NR_COLS; i++) {
		int fmt = (i == 0) ? LVCFMT_LEFT : LVCFMT_RIGHT;
		int colW = WinMTRTheme::ScaleDpi(m_hWnd, MTR_COL_LENGTH[i]);
		m_listMTR.InsertColumn(i, WinMTRLang::Instance().GetColumnName(i), fmt, colW, -1);
	}

	CHeaderCtrl *pHdr = m_listMTR.GetHeaderCtrl();
	if (pHdr && ::IsWindow(pHdr->GetSafeHwnd())) {
		m_listHeader.SubclassWindow(pHdr->GetSafeHwnd());
	}
   
	m_comboHost.SetFocus();

	// Adjust the dialog window dimensions to a clean, non-maximized default size
	if (IsZoomed()) {
		ShowWindow(SW_RESTORE);
	}
	ModifyStyle(WS_MAXIMIZE, 0);

	MONITORINFO mi;
	memset(&mi, 0, sizeof(mi));
	mi.cbSize = sizeof(mi);
	HMONITOR hMon = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTOPRIMARY);
	CRect rcWork(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
	if (hMon && ::GetMonitorInfo(hMon, &mi)) {
		rcWork = mi.rcWork;
	}

	int targetWidth = WinMTRTheme::ScaleDpi(m_hWnd, 860);
	int targetHeight = WinMTRTheme::ScaleDpi(m_hWnd, 420);

	int maxWorkW = rcWork.Width() - 40;
	int maxWorkH = rcWork.Height() - 60;
	if (maxWorkW > 640 && targetWidth > maxWorkW) targetWidth = maxWorkW;
	if (maxWorkH > 300 && targetHeight > maxWorkH) targetHeight = maxWorkH;

	int posX = rcWork.left + (rcWork.Width() - targetWidth) / 2;
	int posY = rcWork.top + (rcWork.Height() - targetHeight) / 2;

	m_autoResizing = true;
	SetWindowPos(NULL, posX, posY, targetWidth, targetHeight, SWP_NOZORDER | SWP_NOACTIVATE);
	m_autoResizing = false;

	CRect rcClientNow;
	GetClientRect(&rcClientNow);
	LayoutControls(rcClientNow.Width(), rcClientNow.Height());
	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0);
	UpdateListColumnsWidth();

	InitRegistry();
	m_comboHost.SetVisibleDropItems(14);
	m_comboHost.UpdateDroppedWidth();
	ApplyLanguage();
	ApplyTheme(true);

	// First ShowWindow consumes STARTUPINFO.wShowWindow (which may be SW_SHOWMAXIMIZED).
	// If Windows forced maximization, immediately restore and apply our normal centered rect.
	ShowWindow(SW_SHOWNORMAL);
	if (IsZoomed()) {
		m_autoResizing = true;
		ShowWindow(SW_RESTORE);
		SetWindowPos(NULL, posX, posY, targetWidth, targetHeight, SWP_NOZORDER | SWP_NOACTIVATE);
		m_autoResizing = false;
		GetClientRect(&rcClientNow);
		LayoutControls(rcClientNow.Width(), rcClientNow.Height());
		RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0);
		UpdateListColumnsWidth();
	}

	if (m_autostart) {
		m_comboHost.SetWindowText(msz_defaulthostname);
		OnRestart();
	}

	return FALSE;
}

void WinMTRDialog::ApplyTheme(bool subclassControls)
{
	WinMTRTheme &theme = WinMTRTheme::Instance();
	theme.SetDarkMode(darkMode != FALSE);

	theme.ApplyDialogTheme(this, m_themeControls, subclassControls);

	bool dark = theme.IsDarkMode();
	m_buttonOptions.SetDarkMode(dark);
	m_buttonExit.SetDarkMode(dark);
	m_buttonStart.SetDarkMode(dark);
	m_buttonCopyText.SetDarkMode(dark);
	m_buttonCopyHtml.SetDarkMode(dark);
	m_buttonExpT.SetDarkMode(dark);
	m_buttonExpH.SetDarkMode(dark);
	m_staticHost.SetDarkMode(dark);
	m_staticS.SetDarkMode(dark);
	m_staticJ.SetDarkMode(dark);
	m_comboHost.SetDarkMode(dark);
	m_listMTR.SetDarkMode(dark);
	m_listHeader.SetDarkMode(dark);

	theme.StyleLinkControl(m_linkStatus, theme.StatusBgColor());
	statusBar.RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void WinMTRDialog::ApplyLanguage()
{
	WinMTRLang &L = WinMTRLang::Instance();
	L.SetLanguage(language);

	SetDlgItemText(IDC_STATIC_HOST, L.Get(STR_MAIN_HOST_LABEL));
	SetDlgItemText(ID_RESTART, (state == IDLE) ? L.Get(STR_MAIN_START) : L.Get(STR_MAIN_STOP));
	SetDlgItemText(ID_OPTIONS, L.Get(STR_MAIN_OPTIONS));
	SetDlgItemText(IDCANCEL, L.Get(STR_MAIN_EXIT));
	SetDlgItemText(ID_CTTC, L.Get(STR_MAIN_COPY_TEXT));
	SetDlgItemText(ID_CHTC, L.Get(STR_MAIN_COPY_HTML));
	SetDlgItemText(ID_EXPT, L.Get(STR_MAIN_EXPORT_TEXT));
	SetDlgItemText(ID_EXPH, L.Get(STR_MAIN_EXPORT_HTML));

	if (::IsWindow(m_listMTR.m_hWnd)) {
		for (int i = 0; i < MTR_NR_COLS; i++) {
			LVCOLUMN lvc;
			memset(&lvc, 0, sizeof(lvc));
			lvc.mask = LVCF_TEXT;
			lvc.pszText = const_cast<LPWSTR>(L.GetColumnName(i));
			m_listMTR.SetColumn(i, &lvc);
		}
		if (::IsWindow(m_listHeader.GetSafeHwnd())) {
			m_listHeader.Invalidate(FALSE);
		}
	}

	if (::IsWindow(m_comboHost.m_hWnd)) {
		CString currentText;
		m_comboHost.GetWindowText(currentText);
		int count = m_comboHost.GetCount();
		if (count > 0) {
			m_comboHost.DeleteString(count - 1);
		}
		m_comboHost.AddString(L.Get(STR_MAIN_CLEAR_HISTORY));
		m_comboHost.SetWindowText(currentText);
		m_comboHost.UpdateDroppedWidth();
	}

	if (::IsWindow(statusBar.m_hWnd)) {
		if (state == TRACING) {
			statusBar.SetStatusState(WinMTRStatusBar::STATUS_TRACING);
			statusBar.SetPaneText(0, L.Get(STR_STATUS_TRACING));
		} else if (state == STOPPING || state == EXIT) {
			statusBar.SetStatusState(WinMTRStatusBar::STATUS_STOPPING);
			statusBar.SetPaneText(0, L.Get(STR_STATUS_STOPPING));
		} else {
			statusBar.SetStatusState(WinMTRStatusBar::STATUS_IDLE);
			statusBar.SetPaneText(0, L.Get(STR_STATUS_READY));
		}
	}

	if (::IsWindow(m_listMTR.m_hWnd) && m_listMTR.GetItemCount() > 0) {
		m_hasCachedDisplay = false;
		DisplayRedraw();
	}

	RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

//*****************************************************************************
// WinMTRDialog::InitRegistry
//
// 
//*****************************************************************************
BOOL WinMTRDialog::InitRegistry()
{
	HKEY hKey = NULL, hKey_v = NULL;
	DWORD res = 0, tmp_dword = 0, value_size = 0;
	LONG r;

	r = RegCreateKeyExW(	HKEY_CURRENT_USER, 
					L"Software\\WinMTR", 
					0, 
					NULL,
					REG_OPTION_NON_VOLATILE,
					KEY_ALL_ACCESS,
					NULL,
					&hKey,
					&res);
	if( r != ERROR_SUCCESS) 
		return FALSE;

	RegSetValueExW(hKey, L"Version", 0, REG_SZ, (const BYTE *)WINMTR_VERSION, sizeof(WINMTR_VERSION));
	RegSetValueExW(hKey, L"License", 0, REG_SZ, (const BYTE *)WINMTR_LICENSE, sizeof(WINMTR_LICENSE));
	RegSetValueExW(hKey, L"HomePage", 0, REG_SZ, (const BYTE *)WINMTR_HOMEPAGE, sizeof(WINMTR_HOMEPAGE));

	r = RegCreateKeyExW(	hKey, 
					L"Config", 
					0, 
					NULL,
					REG_OPTION_NON_VOLATILE,
					KEY_ALL_ACCESS,
					NULL,
					&hKey_v,
					&res);
	if( r != ERROR_SUCCESS) {
		RegCloseKey(hKey);
		return FALSE;
	}

	value_size = sizeof(tmp_dword);
	if(RegQueryValueExW(hKey_v, L"PingSize", 0, NULL, (BYTE *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = pingsize;
		RegSetValueExW(hKey_v, L"PingSize", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasPingsizeFromCmdLine) {
			pingsize = (int)tmp_dword;
			if (pingsize < 1) pingsize = DEFAULT_PING_SIZE;
			else if (pingsize > 8192) pingsize = 8192;
		}
	}
	
	value_size = sizeof(tmp_dword);
	if(RegQueryValueExW(hKey_v, L"MaxLRU", 0, NULL, (BYTE *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = maxLRU;
		RegSetValueExW(hKey_v, L"MaxLRU", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasMaxLRUFromCmdLine) {
			maxLRU = (int)tmp_dword;
			if (maxLRU < 0) maxLRU = 0;
			else if (maxLRU > 256) maxLRU = 256;
		}
	}
	
	value_size = sizeof(tmp_dword);
	if(RegQueryValueExW(hKey_v, L"UseDNS", 0, NULL, (BYTE *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = useDNS ? 1 : 0;
		RegSetValueExW(hKey_v, L"UseDNS", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasUseDNSFromCmdLine) useDNS = (tmp_dword != 0) ? TRUE : FALSE;
	}

	value_size = sizeof(tmp_dword);
	if(RegQueryValueExW(hKey_v, L"Interval", 0, NULL, (BYTE *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = (DWORD)(interval * 1000);
		RegSetValueExW(hKey_v, L"Interval", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasIntervalFromCmdLine) {
			interval = (double)tmp_dword / 1000.0;
			if (interval <= 0.0) interval = DEFAULT_INTERVAL;
			else if (interval < 0.01) interval = 0.01;
			else if (interval > 3600.0) interval = 3600.0;
		}
	}

	value_size = sizeof(tmp_dword);
	if(RegQueryValueExW(hKey_v, L"DarkMode", 0, NULL, (BYTE *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = darkMode ? 1 : 0;
		RegSetValueExW(hKey_v, L"DarkMode", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasDarkModeFromCmdLine) darkMode = (tmp_dword != 0) ? TRUE : FALSE;
	}

	{
		wchar_t langBuf[32];
		DWORD langSize = sizeof(langBuf) - sizeof(wchar_t);
		DWORD langType = 0;
		if (RegQueryValueExW(hKey_v, L"Language", 0, &langType, (LPBYTE)langBuf, &langSize) != ERROR_SUCCESS ||
			(langType != REG_SZ && langType != REG_EXPAND_SZ) || langSize == 0) {
			const wchar_t* code = WinMTRLang::LanguageToCode(language);
			RegSetValueExW(hKey_v, L"Language", 0, REG_SZ, (const BYTE *)code, (DWORD)((wcslen(code) + 1) * sizeof(wchar_t)));
		} else {
			langBuf[langSize / sizeof(wchar_t)] = L'\0';
			WinMTRLanguage regLang = WINMTR_LANG_EN;
			if (!hasLanguageFromCmdLine && WinMTRLang::ParseLanguageCode(langBuf, regLang)) {
				language = regLang;
				WinMTRLang::Instance().SetLanguage(language);
			}
		}
	}

	RegCloseKey(hKey_v);
	hKey_v = NULL;

	r = RegCreateKeyExW(	hKey, 
					L"LRU", 
					0, 
					NULL,
					REG_OPTION_NON_VOLATILE,
					KEY_ALL_ACCESS,
					NULL,
					&hKey_v,
					&res);
	if( r != ERROR_SUCCESS) {
		RegCloseKey(hKey);
		return FALSE;
	}

	m_comboHost.SetRedraw(FALSE);
	m_comboHost.InitStorage(maxLRU + 1, 64);

	value_size = sizeof(tmp_dword);
	if(RegQueryValueExW(hKey_v, L"NrLRU", 0, NULL, (BYTE *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = nrLRU;
		RegSetValueExW(hKey_v, L"NrLRU", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
	} else {
		wchar_t key_name[20];
		wchar_t str_host[255];
		nrLRU = (int)tmp_dword;
		if (nrLRU < 0) nrLRU = 0;
		if (nrLRU > maxLRU) nrLRU = maxLRU;
		for(int i=0;i<maxLRU;i++) {
			swprintf_s(key_name, L"Host%d", i+1);
			value_size = sizeof(str_host) - sizeof(wchar_t);
			DWORD valType = 0;
			if(RegQueryValueExW(hKey_v, key_name, 0, &valType, (BYTE *)str_host, &value_size) == ERROR_SUCCESS &&
				(valType == REG_SZ || valType == REG_EXPAND_SZ) && value_size > 0) {
				str_host[value_size / sizeof(wchar_t)] = L'\0';
				if (str_host[0] != L'\0') {
					m_comboHost.AddString(str_host);
				}
			}
		}
	}
	m_comboHost.AddString(MTR_TR(STR_MAIN_CLEAR_HISTORY));
	m_comboHost.SetRedraw(TRUE);
	m_comboHost.Invalidate();

	RegCloseKey(hKey_v);
	RegCloseKey(hKey);
	return TRUE;
}


//*****************************************************************************
// WinMTRDialog::OnSizing
//
// 
//*****************************************************************************
void WinMTRDialog::OnSizing(UINT fwSide, LPRECT pRect) 
{
	CDialog::OnSizing(fwSide, pRect);
	if (!m_autoResizing) {
		m_userResized = true;
	}

	int minW = WinMTRTheme::ScaleDpi(m_hWnd, 680);
	int minH = WinMTRTheme::ScaleDpi(m_hWnd, 320);

	if ((pRect->right - pRect->left) < minW) {
		if (fwSide == WMSZ_LEFT || fwSide == WMSZ_TOPLEFT || fwSide == WMSZ_BOTTOMLEFT) {
			pRect->left = pRect->right - minW;
		} else {
			pRect->right = pRect->left + minW;
		}
	}
	if ((pRect->bottom - pRect->top) < minH) {
		if (fwSide == WMSZ_TOP || fwSide == WMSZ_TOPLEFT || fwSide == WMSZ_TOPRIGHT) {
			pRect->top = pRect->bottom - minH;
		} else {
			pRect->bottom = pRect->top + minH;
		}
	}
}


void WinMTRDialog::UpdateListColumnsWidth()
{
	if (!::IsWindow(m_listMTR.m_hWnd)) return;

	CRect rcListClient;
	m_listMTR.GetClientRect(&rcListClient);
	if (rcListClient.Width() <= 0) return;

	int numericTotal = 0;
	for (int col = 1; col < MTR_NR_COLS; col++) {
		numericTotal += m_listMTR.GetColumnWidth(col);
	}

	int baseMinHost = WinMTRTheme::ScaleDpi(m_hWnd, 220);
	int hostWidth = rcListClient.Width() - numericTotal - 2;
	int minHostWidth = (m_lastAutoHostColWidth > baseMinHost) ? m_lastAutoHostColWidth : baseMinHost;
	if (hostWidth < minHostWidth) {
		hostWidth = minHostWidth;
	}

	if (m_listMTR.GetColumnWidth(0) != hostWidth) {
		m_listMTR.SetColumnWidth(0, hostWidth);
	}
}


void WinMTRDialog::AdjustWindowToFitHops(int displayHopCount, int maxHostTextWidth)
{
	if (!::IsWindow(m_hWnd) || !::IsWindow(m_listMTR.m_hWnd)) return;
	if (IsIconic() || IsZoomed()) return;

	int minCol0 = WinMTRTheme::ScaleDpi(m_hWnd, MTR_COL_LENGTH[0]);
	int maxCol0 = WinMTRTheme::ScaleDpi(m_hWnd, 520);
	int desiredHostCol = maxHostTextWidth + WinMTRTheme::ScaleDpi(m_hWnd, 28);
	if (desiredHostCol < minCol0) {
		desiredHostCol = minCol0;
	}
	if (desiredHostCol > maxCol0) {
		desiredHostCol = maxCol0;
	}

	bool hostGrew = (desiredHostCol > m_lastAutoHostColWidth + 4);
	bool hopCountChanged = (displayHopCount != m_lastAutoHopCount);

	if (!hostGrew && !hopCountChanged) {
		return;
	}

	if (hostGrew) {
		m_lastAutoHostColWidth = desiredHostCol;
	}
	m_lastAutoHopCount = displayHopCount;

	if (m_userResized) {
		UpdateListColumnsWidth();
		return;
	}

	MONITORINFO mi;
	memset(&mi, 0, sizeof(mi));
	mi.cbSize = sizeof(mi);
	HMONITOR hMon = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);
	CRect rcWork(0, 0, ::GetSystemMetrics(SM_CXSCREEN), ::GetSystemMetrics(SM_CYSCREEN));
	if (hMon && ::GetMonitorInfo(hMon, &mi)) {
		rcWork = mi.rcWork;
	}

	CRect rcWin, rcListWin, rcListClient;
	GetWindowRect(&rcWin);
	m_listMTR.GetWindowRect(&rcListWin);
	m_listMTR.GetClientRect(&rcListClient);

	int headerHeight = WinMTRTheme::ScaleDpi(m_hWnd, 26);
	CHeaderCtrl *pHdr = m_listMTR.GetHeaderCtrl();
	if (pHdr && ::IsWindow(pHdr->GetSafeHwnd())) {
		CRect rcHdr;
		pHdr->GetWindowRect(&rcHdr);
		if (rcHdr.Height() > 0) headerHeight = rcHdr.Height();
	}

	int rowHeight = WinMTRTheme::ScaleDpi(m_hWnd, 24);
	if (m_listMTR.GetItemCount() > 0) {
		CRect rcItem;
		if (m_listMTR.GetItemRect(0, &rcItem, LVIR_BOUNDS) && rcItem.Height() > 0) {
			rowHeight = rcItem.Height();
		}
	}

	int effectiveRows = (displayHopCount > 0) ? displayHopCount : 6;
	int neededListClientH = headerHeight + effectiveRows * rowHeight + WinMTRTheme::ScaleDpi(m_hWnd, 8);
	int listNonClientH = rcListWin.Height() - rcListClient.Height();
	if (listNonClientH < 2) listNonClientH = 2;
	int chromeH = rcWin.Height() - rcListWin.Height();
	int targetWinH = chromeH + neededListClientH + listNonClientH;

	int minWinH = WinMTRTheme::ScaleDpi(m_hWnd, 360);
	int maxWinH = rcWork.Height() - WinMTRTheme::ScaleDpi(m_hWnd, 40);
	if (maxWinH < minWinH) maxWinH = minWinH;
	if (targetWinH < minWinH) targetWinH = minWinH;
	if (targetWinH > maxWinH) targetWinH = maxWinH;

	int numericTotal = 0;
	for (int col = 1; col < MTR_NR_COLS; col++) {
		numericTotal += m_listMTR.GetColumnWidth(col);
	}
	int vScrollReserve = (chromeH + neededListClientH + listNonClientH > maxWinH) ? (::GetSystemMetrics(SM_CXVSCROLL) + 4) : 4;
	int neededListClientW = m_lastAutoHostColWidth + numericTotal + vScrollReserve;
	int chromeW = rcWin.Width() - rcListClient.Width();
	int targetWinW = chromeW + neededListClientW;
	if (targetWinW < rcWin.Width()) {
		targetWinW = rcWin.Width();
	}
	int minWinW = WinMTRTheme::ScaleDpi(m_hWnd, 680);
	int maxWinW = rcWork.Width() - WinMTRTheme::ScaleDpi(m_hWnd, 40);
	if (maxWinW > minWinW && targetWinW > maxWinW) {
		targetWinW = maxWinW;
	}

	if (targetWinW != rcWin.Width() || targetWinH != rcWin.Height()) {
		int newLeft = rcWin.left;
		int newTop = rcWin.top;
		if (newLeft + targetWinW > rcWork.right) {
			newLeft = rcWork.right - targetWinW;
		}
		if (newLeft < rcWork.left) {
			newLeft = rcWork.left;
		}
		if (newTop + targetWinH > rcWork.bottom) {
			newTop = rcWork.bottom - targetWinH;
		}
		if (newTop < rcWork.top) {
			newTop = rcWork.top;
		}

		m_autoResizing = true;
		SetWindowPos(NULL, newLeft, newTop, targetWinW, targetWinH, SWP_NOZORDER | SWP_NOACTIVATE);
		m_autoResizing = false;
	}

	UpdateListColumnsWidth();
}


void WinMTRDialog::LayoutControls(int cx, int cy)
{
	if (cx <= 0 || cy <= 0) return;

	CRect rcAvail;
	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0, reposQuery, rcAvail);
	int availBottom = (rcAvail.Height() > 0) ? rcAvail.bottom : (cy - WinMTRTheme::ScaleDpi(m_hWnd, 26));

	const int margin   = WinMTRTheme::ScaleDpi(m_hWnd, 10);
	const int topY     = WinMTRTheme::ScaleDpi(m_hWnd, 8);
	const int cardGap  = WinMTRTheme::ScaleDpi(m_hWnd, 8);
	const int innerPad = WinMTRTheme::ScaleDpi(m_hWnd, 10);
	const int ctrlGap  = WinMTRTheme::ScaleDpi(m_hWnd, 8);

	const int row1H = WinMTRTheme::ScaleDpi(m_hWnd, 44);
	const int row2Y = topY + row1H + WinMTRTheme::ScaleDpi(m_hWnd, 6);
	const int row2H = WinMTRTheme::ScaleDpi(m_hWnd, 40);
	const int listY = row2Y + row2H + WinMTRTheme::ScaleDpi(m_hWnd, 8);
	int listH = availBottom - listY - WinMTRTheme::ScaleDpi(m_hWnd, 6);
	int minListH = WinMTRTheme::ScaleDpi(m_hWnd, 60);
	if (listH < minListH) listH = minListH;

	const int btnH  = WinMTRTheme::ScaleDpi(m_hWnd, 26);
	const int optW  = WinMTRTheme::ScaleDpi(m_hWnd, 96);
	const int exitW = WinMTRTheme::ScaleDpi(m_hWnd, 72);
	const int rightCardW = innerPad + optW + ctrlGap + exitW + innerPad;
	const int rightCardX = cx - margin - rightCardW;
	const int row1BtnY = topY + (row1H - btnH) / 2;

	const int leftCardX = margin;
	int leftCardW = rightCardX - cardGap - leftCardX;
	int minLeftW = WinMTRTheme::ScaleDpi(m_hWnd, 260);
	if (leftCardW < minLeftW) leftCardW = minLeftW;

	const int hostLblW = WinMTRTheme::ScaleDpi(m_hWnd, 44);
	const int startW   = WinMTRTheme::ScaleDpi(m_hWnd, 84);
	const int hostLblX = leftCardX + innerPad;
	const int startX   = leftCardX + leftCardW - innerPad - startW;
	const int comboX   = hostLblX + hostLblW + WinMTRTheme::ScaleDpi(m_hWnd, 4);
	int comboW = startX - ctrlGap - comboX;
	if (comboW < WinMTRTheme::ScaleDpi(m_hWnd, 90)) comboW = WinMTRTheme::ScaleDpi(m_hWnd, 90);

	int comboDropH = btnH;
	int comboEditH = WinMTRTheme::ScaleDpi(m_hWnd, 22);
	if (::IsWindow(m_comboHost.m_hWnd)) {
		CRect rcCombo;
		m_comboHost.GetWindowRect(&rcCombo);
		if (rcCombo.Height() > 0) comboDropH = rcCombo.Height();
		int eh = m_comboHost.GetItemHeight(-1);
		if (eh > 0) comboEditH = eh + 6;
	}
	int comboY = topY + (row1H - comboEditH) / 2;

	const int row2X = margin;
	const int row2W = cx - margin * 2;
	const int row2BtnY = row2Y + (row2H - btnH) / 2;
	int cttcW = WinMTRTheme::ScaleDpi(m_hWnd, 156);
	int chtcW = WinMTRTheme::ScaleDpi(m_hWnd, 162);
	int exptW = WinMTRTheme::ScaleDpi(m_hWnd, 112);
	int exphW = WinMTRTheme::ScaleDpi(m_hWnd, 112);

	int totalBtnsW = innerPad * 2 + cttcW + chtcW + exptW + exphW + ctrlGap * 3;
	if (totalBtnsW > row2W && row2W > WinMTRTheme::ScaleDpi(m_hWnd, 300)) {
		int availBtnSpace = row2W - innerPad * 2 - ctrlGap * 3;
		int origSum = cttcW + chtcW + exptW + exphW;
		cttcW = ::MulDiv(cttcW, availBtnSpace, origSum);
		chtcW = ::MulDiv(chtcW, availBtnSpace, origSum);
		exptW = ::MulDiv(exptW, availBtnSpace, origSum);
		exphW = availBtnSpace - cttcW - chtcW - exptW;
	}

	const int cttcX = row2X + innerPad;
	const int chtcX = cttcX + cttcW + ctrlGap;
	const int exphX = row2X + row2W - innerPad - exphW;
	const int exptX = exphX - ctrlGap - exptW;

	HDWP hdwp = ::BeginDeferWindowPos(13);
	auto deferWnd = [&](CWnd &wnd, int x, int y, int w, int h) {
		if (hdwp && ::IsWindow(wnd.m_hWnd)) {
			hdwp = ::DeferWindowPos(hdwp, wnd.m_hWnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
		}
	};

	deferWnd(m_staticHost,      leftCardX,  topY,      leftCardW,  row1H);
	deferWnd(m_staticS,         rightCardX, topY,      rightCardW, row1H);
	deferWnd(m_staticJ,         row2X,      row2Y,     row2W,      row2H);
	deferWnd(m_staticHostLabel, hostLblX,   row1BtnY,  hostLblW,   btnH);
	deferWnd(m_comboHost,       comboX,     comboY,    comboW,     comboDropH);
	deferWnd(m_buttonStart,     startX,     row1BtnY,  startW,     btnH);
	deferWnd(m_buttonOptions,   rightCardX + innerPad, row1BtnY, optW, btnH);
	deferWnd(m_buttonExit,      rightCardX + innerPad + optW + ctrlGap, row1BtnY, exitW, btnH);
	deferWnd(m_buttonCopyText,  cttcX,      row2BtnY,  cttcW,      btnH);
	deferWnd(m_buttonCopyHtml,  chtcX,      row2BtnY,  chtcW,      btnH);
	deferWnd(m_buttonExpT,      exptX,      row2BtnY,  exptW,      btnH);
	deferWnd(m_buttonExpH,      exphX,      row2BtnY,  exphW,      btnH);
	deferWnd(m_listMTR,         margin,     listY,     row2W,      listH);

	if (hdwp) {
		::EndDeferWindowPos(hdwp);
	}
}


//*****************************************************************************
// WinMTRDialog::OnSize
//
// 
//*****************************************************************************
void WinMTRDialog::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	if (nType == SIZE_MINIMIZED || cx <= 0 || cy <= 0) {
		return;
	}

	LayoutControls(cx, cy);
	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0);
	UpdateListColumnsWidth();

	RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE);
	if (::IsWindow(m_staticHost.m_hWnd)) m_staticHost.Invalidate(FALSE);
	if (::IsWindow(m_staticS.m_hWnd)) m_staticS.Invalidate(FALSE);
	if (::IsWindow(m_staticJ.m_hWnd)) m_staticJ.Invalidate(FALSE);
}


//*****************************************************************************
// WinMTRDialog::OnPaint
//
// 
//*****************************************************************************
void WinMTRDialog::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this);

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}


//*****************************************************************************
// WinMTRDialog::OnQueryDragIcon
//
// 
//*****************************************************************************
HCURSOR WinMTRDialog::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}


BOOL WinMTRDialog::OnEraseBkgnd(CDC* pDC)
{
	if (WinMTRTheme::Instance().HandleEraseBkgnd(this, pDC)) {
		return TRUE;
	}
	return CDialog::OnEraseBkgnd(pDC);
}

HBRUSH WinMTRDialog::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	return WinMTRTheme::Instance().HandleCtlColor(pDC, pWnd, nCtlColor, hbr);
}


void WinMTRDialog::OnNMCustomdrawListMtr(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLVCUSTOMDRAW lplvcd = reinterpret_cast<LPNMLVCUSTOMDRAW>(pNMHDR);
	const WinMTRTheme &theme = WinMTRTheme::Instance();

	switch (lplvcd->nmcd.dwDrawStage) {
		case CDDS_PREPAINT:
			*pResult = CDRF_NOTIFYITEMDRAW;
			return;

		case CDDS_ITEMPREPAINT:
		{
			int row = (int)lplvcd->nmcd.dwItemSpec;
			CRect rcRow;
			if (!lplvcd->nmcd.hdc || !m_listMTR.GetItemRect(row, &rcRow, LVIR_BOUNDS)) {
				*pResult = CDRF_DODEFAULT;
				return;
			}

			CRect rcClient;
			m_listMTR.GetClientRect(&rcClient);
			if (rcRow.right < rcClient.right) {
				rcRow.right = rcClient.right;
			}

			bool selected = (m_listMTR.GetItemState(row, LVIS_SELECTED) & LVIS_SELECTED) != 0;
			bool listFocused = (::GetFocus() == m_listMTR.m_hWnd);
			bool hot = (row == m_listMTR.GetHotItemIndex()) || ((lplvcd->nmcd.uItemState & CDIS_HOT) != 0);

			COLORREF bgClr;
			if (selected) {
				bgClr = listFocused ? theme.ListSelBgColor() : theme.ListSelInactiveBgColor();
			} else if (hot) {
				bgClr = theme.ListHoverBgColor();
			} else {
				bgClr = ((row % 2) == 1) ? theme.ListAltBgColor() : theme.ListBgColor();
			}

			CDC dc;
			dc.Attach(lplvcd->nmcd.hdc);
			dc.FillSolidRect(&rcRow, bgClr);

			CFont *pFont = m_listMTR.GetFont();
			CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
			dc.SetBkMode(TRANSPARENT);

			int padH = WinMTRTheme::ScaleDpi(m_listMTR.m_hWnd, 8);
			int col0W = m_listMTR.GetColumnWidth(0);

			for (int col = 0; col < MTR_NR_COLS; col++) {
				CRect rcSub;
				if (col == 0) {
					rcSub = rcRow;
					rcSub.right = rcSub.left + col0W;
				} else {
					if (!m_listMTR.GetSubItemRect(row, col, LVIR_BOUNDS, rcSub)) {
						continue;
					}
				}

				COLORREF textClr = selected ? theme.ListSelTextColor() : theme.TextColor();
				if (!selected && row >= 0 && row < m_cachedCount) {
					const s_nethost &h = m_cachedHosts[row];
					if (col == 1) {
						textClr = theme.MutedTextColor();
					} else if (col == 2 && h.xmit > 0) {
						int pct = WinMTRNet::CalcLossPercent(h.xmit, h.returned);
						if (pct >= 100) {
							textClr = theme.ErrorTextColor();
						} else if (pct > 0) {
							textClr = theme.WarnTextColor();
						} else if (h.returned > 0) {
							textClr = theme.SuccessTextColor();
						}
					} else if (h.addr == 0 && h.xmit > 0) {
						textClr = theme.MutedTextColor();
					} else if (h.returned == 0 && col >= 5) {
						textClr = theme.MutedTextColor();
					}
				}

				CString cellText = m_listMTR.GetItemText(row, col);
				if (!cellText.IsEmpty()) {
					rcSub.DeflateRect(padH, 0);
					if (rcSub.right > rcSub.left) {
						dc.SetTextColor(textClr);
						UINT align = (col == 0) ? DT_LEFT : DT_RIGHT;
						dc.DrawText(cellText, &rcSub, align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
					}
				}
			}

			if (pOldFont) {
				dc.SelectObject(pOldFont);
			}
			dc.Detach();

			*pResult = CDRF_SKIPDEFAULT;
			return;
		}
	}

	*pResult = CDRF_DODEFAULT;
}


//*****************************************************************************
// WinMTRDialog::ShowHopProperties / OnDblclkList / OnLvnKeydownList
//
//*****************************************************************************
void WinMTRDialog::ShowHopProperties(int nItem)
{
	if ((state == TRACING || state == IDLE) && nItem >= 0 && nItem < m_listMTR.GetItemCount() && nItem < MAX_HOPS) {
		WinMTRProperties wmtrprop;

		s_nethost h;
		wmtrnet->GetHostSnapshot(nItem, h);

		if (h.addr == 0) {
			wmtrprop.host[0] = L'\0';
			wmtrprop.ip[0] = L'\0';
			if (h.lastError != 0) {
				wcsncpy(wmtrprop.comment, WinMTRLang::Instance().GetIcmpErrorMessage(h.lastError), _countof(wmtrprop.comment) - 1);
				wmtrprop.comment[_countof(wmtrprop.comment) - 1] = L'\0';
			} else if (h.name[0] != '\0') {
				std::wstring wname = WinMTRLang::Utf8ToWide(h.name);
				wcsncpy(wmtrprop.comment, wname.c_str(), _countof(wmtrprop.comment) - 1);
				wmtrprop.comment[_countof(wmtrprop.comment) - 1] = L'\0';
			} else {
				wcsncpy(wmtrprop.comment, MTR_TR(STR_HOST_NO_RESPONSE_DOT), _countof(wmtrprop.comment) - 1);
				wmtrprop.comment[_countof(wmtrprop.comment) - 1] = L'\0';
			}

			wmtrprop.pck_sent = h.xmit;
			wmtrprop.pck_recv = h.returned;
			wmtrprop.pck_loss = WinMTRNet::CalcLossPercent(h.xmit, h.returned);

			wmtrprop.ping_avrg = wmtrprop.ping_last = 0.0f;
			wmtrprop.ping_best = wmtrprop.ping_worst = 0.0f;
		} else {
			char ipBuf[64];
			WinMTRNet::FormatIPv4(h.addr, ipBuf, sizeof(ipBuf));
			std::wstring wip = WinMTRLang::Utf8ToWide(ipBuf);
			if (h.name[0] != '\0') {
				std::wstring wname = WinMTRLang::Utf8ToWide(h.name);
				wcsncpy(wmtrprop.host, wname.c_str(), _countof(wmtrprop.host) - 1);
				wmtrprop.host[_countof(wmtrprop.host) - 1] = L'\0';
			} else {
				wcsncpy(wmtrprop.host, wip.c_str(), _countof(wmtrprop.host) - 1);
				wmtrprop.host[_countof(wmtrprop.host) - 1] = L'\0';
			}
			wcsncpy(wmtrprop.ip, wip.c_str(), _countof(wmtrprop.ip) - 1);
			wmtrprop.ip[_countof(wmtrprop.ip) - 1] = L'\0';
			wcsncpy(wmtrprop.comment, MTR_TR(STR_HOST_ALIVE), _countof(wmtrprop.comment) - 1);
			wmtrprop.comment[_countof(wmtrprop.comment) - 1] = L'\0';

			wmtrprop.ping_avrg = (float)WinMTRNet::CalcAvgMs(h.total, h.returned);
			wmtrprop.ping_last = (float)h.last; 
			wmtrprop.ping_best = (float)h.best;
			wmtrprop.ping_worst = (float)h.worst; 

			wmtrprop.pck_loss = WinMTRNet::CalcLossPercent(h.xmit, h.returned);
			wmtrprop.pck_recv = h.returned;
			wmtrprop.pck_sent = h.xmit;
		}

		wmtrprop.DoModal();
	}
}

void WinMTRDialog::OnDblclkList(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMITEMACTIVATE pItem = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	*pResult = 0;
	if (!pItem || pItem->iItem < 0) return;
	ShowHopProperties(pItem->iItem);
}

void WinMTRDialog::OnLvnKeydownList(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLVKEYDOWN pLVKeyDown = reinterpret_cast<LPNMLVKEYDOWN>(pNMHDR);
	*pResult = 0;
	if (pLVKeyDown && pLVKeyDown->wVKey == VK_RETURN) {
		POSITION pos = m_listMTR.GetFirstSelectedItemPosition();
		if (pos != NULL) {
			int nItem = m_listMTR.GetNextSelectedItem(pos);
			ShowHopProperties(nItem);
		}
	}
}


//*****************************************************************************
// WinMTRDialog::SetHostName
//
//*****************************************************************************
void WinMTRDialog::SetHostName(const wchar_t *host)
{
	m_autostart = 1;
	wcsncpy(msz_defaulthostname, host, _countof(msz_defaulthostname) - 1);
	msz_defaulthostname[_countof(msz_defaulthostname) - 1] = L'\0';
}


//*****************************************************************************
// WinMTRDialog::SetPingSize
//
//*****************************************************************************
void WinMTRDialog::SetPingSize(int ps)
{
	if (ps < 1) ps = DEFAULT_PING_SIZE;
	else if (ps > 8192) ps = 8192;
	pingsize = ps;
}

//*****************************************************************************
// WinMTRDialog::SetMaxLRU
//
//*****************************************************************************
void WinMTRDialog::SetMaxLRU(int mlru)
{
	if (mlru < 0) mlru = 0;
	else if (mlru > 256) mlru = 256;
	maxLRU = mlru;
}


//*****************************************************************************
// WinMTRDialog::SetInterval
//
//*****************************************************************************
void WinMTRDialog::SetInterval(float i)
{
	if (i <= 0.0f) interval = DEFAULT_INTERVAL;
	else if (i < 0.01f) interval = 0.01;
	else if (i > 3600.0f) interval = 3600.0;
	else interval = i;
}

//*****************************************************************************
// WinMTRDialog::SetUseDNS
//
//*****************************************************************************
void WinMTRDialog::SetUseDNS(BOOL udns)
{
	useDNS = udns;
}

void WinMTRDialog::SetDarkMode(BOOL dm)
{
	darkMode = dm;
}

void WinMTRDialog::SetLanguage(WinMTRLanguage lang)
{
	language = lang;
}


void WinMTRDialog::PruneComboToMaxLRU()
{
	if (!::IsWindow(m_comboHost.m_hWnd)) return;
	int target = (maxLRU > 0) ? maxLRU : 0;
	while (m_comboHost.GetCount() - 1 > target && m_comboHost.GetCount() > 1) {
		m_comboHost.DeleteString(0);
	}
	m_comboHost.UpdateDroppedWidth();
}

void WinMTRDialog::AddHostToLRU(const CString &sHost)
{
	if (maxLRU <= 0 || sHost.IsEmpty() || !::IsWindow(m_comboHost.m_hWnd)) {
		return;
	}
	if (m_comboHost.FindStringExact(-1, sHost) != CB_ERR) {
		return;
	}

	while (m_comboHost.GetCount() - 1 >= maxLRU && m_comboHost.GetCount() > 1) {
		m_comboHost.DeleteString(0);
	}

	int insertPos = m_comboHost.GetCount() - 1;
	if (insertPos < 0) insertPos = 0;
	m_comboHost.InsertString(insertPos, sHost);
	m_comboHost.UpdateDroppedWidth();

	HKEY hKey = NULL;
	DWORD disp = 0;
	LONG r = RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\WinMTR\\LRU", 0, NULL,
		REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, &disp);
	if (r == ERROR_SUCCESS) {
		if (nrLRU >= maxLRU) {
			nrLRU = 0;
		}
		nrLRU++;
		wchar_t key_name[20];
		swprintf_s(key_name, L"Host%d", nrLRU);
		RegSetValueExW(hKey, key_name, 0, REG_SZ,
			(const BYTE *)(LPCTSTR)sHost, (DWORD)((sHost.GetLength() + 1) * sizeof(wchar_t)));
		DWORD tmp_dword = (DWORD)nrLRU;
		RegSetValueExW(hKey, L"NrLRU", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
		RegCloseKey(hKey);
	}
}


//*****************************************************************************
// WinMTRDialog::OnRestart
//
// 
//*****************************************************************************
void WinMTRDialog::OnRestart() 
{
	// If clear history is selected, just clear the registry and listbox and return
	if (IsClearHistorySelected(true)) {
		ClearHistory();
		return;
	}

	CString sHost;

	if(state == IDLE) {
		m_comboHost.GetWindowText(sHost);
		sHost.TrimLeft();
		sHost.TrimRight();
      
		if(sHost.IsEmpty()) {
			AfxMessageBox(MTR_TR(STR_ERR_NO_HOST));
			m_comboHost.SetFocus();
			return ;
		}

		if(InitMTRNet()) {
			m_listMTR.DeleteAllItems();
			m_cachedCount = 0;
			m_hasCachedDisplay = false;
			m_userResized = false;
			m_lastAutoHopCount = 0;
			m_lastAutoHostColWidth = 0;

			Transit(TRACING);
		}
	} else if (state == TRACING) {
		Transit(STOPPING);
	}
}


//*****************************************************************************
// WinMTRDialog::OnOptions
//
// 
//*****************************************************************************
void WinMTRDialog::OnOptions() 
{
	WinMTROptions optDlg(this);

	optDlg.SetPingSize(pingsize);
	optDlg.SetInterval(interval);
	optDlg.SetMaxLRU(maxLRU);
	optDlg.SetUseDNS(useDNS);
	optDlg.SetDarkMode(darkMode);
	optDlg.SetLanguage(language);

	if(IDOK == optDlg.DoModal()) {

		pingsize = optDlg.GetPingSize();
		interval = optDlg.GetInterval();
		maxLRU = optDlg.GetMaxLRU();
		useDNS = optDlg.GetUseDNS();
		BOOL newDarkMode = optDlg.GetDarkMode();
		WinMTRLanguage newLanguage = optDlg.GetLanguage();

		HKEY hKey = NULL;
		DWORD tmp_dword;
		LONG r;
		wchar_t key_name[20];

		DWORD disp = 0;
		r = RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\WinMTR\\Config", 0, NULL,
			REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, &disp);
		if (r == ERROR_SUCCESS) {
			tmp_dword = pingsize;
			RegSetValueExW(hKey, L"PingSize", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
			tmp_dword = maxLRU;
			RegSetValueExW(hKey, L"MaxLRU", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
			tmp_dword = useDNS ? 1 : 0;
			RegSetValueExW(hKey, L"UseDNS", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
			tmp_dword = (DWORD)(interval * 1000);
			RegSetValueExW(hKey, L"Interval", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
			tmp_dword = newDarkMode ? 1 : 0;
			RegSetValueExW(hKey, L"DarkMode", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
			const wchar_t* langCode = WinMTRLang::LanguageToCode(newLanguage);
			RegSetValueExW(hKey, L"Language", 0, REG_SZ, (const BYTE *)langCode, (DWORD)((wcslen(langCode) + 1) * sizeof(wchar_t)));
			RegCloseKey(hKey);
		}
		if(maxLRU < nrLRU) {
			r = RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\WinMTR\\LRU", 0, NULL,
				REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, &disp);
			if (r == ERROR_SUCCESS) {
				for(int i = maxLRU + 1; i<=nrLRU; i++) {
						swprintf_s(key_name, L"Host%d", i);
						RegDeleteValueW(hKey, key_name);
				}
				nrLRU = maxLRU;
				tmp_dword = nrLRU;
				RegSetValueExW(hKey, L"NrLRU", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
				RegCloseKey(hKey);
			}
		}
		PruneComboToMaxLRU();

		if (newLanguage != language) {
			language = newLanguage;
			WinMTRLang::Instance().SetLanguage(language);
			ApplyLanguage();
		}

		if (newDarkMode != darkMode) {
			darkMode = newDarkMode;
			ApplyTheme(false);
		}
	}
}


//*****************************************************************************
// Report helpers (single-lock snapshot, linear-time formatting)
//*****************************************************************************
void WinMTRDialog::BuildTextReport(CString &out) const
{
	s_nethost hosts[MAX_HOPS];
	int nh = wmtrnet->GetSnapshot(hosts, MAX_HOPS);

	std::wstring report;
	report.reserve(512 + (size_t)nh * 128);

	report += L"|--------------------------------------------------------------------------------------------------|\r\n";
	report += L"|";
	AppendCentered(report, MTR_TR(STR_REPORT_TITLE), 98);
	report += L"|\r\n";
	report += L"|";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_HOST), 40);
	report += L" -   %  | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_SENT), 4);
	report += L" | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_RECV), 4);
	report += L" | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_BEST), 6);
	report += L" | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_AVRG), 6);
	report += L" | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_WRST), 6);
	report += L" | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_LAST), 6);
	report += L" |\r\n";
	report += L"|------------------------------------------------|------|------|--------|--------|--------|--------|\r\n";

	wchar_t buf[255], line[256];
	for (int i = 0; i < nh; i++) {
		FormatHopHostname(hosts[i], buf, _countof(buf));
		int pct = WinMTRNet::CalcLossPercent(hosts[i].xmit, hosts[i].returned);
		double avg = WinMTRNet::CalcAvgMs(hosts[i].total, hosts[i].returned);
		report += L"|";
		AppendRightAligned(report, buf, 40);
		if (hosts[i].returned == 0) {
			swprintf_s(line, L" - %4d | %4d | %4d |      - |      - |      - |      - |\r\n",
				pct, hosts[i].xmit, hosts[i].returned);
		} else {
			swprintf_s(line, L" - %4d | %4d | %4d | %6.1f | %6.1f | %6.1f | %6.1f |\r\n",
				pct, hosts[i].xmit, hosts[i].returned, hosts[i].best, avg, hosts[i].worst, hosts[i].last);
		}
		report += line;
	}

	report += L"|________________________________________________|______|______|________|________|________|________|\r\n";
	report += L"   ";
	report += MTR_TR(STR_STATUS_READY);

	out = report.c_str();
}

void WinMTRDialog::BuildHtmlReport(CString &out) const
{
	s_nethost hosts[MAX_HOPS];
	int nh = wmtrnet->GetSnapshot(hosts, MAX_HOPS);

	std::wstring report;
	report.reserve(2048 + (size_t)nh * 192);

	report += L"<!DOCTYPE html>\r\n<html lang=\"";
	report += WinMTRLang::Instance().GetLanguageCode();
	report += L"\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_TITLE));
	report += L"</title>\r\n<style>\r\n"
		L"body{margin:0;padding:24px;background:#f3f4f6;color:#18181b;font-family:\"Segoe UI\",-apple-system,BlinkMacSystemFont,Roboto,sans-serif;font-size:14px}\r\n"
		L".card{max-width:960px;margin:0 auto;background:#fff;border:1px solid #e2e8f0;border-radius:10px;box-shadow:0 4px 16px rgba(15,23,42,.06);overflow:hidden}\r\n"
		L".hdr{padding:16px 20px;border-bottom:1px solid #e2e8f0;display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap}\r\n"
		L".hdr h2{margin:0;font-size:18px;font-weight:600;color:#0f172a}\r\n"
		L".hdr .meta{font-size:12px;color:#64748b}\r\n"
		L"table{width:100%;border-collapse:collapse}\r\n"
		L"th,td{padding:10px 14px;border-bottom:1px solid #eef2f6;text-align:right;font-variant-numeric:tabular-nums}\r\n"
		L"th{background:#f8fafc;color:#475569;font-size:12px;font-weight:600;text-transform:uppercase;letter-spacing:.03em}\r\n"
		L"th:first-child,td:first-child{text-align:left;font-variant-numeric:normal}\r\n"
		L"tbody tr:nth-child(even){background:#f8fafc}\r\n"
		L"tbody tr:hover{background:#eff6ff}\r\n"
		L".loss-ok{color:#15803d;font-weight:600}.loss-warn{color:#b45309;font-weight:600}.loss-err{color:#b91c1c;font-weight:600}.muted{color:#94a3b8}\r\n"
		L"</style></head><body>\r\n<div class=\"card\">\r\n<div class=\"hdr\"><h2>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_TITLE));
	report += L"</h2><span class=\"meta\">";
	AppendHtmlEscaped(report, MTR_TR(STR_STATUS_READY));
	report += L"</span></div>\r\n<table><thead><tr><th>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_HOST));
	report += L"</th><th>%</th><th>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_SENT));
	report += L"</th><th>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_RECV));
	report += L"</th><th>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_BEST));
	report += L"</th><th>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_AVRG));
	report += L"</th><th>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_WRST));
	report += L"</th><th>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_LAST));
	report += L"</th></tr></thead><tbody>\r\n";

	wchar_t buf[255], line[256];
	for (int i = 0; i < nh; i++) {
		FormatHopHostname(hosts[i], buf, _countof(buf));
		int pct = WinMTRNet::CalcLossPercent(hosts[i].xmit, hosts[i].returned);
		double avg = WinMTRNet::CalcAvgMs(hosts[i].total, hosts[i].returned);

		const wchar_t *lossCls = L"muted";
		if (hosts[i].xmit > 0) {
			if (pct >= 100) lossCls = L"loss-err";
			else if (pct > 0) lossCls = L"loss-warn";
			else if (hosts[i].returned > 0) lossCls = L"loss-ok";
		}
		const wchar_t *hostCls = (hosts[i].addr == 0 && hosts[i].xmit > 0) ? L" class=\"muted\"" : L"";

		report += L"<tr><td";
		report += hostCls;
		report += L">";
		AppendHtmlEscaped(report, buf);
		if (hosts[i].returned == 0) {
			swprintf_s(line, L"</td><td class=\"%s\">%d</td><td>%d</td><td>%d</td><td class=\"muted\">-</td><td class=\"muted\">-</td><td class=\"muted\">-</td><td class=\"muted\">-</td></tr>\r\n",
				lossCls, pct, hosts[i].xmit, hosts[i].returned);
		} else {
			swprintf_s(line, L"</td><td class=\"%s\">%d</td><td>%d</td><td>%d</td><td>%.1f</td><td>%.1f</td><td>%.1f</td><td>%.1f</td></tr>\r\n",
				lossCls, pct, hosts[i].xmit, hosts[i].returned, hosts[i].best, avg, hosts[i].worst, hosts[i].last);
		}
		report += line;
	}

	report += L"</tbody></table></div></body></html>\r\n";
	out = report.c_str();
}

void WinMTRDialog::CopyStringToClipboard(const CString &source)
{
	if (!OpenClipboard()) {
		return;
	}
	EmptyClipboard();

	SIZE_T wideBytes = ((SIZE_T)source.GetLength() + 1) * sizeof(wchar_t);
	HGLOBAL hWide = GlobalAlloc(GMEM_MOVEABLE, wideBytes);
	if (hWide) {
		wchar_t *wbuf = (wchar_t*)GlobalLock(hWide);
		if (wbuf) {
			memcpy(wbuf, (LPCTSTR)source, wideBytes);
			GlobalUnlock(hWide);
			if (!SetClipboardData(CF_UNICODETEXT, hWide)) {
				GlobalFree(hWide);
			}
		} else {
			GlobalFree(hWide);
		}
	}

	std::string ansi = WinMTRLang::WideToAnsi((LPCTSTR)source);
	HGLOBAL clipbuffer = GlobalAlloc(GMEM_MOVEABLE, ansi.size() + 1);
	if (clipbuffer) {
		char *buffer = (char*)GlobalLock(clipbuffer);
		if (buffer) {
			memcpy(buffer, ansi.c_str(), ansi.size() + 1);
			GlobalUnlock(clipbuffer);
			if (!SetClipboardData(CF_TEXT, clipbuffer)) {
				GlobalFree(clipbuffer);
			}
		} else {
			GlobalFree(clipbuffer);
		}
	}
	CloseClipboard();
}

//*****************************************************************************
// WinMTRDialog::OnCTTC
//
// 
//*****************************************************************************
void WinMTRDialog::OnCTTC() 
{	
	CString source;
	BuildTextReport(source);
	CopyStringToClipboard(source);
}


//*****************************************************************************
// WinMTRDialog::OnCHTC
//
// 
//*****************************************************************************
void WinMTRDialog::OnCHTC() 
{
	CString source;
	BuildHtmlReport(source);
	CopyStringToClipboard(source);
}


//*****************************************************************************
// WinMTRDialog::OnEXPT
//
// 
//*****************************************************************************
void WinMTRDialog::OnEXPT() 
{	
	CFileDialog dlg(FALSE,
                   _T("TXT"),
                   NULL,
                   OFN_HIDEREADONLY | OFN_EXPLORER | OFN_OVERWRITEPROMPT,
                   MTR_TR(STR_FILTER_TEXT),
                   this);
	if(dlg.DoModal() == IDOK) {
		CString report;
		BuildTextReport(report);
		std::string utf8Report = WinMTRLang::WideToUtf8((LPCTSTR)report);

		FILE *fp = _wfopen((LPCTSTR)dlg.GetPathName(), L"wb");
		if(fp != NULL) {
			size_t written = fwrite(utf8Report.data(), 1, utf8Report.size(), fp);
			fclose(fp);
			if (written != utf8Report.size()) {
				AfxMessageBox(MTR_TR(STR_ERR_WRITE_EXPORT), MB_ICONERROR);
			}
		} else {
			AfxMessageBox(MTR_TR(STR_ERR_OPEN_EXPORT), MB_ICONERROR);
		}
	}
}


//*****************************************************************************
// WinMTRDialog::OnEXPH
//
// 
//*****************************************************************************
void WinMTRDialog::OnEXPH() 
{
   CFileDialog dlg(FALSE,
                   _T("HTML"),
                   NULL,
                   OFN_HIDEREADONLY | OFN_EXPLORER | OFN_OVERWRITEPROMPT,
                   MTR_TR(STR_FILTER_HTML),
                   this);

	if(dlg.DoModal() == IDOK) {
		CString report;
		BuildHtmlReport(report);
		std::string utf8Report = WinMTRLang::WideToUtf8((LPCTSTR)report);

		FILE *fp = _wfopen((LPCTSTR)dlg.GetPathName(), L"wb");
		if(fp != NULL) {
			size_t written = fwrite(utf8Report.data(), 1, utf8Report.size(), fp);
			fclose(fp);
			if (written != utf8Report.size()) {
				AfxMessageBox(MTR_TR(STR_ERR_WRITE_HTML), MB_ICONERROR);
			}
		} else {
			AfxMessageBox(MTR_TR(STR_ERR_OPEN_HTML), MB_ICONERROR);
		}
	}
}


//*****************************************************************************
// WinMTRDialog::OnCancel
//
// 
//*****************************************************************************
void WinMTRDialog::OnCancel() 
{
}


//*****************************************************************************
// WinMTRDialog::DisplayRedraw
//
// 
//*****************************************************************************
int WinMTRDialog::DisplayRedraw()
{
	s_nethost hosts[MAX_HOPS];
	int nh = wmtrnet->GetSnapshot(hosts, MAX_HOPS);

	int currentCount = m_listMTR.GetItemCount();
	bool structuralChange = (currentCount != nh);

	if (structuralChange) {
		m_listMTR.SetRedraw(FALSE);
	}

	while (currentCount > nh) {
		m_listMTR.DeleteItem(--currentCount);
	}
	if (m_cachedCount > nh) {
		m_cachedCount = nh;
	}

	wchar_t buf[255];
	wchar_t nr_crt[16];
	int maxHostTextWidth = 0;
	int lastActiveHop = 0;
	bool anyNameChanged = false;
	const bool hadCache = m_hasCachedDisplay;
	const int prevCachedCount = m_cachedCount;

	for (int i = 0; i < nh; i++) {
		const s_nethost &cur = hosts[i];
		const int curPct = WinMTRNet::CalcLossPercent(cur.xmit, cur.returned);
		const double curAvg = WinMTRNet::CalcAvgMs(cur.total, cur.returned);

		if (cur.addr != 0 || cur.xmit > 0) {
			lastActiveHop = i + 1;
		}

		bool isNewRow = (i >= currentCount);
		const s_nethost prev = m_cachedHosts[i];
		const bool rowHadCache = hadCache && (i < prevCachedCount);

		// Update host cache before InsertItem/SetItemText so NM_CUSTOMDRAW sees fresh stats
		m_cachedHosts[i] = cur;
		if (i + 1 > m_cachedCount) {
			m_cachedCount = i + 1;
		}

		bool nameChanged = isNewRow || !rowHadCache
			|| (cur.addr != prev.addr) || (cur.lastError != prev.lastError) || (strcmp(cur.name, prev.name) != 0);

		if (isNewRow) {
			anyNameChanged = true;
			FormatHopHostname(cur, buf, _countof(buf));
			m_listMTR.InsertItem(i, buf);
			currentCount++;

			int w = m_listMTR.GetStringWidth(buf);
			if (w > maxHostTextWidth) maxHostTextWidth = w;

			swprintf_s(nr_crt, L"%d", i + 1);
			m_listMTR.SetItemText(i, 1, nr_crt);

			if (cur.xmit == 0) wcscpy_s(buf, L"-");
			else swprintf_s(buf, L"%d", curPct);
			m_listMTR.SetItemText(i, 2, buf);

			swprintf_s(buf, L"%d", cur.xmit);
			m_listMTR.SetItemText(i, 3, buf);

			swprintf_s(buf, L"%d", cur.returned);
			m_listMTR.SetItemText(i, 4, buf);

			if (cur.returned == 0) {
				m_listMTR.SetItemText(i, 5, L"-");
				m_listMTR.SetItemText(i, 6, L"-");
				m_listMTR.SetItemText(i, 7, L"-");
				m_listMTR.SetItemText(i, 8, L"-");
			} else {
				swprintf_s(buf, L"%.1f", cur.best);
				m_listMTR.SetItemText(i, 5, buf);

				swprintf_s(buf, L"%.1f", curAvg);
				m_listMTR.SetItemText(i, 6, buf);

				swprintf_s(buf, L"%.1f", cur.worst);
				m_listMTR.SetItemText(i, 7, buf);

				swprintf_s(buf, L"%.1f", cur.last);
				m_listMTR.SetItemText(i, 8, buf);
			}
		} else {
			if (nameChanged) {
				anyNameChanged = true;
				FormatHopHostname(cur, buf, _countof(buf));
				m_listMTR.SetItemText(i, 0, buf);
				int w = m_listMTR.GetStringWidth(buf);
				if (w > maxHostTextWidth) maxHostTextWidth = w;
			}

			int prevPct = WinMTRNet::CalcLossPercent(prev.xmit, prev.returned);
			double prevAvg = WinMTRNet::CalcAvgMs(prev.total, prev.returned);

			if (!rowHadCache || (cur.xmit == 0) != (prev.xmit == 0) || curPct != prevPct) {
				if (cur.xmit == 0) wcscpy_s(buf, L"-");
				else swprintf_s(buf, L"%d", curPct);
				m_listMTR.SetItemText(i, 2, buf);
			}
			if (!rowHadCache || cur.xmit != prev.xmit) {
				swprintf_s(buf, L"%d", cur.xmit);
				m_listMTR.SetItemText(i, 3, buf);
			}
			if (!rowHadCache || cur.returned != prev.returned) {
				swprintf_s(buf, L"%d", cur.returned);
				m_listMTR.SetItemText(i, 4, buf);
			}
			bool wasEmptyLatency = (prev.returned == 0);
			bool isEmptyLatency = (cur.returned == 0);
			if (!rowHadCache || isEmptyLatency != wasEmptyLatency || (!isEmptyLatency && RoundTenths(cur.best) != RoundTenths(prev.best))) {
				if (isEmptyLatency) wcscpy_s(buf, L"-");
				else swprintf_s(buf, L"%.1f", cur.best);
				m_listMTR.SetItemText(i, 5, buf);
			}
			if (!rowHadCache || isEmptyLatency != wasEmptyLatency || (!isEmptyLatency && RoundTenths(curAvg) != RoundTenths(prevAvg))) {
				if (isEmptyLatency) wcscpy_s(buf, L"-");
				else swprintf_s(buf, L"%.1f", curAvg);
				m_listMTR.SetItemText(i, 6, buf);
			}
			if (!rowHadCache || isEmptyLatency != wasEmptyLatency || (!isEmptyLatency && RoundTenths(cur.worst) != RoundTenths(prev.worst))) {
				if (isEmptyLatency) wcscpy_s(buf, L"-");
				else swprintf_s(buf, L"%.1f", cur.worst);
				m_listMTR.SetItemText(i, 7, buf);
			}
			if (!rowHadCache || isEmptyLatency != wasEmptyLatency || (!isEmptyLatency && RoundTenths(cur.last) != RoundTenths(prev.last))) {
				if (isEmptyLatency) wcscpy_s(buf, L"-");
				else swprintf_s(buf, L"%.1f", cur.last);
				m_listMTR.SetItemText(i, 8, buf);
			}
		}
	}

	m_cachedCount = nh;
	m_hasCachedDisplay = true;

	if (structuralChange) {
		m_listMTR.SetRedraw(TRUE);
		m_listMTR.Invalidate(FALSE);
	}

	if (structuralChange || anyNameChanged) {
		int displayHops = (nh < MAX_HOPS) ? nh : lastActiveHop;
		AdjustWindowToFitHops(displayHops, maxHostTextWidth);
	}

	return 0;
}


//*****************************************************************************
// WinMTRDialog::InitMTRNet
//
// 
//*****************************************************************************
int WinMTRDialog::InitMTRNet()
{
	if (!wmtrnet || !wmtrnet->initialized) {
		AfxMessageBox(MTR_TR(STR_ERR_ICMP_ENGINE), MB_ICONERROR);
		return 0;
	}

	CString sHost;
	m_comboHost.GetWindowText(sHost);
	sHost.Trim();
	hasResolvedTargetAddr = false;
	resolvedTargetAddr = 0;
	m_pendingHost[0] = '\0';

	if (sHost.IsEmpty()) {
		AfxMessageBox(MTR_TR(STR_ERR_NO_HOST));
		return 0;
	}

	std::string utf8Host = WinMTRLang::WideToUtf8((LPCTSTR)sHost);
	if (utf8Host.empty()) {
		AfxMessageBox(MTR_TR(STR_ERR_NO_HOST));
		return 0;
	}

	strncpy(m_pendingHost, utf8Host.c_str(), sizeof(m_pendingHost) - 1);
	m_pendingHost[sizeof(m_pendingHost) - 1] = '\0';
   
	int isIP = 1;
	for (char *t = m_pendingHost; *t; t++) {
		if (!isdigit((unsigned char)*t) && *t != '.') {
			isIP = 0;
			break;
		}
	}

	if (isIP) {
		struct in_addr inAddr;
		memset(&inAddr, 0, sizeof(inAddr));
		if (inet_pton(AF_INET, m_pendingHost, &inAddr) != 1 || inAddr.s_addr == 0) {
			AfxMessageBox(MTR_TR(STR_ERR_INVALID_IP));
			return 0;
		}
		resolvedTargetAddr = (__int32)inAddr.s_addr;
		hasResolvedTargetAddr = true;
		return 1;
	}

	return 1;
}


//*****************************************************************************
// PingThread
//
// 
//*****************************************************************************
unsigned __stdcall PingThread(void *p)
{
	WinMTRDialog *wmtrdlg = (WinMTRDialog *)p;
	WaitForSingleObject(wmtrdlg->traceThreadMutex, INFINITE);

	if (!wmtrdlg->wmtrnet->tracing) {
		ReleaseMutex(wmtrdlg->traceThreadMutex);
		if (wmtrdlg->hTraceDoneEvent) {
			SetEvent(wmtrdlg->hTraceDoneEvent);
		}
		if (::IsWindow(wmtrdlg->m_hWnd)) {
			::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 1, 0);
		}
		return 0;
	}

	int traddr = 0;
	if (wmtrdlg->hasResolvedTargetAddr) {
		traddr = (int)wmtrdlg->resolvedTargetAddr;
	} else {
		char hostCopy[256];
		strncpy(hostCopy, wmtrdlg->m_pendingHost, sizeof(hostCopy) - 1);
		hostCopy[sizeof(hostCopy) - 1] = '\0';

		struct addrinfo hints;
		memset(&hints, 0, sizeof(hints));
		hints.ai_family = AF_INET;
		hints.ai_socktype = SOCK_STREAM;
		struct addrinfo *res = NULL;
		int gaiErr = getaddrinfo(hostCopy, NULL, &hints, &res);

		if (!wmtrdlg->wmtrnet->tracing) {
			if (res) freeaddrinfo(res);
			ReleaseMutex(wmtrdlg->traceThreadMutex);
			if (wmtrdlg->hTraceDoneEvent) {
				SetEvent(wmtrdlg->hTraceDoneEvent);
			}
			if (::IsWindow(wmtrdlg->m_hWnd)) {
				::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 1, 0);
			}
			return 0;
		}

		if (gaiErr != 0 || res == NULL || res->ai_addr == NULL) {
			if (res) freeaddrinfo(res);
			ReleaseMutex(wmtrdlg->traceThreadMutex);
			if (wmtrdlg->hTraceDoneEvent) {
				SetEvent(wmtrdlg->hTraceDoneEvent);
			}
			if (::IsWindow(wmtrdlg->m_hWnd)) {
				::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 2, 0);
			}
			return 0;
		}

		struct sockaddr_in *sin = (struct sockaddr_in *)res->ai_addr;
		traddr = (int)sin->sin_addr.s_addr;
		freeaddrinfo(res);

		if (traddr == 0) {
			ReleaseMutex(wmtrdlg->traceThreadMutex);
			if (wmtrdlg->hTraceDoneEvent) {
				SetEvent(wmtrdlg->hTraceDoneEvent);
			}
			if (::IsWindow(wmtrdlg->m_hWnd)) {
				::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 2, 0);
			}
			return 0;
		}

		wmtrdlg->resolvedTargetAddr = (__int32)traddr;
		wmtrdlg->hasResolvedTargetAddr = true;
		if (::IsWindow(wmtrdlg->m_hWnd)) {
			::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 3, 0);
		}
	}
	
	wmtrdlg->wmtrnet->DoTrace(traddr);

	ReleaseMutex(wmtrdlg->traceThreadMutex);
	if (wmtrdlg->hTraceDoneEvent) {
		SetEvent(wmtrdlg->hTraceDoneEvent);
	}
	if (::IsWindow(wmtrdlg->m_hWnd)) {
		::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 1, 0);
	}
	return 0;
}



void WinMTRDialog::OnCbnSelchangeComboHost()
{
}

void WinMTRDialog::ClearHistory()
{
	HKEY hKey = NULL;
	DWORD tmp_dword;
	LONG r;
	wchar_t key_name[20];

	r = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\WinMTR\\LRU", 0, KEY_ALL_ACCESS, &hKey);
	if (r == ERROR_SUCCESS) {
		int maxDelete = (nrLRU > maxLRU) ? nrLRU : maxLRU;
		for(int i = 0; i <= maxDelete; i++) {
			swprintf_s(key_name, L"Host%d", i);
			RegDeleteValueW(hKey, key_name);
		}
		nrLRU = 0;
		tmp_dword = nrLRU;
		RegSetValueExW(hKey, L"NrLRU", 0, REG_DWORD, (const BYTE *)&tmp_dword, sizeof(DWORD));
		RegCloseKey(hKey);
	}

	m_comboHost.Clear();
	m_comboHost.ResetContent();
	m_comboHost.AddString(MTR_TR(STR_MAIN_CLEAR_HISTORY));
	m_comboHost.SetCurSel(-1);
	m_comboHost.SetWindowText(_T(""));
	m_comboHost.UpdateDroppedWidth();
}

bool WinMTRDialog::IsClearHistorySelected(bool requireText)
{
	int count = m_comboHost.GetCount();
	int curSel = m_comboHost.GetCurSel();
	if (count <= 0 || curSel == CB_ERR || curSel != count - 1) {
		return false;
	}
	if (requireText) {
		CString text;
		m_comboHost.GetWindowText(text);
		text.Trim();
		if (text.Compare(MTR_TR(STR_MAIN_CLEAR_HISTORY)) != 0) {
			return false;
		}
	}
	return true;
}

void WinMTRDialog::OnCbnSelendokComboHost()
{
	// The user explicitly picked an entry (click / Enter). Defer the actual
	// clearing until the combo box has finished closing its drop-down list.
	if (IsClearHistorySelected(false)) {
		PostMessage(WM_WINMTR_CLEAR_HISTORY, 0, 0);
	}
}

LRESULT WinMTRDialog::OnClearHistoryRequest(WPARAM wParam, LPARAM lParam)
{
	(void)wParam;
	(void)lParam;
	if (state == IDLE && !m_comboHost.GetDroppedState() && IsClearHistorySelected(false)) {
		ClearHistory();
	}
	return 0;
}

void WinMTRDialog::Transit(STATES new_state)
{
	switch(new_state) {
		case IDLE:
			switch (state) {
				case STOPPING:
					transition = STOPPING_TO_IDLE;
				break;
				case TRACING:
					transition = TRACING_TO_IDLE;
				break;
				case IDLE:
					transition = IDLE_TO_IDLE;
				break;
				default:
					TRACE_MSG("Received state IDLE after " << state);
					return;
			}
			state = IDLE;
		break;
		case TRACING:
			switch (state) {
				case IDLE:
					transition = IDLE_TO_TRACING;
				break;
				case TRACING:
					transition = TRACING_TO_TRACING;
				break;
				default:
					TRACE_MSG("Received state TRACING after " << state);
					return;
			}
			state = TRACING;
		break;
		case STOPPING:
			switch (state) {
				case STOPPING:
					transition = STOPPING_TO_STOPPING;
				break;
				case TRACING:
					transition = TRACING_TO_STOPPING;
				break;
				default:
					TRACE_MSG("Received state STOPPING after " << state);
					return;
			}
			state = STOPPING;
		break;
		case EXIT:
			switch (state) {
				case IDLE:
					transition = IDLE_TO_EXIT;
				break;
				case STOPPING:
					transition = STOPPING_TO_EXIT;
				break;
				case TRACING:
					transition = TRACING_TO_EXIT;
				break;
				case EXIT:
				break;
				default:
					TRACE_MSG("Received state EXIT after " << state);
					return;
			}
			state = EXIT;
		break;
		default:
			TRACE_MSG("Received state " << state);
	}

	// modify controls according to new state
	switch(transition) {
		case IDLE_TO_TRACING:
		{
			m_buttonStart.EnableWindow(FALSE);
			m_buttonStart.SetWindowText(MTR_TR(STR_MAIN_STOP));
			m_buttonStart.SetDangerStyle(true);
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
			statusBar.SetStatusState(WinMTRStatusBar::STATUS_TRACING);
			std::wstring wideHost = WinMTRLang::Utf8ToWide(m_pendingHost);
			if (hasResolvedTargetAddr) {
				statusBar.SetPaneText(0, MTR_TR(STR_STATUS_TRACING));
				AddHostToLRU(CString(wideHost.c_str()));
			} else {
				wchar_t buf[320];
				swprintf_s(buf, MTR_TR(STR_STATUS_RESOLVING_FMT), wideHost.c_str());
				statusBar.SetPaneText(0, buf);
			}
			wmtrnet->PrepareTrace();
			if (hTraceDoneEvent) {
				ResetEvent(hTraceDoneEvent);
			}
			HANDLE hPingThread = (HANDLE)_beginthreadex(NULL, 0, PingThread, this, 0, NULL);
			if (hPingThread != NULL) {
				CloseHandle(hPingThread);
				m_buttonStart.EnableWindow(TRUE);
			} else {
				wmtrnet->StopTrace();
				if (hTraceDoneEvent) {
					SetEvent(hTraceDoneEvent);
				}
				Transit(IDLE);
			}
		}
		break;
		case IDLE_TO_IDLE:
			// nothing to be done
		break;
		case TRACING_TO_IDLE:
		case STOPPING_TO_IDLE:
			DisplayRedraw();
			m_buttonStart.EnableWindow(TRUE);
			m_buttonStart.SetDangerStyle(false);
			statusBar.SetStatusState(WinMTRStatusBar::STATUS_IDLE);
			statusBar.SetPaneText(0, MTR_TR(STR_STATUS_READY));
			m_buttonStart.SetWindowText(MTR_TR(STR_MAIN_START));
			m_comboHost.EnableWindow(TRUE);
			m_buttonOptions.EnableWindow(TRUE);
			m_comboHost.SetFocus();
		break;
		case STOPPING_TO_STOPPING:
			DisplayRedraw();
		break;
		case TRACING_TO_TRACING:
			DisplayRedraw();
		break;
		case TRACING_TO_STOPPING:
			m_buttonStart.EnableWindow(FALSE);
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
			wmtrnet->StopTrace();
			statusBar.SetStatusState(WinMTRStatusBar::STATUS_STOPPING);
			statusBar.SetPaneText(0, MTR_TR(STR_STATUS_STOPPING));
			DisplayRedraw();
		break;
		case IDLE_TO_EXIT:
			m_buttonStart.EnableWindow(FALSE);
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
			if (!hTraceDoneEvent || WaitForSingleObject(hTraceDoneEvent, 0) == WAIT_OBJECT_0) {
				KillTimer(1);
				OnOK();
			}
		break;
		case TRACING_TO_EXIT:
			m_buttonStart.EnableWindow(FALSE);
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
			wmtrnet->StopTrace();
			statusBar.SetStatusState(WinMTRStatusBar::STATUS_STOPPING);
			statusBar.SetPaneText(0, MTR_TR(STR_STATUS_STOPPING));
		break;
		case STOPPING_TO_EXIT:
			m_buttonStart.EnableWindow(FALSE);
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
		break;
		default:
			TRACE_MSG("Unknown transition " << transition);
	}
}

LRESULT WinMTRDialog::OnWinMtrUpdate(WPARAM wParam, LPARAM lParam)
{
	(void)lParam;
	if (wParam == 1) {
		if (!hTraceDoneEvent || WaitForSingleObject(hTraceDoneEvent, 0) == WAIT_OBJECT_0) {
			if (state == EXIT) {
				KillTimer(1);
				OnOK();
			} else {
				DisplayRedraw();
				Transit(IDLE);
			}
		}
	} else if (wParam == 2) {
		if (!hTraceDoneEvent || WaitForSingleObject(hTraceDoneEvent, 0) == WAIT_OBJECT_0) {
			if (state == EXIT) {
				KillTimer(1);
				OnOK();
			} else {
				Transit(IDLE);
				AfxMessageBox(MTR_TR(STR_ERR_RESOLVE_HOST));
				m_comboHost.SetFocus();
			}
		}
	} else if (wParam == 3) {
		if (state == TRACING) {
			statusBar.SetPaneText(0, MTR_TR(STR_STATUS_TRACING));
			std::wstring wideHost = WinMTRLang::Utf8ToWide(m_pendingHost);
			AddHostToLRU(CString(wideHost.c_str()));
		}
	} else {
		if (wmtrnet) {
			wmtrnet->ClearPendingUIUpdate();
		}
		if (state == TRACING || state == STOPPING) {
			DisplayRedraw();
		}
	}
	return 0;
}

void WinMTRDialog::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent != 1) {
		CDialog::OnTimer(nIDEvent);
		return;
	}

	m_timerTickCount += 1;

	bool traceFinished = (!hTraceDoneEvent || WaitForSingleObject(hTraceDoneEvent, 0) == WAIT_OBJECT_0);

	if (state == EXIT && traceFinished) {
		KillTimer(1);
		OnOK();
		return;
	}

	if (traceFinished) {
		if (state != IDLE) {
			Transit(IDLE);
		}
	} else if (m_timerTickCount % 4 == 0) {
		if (state == TRACING) Transit(TRACING);
		else if (state == STOPPING) Transit(STOPPING);
	}

	CDialog::OnTimer(nIDEvent);
}


void WinMTRDialog::OnClose()
{
	Transit(EXIT);
}


void WinMTRDialog::OnBnClickedCancel()
{
	Transit(EXIT);
}
