//*****************************************************************************
// FILE:            WinMTRNet.cpp
//
//*****************************************************************************
#include "WinMTRGlobal.h"
#include "WinMTRNet.h"
#include "WinMTRDialog.h"
#include "WinMTRLang.h"
#include <iostream>
#include <sstream>
#include <map>
#include <string>
#include <vector>
#include <chrono>

#ifdef _DEBUG
#define TRACE_MSG(msg)										\
	do {													\
		std::ostringstream dbg_msg(std::ostringstream::out);\
		dbg_msg << msg << std::endl;						\
		OutputDebugStringA(dbg_msg.str().c_str());			\
	} while (0)
#else
#define TRACE_MSG(msg) do {} while (0)
#endif

#define IPFLAG_DONT_FRAGMENT	0x02

#ifndef NI_NAMEREQD
#define NI_NAMEREQD 0x04
#endif

typedef UINT (WINAPI *LPFNTIMEBEGINPERIOD)(UINT);
typedef UINT (WINAPI *LPFNTIMEENDPERIOD)(UINT);

namespace {

class ScopedCS {
public:
	explicit ScopedCS(CRITICAL_SECTION *cs) : cs_(cs) {
		EnterCriticalSection(cs_);
	}
	~ScopedCS() {
		LeaveCriticalSection(cs_);
	}
private:
	CRITICAL_SECTION *cs_;
	ScopedCS(const ScopedCS&);
	ScopedCS& operator=(const ScopedCS&);
};

class ScopedTimerResolution {
public:
	ScopedTimerResolution() : m_hWinmm(NULL), m_fnEnd(NULL), m_active(false) {
		m_hWinmm = LoadLibrary(_T("winmm.dll"));
		if (m_hWinmm) {
			LPFNTIMEBEGINPERIOD fnBegin = (LPFNTIMEBEGINPERIOD)GetProcAddress(m_hWinmm, "timeBeginPeriod");
			m_fnEnd = (LPFNTIMEENDPERIOD)GetProcAddress(m_hWinmm, "timeEndPeriod");
			if (fnBegin && m_fnEnd && fnBegin(1) == 0) {
				m_active = true;
			}
		}
	}
	~ScopedTimerResolution() {
		if (m_active && m_fnEnd) {
			m_fnEnd(1);
		}
		if (m_hWinmm) {
			FreeLibrary(m_hWinmm);
		}
	}
private:
	HMODULE m_hWinmm;
	LPFNTIMEENDPERIOD m_fnEnd;
	bool m_active;
	ScopedTimerResolution(const ScopedTimerResolution&);
	ScopedTimerResolution& operator=(const ScopedTimerResolution&);
};

class ScopedThreadPriority {
public:
	explicit ScopedThreadPriority(int targetPriority)
		: m_thread(GetCurrentThread()), m_prevPriority(THREAD_PRIORITY_ERROR_RETURN), m_changed(false)
	{
		int prev = GetThreadPriority(m_thread);
		if (prev != THREAD_PRIORITY_ERROR_RETURN && prev != targetPriority) {
			if (SetThreadPriority(m_thread, targetPriority)) {
				m_prevPriority = prev;
				m_changed = true;
			}
		}
	}
	~ScopedThreadPriority() {
		if (m_changed) {
			SetThreadPriority(m_thread, m_prevPriority);
		}
	}
private:
	HANDLE m_thread;
	int m_prevPriority;
	bool m_changed;
	ScopedThreadPriority(const ScopedThreadPriority&);
	ScopedThreadPriority& operator=(const ScopedThreadPriority&);
};

struct DnsCacheEntry {
	std::string name;
	ULONGLONG timestamp;
	bool positive;
};

CRITICAL_SECTION g_dnsCacheCs;
LONG g_dnsCacheInit = 0;
std::map<__int32, DnsCacheEntry> g_dnsCache;
const size_t DNS_CACHE_MAX_ENTRIES = 512;
const ULONGLONG DNS_NEGATIVE_CACHE_TTL_MS = 60000ULL;
const ULONGLONG DNS_POSITIVE_CACHE_TTL_MS = 600000ULL;

void EnsureDnsCacheInit()
{
	if (InterlockedCompareExchange(&g_dnsCacheInit, 1, 0) == 0) {
		InitializeCriticalSectionAndSpinCount(&g_dnsCacheCs, 4000);
		InterlockedExchange(&g_dnsCacheInit, 2);
	} else {
		while (g_dnsCacheInit != 2) {
			Sleep(0);
		}
	}
}

bool LookupDnsCache(__int32 netAddr, std::string &outName)
{
	EnsureDnsCacheInit();
	ScopedCS lock(&g_dnsCacheCs);
	std::map<__int32, DnsCacheEntry>::iterator it = g_dnsCache.find(netAddr);
	if (it == g_dnsCache.end()) {
		return false;
	}
	ULONGLONG elapsed = GetTickCount64() - it->second.timestamp;
	ULONGLONG ttl = it->second.positive ? DNS_POSITIVE_CACHE_TTL_MS : DNS_NEGATIVE_CACHE_TTL_MS;
	if (elapsed >= ttl) {
		g_dnsCache.erase(it);
		return false;
	}
	outName = it->second.name;
	return true;
}

void StoreDnsCache(__int32 netAddr, const std::string &name, bool positive)
{
	EnsureDnsCacheInit();
	ScopedCS lock(&g_dnsCacheCs);
	if (g_dnsCache.size() >= DNS_CACHE_MAX_ENTRIES) {
		g_dnsCache.clear();
	}
	DnsCacheEntry entry;
	entry.name = name;
	entry.timestamp = GetTickCount64();
	entry.positive = positive;
	g_dnsCache[netAddr] = entry;
}

std::string GetIcmpErrorMessageUtf8(ULONG status)
{
	return WinMTRLang::WideToUtf8(WinMTRLang::Instance().GetIcmpErrorMessage(status));
}

bool IsNonTimeoutIcmpStatusError(DWORD status)
{
	return (status > IP_STATUS_BASE && status <= IP_GENERAL_FAILURE && status != IP_REQ_TIMED_OUT);
}

typedef std::chrono::steady_clock SteadyClock;
typedef SteadyClock::time_point TimePoint;

double MeasureElapsedMs(const TimePoint &start, const TimePoint &end)
{
	auto us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
	if (us < 0) us = 0;
	return (double)us / 1000.0;
}

struct IcmpSlot {
	HANDLE hIcmp;
	HANDLE hEvent;
	char *repBuf;
	DWORD repSize;
	TimePoint sendTime;
	TimePoint nextSendTime;
	bool inFlight;
};

enum ParsedReplyKind {
	REPLY_TIMEOUT = 0,
	REPLY_ECHO,
	REPLY_ERROR
};

struct ParsedReply {
	int idx;
	ParsedReplyKind kind;
	double rttMs;
	__int32 addr;
	bool isEchoReply;
	unsigned long errorStatus;
};

struct PendingDnsJob {
	int index;
	__int32 netAddr;
	LONG generation;
};

struct SlotCleanupParams {
	std::vector<IcmpSlot*> slots;
	BOOL (WINAPI *fnCloseHandle)(HANDLE);
	TCHAR dllName[32];
};

unsigned __stdcall SlotCleanupThread(void *p)
{
	SlotCleanupParams *params = (SlotCleanupParams*)p;
	HMODULE hDll = LoadLibrary(params->dllName);
	for (size_t i = 0; i < params->slots.size(); i++) {
		IcmpSlot *slot = params->slots[i];
		if (slot->hIcmp && slot->hIcmp != INVALID_HANDLE_VALUE) {
			params->fnCloseHandle(slot->hIcmp);
		}
		if (slot->hEvent) {
			WaitForSingleObject(slot->hEvent, 5000);
			CloseHandle(slot->hEvent);
		}
		delete[] slot->repBuf;
		delete slot;
	}
	delete params;
	if (hDll) {
		FreeLibraryAndExitThread(hDll, 0);
	}
	return 0;
}

} // namespace

