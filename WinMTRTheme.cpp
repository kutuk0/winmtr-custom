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
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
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
	  m_danger(false),
	  m_styleCaptured(false),
	  m_originalType(BS_PUSHBUTTON)
{
}

WinMTRDarkButton::~WinMTRDarkButton()
{
}

void WinMTRDarkButton::CaptureOriginalStyle()
{
	if (!m_styleCaptured && ::IsWindow(m_hWnd)) {
		DWORD st = GetStyle();
		m_originalType = (st & BS_TYPEMASK);
		m_isDefault = (m_originalType == BS_DEFPUSHBUTTON);
		m_styleCaptured = true;
	}
}

void WinMTRDarkButton::PreSubclassWindow()
{
	CButton::PreSubclassWindow();
	CaptureOriginalStyle();
	if (::IsWindow(m_hWnd)) {
		ModifyStyle(BS_TYPEMASK, BS_OWNERDRAW);
	}
}

void WinMTRDarkButton::SetDarkMode(bool dark)
{
	m_darkMode = dark;
	if (!::IsWindow(m_hWnd)) return;

	CaptureOriginalStyle();
	ModifyStyle(BS_TYPEMASK, BS_OWNERDRAW);
	Invalidate(FALSE);
}

void WinMTRDarkButton::SetDangerStyle(bool danger)
{
	if (m_danger == danger) return;
	m_danger = danger;
	if (::IsWindow(m_hWnd)) {
		Invalidate(FALSE);
	}
}

void WinMTRDarkButton::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_tracking) {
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
		Invalidate(FALSE);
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
	Invalidate(FALSE);
}

UINT WinMTRDarkButton::OnGetDlgCode()
{
	return DLGC_BUTTON | (m_isDefault ? DLGC_DEFPUSHBUTTON : DLGC_UNDEFPUSHBUTTON);
}

BOOL WinMTRDarkButton::OnEraseBkgnd(CDC* pDC)
{
	(void)pDC;
	return TRUE;
}

LRESULT WinMTRDarkButton::OnBmSetStyle(WPARAM wParam, LPARAM lParam)
{
	DWORD styleType = (DWORD)(wParam & BS_TYPEMASK);
	if (styleType == BS_DEFPUSHBUTTON || styleType == BS_PUSHBUTTON) {
		m_isDefault = (styleType == BS_DEFPUSHBUTTON);
	}
	if (lParam) {
		Invalidate(FALSE);
	}
	return 0;
}

