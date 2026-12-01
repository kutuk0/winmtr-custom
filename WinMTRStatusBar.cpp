#include "WinMTRGlobal.h"
#include "WinMTRStatusBar.h"
#include "WinMTRTheme.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

WinMTRStatusBar::WinMTRStatusBar()
	: m_statusState(STATUS_IDLE)
{
}

WinMTRStatusBar::~WinMTRStatusBar()
{
	for ( int i = 0; i < (int)m_arrPaneControls.GetSize(); i++ ){
		if( m_arrPaneControls[i]->hWnd && ::IsWindow(m_arrPaneControls[i]->hWnd) ) {
			::ShowWindow(m_arrPaneControls[i]->hWnd, SW_HIDE); 
			if( m_arrPaneControls[i]->bAutoDestroy ) {
				::DestroyWindow(m_arrPaneControls[i]->hWnd);
			}
		}
		_STATUSBAR_PANE_CTRL_ *pPaneCtrl = m_arrPaneControls[i];
		if( pPaneCtrl )
			delete pPaneCtrl;
	}
}

void WinMTRStatusBar::SetStatusState(StatusState st)
{
	if (m_statusState == st) return;
	m_statusState = st;
	if (::IsWindow(m_hWnd)) {
		Invalidate(FALSE);
	}
}

BEGIN_MESSAGE_MAP(WinMTRStatusBar, CStatusBar)
	//{{AFX_MSG_MAP(WinMTRStatusBar)
	ON_WM_CREATE()
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/////////////////////////////////////////////////////////////////////////////
// WinMTRStatusBar message handlers
//////////////////////////////////////////////////////////////////////////

int WinMTRStatusBar::OnCreate(LPCREATESTRUCT lpCreateStruct) 
{
	if( CStatusBar::OnCreate(lpCreateStruct) == -1 )
		return -1;
	
	return 0;
}

BOOL WinMTRStatusBar::OnEraseBkgnd(CDC* pDC)
{
	if (pDC) {
		CRect rc;
		GetClientRect(&rc);
		pDC->FillSolidRect(&rc, WinMTRTheme::Instance().StatusBgColor());
	}
	return TRUE;
}