struct DnsSharedState {
	CRITICAL_SECTION cs;
	volatile LONG refCount;
	WinMTRNet *owner;

	explicit DnsSharedState(WinMTRNet *net)
		: refCount(1), owner(net)
	{
		InitializeCriticalSectionAndSpinCount(&cs, 4000);
	}

	void AddRef() {
		InterlockedIncrement(&refCount);
	}

	void Release() {
		if (InterlockedDecrement(&refCount) == 0) {
			DeleteCriticalSection(&cs);
			delete this;
		}
	}
};

struct trace_thread {
	int			address;
	WinMTRNet	*winmtr;
	int			ttl;
	int			dataLen;
};

struct dns_resolver_thread {
	int				index;
	__int32			netAddr;
	LONG			generation;
	DnsSharedState	*state;
};

unsigned __stdcall TraceThread(void *p);
unsigned __stdcall DnsResolverThread(void *p);
VOID CALLBACK DnsThreadpoolCallback(PTP_CALLBACK_INSTANCE instance, PVOID context);

void WinMTRNet::FormatIPv4(__int32 netAddr, char *buf, size_t bufSize)
{
	if (!buf || bufSize == 0) return;
	if (netAddr == 0) {
		buf[0] = '\0';
		return;
	}
	u_long hostOrder = ntohl((u_long)netAddr);
	_snprintf(buf, bufSize, "%u.%u.%u.%u",
		(unsigned int)((hostOrder >> 24) & 0xff),
		(unsigned int)((hostOrder >> 16) & 0xff),
		(unsigned int)((hostOrder >> 8) & 0xff),
		(unsigned int)(hostOrder & 0xff));
	buf[bufSize - 1] = '\0';
}

int WinMTRNet::CalcLossPercent(int xmit, int returned)
{
	if (xmit <= 0) return 0;
	if (returned >= xmit) return 0;
	if (returned <= 0) return 100;
	__int64 lost = (__int64)xmit - (__int64)returned;
	int pct = (int)((lost * 100 + xmit / 2) / xmit);
	if (pct < 1) pct = 1;
	if (pct > 100) pct = 100;
	return pct;
}

double WinMTRNet::CalcAvgMs(double total, int returned)
{
	if (returned <= 0) return 0.0;
	return total / (double)returned;
}

WinMTRNet::WinMTRNet(WinMTRDialog *wp)
{
	InitializeCriticalSectionAndSpinCount(&ghCs, 4000);
	tracing = false;
	initialized = false;
	wsaInitialized = false;
	wmtrdlg = wp;
	last_remote_addr = 0;
	hICMP = INVALID_HANDLE_VALUE;
	hICMP_DLL = NULL;
	lstrcpyn(icmpDllName, _T("ICMP.DLL"), 32);
	lpfnIcmpCreateFile = NULL;
	lpfnIcmpCloseHandle = NULL;
	lpfnIcmpSendEcho = NULL;
	lpfnIcmpSendEcho2 = NULL;
	lpfnIcmpParseReplies = NULL;
	traceGeneration = 0;
	lastNotifyTick = 0;
	uiUpdatePending = 0;
	hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData)) {
		AfxMessageBox(MTR_TR(STR_ERR_WSA_STARTUP));
		dnsState = new DnsSharedState(this);
		return;
	}
	wsaInitialized = true;

	// Prefer IPHLPAPI.DLL (exports IcmpSendEcho2 & IcmpParseReplies on XP+), fallback to ICMP.DLL
	hICMP_DLL = LoadLibrary(_T("IPHLPAPI.DLL"));
	if (hICMP_DLL != NULL) {
		lstrcpyn(icmpDllName, _T("IPHLPAPI.DLL"), 32);
		lpfnIcmpCreateFile   = (LPFNICMPCREATEFILE)GetProcAddress(hICMP_DLL, "IcmpCreateFile");
		lpfnIcmpCloseHandle  = (LPFNICMPCLOSEHANDLE)GetProcAddress(hICMP_DLL, "IcmpCloseHandle");
		lpfnIcmpSendEcho     = (LPFNICMPSENDECHO)GetProcAddress(hICMP_DLL, "IcmpSendEcho");
		lpfnIcmpSendEcho2    = (LPFNICMPSENDECHO2)GetProcAddress(hICMP_DLL, "IcmpSendEcho2");
		lpfnIcmpParseReplies = (LPFNICMPPARSEREPLIES)GetProcAddress(hICMP_DLL, "IcmpParseReplies");
		if (!lpfnIcmpCreateFile || !lpfnIcmpCloseHandle || !lpfnIcmpSendEcho) {
			FreeLibrary(hICMP_DLL);
			hICMP_DLL = NULL;
		}
	}

	if (hICMP_DLL == NULL) {
		hICMP_DLL = LoadLibrary(_T("ICMP.DLL"));
		if (hICMP_DLL == NULL) {
			AfxMessageBox(MTR_TR(STR_ERR_ICMP_DLL_MISSING));
			dnsState = new DnsSharedState(this);
			return;
		}
		lstrcpyn(icmpDllName, _T("ICMP.DLL"), 32);
		lpfnIcmpCreateFile   = (LPFNICMPCREATEFILE)GetProcAddress(hICMP_DLL, "IcmpCreateFile");
		lpfnIcmpCloseHandle  = (LPFNICMPCLOSEHANDLE)GetProcAddress(hICMP_DLL, "IcmpCloseHandle");
		lpfnIcmpSendEcho     = (LPFNICMPSENDECHO)GetProcAddress(hICMP_DLL, "IcmpSendEcho");
		lpfnIcmpSendEcho2    = (LPFNICMPSENDECHO2)GetProcAddress(hICMP_DLL, "IcmpSendEcho2");
		lpfnIcmpParseReplies = (LPFNICMPPARSEREPLIES)GetProcAddress(hICMP_DLL, "IcmpParseReplies");
	}

	if ((!lpfnIcmpCreateFile) || (!lpfnIcmpCloseHandle) || (!lpfnIcmpSendEcho)) {
		AfxMessageBox(MTR_TR(STR_ERR_ICMP_DLL_WRONG));
		dnsState = new DnsSharedState(this);
		return;
	}

	hICMP = (HANDLE)lpfnIcmpCreateFile();
	if (hICMP == INVALID_HANDLE_VALUE) {
		AfxMessageBox(MTR_TR(STR_ERR_ICMP_DLL_ERROR));
		dnsState = new DnsSharedState(this);
		return;
	}

	dnsState = new DnsSharedState(this);
	ResetHops();
	initialized = true;
}

