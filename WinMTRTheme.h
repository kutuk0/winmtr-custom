//*****************************************************************************
// FILE:            WinMTRTheme.h
//
// DESCRIPTION:     Dark / Light theme support and custom-styled MFC controls
//                  for WinMTR.
//*****************************************************************************

#ifndef WINMTRTHEME_H_
#define WINMTRTHEME_H_

#include <vector>
#include "afxlinkctrl.h"

//*****************************************************************************
// WinMTRDarkButton
//*****************************************************************************
class WinMTRDarkButton : public CButton
{
public:
	WinMTRDarkButton();
	virtual ~WinMTRDarkButton();

	void SetDarkMode(bool dark);

protected:
	virtual void PreSubclassWindow();
	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();
	afx_msg void OnEnable(BOOL bEnable);
	afx_msg UINT OnGetDlgCode();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg LRESULT OnBmSetStyle(WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
	bool m_hovered;
	bool m_tracking;
	bool m_isDefault;
	bool m_styleCaptured;
	DWORD m_originalType;
};

//*****************************************************************************
// WinMTRDarkCheckBox
//*****************************************************************************
class WinMTRDarkCheckBox : public CButton
{
public:
	WinMTRDarkCheckBox();
	virtual ~WinMTRDarkCheckBox();

	void SetDarkMode(bool dark);

protected:
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKillFocus(CWnd* pNewWnd);
	afx_msg void OnEnable(BOOL bEnable);
	afx_msg LRESULT OnBmSetCheck(WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
	bool m_hovered;
	bool m_tracking;
};

//*****************************************************************************
// WinMTRDarkGroupBox
//*****************************************************************************
class WinMTRDarkGroupBox : public CButton
{
public:
	WinMTRDarkGroupBox();
	virtual ~WinMTRDarkGroupBox();

	void SetDarkMode(bool dark);

protected:
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
};

//*****************************************************************************
// WinMTRDarkEdit
//*****************************************************************************
class WinMTRDarkEdit : public CEdit
{
public:
	WinMTRDarkEdit();
	virtual ~WinMTRDarkEdit();

	void SetDarkMode(bool dark);

protected:
	afx_msg void OnNcPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKillFocus(CWnd* pNewWnd);

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
};

//*****************************************************************************
// WinMTRComboListBox — subclass for the drop-down list of a combo box.
// Provides smooth, bounded mouse-wheel scrolling and suppresses the native
// "hover below the list" auto-scroll that runs away without a mouse button.
//*****************************************************************************
class WinMTRComboListBox : public CWnd
{
public:
	WinMTRComboListBox();
	virtual ~WinMTRComboListBox();

	void HandleWheel(int delta);

protected:
	virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

private:
	bool IsCursorInClient() const;

	int   m_wheelAccum;
	DWORD m_lastWheelTick;
};

//*****************************************************************************
// WinMTRDarkComboBox
//*****************************************************************************
class WinMTRDarkComboBox : public CComboBox
{
public:
	WinMTRDarkComboBox();
	virtual ~WinMTRDarkComboBox();

	void SetDarkMode(bool dark);
	void SetVisibleDropItems(int count);
	void UpdateDroppedWidth();

protected:
	virtual void PreSubclassWindow();

	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKillFocus(CWnd* pNewWnd);
	afx_msg void OnEnable(BOOL bEnable);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);

	DECLARE_MESSAGE_MAP()

private:
	void AttachListBox();

	bool m_darkMode;
	WinMTRComboListBox m_listBox;
};

//*****************************************************************************
// WinMTRDarkLinkCtrl
//*****************************************************************************
class WinMTRDarkLinkCtrl : public CMFCLinkCtrl
{
public:
	WinMTRDarkLinkCtrl();
	virtual ~WinMTRDarkLinkCtrl();

	void SetDarkTheme(bool dark, COLORREF bgColor);

protected:
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
	bool m_hovered;
	bool m_tracking;
	COLORREF m_bgColor;
};

//*****************************************************************************
// WinMTRDarkHeaderCtrl
//*****************************************************************************
class WinMTRDarkHeaderCtrl : public CHeaderCtrl
{
public:
	WinMTRDarkHeaderCtrl();
	virtual ~WinMTRDarkHeaderCtrl();

	void SetDarkMode(bool dark);

protected:
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
};

//*****************************************************************************
// WinMTRDarkListCtrl
//*****************************************************************************
class WinMTRDarkListCtrl : public CListCtrl
{
public:
	WinMTRDarkListCtrl();
	virtual ~WinMTRDarkListCtrl();

	void SetDarkMode(bool dark);

protected:
	afx_msg void OnNcPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
};

//*****************************************************************************
// WinMTRThemeControls — holds dynamically subclassed controls for a dialog
//*****************************************************************************
struct WinMTRThemeControls
{
	std::vector<WinMTRDarkButton*>   buttons;
	std::vector<WinMTRDarkGroupBox*> groupBoxes;
	std::vector<WinMTRDarkEdit*>     edits;
	std::vector<WinMTRDarkCheckBox*> checkBoxes;

