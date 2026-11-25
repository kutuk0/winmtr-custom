//*****************************************************************************
// FILE:            WinMTRNet.cpp
//
//*****************************************************************************
#include "WinMTRGlobal.h"
#include "WinMTRNet.h"
#include "WinMTRDialog.h"
#include <iostream>
#include <sstream>
#include <map>
#include <string>
#include <vector>

#ifdef _DEBUG
#define TRACE_MSG(msg)										\
	do {													\
		std::ostringstream dbg_msg(std::ostringstream::out);\
		dbg_msg << msg << std::endl;						\
		OutputDebugString(dbg_msg.str().c_str());			\
	} while (0)
#else
#define TRACE_MSG(msg) do {} while (0)
#endif

#define IPFLAG_DONT_FRAGMENT	0x02

#ifndef NI_NAMEREQD
#define NI_NAMEREQD 0x04
#endif

typedef int (WSAAPI *LPFNGETNAMEINFO)(const struct sockaddr*, int, char*, DWORD, char*, DWORD, int);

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

struct DnsCacheEntry {
	std::string name;
	DWORD timestamp;
	bool positive;
};

CRITICAL_SECTION g_dnsCacheCs;
LONG g_dnsCacheInit = 0;
std::map<__int32, DnsCacheEntry> g_dnsCache;
const size_t DNS_CACHE_MAX_ENTRIES = 512;
const DWORD DNS_NEGATIVE_CACHE_TTL_MS = 60000;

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
	if (!it->second.positive) {
		DWORD elapsed = GetTickCount() - it->second.timestamp;
		if (elapsed >= DNS_NEGATIVE_CACHE_TTL_MS) {
			g_dnsCache.erase(it);
			return false;
		}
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
	entry.timestamp = GetTickCount();
	entry.positive = positive;
	g_dnsCache[netAddr] = entry;
}

const char* GetIcmpErrorMessage(ULONG status)
{
	switch (status) {
		case IP_BUF_TOO_SMALL:			return "Reply buffer too small.";
		case IP_DEST_NET_UNREACHABLE:	return "Destination network unreachable.";
		case IP_DEST_HOST_UNREACHABLE:	return "Destination host unreachable.";
		case IP_DEST_PROT_UNREACHABLE:	return "Destination protocol unreachable.";
		case IP_DEST_PORT_UNREACHABLE:	return "Destination port unreachable.";
		case IP_NO_RESOURCES:			return "Insufficient IP resources were available.";
		case IP_BAD_OPTION:				return "Bad IP option was specified.";
		case IP_HW_ERROR:				return "Hardware error occurred.";
		case IP_PACKET_TOO_BIG:			return "Packet was too big.";
		case IP_REQ_TIMED_OUT:			return "Request timed out.";
		case IP_BAD_REQ:				return "Bad request.";
		case IP_BAD_ROUTE:				return "Bad route.";
		case IP_TTL_EXPIRED_REASSEM:	return "The time to live expired during fragment reassembly.";
		case IP_PARAM_PROBLEM:			return "Parameter problem.";
		case IP_SOURCE_QUENCH:			return "Datagrams are arriving too fast to be processed and datagrams may have been discarded.";
		case IP_OPTION_TOO_BIG:			return "An IP option was too big.";
		case IP_BAD_DESTINATION:		return "Bad destination.";
		case IP_GENERAL_FAILURE:
		default:						return "General failure.";
	}
}

struct IcmpSlot {
	HANDLE hIcmp;
	HANDLE hEvent;
	char *repBuf;
	DWORD repSize;
	DWORD nextSendTick;
	bool inFlight;
	bool hasSentOnce;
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
	LPFNGETNAMEINFO fnGetNameInfo;