WinMTRNet::~WinMTRNet()
{
	if (dnsState) {
		EnterCriticalSection(&dnsState->cs);
		dnsState->owner = NULL;
		LeaveCriticalSection(&dnsState->cs);
		dnsState->Release();
		dnsState = NULL;
	}

	if (initialized) {
		if (hICMP != INVALID_HANDLE_VALUE && lpfnIcmpCloseHandle) {
			lpfnIcmpCloseHandle(hICMP);
		}
	}
	if (hICMP_DLL) {
		FreeLibrary(hICMP_DLL);
	}
	if (wsaInitialized) {
		WSACleanup();
		wsaInitialized = false;
	}

	if (hStopEvent) {
		CloseHandle(hStopEvent);
	}
	DeleteCriticalSection(&ghCs);
}

void WinMTRNet::ResetHops()
{
	ScopedCS lock(&ghCs);
	for (int i = 0; i < MaxHost; i++) {
		host[i].addr = 0;
		host[i].xmit = 0;
		host[i].returned = 0;
		host[i].total = 0.0;
		host[i].last = 0.0;
		host[i].best = 0.0;
		host[i].worst = 0.0;
		host[i].lastError = 0;
		host[i].name[0] = '\0';
		dnsQueried[i] = false;
		reachedDest[i] = false;
	}
}

void WinMTRNet::PrepareTrace()
{
	InterlockedIncrement(&traceGeneration);
	InterlockedExchange(&uiUpdatePending, 0);
	if (hStopEvent) {
		ResetEvent(hStopEvent);
	}
	tracing = true;
	ResetHops();
}

void WinMTRNet::DoTrace(int address)
{
	if (!initialized || address == 0 || !tracing) {
		return;
	}

	last_remote_addr = address;

	ScopedTimerResolution timerRes;
	ScopedThreadPriority threadPrio(THREAD_PRIORITY_HIGHEST);

	if (lpfnIcmpSendEcho2 && lpfnIcmpParseReplies) {
		RunAsyncTraceLoop(address);
	} else {
		RunThreadedTraceLoop(address);
	}
}

DWORD WinMTRNet::GetHopTimeoutMs(int at, DWORD intervalMs)
{
	if (at < 0 || at >= MaxHost) {
		return ECHO_REPLY_TIMEOUT;
	}
	int xmit = 0, returned = 0;
	double worst = 0.0;
	{
		ScopedCS lock(&ghCs);
		xmit = host[at].xmit;
		returned = host[at].returned;
		worst = host[at].worst;
	}

	// First probe for any hop gets full 5000ms timeout so very slow links are never misclassified
	if (xmit == 0) {
		return ECHO_REPLY_TIMEOUT;
	}

	// Known unresponsive hop: keep probes synchronized with live hops while still allowing late replies
	if (returned == 0) {
		DWORD baseSilent = (xmit == 1) ? 2000 : 1500;
		DWORD silentTimeout = (intervalMs > baseSilent) ? intervalMs : baseSilent;
		if (silentTimeout < 1200) silentTimeout = 1200;
		return (silentTimeout > ECHO_REPLY_TIMEOUT) ? ECHO_REPLY_TIMEOUT : silentTimeout;
	}

	// Live hop: adapt timeout to observed latency so single drops recover quickly without false timeouts
	DWORD adaptive = (DWORD)(worst * 4.0) + 750;
	DWORD floorMs = (intervalMs > 1200) ? intervalMs : 1200;
	if (intervalMs > 0 && intervalMs <= 1000) {
		DWORD twoCycle = intervalMs * 2;
		if (twoCycle > floorMs) floorMs = twoCycle;
	}
	if (adaptive < floorMs) adaptive = floorMs;
	if (adaptive > ECHO_REPLY_TIMEOUT) adaptive = ECHO_REPLY_TIMEOUT;
	return adaptive;
}