void WinMTRStatusBar::OnPaint()
{
	CPaintDC dc(this);
	CRect rcClient;
	GetClientRect(&rcClient);
	if (rcClient.Width() <= 0 || rcClient.Height() <= 0) {
		return;
	}

	const WinMTRTheme &theme = WinMTRTheme::Instance();
	const COLORREF bgClr = theme.StatusBgColor();
	const COLORREF borderClr = theme.SubtleBorderColor();
	const COLORREF textClr = theme.TextColor();

	dc.FillSolidRect(&rcClient, bgClr);
	dc.FillSolidRect(rcClient.left, rcClient.top, rcClient.Width(), 1, borderClr);

	CFont *pFont = GetFont();
	CFont *pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
	dc.SetBkMode(TRANSPARENT);
	dc.SetTextColor(textClr);

	int padH = WinMTRTheme::ScaleDpi(m_hWnd, 8);
	int dotSize = WinMTRTheme::ScaleDpi(m_hWnd, 8);
	int sepInset = WinMTRTheme::ScaleDpi(m_hWnd, 4);

	for (int i = 0; i < m_nCount; i++) {
		CRect rcPane;
		GetItemRect(i, &rcPane);

		UINT paneID = GetItemID(i);
		bool hasChildCtrl = false;
		for (int c = 0; c < (int)m_arrPaneControls.GetSize(); c++) {
			if (m_arrPaneControls[c]->nID == paneID) {
				hasChildCtrl = true;
				break;
			}
		}

		if (i > 0 && rcPane.left > 0 && rcPane.Height() > sepInset * 2) {
			dc.FillSolidRect(rcPane.left - 1, rcPane.top + sepInset, 1, rcPane.Height() - sepInset * 2, borderClr);
		}

		if (!hasChildCtrl) {
			CRect rcText(rcPane);
			rcText.DeflateRect(padH, 2);

			if (i == 0 && rcText.Width() > dotSize + padH) {
				COLORREF dotClr = theme.SuccessTextColor();
				if (m_statusState == STATUS_TRACING) {
					dotClr = theme.AccentColor();
				} else if (m_statusState == STATUS_STOPPING) {
					dotClr = theme.WarnTextColor();
				}

				int dotTop = rcText.top + (rcText.Height() - dotSize) / 2;
				CPen dotPen(PS_SOLID, 1, dotClr);
				CBrush dotBrush(dotClr);
				CPen *pOldPen = dc.SelectObject(&dotPen);
				CBrush *pOldBrush = dc.SelectObject(&dotBrush);
				dc.Ellipse(rcText.left, dotTop, rcText.left + dotSize, dotTop + dotSize);
				dc.SelectObject(pOldBrush);
				dc.SelectObject(pOldPen);

				rcText.left += dotSize + padH;
			}

			CString text = GetPaneText(i);
			dc.DrawText(text, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
		}
	}

	HWND hParent = ::GetParent(m_hWnd);
	if ((GetStyle() & SBARS_SIZEGRIP) == SBARS_SIZEGRIP && (!hParent || !::IsZoomed(hParent))) {
		int step = WinMTRTheme::ScaleDpi(m_hWnd, 4);
		int dot = WinMTRTheme::ScaleDpi(m_hWnd, 2);
		if (dot < 2) dot = 2;
		COLORREF gripClr = theme.MutedTextColor();
		int bx = rcClient.right - WinMTRTheme::ScaleDpi(m_hWnd, 5);
		int by = rcClient.bottom - WinMTRTheme::ScaleDpi(m_hWnd, 5);
		for (int row = 0; row < 2; row++) {
			for (int col = 0; col <= row; col++) {
				int gx = bx - col * step;
				int gy = by - (1 - row) * step;
				dc.FillSolidRect(gx, gy, dot, dot, gripClr);
			}
		}
	}

	if (pOldFont) {
		dc.SelectObject(pOldFont);
	}
}

//////////////////////////////////////////////////////////////////////////

LRESULT WinMTRStatusBar::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == SB_SETTEXTA || message == SB_SETTEXTW) {
		CStatusBar::WindowProc(WM_SETREDRAW, FALSE, 0);
		LRESULT lResult = CStatusBar::WindowProc(message, wParam, lParam);
		CStatusBar::WindowProc(WM_SETREDRAW, TRUE, 0);
		Invalidate(FALSE);
		return lResult;
	}
	LRESULT lResult = CStatusBar::WindowProc(message, wParam, lParam);
	if( message == WM_SIZE ){
		RepositionControls();
	}
	return lResult;
}

//////////////////////////////////////////////////////////////////////////

