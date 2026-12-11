#pragma once

class XFile {
public:
	enum SeekPosition {
		begin	= 0x0,	//	파일의 선두에서.
		current	= 0x1,	//	파일에 있는 현재의 위치에서.
		end		= 0x2	//	파일의 끝에서.
	};

	XFile();
	XFile(void *pFile, DWORD size);
	~XFile();

	void	Open(void *pVoid, DWORD size);
	void	Close();

	UINT	Read(void *lpBuf, UINT uiCount);

	long	Seek(long lOffset, UINT nFrom);
	DWORD	SeekToEnd()	{ return Seek( 0L, XFile::end);	}
	void	SeekToBegin() { Seek( 0L, XFile::begin); }
	DWORD	GetLength()	const { return (DWORD)(m_pViewEnd - m_pViewBegin); }
	DWORD	GetPosition() const { return (DWORD)(m_pView - m_pViewBegin); }

    char*   _getPointerStart() { return m_pViewBegin; }
    char*   _getPointerEnd() { return m_pViewEnd; }

	char *	m_pView;
	char *	m_pViewBegin;
	char *	m_pViewEnd;
};

class XFileZip : public XFile {
public:
	XFileZip();
	~XFileZip();

	BOOL	Open(LPCSTR szPath);
	BOOL	Open(LPCSTR szPath, LPCSTR szArchiveName);
	void	Close();

protected:
	void *	m_z_file;
	void *	m_buffer;
};

class XFileEx : public XFileZip {
public:	
	XFileEx();
	~XFileEx();

	BOOL	Open(LPCSTR szPath);
	void	Close();

	DWORD	Touch();

	HANDLE	m_hFile;
	HANDLE	m_hMapping;
};

class XFileCRC : public XFileEx
{
public:	
	UINT	Read(void *lpBuf, UINT uiCount);

	DWORD	m_nCRC;
};