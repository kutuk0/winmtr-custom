//*****************************************************************************
// FILE:            WinMTRTheme.cpp
//
// DESCRIPTION:     Dark / Light theme support and custom-styled MFC controls
//                  for WinMTR.
//*****************************************************************************

#include "WinMTRGlobal.h"
#include "WinMTRTheme.h"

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
	ON_WM_ENABLE()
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

void WinMTRDarkButton::OnEnable(BOOL bEnable)
{
	if (!bEnable) {
		m_hovered = false;
		m_tracking = false;
	}
	CButton::OnEnable(bEnable);
	if (m_darkMode) {
		Invalidate(FALSE);
	}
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
		borderClr = WinMTRTheme::Instance().AccentColor();
	}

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
// WinMTRDarkCheckBox
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkCheckBox, CButton)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_SETFOCUS()
	ON_WM_KILLFOCUS()
	ON_WM_ENABLE()
	ON_MESSAGE(BM_SETCHECK, &WinMTRDarkCheckBox::OnBmSetCheck)
END_MESSAGE_MAP()

WinMTRDarkCheckBox::WinMTRDarkCheckBox()
	: m_darkMode(false),
	  m_hovered(false),
	  m_tracking(false)
{
}

WinMTRDarkCheckBox::~WinMTRDarkCheckBox()
{
}

void WinMTRDarkCheckBox::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (::IsWindow(m_hWnd)) {
		Invalidate(TRUE);
	}
}

BOOL WinMTRDarkCheckBox::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		return TRUE;
	}
	return CButton::OnEraseBkgnd(pDC);
}

void WinMTRDarkCheckBox::OnMouseMove(UINT nFlags, CPoint point)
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

void WinMTRDarkCheckBox::OnMouseLeave()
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

void WinMTRDarkCheckBox::OnSetFocus(CWnd* pOldWnd)
{
	CButton::OnSetFocus(pOldWnd);
	if (m_darkMode) Invalidate(FALSE);
}

void WinMTRDarkCheckBox::OnKillFocus(CWnd* pNewWnd)
{
	CButton::OnKillFocus(pNewWnd);
	if (m_darkMode) Invalidate(FALSE);
}

void WinMTRDarkCheckBox::OnEnable(BOOL bEnable)
{
	if (!bEnable) {
		m_hovered = false;
		m_tracking = false;
	}
	CButton::OnEnable(bEnable);
	if (m_darkMode) Invalidate(FALSE);
}

LRESULT WinMTRDarkCheckBox::OnBmSetCheck(WPARAM wParam, LPARAM lParam)
{
	LRESULT res = Default();
	(void)wParam;
	(void)lParam;
	if (m_darkMode && ::IsWindow(m_hWnd)) {
		Invalidate(FALSE);
	}
	return res;
}