void WinMTRNet::RunAsyncTraceLoop(int address)
{
	int nDataLen = wmtrdlg->pingsize;
	if (nDataLen < 1) nDataLen = DEFAULT_PING_SIZE;
	if (nDataLen > 8192) nDataLen = 8192;

	char achReqData[8192];
	memset(achReqData, 32, nDataLen);

	// Allow fragmentation only when payload exceeds standard 1500B Ethernet IP+ICMP MTU (1472B payload)
	const UCHAR ipFlags = (nDataLen <= 1472) ? IPFLAG_DONT_FRAGMENT : 0;

	// Cache-friendly reply buffer with +64B headroom for ICMP error trailer & IO_STATUS_BLOCK
	const int minPayload = (nDataLen < 64) ? 64 : nDataLen;
	const DWORD repSize = (DWORD)(sizeof(ICMPECHO) + minPayload + 64);
	IcmpSlot *slots[MAX_HOPS];
	for (int i = 0; i < MAX_HOPS; i++) {
		slots[i] = NULL;
	}

	double initInterval = wmtrdlg->interval;
	__int64 initIntervalUs = (initInterval > 0.0) ? (__int64)(initInterval * 1000000.0 + 0.5) : 0;
	__int64 staggerUs = 5000;
	if (initIntervalUs > 0 && initIntervalUs < 300000) {
		staggerUs = initIntervalUs / MAX_HOPS;
		if (staggerUs < 1000) staggerUs = 1000;
	}

	TimePoint startTime = SteadyClock::now();
	bool slotsReady = true;
	for (int i = 0; i < MAX_HOPS; i++) {
		HANDLE hSlotIcmp = lpfnIcmpCreateFile();
		HANDLE hSlotEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
		if (hSlotIcmp == INVALID_HANDLE_VALUE || hSlotIcmp == NULL || hSlotEvent == NULL) {
			if (hSlotIcmp && hSlotIcmp != INVALID_HANDLE_VALUE) lpfnIcmpCloseHandle(hSlotIcmp);
			if (hSlotEvent) CloseHandle(hSlotEvent);
			slotsReady = false;
			break;
		}
		IcmpSlot *slot = new IcmpSlot;
		slot->hIcmp = hSlotIcmp;
		slot->hEvent = hSlotEvent;
		slot->repBuf = new char[repSize];
		slot->repSize = repSize;
		slot->sendTime = startTime;
		// Steady-clock stagger avoids CoPP bursts and never collapses into 15.6ms tick buckets
		slot->nextSendTime = startTime + std::chrono::microseconds(staggerUs * i);
		slot->inFlight = false;
		slots[i] = slot;
	}

	if (!slotsReady) {
		for (int i = 0; i < MAX_HOPS; i++) {
			if (slots[i]) {
				lpfnIcmpCloseHandle(slots[i]->hIcmp);
				CloseHandle(slots[i]->hEvent);
				delete[] slots[i]->repBuf;
				delete slots[i];
			}
		}
		RunThreadedTraceLoop(address);
		return;
	}

	while (tracing) {
		double cfgInterval = wmtrdlg->interval;
		__int64 intervalUs = (cfgInterval > 0.0) ? (__int64)(cfgInterval * 1000000.0 + 0.5) : 0;
		DWORD intervalMs = (DWORD)(intervalUs / 1000);
		int currentMax = GetMax();
		TimePoint now = SteadyClock::now();

		bool anyInFlightBeforeSend = false;
		for (int i = 0; i < MAX_HOPS; i++) {
			if (slots[i]->inFlight) {
				anyInFlightBeforeSend = true;
				break;
			}
		}

		// When probes are already in flight, send at most one due probe before re-checking
		// WaitForMultipleObjects so arriving replies are timestamped with minimal delay.
		for (int i = 0; i < currentMax && i < MAX_HOPS; i++) {
			if (i > 0 && i >= GetMax()) {
				break;
			}
			IcmpSlot *slot = slots[i];
			if (slot->inFlight) {
				continue;
			}

			if (now >= slot->nextSendTime) {
				IPINFO stIPInfo;
				stIPInfo.Ttl = (UCHAR)(i + 1);
				stIPInfo.Tos = 0;
				stIPInfo.Flags = ipFlags;
				stIPInfo.OptionsSize = 0;
				stIPInfo.OptionsData = NULL;

				memset(slot->repBuf, 0, sizeof(ICMPECHO));
				ResetEvent(slot->hEvent);

				DWORD hopTimeout = GetHopTimeoutMs(i, intervalMs);
				slot->sendTime = SteadyClock::now();
				DWORD ret = lpfnIcmpSendEcho2(
					slot->hIcmp,
					slot->hEvent,
					NULL,
					NULL,
					(u_long)address,
					achReqData,
					(WORD)nDataLen,
					&stIPInfo,
					slot->repBuf,
					slot->repSize,
					hopTimeout);

				if (ret == 0 && GetLastError() == ERROR_IO_PENDING) {
					slot->inFlight = true;
				} else if (ret != 0) {
					TimePoint recvTime = SteadyClock::now();
					double rttMs = MeasureElapsedMs(slot->sendTime, recvTime);
					PICMPECHO reply = (PICMPECHO)slot->repBuf;
					if (reply->Status == IP_SUCCESS || reply->Status == IP_TTL_EXPIRED_TRANSIT) {
						RecordEchoReply(i, rttMs, (__int32)reply->Address, reply->Status == IP_SUCCESS);
					} else if (IsNonTimeoutIcmpStatusError(reply->Status)) {
						RecordEchoError(i, reply->Status);
					} else {
						RecordTimeout(i);
					}
					TimePoint targetNext = slot->sendTime + std::chrono::microseconds(intervalUs);
					if (targetNext < recvTime) {
						targetNext = recvTime;
					}
					slot->nextSendTime = targetNext;
				} else {
					TimePoint errTime = SteadyClock::now();
					DWORD err = GetLastError();
					if (IsNonTimeoutIcmpStatusError(err)) {
						RecordEchoError(i, err);
					} else {
						RecordTimeout(i);
					}
					TimePoint targetNext = slot->sendTime + std::chrono::microseconds(intervalUs);
					if (targetNext < errTime) {
						targetNext = errTime;
					}
					slot->nextSendTime = targetNext;
				}

				if (anyInFlightBeforeSend || slot->inFlight) {
					break;
				}
				now = SteadyClock::now();
			}
		}

		if (!tracing) break;

		currentMax = GetMax();
		TimePoint afterSendNow = SteadyClock::now();
		DWORD minWait = INFINITE;
		for (int i = 0; i < currentMax && i < MAX_HOPS; i++) {
			if (!slots[i]->inFlight) {
				auto remUs = std::chrono::duration_cast<std::chrono::microseconds>(slots[i]->nextSendTime - afterSendNow).count();
				if (remUs <= 0) {
					minWait = 0;
					break;
				}
				// Ceiling conversion prevents sub-ms early spin-wakeups
				DWORD waitMs = (DWORD)((remUs + 999) / 1000);
				if (waitMs < minWait) {
					minWait = waitMs;
				}
			}
		}

		HANDLE waitHandles[MAX_HOPS + 1];
		int slotMap[MAX_HOPS + 1];
		DWORD waitCount = 0;

		waitHandles[waitCount] = hStopEvent;
		slotMap[waitCount] = -1;
		waitCount++;

		for (int i = 0; i < MAX_HOPS; i++) {
			if (slots[i]->inFlight) {
				waitHandles[waitCount] = slots[i]->hEvent;
				slotMap[waitCount] = i;
				waitCount++;
			}
		}

		if (waitCount == 1) {
			DWORD w = WaitForSingleObject(hStopEvent, minWait);
			if (w == WAIT_OBJECT_0 || w == WAIT_FAILED || !tracing) {
				break;
			}
			continue;
		}

		DWORD w = WaitForMultipleObjects(waitCount, waitHandles, FALSE, minWait);
		if (w == WAIT_OBJECT_0 || w == WAIT_FAILED || !tracing) {
			break;
		}

		if (w > WAIT_OBJECT_0 && w < WAIT_OBJECT_0 + waitCount) {
			TimePoint recvTime = SteadyClock::now();
			double curInterval = wmtrdlg->interval;
			__int64 curIntervalUs = (curInterval > 0.0) ? (__int64)(curInterval * 1000000.0 + 0.5) : 0;

			// Phase 1: Parse all signaled replies and compute RTTs immediately (lock-free)
			ParsedReply batch[MAX_HOPS];
			int batchCount = 0;
			int maxAtWake = GetMax();

			for (DWORD k = w - WAIT_OBJECT_0; k < waitCount; k++) {
				if (k != (w - WAIT_OBJECT_0) && WaitForSingleObject(waitHandles[k], 0) != WAIT_OBJECT_0) {
					continue;
				}
				int idx = slotMap[k];
				IcmpSlot *slot = slots[idx];
				slot->inFlight = false;
				ResetEvent(slot->hEvent);

				DWORD replyCount = lpfnIcmpParseReplies(slot->repBuf, slot->repSize);
				if (idx < maxAtWake) {
					ParsedReply &pr = batch[batchCount++];
					pr.idx = idx;
					pr.rttMs = 0.0;
					pr.addr = 0;
					pr.isEchoReply = false;
					pr.errorStatus = 0;

					if (replyCount != 0) {
						double rttMs = MeasureElapsedMs(slot->sendTime, recvTime);
						PICMPECHO reply = (PICMPECHO)slot->repBuf;
						TRACE_MSG("TTL " << (idx + 1) << " reply TTL " << (int)reply->Options.Ttl << " Status " << reply->Status << " Reply count " << replyCount);
						if (reply->Status == IP_SUCCESS || reply->Status == IP_TTL_EXPIRED_TRANSIT) {
							pr.kind = REPLY_ECHO;
							pr.rttMs = rttMs;
							pr.addr = (__int32)reply->Address;
							pr.isEchoReply = (reply->Status == IP_SUCCESS);
						} else if (IsNonTimeoutIcmpStatusError(reply->Status)) {
							pr.kind = REPLY_ERROR;
							pr.errorStatus = reply->Status;
						} else {
							pr.kind = REPLY_TIMEOUT;
						}
					} else {
						DWORD err = GetLastError();
						if (IsNonTimeoutIcmpStatusError(err)) {
							pr.kind = REPLY_ERROR;
							pr.errorStatus = err;
						} else {
							pr.kind = REPLY_TIMEOUT;
						}
					}

					// Drift-free schedule anchored to sendTime (no burst catch-up after long timeouts)
					TimePoint targetNext = slot->sendTime + std::chrono::microseconds(curIntervalUs);
					if (targetNext < recvTime) {
						targetNext = recvTime;
					}
					slot->nextSendTime = targetNext;
				}
			}

			// Phase 2: Commit the entire batch under a single ghCs lock, then dispatch DNS & UI outside the lock
			if (batchCount > 0) {
				PendingDnsJob dnsJobs[MAX_HOPS];
				int dnsJobCount = 0;
				bool anyNewHop = false;

				{
					ScopedCS lock(&ghCs);
					for (int b = 0; b < batchCount; b++) {
						const ParsedReply &pr = batch[b];
						int at = pr.idx;
						if (at < 0 || at >= MaxHost || at >= GetMaxUnlocked()) {
							continue;
						}

						if (pr.kind == REPLY_ECHO) {
							double rtt = (pr.rttMs < 0.0) ? 0.0 : pr.rttMs;
							host[at].xmit++;
							if (host[at].returned == 0 || host[at].best > rtt) {
								host[at].best = rtt;
							}
							if (host[at].returned == 0 || host[at].worst < rtt) {
								host[at].worst = rtt;
							}
							host[at].last = rtt;
							host[at].total += rtt;
							host[at].returned++;
							if (pr.isEchoReply) {
								reachedDest[at] = true;
							}
							if (host[at].addr == 0 && pr.addr != 0) {
								host[at].addr = pr.addr;
								host[at].lastError = 0;
								host[at].name[0] = '\0';
								anyNewHop = true;
								if (wmtrdlg->useDNS && !dnsQueried[at] && dnsState) {
									dnsQueried[at] = true;
									dnsJobs[dnsJobCount].index = at;
									dnsJobs[dnsJobCount].netAddr = pr.addr;
									dnsJobs[dnsJobCount].generation = traceGeneration;
									dnsJobCount++;
								}
							}
						} else if (pr.kind == REPLY_ERROR) {
							host[at].xmit++;
							if (host[at].addr == 0) {
								host[at].lastError = pr.errorStatus;
								std::string errMsg = GetIcmpErrorMessageUtf8(pr.errorStatus);
								strncpy(host[at].name, errMsg.c_str(), sizeof(host[at].name) - 1);
								host[at].name[sizeof(host[at].name) - 1] = '\0';
							}
						} else {
							host[at].xmit++;
						}
					}
				}

				for (int j = 0; j < dnsJobCount; j++) {
					DispatchDnsLookup(dnsJobs[j].index, dnsJobs[j].netAddr, dnsJobs[j].generation);
				}

				NotifyUI(anyNewHop);
			}
		}
	}

	// Fast cleanup: close idle slots immediately, give in-flight slots 25ms, detach any remaining slow timeouts
	std::vector<IcmpSlot*> pendingSlots;
	HANDLE pendingEvents[MAX_HOPS];
	int pendingCount = 0;

	for (int i = 0; i < MAX_HOPS; i++) {
		IcmpSlot *slot = slots[i];
		if (!slot->inFlight) {
			lpfnIcmpCloseHandle(slot->hIcmp);
			CloseHandle(slot->hEvent);
			delete[] slot->repBuf;
			delete slot;
		} else {
			pendingSlots.push_back(slot);
			pendingEvents[pendingCount++] = slot->hEvent;
		}
	}

	if (pendingCount > 0) {
		WaitForMultipleObjects(pendingCount, pendingEvents, TRUE, 25);
		std::vector<IcmpSlot*> stillPending;
		for (size_t i = 0; i < pendingSlots.size(); i++) {
			IcmpSlot *slot = pendingSlots[i];
			if (WaitForSingleObject(slot->hEvent, 0) == WAIT_OBJECT_0) {
				lpfnIcmpCloseHandle(slot->hIcmp);
				CloseHandle(slot->hEvent);
				delete[] slot->repBuf;
				delete slot;
			} else {
				stillPending.push_back(slot);
			}
		}
		if (!stillPending.empty()) {
			SlotCleanupParams *params = new SlotCleanupParams;
			params->slots.swap(stillPending);
			params->fnCloseHandle = lpfnIcmpCloseHandle;
			lstrcpyn(params->dllName, icmpDllName, 32);
			HANDLE hCleanup = (HANDLE)_beginthreadex(NULL, 0, SlotCleanupThread, params, 0, NULL);
			if (hCleanup) {
				CloseHandle(hCleanup);
			} else {
				for (size_t i = 0; i < params->slots.size(); i++) {
					IcmpSlot *slot = params->slots[i];
					if (slot->hIcmp && slot->hIcmp != INVALID_HANDLE_VALUE) {
						params->fnCloseHandle(slot->hIcmp);
					}
					if (slot->hEvent) {
						WaitForSingleObject(slot->hEvent, 5000);
						CloseHandle(slot->hEvent);
					}
					delete[] slot->repBuf;
					delete slot;
				}
				delete params;
			}
		}
	}
}

