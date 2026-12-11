
#include "stdafx.h" 

#include "CFileIO.h"
#include <cassert>
#include <iostream>
#include <sstream>
#include <malloc.h>
#include <tchar.h>
#include "atlconv.h"

//CFileIO::CFileIO(const char* pzFileName_, FILEMODE eFileMode_)
//{
//    fileOpen(pzFileName_, eFileMode_);
//}
//
//CFileIO::~CFileIO()
//{
//    fileClose();
//}

int CFileIO::getWord(char* buffLine_, char* word_, char* output_, char* com, int state_)
{
    char* start = NULL;
    char* output = output_;
    int nSize = 0;
    bool bResult = false;

    if (start = strstr(buffLine_, word_))
    {        
        if (state_ == NON)
        {   // 해당 단어를 리턴한다.
            // 구분자 ',' or ' '
            if (start = _getWord(start, output_))
            {
                bResult = true;
            }
        }
        else if (state_ == NEXT)
        {   // 2번 출력하여 다음 단어를 출력
            // 구분자 ',' or ' '

            // 찾는 단어가 없다면 0 리턴

            if (
                (start = _getWord(start, output_)) &&
                (start = _getWord(start, output_))
                )
            {
                bResult = true;
            }
        }
    }

    return bResult;
}

char* CFileIO::_getWord(char* buffLine_, char* output_)
{
    char* start = buffLine_;
    char* output = output_;
    int nSize = 0;

    while (*start)
    {
        if (
            *start == ',' ||    // 구분자 1
            *start == ' ' ||    // 구분자 2
            *start == ')' ||    // 구분자 3            
            *start == '('       // 구분자 5
           )
        {
            if (!nSize)
            {   // 처음 아직 단어가 입력되기 전에는 구분자 무시
                start++;
                continue;
            }   
            else
            {   // 나머지 일 경우 탈출

                break;
            }
        }

        *output++= *start++;
        nSize++;
    }
    
    // 널문자 삽입
    *output = 0;
    nSize++;

    if (strlen(output_)) return start;

    return 0;
}

CCppFileIO::CCppFileIO(const char* pzFileName_, FILEMODE eFileMode_)
{
    if (pzFileName_)
    {
        fileOpen(pzFileName_, eFileMode_);
    }    
}

CCppFileIO::~CCppFileIO()
{
	fileClose();
}

BOOL CCppFileIO::fileOpen(const char* pzFileName_, FILEMODE eFileMode_)
{
    m_hFileStream.open(pzFileName_, eFileMode_);

    if (!m_hFileStream.is_open()) 
    {

//#ifdef _DEBUG
//        assert(false && "file not open");
//#else
        return FALSE;
    }

	m_eFileMode = eFileMode_;
	m_pzFileName = const_cast<char *>(pzFileName_);

	return TRUE;
}

void CCppFileIO::fileClose()
{
	if (m_hFileStream.is_open())
	{
		m_hFileStream.clear();
		m_hFileStream.close();        
	}
}

int CCppFileIO::read(char* buff_, int buffSize_)
{
    if (m_hFileStream.is_open())
    {
        if (getSize() < buffSize_)
        {
            buffSize_ = getSize();
        }

        if(m_hFileStream.read(buff_, buffSize_))
            return 1;
        else
            return 0;
    }

	return 0;
}

int CCppFileIO::getLine(char* buff_)
{
    if (m_hFileStream.is_open())
    {
        int nSize = 0;
        char ch = 0;

        // 하나씩 읽어 개행 문자를 만나면 리턴한다.
        while ((ch = m_hFileStream.get()) != '\n')
        {         
            if (ch == EOF)
            {
                if (strlen(buff_) == 0)
                {
                    return EOF;
                }

                return nSize;
            }

            if (buff_ != NULL)
            {
                buff_[nSize] = ch;
            }

            nSize++;
        }

        // 개행문자를 버린다.
        //m_hFileStream.get();

        // 개행문자를 + 1 시켜준다
        return nSize + 1;
    }

    return 0;
}

int CCppFileIO::writeLine(char* buff_, int size_)
{
    // 현재 포커스에서 끝포커스를 뺀 전체 사이즈를 알아온다.
    // 사이즈 만큼 메모리를 할당 파일로 부터 읽어온다.
    // 현재 포커스에 라인을 쓴다.
    // 나머지를 읽은 버퍼로 쓴다.

    // 현재 라인 저장
    int nNowFocus = m_hFileStream.tellp();

    // 처음부터 현재까지 라인 검사하여 이전 라인의 첫줄
    m_hFileStream.seekp(0, std::ios::end);
    int nEndFocus = m_hFileStream.tellp();
    
    int bufsize = nEndFocus - nNowFocus;

    char* buf = (char*)_alloca(bufsize + 1);
    memset(buf, 0, bufsize);

    m_hFileStream.seekg(nNowFocus, std::ios_base::beg);
    int ntestFocus = m_hFileStream.tellp();
    
    read(buf, bufsize);    

    // 현재 상태를 풀어준다.
    if (m_hFileStream.eof())
    {
        m_hFileStream.clear();
    }
        
    m_hFileStream.seekg(nNowFocus - size_ - 2, std::ios_base::beg);    

    // 복사
    write(buff_, size_);
    m_hFileStream << '\n';  //개행 삽입
    write(buf, strlen(buf));

    return 0;
}

