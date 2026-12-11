#include "StdAfx.h"
#include "kcontrol.h"
#include "KSocket.h"
#include "KGameSys.h"
#include "KGameSysex.h"
#include "roam.h"
#include "event.h"
#include "GameData/GameUser.h"
#include "XSound.h"

using namespace KGameSys;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
void CItemInfo::PutOn()			{ wInfo |= ITEM_PUTON; }
void CItemInfo::PutOff()		{ wInfo &= ~ITEM_PUTON;}
BOOL CItemInfo::IsWearItem()	{ return wInfo & ITEM_PUTON; }


#else
void CItemInfo::PutOn()			{ byInfo |= ITEM_PUTON; }
void CItemInfo::PutOff()		{ byInfo &= ~ITEM_PUTON;}
BOOL CItemInfo::IsWearItem()	{ return byInfo & ITEM_PUTON; }


#endif

using namespace CControlEx;
CSlot::CDrag CSlot::m_sDragInfo;    //@ 슬롯을 드롭 후 드랍 한 곳의 컨트롤 정보를 가진다.



// CToolTip

void CToolTip::Reset()
{
	DeleteObject( m_hFont);
}

	CToolTip::CToolTip()
		: m_hFont( 0 ) {} 
	CToolTip::~CToolTip() {}

class CToolTipDC : public Control::CDC
{
public:
	POINT m_ptDest;

	POINT DrawToolTip( int width, int height)
	{
		POINT cursor;

		GetCursorPos( &m_ptDest);
		ScreenToClient( Control::CContext::m_hWnd, &m_ptDest);

		cursor.x = m_ptDest.x;
		cursor.y = m_ptDest.y;

		cursor.y += 32;

		RECT rc;
		GetClientRect(Control::CContext::m_hWnd, &rc);

		if( ( cursor.x + width) > rc.right)
			cursor.x = rc.right - width;

		if( ( cursor.y + height) > rc.bottom)
			cursor.y = rc.bottom - height;

		if( cursor.x < 0)
			cursor.x = 0;
		if( cursor.y < 0)
			cursor.y = 0;

		float fx = float( width) / float( m_size.cx);
		float fy = float( height) / float( m_size.cy);

		m_vVertex[0].p = D3DXVECTOR4(cursor.x - 0.5f, cursor.y - 0.5f, 0.9f, 1.0f);
		m_vVertex[0].tu = 0;
		m_vVertex[0].tv = 0;
		m_vVertex[1].p = D3DXVECTOR4(cursor.x + width - 0.5f, cursor.y - 0.5f, 0.9f, 1.0f);
		m_vVertex[1].tu = m_fSizeX * fx;
		m_vVertex[1].tv = 0;
		m_vVertex[2].p = D3DXVECTOR4(cursor.x - 0.5f, cursor.y + height - 0.5f, 0.9f, 1.0f);
		m_vVertex[2].tu = 0;
		m_vVertex[2].tv = m_fSizeY * fy;
		m_vVertex[3].p = D3DXVECTOR4(cursor.x + width - 0.5f, cursor.y + height - 0.5f, 0.9f, 1.0f);
		m_vVertex[3].tu = m_fSizeX * fx;
		m_vVertex[3].tv = m_fSizeY * fy;

		CDC::OnPaint();

		return cursor;
	}
};

void CToolTip::SetTip( LPCTSTR pTipString) 
{
	if( m_pDC && pTipString)
	{
		if( strcmp( pTipString, m_szTip.c_str()) != 0)
		{
			m_szTip = pTipString;

			//POINT* pPt = &((CToolTipDC*)m_pDC)->m_ptDest;
			//GetCursorPos( pPt);
			//ScreenToClient( Control::CContext::m_hWnd, pPt);

			InvalidateRect();
		}
	}
}

Control::CDC* CToolTip::OnCreateDC()
{
	Control::CDC *pDC = new CToolTipDC;

	POINT pt = m_ptWindow;
	SIZE size = m_sizeWindow;

	pDC->Create(this, pt, size, 0x80000000, RGB( 0, 0, 0));
	return pDC;
}

BOOL CToolTip::Create()
{
	m_ptWindow.x = 0;
	m_ptWindow.y = 0;
	m_sizeWindow.cx = MAX_WIDTH;
	m_sizeWindow.cy = MAX_HEIGHT;

	RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};
	BOOL bRet = CControl::Create( Control::CContext::GetRoot(), &rc, OVERLAPPED);
	if( !bRet)
		return FALSE;

	m_hFont = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), LAYOUT_FONTHEIGHT);

#ifdef	GAME
	CreateDC();
#endif

	InvalidateRect();


	return TRUE;
}

void CToolTip::Destroy()
{
	Reset();
}

void CToolTip::Draw()
{
	if( !m_pDC)
		return;

	if( m_szTip.empty())
		return;

	POINT pt = ((CToolTipDC*) m_pDC)->DrawToolTip( m_rcClip.right - m_rcClip.left, m_rcClip.bottom - m_rcClip.top );

}

void CToolTip::OnPaint(HDC hdc, LPRECT prcClip)
{
	const int edge = 5;
	const int lineoffset = 2;

	int nLine = 0;

	int nColor = SetTextColor( hdc, TEXTCOLOR_GENERAL);
	int nMode = SetBkMode( hdc, TRANSPARENT);
	HFONT hFont = SelectFont( hdc, m_hFont);

	RECT rcClip = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

	int	nCount = (int) m_szTip.size();
	LPCSTR	lpString = m_szTip.c_str();
	LPWSTR pGlyphs = (LPWSTR) _alloca(nCount * sizeof(WCHAR));
	LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = pGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));

	int nCodePage = KGameSys::m_nACP;

	int nWindowWidth = MAX_WIDTH - edge * 2;

	// 필요로하는 폭을 구한다.
	LPINT pTmpWidth = pDxWidth;
	LPCSTR pTmpStr = lpString;
	int nTmp = 0;
	int nTmpMax = 0;

	for( char prev = 0; *pTmpStr; pTmpStr++ ) {
		if( *pTmpStr == 'n' && prev == '#') {
			nTmpMax = max( nTmp, nTmpMax);
			nTmp = 0;
		} else {
			nTmp += *pTmpWidth;
		}

		prev = *pTmpStr;

		pTmpWidth++;
		if (Control::IsDBCSLeadByteEx(nCodePage, *pTmpStr))
			pTmpStr++;
	}

	nTmpMax = max( nTmp, nTmpMax);
	nWindowWidth = min( nWindowWidth, nTmpMax + 10);

	POINT ptDelta = { m_ptWindow.x + edge, m_ptWindow.y + edge};
	int nLineWidth = 0;
	int nDrawLineWidth = 0;
	int	nGlyphs = 0;
	LPCSTR str = lpString;
	int startOffset = 0;
	char *ptr;
	char c;
	int i;

	// 이번 스트링의 길이를 미리 구한다
	for (i = 0, ptr = (char *)str, nLineWidth = 0; *ptr; i++)
	{
		c = *ptr;

		if (c == '#')
		{
			c = *(ptr+1);
			ptr += 2;
			if (c == 'n')
				break;
		}
		else
		{
			if (Control::IsDBCSLeadByteEx(nCodePage,c))
				ptr += 2;
			else
				ptr++;

			nLineWidth += pDxWidth[i];
		}
	}

	for (; *lpString; )
	{		
		if( !Control::IsDBCSLeadByteEx(nCodePage, *lpString) && *lpString == '#')
		{
			if( 0 != (int)( lpString - str) ) {
				int offsetx = startOffset;
				if( nLineWidth < nWindowWidth)
					offsetx += ( nWindowWidth - nLineWidth) / 2;

				//Control::ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
				//	ETO_CLIPPED | ETO_GLYPH_INDEX, &rcClip, (LPCSTR) pGlyphs, nGlyphs, NULL);
				Control::ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
					ETO_CLIPPED, &rcClip, (LPCSTR) str, (int)( lpString - str), NULL);
				startOffset += nDrawLineWidth;

				// pGlyphs += nGlyphs;
			}

			pDxWidth += 2;
			//pGlyphs += 2;
			lpString += 2;
			str = lpString;
			//nGlyphs = 0;
			nDrawLineWidth = 0;

			switch (*(lpString - 1))
			{
			case COLOR_BLACK:
				SetTextColor( hdc, RGB( 0, 0, 0));
				break;
			case COLOR_RED:
				SetTextColor( hdc, RGB( 255, 0, 0));
				break;
			case COLOR_ORANGE:
				SetTextColor( hdc, RGB( 255, 128, 64));
				break;
			case COLOR_YELLOW:
				SetTextColor( hdc, RGB( 255, 255, 0));
				break;
			case COLOR_GREEN:
				SetTextColor( hdc, RGB( 0, 255, 0));
				break;
			case COLOR_CYAN:
				SetTextColor( hdc, RGB( 0, 255, 255));
				break;
			case COLOR_BLUE:
				SetTextColor( hdc, RGB( 0, 128, 255));
				break;
			case COLOR_MAGENTA:
				SetTextColor( hdc, RGB( 255, 0, 255));
				break;			
			case COLOR_WHITE:
				SetTextColor( hdc, RGB( 255, 255, 255));
				break;
			case COLOR_PURPLE:
				SetTextColor( hdc, RGB( 170, 85, 255));
				break;	
			case ' ':
				break;
			case 'n':
				startOffset = 0;
				nLine++;
				// 다음 스트링의 길이를 미리 구한다
				for (i = 0, ptr = (char *)str, nLineWidth = 0; *ptr; i++)
				{
					c = *ptr;

					if (c == '#')
					{
						c = *(ptr+1);
						ptr += 2;
						if (c == 'n')
							break;
					}
					else
					{
						if (Control::IsDBCSLeadByteEx(nCodePage,c))
							ptr += 2;
						else
							ptr++;

						nLineWidth += pDxWidth[i];
					}
				}
				break;
			default:
				ASSERT( 0);
			}
		}
		else 
		{
			nDrawLineWidth += *pDxWidth++;
			// nGlyphs++;
			if (Control::IsDBCSLeadByteEx(nCodePage, *lpString)) 
				lpString += 2;
			else
				lpString++;
		}
	}

	if( 0 != (int)( lpString - str) ) {
		int offsetx = 0;
		if( nLineWidth < nWindowWidth)
			offsetx = ( nWindowWidth - nLineWidth) / 2;

		//Control::ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
		//	ETO_CLIPPED | ETO_GLYPH_INDEX, &rcClip, (LPCSTR) pGlyphs, nGlyphs, NULL);
		Control::ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
			ETO_CLIPPED, &rcClip, (LPCSTR) str, ( int) ( lpString - str) , NULL);

		// pGlyphs += nGlyphs;
		nLine += 1;
	}

	m_rcClip.left = m_ptWindow.x;
	m_rcClip.top = m_ptWindow.y;

	m_rcClip.right = m_ptWindow.x + nWindowWidth + edge * 2;
	m_rcClip.bottom = m_ptWindow.y + edge * 2 + nLine * LAYOUT_FONTHEIGHT;

	if( nLine > 1)
		m_rcClip.bottom += lineoffset * ( nLine - 1);

	KControlDecorator::DrawEdge( hdc, &m_rcClip, &m_rcClip);

	SelectFont( hdc, hFont);
	SetTextColor( hdc, nColor);
	SetBkMode( hdc, nMode);
}


// Status
CStatus::CStatus() : m_pProgressHP( 0), m_pProgressMP( 0), m_pProgressXPMain( 0), m_pProgressXPSub( 0), m_pCompasTexture( 0)
{
	int nInfoWidth = LAYOUT_BAR_WIDTH + LAYOUT_BORDER * 2;
	int nInfoHeight = (LAYOUT_BAR_HEIGHT+LAYOUT_BORDER) * 4 + LAYOUT_BORDER;

	m_sizeWindow.cx = nInfoWidth + 
		KControlDecorator::GetSize( KControlDecorator::RES_STATUS_LEFT).cx + 
		KControlDecorator::GetSize( KControlDecorator::RES_STATUS_RIGHT).cx;

	m_sizeWindow.cy = KControlDecorator::GetSize( KControlDecorator::RES_STATUS_LEFT).cy;

	ASSERT( m_sizeWindow.cy >= nInfoHeight);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, KControlDecorator::GetSize( KControlDecorator::RES_STATUS_LEFT).cx,
		(m_sizeWindow.cy - nInfoHeight) / 2);

	XSystem::SetPath( 0, "Data\\HyperText\\");
	m_pCompasTexture = CTexture::Load( "Compas_t.GTX", CTexture::NO_MIPMAP);

	//main-character.bmp    
}

CStatus::~CStatus()
{
	Reset();

	SAFE_RELEASE( m_pCompasTexture);
}

void CStatus::Reset()
{
	SAFE_DELETE( m_pProgressHP);
	SAFE_DELETE( m_pProgressMP);

	SAFE_DELETE( m_pProgressXPMain);
	SAFE_DELETE( m_pProgressXPSub);

	DeleteObject( m_hFont);
}

void CStatus::SetStatus( float fHP, float fMP, float fXP)
{
	m_pProgressHP->m_fProgress = fHP;
	m_pProgressMP->m_fProgress = fMP;

	m_pProgressXPMain->m_fProgress = fXP;

	float fSub = ( fXP * 10.0f);
	fSub = fSub - floorf( fSub);

	m_pProgressXPSub->m_fProgress = fSub;

	char szTemp[MAX_PATH];
	_snprintf( szTemp, MAX_PATH, "%d/%d", (int)KGameSys::m_nHP, KGameSys::m_nMaxHP);
	m_strHP = szTemp;

	_snprintf( szTemp, MAX_PATH, "%d/%d", KGameSys::m_nMP, KGameSys::m_nMaxMP);
	m_strMP = szTemp;

	_snprintf( szTemp, MAX_PATH, "%.2f%%", (fSub*100));
	m_strEXP = szTemp;

	//#ifndef COSMO_TEST
	if( KCommand::m_bShowWorldMap)
		return;

	InvalidateRect();
	//#endif
}

void CStatus::Create()
{
	SetPosition( "status", 0, 0);

	BOOL bRet = CMovableControl::Create();
	if( !bRet)
		return;

	m_rcClip.left = m_ptWindow.x;
	m_rcClip.top = m_ptWindow.y;
	m_rcClip.right = m_ptWindow.x + m_sizeWindow.cx;
	m_rcClip.bottom = m_ptWindow.y + m_sizeWindow.cy;

	RECT rcProgress = { 
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top,
			m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + LAYOUT_BAR_WIDTH,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top + LAYOUT_BAR_HEIGHT };

		m_pProgressHP = new CProgress;
		m_pProgressHP->m_nColor = RGB( 255, 0, 0);
		m_pProgressHP->m_nBrush = CProgress::HPIMG;
		//m_pProgressHP->m_szText = "체력";
		m_pProgressHP->Create( this, &rcProgress);

		OffsetRect( &rcProgress, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
		m_pProgressMP = new CProgress;
		m_pProgressMP->m_nColor = RGB( 0, 0, 255);
		m_pProgressMP->m_nBrush = CProgress::MPIMG;
		//m_pProgressMP->m_szText = "기력";
		m_pProgressMP->Create( this, &rcProgress);

		OffsetRect( &rcProgress, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
		m_pProgressXPMain = new CProgress;
		m_pProgressXPMain->m_nBrush = CProgress::XPIMG;
		m_pProgressXPMain->m_nColor = RGB( 255, 255, 1);
		m_pProgressXPMain->m_nProgressStyle = CProgress::POINTS;
		//m_pProgressXPMain->m_szText = "경험치";
		m_pProgressXPMain->Create( this, &rcProgress);

		OffsetRect( &rcProgress, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
		m_pProgressXPSub = new CProgress;
		m_pProgressXPSub->m_nBrush = CProgress::XPIMG;
		m_pProgressXPSub->m_nColor = RGB( 255, 255, 1);
		m_pProgressXPSub->Create( this, &rcProgress);

		m_hFont = (HFONT) CreateFont( Control::CodePageToLanguage(KGameSys::m_nACP), 11);

		InvalidateRect();
}

void CStatus::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
		return;

	// DrawEdge
	RECT rcEdge;
	CopyRect( &rcEdge, &m_rcInfo);
	OffsetRect( &rcEdge, m_ptWindow.x, m_ptWindow.y);
	KControlDecorator::DrawEdge( hdc, &rcEdge, prcClip);

	// DrawImage
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_STATUS_LEFT, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + m_sizeWindow.cx - KControlDecorator::GetSize( KControlDecorator::RES_STATUS_RIGHT).cx
		, m_ptWindow.y, KControlDecorator::RES_STATUS_RIGHT, prcClip, 0);

	CControl::OnPaint( hdc, prcClip);

	RECT rcEdit = { 
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top-2,
			m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + LAYOUT_BAR_WIDTH,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top + 12 };	


		int bk = SetBkMode( hdc, TRANSPARENT);
		COLORREF color = SetTextColor( hdc, RGB( 255, 255, 255));
		SelectFont( hdc, m_hFont);
#ifdef _DEBUG
		Control::DrawText( hdc, m_strHP.c_str(), (int)m_strHP.size(), &rcEdit, DT_CENTER);
#endif
		OffsetRect( &rcEdit, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
#ifdef _DEBUG
		Control::DrawText( hdc, m_strMP.c_str(), (int)m_strMP.size(), &rcEdit, DT_CENTER);
		SetTextColor( hdc, color);
#endif		
		OffsetRect( &rcEdit, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
		OffsetRect( &rcEdit, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
		color = SetTextColor( hdc, RGB( 255, 255, 255));

#ifdef TEMP_EXP_VIEW_ERROR_OEN_071002
		// #test005
		// 임시로 경험치 방식 하드코딩 수정 이유 분석 후 제대로 수정 요망
		if(KSetting::op.m_nShow_hpNum != 0)
		{
			rcEdit.bottom += 10;
			rcEdit.top += 10;
			Control::DrawText( hdc, m_strEXP.c_str(), (int)m_strEXP.size(), &rcEdit, DT_CENTER);
		}		
		else
#endif
		{        
			Control::DrawText( hdc, m_strEXP.c_str(), (int)m_strEXP.size(), &rcEdit, DT_CENTER);
		}


		SetTextColor( hdc, color);	
		SetBkMode( hdc, bk);
}

void CStatus::OnPaint()
{
	if( KCommand::m_bShowWorldMap)
		return;

	CMovableControl::OnPaint();

	if( m_pCompasTexture)
	{
		typedef struct
		{
			D3DXVECTOR4 vPos;
			float u, v;
		} COMPAS_VERTEX;

		const float half = 32.0f;

		COMPAS_VERTEX v[ 4] = { 
			{ D3DXVECTOR4( -half, half, 0.9f, 1.0f), 0, 1},
			{ D3DXVECTOR4( -half, -half, 0.9f, 1.0f), 0, 0},
			{ D3DXVECTOR4( half, half, 0.9f, 1.0f), 1, 1},
			{ D3DXVECTOR4( half, -half, 0.9f, 1.0f), 1, 0} };

			D3DXMATRIX rot;
			D3DXMatrixRotationZ( &rot, -XSystem::m_fYaw);
			//D3DXMatrixRotationZ( &rot, 0);

			for( int i = 0 ; i < 4; ++i)
			{
				D3DXVec4Transform( &v[ i].vPos, &v[ i].vPos, &rot);
				v[ i].vPos.x += m_ptWindow.x + COMPASS_X;
				v[ i].vPos.y += m_ptWindow.y + COMPASS_Y;
			}

			XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
			XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, FALSE);
			XSystem::m_pDevice->SetTexture( 0 , m_pCompasTexture->m_pTexture);
			XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW | D3DFVF_TEX1);

			XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
			XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
			XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
			XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
			XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);

			XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE);

			XSystem::m_pDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
			XSystem::m_pDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

#ifdef _USE_DRAWPRIMITIVEUP
			XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( COMPAS_VERTEX));
#else
			DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( COMPAS_VERTEX), 4 * sizeof(COMPAS_VERTEX));