void WinMTRDarkCheckBox::OnPaint()
{
	if (!m_darkMode) {
		CButton::OnPaint();
		return;
	}

	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	dc.FillSolidRect(&rc, theme.BgColor());

	bool disabled = !IsWindowEnabled();
	bool checked = (GetCheck() == BST_CHECKED);
	bool focused = (::GetFocus() == m_hWnd);

	const int boxSize = 13;
	int boxTop = rc.top + (rc.Height() - boxSize) / 2;
	if (boxTop < rc.top) boxTop = rc.top;
	CRect rcBox(rc.left + 1, boxTop, rc.left + 1 + boxSize, boxTop + boxSize);

	COLORREF fillClr, borderClr;
	if (disabled) {
		fillClr   = theme.DisabledBgColor();
		borderClr = RGB(62, 62, 66);
	} else if (checked) {
		fillClr   = m_hovered ? RGB(24, 134, 222) : theme.AccentColor();
		borderClr = m_hovered ? RGB(70, 170, 250) : RGB(36, 145, 230);
	} else {
		fillClr   = m_hovered ? RGB(54, 54, 58) : theme.SurfaceColor();
		borderClr = m_hovered ? RGB(115, 115, 122) : theme.BorderColor();
	}

	CPen boxPen(PS_SOLID, 1, borderClr);
	CBrush boxBrush(fillClr);
	CPen *pOldPen = dc.SelectObject(&boxPen);
	CBrush *pOldBrush = dc.SelectObject(&boxBrush);
	dc.RoundRect(rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, 3, 3);
	dc.SelectObject(pOldBrush);
	dc.SelectObject(pOldPen);

	if (checked) {
		CPen checkPen(PS_SOLID, 2, disabled ? theme.MutedTextColor() : RGB(255, 255, 255));
		pOldPen = dc.SelectObject(&checkPen);
		dc.MoveTo(rcBox.left + 3, rcBox.top + 6);
		dc.LineTo(rcBox.left + 5, rcBox.top + 9);
		dc.LineTo(rcBox.left + 10, rcBox.top + 3);
		dc.SelectObject(pOldPen);
	}

	CString text;
	GetWindowText(text);
	if (!text.IsEmpty()) {
		CFont *pFont = GetFont();
		CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(disabled ? theme.MutedTextColor() : theme.TextColor());

		CRect rcText(rcBox.right + 5, rc.top, rc.right, rc.bottom);
		dc.DrawText(text, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

		if (focused && !disabled) {
			CRect rcFocus(rcText);
			dc.DrawText(text, &rcFocus, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_CALCRECT);
			rcFocus.InflateRect(1, 0);
			dc.DrawFocusRect(&rcFocus);
		}

		if (pOldFont) {
			dc.SelectObject(pOldFont);
		}
	}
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
// WinMTRDarkEdit
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkEdit, CEdit)
	ON_WM_NCPAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SETFOCUS()
	ON_WM_KILLFOCUS()
END_MESSAGE_MAP()

WinMTRDarkEdit::WinMTRDarkEdit()
	: m_darkMode(false)
{
}

WinMTRDarkEdit::~WinMTRDarkEdit()
{
}

void WinMTRDarkEdit::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (::IsWindow(m_hWnd)) {
		RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE);
	}
}

void WinMTRDarkEdit::OnNcPaint()
{
	if (!m_darkMode) {
		CEdit::OnNcPaint();
		return;
	}

	CWindowDC dc(this);
	CRect rcWin;
	GetWindowRect(&rcWin);
	CRect rcClient;
	GetClientRect(&rcClient);
	ClientToScreen(&rcClient);
	rcClient.OffsetRect(-rcWin.left, -rcWin.top);
	rcWin.OffsetRect(-rcWin.left, -rcWin.top);

	dc.ExcludeClipRect(&rcClient);

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	bool focused = (::GetFocus() == m_hWnd);
	bool readOnly = (GetStyle() & ES_READONLY) != 0;
	bool disabled = !IsWindowEnabled();

	COLORREF fillClr = disabled ? theme.DisabledBgColor() : theme.SurfaceColor();
	COLORREF borderClr = (focused && !readOnly && !disabled) ? theme.AccentColor() : theme.BorderColor();

	dc.FillSolidRect(&rcWin, fillClr);
	dc.Draw3dRect(&rcWin, borderClr, borderClr);
}

BOOL WinMTRDarkEdit::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		CRect rc;
		GetClientRect(&rc);
		const WinMTRTheme &theme = WinMTRTheme::Instance();
		pDC->FillSolidRect(&rc, IsWindowEnabled() ? theme.SurfaceColor() : theme.DisabledBgColor());
		return TRUE;
	}
	return CEdit::OnEraseBkgnd(pDC);
}

void WinMTRDarkEdit::OnSetFocus(CWnd* pOldWnd)
{
	CEdit::OnSetFocus(pOldWnd);
	if (m_darkMode) {
		RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
	}
}

void WinMTRDarkEdit::OnKillFocus(CWnd* pNewWnd)
{
	CEdit::OnKillFocus(pNewWnd);
	if (m_darkMode) {
		RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
	}
}

//*****************************************************************************
// WinMTRComboListBox
//*****************************************************************************
#ifndef WM_SYSTIMER
#define WM_SYSTIMER 0x0118
#endif
#ifndef CB_SETMINVISIBLE
#define CB_SETMINVISIBLE 0x1701
#endif

