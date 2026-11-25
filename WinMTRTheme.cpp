//*****************************************************************************
// FILE:            WinMTRTheme.cpp
//
// DESCRIPTION:     Dark / Light theme support and custom-styled MFC controls
//                  for WinMTR.
//*****************************************************************************

#include "WinMTRGlobal.h"
#include "WinMTRTheme.h"
#include "afxlinkctrl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1
#define DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1 19
#endif
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

//*****************************************************************************
// WinMTRDarkButton
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkButton, CButton)
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_GETDLGCODE()
	ON_WM_ERASEBKGND()
	ON_MESSAGE(BM_SETSTYLE, &WinMTRDarkButton::OnBmSetStyle)
END_MESSAGE_MAP()

WinMTRDarkButton::WinMTRDarkButton()
	: m_darkMode(false),
	  m_hovered(false),
	  m_tracking(false),
	  m_isDefault(false),
	  m_styleCaptured(false),
	  m_originalType(BS_PUSHBUTTON)
{
}

WinMTRDarkButton::~WinMTRDarkButton()
{
}

void WinMTRDarkButton::PreSubclassWindow()
{
	CButton::PreSubclassWindow();
	if (!m_styleCaptured && ::IsWindow(m_hWnd)) {
		DWORD st = GetStyle();
		m_originalType = (st & BS_TYPEMASK);
		m_isDefault = (m_originalType == BS_DEFPUSHBUTTON);
		m_styleCaptured = true;
	}
}

void WinMTRDarkButton::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (!::IsWindow(m_hWnd)) return;

	if (!m_styleCaptured) {
		DWORD st = GetStyle();
		m_originalType = (st & BS_TYPEMASK);
		m_isDefault = (m_originalType == BS_DEFPUSHBUTTON);
		m_styleCaptured = true;
	}

	if (m_darkMode) {
		ModifyStyle(BS_TYPEMASK, BS_OWNERDRAW);
	} else {
		DWORD targetType = m_isDefault ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON;
		ModifyStyle(BS_TYPEMASK, targetType);
	}
	Invalidate(FALSE);
}

void WinMTRDarkButton::OnMouseMove(UINT nFlags, CPoint point)
{
	if (m_darkMode && !m_tracking) {
		TRACKMOUSEEVENT tme;
		tme.cbSize = sizeof(tme);
		tme.dwFlags = TME_LEAVE;
		tme.hwndTrack = m_hWnd;
		tme.dwHoverTime = 0;
		if (::TrackMouseEvent(&tme)) {
			m_tracking = true;
		}
		if (!m_hovered) {
			m_hovered = true;
			Invalidate(FALSE);
		}
	}
	CButton::OnMouseMove(nFlags, point);
}

void WinMTRDarkButton::OnMouseLeave()
{
	m_tracking = false;
	if (m_hovered) {
		m_hovered = false;
		if (m_darkMode) {
			Invalidate(FALSE);
		}
	}
	CButton::OnMouseLeave();
}

UINT WinMTRDarkButton::OnGetDlgCode()
{
	if (m_darkMode) {
		return DLGC_BUTTON | (m_isDefault ? DLGC_DEFPUSHBUTTON : DLGC_UNDEFPUSHBUTTON);
	}
	return CButton::OnGetDlgCode();
}

BOOL WinMTRDarkButton::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		return TRUE;
	}
	return CButton::OnEraseBkgnd(pDC);
}

LRESULT WinMTRDarkButton::OnBmSetStyle(WPARAM wParam, LPARAM lParam)
{
	DWORD styleType = (DWORD)(wParam & BS_TYPEMASK);
	if (styleType == BS_DEFPUSHBUTTON || styleType == BS_PUSHBUTTON) {
		m_isDefault = (styleType == BS_DEFPUSHBUTTON);
	}
	if (m_darkMode) {
		if (lParam) {
			Invalidate(FALSE);
		}
		return 0;
	}
	return Default();
}