#endif

			XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
			XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
			XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	}
}

void CStatus::OnMouseLeave(POINT pt, WPARAM wParam)
{
	KGameSys::SetToolTip( "");
	CMovableControl::OnMouseLeave( pt, wParam);
}

void CStatus::OnMouseMove(POINT pt, WPARAM wParam)
{
	RECT rc = { 
		m_ptWindow.x + COMPASS_X - COMPASS_Y, 
			m_ptWindow.y,
			m_ptWindow.x + COMPASS_X + COMPASS_Y,
			m_ptWindow.y + m_sizeWindow.cy
	};

	if( Control::CContext::m_pctrTrack != this)
	{
		if( PtInRect( &rc, pt)) {
			SetTrack();
			KGameSys::SetToolTip( KMsg::Get( 125));
		}
	}

	CMovableControl::OnMouseMove( pt, wParam);
}

//------------------------------------------------------------------------------------------------------
// CStatusEx
//------------------------------------------------------------------------------------------------------


//------------------------------------------------------------------------------------------------------
// End CStatusEx
//------------------------------------------------------------------------------------------------------

// 타겟 피통 정보
// CDestInfo
CDestInfo::CDestInfo() : m_pProgressHP( 0), m_hFont( 0)
{
	m_byKind = CK_PLAYER;
	m_nColor = RGB( 255, 255, 255);

	int nInfoWidth = LAYOUT_BAR_WIDTH + LAYOUT_BORDER * 2;
	int nInfoHeight = LAYOUT_BAR_HEIGHT + LAYOUT_BORDER * 3 + LAYOUT_FONTHEIGHT;

	m_sizeWindow.cx = nInfoWidth +
		KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_LEFT).cx +
		KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_RIGHT).cx;
	m_sizeWindow.cy = KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_LEFT).cy;

	ASSERT( m_sizeWindow.cy >= nInfoHeight);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_LEFT).cx, ( m_sizeWindow.cy - nInfoHeight) / 2);
}

CDestInfo::~CDestInfo()
{
	Reset();
}

void CDestInfo::Reset()
{
	SAFE_DELETE( m_pProgressHP);
	DeleteObject( m_hFont);
	m_hFont = 0;
	m_pDest = NULL;
}

void CDestInfo::Create()
{
	SetPosition( "destinfo", ( KWindowCollector::GetViewWidth() - m_sizeWindow.cx) / 2, 0);

	if( !CMovableControl::Create())
		return;

	m_hFont = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), LAYOUT_FONTHEIGHT);

	RECT rc = { 
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left,
			m_ptWindow.y + m_rcInfo.bottom - LAYOUT_BAR_HEIGHT - LAYOUT_BORDER,
			m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + LAYOUT_BAR_WIDTH,
			m_ptWindow.y + m_rcInfo.bottom - LAYOUT_BORDER};

		m_pProgressHP = new CProgress();
		m_pProgressHP->m_nColor = RGB( 255, 255, 255);
		m_pProgressHP->m_nBrush = CProgress::HPIMG;
		m_pProgressHP->Create( this, &rc);

		m_pDest = NULL;

		InvalidateRect();
}

void CDestInfo::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
		return;

	// DrawEdge
	RECT rcEdge;
	CopyRect( &rcEdge, &m_rcInfo);
	OffsetRect( &rcEdge, m_ptWindow.x, m_ptWindow.y);
	KControlDecorator::DrawEdge( hdc, &rcEdge, prcClip);

	// DrawImage
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_DESTINFO_LEFT, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + m_sizeWindow.cx - KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_RIGHT).cx
		, m_ptWindow.y, KControlDecorator::RES_DESTINFO_RIGHT, prcClip, 0);

	CControl::OnPaint( hdc, prcClip);

	// DrawText
	RECT rc = { 
		m_ptWindow.x + LAYOUT_BORDER,
			m_ptWindow.y + LAYOUT_BORDER,
			m_ptWindow.x + LAYOUT_BORDER + LAYOUT_BAR_WIDTH,
			m_ptWindow.y + LAYOUT_BORDER + LAYOUT_FONTHEIGHT};

		OffsetRect( &rc, m_rcInfo.left, m_rcInfo.top);

		int bk = SetBkMode( hdc, TRANSPARENT);
		COLORREF color = SetTextColor( hdc, m_nColor);
		HFONT hFont = SelectFont( hdc, m_hFont);
		Control::DrawText( hdc, m_szName.c_str(), (int) m_szName.size(), &rc, DT_CENTER);

		if(  m_pDest && KCommand::m_bShowHP )
		{
			char szTemp[MAX_PATH];
			std::string m_strHP;
			COLORREF mcolor = SetTextColor( hdc,  RGB( 255, 255, 255));

			_snprintf( szTemp, MAX_PATH, "%d/%d", m_pDest->m_nCurHP,  m_pDest->m_nMaxHP);
			m_strHP = szTemp;

			OffsetRect( &rc, 0, LAYOUT_BORDER + LAYOUT_FONTHEIGHT);
			Control::DrawText( hdc, m_strHP.c_str(), (int) m_strHP.size(), &rc, DT_CENTER);
			SetTextColor( hdc, mcolor);
		}

		SelectFont( hdc, hFont);

		SetTextColor( hdc, color);
		SetBkMode( hdc, bk);


}

void CDestInfo::OnPaint()
{
	if( KCommand::m_bShowWorldMap)
		return;

	CMovableControl::OnPaint();
}

void CDestInfo::SetInfo( float fHP, LPCSTR pName, BYTE byKind, int nIID, DWORD dwColor, CGameTarget* pTarget)
{
	if( strlen( pName) <= 0)
		return;

	if( m_byKind == 255 && byKind == 255)
	{
		m_nIID = nIID;
		m_byKind = byKind;
		return;
	}

	if( m_pDest && (m_nIID == nIID) && ( m_pProgressHP->m_fProgress == fHP))
		return;

	m_nIID = nIID;
	m_byKind = byKind;

	switch( m_byKind)
	{
	case CK_PLAYER:            
		m_nColor = RGB( 255, 255, 255);
		break;

	case CK_MONSTER:
		m_nColor = dwColor;
		break;

	default:
		m_nColor = RGB( 255, 255, 255);
		break;
	}

	m_pProgressHP->m_fProgress = fHP;	
	m_szName = pName;

	m_pDest = CGame_Character::FindCharacter( nIID);


	if( KCommand::m_bShowWorldMap)
		return;

	InvalidateRect();
}

//------------------------------------------------------------------------------------------------------
// CQuickSlot
//------------------------------------------------------------------------------------------------------
void CQuickSlot::Validate()
{
	UpdateSlotData( TRUE);
	for( int page = 0; page < PAGE_COUNT; ++page)
	{
		for( int slot = 0; slot < SLOT_COUNT; ++slot)
		{
			int iid = m_vTable[ page][ slot].m_nItemID;
			if( CItemInfo::INVALIDITEMID != iid &&  KMainCharInfo::FindItemFromIID( iid) == NULL)
				m_vTable[ page][ slot].Clear();

			ValidateSkill( page, slot);												// quickslot 창 업데이트 ( 스킬을 없에는데 사용)
		}
	}

	if( m_SelSlot.m_pMacro )
	{		
		if( m_SelSlot.m_pMacro->IsType(KMacro::CMacroBase::MT_SKILL) )				// 스킬이면서 행동이 아닐때 
		{
			KMacro::CSkill* pSkill = ( KMacro::CSkill*) m_SelSlot.m_pMacro;
            if( pSkill && pSkill->m_nSkillAction < 64)
			{
				if( KMainCharInfo::LearnSkillLevel(pSkill->m_nSkillAction) == 0)	// 이게 영이면 지운다. 없으므로 
					m_SelSlot.ClearMacro();		
			}
		}
	}

	UpdateSlotData( FALSE);
}

void CQuickSlot::ValidateSkill( int page, int slot)
{
	CControlEx::CSlot vSlot;
	vSlot.SetMacro( m_vTable[ page][ slot].m_dwMacroKey);							// quick-> quickslot( quickslot 로 받아야 m_pMacro가 생긴다. )

	if( vSlot.m_pMacro && vSlot.m_pMacro->IsType(KMacro::CMacroBase::MT_SKILL) )	// 매크로가 존재하고 스킬에 속해야 하는 조건 
	{
		KMacro::CSkill* pSkill = ( KMacro::CSkill*) vSlot.m_pMacro;
		if( pSkill && pSkill->m_nSkillAction < 64)
		{
			if( KMainCharInfo::LearnSkillLevel(pSkill->m_nSkillAction) == 0)		// 이게 영이면 지운다. 없으므로 			
				m_vTable[ page][ slot].Clear();
		}
	}
}

void CQuickSlot::OnMessage( int nType, CControl* pFrom)
{
	if( nType == CM_BUTTON_CLICK)
	{
		int nPage = m_nPage;

		CButton* pButton = ( CButton*) pFrom;
		if( stricmp( pButton->m_szName.c_str(), "left") == 0) {
			nPage--;
		} else if( stricmp( pButton->m_szName.c_str(), "right") == 0) {
			nPage++;
		}

		nPage = max( 0, min( PAGE_COUNT-1, nPage));
		OnChangePage( nPage);
	}

	CControl::OnMessage( nType, pFrom);
}

void CQuickSlot::UpdateSlotData( BOOL bToTable)
{
	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		if( bToTable)
		{
			m_vTable[ m_nPage][ i].m_dwMacroKey = m_vSlot[ i].GetMacro();
			m_vTable[ m_nPage][ i].m_nItemID = m_vSlot[ i].m_nItemID;
		}
		else
		{
			m_vSlot[ i].SetMacro( m_vTable[ m_nPage][ i].m_dwMacroKey );
			m_vSlot[ i].m_nItemID = m_vTable[ m_nPage][ i].m_nItemID;
		}
	}

	InvalidateRect();
}

/*
******************************************************************

함    수    명 : OnChangePage

설          명 : 현재 출력되는 슬롯을 변경한다.!!!
                 변경은 외부의 호출에 의해 변경된다.
******************************************************************
*/
void CQuickSlot::OnChangePage( int nPage)
{
	if( m_nPage == nPage)
		return;

	for( int i = 0; i < SLOT_COUNT; ++i)
	{
//      EXPL:현재 슬롯의 값을 테이블에 저장
//      BECA:저장된 슬롯과 현재 슬롯이 바뀌었을 수 있으므로
		m_vTable[ m_nPage][ i].m_dwMacroKey = m_vSlot[ i].GetMacro();
		m_vTable[ m_nPage][ i].m_nItemID = m_vSlot[ i].m_nItemID;

//      EXPL:이전 슬롯 정보를 현재 슬롯에 저장
		m_vSlot[ i].SetMacro( m_vTable[ nPage][ i].m_dwMacroKey );
		m_vSlot[ i].m_nItemID = m_vTable[ nPage][ i].m_nItemID;
	}

	m_nPage = nPage;

	InvalidateRect();
}

#define PROFILEVERSION		1
#define VALIDPROFILESIZE	( sizeof( m_vTable) + sizeof( DWORD) * 2)

void CQuickSlot::LoadTable()
{
	std::strstream name;
	name << "./data/profile/" << "[" << (int)KMainCharInfo::m_byServerID << "]" << KMainCharInfo::m_szName.c_str() << ".sys" << std::ends;

	BOOL bFlag=TRUE;
	FILE* fp = fopen( name.str(), "rb");
	if( !fp)
		bFlag = FALSE;

	if( bFlag)
	{
		fseek( fp, 0, SEEK_END);
		int size = ftell( fp);

		if( size != VALIDPROFILESIZE)
			bFlag = FALSE;

		if( bFlag)
		{
			rewind( fp);

			char* p = ( char*) _alloca( VALIDPROFILESIZE);

			fread( p, 1, VALIDPROFILESIZE, fp);
			Decode( 4, (BYTE*)p, VALIDPROFILESIZE);

			fclose( fp);

			int version = 0;
			p = ReadPacket( p, "d", &version);

			if( version != PROFILEVERSION)
				bFlag = FALSE;

			if( bFlag)
				ReadPacket( p, "dm", &m_dwSelSlotKey, &m_vTable, sizeof( m_vTable));
		}
	}
    KSocket::WritePacketAutoCrc(C2S_SHORTCUT, "b", 0);
}

void CQuickSlot::SaveTable()
{
	UpdateSlotData( TRUE);

	std::strstream name;
	name << "./data/profile/" << "[" << (int)KMainCharInfo::m_byServerID << "]" << KMainCharInfo::m_szName.c_str() << ".sys" << std::ends;

	FILE* fp = fopen( name.str(), "wb");
	if( !fp)
		return;

	char* p = ( char*) _alloca( VALIDPROFILESIZE);

	char* pEnd;

	pEnd = WritePacket( p, "ddm", PROFILEVERSION, m_dwSelSlotKey, &m_vTable, sizeof( m_vTable));

	ASSERT( ( pEnd - p) == VALIDPROFILESIZE);

	Encode( 4, (BYTE*) p, VALIDPROFILESIZE);

	fwrite( p, 1, VALIDPROFILESIZE, fp);

	fclose( fp);
}

void CQuickSlot::SaveTable_ToServer()
{
	UpdateSlotData( TRUE);

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;


	CControlEx::CSlot Slot;
	Slot.Create( this, 0, 0, CSlot::QUICKSLOT_SEL, 0);
	for( int i=0; i<2; ++i)
	{	
		for( int j=0; j<SLOT_COUNT; ++j)
		{
			Slot.SetMacro( m_vTable[ i][ j].m_dwMacroKey); 
			Slot.m_nItemID = m_vTable[ i][ j].m_nItemID;

			WORD wType, wIndex, wTotal;
			if( Slot.m_pMacro)
			{
				switch( Slot.m_pMacro->GetType() )
				{
					case KMacro::CMacroBase::MT_SKILL:
						{
							KMacro::CSkill* pSkill = ( KMacro::CSkill*)Slot.m_pMacro;
							if( pSkill)
							{
								wIndex = (WORD)pSkill->GetIndex();
								wType = 1;
							}
						}
						break;
					case KMacro::CMacroBase::MT_SYSTEM:
						{		
							wIndex = (WORD)Slot.m_pMacro->GetIndex();
							wType = 2;
						}
						break;
					case KMacro::CMacroBase::MT_ITEM:
						{
							KMacro::CItem* pItem = ( KMacro::CItem*) Slot.m_pMacro;
							if( pItem)
							{							
								wIndex = (WORD)pItem->GetIndex();
								wType = 3;
							}
						}
						break;
				}
				wTotal = wType << 12 | wIndex;	
			}
			else
			{
				wTotal = 0;
			}
			Slot.ClearMacro();

			p = WritePacket( p, "w", wTotal);
		}
	}
	Slot.Destroy();

    KSocket::WritePacketAutoCrc(C2S_SHORTCUT, "bm", 1, &buffer, p - pBegin);
}

char* CQuickSlot::LoadTable_ToServer( char* p)
{
	BYTE byFlag;
	p=ReadPacket( p, "b", &byFlag);

	CControlEx::CSlot Slot;
	Slot.Create( this, 0, 0, CSlot::QUICKSLOT_SEL, 0);
	//DB에 정보가 없다
	if( byFlag == 0)
	{
		Slot.ClearMacro();
		if( KMainCharInfo::m_byJob == PC_KNIGHT || KMainCharInfo::m_byJob == PC_ARCHER)
		{
			Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, 1);	// 참수
			m_vTable[ 0][ 0].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 0].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 8);	// 줍기
			m_vTable[ 0][ 1].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 1].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, 0);	// 전력질주
			m_vTable[ 0][ 2].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 2].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 7);	// 거래
			m_vTable[ 0][ 3].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 3].m_nItemID = Slot.m_nItemID;

			if( KGameSystemChk::ChkSystemKey( KGameSystemChk::STALL))
			{
				Slot.ClearMacro();
				Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 11);	// 좌판
				m_vTable[ 0][ 4].m_dwMacroKey = Slot.GetMacro();
				m_vTable[ 0][ 4].m_nItemID = Slot.m_nItemID;
			}
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 10);	// 일행
			m_vTable[ 0][ 5].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 5].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, 11);	// 휴식
			m_vTable[ 0][ 6].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 6].m_nItemID = Slot.m_nItemID;

		}
		else if( KMainCharInfo::m_byJob == PC_MAGE)
		{
			KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
			if( pJobSys)
			{
				DWORD dwIndex = pJobSys->GetSkillIndex( 4);
				Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, dwIndex);	// 낙뢰술
				m_vTable[ 0][ 0].m_dwMacroKey = Slot.GetMacro();
				m_vTable[ 0][ 0].m_nItemID = Slot.m_nItemID;
			}
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, 1);	// 참수
			m_vTable[ 0][ 1].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 1].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 8);	// 줍기
			m_vTable[ 0][ 2].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 2].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, 0);	// 전력질주
			m_vTable[ 0][ 3].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 3].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 7);	// 거래
			m_vTable[ 0][ 4].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 4].m_nItemID = Slot.m_nItemID;

			if( KGameSystemChk::ChkSystemKey( KGameSystemChk::STALL))
			{
				Slot.ClearMacro();
				Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 11);	// 좌판
				m_vTable[ 0][ 5].m_dwMacroKey = Slot.GetMacro();
				m_vTable[ 0][ 5].m_nItemID = Slot.m_nItemID;
			}
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, 10);	// 일행
			m_vTable[ 0][ 6].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 6].m_nItemID = Slot.m_nItemID;
			Slot.ClearMacro();
			Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, 11);	// 휴식
			m_vTable[ 0][ 7].m_dwMacroKey = Slot.GetMacro();
			m_vTable[ 0][ 7].m_nItemID = Slot.m_nItemID;

		}
		Slot.Destroy();
		UpdateSlotData( FALSE);

		return p;
	}


	for( int i=0; i<2; ++i)
	{	
		for( int j=0; j<SLOT_COUNT; ++j)
		{		
			WORD wType, wIndex, wTotal;
			p=ReadPacket( p, "w", &wTotal);

			if( wTotal == 0)
			{
				Slot.ClearMacro();
			}
			else
			{
				wType = wTotal >> 12;
				wIndex = wTotal << 4;
				wIndex = wIndex >> 4;
			
				switch( wType)
				{
					case 1:		//Skill
						{
							
                            if( wIndex >= 100)							// 둔갑술 스킬
                                Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, wIndex);
                            else if( wIndex >= 64 && wIndex < 100)		// 둔갑후 사용 스킬

							{
								DWORD dwIndex=0;
								switch( wIndex)
								{
									case 64:
									case 65:
									case 66:
										dwIndex = ( 106 << 16) | wIndex;
										break;
									case 67:
									case 68:
									case 69:
										dwIndex = ( 100 << 16) | wIndex;
										break;
									case 70:
									case 71:
									case 72:
										dwIndex = ( 104 << 16) | wIndex;
										break;
								}
								Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, dwIndex);
							}


                            else		// 일반 스킬
							{
								KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
								if( pJobSys)
								{	
									DWORD dwIndex = pJobSys->GetSkillIndex( wIndex);
									Slot.SetMacro( KMacro::CMacroBase::MT_SKILL, dwIndex);
								}
							}							
						} break;
					case 2:		//System
						{		
							Slot.SetMacro( KMacro::CMacroBase::MT_SYSTEM, wIndex);
						} break;
					case 3:		//Item
						{
							Slot.SetMacro( KMacro::CMacroBase::MT_ITEM, wIndex);
							for( unsigned int i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
							{									
								CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
								KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
								if( pItemDB && pItemDB->GetIndex() == wIndex)
								{
									Slot.m_nItemID = r.nIID;
									break;
								}
							}
						} break;
				}			
			}
			m_vTable[ i][ j].m_dwMacroKey = Slot.GetMacro();			
			m_vTable[ i][ j].m_nItemID = Slot.m_nItemID;

			Slot.ClearMacro();
		}
	}
	Slot.Destroy();

	UpdateSlotData( FALSE);

	Validate();

	return p;
}

