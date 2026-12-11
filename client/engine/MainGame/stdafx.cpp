// stdafx.cpp : 표준 포함 파일만 들어 있는 소스 파일입니다.
// HyperViewer.pch는 미리 컴파일된 헤더가 됩니다.
// stdafx.obj에는 미리 컴파일된 형식 정보가 포함됩니다.

#include "stdafx.h"

std::_Prhand std::_Raise_handler;	// pointer to raise handler


// TODO: 필요한 추가 헤더는
// 이 파일이 아닌 STDAFX.H에서 참조합니다.
#ifdef _DEBUG

void	TRACE(LPCSTR lpszFormat, ...)
{
	char buff[1024];
	va_list args;
	va_start(args, lpszFormat);
	_vsnprintf(buff, sizeof(buff), lpszFormat, args);
	OutputDebugString(buff);
	va_end(args);
}

void	BREAK()
{
	//__asm int 3 
	if ( IsDebuggerPresent())
	{}//DebugBreak();
}

#endif

void WritePrivateProfileInt( LPCSTR app, LPCSTR key, int nValue, LPCSTR file)
{
	static char buf[ MAX_PATH];
	itoa( nValue, buf, 10);

	WritePrivateProfileString( app, key, buf,file);
}

TCHAR g_szOs [ MAX_PATH]	= "OS  : unknown\r\n";
TCHAR g_szGpu[ MAX_PATH]	= "GPU : unknown\r\n";
TCHAR g_szFmt[ MAX_PATH]	= "FMT : unknown\r\n";
TCHAR g_szKey[ MAX_PATH]	= "[KEY:UNKNOWN]\r\n";

float g_fCurrentTime=0;

int GetFileList(const char *directory,const char *extension,char *out,int size)
{
	struct _finddata_t finddata;
	long	handle;
	char	pattern[256];
	char	*ptr;
	int		num_files;
	int		len;

	if (!extension)
		extension = "";

	sprintf(pattern,"%s\\*%s",directory,extension);

	num_files = 0;

	handle = _findfirst(pattern,&finddata);
	if (handle == -1)
		return 0;

	ptr = out;

	do
	{
		if ((finddata.attrib & _A_SUBDIR))
			continue;

		len = strlen(finddata.name) + 1;
		if (ptr - out + len > size)
		{
			ASSERT(0);
			break;
		}

		strcpy(ptr,finddata.name);
		ptr += len;

		num_files++;
	} while (_findnext(handle,&finddata) != -1);

	_findclose(handle);

	return num_files;
}

#define MAX_TOKEN_CHARS	1024
static char		parser_token[MAX_TOKEN_CHARS];
static int		parser_line;
static bool		unparse = false;

static char *SkipWhitespace(char *data,bool *hasNewLines)
{
	int c;

	while ((c = *(unsigned char *)data) <= ' ')
	{
		if (!c)
			return NULL;

		if (c == '\n')
		{
			parser_line++;
			*hasNewLines = true;
		}
		data++;
	}

	return data;
}

// If "allowLineBreaks" is true then an empty string will be returned if the next token is a newline.
char *ParseEx(char **data_p,bool allowLineBreaks)
{
	int		c, len;
	bool	hasNewLines;
	char	*data;

	if (unparse)
	{
		unparse = false;
		return parser_token;
	}

	hasNewLines = false;
	data = *data_p;
	len = 0;
	parser_token[0] = 0;

	// make sure incoming data is valid
	if (!data)
	{
		*data_p = NULL;
		return parser_token;
	}

	while (1)
	{
		// skip whitespace
		data = SkipWhitespace(data,&hasNewLines);
		if (!data)
		{
			*data_p = NULL;
			return parser_token;
		}
		if (hasNewLines && !allowLineBreaks)
		{
			*data_p = data;
			return parser_token;
		}

		c = *data;

		// skip double slash comments
		if (c == '/' && data[1] == '/')
		{
			data += 2;
			while (*data && *data != '\n')
				data++;
		}
		// skip /* */ comments
		else if (c=='/' && data[1] == '*') 
		{
			data += 2;
			while (*data && (*data != '*' || data[1] != '/')) 
				data++;
			if (*data) 
				data += 2;
		}
		else
		{
			break;
		}
	}

	// handle quoted strings
	if (c == '\"')
	{
		data++;
		while (1)
		{
			c = *data++;
			if (c=='\"' || !c)
			{
				parser_token[len] = 0;
				*data_p = (char *)data;
				return parser_token;
			}
			if (len < MAX_TOKEN_CHARS)
			{
				parser_token[len] = c;
				len++;
			}
		}
	}

	// parse a regular word
	do
	{
		if (len < MAX_TOKEN_CHARS)
		{
			parser_token[len] = c;
			len++;
		}
		data++;
		c = *(unsigned char *)data;
		if (c == '\n')
			parser_line++;
	} while (c > ' ');

	if (len == MAX_TOKEN_CHARS)
	{
		len = 0;
	}
	parser_token[len] = 0;

	*data_p = (char *)data;
	return parser_token;
}