int CCppFileIO::write(char* buff_, int buffSize_)
{
    if (m_hFileStream.is_open())
    {        
        int nNowFocus = m_hFileStream.tellg();

        if (m_hFileStream.write(buff_, buffSize_))
        {
            return buffSize_;
        }
    }

    return 0;
}

CWin32FileIO::CWin32FileIO(const char* pzFileName_, FILEMODE eFileMode_)
{
    fileOpen(pzFileName_, eFileMode_);
}

CWin32FileIO::~CWin32FileIO()
{
    fileClose();
}

BOOL CWin32FileIO::fileOpen(const char* pzFileName_, FILEMODE eFileMode_)
{
    //BSTR bstr;
    //int nLen = MultiByteToWideChar(CP_ACP, 0, pzFileName_, (int)strlen(pzFileName_), NULL, NULL);
    //bstr = SysAllocStringLen(NULL, nLen);
    //MultiByteToWideChar(CP_ACP, 0, pzFileName_ , strlen(pzFileName_), bstr, nLen);
USES_CONVERSION; 

    m_eFileMode = eFileMode_;
    m_pzFileName = const_cast<char *>(pzFileName_);
    
    //m_hFileWin32 = CreateFile((LPCWSTR)A2W (pzFileName_),
    m_hFileWin32 = CreateFile(pzFileName_,
                              GENERIC_READ, 
                              0, 
                              NULL,
                              OPEN_EXISTING, 
                              FILE_ATTRIBUTE_NORMAL, 
                              NULL);

    if (m_hFileWin32 == INVALID_HANDLE_VALUE) 
    {
#ifdef _DEBUG
        assert(false && "windows file open");
#else
        return FALSE;
#endif        
    }

    return TRUE;
}

void CWin32FileIO::fileClose()
{
#ifdef _DEBUG
    assert(m_hFileWin32 != INVALID_HANDLE_VALUE);
#endif         
    {
        CloseHandle(m_hFileWin32);
    }
}

int CWin32FileIO::read(char* buff_, int buffSize_)
{
#ifdef _DEBUG
    assert(m_hFileWin32 != INVALID_HANDLE_VALUE);
#endif   

    if (buffSize_ == 0)
        return 0;   // avoid Win32 "null-read"

    //assert(AfxIsValidAddress(buff_, buffSize_));

    DWORD dwRead;
    if (!::ReadFile(m_hFileWin32, buff_, buffSize_, &dwRead, NULL))
        //CFileException::ThrowOsError((LONG)::GetLastError(), m_pzFileName);
        return 0;

    return (UINT)dwRead;
}

CCFileIO::CCFileIO(const char* pzFileName_, FILEMODE eFileMode_)
{
    fileOpen(pzFileName_, eFileMode_);
}

CCFileIO::~CCFileIO()
{
    fileClose();
}

BOOL CCFileIO::fileOpen(const char* pzFileName_, FILEMODE eFileMode_)
{
    m_eFileMode = eFileMode_;
    m_pzFileName = const_cast<char *>(pzFileName_);

    m_hFileC = fopen(m_pzFileName, m_pzFileName);

    if (m_hFileC == NULL) 
#ifdef _DEBUG
        assert(false && "windows file open");
#else
        return FALSE;
#endif

    return TRUE;
}

void CCFileIO::fileClose()
{
#ifdef _DEBUG
    assert(m_hFileC != NULL);
#endif 
    
    {
        fclose(m_hFileC);
    }
}

int CCFileIO::read(char* buff_, int buffSize_)
{
#ifdef _DEBUG
    assert(m_hFileC != NULL);
#endif 
    
    return 0;
}

int CCFileIO::getLine(char* buff_)
{
    return 0;
}

BOOL CCrcCppFile::fileOpen(const char* pzFileName_, int ncrc_, FILEMODE eFileMode_)
{
    m_nCrc = ncrc_;
    if (CCppFileIO::fileOpen(pzFileName_, eFileMode_))
    {
        return TRUE;
    }        

    return FALSE;
}

int CCrcCppFile::read(char* buff_, int buffSize_)
{
    if (getStream().is_open())
    {
        if(CCppFileIO::read(buff_, buffSize_))
        {
            char* data = buff_;

            // crc를 통해 디코딩 해준다.
            for (int i = 0; i < buffSize_; i++)
            {
                *data++ = *data^m_nCrc;
            }

            return 1;
        }
        else
            return 0;
    }

	return 0;
}

int CCrcCppFile::write(char* buff_, int buffSize_)
{
    if (getStream().is_open())
    {        
        int nNowFocus = getStream().tellg();

        char* data = buff_;

        // crc를 통해 인코딩해서 쓴다.
        for (int i = 0; i < buffSize_; i++)
        {
            *data++ = *data^m_nCrc;
        }

        if (getStream().write(buff_, buffSize_))
        {
            return buffSize_;
        }
    }

    return 0;
}