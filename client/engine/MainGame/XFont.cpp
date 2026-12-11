#include "StdAfx.h"
#include "Xfont.h"
#include "XSystem.h"
#include "kgamesys.h"
#include "KGameSysex.h"

#define	BACK_COLOR	0xB000

static HFONT	g_hFont;
static int		g_nFontHeight;
static int		g_nFontWidth;
static CLink	g_linkTexture;
static HBITMAP	g_hBitmap;
static DWORD	*g_pBits;
static int	g_nCharPerTexture, g_nCharPerLine;
static int		g_nCodePage;
static DWORD	g_nStartVertex;
static XFont::VERTEX	*g_pVertex;
static XFont::VERTEX	*g_pBeginVertex;
static XFont::VERTEX	*g_pEndVertex;
static XFont::Texture	*g_pTexture;

class XFontLink : public CLink
{
public:
	CLink	*m_pLink;
	float	m_fZ;

	XFontLink() { Initialize(); }
	void	Initialize();
	void	Insert(XFont *pFont);
	void	Remove(XFont *pFont);
#ifdef	_DEBUG
	void	Validate();
#endif
};

XFontLink	FontNormal;
XFontLink	FontTop;

void	XFontLink::Initialize()
{
	CLink::Initialize();
	m_fZ = FLT_MAX;
	m_pLink = this;
}

void	XFontLink::Insert(XFont *pFont)
{
	float fZ = pFont->m_vPos.z;
	if (fZ <= m_fZ)
	{
		m_pLink = m_pLink->m_pPrev;
		for ( ; m_pLink != this ; m_pLink = m_pLink->m_pPrev)
		{
			XFont *p = LINK_POINTER(m_pLink, XFont, m_link);
			if (p->m_vPos.z <= fZ)
				break;

		}
		pFont->m_link.Append(m_pLink);
	}
	else
	{
		for ( ; m_pLink != this; m_pLink = m_pLink->m_pNext)
		{
			XFont *p = LINK_POINTER(m_pLink, XFont, m_link);
			if (fZ <= p->m_vPos.z)
				break;
		}
		pFont->m_link.Insert(m_pLink);
	}
	m_pLink = &pFont->m_link;
	m_fZ = fZ;
}

void	XFontLink::Remove(XFont *pFont)
{
	m_fZ = pFont->m_vPos.z;
	m_pLink = pFont->m_link.m_pNext;
	pFont->m_link.Remove();
}

#ifdef	_DEBUG
void	XFontLink::Validate()
{
	float fZ = FLT_MIN;
	for (CLink *pLink = m_pNext; pLink != this; pLink = pLink->m_pNext)
	{
		XFont *pFont = LINK_POINTER(pLink, XFont, m_link);
		ASSERT(pFont->m_vPos.z >= fZ);
		fZ = pFont->m_vPos.z;
	}
}
#endif

inline XFont::VERTEX InitVertex(D3DXVECTOR4 p, FLOAT tu, FLOAT tv)
{
	XFont::VERTEX v;
	v.p = p;
	v.tu = tu;
	v.tv = tv;
	return v;
}

XFont::Texture	*XFont::Texture::Create()
{
	LPDIRECT3DTEXTURE9 pTexture;
	HRESULT hr = XSystem::m_pDevice->CreateTexture(TEXTURE_SIZE, TEXTURE_SIZE, 1, 0, D3DFMT_A4R4G4B4,
                                      D3DPOOL_MANAGED, &pTexture, NULL);
	if (FAILED(hr))
		return NULL;

	return new XFont::Texture(pTexture);
}

XFont::Texture::Texture(LPDIRECT3DTEXTURE9 pTexture)
{
	m_pTexture = pTexture;
	m_nAvail = g_nCharPerTexture;
	Slot *pSlot = &m_slot[0];
	int j = 1;
	int nLine = g_nCharPerTexture / g_nCharPerLine;
	for (int i = 0 ; i < nLine; i++)
	{
		for (; j < g_nCharPerLine; j++)
		{
			int nSlot = i * (TEXTURE_SIZE/CHAR_WIDTH) + j;
			pSlot->m_nNext = nSlot;
			pSlot = &m_slot[nSlot];
		}
		j = 0;
	}
	pSlot->m_nNext = -1;
	m_nFreeSlot = 0;
	m_link.PushBack(&g_linkTexture);
}

