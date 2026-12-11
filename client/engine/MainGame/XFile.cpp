#include "StdAfx.h"
#include "xfile.h"
#include "Utility.h"
#include "unzip/unzip.h"

#include "KGameSys.h"
#include <HsCryptLib.h>

char g_szZipInitKey[HSCRYPTLIB_INITKEY_SIZE]  = {"aklcvlk8fdoeqrl"};

XFile::XFile()
{
	m_pViewBegin = 0;
	m_pView = 0;
	m_pViewEnd = 0;
}

XFile::XFile(void *pFile, DWORD size)
{
	m_pView = 0;
	m_pViewEnd = 0;

	Open(pFile, size);
}

XFile::~XFile()
{
}

void XFile::Open(void *pVoid, DWORD size)
{
	m_pViewBegin = (char *)pVoid;
	m_pView = m_pViewBegin;
	m_pViewEnd = m_pViewBegin + size;
}

UINT XFile::Read(void *lpBuf, UINT uiCount)
{
	minimize(uiCount, (UINT)(m_pViewEnd - m_pView));
	memcpy(lpBuf, m_pView, uiCount);
	m_pView += uiCount;
	return uiCount;
}

void XFile::Close()
{
	m_pView = 0;
	m_pViewEnd = 0;
}

long XFile::Seek(long lOffset, UINT nFrom)
{
	if (nFrom == begin) 
		m_pView = m_pViewBegin + lOffset;
	else if (nFrom == current)
		m_pView += lOffset;
	else if (nFrom == end)
		m_pView = m_pViewEnd + lOffset;
	return (long)(m_pView - m_pViewBegin);
}

//------------------------------------------------------------------------------------------------

// 패스워드를 메모리상에 직접 가지고 있지 않는다.
//static const char ZIP_FILE_PASSWORD[]		= "JKSYEHAB#9052"; 
// 대신 XOR 한걸 갖고 있는다
static const char ZIP_FILE_PASSWORD_XORED[] = { '\xb0', '\xb1', '\xa9', '\xa3', '\xbf', '\xb2', '\xbb', '\xb8', '\xd9', '\xc3', '\xca', '\xcf', '\xc8' };
// XOR 키
static const char ZIP_FILE_PASSWORD_XOR_KEY	= (char)0xFA;

XFileZip::XFileZip()
{
	m_z_file = NULL;
	m_buffer = NULL;
}

XFileZip::~XFileZip()
{
	Close();
}

static _inline int CDECL _CompareString(const void *elem1, const void *elem2)
{
	return -(stricmp(*(const char **)elem1, *(const char **)elem2));
}

static void SortFileList(int numFiles, char *fileList, int size)
{
	char **	filenames;
	char *	ptr;
	int		i;
	
	filenames = (char **)malloc(sizeof(char *) * numFiles);

	ptr = fileList;
	for (i = 0; i < numFiles; i++)
	{
		filenames[i] = (char *)malloc(strlen(ptr) + 1);
		strcpy(filenames[i], ptr);

		ptr = ptr + strlen(ptr) + 1;
	}

	qsort(filenames, numFiles, sizeof(filenames[i]), _CompareString);

	ptr = fileList;
	for (i = 0; i < numFiles; i++)
	{
		strcpy(ptr, filenames[i]);
		ptr = ptr + strlen(filenames[i]) + 1;

		free(filenames[i]);
	}

	free(filenames);
}

BOOL XFileZip::Open(LPCSTR szPath)
{
	return Open(szPath, NULL);
}

