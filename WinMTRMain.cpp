//*****************************************************************************
// FILE:            WinMTRMain.cpp
//
//
// HISTORY:
//
//
//    -- versions 0.8
//
// - 01.18.2002 - Store LRU hosts in registry (v0.8)
// - 05.08.2001 - Replace edit box with combo box which hold last entered hostnames.
//				  Fixed a memory leak which caused program to crash after a long 
//				  time running. (v0.7)
// - 11.27.2000 - Added resizing support and flat buttons. (v0.6) 
// - 11.26.2000 - Added copy data to clipboard and posibility to save data to file as text or HTML.(v0.5) 
// - 08.03.2000 - added double-click on hostname for detailed information (v0.4)
// - 08.02.2000 - fix icmp error codes handling. (v0.3)
// - 08.01.2000 - support for full command-line parameter specification (v0.2) 
// - 07.30.2000 - support for command-line host specification 
//					by Silviu Simen (ssimen@ubisoft.ro) (v0.1b)
// - 07.28.2000 - first release (v0.1)
//*****************************************************************************

#include "WinMTRGlobal.h"
#include "WinMTRMain.h"
#include "WinMTRDialog.h"
#include "WinMTRHelp.h"
#include "WinMTRLang.h"
#include "WinMTRTheme.h"
#include <algorithm>
#include <vector>
#include <string>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

WinMTRMain WinMTR;

//*****************************************************************************
// BEGIN_MESSAGE_MAP
//
// 
//*****************************************************************************
BEGIN_MESSAGE_MAP(WinMTRMain, CWinApp)
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

//*****************************************************************************
// WinMTRMain::WinMTRMain
//
// 
//*****************************************************************************
WinMTRMain::WinMTRMain()
{
}

//*****************************************************************************
// WinMTRMain::InitInstance
//
// 
//*****************************************************************************
BOOL WinMTRMain::InitInstance()
{
	WinMTRLanguage initialLang = WinMTRLang::LoadLanguageFromRegistry();
	WinMTRLang::Instance().SetLanguage(initialLang);

	if (!AfxSocketInit())
	{
		AfxMessageBox(MTR_TR(STR_ERR_SOCKETS_INIT));
		return FALSE;
	}

	AfxEnableControlContainer();
	
#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#endif


	WinMTRDialog mtrDialog;
	mtrDialog.SetLanguage(initialLang);
	m_pMainWnd = &mtrDialog;
	m_nCmdShow = SW_SHOWNORMAL;

	if (m_lpCmdLine && m_lpCmdLine[0] != L'\0') {
		if (!ParseCommandLineParams(m_lpCmdLine, &mtrDialog)) {
			return FALSE;
		}
	}

	INT_PTR nResponse = mtrDialog.DoModal();
	(void)nResponse;

	return FALSE;
}

namespace {

void TokenizeCommandLine(const wchar_t* cmd, std::vector<std::wstring>& tokens)
{
	tokens.clear();
	if (!cmd) return;

	const wchar_t* p = cmd;
	while (*p) {
		while (*p == L' ' || *p == L'\t' || *p == L'\r' || *p == L'\n') {
			++p;
		}
		if (!*p) break;

		std::wstring tok;
		bool inQuotes = false;
		while (*p) {
			wchar_t ch = *p;
			if (ch == L'"') {
				inQuotes = !inQuotes;
				++p;
			} else if (!inQuotes && (ch == L' ' || ch == L'\t' || ch == L'\r' || ch == L'\n')) {
				break;
			} else {
				tok.push_back(ch);
				++p;
			}
		}
		if (!tok.empty()) {
			tokens.push_back(tok);
		}
	}
}

BOOL LoadDarkModeFromRegistry()
{
	BOOL dark = TRUE;
	HKEY hKey = NULL;
	if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\WinMTR\\Config", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
		DWORD val = 1;
		DWORD size = sizeof(val);
		DWORD type = 0;
		if (RegQueryValueExW(hKey, L"DarkMode", 0, &type, (LPBYTE)&val, &size) == ERROR_SUCCESS && type == REG_DWORD) {
			dark = (val != 0) ? TRUE : FALSE;
		}
		RegCloseKey(hKey);
	}
	return dark;
}

} // namespace