/*
******************************************************************

함    수    명 : Run

설          명 : 입력된 인덱스의 슬롯을 실행한다(0~9)

******************************************************************
*/
void CQuickSlot::Run( int index)
{
	if( index >= 0 && index < SLOT_COUNT) {
		m_vSlot[ index].Run();
	}
}

CQuickSlot::CQuickSlot() : m_hFont( 0), m_nPage( 0), m_dwSelSlotKey( 0)
{
	LoadTable();


	int nInfoWidth = LAYOUT_ICON_SIZE + LAYOUT_BORDER * 2;
	int nInfoHeight = LAYOUT_ICON_SIZE * ( SLOT_COUNT+1) + LAYOUT_BORDER * ( SLOT_COUNT + 3) + KControlDecorator::GetSize( KControlDecorator::RES_ARROW_LEFT).cy + 3;

	m_sizeWindow.cx = KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_TOP).cx;
	m_sizeWindow.cy = nInfoHeight +
		KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_TOP).cy +
		KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_BOTTOM).cy;

	ASSERT( ( m_sizeWindow.cx - nInfoWidth) >= 0);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, ( m_sizeWindow.cx - nInfoWidth) / 2, 
		KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_TOP).cy);

}

CQuickSlot::~CQuickSlot()
{
	m_dwSelSlotKey = 0;
	if( m_SelSlot.m_pMacro)
		m_dwSelSlotKey = m_SelSlot.m_pMacro->m_dwKey;

	Reset();
	SaveTable();

}

void CQuickSlot::Reset()
{
	DeleteObject( m_hFont);
	m_hFont = 0;

	DeleteObject( m_hFontSmall);
	m_hFontSmall = 0;
}

void CQuickSlot::Create()
{
	SetPosition( "quickslot", KWindowCollector::GetViewWidth() - m_sizeWindow.cx, 50);

	if( !CMovableControl::Create())
		return;

	int nX = m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left;
	int nY = m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top;

	m_SelSlot.Create( this, nX, nY, CSlot::QUICKSLOT_SEL, 0);
	nY += ( LAYOUT_BORDER * 2 + LAYOUT_ICON_SIZE);

	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		m_vSlot[ i].Create( this, nX, nY, CSlot::QUICKSLOT, i);
		nY += ( LAYOUT_BORDER + LAYOUT_ICON_SIZE);
	}

	// CreateButton

	m_ctrlLeftButton.Create( this, m_ptWindow.x + m_rcInfo.left, nY, "left", KControlDecorator::RES_ARROW_LEFT);
	m_ctrlRightButton.Create( this, m_ptWindow.x + m_rcInfo.right - KControlDecorator::GetSize( KControlDecorator::RES_ARROW_RIGHT).cx,
		nY, "right", KControlDecorator::RES_ARROW_RIGHT);

	m_hFont = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), LAYOUT_FONTHEIGHT);
	m_hFontSmall = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), SMALL_FONT_HEIGHT);

	UpdateSlotData( FALSE);
	m_SelSlot.SetMacro( m_dwSelSlotKey);

	OnSize( KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight() - ANGERHEIGHT);


	InvalidateRect();

}

void CQuickSlot::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
		return;

	// 아래 위 데커 이미지를 그린다.
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_QUICKSLOT_TOP, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y + m_sizeWindow.cy - KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_BOTTOM).cy,
		KControlDecorator::RES_QUICKSLOT_BOTTOM, prcClip, 0);

    // 아래 하위 드로윙
	CControl::OnPaint( hdc, prcClip);

	RECT rcIcon = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + LAYOUT_ICON_SIZE + 3, m_ptWindow.y + LAYOUT_ICON_SIZE + 3};

	OffsetRect( &rcIcon, m_rcInfo.left, m_rcInfo.top);

	int bk = SetBkMode( hdc, TRANSPARENT);
	COLORREF color = SetTextColor( hdc, TEXTCOLOR_GENERAL);
	HFONT hFont = SelectFont( hdc, m_hFont);

	OffsetRect( &rcIcon, LAYOUT_BORDER - 1, LAYOUT_BORDER - 1 + LAYOUT_BORDER * 2 + LAYOUT_ICON_SIZE);

	static char buf[ MAX_PATH];

	HPEN hPen = SelectPen( hdc, KControlDecorator::m_hEdge1);

    // 모든 슬롯에 카운트를 그린다.
	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		sprintf( buf, "%d", i+1);
		Control::TextOut( hdc, rcIcon.left + LAYOUT_BORDER, rcIcon.top + LAYOUT_BORDER, buf, strlen( buf));
		OffsetRect( &rcIcon, 0, LAYOUT_ICON_SIZE + LAYOUT_BORDER);		
	}

	int offset = m_ctrlRightButton.m_ptWindow.x - m_ctrlLeftButton.m_ptWindow.x - m_ctrlLeftButton.m_sizeWindow.cx;
	offset -= ( m_nPage == 9) ? SMALL_FONT_HEIGHT : SMALL_FONT_HEIGHT / 2;
	offset /= 2;

    // 페이지 넘버를 그린다?
	sprintf( buf, "%d", m_nPage + 1);
	SelectFont( hdc, m_hFontSmall);
	Control::TextOut(
		hdc,
		m_ctrlLeftButton.m_ptWindow.x + m_ctrlLeftButton.m_sizeWindow.cx + offset,
		m_ctrlLeftButton.m_ptWindow.y,
		buf,
		strlen( buf));

	SelectPen( hdc, hPen);

	SelectFont( hdc, hFont);
	SetTextColor( hdc, color);
	SetBkMode( hdc, bk);

}

void CQuickSlot::OnPaint()
{
	if( KCommand::m_bShowWorldMap)
		return;


	CMovableControl::OnPaint();
}

// #ifdef DEF_UI_RENEWALL_081016
// void CQuickSlot::OnResolution(POINT& rhPt)
// {
//     // 기준 위치에서 이동 시킨다.
//     POINT pos;
//     pos.x = rhPt.x + 36;
//     pos.y = rhPt.y + 39;
//     OnMove(pos);
// }
// #endif

void CQuickSlot::OnLButtonDown(POINT pt, WPARAM wParam)
{
	if( pt.y < ( m_ptWindow.y + m_rcInfo.top)) {
		m_ptFrom = pt;
		SetCapture();
	} else {
		m_ptFrom.x = -1;
	}
}

//#ifndef DEF_UI_CONTENTS_KUMADORI_090227
//------------------------------------------------------------------------------------------------------
// CMainBar
//------------------------------------------------------------------------------------------------------

CMainBar::CMainBar()
{
	int nInfoWidth = LAYOUT_ICON_SIZE * SLOT_COUNT + LAYOUT_BORDER * ( SLOT_COUNT + 1);
	int nInfoHeight = LAYOUT_ICON_SIZE + LAYOUT_BORDER * 2;

	m_sizeWindow.cx = nInfoWidth + 
		KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_LEFT).cx +
		KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_RIGHT).cx ;

	m_sizeWindow.cy = KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_LEFT).cy;

	ASSERT( ( m_sizeWindow.cy - nInfoHeight) >= 0);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, 
		KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_LEFT).cx,
		( m_sizeWindow.cy - nInfoHeight) / 2);
}

void CMainBar::Create()
{
	SetPosition( "mainbar", KWindowCollector::GetViewWidth() - m_sizeWindow.cx, 0);

	if( !CMovableControl::Create())
		return;

	int i;


    // 슬롯을 생성한다.
	for( i = 0; i < SLOT_COUNT; ++i)
	{
		m_vSlot[ i].Create( this, 
			m_rcInfo.left + m_ptWindow.x + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * i,
			m_rcInfo.top + m_ptWindow.y + LAYOUT_BORDER, CSlot::MAINBAR, i);
	}

    // 슬롯에 해당 타입의 매크로를 등록 시킨다.
	m_vSlot[ 0].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 0);
	m_vSlot[ 1].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 1);
	m_vSlot[ 2].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 2);
	m_vSlot[ 3].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 3);
	m_vSlot[ 4].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 9);
	m_vSlot[ 5].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 4);
	m_vSlot[ 6].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 5);

    // 화면 갱신
	InvalidateRect();
}

void CMainBar::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
		return;

    // 좌우 데커 이미지를 그린다.
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_MAINBAR_LEFT, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + m_rcInfo.right, m_ptWindow.y, KControlDecorator::RES_MAINBAR_RIGHT, prcClip, 0);

	CControl::OnPaint( hdc, prcClip);
}


void CMainBar::OnPaint()
{
	if( KCommand::m_bShowWorldMap)
		return;

	CMovableControl::OnPaint();
}

void CMainBar::OnLButtonDown(POINT pt, WPARAM wParam)
{
	if( ( pt.x < ( m_ptWindow.x + m_rcInfo.left)) ||
		( pt.x > ( m_ptWindow.x + m_rcInfo.right)) )
	{
		m_ptFrom = pt;
		SetCapture();
	}
	else
	{
		m_ptFrom.x = -1;
	}
}

void CMainBar::OnMouseMove(POINT pt, WPARAM wParam)
{
	CMovableControl::OnMouseMove( pt, wParam);

	// 위치를 바꾸면 지도 서브메뉴도 같이 움직이자.
	short nFlags = LOWORD(wParam);    
	if( nFlags & MK_LBUTTON)
	{
		KGameSys::MoveMapSubMenu();
	}
}

POINT CMainBar::GetMenuPos( int nIndex)
{
	return m_vSlot[ nIndex].m_ptWindow;
}

//------------------------------------------------------------------------------------------------------
// CSinsuMenu 신수 선택 창
//------------------------------------------------------------------------------------------------------


// CMapSubMenu
CMapSubMenu::CMapSubMenu()
{
	int nInfoWidth = LAYOUT_ICON_SIZE  + LAYOUT_BORDER;
	int nInfoHeight = LAYOUT_ICON_SIZE * MAPSLOT_COUNT + LAYOUT_BORDER * ( MAPSLOT_COUNT + 1);

	m_sizeWindow.cx = nInfoWidth;
	m_sizeWindow.cy = nInfoHeight;

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	m_bShowMapSubMenu = FALSE;
}

void CMapSubMenu::Create()
{
	// MainBar에 있는 지도 슬롯의 좌표를 가져온다.
	POINT pos = KGameSys::GetMenuBarSlotPos( 5);
	m_ptWindow = pos;
	m_ptWindow.x -= 1;
	m_ptWindow.y += LAYOUT_ICON_SIZE;

	// 만약 슬롯이 최하단에 있으면 메뉴를 위쪽으로
	// 아니면 아래쪽으로 그린다.
	if( m_ptWindow.y + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * 3 > KWindowCollector::GetViewHeight()-ANGERHEIGHT)	
		m_ptWindow.y -= (LAYOUT_ICON_SIZE + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * 3);

	m_dwBackgroundColor = 0;
	if( !CMovableControl::Create())
		return;
	
	m_bDisabled = TRUE;	
	for( int i = 0; i < MAPSLOT_COUNT; ++i)
	{
		m_vMapSlot[ i].Create( this, m_rcInfo.left + pos.x, m_rcInfo.top + pos.y, CSlot::MAINBAR, i);

		m_LastPos[i].x = m_rcInfo.left + m_ptWindow.x + 1;
		m_LastPos[i].y = m_rcInfo.top + m_ptWindow.y + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * i;

		m_vMapSlot[ i].m_bDisabled = TRUE;
	}

	m_vMapSlot[ 0].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 15);
	m_vMapSlot[ 1].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 16);
	m_vMapSlot[ 2].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 14);

	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
		m_vMapSlot[ 3].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 19);

	m_bMoveEnd = FALSE;

	InvalidateRect();
}

void CMapSubMenu::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap || !m_bShowMapSubMenu)
		return;

	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
		m_vMapSlot[ 3].m_bDisabled = TRUE;

	CControl::OnPaint( hdc, prcClip);
}

void CMapSubMenu::OnPaint()
{
	if( KCommand::m_bShowWorldMap || !m_bShowMapSubMenu)
		return;
	
	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
		m_vMapSlot[ 3].m_bHide = TRUE;

	if( !m_bMoveEnd)
	{		
		int i;
		for( i = 0; i < MAPSLOT_COUNT; ++i)
		{
			if( i == 3 && !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
				m_vMapSlot[ i].m_ptWindow.y = m_LastPos[i].y;
			else
			{
				if( m_vMapSlot[ i].m_ptWindow.y < m_LastPos[i].y)
				{
					m_vMapSlot[ i].m_ptWindow.y += 10;
					if( m_LastPos[i].y -m_vMapSlot[ i].m_ptWindow.y < 10)
						m_vMapSlot[ i].m_ptWindow.y = m_LastPos[i].y;
				}
				else if( m_vMapSlot[ i].m_ptWindow.y > m_LastPos[i].y)
				{
					m_vMapSlot[ i].m_ptWindow.y -= 10;
					if( m_vMapSlot[ i].m_ptWindow.y -m_LastPos[i].y < 10)
						m_vMapSlot[ i].m_ptWindow.y = m_LastPos[i].y;
				}
			}
		}

		for( i = 0; i < MAPSLOT_COUNT; ++i)
		{
			if( m_vMapSlot[ i].m_ptWindow.y != m_LastPos[i].y)
			{
				m_bMoveEnd = FALSE;
				break;
			}
			else
				m_bMoveEnd = TRUE;
		}

		InvalidateRect();
	}	

	CMovableControl::OnPaint();
}

void CMapSubMenu::OnLButtonDown(POINT pt, WPARAM wParam)
{
	if( ( pt.x < ( m_ptWindow.x + m_rcInfo.left)) ||
		( pt.x > ( m_ptWindow.x + m_rcInfo.right)) )
	{
		m_ptFrom = pt;
	}
	else
	{
		m_ptFrom.x = -1;
	}
}

void CMapSubMenu::MoveSubMenu()
{
	// Mainbar가 움직이면 지도메뉴도 같이 움직이자.
	POINT pos = KGameSys::GetMenuBarSlotPos( 5);
	if( !m_bShowMapSubMenu)
	{		
		for( int i = 0; i < MAPSLOT_COUNT; ++i)		
			m_vMapSlot[ i].m_ptWindow.y = m_rcInfo.top +pos.y;
	}

	pos.x -= 1;
	pos.y += LAYOUT_ICON_SIZE;
	m_ptFrom = m_ptWindow;

	// 만약 슬롯이 최하단에 있으면 메뉴를 위쪽으로
	// 아니면 아래쪽으로 그린다.
	if( pos.y + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * MAPSLOT_COUNT > KWindowCollector::GetViewHeight()-ANGERHEIGHT)	
	{
		pos.y -= (LAYOUT_ICON_SIZE + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * MAPSLOT_COUNT);
		if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
			pos.y += LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE);
	}

	for( int i = 0; i < MAPSLOT_COUNT; ++i)
	{
		if( i == 3 && !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
		{
			POINT pos2 = KGameSys::GetMenuBarSlotPos( 5);	
			m_vMapSlot[ i].m_ptWindow.y = m_LastPos[i].y = pos2.y;
		}
		else
			m_LastPos[i].y = m_rcInfo.top + pos.y + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * i;
	}

	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
		m_vMapSlot[ 3].m_bDisabled = TRUE;

	CMovableControl::OnMouseMove( pos, MK_LBUTTON);
}

void CMapSubMenu::ShowMapSubMenu( int nShow)
{
	int i;
	// 메뉴를 활성/비활성
	MoveSubMenu();
	POINT pos = KGameSys::GetMenuBarSlotPos( 5);
	if( nShow != -1)
	{
		m_bShowMapSubMenu = nShow;
		m_bDisabled = !nShow;
		for( i = 0; i < MAPSLOT_COUNT; ++i)
			m_vMapSlot[ i].m_bDisabled = !nShow;

	 	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
 			m_vMapSlot[ 3].m_bDisabled = TRUE;

		m_bMoveEnd = !nShow;
		if( !m_bShowMapSubMenu)
		{		
			for( int i = 0; i < MAPSLOT_COUNT; ++i)		
				m_vMapSlot[ i].m_ptWindow.y = m_rcInfo.top +pos.y;
		}

		InvalidateRect();
		return;
	}

	m_bShowMapSubMenu = !m_bShowMapSubMenu;
	m_bMoveEnd = !m_bShowMapSubMenu;

	m_bDisabled = !m_bShowMapSubMenu;
	
	for( i = 0; i < MAPSLOT_COUNT; ++i)
		m_vMapSlot[ i].m_bDisabled = !m_bShowMapSubMenu;

	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::SAVEPOSTION))
		m_vMapSlot[ 3].m_bDisabled = TRUE;

	if( !m_bShowMapSubMenu)
	{		
		for( int i = 0; i < MAPSLOT_COUNT; ++i)		
			m_vMapSlot[ i].m_ptWindow.y = m_rcInfo.top +pos.y;
	}

	InvalidateRect();
}











//
// CCharBuff
//
CCharBuff::CCharBuff()
{
	int nInfoWidth = 100;
	int nInfoHeight = 240;

	m_sizeWindow.cx = nInfoWidth;
	m_sizeWindow.cy = nInfoHeight;

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;
}

void CCharBuff::Create()
{
	m_ptWindow.x = 0;
	m_ptWindow.y = 90;

	m_dwBackgroundColor = 0;

    // 내부적으로 드로윙 리스트에 붙여준다.!
	if( !CMovableControl::Create())
		return;
	
	int nX =0, nY=0;
	for( int i=0; i<SLOTX*SLOTY; i++)
	{
		m_vSlot[i].Create( this, nX*25 + m_ptWindow.x +BORDER, nY*25 + m_ptWindow.y +BORDER, CSlot::SKILL_BUFF, i);	

		nY++;
		if( i == 6)	{ nX++;	nY = 0;	}
		else if( i == 13) {	nX++; nY = 0; }
	}

	m_bDisabled = TRUE;

	InvalidateRect();
}

void CCharBuff::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
		return;

	CControl::OnPaint( hdc, prcClip);
}

void CCharBuff::OnPaint()
{
	if( KCommand::m_bShowWorldMap)
		return;

	CMovableControl::OnPaint();
}

/**
 *  버프 삽입 함수
 * \param nID           쓴사람 ID
 * \param nTargetID     타켓ID
 * \param n64Index      버프 상수
 * \param bySkillLevel  버프 레벨
 * \param n64State      캐릭터64상태값
 * \param byType        버프의 종류
 * \param extension_    여러가지 로 사용 할 확장 변수, 
                        type이 CBSSTATE_ON 때는 시간으로 사용하고 있다.
 */
