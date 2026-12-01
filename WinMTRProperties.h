//*****************************************************************************
// FILE:            WinMTRProperties.h
//
//
// DESCRIPTION:
//   
//
// NOTES:
//    
//
//*****************************************************************************

#ifndef WINMTRPROPERTIES_H_
#define WINMTRPROPERTIES_H_

#include "WinMTRTheme.h"

//*****************************************************************************
// CLASS:  WinMTRProperties
//
//
//*****************************************************************************

class WinMTRProperties : public CDialog
{
public:
	WinMTRProperties(CWnd* pParent = NULL);
	~WinMTRProperties();

	
	enum { IDD = IDD_DIALOG_PROPERTIES };

	wchar_t	host[255];
	wchar_t	ip[32];
	wchar_t	comment[255];

	float	ping_last;
	float	ping_best;
	float	ping_avrg;
	float	ping_worst;

	int		pck_sent;
	int		pck_recv;
	int		pck_loss;

	WinMTRDarkEdit	m_editHost,
					m_editIP,
					m_editComment,
					m_editSent,
					m_editRecv,
					m_editLoss,
					m_editLast,
					m_editBest,
					m_editWorst,
					m_editAvrg;
	
protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	virtual BOOL OnInitDialog();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	
	DECLARE_MESSAGE_MAP()

private:
	WinMTRThemeControls m_themeControls;
};

#endif // ifndef WINMTRPROPERTIES_H_