void WinMTRDarkButton::DrawItem(LPDRAWITEMSTRUCT lpDIS)
{
	CDC dc;
	dc.Attach(lpDIS->hDC);

	CRect rc(lpDIS->rcItem);
	if (rc.Width() <= 0 || rc.Height() <= 0) {
		dc.Detach();
		return;
	}

	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap bmp;
	bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
	CBitmap *pOldBmp = memDC.SelectObject(&bmp);

	CRect rcLocal(0, 0, rc.Width(), rc.Height());
	const WinMTRTheme &theme = WinMTRTheme::Instance();

	bool disabled = (lpDIS->itemState & ODS_DISABLED) != 0;
	bool pressed  = (lpDIS->itemState & ODS_SELECTED) != 0;
	bool focused  = (lpDIS->itemState & ODS_FOCUS) != 0;
	bool noFocus  = (lpDIS->itemState & ODS_NOFOCUSRECT) != 0;
	bool noAccel  = (lpDIS->itemState & ODS_NOACCEL) != 0;

	COLORREF fillClr, borderClr, textClr;
	if (disabled) {
		fillClr   = theme.DisabledBgColor();
		borderClr = theme.SubtleBorderColor();
		textClr   = theme.MutedTextColor();
	} else if (m_danger) {
		if (pressed) {
			fillClr   = theme.DangerPressColor();
			borderClr = theme.DangerPressColor();
		} else if (m_hovered) {
			fillClr   = theme.DangerHoverColor();
			borderClr = theme.DangerHoverColor();
		} else {
			fillClr   = theme.DangerColor();
			borderClr = theme.DangerColor();
		}
		textClr = RGB(255, 255, 255);
	} else if (m_isDefault) {
		if (pressed) {
			fillClr   = theme.AccentPressColor();
			borderClr = theme.AccentPressColor();
		} else if (m_hovered) {
			fillClr   = theme.AccentHoverColor();
			borderClr = theme.AccentHoverColor();
		} else {
			fillClr   = theme.AccentColor();
			borderClr = theme.AccentColor();
		}
		textClr = RGB(255, 255, 255);
	} else {
		if (pressed) {
			fillClr   = theme.SurfacePressColor();
			borderClr = theme.BorderColor();
		} else if (m_hovered) {
			fillClr   = theme.SurfaceHoverColor();
			borderClr = theme.BorderColor();
		} else {
			fillClr   = theme.SurfaceColor();
			borderClr = theme.BorderColor();
		}
		textClr = theme.TextColor();
	}

	if (focused && !disabled && !m_isDefault && !m_danger) {
		borderClr = theme.AccentColor();
	}

	memDC.FillSolidRect(&rcLocal, theme.BgColor());

	int radius = WinMTRTheme::ScaleDpi(m_hWnd, 6);
	CPen pen(PS_SOLID, 1, borderClr);
	CBrush brush(fillClr);
	CPen *pOldPen = memDC.SelectObject(&pen);
	CBrush *pOldBrush = memDC.SelectObject(&brush);

	memDC.RoundRect(rcLocal.left, rcLocal.top, rcLocal.right, rcLocal.bottom, radius, radius);

	if (focused && !noFocus && !disabled && (m_isDefault || m_danger)) {
		CRect rcFocus(rcLocal);
		rcFocus.DeflateRect(2, 2);
		CPen focusPen(PS_SOLID, 1, RGB(255, 255, 255));
		memDC.SelectObject(&focusPen);
		memDC.SelectStockObject(NULL_BRUSH);
		int innerR = (radius > 2) ? (radius - 2) : radius;
		memDC.RoundRect(rcFocus.left, rcFocus.top, rcFocus.right, rcFocus.bottom, innerR, innerR);
		memDC.SelectObject(&pen);
	}

	memDC.SelectObject(pOldBrush);
	memDC.SelectObject(pOldPen);

	CString text;
	GetWindowText(text);
	if (!text.IsEmpty()) {
		CFont *pFont = GetFont();
		CFont *pOldFont = pFont ? memDC.SelectObject(pFont) : NULL;
		memDC.SetBkMode(TRANSPARENT);
		memDC.SetTextColor(textClr);

		CRect rcText(rcLocal);
		int padH = WinMTRTheme::ScaleDpi(m_hWnd, 6);
		rcText.DeflateRect(padH, 2);
		if (pressed) {
			rcText.OffsetRect(0, 1);
		}
		UINT fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
		if (noAccel) {
			fmt |= DT_HIDEPREFIX;
		}
		memDC.DrawText(text, &rcText, fmt);

		if (pOldFont) {
			memDC.SelectObject(pOldFont);
		}
	}

	dc.BitBlt(rc.left, rc.top, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
	memDC.SelectObject(pOldBmp);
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
	ON_MESSAGE(BM_SETSTATE, &WinMTRDarkCheckBox::OnBmSetState)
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
	(void)pDC;
	return TRUE;
}

void WinMTRDarkCheckBox::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_tracking) {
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
		Invalidate(FALSE);
	}
	CButton::OnMouseLeave();
}

void WinMTRDarkCheckBox::OnSetFocus(CWnd* pOldWnd)
{
	BOOL wasVisible = (GetStyle() & WS_VISIBLE) != 0;
	if (wasVisible) DefWindowProc(WM_SETREDRAW, FALSE, 0);
	CButton::OnSetFocus(pOldWnd);
	if (wasVisible) DefWindowProc(WM_SETREDRAW, TRUE, 0);
	Invalidate(FALSE);
}

void WinMTRDarkCheckBox::OnKillFocus(CWnd* pNewWnd)
{
	BOOL wasVisible = (GetStyle() & WS_VISIBLE) != 0;
	if (wasVisible) DefWindowProc(WM_SETREDRAW, FALSE, 0);
	CButton::OnKillFocus(pNewWnd);
	if (wasVisible) DefWindowProc(WM_SETREDRAW, TRUE, 0);
	Invalidate(FALSE);
}

void WinMTRDarkCheckBox::OnEnable(BOOL bEnable)
{
	if (!bEnable) {
		m_hovered = false;
		m_tracking = false;
	}
	BOOL wasVisible = (GetStyle() & WS_VISIBLE) != 0;
	if (wasVisible) DefWindowProc(WM_SETREDRAW, FALSE, 0);
	CButton::OnEnable(bEnable);
	if (wasVisible) DefWindowProc(WM_SETREDRAW, TRUE, 0);
	Invalidate(FALSE);
}

