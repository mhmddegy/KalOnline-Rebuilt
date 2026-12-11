#include "StdAfx.h"
#include "xobjectdb.h"
#include "lisp.h"
#include "XModel.h"
#include "XMacro.h"
#include "utility.h"
#include "event.h"
#include "XParser.h"
#include "XScript.h"
#include "KGameSys.h"

BOOL	XCreateModel(lisp::var param);
BOOL	XCreateSound(lisp::var param);

namespace XObjectDB
{
	std::string	m_strConfig;
	struct ObjectTable {
		char	*pString;
		BOOL	(*pfnCreateObject)(lisp::var param);

		int operator - (const char *str) const { return strcmp(pString, str); }
	};

	DWORD CreateObject(DWORD dwParam, lisp::var var);
	static BOOL ParseConfig(XFile& file, LPCSTR szFileName);

//  EXPL: 사용할 큰 오브젝트 정의 문자!!!
	ObjectTable	m_vObjectTable[] = 
	{
		{"camera",			KMacro::CreateCameraDB},
		{"castle",			KMacro::CreateCastleDB},			
		{"characterbone",	KMacro::CreateCharacterBoneDB},
		{"characterinfo",	KMacro::CreateCharacterInfoDB},
		{"event",			Event::CreateEvent},	
		{"guide",			CGuideBook::CreateGuideBook},		// sea 2006-02-08 초보자 가이드 
		{"initmap",			KMacro::CreateMapDB},
		{"item",			KMacro::CreateItemDB},
		{"itemdesc",		KMsg::CreateItemDescDB},
		{"itemname",		KMsg::CreateItemNameDB},
		{"jobsystem",		KMacro::CJobSystem::LoadConfig},
		{"macro",			KMacro::CreateMacroDB},
		{"minimap",			KMacro::CreateMiniMapSizeDB},
		{"model",			XCreateModel},
		{"monsterbone",		KMacro::CreateMonsterBoneDB},
		{"monsterinfo",		KMacro::CreateMonsterInfoDB},
		{"monstername",		KMsg::CreateMonsterNameDB},
		{"npcbone",			KMacro::CreateNpcBoneDB},
		{"npcinfo",			KMacro::CreateNpcInfoDB},
		{"npcname",			KMsg::CreateNpcNameDB},
		{"prefix",			KMacro::CreatePrefixDB},
		{"prefixname",		KMsg::CreatePrefixNameDB},
		{"rankpro",			KMacro::CreateRankProDB},		
		{"revivalname",		KMsg::CreateRevivalNameDB},
		{"script",			XScript::CreateScript},
		{"serverlist",		KMacro::CreateServerListDB},
		{"shinsu_ability",	KMacro::CreateShinsu_Ability},
		{"shinsubone",		KMacro::CreateShinsuBoneDB},
		{"shinsuinfo",		KMacro::CreateShinsuInfoDB},
		{"shinsuname",		KMsg::CreateShinsuNameDB},
		{"skill",			KMacro::CreateSkillDB},
		{"skillbuff",		KMacro::CreateSkillBuffDB},
		{"skillteacher",	KMacro::CSkillTeacher::LoadConfig},
		{"sound",			XCreateSound},
		{"store",			KMacro::CreateStoreDB},
		{"sys",				KMsg::CreateSysMessageDB},
		{"task",			KMacro::CTask::LoadConfig},
		{"tip",				KMacro::CreateTipSystemDB},
		{"tipbmp",			KMacro::CreateTipSystemBMPDB},
		{"xlate",			KMacro::ProcessXLate},
	};

}

DWORD XObjectDB::CreateObject(DWORD dwParam, lisp::var var)
{
    // var에 데이터가 에러이면 실패!
	if (var.errorp())
		return FALSE;
    // dwParam는 파일의 첫 토큰으로써 obj를 상징
	LPCSTR pString = (LPCSTR) dwParam;
	ObjectTable *pTable = equal(&m_vObjectTable[0], 
		&m_vObjectTable[sizeof(m_vObjectTable)/sizeof(ObjectTable)], pString);
	if (pTable == &m_vObjectTable[sizeof(m_vObjectTable)/sizeof(ObjectTable)]) 
		return FALSE;
    // objTable의 함수 호출!!!
	return (*pTable->pfnCreateObject)(var);
}