WinMTRComboListBox::WinMTRComboListBox()
	: m_wheelAccum(0),
	  m_lastWheelTick(0)
{
}

WinMTRComboListBox::~WinMTRComboListBox()
{
}

bool WinMTRComboListBox::IsCursorInClient() const
{
	if (!::IsWindow(m_hWnd)) return false;
	POINT pt;
	if (!::GetCursorPos(&pt)) return false;
	::ScreenToClient(m_hWnd, &pt);
	RECT rc;
	::GetClientRect(m_hWnd, &rc);
	return ::PtInRect(&rc, pt) != FALSE;
}

void WinMTRComboListBox::HandleWheel(int delta)
{
	if (!::IsWindow(m_hWnd) || delta == 0) return;

	// Start a fresh gesture after a pause or on direction change, so leftover
	// delta from a previous flick never "drags" the list in the wrong direction.
	DWORD now = ::GetTickCount();
	if ((now - m_lastWheelTick) > 400 || (m_wheelAccum != 0 && ((m_wheelAccum > 0) != (delta > 0)))) {
		m_wheelAccum = 0;
	}
	m_lastWheelTick = now;

	int count = (int)SendMessage(LB_GETCOUNT);
	int itemH = (int)SendMessage(LB_GETITEMHEIGHT, 0);
	CRect rc;
	GetClientRect(&rc);
	if (count <= 0 || itemH <= 0 || rc.Height() <= 0) {
		m_wheelAccum = 0;
		return;
	}

	int visible = rc.Height() / itemH;
	if (visible < 1) visible = 1;
	int maxTop = count - visible;
	if (maxTop < 0) maxTop = 0;

	UINT lines = 3;
	::SystemParametersInfo(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
	if (lines == 0) {
		m_wheelAccum = 0;
		return;
	}
	int pageLines = (visible > 1) ? (visible - 1) : 1;
	if (lines == WHEEL_PAGESCROLL || (int)lines > pageLines) {
		lines = (UINT)pageLines;
	}

	// Accumulate high-resolution (touchpad / free-spin) deltas into whole lines
	m_wheelAccum += delta;
	int steps = (m_wheelAccum * (int)lines) / WHEEL_DELTA;
	if (steps == 0) return;
	m_wheelAccum -= (steps * WHEEL_DELTA) / (int)lines;

	int top = (int)SendMessage(LB_GETTOPINDEX);
	int newTop = top - steps;
	if (newTop < 0) newTop = 0;
	if (newTop > maxTop) newTop = maxTop;

	if (newTop == top) {
		// Hit the top/bottom edge: drop any remaining inertia immediately
		m_wheelAccum = 0;
		return;
	}

	SendMessage(LB_SETTOPINDEX, (WPARAM)newTop);

	// Keep the highlighted item synced with the fully visible row under the cursor
	// without posting WM_MOUSEMOVE (which could trigger native EnsureVisible auto-scroll).
	POINT pt;
	if (::GetCursorPos(&pt)) {
		::ScreenToClient(m_hWnd, &pt);
		if (rc.PtInRect(pt)) {
			int relRow = pt.y / itemH;
			if (relRow >= 0 && relRow < visible) {
				int hoverIdx = newTop + relRow;
				if (hoverIdx >= 0 && hoverIdx < count) {
					SendMessage(LB_SETCURSEL, (WPARAM)hoverIdx);
				}
			}
		}
	}
}

LRESULT WinMTRComboListBox::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
		case WM_SHOWWINDOW:
		case WM_CAPTURECHANGED:
			m_wheelAccum = 0;
			break;

		case WM_MOUSEWHEEL:
			HandleWheel((short)HIWORD(wParam));
			return 0;

		case WM_MOUSEMOVE:
		{
			// Prevent native ComboLBox from starting runaway out-of-bounds auto-scroll
			// whenever the cursor drifts outside the item client rect. Scrollbar thumb
			// dragging uses WM_NCLBUTTONDOWN/SBTrack, and outside clicks use WM_LBUTTONDOWN.
			RECT rc;
			::GetClientRect(m_hWnd, &rc);
			POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
			if (!::PtInRect(&rc, pt)) {
				return 0;
			}
			break;
		}

		case WM_TIMER:
			// Kill any runaway auto-scroll timer immediately if not actively over items
			if (::GetKeyState(VK_LBUTTON) >= 0 || !IsCursorInClient()) {
				::KillTimer(m_hWnd, wParam);
				return 0;
			}
			break;

		case WM_SYSTIMER:
			// Suppress native system auto-scroll timer ticks
			if (::GetKeyState(VK_LBUTTON) >= 0 || !IsCursorInClient()) {
				return 0;
			}
			break;
	}

	return CWnd::WindowProc(message, wParam, lParam);
}