XFont::Texture::~Texture()
{
	m_link.Remove();
	m_pTexture->Release();
}

void	XFont::Texture::Free(int nSlot)
{
	ASSERT(nSlot >= 0);
	int nFreeSlot = nSlot;
	Slot	*pSlot;
	for ( ; ; )
	{
		pSlot = &m_slot[nSlot];
		m_nAvail++;
		nSlot = pSlot->m_nNext;
		if (nSlot < 0)
			break;
	}
	pSlot->m_nNext = m_nFreeSlot;
	m_nFreeSlot = nFreeSlot;
	if (m_nAvail == g_nCharPerTexture)
		delete this;
}

BOOL	XFont::InitDevice()
{	
//	if (!g_nCodePage)
//		g_nCodePage = Control::m_nCodePage;

	g_nCodePage = Control::m_nClientCP;

	HDC hdc = CreateCompatibleDC(NULL);
	ASSERT(hdc);

	if (!g_hFont)
	{
		BREAK();
		g_hFont = (HFONT)GetStockObject( SYSTEM_FIXED_FONT);	
	}
	
	HFONT hFont = (HFONT) SelectObject( hdc, g_hFont); 
	TEXTMETRIC	tm;
	GetTextMetrics( hdc, &tm );
	g_nFontHeight = tm.tmHeight;
	g_nFontWidth = tm.tmMaxCharWidth;
	if (g_nFontWidth < CHAR_WIDTH)
		g_nFontWidth = CHAR_WIDTH;
	g_nCharPerLine = TEXTURE_SIZE / g_nFontWidth;
	if (g_nFontHeight < CHAR_HEIGHT)
		g_nCharPerTexture = g_nCharPerLine * (TEXTURE_SIZE / CHAR_HEIGHT);
	else
		g_nCharPerTexture = g_nCharPerLine * (TEXTURE_SIZE / g_nFontHeight);
	SelectObject(hdc, hFont);
	g_linkTexture.Initialize();

	BITMAPINFO bmi;
    ZeroMemory( &bmi.bmiHeader, sizeof(BITMAPINFOHEADER) );
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       =  g_nFontWidth;
    bmi.bmiHeader.biHeight      = -g_nFontHeight;
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biBitCount    = 32;

    g_hBitmap = CreateDIBSection( hdc, &bmi, DIB_RGB_COLORS, (void**)&g_pBits, NULL, 0 );
	if (g_hBitmap == 0) {
		DeleteDC(hdc);
		return FALSE;
	}
	HGDIOBJ hBitmap = SelectObject(hdc, g_hBitmap);
	FillRect(hdc, &CRect(0, 0, g_nFontWidth, g_nFontHeight), (HBRUSH) GetStockObject(WHITE_BRUSH));
	SelectObject(hdc, hBitmap);
	DeleteDC(hdc);
	return TRUE;
}

void	XFont::DeleteDevice()
{
	if (g_hBitmap) {
		DeleteObject(g_hBitmap);
		g_hBitmap = 0;
	}
	g_hFont = 0;
	g_nCodePage = 0;
}

void	XFont::PresetFont(HFONT hFont)
{
	g_hFont = hFont; 
}

void	XFont::PresetCodePage(int nCodePage)
{
//	g_nCodePage = nCodePage;
}

XFont	*XFont::Create(LPCSTR strText, DWORD color, DWORD dwFlags)
{
	int	nChar = 0;
	for (LPCSTR str = strText; *str; ) {
		if (::IsDBCSLeadByteEx(g_nCodePage, *str))
			str += 2;
		else
			str++;
		nChar++;
	}
	ASSERT(nChar);
	XFont::Texture *pTexture;
	for (CLink *pLink = g_linkTexture.m_pNext; ; pLink = pLink->m_pNext) {
		if (pLink == &g_linkTexture) {
			if ((pTexture = XFont::Texture::Create()) == 0)
				return NULL;
			if (pTexture->m_nAvail < nChar) {
				BREAK();
				return NULL;
			}
			break;
		}
		pTexture = LINK_POINTER(pLink, XFont::Texture, m_link);  
		if (pTexture->m_nAvail >= nChar)
			break;
	}
	return new XFont(strText, color, dwFlags, pTexture);
}