void WinMTRStatusBar::RepositionControls()
{
	int ctrlCount = (int)m_arrPaneControls.GetSize();
	if (ctrlCount <= 0) {
		return;
	}

	HDWP _hDWP = ::BeginDeferWindowPos( ctrlCount );
	if (!_hDWP) {
		return;
	}
	
	CRect rcClient;
	GetClientRect(&rcClient);
	for (int i = 0; i < ctrlCount; i++ )
	{
		int   iIndex  = CommandToIndex(m_arrPaneControls[i]->nID);
		HWND hWnd    = m_arrPaneControls[i]->hWnd;
		
		CRect rcPane;
		GetItemRect(iIndex, &rcPane);
		
		// CStatusBar::GetItemRect() sometimes returns invalid size 
		// of the last pane - we will re-compute it
		int cx = ::GetSystemMetrics( SM_CXEDGE );
		DWORD dwPaneStyle = GetPaneStyle( iIndex );
		if( iIndex == (m_nCount-1) )
		{
			if( (dwPaneStyle & SBPS_STRETCH ) == 0 )
			{
				UINT nID, nStyle;
				int  cxWidth;
				GetPaneInfo( iIndex, nID, nStyle, cxWidth );
				rcPane.right = rcPane.left + cxWidth + cx*3;
			} // if( (dwPaneStyle & SBPS_STRETCH ) == 0 )
			else
			{
				CRect rcLastClient;
				GetClientRect( &rcLastClient );
				rcPane.right = rcLastClient.right;
				if( (GetStyle() & SBARS_SIZEGRIP) == SBARS_SIZEGRIP )
				{
					int cxSmIcon = ::GetSystemMetrics( SM_CXSMICON );
					rcPane.right -= cxSmIcon + cx;
				} // if( (GetStyle() & SBARS_SIZEGRIP) == SBARS_SIZEGRIP )
			} // else from if( (dwPaneStyle & SBPS_STRETCH ) == 0 )
		} // if( iIndex == (m_nCount-1) )
		
		if ((GetPaneStyle (iIndex) & SBPS_NOBORDERS) == 0){
			rcPane.DeflateRect(cx,cx);
		}else{
			rcPane.DeflateRect(cx,1,cx,1);
		}
		
		if (hWnd && ::IsWindow(hWnd)){
			_hDWP = ::DeferWindowPos(
				_hDWP, 
				hWnd, 
				NULL, 
				rcPane.left,
				rcPane.top, 
				rcPane.Width(), 
				rcPane.Height(),
				SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_SHOWWINDOW
				);
		} // if (hWnd && ::IsWindow(hWnd)){ 
	}
	
	if (_hDWP) {
		::EndDeferWindowPos( _hDWP );
	}
};

//////////////////////////////////////////////////////////////////////////

BOOL WinMTRStatusBar::AddPane(
	 UINT nID,	// ID of the  pane
	 int nIndex	// index of the pane
	 )
{
	if (nIndex < 0 || nIndex > m_nCount){
		ASSERT(FALSE);
		return FALSE;
	}
	
	if (CommandToIndex(nID) != -1){
		ASSERT(FALSE);
		return FALSE;
	}
	
	CArray<_STATUSBAR_PANE_*,_STATUSBAR_PANE_*> arrPanesTmp;
	int iIndex = 0;
	for (iIndex = 0; iIndex < m_nCount+1; iIndex++)
	{
		_STATUSBAR_PANE_* pNewPane = new _STATUSBAR_PANE_;
		
		if (iIndex == nIndex){
			pNewPane->nID    = nID;
			pNewPane->nStyle = SBPS_NORMAL;
		}else{
			int idx = iIndex;
			if (iIndex > nIndex) idx--;
			
			_STATUSBAR_PANE_* pOldPane  = GetPanePtr(idx);
			pNewPane->cxText  = pOldPane->cxText;
			pNewPane->nFlags  = pOldPane->nFlags;
			pNewPane->nID     = pOldPane->nID;
			pNewPane->nStyle  = pOldPane->nStyle;
			pNewPane->strText = pOldPane->strText;
		}
		arrPanesTmp.Add(pNewPane);
	}
	
	int nPanesCount = (int)arrPanesTmp.GetSize();
	UINT* lpIDArray = new UINT[ nPanesCount ];
	for (iIndex = 0; iIndex < nPanesCount; iIndex++) {
		lpIDArray[iIndex] = arrPanesTmp[iIndex]->nID;
	}
	
	// set the indicators 
	SetIndicators(lpIDArray, nPanesCount);
	// free memory
	for (iIndex = 0; iIndex < nPanesCount; iIndex++){
		_STATUSBAR_PANE_* pPane = arrPanesTmp[iIndex];
		if (iIndex != nIndex)
			PaneInfoSet(iIndex, pPane);
		if(pPane) 
			delete pPane;
	}
	
	arrPanesTmp.RemoveAll();
	if(lpIDArray) 
		delete []lpIDArray;
	
	RepositionControls();
	
	return TRUE;
}

//////////////////////////////////////////////////////////////////////////