void CCharBuff::Insert_Buff( int nID, int nTargetID, __int64 n64Index, BYTE bySkillLevel, __int64 n64State, BYTE byType, __int64 extension_)
{
	switch( byType)
	{
		case EVENT4_ON:
			{							
				SetBuff( 36, -2);							// 추석 맞이 이벤트
				InvalidateRect();
			} return;
		case EVENT4_OFF:
			{
				ClearSlot_SkillBuff( 36);
				InvalidateRect();
			} return;
        // 처음 생성시에 버프를 이곳에서 처리한다.
        // 처음 생성시 캐릭터를 만들기 전에 버프상태가 오므로 미리 m_BStateInfo 벡터에 버프를 저장해 놓았다가
        // 캐릭터 생성 후 (CREATEPLAYER) 이곳을 통해 해당 버프를 처리 한다.
		case CREATEPLAYER:
			{
				if( KMainCharInfo::m_dwGState & CGS_ONPK)
					SetBuff( 19, -2);						// pk

				for( KBStateSystem::t_BStateInfo::iterator it = KBStateSystem::m_BStateInfo.begin(); it != KBStateSystem::m_BStateInfo.end(); ++it)
				{
					int nBuffIndex = KBStateSystem::GetBuffIndex( (*it).m_n64BState, KBStateSystem::SCREEN);
                    __int64 n64BuffTime = KBStateSystem::GetTime_BState( (*it).m_n64BState);
					if( nBuffIndex != 0)
					{
						if(nBuffIndex == 141)
						{
							SetBuff(141, -2);
							InvalidateRect();
							return;
						}
						SetBuffEX( nBuffIndex, n64BuffTime, (*it).m_byType);
					}
				}

				InvalidateRect();
			} return;
		case ETC:
			{
				if( KMainCharInfo::m_bCastle )                       SetBuff(  25, -2 ); // 점령전
				if( KGameSys::m_dwEvent & ( 1 << EVENT_DOUBLEEXP ) ) SetBuff(  46, -2 ); // 더블 경험치 이벤트 2배
				if( KGameSys::m_byPCBang == 1 )                      SetBuff(  45, -2 ); // PC방 확인
				InvalidateRect();
			} return;
		case ETCOFF:
			{
				if( !KMainCharInfo::m_bCastle )                           ClearSlot_SkillBuff(  25 );
				if( !( KGameSys::m_dwEvent & ( 1 << EVENT_DOUBLEEXP ) ) ) ClearSlot_SkillBuff(  46 ); // 더블 경험치 이벤트 2배
				//if( n64State & CBS_GUILD_DEF_UP )                        ClearSlot_SkillBuff( 141 );
				InvalidateRect();
			} return;	
		case FORCE_TO_BUFF_ON:
			{
				SetBuff((BYTE)nID, nTargetID);
			} return;
		case FORCE_TO_BUFF_OFF:
			{
				ClearSlot_SkillBuff(nID);
			} return;
		case GSTATE: // DIOB CGS 버프
			{
				// on
				if( !(KMainCharInfo::m_dwGState & CGS_ONPK) && (n64State & CGS_ONPK))
				{			
					SetBuff( 19, -2);						// pk
					KGameSys::AddInfoMessage( KMsg::Get(527), KGameSys::TEXTCOLOR_BLUE);			
				}
				if( !(KMainCharInfo::m_dwGState & CGS_ONPVP) && (n64State & CGS_ONPVP))
					SetBuff( 20, -2);						// pvp
			//	if( !(KMainCharInfo::m_dwGState & CGS_LUCKBLOW) && (n64State & CGS_LUCKBLOW))
			//		SetBuff( 74, -2);						// 행운의 일격
				/*
#ifndef DEF_S34_DIOB_080424
				if( !( KMainCharInfo::m_dwGState & CGS_STEALTH ) && ( n64State & CGS_STEALTH ) )
				{			
					SetBuff( 196, -2 );
				}
#endif
				*/
				// off
				if( (KMainCharInfo::m_dwGState & CGS_ONPK) && !(n64State & CGS_ONPK))
				{
					ClearSlot_SkillBuff( 19);		
					KGameSys::AddInfoMessage( KMsg::Get(529), KGameSys::TEXTCOLOR_BLUE);
				}
				if( (KMainCharInfo::m_dwGState & CGS_ONPVP) && !(n64State & CGS_ONPVP))
					ClearSlot_SkillBuff( 20);
			//	if( (KMainCharInfo::m_dwGState & CGS_LUCKBLOW) && !(n64State & CGS_LUCKBLOW))
			//		ClearSlot_SkillBuff( 74);
				/*
#ifndef DEF_S34_DIOB_080424
				if( ( KMainCharInfo::m_dwGState & CGS_STEALTH ) && !( n64State & CGS_STEALTH ) )
				{			
					ClearSlot_SkillBuff( 196 );
				}
#endif
				*/


				InvalidateRect();
			} return;
		case MSTATE:
			{				
				InvalidateRect();
			} return;
		case CBSSTATE_ON:
			{
                int nBuffIndex = 0;
                __int64 n64BuffTime = 0;
                BYTE byType = 0;
                int nMsg = 0;
                
                nBuffIndex = KBStateSystem::GetBuffIndex(n64Index, KBStateSystem::SCREEN, extension_);
                byType = KBStateSystem::GetType_BState(n64Index);

                    n64BuffTime = KBStateSystem::GetTime_BState(n64Index);

                nMsg = KBStateSystem::GetBuffMsg(nBuffIndex);

                if(nBuffIndex == 141)
                {
					SetBuff(141, -2);
					InvalidateRect();	
					return;
				}

                // 스크린용
				if (nBuffIndex != 0)
                    SetBuffEX(nBuffIndex, n64BuffTime, byType, nMsg); //diob= 스크린 버프 아이콘 생성

				InvalidateRect();
			} return;
		case CBSSTATE_OFF:
			{
                int nMsgt = 0;
                int nBuffIndex = 0;

                nBuffIndex = KBStateSystem::GetBuffIndex(n64Index, KBStateSystem::SCREEN, extension_);
                nMsgt = KBStateSystem::GetBuffMsg(nBuffIndex);

				if( nBuffIndex != 0 && nMsgt == 0)
					ClearSlot_SkillBuff( nBuffIndex, 0); // diob= 스크린 버프 아이콘 삭제
                else
                    ClearSlot_SkillBuff( nBuffIndex, nMsgt); // 스크린 버프 아이콘 삭제 및 메시지 출력

				InvalidateRect();
			} return;
		case CHK_MAIL:
			{
				if( KMailSystem::ChkNoReadMail())
					SetBuff( 73, -2);						// 읽지 않은 편지
				else
					ClearSlot_SkillBuff( 73);
				InvalidateRect();
			} return;
		case MSTATE_EX:
			{
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_STREN_STR) && (n64State & CMSEX_STREN_STR))		
					SetBuff( 79, 1200000, 991);						// 근력 강화술
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_STREN_HTH) && (n64State & CMSEX_STREN_HTH))		
					SetBuff( 80, 1200000, 992);						// 체력강화술
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_STREN_DEX) && (n64State & CMSEX_STREN_DEX))		
					SetBuff( 81, 1200000, 993);						// 신속강화술
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_STREN_INT) && (n64State & CMSEX_STREN_INT))		
					SetBuff( 82, 1200000, 994);						// 지능강화술
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_STREN_FATAL) && (n64State & CMSEX_STREN_FATAL))		
					SetBuff( 83, 900000, 995);						// 치명적일격향상 
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_BERSERK) && (n64State & CMSEX_BERSERK))		
					SetBuff( 84, 60000, 996);					// 광포
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_CTDEFLIGHTNING) && (n64State & CMSEX_CTDEFLIGHTNING))		
					SetBuff( 85, -2, 997);						// 뇌격 방어의 외침
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_CTDEFICE) && (n64State & CMSEX_CTDEFICE))		
					SetBuff( 86, -2, 998);						// 빙격 방어의 외침
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_CTDEFFIRE) && (n64State & CMSEX_CTDEFFIRE))		
					SetBuff( 87, -2, 999);						// 화염 방어의 외침
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_CTACCURACY) && (n64State & CMSEX_CTACCURACY))		
					SetBuff( 88, -2, 1000);						// 명중 향상의 외침
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_CTBATTLE) && (n64State & CMSEX_CTBATTLE))		
					SetBuff( 89, -2, 1001);						// 물리공격 향상의 외침
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_SHIELDRESILIENCE) && (n64State & CMSEX_SHIELDRESILIENCE))		
					SetBuff( 90, -2, 1002);						// 탄력의 방패
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_LIGHTNING) && (n64State & CMSEX_RESIST_LIGHTNING))		
					SetBuff( 91, -2, 1003);						// 전격 주술 저항
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_ICE) && (n64State & CMSEX_RESIST_ICE))		
					SetBuff( 92, -2, 1004);						// 빙격 주술 저항
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_FIRE) && (n64State & CMSEX_RESIST_FIRE))		
					SetBuff( 93, -2, 1005);						// 화염 주술 저항
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_CURSE) && (n64State & CMSEX_RESIST_CURSE))		
					SetBuff( 94, -2, 1006);						// 저주 주술 저항
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_PALSY) && (n64State & CMSEX_RESIST_PALSY))		
					SetBuff( 95, -2, 1007);						// 무속성 주술 저항
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_EMERGENCYESCAPE) && (n64State & CMSEX_EMERGENCYESCAPE))		
					SetBuff( 96, -2, 1008);						// 긴급탈출
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_CLOUDSIGHT) && (n64State & CMSEX_CLOUDSIGHT))		
					SetBuff( 97, -2, 1009);						// 사정거리 감소
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_MESH_CHANCE) && (n64State & CMSEX_MESH_CHANCE))		
					SetBuff( 98, -2, 1010);						// 치명적 타격의 저주
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_MESH_STR) && (n64State & CMSEX_MESH_STR))		
					SetBuff( 99, -2, 1011);						// 힘의 저주
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_MESH_HTH) && (n64State & CMSEX_MESH_HTH))		
					SetBuff( 100, -2, 1012);					// 건강의 저주
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_MESH_DEX) && (n64State & CMSEX_MESH_DEX))		
					SetBuff( 101, -2, 1013);					// 민첩의 저주
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_MESH_INT) && (n64State & CMSEX_MESH_INT))		
					SetBuff( 102, -2, 1014);					// 지능의 저주
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_MESH_WIS) && (n64State & CMSEX_MESH_WIS))		
					SetBuff( 103, -2, 1015);					// 지혜의 저주
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_MESH_DEFENSE) && (n64State & CMSEX_MESH_DEFENSE))		
					SetBuff( 104, -2, 1016);					// 방어의 저주
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_VANISHCONFI) && (n64State & CMSEX_VANISHCONFI))		
					SetBuff( 105, -2, 1017);					// 자신감 상실
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_PET_HP) && (n64State & CMSEX_PET_HP))
					SetBuff( 110, 600000, 1100);					//
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_PET_MP) && (n64State & CMSEX_PET_MP))
					SetBuff( 111, 600000, 1101);					//
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_PET_ATTACK) && (n64State & CMSEX_PET_ATTACK))		
					SetBuff( 112, 600000, 1102);					//
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_PET_DEPENSE) && (n64State & CMSEX_PET_DEPENSE))
					SetBuff( 113, 600000, 1103);					//
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_HYDROCHLORICACID) && (n64State & CMSEX_HYDROCHLORICACID))
					SetBuff( 117, 20000, 1191);					//

				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_ACCURACY_RATE) && (n64State & CMSEX_ACCURACY_RATE))
					SetBuff( 144, 1800000, 1384);			
				if( !(KMainCharInfo::m_n64MState_EX & CMSEX_CRITICAL_HIT) && (n64State & CMSEX_CRITICAL_HIT))
					SetBuff( 145, 1800000, 1385);


				if( (KMainCharInfo::m_n64MState_EX & CMSEX_STREN_STR) && !(n64State & CMSEX_STREN_STR))
					ClearSlot_SkillBuff( 79, 991);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_STREN_HTH) && !(n64State & CMSEX_STREN_HTH))
					ClearSlot_SkillBuff( 80, 992);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_STREN_DEX) && !(n64State & CMSEX_STREN_DEX))
					ClearSlot_SkillBuff( 81, 993);	
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_STREN_INT) && !(n64State & CMSEX_STREN_INT))
					ClearSlot_SkillBuff( 82, 994);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_STREN_FATAL) && !(n64State & CMSEX_STREN_FATAL))
					ClearSlot_SkillBuff( 83, 995);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_BERSERK) && !(n64State & CMSEX_BERSERK))
					ClearSlot_SkillBuff( 84, 996);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_CTDEFLIGHTNING) && !(n64State & CMSEX_CTDEFLIGHTNING))
					ClearSlot_SkillBuff( 85, 997);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_CTDEFICE) && !(n64State & CMSEX_CTDEFICE))
					ClearSlot_SkillBuff( 86, 998);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_CTDEFFIRE) && !(n64State & CMSEX_CTDEFFIRE))
					ClearSlot_SkillBuff( 87, 999);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_CTACCURACY) && !(n64State & CMSEX_CTACCURACY))
					ClearSlot_SkillBuff( 88, 1000);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_CTBATTLE) && !(n64State & CMSEX_CTBATTLE))
					ClearSlot_SkillBuff( 89, 1001);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_SHIELDRESILIENCE) && !(n64State & CMSEX_SHIELDRESILIENCE))
					ClearSlot_SkillBuff( 90, 1002);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_LIGHTNING) && !(n64State & CMSEX_RESIST_LIGHTNING))
					ClearSlot_SkillBuff( 91, 1003);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_ICE) && !(n64State & CMSEX_RESIST_ICE))
					ClearSlot_SkillBuff( 92, 1004);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_FIRE) && !(n64State & CMSEX_RESIST_FIRE))
					ClearSlot_SkillBuff( 93, 1005);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_CURSE) && !(n64State & CMSEX_RESIST_CURSE))
					ClearSlot_SkillBuff( 94, 1006);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_RESIST_PALSY) && !(n64State & CMSEX_RESIST_PALSY))
					ClearSlot_SkillBuff( 95, 1007);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_EMERGENCYESCAPE) && !(n64State & CMSEX_EMERGENCYESCAPE))
					ClearSlot_SkillBuff( 96, 1008);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_CLOUDSIGHT) && !(n64State & CMSEX_CLOUDSIGHT))
					ClearSlot_SkillBuff( 97, 1009);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_MESH_CHANCE) && !(n64State & CMSEX_MESH_CHANCE))
					ClearSlot_SkillBuff( 98, 1010);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_MESH_STR) && !(n64State & CMSEX_MESH_STR))
					ClearSlot_SkillBuff( 99, 1011);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_MESH_HTH) && !(n64State & CMSEX_MESH_HTH))
					ClearSlot_SkillBuff( 100, 1012);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_MESH_DEX) && !(n64State & CMSEX_MESH_DEX))
					ClearSlot_SkillBuff( 101, 1013);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_MESH_INT) && !(n64State & CMSEX_MESH_INT))
					ClearSlot_SkillBuff( 102, 1014);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_MESH_WIS) && !(n64State & CMSEX_MESH_WIS))
					ClearSlot_SkillBuff( 103, 1015);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_MESH_DEFENSE) && !(n64State & CMSEX_MESH_DEFENSE))
					ClearSlot_SkillBuff( 104, 1016);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_VANISHCONFI) && !(n64State & CMSEX_VANISHCONFI))
					ClearSlot_SkillBuff( 105, 1017);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_PET_HP) && !(n64State & CMSEX_PET_HP))
					ClearSlot_SkillBuff( 110, 1100);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_PET_MP) && !(n64State & CMSEX_PET_MP))
					ClearSlot_SkillBuff( 111, 1101);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_PET_ATTACK) && !(n64State & CMSEX_PET_ATTACK))
					ClearSlot_SkillBuff( 112, 1102);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_PET_DEPENSE) && !(n64State & CMSEX_PET_DEPENSE))
					ClearSlot_SkillBuff( 113, 1103);
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_HYDROCHLORICACID) && !(n64State & CMSEX_HYDROCHLORICACID))
					ClearSlot_SkillBuff( 117, 1191);
				
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_ACCURACY_RATE) && !(n64State & CMSEX_ACCURACY_RATE))
					ClearSlot_SkillBuff( 144, 1384);			
				if( (KMainCharInfo::m_n64MState_EX & CMSEX_CRITICAL_HIT) && !(n64State & CMSEX_CRITICAL_HIT))
					ClearSlot_SkillBuff( 145, 1385);


