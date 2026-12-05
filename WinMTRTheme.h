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
	void SetDangerStyle(bool danger);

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
	void CaptureOriginalStyle();

	bool m_darkMode;
	bool m_hovered;
	bool m_tracking;
	bool m_isDefault;
	bool m_danger;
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
	afx_msg LRESULT OnBmSetState(WPARAM wParam, LPARAM lParam);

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
	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);
	virtual void MeasureItem(LPMEASUREITEMSTRUCT lpMeasureItemStruct);

	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnPaint();
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKillFocus(CWnd* pNewWnd);
	afx_msg void OnEnable(BOOL bEnable);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);

	DECLARE_MESSAGE_MAP()

private:
	void AttachListBox();

	bool m_darkMode;
	bool m_hovered;
	bool m_tracking;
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
	int  GetHotItemIndex() const { return m_hotItem; }

protected:
	virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
	afx_msg void OnNcPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKillFocus(CWnd* pNewWnd);

	DECLARE_MESSAGE_MAP()

private:
	bool m_darkMode;
	int  m_hotItem;
	bool m_tracking;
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
	static int ScaleDpi(HWND hWnd, int px);

	void SetDarkMode(bool dark);
	bool IsDarkMode() const { return m_darkMode; }

	// Colors
	COLORREF BgColor() const           { return m_darkMode ? RGB(24, 24, 27)    : RGB(243, 244, 246); }
	COLORREF CardBgColor() const       { return m_darkMode ? RGB(32, 32, 36)    : RGB(255, 255, 255); }
	COLORREF SurfaceColor() const      { return m_darkMode ? RGB(39, 39, 44)    : RGB(255, 255, 255); }
	COLORREF SurfaceHoverColor() const      { return m_darkMode ? RGB(56, 58, 66)    : RGB(240, 243, 248); }
	COLORREF SurfacePressColor() const      { return m_darkMode ? RGB(44, 46, 52)    : RGB(228, 233, 240); }
	COLORREF DisabledBgColor() const        { return m_darkMode ? RGB(30, 30, 34)    : RGB(238, 239, 242); }
	COLORREF ListBgColor() const            { return m_darkMode ? RGB(28, 28, 32)    : RGB(255, 255, 255); }
	COLORREF ListAltBgColor() const         { return m_darkMode ? RGB(33, 33, 38)    : RGB(248, 250, 252); }
	COLORREF ListHoverBgColor() const       { return m_darkMode ? RGB(48, 50, 58)    : RGB(238, 242, 248); }
	COLORREF ListSelBgColor() const         { return m_darkMode ? RGB(54, 68, 88)    : RGB(219, 234, 254); }
	COLORREF ListSelInactiveBgColor() const { return m_darkMode ? RGB(46, 48, 56)    : RGB(229, 234, 242); }
	COLORREF ListSelTextColor() const       { return m_darkMode ? RGB(255, 255, 255) : RGB(15, 23, 42); }
	COLORREF ComboHoverBgColor() const      { return m_darkMode ? RGB(56, 58, 66)    : RGB(219, 234, 254); }
	COLORREF ComboHoverTextColor() const    { return m_darkMode ? RGB(255, 255, 255) : RGB(15, 23, 42); }
	COLORREF HeaderBgColor() const     { return m_darkMode ? RGB(36, 36, 41)    : RGB(248, 249, 251); }
	COLORREF StatusBgColor() const     { return m_darkMode ? RGB(28, 28, 32)    : RGB(248, 249, 251); }
	COLORREF BorderColor() const       { return m_darkMode ? RGB(64, 64, 74)    : RGB(203, 209, 218); }
	COLORREF SubtleBorderColor() const { return m_darkMode ? RGB(46, 46, 54)    : RGB(224, 228, 235); }
	COLORREF AccentColor() const       { return m_darkMode ? RGB(0, 120, 212)   : RGB(0, 103, 192); }
	COLORREF AccentHoverColor() const  { return m_darkMode ? RGB(24, 140, 232)  : RGB(16, 118, 208); }
	COLORREF AccentPressColor() const  { return m_darkMode ? RGB(0, 96, 174)    : RGB(0, 86, 163); }
	COLORREF DangerColor() const       { return RGB(196, 43, 28); }
	COLORREF DangerHoverColor() const  { return RGB(216, 59, 43); }
	COLORREF DangerPressColor() const  { return RGB(166, 34, 21); }
	COLORREF SuccessTextColor() const  { return m_darkMode ? RGB(74, 222, 128)  : RGB(22, 128, 61); }
	COLORREF WarnTextColor() const     { return m_darkMode ? RGB(251, 191, 36)  : RGB(180, 100, 0); }
	COLORREF ErrorTextColor() const    { return m_darkMode ? RGB(248, 113, 113) : RGB(185, 28, 28); }
	COLORREF TextColor() const         { return m_darkMode ? RGB(242, 242, 245) : RGB(24, 24, 27); }
	COLORREF MutedTextColor() const    { return m_darkMode ? RGB(148, 148, 158) : RGB(107, 114, 128); }
	COLORREF LinkColor() const         { return m_darkMode ? RGB(96, 185, 255)  : RGB(0, 103, 192); }
	COLORREF LinkHotColor() const      { return m_darkMode ? RGB(145, 210, 255) : RGB(0, 128, 230); }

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
	typedef UINT    (WINAPI *LPFNGETDPIFORWINDOW)(HWND);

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
	LPFNGETDPIFORWINDOW        m_fnGetDpiForWindow;
};

#endif // WINMTRTHEME_H_