//*****************************************************************************
// WinMTRDarkComboBox
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkComboBox, CComboBox)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_SETFOCUS()
	ON_WM_KILLFOCUS()
	ON_WM_ENABLE()
	ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

WinMTRDarkComboBox::WinMTRDarkComboBox()
	: m_darkMode(false)
{
}

WinMTRDarkComboBox::~WinMTRDarkComboBox()
{
	if (::IsWindow(m_listBox.GetSafeHwnd())) {
		m_listBox.UnsubclassWindow();
	}
}

void WinMTRDarkComboBox::PreSubclassWindow()
{
	CComboBox::PreSubclassWindow();
	AttachListBox();
}

void WinMTRDarkComboBox::AttachListBox()
{
	if (!::IsWindow(m_hWnd) || ::IsWindow(m_listBox.GetSafeHwnd())) return;

	COMBOBOXINFO cbi;
	memset(&cbi, 0, sizeof(cbi));
	cbi.cbSize = sizeof(cbi);
	if (::GetComboBoxInfo(m_hWnd, &cbi) && cbi.hwndList && ::IsWindow(cbi.hwndList) &&
		CWnd::FromHandlePermanent(cbi.hwndList) == NULL) {
		m_listBox.SubclassWindow(cbi.hwndList);
	}
}

void WinMTRDarkComboBox::SetVisibleDropItems(int count)
{
	if (!::IsWindow(m_hWnd) || count < 1) return;

	// Common Controls v6 honours CB_SETMINVISIBLE; older versions use the window height
	::SendMessage(m_hWnd, CB_SETMINVISIBLE, (WPARAM)count, 0);

	int itemH = GetItemHeight(0);
	int editH = GetItemHeight(-1);
	if (itemH <= 0 || editH <= 0) return;

	CRect rc;
	GetWindowRect(&rc);
	int dropH = editH + 8 + itemH * count + 2;
	SetWindowPos(NULL, 0, 0, rc.Width(), dropH, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void WinMTRDarkComboBox::UpdateDroppedWidth()
{
	if (!::IsWindow(m_hWnd)) return;

	CRect rc;
	GetWindowRect(&rc);
	int maxWidth = rc.Width();

	int count = GetCount();
	if (count > 0) {
		CClientDC dc(this);
		CFont *pFont = GetFont();
		CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;

		int pad = ::GetSystemMetrics(SM_CXVSCROLL) + 16;
		CString itemText;
		for (int i = 0; i < count; i++) {
			GetLBText(i, itemText);
			CSize sz = dc.GetTextExtent(itemText);
			if (sz.cx + pad > maxWidth) {
				maxWidth = sz.cx + pad;
			}
		}

		if (pOldFont) {
			dc.SelectObject(pOldFont);
		}
	}

	if (maxWidth > 420) {
		maxWidth = 420;
	}
	SetDroppedWidth(maxWidth);
}

BOOL WinMTRDarkComboBox::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	(void)nFlags;
	(void)pt;
	// Dropped: route wheel to our bounded list scroller.
	// Closed: swallow it, so wheel / touchpad inertia never silently cycles the
	// selected host (which could land on the "Clear History" entry).
	if (GetDroppedState()) {
		AttachListBox();
		m_listBox.HandleWheel(zDelta);
	}
	return TRUE;
}

void WinMTRDarkComboBox::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (!::IsWindow(m_hWnd)) return;
	AttachListBox();

	COMBOBOXINFO cbi;
	memset(&cbi, 0, sizeof(cbi));
	cbi.cbSize = sizeof(cbi);
	if (::GetComboBoxInfo(m_hWnd, &cbi)) {
		if (cbi.hwndList && ::IsWindow(cbi.hwndList)) {
			WinMTRTheme::Instance().ApplyControlTheme(cbi.hwndList, L"DarkMode_Explorer", L"Explorer");
		}
		if (cbi.hwndItem && ::IsWindow(cbi.hwndItem)) {
			::InvalidateRect(cbi.hwndItem, NULL, TRUE);
		}
	}
	RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

BOOL WinMTRDarkComboBox::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		CRect rc;
		GetClientRect(&rc);
		const WinMTRTheme &theme = WinMTRTheme::Instance();
		pDC->FillSolidRect(&rc, IsWindowEnabled() ? theme.SurfaceColor() : theme.DisabledBgColor());
		return TRUE;
	}
	return CComboBox::OnEraseBkgnd(pDC);
}