/*
#ifdef DEF_S34_DIOB_080424
				DECLARE_BUFF(CMSEX_OPS_UP_ACCURACY,   KBStateSystem::CBS_BUFF_INDEX_HAPPY_ALLSTATE,      -2,     0,      0);
				DECLARE_BUFF(CMSEX_OPS_UP_DODGE,      KBStateSystem::CBS_BUFF_INDEX_HAPPY_HPUP,          -2,     0,      0);
				DECLARE_BUFF(CMSEX_OPS_DOWN_ACCURACY, KBStateSystem::CBS_BUFF_INDEX_HAPPY_STRINTUP,      -2,     0,      0);
				DECLARE_BUFF(CMSEX_OPS_DOWN_DODGE,    KBStateSystem::CBS_BUFF_INDEX_HAPPY_FATALNHIT,     -2,     0,      0);
#endif
*/
				InvalidateRect();
			} return;
		case MSG_CHANGEMODE:		// 같은 버프에 이름 여러개 쓰기 
			{
				int nBuffIndex = KBStateSystem::GetBuffIndex( n64State, KBStateSystem::SCREEN);
				__int64 n64BuffTime = KBStateSystem::GetTime_BState( n64State);				
				BYTE byMsg = KBStateSystem::Get_MsgChangeMode(n64State);

				if( nBuffIndex != 0)
				{
					int nSlotPoint = ClearSlot_SkillBuff( nBuffIndex);
					m_vSlot[nSlotPoint].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, nBuffIndex);							

					SetBuff(nBuffIndex, n64BuffTime);

					switch(nBuffIndex) {
					case 146:	// 자객 디버프 
						((KMacro::CSkillBuff*)m_vSlot[nSlotPoint].m_pMacro)->SetName(1404+byMsg);		//1405~1409
						break;
					}
					
					
					m_vSlot[nSlotPoint].m_pMacro->UnRef();
					m_vSlot[nSlotPoint].m_pMacro->Ref();						
					m_vSlot[nSlotPoint].m_bDisabled = FALSE;

				}

				InvalidateRect();
			}return;

	}

	int i = 0;	
	if( byType == ON && CGame_Character::m_Master->m_CharaterID == nID && nTargetID == 0)
		;
    else if( byType == ON && CGame_Character::m_Master->m_CharaterID == nTargetID && nTargetID != 0)
	{
    }
    else if( byType == ON)
	{
        return;
    }

	if( byType == ON)
	{
		CGameTarget* pTarget = NULL;

		CGameTarget* pUse = CGame_Character::FindCharacter(nID);
		if( nTargetID == 0)
			pTarget = CGame_Character::FindCharacter(nID);
		else
			pTarget = CGame_Character::FindCharacter(nTargetID);

		if( pTarget && pUse)
		{
			switch( pUse->m_byKind)
			{
				case CK_PLAYER:
				{
					int	iJobNo = ( ( CGameUser*)pUse)->m_JobNo;
					if( iJobNo == PC_MAGE)
					{
						switch( n64Index)
						{
							case 5:
								SetBuff( 23, 300000, 581); // 원거리 보호
								break;
							case 15:
								SetBuff( 6, 720000 + bySkillLevel * 10000, 372); // 명상
								break;
							case 17:
								SetBuff( 3, 900000, 371); // 인염술
								break;
							case 18:
								SetBuff( 9, 900000, 394); // 인해술
								break;	
							case 19:
								SetBuff( 10, 900000, 395); // 인노술
								break;	
							case 20:
								SetBuff( 11, 900000, 396); // 인거술
								break;	
							case 21:
								SetBuff( 12, 900000, 397); // 인화술
								break;
							case 26: // 극표술
								{
									i = ClearSlot_SkillBuff( 15);
									m_vSlot[i].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, 15);
									
										 if( bySkillLevel == 1) ( ( KMacro::CSkillBuff*)m_vSlot[ i].m_pMacro)->SetIcon( 0);
									else if( bySkillLevel == 2) ( ( KMacro::CSkillBuff*)m_vSlot[ i].m_pMacro)->SetIcon( 1);
									else if( bySkillLevel == 3) ( ( KMacro::CSkillBuff*)m_vSlot[ i].m_pMacro)->SetIcon( 2);

									m_vSlot[ i].m_pMacro->UnRef();
									m_vSlot[ i].m_pMacro->Ref();
									m_vSlot[ i].m_bDisabled = FALSE;

									KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_vSlot[ i].m_pMacro;
									if( pSkillBuff) pSkillBuff->SetSkillBuffTime( bySkillLevel * 600000, 0, TRUE);

									KGameSys::AddInfoMessage( KMsg::Make( 504, pUse->m_pCharaterName, pTarget->m_pCharaterName, KMsg::Get( 411)).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
								} break;
							case 63: // 인표술 action = 63
								SetBuff( 147, 900000, 1414); // macro.txt에 skillbufflist에...등록된...( key, bufftime, sys1414번)
								break;
						}
					}
					else if( iJobNo == PC_KNIGHT)
					{
						switch( n64Index)
						{
							case 10:	// wild accuracy
								SetBuff( 14, 900000, 410);
								break;
							case 14:	// 보호하기
								SetBuff( 17, 300000 + bySkillLevel*300000);
								KGameSys::AddInfoMessage( KMsg::Make( 504, pUse->m_pCharaterName, pTarget->m_pCharaterName, KMsg::Get(502)).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);													
								break;
							case 18:	// 방어의 기운
								SetBuff( 37, 1200000, 734);						
								break;
						//	case 19:	// 물리 방어의 외침
						//		SetBuff( 38, -2, 735);
						//		break;
						}
					}
					else if( iJobNo == PC_ARCHER)
					{
						switch( n64Index)
						{
							case 7:		// 뛰어난 기회 포착
								{
									i = ClearSlot_SkillBuff( 5);
									m_vSlot[i].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, 5);
																										
									if( bySkillLevel == 1)
										((KMacro::CSkillBuff*)m_vSlot[i].m_pMacro)->SetIcon( 0);
									else if( bySkillLevel == 2)
										((KMacro::CSkillBuff*)m_vSlot[i].m_pMacro)->SetIcon( 1);
									else if( bySkillLevel == 3)
										((KMacro::CSkillBuff*)m_vSlot[i].m_pMacro)->SetIcon( 2);

									m_vSlot[i].m_pMacro->UnRef();
									m_vSlot[i].m_pMacro->Ref();						
									m_vSlot[i].m_bDisabled = FALSE;

									KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_vSlot[i].m_pMacro;
									if( pSkillBuff)	
										pSkillBuff->SetSkillBuffTime( 900000, 0, TRUE);

									KGameSys::AddInfoMessage( KMsg::Make( 127, KMsg::Get(373)).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
								} break;
							case 10: // wild strength
								SetBuff( 13, 900000, 409);
								break;
						}
					}
				}
				break;
			case CK_MONSTER:
				// 현재는 몬스터가 쓰는 버프는 없다
				break;
			}
		}
	}
	else if( byType == OFF)
	{
		// 스킬에 의한 상태(buff)가 아닌 경우
		if( !(KMainCharInfo::m_n64MState & CMS_REVIVALSEQUELA) && (n64State & CMS_REVIVALSEQUELA))		
			SetBuff( 4, 60000, 374);						// 소생후유증	
		if( !(KMainCharInfo::m_n64MState & CMS_ATTACKUP) && (n64State & CMS_ATTACKUP))		
			SetBuff( 7, 3600000, 382);						// (장어)물리 공격력		
		if( !(KMainCharInfo::m_n64MState & CMS_MAGICUP) && (n64State & CMS_MAGICUP))
			SetBuff( 8, 3600000, 383);						// (장어)마법 공격력

		if( !(KMainCharInfo::m_n64MState & CMS_ATTACK_UP) && (n64State & CMS_ATTACK_UP))		
			SetBuff( 142, 1800000, 1382);						// 크리스마스 이벤트 칠면조 요리 


		if( !(KMainCharInfo::m_n64MState & CMS_POISON) && (n64State & CMS_POISON))
		{
			SetBuff( 16, -1);							// 독		
			CGameTarget *target = CGame_Character::FindCharacter(nID);
			if (target)
				KGameSys::AddInfoMessage( KMsg::Make( 416, target->m_pCharaterName).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
		}	
		if( !(KMainCharInfo::m_n64MState & CMS_STUN) && (n64State & CMS_STUN))
		{
			SetBuff( 18, -1);							// 기절
			KGameSys::AddInfoMessage( KMsg::Get(546), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
		}
		if( !(KMainCharInfo::m_n64MState & CMS_MOVESTOP) && (n64State & CMS_MOVESTOP))
		{
			SetBuff( 21, -1);							// 결빙
			CGame_Character::m_Master->m_vMove = CGame_Character::m_Master->m_vPosi;
			CGame_Character::m_bFollow = FALSE;
			CGame_Character::Send_Move(-2);			
			KGameSys::AddInfoMessage( KMsg::Get(556), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);	
		}
		if( !(KMainCharInfo::m_n64MState & CMS_MOVESPEED) && (n64State & CMS_MOVESPEED))
		{
			SetBuff( 22, -1);							// 둔화
			KGameSys::AddInfoMessage( KMsg::Get(554), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);	
		}
		if( !(KMainCharInfo::m_n64MState & CMS_MAGICSTOP) && (n64State & CMS_MAGICSTOP))	
			SetBuff( 24, -1, 587);						// 침묵의 화살	
		if( !(KMainCharInfo::m_n64MState & CMS_HP) && (n64State & CMS_HP))		
			SetBuff( 28, -1, 671);						// 체력 회복		
		if( !(KMainCharInfo::m_n64MState & CMS_MP) && (n64State & CMS_MP))		
			SetBuff( 29, -1, 672);						// 기력 회복	
		if( !(KMainCharInfo::m_n64MState & CMS_ATTACKSPEED) && (n64State & CMS_ATTACKSPEED))		
			SetBuff( 30, -2, 699);						// 공격 속도
		if( !(KMainCharInfo::m_n64MState & CMS_HITUPPER) && (n64State & CMS_HITUPPER))		
			SetBuff( 31, -2, 700);						// 명중률
		if( !(KMainCharInfo::m_n64MState & CMS_DAMAGEDEX) && (n64State & CMS_DAMAGEDEX))		
			SetBuff( 32, -1, 701);						// 추가 데미지
		if( !(KMainCharInfo::m_n64MState & CMS_HITNICE) && (n64State & CMS_HITNICE))
			SetBuff( 33, -1, 702);						// 분노
		if( !(KMainCharInfo::m_n64MState & CMS_DODGEALL) && (n64State & CMS_DODGEALL))
			SetBuff( 34, -1, 703);						// 불사조
		if( !(KMainCharInfo::m_n64MState & CMS_FATALNICE) && (n64State & CMS_FATALNICE))
			SetBuff( 35, -1, 704);						// 금강조
		if( !(KMainCharInfo::m_n64MState & CMS_CTDEFENSEPER) && (n64State & CMS_CTDEFENSEPER))
			SetBuff( 38, -2, 735);						// 물리 방어의 외침
		if( !(KMainCharInfo::m_n64MState & CMS_SUFFERING) && (n64State & CMS_SUFFERING))
			SetBuff( 39, -1, 752);						// 고통
		if( !(KMainCharInfo::m_n64MState & CMS_SLEEP) && (n64State & CMS_SLEEP))
			SetBuff( 40, -1, 753);						// 최면	
		if( !(KMainCharInfo::m_n64MState & CMS_CTHEALING) && (n64State & CMS_CTHEALING))
			SetBuff( 50, -2, 788);						// 회복의 외침
		if( !(KMainCharInfo::m_n64MState & CMS_INCHANTWEAPON) && (n64State & CMS_INCHANTWEAPON))
			SetBuff( 51, 900000, 789);					// 무기강화
		if( !(KMainCharInfo::m_n64MState & CMS_AURADEFENSE) && (n64State & CMS_AURADEFENSE))		
			SetBuff( 52, 600000, 790);					// 방어강화
		if( !(KMainCharInfo::m_n64MState & CMS_SPIRITDMG) && (n64State & CMS_SPIRITDMG))	
			SetBuff( 53, 5000, 791);					// spirit_dmg
		if( !(KMainCharInfo::m_n64MState & CMS_FLAGMSPEED) && (n64State & CMS_FLAGMSPEED))	
			SetBuff( 54, -2, 798);					// 깃발버프[speed]
		if( !(KMainCharInfo::m_n64MState & CMS_FLAGATTACK) && (n64State & CMS_FLAGATTACK))	
			SetBuff( 55, -2, 799);					// 깃발버프[attack]
		if( !(KMainCharInfo::m_n64MState & CMS_FLAGMAGIC) && (n64State & CMS_FLAGMAGIC))	
			SetBuff( 56, -2, 800);					// 깃발버프[magic]
		if( !(KMainCharInfo::m_n64MState & CMS_FLAGDEFENSE) && (n64State & CMS_FLAGDEFENSE))	
			SetBuff( 57, -2, 801);					// 깃발버프[defense]
		if( !(KMainCharInfo::m_n64MState & CMS_FLAGRESIST) && (n64State & CMS_FLAGRESIST))	
			SetBuff( 58, -2, 802);					// 깃발버프[resist]
		if( !(KMainCharInfo::m_n64MState & CMS_FLAGHP) && (n64State & CMS_FLAGHP))	
			SetBuff( 59, -2, 803);					// 깃발버프[hp]

		// 추가 스킬 버프
		if( !(KMainCharInfo::m_n64MState & CMS_SILENCESHOT) && (n64State & CMS_SILENCESHOT))	
			SetBuff( 75, -2, 987);					// 강력한 침묵의 화살
		if( !(KMainCharInfo::m_n64MState & CMS_MANABURN) && (n64State & CMS_MANABURN))	
			SetBuff( 76, -2, 988);					// 기력 증발
		if( !(KMainCharInfo::m_n64MState & CMS_POISONCLOUD) && (n64State & CMS_POISONCLOUD))	
			SetBuff( 77, -2, 989);					// 독구름
		if( !(KMainCharInfo::m_n64MState & CMS_DESTROYSIGHT) && (n64State & CMS_DESTROYSIGHT))
		{
			SetBuff( 78, -2);					// 시야 봉쇄
			KGameSys::AddInfoMessage( KMsg::Get(1034), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);	
			KGameSys::SelUID( -1, SK_NONE, SK_NONE);	// 시야 봉쇄에 걸리면 공격 중지
			CGame_Character::m_bAttackAuto = false;
			CGame_Character::m_Master->m_AttackID = 0;
			
		}


		if( !(KMainCharInfo::m_n64MState & CMS_HASTE) && (n64State & CMS_HASTE))
		{
			i = ClearSlot_SkillBuff( 15);			// 극표술
			m_vSlot[i].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, 15);
			((KMacro::CSkillBuff*)m_vSlot[i].m_pMacro)->SetIcon( 2);

			m_vSlot[i].m_pMacro->UnRef();
			m_vSlot[i].m_pMacro->Ref();		
			m_vSlot[i].m_bDisabled = FALSE;	

			KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_vSlot[i].m_pMacro;
			if( pSkillBuff)	
				pSkillBuff->SetSkillBuffTime( 3*600000, 0, TRUE);
	
			KGameSys::AddInfoMessage( KMsg::Make( 127, KMsg::Get(411)).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);									
		}


		// 해제된 스킬 확인
		if( (KMainCharInfo::m_n64MState & CMS_STONE) && !(n64State & CMS_STONE))
		{
			ClearSlot_SkillBuff( 3);
			ClearSlot_SkillBuff( 9);
			ClearSlot_SkillBuff( 10);
			ClearSlot_SkillBuff( 11);
			ClearSlot_SkillBuff( 12);
			KGameSys::AddInfoMessage( KMsg::Get(398), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);			
		}
		if( ( KMainCharInfo::m_n64MState & CMS_MEDITATION) && !( n64State & CMS_MEDITATION)) ClearSlot_SkillBuff( 6, 372); // PC_MAGE // 명상
		if( (KMainCharInfo::m_n64MState & CMS_FATALCHANCE) && !(n64State & CMS_FATALCHANCE))	
			ClearSlot_SkillBuff( 5, 373);
		if( (KMainCharInfo::m_n64MState & CMS_REVIVALSEQUELA) && !(n64State & CMS_REVIVALSEQUELA))
			ClearSlot_SkillBuff( 4, 374);
		if( (KMainCharInfo::m_n64MState & CMS_ATTACKUP) && !(n64State & CMS_ATTACKUP))
			ClearSlot_SkillBuff( 7, 382);
		if( (KMainCharInfo::m_n64MState & CMS_MAGICUP) && !(n64State & CMS_MAGICUP))
			ClearSlot_SkillBuff( 8, 383);	


		if( (KMainCharInfo::m_n64MState & CMS_ATTACKMINUP) && !(n64State & CMS_ATTACKMINUP))
			ClearSlot_SkillBuff( 13, 409);
		if( (KMainCharInfo::m_n64MState & CMS_HITUP) && !(n64State & CMS_HITUP))
			ClearSlot_SkillBuff( 14, 410);		
		if( (KMainCharInfo::m_n64MState & CMS_HASTE) && !(n64State & CMS_HASTE))
			ClearSlot_SkillBuff( 15, 411);	
		if( (KMainCharInfo::m_n64MState & CMS_POISON) && !(n64State & CMS_POISON))
		{
			ClearSlot_SkillBuff( 16);
			KGameSys::AddInfoMessage( KMsg::Get( 417), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
		}
		if( (KMainCharInfo::m_n64MState & CMS_PROTECT) && !(n64State & CMS_PROTECT))
			ClearSlot_SkillBuff( 17, 502);
		if( (KMainCharInfo::m_n64MState & CMS_STUN) && !(n64State & CMS_STUN))
		{
			ClearSlot_SkillBuff( 18);
			KGameSys::AddInfoMessage( KMsg::Get(547), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
		}
		if( (KMainCharInfo::m_n64MState & CMS_ATTACK_UP) && !(n64State & CMS_ATTACK_UP))
			ClearSlot_SkillBuff( 142);
		if( (KMainCharInfo::m_n64MState & CMS_MOVESTOP) && !(n64State & CMS_MOVESTOP))
		{
			ClearSlot_SkillBuff( 21);
			KGameSys::AddInfoMessage( KMsg::Get(557), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
		}
		if( (KMainCharInfo::m_n64MState & CMS_MOVESPEED) && !(n64State & CMS_MOVESPEED))
		{
			ClearSlot_SkillBuff( 22);
			KGameSys::AddInfoMessage( KMsg::Get(555), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);
		}
		if( ( KMainCharInfo::m_n64MState & CMS_PROTECTRANGE) && !( n64State & CMS_PROTECTRANGE)) ClearSlot_SkillBuff( 23, 581); // PC_MAGE // 원거리 보호
		if( (KMainCharInfo::m_n64MState & CMS_MAGICSTOP) && !(n64State & CMS_MAGICSTOP))
			ClearSlot_SkillBuff( 24, 587);
		if( (KMainCharInfo::m_n64MState & CMS_HP) && !(n64State & CMS_HP))
			ClearSlot_SkillBuff( 28, 671);
		if( (KMainCharInfo::m_n64MState & CMS_MP) && !(n64State & CMS_MP))
			ClearSlot_SkillBuff( 29, 672);
		if( (KMainCharInfo::m_n64MState & CMS_ATTACKSPEED) && !(n64State & CMS_ATTACKSPEED))
			ClearSlot_SkillBuff( 30, 699);
		if( (KMainCharInfo::m_n64MState & CMS_HITUPPER) && !(n64State & CMS_HITUPPER))	
			ClearSlot_SkillBuff( 31, 700);	
		if( (KMainCharInfo::m_n64MState & CMS_DAMAGEDEX) && !(n64State & CMS_DAMAGEDEX))
			ClearSlot_SkillBuff( 32, 701);
		if( (KMainCharInfo::m_n64MState & CMS_HITNICE) && !(n64State & CMS_HITNICE))
			ClearSlot_SkillBuff( 33, 702);
		if( (KMainCharInfo::m_n64MState & CMS_DODGEALL) && !(n64State & CMS_DODGEALL))
			ClearSlot_SkillBuff( 34, 703);
		if( (KMainCharInfo::m_n64MState & CMS_FATALNICE) && !(n64State & CMS_FATALNICE))
			ClearSlot_SkillBuff( 35, 704);
		if( (KMainCharInfo::m_n64MState & CMS_DEFENSEPER) && !(n64State & CMS_DEFENSEPER))
			ClearSlot_SkillBuff( 37, 734);
		if( (KMainCharInfo::m_n64MState & CMS_CTDEFENSEPER) && !(n64State & CMS_CTDEFENSEPER))
			ClearSlot_SkillBuff( 38, 735);
		if( (KMainCharInfo::m_n64MState & CMS_SUFFERING) && !(n64State & CMS_SUFFERING))
			ClearSlot_SkillBuff( 39, 752);
		if( (KMainCharInfo::m_n64MState & CMS_SLEEP) && !(n64State & CMS_SLEEP))		
			ClearSlot_SkillBuff( 40, 753);
		if( (KMainCharInfo::m_n64MState & CMS_CTHEALING) && !(n64State & CMS_CTHEALING))		
			ClearSlot_SkillBuff( 50, 788);
		if( (KMainCharInfo::m_n64MState & CMS_INCHANTWEAPON) && !(n64State & CMS_INCHANTWEAPON))		
			ClearSlot_SkillBuff( 51, 789);
		if( (KMainCharInfo::m_n64MState & CMS_AURADEFENSE) && !(n64State & CMS_AURADEFENSE))		
			ClearSlot_SkillBuff( 52, 790);	
		if( (KMainCharInfo::m_n64MState & CMS_SPIRITDMG) && !(n64State & CMS_SPIRITDMG))	
			ClearSlot_SkillBuff( 53, 791);
		if( (KMainCharInfo::m_n64MState & CMS_FLAGMSPEED) && !(n64State & CMS_FLAGMSPEED))
			ClearSlot_SkillBuff( 54, 798);
		if( (KMainCharInfo::m_n64MState & CMS_FLAGATTACK) && !(n64State & CMS_FLAGATTACK))		
			ClearSlot_SkillBuff( 55, 799);
		if( (KMainCharInfo::m_n64MState & CMS_FLAGMAGIC) && !(n64State & CMS_FLAGMAGIC))		
			ClearSlot_SkillBuff( 56, 800);
		if( (KMainCharInfo::m_n64MState & CMS_FLAGDEFENSE) && !(n64State & CMS_FLAGDEFENSE))		
			ClearSlot_SkillBuff( 57, 801);
		if( (KMainCharInfo::m_n64MState & CMS_FLAGRESIST) && !(n64State & CMS_FLAGRESIST))		
			ClearSlot_SkillBuff( 58, 802);	
		if( (KMainCharInfo::m_n64MState & CMS_FLAGHP) && !(n64State & CMS_FLAGHP))	
			ClearSlot_SkillBuff( 59, 803);

		// 추가 스킬 버프
		if( (KMainCharInfo::m_n64MState & CMS_SILENCESHOT) && !(n64State & CMS_SILENCESHOT))		
			ClearSlot_SkillBuff( 75, 987);
		if( (KMainCharInfo::m_n64MState & CMS_MANABURN) && !(n64State & CMS_MANABURN))		
			ClearSlot_SkillBuff( 76, 988);
		if( (KMainCharInfo::m_n64MState & CMS_POISONCLOUD) && !(n64State & CMS_POISONCLOUD))		
			ClearSlot_SkillBuff( 77, 989);	
		if( (KMainCharInfo::m_n64MState & CMS_DESTROYSIGHT) && !(n64State & CMS_DESTROYSIGHT))	
			ClearSlot_SkillBuff( 78, 990);	

	}	
	
	InvalidateRect();
}


int CCharBuff::ClearSlot_SkillBuff( DWORD dwKey, int nMsg)
{
	if( nMsg != 0)
		KGameSys::AddInfoMessage( KMsg::Make( 128, KMsg::Get(nMsg)).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);

	// 사라진 버프는 지우고 Sort를 하자
	for( int i=0; i<SLOTX*SLOTY; i++)	
	{
		if( i == 0 && !m_vSlot[i].m_pMacro)
			break;

		KMacro::CSkillBuff* pSkillBuff = KMacro::FindSkillBuff( dwKey); //diob= 스크린 버프 아이콘

		if( m_vSlot[i].m_pMacro && dwKey == ((KMacro::CSkillBuff*)m_vSlot[i].m_pMacro)->m_byIndex)
		{
			m_vSlot[i].ClearMacro();
			m_vSlot[i].m_bDisabled = TRUE;
			for( int j=0; j<SLOTX*SLOTY-1; j++)	
			{
				if( !m_vSlot[j].m_pMacro && m_vSlot[j+1].m_pMacro)
				{
					m_vSlot[j].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, ((KMacro::CSkillBuff*)m_vSlot[j+1].m_pMacro)->m_byIndex);
					m_vSlot[j].m_bDisabled = FALSE;

					m_vSlot[j+1].ClearMacro();
					m_vSlot[j+1].m_bDisabled = TRUE;
				}
				else if( !m_vSlot[j].m_pMacro && !m_vSlot[j+1].m_pMacro)
					break;
			}
			break;
		}
	}

	KGameSys::SetToolTip( "");

	for( i=0; i<SLOTX*SLOTY; i++)	
	{
		if( !m_vSlot[i].m_pMacro)
			return i;
	}

	return 0;
}

/**
 *  실제로 화면에 버프 장착
 * \param byIndex 버프 종류
 * \param n64Time 버프 시간
 * \param nMsg    메시지 인덱스
 */
void CCharBuff::SetBuff( BYTE byIndex, __int64 n64Time, int nMsg)
{		
	KMacro::CSkillBuff* pSkillBuff=NULL;

	int i = Chk_SkillBuff( byIndex);

    // 같은 버프가 존재한다면
	if (i != -1)
	{
        // 같은 버프의 시간을 추가한다.!!!
		pSkillBuff = ( KMacro::CSkillBuff*) m_vSlot[i].m_pMacro;
		pSkillBuff->SetSkillBuffTime( n64Time, 0, TRUE);
		return;
	}

    // 같은 버프가 존재하지 않는다면
	i = ClearSlot_SkillBuff( byIndex);
	m_vSlot[i].SetMacro(KMacro::CMacroBase::MT_SKILLBUFF, byIndex);
	m_vSlot[i].m_bDisabled = FALSE;

	pSkillBuff = (KMacro::CSkillBuff*) m_vSlot[i].m_pMacro;

    // 스킬 버프 시간 생성
	if (pSkillBuff)	
    {
		pSkillBuff->SetSkillBuffTime(n64Time, 0, TRUE);
    }

    // 툴팁 생성
	KGameSys::SetToolTip( "");

    // 메시지가 존재하면 출력
	if (nMsg != 0) // DEF_S34_DIOB_080424_14
		KGameSys::AddInfoMessage(KMsg::Make(127, KMsg::Get(nMsg)).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);	
}

void CCharBuff::SetBuffEX( BYTE byIndex, __int64 n64Time, BYTE byType, int nMsg)
{
	KMacro::CSkillBuff* pSkillBuff=NULL;
	int i = Chk_SkillBuff( byIndex);
	if (i != -1)
	{
        // 해당 버퍼에 출력 정보를 얻어온다.
		pSkillBuff = ( KMacro::CSkillBuff*) m_vSlot[i].m_pMacro;
        // 해당 툴팁에 시간을 설정한다.
		pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);
		return;
	}

	i = ClearSlot_SkillBuff( byIndex);
	m_vSlot[i].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, byIndex);
	m_vSlot[i].m_bDisabled = FALSE;

	pSkillBuff = ( KMacro::CSkillBuff*) m_vSlot[i].m_pMacro;
	if( pSkillBuff)	
		pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);

	KGameSys::SetToolTip( "");

	if( nMsg != 0)	
		KGameSys::AddInfoMessage( KMsg::Make( 127, KMsg::Get(nMsg)).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_SKILL);	
}

