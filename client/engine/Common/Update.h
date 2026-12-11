#pragma once

#define MAX_LOAD 8		//하드코딩 되어있는 부분은 "//(MAX_LOAD)변경" 으로 검색
#define UPDATE_PORT				50003
#define UPDATE_VERSION			2
#define UPDATE_SERVER_BIT		0x80
#define UPDATE_NOTICE_BIT		0x40
#define MAX_UPDATE_SIZE		0x7FFFFFFF // 2G
#define COMMENT_SIZE		512

#pragma warning( disable: 4200)
#pragma pack( push, 1)


struct U2C_VERSION
{
	BYTE byVersion;
	DWORD dwNotice;
	DWORD dwNo[MAX_LOAD];
	DWORD dwAddress;
};

struct U2C_VERSION_EX
{
	BYTE byVersion;
	DWORD dwNotice;
	DWORD dwNo[MAX_LOAD];
	DWORD dwAddress;
	DWORD dwSeed;
};

struct C2U_VERSION
{
	BYTE byVersion;
	DWORD dwNotice;
	DWORD dwNo[MAX_LOAD];
};

struct C2U_SERVER_VERSION
{
	BYTE byVersion;
	BYTE byType;
	DWORD dwNotice;
	DWORD dwNo;
};

struct U2C_NOTICE_HEADER
{
	DWORD dwSize;
};

struct U2C_HEADER
{
	WORD wFileCount[MAX_LOAD];
	DWORD dwTotalSize;
};

struct U2C_SERVER_HEADER
{
	WORD wFileCount;
	DWORD dwTotalSize;
};

struct U2C_FILE_HEADER
{
	WORD wSize;
	DWORD dwNo;
	DWORD dwCompressed;
	char  szFileName[0];
};

struct U2C_SERVER_FILE_HEADER
{
	WORD wSize;
	DWORD dwNo;
	DWORD dwCompressed;
	DWORD dwCRC;
	char szFileName[0];
};

#pragma pack( pop)