void SkipRestOfLine(char **data)
{
	char *p;
	int	 c;

	p = *data;
	while ((c = *p++) != 0)
	{
		if (c == '\n')
		{
			parser_line++;
			break;
		}
	}

	*data = p;
}

void SkipBracedSection(char **data_p)
{
	char *token;
	int	depth;

	depth = 0;
	do
	{
		token = ParseEx(data_p,true);
		if (token[1] == 0)
		{
			if (token[0] == '{')
				depth++;
			else if (token[0] == '}')
				depth--;
		}
	} while (depth && *data_p);
}

void StripExtension(const char *in,char *out)
{
	int		i;

	i = strlen(in) - 1;

	while (i > 0 && in[i] != '.')
		i--;

	strcpy(out,in);
	if (i != 0)
		out[i] = 0;
}

void ExtractFilePath(const char *in, char *out)
{
	char	*from;
	char	*to;

	to = (char *)in + strlen(in) - 1;
	from = (char *)in;	

	if (from[1] == ':')
	{
		while (*from != '\\' && *from != '/')
			from++;
	}

	while (to != in && *to != '\\' && *to != '/')
		to--;

	if (from == to)
	{
		out[0] = 0;
		return;
	}

	memcpy(out, from, to-from);
	out[to-from] = 0;
}

void ExtractFileName(const char *in, char *out)
{
	char	*src;

	src = (char *)in + strlen(in) - 1;

	// back up until a \ or the start
	while (src != in && *(src - 1) != '\\' && *(src-1) != '/')
		src--;

	while (*src)
		*out++ = *src++;

	*out = 0;
}

void ExtractFileBase(const char *in, char *out)
{
	char	*s, *s2;

	s = (char *)(in + strlen(in) - 1);

	while (s != in && *s != '.')
		s--;

	for (s2 = s; s2 != in && *s2 != '\\'; s2--)
		;

	if (s-s2 < 2)
	{
		out[0] = 0;
	}
	else
	{
		s--;
		strncpy(out, s2+1, s-s2);
		out[s-s2] = 0;
	}
}

void ParseVectors(char *text, int components, float *vec)
{
	char *token;
	int	i;

	token = strtok(text, " ");
	for (i=0; i < components; i++)
	{
		if (!token || !token[0])
		{
			//TRACE("missing vector element");
			*vec++ = 0.f;
		}
		else
		{
			*vec++ = (float)(float)atof(token);
			token = strtok(NULL, " ");
		}
	}
}

void MatrixToYawPitchRoll(const D3DXMATRIX *matrix, float *yaw, float *pitch, float *roll)
{
	double		theta;
	double		cp;
	float		sp;

	sp = matrix->_32;

	// asin 의 NAN 값을 피하기위해 clamp 한다
	sp = max(min(sp, 1.0f), -1.0f);
	theta = asin(sp);
	cp = cos(theta);

	if (cp > 0.00001)
	{
		if (pitch)
			*pitch	= (float)(theta);
		if (yaw)
			*yaw	= (float)(atan2(-matrix->_31, matrix->_33));
		if (roll)
			*roll	= (float)(atan2(-matrix->_12, matrix->_22));
	}
	else // not a unique solution
	{
		if (pitch)
			*pitch	= (float)(theta);
		if (yaw)
			*yaw	= (float)(-atan2(matrix->_13, matrix->_11));
		if (roll)
			*roll	= (float)0.0f;
	} 
}