void WinMTRDarkButton::DrawItem(LPDRAWITEMSTRUCT lpDIS)
{
	CDC dc;
	dc.Attach(lpDIS->hDC);

	CRect rc(lpDIS->rcItem);
	bool disabled = (lpDIS->itemState & ODS_DISABLED) != 0;
	bool pressed  = (lpDIS->itemState & ODS_SELECTED) != 0;
	bool focused  = (lpDIS->itemState & ODS_FOCUS) != 0;
	bool noFocus  = (lpDIS->itemState & ODS_NOFOCUSRECT) != 0;
	bool noAccel  = (lpDIS->itemState & ODS_NOACCEL) != 0;

	COLORREF fillClr, borderClr, textClr;
	if (disabled) {
		fillClr   = RGB(38, 38, 41);
		borderClr = RGB(58, 58, 62);
		textClr   = RGB(120, 120, 125);
	} else if (m_isDefault) {
		if (pressed) {
			fillClr   = RGB(0, 90, 165);
			borderClr = RGB(45, 150, 235);
		} else if (m_hovered) {
			fillClr   = RGB(22, 130, 215);
			borderClr = RGB(70, 170, 250);
		} else {
			fillClr   = RGB(0, 112, 198);
			borderClr = RGB(36, 145, 230);
		}
		textClr = RGB(255, 255, 255);
	} else {
		if (pressed) {
			fillClr   = RGB(40, 40, 44);
			borderClr = RGB(95, 95, 102);
		} else if (m_hovered) {
			fillClr   = RGB(66, 66, 72);
			borderClr = RGB(105, 105, 114);
		} else {
			fillClr   = RGB(50, 50, 54);
			borderClr = RGB(76, 76, 82);
		}
		textClr = RGB(238, 238, 240);
	}

	if (focused && !disabled && !m_isDefault) {
		borderClr = RGB(0, 120, 212);
	}

	// Fill outer corners with dialog background, then draw subtle rounded button
	dc.FillSolidRect(&rc, WinMTRTheme::Instance().BgColor());

	CPen pen(PS_SOLID, 1, borderClr);
	CBrush brush(fillClr);
	CPen *pOldPen = dc.SelectObject(&pen);
	CBrush *pOldBrush = dc.SelectObject(&brush);

	dc.RoundRect(rc.left, rc.top, rc.right, rc.bottom, 5, 5);

	dc.SelectObject(pOldBrush);
	dc.SelectObject(pOldPen);

	CString text;
	GetWindowText(text);
	if (!text.IsEmpty()) {
		CFont *pFont = GetFont();
		CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(textClr);

		CRect rcText(rc);
		rcText.DeflateRect(4, 2);
		if (pressed) {
			rcText.OffsetRect(0, 1);
		}
		UINT fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE;
		if (noAccel) {
			fmt |= DT_HIDEPREFIX;
		}
		dc.DrawText(text, &rcText, fmt);

		if (pOldFont) {
			dc.SelectObject(pOldFont);
		}
	}

	if (focused && !noFocus && !disabled) {
		CRect rcFocus(rc);
		rcFocus.DeflateRect(3, 3);
		dc.DrawFocusRect(&rcFocus);
	}

	dc.Detach();
}

//*****************************************************************************
// WinMTRDarkGroupBox
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkGroupBox, CButton)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
END_MESSAGE_MAP()

WinMTRDarkGroupBox::WinMTRDarkGroupBox()
	: m_darkMode(false)
{
}

WinMTRDarkGroupBox::~WinMTRDarkGroupBox()
{
}

void WinMTRDarkGroupBox::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (::IsWindow(m_hWnd)) {
		Invalidate(TRUE);
	}
}

BOOL WinMTRDarkGroupBox::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		return TRUE;
	}
	return CButton::OnEraseBkgnd(pDC);
}