/**
 *  슬롯을 돌면서 같은 버프를 찾는다.
 * \param byIndex 버프의 고유 인덱스
 * \return 같은 버프가 존재하면 슬롯의 인덱스 리턴
 */
int CCharBuff::Chk_SkillBuff( BYTE byIndex)
{
	for( int i=0; i<SLOTX*SLOTY; i++)	
	{
		KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_vSlot[i].m_pMacro;
		if( pSkillBuff && pSkillBuff->m_byIndex == byIndex)					
			return i;			
	}

	return -1;
}


/**
 *  버프를 클릭시 취해야 하는 액션
 * \param dwKey 스킬 버프 인덱스(macro.txt에 정의)
 */
void CCharBuff::ActionMacro( DWORD dwKey)
{
	switch( dwKey)
	{
		case 73:
			KGameSys::OpenPostKeep();
			break;	
	}
}

//
// CHelpTip
//

CHelpTip::CHelpTip()
{
	int nInfoWidth = 392;
	int nInfoHeight = 140;

	m_sizeWindow.cx = nInfoWidth;
	m_sizeWindow.cy = nInfoHeight;

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	m_nCount = GetTickCount();
	m_nAddTime = 0;
	m_bClear = FALSE;
	m_nClearCount = 0;
	m_bGetTip = TRUE;
	m_bNotice = FALSE;
	m_bHide = FALSE;
}

void CHelpTip::Create()
{
	m_ptWindow.x = 0;
	m_ptWindow.y = 100;
	m_dwBackgroundColor = 0;
	if( !CMovableControl::Create())
		return;

	m_vSlot.Create( this, m_ptWindow.x + 2, m_ptWindow.y + 60, CSlot::TIPSYSTEM, 0);
	m_vSlot.m_bDisabled = TRUE;

	RECT NoticeRect = { m_ptWindow.x + 34, m_ptWindow.y, m_ptWindow.x + 392, m_ptWindow.y + 65};
    m_NoticeList.Create( this, &NoticeRect);
	m_NoticeList.PresetFont( KControlDecorator::m_hFont, KControlDecorator::FONTHEIGHT);
	m_NoticeList.PresetParent( this);
	m_NoticeList.m_bReadOnly = TRUE;
	m_NoticeList.m_bDisabled = TRUE;

	RECT TipRect = { m_ptWindow.x + 34, m_ptWindow.y + 67, m_ptWindow.x + 392, m_ptWindow.y + 136};
	m_TipList.Create( this, &TipRect);
	m_TipList.PresetFont( KControlDecorator::m_hFont, KControlDecorator::FONTHEIGHT);
	m_TipList.PresetParent( this);
	m_TipList.m_bReadOnly = TRUE;
	m_TipList.m_bDisabled = TRUE;

	m_bDisabled = TRUE;

	KGameSys::SetMoveWindow_HelpTip();

	InvalidateRect();
}

void CHelpTip::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
        return;

    CControl::OnPaint( hdc, prcClip);
}

void CHelpTip::OnPaint()
{
	if( KCommand::m_bShowWorldMap)
		return;

	if( m_bNotice)
	{
		if( GetTickCount() - m_nNoticeCount > 60000)
		{
			m_NoticeList.AllClear();
			m_bNotice = FALSE;
			InvalidateRect();
		}
	}

	BOOL bHideTip = KSetting::op.m_nTip;
	if( KSetting::op.m_nTip == 1)
	{
		BOOL bInvaildate = FALSE;
		if( m_vSlot.m_pMacro)
		{
			m_vSlot.ClearMacro();
			bInvaildate = TRUE;
		}

		if( m_TipList.GetSize() > 0)
		{
			m_TipList.AllClear();
			bInvaildate = TRUE;
		}

		if( bInvaildate)
			InvalidateRect();
	}

	// 한글Client만 나온다.
	if( KGameSys::m_nACP != 949)
	{
		CMovableControl::OnPaint();
		return;
	}

	if( !bHideTip)
	{
		if( m_bGetTip)
		{
			m_bGetTip = FALSE;

			if( m_TipList.GetSize() > 0)
				m_TipList.AllClear();

			BYTE byLevel = KMainCharInfo::m_byLevel;
			KMacro::CTipSystem* pTipSystem = KMacro::FindTipSystem( byLevel);				
			if( pTipSystem)
			{			
				SetLine( pTipSystem->m_szDesc.c_str(), pTipSystem->m_byColor);					

				if( strcmp( pTipSystem->m_szBmpFile.c_str(), ""))		
				{	
					if( m_vSlot.m_pMacro)
						m_vSlot.ClearMacro();
					m_vSlot.SetMacro( KMacro::CMacroBase::MT_TIPBMP, 1);				
					((KMacro::CTipSystemBMP*)m_vSlot.m_pMacro)->SetIcon( pTipSystem->m_szBmpFile.c_str());											
				}
				else
				{
					if( m_vSlot.m_pMacro)
						m_vSlot.ClearMacro();			
				}					

				m_nCount = GetTickCount();
				m_nAddTime = pTipSystem->m_nTimeLimit;

				InvalidateRect();
			}		
			else
			{
				BOOL bInvaildate = FALSE;
				if( m_TipList.GetSize() > 0)
				{
					m_TipList.AllClear();
					bInvaildate = TRUE;
				}

				if( m_vSlot.m_pMacro)
				{
					m_vSlot.ClearMacro();
					bInvaildate = TRUE;
				}

				if( bInvaildate)
					InvalidateRect();

				m_nCount = GetTickCount();
				m_nAddTime = 10000;				
			}			
		}		
		if( (GetTickCount() - m_nCount > m_nAddTime) && !m_bClear)
		{
			m_bClear = FALSE;
			m_nClearCount = 0;
			m_bGetTip = TRUE;
		}
	}

	CMovableControl::OnPaint();
}

void CHelpTip::SetLine( LPCTSTR pInfoStr, BYTE dwColorType)
{
	BOOL bFlag = FALSE;
	BOOL bFirstLine = TRUE;
	unsigned int i=0;
	char szTemp[MAX_PATH]={0,};
	char szEnter[10]={0,};

	for( i=0; i<strlen( pInfoStr); i++)
	{			
		sprintf( szTemp, "%c", pInfoStr[i]);
		if( !strcmp( szTemp, "$"))
		{
			bFlag = TRUE;
			break;
		}
	}
	
	if( bFlag)
	{
		sprintf( szTemp, "");
		for( i=0; i<strlen( pInfoStr); i++)
		{						
			sprintf( szEnter, "%c", pInfoStr[i]);
			if( strcmp( szEnter, "$"))
				strncat( szTemp, &pInfoStr[i], 1);
			else
			{
				if( bFirstLine)
				{
					std::strstream s;
					s << szTemp << std::ends;
					AddLine( s.str(), dwColorType);
					bFirstLine = FALSE;
				}
				else
					AddLine( szTemp, dwColorType);

				sprintf( szTemp, "");
				i+=1;
			}
		}
	}
	else		
		AddLine( pInfoStr, dwColorType);		
}

void CHelpTip::AddLine( LPCTSTR pInfoStr, BYTE dwColorType)
{
	switch( dwColorType)
	{
		case 1:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_GENERAL );
			break;
		case 2:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_INFOMSG );
			break;
		case 3:							
			m_TipList.AddString( pInfoStr, TEXTCOLOR_SHUTDOWN );
			break;
		case 4:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_ORANGE );
			break;
		case 5:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_BLUE );
			break;
		case 6:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_YELLOW );
			break;
		case 7:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_RED );
			break;
		case 8:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_PARTY );
			break;
		case 9:
			m_TipList.AddString( pInfoStr, TEXTCOLOR_GUILD );
			break;
	}
	m_TipList.OnVScroll( SB_BOTTOM);
}

void CHelpTip::MoveHelpTipWindow( POINT pos)
{
	m_ptFrom = m_ptWindow;

	CMovableControl::OnMouseMove( pos, MK_LBUTTON);
}

void CHelpTip::AddNoticeString( LPCTSTR szText, int nColor)
{
	m_bNotice = TRUE;
	m_nNoticeCount = GetTickCount();

	m_NoticeList.AddString( szText, nColor );
	m_NoticeList.OnVScroll( SB_BOTTOM);
}


//
// Chatting
//
CChatting::CChatting( BYTE byType)
{
	m_byWindowType = byType;
	// 그래픽카드 MaxTextureSize 512까지만 지원하면 채팅창 크기 조절을 3까지만 지원
	if( XSystem::m_caps.MaxTextureWidth <= 512 && byType == 4)
		m_byWindowType = 0;

	m_nChatting_Width = 420;

	if( m_byWindowType == 0)
	{			
		m_nMessage_line_count = 4;
		m_nChatting_line_count = 6;			
	}
	else if( m_byWindowType == 1) 
	{
		m_nMessage_line_count = 4;
		m_nChatting_line_count = 12;	
	}
	else if( m_byWindowType == 2) 
	{
		m_nMessage_line_count = 8;
		m_nChatting_line_count = 6;	
	}
	else if( m_byWindowType == 3) 
	{
		m_nMessage_line_count = 8;
		m_nChatting_line_count = 12;	
	}
	else if( m_byWindowType == 4) 
	{
		m_nChatting_Width = KWindowCollector::GetViewWidth();
		m_nMessage_line_count = 4;
		m_nChatting_line_count = (KWindowCollector::GetViewHeight()/KControlDecorator::FONTHEIGHT)
								-(m_nMessage_line_count+2)
								-(BORDER*4 +CControlEx::CTab::BORDER*2 +CControlEx::CTab::BUTTON_HEIGHT +OFFSET*2)/KControlDecorator::FONTHEIGHT;
	}

	m_nChatting_Height = ( m_nMessage_line_count+m_nChatting_line_count+1) * ( KControlDecorator::FONTHEIGHT) + BORDER * 4 + CControlEx::CTab::BORDER * 2 + CControlEx::CTab::BUTTON_HEIGHT + OFFSET * 2;

	// 마지막으로 창 크기 보정( 화면 높이가 1024는 비율 맞지 않아서 계산이 틀림)
	if ( KSetting::op.m_nResolutionHeight == 1024)
		m_nChatting_Height = m_nChatting_Height +1;
	else
		m_nChatting_Height = m_nChatting_Height -3;

	m_sizeWindow.cx = m_nChatting_Width;
	m_sizeWindow.cy = m_nChatting_Height;

	m_rcInfo.left	= 0; 
	m_rcInfo.top	= 0;
	m_rcInfo.right	= m_sizeWindow.cx;
	m_rcInfo.bottom = m_sizeWindow.cy;

	m_nSelectTab = 0;
}

CChatting::~CChatting()
{
}

void CChatting::Create()
{
	SetPosition( "chattingctrl", 0, 0);

	if( !CMovableControl::Create())
		return;

	int nMsgCtrlHeight = KControlDecorator::FONTHEIGHT * m_nMessage_line_count + BORDER * 2;
    
	// Create Lock&UnLock Button
	m_ctrlLockButton.Create( this, m_ptWindow.x+m_sizeWindow.cx-32, (m_ptWindow.y+nMsgCtrlHeight)+10, "lock", KControlDecorator::RES_LOCK);
	m_ctrlLockButton.m_nColorKey = RGB(255, 0 ,255);
	m_ctrlLockButton.SetTip( (char*)KMsg::Get( 1020));
	m_ctrlUnLockButton.Create( this, m_ptWindow.x+m_sizeWindow.cx-32, (m_ptWindow.y+nMsgCtrlHeight)+10, "unlock", KControlDecorator::RES_UNLOCK);
	m_ctrlUnLockButton.m_nColorKey = RGB(255, 0 ,255);
	m_ctrlUnLockButton.SetTip( (char*)KMsg::Get( 1021));

	// Create Message List Part
	//======================================================================================// MSG WINDOW	
	RECT MsgRect = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + nMsgCtrlHeight};

	m_MsgListFrame.Create( this, &MsgRect);
	InflateRect( &MsgRect, -BORDER, -BORDER);
	m_Msg.Create( &m_MsgListFrame, &MsgRect, VSCROLL);
	m_Msg.PresetFont( KControlDecorator::m_hFont, KControlDecorator::FONTHEIGHT);
	m_Msg.PresetParent( this);
	m_Msg.m_bReadOnly = TRUE;

	// Create Tab Part
	//======================================================================================// CHATT WINDOW
	RECT TabRect = { m_ptWindow.x,
		m_ptWindow.y + nMsgCtrlHeight + OFFSET,
		m_ptWindow.x + m_sizeWindow.cx,
		m_ptWindow.y + m_sizeWindow.cy - KControlDecorator::FONTHEIGHT - BORDER /** 2*/ - OFFSET,
	};

	m_tab.CControl::Create( this, &TabRect);
	m_tab.AddPage( &m_CommonPage	, KMsg::Get( 260), VSCROLL);
	m_tab.AddPageEX( &m_CommonPage	, KMsg::Get( 261), VSCROLL);
	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::GUILD))
	{
		m_tab.AddPageEX( &m_CommonPage	, KMsg::Get( 262), VSCROLL);
		m_tab.AddPageEX( &m_CommonPage	, KMsg::Get( 654), VSCROLL);
	}
	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::MASTER))
	{
		m_tab.AddPageEX( &m_CommonPage	, KMsg::Get( 720), VSCROLL);
		m_tab.AddPageEX( &m_CommonPage	, KMsg::Get( 721), VSCROLL);
	}

	m_tab.AddPageEX( &m_CommonPage	, KMsg::Get( 263));
	m_tab.AddPageEX( &m_CommonPage	, KMsg::Get( 729));

	m_tab.SetButtonWidth( 49);

	m_CommonPage.PresetFont( KControlDecorator::m_hFont, KControlDecorator::FONTHEIGHT);
	m_CommonPage.PresetParent( this);
	m_CommonPage.m_bReadOnly = TRUE;
	m_CommonPage.m_nMaxElement = 100;

	POINT pt={ 0, KWindowCollector::GetViewHeight()};
	OnMove( pt);
	OnSize( KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight() - ANGERHEIGHT);

	// Create Editor Part
	RECT EditRect = {
		m_ptWindow.x,
		m_ptWindow.y + m_sizeWindow.cy - KControlDecorator::FONTHEIGHT - BORDER * 2,
		m_ptWindow.x + m_sizeWindow.cx,
		m_ptWindow.y + m_sizeWindow.cy,
	};

	m_Edit.PresetColor( RGB( 255, 255, 255));
	m_Edit.PresetLimitText( LEN_CHATTING);
	m_Edit.PresetFont( KControlDecorator::m_hFont, KControlDecorator::FONTHEIGHT);
	m_Edit.PresetCodePage( KGameSys::m_nACP);
	m_Edit.PresetParent( this);
	InflateRect( &EditRect, -BORDER, -BORDER);
	m_Edit.Create( this, &EditRect, 0);

	KChattingSystem::LoadSetting();

	m_tab.SelectPage( 0);

	m_bLock = FALSE;
	ChangeLock();

	InvalidateRect();
}

void CChatting::OnPaint(HDC hdc, LPRECT prcClip)
{	
	if( KCommand::m_bShowWorldMap)
		return;

	CControl::OnPaint( hdc, prcClip);

	RECT rc = { 
		m_ptWindow.x,
		m_tab.m_ptWindow.y,
		m_ptWindow.x + m_sizeWindow.cx,
		m_ptWindow.y + m_sizeWindow.cy,
	};

	KControlDecorator::DrawFrame( 
		hdc, 
		&rc, 
		prcClip, 
		KControlDecorator::KDF_LEFT |
		KControlDecorator::KDF_BOTTOM |
		KControlDecorator::KDF_RIGHT);
}

void CChatting::OnPaint()
{
	if( KCommand::m_bShowWorldMap)
		return;

	CMovableControl::OnPaint();

}

