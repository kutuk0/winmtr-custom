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
#include "afxlinkctrl.h"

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

unsigned __stdcall PingThread(void *p);

//*****************************************************************************
// BEGIN_MESSAGE_MAP
//
// 
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDialog, CDialog)
	ON_WM_PAINT()
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(ID_RESTART, OnRestart)
	ON_BN_CLICKED(ID_OPTIONS, OnOptions)
	ON_BN_CLICKED(ID_CTTC, OnCTTC)
	ON_BN_CLICKED(ID_CHTC, OnCHTC)
	ON_BN_CLICKED(ID_EXPT, OnEXPT)
	ON_BN_CLICKED(ID_EXPH, OnEXPH)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_MTR, OnDblclkList)
	ON_CBN_SELCHANGE(IDC_COMBO_HOST, &WinMTRDialog::OnCbnSelchangeComboHost)
	ON_CBN_SELENDOK(IDC_COMBO_HOST, &WinMTRDialog::OnCbnSelendokComboHost)
	ON_CBN_CLOSEUP(IDC_COMBO_HOST, &WinMTRDialog::OnCbnCloseupComboHost)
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
	interval = DEFAULT_INTERVAL;
	pingsize = DEFAULT_PING_SIZE;
	maxLRU = DEFAULT_MAX_LRU;
	nrLRU = 0;

	hasIntervalFromCmdLine = false;
	hasPingsizeFromCmdLine = false;
	hasMaxLRUFromCmdLine = false;
	hasUseDNSFromCmdLine = false;

	resolvedTargetAddr = 0;
	hasResolvedTargetAddr = false;

	memset(m_cachedHosts, 0, sizeof(m_cachedHosts));
	m_cachedCount = 0;
	m_hasCachedDisplay = false;

	traceThreadMutex = CreateMutex(NULL, FALSE, NULL);
	wmtrnet = new WinMTRNet(this);
}

