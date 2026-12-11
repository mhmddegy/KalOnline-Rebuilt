#pragma once

#include "Link.h"

class XFont
{
public:

	enum {
		TEXTURE_SIZE = 256,
		CHAR_HEIGHT = 12,
		CHAR_WIDTH = 16, // two's power
	};

	enum {
		CENTER	= 1,
		UPPER	= 2,
		TOP		= 4,
	};

	struct VERTEX { D3DXVECTOR4 p; FLOAT tu, tv; };

	class Slot
	{
	public:
		int		m_nNext;
		int		m_nWidth;
	};

	class Texture
	{
	public:
		CLink	m_link;
		int		m_nAvail;
		Slot	m_slot[(TEXTURE_SIZE/CHAR_WIDTH)*(TEXTURE_SIZE/CHAR_HEIGHT)];
		int		m_nFreeSlot;
		LPDIRECT3DTEXTURE9	m_pTexture;

		Texture(LPDIRECT3DTEXTURE9 pTexture);
		~Texture();
		void	Free(int nSlot);
		static Texture *Create();
	};

	int	m_nSlot;
	int m_nLineTwoSlot;
	Texture	*m_pTexture;
	CLink	m_link;
	int	m_nChar;
	D3DXVECTOR3	m_vPos;
	D3DXVECTOR3	m_vPos_LineTwo;
	int	m_nWidth;
	int	m_nWidth_LineTwo;
	DWORD	m_dwFlags;
#ifdef	_DEBUG
	std::string m_strText;
#endif
	
	D3DXVECTOR3 m_vWorld;
	BOOL		m_bShow;
	BOOL		m_bRender;
	BOOL UpdatePos();
	void SetWorld( D3DXVECTOR3* pWorld)
	{
		m_vWorld = *pWorld;
		UpdatePos();
	}

	XFont(LPCSTR strText, DWORD color, DWORD dwFlags, XFont::Texture *pTexture);
	XFont(LPCSTR strText, LPCSTR strTextEX, DWORD color, DWORD dwFlags, XFont::Texture *pTexture);



	~XFont(void);
	void Move(D3DXVECTOR3 vPos);
	void DrawFont();

	static BOOL InitDevice();
	static void	DeleteDevice();
	static void	PresetFont(HFONT hFont);
	static void	PresetCodePage(int nCodePage);


	static XFont *Create(LPCSTR strText, DWORD color, DWORD dwFlags);

	static XFont *CreateEX(LPCSTR strText, LPCSTR strTextEX, DWORD color, DWORD dwFlags);
	static void	Render();
	static void RenderTop();
	static void	Lock();
	static void	Unlock();
	
	static void OnChangeCamera();
};