void WinMTRNet::RunThreadedTraceLoop(int address)
{
	HANDLE hThreads[MAX_HOPS];
	DWORD threadCount = 0;
	int nDataLen = wmtrdlg->pingsize;
	if (nDataLen < 1) nDataLen = DEFAULT_PING_SIZE;
	if (nDataLen > 8192) nDataLen = 8192;

	for (int i = 0; i < MAX_HOPS; i++) {
		trace_thread *current = new trace_thread;
		current->address = address;
		current->winmtr = this;
		current->ttl = i + 1;
		current->dataLen = nDataLen;
		HANDLE h = (HANDLE)_beginthreadex(NULL, 0, TraceThread, current, 0, NULL);
		if (h != NULL) {
			hThreads[threadCount++] = h;
		} else {
			delete current;
		}
	}

	if (threadCount > 0) {
		WaitForMultipleObjects(threadCount, hThreads, TRUE, INFINITE);
		for (DWORD i = 0; i < threadCount; i++) {
			CloseHandle(hThreads[i]);
		}
	}
}

void WinMTRNet::StopTrace()
{
	tracing = false;
	if (hStopEvent) {
		SetEvent(hStopEvent);
	}
}

unsigned __stdcall TraceThread(void *p)
{
	trace_thread* current = (trace_thread*)p;
	WinMTRNet *wmtrnet = current->winmtr;
	const int ttl = current->ttl;
	const int address = current->address;
	const int nDataLen = current->dataLen;
	delete current;

	TRACE_MSG("Thread with TTL=" << ttl << " started.");
	ScopedThreadPriority threadPrio(THREAD_PRIORITY_HIGHEST);

	if (ttl > 1) {
		DWORD staggerMs = (DWORD)((ttl - 1) * 5);
		if (WaitForSingleObject(wmtrnet->hStopEvent, staggerMs) == WAIT_OBJECT_0) {
			return 0;
		}
	}

	IPINFO stIPInfo;
	char achReqData[8192];
	char achRepData[sizeof(ICMPECHO) + 8192 + 64];

	stIPInfo.Ttl = (UCHAR)ttl;
	stIPInfo.Tos = 0;
	stIPInfo.Flags = (nDataLen <= 1472) ? IPFLAG_DONT_FRAGMENT : 0;
	stIPInfo.OptionsSize = 0;
	stIPInfo.OptionsData = NULL;

	memset(achReqData, 32, nDataLen);

	HANDLE threadIcmp = wmtrnet->lpfnIcmpCreateFile();
	bool ownsIcmp = (threadIcmp != INVALID_HANDLE_VALUE && threadIcmp != NULL);
	if (!ownsIcmp) {
		threadIcmp = wmtrnet->hICMP;
	}

	while (wmtrnet->tracing) {
		if (ttl > wmtrnet->GetMax()) break;

		memset(achRepData, 0, sizeof(ICMPECHO));
		double cfgInt = wmtrnet->wmtrdlg->interval;
		DWORD intMs = (cfgInt > 0.0) ? (DWORD)(cfgInt * 1000.0) : 0;
		DWORD hopTimeout = wmtrnet->GetHopTimeoutMs(ttl - 1, intMs);
		TimePoint sendTime = SteadyClock::now();
		DWORD dwReplyCount = wmtrnet->lpfnIcmpSendEcho(
			threadIcmp, address, achReqData, (WORD)nDataLen,
			&stIPInfo, achRepData, sizeof(achRepData), hopTimeout);
		TimePoint recvTime = SteadyClock::now();

		if (!wmtrnet->tracing || ttl > wmtrnet->GetMax()) break;

		PICMPECHO icmp_echo_reply = (PICMPECHO)achRepData;
		if (dwReplyCount != 0) {
			double rttMs = MeasureElapsedMs(sendTime, recvTime);
			TRACE_MSG("TTL " << ttl << " reply TTL " << (int)icmp_echo_reply->Options.Ttl << " Status " << icmp_echo_reply->Status << " Reply count " << dwReplyCount);

			if (icmp_echo_reply->Status == IP_SUCCESS || icmp_echo_reply->Status == IP_TTL_EXPIRED_TRANSIT) {
				wmtrnet->RecordEchoReply(ttl - 1, rttMs, (__int32)icmp_echo_reply->Address, icmp_echo_reply->Status == IP_SUCCESS);
			} else if (IsNonTimeoutIcmpStatusError(icmp_echo_reply->Status)) {
				wmtrnet->RecordEchoError(ttl - 1, icmp_echo_reply->Status);
			} else {
				wmtrnet->RecordTimeout(ttl - 1);
			}

			double cfgInterval = wmtrnet->wmtrdlg->interval;
			__int64 intervalUs = (cfgInterval > 0.0) ? (__int64)(cfgInterval * 1000000.0 + 0.5) : 0;
			TimePoint targetNext = sendTime + std::chrono::microseconds(intervalUs);
			TimePoint afterRecord = SteadyClock::now();
			auto remUs = std::chrono::duration_cast<std::chrono::microseconds>(targetNext - afterRecord).count();
			if (remUs > 0) {
				DWORD sleepMs = (DWORD)((remUs + 999) / 1000);
				if (sleepMs > 0) {
					if (WaitForSingleObject(wmtrnet->hStopEvent, sleepMs) == WAIT_OBJECT_0) {
						break;
					}
				}
			}
		} else {
			DWORD err = GetLastError();
			if (IsNonTimeoutIcmpStatusError(err)) {
				wmtrnet->RecordEchoError(ttl - 1, err);
			} else {
				wmtrnet->RecordTimeout(ttl - 1);
			}
		}
	}

	if (ownsIcmp) {
		wmtrnet->lpfnIcmpCloseHandle(threadIcmp);
	}

	TRACE_MSG("Thread with TTL=" << ttl << " stopped.");
	return 0;
}

