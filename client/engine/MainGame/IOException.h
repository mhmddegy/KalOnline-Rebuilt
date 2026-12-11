#ifndef	_IOEXCEPTION_H_
#define	_IOEXCEPTION_H_

#pragma warning(disable: 4509)
// nonstandard extension used: 'function' uses SEH and 'object' has destructor
#define BEFORE	__try {
#define AFTER	} __except (CIOException::Filter(GetExceptionInformation())) { \
				ELOG("%s:%d(%s) exception\n", __FILE__, __LINE__, __TIMESTAMP__);
#define	FIN   }
#define FIN_EXCEPTION CIOException::SendMail(); ExitProcess(1); }
#define	THROW_EXCEPTION	RaiseException(0xe0000001, 0, 0, 0)


class CIOException
{
public:
	class CInit
	{
	public:
		CInit();
		~CInit();
	};
	friend class CIOException::CInit;

	static void	Open(const char *szMailServer, const char *szMailFrom, const char *szMailTo);
	static BOOL Enable();
	static BOOL IsEnable();
	static BOOL	Disable();
	static void SendMail();
	static int Filter(LPEXCEPTION_POINTERS pExp);
	static void	DumpStack(int nThread, HANDLE *hThread, unsigned *nThreadId);
	static void Lock() { EnterCriticalSection(&s_lock); }
	static void Unlock() { LeaveCriticalSection(&s_lock); }
	static BOOL	ToggleRaise();

	static BOOL SendMail( const char *host, const char *from, const char *to, const char *body);

protected:

	static CRITICAL_SECTION s_lock;
};

#define EASSERT(expr) if (!(expr)) EBREAK();
void ELOG(LPCSTR lpszFormat, ...);
void __stdcall EBREAK();

#endif // _IOEXCEPTION_H_