XFont	*XFont::CreateEX(LPCSTR strText, LPCSTR strTextEX, DWORD color, DWORD dwFlags)
{
	int	nChar = 0;
	LPCSTR str = NULL;
	for ( str = strText; *str; ) {
		if (::IsDBCSLeadByteEx(g_nCodePage, *str))
			str += 2;
		else
			str++;
		nChar++;
	}

	str = NULL;
	for ( str = strTextEX; *str; ) {
		if (::IsDBCSLeadByteEx(g_nCodePage, *str))
			str += 2;
		else
			str++;
		nChar++;
	}

	ASSERT(nChar);
	XFont::Texture *pTexture;
	for (CLink *pLink = g_linkTexture.m_pNext; ; pLink = pLink->m_pNext) {
		if (pLink == &g_linkTexture) {
			if ((pTexture = XFont::Texture::Create()) == 0)
				return NULL;
			if (pTexture->m_nAvail < nChar) {
				BREAK();
				return NULL;
			}
			break;
		}
		pTexture = LINK_POINTER(pLink, XFont::Texture, m_link);
		if (pTexture->m_nAvail >= nChar)
			break;
	}
	return new XFont(strText, strTextEX, color, dwFlags, pTexture);
}

XFont::XFont(LPCSTR strText, DWORD color, DWORD dwFlags, XFont::Texture *pTexture)
{
#ifdef	_DEBUG
	m_strText = strText;
#endif
	m_pTexture = pTexture;
	m_dwFlags = dwFlags;
	int nSlot = pTexture->m_nFreeSlot;
	m_nSlot = nSlot;
	HDC hdc = CreateCompatibleDC(NULL);
	ASSERT(hdc);
	if (hdc)
	{
		HFONT hFont = (HFONT) SelectObject( hdc, g_hFont);
		HGDIOBJ hBitmap = SelectObject(hdc, g_hBitmap);

		SetBkColor(hdc, 0x00000000 );
		
		SetTextColor(hdc,color);

		DWORD dwFlag = GetFontLanguageInfo(hdc);
		GCP_RESULTS result;
		WCHAR	glyphs;
		int	dxwidth;
		memset(&result, 0, sizeof(GCP_RESULTS));
		result.lStructSize = sizeof(GCP_RESULTS);
		result.lpGlyphs = &glyphs;
		result.lpDx = &dxwidth;
		D3DLOCKED_RECT d3dlr;
		m_pTexture->m_pTexture->LockRect( 0, &d3dlr, 0, 0 );
		Slot	*pSlot;
		m_nChar = 0;
		m_nWidth = 0;
		m_nLineTwoSlot = -1;
		m_nWidth_LineTwo = 2;
		for (LPCSTR str = strText; *str; )
		{
			ASSERT(nSlot >= 0);
			pSlot = &pTexture->m_slot[nSlot];
			if (::IsDBCSLeadByteEx(g_nCodePage, *str))
			{
				result.nGlyphs = 2;
				Control::GetCharacterPlacement(hdc, str, 2, 0, &result, dwFlag);
				//Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE | ETO_GLYPH_INDEX, 0, (LPCSTR) glyphs, 1, 0);
				Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE, 0, str, 2, 0);
				str += 2;
			}
			else
			{
				result.nGlyphs = 1;
				::GetCharacterPlacement(hdc, str, 1, 0, &result, dwFlag);
				//Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE | ETO_GLYPH_INDEX, 0, (LPCSTR) glyphs, 1, 0);				
				Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE, 0, str, 1, 0);
				str++;
			}

			pSlot->m_nWidth = dxwidth;
			DWORD *pSrcRow = g_pBits;
			unsigned x_pos = nSlot & (TEXTURE_SIZE/CHAR_WIDTH-1);
			unsigned y_pos = (unsigned) nSlot / (TEXTURE_SIZE/CHAR_WIDTH);
			BYTE *pDstRow = (BYTE *)d3dlr.pBits + x_pos * g_nFontWidth * sizeof(WORD) + y_pos * g_nFontHeight * d3dlr.Pitch;

			for( int y = g_nFontHeight; --y >= 0; )
			{
				DWORD *pSrc = pSrcRow;
				WORD *pDst = (WORD*)pDstRow;
				for( int x = dxwidth; --x >= 0; )
				{
					DWORD bit = *pSrc++ & 0xffffff;
					if ( bit == 0)
					{
						*pDst++ = BACK_COLOR;	// transparent
					}
					else
					{
						*pDst++ = (WORD) (0xf000 | ((bit & 0x00f00000) >> 12) | ((bit & 0x0000f000) >> 8) 
							| ((bit & 0x000000f0)	 >> 4)); 
					}
				}
				pSrcRow += g_nFontWidth;
				pDstRow += d3dlr.Pitch;
			}
			m_nWidth += dxwidth; 
			nSlot = pSlot->m_nNext;
			m_nChar++;
		}

		pSlot->m_nNext = -1;
		m_pTexture->m_nFreeSlot = nSlot;
		m_pTexture->m_nAvail -= m_nChar;
		ASSERT(m_pTexture->m_nAvail >= 0);
		m_pTexture->m_pTexture->UnlockRect(0);
		SelectObject(hdc, hBitmap);
		SelectObject(hdc, hFont);
		DeleteDC(hdc);
	}

	m_bShow = FALSE;
	m_bRender = TRUE;

	if (dwFlags & TOP)
	{
		m_vPos.z = FontTop.m_fZ;
		FontTop.Insert(this);
	}
	else
	{
		m_vPos.z = FontNormal.m_fZ;
		FontNormal.Insert( this );
	}
}

