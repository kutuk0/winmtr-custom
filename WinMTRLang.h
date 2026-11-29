//*****************************************************************************
// FILE:            WinMTRLang.h
//
// DESCRIPTION:     English / Turkish localization support for WinMTR.
//*****************************************************************************

#ifndef WINMTRLANG_H_
#define WINMTRLANG_H_

#include <string>

enum WinMTRLanguage
{
	WINMTR_LANG_EN = 0,
	WINMTR_LANG_TR = 1
};

enum WinMTRStrId
{
	// Main dialog controls
	STR_MAIN_HOST_LABEL = 0,
	STR_MAIN_START,
	STR_MAIN_STOP,
	STR_MAIN_OPTIONS,
	STR_MAIN_EXIT,
	STR_MAIN_COPY_TEXT,
	STR_MAIN_COPY_HTML,
	STR_MAIN_EXPORT_TEXT,
	STR_MAIN_EXPORT_HTML,
	STR_MAIN_CLEAR_HISTORY,

	// Main dialog status bar
	STR_STATUS_READY,
	STR_STATUS_TRACING,
	STR_STATUS_STOPPING,
	STR_STATUS_RESOLVING_FMT,

	// ListView columns (9 columns)
	STR_COL_HOSTNAME,
	STR_COL_NR,
	STR_COL_LOSS,
	STR_COL_SENT,
	STR_COL_RECV,
	STR_COL_BEST,
	STR_COL_AVRG,
	STR_COL_WORST,
	STR_COL_LAST,

	// Host status & messages
	STR_HOST_NO_RESPONSE,
	STR_HOST_NO_RESPONSE_DOT,
	STR_HOST_ALIVE,
	STR_ERR_SOCKETS_INIT,
	STR_ERR_STATUSBAR_CREATE,
	STR_ERR_STATUSBAR_PANE,
	STR_ERR_NO_HOST,
	STR_ERR_ICMP_ENGINE,
	STR_ERR_INVALID_IP,
	STR_ERR_RESOLVE_HOST,
	STR_ERR_WRITE_EXPORT,
	STR_ERR_OPEN_EXPORT,
	STR_ERR_WRITE_HTML,
	STR_ERR_OPEN_HTML,
	STR_ERR_WSA_STARTUP,
	STR_ERR_ICMP_DLL_MISSING,
	STR_ERR_ICMP_DLL_WRONG,
	STR_ERR_ICMP_DLL_ERROR,

	// File dialog filters
	STR_FILTER_TEXT,
	STR_FILTER_HTML,

	// Reports
	STR_REPORT_TITLE,
	STR_REPORT_HTML_TITLE,
	STR_REPORT_COL_HOST,
	STR_REPORT_COL_SENT,
	STR_REPORT_COL_RECV,
	STR_REPORT_COL_BEST,
	STR_REPORT_COL_AVRG,
	STR_REPORT_COL_WRST,
	STR_REPORT_COL_LAST,
	STR_REPORT_HTML_COL_HOST,
	STR_REPORT_HTML_COL_SENT,
	STR_REPORT_HTML_COL_RECV,
	STR_REPORT_HTML_COL_BEST,
	STR_REPORT_HTML_COL_AVRG,
	STR_REPORT_HTML_COL_WRST,
	STR_REPORT_HTML_COL_LAST,

	// Options dialog
	STR_OPT_CAPTION,
	STR_OPT_OK,
	STR_OPT_CANCEL,
	STR_OPT_TITLE,
	STR_OPT_DESC,
	STR_OPT_LICENSE_BTN,
	STR_OPT_INTERVAL,
	STR_OPT_PING_SIZE,
	STR_OPT_MAX_LRU,
	STR_OPT_RESOLVE_NAMES,
	STR_OPT_DARK_MODE,
	STR_OPT_LANGUAGE,
	STR_LANG_NAME_EN,
	STR_LANG_NAME_TR,

	// License dialog
	STR_LIC_CAPTION,
	STR_LIC_INFO,
	STR_LIC_DEVELOPED_BY,
	STR_COMMON_OK,