	void Cleanup();
};

//*****************************************************************************
// WinMTRTheme
//*****************************************************************************
class WinMTRTheme
{
public:
	static WinMTRTheme& Instance();

	void SetDarkMode(bool dark);
	bool IsDarkMode() const { return m_darkMode; }

	// Colors
	COLORREF BgColor() const        { return m_darkMode ? RGB(30, 30, 32)   : GetSysColor(COLOR_3DFACE); }
	COLORREF SurfaceColor() const   { return m_darkMode ? RGB(42, 42, 45)   : GetSysColor(COLOR_WINDOW); }
	COLORREF DisabledBgColor() const{ return m_darkMode ? RGB(36, 36, 39)   : GetSysColor(COLOR_3DFACE); }
	COLORREF ListBgColor() const    { return m_darkMode ? RGB(26, 26, 28)   : GetSysColor(COLOR_WINDOW); }
	COLORREF ListAltBgColor() const { return m_darkMode ? RGB(33, 33, 36)   : RGB(247, 249, 252); }
	COLORREF ListSelBgColor() const { return m_darkMode ? RGB(38, 79, 120)  : GetSysColor(COLOR_HIGHLIGHT); }
	COLORREF HeaderBgColor() const  { return m_darkMode ? RGB(40, 40, 44)   : GetSysColor(COLOR_3DFACE); }
	COLORREF StatusBgColor() const  { return m_darkMode ? RGB(37, 37, 40)   : GetSysColor(COLOR_3DFACE); }
	COLORREF BorderColor() const    { return m_darkMode ? RGB(68, 68, 72)   : GetSysColor(COLOR_3DSHADOW); }
	COLORREF AccentColor() const    { return RGB(0, 120, 212); }
	COLORREF TextColor() const      { return m_darkMode ? RGB(238, 238, 240): GetSysColor(COLOR_WINDOWTEXT); }
	COLORREF MutedTextColor() const { return m_darkMode ? RGB(150, 150, 155): GetSysColor(COLOR_GRAYTEXT); }
	COLORREF LinkColor() const      { return m_darkMode ? RGB(96, 180, 255) : RGB(0, 102, 204); }
	COLORREF LinkHotColor() const   { return m_darkMode ? RGB(145, 205, 255): RGB(0, 136, 255); }

	HBRUSH BgBrush() const          { return (HBRUSH)m_brBg.GetSafeHandle(); }
	HBRUSH SurfaceBrush() const     { return (HBRUSH)m_brSurface.GetSafeHandle(); }
	HBRUSH DisabledBrush() const    { return (HBRUSH)m_brDisabled.GetSafeHandle(); }

	void ApplyWindowDarkFrame(HWND hWnd) const;
	void ApplyControlTheme(HWND hWnd, LPCWSTR darkTheme, LPCWSTR lightTheme) const;
	void ApplyDialogTheme(CWnd *pDlg, WinMTRThemeControls &controls, bool subclassControls);
	void StyleLinkControl(WinMTRDarkLinkCtrl &link, COLORREF bgColor) const;

	BOOL   HandleEraseBkgnd(CWnd *pDlg, CDC *pDC) const;
	HBRUSH HandleCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor, HBRUSH defaultBrush) const;

private:
	WinMTRTheme();
	~WinMTRTheme();

	WinMTRTheme(const WinMTRTheme&);
	WinMTRTheme& operator=(const WinMTRTheme&);

	void InitSystemAPIs();
	void RebuildBrushes();

	typedef HRESULT (WINAPI *LPFNSETWINDOWTHEME)(HWND, LPCWSTR, LPCWSTR);
	typedef HRESULT (WINAPI *LPFNDWMSETWINDOWATTRIBUTE)(HWND, DWORD, LPCVOID, DWORD);
	typedef int     (WINAPI *LPFNSETPREFERREDAPPMODE)(int);
	typedef bool    (WINAPI *LPFNALLOWDARKMODEFORWINDOW)(HWND, bool);
	typedef void    (WINAPI *LPFNFLUSHMENUTHEMES)(void);

	bool m_darkMode;
	bool m_win10DarkSupported;

	CBrush m_brBg;
	CBrush m_brSurface;
	CBrush m_brDisabled;

	HMODULE m_hUxTheme;
	HMODULE m_hDwmApi;
	LPFNSETWINDOWTHEME         m_fnSetWindowTheme;
	LPFNDWMSETWINDOWATTRIBUTE  m_fnDwmSetWindowAttribute;
	LPFNSETPREFERREDAPPMODE    m_fnSetPreferredAppMode;
	LPFNALLOWDARKMODEFORWINDOW m_fnAllowDarkModeForWindow;
	LPFNFLUSHMENUTHEMES        m_fnFlushMenuThemes;
};

#endif // WINMTRTHEME_H_