XFont::XFont(LPCSTR strText, LPCSTR strTextEX, DWORD color, DWORD dwFlags, XFont::Texture *pTexture)
{
#ifdef	_DEBUG
	m_strText = strText;
#endif
	m_pTexture = pTexture;
	m_dwFlags = dwFlags;
	int nSlot = pTexture->m_nFreeSlot;
	m_nSlot = nSlot;
	HDC hdc = CreateCompatibleDC(NULL);
	ASSERT(hdc);
	if (hdc)
	{
		HFONT hFont = (HFONT) SelectObject( hdc, g_hFont);
		HGDIOBJ hBitmap = SelectObject(hdc, g_hBitmap);
		
		SetBkColor(hdc, 0x00000000 );
		SetTextColor(hdc,color);

		DWORD dwFlag = GetFontLanguageInfo(hdc);

		GCP_RESULTS result;
		WCHAR	glyphs;
		int	dxwidth;
		memset(&result, 0, sizeof(GCP_RESULTS));
		result.lStructSize = sizeof(GCP_RESULTS);
		result.lpGlyphs = &glyphs;
		result.lpDx = &dxwidth;
		D3DLOCKED_RECT d3dlr;
		m_pTexture->m_pTexture->LockRect( 0, &d3dlr, 0, 0 );

		Slot	*pSlot;
		m_nChar = 0;
		m_nWidth = 0;
		m_nWidth_LineTwo = 0;
		m_nLineTwoSlot = -1;
		LPCSTR str = NULL;
		unsigned LineX=0;
		for (str = strText; *str; ) {
			ASSERT(nSlot >= 0);
			pSlot = &pTexture->m_slot[nSlot];
			if (::IsDBCSLeadByteEx(g_nCodePage, *str)) {
				result.nGlyphs = 2;
				Control::GetCharacterPlacement(hdc, str, 2, 0, &result, dwFlag);
				//Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE | ETO_GLYPH_INDEX, 0, (LPCSTR) glyphs, 1, 0);
				Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE, 0, str, 2, 0);
				str += 2;
			}
			else {
				result.nGlyphs = 1;
				::GetCharacterPlacement(hdc, str, 1, 0, &result, dwFlag);
				//Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE | ETO_GLYPH_INDEX, 0, (LPCSTR) glyphs, 1, 0);				
				Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE, 0, str, 1, 0);
				str++;
			}
			pSlot->m_nWidth = dxwidth;
			DWORD *pSrcRow = g_pBits;
			unsigned x_pos = nSlot & (TEXTURE_SIZE/CHAR_WIDTH-1);
			LineX = x_pos;
			unsigned y_pos = (unsigned) nSlot / (TEXTURE_SIZE/CHAR_WIDTH);
			BYTE	*pDstRow = (BYTE *)d3dlr.pBits + x_pos * g_nFontWidth * sizeof(WORD) + y_pos * g_nFontHeight * d3dlr.Pitch;
			for( int y = g_nFontHeight; --y >= 0; )
			{
				DWORD *pSrc = pSrcRow;
				WORD *pDst = (WORD*)pDstRow;
				for( int x = dxwidth; --x >= 0; )
				{
					DWORD bit = *pSrc++ & 0xffffff;
					if ( bit == 0) {
						*pDst++ = BACK_COLOR;	// transparent
					}
					else {
						*pDst++ = (WORD) (0xf000 | ((bit & 0x00f00000) >> 12) | ((bit & 0x0000f000) >> 8) 
							| ((bit & 0x000000f0)	 >> 4)); 
					}
				}
				pSrcRow += g_nFontWidth;
				pDstRow += d3dlr.Pitch;
			}
			m_nWidth += dxwidth; 
			nSlot = pSlot->m_nNext;
			m_nChar++;
		}

		SetTextColor(hdc,RGB(255,255,215));
		m_nLineTwoSlot = nSlot;
		str = NULL;
		for (str = strTextEX; *str; ) {
			ASSERT(nSlot >= 0);
			pSlot = &pTexture->m_slot[nSlot];
			if (::IsDBCSLeadByteEx(g_nCodePage, *str)) {
				result.nGlyphs = 2;
				Control::GetCharacterPlacement(hdc, str, 2, 0, &result, dwFlag);				
				Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE, 0, str, 2, 0);
				str += 2;
			}
			else {
				result.nGlyphs = 1;
				::GetCharacterPlacement(hdc, str, 1, 0, &result, dwFlag);					
				Control::ExtTextOut(hdc, 0, 0, ETO_OPAQUE, 0, str, 1, 0);
				str++;
			}
			pSlot->m_nWidth = dxwidth;
			DWORD *pSrcRow = g_pBits;
			unsigned x_pos = nSlot & (TEXTURE_SIZE/CHAR_WIDTH-1);		
			unsigned y_pos = (unsigned) nSlot / (TEXTURE_SIZE/CHAR_WIDTH);			
			BYTE	*pDstRow = (BYTE *)d3dlr.pBits + x_pos * g_nFontWidth * sizeof(WORD) + y_pos * g_nFontHeight * d3dlr.Pitch;
			for( int y = g_nFontHeight; --y >= 0; )
			{
				DWORD *pSrc = pSrcRow;
				WORD *pDst = (WORD*)pDstRow;
				for( int x = dxwidth; --x >= 0; )
				{
					DWORD bit = *pSrc++ & 0xffffff;
					if ( bit == 0) {
						*pDst++ = BACK_COLOR;	// transparent
					}
					else {
						*pDst++ = (WORD) (0xf000 | ((bit & 0x00f00000) >> 12) | ((bit & 0x0000f000) >> 8) 
							| ((bit & 0x000000f0)	 >> 4)); 
					}
				}
				pSrcRow += g_nFontWidth;
				pDstRow += d3dlr.Pitch;
			}		
			m_nWidth_LineTwo += dxwidth;
			nSlot = pSlot->m_nNext;
			m_nChar++;
		}

		pSlot->m_nNext = -1;
		m_pTexture->m_nFreeSlot = nSlot;
		m_pTexture->m_nAvail -= m_nChar;
		ASSERT(m_pTexture->m_nAvail >= 0);
		m_pTexture->m_pTexture->UnlockRect(0);
		SelectObject(hdc, hBitmap);
		SelectObject(hdc, hFont);
		DeleteDC(hdc);
	}
	m_bShow = FALSE;
	m_bRender = TRUE;
	if (dwFlags & TOP) {
		m_vPos.z = FontTop.m_fZ;
		FontTop.Insert(this);
	}
	else {
		m_vPos.z = FontNormal.m_fZ;
		FontNormal.Insert(this);
	}
}






