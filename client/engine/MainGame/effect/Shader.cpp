#include "StdAfx.h"
#include "shader.h"

#undef _SOCKET_TEST

#if	defined (_DEBUG) && !defined (_SOCKET_TEST)
#ifndef EFFECT_PATH_SHADER
#define EFFECT_PATH_SHADER "Effect\\Shader\\"
#endif
#endif

#ifndef EFFECT_PATH_DATA
#define EFFECT_PATH_DATA "Data\\Shader\\"
#endif

HRESULT LoadAndCreateVertexShader(const char * filename, LPDIRECT3DVERTEXSHADER9 *pHandleVS)
{
	HANDLE  hFile;
	HRESULT hr = E_FAIL;
	char    strFilePath[MAX_PATH];

	ASSERT(*pHandleVS == NULL);

#if	defined (_DEBUG) && !defined (_SOCKET_TEST)

	wsprintf(strFilePath, "%s%s.vsh", EFFECT_PATH_SHADER, filename);
	FILE *fp = fopen(strFilePath, "rb");
	if (fp)
	{
		fclose(fp);
		LPD3DXBUFFER pCode;

#ifdef DEBUG_VS
		D3DXAssembleShaderFromFile(strFilePath, NULL, NULL, D3DXSHADER_DEBUG, &pCode, NULL);
#else
		D3DXAssembleShaderFromFile(strFilePath, NULL, NULL, 0, &pCode, NULL);
#endif

		hr = XSystem::m_pDevice->CreateVertexShader( (DWORD*)pCode->GetBufferPointer(), pHandleVS);
		ASSERT_IF_FAILED(hr);

#ifdef DEBUG_VS
		wsprintf(strFilePath, "%s%s.vso", EFFECT_PATH_DATA, filename);
		hFile = CreateFile(strFilePath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
		if (hFile != INVALID_HANDLE_VALUE)
		{
			DWORD dwFileSize = pCode->GetBufferSize();
			ASSERT(WriteFile(hFile, (void*)pCode->GetBufferPointer(), dwFileSize, &dwFileSize, NULL));
			CloseHandle(hFile);
		}
#endif
		pCode->Release();
	}
	else
#endif
	{
		wsprintf(strFilePath, "%s%s.vso", EFFECT_PATH_DATA, filename);
		hFile = CreateFile(strFilePath, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
		if (hFile == INVALID_HANDLE_VALUE)
		{
			MessageBox(NULL, strFilePath, "Shader File Open Error", MB_OK);
			return E_FAIL;
		}
		DWORD dwFileSize = GetFileSize(hFile, NULL);
		const DWORD* pShader = (DWORD*)_alloca(dwFileSize);
		ReadFile(hFile, (void*)pShader, dwFileSize, &dwFileSize, NULL);
		CloseHandle(hFile);
		hr = XSystem::m_pDevice->CreateVertexShader( pShader, pHandleVS);
		ASSERT_IF_FAILED(hr);
	}
	return hr;
}

HRESULT LoadAndCreatePixelShader(const char * filename, LPDIRECT3DPIXELSHADER9 *pHandlePS)
{
	HANDLE  hFile;
	HRESULT hr = E_FAIL;
	char    strFilePath[MAX_PATH];

	ASSERT(*pHandlePS == NULL);

#if	defined (_DEBUG) && !defined (_SOCKET_TEST)
	wsprintf(strFilePath, "%s%s.psh", EFFECT_PATH_SHADER, filename);
	FILE *fp = fopen(strFilePath, "rb");
	if (fp)
	{
		fclose( fp);
		LPD3DXBUFFER pCode;
		D3DXAssembleShaderFromFile(strFilePath, NULL, NULL, D3DXSHADER_DEBUG, &pCode, NULL);
		hr = XSystem::m_pDevice->CreatePixelShader( (DWORD*)pCode->GetBufferPointer(), pHandlePS);
		ASSERT_IF_FAILED(hr);
		wsprintf(strFilePath, "%s%s.pso", EFFECT_PATH_DATA, filename);
		hFile = CreateFile(strFilePath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
		if (hFile != INVALID_HANDLE_VALUE)
		{
			DWORD dwFileSize = pCode->GetBufferSize();
			ASSERT(WriteFile(hFile, (void*)pCode->GetBufferPointer(), dwFileSize, &dwFileSize, NULL));
			CloseHandle(hFile);
		}
		pCode->Release();
	}
	else
#endif
	{
		wsprintf(strFilePath, "%s%s.pso", EFFECT_PATH_DATA, filename);
		hFile = CreateFile(strFilePath, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
		if (hFile == INVALID_HANDLE_VALUE)
		{
			MessageBox(NULL, strFilePath, "Shader File Open Error", MB_OK);
			return E_FAIL;
		}
		DWORD dwFileSize = GetFileSize(hFile, NULL);
		const DWORD* pShader = (DWORD*)_alloca(dwFileSize);
		ReadFile(hFile, (void*)pShader, dwFileSize, &dwFileSize, NULL);
		CloseHandle(hFile);
		hr = XSystem::m_pDevice->CreatePixelShader( pShader, pHandlePS);
		ASSERT_IF_FAILED(hr);
	}
	return hr;
}