BOOL WinMTRStatusBar::RemovePane(
	UINT nID	// ID of the pane
	)
{
	if ( CommandToIndex(nID) == -1 || m_nCount == 1 ){
		ASSERT(FALSE);
		return FALSE;
	}
	
	CArray<_STATUSBAR_PANE_*,_STATUSBAR_PANE_*> arrPanesTmp;
	int nIndex;
	for (nIndex = 0; nIndex < m_nCount; nIndex++)
	{
		_STATUSBAR_PANE_* pOldPane = GetPanePtr(nIndex);
		
		if (pOldPane->nID == nID)
			continue;
		
		_STATUSBAR_PANE_* pNewPane = new _STATUSBAR_PANE_;
		
		pNewPane->cxText  = pOldPane->cxText;
		pNewPane->nFlags  = pOldPane->nFlags;
		pNewPane->nID     = pOldPane->nID;
		pNewPane->nStyle  = pOldPane->nStyle;
		pNewPane->strText = pOldPane->strText;
		arrPanesTmp.Add(pNewPane);
	}
	
	int nPanesCount = (int)arrPanesTmp.GetSize();
	UINT* lpIDArray = new UINT[nPanesCount];
	for (nIndex = 0; nIndex < nPanesCount; nIndex++) {
		lpIDArray[nIndex] = arrPanesTmp[nIndex]->nID;
	}
	
	// set the indicators
	SetIndicators(lpIDArray, nPanesCount);
	// free memory
	for (nIndex = 0; nIndex < nPanesCount; nIndex++){
		_STATUSBAR_PANE_* pPane = arrPanesTmp[nIndex];
		PaneInfoSet(nIndex, pPane);
		if(pPane) 
			delete pPane;
	}
	
	for ( int i = 0; i < (int)m_arrPaneControls.GetSize(); i++ ){
		if (m_arrPaneControls[i]->nID == nID){
			if( m_arrPaneControls[i]->hWnd && ::IsWindow(m_arrPaneControls[i]->hWnd) ) {
				::ShowWindow(m_arrPaneControls[i]->hWnd, SW_HIDE); 
				if( m_arrPaneControls[i]->bAutoDestroy ) {
					::DestroyWindow(m_arrPaneControls[i]->hWnd);
				}
			}
			_STATUSBAR_PANE_CTRL_ *pPaneCtrl = m_arrPaneControls[i];
			if( pPaneCtrl )
				delete pPaneCtrl;
			m_arrPaneControls.RemoveAt(i);
			break;
		}
	}
	
	arrPanesTmp.RemoveAll();
	if(lpIDArray) 
		delete []lpIDArray;
	
	RepositionControls();
	
	return TRUE;
}

//////////////////////////////////////////////////////////////////////////

BOOL WinMTRStatusBar::AddPaneControl(HWND hWnd, UINT nID, BOOL bAutoDestroy)
{
	if (CommandToIndex (nID) == -1) {
		return FALSE;
	}
	
	_STATUSBAR_PANE_CTRL_* pPaneCtrl = new _STATUSBAR_PANE_CTRL_;
	pPaneCtrl->nID         = nID;
	pPaneCtrl->hWnd        = hWnd;
	pPaneCtrl->bAutoDestroy = bAutoDestroy;
	
	m_arrPaneControls.Add(pPaneCtrl);

	RepositionControls();
	return TRUE;
}

//////////////////////////////////////////////////////////////////////////

BOOL WinMTRStatusBar::PaneInfoGet(int nIndex, _STATUSBAR_PANE_* pPane)
{
	if( nIndex < m_nCount  && nIndex >= 0 )
	{
		GetPaneInfo( nIndex,  pPane->nID, pPane->nStyle, pPane->cxText );
		CString strPaneText;
		GetPaneText( nIndex , strPaneText );
		pPane->strText = LPCTSTR(strPaneText);
		return TRUE;
	}
	return FALSE;
}

//////////////////////////////////////////////////////////////////////////

BOOL WinMTRStatusBar::PaneInfoSet(int nIndex, _STATUSBAR_PANE_* pPane)
{
	if( nIndex < m_nCount  && nIndex >= 0 ){
		SetPaneInfo( nIndex, pPane->nID, pPane->nStyle, pPane->cxText );
		SetPaneText( nIndex, LPCTSTR( pPane->strText) );
		return TRUE;
	}
	return FALSE;
}