int WinMTRNet::GetAddr(int at)
{
	if (at < 0 || at >= MaxHost) return 0;
	ScopedCS lock(&ghCs);
	return (int)ntohl((u_long)host[at].addr);
}

int WinMTRNet::GetName(int at, char *n)
{
	if (!n) return -1;
	if (at < 0 || at >= MaxHost) {
		n[0] = '\0';
		return -1;
	}
	ScopedCS lock(&ghCs);
	if (host[at].name[0] == '\0') {
		FormatIPv4(host[at].addr, n, 255);
	} else {
		strncpy(n, host[at].name, 254);
		n[254] = '\0';
	}
	return 0;
}

double WinMTRNet::GetBest(int at)
{
	if (at < 0 || at >= MaxHost) return 0.0;
	ScopedCS lock(&ghCs);
	return host[at].best;
}

double WinMTRNet::GetWorst(int at)
{
	if (at < 0 || at >= MaxHost) return 0.0;
	ScopedCS lock(&ghCs);
	return host[at].worst;
}

double WinMTRNet::GetAvg(int at)
{
	if (at < 0 || at >= MaxHost) return 0.0;
	ScopedCS lock(&ghCs);
	return CalcAvgMs(host[at].total, host[at].returned);
}

int WinMTRNet::GetPercent(int at)
{
	if (at < 0 || at >= MaxHost) return 0;
	ScopedCS lock(&ghCs);
	return CalcLossPercent(host[at].xmit, host[at].returned);
}