void WinMTRDarkGroupBox::OnPaint()
{
	if (!m_darkMode) {
		CButton::OnPaint();
		return;
	}

	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	CString text;
	GetWindowText(text);

	CFont *pFont = GetFont();
	CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;

	int topOffset = 0;
	CSize textSize(0, 0);
	if (!text.IsEmpty()) {
		textSize = dc.GetTextExtent(text);
		topOffset = textSize.cy / 2;
	}

	CRect rcBorder(rc.left, rc.top + topOffset, rc.right - 1, rc.bottom - 1);
	CPen pen(PS_SOLID, 1, WinMTRTheme::Instance().BorderColor());
	CPen *pOldPen = dc.SelectObject(&pen);

	// Draw only the perimeter lines so child controls inside the groupbox are never overwritten
	dc.MoveTo(rcBorder.left, rcBorder.top);
	dc.LineTo(rcBorder.right, rcBorder.top);
	dc.LineTo(rcBorder.right, rcBorder.bottom);
	dc.LineTo(rcBorder.left, rcBorder.bottom);
	dc.LineTo(rcBorder.left, rcBorder.top);

	dc.SelectObject(pOldPen);

	if (!text.IsEmpty()) {
		CRect rcText(rc.left + 8, rc.top, rc.left + 12 + textSize.cx, rc.top + textSize.cy);
		dc.FillSolidRect(&rcText, WinMTRTheme::Instance().BgColor());
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(WinMTRTheme::Instance().TextColor());
		rcText.left += 2;
		dc.DrawText(text, &rcText, DT_LEFT | DT_TOP | DT_SINGLELINE);
	}

	if (pOldFont) {
		dc.SelectObject(pOldFont);
	}
}

//*****************************************************************************
// WinMTRDarkHeaderCtrl
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkHeaderCtrl, CHeaderCtrl)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
END_MESSAGE_MAP()

WinMTRDarkHeaderCtrl::WinMTRDarkHeaderCtrl()
	: m_darkMode(false)
{
}

WinMTRDarkHeaderCtrl::~WinMTRDarkHeaderCtrl()
{
}

void WinMTRDarkHeaderCtrl::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (::IsWindow(m_hWnd)) {
		Invalidate(FALSE);
	}
}

BOOL WinMTRDarkHeaderCtrl::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		return TRUE;
	}
	return CHeaderCtrl::OnEraseBkgnd(pDC);
}

void WinMTRDarkHeaderCtrl::OnPaint()
{
	if (!m_darkMode) {
		CHeaderCtrl::OnPaint();
		return;
	}

	CPaintDC dc(this);
	CRect rcClient;
	GetClientRect(&rcClient);
	if (rcClient.Width() <= 0 || rcClient.Height() <= 0) {
		return;
	}

	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&dc, rcClient.Width(), rcClient.Height());
	CBitmap *pOldBmp = memDC.SelectObject(&bmp);

	const COLORREF bgClr = WinMTRTheme::Instance().HeaderBgColor();
	const COLORREF borderClr = WinMTRTheme::Instance().BorderColor();
	const COLORREF textClr = WinMTRTheme::Instance().TextColor();

	memDC.FillSolidRect(&rcClient, bgClr);

	// Bottom hairline separator
	memDC.FillSolidRect(rcClient.left, rcClient.bottom - 1, rcClient.Width(), 1, borderClr);

	CFont *pFont = GetFont();
	CFont *pOldFont = pFont ? memDC.SelectObject(pFont) : NULL;
	memDC.SetBkMode(TRANSPARENT);
	memDC.SetTextColor(textClr);

	int count = GetItemCount();
	TCHAR textBuf[128];
	for (int i = 0; i < count; i++) {
		CRect rcItem;
		GetItemRect(i, &rcItem);

		HDITEM hdi;
		memset(&hdi, 0, sizeof(hdi));
		hdi.mask = HDI_TEXT | HDI_FORMAT;
		hdi.pszText = textBuf;
		hdi.cchTextMax = sizeof(textBuf) / sizeof(textBuf[0]);
		textBuf[0] = _T('\0');

		if (GetItem(i, &hdi)) {
			CRect rcText(rcItem);
			rcText.DeflateRect(6, 0);
			UINT align = DT_LEFT;
			if ((hdi.fmt & HDF_JUSTIFYMASK) == HDF_RIGHT) align = DT_RIGHT;
			else if ((hdi.fmt & HDF_JUSTIFYMASK) == HDF_CENTER) align = DT_CENTER;
			memDC.DrawText(textBuf, &rcText, align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		}

		// Column divider
		if (rcItem.right > 0) {
			memDC.FillSolidRect(rcItem.right - 1, rcItem.top + 3, 1, rcItem.Height() - 6, borderClr);
		}
	}

	if (pOldFont) {
		memDC.SelectObject(pOldFont);
	}

	dc.BitBlt(0, 0, rcClient.Width(), rcClient.Height(), &memDC, 0, 0, SRCCOPY);
	memDC.SelectObject(pOldBmp);
}