LRESULT WinMTRDarkCheckBox::OnBmSetCheck(WPARAM wParam, LPARAM lParam)
{
	(void)wParam;
	(void)lParam;
	BOOL wasVisible = (GetStyle() & WS_VISIBLE) != 0;
	if (wasVisible) DefWindowProc(WM_SETREDRAW, FALSE, 0);
	LRESULT res = Default();
	if (wasVisible && ::IsWindow(m_hWnd)) {
		DefWindowProc(WM_SETREDRAW, TRUE, 0);
		Invalidate(FALSE);
	}
	return res;
}

LRESULT WinMTRDarkCheckBox::OnBmSetState(WPARAM wParam, LPARAM lParam)
{
	(void)wParam;
	(void)lParam;
	BOOL wasVisible = (GetStyle() & WS_VISIBLE) != 0;
	if (wasVisible) DefWindowProc(WM_SETREDRAW, FALSE, 0);
	LRESULT res = Default();
	if (wasVisible && ::IsWindow(m_hWnd)) {
		DefWindowProc(WM_SETREDRAW, TRUE, 0);
		Invalidate(FALSE);
	}
	return res;
}

void WinMTRDarkCheckBox::OnPaint()
{
	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	dc.FillSolidRect(&rc, theme.BgColor());

	bool disabled = !IsWindowEnabled();
	bool checked = (GetCheck() == BST_CHECKED);
	bool focused = (::GetFocus() == m_hWnd);

	int boxSize = WinMTRTheme::ScaleDpi(m_hWnd, 15);
	if (boxSize > rc.Height()) boxSize = rc.Height();
	int boxTop = rc.top + (rc.Height() - boxSize) / 2;
	if (boxTop < rc.top) boxTop = rc.top;
	CRect rcBox(rc.left + 1, boxTop, rc.left + 1 + boxSize, boxTop + boxSize);

	COLORREF fillClr, borderClr;
	if (disabled) {
		fillClr   = theme.DisabledBgColor();
		borderClr = theme.SubtleBorderColor();
	} else if (checked) {
		fillClr   = m_hovered ? theme.AccentHoverColor() : theme.AccentColor();
		borderClr = fillClr;
	} else {
		fillClr   = m_hovered ? theme.SurfaceHoverColor() : theme.SurfaceColor();
		borderClr = m_hovered ? theme.AccentColor() : theme.BorderColor();
	}

	int radius = WinMTRTheme::ScaleDpi(m_hWnd, 4);
	CPen boxPen(PS_SOLID, 1, borderClr);
	CBrush boxBrush(fillClr);
	CPen *pOldPen = dc.SelectObject(&boxPen);
	CBrush *pOldBrush = dc.SelectObject(&boxBrush);
	dc.RoundRect(rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, radius, radius);
	dc.SelectObject(pOldBrush);
	dc.SelectObject(pOldPen);

	if (checked) {
		int penW = WinMTRTheme::ScaleDpi(m_hWnd, 2);
		if (penW < 1) penW = 1;
		CPen checkPen(PS_SOLID, penW, disabled ? theme.MutedTextColor() : RGB(255, 255, 255));
		pOldPen = dc.SelectObject(&checkPen);
		int x1 = rcBox.left + (boxSize * 22) / 100;
		int y1 = rcBox.top + (boxSize * 50) / 100;
		int x2 = rcBox.left + (boxSize * 42) / 100;
		int y2 = rcBox.top + (boxSize * 72) / 100;
		int x3 = rcBox.left + (boxSize * 78) / 100;
		int y3 = rcBox.top + (boxSize * 28) / 100;
		dc.MoveTo(x1, y1);
		dc.LineTo(x2, y2);
		dc.LineTo(x3, y3);
		dc.SelectObject(pOldPen);
	}

	CString text;
	GetWindowText(text);
	if (!text.IsEmpty()) {
		CFont *pFont = GetFont();
		CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(disabled ? theme.MutedTextColor() : theme.TextColor());

		int textGap = WinMTRTheme::ScaleDpi(m_hWnd, 6);
		CRect rcText(rcBox.right + textGap, rc.top, rc.right, rc.bottom);
		dc.DrawText(text, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

		if (focused && !disabled) {
			CRect rcFocus(rcText);
			dc.DrawText(text, &rcFocus, DT_LEFT | DT_SINGLELINE | DT_CALCRECT);
			int textH = rcFocus.Height();
			int topY = rcText.top + (rcText.Height() - textH) / 2;
			rcFocus.top = topY;
			rcFocus.bottom = topY + textH;
			rcFocus.InflateRect(2, 1);
			if (rcFocus.top < rc.top) rcFocus.top = rc.top;
			if (rcFocus.bottom > rc.bottom) rcFocus.bottom = rc.bottom;
			if (rcFocus.right > rc.right) rcFocus.right = rc.right;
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
	if (pDC) {
		CRect rc;
		GetClientRect(&rc);
		pDC->FillSolidRect(&rc, WinMTRTheme::Instance().BgColor());
	}
	return TRUE;
}

void WinMTRDarkGroupBox::OnPaint()
{
	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);
	if (rc.Width() <= 0 || rc.Height() <= 0) {
		return;
	}

	const WinMTRTheme &theme = WinMTRTheme::Instance();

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

	CRect rcBorder(rc.left, rc.top + topOffset, rc.right, rc.bottom);
	int radius = WinMTRTheme::ScaleDpi(m_hWnd, 6);
	CPen pen(PS_SOLID, 1, theme.BorderColor());
	CPen *pOldPen = dc.SelectObject(&pen);
	HGDIOBJ pOldBrush = dc.SelectStockObject(NULL_BRUSH);

	dc.RoundRect(rcBorder.left, rcBorder.top, rcBorder.right, rcBorder.bottom, radius, radius);

	dc.SelectObject(pOldBrush);
	dc.SelectObject(pOldPen);

	if (!text.IsEmpty()) {
		int pad = WinMTRTheme::ScaleDpi(m_hWnd, 8);
		CRect rcText(rc.left + pad, rc.top, rc.left + pad + textSize.cx + 8, rc.top + textSize.cy);
		dc.FillSolidRect(&rcText, theme.BgColor());
		dc.SetBkMode(TRANSPARENT);
		dc.SetTextColor(theme.MutedTextColor());
		rcText.left += 4;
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
	CRect rc;
	GetClientRect(&rc);
	const WinMTRTheme &theme = WinMTRTheme::Instance();
	pDC->FillSolidRect(&rc, IsWindowEnabled() ? theme.SurfaceColor() : theme.DisabledBgColor());
	return TRUE;
}

void WinMTRDarkEdit::OnSetFocus(CWnd* pOldWnd)
{
	CEdit::OnSetFocus(pOldWnd);
	RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

void WinMTRDarkEdit::OnKillFocus(CWnd* pNewWnd)
{
	CEdit::OnKillFocus(pNewWnd);
	RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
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
		case WM_ERASEBKGND:
		{
			HDC hdc = (HDC)wParam;
			if (hdc) {
				RECT rc;
				::GetClientRect(m_hWnd, &rc);
				HBRUSH hbr = ::CreateSolidBrush(WinMTRTheme::Instance().SurfaceColor());
				::FillRect(hdc, &rc, hbr);
				::DeleteObject(hbr);
			}
			return 1;
		}

		case WM_NCPAINT:
		{
			LRESULT res = CWnd::WindowProc(message, wParam, lParam);
			HDC hdc = ::GetWindowDC(m_hWnd);
			if (hdc) {
				RECT rcWin;
				::GetWindowRect(m_hWnd, &rcWin);
				::OffsetRect(&rcWin, -rcWin.left, -rcWin.top);
				HBRUSH hbr = ::CreateSolidBrush(WinMTRTheme::Instance().BorderColor());
				::FrameRect(hdc, &rcWin, hbr);
				::DeleteObject(hbr);
				::ReleaseDC(m_hWnd, hdc);
			}
			return res;
		}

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
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_SETFOCUS()
	ON_WM_KILLFOCUS()
	ON_WM_ENABLE()
	ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

WinMTRDarkComboBox::WinMTRDarkComboBox()
	: m_darkMode(false),
	  m_hovered(false),
	  m_tracking(false)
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
	int editH = WinMTRTheme::ScaleDpi(m_hWnd, 20);
	if (editH > 0) {
		SetItemHeight(-1, editH);
	}
	int itemH = WinMTRTheme::ScaleDpi(m_hWnd, 22);
	if (itemH > 0) {
		SetItemHeight(0, itemH);
	}
}

void WinMTRDarkComboBox::MeasureItem(LPMEASUREITEMSTRUCT lpMIS)
{
	if (!lpMIS) return;
	int itemH = WinMTRTheme::ScaleDpi(m_hWnd, 22);
	lpMIS->itemHeight = (UINT)(itemH > 16 ? itemH : 16);
}

void WinMTRDarkComboBox::DrawItem(LPDRAWITEMSTRUCT lpDIS)
{
	if (!lpDIS || !lpDIS->hDC) return;

	CDC dc;
	dc.Attach(lpDIS->hDC);

	CRect rc(lpDIS->rcItem);
	const WinMTRTheme &theme = WinMTRTheme::Instance();
	bool disabled = (lpDIS->itemState & ODS_DISABLED) != 0;
	bool selected = (lpDIS->itemState & ODS_SELECTED) != 0;
	bool inEdit   = (lpDIS->itemState & ODS_COMBOBOXEDIT) != 0;

	COLORREF bgClr = disabled ? theme.DisabledBgColor() : theme.SurfaceColor();
	COLORREF fgClr = disabled ? theme.MutedTextColor() : theme.TextColor();

	if (!disabled && selected && !inEdit) {
		bgClr = theme.ComboHoverBgColor();
		fgClr = theme.ComboHoverTextColor();
	}

	dc.FillSolidRect(&rc, bgClr);

	if (lpDIS->itemID != (UINT)-1 && (int)lpDIS->itemID >= 0 && (int)lpDIS->itemID < GetCount()) {
		CString text;
		GetLBText((int)lpDIS->itemID, text);
		if (!text.IsEmpty()) {
			CFont *pFont = GetFont();
			CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
			dc.SetBkMode(TRANSPARENT);
			dc.SetTextColor(fgClr);

			CRect rcText(rc);
			int padH = WinMTRTheme::ScaleDpi(m_hWnd, 8);
			rcText.DeflateRect(padH, 0);
			dc.DrawText(text, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

			if (pOldFont) {
				dc.SelectObject(pOldFont);
			}
		}
	}

	dc.Detach();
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

		int pad = ::GetSystemMetrics(SM_CXVSCROLL) + WinMTRTheme::ScaleDpi(m_hWnd, 16);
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

	int capWidth = WinMTRTheme::ScaleDpi(m_hWnd, 460);
	if (maxWidth > capWidth) {
		maxWidth = capWidth;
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

	int editH = WinMTRTheme::ScaleDpi(m_hWnd, 20);
	if (editH > 0) {
		SetItemHeight(-1, editH);
	}
	int itemH = WinMTRTheme::ScaleDpi(m_hWnd, 22);
	if (itemH > 0) {
		SetItemHeight(0, itemH);
	}

	WinMTRTheme::Instance().ApplyControlTheme(m_hWnd, L"", L"");

	COMBOBOXINFO cbi;
	memset(&cbi, 0, sizeof(cbi));
	cbi.cbSize = sizeof(cbi);
	if (::GetComboBoxInfo(m_hWnd, &cbi)) {
		if (cbi.hwndList && ::IsWindow(cbi.hwndList)) {
			WinMTRTheme::Instance().ApplyControlTheme(cbi.hwndList, L"DarkMode_Explorer", L"Explorer");
			::InvalidateRect(cbi.hwndList, NULL, TRUE);
		}
		if (cbi.hwndItem && ::IsWindow(cbi.hwndItem)) {
			::InvalidateRect(cbi.hwndItem, NULL, TRUE);
		}
	}
	RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

BOOL WinMTRDarkComboBox::OnEraseBkgnd(CDC* pDC)
{
	CRect rc;
	GetClientRect(&rc);
	const WinMTRTheme &theme = WinMTRTheme::Instance();
	pDC->FillSolidRect(&rc, IsWindowEnabled() ? theme.SurfaceColor() : theme.DisabledBgColor());
	return TRUE;
}

void WinMTRDarkComboBox::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_tracking) {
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
	CComboBox::OnMouseMove(nFlags, point);
}

void WinMTRDarkComboBox::OnMouseLeave()
{
	m_tracking = false;
	if (m_hovered) {
		m_hovered = false;
		Invalidate(FALSE);
	}
	CComboBox::OnMouseLeave();
}

void WinMTRDarkComboBox::OnPaint()
{
	CPaintDC dc(this);
	CRect rc;
	GetClientRect(&rc);

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	bool disabled = !IsWindowEnabled();
	bool focused = (::GetFocus() == m_hWnd);

	COMBOBOXINFO cbi;
	memset(&cbi, 0, sizeof(cbi));
	cbi.cbSize = sizeof(cbi);
	int defaultBtnW = WinMTRTheme::ScaleDpi(m_hWnd, 18);
	CRect rcBtn(rc.right - defaultBtnW, rc.top + 1, rc.right - 1, rc.bottom - 1);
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
	COLORREF borderClr  = theme.BorderColor();
	if (!disabled) {
		if (focused) {
			borderClr = theme.AccentColor();
		} else if (m_hovered) {
			borderClr = theme.MutedTextColor();
		}
	}
	COLORREF btnBgClr   = disabled ? theme.DisabledBgColor()
	                               : (m_hovered ? theme.SurfaceHoverColor() : theme.SurfaceColor());
	COLORREF arrowClr   = disabled ? theme.MutedTextColor() : theme.TextColor();

	dc.FillSolidRect(&rc, surfaceClr);
	dc.FillSolidRect(&rcBtn, btnBgClr);
	dc.FillSolidRect(rcBtn.left, rcBtn.top + 2, 1, rcBtn.Height() - 4, theme.SubtleBorderColor());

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

			int pad = WinMTRTheme::ScaleDpi(m_hWnd, 6);
			CRect rcText(rc.left + pad, rc.top + 1, rcBtn.left - 3, rc.bottom - 1);
			dc.DrawText(text, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

			if (pOldFont) {
				dc.SelectObject(pOldFont);
			}
		}
	}

	// Draw centered dropdown chevron
	int cx = (rcBtn.left + rcBtn.right) / 2;
	int cy = (rcBtn.top + rcBtn.bottom) / 2;
	int dx = WinMTRTheme::ScaleDpi(m_hWnd, 3);
	int dy = WinMTRTheme::ScaleDpi(m_hWnd, 2);
	if (dx < 2) dx = 2;
	if (dy < 1) dy = 1;
	CPen arrowPen(PS_SOLID, 1, arrowClr);
	CPen *pOldPen = dc.SelectObject(&arrowPen);
	dc.MoveTo(cx - dx, cy - dy / 2);
	dc.LineTo(cx,      cy + dy);
	dc.LineTo(cx + dx + 1, cy - dy / 2 - 1);
	dc.SelectObject(pOldPen);

	dc.Draw3dRect(&rc, borderClr, borderClr);
}

void WinMTRDarkComboBox::OnSetFocus(CWnd* pOldWnd)
{
	CComboBox::OnSetFocus(pOldWnd);
	Invalidate(FALSE);
}

void WinMTRDarkComboBox::OnKillFocus(CWnd* pNewWnd)
{
	CComboBox::OnKillFocus(pNewWnd);
	Invalidate(FALSE);
}

void WinMTRDarkComboBox::OnEnable(BOOL bEnable)
{
	if (!bEnable) {
		m_hovered = false;
		m_tracking = false;
	}
	CComboBox::OnEnable(bEnable);
	RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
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
	  m_bgColor(RGB(24, 24, 27))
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
	if (pDC) {
		CRect rc;
		GetClientRect(&rc);
		pDC->FillSolidRect(&rc, m_bgColor);
	}
	return TRUE;
}

void WinMTRDarkLinkCtrl::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_tracking) {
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
		Invalidate(FALSE);
	}
	Default();
}

void WinMTRDarkLinkCtrl::OnPaint()
{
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
		if (m_hovered && pBaseFont && pBaseFont->GetLogFont(&lf)) {
			lf.lfUnderline = TRUE;
			linkFont.CreateFontIndirect(&lf);
		}
		CFont *pOldFont = linkFont.GetSafeHandle()
			? dc.SelectObject(&linkFont)
			: (pBaseFont ? dc.SelectObject(pBaseFont) : NULL);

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
	(void)pDC;
	return TRUE;
}

void WinMTRDarkHeaderCtrl::OnPaint()
{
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

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	const COLORREF bgClr = theme.HeaderBgColor();
	const COLORREF borderClr = theme.BorderColor();
	const COLORREF sepClr = theme.SubtleBorderColor();
	const COLORREF textClr = theme.TextColor();

	memDC.FillSolidRect(&rcClient, bgClr);
	memDC.FillSolidRect(rcClient.left, rcClient.bottom - 1, rcClient.Width(), 1, borderClr);

	CFont *pFont = GetFont();
	CFont *pOldFont = pFont ? memDC.SelectObject(pFont) : NULL;
	memDC.SetBkMode(TRANSPARENT);
	memDC.SetTextColor(textClr);

	int padH = WinMTRTheme::ScaleDpi(m_hWnd, 6);
	int sepInset = WinMTRTheme::ScaleDpi(m_hWnd, 5);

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
			rcText.DeflateRect(padH, 0);
			UINT align = DT_LEFT;
			if ((hdi.fmt & HDF_JUSTIFYMASK) == HDF_RIGHT) align = DT_RIGHT;
			else if ((hdi.fmt & HDF_JUSTIFYMASK) == HDF_CENTER) align = DT_CENTER;
			memDC.DrawText(textBuf, &rcText, align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		}

		if (rcItem.right > 0 && rcItem.Height() > sepInset * 2) {
			memDC.FillSolidRect(rcItem.right - 1, rcItem.top + sepInset, 1, rcItem.Height() - sepInset * 2, sepClr);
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
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_SETFOCUS()
	ON_WM_KILLFOCUS()
END_MESSAGE_MAP()

WinMTRDarkListCtrl::WinMTRDarkListCtrl()
	: m_darkMode(false),
	  m_hotItem(-1),
	  m_tracking(false)
{
}

WinMTRDarkListCtrl::~WinMTRDarkListCtrl()
{
}

LRESULT WinMTRDarkListCtrl::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == LVM_DELETEALLITEMS) {
		m_hotItem = -1;
	} else if (message == LVM_DELETEITEM && (int)wParam == m_hotItem) {
		m_hotItem = -1;
	}
	return CListCtrl::WindowProc(message, wParam, lParam);
}

void WinMTRDarkListCtrl::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_tracking) {
		TRACKMOUSEEVENT tme;
		tme.cbSize = sizeof(tme);
		tme.dwFlags = TME_LEAVE;
		tme.hwndTrack = m_hWnd;
		tme.dwHoverTime = 0;
		if (::TrackMouseEvent(&tme)) {
			m_tracking = true;
		}
	}

	LVHITTESTINFO hti;
	memset(&hti, 0, sizeof(hti));
	hti.pt = point;
	int hit = HitTest(&hti);
	if (hit != m_hotItem) {
		int prevHot = m_hotItem;
		m_hotItem = hit;
		if (prevHot >= 0 && prevHot < GetItemCount()) {
			RedrawItems(prevHot, prevHot);
		}
		if (m_hotItem >= 0 && m_hotItem < GetItemCount()) {
			RedrawItems(m_hotItem, m_hotItem);
		}
	}

	CListCtrl::OnMouseMove(nFlags, point);
}

void WinMTRDarkListCtrl::OnMouseLeave()
{
	m_tracking = false;
	if (m_hotItem >= 0) {
		int prevHot = m_hotItem;
		m_hotItem = -1;
		if (prevHot < GetItemCount()) {
			RedrawItems(prevHot, prevHot);
		}
	}
	CListCtrl::OnMouseLeave();
}

void WinMTRDarkListCtrl::OnSetFocus(CWnd* pOldWnd)
{
	CListCtrl::OnSetFocus(pOldWnd);
	Invalidate(FALSE);
}

void WinMTRDarkListCtrl::OnKillFocus(CWnd* pNewWnd)
{
	CListCtrl::OnKillFocus(pNewWnd);
	Invalidate(FALSE);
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
	// Let Windows paint scrollbars if present, then replace outer frame with clean 1px border
	Default();

	CWindowDC dc(this);
	CRect rcWin;
	GetWindowRect(&rcWin);
	rcWin.OffsetRect(-rcWin.left, -rcWin.top);

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	COLORREF borderClr = theme.BorderColor();
	dc.Draw3dRect(&rcWin, borderClr, borderClr);
	if (GetExStyle() & WS_EX_CLIENTEDGE) {
		CRect rcInner(rcWin);
		rcInner.DeflateRect(1, 1);
		COLORREF bgClr = theme.ListBgColor();
		dc.Draw3dRect(&rcInner, bgClr, bgClr);
	}
}

BOOL WinMTRDarkListCtrl::OnEraseBkgnd(CDC* pDC)
{
	CRect rc;
	GetClientRect(&rc);
	pDC->FillSolidRect(&rc, WinMTRTheme::Instance().ListBgColor());
	return TRUE;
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

int WinMTRTheme::ScaleDpi(HWND hWnd, int px)
{
	UINT dpi = 96;
	WinMTRTheme &inst = Instance();
	if (inst.m_fnGetDpiForWindow && hWnd && ::IsWindow(hWnd)) {
		UINT winDpi = inst.m_fnGetDpiForWindow(hWnd);
		if (winDpi > 0) {
			dpi = winDpi;
		}
	} else {
		HDC hdc = ::GetDC(NULL);
		if (hdc) {
			int sysDpi = ::GetDeviceCaps(hdc, LOGPIXELSX);
			if (sysDpi > 0) {
				dpi = (UINT)sysDpi;
			}
			::ReleaseDC(NULL, hdc);
		}
	}
	return ::MulDiv(px, (int)dpi, 96);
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
	  m_fnFlushMenuThemes(NULL),
	  m_fnGetDpiForWindow(NULL)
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

	HMODULE hUser32 = GetModuleHandle(_T("user32.dll"));
	if (hUser32) {
		m_fnGetDpiForWindow = (LPFNGETDPIFORWINDOW)GetProcAddress(hUser32, "GetDpiForWindow");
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
		// PreferredAppMode: 2 = ForceDark, 3 = ForceLight (independent of Windows OS theme)
		m_fnSetPreferredAppMode(m_darkMode ? 2 : 3);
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
		COLORREF captionClr = BgColor();
		COLORREF textClr = TextColor();
		m_fnDwmSetWindowAttribute(hWnd, DWMWA_CAPTION_COLOR, &captionClr, sizeof(captionClr));
		m_fnDwmSetWindowAttribute(hWnd, DWMWA_TEXT_COLOR, &textClr, sizeof(textClr));
	}
	::SetWindowPos(hWnd, NULL, 0, 0, 0, 0,
		SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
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
	::SetWindowPos(hWnd, NULL, 0, 0, 0, 0,
		SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

void WinMTRTheme::StyleLinkControl(WinMTRDarkLinkCtrl &link, COLORREF bgColor) const
{
	if (!::IsWindow(link.GetSafeHwnd())) return;
	link.SetDarkTheme(m_darkMode, bgColor);
}

void WinMTRTheme::ApplyDialogTheme(CWnd *pDlg, WinMTRThemeControls &controls, bool subclassControls)
{
	if (!pDlg || !::IsWindow(pDlg->m_hWnd)) return;

	pDlg->ModifyStyle(0, WS_CLIPCHILDREN);
	ApplyWindowDarkFrame(pDlg->m_hWnd);

	if (subclassControls) {
		controls.Cleanup();
	}

	std::vector<HWND> groupBoxesToBottom;

	HWND hChild = ::GetWindow(pDlg->m_hWnd, GW_CHILD);
	while (hChild) {
		LONG_PTR style = ::GetWindowLongPtr(hChild, GWL_STYLE);
		if ((style & WS_CLIPSIBLINGS) == 0) {
			::SetWindowLongPtr(hChild, GWL_STYLE, style | WS_CLIPSIBLINGS);
		}

		TCHAR cls[64];
		cls[0] = _T('\0');
		::GetClassName(hChild, cls, 64);

		if (_tcsicmp(cls, _T("Button")) == 0) {
			ApplyControlTheme(hChild, L"", L"");
			if (::GetDlgCtrlID(hChild) != IDC_MFCLINK1) {
				DWORD btnType = ((DWORD)style & BS_TYPEMASK);
				if (btnType == BS_GROUPBOX) {
					groupBoxesToBottom.push_back(hChild);
				}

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
			ApplyControlTheme(hChild, L"", L"");
		} else if (_tcsicmp(cls, _T("SysListView32")) == 0) {
			ApplyControlTheme(hChild, L"DarkMode_Explorer", L"Explorer");
		}

		hChild = ::GetWindow(hChild, GW_HWNDNEXT);
	}

	if (subclassControls) {
		for (size_t i = 0; i < groupBoxesToBottom.size(); i++) {
			::SetWindowPos(groupBoxesToBottom[i], HWND_BOTTOM, 0, 0, 0, 0,
				SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		}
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
	if (!pDlg || !pDC) {
		return FALSE;
	}
	CRect rc;
	pDlg->GetClientRect(&rc);
	pDC->FillSolidRect(&rc, BgColor());
	return TRUE;
}

HBRUSH WinMTRTheme::HandleCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor, HBRUSH defaultBrush) const
{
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