void CChatting::OnKeyDown(UINT nChar)
{
	if( nChar == VK_RETURN)
	{
		int n = m_Edit.GetCharCount();
		if( n <= 0)
		{
			Control::CContext::SetFocus( NULL);
			return;
		}

		ASSERT( n <= LEN_CHATTING);
		if( n > LEN_CHATTING)
			return;

		char *ptr = (char *) _alloca(n + 1);
		m_Edit.Save(ptr);
		EditInit();
		if( KCommand::ProcessCommand( ptr))
			return;

#ifdef _SOCKET_TEST
        KSocket::WritePacketAutoCrc(C2S_CHATTING, "s", ptr);
		if( KSetting::op.m_nChattingType == 1)
			Control::CContext::SetFocus( NULL);
#endif
	}
}

void CChatting::EditInit()
{
	m_Edit.Clear();

	int n = m_tab.GetPage();
	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::GUILD) && n >= 2)
		n += 4;
	
	switch(  n)
	{
	case 1: // 일행
		m_Edit.Load("#");
		m_Edit.OnKeyDown( VK_END);
		break;
	case 2: // 부
		m_Edit.Load("$");
		m_Edit.OnKeyDown( VK_END);
		break;
	case 3: // 동맹
		m_Edit.Load("~");
		m_Edit.OnKeyDown( VK_END);
		break;
	case 4: // 동문
		m_Edit.Load("&");
		m_Edit.OnKeyDown( VK_END);
		break;
	case 5: // 제자
		m_Edit.Load("*");
		m_Edit.OnKeyDown( VK_END);
		break;
	}
}

void CChatting::EditInitEX( BYTE byType)
{
	switch( byType)
	{
		case 1:
			m_Edit.Load("/");
			m_Edit.OnKeyDown( VK_END);
			break;
		default :
			ASSERT( 0);
			break;
	}
}

void CChatting::AddChatting( char chType, LPCSTR pChatting, int nColor)
{
	int offset = 0;
	switch( chType){

		case '!':	
			offset = 0; 
			break;
		case '#':			// 일행
			offset = 1; 
			nColor = TEXTCOLOR_PARTY;
			break;
		case '$':			// 길드
			offset = 2; 
			nColor = TEXTCOLOR_GUILD;
			break;
		case '@':			// 귓말
			offset = 3; 
			break;
		case '~':			// 동맹
			offset = 4; 
			nColor = TEXTCOLOR_ALLIANCE;
			break;
		case '&':			// 동문
			offset = 5;
			nColor = TEXTCOLOR_CLASSMATE;
			break;
		case '*':			// 제자
			offset = 6;
			nColor = TEXTCOLOR_PUPIL;
			break;
		case '^':
			offset = 7;		// 외치기
			nColor = TEXTCOLOR_PINK;
			break;
		default :
			ASSERT( 0);
			break;
	}

	BOOL bAddLine = KChattingSystem::AddLine( m_nSelectTab, offset, pChatting, nColor);

	if( m_nSelectTab > 5)
		return;

	// 헨제 보여지는 창에 글자가 추가 되었으면...
	if( bAddLine)	
		m_CommonPage.AddString( pChatting, nColor);	

	if( !m_bLock)
		m_CommonPage.OnVScroll( SB_BOTTOM);
}

void CChatting::OnMessage( int nType, CControl* pFrom)
{
	if( nType == CM_CHECKBUTTON_CLICK)
		;
	else if ( nType == CM_LIST_CLICK)
	{
		GetCursorPos(&m_ptFrom);
		ScreenToClient( Control::CContext::m_hWnd, &m_ptFrom);
		SetCapture();
	}
	else if ( nType == CM_TAB_SELPAGE)
	{
		EditInit();

		int nPage=m_tab.GetPage();
		if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::GUILD) && nPage >= 2)
			nPage += 4;

		if( nPage == 6)
		{			
			// 설정 탭을 눌렀다. 
			if( !KWindowCollector::Find( "chatting_setup"))			
				KWindowCollector::Load( "chatting_setup");
			else
				KWindowCollector::CloseReservation( "chatting_setup");

			return;
		}
		else if( nPage == 7)
		{
			KGameSys::ChangeChattingWindow();
			return;
		}

		if( nPage > 5)
			return;

		m_CommonPage.AllClear();

		KChattingSystem::AddChattingString( nPage);
		m_CommonPage.InvalidateRect();
		if( !m_bLock)
			m_CommonPage.OnVScroll( SB_BOTTOM);	

		m_nSelectTab = nPage;
	}
	else if( nType == CM_BUTTON_CLICK)
	{		
		CControlEx::CButton* pButton = (CControlEx::CButton*) pFrom;
		if( pButton && strcmp( pButton->m_szName.c_str(), "lock"))
		{
			m_bLock = TRUE;
			ChangeLock();
		}
		else if( pButton && strcmp( pButton->m_szName.c_str(), "unlock"))
		{
			m_bLock = FALSE;
			ChangeLock();
		}
	}
}

void CChatting::ChangeLock()
{
	if( m_bLock)
	{
		m_ctrlLockButton.m_bDisabled = FALSE;
		m_ctrlUnLockButton.m_bDisabled = TRUE;

		m_ctrlLockButton.m_bHide = FALSE;
		m_ctrlUnLockButton.m_bHide = TRUE;
	}
	else
	{
		m_ctrlLockButton.m_bDisabled = TRUE;
		m_ctrlUnLockButton.m_bDisabled = FALSE;

		m_ctrlLockButton.m_bHide = TRUE;
		m_ctrlUnLockButton.m_bHide = FALSE;
	}

	InvalidateRect();
}

void CChatting::UpdataChattingBox()
{
	m_CommonPage.AllClear();
	KChattingSystem::AddChattingString( m_nSelectTab);
	if( !m_bLock)
		m_CommonPage.OnVScroll( SB_BOTTOM);

	m_Msg.AllClear();
	KChattingSystem::AddMessageString();
	if( !m_bLock)
		m_Msg.OnVScroll( SB_BOTTOM);
}

void CChatting::SelectTab( int nTab)
{
	m_nSelectTab = nTab;
	m_tab.SelectPage( nTab);
}

void CChatting::AddMsg( LPCSTR pChatting, int nColor, int nType)
{
	if( nType == -1)
	{
		KChattingSystem::AddMessage( pChatting, nColor);
		m_Msg.AddString( pChatting, nColor);
		if( !m_bLock)
			m_Msg.OnVScroll( SB_BOTTOM);
	}
	else if( KGameSys::m_bShowMsg[ nType])
	{
		KChattingSystem::AddMessage( pChatting, nColor);
		m_Msg.AddString( pChatting, nColor);
		if( !m_bLock)
			m_Msg.OnVScroll( SB_BOTTOM);
	}
}

int CChatting::GetWindowHeight()
{
	return m_nChatting_Height;
}

POINT CChatting::GetWidowPosition()
{
	return m_ptWindow;
}

void CChatting::OnMouseMove(POINT pt, WPARAM wParam)
{
	CMovableControl::OnMouseMove( pt, wParam);

	// 위치를 바꾸면 HelpTip윈도우도 같이 움직이자.
	short nFlags = LOWORD(wParam);    
	if( nFlags & MK_LBUTTON)
		KGameSys::SetMoveWindow_HelpTip();	
}


static int GetAngerBarWidth(int viewportWidth)
{
	const DWORD maxWidth = XSystem::m_caps.MaxTextureWidth;
	if (maxWidth <= 512)
		return min(viewportWidth, 400);
	if (maxWidth <= 1024)
		return min(viewportWidth, 800);
	return min(viewportWidth, static_cast<int>(maxWidth));
}

CAnger::CAnger() : m_pProgressXP( 0)
{
	int nInfoWidth = LAYOUT_BAR_WIDTH + LAYOUT_BORDER * 2;
	int nInfoHeight = (LAYOUT_BAR_HEIGHT+LAYOUT_BORDER) * 4 + LAYOUT_BORDER;

	int nSize_X = KControlDecorator::GetSize( KControlDecorator::RES_ANGER_L).cx+KControlDecorator::GetSize( KControlDecorator::RES_ANGER_R).cx; 
	
    // 현재 정의된 높이 만큼 백그라운드를 만든다.
	m_sizeWindow.cx = GetAngerBarWidth(KWindowCollector::GetViewWidth());
	m_sizeWindow.cy = ANGERHEIGHT;

	m_rcInfo.left = 0;
	m_rcInfo.top = 0;
	m_rcInfo.right = m_rcInfo.left +m_sizeWindow.cx;
	m_rcInfo.bottom = m_rcInfo.top +m_sizeWindow.cy;
}

CAnger::~CAnger()
{
	Reset();
}

void CAnger::Reset()
{
	SAFE_DELETE( m_pProgressXP);
	DeleteObject( m_hFont);
}


void CAnger::SetAnger( float fXP)
{
	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::TRANSFORM))
		return;

    // 현재 퍼센티지를 입력한다.
	if( m_pProgressXP)
		m_pProgressXP->m_fProgress = fXP;

    // 화면을 갱신한다.
	InvalidateRect();
}

void CAnger::Create()
{
	SetPosition( "anger", 0, 0);

	BOOL bRet = CMovableControl::Create();
	if( !bRet)
		return;


    // 영역을 구한다.
	m_rcClip.left = m_ptWindow.x;
	m_rcClip.top = m_ptWindow.y;
	m_rcClip.right = m_ptWindow.x + m_sizeWindow.cx;
	m_rcClip.bottom = m_ptWindow.y + m_sizeWindow.cy;

    int nSize_X = KControlDecorator::GetSize( KControlDecorator::RES_ANGER_L).cx;

    // 프로그래스바의 실제 영역을 구한다.
	RECT rcProgress = { 
		    m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + nSize_X,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top + 2,
			m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + m_sizeWindow.cx - nSize_X,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top + LAYOUT_BAR_HEIGHT };

	m_pProgressXP = new CProgress;
	m_pProgressXP->m_nColor = RGB( 0, 100, 255);

    m_pProgressXP->m_nBrush = CProgress::MPIMG;

	m_pProgressXP->Create( this, &rcProgress);

	m_hFont = (HFONT) CreateFont( Control::CodePageToLanguage(KGameSys::m_nACP), 11);

	POINT pos;
	pos.x = KWindowCollector::GetViewWidth()/2-m_sizeWindow.cx/2;
	pos.y = KWindowCollector::GetViewHeight() - ANGERHEIGHT;
	OnMove( pos);

	m_nStyle = DONTMOVE;
	InvalidateRect();
}

void CAnger::OnSize(int width, int height)
{
	const int oldWidth = m_sizeWindow.cx;
	const int newWidth = GetAngerBarWidth(width);
	if (newWidth != oldWidth)
	{
		m_sizeWindow.cx = newWidth;
		m_rcInfo.right = m_rcInfo.left + newWidth;
		Control::CDC* resized = OnCreateDC();
		if (resized->m_hBitmap && resized->m_pTexture)
		{
			delete m_pDC;
			m_pDC = resized;
			if (m_pProgressXP)
				m_pProgressXP->m_sizeWindow.cx += newWidth - oldWidth;
		}
		else
		{
			delete resized;
			m_sizeWindow.cx = oldWidth;
			m_rcInfo.right = m_rcInfo.left + oldWidth;
		}
	}

	const POINT position = {(width - m_sizeWindow.cx) / 2, height - m_sizeWindow.cy};
	OnMove(position);
	InvalidateRect();
}

void CAnger::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
		return;

	// DrawEdge
	RECT rcEdge;
	RECT rcTemp;
	CopyRect( &rcEdge, &m_rcInfo);
	OffsetRect( &rcEdge, m_ptWindow.x, m_ptWindow.y);

	// 이미지 크기로 위치를 정해야하지만 연출을 위해서...
	rcEdge.left += 10;
	rcEdge.right -= 10;
	rcTemp = rcEdge;

	CControl::OnPaint( hdc, prcClip);
	
	int nWidth = ((rcEdge.right - rcEdge.left)+(rcEdge.right - rcEdge.left)%10)/10;
	rcEdge.right = rcEdge.left + nWidth;

	for( int i=0; i<10; i++)
	{
		if( i != 0)
		{
			rcEdge.left = rcEdge.right;
			rcEdge.right = rcEdge.left + nWidth;
		}
		KControlDecorator::DrawEdge( hdc, &rcEdge, prcClip, FALSE, 1);
	}

	// DrawImage
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_ANGER_L, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + m_sizeWindow.cx-KControlDecorator::GetSize(KControlDecorator::RES_ANGER_R).cx, m_ptWindow.y, KControlDecorator::RES_ANGER_R, prcClip, 0);
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + (m_sizeWindow.cx/2)-(KControlDecorator::GetSize(KControlDecorator::RES_ANGER_C).cx/2), m_ptWindow.y, KControlDecorator::RES_ANGER_C, prcClip, 0);

	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::TRANSFORM))
		return;

	DrawNumber( hdc, rcTemp);


}

void CAnger::DrawNumber( HDC hdc, RECT rc)
{
	RECT rcTemp = rc;
	rcTemp.top +=2;

	int num=-1;
	for( int i=3; i>=0; i--)
	{
		if( KGameSys::IsTransformStep( i))
		{
			num = i+1;
			break; 
		}
	}


	// 변신 단계에 맞는 글자색과 툴팁 설정
	DWORD dwColor;
	switch( num)
	{
		case 1:
			{
				dwColor = RGB( 209, 209, 209);
				m_pProgressXP->SetTip( KMsg::Get( 679)); // ( sys 679 "새끼 둔갑 가능")
			} break;
		case 2:
			{
				dwColor = RGB( 255, 255, 255);
				m_pProgressXP->SetTip( KMsg::Get( 680)); // ( sys 680 "성체 둔갑 가능")
			} break;
		case 3:
			{
				dwColor = RGB( 255, 255, 150);	
				m_pProgressXP->SetTip( KMsg::Get( 681)); // ( sys 681 "신수 둔갑 가능")
			} break;
		case 4:
			{
				dwColor = RGB( 255, 255, 10);
				m_pProgressXP->SetTip( KMsg::Get( 682)); // ( sys 682 "신수 둔갑 가능")
			} break;
		default:
			{
				num = 0;
				dwColor = RGB( 128, 128, 128);
				m_pProgressXP->SetTip( KMsg::Get( 678)); // ( sys 678 "둔갑 불가능")
			} break;
	}
		
	char szNum[3] = {0,};
	sprintf( szNum, "%d", num);
    
	int bk = SetBkMode( hdc, TRANSPARENT);
	COLORREF color = SetTextColor( hdc, RGB( 255, 255, 255));
	SelectFont( hdc, m_hFont);	

	color = SetTextColor( hdc, dwColor);
	Control::DrawText( hdc, szNum, strlen( szNum), &rcTemp, DT_CENTER);

	SetTextColor( hdc, color);	
	SetBkMode( hdc, bk);

}

void CAnger::OnPaint()
{	
	if( KCommand::m_bShowWorldMap)
		return;


	CMovableControl::OnPaint();
}

void CAnger::OnMouseLeave(POINT pt, WPARAM wParam)
{
	KGameSys::SetToolTip( "");

	m_pProgressXP->OnMouseLeave( pt, wParam);
}

void CAnger::OnMouseMove(POINT pt, WPARAM wParam)
{
	if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::TRANSFORM))
		return;

	m_pProgressXP->OnMouseMove( pt, wParam);
}

//
// CPileSkillBar
//
CPileSkillBar::CPileSkillBar()
{
	int nInfoWidth = 250;
	int nInfoHeight = 20;

	m_sizeWindow.cx = nInfoWidth + KControlDecorator::GetSize(KControlDecorator::RES_RILESKILLBAR_R).cx;
	m_sizeWindow.cy = nInfoHeight + KControlDecorator::GetSize(KControlDecorator::RES_RILESKILLBAR_R).cy;

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, 0, (m_sizeWindow.cy - nInfoHeight) / 2);

	m_fMaxTime = 0.0f;
	m_nCount = 0;
	m_byShowEffectBar = 0;
	m_nEffectBarCount = 0;
}

CPileSkillBar::~CPileSkillBar()
{
	SAFE_DELETE( m_pProgress);
	DeleteObject( m_hFont);
	m_pTexture->Release();
}

void CPileSkillBar::Create()
{
	SetPosition( "Pileskillbar", 0, 0);

	m_ptWindow.x = KWindowCollector::GetViewWidth()/2 - m_sizeWindow.cx/2 +10;
	m_ptWindow.y = KWindowCollector::GetViewHeight()/2 + 60;

	m_dwBackgroundColor = 0;
	if( !CMovableControl::Create())
		return;

	RECT rcProgress = { 
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top,
			m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + m_sizeWindow.cx-10-KControlDecorator::GetSize(KControlDecorator::RES_RILESKILLBAR_R).cx,
			m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top + LAYOUT_BAR_HEIGHT };

		m_pProgress = new CProgress;
		m_pProgress->m_nColor = RGB( 0, 100, 255);
		m_pProgress->m_nBrush = CProgress::MPIMG;
		m_pProgress->Create( this, &rcProgress);

		m_hFont = (HFONT) CreateFont( Control::CodePageToLanguage(KGameSys::m_nACP), 15);

		m_bDisabled = TRUE;
		m_nStyle = DONTMOVE;
		m_bHide = TRUE;

		XSystem::SetPath(0,"Data\\HyperText\\");
		m_pTexture = CTexture::Load("pilebar.GTX", CTexture::NO_MIPMAP);

		InvalidateRect();
}

void CPileSkillBar::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( KCommand::m_bShowWorldMap)
		return;

	RECT rcEdge;
	rcEdge.left = m_pProgress->m_ptWindow.x-3;
	rcEdge.top = m_pProgress->m_ptWindow.y-3;
	rcEdge.right = m_pProgress->m_ptWindow.x+m_pProgress->m_sizeWindow.cx+3;
	rcEdge.bottom = m_pProgress->m_ptWindow.y+m_pProgress->m_sizeWindow.cy+3;

	KControlDecorator::DrawEdge( hdc, &rcEdge, prcClip, FALSE, 1);

	CControl::OnPaint( hdc, prcClip);

	int nDraw_X = (m_pProgress->m_ptWindow.x+m_pProgress->m_sizeWindow.cx+3);

	KControlDecorator::DrawBitmap( hdc, nDraw_X-5, m_ptWindow.y+6, KControlDecorator::RES_RILESKILLBAR_R, prcClip, 0);

	RECT rcTemp = *prcClip;
	rcTemp.top = m_ptWindow.y+6;
	rcTemp.left = nDraw_X;

	DrawNumber( hdc, rcTemp);
}

void CPileSkillBar::OnPaint()
{	
	if( KCommand::m_bShowWorldMap)
		return;

	CMovableControl::OnPaint();

	if( m_byShowEffectBar == 1)
	{
		if( GetTickCount() - m_nEffectBarTime > 50)
		{
			m_nEffectBarCount += 1;
			m_nEffectBarTime = GetTickCount();
		}

		FillRectWithD3D( (float)m_pProgress->m_ptWindow.x-(float)m_nEffectBarCount*0.4f,
			(float)m_pProgress->m_ptWindow.y-(float)m_nEffectBarCount*0.4f,
			(float)m_pProgress->m_ptWindow.x+m_pProgress->m_sizeWindow.cx,
			(float)m_pProgress->m_ptWindow.y+m_pProgress->m_sizeWindow.cy+(float)m_nEffectBarCount*0.4f,
			D3DCOLOR_ARGB( 250-(m_nEffectBarCount*50), 255, 255, 255),
			m_pTexture->m_pTexture,
			0);

		if( m_nEffectBarCount >= 5)
		{
			m_nEffectBarCount = 0;
			m_byShowEffectBar = 2;
		}
	}
}