//*****************************************************************************
// WinMTRTheme
//*****************************************************************************
WinMTRTheme& WinMTRTheme::Instance()
{
	static WinMTRTheme instance;
	return instance;
}

WinMTRTheme::WinMTRTheme()
	: m_darkMode(true),
	  m_win10DarkSupported(false),
	  m_hUxTheme(NULL),
	  m_hDwmApi(NULL),
	  m_fnSetWindowTheme(NULL),
	  m_fnDwmSetWindowAttribute(NULL),
	  m_fnSetPreferredAppMode(NULL),
	  m_fnAllowDarkModeForWindow(NULL),
	  m_fnFlushMenuThemes(NULL)
{
	InitSystemAPIs();
	RebuildBrushes();
}

WinMTRTheme::~WinMTRTheme()
{
	m_brBg.DeleteObject();
	m_brSurface.DeleteObject();
	if (m_hDwmApi) {
		FreeLibrary(m_hDwmApi);
	}
	if (m_hUxTheme) {
		FreeLibrary(m_hUxTheme);
	}
}

void WinMTRTheme::InitSystemAPIs()
{
	// Detect Windows 10 1903+ (build >= 18362) safely before touching ordinal uxtheme exports
	typedef LONG (WINAPI *LPFNRTLGETVERSION)(PRTL_OSVERSIONINFOW);
	HMODULE hNtdll = GetModuleHandle(_T("ntdll.dll"));
	if (hNtdll) {
		LPFNRTLGETVERSION fnRtlGetVersion = (LPFNRTLGETVERSION)GetProcAddress(hNtdll, "RtlGetVersion");
		if (fnRtlGetVersion) {
			RTL_OSVERSIONINFOW osvi;
			memset(&osvi, 0, sizeof(osvi));
			osvi.dwOSVersionInfoSize = sizeof(osvi);
			if (fnRtlGetVersion(&osvi) == 0) {
				if (osvi.dwMajorVersion > 10 || (osvi.dwMajorVersion == 10 && osvi.dwBuildNumber >= 18362)) {
					m_win10DarkSupported = true;
				}
			}
		}
	}

	m_hDwmApi = LoadLibrary(_T("dwmapi.dll"));
	if (m_hDwmApi) {
		m_fnDwmSetWindowAttribute = (LPFNDWMSETWINDOWATTRIBUTE)GetProcAddress(m_hDwmApi, "DwmSetWindowAttribute");
	}

	m_hUxTheme = LoadLibrary(_T("uxtheme.dll"));
	if (m_hUxTheme) {
		m_fnSetWindowTheme = (LPFNSETWINDOWTHEME)GetProcAddress(m_hUxTheme, "SetWindowTheme");
		if (m_win10DarkSupported) {
			m_fnAllowDarkModeForWindow = (LPFNALLOWDARKMODEFORWINDOW)GetProcAddress(m_hUxTheme, MAKEINTRESOURCEA(133));
			m_fnSetPreferredAppMode    = (LPFNSETPREFERREDAPPMODE)GetProcAddress(m_hUxTheme, MAKEINTRESOURCEA(135));
			m_fnFlushMenuThemes        = (LPFNFLUSHMENUTHEMES)GetProcAddress(m_hUxTheme, MAKEINTRESOURCEA(136));
		}
	}
}

void WinMTRTheme::RebuildBrushes()
{
	m_brBg.DeleteObject();
	m_brSurface.DeleteObject();
	m_brBg.CreateSolidBrush(BgColor());
	m_brSurface.CreateSolidBrush(SurfaceColor());
}

void WinMTRTheme::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	RebuildBrushes();

	if (m_fnSetPreferredAppMode) {
		// PreferredAppMode: 1 = AllowDark, 0 = Default
		m_fnSetPreferredAppMode(m_darkMode ? 1 : 0);
	}
	if (m_fnFlushMenuThemes) {
		m_fnFlushMenuThemes();
	}
}

void WinMTRTheme::ApplyWindowDarkFrame(HWND hWnd) const
{
	if (!hWnd || !::IsWindow(hWnd)) return;

	if (m_fnAllowDarkModeForWindow) {
		m_fnAllowDarkModeForWindow(hWnd, m_darkMode);
	}
	if (m_fnDwmSetWindowAttribute) {
		BOOL dark = m_darkMode ? TRUE : FALSE;
		if (FAILED(m_fnDwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark)))) {
			m_fnDwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1, &dark, sizeof(dark));
		}
	}
}