XFont::~XFont(void)
{
	if (m_dwFlags & TOP) 
		FontTop.Remove(this);
	else
		FontNormal.Remove(this);
	m_pTexture->Free(m_nSlot);
}

void	XFont::Move(D3DXVECTOR3 vPos)
{
	ASSERT(!(m_dwFlags & TOP));

	FontNormal.Remove(this);
	m_vPos = vPos;
	m_vPos_LineTwo = vPos;
	FontNormal.Insert(this);
	if (m_dwFlags & CENTER)
	{
		m_vPos.x -= (m_nWidth / 2);
		m_vPos_LineTwo.x -= (m_nWidth_LineTwo / 2);
	}
	if( m_dwFlags & UPPER)
		m_vPos.y -= CHAR_HEIGHT;
}

void	XFont::Lock()
{
	if (g_nStartVertex + g_nCharPerTexture * 6 > VB_SIZE / sizeof(VERTEX)) {
		g_nStartVertex = 0;
		ASSERT(g_nCharPerTexture * 6 <= VB_SIZE / sizeof(VERTEX));
	}
	XSystem::m_pVB->Lock(g_nStartVertex * sizeof(VERTEX), g_nCharPerTexture * sizeof(VERTEX) * 6, 
		(void **) &g_pVertex, g_nStartVertex ? D3DLOCK_NOOVERWRITE : D3DLOCK_DISCARD);
	g_pBeginVertex = g_pVertex;
	g_pEndVertex = g_pVertex + g_nCharPerTexture * 6;
}