void WinMTRDarkComboBox::OnPaint()
{
	if (!m_darkMode) {
		CComboBox::OnPaint();
		return;
	}

	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	bool disabled = !IsWindowEnabled();
	bool focused = (::GetFocus() == m_hWnd);

	COMBOBOXINFO cbi;
	memset(&cbi, 0, sizeof(cbi));
	cbi.cbSize = sizeof(cbi);
	CRect rcBtn(rc.right - 18, rc.top + 1, rc.right - 1, rc.bottom - 1);
	bool hasEditChild = false;

	if (::GetComboBoxInfo(m_hWnd, &cbi)) {
		if (cbi.hwndItem && cbi.hwndItem != m_hWnd && ::IsWindow(cbi.hwndItem)) {
			hasEditChild = true;
			if (::GetFocus() == cbi.hwndItem) {
				focused = true;
			}
			CRect rcEdit;
			::GetWindowRect(cbi.hwndItem, &rcEdit);
			ScreenToClient(&rcEdit);
			dc.ExcludeClipRect(&rcEdit);
		}
		if (cbi.rcButton.right > cbi.rcButton.left) {
			rcBtn = cbi.rcButton;
		}
	}

	COLORREF surfaceClr = disabled ? theme.DisabledBgColor() : theme.SurfaceColor();
	COLORREF borderClr  = (focused && !disabled) ? theme.AccentColor() : theme.BorderColor();
	COLORREF btnBgClr   = disabled ? theme.DisabledBgColor() : RGB(52, 52, 56);
	COLORREF arrowClr   = disabled ? theme.MutedTextColor() : theme.TextColor();

	dc.FillSolidRect(&rc, surfaceClr);
	dc.FillSolidRect(&rcBtn, btnBgClr);
	dc.FillSolidRect(rcBtn.left, rcBtn.top + 1, 1, rcBtn.Height() - 2, theme.BorderColor());

	if (!hasEditChild) {
		CString text;
		int sel = GetCurSel();
		if (sel != CB_ERR) {
			GetLBText(sel, text);
		} else {
			GetWindowText(text);
		}
		if (!text.IsEmpty()) {
			CFont *pFont = GetFont();
			CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
			dc.SetBkMode(TRANSPARENT);
			dc.SetTextColor(disabled ? theme.MutedTextColor() : theme.TextColor());

			CRect rcText(rc.left + 5, rc.top + 1, rcBtn.left - 3, rc.bottom - 1);
			dc.DrawText(text, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

			if (pOldFont) {
				dc.SelectObject(pOldFont);
			}
		}
	}

	// Draw centered dropdown chevron
	int cx = (rcBtn.left + rcBtn.right) / 2;
	int cy = (rcBtn.top + rcBtn.bottom) / 2;
	CPen arrowPen(PS_SOLID, 1, arrowClr);
	CPen *pOldPen = dc.SelectObject(&arrowPen);
	dc.MoveTo(cx - 3, cy - 1);
	dc.LineTo(cx,     cy + 2);
	dc.LineTo(cx + 4, cy - 2);
	dc.SelectObject(pOldPen);

	dc.Draw3dRect(&rc, borderClr, borderClr);
}

void WinMTRDarkComboBox::OnSetFocus(CWnd* pOldWnd)
{
	CComboBox::OnSetFocus(pOldWnd);
	if (m_darkMode) Invalidate(FALSE);
}

void WinMTRDarkComboBox::OnKillFocus(CWnd* pNewWnd)
{
	CComboBox::OnKillFocus(pNewWnd);
	if (m_darkMode) Invalidate(FALSE);
}

void WinMTRDarkComboBox::OnEnable(BOOL bEnable)
{
	CComboBox::OnEnable(bEnable);
	if (m_darkMode) {
		RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
	}
}

//*****************************************************************************
// WinMTRDarkLinkCtrl
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkLinkCtrl, CMFCLinkCtrl)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
END_MESSAGE_MAP()

