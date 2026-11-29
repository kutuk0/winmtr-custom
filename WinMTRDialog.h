//*****************************************************************************
// FILE:            WinMTRDialog.h
//
//
// DESCRIPTION:
//   
//
// NOTES:
//    
//
//*****************************************************************************

#ifndef WINMTRDIALOG_H_
#define WINMTRDIALOG_H_

#define WINMTR_DIALOG_TIMER 250
#define WM_WINMTR_UPDATE (WM_APP + 1)
#define WM_WINMTR_CLEAR_HISTORY (WM_APP + 2)

#include "afxlinkctrl.h"
#include "WinMTRStatusBar.h"
#include "WinMTRNet.h"
#include "WinMTRTheme.h"
#include "WinMTRLang.h"

//*****************************************************************************
// CLASS:  WinMTRDialog
//
//
//*****************************************************************************

class WinMTRDialog : public CDialog
{
public:
	WinMTRDialog(CWnd* pParent = NULL);
	~WinMTRDialog();

	enum { IDD = IDD_WINMTR_DIALOG };

	afx_msg BOOL InitRegistry();

	WinMTRStatusBar	statusBar;

	enum STATES {
		IDLE,
		TRACING,
		STOPPING,
		EXIT
	};

	enum STATE_TRANSITIONS {
		IDLE_TO_IDLE,
		IDLE_TO_TRACING,
		IDLE_TO_EXIT,
		TRACING_TO_TRACING,
		TRACING_TO_STOPPING,
		TRACING_TO_EXIT,
		STOPPING_TO_IDLE,
		STOPPING_TO_STOPPING,
		STOPPING_TO_EXIT
	};

	WinMTRDarkButton	m_buttonOptions;
	WinMTRDarkButton	m_buttonExit;
	WinMTRDarkButton	m_buttonStart;
	WinMTRDarkComboBox	m_comboHost;
	WinMTRDarkListCtrl	m_listMTR;

	WinMTRDarkGroupBox	m_staticS;
	WinMTRDarkGroupBox	m_staticJ;

	WinMTRDarkButton	m_buttonExpT;
	WinMTRDarkButton	m_buttonExpH;
	WinMTRDarkHeaderCtrl m_listHeader;
	WinMTRDarkLinkCtrl	m_linkStatus;
	
	int InitMTRNet();

	int DisplayRedraw();
	void Transit(STATES new_state);
	void ApplyTheme(bool subclassControls);
	void ApplyLanguage();

	STATES				state;
	STATE_TRANSITIONS	transition;
	HANDLE				traceThreadMutex;
	HANDLE				hTraceDoneEvent;
	double				interval;
	bool				hasIntervalFromCmdLine;
	int					pingsize;
	bool				hasPingsizeFromCmdLine;
	int					maxLRU;
	bool				hasMaxLRUFromCmdLine;
	int					nrLRU;
	BOOL				useDNS;
	bool				hasUseDNSFromCmdLine;
	BOOL				darkMode;
	bool				hasDarkModeFromCmdLine;
	WinMTRLanguage		language;
	bool				hasLanguageFromCmdLine;
	WinMTRNet*			wmtrnet;
	__int32				resolvedTargetAddr;
	bool				hasResolvedTargetAddr;

	void SetHostName(const char *host);
	void SetInterval(float i);
	void SetPingSize(int ps);
	void SetMaxLRU(int mlru);
	void SetUseDNS(BOOL udns);
	void SetDarkMode(BOOL dm);
	void SetLanguage(WinMTRLanguage lang);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	int m_autostart;
	char msz_defaulthostname[1000];
	
	HICON m_hIcon;

	s_nethost m_cachedHosts[MAX_HOPS];
	int m_cachedCount;
	bool m_hasCachedDisplay;
	bool m_userResized;
	bool m_autoResizing;
	int m_lastAutoHopCount;
	int m_lastAutoHostColWidth;

	WinMTRThemeControls m_themeControls;

	void UpdateListColumnsWidth();
	void AdjustWindowToFitHops(int displayHopCount, int maxHostTextWidth);

	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnSize(UINT, int, int);
	afx_msg void OnSizing(UINT, LPRECT); 
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnRestart();
	afx_msg void OnOptions();
	virtual void OnCancel();

	afx_msg void OnCTTC();
	afx_msg void OnCHTC();
	afx_msg void OnEXPT();
	afx_msg void OnEXPH();

	afx_msg void OnDblclkList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNMCustomdrawListMtr(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg LRESULT OnWinMtrUpdate(WPARAM wParam, LPARAM lParam);
	
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnCbnSelchangeComboHost();
	afx_msg void OnCbnSelendokComboHost();
private:
	void ClearHistory();
	bool IsClearHistorySelected(bool requireText);
	afx_msg LRESULT OnClearHistoryRequest(WPARAM wParam, LPARAM lParam);
	void BuildTextReport(CString &out) const;
	void BuildHtmlReport(CString &out) const;
	void CopyStringToClipboard(const CString &source);
public:
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnClose();
	afx_msg void OnBnClickedCancel();
};

#endif // ifndef WINMTRDIALOG_H_