void	XFont::Unlock()
{
	XSystem::m_pVB->Unlock();
	int nTri = g_pVertex - g_pBeginVertex;
	if (!nTri) 
		return;
	XSystem::m_pDevice->DrawPrimitive(D3DPT_TRIANGLELIST, g_nStartVertex, nTri/3);
	g_nStartVertex += nTri;
}

void	XFont::Render()
{
	if (FontNormal.m_pNext == &FontNormal) // empty
		return;

	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
    XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
    XSystem::m_pDevice->SetRenderState( D3DRS_SRCBLEND,   D3DBLEND_SRCALPHA );
    XSystem::m_pDevice->SetRenderState( D3DRS_DESTBLEND,  D3DBLEND_INVSRCALPHA );
    XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );
    XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );
    XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE );
    XSystem::m_pDevice->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    XSystem::m_pDevice->SetStreamSource( 0, XSystem::m_pVB, 0, sizeof(VERTEX) );
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
	XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

	g_nStartVertex = 0;
	g_pTexture = 0;
	Lock();
	for (CLink *pLink = FontNormal.m_pNext; pLink != &FontNormal; pLink = pLink->m_pNext)
	{
		XFont *pFont = LINK_POINTER(pLink, XFont, m_link);
		if(pFont->m_bShow)
			pFont->DrawFont();
	}
	Unlock();
    XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	//XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ZWRITEENABLE, TRUE);
}

void	XFont::RenderTop()
{
	if (FontTop.m_pNext == &FontTop) // empty
		return;

	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
    XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
    XSystem::m_pDevice->SetRenderState( D3DRS_SRCBLEND,   D3DBLEND_SRCALPHA );
    XSystem::m_pDevice->SetRenderState( D3DRS_DESTBLEND,  D3DBLEND_INVSRCALPHA );
    XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );
    XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );
    XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_NONE );
    XSystem::m_pDevice->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    XSystem::m_pDevice->SetStreamSource( 0, XSystem::m_pVB, 0, sizeof(VERTEX) );
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
	XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
	XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

	XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, FALSE);

	g_nStartVertex = 0;
	g_pTexture = 0;
	Lock();
	for (CLink *pLink = FontTop.m_pNext; pLink != &FontTop; pLink = pLink->m_pNext) {
		XFont *pFont = LINK_POINTER(pLink, XFont, m_link);
		if (pFont->m_bShow)
			pFont->DrawFont();
	}
	Unlock();
    XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
}

