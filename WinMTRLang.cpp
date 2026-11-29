//*****************************************************************************
// FILE:            WinMTRLang.cpp
//
// DESCRIPTION:     English / Turkish localization support for WinMTR.
//                  All Turkish strings use explicit \uXXXX Unicode escapes so
//                  this file compiles identically on any host code page.
//*****************************************************************************

#include "WinMTRGlobal.h"
#include "WinMTRLang.h"
#include "WinMTRNet.h"
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

namespace {

const wchar_t* const kStringsEN[STR_COUNT] = {
	// Main dialog controls
	L"Host:",                                                      // STR_MAIN_HOST_LABEL
	L"&Start",                                                     // STR_MAIN_START
	L"&Stop",                                                      // STR_MAIN_STOP
	L"&Options",                                                   // STR_MAIN_OPTIONS
	L"E&xit",                                                      // STR_MAIN_EXIT
	L"&Copy Text to clipboard",                                    // STR_MAIN_COPY_TEXT
	L"Co&py HTML to clipboard",                                    // STR_MAIN_COPY_HTML
	L"Export &TEXT",                                               // STR_MAIN_EXPORT_TEXT
	L"Export &HTML",                                               // STR_MAIN_EXPORT_HTML
	L"Clear History",                                              // STR_MAIN_CLEAR_HISTORY

	// Main dialog status bar
	L"WinMTR v1.1.0 GPL v2 by kutuk0",                             // STR_STATUS_READY
	L"Double click on host name for more information.",            // STR_STATUS_TRACING
	L"Waiting for last packets in order to stop trace ...",        // STR_STATUS_STOPPING
	L"Resolving host %s...",                                       // STR_STATUS_RESOLVING_FMT

	// ListView columns
	L"Hostname",                                                   // STR_COL_HOSTNAME
	L"Nr",                                                         // STR_COL_NR
	L"Loss %",                                                     // STR_COL_LOSS
	L"Sent",                                                       // STR_COL_SENT
	L"Recv",                                                       // STR_COL_RECV
	L"Best",                                                       // STR_COL_BEST
	L"Avrg",                                                       // STR_COL_AVRG
	L"Worst",                                                      // STR_COL_WORST
	L"Last",                                                       // STR_COL_LAST

	// Host status & messages
	L"No response from host",                                      // STR_HOST_NO_RESPONSE
	L"No response from host.",                                     // STR_HOST_NO_RESPONSE_DOT
	L"Host alive.",                                                // STR_HOST_ALIVE
	L"Windows sockets initialization failed.",                     // STR_ERR_SOCKETS_INIT
	L"Error creating status bar",                                  // STR_ERR_STATUSBAR_CREATE
	L"Pane index out of range\nor pane with same ID already exists in the status bar", // STR_ERR_STATUSBAR_PANE
	L"No host specified!",                                         // STR_ERR_NO_HOST
	L"ICMP network engine failed to initialize.",                  // STR_ERR_ICMP_ENGINE
	L"Invalid target IP address (0.0.0.0).",                       // STR_ERR_INVALID_IP
	L"Unable to resolve hostname.",                                // STR_ERR_RESOLVE_HOST
	L"Failed to write complete export file.",                      // STR_ERR_WRITE_EXPORT
	L"Unable to open file for writing.",                           // STR_ERR_OPEN_EXPORT
	L"Failed to write complete HTML export file.",                 // STR_ERR_WRITE_HTML
	L"Unable to open HTML file for writing.",                      // STR_ERR_OPEN_HTML
	L"Failed initializing windows sockets library!",               // STR_ERR_WSA_STARTUP
	L"Failed: Unable to locate ICMP.DLL!",                         // STR_ERR_ICMP_DLL_MISSING
	L"Wrong ICMP.DLL system library !",                            // STR_ERR_ICMP_DLL_WRONG
	L"Error in ICMP.DLL !",                                        // STR_ERR_ICMP_DLL_ERROR

	// File dialog filters
	L"Text Files (*.txt)|*.txt|All Files (*.*)|*.*||",             // STR_FILTER_TEXT
	L"HTML Files (*.htm, *.html)|*.htm;*.html|All Files (*.*)|*.*||", // STR_FILTER_HTML

	// Reports
	L"WinMTR statistics",                                          // STR_REPORT_TITLE
	L"WinMTR Statistics",                                          // STR_REPORT_HTML_TITLE
	L"Host",                                                       // STR_REPORT_COL_HOST
	L"Sent",                                                       // STR_REPORT_COL_SENT
	L"Recv",                                                       // STR_REPORT_COL_RECV
	L"Best",                                                       // STR_REPORT_COL_BEST
	L"Avrg",                                                       // STR_REPORT_COL_AVRG
	L"Wrst",                                                       // STR_REPORT_COL_WRST
	L"Last",                                                       // STR_REPORT_COL_LAST
	L"Host",                                                       // STR_REPORT_HTML_COL_HOST
	L"Sent",                                                       // STR_REPORT_HTML_COL_SENT
	L"Recv",                                                       // STR_REPORT_HTML_COL_RECV
	L"Best",                                                       // STR_REPORT_HTML_COL_BEST
	L"Avrg",                                                       // STR_REPORT_HTML_COL_AVRG
	L"Wrst",                                                       // STR_REPORT_HTML_COL_WRST
	L"Last",                                                       // STR_REPORT_HTML_COL_LAST

	// Options dialog
	L"Options",                                                    // STR_OPT_CAPTION
	L"&OK",                                                        // STR_OPT_OK
	L"&Cancel",                                                    // STR_OPT_CANCEL
	L"WinMTR v1.1.0 is offered under GPL v2 by kutuk0",            // STR_OPT_TITLE
	L"Fast, accurate network diagnostic & traceroute tool with Dark Mode.", // STR_OPT_DESC
	L"&License and Credits",                                       // STR_OPT_LICENSE_BTN
	L"Interval (sec):",                                            // STR_OPT_INTERVAL
	L"Ping size (bytes):",                                         // STR_OPT_PING_SIZE
	L"Max. hosts in LRU list:",                                    // STR_OPT_MAX_LRU
	L"Resolve names",                                              // STR_OPT_RESOLVE_NAMES
	L"Dark mode",                                                  // STR_OPT_DARK_MODE
	L"Language:",                                                  // STR_OPT_LANGUAGE
	L"English",                                                    // STR_LANG_NAME_EN
	L"T\u00FCrk\u00E7e",                                           // STR_LANG_NAME_TR

	// License dialog
	L"License & Credits",                                          // STR_LIC_CAPTION
	L"WinMTR v1.1.0 - Licensed under GPL v2.",                     // STR_LIC_INFO
	L"Developed by",                                               // STR_LIC_DEVELOPED_BY
	L"OK",                                                         // STR_COMMON_OK

	// Properties dialog
	L"Host properties",                                            // STR_PROP_CAPTION
	L"Host",                                                       // STR_PROP_GROUP_HOST
	L"Name:",                                                      // STR_PROP_NAME
	L"IP Address:",                                                // STR_PROP_IP
	L"Packets",                                                    // STR_PROP_GROUP_PACKETS
	L"Sent:",                                                      // STR_PROP_SENT
	L"Received:",                                                  // STR_PROP_RECV
	L"Loss (%):",                                                  // STR_PROP_LOSS
	L"Ping time",                                                  // STR_PROP_GROUP_PING
	L"Last:",                                                      // STR_PROP_LAST
	L"Best:",                                                      // STR_PROP_BEST
	L"Average:",                                                   // STR_PROP_AVRG
	L"Worst:",                                                     // STR_PROP_WORST

	// Help dialog
	L"WinMTR v1.1.0 is offered under GPL v2 by kutuk0",            // STR_HELP_HEADER
	L"Usage: WinMTR [options] target_host_name",                   // STR_HELP_USAGE
	L"Options:",                                                   // STR_HELP_OPTIONS
	L"     --interval, -i VALUE. Set ping interval.",              // STR_HELP_OPT_INTERVAL
	L"     --size, -s VALUE. Set ping size.",                      // STR_HELP_OPT_SIZE
	L"     --maxLRU, -m VALUE. Set max hosts in LRU list.",        // STR_HELP_OPT_MAXLRU
	L"     --numeric, -n. Do not resolve names.",                  // STR_HELP_OPT_NUMERIC
	L"     --dark, -d. Enable dark mode.",                         // STR_HELP_OPT_DARK
	L"     --light, -l. Enable light mode.",                       // STR_HELP_OPT_LIGHT
	L"     --lang, -g VALUE. Set language (en, tr).",              // STR_HELP_OPT_LANG
	L"     --help, -h. Print this help.",                          // STR_HELP_OPT_HELP

	// ICMP error strings
	L"Reply buffer too small.",                                    // STR_ICMP_BUF_TOO_SMALL
	L"Destination network unreachable.",                           // STR_ICMP_DEST_NET_UNREACHABLE
	L"Destination host unreachable.",                              // STR_ICMP_DEST_HOST_UNREACHABLE
	L"Destination protocol unreachable.",                          // STR_ICMP_DEST_PROT_UNREACHABLE
	L"Destination port unreachable.",                              // STR_ICMP_DEST_PORT_UNREACHABLE
	L"Insufficient IP resources were available.",                  // STR_ICMP_NO_RESOURCES
	L"Bad IP option was specified.",                               // STR_ICMP_BAD_OPTION
	L"Hardware error occurred.",                                   // STR_ICMP_HW_ERROR
	L"Packet was too big.",                                        // STR_ICMP_PACKET_TOO_BIG
	L"Request timed out.",                                         // STR_ICMP_REQ_TIMED_OUT
	L"Bad request.",                                               // STR_ICMP_BAD_REQ
	L"Bad route.",                                                 // STR_ICMP_BAD_ROUTE
	L"The time to live expired during fragment reassembly.",       // STR_ICMP_TTL_EXPIRED_REASSEM
	L"Parameter problem.",                                         // STR_ICMP_PARAM_PROBLEM
	L"Datagrams are arriving too fast to be processed and datagrams may have been discarded.", // STR_ICMP_SOURCE_QUENCH
	L"An IP option was too big.",                                  // STR_ICMP_OPTION_TOO_BIG
	L"Bad destination.",                                           // STR_ICMP_BAD_DESTINATION
	L"General failure."                                            // STR_ICMP_GENERAL_FAILURE
};

const wchar_t* const kStringsTR[STR_COUNT] = {
	// Main dialog controls
	L"Hedef:",                                                     // STR_MAIN_HOST_LABEL
	L"&Ba\u015Flat",                                               // STR_MAIN_START
	L"&Durdur",                                                    // STR_MAIN_STOP
	L"&Se\u00E7enekler",                                           // STR_MAIN_OPTIONS
	L"&\u00C7\u0131k\u0131\u015F",                                 // STR_MAIN_EXIT
	L"&Metni panoya kopyala",                                      // STR_MAIN_COPY_TEXT
	L"&HTML'yi panoya kopyala",                                    // STR_MAIN_COPY_HTML
	L"&TXT d\u0131\u015Fa aktar",                                  // STR_MAIN_EXPORT_TEXT
	L"&HTML d\u0131\u015Fa aktar",                                 // STR_MAIN_EXPORT_HTML
	L"Ge\u00E7mi\u015Fi Temizle",                                  // STR_MAIN_CLEAR_HISTORY

	// Main dialog status bar
	L"WinMTR v1.1.0 GPL v2 - kutuk0",                              // STR_STATUS_READY
	L"Daha fazla bilgi i\u00E7in ana bilgisayar ad\u0131na \u00E7ift t\u0131klay\u0131n.", // STR_STATUS_TRACING
	L"\u0130zlemeyi durdurmak i\u00E7in son paketler bekleniyor...", // STR_STATUS_STOPPING
	L"%s ana bilgisayar\u0131 \u00E7\u00F6z\u00FCmleniyor...",     // STR_STATUS_RESOLVING_FMT

	// ListView columns
	L"Ana Bilgisayar",                                             // STR_COL_HOSTNAME
	L"No",                                                         // STR_COL_NR
	L"Kay\u0131p %",                                               // STR_COL_LOSS
	L"G\u00F6nd.",                                                 // STR_COL_SENT
	L"Al\u0131nan",                                                // STR_COL_RECV
	L"En \u0130yi",                                                // STR_COL_BEST
	L"Ort.",                                                       // STR_COL_AVRG
	L"En K\u00F6t\u00FC",                                          // STR_COL_WORST
	L"Son",                                                        // STR_COL_LAST

	// Host status & messages
	L"Ana bilgisayardan yan\u0131t yok",                           // STR_HOST_NO_RESPONSE
	L"Ana bilgisayardan yan\u0131t yok.",                          // STR_HOST_NO_RESPONSE_DOT
	L"Ana bilgisayar eri\u015Filebilir.",                          // STR_HOST_ALIVE
	L"Windows soketleri ba\u015Flat\u0131lamad\u0131.",            // STR_ERR_SOCKETS_INIT
	L"Durum \u00E7ubu\u011Fu olu\u015Fturulurken hata olu\u015Ftu.", // STR_ERR_STATUSBAR_CREATE
	L"Durum \u00E7ubu\u011Fu b\u00F6lme dizini aral\u0131k d\u0131\u015F\u0131nda\nveya ayn\u0131 kimli\u011Fe sahip b\u00F6lme zaten mevcut.", // STR_ERR_STATUSBAR_PANE
	L"Ana bilgisayar belirtilmedi!",                               // STR_ERR_NO_HOST
	L"ICMP a\u011F motoru ba\u015Flat\u0131lamad\u0131.",          // STR_ERR_ICMP_ENGINE
	L"Ge\u00E7ersiz hedef IP adresi (0.0.0.0).",                   // STR_ERR_INVALID_IP
	L"Ana bilgisayar ad\u0131 \u00E7\u00F6z\u00FCmlenemedi.",      // STR_ERR_RESOLVE_HOST
	L"D\u0131\u015Fa aktarma dosyas\u0131n\u0131n tamam\u0131 yaz\u0131lamad\u0131.", // STR_ERR_WRITE_EXPORT
	L"Dosya yazma i\u00E7in a\u00E7\u0131lamad\u0131.",            // STR_ERR_OPEN_EXPORT
	L"HTML d\u0131\u015Fa aktarma dosyas\u0131n\u0131n tamam\u0131 yaz\u0131lamad\u0131.", // STR_ERR_WRITE_HTML
	L"HTML dosyas\u0131 yazma i\u00E7in a\u00E7\u0131lamad\u0131.", // STR_ERR_OPEN_HTML
	L"Windows soket k\u00FCt\u00FCphanesi ba\u015Flat\u0131lamad\u0131!", // STR_ERR_WSA_STARTUP
	L"Hata: ICMP.DLL bulunamad\u0131!",                            // STR_ERR_ICMP_DLL_MISSING
	L"Ge\u00E7ersiz ICMP.DLL sistem k\u00FCt\u00FCphanesi!",       // STR_ERR_ICMP_DLL_WRONG
	L"ICMP.DLL hatas\u0131!",                                      // STR_ERR_ICMP_DLL_ERROR

	// File dialog filters
	L"Metin Dosyalar\u0131 (*.txt)|*.txt|T\u00FCm Dosyalar (*.*)|*.*||", // STR_FILTER_TEXT
	L"HTML Dosyalar\u0131 (*.htm, *.html)|*.htm;*.html|T\u00FCm Dosyalar (*.*)|*.*||", // STR_FILTER_HTML

	// Reports
	L"WinMTR istatistikleri",                                      // STR_REPORT_TITLE
	L"WinMTR \u0130statistikleri",                                 // STR_REPORT_HTML_TITLE
	L"Ana Bilgisayar",                                             // STR_REPORT_COL_HOST
	L"G\u00F6nd",                                                  // STR_REPORT_COL_SENT
	L"Al\u0131n",                                                  // STR_REPORT_COL_RECV
	L"\u0130yi ",                                                  // STR_REPORT_COL_BEST
	L"Ort.",                                                       // STR_REPORT_COL_AVRG
	L"K\u00F6t\u00FC",                                             // STR_REPORT_COL_WRST
	L"Son ",                                                       // STR_REPORT_COL_LAST
	L"Ana Bilgisayar",                                             // STR_REPORT_HTML_COL_HOST
	L"G\u00F6nderilen",                                            // STR_REPORT_HTML_COL_SENT
	L"Al\u0131nan",                                                // STR_REPORT_HTML_COL_RECV
	L"En \u0130yi",                                                // STR_REPORT_HTML_COL_BEST
	L"Ortalama",                                                   // STR_REPORT_HTML_COL_AVRG
	L"En K\u00F6t\u00FC",                                          // STR_REPORT_HTML_COL_WRST
	L"Son",                                                        // STR_REPORT_HTML_COL_LAST

	// Options dialog
	L"Se\u00E7enekler",                                            // STR_OPT_CAPTION
	L"&Tamam",                                                     // STR_OPT_OK
	L"&\u0130ptal",                                                // STR_OPT_CANCEL
	L"WinMTR v1.1.0, kutuk0 taraf\u0131ndan GPL v2 ile sunulmaktad\u0131r", // STR_OPT_TITLE
	L"Karanl\u0131k Mod destekli h\u0131zl\u0131 ve do\u011Fru a\u011F tan\u0131lama ve izleme arac\u0131.", // STR_OPT_DESC
	L"&Lisans ve Katk\u0131da Bulunanlar",                         // STR_OPT_LICENSE_BTN
	L"Aral\u0131k (sn):",                                          // STR_OPT_INTERVAL
	L"Ping boyutu (bayt):",                                        // STR_OPT_PING_SIZE
	L"Ge\u00E7mi\u015Fteki maks. kay\u0131t:",                     // STR_OPT_MAX_LRU
	L"Adlar\u0131 \u00E7\u00F6z\u00FCmle",                         // STR_OPT_RESOLVE_NAMES
	L"Karanl\u0131k mod",                                          // STR_OPT_DARK_MODE
	L"Dil:",                                                       // STR_OPT_LANGUAGE
	L"English",                                                    // STR_LANG_NAME_EN
	L"T\u00FCrk\u00E7e",                                           // STR_LANG_NAME_TR

	// License dialog
	L"Lisans ve Katk\u0131da Bulunanlar",                          // STR_LIC_CAPTION
	L"WinMTR v1.1.0 - GPL v2 ile lisanslanm\u0131\u015Ft\u0131r.", // STR_LIC_INFO
	L"Geli\u015Ftirici:",                                          // STR_LIC_DEVELOPED_BY
	L"Tamam",                                                      // STR_COMMON_OK

	// Properties dialog
	L"Ana bilgisayar \u00F6zellikleri",                            // STR_PROP_CAPTION
	L"Ana Bilgisayar",                                             // STR_PROP_GROUP_HOST
	L"Ad:",                                                        // STR_PROP_NAME
	L"IP Adresi:",                                                 // STR_PROP_IP
	L"Paketler",                                                   // STR_PROP_GROUP_PACKETS
	L"G\u00F6nderilen:",                                           // STR_PROP_SENT
	L"Al\u0131nan:",                                               // STR_PROP_RECV
	L"Kay\u0131p (%):",                                            // STR_PROP_LOSS
	L"Ping s\u00FCresi",                                           // STR_PROP_GROUP_PING
	L"Son:",                                                       // STR_PROP_LAST
	L"En \u0130yi:",                                               // STR_PROP_BEST
	L"Ortalama:",                                                  // STR_PROP_AVRG
	L"En K\u00F6t\u00FC:",                                         // STR_PROP_WORST

	// Help dialog
	L"WinMTR v1.1.0, kutuk0 taraf\u0131ndan GPL v2 ile sunulmaktad\u0131r", // STR_HELP_HEADER
	L"Kullan\u0131m: WinMTR [se\u00E7enekler] hedef_ana_bilgisayar", // STR_HELP_USAGE
	L"Se\u00E7enekler:",                                           // STR_HELP_OPTIONS
	L"     --interval, -i DE\u011EER. Ping aral\u0131\u011F\u0131n\u0131 ayarlar.", // STR_HELP_OPT_INTERVAL
	L"     --size, -s DE\u011EER. Ping boyutunu ayarlar.",         // STR_HELP_OPT_SIZE
	L"     --maxLRU, -m DE\u011EER. Ge\u00E7mi\u015Fteki maks. kay\u0131t say\u0131s\u0131n\u0131 ayarlar.", // STR_HELP_OPT_MAXLRU
	L"     --numeric, -n. Ana bilgisayar adlar\u0131n\u0131 \u00E7\u00F6z\u00FCmleme.", // STR_HELP_OPT_NUMERIC
	L"     --dark, -d. Karanl\u0131k modu etkinle\u015Ftirir.",    // STR_HELP_OPT_DARK
	L"     --light, -l. A\u00E7\u0131k modu etkinle\u015Ftirir.",  // STR_HELP_OPT_LIGHT
	L"     --lang, -g DE\u011EER. Dili ayarlar (en, tr).",         // STR_HELP_OPT_LANG
	L"     --help, -h. Bu yard\u0131m bilgisini g\u00F6sterir.",   // STR_HELP_OPT_HELP

	// ICMP error strings
	L"Yan\u0131t arabelle\u011Fi \u00E7ok k\u00FC\u00E7\u00FCk.",  // STR_ICMP_BUF_TOO_SMALL
	L"Hedef a\u011Fa ula\u015F\u0131lam\u0131yor.",                // STR_ICMP_DEST_NET_UNREACHABLE
	L"Hedef ana bilgisayara ula\u015F\u0131lam\u0131yor.",         // STR_ICMP_DEST_HOST_UNREACHABLE
	L"Hedef protokole ula\u015F\u0131lam\u0131yor.",               // STR_ICMP_DEST_PROT_UNREACHABLE
	L"Hedef ba\u011Flant\u0131 noktas\u0131na ula\u015F\u0131lam\u0131yor.", // STR_ICMP_DEST_PORT_UNREACHABLE
	L"Yetersiz IP kayna\u011F\u0131.",                             // STR_ICMP_NO_RESOURCES
	L"Ge\u00E7ersiz IP se\u00E7ene\u011Fi belirtildi.",            // STR_ICMP_BAD_OPTION
	L"Donan\u0131m hatas\u0131 olu\u015Ftu.",                      // STR_ICMP_HW_ERROR
	L"Paket \u00E7ok b\u00FCy\u00FCk.",                            // STR_ICMP_PACKET_TOO_BIG
	L"\u0130stek zaman a\u015F\u0131m\u0131na u\u011Frad\u0131.",  // STR_ICMP_REQ_TIMED_OUT
	L"Ge\u00E7ersiz istek.",                                       // STR_ICMP_BAD_REQ
	L"Ge\u00E7ersiz rota.",                                        // STR_ICMP_BAD_ROUTE
	L"Par\u00E7a birle\u015Ftirme s\u0131ras\u0131nda ya\u015Fam s\u00FCresi (TTL) doldu.", // STR_ICMP_TTL_EXPIRED_REASSEM
	L"Parametre sorunu.",                                          // STR_ICMP_PARAM_PROBLEM
	L"Veri paketleri i\u015Flenemeyecek kadar h\u0131zl\u0131 geliyor ve baz\u0131lar\u0131 at\u0131lm\u0131\u015F olabilir.", // STR_ICMP_SOURCE_QUENCH
	L"Bir IP se\u00E7ene\u011Fi \u00E7ok b\u00FCy\u00FCk.",        // STR_ICMP_OPTION_TOO_BIG
	L"Ge\u00E7ersiz hedef.",                                       // STR_ICMP_BAD_DESTINATION
	L"Genel hata."                                                 // STR_ICMP_GENERAL_FAILURE
};

} // namespace