WinMTRDialog::~WinMTRDialog()
{
	delete wmtrnet;
	CloseHandle(traceThreadMutex);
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
	char caption[] = {"WinMTR v0.92 32 bit by Appnor MSP - www.winmtr.net"};
	#else
	char caption[] = {"WinMTR v0.92 64 bit by Appnor MSP - www.winmtr.net"};
	#endif

	SetTimer(1, WINMTR_DIALOG_TIMER, NULL);
	SetWindowText(caption);

	SetIcon(m_hIcon, TRUE);			
	SetIcon(m_hIcon, FALSE);
	
	if(!statusBar.Create( this ))
		AfxMessageBox("Error creating status bar");
	statusBar.GetStatusBarCtrl().SetMinHeight(23);
		
	UINT sbi[1];
	sbi[0] = IDS_STRING_SB_NAME;	
	statusBar.SetIndicators( sbi,1);
	statusBar.SetPaneInfo(0, statusBar.GetItemID(0),SBPS_STRETCH, NULL );
	{ // Add appnor URL
		CMFCLinkCtrl* m_pWndButton = new CMFCLinkCtrl;
		if (!m_pWndButton->Create(_T("www.appnor.com"), WS_CHILD|WS_VISIBLE|WS_TABSTOP, CRect(0,0,0,0), &statusBar, 1234)) {
			TRACE(_T("Failed to create button control.\n"));
			return FALSE;
		}

		m_pWndButton->SetURL("http://www.appnor.com/?utm_source=winmtr&utm_medium=desktop&utm_campaign=software");
			
		if(!statusBar.AddPane(1234,1)) {
			AfxMessageBox(_T("Pane index out of range\nor pane with same ID already exists in the status bar"), MB_ICONERROR);
			return FALSE;
		}
			
		statusBar.SetPaneWidth(statusBar.CommandToIndex(1234), 100);
		statusBar.AddPaneControl(m_pWndButton, 1234, true);
	}

#ifndef LVS_EX_DOUBLEBUFFER
#define LVS_EX_DOUBLEBUFFER 0x00010000
#endif

	m_listMTR.SetExtendedStyle(m_listMTR.GetExtendedStyle() | LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);

	for(int i = 0; i< MTR_NR_COLS; i++)
		m_listMTR.InsertColumn(i, MTR_COLS[i], LVCFMT_LEFT, MTR_COL_LENGTH[i] , -1);
   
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

	// Adjust the dialog window dimensions
	CRect rcWindow;
	GetWindowRect(rcWindow);
	rcWindow.right += rcClientStart.Width() - rcClientNow.Width();
	rcWindow.bottom += rcClientStart.Height() - rcClientNow.Height();
	MoveWindow(rcWindow, FALSE);

	// And position the control bars
	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0);

	InitRegistry();

	if (m_autostart) {
		m_comboHost.SetWindowText(msz_defaulthostname);
		OnRestart();
	}

	return FALSE;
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
		if(!hasPingsizeFromCmdLine) pingsize = tmp_dword;
	}
	
	value_size = sizeof(tmp_dword);
	if(RegQueryValueEx(hKey_v, "MaxLRU", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = maxLRU;
		RegSetValueEx(hKey_v,"MaxLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasMaxLRUFromCmdLine) maxLRU = tmp_dword;
	}
	
	value_size = sizeof(tmp_dword);
	if(RegQueryValueEx(hKey_v, "UseDNS", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = useDNS ? 1 : 0;
		RegSetValueEx(hKey_v,"UseDNS", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasUseDNSFromCmdLine) useDNS = (BOOL)tmp_dword;
	}

	value_size = sizeof(tmp_dword);
	if(RegQueryValueEx(hKey_v, "Interval", 0, NULL, (unsigned char *)&tmp_dword, &value_size) != ERROR_SUCCESS) {
		tmp_dword = (DWORD)(interval * 1000);
		RegSetValueEx(hKey_v,"Interval", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
	} else {
		if(!hasIntervalFromCmdLine) interval = (float)tmp_dword / 1000.0;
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
		nrLRU = tmp_dword;
		for(int i=0;i<maxLRU;i++) {
			sprintf(key_name,"Host%d", i+1);
			value_size = sizeof(str_host) - 1;
			if(RegQueryValueEx(hKey_v, key_name, 0, NULL, str_host, &value_size) == ERROR_SUCCESS) {
				str_host[value_size] = '\0';
				m_comboHost.AddString((LPCSTR)str_host);
			}
		}
	}
	m_comboHost.AddString(CString((LPCSTR)IDS_STRING_CLEAR_HISTORY));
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

	int iWidth = (pRect->right)-(pRect->left);
	int iHeight = (pRect->bottom)-(pRect->top);

	if (iWidth < 600)
		pRect->right = pRect->left + 600;
	if (iHeight <250)
		pRect->bottom = pRect->top + 250;
}


//*****************************************************************************
// WinMTRDialog::OnSize
//
// 
//*****************************************************************************
void WinMTRDialog::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	CRect r;
	GetClientRect(&r);
	CRect lb;

	HDWP hdwp = ::BeginDeferWindowPos(6);
	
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

	if (::IsWindow(m_buttonExit.m_hWnd)) {
		m_buttonExit.GetWindowRect(&lb);
		ScreenToClient(&lb);
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_buttonExit.m_hWnd, NULL, r.Width() - lb.Width()-21, lb.TopLeft().y, lb.Width(), lb.Height(), SWP_NOSIZE | SWP_NOZORDER);
	}
	
	if (::IsWindow(m_buttonExpH.m_hWnd)) {
		m_buttonExpH.GetWindowRect(&lb);
		ScreenToClient(&lb);
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_buttonExpH.m_hWnd, NULL, r.Width() - lb.Width()-21, lb.TopLeft().y, lb.Width(), lb.Height(), SWP_NOSIZE | SWP_NOZORDER);
	}
	if (::IsWindow(m_buttonExpT.m_hWnd)) {
		m_buttonExpT.GetWindowRect(&lb);
		ScreenToClient(&lb);
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_buttonExpT.m_hWnd, NULL, r.Width() - lb.Width()- 103, lb.TopLeft().y, lb.Width(), lb.Height(), SWP_NOSIZE | SWP_NOZORDER);
	}

	if (::IsWindow(m_listMTR.m_hWnd)) {
		m_listMTR.GetWindowRect(&lb);
		ScreenToClient(&lb);
		if (hdwp) hdwp = ::DeferWindowPos(hdwp, m_listMTR.m_hWnd, NULL, lb.TopLeft().x, lb.TopLeft().y, r.Width() - 21, r.Height() - lb.top - 25, SWP_NOMOVE | SWP_NOZORDER);
	}

	if (hdwp) {
		::EndDeferWindowPos(hdwp);
	}

	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST,
				   0, reposQuery, r);

	RepositionBars(AFX_IDW_CONTROLBAR_FIRST, AFX_IDW_CONTROLBAR_LAST, 0);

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