int CenterWindow(HWND hChild, HWND hParent)
{
	RECT rcParent, rcChild;
	long x, y, w, h;

	if (!hParent) 
		hParent = GetDesktopWindow();

	GetWindowRect(hParent, &rcParent);
	GetWindowRect(hChild, &rcChild);

	w=rcChild.right-rcChild.left;
	h=rcChild.bottom-rcChild.top;

	x = LONG((rcParent.right-w)/2);
	y = LONG((rcParent.bottom-h)/2);

	return MoveWindow(hChild, x, y, w, h, TRUE);
}

// 언어 정렬 
// ECU_KR 특성 상 최상위 비트는 항상 1이므로 범위가 A0~FF 까지가 된다.
// 이중에서 처음과 끝은 버린다. A0, FF
// 로직을 충분히 계량 할 여지가 많다.
BOOL __stdcall IsValidName(const char *name, int country_)
{
    // 이름이 없다면
    if (*name == 0)
        return FALSE;

    // 언어별로 정렬한다.
    switch (country_)
    {
    case 0 :	// korean(ECU_KR)
        for ( ; ; )
        {
            // 알파벳 또는 문자 일때 넘어간다
            if (isalnum(*(BYTE *)name))
                name++;
            // 첫번째 문자 B0 ~ C8 사이의 문자(한글중에 자모음 합친 글자)
            else if (*(BYTE *)name >= 0xB0 && *(BYTE *)name <= 0xC8)
            {
                name++;
                // 두번째 문자 A0와 FF는 빈 문자 이것또 제거한다
                //if (!(*(BYTE *)name >= 0xA1 && *(BYTE *)name <= 0xFE))
                if ((*(BYTE *)name) == 0xA0 || (*(BYTE *)name) == 0xFF)
                {
                    return FALSE;
                }                    
                name++;
            }
            // 나머지는 다 실패
            else
            {
                return FALSE;
            }

            // 끝일 경우 종료
            if (*name == 0)
                break;
        }
        break;
    case 1 :	// chinese
        for ( ; ; )
        {
            if (isalnum(*(BYTE *)name))
                name++;
            // GB2312 Simplified Chinese
            else if (*(BYTE *)name >= 0xB0 && *(BYTE *)name <= 0xF7) 
            {
                if (*(BYTE *)name++ == 0xD7)
                {
                    if (!(*(BYTE *)name >= 0xA1 && *(BYTE *)name <= 0xF9))
                        return FALSE;
                }
                else
                {
                    if (!(*(BYTE *)name >= 0xA1 && *(BYTE *)name <= 0xFE))
                        return FALSE;
                }
                name++;
            }
            else
                return FALSE;
            if (*name == 0)
                break;
        }
        break;
    case 2 :	// english
        for ( ; ; )
        {
            if (isalnum(*(BYTE *)name))
                name++;
            else
                return FALSE;
            if (*name == 0)
                break;
        }
        break;
    default :
        return FALSE;
    }
    return TRUE;
}

