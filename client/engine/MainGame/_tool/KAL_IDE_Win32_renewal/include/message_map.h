// 개발자용이 아니면 포함 시키지 않는다.
#if defined(DEF_COSMO_DEVELOPER_VER) || defined(_KALIDE)

typedef struct _PACKET_DESC
{
    std::string m_packName;
    std::string m_packFormat;
    std::string m_packContents;
    std::string m_packExplane;

    _PACKET_DESC(char* packName_,
        char* packFormat_,
        char* packContents_,
        char* packExplane_)
    {
        m_packName = packName_;
        m_packFormat = packFormat_;
        m_packContents = packContents_;
        m_packExplane = packExplane_;
    }
}PACKET_DESC;

typedef std::map<int, PACKET_DESC> PACKET_INFO;

extern PACKET_INFO g_packInfo;

void MakePackInfo(void);

#endif