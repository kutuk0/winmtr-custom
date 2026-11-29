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
		OutputDebugString(dbg_msg.str().c_str());			\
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

void AppendHtmlEscaped(std::string &dest, const char *src)
{
	if (!src) return;
	for (const char *p = src; *p; ++p) {
		switch (*p) {
			case '&':  dest += "&amp;"; break;
			case '<':  dest += "&lt;"; break;
			case '>':  dest += "&gt;"; break;
			case '"':  dest += "&quot;"; break;
			default:   dest += *p; break;
		}
	}
}

void AppendRightAligned(std::string &dest, const char *text, int width)
{
	int dispLen = WinMTRLang::DisplayLength(text);
	for (int i = dispLen; i < width; i++) {
		dest += ' ';
	}
	if (text) {
		dest += text;
	}
}

void AppendCentered(std::string &dest, const char *text, int width)
{
	int dispLen = WinMTRLang::DisplayLength(text);
	int padTotal = (width > dispLen) ? (width - dispLen) : 0;
	int padLeft = padTotal / 2;
	int padRight = padTotal - padLeft;
	for (int i = 0; i < padLeft; i++) dest += ' ';
	if (text) dest += text;
	for (int i = 0; i < padRight; i++) dest += ' ';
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
	msz_defaulthostname[0] = '\0';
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
	DDX_Control(pDX, IDC_COMBO_HOST, m_comboHost);
	DDX_Control(pDX, IDC_LIST_MTR, m_listMTR);
	DDX_Control(pDX, IDC_STATICS, m_staticS);
	DDX_Control(pDX, IDC_STATICJ, m_staticJ);
	DDX_Control(pDX, ID_EXPH, m_buttonExpH);
	DDX_Control(pDX, ID_EXPT, m_buttonExpT);
}


//*****************************************************************************
// WinMTRDialog::OnInitDialog
//
// 
//*****************************************************************************
BOOL WinMTRDialog::OnInitDialog()
{
	CDialog::OnInitDialog();

	#ifndef  _WIN64
	char caption[] = {"WinMTR v1.1.0 (32-bit) by kutuk0"};
	#else
	char caption[] = {"WinMTR v1.1.0 (64-bit) by kutuk0"};
	#endif

	SetTimer(1, WINMTR_DIALOG_TIMER, NULL);
	SetWindowText(caption);

	SetIcon(m_hIcon, TRUE);			
	SetIcon(m_hIcon, FALSE);
	
	if(!statusBar.Create( this ))
		AfxMessageBox(MTR_TR(STR_ERR_STATUSBAR_CREATE));
	statusBar.GetStatusBarCtrl().SetMinHeight(23);
		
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
			
		statusBar.SetPaneWidth(statusBar.CommandToIndex(1234), 100);
		statusBar.AddPaneControl(&m_linkStatus, 1234, FALSE);
	}