BOOL __stdcall IsValidNameEx(const char *name, int country_)
{
    // 이름이 없다면
    if (*name == 0)
        return FALSE;

    // 언어별로 정렬한다.
    switch (country_)
    {
    case 0 :	// korean(ECU_KR)
        {
            int size = 0;
            int spaceSize = 0;

            for ( ; ; )
            {
                // 알파벳 또는 문자 일때 넘어간다
                if (isalnum(*(BYTE *)name))
                {
                    name++;
                    size++;
                }
                // 첫번째 문자 B0 ~ C8 사이의 문자(한글중에 자모음 합친 글자)
                else if (*(BYTE *)name >= 0xB0 && *(BYTE *)name <= 0xC8)
                {
                    name++;
                    // 두번째 문자 A0와 FF는 빈 문자 이것또 제거한다
                    //if (!(*(BYTE *)name >= 0xA1 && *(BYTE *)name <= 0xFE))
                    if ((*(BYTE *)name) == 0xA0 || (*(BYTE *)name) == 0xFF)
                    {
                        return FALSE;
                    }                    
                    name++;
                    size += 2;
                }
                // 나머지는 다 실패
                else
                {                
                    if (*name != ' ')
                        return FALSE;
                    spaceSize++;
                    size++;
                    name++;
                }
                
                // 끝일 경우 종료
                if (*name == 0 )
                {
                    // 공백만 있다면 잘못된 문자로 처리 한다.
                    if (spaceSize != size)
                        return TRUE;
                    else
                        return FALSE;
                }                

            }            
        }
        break;
    case 1 :	// chinese
        for ( ; ; )
        {
            if (isalnum(*(BYTE *)name))
                name++;
            // GB2312 Simplified Chinese
            else if (*(BYTE *)name >= 0xB0 && *(BYTE *)name <= 0xF7) 
            {
                if (*(BYTE *)name++ == 0xD7)
                {
                    if (!(*(BYTE *)name >= 0xA1 && *(BYTE *)name <= 0xF9))
                        return FALSE;
                }
                else
                {
                    if (!(*(BYTE *)name >= 0xA1 && *(BYTE *)name <= 0xFE))
                        return FALSE;
                }
                name++;
            }
            else
                return FALSE;
            if (*name == 0)
                break;
        }
        break;
    case 2 :	// english
        for ( ; ; )
        {
            if (isalnum(*(BYTE *)name))
                name++;
            else
                return FALSE;
            if (*name == 0)
                break;
        }
        break;
    default :
        return FALSE;
    }
    return TRUE;
}

bool GetLoginIniString(char* szKeyName_, std::string& cstrValue_)
{
    char* a[256];

    if (!GetPrivateProfileString( "login", szKeyName_, "noname", LPSTR(a), sizeof(a), "./login.ini"))
    {
        return false; 
    }    

    cstrValue_.append((const char*)a);

    if (strcmp((char *)a, "noname") == 0) return false;
    return true;
}

bool GetLoginIniInt(char* szKeyName_, int& nValue_)
{
    if ( (nValue_ = GetPrivateProfileInt( "login", szKeyName_, 0, "./login.ini")) == -1)
    {
        return false;
    }

    return true;
}

// md5 메모리 체크
BOOL AfxIsValidAddress(const void* p, UINT_PTR nBytes, BOOL bReadWrite)
{
    return ATL::AtlIsValidAddress(p, nBytes, bReadWrite);
}

#ifdef _LOG
void WRITELOG(LPCSTR lpszFormat, ...)
{
	va_list args;
	va_start(args, lpszFormat);

	char buff[1024];
	SYSTEMTIME st = {0};

	::GetLocalTime(&st);

	DWORD dwLastError = GetLastError();

	HANDLE hFile  = CreateFile( "./log.txt", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL,
			OPEN_ALWAYS,  FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
			return;

	SetFilePointer(hFile, 0, NULL, FILE_END);

	DWORD dwWritten;
	int n;
	int start;
	n = _snprintf(buff, sizeof(buff), "[%d %04d/%02d/%02d %02d:%02d:%02d][LE:%08x]: ", GetCurrentThreadId(), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, dwLastError);

	SetLastError( 0);

	if (n < 0)
			goto cleanup;
	WriteFile(hFile, buff, n, &dwWritten, NULL);
	n = _vsnprintf(buff, sizeof(buff), lpszFormat, args);
	if (n < 0)
			goto cleanup;
	start = 0;
	for ( ; start < n ; ) {
			char *p = (char *)memchr(buff+start, '\n', n - start);
			if (!p)
					break;
			if (n < sizeof(buff))
					n++;
			start = p - buff;
			memmove(p+1, p, n - start-1);
			*p = '\r';
			start += 2;

	}

	WriteFile(hFile, buff, n, &dwWritten, NULL);

cleanup:
	va_end(args);

	CloseHandle(hFile);
}
#endif

#ifdef NEW_LOG_SYSTEM
    CXLogMgr* g_pLogMgr;
    HMODULE g_module;
#endif