/**
 *  읽어들일 타이틀명만 받아 적절한 조작(폴더 + 확장자)을 한 후 실질적 로더를 호출하는 함수!!!
 * \param szTitle 파일명
 * \return 성공 유무
 */
BOOL XObjectDB::Load(LPCSTR szTitle)
{
	std::strstream normal, coded;

	//normal << "config\\" << szTitle << ".txt" << std::ends;
	coded << "data\\config\\" << szTitle << ".dat" << std::ends;

	if (!Load(coded.str(), TRUE))
		return FALSE;

	return TRUE;
}

/**
 *  파일명을 받고 디코더 허용여부를 입력 받아 처리
 * \param szFileName 읽을 파일명
 * \param bDecode 디코딩 유무
 * \return 성공 유무
 */
BOOL XObjectDB::Load(LPCSTR szFileName, BOOL bDecode)
{
    
#ifndef _DEBUG
    // debug모드시 zip압축만 사용하며 그외에 확장을 하여 메모리맵을 사용
	XFileZip file;
#else
	XFileEx file;
//	XFileZip file;
#endif

	if (!file.Open(szFileName))
	{
		return FALSE;
	}

	if (!bDecode)
		return ParseConfig(file, szFileName);

	std::vector<BYTE> decoded(file.GetLength() ? file.GetLength() : 1);
	Decode(KAL_CONFIG_DECODE_NUMBER, &decoded[0], reinterpret_cast<BYTE*>(file.m_pViewBegin), file.GetLength());
	XFile decodedFile(&decoded[0], file.GetLength());
	return ParseConfig(decodedFile, szFileName);
}

BOOL XObjectDB::LoadPackagedEnglishMessages()
{
	const char path[] = "data\\config\\message-e.dat";
	XFileZip file;
	if (!file.Open(path, "config.pk") || file.GetLength() == 0)
		return FALSE;

	std::vector<BYTE> decoded(file.GetLength());
	Decode(KAL_CONFIG_DECODE_NUMBER, &decoded[0], reinterpret_cast<BYTE*>(file.m_pViewBegin), decoded.size());
	if (!KGameSys::IsConfigForClientCountry(reinterpret_cast<const char*>(&decoded[0]), decoded.size()))
		return FALSE;

	XFile decodedFile(&decoded[0], file.GetLength());
	return ParseConfig(decodedFile, path);
}

BOOL XObjectDB::ParseConfig(XFile& file, LPCSTR szFileName)
{
	XParser parser;
	parser.Open(&file);

    // 파서를 통해 토큰 단위로 읽어 들여 번역!!
	XParser::TOKEN token;
	std::string name;
	int nIndex = 0;

	for ( ; ; )
	{
		switch (token = parser.GetToken())
		{
		case XParser::T_END:
			goto quit;
		case XParser::T_CLOSE:
			TRACE("Unmatched close parenthesis at CObjectDB::Open, %s(%d)\n", szFileName, parser.GetLine());
			parser.ResetDepth();
			break;
		case XParser::T_OPEN:
			{
				if (parser.GetToken() != XParser::T_STRING)
					goto fail;

				name = parser.GetString();

                // 로더의 핵심 코어 파서에서 스트링을 읽어 파서 리스트로 넘긴다!
				if (!parser.ParseList(CreateObject, (DWORD) name.c_str()))
				{
					TRACE("Invalid format %s(%d) at CObjectDB::Open(Load()) -> %s\n", szFileName, 
						parser.GetLine(), parser.GetString());
					BREAK();
					return	FALSE;
				}
			}
			break;
		default:
fail:
			TRACE("Invalid format %s(%d) at CObjectDB::Open\n", szFileName, parser.GetLine());
			BREAK();
			for ( ; ; )
			{
				if (parser.GetDepth() == 0)
					break;
				if (parser.GetToken() == XParser::T_END)
					break;
			}
		}

		nIndex++;
	}
quit:

	return TRUE;
}