//*****************************************************************************
// WinMTRMain::ParseCommandLineParams
//
// 
//*****************************************************************************
bool WinMTRMain::ParseCommandLineParams(const wchar_t *cmd, WinMTRDialog *wmtrdlg)
{
	std::vector<std::wstring> tokens;
	TokenizeCommandLine(cmd, tokens);

	bool showHelp = false;
	bool hasDarkOverride = false;
	BOOL darkOverride = TRUE;
	std::wstring hostName;
	bool endOfOptions = false;

	for (size_t i = 0; i < tokens.size(); ++i) {
		const std::wstring& tok = tokens[i];
		if (!endOfOptions && tok == L"--") {
			endOfOptions = true;
			continue;
		}

		if (!endOfOptions && tok.size() > 1 && tok[0] == L'-') {
			std::wstring flag = tok;
			std::wstring inlineVal;
			bool hasInlineVal = false;
			size_t eqPos = tok.find(L'=');
			if (eqPos != std::wstring::npos) {
				flag = tok.substr(0, eqPos);
				inlineVal = tok.substr(eqPos + 1);
				hasInlineVal = true;
			}

			auto takeValue = [&](std::wstring& outVal) -> bool {
				if (hasInlineVal) {
					outVal = inlineVal;
					return !outVal.empty();
				}
				if (i + 1 < tokens.size()) {
					outVal = tokens[++i];
					return true;
				}
				return false;
			};

			if (_wcsicmp(flag.c_str(), L"--help") == 0 || flag == L"-h" || flag == L"-?") {
				showHelp = true;
			} else if (_wcsicmp(flag.c_str(), L"--numeric") == 0 || flag == L"-n") {
				wmtrdlg->SetUseDNS(FALSE);
				wmtrdlg->hasUseDNSFromCmdLine = true;
			} else if (_wcsicmp(flag.c_str(), L"--dark") == 0 || flag == L"-d") {
				hasDarkOverride = true;
				darkOverride = TRUE;
				wmtrdlg->SetDarkMode(TRUE);
				wmtrdlg->hasDarkModeFromCmdLine = true;
			} else if (_wcsicmp(flag.c_str(), L"--light") == 0 || flag == L"-l") {
				hasDarkOverride = true;
				darkOverride = FALSE;
				wmtrdlg->SetDarkMode(FALSE);
				wmtrdlg->hasDarkModeFromCmdLine = true;
			} else if (_wcsicmp(flag.c_str(), L"--lang") == 0 || flag == L"-g") {
				std::wstring val;
				if (takeValue(val)) {
					WinMTRLanguage cmdLang = WINMTR_LANG_EN;
					if (WinMTRLang::ParseLanguageCode(val.c_str(), cmdLang)) {
						WinMTRLang::Instance().SetLanguage(cmdLang);
						wmtrdlg->SetLanguage(cmdLang);
						wmtrdlg->hasLanguageFromCmdLine = true;
					}
				}
			} else if (_wcsicmp(flag.c_str(), L"--interval") == 0 || flag == L"-i") {
				std::wstring val;
				if (takeValue(val)) {
					std::replace(val.begin(), val.end(), L',', L'.');
					wmtrdlg->SetInterval((float)_wtof(val.c_str()));
					wmtrdlg->hasIntervalFromCmdLine = true;
				}
			} else if (_wcsicmp(flag.c_str(), L"--size") == 0 || flag == L"-s") {
				std::wstring val;
				if (takeValue(val)) {
					wmtrdlg->SetPingSize(_wtoi(val.c_str()));
					wmtrdlg->hasPingsizeFromCmdLine = true;
				}
			} else if (_wcsicmp(flag.c_str(), L"--maxLRU") == 0 || flag == L"-m") {
				std::wstring val;
				if (takeValue(val)) {
					wmtrdlg->SetMaxLRU(_wtoi(val.c_str()));
					wmtrdlg->hasMaxLRUFromCmdLine = true;
				}
			}
		} else {
			if (hostName.empty()) {
				hostName = tok;
			}
		}
	}

	if (showHelp) {
		BOOL helpDark = hasDarkOverride ? darkOverride : LoadDarkModeFromRegistry();
		WinMTRTheme::Instance().SetDarkMode(helpDark != FALSE);
		WinMTRHelp mtrHelp;
		m_pMainWnd = &mtrHelp;
		mtrHelp.DoModal();
		return false;
	}

	if (!hostName.empty()) {
		wmtrdlg->SetHostName(hostName.c_str());
	}

	return true;
}