double WinMTRNet::GetLast(int at)
{
	if (at < 0 || at >= MaxHost) return 0.0;
	ScopedCS lock(&ghCs);
	return host[at].last;
}

int WinMTRNet::GetReturned(int at)
{
	if (at < 0 || at >= MaxHost) return 0;
	ScopedCS lock(&ghCs);
	return host[at].returned;
}

int WinMTRNet::GetXmit(int at)
{
	if (at < 0 || at >= MaxHost) return 0;
	ScopedCS lock(&ghCs);
	return host[at].xmit;
}

int WinMTRNet::GetMaxUnlocked() const
{
	int max = MAX_HOPS;

	for (int i = 0; i < MAX_HOPS; i++) {
		if ((last_remote_addr != 0 && host[i].addr == last_remote_addr) || reachedDest[i]) {
			max = i + 1;
			break;
		}
	}

	if (max == MAX_HOPS) {
		while ((max > 1) && (host[max - 1].addr == host[max - 2].addr) && (host[max - 1].addr != 0)) {
			max--;
		}
	}

	return max;
}

int WinMTRNet::GetMax()
{
	ScopedCS lock(&ghCs);
	return GetMaxUnlocked();
}

int WinMTRNet::GetSnapshot(s_nethost *outHosts, int maxCount)
{
	ScopedCS lock(&ghCs);
	int nh = GetMaxUnlocked();
	if (nh > maxCount) nh = maxCount;
	for (int i = 0; i < nh; i++) {
		outHosts[i] = host[i];
	}
	return nh;
}

void WinMTRNet::GetHostSnapshot(int at, s_nethost &outHost)
{
	if (at < 0 || at >= MaxHost) {
		memset(&outHost, 0, sizeof(outHost));
		return;
	}
	ScopedCS lock(&ghCs);
	outHost = host[at];
}

void WinMTRNet::DispatchDnsLookup(int at, __int32 netAddr, LONG generation)
{
	if (at < 0 || at >= MaxHost || !dnsState) {
		return;
	}

	std::string cached;
	if (LookupDnsCache(netAddr, cached)) {
		OnDnsResolved(at, generation, netAddr, cached.c_str(), true);
		return;
	}

	dns_resolver_thread *dnt = new dns_resolver_thread;
	dnt->index = at;
	dnt->netAddr = netAddr;
	dnt->generation = generation;
	dnt->state = dnsState;
	dnsState->AddRef();

	if (TrySubmitThreadpoolCallback(DnsThreadpoolCallback, dnt, NULL)) {
		return;
	}

	HANDLE hDns = (HANDLE)_beginthreadex(NULL, 0, DnsResolverThread, dnt, 0, NULL);
	if (hDns != NULL) {
		CloseHandle(hDns);
	} else {
		dnsState->Release();
		delete dnt;
	}
}

void WinMTRNet::SetAddr(int at, __int32 addr)
{
	if (at < 0 || at >= MaxHost) return;
	bool discovered = false;
	bool needDns = false;
	LONG gen = 0;
	{
		ScopedCS lock(&ghCs);
		if (host[at].addr == 0 && addr != 0) {
			TRACE_MSG("Start DNS lookup for new address " << addr << ". Old addr value was " << host[at].addr);
			host[at].addr = addr;
			// Clear any previous error string (e.g. "Request timed out.") now that a valid hop responded
			host[at].lastError = 0;
			host[at].name[0] = '\0';
			discovered = true;
			if (wmtrdlg->useDNS && !dnsQueried[at] && dnsState) {
				dnsQueried[at] = true;
				needDns = true;
				gen = traceGeneration;
			}
		}
	}
	if (needDns) {
		DispatchDnsLookup(at, addr, gen);
	}
	if (discovered) {
		NotifyUI(true);
	}
}