WinMTRDarkLinkCtrl::WinMTRDarkLinkCtrl()
	: m_darkMode(false),
	  m_hovered(false),
	  m_tracking(false),
	  m_bgColor(RGB(30, 30, 32))
{
}

WinMTRDarkLinkCtrl::~WinMTRDarkLinkCtrl()
{
}

void WinMTRDarkLinkCtrl::SetDarkTheme(bool dark, COLORREF bgColor)
{
	m_darkMode = dark;
	m_bgColor = bgColor;
	if (::IsWindow(m_hWnd)) {
		Invalidate(TRUE);
	}
}

BOOL WinMTRDarkLinkCtrl::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		CRect rc;
		GetClientRect(&rc);
		pDC->FillSolidRect(&rc, m_bgColor);
		return TRUE;
	}
	return CMFCLinkCtrl::OnEraseBkgnd(pDC);
}

void WinMTRDarkLinkCtrl::OnMouseMove(UINT nFlags, CPoint point)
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
	CMFCLinkCtrl::OnMouseMove(nFlags, point);
}

void WinMTRDarkLinkCtrl::OnMouseLeave()
{
	m_tracking = false;
	if (m_hovered) {
		m_hovered = false;
		if (m_darkMode) {
			Invalidate(FALSE);
		}
	}
	Default();
}