	// Properties dialog
	STR_PROP_CAPTION,
	STR_PROP_GROUP_HOST,
	STR_PROP_NAME,
	STR_PROP_IP,
	STR_PROP_GROUP_PACKETS,
	STR_PROP_SENT,
	STR_PROP_RECV,
	STR_PROP_LOSS,
	STR_PROP_GROUP_PING,
	STR_PROP_LAST,
	STR_PROP_BEST,
	STR_PROP_AVRG,
	STR_PROP_WORST,

	// Help dialog
	STR_HELP_HEADER,
	STR_HELP_USAGE,
	STR_HELP_OPTIONS,
	STR_HELP_OPT_INTERVAL,
	STR_HELP_OPT_SIZE,
	STR_HELP_OPT_MAXLRU,
	STR_HELP_OPT_NUMERIC,
	STR_HELP_OPT_DARK,
	STR_HELP_OPT_LIGHT,
	STR_HELP_OPT_LANG,
	STR_HELP_OPT_HELP,

	// ICMP error strings
	STR_ICMP_BUF_TOO_SMALL,
	STR_ICMP_DEST_NET_UNREACHABLE,
	STR_ICMP_DEST_HOST_UNREACHABLE,
	STR_ICMP_DEST_PROT_UNREACHABLE,
	STR_ICMP_DEST_PORT_UNREACHABLE,
	STR_ICMP_NO_RESOURCES,
	STR_ICMP_BAD_OPTION,
	STR_ICMP_HW_ERROR,
	STR_ICMP_PACKET_TOO_BIG,
	STR_ICMP_REQ_TIMED_OUT,
	STR_ICMP_BAD_REQ,
	STR_ICMP_BAD_ROUTE,
	STR_ICMP_TTL_EXPIRED_REASSEM,
	STR_ICMP_PARAM_PROBLEM,
	STR_ICMP_SOURCE_QUENCH,
	STR_ICMP_OPTION_TOO_BIG,
	STR_ICMP_BAD_DESTINATION,
	STR_ICMP_GENERAL_FAILURE,

	STR_COUNT
};

class WinMTRLang
{
public:
	static WinMTRLang& Instance();

	void SetLanguage(WinMTRLanguage lang);
	WinMTRLanguage GetLanguage() const { return m_lang; }
	const char* GetLanguageCode() const;
	static const char* LanguageToCode(WinMTRLanguage lang);
	static bool ParseLanguageCode(const char* code, WinMTRLanguage& outLang);
	static WinMTRLanguage DetectDefaultLanguage();
	static WinMTRLanguage LoadLanguageFromRegistry(bool* pFoundInRegistry = NULL);
	static void SaveLanguageToRegistry(WinMTRLanguage lang);

	const char* Get(WinMTRStrId id) const;
	const char* GetFor(WinMTRLanguage lang, WinMTRStrId id) const;
	const char* GetColumnName(int col) const;
	const char* GetIcmpErrorMessage(unsigned long status) const;

	// Convert a UTF-16 string to the process active code page (UTF-8 on Win10 1903+/Win11).
	static std::string WideToActiveCP(const wchar_t* wide);
	// Convert a string in the active code page to UTF-16.
	static std::wstring ActiveCPToWide(const char* text);
	// Convert a string in the active code page to UTF-8.
	static std::string ActiveCPToUtf8(const char* text);
	// Return number of display characters (UTF-16 code units) for alignment calculations.
	static int DisplayLength(const char* text);

private:
	WinMTRLang();
	~WinMTRLang();

	WinMTRLang(const WinMTRLang&);
	WinMTRLang& operator=(const WinMTRLang&);

	void BuildCache();

	WinMTRLanguage m_lang;
	std::string m_cache[2][STR_COUNT];
};

inline const char* MTR_TR(WinMTRStrId id)
{
	return WinMTRLang::Instance().Get(id);
}

#endif // WINMTRLANG_H_
