#ifndef __CFILEIO_HEADER__
#define __CFILEIO_HEADER__

class CFileIO
{
public:
    //!  외부 공개 파일 모드
    enum FILEMODE
    {
        Bin_OnlyRead    = std::ios_base::in | std::ios_base::binary,
        Bin_WriteAs     = std::ios_base::out | std::ios_base::binary | std::ios_base::app,
        Bin_NewWrite    = std::ios_base::out | std::ios_base::binary,
        OnlyRead		= std::ios_base::in,
        NewWrite		= std::ios_base::out,
        WriteAs			= std::ios_base::out | std::ios_base::app,
        ReadWrite		= std::ios_base::in | std::ios_base::out,
        ReadWriteAs		= std::ios_base::in | std::ios_base::out | std::ios_base::app,
        NewReadWrite	= std::ios_base::in | std::ios_base::out | std::ios_base::trunc,        
    };

    ////!  생성자
    CFileIO() {}
    //!  소멸자
    virtual ~CFileIO() {}

    virtual    BOOL fileOpen(const char* pzFileName_, FILEMODE eFileMode_) = 0;
    virtual    void fileClose() = 0;

    virtual int read(char* buff_, int buffSize_)  = 0;    

    virtual int write(char* buff_, int buffSize_) { return 0; }
    virtual int getLine(char* buff_) { return 0; }


    /**
     *  입력된 버퍼로 부터 특정 던어가 포함된 단어를 추출해서 넘겨준다.
     * \param buffLine_ 라인
     * \param word_ 입력 단어
     * \param output_ 출력
     * \param com 구분자
     * \param state_ 상태값
     * \return 
     */
    enum
    {
        NON,
        NEXT,
    };

    int getWord(char* buffLine_, char* word_, char* output_, char* com = NULL, int state_ = NON);

    /**
     *  입력된 버퍼로 부터 무조건 처음 단어를 인자2에 출력
     * \param buffLine_ 입력 버퍼
     * \param output_ 출력 버퍼
     * \return 처리된 다음 단어의 처음 주소
     */
    char* _getWord(char* buffLine_, char* output_);

protected:
    //!   파일 이름
    char*		m_pzFileName;
    //!   파일 모드
    FILEMODE		m_eFileMode;
};

class CCppFileIO
    : public CFileIO
{
public:
    
    CCppFileIO(const char* pzFileName_ = NULL, FILEMODE eFileMode_ = OnlyRead);
    ~CCppFileIO();

	virtual BOOL fileOpen(const char* pzFileName_, FILEMODE eFileMode_ = OnlyRead);
	virtual void fileClose();

    virtual int read(char* buff_, int buffSize_);
    virtual int write(char* buff_, int buffSize_);

    virtual int getLine(char* buff_);
    int writeLine(char* buff_, int size_);

    std::fstream& getStream() { return m_hFileStream; }

    /**
     *  파일의 총 바이트 사이즈를 출력
     *  주의사항은 eof는 사이즈에 포함되어 있지 않다.
     * \return 총 바이트 사이즈
     */
    int getSize() 
    {
        // 사이즈를 알아낸다.
        m_hFileStream.seekp(0, std::ios::end);
        int nEndFocus = m_hFileStream.tellp();  

        // 현재 상태를 풀어준다.
        if (m_hFileStream.eof())
        {
            m_hFileStream.clear();
        }
        else
            m_hFileStream.seekp(0, std::ios::beg);

        return nEndFocus;
    }

protected:
private:

	/* 현재 줄 제거 함수 */
	inline void eatLine() { while (m_hFileStream.get() != '\n') continue; }

    //!  표준 c++ 파일 핸들러
    std::fstream	m_hFileStream;
};

class CWin32FileIO
    : public CFileIO
{
public:
    //!  생성자
    CWin32FileIO(const char* pzFileName_, FILEMODE eFileMode_ = Bin_OnlyRead);
    //!  소멸자
    virtual ~CWin32FileIO();

    //!  파일 오픈 함수
    virtual BOOL fileOpen(const char* pzFileName_, FILEMODE eFileMode_ = Bin_OnlyRead);

    //!  파일 클로즈 함수
    virtual void fileClose();

    //!  파일 읽기 함수
    virtual int read(char* buff_, int buffSize_);

protected:
private:

    //!  win32 파일 핸들러
    HANDLE m_hFileWin32;
};

class CCFileIO
    : public CFileIO
{
public:
    //!  생성자
    CCFileIO(const char* pzFileName_, FILEMODE eFileMode_ = OnlyRead);
    //!  소멸자
    virtual ~CCFileIO();

    //!  파일 오픈 함수
    virtual BOOL fileOpen(const char* pzFileName_, FILEMODE eFileMode_ = OnlyRead);

    //!  파일 클로즈 함수
    virtual void fileClose();

    //!  파일 읽기 함수
    virtual int read(char* buff_, int buffSize_);

    //!  라인 읽기 함수
    virtual int getLine(char* buff_);

protected:
private:

    //!  c 파일 핸들러
    FILE* m_hFileC;
};

/**
 * cppfile을 상속 받은 crc 파일 이다.
 * 보안은 간단한 xor 연산이다.
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * MFC\n
 * \date 2007-11-30
 * \write 
 * \author oen
 * \bug 
 */
class CCrcCppFile
    :public CCppFileIO
{
public:
    CCrcCppFile() : CCppFileIO(NULL) {}
    CCrcCppFile(const char* pzFileName_, int ncrc_, FILEMODE eFileMode_ = OnlyRead) 
        : CCppFileIO(pzFileName_, eFileMode_),
          m_nCrc(ncrc_) {}
    virtual ~CCrcCppFile() {}

    virtual BOOL fileOpen(const char* pzFileName_, int ncrc_, FILEMODE eFileMode_ = OnlyRead);

    virtual int read(char* buff_, int buffSize_);
    virtual int write(char* buff_, int buffSize_);

protected:
private:
    int m_nCrc;
};

#endif