void WinMTRTheme::ApplyControlTheme(HWND hWnd, LPCWSTR darkTheme, LPCWSTR lightTheme) const
{
	if (!hWnd || !::IsWindow(hWnd)) return;
	if (m_fnAllowDarkModeForWindow) {
		m_fnAllowDarkModeForWindow(hWnd, m_darkMode);
	}
	if (m_fnSetWindowTheme) {
		m_fnSetWindowTheme(hWnd, m_darkMode ? darkTheme : lightTheme, NULL);
	}
}

void WinMTRTheme::StyleLinkControl(CMFCLinkCtrl &link, COLORREF bgColor) const
{
	if (!::IsWindow(link.GetSafeHwnd())) return;
	if (m_darkMode) {
		link.SetFaceColor(bgColor, FALSE);
		link.SetTextColor(LinkColor());
		link.SetTextHotColor(LinkHotColor());
	} else {
		link.SetFaceColor((COLORREF)-1, FALSE);
		link.SetTextColor((COLORREF)-1);
		link.SetTextHotColor((COLORREF)-1);
	}
	link.Invalidate(TRUE);
}

void WinMTRTheme::CleanupControlVectors(
	std::vector<WinMTRDarkButton*> &buttons,
	std::vector<WinMTRDarkGroupBox*> &groupBoxes)
{
	for (size_t i = 0; i < buttons.size(); i++) {
		if (buttons[i]) {
			if (::IsWindow(buttons[i]->GetSafeHwnd())) {
				buttons[i]->UnsubclassWindow();
			}
			delete buttons[i];
		}
	}
	buttons.clear();

	for (size_t i = 0; i < groupBoxes.size(); i++) {
		if (groupBoxes[i]) {
			if (::IsWindow(groupBoxes[i]->GetSafeHwnd())) {
				groupBoxes[i]->UnsubclassWindow();
			}
			delete groupBoxes[i];
		}
	}
	groupBoxes.clear();
}

