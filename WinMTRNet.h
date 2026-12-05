//*****************************************************************************
// FILE:            WinMTRNet.h
//
//
// DESCRIPTION:
//   
//
// NOTES:
//    
//
//*****************************************************************************

#ifndef WINMTRNET_H_
#define WINMTRNET_H_


class WinMTRDialog;

typedef ip_option_information IPINFO, *PIPINFO, FAR *LPIPINFO;

#ifdef _WIN64
typedef icmp_echo_reply32 ICMPECHO, *PICMPECHO, FAR *LPICMPECHO;
#else
typedef icmp_echo_reply ICMPECHO, *PICMPECHO, FAR *LPICMPECHO;
#endif

#define ECHO_REPLY_TIMEOUT 5000
#define MAX_HOPS 30

struct s_nethost {
  __int32 addr;		// IP as a decimal, big endian
  int xmit;			// number of PING packets sent
  int returned;		// number of ICMP echo replies received
  double total;		// total time in ms (high precision)
  double last;		// last time in ms
  double best;		// best time in ms
  double worst;		// worst time in ms
  unsigned long lastError;	// last ICMP error status when addr == 0
  char name[255];
};

struct DnsSharedState;

//*****************************************************************************
// CLASS:  WinMTRNet
//
//
//*****************************************************************************

class WinMTRNet {
	typedef HANDLE (WINAPI *LPFNICMPCREATEFILE)(VOID);
	typedef BOOL  (WINAPI *LPFNICMPCLOSEHANDLE)(HANDLE);
	typedef DWORD (WINAPI *LPFNICMPSENDECHO)(HANDLE, u_long, LPVOID, WORD, LPVOID, LPVOID, DWORD, DWORD);
	typedef DWORD (WINAPI *LPFNICMPSENDECHO2)(HANDLE, HANDLE, FARPROC, PVOID, u_long, LPVOID, WORD, LPVOID, LPVOID, DWORD, DWORD);
	typedef DWORD (WINAPI *LPFNICMPPARSEREPLIES)(LPVOID, DWORD);

public:

	WinMTRNet(WinMTRDialog *wp);
	~WinMTRNet();
	void	PrepareTrace();
	void	DoTrace(int address);
	void	ResetHops();
	void	StopTrace();

	int		GetAddr(int at);
	int		GetName(int at, char *n);
	double	GetBest(int at);
	double	GetWorst(int at);
	double	GetAvg(int at);
	int		GetPercent(int at);
	double	GetLast(int at);
	int		GetReturned(int at);
	int		GetXmit(int at);
	int		GetMax();

	int		GetSnapshot(s_nethost *outHosts, int maxCount);
	void	GetHostSnapshot(int at, s_nethost &outHost);

	void	SetAddr(int at, __int32 addr);
	void	SetName(int at, const char *n);
	void	SetBest(int at, double current);
	void	SetWorst(int at, double current);
	void	SetLast(int at, double last);
	void	AddReturned(int at);
	void	AddXmit(int at);

	void	RecordEchoReply(int at, double rtt, __int32 addr, bool isEchoReply = false);
	void	RecordEchoError(int at, unsigned long status);
	void	RecordTimeout(int at);
	DWORD	GetHopTimeoutMs(int at, DWORD intervalMs);
	void	NotifyUI(bool immediate = false);
	void	ClearPendingUIUpdate();

	static void   FormatIPv4(__int32 netAddr, char *buf, size_t bufSize);
	static int    CalcLossPercent(int xmit, int returned);
	static double CalcAvgMs(double total, int returned);

	WinMTRDialog			*wmtrdlg;
	__int32					last_remote_addr;
	volatile bool			tracing;
	bool					initialized;
	bool					wsaInitialized;
	HANDLE					hICMP;
	HANDLE					hStopEvent;
	LPFNICMPCREATEFILE		lpfnIcmpCreateFile;
	LPFNICMPCLOSEHANDLE		lpfnIcmpCloseHandle;
	LPFNICMPSENDECHO		lpfnIcmpSendEcho;
	LPFNICMPSENDECHO2		lpfnIcmpSendEcho2;
	LPFNICMPPARSEREPLIES	lpfnIcmpParseReplies;

	volatile LONG			traceGeneration;

	void	OnDnsResolved(int at, LONG generation, __int32 netAddr, const char *resolvedName, bool cacheHit);

private:
	int		GetMaxUnlocked() const;
	void	DispatchDnsLookup(int at, __int32 netAddr, LONG generation);
	void	RunAsyncTraceLoop(int address);
	void	RunThreadedTraceLoop(int address);

	HINSTANCE				hICMP_DLL;
	TCHAR					icmpDllName[32];

	struct s_nethost		host[MAX_HOPS > MaxHost ? MAX_HOPS : MaxHost];
	bool					dnsQueried[MaxHost];
	bool					reachedDest[MaxHost];
	CRITICAL_SECTION		ghCs;
	DnsSharedState			*dnsState;
	volatile LONGLONG		lastNotifyTick;
	volatile LONG			uiUpdatePending;
};

#endif	// ifndef WINMTRNET_H_
