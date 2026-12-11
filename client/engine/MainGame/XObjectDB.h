#pragma once

namespace XObjectDB
{
	BOOL	Load(LPCSTR szPath, BOOL bDecode);
	BOOL	Load(LPCSTR szTitle);
	BOOL	LoadPackagedEnglishMessages();
	extern std::string	m_strConfig;
}