void	XFont::DrawFont()
{
	if (g_pVertex + m_nChar * 6 > g_pEndVertex) {
		Unlock();
		Lock();
	}
	if (m_pTexture != g_pTexture) {
		if (g_pVertex != g_pBeginVertex) {
			Unlock();
			Lock();
		}
		XSystem::m_pDevice->SetTexture( 0, m_pTexture->m_pTexture);
		g_pTexture = m_pTexture;
	}
	int nChar = 0;

	Slot	*pSlot;
	D3DXVECTOR3 vPos = m_vPos;
	BOOL bFlag=TRUE;
	float SavePos_Y = vPos.y + g_nFontHeight+1;
	float SavePos_X = m_vPos_LineTwo.x;
	for (int nSlot = m_nSlot; nSlot >= 0 ; nSlot = pSlot->m_nNext)
	{
		if( nSlot == m_nLineTwoSlot && m_nLineTwoSlot != -1)
			bFlag = FALSE;

		pSlot = &m_pTexture->m_slot[nSlot];
		unsigned x_pos = nSlot & (TEXTURE_SIZE/CHAR_WIDTH-1);
		unsigned y_pos = (unsigned) nSlot / (TEXTURE_SIZE/CHAR_WIDTH);

		FLOAT x1;
		FLOAT y1;
		if( bFlag)
		{
			x1 = vPos.x + pSlot->m_nWidth;
			y1 = vPos.y + g_nFontHeight;
		}
		else
		{
			vPos.y = SavePos_Y;
			vPos.x = SavePos_X;
			x1 = vPos.x + pSlot->m_nWidth;
			y1 = vPos.y + g_nFontHeight;
			bFlag = TRUE;
		}

		FLOAT tu0 = (FLOAT)(x_pos * g_nFontWidth)/TEXTURE_SIZE;
		FLOAT tv0 = (FLOAT)(y_pos * g_nFontHeight)/TEXTURE_SIZE;
		FLOAT tu1 = tu0 + (FLOAT)pSlot->m_nWidth/TEXTURE_SIZE;
		FLOAT tv1 = tv0 + (FLOAT)(g_nFontHeight)/TEXTURE_SIZE;
		
		*g_pVertex++ = InitVertex(D3DXVECTOR4(vPos.x, y1, vPos.z, 1.0f), tu0, tv1);
		*g_pVertex++ = InitVertex(D3DXVECTOR4(vPos.x, vPos.y, vPos.z, 1.0f), tu0, tv0);
		*g_pVertex++ = InitVertex(D3DXVECTOR4(x1, y1, vPos.z, 1.0f), tu1, tv1);
		*g_pVertex++ = InitVertex(D3DXVECTOR4(x1, y1, vPos.z, 1.0f), tu1, tv1);
		*g_pVertex++ = InitVertex(D3DXVECTOR4(vPos.x, vPos.y, vPos.z, 1.0f), tu0, tv0);
		*g_pVertex++ = InitVertex(D3DXVECTOR4(x1, vPos.y, vPos.z, 1.0f), tu1, tv0);
		vPos.x = x1;		
	}
}

void XFont::OnChangeCamera()
{
	ASSERT( XSystem::m_pDevice);
	if( !XSystem::m_pDevice)
		return;

	CLink link;
	
	link.Initialize();
	FontNormal.MoveTo(&link);
	FontNormal.Initialize();

	for (CLink *pLink = link.m_pNext; pLink != &link; )
	{
		XFont *pFont = LINK_POINTER(pLink, XFont, m_link);
		pLink = pLink->m_pNext;
		if (pFont->UpdatePos())
		{
			FontNormal.Insert(pFont);
		}
		else
		{
			pFont->m_vPos.z = FontNormal.m_fZ;
			FontNormal.Insert(pFont);
		}
	}

#ifdef	_DEBUG
	FontNormal.Validate();
#endif
}

BOOL XFont::UpdatePos()
{
	D3DXVECTOR3 vPos;

	if (!m_bRender)
	{
		m_bShow = FALSE;
		return FALSE;
	}
	
	D3DXVec3TransformCoord( &vPos, &m_vWorld, &XSystem::m_mViewProj);
	
	if( fabs( vPos.x) < 1.0f && fabs(vPos.y) < 1.0f && vPos.z > 0 && vPos.z < 1.0f)
	{
		m_vPos.x = floorf((vPos.x + 1.0f) * KWindowCollector::GetViewWidth() * 0.5f) - 0.5f;
		m_vPos.y = floorf((1.0f - vPos.y) * KWindowCollector::GetViewHeight() * 0.5f) - 0.5f;
		m_vPos.z = vPos.z;
		m_bShow = TRUE;
		m_vPos_LineTwo = m_vPos;

		if (m_dwFlags & CENTER)
		{
			m_vPos.x -= (m_nWidth / 2);
			m_vPos_LineTwo.x -= (m_nWidth_LineTwo / 2);
		}

		if( m_dwFlags & UPPER)
			m_vPos.y -= CHAR_HEIGHT;
		
		return TRUE;
	}

	m_bShow = FALSE;
	return FALSE;
}