	DnsSharedState(WinMTRNet *net, LPFNGETNAMEINFO gni)
		: refCount(1), owner(net), fnGetNameInfo(gni)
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

WinMTRNet::WinMTRNet(WinMTRDialog *wp)
{
	InitializeCriticalSectionAndSpinCount(&ghCs, 4000);
	tracing = false;
	initialized = false;
	wmtrdlg = wp;
	last_remote_addr = 0;
	hICMP = INVALID_HANDLE_VALUE;
	hICMP_DLL = NULL;
	lstrcpyn(icmpDllName, _T("ICMP.DLL"), 32);
	hWS2_DLL = NULL;
	ownsWS2_DLL = false;
	lpfnIcmpCreateFile = NULL;
	lpfnIcmpCloseHandle = NULL;
	lpfnIcmpSendEcho = NULL;
	lpfnIcmpSendEcho2 = NULL;
	lpfnIcmpParseReplies = NULL;
	traceGeneration = 0;
	lastNotifyTick = 0;
	hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData)) {
		AfxMessageBox("Failed initializing windows sockets library!");
		dnsState = new DnsSharedState(this, NULL);
		return;
	}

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
			AfxMessageBox("Failed: Unable to locate ICMP.DLL!");
			dnsState = new DnsSharedState(this, NULL);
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
		AfxMessageBox("Wrong ICMP.DLL system library !");
		dnsState = new DnsSharedState(this, NULL);
		return;
	}

	hICMP = (HANDLE)lpfnIcmpCreateFile();
	if (hICMP == INVALID_HANDLE_VALUE) {
		AfxMessageBox("Error in ICMP.DLL !");
		dnsState = new DnsSharedState(this, NULL);
		return;
	}

	LPFNGETNAMEINFO fnGni = NULL;
	hWS2_DLL = GetModuleHandle(_T("ws2_32.dll"));
	if (!hWS2_DLL) {
		hWS2_DLL = LoadLibrary(_T("ws2_32.dll"));
		ownsWS2_DLL = (hWS2_DLL != NULL);
	}
	if (hWS2_DLL) {
		fnGni = (LPFNGETNAMEINFO)GetProcAddress(hWS2_DLL, "getnameinfo");
	}

	dnsState = new DnsSharedState(this, fnGni);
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
		if (hICMP_DLL) {
			FreeLibrary(hICMP_DLL);
		}
		WSACleanup();
	} else {
		if (hICMP_DLL) {
			FreeLibrary(hICMP_DLL);
		}
	}

	if (ownsWS2_DLL && hWS2_DLL) {
		FreeLibrary(hWS2_DLL);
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
		host[i].total = 0;
		host[i].last = 0;
		host[i].best = 0;
		host[i].worst = 0;
		host[i].name[0] = '\0';
		dnsQueried[i] = false;
	}
}

void WinMTRNet::DoTrace(int address)
{
	InterlockedIncrement(&traceGeneration);
	if (hStopEvent) {
		ResetEvent(hStopEvent);
	}
	tracing = true;
	ResetHops();
	last_remote_addr = address;

	if (lpfnIcmpSendEcho2 && lpfnIcmpParseReplies) {
		RunAsyncTraceLoop(address);
	} else {
		RunThreadedTraceLoop(address);
	}
}