void WinMTRDarkLinkCtrl::OnPaint()
{
	if (!m_darkMode) {
		CMFCLinkCtrl::OnPaint();
		return;
	}

	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);
	dc.FillSolidRect(&rc, m_bgColor);

	CString text;
	GetWindowText(text);
	if (!text.IsEmpty()) {
		CFont linkFont;
		CFont *pBaseFont = GetFont();
		LOGFONT lf;
		if (pBaseFont && pBaseFont->GetLogFont(&lf)) {
			lf.lfUnderline = TRUE;
			linkFont.CreateFontIndirect(&lf);
		}
		CFont *pOldFont = linkFont.GetSafeHandle() ? dc.SelectObject(&linkFont) : (pBaseFont ? dc.SelectObject(pBaseFont) : NULL);

		const WinMTRTheme &theme = WinMTRTheme::Instance();
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(m_hovered ? theme.LinkHotColor() : theme.LinkColor());
		dc.DrawText(text, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

		if (pOldFont) {
			dc.SelectObject(pOldFont);
		}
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
// WinMTRDarkListCtrl
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRDarkListCtrl, CListCtrl)
	ON_WM_NCPAINT()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

WinMTRDarkListCtrl::WinMTRDarkListCtrl()
	: m_darkMode(false)
{
}

WinMTRDarkListCtrl::~WinMTRDarkListCtrl()
{
}

void WinMTRDarkListCtrl::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (!::IsWindow(m_hWnd)) return;

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	SetBkColor(theme.ListBgColor());
	SetTextBkColor(theme.ListBgColor());
	SetTextColor(theme.TextColor());
	RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void WinMTRDarkListCtrl::OnNcPaint()
{
	if (!m_darkMode) {
		CListCtrl::OnNcPaint();
		return;
	}

	// Let Windows paint dark scrollbars if present, then replace light outer frame with dark 1px border
	Default();

	CWindowDC dc(this);
	CRect rcWin;
	GetWindowRect(&rcWin);
	rcWin.OffsetRect(-rcWin.left, -rcWin.top);

	COLORREF borderClr = WinMTRTheme::Instance().BorderColor();
	dc.Draw3dRect(&rcWin, borderClr, borderClr);
	if (GetExStyle() & WS_EX_CLIENTEDGE) {
		CRect rcInner(rcWin);
		rcInner.DeflateRect(1, 1);
		COLORREF bgClr = WinMTRTheme::Instance().ListBgColor();
		dc.Draw3dRect(&rcInner, bgClr, bgClr);
	}
}

BOOL WinMTRDarkListCtrl::OnEraseBkgnd(CDC* pDC)
{
	if (m_darkMode) {
		CRect rc;
		GetClientRect(&rc);
		pDC->FillSolidRect(&rc, WinMTRTheme::Instance().ListBgColor());
		return TRUE;
	}
	return CListCtrl::OnEraseBkgnd(pDC);
}

//*****************************************************************************
// WinMTRThemeControls
//*****************************************************************************
void WinMTRThemeControls::Cleanup()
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

	for (size_t i = 0; i < edits.size(); i++) {
		if (edits[i]) {
			if (::IsWindow(edits[i]->GetSafeHwnd())) {
				edits[i]->UnsubclassWindow();
			}
			delete edits[i];
		}
	}
	edits.clear();

	for (size_t i = 0; i < checkBoxes.size(); i++) {
		if (checkBoxes[i]) {
			if (::IsWindow(checkBoxes[i]->GetSafeHwnd())) {
				checkBoxes[i]->UnsubclassWindow();
			}
			delete checkBoxes[i];
		}
	}
	checkBoxes.clear();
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
	m_brDisabled.DeleteObject();
	if (m_hDwmApi) {
		FreeLibrary(m_hDwmApi);
	}
	if (m_hUxTheme) {
		FreeLibrary(m_hUxTheme);
	}
}

void WinMTRTheme::InitSystemAPIs()
{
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
	m_brDisabled.DeleteObject();
	m_brBg.CreateSolidBrush(BgColor());
	m_brSurface.CreateSolidBrush(SurfaceColor());
	m_brDisabled.CreateSolidBrush(DisabledBgColor());
}