WinMTRLang& WinMTRLang::Instance()
{
	static WinMTRLang instance;
	return instance;
}

WinMTRLang::WinMTRLang()
	: m_lang(WINMTR_LANG_EN)
{
	BuildCache();
}

WinMTRLang::~WinMTRLang()
{
}

void WinMTRLang::BuildCache()
{
	for (int i = 0; i < STR_COUNT; i++) {
		m_cache[WINMTR_LANG_EN][i] = WideToActiveCP(kStringsEN[i]);
		m_cache[WINMTR_LANG_TR][i] = WideToActiveCP(kStringsTR[i]);
	}
}

void WinMTRLang::SetLanguage(WinMTRLanguage lang)
{
	if (lang != WINMTR_LANG_EN && lang != WINMTR_LANG_TR) {
		lang = WINMTR_LANG_EN;
	}
	m_lang = lang;
}

const char* WinMTRLang::GetLanguageCode() const
{
	return LanguageToCode(m_lang);
}

const char* WinMTRLang::LanguageToCode(WinMTRLanguage lang)
{
	return (lang == WINMTR_LANG_TR) ? "tr" : "en";
}

bool WinMTRLang::ParseLanguageCode(const char* code, WinMTRLanguage& outLang)
{
	if (!code || code[0] == '\0') {
		return false;
	}
	if (_stricmp(code, "tr") == 0 ||
		_stricmp(code, "tr-tr") == 0 ||
		_stricmp(code, "tr_tr") == 0 ||
		_stricmp(code, "turkish") == 0 ||
		_stricmp(code, "turkce") == 0) {
		outLang = WINMTR_LANG_TR;
		return true;
	}
	if (_stricmp(code, "en") == 0 ||
		_stricmp(code, "en-us") == 0 ||
		_stricmp(code, "en_us") == 0 ||
		_stricmp(code, "english") == 0) {
		outLang = WINMTR_LANG_EN;
		return true;
	}
	return false;
}