void WinMTRNet::SetName(int at, const char *n)
{
	if (at < 0 || at >= MaxHost || !n) return;
	ScopedCS lock(&ghCs);
	strncpy(host[at].name, n, sizeof(host[at].name) - 1);
	host[at].name[sizeof(host[at].name) - 1] = '\0';
}

void WinMTRNet::SetBest(int at, double current)
{
	if (at < 0 || at >= MaxHost) return;
	if (current < 0.0) current = 0.0;
	ScopedCS lock(&ghCs);
	if (host[at].best > current || host[at].returned == 0) {
		host[at].best = current;
	}
	if (host[at].worst < current || host[at].returned == 0) {
		host[at].worst = current;
	}
}

void WinMTRNet::SetWorst(int at, double current)
{
	// Maintained for interface compatibility; worst is updated atomically in RecordEchoReply/SetBest.
	(void)at;
	(void)current;
}

void WinMTRNet::SetLast(int at, double last)
{
	if (at < 0 || at >= MaxHost) return;
	if (last < 0.0) last = 0.0;
	ScopedCS lock(&ghCs);
	host[at].last = last;
	host[at].total += last;
}

void WinMTRNet::AddReturned(int at)
{
	if (at < 0 || at >= MaxHost) return;
	ScopedCS lock(&ghCs);
	host[at].returned++;
}

void WinMTRNet::AddXmit(int at)
{
	if (at < 0 || at >= MaxHost) return;
	ScopedCS lock(&ghCs);
	host[at].xmit++;
}

void WinMTRNet::RecordEchoReply(int at, double rtt, __int32 addr, bool isEchoReply)
{
	if (at < 0 || at >= MaxHost) return;
	if (rtt < 0.0) rtt = 0.0;
	bool newHop = false;
	bool needDns = false;
	LONG gen = 0;
	{
		ScopedCS lock(&ghCs);
		host[at].xmit++;
		if (host[at].returned == 0 || host[at].best > rtt) {
			host[at].best = rtt;
		}
		if (host[at].returned == 0 || host[at].worst < rtt) {
			host[at].worst = rtt;
		}
		host[at].last = rtt;
		host[at].total += rtt;
		host[at].returned++;
		if (isEchoReply) {
			reachedDest[at] = true;
		}
		if (host[at].addr == 0 && addr != 0) {
			host[at].addr = addr;
			// Clear any previous error string (e.g. "Request timed out.") now that a valid hop responded
			host[at].lastError = 0;
			host[at].name[0] = '\0';
			newHop = true;
			if (wmtrdlg->useDNS && !dnsQueried[at] && dnsState) {
				dnsQueried[at] = true;
				needDns = true;
				gen = traceGeneration;
			}
		}
	}
	if (needDns) {
		DispatchDnsLookup(at, addr, gen);
	}
	NotifyUI(newHop);
}

void WinMTRNet::RecordEchoError(int at, unsigned long status)
{
	if (at < 0 || at >= MaxHost) return;
	{
		ScopedCS lock(&ghCs);
		host[at].xmit++;
		if (host[at].addr == 0) {
			host[at].lastError = status;
			std::string errMsg = GetIcmpErrorMessageUtf8(status);
			strncpy(host[at].name, errMsg.c_str(), sizeof(host[at].name) - 1);
			host[at].name[sizeof(host[at].name) - 1] = '\0';
		}
	}
	NotifyUI(false);
}

void WinMTRNet::RecordTimeout(int at)
{
	if (at < 0 || at >= MaxHost) return;
	{
		ScopedCS lock(&ghCs);
		host[at].xmit++;
	}
	NotifyUI(false);
}

void WinMTRNet::ClearPendingUIUpdate()
{
	InterlockedExchange(&uiUpdatePending, 0);
}

void WinMTRNet::NotifyUI(bool immediate)
{
	if (!wmtrdlg || !::IsWindow(wmtrdlg->m_hWnd)) {
		return;
	}
	LONGLONG now = (LONGLONG)GetTickCount64();
	LONGLONG prev = InterlockedCompareExchange64(&lastNotifyTick, 0, 0);
	if (!immediate && (ULONGLONG)(now - prev) < 60ULL) {
		return;
	}
	if (InterlockedCompareExchange(&uiUpdatePending, 1, 0) == 0) {
		InterlockedExchange64(&lastNotifyTick, now);
		if (!::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 0, 0)) {
			InterlockedExchange(&uiUpdatePending, 0);
		}
	}
}

void WinMTRNet::OnDnsResolved(int at, LONG generation, __int32 netAddr, const char *resolvedName, bool cacheHit)
{
	if (at < 0 || at >= MaxHost || !resolvedName) return;
	bool updated = false;
	{
		ScopedCS lock(&ghCs);
		if (traceGeneration == generation && host[at].addr == netAddr) {
			strncpy(host[at].name, resolvedName, sizeof(host[at].name) - 1);
			host[at].name[sizeof(host[at].name) - 1] = '\0';
			updated = true;
		}
	}
	(void)cacheHit;
	if (updated) {
		NotifyUI(true);
	}
}

VOID CALLBACK DnsThreadpoolCallback(PTP_CALLBACK_INSTANCE instance, PVOID context)
{
	(void)instance;
	DnsResolverThread(context);
}

unsigned __stdcall DnsResolverThread(void *p)
{
	TRACE_MSG("DNS resolver thread started.");
	dns_resolver_thread *dnt = (dns_resolver_thread*)p;
	DnsSharedState *state = dnt->state;
	const int index = dnt->index;
	const __int32 netAddr = dnt->netAddr;
	const LONG generation = dnt->generation;
	delete dnt;

	char resolved[255];
	resolved[0] = '\0';
	bool positive = false;

	struct sockaddr_in sa;
	memset(&sa, 0, sizeof(sa));
	sa.sin_family = AF_INET;
	sa.sin_addr.s_addr = (u_long)netAddr;
	if (getnameinfo((const struct sockaddr*)&sa, sizeof(sa), resolved, sizeof(resolved), NULL, 0, NI_NAMEREQD) == 0 && resolved[0] != '\0') {
		positive = true;
	}

	if (!positive) {
		WinMTRNet::FormatIPv4(netAddr, resolved, sizeof(resolved));
	}

	StoreDnsCache(netAddr, resolved, positive);

	EnterCriticalSection(&state->cs);
	if (state->owner != NULL) {
		state->owner->OnDnsResolved(index, generation, netAddr, resolved, false);
	}
	LeaveCriticalSection(&state->cs);

	state->Release();
	TRACE_MSG("DNS resolver thread stopped.");
	return 0;
}