void WinMTRTheme::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	RebuildBrushes();

	if (m_fnSetPreferredAppMode) {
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

void WinMTRTheme::StyleLinkControl(WinMTRDarkLinkCtrl &link, COLORREF bgColor) const
{
	if (!::IsWindow(link.GetSafeHwnd())) return;
	link.SetDarkTheme(m_darkMode, bgColor);
}

void WinMTRTheme::ApplyDialogTheme(CWnd *pDlg, WinMTRThemeControls &controls, bool subclassControls)
{
	if (!pDlg || !::IsWindow(pDlg->m_hWnd)) return;

	ApplyWindowDarkFrame(pDlg->m_hWnd);

	if (subclassControls) {
		controls.Cleanup();
	}

	HWND hChild = ::GetWindow(pDlg->m_hWnd, GW_CHILD);
	while (hChild) {
		TCHAR cls[64];
		cls[0] = _T('\0');
		::GetClassName(hChild, cls, 64);

		if (_tcsicmp(cls, _T("Button")) == 0) {
			if (::GetDlgCtrlID(hChild) != IDC_MFCLINK1) {
				DWORD style = (DWORD)::GetWindowLongPtr(hChild, GWL_STYLE);
				DWORD btnType = (style & BS_TYPEMASK);

				if (subclassControls && CWnd::FromHandlePermanent(hChild) == NULL) {
					if (btnType == BS_PUSHBUTTON || btnType == BS_DEFPUSHBUTTON || btnType == BS_OWNERDRAW) {
						WinMTRDarkButton *btn = new WinMTRDarkButton();
						if (btn->SubclassWindow(hChild)) {
							controls.buttons.push_back(btn);
						} else {
							delete btn;
						}
					} else if (btnType == BS_GROUPBOX) {
						WinMTRDarkGroupBox *gb = new WinMTRDarkGroupBox();
						if (gb->SubclassWindow(hChild)) {
							controls.groupBoxes.push_back(gb);
						} else {
							delete gb;
						}
					} else if (btnType == BS_AUTOCHECKBOX || btnType == BS_CHECKBOX) {
						WinMTRDarkCheckBox *cb = new WinMTRDarkCheckBox();
						if (cb->SubclassWindow(hChild)) {
							controls.checkBoxes.push_back(cb);
						} else {
							delete cb;
						}
					}
				}
			}
		} else if (_tcsicmp(cls, _T("Edit")) == 0) {
			if (subclassControls && CWnd::FromHandlePermanent(hChild) == NULL) {
				WinMTRDarkEdit *ed = new WinMTRDarkEdit();
				if (ed->SubclassWindow(hChild)) {
					controls.edits.push_back(ed);
				} else {
					delete ed;
				}
			}
		} else if (_tcsicmp(cls, _T("ComboBox")) == 0) {
			ApplyControlTheme(hChild, L"DarkMode_CFD", L"Explorer");
		} else if (_tcsicmp(cls, _T("SysListView32")) == 0) {
			ApplyControlTheme(hChild, L"DarkMode_Explorer", L"Explorer");
		}

		hChild = ::GetWindow(hChild, GW_HWNDNEXT);
	}

	for (size_t i = 0; i < controls.buttons.size(); i++) {
		controls.buttons[i]->SetDarkMode(m_darkMode);
	}
	for (size_t i = 0; i < controls.groupBoxes.size(); i++) {
		controls.groupBoxes[i]->SetDarkMode(m_darkMode);
	}
	for (size_t i = 0; i < controls.edits.size(); i++) {
		controls.edits[i]->SetDarkMode(m_darkMode);
	}
	for (size_t i = 0; i < controls.checkBoxes.size(); i++) {
		controls.checkBoxes[i]->SetDarkMode(m_darkMode);
	}

	pDlg->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

BOOL WinMTRTheme::HandleEraseBkgnd(CWnd *pDlg, CDC *pDC) const
{
	if (!m_darkMode || !pDlg || !pDC) {
		return FALSE;
	}
	CRect rc;
	pDlg->GetClientRect(&rc);
	pDC->FillSolidRect(&rc, BgColor());
	return TRUE;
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
		bool disabled = (pWnd && ::IsWindow(pWnd->m_hWnd) && !pWnd->IsWindowEnabled());
		pDC->SetBkMode(OPAQUE);
		pDC->SetTextColor(disabled ? MutedTextColor() : TextColor());
		pDC->SetBkColor(disabled ? DisabledBgColor() : SurfaceColor());
		return disabled ? DisabledBrush() : SurfaceBrush();
	}

	if (nCtlColor == CTLCOLOR_STATIC) {
		// Read-only or disabled CEdit controls send CTLCOLOR_STATIC in Windows
		if (pWnd && ::IsWindow(pWnd->m_hWnd)) {
			TCHAR cls[32];
			cls[0] = _T('\0');
			::GetClassName(pWnd->m_hWnd, cls, 32);
			if (_tcsicmp(cls, _T("Edit")) == 0) {
				bool disabled = !pWnd->IsWindowEnabled();
				pDC->SetBkMode(OPAQUE);
				pDC->SetTextColor(disabled ? MutedTextColor() : TextColor());
				pDC->SetBkColor(disabled ? DisabledBgColor() : SurfaceColor());
				return disabled ? DisabledBrush() : SurfaceBrush();
			}
		}
		pDC->SetBkMode(OPAQUE);
		pDC->SetTextColor(TextColor());
		pDC->SetBkColor(BgColor());
		return BgBrush();
	}

	if (nCtlColor == CTLCOLOR_BTN) {
		pDC->SetBkMode(OPAQUE);
		pDC->SetTextColor(TextColor());
		pDC->SetBkColor(BgColor());
		return BgBrush();
	}

	return defaultBrush;
}