void WinMTRTheme::ApplyDialogTheme(
	CWnd *pDlg,
	std::vector<WinMTRDarkButton*> &buttons,
	std::vector<WinMTRDarkGroupBox*> &groupBoxes,
	bool subclassControls)
{
	if (!pDlg || !::IsWindow(pDlg->m_hWnd)) return;

	ApplyWindowDarkFrame(pDlg->m_hWnd);

	if (subclassControls) {
		CleanupControlVectors(buttons, groupBoxes);

		HWND hChild = ::GetWindow(pDlg->m_hWnd, GW_CHILD);
		while (hChild) {
			TCHAR cls[64];
			cls[0] = _T('\0');
			::GetClassName(hChild, cls, 64);

			if (_tcsicmp(cls, _T("Button")) == 0) {
				if (::GetDlgCtrlID(hChild) == IDC_MFCLINK1) {
					hChild = ::GetWindow(hChild, GW_HWNDNEXT);
					continue;
				}
				DWORD style = (DWORD)::GetWindowLongPtr(hChild, GWL_STYLE);
				DWORD btnType = (style & BS_TYPEMASK);

				if (btnType == BS_PUSHBUTTON || btnType == BS_DEFPUSHBUTTON || btnType == BS_OWNERDRAW) {
					// Skip CMFCLinkCtrl (which also uses Button class internally if subclassed elsewhere)
					if (CWnd::FromHandlePermanent(hChild) == NULL) {
						WinMTRDarkButton *btn = new WinMTRDarkButton();
						if (btn->SubclassWindow(hChild)) {
							buttons.push_back(btn);
						} else {
							delete btn;
						}
					}
				} else if (btnType == BS_GROUPBOX) {
					if (CWnd::FromHandlePermanent(hChild) == NULL) {
						WinMTRDarkGroupBox *gb = new WinMTRDarkGroupBox();
						if (gb->SubclassWindow(hChild)) {
							groupBoxes.push_back(gb);
						} else {
							delete gb;
						}
					}
				} else if (btnType == BS_AUTOCHECKBOX || btnType == BS_CHECKBOX ||
				           btnType == BS_AUTORADIOBUTTON || btnType == BS_RADIOBUTTON) {
					// Clear visual style in dark mode so WM_CTLCOLORSTATIC colors text cleanly
					if (m_fnSetWindowTheme) {
						m_fnSetWindowTheme(hChild, m_darkMode ? L"" : L"Explorer", m_darkMode ? L"" : NULL);
					}
				}
			} else if (_tcsicmp(cls, _T("ComboBox")) == 0) {
				ApplyControlTheme(hChild, L"DarkMode_CFD", L"Explorer");
			} else if (_tcsicmp(cls, _T("Edit")) == 0) {
				ApplyControlTheme(hChild, L"DarkMode_Explorer", L"Explorer");
			} else if (_tcsicmp(cls, _T("SysListView32")) == 0) {
				ApplyControlTheme(hChild, L"DarkMode_Explorer", L"Explorer");
			}

			hChild = ::GetWindow(hChild, GW_HWNDNEXT);
		}
	} else {
		HWND hChild = ::GetWindow(pDlg->m_hWnd, GW_CHILD);
		while (hChild) {
			TCHAR cls[64];
			cls[0] = _T('\0');
			::GetClassName(hChild, cls, 64);

			if (_tcsicmp(cls, _T("Button")) == 0) {
				if (::GetDlgCtrlID(hChild) == IDC_MFCLINK1) {
					hChild = ::GetWindow(hChild, GW_HWNDNEXT);
					continue;
				}
				DWORD style = (DWORD)::GetWindowLongPtr(hChild, GWL_STYLE);
				DWORD btnType = (style & BS_TYPEMASK);
				if (btnType == BS_AUTOCHECKBOX || btnType == BS_CHECKBOX ||
				    btnType == BS_AUTORADIOBUTTON || btnType == BS_RADIOBUTTON) {
					if (m_fnSetWindowTheme) {
						m_fnSetWindowTheme(hChild, m_darkMode ? L"" : L"Explorer", m_darkMode ? L"" : NULL);
					}
				}
			} else if (_tcsicmp(cls, _T("ComboBox")) == 0) {
				ApplyControlTheme(hChild, L"DarkMode_CFD", L"Explorer");
			} else if (_tcsicmp(cls, _T("Edit")) == 0) {
				ApplyControlTheme(hChild, L"DarkMode_Explorer", L"Explorer");
			} else if (_tcsicmp(cls, _T("SysListView32")) == 0) {
				ApplyControlTheme(hChild, L"DarkMode_Explorer", L"Explorer");
			}
			hChild = ::GetWindow(hChild, GW_HWNDNEXT);
		}
	}

	for (size_t i = 0; i < buttons.size(); i++) {
		buttons[i]->SetDarkMode(m_darkMode);
	}
	for (size_t i = 0; i < groupBoxes.size(); i++) {
		groupBoxes[i]->SetDarkMode(m_darkMode);
	}

	pDlg->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

HBRUSH WinMTRTheme::HandleCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor, HBRUSH defaultBrush) const
{
	if (!m_darkMode) {
		return defaultBrush;
	}

	if (nCtlColor == CTLCOLOR_DLG) {
		return BgBrush();
	}

	if (nCtlColor == CTLCOLOR_EDIT || nCtlColor == CTLCOLOR_LISTBOX) {
		pDC->SetTextColor(TextColor());
		pDC->SetBkColor(SurfaceColor());
		return SurfaceBrush();
	}

	if (nCtlColor == CTLCOLOR_STATIC) {
		// Read-only CEdit controls send CTLCOLOR_STATIC in Windows
		if (pWnd && ::IsWindow(pWnd->m_hWnd)) {
			TCHAR cls[32];
			cls[0] = _T('\0');
			::GetClassName(pWnd->m_hWnd, cls, 32);
			if (_tcsicmp(cls, _T("Edit")) == 0) {
				pDC->SetTextColor(TextColor());
				pDC->SetBkColor(SurfaceColor());
				return SurfaceBrush();
			}
		}
		pDC->SetTextColor(TextColor());
		pDC->SetBkColor(BgColor());
		return BgBrush();
	}

	if (nCtlColor == CTLCOLOR_BTN) {
		pDC->SetTextColor(TextColor());
		pDC->SetBkColor(BgColor());
		return BgBrush();
	}

	return defaultBrush;
}