void WinMTRNet::RunAsyncTraceLoop(int address)
{
	int nDataLen = wmtrdlg->pingsize;
	if (nDataLen < 1) nDataLen = DEFAULT_PING_SIZE;
	if (nDataLen > 8192) nDataLen = 8192;

	char achReqData[8192];
	memset(achReqData, 32, nDataLen);

	const DWORD repSize = (DWORD)(sizeof(ICMPECHO) + 8192);
	IcmpSlot *slots[MAX_HOPS];
	for (int i = 0; i < MAX_HOPS; i++) {
		slots[i] = NULL;
	}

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
		slot->nextSendTick = 0;
		slot->inFlight = false;
		slot->hasSentOnce = false;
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
		DWORD intervalMs = (cfgInterval > 0.0) ? (DWORD)(cfgInterval * 1000.0) : 0;
		int currentMax = GetMax();
		DWORD now = GetTickCount();
		DWORD minWait = INFINITE;

		for (int i = 0; i < currentMax && i < MAX_HOPS; i++) {
			IcmpSlot *slot = slots[i];
			if (slot->inFlight) {
				continue;
			}

			if (!slot->hasSentOnce || (LONG)(now - slot->nextSendTick) >= 0) {
				IPINFO stIPInfo;
				stIPInfo.Ttl = (UCHAR)(i + 1);
				stIPInfo.Tos = 0;
				stIPInfo.Flags = IPFLAG_DONT_FRAGMENT;
				stIPInfo.OptionsSize = 0;
				stIPInfo.OptionsData = NULL;

				ResetEvent(slot->hEvent);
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
					ECHO_REPLY_TIMEOUT);

				slot->hasSentOnce = true;

				if (ret == 0 && GetLastError() == ERROR_IO_PENDING) {
					slot->inFlight = true;
				} else if (ret != 0) {
					PICMPECHO reply = (PICMPECHO)slot->repBuf;
					if (reply->Status == IP_SUCCESS || reply->Status == IP_TTL_EXPIRED_TRANSIT) {
						RecordEchoReply(i, (int)reply->RoundTripTime, (__int32)reply->Address);
					} else {
						RecordEchoError(i, GetIcmpErrorMessage(reply->Status));
					}
					DWORD delay = (intervalMs > reply->RoundTripTime) ? (intervalMs - reply->RoundTripTime) : 0;
					slot->nextSendTick = now + delay;
					if (delay < minWait) minWait = delay;
				} else {
					RecordTimeout(i);
					slot->nextSendTick = now + intervalMs;
					if (intervalMs < minWait) minWait = intervalMs;
				}
			} else {
				DWORD rem = slot->nextSendTick - now;
				if (rem < minWait) minWait = rem;
			}
		}

		if (!tracing) break;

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
			if (w == WAIT_OBJECT_0 || !tracing) {
				break;
			}
			continue;
		}

		DWORD w = WaitForMultipleObjects(waitCount, waitHandles, FALSE, minWait);
		if (w == WAIT_OBJECT_0 || !tracing) {
			break;
		}

		if (w > WAIT_OBJECT_0 && w < WAIT_OBJECT_0 + waitCount) {
			DWORD afterWait = GetTickCount();
			double curInterval = wmtrdlg->interval;
			DWORD curIntervalMs = (curInterval > 0.0) ? (DWORD)(curInterval * 1000.0) : 0;

			// Drain all signaled reply events in this batch so higher-TTL slots aren't starved
			for (DWORD k = w - WAIT_OBJECT_0; k < waitCount; k++) {
				if (k != (w - WAIT_OBJECT_0) && WaitForSingleObject(waitHandles[k], 0) != WAIT_OBJECT_0) {
					continue;
				}
				int idx = slotMap[k];
				IcmpSlot *slot = slots[idx];
				slot->inFlight = false;
				ResetEvent(slot->hEvent);

				DWORD replyCount = lpfnIcmpParseReplies(slot->repBuf, slot->repSize);
				if (idx < GetMax()) {
					if (replyCount != 0) {
						PICMPECHO reply = (PICMPECHO)slot->repBuf;
						TRACE_MSG("TTL " << (idx + 1) << " reply TTL " << (int)reply->Options.Ttl << " Status " << reply->Status << " Reply count " << replyCount);
						if (reply->Status == IP_SUCCESS || reply->Status == IP_TTL_EXPIRED_TRANSIT) {
							RecordEchoReply(idx, (int)reply->RoundTripTime, (__int32)reply->Address);
						} else {
							RecordEchoError(idx, GetIcmpErrorMessage(reply->Status));
						}
						DWORD delay = (curIntervalMs > reply->RoundTripTime) ? (curIntervalMs - reply->RoundTripTime) : 0;
						slot->nextSendTick = afterWait + delay;
					} else {
						RecordTimeout(idx);
						slot->nextSendTick = afterWait + curIntervalMs;
					}
				}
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
					if (slot->hEvent) CloseHandle(slot->hEvent);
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

	IPINFO stIPInfo;
	char achReqData[8192];
	char achRepData[sizeof(ICMPECHO) + 8192];

	stIPInfo.Ttl = (UCHAR)ttl;
	stIPInfo.Tos = 0;
	stIPInfo.Flags = IPFLAG_DONT_FRAGMENT;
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

		DWORD dwReplyCount = wmtrnet->lpfnIcmpSendEcho(
			threadIcmp, address, achReqData, (WORD)nDataLen,
			&stIPInfo, achRepData, sizeof(achRepData), ECHO_REPLY_TIMEOUT);

		if (!wmtrnet->tracing) break;

		PICMPECHO icmp_echo_reply = (PICMPECHO)achRepData;
		if (dwReplyCount != 0) {
			TRACE_MSG("TTL " << ttl << " reply TTL " << (int)icmp_echo_reply->Options.Ttl << " Status " << icmp_echo_reply->Status << " Reply count " << dwReplyCount);

			if (icmp_echo_reply->Status == IP_SUCCESS || icmp_echo_reply->Status == IP_TTL_EXPIRED_TRANSIT) {
				wmtrnet->RecordEchoReply(ttl - 1, (int)icmp_echo_reply->RoundTripTime, (__int32)icmp_echo_reply->Address);
			} else {
				wmtrnet->RecordEchoError(ttl - 1, GetIcmpErrorMessage(icmp_echo_reply->Status));
			}

			double intervalMsD = wmtrnet->wmtrdlg->interval * 1000.0;
			if (intervalMsD > (double)icmp_echo_reply->RoundTripTime) {
				DWORD sleepMs = (DWORD)(intervalMsD - (double)icmp_echo_reply->RoundTripTime);
				if (sleepMs > 0) {
					if (WaitForSingleObject(wmtrnet->hStopEvent, sleepMs) == WAIT_OBJECT_0) {
						break;
					}
				}
			}
		} else {
			wmtrnet->RecordTimeout(ttl - 1);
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
	ScopedCS lock(&ghCs);
	return (int)ntohl((u_long)host[at].addr);
}

int WinMTRNet::GetName(int at, char *n)
{
	ScopedCS lock(&ghCs);
	if (host[at].name[0] == '\0') {
		FormatIPv4(host[at].addr, n, 255);
	} else {
		strncpy(n, host[at].name, 254);
		n[254] = '\0';
	}
	return 0;
}

int WinMTRNet::GetBest(int at)
{
	ScopedCS lock(&ghCs);
	return host[at].best;
}

int WinMTRNet::GetWorst(int at)
{
	ScopedCS lock(&ghCs);
	return host[at].worst;
}

int WinMTRNet::GetAvg(int at)
{
	ScopedCS lock(&ghCs);
	return host[at].returned == 0 ? 0 : (int)(host[at].total / (unsigned long)host[at].returned);
}

int WinMTRNet::GetPercent(int at)
{
	ScopedCS lock(&ghCs);
	return (host[at].xmit == 0) ? 0 : (100 - (100 * host[at].returned / host[at].xmit));
}

int WinMTRNet::GetLast(int at)
{
	ScopedCS lock(&ghCs);
	return host[at].last;
}

int WinMTRNet::GetReturned(int at)
{
	ScopedCS lock(&ghCs);
	return host[at].returned;
}

int WinMTRNet::GetXmit(int at)
{
	ScopedCS lock(&ghCs);
	return host[at].xmit;
}

int WinMTRNet::GetMaxUnlocked() const
{
	int max = MAX_HOPS;

	for (int i = 0; i < MAX_HOPS; i++) {
		if (host[i].addr == last_remote_addr && last_remote_addr != 0) {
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
	ScopedCS lock(&ghCs);
	outHost = host[at];
}

void WinMTRNet::LaunchDnsLookup(int at, __int32 netAddr)
{
	if (!wmtrdlg->useDNS || dnsQueried[at] || !dnsState) {
		return;
	}
	dnsQueried[at] = true;

	std::string cached;
	if (LookupDnsCache(netAddr, cached)) {
		strncpy(host[at].name, cached.c_str(), sizeof(host[at].name) - 1);
		host[at].name[sizeof(host[at].name) - 1] = '\0';
		return;
	}

	dns_resolver_thread *dnt = new dns_resolver_thread;
	dnt->index = at;
	dnt->netAddr = netAddr;
	dnt->generation = traceGeneration;
	dnt->state = dnsState;
	dnsState->AddRef();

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
	bool discovered = false;
	{
		ScopedCS lock(&ghCs);
		if (host[at].addr == 0 && addr != 0) {
			TRACE_MSG("Start DnsResolverThread for new address " << addr << ". Old addr value was " << host[at].addr);
			host[at].addr = addr;
			discovered = true;
			LaunchDnsLookup(at, addr);
		}
	}
	if (discovered) {
		NotifyUI(true);
	}
}

void WinMTRNet::SetName(int at, const char *n)
{
	ScopedCS lock(&ghCs);
	strncpy(host[at].name, n, sizeof(host[at].name) - 1);
	host[at].name[sizeof(host[at].name) - 1] = '\0';
}

void WinMTRNet::SetBest(int at, int current)
{
	ScopedCS lock(&ghCs);
	if (host[at].best > current || host[at].returned == 0) {
		host[at].best = current;
	}
	if (host[at].worst < current) {
		host[at].worst = current;
	}
}

void WinMTRNet::SetWorst(int at, int current)
{
	// Maintained for interface compatibility; worst is updated atomically in RecordEchoReply/SetBest.
	(void)at;
	(void)current;
}

void WinMTRNet::SetLast(int at, int last)
{
	ScopedCS lock(&ghCs);
	host[at].last = last;
	host[at].total += (unsigned long)last;
}

void WinMTRNet::AddReturned(int at)
{
	ScopedCS lock(&ghCs);
	host[at].returned++;
}

void WinMTRNet::AddXmit(int at)
{
	ScopedCS lock(&ghCs);
	host[at].xmit++;
}

void WinMTRNet::RecordEchoReply(int at, int rtt, __int32 addr)
{
	bool newHop = false;
	{
		ScopedCS lock(&ghCs);
		host[at].xmit++;
		if (host[at].returned == 0 || host[at].best > rtt) {
			host[at].best = rtt;
		}
		if (host[at].worst < rtt) {
			host[at].worst = rtt;
		}
		host[at].last = rtt;
		host[at].total += (unsigned long)rtt;
		host[at].returned++;
		if (host[at].addr == 0 && addr != 0) {
			host[at].addr = addr;
			newHop = true;
			LaunchDnsLookup(at, addr);
		}
	}
	NotifyUI(newHop);
}

void WinMTRNet::RecordEchoError(int at, const char *errMsg)
{
	{
		ScopedCS lock(&ghCs);
		host[at].xmit++;
		if (host[at].addr == 0) {
			strncpy(host[at].name, errMsg, sizeof(host[at].name) - 1);
			host[at].name[sizeof(host[at].name) - 1] = '\0';
		}
	}
	NotifyUI(false);
}

void WinMTRNet::RecordTimeout(int at)
{
	{
		ScopedCS lock(&ghCs);
		host[at].xmit++;
	}
	NotifyUI(false);
}

void WinMTRNet::NotifyUI(bool immediate)
{
	if (!wmtrdlg || !::IsWindow(wmtrdlg->m_hWnd)) {
		return;
	}
	LONG now = (LONG)GetTickCount();
	LONG prev = lastNotifyTick;
	if (!immediate && (DWORD)(now - prev) < 100) {
		return;
	}
	if (InterlockedCompareExchange(&lastNotifyTick, now, prev) == prev || immediate) {
		if (immediate) {
			InterlockedExchange(&lastNotifyTick, now);
		}
		::PostMessage(wmtrdlg->m_hWnd, WM_WINMTR_UPDATE, 0, 0);
	}
}

void WinMTRNet::OnDnsResolved(int at, LONG generation, __int32 netAddr, const char *resolvedName, bool cacheHit)
{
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

	LPFNGETNAMEINFO fnGni = state->fnGetNameInfo;
	if (fnGni != NULL) {
		struct sockaddr_in sa;
		memset(&sa, 0, sizeof(sa));
		sa.sin_family = AF_INET;
		sa.sin_addr.s_addr = (u_long)netAddr;
		if (fnGni((const struct sockaddr*)&sa, sizeof(sa), resolved, sizeof(resolved), NULL, 0, NI_NAMEREQD) == 0 && resolved[0] != '\0') {
			positive = true;
		}
	} else {
		struct hostent *phent = gethostbyaddr((const char*)&netAddr, sizeof(netAddr), AF_INET);
		if (phent && phent->h_name && phent->h_name[0] != '\0') {
			strncpy(resolved, phent->h_name, sizeof(resolved) - 1);
			resolved[sizeof(resolved) - 1] = '\0';
			positive = true;
		}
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
