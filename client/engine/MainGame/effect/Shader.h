#ifndef _SHADER_H_INCLUDED_
#define _SHADER_H_INCLUDED_

#include "../XSystem.h"

HRESULT LoadAndCreateVertexShader(const char *filename, LPDIRECT3DVERTEXSHADER9 *pHandleVS);

HRESULT LoadAndCreatePixelShader(const char *filename, LPDIRECT3DPIXELSHADER9 *pHandlePS);

#endif // _SHADER_H_INCLUDED_