void CPileSkillBar::SetPileSkillTime( float fTime)
{
	m_nTime = GetTickCount();
	m_fMaxTime = fTime;
	m_nCount = 0;

	m_nEffectBarCount = 0;
	m_byShowEffectBar = 0;

	if( CGame_Character::m_Master->m_pMacroSkill->m_nSkillAction == 73)
		KGameSys::AddInfoMessage( KMsg::Get( 2257), TEXTCOLOR_BLUE); // ( sys 2257 "화염구를 준비중 입니다.")
	else
		KGameSys::AddInfoMessage( KMsg::Get( 744), TEXTCOLOR_BLUE); // ( sys 744 "모아서쏘기를 준비중 입니다.")

	HidePileSkillBar( FALSE);
}

void CPileSkillBar::HidePileSkillBar( BOOL bHide)
{
	if( m_bHide != bHide)
	{
		if( bHide)
			m_pProgress->m_fProgress = 0.0f;		

		InvalidateRect();
		m_bHide = bHide;
	}
}

void CPileSkillBar::DrawPileSkillBar()
{
	float fProgress = (float)(GetTickCount() - m_nTime);
	if( fProgress > m_fMaxTime)
		fProgress = m_fMaxTime;
	else if( fProgress < 0.0f)
	{
		fProgress = 0.0f;
		m_nTime = GetTickCount();
	}

	m_pProgress->m_fProgress = (fProgress / m_fMaxTime);

	if( CGame_Character::m_Master)
	{
		if( CGame_Character::m_Master->m_JobNo == PC_ARCHER && CGame_Character::m_Master->m_bSkillNo == 16)
		{
			int nCount = m_nCount;

			// 모아서 쏘기
			if( KGameSys::ChkCountryCode( KGameSys::KOR))
			{
				if( fProgress >= 1000 && fProgress < 1700)			m_nCount = 1;
				else if( fProgress >= 1700 && fProgress < 2200)		m_nCount = 2;
				else if( fProgress >= 2200 && fProgress < 2500)		m_nCount = 3;
				else if( fProgress >= 2500 && fProgress < 2800)		m_nCount = 4;
				else if( fProgress >= 2800)							m_nCount = 5;
			}
			else
			{
				if( fProgress >= 1000 && fProgress < 1700)			m_nCount = 1;
				else if( fProgress >= 1700 && fProgress < 2300)		m_nCount = 2;
				else if( fProgress >= 2300 && fProgress < 2800)		m_nCount = 3;
				else if( fProgress >= 2800 && fProgress < 3300)		m_nCount = 4;
				else if( fProgress >= 3300)							m_nCount = 5;
			}

			if( m_nCount==5 && m_byShowEffectBar == 0)
			{
				m_byShowEffectBar = 1;
				m_nEffectBarTime = GetTickCount();
			}
		}
	}

	InvalidateRect();
}

void CPileSkillBar::DrawNumber( HDC hdc, RECT rc)
{
	RECT rcTemp = rc;

	rcTemp.top += 4;
	rcTemp.left -= 2;

	char szNum[3] = {0,};
	sprintf( szNum, "%d", m_nCount);

	DWORD dwColor = RGB( 255, 255, 255);
	if( m_nCount == 1)			dwColor = RGB( 255, 255, 255);
	else if( m_nCount == 2)		dwColor = RGB( 255, 200, 200);
	else if( m_nCount == 3)		dwColor = RGB( 255, 130, 130);
	else if( m_nCount == 4)		dwColor = RGB( 255, 70, 70);
	else if( m_nCount == 5)		dwColor = RGB( 255, 0, 0);

	int bk = SetBkMode( hdc, TRANSPARENT);
	COLORREF color = SetTextColor( hdc, RGB( 255, 255, 255));
	SelectFont( hdc, m_hFont);

	color = SetTextColor( hdc, dwColor);
	Control::DrawText( hdc, szNum, strlen( szNum), &rcTemp, DT_CENTER);

	SetTextColor( hdc, color);
	SetBkMode( hdc, bk);
}

int CPileSkillBar::GetPileSkillBarCount()
{
	return m_nCount;
}

// Event

void CEvent::Begin( int nEvent)
{
	if ( Event::m_vSection.size() )
		End();

	m_uiSection = 0;
	m_bEventActive = TRUE;

	if( !Event::BuildEvent( nEvent))
		return;

	Event::BeginCamera( m_uiSection);
	
	m_ptWindow.x = ( KWindowCollector::GetViewWidth() - WIDTH) / 2;
	m_ptWindow.y = KWindowCollector::GetViewHeight() - HEIGHT - BORDER;
	m_sizeWindow.cx = WIDTH;
	m_sizeWindow.cy = HEIGHT;

	RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};
	BOOL bRet = CControl::Create( Control::CContext::GetRoot(), &rc, OVERLAPPED);

	if ( Event::GetFadeTime() )
	{
		m_fStartTime = g_fCurrentTime;
		m_fEndTime = Event::GetFadeTime() + m_fStartTime;
		// fade in
		m_bChkFade = 1;
	}

	CreateDC();
	InvalidateRect();
}

void CEvent::End()
{
	int nEvent = 0;
	if ( m_uiSection )
	{
		nEvent = Event::m_vSection[Event::m_vSection.size() - 1].m_nNextEvent;
	}
	m_bEventActive = FALSE;
	m_uiSection = 0;
	Destroy();
	Event::m_vSection.clear();
	if ( nEvent )
		CEvent::Begin(nEvent);
	else
		KCamera::SetCameraAnimation(0);
}

void CEvent::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( m_uiSection >= 0 && m_uiSection < Event::m_vSection.size())
	{
		int x = 0;
		int y = 0;

		RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

        // 폰트와 컬러 백그라운드 모드를 설정한다.
		HFONT hFont = SelectFont( hdc, KControlDecorator::m_hEventFont);
		COLORREF nColor = SetTextColor(hdc, RGB( 255, 255, 255 ));
		int nBkMode = SetBkMode( hdc, TRANSPARENT);

        // 이벤트 글씨를 출력한다.
		std::string& rStr = Event::m_vSection[ m_uiSection].m_strLine;
		RECT rcText;
		if( IntersectRect( &rcText, &rc, prcClip)){

			int nWidth = rcText.right - rcText.left;
			int nAcc = 0;
			int nLen = 0;
			LPCSTR pBegin = rStr.c_str();
			LPCSTR pCur = pBegin;
			
			int nCodePage = KGameSys::m_nACP;

			while( *pCur)
			{
				int nSize = KControlDecorator::EVENTFONTHEIGHT + 2 ;

				BOOL bDouble = Control::IsDBCSLeadByteEx( nCodePage, *pCur);
				if( !bDouble)
					nSize /= 2;

				if( ( nSize + nAcc + x) > nWidth) {
					Control::TextOut( hdc, x + m_ptWindow.x, y + m_ptWindow.y, pBegin, nLen);
					nAcc = 0;
					nLen = 0;
					pBegin = pCur;

					y += KControlDecorator::EVENTFONTHEIGHT + VGAP + 2;
					x = HGAP;
				}

				nAcc += nSize;

				if( bDouble){
					pCur += 2;
					nLen += 2;
				} else {
					pCur++;
					nLen++;
				}
			}
		
			if( strlen( pBegin) > 0)
				Control::TextOut( hdc, x + m_ptWindow.x, y + m_ptWindow.y, pBegin, strlen( pBegin));
		}

        // 백그라운드모드, 텍스트컬러, 폰트를 다시 설정한다. ?
		SetBkMode( hdc, nBkMode);
		SetTextColor( hdc, nColor);
		SelectFont( hdc, hFont);
	}

	CControl::OnPaint( hdc, prcClip);
}

Control::CDC* CEvent::OnCreateDC()
{
	Control::CDC *pDC = new Control::CDC;
	pDC->Create(this, m_ptWindow, m_sizeWindow, 0, RGB( 0, 0, 0));
	return pDC;
}

void CEvent::OnLButtonDown(POINT pt, WPARAM wParam)
{
	m_uiSection++;
	if( m_uiSection >= 0 && m_uiSection < Event::m_vSection.size()){
		m_bChkFade = 0;
		InvalidateRect();
		Event::BeginCamera( m_uiSection);
	}
	else{
		if ( Event::m_vSection[ m_uiSection - 1].m_nFadeTime )
		{
			m_uiSection--;
			if ( m_bChkFade == 0 )
			{
				m_fStartTime = g_fCurrentTime;
				m_fEndTime = Event::m_vSection[m_uiSection].m_nFadeTime + m_fStartTime;
				// fade out
				m_bChkFade = 2;
				InvalidateRect();
				Event::BeginCamera( m_uiSection);
			}
		}
		else
			End();
	}
}

void CEvent::OnPaint()
{

	float fHeight = HEIGHT + BORDER * 2;
	FillRectWithD3D( 
		0, 
		0, 
		( float) KWindowCollector::GetViewWidth(),
		fHeight,
		D3DCOLOR_RGBA( 0, 0, 0, 255));

	FillRectWithD3D( 
		0, 
		( float) KWindowCollector::GetViewHeight() - fHeight, 
		( float) KWindowCollector::GetViewWidth(), 
		( float) KWindowCollector::GetViewHeight(), 
		D3DCOLOR_RGBA( 0, 0, 0, 255));

	if ( m_bChkFade )
	{
		BYTE bAlpha;
		float fValue;
		if ( m_fEndTime > g_fCurrentTime )
			fValue = (m_fEndTime - g_fCurrentTime) / (m_fEndTime - m_fStartTime);
		else
			fValue = 0;

		// fade in
		if ( m_bChkFade == 1 )
		{
			bAlpha = (BYTE) (fValue * 255);
		}
		// fade out
		else if ( m_bChkFade == 2 )
		{
			bAlpha = (BYTE)((1.0 - fValue) * 255);
		}
		FillRectWithD3D( 
			0, 
			fHeight, 
			( float) KWindowCollector::GetViewWidth(), 
			( float) KWindowCollector::GetViewHeight() - fHeight,
			D3DCOLOR_RGBA( 0, 0, 0, bAlpha));
		if ( fValue == 0 )
		{
			if ( m_bChkFade == 2 )
			{
				End();
				return;
			}
			else
				m_bChkFade = 0;
		}
	}
	PaintWithDC();
}

CEvent	g_cEvent;


//
// Filter
//

BOOL CFilter::execFiltering( std::string& line)
{
	std::wstring wsline = AnsiToUnicode( line);

	for( StringVec::iterator it = m_stlData.begin(); it != m_stlData.end(); ++it)
	{	
		std::wstring& wskey = (*it).m_key;
		int keyloop = 0;
		BOOL bFirstMatch = FALSE;

		for( int lineloop = 0; lineloop < (int)wsline.size(); ++lineloop)
		{
			rescan:
			int a = wsline[ lineloop];
			int b = wskey[ keyloop];
/*			if (iswalpha(a) && iswalpha(b))
			{
				if ('A' <= a && a <= 'Z')
					a = towlower(a);
				if ('A' <= b && b <= 'Z')
					b = towlower(b);
			}*/
			if (a == b && a != '?')	// 일치
			{		
				if( keyloop == wskey.size() - 1)									// 끝까지 왔다 필터링 실행
				{
					line = setMarkEX( wsline, wskey, lineloop);						// 교체
					return TRUE;
				}
				bFirstMatch = TRUE;
				++keyloop;

			}
			else if( bFirstMatch && (IsHangluSyllables( a) || a & 0xff00))
			{
				bFirstMatch = FALSE;
				keyloop = 0;
				goto rescan;
			}
		}
	}

	return FALSE;
}

std::string CFilter::setMarkEX( std::wstring line, std::wstring key, int end)
{
	int keypos = key.size() - 1;
	while( end >= 0)
	{
		if( keypos < 0)
			break;

		if( key[ keypos] == line[ end])
		{
			// 중국은 '*'를 욕설 대처 단어로 한다.
			if( KGameSys::GetClientCountryCode() == 3)
				line[ end] = L'*';
			else
				line[ end] = L'?';
				
			--keypos;
		}
		--end;
	}
	return UnicodeToAnsi( line);
}

std::string CFilter::setMark( std::wstring line, std::wstring key, int end)
{
	std::wstring ChangeKey;
	std::wstring TempRight = line;
	std::wstring TempLeft = line;

	// 랜덤으로 단어를 고르자
	int n = rand()%m_stlData_Change.size();
	int nCount=0;

	for( StringVec::iterator it = m_stlData_Change.begin(); it != m_stlData_Change.end(); ++it)
	{			
		if( n == nCount)
		{
			ChangeKey = (*it).m_key;
			break;
		}
		nCount++;
	}

	int keypos = line.size();
	int index;

	nCount=0;
	// 오른쪽 
	for( index=end+1; index<(int)line.size(); index++)
	{
		TempRight[ nCount] = line[ index];
		nCount++;
	}
	for( index=nCount; index<(int)TempRight.size(); index++)
		TempRight[ index] = L'\0';

	// 왼쪽
	keypos = key.size()-1;
	while( end >= 0)
	{
		if( keypos < 0)
			break;		
	
		if( key[ keypos] == line[ end] && keypos != 0)
		{	
			--keypos;
		}
		else if( key[ keypos] == line[ end] && keypos == 0)
		{
			for( index=0; index<end; index++)			
				TempLeft[ index] = line[ index];
			for( index=end; index<(int)TempLeft.size(); index++)			
				TempLeft[ index] = L'\0';
			break;
		}

		--end;
	}

	// 왼쪽과 오른쪽 합치면서 중간에 대처 단어를 넣자
	std::string strLeft = UnicodeToAnsi( TempLeft);
	std::string strRight = UnicodeToAnsi( TempRight);
	std::string strCenter = UnicodeToAnsi( ChangeKey);

	strLeft += strCenter;
	strLeft += strRight;

	return strLeft;
}

// convert mbcs -> unicode string
std::wstring CFilter::AnsiToUnicode( const std::string& s)
{
	int nWantedSize = MultiByteToWideChar( CP_ACP, 0, s.c_str(), -1, NULL, 0);

	if( (int)buffer.size() < nWantedSize * 2)
		buffer.resize( nWantedSize * 2);
	
	int nRet = MultiByteToWideChar( CP_ACP, MB_PRECOMPOSED, s.c_str(), -1, (wchar_t*) &buffer[ 0], buffer.size());
	if( nRet == 0)
	{
		throw "AnsiToUnicode Transform Fail";
	}

	wchar_t* p = (wchar_t*) &buffer[0];
	return std::wstring( p, p + nRet - 1);
}

// convert unicode -> ansi string
std::string CFilter::UnicodeToAnsi( const std::wstring& ws)
{
	int nWantedSize = WideCharToMultiByte( CP_ACP, 0, ws.c_str(), -1, NULL, 0, NULL, NULL);
	if( (int)buffer.size() < nWantedSize)
		buffer.resize( nWantedSize);
	
	int nRet = WideCharToMultiByte( CP_ACP, 0, ws.c_str(), -1, (char*) &buffer[ 0], buffer.size(), NULL, NULL);
	if( nRet == 0)
	{
		throw "UnicodeToAnsi Transform Fail";
	}

	char* p = (char*) &buffer[0];
	return std::string( p, p + nRet - 1);
}


void CFilter::readKey()
{
	// 욕설(단어)를 가져오자.
	m_stlData.clear();
	std::vector< CDic>().swap( m_stlData);

	char szPath[MAX_PATH+1];
	HANDLE	hFile = INVALID_HANDLE_VALUE;
	BOOL bDecode = TRUE;
	
	if( hFile == INVALID_HANDLE_VALUE)
	{
		if( KGameSys::GetClientCountryCode() == 1)
			wsprintf(szPath, "data\\config\\Dic.dat");
		else if( KGameSys::GetClientCountryCode() == 2)
			wsprintf(szPath, "data\\config\\Dic-e.dat");
		else if( KGameSys::GetClientCountryCode() == 3)
			wsprintf(szPath, "data\\config\\Dic-c.dat");

		hFile = CreateFile( szPath, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, 0);
		if (hFile == INVALID_HANDLE_VALUE)
			return;
	}

	DWORD size = GetFileSize(hFile, NULL);
	char *buffer = (char *) _alloca(size);
	DWORD dwRead;
	ReadFile(hFile, buffer, size, &dwRead, NULL);
	CloseHandle(hFile);

	if( bDecode)
		Decode( KAL_CONFIG_DECODE_NUMBER, ( BYTE*) buffer, size);

	while(1)
	{
		char szLine[700]={0,};	
		sscanf( buffer, "%[^\n]", szLine);
		if( strlen(buffer) <= 0) 
			break;
		else
			buffer += strlen( szLine)+1;

		std::string str = szLine;

        str.erase( str.length()-1);
		
		m_stlData.push_back( AnsiToUnicode( str.c_str()));
	}
}

void CFilter::readChangeKey()
{
	// 욕설대처 단어를 가져오자.
	m_stlData_Change.clear();
	std::vector< CDic>().swap( m_stlData_Change);

	char szPath[MAX_PATH+1];
	HANDLE	hFile = INVALID_HANDLE_VALUE;
	BOOL bDecode = TRUE;

	{
		if( hFile == INVALID_HANDLE_VALUE)
		{
			wsprintf(szPath, "data\\config\\Dic_Change.dat");
			hFile = CreateFile( szPath, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, 0);
			if (hFile == INVALID_HANDLE_VALUE)
				return;
		}
	}

	DWORD size = GetFileSize(hFile, NULL);
	char *buffer = (char *) _alloca(size);
	DWORD dwRead;
	ReadFile(hFile, buffer, size, &dwRead, NULL);
	CloseHandle(hFile);

	if( bDecode)
		Decode( KAL_CONFIG_DECODE_NUMBER, ( BYTE*) buffer, size);

	while(1)
	{
		char szLine[MAX_PATH]={0,};	
		sscanf( buffer, "%[^\n]", szLine);
		if( strlen(buffer) <= 0) 
			break;
		else
			buffer += strlen( szLine)+1;

		std::string str = szLine;

        str.erase(str.length()-1);
		m_stlData_Change.push_back( AnsiToUnicode( str.c_str()));
	}
}



void CFilter::FilterTest( std::string& line)
{
	static std::string buffer;
	buffer = line;		

	//if( KGameSys::m_nACP == 1252)
	//	return;

	process( buffer);

	char* szTemp = (char*)buffer.c_str();
	// 글에 한계가 있다 한계를 넘어선 뒤는 지우자.(한계는 위에서 설정하자)
	int nIndex=0, nCount=0;
	if( buffer.length() > MAX_MESSAGE_LENGTH)
	{			
		while(1)
		{
			if( nIndex == MAX_MESSAGE_LENGTH)
				break;	
			
			if( Control::IsDBCSLeadByte( *szTemp))
				nCount++;
			else 			
				nCount = 0;					

			szTemp++;
			nIndex++;
		}
	}
	if( buffer.length() > MAX_MESSAGE_LENGTH)
		buffer.erase( MAX_MESSAGE_LENGTH-(nCount%2), buffer.length());

	line = buffer;
}

char* CFilter::FilterTest( LPCTSTR line)
{	
	static std::string buffer;
	buffer = line;

//	if( KGameSys::m_nACP == 1252)
//		return (char*)buffer.c_str();

	process( buffer);

	line = buffer.c_str();
	int nIndex=0, nCount=0;
	if( buffer.length() > MAX_MESSAGE_LENGTH)
	{			
		while(1)
		{
			if( nIndex == MAX_MESSAGE_LENGTH)
				break;	
			
			if( Control::IsDBCSLeadByte( *line))
				nCount++;
			else 			
				nCount = 0;					

			line++;
			nIndex++;
		}
	}
	if( buffer.length() > MAX_MESSAGE_LENGTH)
		buffer.erase( MAX_MESSAGE_LENGTH-(nCount%2), buffer.length());

	return (char*)buffer.c_str();
}

CFilter	g_cFilter;