WinMTRLanguage WinMTRLang::DetectDefaultLanguage()
{
	LANGID uiLang = ::GetUserDefaultUILanguage();
	if (PRIMARYLANGID(uiLang) == LANG_TURKISH) {
		return WINMTR_LANG_TR;
	}
	return WINMTR_LANG_EN;
}

WinMTRLanguage WinMTRLang::LoadLanguageFromRegistry(bool* pFoundInRegistry)
{
	if (pFoundInRegistry) {
		*pFoundInRegistry = false;
	}

	HKEY hKey = NULL;
	if (RegOpenKeyEx(HKEY_CURRENT_USER, "Software\\WinMTR\\Config", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
		char buf[32];
		DWORD size = sizeof(buf) - 1;
		DWORD type = 0;
		if (RegQueryValueEx(hKey, "Language", 0, &type, (LPBYTE)buf, &size) == ERROR_SUCCESS &&
			(type == REG_SZ || type == REG_EXPAND_SZ) && size > 0) {
			buf[size] = '\0';
			WinMTRLanguage parsed = WINMTR_LANG_EN;
			if (ParseLanguageCode(buf, parsed)) {
				RegCloseKey(hKey);
				if (pFoundInRegistry) {
					*pFoundInRegistry = true;
				}
				return parsed;
			}
		}
		RegCloseKey(hKey);
	}

	return DetectDefaultLanguage();
}

void WinMTRLang::SaveLanguageToRegistry(WinMTRLanguage lang)
{
	HKEY hKey = NULL;
	DWORD disp = 0;
	if (RegCreateKeyEx(HKEY_CURRENT_USER, "Software\\WinMTR\\Config", 0, NULL,
		REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, &disp) == ERROR_SUCCESS) {
		const char* code = LanguageToCode(lang);
		RegSetValueEx(hKey, "Language", 0, REG_SZ, (const BYTE*)code, (DWORD)(strlen(code) + 1));
		RegCloseKey(hKey);
	}
}

const char* WinMTRLang::Get(WinMTRStrId id) const
{
	return GetFor(m_lang, id);
}

const char* WinMTRLang::GetFor(WinMTRLanguage lang, WinMTRStrId id) const
{
	int langIdx = (lang == WINMTR_LANG_TR) ? WINMTR_LANG_TR : WINMTR_LANG_EN;
	if (id < 0 || id >= STR_COUNT) {
		return "";
	}
	return m_cache[langIdx][id].c_str();
}

const char* WinMTRLang::GetColumnName(int col) const
{
	if (col < 0 || col >= MTR_NR_COLS) {
		return "";
	}
	return Get((WinMTRStrId)(STR_COL_HOSTNAME + col));
}

const char* WinMTRLang::GetIcmpErrorMessage(unsigned long status) const
{
	switch (status) {
		case IP_BUF_TOO_SMALL:          return Get(STR_ICMP_BUF_TOO_SMALL);
		case IP_DEST_NET_UNREACHABLE:   return Get(STR_ICMP_DEST_NET_UNREACHABLE);
		case IP_DEST_HOST_UNREACHABLE:  return Get(STR_ICMP_DEST_HOST_UNREACHABLE);
		case IP_DEST_PROT_UNREACHABLE:  return Get(STR_ICMP_DEST_PROT_UNREACHABLE);
		case IP_DEST_PORT_UNREACHABLE:  return Get(STR_ICMP_DEST_PORT_UNREACHABLE);
		case IP_NO_RESOURCES:           return Get(STR_ICMP_NO_RESOURCES);
		case IP_BAD_OPTION:             return Get(STR_ICMP_BAD_OPTION);
		case IP_HW_ERROR:               return Get(STR_ICMP_HW_ERROR);
		case IP_PACKET_TOO_BIG:         return Get(STR_ICMP_PACKET_TOO_BIG);
		case IP_REQ_TIMED_OUT:          return Get(STR_ICMP_REQ_TIMED_OUT);
		case IP_BAD_REQ:                return Get(STR_ICMP_BAD_REQ);
		case IP_BAD_ROUTE:              return Get(STR_ICMP_BAD_ROUTE);
		case IP_TTL_EXPIRED_REASSEM:    return Get(STR_ICMP_TTL_EXPIRED_REASSEM);
		case IP_PARAM_PROBLEM:          return Get(STR_ICMP_PARAM_PROBLEM);
		case IP_SOURCE_QUENCH:          return Get(STR_ICMP_SOURCE_QUENCH);
		case IP_OPTION_TOO_BIG:         return Get(STR_ICMP_OPTION_TOO_BIG);
		case IP_BAD_DESTINATION:        return Get(STR_ICMP_BAD_DESTINATION);
		case IP_GENERAL_FAILURE:
		default:                        return Get(STR_ICMP_GENERAL_FAILURE);
	}
}

std::string WinMTRLang::WideToActiveCP(const wchar_t* wide)
{
	if (!wide || wide[0] == L'\0') {
		return std::string();
	}
	int needed = ::WideCharToMultiByte(CP_ACP, 0, wide, -1, NULL, 0, NULL, NULL);
	if (needed <= 1) {
		return std::string();
	}
	std::vector<char> buf(needed);
	::WideCharToMultiByte(CP_ACP, 0, wide, -1, &buf[0], needed, NULL, NULL);
	return std::string(&buf[0]);
}

std::wstring WinMTRLang::ActiveCPToWide(const char* text)
{
	if (!text || text[0] == '\0') {
		return std::wstring();
	}
	int needed = ::MultiByteToWideChar(CP_ACP, 0, text, -1, NULL, 0);
	if (needed <= 1) {
		return std::wstring();
	}
	std::vector<wchar_t> buf(needed);
	::MultiByteToWideChar(CP_ACP, 0, text, -1, &buf[0], needed);
	return std::wstring(&buf[0]);
}

std::string WinMTRLang::ActiveCPToUtf8(const char* text)
{
	if (!text || text[0] == '\0') {
		return std::string();
	}
	if (::GetACP() == CP_UTF8) {
		return std::string(text);
	}
	std::wstring wide = ActiveCPToWide(text);
	if (wide.empty()) {
		return std::string();
	}
	int needed = ::WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, NULL, 0, NULL, NULL);
	if (needed <= 1) {
		return std::string();
	}
	std::vector<char> buf(needed);
	::WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, &buf[0], needed, NULL, NULL);
	return std::string(&buf[0]);
}

int WinMTRLang::DisplayLength(const char* text)
{
	if (!text || text[0] == '\0') {
		return 0;
	}
	int wideLen = ::MultiByteToWideChar(CP_ACP, 0, text, -1, NULL, 0);
	return (wideLen > 1) ? (wideLen - 1) : (int)strlen(text);
}