BOOL XFileZip::Open(LPCSTR szPath, LPCSTR szArchiveName)
{
	unzFile			z_file;
	unz_global_info z_global_info;
	unz_file_info	z_file_info;
	char			path[MAX_PATH];
	char			filename[MAX_PATH];
	char			entryname[MAX_PATH];
	char			zipPath[MAX_PATH];
	char			fileList[1024];
	char			password[sizeof(ZIP_FILE_PASSWORD_XORED) + 1];
	char *			ptr;
	int				size;
	int				numFiles;
	int				i, j;

	ExtractFilePath(szPath, path);			// 파일 경로 얻기
    ExtractFileName(szPath, filename);		// 파일 이름 얻기


    if (szArchiveName)
    {
        if (strcpy_s(fileList, sizeof(fileList), szArchiveName) != 0)
            return FALSE;
        numFiles = 1;
    }
    else
        numFiles = GetFileList(path, "*.pk", fileList, sizeof(fileList));

	if (!numFiles)
		return FALSE;

	// 내림차순으로 정렬한다.
	SortFileList(numFiles, fileList, sizeof(fileList));

	ptr = fileList;

	// NOTE: 내림차순으로 찾기 때문에 먼저 찾은 파일만 검색된다.
	//
	// ex) pak00.pk, pak01.pk pak02.pk 파일이 있으면 pak02.pk 를 먼저 찾기 때문에, 
	//     나중에 패치할때 높은 숫자로 패치하면 패치된걸 먼저 찾게된다.
	for (i = 0; i < numFiles; i++)
	{
		sprintf_s(zipPath, sizeof(zipPath), "%s\\%s", path, ptr);
		ptr += strlen(ptr) + 1;


        // zip 파일 오픈
		z_file = unzOpen(zipPath);

        // 전체 정보
		if (!z_file)
			continue;
		if (unzGetGlobalInfo(z_file, &z_global_info) != UNZ_OK)
		{
			unzClose(z_file);
			continue;
		}

        // 파일 서치
		if (unzLocateFile(z_file, filename, 0) == UNZ_OK)
		{
            // 파일 정보
			if (unzGetCurrentFileInfo(z_file, &z_file_info, entryname, sizeof(entryname), NULL, 0, NULL, 0) != UNZ_OK)
			{
				unzClose(z_file);
				continue;
			}
			
			// 패스워드 XOR 로 얻기
			for (j = 0; j < sizeof(ZIP_FILE_PASSWORD_XORED); j++)
				password[j] = ZIP_FILE_PASSWORD_XORED[j] ^ ZIP_FILE_PASSWORD_XOR_KEY;
			password[j] = 0;

            // 패스워드로 파일 오픈
			if (unzOpenCurrentFilePassword(z_file, (z_file_info.flag & 1) ? password : NULL) != UNZ_OK)
			{
				unzClose(z_file);
				continue;
			}

			if (z_file_info.uncompressed_size > INT_MAX)
			{
				unzCloseCurrentFile(z_file);
				unzClose(z_file);
				continue;
			}

			size = z_file_info.uncompressed_size;
			m_buffer = malloc(size ? size : 1);
			if (!m_buffer)
			{
				unzCloseCurrentFile(z_file);
				unzClose(z_file);
				return FALSE;
			}
			int bytesRead;

			/////////////////////////////////////////////////////////////////////////
			// Hack Shield 복호화, 우선 config.pk 파일만을 암호화 했다
			// 2006/09/12 by JKHAN
			{
                // 파일 로드
				bytesRead = unzReadCurrentFile(z_file, m_buffer, size);
			}

			//////////////////////////////////////////////////////////////////////////*/
			
			const int closeResult = unzCloseCurrentFile(z_file);
			if (bytesRead != size || closeResult != UNZ_OK)
			{
				unzClose(z_file);
				Close();
				continue;
			}

			m_z_file = (void *)z_file;
 
            XFile::Open(m_buffer, size);      		
			return TRUE;
		}

		unzClose(z_file);
	}

	return FALSE;
}

void XFileZip::Close()
{
	if (m_z_file)
	{
		unzClose((unzFile)m_z_file);
		m_z_file = NULL;
	}

	if ( m_buffer != NULL )
	{
		free(m_buffer);
		m_buffer = NULL;
	}
}
//------------------------------------------------------------------------------------------------

XFileEx::XFileEx()
{
	m_hFile = INVALID_HANDLE_VALUE;
	m_hMapping = 0;
}

XFileEx::~XFileEx()
{
	XFileEx::Close();
}

BOOL XFileEx::Open(LPCSTR szPath) 
{
	m_hFile = ::CreateFile(szPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, 0);
	if (m_hFile == INVALID_HANDLE_VALUE) 
	{
		ASSERT(GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND);
//		TRACE("XFileEx::Open(%s) failed %d\n", szPath, GetLastError());
//		return FALSE;
		goto FILE_NOT_FOUND;
	}

	m_hMapping = 0;
	int nSize = GetFileSize(m_hFile, 0);

	m_hMapping = CreateFileMapping(m_hFile, NULL, PAGE_READONLY, 0, 0, 0);
	if (m_hMapping == 0) 
	{
		CloseHandle(m_hFile);
		m_hFile = INVALID_HANDLE_VALUE;
		return FALSE;
	}
	LPVOID pMapView = MapViewOfFile(m_hMapping, FILE_MAP_READ, 0, 0, 0);
	if (pMapView == 0)	
	{
		CloseHandle(m_hMapping);
		CloseHandle(m_hFile);
		m_hMapping = 0;
		m_hFile = INVALID_HANDLE_VALUE;
		return FALSE;
	}

	XFile::Open(pMapView, nSize);
	return TRUE;

FILE_NOT_FOUND:
    
	return XFileZip::Open(szPath);
}

void XFileEx::Close()
{
	if (m_z_file)
	{
		XFileZip::Close();
	}
	else
	{
		if (m_hMapping) 
		{
			UnmapViewOfFile(m_pViewBegin);
			CloseHandle(m_hMapping);
			CloseHandle(m_hFile);
			m_hMapping = 0;
			m_hFile = INVALID_HANDLE_VALUE;
		}
		else if (m_hFile != INVALID_HANDLE_VALUE) 
		{
			CloseHandle(m_hFile);
			m_hFile = INVALID_HANDLE_VALUE;
		}
	}
}

DWORD XFileEx::Touch()
{
	DWORD checksum = 0;
	if (m_hMapping) 
	{
		SYSTEM_INFO sys_info;
		GetSystemInfo(&sys_info);
		for (char *ptr = m_pViewBegin; ptr < m_pViewEnd; ptr += sys_info.dwPageSize) 
		{
			checksum += *(DWORD *) ptr;
		}
	}
	return checksum;
}

UINT XFileCRC::Read(void *lpBuf, UINT uiCount)
{
	minimize(uiCount, (UINT) (m_pViewEnd - m_pView));
	register BYTE *end = (BYTE *) lpBuf + uiCount;
	register DWORD nCRC = m_nCRC;
	for (register BYTE *ptr = (BYTE *) lpBuf; ptr != end;) 
	{
		nCRC = util::m_vCRC32Table[(BYTE)(nCRC ^ (*ptr++ = *m_pView++))] ^ (nCRC >> 8);
    }
	m_nCRC = nCRC;
	return uiCount;
}