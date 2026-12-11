#pragma

#ifndef	CHINA_API
#define CHINA_API extern "C" __declspec(dllimport)
#endif

CHINA_API  void  __stdcall Big2GB(char *dest, const char *src, int len);
CHINA_API  void  __stdcall GB2Big(char *dest, const char *src, int len);