//*****************************************************************************
// WinMTRDialog::OnDblclkList
//
//*****************************************************************************
void WinMTRDialog::OnDblclkList(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	if(state == TRACING) {
		
		POSITION pos = m_listMTR.GetFirstSelectedItemPosition();
		if(pos!=NULL) {
			int nItem = m_listMTR.GetNextSelectedItem(pos);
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
					wmtrprop.comment[0] = '\0';
				}

				wmtrprop.pck_loss = wmtrprop.pck_sent = wmtrprop.pck_recv = 0;

				wmtrprop.ping_avrg = wmtrprop.ping_last = 0.0;
				wmtrprop.ping_best = wmtrprop.ping_worst = 0.0;
			} else {
				if (h.name[0] != '\0') {
					strncpy(wmtrprop.host, h.name, sizeof(wmtrprop.host) - 1);
					wmtrprop.host[sizeof(wmtrprop.host) - 1] = '\0';
				} else {
					WinMTRNet::FormatIPv4(h.addr, wmtrprop.host, sizeof(wmtrprop.host));
				}
				WinMTRNet::FormatIPv4(h.addr, wmtrprop.ip, sizeof(wmtrprop.ip));
				strcpy(wmtrprop.comment , "Host alive.");

				wmtrprop.ping_avrg = (float)(h.returned == 0 ? 0 : (h.total / (unsigned long)h.returned));
				wmtrprop.ping_last = (float)h.last; 
				wmtrprop.ping_best = (float)h.best;
				wmtrprop.ping_worst = (float)h.worst; 

				wmtrprop.pck_loss = (h.xmit == 0) ? 0 : (100 - (100 * h.returned / h.xmit));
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
	pingsize = ps;
}

//*****************************************************************************
// WinMTRDialog::SetMaxLRU
//
//*****************************************************************************
void WinMTRDialog::SetMaxLRU(int mlru)
{
	maxLRU = mlru;
}


//*****************************************************************************
// WinMTRDialog::SetInterval
//
//*****************************************************************************
void WinMTRDialog::SetInterval(float i)
{
	interval = i;
}

//*****************************************************************************
// WinMTRDialog::SetUseDNS
//
//*****************************************************************************
void WinMTRDialog::SetUseDNS(BOOL udns)
{
	useDNS = udns;
}




//*****************************************************************************
// WinMTRDialog::OnRestart
//
// 
//*****************************************************************************
void WinMTRDialog::OnRestart() 
{
	// If clear history is selected, just clear the registry and listbox and return
	if(m_comboHost.GetCurSel() == m_comboHost.GetCount() - 1) {
		ClearHistory();
		return;
	}

	CString sHost;

	if(state == IDLE) {
		m_comboHost.GetWindowText(sHost);
		sHost.TrimLeft();
		sHost.TrimRight();
      
		if(sHost.IsEmpty()) {
			AfxMessageBox("No host specified!");
			m_comboHost.SetFocus();
			return ;
		}
		m_listMTR.DeleteAllItems();
		m_cachedCount = 0;
		m_hasCachedDisplay = false;
	}

	if(state == IDLE) {

		if(InitMTRNet()) {
			if(m_comboHost.FindString(-1, sHost) == CB_ERR) {
				m_comboHost.InsertString(m_comboHost.GetCount() - 1,sHost);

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
	WinMTROptions optDlg;

	optDlg.SetPingSize(pingsize);
	optDlg.SetInterval(interval);
	optDlg.SetMaxLRU(maxLRU);
	optDlg.SetUseDNS(useDNS);

	if(IDOK == optDlg.DoModal()) {

		pingsize = optDlg.GetPingSize();
		interval = optDlg.GetInterval();
		maxLRU = optDlg.GetMaxLRU();
		useDNS = optDlg.GetUseDNS();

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
			RegCloseKey(hKey);
		}
		if(maxLRU<nrLRU) {
			r = RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\WinMTR\\LRU", 0, KEY_ALL_ACCESS, &hKey);
			if (r == ERROR_SUCCESS) {
				for(int i = maxLRU; i<=nrLRU; i++) {
						sprintf(key_name, "Host%d", i);
						RegDeleteValue(hKey,key_name);
				}
				nrLRU = maxLRU;
				tmp_dword = nrLRU;
				RegSetValueEx(hKey,"NrLRU", 0, REG_DWORD, (const unsigned char *)&tmp_dword, sizeof(DWORD));
				RegCloseKey(hKey);
			}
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
	report += "|                                      WinMTR statistics                                   |\r\n";
	report += "|                       Host              -   %  | Sent | Recv | Best | Avrg | Wrst | Last |\r\n";
	report += "|------------------------------------------------|------|------|------|------|------|------|\r\n";

	char buf[255], line[512];
	for (int i = 0; i < nh; i++) {
		if (hosts[i].name[0] != '\0') {
			strncpy(buf, hosts[i].name, sizeof(buf) - 1);
			buf[sizeof(buf) - 1] = '\0';
		} else {
			WinMTRNet::FormatIPv4(hosts[i].addr, buf, sizeof(buf));
			if (buf[0] == '\0') strcpy(buf, "No response from host");
		}
		int pct = (hosts[i].xmit == 0) ? 0 : (100 - (100 * hosts[i].returned / hosts[i].xmit));
		int avg = (hosts[i].returned == 0) ? 0 : (int)(hosts[i].total / (unsigned long)hosts[i].returned);
		_snprintf(line, sizeof(line), "|%40s - %4d | %4d | %4d | %4d | %4d | %4d | %4d |\r\n",
			buf, pct, hosts[i].xmit, hosts[i].returned, hosts[i].best, avg, hosts[i].worst, hosts[i].last);
		line[sizeof(line) - 1] = '\0';
		report += line;
	}

	report += "|________________________________________________|______|______|______|______|______|______|\r\n";
	CString cs_tmp((LPCSTR)IDS_STRING_SB_NAME);
	report += "   ";
	report += (LPCTSTR)cs_tmp;

	out = report.c_str();
}

void WinMTRDialog::BuildHtmlReport(CString &out) const
{
	s_nethost hosts[MAX_HOPS];
	int nh = wmtrnet->GetSnapshot(hosts, MAX_HOPS);

	std::string report;
	report.reserve(512 + (size_t)nh * 160);

	report += "<html><head><title>WinMTR Statistics</title></head><body bgcolor=\"white\">\r\n";
	report += "<center><h2>WinMTR statistics</h2></center>\r\n";
	report += "<p align=\"center\"> <table border=\"1\" align=\"center\">\r\n";
	report += "<tr><td>Host</td> <td>%</td> <td>Sent</td> <td>Recv</td> <td>Best</td> <td>Avrg</td> <td>Wrst</td> <td>Last</td></tr>\r\n";

	char buf[255], line[512];
	for (int i = 0; i < nh; i++) {
		if (hosts[i].name[0] != '\0') {
			strncpy(buf, hosts[i].name, sizeof(buf) - 1);
			buf[sizeof(buf) - 1] = '\0';
		} else {
			WinMTRNet::FormatIPv4(hosts[i].addr, buf, sizeof(buf));
			if (buf[0] == '\0') strcpy(buf, "No response from host");
		}
		int pct = (hosts[i].xmit == 0) ? 0 : (100 - (100 * hosts[i].returned / hosts[i].xmit));
		int avg = (hosts[i].returned == 0) ? 0 : (int)(hosts[i].total / (unsigned long)hosts[i].returned);
		_snprintf(line, sizeof(line), "<tr><td>%s</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td> <td>%4d</td></tr>\r\n",
			buf, pct, hosts[i].xmit, hosts[i].returned, hosts[i].best, avg, hosts[i].worst, hosts[i].last);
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

	HGLOBAL clipbuffer = GlobalAlloc(GMEM_DDESHARE, source.GetLength() + 1);
	if (clipbuffer) {
		char *buffer = (char*)GlobalLock(clipbuffer);
		if (buffer) {
			memcpy(buffer, (LPCTSTR)source, source.GetLength() + 1);
			GlobalUnlock(clipbuffer);
			SetClipboardData(CF_TEXT, clipbuffer);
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
	TCHAR BASED_CODE szFilter[] = _T("Text Files (*.txt)|*.txt|All Files (*.*)|*.*||");

	CFileDialog dlg(FALSE,
                   _T("TXT"),
                   NULL,
                   OFN_HIDEREADONLY | OFN_EXPLORER,
                   szFilter,
                   this);
	if(dlg.DoModal() == IDOK) {
		CString report;
		BuildTextReport(report);

		FILE *fp = fopen(dlg.GetPathName(), "wt");
		if(fp != NULL) {
			fwrite((LPCTSTR)report, 1, report.GetLength(), fp);
			fclose(fp);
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
   TCHAR BASED_CODE szFilter[] = _T("HTML Files (*.htm, *.html)|*.htm;*.html|All Files (*.*)|*.*||");

   CFileDialog dlg(FALSE,
                   _T("HTML"),
                   NULL,
                   OFN_HIDEREADONLY | OFN_EXPLORER,
                   szFilter,
                   this);

	if(dlg.DoModal() == IDOK) {
		CString report;
		BuildHtmlReport(report);

		FILE *fp = fopen(dlg.GetPathName(), "wt");
		if(fp != NULL) {
			fwrite((LPCTSTR)report, 1, report.GetLength(), fp);
			fclose(fp);
		}
	}
}


//*****************************************************************************
// WinMTRDialog::WinMTRDialog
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

	for (int i = 0; i < nh; i++) {
		const s_nethost &cur = hosts[i];
		const int curPct = (cur.xmit == 0) ? 0 : (100 - (100 * cur.returned / cur.xmit));
		const int curAvg = (cur.returned == 0) ? 0 : (int)(cur.total / (unsigned long)cur.returned);

		bool isNewRow = (i >= currentCount);
		const s_nethost &prev = m_cachedHosts[i];

		bool nameChanged = isNewRow || !m_hasCachedDisplay || (i >= m_cachedCount)
			|| (cur.addr != prev.addr) || (strcmp(cur.name, prev.name) != 0);

		if (isNewRow) {
			if (cur.name[0] != '\0') {
				strncpy(buf, cur.name, sizeof(buf) - 1);
				buf[sizeof(buf) - 1] = '\0';
			} else {
				WinMTRNet::FormatIPv4(cur.addr, buf, sizeof(buf));
				if (buf[0] == '\0') strcpy(buf, "No response from host");
			}
			m_listMTR.InsertItem(i, buf);
			currentCount++;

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
				if (cur.name[0] != '\0') {
					strncpy(buf, cur.name, sizeof(buf) - 1);
					buf[sizeof(buf) - 1] = '\0';
				} else {
					WinMTRNet::FormatIPv4(cur.addr, buf, sizeof(buf));
					if (buf[0] == '\0') strcpy(buf, "No response from host");
				}
				m_listMTR.SetItemText(i, 0, buf);
			}

			int prevPct = (prev.xmit == 0) ? 0 : (100 - (100 * prev.returned / prev.xmit));
			int prevAvg = (prev.returned == 0) ? 0 : (int)(prev.total / (unsigned long)prev.returned);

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

	return 0;
}


//*****************************************************************************
// WinMTRDialog::InitMTRNet
//
// 
//*****************************************************************************
int WinMTRDialog::InitMTRNet()
{
	char strtmp[255];
	char buf[280];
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
		if (addr != INADDR_NONE || strcmp(Hostname, "255.255.255.255") == 0) {
			resolvedTargetAddr = (__int32)addr;
			hasResolvedTargetAddr = true;
			return 1;
		}
	}

	sprintf(buf, "Resolving host %s...", Hostname);
	statusBar.SetPaneText(0, buf);
	host = gethostbyname(Hostname);
	if(host == NULL) {
		statusBar.SetPaneText(0, CString((LPCSTR)IDS_STRING_SB_NAME));
		AfxMessageBox("Unable to resolve hostname.");
		return 0;
	}
	resolvedTargetAddr = *(__int32 *)host->h_addr;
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
			if (host != NULL) {
				traddr = *(int *)host->h_addr;
			}
		} else {
			traddr = (int)inet_addr(strtmp);
		}
	}
	
	wmtrdlg->wmtrnet->DoTrace(traddr);

	ReleaseMutex(wmtrdlg->traceThreadMutex);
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
		for(int i = 0; i<=nrLRU; i++) {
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
	m_comboHost.AddString(CString((LPCSTR)IDS_STRING_CLEAR_HISTORY));
}

void WinMTRDialog::OnCbnSelendokComboHost()
{
}


void WinMTRDialog::OnCbnCloseupComboHost()
{
	if(m_comboHost.GetCurSel() == m_comboHost.GetCount() - 1) {
		ClearHistory();
	}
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
			m_buttonStart.SetWindowText("Stop");
			m_comboHost.EnableWindow(FALSE);
			m_buttonOptions.EnableWindow(FALSE);
			statusBar.SetPaneText(0, "Double click on host name for more information.");
			HANDLE hPingThread = (HANDLE)_beginthreadex(NULL, 0, PingThread, this, 0, NULL);
			if (hPingThread != NULL) {
				CloseHandle(hPingThread);
			}
			m_buttonStart.EnableWindow(TRUE);
		}
		break;
		case IDLE_TO_IDLE:
			// nothing to be done
		break;
		case STOPPING_TO_IDLE:
			m_buttonStart.EnableWindow(TRUE);
			statusBar.SetPaneText(0, CString((LPCSTR)IDS_STRING_SB_NAME) );
			m_buttonStart.SetWindowText("Start");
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
			statusBar.SetPaneText(0, "Waiting for last packets in order to stop trace ...");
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
			statusBar.SetPaneText(0, "Waiting for last packets in order to stop trace ...");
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
		if (WaitForSingleObject(traceThreadMutex, 0) == WAIT_OBJECT_0) {
			ReleaseMutex(traceThreadMutex);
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

	if(state == EXIT && WaitForSingleObject(traceThreadMutex, 0) == WAIT_OBJECT_0) {
		ReleaseMutex(traceThreadMutex);
		OnOK();
		return;
	}

	if( WaitForSingleObject(traceThreadMutex, 0) == WAIT_OBJECT_0 ) {
		ReleaseMutex(traceThreadMutex);
		Transit(IDLE);
	} else if(call_count % 4 == 0) {
		if( state == TRACING) Transit(TRACING);
		else if( state == STOPPING) Transit(STOPPING);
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
