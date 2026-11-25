//*****************************************************************************
// FILE:            WinMTRTheme.h
//
// DESCRIPTION:     Dark / Light theme support and custom-styled MFC controls
//                  for WinMTR.
//*****************************************************************************

#ifndef WINMTRTHEME_H_
#define WINMTRTHEME_H_

#include <vector>

class CMFCLinkCtrl;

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
	COLORREF ListBgColor() const    { return m_darkMode ? RGB(26, 26, 28)   : GetSysColor(COLOR_WINDOW); }
	COLORREF ListAltBgColor() const { return m_darkMode ? RGB(33, 33, 36)   : RGB(247, 249, 252); }
	COLORREF ListSelBgColor() const { return m_darkMode ? RGB(38, 79, 120)  : GetSysColor(COLOR_HIGHLIGHT); }
	COLORREF HeaderBgColor() const  { return m_darkMode ? RGB(40, 40, 44)   : GetSysColor(COLOR_3DFACE); }
	COLORREF StatusBgColor() const  { return m_darkMode ? RGB(37, 37, 40)   : GetSysColor(COLOR_3DFACE); }
	COLORREF BorderColor() const    { return m_darkMode ? RGB(68, 68, 72)   : GetSysColor(COLOR_3DSHADOW); }
	COLORREF TextColor() const      { return m_darkMode ? RGB(238, 238, 240): GetSysColor(COLOR_WINDOWTEXT); }
	COLORREF MutedTextColor() const { return m_darkMode ? RGB(150, 150, 155): GetSysColor(COLOR_GRAYTEXT); }
	COLORREF LinkColor() const      { return m_darkMode ? RGB(96, 180, 255) : RGB(0, 102, 204); }
	COLORREF LinkHotColor() const   { return m_darkMode ? RGB(145, 205, 255): RGB(0, 136, 255); }

	HBRUSH BgBrush() const          { return (HBRUSH)m_brBg.GetSafeHandle(); }
	HBRUSH SurfaceBrush() const     { return (HBRUSH)m_brSurface.GetSafeHandle(); }

	void ApplyWindowDarkFrame(HWND hWnd) const;
	void ApplyControlTheme(HWND hWnd, LPCWSTR darkTheme, LPCWSTR lightTheme) const;
	void ApplyDialogTheme(
		CWnd *pDlg,
		std::vector<WinMTRDarkButton*> &buttons,
		std::vector<WinMTRDarkGroupBox*> &groupBoxes,
		bool subclassControls);

	void StyleLinkControl(CMFCLinkCtrl &link, COLORREF bgColor) const;

	HBRUSH HandleCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor, HBRUSH defaultBrush) const;

	static void CleanupControlVectors(
		std::vector<WinMTRDarkButton*> &buttons,
		std::vector<WinMTRDarkGroupBox*> &groupBoxes);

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

	HMODULE m_hUxTheme;
	HMODULE m_hDwmApi;
	LPFNSETWINDOWTHEME        m_fnSetWindowTheme;
	LPFNDWMSETWINDOWATTRIBUTE m_fnDwmSetWindowAttribute;
	LPFNSETPREFERREDAPPMODE   m_fnSetPreferredAppMode;
	LPFNALLOWDARKMODEFORWINDOW m_fnAllowDarkModeForWindow;
	LPFNFLUSHMENUTHEMES       m_fnFlushMenuThemes;
};

#endif // WINMTRTHEME_H_