#ifndef LVS_EX_DOUBLEBUFFER
#define LVS_EX_DOUBLEBUFFER 0x00010000
#endif

	m_listMTR.SetExtendedStyle(m_listMTR.GetExtendedStyle() | LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);

	for(int i = 0; i< MTR_NR_COLS; i++)
		m_listMTR.InsertColumn(i, WinMTRLang::Instance().GetColumnName(i), LVCFMT_LEFT, MTR_COL_LENGTH[i] , -1);

	CHeaderCtrl *pHdr = m_listMTR.GetHeaderCtrl();
	if (pHdr && ::IsWindow(pHdr->GetSafeHwnd())) {
		m_listHeader.SubclassWindow(pHdr->GetSafeHwnd());
	}
   
	m_comboHost.SetFocus();

	// We need to resize the dialog to make room for control bars.
	// First, figure out how big the control bars are.
	CRect rcClientStart;
	CRect rcClientNow;
	GetClientRect(rcClientStart);
	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST,
				   0, reposQuery, rcClientNow);

	// Now move all the controls so they are in the same relative
	// position within the remaining client area as they would be
	// with no control bars.
	CPoint ptOffset(rcClientNow.left - rcClientStart.left,
					rcClientNow.top - rcClientStart.top);

	CRect  rcChild;
	CWnd* pwndChild = GetWindow(GW_CHILD);
	while (pwndChild)
	{
		pwndChild->GetWindowRect(rcChild);
		ScreenToClient(rcChild);
		rcChild.OffsetRect(ptOffset);
		pwndChild->MoveWindow(rcChild, FALSE);
		pwndChild = pwndChild->GetNextWindow();
	}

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

	CRect rcWindow;
	GetWindowRect(rcWindow);
	int baseHeight = rcWindow.Height() + (rcClientStart.Height() - rcClientNow.Height());
	int targetWidth = 820;
	int targetHeight = (baseHeight > 380) ? baseHeight : 380;

	int maxWorkW = rcWork.Width() - 40;
	int maxWorkH = rcWork.Height() - 60;
	if (maxWorkW > 640 && targetWidth > maxWorkW) targetWidth = maxWorkW;
	if (maxWorkH > 300 && targetHeight > maxWorkH) targetHeight = maxWorkH;

	int posX = rcWork.left + (rcWork.Width() - targetWidth) / 2;
	int posY = rcWork.top + (rcWork.Height() - targetHeight) / 2;

	m_autoResizing = true;
	SetWindowPos(NULL, posX, posY, targetWidth, targetHeight, SWP_NOZORDER | SWP_NOACTIVATE);
	m_autoResizing = false;

	// And position the control bars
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
	m_buttonExpT.SetDarkMode(dark);
	m_buttonExpH.SetDarkMode(dark);
	m_staticS.SetDarkMode(dark);
	m_staticJ.SetDarkMode(dark);
	m_comboHost.SetDarkMode(dark);
	m_listMTR.SetDarkMode(dark);
	m_listHeader.SetDarkMode(dark);

	theme.StyleLinkControl(m_linkStatus, theme.StatusBgColor());
	statusBar.Invalidate(TRUE);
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
			lvc.pszText = const_cast<LPSTR>(L.GetColumnName(i));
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
	}

	if (::IsWindow(statusBar.m_hWnd)) {
		if (state == TRACING) {
			statusBar.SetPaneText(0, L.Get(STR_STATUS_TRACING));
		} else if (state == STOPPING || state == EXIT) {
			statusBar.SetPaneText(0, L.Get(STR_STATUS_STOPPING));
		} else {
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

	r = RegCreateKeyEx(	HKEY_CURRENT_USER, 
					"Software\\WinMTR", 
					0, 
					NULL,
					REG_OPTION_NON_VOLATILE,
					KEY_ALL_ACCESS,
					NULL,
					&hKey,
					&res);
	if( r != ERROR_SUCCESS) 
		return FALSE;

	RegSetValueEx(hKey,"Version", 0, REG_SZ, (const unsigned char *)WINMTR_VERSION, sizeof(WINMTR_VERSION));
	RegSetValueEx(hKey,"License", 0, REG_SZ, (const unsigned char *)WINMTR_LICENSE, sizeof(WINMTR_LICENSE));
	RegSetValueEx(hKey,"HomePage", 0, REG_SZ, (const unsigned char *)WINMTR_HOMEPAGE, sizeof(WINMTR_HOMEPAGE));

	r = RegCreateKeyEx(	hKey, 
					"Config", 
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
	if(RegQueryValueEx(hKey_v, "PingSize", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = pingsize;
		RegSetValueEx(hKey_v,"PingSize", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasPingsizeFromCmdLine) {
			pingsize = (int)tmp_dword;
			if (pingsize < 1) pingsize = DEFAULT_PING_SIZE;
			else if (pingsize > 8192) pingsize = 8192;
		}
	}
	
	value_size = sizeof(tmp_dword);
	if(RegQueryValueEx(hKey_v, "MaxLRU", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = maxLRU;
		RegSetValueEx(hKey_v,"MaxLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasMaxLRUFromCmdLine) {
			maxLRU = (int)tmp_dword;
			if (maxLRU < 0) maxLRU = 0;
			else if (maxLRU > 256) maxLRU = 256;
		}
	}
	
	value_size = sizeof(tmp_dword);
	if(RegQueryValueEx(hKey_v, "UseDNS", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = useDNS ? 1 : 0;
		RegSetValueEx(hKey_v,"UseDNS", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasUseDNSFromCmdLine) useDNS = (tmp_dword != 0) ? TRUE : FALSE;
	}

	value_size = sizeof(tmp_dword);
	if(RegQueryValueEx(hKey_v, "Interval", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = (DWORD)(interval * 1000);
		RegSetValueEx(hKey_v,"Interval", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasIntervalFromCmdLine) {
			interval = (double)tmp_dword / 1000.0;
			if (interval <= 0.0) interval = DEFAULT_INTERVAL;
			else if (interval < 0.01) interval = 0.01;
			else if (interval > 3600.0) interval = 3600.0;
		}
	}

	value_size = sizeof(tmp_dword);
	if(RegQueryValueEx(hKey_v, "DarkMode", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = darkMode ? 1 : 0;
		RegSetValueEx(hKey_v,"DarkMode", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasDarkModeFromCmdLine) darkMode = (tmp_dword != 0) ? TRUE : FALSE;
	}

	{
		char langBuf[32];
		DWORD langSize = sizeof(langBuf) - 1;
		DWORD langType = 0;
		if (RegQueryValueEx(hKey_v, "Language", 0, &langType, (LPBYTE)langBuf, &langSize) != ERROR_SUCCESS ||
			(langType != REG_SZ && langType != REG_EXPAND_SZ) || langSize == 0) {
			const char* code = WinMTRLang::LanguageToCode(language);
			RegSetValueEx(hKey_v, "Language", 0, REG_SZ, (const unsigned char *)code, (DWORD)(strlen(code) + 1));
		} else {
			langBuf[langSize] = '\0';
			WinMTRLanguage regLang = WINMTR_LANG_EN;
			if (!hasLanguageFromCmdLine && WinMTRLang::ParseLanguageCode(langBuf, regLang)) {
				language = regLang;
				WinMTRLang::Instance().SetLanguage(language);
			}
		}
	}

	RegCloseKey(hKey_v);
	hKey_v = NULL;

	r = RegCreateKeyEx(	hKey, 
					"LRU", 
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
	if(RegQueryValueEx(hKey_v, "NrLRU", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = nrLRU;
		RegSetValueEx(hKey_v,"NrLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		char key_name[20];
		unsigned char str_host[255];
		nrLRU = (int)tmp_dword;
		if (nrLRU < 0) nrLRU = 0;
		if (nrLRU > maxLRU) nrLRU = maxLRU;
		for(int i=0;i<maxLRU;i++) {
			sprintf(key_name,"Host%d", i+1);
			value_size = sizeof(str_host) - 1;
			if(RegQueryValueEx(hKey_v, key_name, 0, NULL, str_host, &value_size) == ERROR_SUCCESS) {
				str_host[value_size] = '\0';
				if (str_host[0] != '\0') {
					m_comboHost.AddString((LPCSTR)str_host);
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

	int iWidth = (pRect->right)-(pRect->left);
	int iHeight = (pRect->bottom)-(pRect->top);

	if (iWidth < 640)
		pRect->right = pRect->left + 640;
	if (iHeight < 280)
		pRect->bottom = pRect->top + 280;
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

	int hostWidth = rcListClient.Width() - numericTotal - 2;
	int minHostWidth = (m_lastAutoHostColWidth > 220) ? m_lastAutoHostColWidth : 220;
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

	int desiredHostCol = maxHostTextWidth + 24;
	if (desiredHostCol < MTR_COL_LENGTH[0]) {
		desiredHostCol = MTR_COL_LENGTH[0];
	}
	if (desiredHostCol > 520) {
		desiredHostCol = 520;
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

	// Calculate vertical size needed to show all hops cleanly
	int headerHeight = 24;
	CHeaderCtrl *pHdr = m_listMTR.GetHeaderCtrl();
	if (pHdr && ::IsWindow(pHdr->GetSafeHwnd())) {
		CRect rcHdr;
		pHdr->GetWindowRect(&rcHdr);
		if (rcHdr.Height() > 0) headerHeight = rcHdr.Height();
	}

	int rowHeight = 18;
	if (m_listMTR.GetItemCount() > 0) {
		CRect rcItem;
		if (m_listMTR.GetItemRect(0, &rcItem, LVIR_BOUNDS) && rcItem.Height() > 0) {
			rowHeight = rcItem.Height();
		}
	}

	int effectiveRows = (displayHopCount > 0) ? displayHopCount : 6;
	int neededListClientH = headerHeight + effectiveRows * rowHeight + 8;
	int listNonClientH = rcListWin.Height() - rcListClient.Height();
	if (listNonClientH < 2) listNonClientH = 2;
	int chromeH = rcWin.Height() - rcListWin.Height();
	int targetWinH = chromeH + neededListClientH + listNonClientH;

	int minWinH = 340;
	int maxWinH = rcWork.Height() - 40;
	if (maxWinH < minWinH) maxWinH = minWinH;
	if (targetWinH < minWinH) targetWinH = minWinH;
	if (targetWinH > maxWinH) targetWinH = maxWinH;

	// Calculate horizontal size needed to fit full Hostname + all numeric columns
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
	int maxWinW = rcWork.Width() - 40;
	if (maxWinW > 640 && targetWinW > maxWinW) {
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


//*****************************************************************************
// WinMTRDialog::OnSize
//
// 
//*****************************************************************************
void WinMTRDialog::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	if (nType == SIZE_MINIMIZED) {
		return;
	}

	CRect r;
	GetClientRect(&r);
	if (r.Width() <= 0 || r.Height() <= 0) {
		return;
	}

	CRect rcAvail;
	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST,
				   0, reposQuery, rcAvail);

	CRect lb;
	HDWP hdwp = ::BeginDeferWindowPos(7);
	
	if (::IsWindow(m_staticS.m_hWnd)) {
		m_staticS.GetWindowRect(&lb);
		ScreenToClient(&lb);
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_staticS.m_hWnd, NULL, lb.TopLeft().x, lb.TopLeft().y, r.Width()-lb.TopLeft().x-10, lb.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}

	if (::IsWindow(m_staticJ.m_hWnd)) {
		m_staticJ.GetWindowRect(&lb);
		ScreenToClient(&lb);
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_staticJ.m_hWnd, NULL, lb.TopLeft().x, lb.TopLeft().y, r.Width() - 21, lb.Height(), SWP_NOMOVE | SWP_NOZORDER);
	}

	int exitBtnW = 74;
	if (::IsWindow(m_buttonExit.m_hWnd)) {
		m_buttonExit.GetWindowRect(&lb);
		ScreenToClient(&lb);
		exitBtnW = lb.Width();
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_buttonExit.m_hWnd, NULL, r.Width() - lb.Width()-21, lb.TopLeft().y, lb.Width(), lb.Height(), SWP_NOSIZE | SWP_NOZORDER);
	}

	if (::IsWindow(m_buttonOptions.m_hWnd)) {
		m_buttonOptions.GetWindowRect(&lb);
		ScreenToClient(&lb);
		int optX = r.Width() - 21 - exitBtnW - 8 - lb.Width();
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_buttonOptions.m_hWnd, NULL, optX, lb.TopLeft().y, lb.Width(), lb.Height(), SWP_NOSIZE | SWP_NOZORDER);
	}
	
	int expHBtnW = 74;
	if (::IsWindow(m_buttonExpH.m_hWnd)) {
		m_buttonExpH.GetWindowRect(&lb);
		ScreenToClient(&lb);
		expHBtnW = lb.Width();
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_buttonExpH.m_hWnd, NULL, r.Width() - lb.Width()-21, lb.TopLeft().y, lb.Width(), lb.Height(), SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_buttonExpT.m_hWnd)) {
		m_buttonExpT.GetWindowRect(&lb);
		ScreenToClient(&lb);
		int expTX = r.Width() - 21 - expHBtnW - 8 - lb.Width();
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_buttonExpT.m_hWnd, NULL, expTX, lb.TopLeft().y, lb.Width(), lb.Height(), SWP_NOSIZE | SWP_NOZORDER);
	}

	if (::IsWindow(m_listMTR.m_hWnd)) {
		m_listMTR.GetWindowRect(&lb);
		ScreenToClient(&lb);
		int listHeight = (rcAvail.Height() > 0) ? (rcAvail.bottom - lb.top - 7) : (r.Height() - lb.top - 25);
		if (listHeight < 40) listHeight = 40;
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_listMTR.m_hWnd, NULL, lb.TopLeft().x, lb.TopLeft().y, r.Width() - 21, listHeight, SWP_NOMOVE | SWP_NOZORDER);
	}

	if (hdwp) {
		::EndDeferWindowPos(hdwp);
	}

	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0);
	UpdateListColumnsWidth();
	Invalidate(TRUE);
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
			bool selected = (m_listMTR.GetItemState(row, LVIS_SELECTED) & LVIS_SELECTED) != 0;
			if (selected) {
				lplvcd->clrTextBk = theme.ListSelBgColor();
				lplvcd->clrText   = theme.IsDarkMode() ? RGB(255, 255, 255) : GetSysColor(COLOR_HIGHLIGHTTEXT);
			} else {
				lplvcd->clrTextBk = ((row % 2) == 1) ? theme.ListAltBgColor() : theme.ListBgColor();
				lplvcd->clrText   = theme.TextColor();
			}
			*pResult = CDRF_NOTIFYSUBITEMDRAW | CDRF_NEWFONT;
			return;
		}

		case CDDS_ITEMPREPAINT | CDDS_SUBITEM:
		{
			int row = (int)lplvcd->nmcd.dwItemSpec;
			int col = lplvcd->iSubItem;
			bool selected = (m_listMTR.GetItemState(row, LVIS_SELECTED) & LVIS_SELECTED) != 0;

			if (selected) {
				lplvcd->clrTextBk = theme.ListSelBgColor();
				lplvcd->clrText   = theme.IsDarkMode() ? RGB(255, 255, 255) : GetSysColor(COLOR_HIGHLIGHTTEXT);
			} else {
				lplvcd->clrTextBk = ((row % 2) == 1) ? theme.ListAltBgColor() : theme.ListBgColor();
				lplvcd->clrText   = theme.TextColor();

				// Subtle packet-loss highlighting in the Loss % column
				if (col == 2 && row >= 0 && row < m_cachedCount) {
					const s_nethost &h = m_cachedHosts[row];
					if (h.xmit > 0) {
						int pct = WinMTRNet::CalcLossPercent(h.xmit, h.returned);
						if (pct >= 100) {
							lplvcd->clrText = theme.IsDarkMode() ? RGB(240, 105, 105) : RGB(190, 30, 30);
						} else if (pct > 0) {
							lplvcd->clrText = theme.IsDarkMode() ? RGB(245, 185, 66) : RGB(175, 105, 0);
						}
					}
				}
			}
			*pResult = CDRF_NEWFONT;
			return;
		}
	}

	*pResult = CDRF_DODEFAULT;
}


//*****************************************************************************
// WinMTRDialog::OnDblclkList
//
//*****************************************************************************
void WinMTRDialog::OnDblclkList(NMHDR* pNMHDR, LRESULT* pResult)
{
	(void)pNMHDR;
	*pResult = 0;

	if ((state == TRACING || state == IDLE) && m_listMTR.GetItemCount() > 0) {
		
		POSITION pos = m_listMTR.GetFirstSelectedItemPosition();
		if(pos!=NULL) {
			int nItem = m_listMTR.GetNextSelectedItem(pos);
			if (nItem < 0 || nItem >= MAX_HOPS) return;

			WinMTRProperties wmtrprop;

			s_nethost h;
			wmtrnet->GetHostSnapshot(nItem, h);

			if(h.addr == 0) {
				strcpy(wmtrprop.host,"");
				strcpy(wmtrprop.ip,"");
				if (h.name[0] != '\0') {
					strncpy(wmtrprop.comment, h.name, sizeof(wmtrprop.comment) - 1);
					wmtrprop.comment[sizeof(wmtrprop.comment) - 1] = '\0';
				} else {
					strncpy(wmtrprop.comment, MTR_TR(STR_HOST_NO_RESPONSE_DOT), sizeof(wmtrprop.comment) - 1);
					wmtrprop.comment[sizeof(wmtrprop.comment) - 1] = '\0';
				}

				wmtrprop.pck_sent = h.xmit;
				wmtrprop.pck_recv = h.returned;
				wmtrprop.pck_loss = WinMTRNet::CalcLossPercent(h.xmit, h.returned);

				wmtrprop.ping_avrg = wmtrprop.ping_last = 0.0f;
				wmtrprop.ping_best = wmtrprop.ping_worst = 0.0f;
			} else {
				if (h.name[0] != '\0') {
					strncpy(wmtrprop.host, h.name, sizeof(wmtrprop.host) - 1);
					wmtrprop.host[sizeof(wmtrprop.host) - 1] = '\0';
				} else {
					WinMTRNet::FormatIPv4(h.addr, wmtrprop.host, sizeof(wmtrprop.host));
				}
				WinMTRNet::FormatIPv4(h.addr, wmtrprop.ip, sizeof(wmtrprop.ip));
				strncpy(wmtrprop.comment, MTR_TR(STR_HOST_ALIVE), sizeof(wmtrprop.comment) - 1);
				wmtrprop.comment[sizeof(wmtrprop.comment) - 1] = '\0';

				wmtrprop.ping_avrg = (h.returned == 0) ? 0.0f : (float)((double)h.total / (double)h.returned);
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
}


//*****************************************************************************
// WinMTRDialog::SetHostName
//
//*****************************************************************************
void WinMTRDialog::SetHostName(const char *host)
{
	m_autostart = 1;
	strncpy(msz_defaulthostname, host, sizeof(msz_defaulthostname) - 1);
	msz_defaulthostname[sizeof(msz_defaulthostname) - 1] = '\0';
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

			if(maxLRU > 0 && m_comboHost.FindStringExact(-1, sHost) == CB_ERR) {
				int insertPos = m_comboHost.GetCount() - 1;
				if (insertPos < 0) insertPos = 0;
				m_comboHost.InsertString(insertPos, sHost);
				m_comboHost.UpdateDroppedWidth();

				HKEY hKey = NULL;
				DWORD tmp_dword;
				LONG r;
				char key_name[20];

				r = RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\WinMTR\\LRU", 0, KEY_ALL_ACCESS, &hKey);
				if (r == ERROR_SUCCESS) {
					if(nrLRU >= maxLRU)
						nrLRU = 0;
					
					nrLRU++;
					sprintf(key_name, "Host%d", nrLRU);
					RegSetValueEx(hKey,key_name, 0, REG_SZ, (const unsigned char *)(LPCTSTR)sHost, strlen((LPCTSTR)sHost)+1);
					tmp_dword = nrLRU;
					RegSetValueEx(hKey,"NrLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
					RegCloseKey(hKey);
				}
			}
			Transit(TRACING);
		}
	} else {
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
		char key_name[20];

		r = RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\WinMTR\\Config", 0, KEY_ALL_ACCESS, &hKey);
		if (r == ERROR_SUCCESS) {
			tmp_dword = pingsize;
			RegSetValueEx(hKey,"PingSize", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
			tmp_dword = maxLRU;
			RegSetValueEx(hKey,"MaxLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
			tmp_dword = useDNS ? 1 : 0;
			RegSetValueEx(hKey,"UseDNS", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
			tmp_dword = (DWORD)(interval * 1000);
			RegSetValueEx(hKey,"Interval", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
			tmp_dword = newDarkMode ? 1 : 0;
			RegSetValueEx(hKey,"DarkMode", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
			const char* langCode = WinMTRLang::LanguageToCode(newLanguage);
			RegSetValueEx(hKey,"Language", 0, REG_SZ, (const unsigned char *)langCode, (DWORD)(strlen(langCode) + 1));
			RegCloseKey(hKey);
		}
		if(maxLRU < nrLRU) {
			r = RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\WinMTR\\LRU", 0, KEY_ALL_ACCESS, &hKey);
			if (r == ERROR_SUCCESS) {
				for(int i = maxLRU + 1; i<=nrLRU; i++) {
						sprintf(key_name, "Host%d", i);
						RegDeleteValue(hKey,key_name);
				}
				nrLRU = maxLRU;
				tmp_dword = nrLRU;
				RegSetValueEx(hKey,"NrLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
				RegCloseKey(hKey);
			}
		}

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

	std::string report;
	report.reserve(512 + (size_t)nh * 128);

	report += "|------------------------------------------------------------------------------------------|\r\n";
	report += "|";
	AppendCentered(report, MTR_TR(STR_REPORT_TITLE), 90);
	report += "|\r\n";
	report += "|";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_HOST), 40);
	report += " -   %  | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_SENT), 4);
	report += " | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_RECV), 4);
	report += " | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_BEST), 4);
	report += " | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_AVRG), 4);
	report += " | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_WRST), 4);
	report += " | ";
	AppendCentered(report, MTR_TR(STR_REPORT_COL_LAST), 4);
	report += " |\r\n";
	report += "|------------------------------------------------|------|------|------|------|------|------|\r\n";

	char buf[255], line[256];
	for (int i = 0; i < nh; i++) {
		if (hosts[i].name[0] != '\0') {
			strncpy(buf, hosts[i].name, sizeof(buf) - 1);
			buf[sizeof(buf) - 1] = '\0';
		} else {
			WinMTRNet::FormatIPv4(hosts[i].addr, buf, sizeof(buf));
			if (buf[0] == '\0') {
				strncpy(buf, MTR_TR(STR_HOST_NO_RESPONSE), sizeof(buf) - 1);
				buf[sizeof(buf) - 1] = '\0';
			}
		}
		int pct = WinMTRNet::CalcLossPercent(hosts[i].xmit, hosts[i].returned);
		int avg = WinMTRNet::CalcAvgMs(hosts[i].total, hosts[i].returned);
		report += "|";
		AppendRightAligned(report, buf, 40);
		_snprintf(line, sizeof(line), " - %4d | %4d | %4d | %4d | %4d | %4d | %4d |\r\n",
			pct, hosts[i].xmit, hosts[i].returned, hosts[i].best, avg, hosts[i].worst, hosts[i].last);
		line[sizeof(line) - 1] = '\0';
		report += line;
	}

	report += "|________________________________________________|______|______|______|______|______|______|\r\n";
	report += "   ";
	report += MTR_TR(STR_STATUS_READY);

	out = report.c_str();
}

void WinMTRDialog::BuildHtmlReport(CString &out) const
{
	s_nethost hosts[MAX_HOPS];
	int nh = wmtrnet->GetSnapshot(hosts, MAX_HOPS);

	std::string report;
	report.reserve(512 + (size_t)nh * 160);

	report += "<html><head><meta charset=\"utf-8\"><title>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_TITLE));
	report += "</title></head><body bgcolor=\"white\">\r\n";
	report += "<center><h2>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_TITLE));
	report += "</h2></center>\r\n";
	report += "<p align=\"center\"> <table border=\"1\" align=\"center\">\r\n";
	report += "<tr><td>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_HOST));
	report += "</td> <td>%</td> <td>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_SENT));
	report += "</td> <td>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_RECV));
	report += "</td> <td>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_BEST));
	report += "</td> <td>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_AVRG));
	report += "</td> <td>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_WRST));
	report += "</td> <td>";
	AppendHtmlEscaped(report, MTR_TR(STR_REPORT_HTML_COL_LAST));
	report += "</td></tr>\r\n";

	char buf[255], line[256];
	for (int i = 0; i < nh; i++) {
		if (hosts[i].name[0] != '\0') {
			strncpy(buf, hosts[i].name, sizeof(buf) - 1);
			buf[sizeof(buf) - 1] = '\0';
		} else {
			WinMTRNet::FormatIPv4(hosts[i].addr, buf, sizeof(buf));
			if (buf[0] == '\0') {
				strncpy(buf, MTR_TR(STR_HOST_NO_RESPONSE), sizeof(buf) - 1);
				buf[sizeof(buf) - 1] = '\0';
			}
		}
		int pct = WinMTRNet::CalcLossPercent(hosts[i].xmit, hosts[i].returned);
		int avg = WinMTRNet::CalcAvgMs(hosts[i].total, hosts[i].returned);
		report += "<tr><td>";
		AppendHtmlEscaped(report, buf);
		_snprintf(line, sizeof(line), "</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td></tr>\r\n",
			pct, hosts[i].xmit, hosts[i].returned, hosts[i].best, avg, hosts[i].worst, hosts[i].last);
		line[sizeof(line) - 1] = '\0';
		report += line;
	}

	report += "</table></body></html>\r\n";
	out = report.c_str();
}

void WinMTRDialog::CopyStringToClipboard(const CString &source)
{
	if (!OpenClipboard()) {
		return;
	}
	EmptyClipboard();

	std::wstring wide = WinMTRLang::ActiveCPToWide((LPCTSTR)source);
	if (!wide.empty()) {
		SIZE_T wideBytes = (wide.size() + 1) * sizeof(wchar_t);
		HGLOBAL hWide = GlobalAlloc(GMEM_MOVEABLE, wideBytes);
		if (hWide) {
			wchar_t *wbuf = (wchar_t*)GlobalLock(hWide);
			if (wbuf) {
				memcpy(wbuf, wide.c_str(), wideBytes);
				GlobalUnlock(hWide);
				if (!SetClipboardData(CF_UNICODETEXT, hWide)) {
					GlobalFree(hWide);
				}
			} else {
				GlobalFree(hWide);
			}
		}
	}

	HGLOBAL clipbuffer = GlobalAlloc(GMEM_MOVEABLE, source.GetLength() + 1);
	if (clipbuffer) {
		char *buffer = (char*)GlobalLock(clipbuffer);
		if (buffer) {
			memcpy(buffer, (LPCTSTR)source, source.GetLength() + 1);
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
		std::string utf8Report = WinMTRLang::ActiveCPToUtf8((LPCTSTR)report);

		FILE *fp = fopen(dlg.GetPathName(), "wb");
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
		std::string utf8Report = WinMTRLang::ActiveCPToUtf8((LPCTSTR)report);

		FILE *fp = fopen(dlg.GetPathName(), "wb");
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

	char buf[255];
	char nr_crt[16];
	int maxHostTextWidth = 0;
	int lastActiveHop = 0;
	bool anyNameChanged = false;

	for (int i = 0; i < nh; i++) {
		const s_nethost &cur = hosts[i];
		const int curPct = WinMTRNet::CalcLossPercent(cur.xmit, cur.returned);
		const int curAvg = WinMTRNet::CalcAvgMs(cur.total, cur.returned);

		if (cur.addr != 0 || cur.xmit > 0) {
			lastActiveHop = i + 1;
		}

		bool isNewRow = (i >= currentCount);
		const s_nethost &prev = m_cachedHosts[i];

		bool nameChanged = isNewRow || !m_hasCachedDisplay || (i >= m_cachedCount)
			|| (cur.addr != prev.addr) || (strcmp(cur.name, prev.name) != 0);

		if (isNewRow) {
			anyNameChanged = true;
			if (cur.name[0] != '\0') {
				strncpy(buf, cur.name, sizeof(buf) - 1);
				buf[sizeof(buf) - 1] = '\0';
			} else {
				WinMTRNet::FormatIPv4(cur.addr, buf, sizeof(buf));
				if (buf[0] == '\0') {
					strncpy(buf, MTR_TR(STR_HOST_NO_RESPONSE), sizeof(buf) - 1);
					buf[sizeof(buf) - 1] = '\0';
				}
			}
			m_listMTR.InsertItem(i, buf);
			currentCount++;

			int w = m_listMTR.GetStringWidth(buf);
			if (w > maxHostTextWidth) maxHostTextWidth = w;

			sprintf(nr_crt, "%d", i + 1);
			m_listMTR.SetItemText(i, 1, nr_crt);

			sprintf(buf, "%d", curPct);
			m_listMTR.SetItemText(i, 2, buf);

			sprintf(buf, "%d", cur.xmit);
			m_listMTR.SetItemText(i, 3, buf);

			sprintf(buf, "%d", cur.returned);
			m_listMTR.SetItemText(i, 4, buf);

			sprintf(buf, "%d", cur.best);
			m_listMTR.SetItemText(i, 5, buf);

			sprintf(buf, "%d", curAvg);
			m_listMTR.SetItemText(i, 6, buf);

			sprintf(buf, "%d", cur.worst);
			m_listMTR.SetItemText(i, 7, buf);

			sprintf(buf, "%d", cur.last);
			m_listMTR.SetItemText(i, 8, buf);
		} else {
			if (nameChanged) {
				anyNameChanged = true;
				if (cur.name[0] != '\0') {
					strncpy(buf, cur.name, sizeof(buf) - 1);
					buf[sizeof(buf) - 1] = '\0';
				} else {
					WinMTRNet::FormatIPv4(cur.addr, buf, sizeof(buf));
					if (buf[0] == '\0') {
						strncpy(buf, MTR_TR(STR_HOST_NO_RESPONSE), sizeof(buf) - 1);
						buf[sizeof(buf) - 1] = '\0';
					}
				}
				m_listMTR.SetItemText(i, 0, buf);
				int w = m_listMTR.GetStringWidth(buf);
				if (w > maxHostTextWidth) maxHostTextWidth = w;
			}

			int prevPct = WinMTRNet::CalcLossPercent(prev.xmit, prev.returned);
			int prevAvg = WinMTRNet::CalcAvgMs(prev.total, prev.returned);

			if (curPct != prevPct) {
				sprintf(buf, "%d", curPct);
				m_listMTR.SetItemText(i, 2, buf);
			}
			if (cur.xmit != prev.xmit) {
				sprintf(buf, "%d", cur.xmit);
				m_listMTR.SetItemText(i, 3, buf);
			}
			if (cur.returned != prev.returned) {
				sprintf(buf, "%d", cur.returned);
				m_listMTR.SetItemText(i, 4, buf);
			}
			if (cur.best != prev.best) {
				sprintf(buf, "%d", cur.best);
				m_listMTR.SetItemText(i, 5, buf);
			}
			if (curAvg != prevAvg) {
				sprintf(buf, "%d", curAvg);
				m_listMTR.SetItemText(i, 6, buf);
			}
			if (cur.worst != prev.worst) {
				sprintf(buf, "%d", cur.worst);
				m_listMTR.SetItemText(i, 7, buf);
			}
			if (cur.last != prev.last) {
				sprintf(buf, "%d", cur.last);
				m_listMTR.SetItemText(i, 8, buf);
			}
		}

		m_cachedHosts[i] = cur;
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

	char strtmp[255];
	char buf[320];
	struct hostent *host;
	m_comboHost.GetWindowText(strtmp, 255);
	hasResolvedTargetAddr = false;
	resolvedTargetAddr = 0;

	// Trim leading/trailing whitespace
	char *Hostname = strtmp;
	while (*Hostname == ' ' || *Hostname == '\t') Hostname++;
	size_t len = strlen(Hostname);
	while (len > 0 && (Hostname[len - 1] == ' ' || Hostname[len - 1] == '\t')) {
		Hostname[--len] = '\0';
	}

	if (len == 0) {
		AfxMessageBox(MTR_TR(STR_ERR_NO_HOST));
		return 0;
	}
   
	int isIP = 1;
	char *t = Hostname;
	while(*t) {
		if(!isdigit((unsigned char)*t) && *t != '.') {
			isIP = 0;
			break;
		}
		t++;
	}

	if (isIP) {
		unsigned long addr = inet_addr(Hostname);
		if (addr == 0) {
			AfxMessageBox(MTR_TR(STR_ERR_INVALID_IP));
			return 0;
		}
		if (addr != INADDR_NONE || strcmp(Hostname, "255.255.255.255") == 0) {
			resolvedTargetAddr = (__int32)addr;
			hasResolvedTargetAddr = true;
			return 1;
		}
	}

	_snprintf(buf, sizeof(buf), MTR_TR(STR_STATUS_RESOLVING_FMT), Hostname);
	buf[sizeof(buf) - 1] = '\0';
	statusBar.SetPaneText(0, buf);
	host = gethostbyname(Hostname);
	if(host == NULL || host->h_addrtype != AF_INET || host->h_length != 4 || host->h_addr_list == NULL || host->h_addr_list[0] == NULL) {
		statusBar.SetPaneText(0, MTR_TR(STR_STATUS_READY));
		AfxMessageBox(MTR_TR(STR_ERR_RESOLVE_HOST));
		return 0;
	}
	resolvedTargetAddr = *(__int32 *)host->h_addr_list[0];
	hasResolvedTargetAddr = true;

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

	int traddr = 0;
	if (wmtrdlg->hasResolvedTargetAddr) {
		traddr = (int)wmtrdlg->resolvedTargetAddr;
	} else {
		char strtmp[255];
		wmtrdlg->m_comboHost.GetWindowText(strtmp, 255);
		int isIP = 1;
		for (char *t = strtmp; *t; t++) {
			if (!isdigit((unsigned char)*t) && *t != '.') {
				isIP = 0;
				break;
			}
		}
		if (!isIP) {
			struct hostent *host = gethostbyname(strtmp);
			if (host != NULL && host->h_addrtype == AF_INET && host->h_length == 4 && host->h_addr_list != NULL && host->h_addr_list[0] != NULL) {
				traddr = *(int *)host->h_addr_list[0];
			}
		} else {
			traddr = (int)inet_addr(strtmp);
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
	char key_name[20];

	r = RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\WinMTR\\LRU", 0, KEY_ALL_ACCESS, &hKey);
	if (r == ERROR_SUCCESS) {
		int maxDelete = (nrLRU > maxLRU) ? nrLRU : maxLRU;
		for(int i = 0; i <= maxDelete; i++) {
			sprintf(key_name, "Host%d", i);
			RegDeleteValue(hKey,key_name);
		}
		nrLRU = 0;
		tmp_dword = nrLRU;
		RegSetValueEx(hKey,"NrLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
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
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
			statusBar.SetPaneText(0, MTR_TR(STR_STATUS_TRACING));
			if (hTraceDoneEvent) {
				ResetEvent(hTraceDoneEvent);
			}
			HANDLE hPingThread = (HANDLE)_beginthreadex(NULL, 0, PingThread, this, 0, NULL);
			if (hPingThread != NULL) {
				CloseHandle(hPingThread);
			} else if (hTraceDoneEvent) {
				SetEvent(hTraceDoneEvent);
			}
			m_buttonStart.EnableWindow(TRUE);
		}
		break;
		case IDLE_TO_IDLE:
			// nothing to be done
		break;
		case STOPPING_TO_IDLE:
			DisplayRedraw();
			m_buttonStart.EnableWindow(TRUE);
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
			statusBar.SetPaneText(0, MTR_TR(STR_STATUS_STOPPING));
			DisplayRedraw();
		break;
		case IDLE_TO_EXIT:
			m_buttonStart.EnableWindow(FALSE);
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
		break;
		case TRACING_TO_EXIT:
			m_buttonStart.EnableWindow(FALSE);
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
			wmtrnet->StopTrace();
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
				OnOK();
			} else {
				DisplayRedraw();
				Transit(IDLE);
			}
		}
	} else {
		if (state == TRACING || state == STOPPING) {
			DisplayRedraw();
		}
	}
	return 0;
}

void WinMTRDialog::OnTimer(UINT_PTR nIDEvent)
{
	static unsigned int call_count = 0;
	call_count += 1;

	bool traceFinished = (!hTraceDoneEvent || WaitForSingleObject(hTraceDoneEvent, 0) == WAIT_OBJECT_0);

	if (state == EXIT && traceFinished) {
		OnOK();
		return;
	}

	if (traceFinished) {
		if (state != IDLE) {
			Transit(IDLE);
		}
	} else if (call_count % 4 == 0) {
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
