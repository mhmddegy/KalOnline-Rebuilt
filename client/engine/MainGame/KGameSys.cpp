#include "StdAfx.h"
#include "kgamesys.h"
#include "kgamesysex.h"
#include "kInterface00.h"
#include "kInterface01.h"
#include "kInterface02.h"
#include "kInterface03.h"
#include "Ksocket.h"

#include "lisp.h"
#include "Editor.h"
#include "CControlEX.h"
#include "KControl.h"
#include "HyperElement.h"
#include "Control.h"

#include "GameData/GameUser.h"
#include "GameData/GameMonster.h"
#include "GameData/GameItem.h"
#include "GameData/GameNPC.h"
#include "GameData/GameEffect.h"

#include "utility.h"
#include "roam.h"
#include "mmap.h"
#include "../common/common.h"
#include "D3DFramework/d3dres.h"
#include "SunLight.h"
#include "GameData/GameEnv.h"
#include "D3DFramework/d3dfont.h"
#include "XSound.h"
#include "MapEditor.h"
#include "EffectEditor.h"
#include "kinterface03.h"


#include <shellapi.h>

#ifdef _DEBUG
#include "xobjectdb.h"
#endif

#include "main.h"
#include "Misc.h"

#define CANNON_MAX_LENGTH_BEKHO 1300.0f
#define CANNON_MIN_LENGTH_BEKHO 150.0f

#define CANNON_MAX_LENGTH_CHUNGYOUNG 1600.0f
#define CANNON_MIN_LENGTH_CHUNGYOUNG 300.0f

#define CANNON_MAX_LENGTH_JOOJAK 1400.0f
#define CANNON_MIN_LENGTH_JOOJAK 100.0f

using namespace Control;
using namespace CControlEx;
using namespace KGameSys;
using HyperElement::CElement;
using HyperElement::CPosition;
using HyperElement::CList;
using HyperElement::CPage;
using HyperElement::CWord;
using HyperElement::CLabel;
using HyperElement::CBackground;

bool KUset_bMsgAccept[3]={true,true,true};


// #0111
int  g_nPay;
bool g_bMoney;  


namespace KUserHelper
{
	typedef std::vector< LPCTSTR> t_Histroy;
	t_Histroy m_Histroy;

	enum {
		MAX_LEN = 128,
		MAX_HISTROY = 5,
	};
	int m_nCur = -1;

	void AddHistroy( LPCTSTR pStr) {
		for( t_Histroy::iterator it = m_Histroy.begin(); it != m_Histroy.end(); ++it) {
			LPCTSTR name = *it;
			if( strcmp( pStr, name) == 0)
			{
				m_nCur = it - m_Histroy.begin();
				return;
			}
		}

		LPTSTR p = new (CMemoryPool< MAX_LEN * sizeof( TCHAR)>::Alloc()) TCHAR[ MAX_LEN];
		
		strncpy( p, pStr, MAX_LEN-1);
		m_Histroy.push_back( p);

		if( m_Histroy.size() > MAX_HISTROY) {
			CMemoryPool< MAX_LEN * sizeof( TCHAR)>::Free( ( void*) m_Histroy[ 0]);
			m_Histroy[ 0] = 0;
			m_Histroy.erase( m_Histroy.begin(), m_Histroy.begin() + 1);
		}

		m_nCur = m_Histroy.size() - 1;
	}

	LPCTSTR GetHistroy() {
		if( m_nCur == -1)
			return NULL;

		int nRet = m_nCur;
		m_nCur--;
		if( m_nCur < 0)
			m_nCur = m_Histroy.size() - 1;

		return m_Histroy[ nRet];
	}

	void ClearHistroy() {
		for( t_Histroy::iterator it = m_Histroy.begin(); it != m_Histroy.end(); ++it)
			CMemoryPool< MAX_LEN * sizeof( TCHAR)>::Free( (void*) *it);

		m_Histroy.clear();
		m_nCur = -1;
	}
};

namespace
{
	constexpr DWORD BattleDamageLifetime = 1050;
	constexpr DWORD BattleDamageFadeStart = 550;
	constexpr size_t MaxBattleDamageIndicators = 24;
	constexpr int BattleDamageLanes = 3;
	constexpr float BattleDamageHeadClearance = 50.0f;

	struct BattleDamageIndicator
	{
		D3DXVECTOR3 position;
		DWORD targetId;
		DWORD started;
		DWORD color;
		int lane;
		char text[16];
	};

	std::vector<BattleDamageIndicator> battleDamage;
	LPDIRECT3DSTATEBLOCK9 playerVitalsDrawState = nullptr;
	LPDIRECT3DSTATEBLOCK9 playerVitalsSavedState = nullptr;

	bool ShowOverheadHud()
	{
		return KGameSys::InGamePlay() && !KCommand::m_bHideUI &&
			!KCommand::m_bHideModel && !KCommand::m_bShowWorldMap;
	}

	D3DXVECTOR3 GetOverheadAnchor(CGameTarget& target)
	{
		D3DXVECTOR3 position = target.m_pKMacroBone
			? *target.GetEffectBoneTranslation(EFFECTBONE_HEAD)
			: target.m_vPosi + D3DXVECTOR3(0.0f, 18.0f, 0.0f);
		position.y += 3.0f;
		if (target.m_pKMacroCode)
			position.y += target.m_pKMacroCode->scale[1];
		return position;
	}

	bool ProjectOverhead(const D3DXVECTOR3& position, D3DXVECTOR3& screen)
	{
		D3DXVECTOR4 clip;
		D3DXVec3Transform(&clip, &position, &XSystem::m_mViewProj);
		if (!(clip.w > 0.0f && clip.z > 0.0f && clip.z < clip.w &&
			fabsf(clip.x) < clip.w && fabsf(clip.y) < clip.w))
			return false;

		screen.x = (1.0f + clip.x / clip.w) * (KWindowCollector::GetViewWidth() * 0.5f);
		screen.y = (1.0f - clip.y / clip.w) * (KWindowCollector::GetViewHeight() * 0.5f);
		screen.z = clip.z / clip.w;
		return true;
	}

	void ExpireBattleDamage(DWORD now)
	{
		battleDamage.erase(std::remove_if(battleDamage.begin(), battleDamage.end(),
			[now](const BattleDamageIndicator& hit) { return now - hit.started >= BattleDamageLifetime; }),
			battleDamage.end());
	}

	void QueueBattleIndicator(CGameTarget& target, const char* text, DWORD color)
	{
		if (!KGameSys::InGamePlay() || (target.m_byKind != CK_PLAYER && target.m_byKind != CK_MONSTER))
			return;

		const DWORD now = GetTickCount();
		ExpireBattleDamage(now);

		auto oldest = battleDamage.end();
		bool used[BattleDamageLanes] = {};
		for (auto it = battleDamage.begin(); it != battleDamage.end(); ++it)
		{
			if (it->targetId != target.m_CharaterID)
				continue;
			used[it->lane] = true;
			if (oldest == battleDamage.end())
				oldest = it;
		}

		int lane = 0;
		while (lane < BattleDamageLanes && used[lane])
			++lane;
		if (lane == BattleDamageLanes)
		{
			lane = oldest->lane;
			battleDamage.erase(oldest);
		}
		if (battleDamage.size() >= MaxBattleDamageIndicators)
			battleDamage.erase(battleDamage.begin());

		BattleDamageIndicator hit;
		// Keep the impact position valid if the target dies or leaves the scene.
		hit.position = GetOverheadAnchor(target);
		hit.targetId = target.m_CharaterID;
		hit.started = now;
		hit.lane = lane;
		hit.color = color;
		strcpy_s(hit.text, text);
		battleDamage.push_back(hit);
	}

	void AddBattleDamage(CGameTarget& target, int damage, DWORD attackerId, bool critical)
	{
		if (damage <= 0)
			return;

		const auto* player = CGame_Character::m_Master;
		DWORD color = 0x00EBD6B4;
		if (critical)
			color = 0x00FFA430;
		else if (&target == player)
			color = 0x00FF8378;
		else if (player && attackerId == player->m_CharaterID)
			color = 0x00FFD082;

		char text[16];
		sprintf_s(text, "%d", damage);
		QueueBattleIndicator(target, text, color);
	}

	void AddBattleRecovery(CGameTarget& target, int previousHP, int currentHP)
	{
		if (target.m_iDie || previousHP <= 0 || currentHP <= previousHP)
			return;

		char text[16];
		sprintf_s(text, "+%d", currentHP - previousHP);
		QueueBattleIndicator(target, text, 0x008DE091);
	}
}

void KGameSys::ShowAttackAvoided(int targetId, bool blocked)
{
	CGameTarget* target = CGame_Character::FindCharacter(targetId);
	if (!target || target->m_iDie)
		return;

	const char* text = "Miss";
	if (blocked)
		text = "Block";
	else if (target == CGame_Character::m_Master)
		text = "Dodge";
	QueueBattleIndicator(*target, text, 0x00D3DBE7);
}

void KGameSys::DrawBattleDamage(CD3DFont* font)
{
	const DWORD now = GetTickCount();
	ExpireBattleDamage(now);
	if (!font || battleDamage.empty() || !ShowOverheadHud())
		return;
	const float sideOffset[BattleDamageLanes] = { 0.0f, -12.0f, 12.0f };

	for (const auto& hit : battleDamage)
	{
		D3DXVECTOR3 screen;
		if (!ProjectOverhead(hit.position, screen))
			continue;

		const DWORD age = now - hit.started;
		const float progress = static_cast<float>(age) / BattleDamageLifetime;
		const float rise = 30.0f * progress * (2.0f - progress);
		const DWORD alpha = age <= BattleDamageFadeStart ? 255 :
			255 * (BattleDamageLifetime - age) / (BattleDamageLifetime - BattleDamageFadeStart);

		SIZE size;
		if (FAILED(font->GetTextExtent(hit.text, &size)))
			continue;
		const float x = floorf(screen.x - size.cx * 0.5f + sideOffset[hit.lane]);
		const float y = floorf(screen.y - size.cy - BattleDamageHeadClearance - hit.lane * 15.0f - rise);
		font->DrawText(x + 1.0f, y + 1.0f, D3DCOLOR_ARGB(alpha, 24, 12, 8), hit.text, 0, screen.z);
		font->DrawText(x, y, (alpha << 24) | hit.color, hit.text, 0, screen.z);
	}
}

void KGameSys::InvalidatePlayerVitalsDeviceObjects()
{
	SAFE_RELEASE(playerVitalsDrawState);
	SAFE_RELEASE(playerVitalsSavedState);
}

void KGameSys::RestorePlayerVitalsDeviceObjects()
{
	InvalidatePlayerVitalsDeviceObjects();

	auto* device = XSystem::m_pDevice;
	for (auto* state : { &playerVitalsDrawState, &playerVitalsSavedState })
	{
		if (FAILED(device->BeginStateBlock()))
			break;

		device->SetVertexShader(nullptr);
		device->SetPixelShader(nullptr);
		device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
		device->SetStreamSource(0, nullptr, 0, 0);
		device->SetRenderState(D3DRS_ZENABLE, FALSE);
		device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
		device->SetRenderState(D3DRS_FOGENABLE, FALSE);
		device->SetRenderState(D3DRS_LIGHTING, FALSE);
		device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
		device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
		device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
		device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		device->SetRenderState(D3DRS_COLORWRITEENABLE,
			D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA);
		device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
		device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
		device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		if (FAILED(device->EndStateBlock(state)))
			break;
	}
}

void KGameSys::DrawPlayerVitals()
{
	CGameTarget* player = CGame_Character::m_Master;
	if (!playerVitalsDrawState || !playerVitalsSavedState || !ShowOverheadHud() ||
		!player || player->m_nFrameNumber != XSystem::m_nFrameNumber)
		return;

	D3DXVECTOR3 screen;
	if (!ProjectOverhead(GetOverheadAnchor(*player), screen))
		return;

	constexpr float barWidth = 66.0f;
	constexpr float trackHeight = 5.0f;
	const float x = floorf(screen.x - barWidth * 0.5f) - 0.5f;
	const float y = floorf(screen.y - 30.0f) - 0.5f;

	struct Vertex { float x, y, z, rhw; DWORD color; };
	Vertex vertices[54];
	UINT count = 0;
	const auto append = [&](float left, float top, float right, float bottom, DWORD color)
	{
		const Vertex topLeft = { left, top, 0.0f, 1.0f, color };
		const Vertex topRight = { right, top, 0.0f, 1.0f, color };
		const Vertex bottomLeft = { left, bottom, 0.0f, 1.0f, color };
		const Vertex bottomRight = { right, bottom, 0.0f, 1.0f, color };
		vertices[count++] = topLeft;
		vertices[count++] = bottomLeft;
		vertices[count++] = topRight;
		vertices[count++] = topRight;
		vertices[count++] = bottomLeft;
		vertices[count++] = bottomRight;
	};

	append(x, y, x + barWidth, y + 13.0f, 0xFF151115);
	const struct { int current, maximum; DWORD track, fill, highlight, shade; } bars[] =
	{
		{ m_nHP, m_nMaxHP, 0xFF37131A, 0xFFA72532, 0xFFCE4855, 0xFF710F19 },
		{ m_nMP, m_nMaxMP, 0xFF121D38, 0xFF284BAC, 0xFF526FCC, 0xFF162F80 }
	};
	float top = y + 1.0f;
	for (const auto& bar : bars)
	{
		const float left = x + 1.0f;
		append(left, top, x + barWidth - 1.0f, top + trackHeight, bar.track);
		if (bar.current > 0 && bar.maximum > 0)
		{
			const float ratio = static_cast<float>(min(bar.current, bar.maximum)) / bar.maximum;
			const float right = left + max(1.0f, floorf((barWidth - 2.0f) * ratio));
			append(left, top, right, top + 1.0f, bar.highlight);
			append(left, top + 1.0f, right, top + trackHeight - 1.0f, bar.fill);
			append(left, top + trackHeight - 1.0f, right, top + trackHeight, bar.shade);
		}
		top += trackHeight + 1.0f;
	}

	if (FAILED(playerVitalsSavedState->Capture()))
		return;
	if (SUCCEEDED(playerVitalsDrawState->Apply()))
	{
#ifdef _USE_DRAWPRIMITIVEUP
		XSystem::m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLELIST, count / 3, vertices, sizeof(Vertex));
#else
		DrawPrimitiveUPTest(D3DPT_TRIANGLELIST, count / 3, vertices, sizeof(Vertex), count * sizeof(Vertex));
#endif
	}
	playerVitalsSavedState->Apply();
}

void DestroyCreatures() 
{
	battleDamage.clear();
	CGame_Character::Destroy();
	CGame_Item::Destroy();
}

HyperElement::CElement* KHyperView::FindElement( LPCSTR szName) 
{
	if( m_pRoot)
	{
		return m_pRoot->FindElement( szName);
	}
	return NULL;
}

#ifdef _DEBUG
template< typename T>
void DrawLine( T x0, T y0, T x1, T y1, DWORD color)
{
	typedef struct _t {
		D3DXVECTOR3 v;
		float rhw;
		DWORD diffuse;
	} vertex;

	static vertex v[2];

	v[0].v.x = float(x0);
	v[0].v.y = float(y0);
	v[0].v.z = 0.f;
	v[1].v.x = float(x1);
	v[1].v.y = float(y1);
	v[1].v.z = 0.f;
	v[0].diffuse = v[1].diffuse = color;
	v[0].rhw = v[1].rhw = 1.0f;

	XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW | D3DFVF_DIFFUSE);

#ifdef _USE_DRAWPRIMITIVEUP
	XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_LINELIST, 1, v, sizeof( vertex));
#else
	DrawPrimitiveUPTest( D3DPT_LINELIST, 1, v, sizeof( vertex), 2 * sizeof( v));
#endif
}

#endif


/**
 *  d3d 화면에 특정 텍스처를 그린다.
 * \param left 영역 왼쪽
 * \param top 영역 위
 * \param right 영역 오른쪽
 * \param bottom 영역 아래
 * \param color 알파값
 * \param pTexture 텍스처 주소
 * \param fRotation 회전값
 */
void FillRectWithD3D( float left, float top, float right, float bottom, DWORD color, PDIRECT3DTEXTURE9 pTexture, float fRotation, bool t_)
{
	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
	XSystem::m_pDevice->SetTexture( 0 , pTexture);

	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

    // 선형 합성
	XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);

    // 텍스처 액터 설정    
    XSystem::m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR,
                                       (g_bOverBright ? ((color & 0x00FEFEFE) >> 1) | (color & 0xFF000000) : color));

	D3DXMATRIX mTransform;
	if( fRotation != 0.0f) {
		D3DXMATRIX mToOrigin, mRotation, mToLoc;
		D3DXMatrixRotationZ( &mRotation, fRotation);
		D3DXMatrixTranslation( &mToOrigin, -(left+right)/2, -(bottom+top)/2, 0);
		D3DXMatrixTranslation( &mToLoc, (left+right)/2, (bottom+top)/2, 0);

		D3DXMatrixMultiply( &mTransform, &mToOrigin, &mRotation);
		D3DXMatrixMultiply( &mTransform, &mTransform, &mToLoc);
	}

	if( pTexture)
    {
        // 텍스처 0번 설정
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);      // 컬러값 연산에 arg1으로 설정한다.
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );         // arg1은 텍스처 값이다.

        if (!t_)
        {
            XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);    // 알파값 연산에 모둘레이트로 한다
            XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);      // arg1에 텍스처를 설정한다.
            XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);      // arg2에 TFactor로 설정한다.
        }
        else
        {
            XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);  // 알파값 연산에 arg1으로 설정한다.
            XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);      // arg1에 텍스처의 알파를 사용한다.
        }

		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_TEXCOORDINDEX, 0);

        if (t_)
        {
            // 텍스처 1번 설정
		    XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		    XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG1, D3DTA_CURRENT);        

		    XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG2, D3DTA_TFACTOR);

		    XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
		    XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);

		    XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
        }

		if( fRotation == 0.0f)
		{
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);

			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_ANISOTROPIC);
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
		}
		else
		{
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
		}

		typedef struct { D3DXVECTOR3 vPos; float w, u, v; } RHWUV;

		RHWUV v[ 4] = { 
			{ D3DXVECTOR3( left-0.5f,	bottom-0.5f,	0.9f), 1.0f, 0, 1},
			{ D3DXVECTOR3( left-0.5f,	top-0.5f,		0.9f), 1.0f, 0, 0},
			{ D3DXVECTOR3( right-0.5f,	bottom-0.5f,	0.9f), 1.0f, 1, 1},
			{ D3DXVECTOR3( right-0.5f,	top-0.5f,		0.9f), 1.0f, 1, 0} };

		if( fRotation != 0.0f)
			for( int i = 0 ; i < 4; ++i) 
				D3DXVec3TransformCoord( &v[ i].vPos, &v[ i].vPos, &mTransform);

		XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW | D3DFVF_TEX1);

#ifdef _USE_DRAWPRIMITIVEUP        
		XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHWUV));
#else        
		DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHWUV), 4 * sizeof(RHWUV));
#endif

		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);

	}else{ // 이미지가 없을 때
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

		typedef struct { D3DXVECTOR3 vPos; float w; } RHW;

		RHW v[ 4] = {
			D3DXVECTOR3( left-0.5f,		bottom-0.5f,	0.9f), 1.0f,
			D3DXVECTOR3( left-0.5f,		top-0.5f,		0.9f), 1.0f,
			D3DXVECTOR3( right-0.5f,	bottom-0.5f,	0.9f), 1.0f,
			D3DXVECTOR3( right-0.5f,	top-0.5f,		0.9f), 1.0f};

		if( fRotation != 0.0f)
			for( int i = 0 ; i < 4; ++i) 
				D3DXVec3TransformCoord( &v[ i].vPos, &v[ i].vPos, &mTransform);
			
		XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW);

#ifdef _USE_DRAWPRIMITIVEUP
		    XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHW));
#else        
		    DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHW), 4 * sizeof( RHW));
#endif
	}

    // 원래대로 복구
	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
}

void Render2D( int nX, int nY, int nWidth, int nHeight, PDIRECT3DTEXTURE9 pTexture, DWORD clr )
{
	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE );
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
	XSystem::m_pDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA );
	XSystem::m_pDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
	XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
	XSystem::m_pDevice->SetRenderState( D3DRS_TEXTUREFACTOR,
		( g_bOverBright ? ( ( clr & 0x00FEFEFE ) >> 1 ) | ( clr & 0xFF000000 ) : clr ) );

	if ( pTexture != NULL )
	{
		XSystem::m_pDevice->SetTexture( 0 , pTexture );

		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1 );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1 );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);		
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_TEXCOORDINDEX, 0 );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_MODULATE );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG1, D3DTA_CURRENT );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG2, D3DTA_TFACTOR );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_MODULATE );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG1, D3DTA_CURRENT );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG2, D3DTA_TFACTOR );

		// D3DTEXF_LINEAR보간 해야함 D3DTEXF_POINT필요할 시 선택적으로 -_- 아놔 이것 떔에 30분 삽질
		// 래스터라이즈화에서 문제가 생길 수 있는거 같음
// 		XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR );
// 		XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR );
// 		XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR );
 		XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );
 		XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );
 		XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_POINT );

		sVertex2D v[ 4 ] =
		{ 
			{ D3DXVECTOR4( nX - 0.5f,				( nY + nHeight ) - 0.5f,	0.9f, 1.f ), 0.f, 1.f },
			{ D3DXVECTOR4( nX - 0.5f,				nY - 0.5f,					0.9f, 1.f ), 0.f, 0.f },
			{ D3DXVECTOR4( ( nX + nWidth ) - 0.5f,	( nY + nHeight ) - 0.5f,	0.9f, 1.f ), 1.f, 1.f },
			{ D3DXVECTOR4( ( nX + nWidth ) - 0.5f,	nY - 0.5f,					0.9f, 1.f ), 1.f, 0.f }
		};

		XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW | D3DFVF_TEX1 );
		XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( sVertex2D ) );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
	}

	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
}

void Render2DEx( CTexture* pTexture, int nX, int nY, int nWidth, int nHeight, DWORD dwColorkey )
{
}

void FillRectWithD3D_AnisotropicFiltering( float left, float top, float right, float bottom, DWORD color, PDIRECT3DTEXTURE9 pTexture, float fRotation)
{
	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
	XSystem::m_pDevice->SetTexture( 0 , pTexture);

	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	XSystem::m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR,
		(g_bOverBright ? ((color & 0x00FEFEFE) >> 1) | (color & 0xFF000000) : color));

	D3DXMATRIX mTransform;
	if( fRotation != 0.0f) {
		D3DXMATRIX mToOrigin, mRotation, mToLoc;
		D3DXMatrixRotationZ( &mRotation, fRotation);
		D3DXMatrixTranslation( &mToOrigin, -(left+right)/2, -(bottom+top)/2, 0);
		D3DXMatrixTranslation( &mToLoc, (left+right)/2, (bottom+top)/2, 0);

		D3DXMatrixMultiply( &mTransform, &mToOrigin, &mRotation);
		D3DXMatrixMultiply( &mTransform, &mTransform, &mToLoc);
	}

	if( pTexture){			
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);		
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);		
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_TEXCOORDINDEX, 0);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG1, D3DTA_CURRENT);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG2, D3DTA_TFACTOR);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);

		if( fRotation == 0.0f)
		{
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_ANISOTROPIC);
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);

			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
		}
		else
		{
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
		}

		typedef struct { D3DXVECTOR3 vPos; float w, u, v; } RHWUV;

		RHWUV v[ 4] = { 
			{ D3DXVECTOR3( left-0.5f,	bottom-0.5f,	0.9f), 1.0f, 0, 1},
			{ D3DXVECTOR3( left-0.5f,	top-0.5f,		0.9f), 1.0f, 0, 0},
			{ D3DXVECTOR3( right-0.5f,	bottom-0.5f,	0.9f), 1.0f, 1, 1},
			{ D3DXVECTOR3( right-0.5f,	top-0.5f,		0.9f), 1.0f, 1, 0} };

		if( fRotation != 0.0f)
			for( int i = 0 ; i < 4; ++i) 
				D3DXVec3TransformCoord( &v[ i].vPos, &v[ i].vPos, &mTransform);

		XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW | D3DFVF_TEX1);

#ifdef _USE_DRAWPRIMITIVEUP
		XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHWUV));
#else
		DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHWUV), 4 * sizeof(RHWUV));
#endif

		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);

	}else{
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

		typedef struct { D3DXVECTOR3 vPos; float w; } RHW;

		RHW v[ 4] = {
			D3DXVECTOR3( left-0.5f,		bottom-0.5f,	0.9f), 1.0f,
			D3DXVECTOR3( left-0.5f,		top-0.5f,		0.9f), 1.0f,
			D3DXVECTOR3( right-0.5f,	bottom-0.5f,	0.9f), 1.0f,
			D3DXVECTOR3( right-0.5f,	top-0.5f,		0.9f), 1.0f};

		if( fRotation != 0.0f)
			for( int i = 0 ; i < 4; ++i) 
				D3DXVec3TransformCoord( &v[ i].vPos, &v[ i].vPos, &mTransform);
			
		XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW);

#ifdef _USE_DRAWPRIMITIVEUP
		XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHW));
#else
		DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHW), 4 * sizeof( RHW));
#endif
	}

	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
}


void FillRectClipWithD3D( float left, float top, float right, float bottom,
						  float Tleft, float Ttop, float Tright, float Tbottom,
						  DWORD color, PDIRECT3DTEXTURE9 pTexture, float fRotation, BOOL bBlend_One)
{
	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
	XSystem::m_pDevice->SetTexture( 0 , pTexture);

	XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

	if( bBlend_One)
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
	}
	else
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	}

	XSystem::m_pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR,
		(g_bOverBright ? ((color & 0x00FEFEFE) >> 1) | (color & 0xFF000000) : color));

	D3DXMATRIX mTransform;
	if( fRotation != 0.0f) {
		D3DXMATRIX mToOrigin, mRotation, mToLoc;
		D3DXMatrixRotationZ( &mRotation, fRotation);
		D3DXMatrixTranslation( &mToOrigin, -(left+right)/2, -(bottom+top)/2, 0);
		D3DXMatrixTranslation( &mToLoc, (left+right)/2, (bottom+top)/2, 0);

		D3DXMatrixMultiply( &mTransform, &mToOrigin, &mRotation);
		D3DXMatrixMultiply( &mTransform, &mTransform, &mToLoc);
	}

	if( pTexture){		
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG1,   D3DTA_CURRENT); 
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG2,   D3DTA_TFACTOR);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAARG2,   D3DTA_TFACTOR);

		if( fRotation == 0.0f)
		{
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR );
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR );
			XSystem::m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_POINT );
		}
		else
		{
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
		}

		typedef struct { D3DXVECTOR3 vPos; float w, u, v; } RHWUV;

		RHWUV v[ 4] = { 
			{ D3DXVECTOR3( left-0.5f,	bottom-0.5f,	0.9f), 1.0f, Tleft, Tbottom},
			{ D3DXVECTOR3( left-0.5f,	top-0.5f,		0.9f), 1.0f, Tleft, Ttop},
			{ D3DXVECTOR3( right-0.5f,	bottom-0.5f,	0.9f), 1.0f, Tright, Tbottom},
			{ D3DXVECTOR3( right-0.5f,	top-0.5f,		0.9f), 1.0f, Tright, Ttop} };

		if( fRotation != 0.0f)
			for( int i = 0 ; i < 4; ++i) 
				D3DXVec3TransformCoord( &v[ i].vPos, &v[ i].vPos, &mTransform);

		XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW | D3DFVF_TEX1);

#ifdef _USE_DRAWPRIMITIVEUP
		XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHWUV));
#else
		DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHWUV), 4 * sizeof(RHWUV));
#endif

		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE);

	}else{
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

		typedef struct { D3DXVECTOR3 vPos; float w; } RHW;

		RHW v[ 4] = {
			D3DXVECTOR3( left-0.5f,		bottom-0.5f,	0.9f), 1.0f,
			D3DXVECTOR3( left-0.5f,		top-0.5f,		0.9f), 1.0f,
			D3DXVECTOR3( right-0.5f,	bottom-0.5f,	0.9f), 1.0f,
			D3DXVECTOR3( right-0.5f,	top-0.5f,		0.9f), 1.0f};

		if( fRotation != 0.0f)
			for( int i = 0 ; i < 4; ++i) 
				D3DXVec3TransformCoord( &v[ i].vPos, &v[ i].vPos, &mTransform);
			
		XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW);

#ifdef _USE_DRAWPRIMITIVEUP
		XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHW));
#else
		DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( RHW), 4 * sizeof( RHW));
#endif
	}

	if( bBlend_One)
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	}

	XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
}



void KHyperView::OnSize( int cx, int cy)
{
	int x = cx - m_sizeWindow.cx;
	int y = cy - m_sizeWindow.cy;
	int border = ( m_dwStyle & KWS_EDGE) ? KW_BORDER : 0;

	x = max( border, min( x - border, m_ptWindow.x));

	int miny = ( m_dwStyle & KWS_TITLE)? KControlDecorator::GetTitleHeight(): 0;

	y = max( miny + border, min( y - border, m_ptWindow.y));

	if( x != m_ptWindow.x || y != m_ptWindow.y)
	{
		POINT pt = { x, y};
		OnMove( pt);
	}
}

void KHyperView::OnPaint( HDC hdc, LPRECT prcClip)
{
    // 타이틀이 있을 경우 타이틀을 그린다.
	if( m_dwStyle & KWS_TITLE)
	{
        // 전체 갱신 영역 ( 타이틀, 에지(보드) 포함 )
        RECT rcTitle = { m_ptWindow.x - KW_BORDER, m_ptWindow.y - KControlDecorator::GetTitleHeight(), 
                         m_ptWindow.x + m_sizeWindow.cx + KW_BORDER, m_ptWindow.y };

        // 보드로 이동
		if( m_dwStyle & KWS_EDGE)
			OffsetRect( &rcTitle, 0, -KW_BORDER);

        // 드로윙
		KControlDecorator::DrawTitlePattern( hdc, &rcTitle, prcClip, -1);
	}

	CHyperView::OnPaint( hdc, prcClip);
}

Control::CDC* KHyperView::OnCreateDC()
{
	int nTitleHeight = ( m_dwStyle & CHyperView::KWS_TITLE) ? KControlDecorator::GetTitleHeight() : 0;
	int nBorder = ( m_dwStyle & CHyperView::KWS_EDGE) ? KW_BORDER : 0;

	Control::CDC *pDC = new Control::CDC();

    // 타이틀 영역 만큼을 뺀 영역 배경을 그리기 위해 잡는다.
	POINT pt = { m_ptWindow.x - nBorder, m_ptWindow.y - nTitleHeight - nBorder};
	SIZE size = { m_sizeWindow.cx + nBorder*2, m_sizeWindow.cy + nBorder*2 + nTitleHeight};

	pDC->Create(this, pt, size, m_dwBackgroundColor, RGB(255, 255, 0));
    
	return pDC;
}


/// Game System
namespace KMainCharInfo
{
	int		m_nPID			= -1;
	int		m_nSelServer	= -1;
	bool	m_bLoginEnable	= false;

	std::string m_szName;
	std::string m_szGName;

	std::string m_szGuildName;
	std::string m_szGuildClass;

	BYTE m_byServerID;
	BYTE m_byJob	= 0;
	BYTE m_byLevel	= 0;
	int  m_nGID		= 0;

	BYTE m_byStr	= 0;        // 힘
	BYTE m_byHth	= 0;	    // 건강
	BYTE m_byInt	= 0;	    // 지능
	BYTE m_byWis	= 0;	    // 지혜
	BYTE m_byDex	= 0;	    // 민첩

	BYTE m_byFace	= 0;	
	BYTE m_byHair	= 0;
	BYTE m_byGRole	= 0;
	BYTE m_byAbsorb = 0;
	BYTE m_byFire	= 0;
	BYTE m_byIce	= 0;
	BYTE m_byLightning	= 0;
	BYTE m_byPalsy		= 0;		
	BYTE m_byCurse		= 0;    // 저주
	BYTE m_byGrade		= 1;    // 관직

	WORD m_wAttackSpeed = 0;
	WORD m_wContribute	= 0;	// 
	WORD m_wHit			= 0;	// 명중점수
	WORD m_wDodge		= 0;	// 회피점수
	WORD m_wDefense		= 0;	// 방어점수
    WORD m_wMinattack	= 0;
	WORD m_wMaxattack	= 0;
	WORD m_wMinmagic	= 0;
	WORD m_wMaxmagic	= 0;
	WORD m_wPupoint		= 0;
	WORD m_wSupoint		= 0;

	int		m_nMoney = 0;
	int		m_nMoneyTemp;

	__int64	m_dwGState  = 0;
	__int64 m_dwGState_Halloween = 0;


	
	__int64	m_n64MState  = 0;
	__int64 m_n64MState_EX = 0;

	int		m_nGuildClass = -1;
	BOOL	m_bShowChanges = FALSE;
	BOOL	m_bGuildMaster = FALSE;
	BOOL	m_bReStart = FALSE;
	BOOL	m_bPVPSrart = FALSE;
	BOOL	m_bCastle = FALSE;





	HONOR_MEMBER_INFO honorinfo;


	BOOL	m_bArcherSkill_LongShot = FALSE;
	BYTE	m_bArcherSkill_LongShot_Level = 0;

	BOOL	m_bMageSkill_ReinforceSigh = FALSE;
	BOOL	m_bMageSkill_ControlAppetite = FALSE;


	t_itemInfo	m_vItemInfo;
	t_itemInfo	m_vItemInfoTemp;
	t_itemInfo	m_vItemInfoLoad;
	t_itemInfo	m_vItemInfoTmp;
	t_itemInfo	m_vStoreHouseInfo;
	t_QuestInfo	m_vQuestInfo;
	t_skillinfo m_vSkillInfo;

	void ClearDate() 
    {
		m_dwGState = 0;
		m_dwGState_Halloween = 0;
		m_n64MState = 0;
		m_n64MState_EX = 0;
		m_bGuildMaster = FALSE;
		m_nGID = 0;
		m_bPVPSrart = FALSE;
		m_bCastle = FALSE;



		KGuildSystem::m_GuildMember.clear();
		std::vector< KGuildSystem::CGuildMember>().swap( KGuildSystem::m_GuildMember);
		KGuildSystem::AllianceGuild_Clear();
		KChattingSystem::ChattingClear();
		KChattingSystem::MessageClear();

		KBStateSystem::m_BStateInfo.clear();
		std::vector< KBStateSystem::CBStateInfo>().swap( KBStateSystem::m_BStateInfo);
		KFriendSystem::m_FriendList.clear();
		std::vector< KFriendSystem::CFriendInfo>().swap( KFriendSystem::m_FriendList);

		KGameSys::m_byPCBang = 0;

		ReactBattleSystem::InitReactBattle();
	}

    int FindItemFromItemIndex(int itemIndex_)
    {
        int num = 0;

        // 인덱스가 동일한 해당 아이템을 모두 더해서 리턴해 준다!
        for( t_itemInfo::iterator it = m_vItemInfo.begin(); it != m_vItemInfo.end(); ++it)
        {
            if( (*it).wIndex == itemIndex_)
            {
                num += it->nNum;
            }                
        }

        return num;
    }



	CItemInfo* FindItemFromIID( int iid)
	{
		for( t_itemInfo::iterator it = m_vItemInfo.begin(); it != m_vItemInfo.end(); ++it)
		{
			if( (*it).nIID == iid)
				return &(*it);
		}

		return NULL;
	}

	CItemInfo* FindTmpItemFromIID( int iid)
	{
		for( t_itemInfo::iterator it = m_vItemInfoTmp.begin(); it != m_vItemInfoTmp.end(); ++it)
		{
			if( (*it).nIID == iid)
				return &(*it);
		}

		for( t_itemInfo::iterator it = m_vStoreHouseInfo.begin(); it != m_vStoreHouseInfo.end(); ++it)
		{
			if( (*it).nIID == iid)
				return &(*it);
		}

		return NULL;
	}

	char* DeleteItem( char* p)
	{
		int id;
		p = ReadPacket( p, "d", &id);
		int n = m_vItemInfo.size();
		m_vItemInfo.erase( remove( m_vItemInfo.begin(), m_vItemInfo.end(), id), m_vItemInfo.end());

		n = m_vItemInfo.size();

		return p;
	}

	char* InsertOrChangeQuestInfo( char* p)
	{
		QuestInfo q;
		p = ReadPacket( p, "wbb", &q.byNumber, &q.byFlag, &q.byClear);

		t_QuestInfo::iterator it = find( m_vQuestInfo.begin(), m_vQuestInfo.end(), q);
		if( it == m_vQuestInfo.end())
			m_vQuestInfo.push_back( q);
		else
			*it = q;

		SAFE_FINDUPDATE( quest );
		return p;
	}


	QuestInfo* FindQuestInfo( DWORD dwNumber){
		for( t_QuestInfo::iterator it = m_vQuestInfo.begin(); it != m_vQuestInfo.end(); ++it){
			if( DWORD( (*it).byNumber) == dwNumber)
				return &(*it);
		}
		return NULL;
	}


static char* ReadItemInfo(char* p, const char* end, CItemInfo& r, KMacro::CItem*& item)
{
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
    const int headerSize = 15;
#else
    const int headerSize = 12;
#endif
    if (end - p < headerSize)
        return NULL;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
    p = ReadPacket(p, "dwbdd", &r.nIID, &r.wIndex, &r.byPrefix, &r.wInfo, &r.nNum);
#else
    p = ReadPacket(p, "dwbbd", &r.nIID, &r.wIndex, &r.byPrefix, &r.byInfo, &r.nNum);
#endif

    item = KMacro::FindItem(r.wIndex);
    if (!item)
        return NULL;

    // Classic inventory and item grants carry only the base record for ornaments.
    if (item->m_nBigClass == IC_WEAPON || item->m_nBigClass == IC_DEFENSE ||
        item->m_nBigClass == IC_TRANSFORM
        )
    {
        if (end - p < 11)
            return NULL;
        p = ReadPacket(p, "bbbbbbbbbbb",
            &r.byMaxEnd, &r.byCurEnd, &r.bySetGem, &r.byXAttack, &r.byXMagic,
            &r.byXDefense, &r.byXHit, &r.byXDodge, &r.byProtectNum,
            &r.byWeaponLevel, &r.byCorrectionAddNum);
    }
    else
    {
        r.byMaxEnd = r.byCurEnd = r.bySetGem = r.byXAttack = r.byXMagic = r.byXDefense = r.byXHit = r.byXDodge = 0;
        r.byProtectNum = r.byWeaponLevel = r.byCorrectionAddNum = 0;
    }
    return p;
}

char* InsertItem(char* p, BYTE nType, int size)
{
    if (size <= 0)
        return NULL;

    CItemInfo r;
    KMacro::CItem* pItem;
    p = ReadItemInfo(p, p + size, r, pItem);
    if (!p)
        return NULL;

		if (nType == 2)
		{
			std::string s;
			CItemInfo *pInfo = KMainCharInfo::FindItemFromIID(r.nIID);
			if (!pInfo)
				return NULL;
			int nColor;
			
            // 신수관련 일때
			if( pItem->m_nBigClass == IC_TRANSFORM) // DEF_THIEF_DIOB_081002 // 도적 신수
			{
				nColor = TEXTCOLOR_YELLOW;
				if( r.nNum - pInfo->nNum > 0 && r.byMaxEnd == pInfo->byMaxEnd)		
				{
					s = KMsg::Make(407, pItem->GetItemName(), r.nNum - pInfo->nNum);	
					KGameSys::AddInfoMessage( s.c_str(), nColor, MSG_TRANSFORMEXP);
				}
				if( r.byMaxEnd != pInfo->byMaxEnd)
				{					
					s = KMsg::Make(408, pItem->GetItemName(), r.byMaxEnd - pInfo->byMaxEnd);
					KGameSys::AddInfoMessage( s.c_str(), nColor, MSG_TRANSFORMEXP);
				}
			}
			else
			{
				// 연마제를 사용한 아이템
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
				if( !(pInfo->wInfo & ITEM_PROTECTED) && (r.wInfo & ITEM_PROTECTED))
				{
					{
						//"연마제의 능력이 사용되었습니다."
						KGameSys::AddInfoMessage( KMsg::Get( 764), TEXTCOLOR_INFOMSG);
					}

					*pInfo = r;
					return p;
				}

				else if( (pInfo->wInfo & ITEM_PROTECTED) && !(r.wInfo & ITEM_PROTECTED))
				{
					// 연마제가 사용된 아이템에 부적을 각인한 경우( 실패)
					if( r.byPrefix == pInfo->byPrefix &&
						r.byXAttack == pInfo->byXAttack &&
						r.byXDefense == pInfo->byXDefense &&
						r.byXDodge == pInfo->byXDodge &&
						r.byXHit == pInfo->byXHit &&
						r.byXMagic == pInfo->byXMagic)
					{
						nColor = TEXTCOLOR_ORANGE;
						s = KMsg::Make( 770, pItem->GetItemName(), pItem->GetItemName());
						KGameSys::AddInfoMessage( s.c_str(), nColor);
						g_screenOverlay.Set(SO_ENCHANT_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));

						*pInfo = r;
						return p;
					}
					else
					{
						nColor = TEXTCOLOR_BLUE;
						s = KMsg::Make( 291, pItem->GetItemName(), pItem->GetItemName());
						KGameSys::AddInfoMessage( s.c_str(), nColor);
						g_screenOverlay.Set(SO_ENCHANT_SUCCESS,3.f,D3DCOLOR_RGBA(0,128,255,255));

						*pInfo = r;
						return p;
					}

				}
				else if( KGameSys::bItemMixing == TRUE && !(r.wInfo & ITEM_MIX_LEVEL1 ||r.wInfo & ITEM_MIX_LEVEL2))
				{		
					g_screenOverlay.Set(ITEM_MIXING_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));

					*pInfo = r;
					return p;
				}
				else if( KGameSys::bItemMixing == TRUE && (r.wInfo & ITEM_MIX_LEVEL1 ||r.wInfo & ITEM_MIX_LEVEL2))
				{
					nColor = TEXTCOLOR_BLUE;					
					KGameSys::AddInfoMessage(KMsg::Make(1272).c_str(), nColor);
					g_screenOverlay.Set(ITEM_MIXING_SUCCESS,3.f,D3DCOLOR_RGBA(0,128,255,255));
					KGameSys::bItemMixing = FALSE;
					*pInfo = r;
					return p;
				}
#else
				if( !(pInfo->byInfo & ITEM_PROTECTED) && (r.byInfo & ITEM_PROTECTED))
				{
					KGameSys::AddInfoMessage( KMsg::Get( 764), TEXTCOLOR_INFOMSG);
					*pInfo = r;
					return p;
				}
				else if( (pInfo->byInfo & ITEM_PROTECTED) && !(r.byInfo & ITEM_PROTECTED))
				{
					// 연마제가 사용된 아이템에 부적을 각인한 경우( 실패)
					if( r.byPrefix == pInfo->byPrefix &&
						r.byXAttack == pInfo->byXAttack &&
						r.byXDefense == pInfo->byXDefense &&
						r.byXDodge == pInfo->byXDodge &&
						r.byXHit == pInfo->byXHit &&
						r.byXMagic == pInfo->byXMagic)
					{
						nColor = TEXTCOLOR_ORANGE;
						s = KMsg::Make( 770, pItem->GetItemName(), pItem->GetItemName());
						KGameSys::AddInfoMessage( s.c_str(), nColor);
						g_screenOverlay.Set(SO_ENCHANT_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));

						*pInfo = r;
						return p;
					}
					else
					{
						nColor = TEXTCOLOR_BLUE;
						s = KMsg::Make( 291, pItem->GetItemName(), pItem->GetItemName());
						KGameSys::AddInfoMessage( s.c_str(), nColor);
						g_screenOverlay.Set(SO_ENCHANT_SUCCESS,3.f,D3DCOLOR_RGBA(0,128,255,255));

						*pInfo = r;
						return p;
					}

				}
#endif 

				// 무기에다가 업그레이드를 위한 보정석을 사용했다.
				if( pInfo->byCorrectionAddNum < r.byCorrectionAddNum)
				{
					nColor = TEXTCOLOR_BLUE;
					s = KMsg::Make( 866, pItem->GetItemName());
					KGameSys::AddInfoMessage( s.c_str(), nColor);
					*pInfo = r;
					return p;
				}

				if( pInfo->byWeaponLevel < r.byWeaponLevel)
				{
					// 무기 업그레이드 성공i
					nColor = TEXTCOLOR_BLUE;
					s = KMsg::Make( 867, pItem->GetItemName());
					KGameSys::AddInfoMessage( s.c_str(), nColor);
					*pInfo = r;
					return p;
				}				
				else if( pInfo->byWeaponLevel > r.byWeaponLevel)
				{
					// 무기 업그레이드 실패
					nColor = TEXTCOLOR_ORANGE;
					s = KMsg::Make( 868, pItem->GetItemName());
					KGameSys::AddInfoMessage( s.c_str(), nColor);
					*pInfo = r;
					return p;
				}
				// 아무변화도 없음
				if( r.byPrefix == pInfo->byPrefix &&
					r.byXAttack == pInfo->byXAttack &&
					r.byXDefense == pInfo->byXDefense &&
					r.byXDodge == pInfo->byXDodge &&
					r.byXHit == pInfo->byXHit &&
					r.byXMagic == pInfo->byXMagic)
				{
					nColor = TEXTCOLOR_ORANGE;
					KGameSys::AddInfoMessage( KMsg::Get( 961), nColor);
					*pInfo = r;
					return p;
				}

				// 내구도가 떨어지지 않는 이상 무조건 성공이다.
				nColor = TEXTCOLOR_BLUE;				
				g_screenOverlay.Set(SO_ENCHANT_SUCCESS,3.f,D3DCOLOR_RGBA(0,128,255,255));
				KGameSys::AddInfoMessage( KMsg::Make( 390, pItem->GetItemName()).c_str(), nColor);
			}// else

			*pInfo = r;

			return p;

		} // end if(type == 2)

        // 아이템의 추가될때
        // 메시지를 채팅창에 추가한다
		if( m_bShowChanges && pItem->m_nBigClass != IC_MONEY)
		{
			std::string s;
			if( pItem->m_nBigClass == IC_TRANSFORM)
			{
				s = KMsg::Make( 193, pItem->GetItemName());
			}
			else if( pItem->m_nSmallClass == ISC_CHARM && pItem->m_byCode[0] == 3 && pItem->m_byCode[1] == 5
				&& (r.wIndex !=942 )
				&& (r.wIndex != 1029)		// 유료아이템추가 
				&& (r.wIndex != 1165))		// 화주 아이템이 아니면			//DEF_SETTITEM_SEA_20060608
			{				
				s = KMsg::Make( 985,
								pItem->GetItemName(), 
								KMsg::Get( KMsg::T_PREFIX, pItem->m_nChangeprefixName[0]),
								KMsg::Get( KMsg::T_PREFIX, pItem->m_nChangeprefixName[1]));
			}
			else
			{
                // 0번일 경우 습득 메시지를 출력
				if ( nType == 0 )
				{

                    {
					    if ( r.nNum < 2 )
						    s = KMsg::Make( 193, pItem->GetItemName());
					    else
						    s = KMsg::Make( 194, pItem->GetItemName(), r.nNum);
                    }
				}
                // 1번일 경우 아이템을 찾았을 때??
				else
				{
					if ( r.nNum < 2 )
						s = KMsg::Make( 269, pItem->GetItemName());
					else
						s = KMsg::Make( 270, pItem->GetItemName(), r.nNum);
				}
			}

			KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_GREEN, MSG_ITEMGET);
		}

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13 // DEF_TPE_LIMIT_DIOB_090210 : bItemMixing 변수가 DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13 에 소속되어 있어서 묶어두었다.
        // 아이템조합이 성공시(인덱스 768번이상)시 오버레이(화면겹침폰트)를 출력!
		if( KGameSys::bItemMixing == TRUE && ( r.wIndex > 768))
		{
			g_screenOverlay.Set( ITEM_MIXING_SUCCESS, 3.f, D3DCOLOR_RGBA( 0, 128, 255, 255));
			KGameSys::bItemMixing = FALSE;
		}
#endif

        // 처음 시작시 아이템 정보는 Type == 3

		m_vItemInfo.push_back( r);

		return p;
	}

	void SetItemInfoChk() 
    {
		DWORD i, j;

        // 프로필 파일로 부터 읽은 아이템 정보와 서버에서 준 패킷을 비교 같이 있는 것들만 추가한다.
        // 왜 이렇게 하는것일까? 
        // 서버측에서는 아이템 순서에 대한 정보가 없기 때문에 순서가 바뀌게 되면 그에 대한 정보를 받던가 해야 하므로
        // 프로필 파일에 저장되어 있는 순서를 확보하는 것이다.
		for( i=0; i<m_vItemInfoLoad.size(); i++)
		{
			CItemInfo& rB = m_vItemInfoLoad[ i];
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, rB.wIndex);
			if( !pItemDB)
				continue;

			for( j=0; j<m_vItemInfoTemp.size(); j++)
			{
				CItemInfo& rA = m_vItemInfoTemp[ j];
				KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, rA.wIndex);
				if( !pItemDB)
					continue;

				if( rB.nIID == rA.nIID)
				{
					m_vItemInfo.push_back( rA);
					break;
				}
			}
		}

        // 위에서 비교한 그 반대로 비교한다.
        // 다만 패킷에서만 존재하는 경우도 있으므로 그에 해당하는 아이템은 그냥 삽입한다.
        // 프로필 파일이 변경되거나 바뀌거나 할 경우도 이에 해당한다.
		for( i=0; i<m_vItemInfoTemp.size(); i++)
		{
			CItemInfo& rA = m_vItemInfoTemp[ i];
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, rA.wIndex);
			if( !pItemDB)
				continue;

			BOOL bInsert = TRUE;
			for( j=0; j<m_vItemInfoLoad.size(); j++)
			{
				CItemInfo& rB = m_vItemInfoLoad[ j];
				KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, rB.wIndex);
				if( !pItemDB)
					continue;

				if( rA.nIID == rB.nIID)
				{
					bInsert = FALSE;
					break;
				}
			}
			if( bInsert)
				m_vItemInfo.push_back( rA);
		}
	}
	
    BOOL SetItemInfo(char* p, int size)
    {
        if (size < 1)
            return FALSE;

        const char* const end = p + size;
        BYTE count;
        p = ReadPacket(p, "b", &count);
        std::vector<CItemInfo> received;
        received.reserve(count);
        for (int i = 0; i < count; ++i)
        {
            CItemInfo item;
            KMacro::CItem* definition;
            p = ReadItemInfo(p, end, item, definition);
            if (!p)
                return FALSE;
            received.push_back(item);
        }
        if (p != end)
            return FALSE;

        std::vector<CItemInfo>().swap(m_vItemInfo);
        std::vector<CItemInfo>().swap(m_vItemInfoLoad);
        m_vItemInfoTemp.swap(received);
        InventoryLoadTable();
        SetItemInfoChk();
        OnChangeItemList();
        return TRUE;
    }

	void OnWearAllItem() {
		if( CGame_Character::m_Master) {
			KMacro::CItem::BeginBatch( CGame_Character::m_Master );
			CGame_Character::m_Master->m_ClothesItem[ 4] = m_byFace; // face
			CGame_Character::m_Master->m_ClothesItem[ 5] = m_byHair; // helmet
			for( t_itemInfo::iterator it = m_vItemInfo.begin(); it != m_vItemInfo.end(); ++it) {
				CItemInfo r = (*it);
				if( r.IsWearItem() && r.wIndex != 0) {
					KMacro::CItem* pItem = KMacro::FindItem( r.wIndex);
					if( pItem && pItem->IsWearable())
					{
						if( pItem->m_nSmallClass != ISC_HELMET)
							pItem->WearItem( CGame_Character::m_Master);

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
						if( pItem->IsWeapon())						
						{
							CGame_Character::m_Master->SetWeaponItemIndex( r.wIndex);							
//							CGame_Character::m_Master->SetWeaponItemInfo( r);
						}
#else
						if( pItem->IsWeapon())						
							CGame_Character::m_Master->SetWeaponItemIndex( r.wIndex);							
#endif 						
						
						if( pItem->m_nSmallClass == ISC_HELMET)
						{
							CGame_Character::m_Master->SetHelmetItemIndex( r.wIndex);
							if( !(KMainCharInfo::m_dwGState & CGS_ONPK))
								pItem->WearItem( CGame_Character::m_Master);							
						}
						else if( pItem->m_nSmallClass == ISC_BOOTS)
							CGame_Character::m_Master->SetBootsItemIndex( r.wIndex);
					}
				}
			}

			// 상태가 PK이면 투구 대신 직업에 맞는 '탈' 아이템을 착용한다.
			if( KMainCharInfo::m_dwGState & CGS_ONPK)
			{
				KMacro::CItem* pItemMask = NULL;
				if( CGame_Character::m_Master->m_JobNo == PC_KNIGHT)
					pItemMask = KMacro::FindItem( 363);
				else if( CGame_Character::m_Master->m_JobNo == PC_ARCHER)
					pItemMask = KMacro::FindItem( 364);
				else if( CGame_Character::m_Master->m_JobNo == PC_MAGE)
					pItemMask = KMacro::FindItem( 365);

				if( pItemMask)
					pItemMask->WearItem( CGame_Character::m_Master);
			}	


			KMacro::CItem::EndBatch();
		}
	}

	KMacro::CItem* GetWearWeapon() {
		for( t_itemInfo::iterator it = m_vItemInfo.begin(); it != m_vItemInfo.end(); ++it) {
			CItemInfo& rInfo = ( *it);
			KMacro::CItem* pItemInfo = KMacro::FindItem( rInfo.wIndex);
			if( pItemInfo && rInfo.IsWearItem() && pItemInfo->IsWeapon())
				return pItemInfo;
		}		
		return NULL;
	}

	KMacro::CItem* GetWearShield() {
		for( t_itemInfo::iterator it = m_vItemInfo.begin(); it != m_vItemInfo.end(); ++it) {
			CItemInfo& rInfo = ( *it);
			KMacro::CItem* pItemInfo = KMacro::FindItem( rInfo.wIndex);
			if( pItemInfo && rInfo.IsWearItem() && pItemInfo->m_nSmallClass == ISC_SHIELD)
				return pItemInfo;
		}		
		return NULL;
	}

	void OnChangeItemList(BYTE byType) {				
		if( byType != 2 && byType != 3)
		{
			m_nMoney = 0;
			for( t_itemInfo::iterator it = m_vItemInfo.begin(); it != m_vItemInfo.end(); ++it) {
				CItemInfo& rInfo = ( *it);
				KMacro::CItem* pItemInfo = KMacro::FindItem( rInfo.wIndex);
				if( pItemInfo && pItemInfo->m_nBigClass == IC_MONEY)
					m_nMoney += rInfo.nNum;
			}

			SAFE_FINDUPDATE( store2);
			SAFE_FINDUPDATE( storehonor);
			SAFE_FINDUPDATE( storehouse);
			SAFE_FINDUPDATE( putinstorage);
			SAFE_FINDUPDATE( putoutstorage);
			SAFE_FINDUPDATE( bazaa);
			SAFE_FINDUPDATE( weaponupgrade);

					
			KGameSys::ValidateQuickslot();	
		}
		else if( byType == 3) // 상점에서 아이템을 선택해서 구입버튼을 눌렀을때...( diob)
		{
			m_nMoney = 0;
			for( t_itemInfo::iterator it = m_vItemInfo.begin(); it != m_vItemInfo.end(); ++it) {
				CItemInfo& rInfo = ( *it);
				KMacro::CItem* pItemInfo = KMacro::FindItem( rInfo.wIndex);
				if( pItemInfo && pItemInfo->m_nBigClass == IC_MONEY)
					m_nMoney += rInfo.nNum;
			}
 
			SAFE_FINDUPDATE_EX( store2);
			SAFE_FINDUPDATE_EX( storehonor);
			SAFE_FINDUPDATE_EX( storehouse);
			SAFE_FINDUPDATE_EX( putinstorage);
			SAFE_FINDUPDATE_EX( putoutstorage);
			SAFE_FINDUPDATE_EX( bazaa);
			SAFE_FINDUPDATE( weaponupgrade);

		}
		else
		{
			// 인첸트와 알(둔갑술)같은 아이템은 인벤토리 업데이트만 하자.
			SAFE_FINDUPDATE( store2);
			SAFE_FINDUPDATE( storehonor);
		}

		KGameSys::UpdateInventory();
		KGameSys::UpdateWeaponUpgrageWindow();
		KGameSys::SetToolTip( "");
	}

	void BeginMoneyChange() 
    {
		m_nMoneyTemp = m_nMoney;
		m_bShowChanges = TRUE;
	}

	void EndMoneyChange(BYTE nType) 
    {		
		if( m_nMoneyTemp != m_nMoney) 
        {
			if( m_nMoneyTemp < m_nMoney)
				KGameSys::AddInfoMessage( KMsg::Make( (nType==0?158:273),  int( m_nMoney - m_nMoneyTemp) ).c_str(), KGameSys::TEXTCOLOR_GENERAL, KGameSys::MSG_ITEMGET);			
			else
				KGameSys::AddInfoMessage( KMsg::Make( 159,  int( m_nMoneyTemp - m_nMoney) ).c_str(), KGameSys::TEXTCOLOR_GENERAL, KGameSys::MSG_ITEMGET);
		}

		m_bShowChanges = FALSE;
	}

	void UpdateSkillInfo( char* p)
	{
		BYTE byIndex, byLevel;
		p = ReadPacket( p, "bb", &byIndex, &byLevel);

		for( t_skillinfo::iterator it = m_vSkillInfo.begin(); it != m_vSkillInfo.end(); ++it)
		{
			if( (*it).byIndex == byIndex)
			{
				(*it).byLevel = byLevel;
				goto next;
			}
		}

		KnownSkill ks;
		ks.byIndex = byIndex;
		ks.byLevel = byLevel;
		m_vSkillInfo.push_back( ks);
		KMacro::CSkill* pSkill = KMacro::FindSkill( byIndex, KMainCharInfo::m_byJob);
		if( pSkill) {
			KWindowCollector::MBox( KMsg::Make( 388,  pSkill->GetName() ).c_str(), MB_OK);			
		}

		KMainCharInfo::Set_ArcherSkill_LongShot();
		KMainCharInfo::Set_MageSkill_ReinforceSight();
		KMainCharInfo::Set_MageSkill_ControlAppetite();
next:
		SAFE_FINDUPDATE( skill);
		SAFE_FINDUPDATE( learnskill);
	}

	void SetSkillInfo( char* p)
	{
		m_vSkillInfo.clear();

		BYTE count;
		p = ReadPacket( p, "b", &count);

		for ( int i = 0; i < count; ++i )
		{
			KnownSkill ks;
			p = ReadPacket( p, "bb", &ks.byIndex, &ks.byLevel );
			m_vSkillInfo.push_back( ks);
		}

		KMainCharInfo::Set_ArcherSkill_LongShot();
		KMainCharInfo::Set_MageSkill_ReinforceSight();
		KMainCharInfo::Set_MageSkill_ControlAppetite();

		SAFE_FINDUPDATE( skill );
		SAFE_FINDUPDATE( learnskill );
	}

	void DeleterSkillInfo( BYTE bySkill)
	{
		for( t_skillinfo::iterator it = m_vSkillInfo.begin(); it != m_vSkillInfo.end(); ++it)
		{
			if( (*it).byIndex == bySkill)
			{
				m_vSkillInfo.erase( it);
				break;
			}
		}
		KMainCharInfo::Set_ArcherSkill_LongShot();
		KMainCharInfo::Set_MageSkill_ReinforceSight();
		KMainCharInfo::Set_MageSkill_ControlAppetite();
	}

	int LearnSkillLevel( int nSkillIndex)
	{
		for( t_skillinfo::iterator it = m_vSkillInfo.begin(); it != m_vSkillInfo.end(); ++it) {
			if( (*it).byIndex == nSkillIndex)
				return (*it).byLevel;
		}
		return 0;
	}

	void InventoryLoadTable()
	{
		std::strstream name;
		name << "./data/profile/" << "[" << (int)m_byServerID << "]" << m_szName.c_str() << "_Inven" <<".sys" << std::ends;

		FILE* fp = fopen( name.str(), "rb");
		if( !fp)
			return;

		fseek( fp, 0, SEEK_END);
		int size = ftell( fp);

		rewind( fp);

		DWORD dwSize=0;
		fread( &dwSize, sizeof(DWORD), 1, fp);

		for( DWORD i=0; i<dwSize; i++)
		{
			CItemInfo r;
			char* p = ( char*) _alloca( sizeof(CItemInfo));
			fread( p, 1, sizeof(CItemInfo), fp);
			Decode( 4, (BYTE*)p, sizeof(CItemInfo));
			ReadPacket( p, "m", &r, sizeof(CItemInfo));
			
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
			if( !pItemDB)
				continue;

			m_vItemInfoLoad.push_back( r);
		}

		fclose( fp);
	}

	void InventorySaveTable()
	{
		std::strstream name;
		name << "./data/profile/" << "[" << (int)m_byServerID << "]" << m_szName.c_str() << "_Inven" << ".sys" << std::ends;

		DWORD dwSize = m_vItemInfo.size();
		if( dwSize == 0)
			return;

		FILE* fp = fopen( name.str(), "wb");
		if( !fp)
			return;

		fwrite( &dwSize, sizeof(DWORD), 1, fp);
		for( DWORD i=0; i< dwSize; i++)
		{
			CItemInfo& r = m_vItemInfo[ i];
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
			if( !pItemDB)
				continue;

			char* p = ( char*) _alloca( sizeof(CItemInfo));

			WritePacket( p, "m", &r, sizeof(CItemInfo));

			Encode( 4, (BYTE*) p, sizeof(CItemInfo));
			fwrite( p, 1, sizeof(CItemInfo), fp);
		}

		fclose( fp);
	}

	int GetGuildID()
	{
		return m_nGID;
	}

	BOOL Chk_ArcherSkill_LongShot()
	{
		return m_bArcherSkill_LongShot;
	}

	BYTE Get_ArcherSkill_LongShot_Level()
	{
		return m_bArcherSkill_LongShot_Level;
	}

	void Set_ArcherSkill_LongShot()
	{
		m_bArcherSkill_LongShot = FALSE;
		if( KMainCharInfo::m_byJob == PC_ARCHER)
		{
			KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
			if( pJobSys)
			{
				for(KMainCharInfo::t_skillinfo::iterator it = KMainCharInfo::m_vSkillInfo.begin(); it != KMainCharInfo::m_vSkillInfo.end(); ++it)
				{
					DWORD dwIndex = pJobSys->GetSkillIndex( (*it).byIndex);
					KMacro::CSkill* pSkill = KMacro::FindSkill( dwIndex);
					if( pSkill && pSkill->m_nSkillAction == 17)
					{
						m_bArcherSkill_LongShot = TRUE;
						m_bArcherSkill_LongShot_Level = KMainCharInfo::LearnSkillLevel( pSkill->m_nSkillAction);				
						break;
					}
				}
			}
		}
	}

	BOOL Chk_MageSkill_ReinforceSight()
	{
		return m_bMageSkill_ReinforceSigh;
	}

	void Set_MageSkill_ReinforceSight()
	{
		m_bMageSkill_ReinforceSigh = FALSE;
		if( KMainCharInfo::m_byJob == PC_MAGE)
		{
			KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
			if( pJobSys)
			{
				for(KMainCharInfo::t_skillinfo::iterator it = KMainCharInfo::m_vSkillInfo.begin(); it != KMainCharInfo::m_vSkillInfo.end(); ++it)
				{
					DWORD dwIndex = pJobSys->GetSkillIndex( (*it).byIndex);
					KMacro::CSkill* pSkill = KMacro::FindSkill( dwIndex);
					if( pSkill && pSkill->m_nSkillAction == 56)
					{
						m_bMageSkill_ReinforceSigh = TRUE;
						break;
					}
				}
			}
		}
	}

	BOOL Chk_MageSkill_ControlAppetite()
	{
		return m_bMageSkill_ControlAppetite;
	}

	void Set_MageSkill_ControlAppetite()
	{
		m_bMageSkill_ControlAppetite = FALSE;
		if( KMainCharInfo::m_byJob == PC_MAGE)
		{
			KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
			if( pJobSys)
			{
				for(KMainCharInfo::t_skillinfo::iterator it = KMainCharInfo::m_vSkillInfo.begin(); it != KMainCharInfo::m_vSkillInfo.end(); ++it)
				{
					DWORD dwIndex = pJobSys->GetSkillIndex( (*it).byIndex);
					KMacro::CSkill* pSkill = KMacro::FindSkill( dwIndex);
					if( pSkill && pSkill->m_nSkillAction == 60)
					{
						m_bMageSkill_ControlAppetite = TRUE;
						break;
					}
				}
			}
		}
	}

}

// CLASSNAME() : KHyperView(){ OnInit();} \

#define BEGIN( CLASSNAME )												\
	class CLASSNAME : public KHyperView									\
	{																	\
		public:															\
		CLASSNAME() { OnCreate();}										\
		virtual ~CLASSNAME() { OnDelete();}								\
		static KHyperView* CreateObject() { return new CLASSNAME();}

#define END };

////////////////////////////////////////////////////////////////////////////////
// PROCESSORS ->
////////////////////////////////////////////////////////////////////////////////

#define SAFE_LISTSEL( name, index)		\
	HyperElement::CList* name = (HyperElement::CList*) FindElement( #name); \
	if( name)							\
		name->SetCurSel( index)

#define SAFE_LISTGET( name, index)		\
	HyperElement::CList* name = (HyperElement::CList*) FindElement( #name); \
	if( name && ( name->GetCurSel() != -1) )								\
		index = name->GetCurSel()

BEGIN( View_Script)
	static int m_nNpcID;
	BOOL IsScript() { return TRUE;}
	void OnCreate() { KGameSys::MoveLock(); }
	void OnDelete() { KGameSys::ReleaseMoveLock(); }
	void OnCancel() { Close(); }
END
int View_Script::m_nNpcID = -1;


BEGIN( View_SelCountSimple)
	enum
	{
		ITEM_MOVE = 1,
		ITEM_PRICE = 2,
		ITEM_END = 3,
		ITEM_STORE_SELL = 4,
		ITEM_STORE_BUY = 5,
	};

	static CSlot*		m_pSlot;
	static KHyperView*	m_pDestView;
	static BYTE			m_byType;


	/**
	 *	계산기를 오픈한다.
	 * \param pView 오픈한 뷰 주소
	 * \param pSlot 오픈 슬롯
	 * \param byType 오픈 타입 ( 기타 = 돈 아닌것 ( 최대 자리 4자리 ) ITEM_STORE = 돈 ( 최대 자리 ... 많음 ) )
	 */
	static void Show( KHyperView* pView, CSlot* pSlot, BYTE byType = 1) {
		m_pSlot = pSlot;
		m_pDestView = pView;
		m_byType = byType;

		if ( byType ==  ITEM_STORE_SELL || byType == ITEM_STORE_BUY )
		{
			if( KWindowCollector::Find( "selcountstore"))
				KWindowCollector::CloseReservation( "selcountstore");

			if( KWindowCollector::Find( "selcountsimple2"))
				KWindowCollector::CloseReservation( "selcountsimple2");

			if( pSlot != NULL)
				KWindowCollector::Load( "selcountstore");
		}
		else
		{
			if( KWindowCollector::Find( "selcountsimple2"))
				KWindowCollector::CloseReservation( "selcountsimple2");
			
			if( KWindowCollector::Find( "selcountstore"))
				KWindowCollector::CloseReservation( "selcountstore");

			if( pSlot != NULL)
				KWindowCollector::Load( "selcountsimple2");
		}

	}

	void OnInit()
	{
		if( m_pSlot && m_pSlot->GetSelectCount() > 0)
		{
			SetTexti( "count", m_pSlot->GetSelectCount());		
		}	
		else if( m_pSlot && m_pSlot->GetSelectCount() <= 0)
		{ 
			SetText( "count", "");
		}

		if ( m_byType == ITEM_MOVE || m_byType == ITEM_PRICE || m_byType == ITEM_STORE_SELL || m_byType == ITEM_STORE_BUY )
		{
			SetText( "title", KMsg::Get( 320 ) );
		}
		else if ( m_byType == ITEM_END )
		{
			SetText( "title", KMsg::Get( 321 ) );
			CElement* pElement = FindElement( "all" );

			if ( pElement )
			{
				pElement->m_bShow = FALSE;
			}
		}

		InvalidateRect();
	}

	void OnPaint()
	{
		PaintWithDC();
	}

	void OnCancel()
	{
		m_pSlot = NULL;

		Close();
	}

	void OnOK()
	{
		if ( m_pSlot )
		{
			// 수량
			char buf[ MAX_PATH] = { 0, };
			GetText( "count", buf, MAX_PATH);
			int count = _tstoi( buf);

			if( m_byType == ITEM_MOVE)
			{
				count = min( m_pSlot->m_nSelMax, count);
				if( count < 1)	count = 1;
				m_pSlot->SetSelectCount( count);	
				m_pDestView->OnMessage( CM_SLOT_SELCOUNT, NULL);
				Close();
			}
			else if( m_byType == ITEM_PRICE)
			{
				count = min( m_pSlot->m_nSelMax, count);
				if( count < 1)	count = 1;
				m_pSlot->SetSelectCount( count);		
				UpdateData();
			}
			else if( m_byType == ITEM_END)
			{
				count = min( 999999999, count);

				if( count <= 1)
				{
					count = 1;					
					m_pSlot->SetSelectCount( count);
				}
				m_pSlot->SetSelectPrice( count);	
				m_pDestView->OnMessage( CM_SLOT_SELCOUNT, NULL);
				Close();
			}
			else if( m_byType == ITEM_STORE_SELL || m_byType == ITEM_STORE_BUY )
			{
				count = min( m_pSlot->m_nSelMax, count);
				count = min( 9999, count);
				if( count < 1)	count = 1;
				m_pSlot->SetSelectCount( count);	
				m_pDestView->OnMessage( CM_SLOT_SELCOUNT, NULL);
				Close();
			}
		}	
	}

	void UpdateData()
	{
		if ( m_byType == ITEM_PRICE )
		{
			if( m_pSlot && m_pSlot->GetSelectCount() > 1)
				SetText( "count", "" );			
			else if( m_pSlot && m_pSlot->GetSelectPrice() <= 0)
				SetText( "price", "" );			

			SetText( "title", KMsg::Get( 321 ) );
			CElement* pElement = FindElement( "all");		
			if ( pElement )
				pElement->m_bShow = FALSE;

			InvalidateRect();
			m_byType = ITEM_END;
		}	
	}

	void OnLink( LPCSTR szName, lisp::var varParameter)
	{
		if ( m_pSlot == NULL )
		{
			Close();
			return;
		}

		char buf[ MAX_PATH ] = { 0, };
		BOOL bFlag = TRUE;
		int nNum=0;

		if( strcmp( szName , "0") == 0)			nNum=0;	
		else if( strcmp( szName , "1") == 0)	nNum=1;
		else if( strcmp( szName , "2") == 0)	nNum=2;
		else if( strcmp( szName , "3") == 0)	nNum=3;
		else if( strcmp( szName , "4") == 0)	nNum=4;
		else if( strcmp( szName , "5") == 0)	nNum=5;
		else if( strcmp( szName , "6") == 0)	nNum=6;
		else if( strcmp( szName , "7") == 0)	nNum=7;
		else if( strcmp( szName , "8") == 0)	nNum=8;
		else if( strcmp( szName , "9") == 0)	nNum=9;
		else if( strcmp( szName , "delete") == 0)	nNum=-1;
		else if( strcmp( szName , "all") == 0)	nNum=-2;
		else 
		{
			if( strcmp( szName , "close") == 0)
			{
				m_pSlot->SetSelectCount( 0);	
				m_pDestView->OnMessage( CM_SLOT_SELCOUNT, NULL);
			}

			KHyperView::OnLink( szName, varParameter);
			bFlag = FALSE;
		}

		if ( bFlag )
		{
			GetText( "count", buf, MAX_PATH);
			int count = _tstoi( buf);

			if( nNum >= 0)			count = count *10 +nNum;
			else if( nNum == -1)	count = count /10;
			else if( nNum == -2)	count = m_pSlot->m_nSelMax;

			if( m_byType == ITEM_END)		count = min( 999999999, count);
			else							count = min( m_pSlot->m_nSelMax, count);

			if( count < 1)	count = 1;
			SetTexti( "count", count);
			InvalidateRect();
		}
	}

END

CSlot*		View_SelCountSimple::m_pSlot = NULL;
KHyperView* View_SelCountSimple::m_pDestView = NULL;
BYTE		View_SelCountSimple::m_byType = 0;		// 상점 변경 때문에 





BEGIN( View_SelCountNormal)

static KHyperView*	m_pDestView;
static BYTE			m_byType;
static int			m_nMaxCount;		// sea 2006-03-23

static void Show( KHyperView* pView) {
	m_pDestView = pView;		
	if( KWindowCollector::Find( "selcountNormal"))
		KWindowCollector::CloseReservation( "selcountNormal");

	if( pView != NULL)
		KWindowCollector::Load( "selcountNormal");
}

void OnInit() {			
	SetText( "title", KMsg::Get( 263));
	SetTexti( "count", 0);
	m_nMaxCount = 0;

	InvalidateRect();
}

void OnCancel() 
{
	if( m_byType == 3 || m_byType == 4 )
		m_pDestView->OnSetCount( -1);

	Close();
}
void OnOK(){
	char buf[ MAX_PATH];
	GetText( "count", buf, MAX_PATH);
	int count = _tstoi( buf);

	if( m_byType == 1)			// 도박 시스템 
	{			
		count = max( 20, count);
		count = min( 1000, count);			
	}
	else if( m_byType == 2)		// 도박 시스템 
	{			
		count = max( 100, count);
		count = min( 10000, count);			
	}
	else if( m_byType == 3 || m_byType == 4)		// 요리 & 비약 시스템 sea 2006-03-23
	{				
		count = min(m_nMaxCount, count);	
		count = min(999, count);
		count = max( 0, count);
	}
	else
		count = min( 999999999, count);


	if( count < 0)	count = 0;
	m_pDestView->OnSetCount( count);
	Close();	
}

void UpdateData() {		
	InvalidateRect(); 
}

void OnLink( LPCSTR szName, lisp::var varParameter) {
	char buf[ MAX_PATH];
	BOOL bFlag = TRUE;
	int nNum=0;
	int ncount=0;

	if( strcmp( szName , "0") == 0)			nNum=0;	
	else if( strcmp( szName , "1") == 0)	nNum=1;
	else if( strcmp( szName , "2") == 0)	nNum=2;
	else if( strcmp( szName , "3") == 0)	nNum=3;
	else if( strcmp( szName , "4") == 0)	nNum=4;
	else if( strcmp( szName , "5") == 0)	nNum=5;
	else if( strcmp( szName , "6") == 0)	nNum=6;
	else if( strcmp( szName , "7") == 0)	nNum=7;
	else if( strcmp( szName , "8") == 0)	nNum=8;
	else if( strcmp( szName , "9") == 0)	nNum=9;
	else if( strcmp( szName , "delete") == 0)	nNum=-1;
	else if( strcmp( szName , "all") == 0)	nNum=-2;
	else 
	{
		if( strcmp( szName , "close") == 0)
			OnCancel();

		KHyperView::OnLink( szName, varParameter);
		bFlag = FALSE;
	}

	if( m_byType == 1)
	{
		if( strcmp(szName, "min_button") == 0)
		{
			SetTexti( "count", 20);					
			UpdateData();
		}
		else if( strcmp(szName, "max_button") == 0)
		{
			SetTexti( "count", 1000);					
			UpdateData();
		}
	}
	else if( m_byType == 2)
	{
		if( strcmp(szName, "min_button") == 0)
		{
			SetTexti( "count", 100);					
			UpdateData();
		}
		else if( strcmp(szName, "max_button") == 0)
		{
			SetTexti( "count", 10000);					
			UpdateData();
		}
	}
	else if( m_byType == 3 || m_byType == 4 )
	{
		if( strcmp(szName, "min_button") == 0)
		{
			SetTexti( "count", 1);					
			UpdateData();
		}
		else if( strcmp(szName, "max_button") == 0)
		{			
			SetTexti( "count", min(999, m_nMaxCount));					
			UpdateData();
		}
	}

	if( bFlag)
	{
		GetText( "count", buf, MAX_PATH);
		int count = _tstoi( buf);

		if( nNum >= 0)			count = count *10 +nNum;
		else if( nNum == -1)	count = count /10;
		else if( nNum == -2)	count = 999999999;

		count = min( 999999999, count);

		if( count < 0)	count = 0;

		SetTexti( "count", count);
		InvalidateRect();
	}
}
void OnSetType(BYTE byType)
{
	m_byType =  byType;

	switch(m_byType)
	{
	case 1:
		m_pDestView = (KHyperView*) KWindowCollector::Find("GC_system");		
		SetText("title", KMsg::Get(1170));
		break;
	case 2:
		m_pDestView = (KHyperView*) KWindowCollector::Find("GC_system");		
		SetText("title", KMsg::Get(1170));
		break;
	case 3:
		m_pDestView = (KHyperView*) KWindowCollector::Find("cub");		
		SetText("title", KMsg::Get(329));		// sea 2006-03-23 요리 
		break;
	case 4:
		m_pDestView = (KHyperView*) KWindowCollector::Find("cub");		
		SetText("title", KMsg::Get(707));		// sea 2006-03-23 비약 제조 
		break;

	}
	SetText( "count", "");	
	UpdateData();	
}

void OnSetCount(int nCount)
{ 
	m_nMaxCount = nCount;
}

END
KHyperView* View_SelCountNormal::m_pDestView = NULL;
BYTE		View_SelCountNormal::m_byType = 0;
int		View_SelCountNormal::m_nMaxCount = 0;	// sea 2006-03-23 요리 비약 시스템때문에 추가 


BEGIN( View_PutInStorage)
	enum {
		BORDER = 1,
		SLOTX = 6,
		SLOTY = 12,
		PAGE = 6,
		OFFSETX = 5,
		OFFSETY = 5,
		SIZE = (SLOTX * SLOTY),
	};
	void OnInit() {
		KGameSys::MoveLock();
		const int nSlotSize = LAYOUT_ICON_SIZE + BORDER;
		RECT rcFrame = { m_ptWindow.x + OFFSETX, 
			m_ptWindow.y + OFFSETY, 
			m_ptWindow.x + OFFSETX + nSlotSize  * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
			m_ptWindow.y + OFFSETX + nSlotSize  * PAGE + BORDER};

		m_Frame.m_nCellHeight = nSlotSize;
		m_Frame.m_nPage		= nSlotSize * PAGE;
		m_Frame.m_nFull		= nSlotSize * SLOTY;

		m_Frame.Create( this, &rcFrame);

		for( int i = 0 ; i < SIZE; ++i) {
			m_vSlot[ i].Create( &m_Frame, 
				m_Frame.m_ptWindow.x + nSlotSize * ( i % SLOTX) + BORDER,
				m_Frame.m_ptWindow.y + nSlotSize * ( i / SLOTX) + BORDER,
				CSlot::STOREHOUSE_UP, i);
		}

		UpdateData();
	}

	void OnPaint()
	{

        PaintWithDC();
		for( int i=0; i<SIZE; i++)
		{
			if( m_vSlot[i].m_pMacro)
				m_vSlot[i].OnPaint();
		}
	}

	void UpdateData()
	{
		int nDest = 0;
		for( unsigned int i = 0 ; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
		{
			CSlot& r = m_vSlot[ nDest];
			CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
			KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
			if( pItem && pItem->m_nBigClass != IC_QUEST && !info.IsWearItem()) {
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
				nDest++;
			}
		}

		InvalidateRect();
	}

	void OnDelete() { KGameSys::ReleaseMoveLock(); }

	void OnMessage( int nMessageID, CControl* pCtrl) {
		if( CM_SLOT_CLICK == nMessageID && pCtrl) {
			View_SelCountSimple::Show( NULL, NULL);

			CSlot* pSlot = ( CSlot*) pCtrl;
			KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;

			if( NULL == pItem)
				return;

			BOOL bControl = 0xFFF0 & GetAsyncKeyState( VK_CONTROL);
			if( !bControl)
				ResetSelection();

			if( pItem && pItem->IsPlural() && pSlot->m_nSelMax > 1)
				View_SelCountSimple::Show( this, pSlot);
			else {
				if( pSlot->GetSelectCount() == 0)
					pSlot->SetSelectCount( 1);
				else
					pSlot->SetSelectCount( 0);
			}
		} else if ( CM_SLOT_SELCOUNT == nMessageID) {
			OnChangeSelection();
		}

	}

	void ResetSelection() {
		for( int i = 0; i < SIZE; ++i)
			m_vSlot[ i].SetSelectCount( 0);

		OnChangeSelection();
	}

	void OnLButtonDown(POINT pt, WPARAM wParam) {
		KHyperView::OnLButtonDown( pt, wParam);
		View_SelCountSimple::Show( NULL, NULL);
	}

	void OnChangeSelection() {
		int nMoney = 0;
		for( int i = 0; i < SIZE; ++i) {
			KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlot[ i].m_pMacro;
			if( pItem && pItem->m_nBigClass == IC_MONEY) {
				nMoney += m_vSlot[ i].GetSelectCount();
			}
		}
		SetTexti( "money", nMoney);

		InvalidateRect();
	}

	void OnOK() {
		int nCount = 0;
		for( int i = 0 ; i < SIZE; ++i) {
			CSlot& r = m_vSlot[ i];
			if( r.GetSelectCount() > 0 && r.m_pMacro)			
				nCount++;			
		}

		if( nCount > 255 || nCount < 1)
			return;
		
		// 물건을 맡기는데 Slot * 60전이상 필요			
		if( nCount*60 >= KMainCharInfo::m_nMoney)
		{
			KGameSys::AddInfoMessage( KMsg::Make( 754, nCount*60).c_str(), TEXTCOLOR_INFOMSG);
			return;
		}

		PACKETBUFFER buffer;
		char* pBegin = ( char*) &buffer;
		char* p = pBegin;

		p = WritePacket( p, "db", View_Script::m_nNpcID, nCount);

		// 창고에 넣을 물건중에 돈이 있는지 확인하고 돈을 처음에...
		BOOL bMoney=FALSE;
		for( int i = 0 ; i < SIZE; ++i) {
			CSlot& r = m_vSlot[ i];
			if( r.GetSelectCount() > 0) {
				ASSERT( KMainCharInfo::FindItemFromIID( r.m_nItemID));
				KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlot[ i].m_pMacro;
				if( pItem && pItem->m_nBigClass == IC_MONEY)
				{
					p = WritePacket( p, "dd", r.m_nItemID, r.GetSelectCount());

					bMoney = TRUE;
					break;
				}
			}
		}

		// 만약 맡기는데 돈이 포함되어있지 않으면...맨 앞에 0,0을 준다.
		if( !bMoney)		
		{
			p = WritePacket( p, "dd", 0, 0);
		}

		// 기타 돈 이외의 물건을 묶자.
		for( int i = 0 ; i < SIZE; ++i) {
			CSlot& r = m_vSlot[ i];
			if( r.GetSelectCount() > 0) {
				ASSERT( KMainCharInfo::FindItemFromIID( r.m_nItemID));
				KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlot[ i].m_pMacro;
				if( pItem && pItem->m_nBigClass != IC_MONEY)
				{
					p = WritePacket( p, "dd", r.m_nItemID, r.GetSelectCount());
				}
			}
		}

        KSocket::WritePacketAutoCrc(C2S_PUTINSTORAGE, "m", pBegin, p - pBegin);
		Close();
	}

	void OnSetType( BYTE byType) { InvalidateRect(); }

	CControlEx::CScrollFrame m_Frame;
	CControlEx::CSlot m_vSlot[ SIZE];
END


BEGIN( View_PutOutStorage)
	enum {
        BORDER = 1,
        SLOTX = 6,
        SLOTY = 12,
        PAGE = 6,
        OFFSETX = 5,
        OFFSETY = 5,
        SIZE = (SLOTX * SLOTY),
	};
	void OnInit() {
		KGameSys::MoveLock();

		const int nSlotSize = LAYOUT_ICON_SIZE + BORDER;
		RECT rcFrame = { m_ptWindow.x + OFFSETX, 
			m_ptWindow.y + OFFSETY, 
			m_ptWindow.x + OFFSETX + nSlotSize  * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
			m_ptWindow.y + OFFSETX + nSlotSize  * PAGE + BORDER};

		m_Frame.m_nCellHeight = nSlotSize;
		m_Frame.m_nPage		= nSlotSize * PAGE;
		m_Frame.m_nFull		= nSlotSize * SLOTY;

		m_Frame.Create( this, &rcFrame);

		for( int i = 0 ; i < SIZE; ++i) {
			m_vSlot[ i].Create( &m_Frame, 
				m_Frame.m_ptWindow.x + nSlotSize * ( i % SLOTX) + BORDER,
				m_Frame.m_ptWindow.y + nSlotSize * ( i / SLOTX) + BORDER,
				CSlot::STOREHOUSE_DOWN, i);
		}

        KSocket::WritePacketAutoCrc(C2S_STORAGEINFO, "");
	}

	char* ProcessPacket( char* p)
	{
		KMainCharInfo::m_vItemInfoTmp.clear();
		BYTE byCount;
		p = ReadPacket( p, "b", &byCount);
		for( BYTE b = 0; b < byCount; ++b){
			CItemInfo info;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
           		p = ReadPacket( p, "wdbddbbbbbbbbbbb", 
				&info.wIndex,
				&info.nIID,
				&info.byPrefix,
				&info.wInfo,
				&info.nNum,
				&info.byMaxEnd,
				&info.byCurEnd,
				&info.bySetGem,
				&info.byXAttack,
				&info.byXMagic,
				&info.byXDefense,
				&info.byXHit,
				&info.byXDodge,
				&info.byProtectNum,
				&info.byWeaponLevel,
				&info.byCorrectionAddNum);

#else

			p = ReadPacket( p, "wdbbdbbbbbbbbbbb", 
				&info.wIndex,
				&info.nIID,
				&info.byPrefix,
				&info.byInfo,
				&info.nNum,
				&info.byMaxEnd,
				&info.byCurEnd,
				&info.bySetGem,
				&info.byXAttack,
				&info.byXMagic,
				&info.byXDefense,
				&info.byXHit,
				&info.byXDodge,
				&info.byProtectNum,
				&info.byWeaponLevel,
				&info.byCorrectionAddNum);
#endif 
			KMainCharInfo::m_vItemInfoTmp.push_back( info);
		}
		
		int nDest = 0;
		for( unsigned int i = 0 ; i < KMainCharInfo::m_vItemInfoTmp.size() && nDest < SIZE; ++i)
		{
			CSlot& r = m_vSlot[ nDest];
			CItemInfo& info = KMainCharInfo::m_vItemInfoTmp[ i];
			KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
			if( pItem && !info.IsWearItem()) {
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
				nDest++;
			}
		}
		
		InvalidateRect();
		return p;
	}

	void OnDelete() { KGameSys::ReleaseMoveLock(); }

	void OnMessage( int nMessageID, CControl* pCtrl) {
		if( CM_SLOT_CLICK == nMessageID && pCtrl) {
			View_SelCountSimple::Show( NULL, NULL);
			CSlot* pSlot = ( CSlot*) pCtrl;
			KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;

			if( NULL == pItem)
				return;

			BOOL bControl = 0xFFF0 & GetAsyncKeyState( VK_CONTROL);
			if( !bControl)
				ResetSelection();

			if( pItem && pItem->IsPlural() && pSlot->m_nSelMax > 1)
				View_SelCountSimple::Show( this, pSlot);
			else {
				if( pSlot->GetSelectCount() == 0)
					pSlot->SetSelectCount( 1);
				else
					pSlot->SetSelectCount( 0);
			}
		} else if ( CM_SLOT_SELCOUNT == nMessageID) {
			OnChangeSelection();
		}
	}

	void ResetSelection() {
		for( int i = 0; i < SIZE; ++i)
			m_vSlot[ i].SetSelectCount( 0);

		OnChangeSelection();
	}

	void OnLButtonDown(POINT pt, WPARAM wParam) {
		KHyperView::OnLButtonDown( pt, wParam);
		View_SelCountSimple::Show( NULL, NULL);
	}

	void OnChangeSelection() {
		int nMoney = 0;
		for( int i = 0; i < SIZE; ++i) {
			KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlot[ i].m_pMacro;
			if( pItem && pItem->m_nBigClass == IC_MONEY) {
				nMoney += m_vSlot[ i].GetSelectCount();
			}
		}
		SetTexti( "money", nMoney);

		InvalidateRect();
	}

	void OnOK() {
		int nCount = 0;
		for( int i = 0 ; i < SIZE; ++i) {
			CSlot& r = m_vSlot[ i];
			if( r.GetSelectCount() > 0 && r.m_pMacro) {
				ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));
				KMacro::CItem* pItem = (KMacro::CItem*) r.m_pMacro;
				nCount++;
			}
		}

		if( nCount > 255 || nCount < 1)
			return;

		PACKETBUFFER buffer;
		char* pBegin = ( char*) &buffer;
		char* p = pBegin;

		p = WritePacket( p, "db", View_Script::m_nNpcID, nCount);

		for( int i = 0 ; i < SIZE; ++i)
		{
			CSlot& r = m_vSlot[ i];
			if( r.GetSelectCount() > 0) {
				ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));

				p = WritePacket( p, "dd", r.m_nItemID, r.GetSelectCount());
			}
		}
		
        KSocket::WritePacketAutoCrc(C2S_PUTOUTSTORAGE, "m", &buffer, p - pBegin);
		Close();
	}

	void OnSetType( BYTE byType) { InvalidateRect(); }

	void OnPaint()
	{
		PaintWithDC();
		for( int i=0; i<SIZE; i++)
		{
			if( m_vSlot[i].m_pMacro)
				m_vSlot[i].OnPaint();
		}
	}

	CControlEx::CScrollFrame m_Frame;
	CControlEx::CSlot m_vSlot[ SIZE];
END

BEGIN( View_Quest)

	static BOOL s_bShowPosition;
	static int	s_nX;
	static int	s_nY;


	void OnInit()
	{

		UpdateData();
	}


	void OnMessage( int nType, CControl* pFrom)
	{
		if( nType == CControl::CM_LIST_SELCHANGE)
		{
            // 임무창은 3가지 영역으로 되어 있다.
            // 사건,임무의 리스트를 보여주는창, 
            // 관련된 시나리오 창, 
            // 실제 할일을 보여주는 창
			SetText( "taskcontent", "");
			SetText( "flagcontent", "");
			s_bShowPosition = FALSE;

            // 마우스에 의해 사건이나 임무가 선택되어 진다면 임무매크로를 찾아서 문자열을 보여준다.
			CControlEx::CListBox* pListBox = (CControlEx::CListBox*) pFrom;
			LPCTSTR pSelText = pListBox->GetSelText();
			if( pSelText)
			{
				for( KMacro::CTask::t_map::iterator it = KMacro::CTask::s_map.begin(); it != KMacro::CTask::s_map.end(); ++it)
				{
					KMacro::CTask& rTask = (*it).second;
					if( strcmp( pSelText , rTask.m_szName.c_str()) == 0)
					{
						KMainCharInfo::QuestInfo* pInfo = KMainCharInfo::FindQuestInfo( (*it).first);					

						for ( DWORD dwFlagNumber=0; dwFlagNumber<rTask.m_vFlag.size(); dwFlagNumber++ )
						{
							if ( rTask.m_vFlag[dwFlagNumber].m_nKey == pInfo->byFlag )
							{
								SetText( "taskcontent", rTask.m_szDesc.c_str());
								SetText( "flagcontent", rTask.m_vFlag[ dwFlagNumber].m_szDesc.c_str());
								s_nX = rTask.m_vFlag[ dwFlagNumber].m_nX;
								s_nY = rTask.m_vFlag[ dwFlagNumber].m_nY;
								s_bShowPosition = TRUE;
								break;
							}
						}
						return;
					}
				}
			}
		}
	}

	void OnPaint()
	{
		PaintWithDC();

	}

	void UpdateData()
	{
		SetText( "taskcontent", "");
		SetText( "flagcontent", "");
		s_bShowPosition = FALSE;

        // 임무 리스트를 찾고 현재 박스를 지운다.
		HyperElement::CList* pTaskList = ( HyperElement::CList*) FindElement( "tasklist");
		if( pTaskList)
			pTaskList->m_listbox.Clear();

        // 캐릭터의 임무 상태를 파악해서 리스트에 보여준다.
		for( KMainCharInfo::t_QuestInfo::iterator it = KMainCharInfo::m_vQuestInfo.begin();
			it != KMainCharInfo::m_vQuestInfo.end();
			++it)
		{
			if( (*it).byClear)
				continue;

			KMacro::CTask* pTaskInfo = KMacro::CTask::Find( (*it).byNumber);

			if( pTaskList && pTaskInfo)
			{
				pTaskList->AddString( pTaskInfo->m_szName.c_str(), RGB( 255, 255, 255));
			}
		}


		InvalidateRect();
	}

	void OnDelete()
	{
		s_bShowPosition = FALSE;
	}
END

BOOL	View_Quest::s_bShowPosition = FALSE;
int		View_Quest::s_nX = 0;
int		View_Quest::s_nY = 0;

BEGIN( View_Party)
	enum
	{ 
		OFFSETX = 5,
		OFFSETY = 5,
		SIZE	= 6,
		WIDTH	= 200,

		HEIGHT	= 40,
	};

 
	CHyperView	m_vView[ SIZE ];

	void OnInit()
	{
		RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + WIDTH, m_ptWindow.y + HEIGHT };
		OffsetRect( &rc, OFFSETX, OFFSETY );

		for ( int i = 0 ; i < SIZE; ++i )
		{
			m_vView[ i ].PresetFont( m_hFont, m_nFontHeight );
			m_vView[ i ].Load( "party_element" );
			m_vView[ i ].Create( this, &rc );
			OffsetRect( &rc, 0, HEIGHT );
		}


		UpdateData();
	}

	void UpdateData()
	{
		for ( unsigned int i = 0; i < SIZE; ++i )
		{
			if ( i < KPartySystem::m_vParty.size() )
			{
				m_vView[ i ].SetText( "name", KPartySystem::m_vParty[ i ].name.c_str() );
				m_vView[ i ].SetTexti( "level", KPartySystem::m_vParty[ i ].level );				

				if ( m_vView[ i ].m_pRoot )
				{
					HyperElement::CProgressBar* pBar = ( HyperElement::CProgressBar*) m_vView[ i ].m_pRoot->FindElement( "hp" );
					if ( pBar)
					{
						pBar->m_bar.m_nColor = CProgress::HPIMG;
						pBar->m_bar.SetProgress( KPartySystem::m_vParty[ i ].hp);
					}
				}

				KMacro::CJobSystem* pJob = KMacro::CJobSystem::Find( KPartySystem::m_vParty[ i ].job );
				if ( pJob )
				{
					m_vView[ i ].SetText( "grade", pJob->m_szName.c_str() );
				}
			}
			else
			{
				m_vView[ i ].SetText( "name"	, "" );
				m_vView[ i ].SetText( "level", "" );

				if ( m_vView[ i].m_pRoot )
				{
					HyperElement::CProgressBar* pBar = (HyperElement::CProgressBar*)m_vView[ i ].m_pRoot->FindElement( "hp" );
					if ( pBar )
					{
						pBar->m_bar.m_nColor = CProgress::HPIMG;
						pBar->m_bar.SetProgress( 0.0f);
					}
				}

				m_vView[ i ].SetText( "grade", "" );
			}

		}		
		InvalidateRect();
	}

	void OnPaint()
	{
		PaintWithDC();

	}

	void OnLink( LPCSTR szName, lisp::var param)
	{
		if( stricmp( szName, "break") == 0 && !KPartySystem::m_vParty.empty())
		{
            KSocket::WritePacketAutoCrc(C2S_LEAVEPARTY, "");
		}
		else
			KHyperView::OnLink( szName, param);
	}

	void OnMessage( int nType, CControl* pFrom )
	{
		if ( nType == CM_VIEW_LBDOWN || nType == CM_VIEW_RBDOWN )
		{
			std::string text;
			( (CHyperView*)pFrom )->GetText( "name", &text );

			if ( !text.empty() )
			{

				KGameSys::SelectPlayer( text.c_str(), ( nType == CM_VIEW_LBDOWN ? SK_LBUTTON : SK_RBUTTON ) );
			}
		}
		else 
		{
			CControl::OnMessage( nType, pFrom );
		}
	}
END

//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
BEGIN( View_Cannon)
	enum { 
		OFFSETX = 5,
		OFFSETY = 5,
		SIZE	= 6,
		WIDTH	= 200,
		HEIGHT	= 60,
	};

	void OnInit() 
	{
		RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + WIDTH, m_ptWindow.y + HEIGHT};
		OffsetRect( &rc, WIDTH, HEIGHT);

		InvalidateRect();
	}

	void OnLink( LPCSTR szName, lisp::var param)
	{
		if( stricmp( szName, "ButtonOn") == 0)
		{
			if(CGame_Character::m_Master && CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON 
				&& KGameSys::m_bMoveLockCannon && KGameSys::m_byCannonRtating == 2)  // 패킷 완성되면 KGameSys::m_byCannonRtating == 2 ->> 이렇게 해야 한다.
			{
				KGameSys::m_bCannonReady = TRUE; //프로그래스바 작동 시작 단계.(프로그래스 바 작동상태 체크 변수)

				KGameSys::m_bCannonContinue = 0;

				KHyperView* pView = NULL;
				pView = (KHyperView*) KWindowCollector::Find( "cannonready");
				if( pView == NULL)							 
					KWindowCollector::Load( "cannonready");
				else					
					pView->UpdateData();
			}
		}
		else if( stricmp( szName, "ButtonOnContinue" ) == 0)
		{
			if(CGame_Character::m_Master && CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON 
				&& KGameSys::m_bMoveLockCannon && KGameSys::m_byCannonRtating == 2)  // 패킷 완성되면 KGameSys::m_byCannonRtating == 2 ->> 이렇게 해야 한다.
			{
				KGameSys::m_bCannonReady = TRUE; //프로그래스바 작동 시작 단계.(프로그래스 바 작동상태 체크 변수)

				KHyperView* pView = NULL;
				pView = (KHyperView*) KWindowCollector::Find( "cannonready");

				if( pView == NULL)							 
					KWindowCollector::Load( "cannonready");
				else					
					pView->UpdateData();

				KGameSys::m_bCannonContinue = 1;
			}
		}
		/*
		else if( stricmp( szName, "CannonCancel" ) == 0)
		{
				KGameSys::m_bCannonReady = FALSE;
				KGameSys::m_bCannonContinue = 0;
		}
		*/
		else if( stricmp( szName, "CannonDelete" ) == 0)  //대포에서 하차
		{
			if(CGame_Character::m_Master && CGame_Character::m_nCannonID != -1)
			{
				KGameSys::m_bCannonContinue = 0;
                KSocket::WritePacketAutoCrc(C2S_SIEGEGUNCONTROL,"bd", 1, CGame_Character::m_nCannonID);
			}
		}
	}
END



BEGIN( View_PartySmall)
enum { 
	OFFSETX = 5,
	OFFSETY = 5,
	SIZE	= 6,
	WIDTH	= 140,
	HEIGHT	= 30,
};

CHyperView	m_vView[ SIZE ];

void OnInit()
{
	RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + WIDTH, m_ptWindow.y + HEIGHT };
	OffsetRect( &rc, OFFSETX, OFFSETY );

	for ( int i = 0 ; i < SIZE; ++i )
	{
		m_vView[ i ].PresetFont( m_hFont, m_nFontHeight );
		m_vView[ i ].Load( "party_elementSmall" );
		m_vView[ i ].Create( this, &rc );

		OffsetRect( &rc, 0, HEIGHT );
	}


	UpdateData();
}

void UpdateData()
{
	for( unsigned int i = 0; i < SIZE; ++i)
	{
		if( i < KPartySystem::m_vParty.size())
		{
			m_vView[ i].SetText( "name", KPartySystem::m_vParty[ i].name.c_str());
			if( m_vView[ i].m_pRoot)
			{
				HyperElement::CProgressBar* pBar = ( HyperElement::CProgressBar*) m_vView[ i].m_pRoot->FindElement( "hp");
				if( pBar)	pBar->m_bar.SetProgress( KPartySystem::m_vParty[ i].hp);
			}
		}
		else
		{
			m_vView[ i].SetText( "name"	, "");
			if( m_vView[ i].m_pRoot)
			{
				HyperElement::CProgressBar* pBar = ( HyperElement::CProgressBar*) m_vView[ i].m_pRoot->FindElement( "hp");
				if( pBar)
					pBar->m_bar.SetProgress( 0.0f);
			}
		}

	}		
	InvalidateRect();
}

void OnCancel()
{
	// 파티창은 항상 띄워져 있는 창이므로 ESC키를 누를 경우 
	// 다른 창이 있는걸 확인하고 있으면 '닫고' 없으면 'optionmain'창을 띄우자
	if( KWindowCollector::CloseTop())
		return;

	if( NULL == KWindowCollector::Find( "optionmain"))
	{
		KWindowCollector::Load( "optionmain");
		return;
	}
}

void OnMessage( int nType, CControl* pFrom)
{
	if( nType == CM_VIEW_LBDOWN || nType == CM_VIEW_RBDOWN )
	{
		std::string text;
		(( CHyperView*)pFrom)->GetText( "name", &text);
		if( !text.empty())
			KGameSys::SelectPlayer( text.c_str(), (nType==CM_VIEW_LBDOWN?SK_LBUTTON:SK_RBUTTON) );
	}
	else 
		CControl::OnMessage( nType, pFrom);
}
END



BEGIN( View_LearnSkill)
	
	enum { MAX_LIST = 19,};
	int m_vWorking[ MAX_LIST];
	static int m_nSkillTeacher;


	BOOL IsScript() { return TRUE;}

	void OnInit() {
		KGameSys::MoveLock();


		ZeroMemory( m_vWorking, sizeof( m_vWorking));
		UpdateData();
	}

	void OnDelete() { KGameSys::ReleaseMoveLock(); }

	void UpdateData() {
		SetTexti( "point", KMainCharInfo::m_wSupoint);

		KMacro::CSkillTeacher* pSkillTeacher = NULL;

		int nSkillTeacher = m_nSkillTeacher;
		if( KGameSys::m_dwSystem & ( 1 << SYS_TESTSRV) && KGameSys::ChkCountryCode( KGameSys::KOR))
			nSkillTeacher = nSkillTeacher + 100;
		else
		{
			if( KGameSys::ChkCountryCode( KGameSys::ENG))
				nSkillTeacher = nSkillTeacher + 200;
			else if( KGameSys::ChkCountryCode( KGameSys::CHI))
				nSkillTeacher = nSkillTeacher + 300;
		}

		pSkillTeacher = KMacro::CSkillTeacher::Find( nSkillTeacher);
		NULL_CHECK( pSkillTeacher);

		char buf[ MAX_PATH];
		CElement* pElement = NULL;
		int i;

		for( i = 0; i < MAX_LIST; ++i) {	
			sprintf( buf, "button%01d", i);
			pElement = FindElement( buf);
			if( pElement) pElement->m_bShow = FALSE;				//pElement 는 리스트를 의미...m_bShow 는 리스트의 show 여부
			sprintf( buf, "skillname%01d", i);
			pElement = FindElement( buf);
			if( pElement) pElement->m_bShow = FALSE;
			sprintf( buf, "grade%01d", i);
			pElement = FindElement( buf);
			if( pElement) pElement->m_bShow = FALSE;
		}

		int nCur = 0;
		for( KMacro::CSkillTeacher::t_skills::iterator it = pSkillTeacher->m_vSkills.begin(); it != pSkillTeacher->m_vSkills.end(); ++it)
		{
			if( nCur >= MAX_LIST)
				break;

			KMacro::CSkill* pSkill = KMacro::FindSkill( *it, pSkillTeacher->m_byLimit);
			if( pSkill) {
				// LEVEL
				int level = KMainCharInfo::LearnSkillLevel( *it);
				BOOL bShow = TRUE;

				// 기본 스킬이면서 한계레벨이 1이면 안보여준다.
				if( pSkill->m_byBasicSkill && pSkill->m_byLastLevel[0] == 1)
					bShow = FALSE;

				if( bShow)
				{
					// NAME
					sprintf( buf, "skillname%01d", nCur);
					SetText( buf, pSkill->GetName());
					pElement = FindElement( buf);
					if( pElement) pElement->m_bShow = TRUE;
					
					// 추가 제한 알림
					BOOL bEnableLearn = TRUE;

					if ( pSkillTeacher->m_byLimit != KMainCharInfo::m_byJob )
						bEnableLearn = FALSE;
					if( pSkill->m_byJobLimit != KMainCharInfo::m_byJob && pSkill->m_byJobLimit != 0xff )
						bEnableLearn = FALSE;

					if( pSkill->m_byJobLimit != KMainCharInfo::m_byJob && pSkill->m_byJobLimit != 0xff )
						level = 0;

					sprintf( buf, "grade%01d", nCur);
					SetTexti( buf, level);

					pElement = FindElement( buf);
					if( pElement) pElement->m_bShow = TRUE;

					// Tip
					sprintf( buf, "skillname%01d", nCur);
					std::string tip;
					pSkill->GetToolTipString( tip, level);

					// NextLevel Tip
					for( i=0; i<MAXSKILLLEVEL; i++)
					{
						if( pSkill->m_byLastLevel[i] == 0) {
							if( level < pSkill->m_byLastLevel[i-1]) {
								tip += S_COLOR_WHITE ENDL;
								tip += KMsg::Make( 203, level+1);
								KMacro::CSkill::m_n_EVALREF_SKILLLEVEL = level+1;
								std::string nexttip;
								pSkill->GetAbilityString( nexttip);
								tip += nexttip;
							}
						}
					}

					// 직업 제한
					if( bEnableLearn == FALSE) {
						tip += S_COLOR_ORANGE ENDL "--------------------------------" ENDL S_COLOR_RED;
					} else 
						tip += S_COLOR_ORANGE ENDL "--------------------------------" ENDL S_COLOR_ORANGE;

					KMacro::CJobSystem* pJobInfo = KMacro::CJobSystem::Find( pSkill->m_byJobLimit);
					
					if( pJobInfo)
					{
						tip += KMsg::Make( 198, pJobInfo->m_szName.c_str() );
					}

					if( bEnableLearn) {
						BYTE byLevel=0, byAddLevel=0;						
						int nTempIndex=0;
						for( i=0; i<MAXSKILLLEVEL; i++)
						{
							// 레벨 제한
							byAddLevel = byLevel = pSkill->m_byLevelLimit[i];
							if( byLevel <= KMainCharInfo::m_byLevel && byLevel != 0)
							{
								if( pSkill->m_byLastLevel[i] > level) 
								{
									if( i==0 && (KMainCharInfo::m_byLevel - byLevel) >= level)
									{
										tip += ENDL S_COLOR_ORANGE;
										byAddLevel += level;
									}
									else if( i!=0 && (KMainCharInfo::m_byLevel - byLevel) >= (level - pSkill->m_byLastLevel[i-1]) )									
									{
										tip += ENDL S_COLOR_ORANGE;		
										byAddLevel += level - pSkill->m_byLastLevel[i-1];
									}
									else
									{
										tip += ENDL S_COLOR_RED;
										byAddLevel = KMainCharInfo::m_byLevel +1;
										bEnableLearn = FALSE;
									}
									nTempIndex = i;
									break;
								}
							}
							else if( byLevel > KMainCharInfo::m_byLevel && byLevel != 0)
							{
								tip += ENDL S_COLOR_RED;
								bEnableLearn = FALSE;
								nTempIndex = i;
								break;
							}
							else if( byLevel == 0)
							{
								tip += ENDL S_COLOR_ORANGE;								
								bEnableLearn = FALSE;
								nTempIndex = i-1;
								byAddLevel = pSkill->m_byLevelLimit[i-1];//+pSkill->m_byLastLevel[i-1];
								break;
							}
						}

						tip += KMsg::Make( 199, byAddLevel);
                        tip += ENDL; 
                      
						// 관직 제한(2차전직부터 2가지 직업으로 갈라짐)
						// 1 2 4 8
						if( KMainCharInfo::m_byGrade == 1)
						{
							if( pSkill->m_byGradeLimit != 1)
							{
								tip += ENDL S_COLOR_RED;
								bEnableLearn = FALSE;
							}
							else
								tip += ENDL S_COLOR_ORANGE;
						}
						else if( KMainCharInfo::m_byGrade == 3)
						{
							if( pSkill->m_byGradeLimit > 3)
							{
								tip += ENDL S_COLOR_RED;
								bEnableLearn = FALSE;
							}
							else
								tip += ENDL S_COLOR_ORANGE;
						}
						else if( KMainCharInfo::m_byGrade == 7)
						{
							if( pSkill->m_byGradeLimit == 11)
							{
								tip += ENDL S_COLOR_RED;
								bEnableLearn = FALSE;
							}
							else
								tip += ENDL S_COLOR_ORANGE;
						}
						else if( KMainCharInfo::m_byGrade == 11)
						{
							if( pSkill->m_byGradeLimit == 7)
							{
								tip += ENDL S_COLOR_RED;
								bEnableLearn = FALSE;
							}
							else
								tip += ENDL S_COLOR_ORANGE;
						}

						if( pJobInfo)
							tip += KMsg::Make( 200, pJobInfo->GetGrade(pSkill->m_byGradeLimit) );

						KMacro::CSkill* pCondition = 0;
						if ( pSkill->m_byCondition[0] && pSkill->m_byCondition[1] )
							pCondition = KMacro::FindSkill( pSkill->m_byCondition[0], pSkillTeacher->m_byLimit);
						if ( pCondition )
						{
							int conditionlevel = KMainCharInfo::LearnSkillLevel(pCondition->m_nSkillAction);
							if ( pSkill->m_byCondition[1] > conditionlevel ) {
								tip += ENDL S_COLOR_RED;
								bEnableLearn = FALSE;
							} else 
								tip += ENDL S_COLOR_ORANGE;
							tip += KMsg::Make( 285, pCondition->GetName(), pSkill->m_byCondition[1] );
						}

						// 기본 스킬의 첫번째 level은 자동으로 찍힌다.
						// 그러니 스킬을 배울 수 있는 레벨이라도 +)버튼이 나오면 안된다.
						if( pSkill->m_byBasicSkill && KMainCharInfo::m_byLevel == byLevel && nTempIndex == 0)
						{
							bEnableLearn = FALSE;
						}					
					}								
					
					HyperElement::CElement* pElement = FindElement( buf);
					if( pElement)
						pElement->m_strTip = tip;

					// Button
					sprintf( buf, "button%01d", nCur);
					HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( buf);
					if( pButton)
					{
						if( bEnableLearn)
						{
							for( i=0; i<MAXSKILLLEVEL; i++)
							{
								if( (pSkill->m_byLevelLimit[i] > KMainCharInfo::m_byLevel) || pSkill->m_byLevelLimit[i] == 0)
								{	
									bEnableLearn = FALSE;
									break;
								}
								else
								{
									if( pSkill->m_byLastLevel[i] > level)
									{
										bEnableLearn = TRUE;
										break;
									}
								}
							}
						}
						pButton->m_bShow = bEnableLearn && KMainCharInfo::m_wSupoint > 0;
					}

					m_vWorking[ nCur++] = (*it);
				}
			}
		}

		InvalidateRect();
	}

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( strncmp( szName, "button", 6) == 0) {
			char chTemp[ 6]={NULL,};
			strncpy( &chTemp[0], &szName[ 6], 1);
			if( strncmp( &szName[ 7], "", 1))
				strncpy( &chTemp[1], &szName[ 7], 1);

			int nIndex = _tstoi( chTemp);
			if( nIndex >= 0 && nIndex < MAX_LIST) {				
				BYTE byDestSkill = m_vWorking[ nIndex];
				int nCurLevel = KMainCharInfo::LearnSkillLevel( byDestSkill);
                KSocket::WritePacketAutoCrc( (nCurLevel==0)?C2S_LEARNSKILL:C2S_SKILLUP, "b", byDestSkill );
			}
		}
		else
			KHyperView::OnLink( szName, varParameter);
	}

	void OnCancel() { Close(); }
END
int View_LearnSkill::m_nSkillTeacher = -1;



BEGIN( View_Trade)

// LAYOUT_ICON_SIZE
enum {
	BORDER = 1,
	SLOTX = 6,
	SLOTY = 12,
	PAGE = 6,
	OFFSETX = 5,
	OFFSETY = 5,
	SIZE = (SLOTX * SLOTY),
	LINE = 1,

	LISTX = 6,
	LISTY = 2,
	LISTSIZE = LISTX * LISTY
};

void OnInit() {		
	KGameSys::MoveLock();


	// 영문서버에서는 캐릭터 레벨 11이상이 아니면 아이템을 버리거나 거래를 할 수 없다.
	if( KGameSys::ChkCountryCode( KGameSys::ENG) && KMainCharInfo::m_byLevel <= 10)
	{
		KGameSys::AddInfoMessage( KMsg::Make(897, 11).c_str(), TEXTCOLOR_FAILED);
		Close();
		return;
	}





	KGameSys::AddInfoMessage( KMsg::Get( 188));

	const int nSlotSize = LAYOUT_ICON_SIZE + BORDER;
	m_bUpload = FALSE;
	m_bEndTrade = 0;
	m_nMyUploadMoney = 0;

	RECT rcFrame = { m_ptWindow.x + OFFSETX, 
		m_ptWindow.y + OFFSETY, 
		m_ptWindow.x + OFFSETX + nSlotSize  * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
		m_ptWindow.y + OFFSETX + nSlotSize  * PAGE + BORDER};

	m_ctrlScrollFrame.m_nCellHeight = nSlotSize;
	m_ctrlScrollFrame.m_nPage		= nSlotSize * PAGE;
	m_ctrlScrollFrame.m_nFull		= nSlotSize * SLOTY;

	m_ctrlScrollFrame.Create( this, &rcFrame);

	for( int i = 0 ; i < SIZE; ++i) {
		m_vSlotUpload[ i].Create( &m_ctrlScrollFrame, 
			m_ctrlScrollFrame.m_ptWindow.x + nSlotSize * ( i % SLOTX) + BORDER,
			m_ctrlScrollFrame.m_ptWindow.y + nSlotSize * ( i / SLOTX) + BORDER,
			CSlot::TRADE_UPLOAD, i);
	}

	HyperElement::CPosition* pPosPartner = ( HyperElement::CPosition* ) FindElement( "partnerlist");
	HyperElement::CPosition* pPosMy = ( HyperElement::CPosition* ) FindElement( "mylist");

	ASSERT( pPosPartner && pPosMy);
	if( pPosPartner && pPosMy) {
		for( int i = 0 ; i < LISTSIZE; ++i) {

			m_vSlotPartnerList[ i].Create( this,
				m_ptWindow.x + pPosPartner->m_ptPosition.x + nSlotSize * ( i % LISTX),
				m_ptWindow.y + pPosPartner->m_ptPosition.y + nSlotSize * ( i / LISTX) + 20,
				CSlot::TRADE_PARTNERSLOT, i);

			m_vSlotMyList[ i].Create( this,
				m_ptWindow.x + pPosMy->m_ptPosition.x + nSlotSize * ( i % LISTX),
				m_ptWindow.y + pPosMy->m_ptPosition.y + nSlotSize * ( i / LISTX) + 20,
				CSlot::TRADE_MYSLOT, i);
		}
	}

	int nDest = 0;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
	for( unsigned int i = 0 ; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
	{
		CSlot& r = m_vSlotUpload[ nDest];
		CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
		KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
		if( pItem &&				
			pItem->m_nBigClass != IC_QUEST &&				
			!info.IsWearItem() &&
			!(info.wInfo & ITEM_OWN)) {

				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
				nDest++;
			}
	}
#else	
	for( unsigned int i = 0 ; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
	{
		CSlot& r = m_vSlotUpload[ nDest];
		CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
		KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
		if( pItem &&				
			pItem->m_nBigClass != IC_QUEST &&				
			!info.IsWearItem() &&
			!(info.byInfo & ITEM_OWN)) {
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
				nDest++;
			}
	}
#endif
	SetText( "myname", KMainCharInfo::m_szName.c_str());

	CGameTarget* pTarget = CGame_Character::FindCharacter( m_nDestID);
	if( pTarget)
		SetText( "partnername", pTarget->m_pCharaterName);

	InvalidateRect();
}

void OnDelete() {
	if( m_bEndTrade == 0 ) {
        KSocket::WritePacketAutoCrc(C2S_CANCELTRADE, "");
		m_bEndTrade = 2;
	}
	KMainCharInfo::m_vItemInfoTmp.clear();

	View_SelCountSimple::Show( NULL, NULL);
	KGameSys::ReleaseMoveLock();
}

void OnPaint()
{
	PaintWithDC();

	int i;
	for( i=0; i<LISTSIZE; i++)	
	{
		if( m_vSlotPartnerList[i].m_pMacro)
			m_vSlotPartnerList[i].OnPaint();

		if( m_vSlotMyList[i].m_pMacro)
			m_vSlotMyList[i].OnPaint();
	}

	for( i=0; i<SIZE; i++)	
	{
		if( m_vSlotUpload[i].m_pMacro)
			m_vSlotUpload[i].OnPaint();
	}		
}

void OnMessage( int nMessageID, CControl* pCtrl) {
	if( CM_SLOT_CLICK == nMessageID && pCtrl) {
		if( m_bUpload) {				
			KGameSys::AddInfoMessage( KMsg::Get( 165));
			return;
		}
		View_SelCountSimple::Show( NULL, NULL);

		CSlot* pSlot = ( CSlot*) pCtrl;
		KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;
		if( NULL == pItem)
			return;

		BOOL bControl = 0xFFF0 & GetAsyncKeyState( VK_CONTROL);			
		if( !bControl)
			ResetSelection();

		if( pItem && pItem->IsPlural() && pSlot->m_nSelMax > 1)
			View_SelCountSimple::Show( this, pSlot);
		else {
			if( pSlot->GetSelectCount() == 0)
				pSlot->SetSelectCount( 1);
			else
				pSlot->SetSelectCount( 0);
		}

	} else if ( CM_SLOT_SELCOUNT == nMessageID) {
		UpdateData();
	}
}

void ResetSelection() {
	for( int i = 0; i < SIZE; ++i)
		m_vSlotUpload[ i].SetSelectCount( 0);

	SetTexti( "uploadmoney", 0);
	m_nMyUploadMoney = 0;
	InvalidateRect();
}

void OnTrade() {
	if( m_bEndTrade) {			
		KGameSys::AddInfoMessage( KMsg::Get( 171));
		return;
	}
    KSocket::WritePacketAutoCrc(C2S_TRADEITEM, "");
	m_bEndTrade = 1;
	m_bUpload = TRUE;
}

void OnCancel() {
	if( m_bEndTrade) {			
		KGameSys::AddInfoMessage( KMsg::Get( 171));
		return;
	}
    KSocket::WritePacketAutoCrc(C2S_CANCELTRADE, "");
	m_bEndTrade = 2;
	Close();
}

void Close() {
	KMainCharInfo::m_vItemInfoTmp.clear();
	KHyperView::Close();
}

void Upload() {		
	if( m_bUpload) {
		KGameSys::AddInfoMessage( KMsg::Get( 165));
		return;
	}

	// 깃발 아이템은 같은 길드의 정식구성원하고만 거래가 가능하다.
	for( int i = 0; i < SIZE; ++i)
	{
		KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlotUpload[ i].m_pMacro;
		if( pItem && m_vSlotUpload[ i].GetSelectCount() > 0 && pItem->m_nSmallClass == ISC_STANDARD)
		{
			CGameTarget* pTarget = CGame_Character::FindCharacter( m_nDestID);
			if( pTarget)
			{
				int nClassLevel = KGuildSystem::Get_GuildMemberClass( (char*)pTarget->m_pCharaterName);
				if(	nClassLevel > 5 || nClassLevel == -1)
				{
					KGameSys::AddInfoMessage( KMsg::Get( 807), TEXTCOLOR_FAILED);
					return;
				}
			}				
		}				
	}

	int nCount = 0;
	for( int i = 0; i < SIZE; ++i) {
		KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlotUpload[ i].m_pMacro;
		if( pItem && m_vSlotUpload[ i].GetSelectCount() > 0)
			nCount++;
	}
	if( nCount == 0) {
		KGameSys::AddInfoMessage( KMsg::Get( 170));
		return;
	}
	if( nCount > LISTSIZE) {
		KGameSys::AddInfoMessage( KMsg::Get( 173));
		return;
	}
	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;

	p = WritePacket( p, "b", nCount);

	int nMySlot = 0;
	for( int i = 0; i < SIZE; ++i) {
		KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlotUpload[ i].m_pMacro;
		if( pItem && m_vSlotUpload[ i].GetSelectCount() > 0) {
			p = WritePacket( p, "dd", m_vSlotUpload[ i].m_nItemID, m_vSlotUpload[ i].GetSelectCount());

			ASSERT( nMySlot < LISTSIZE);
			if( nMySlot < LISTSIZE) {
				m_vSlotMyList[ nMySlot].SetMacro( m_vSlotUpload[ i].GetMacro());
				m_vSlotMyList[ nMySlot].m_nItemID = m_vSlotUpload[ i].m_nItemID;
				if( pItem->m_nBigClass == IC_TRANSFORM)
					m_vSlotMyList[ nMySlot].SetSelectCount( 1);
				else
					m_vSlotMyList[ nMySlot].SetSelectCount( m_vSlotUpload[ i].GetSelectCount());
				nMySlot++;
			}
		}
	}
	SetText( "mymoney", KCommaSeting::Set( m_nMyUploadMoney));
    KSocket::WritePacketAutoCrc(C2S_SHOWOFFITEM, "m", &buffer, p - pBegin);
	ResetSelection();
	m_bUpload = TRUE;
}

void OnLink( LPCSTR szName, lisp::var varParameter) {
	if( stricmp( szName, "ontrade") == 0) {
		OnTrade();
	} else if( stricmp( szName, "upload") == 0) {
		Upload();
	} else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} else KHyperView::OnLink( szName, varParameter);
}

void OnLButtonDown(POINT pt, WPARAM wParam) {
	KHyperView::OnLButtonDown( pt, wParam);
	View_SelCountSimple::Show( NULL, NULL);
}

void UpdateData() {
	int nMoney = 0;
	for( int i = 0; i < SIZE; ++i) {
		KMacro::CItem* pItem = ( KMacro::CItem*) m_vSlotUpload[ i].m_pMacro;
		if( pItem && pItem->m_nBigClass == IC_MONEY) {
			nMoney += m_vSlotUpload[ i].GetSelectCount();
		}
	}

	SetText( "uploadmoney", KCommaSeting::Set( nMoney));
	m_nMyUploadMoney = nMoney;

	InvalidateRect();
}

void ClearMyList() {
	for( int i = 0 ; i < LISTSIZE; ++i)
		m_vSlotMyList[i].ClearMacro();
	SetTexti( "mymoney", 0);
	InvalidateRect();
}

char* ProcessPacket( char* p) {
	BYTE byCount;
	p = ReadPacket( p, "b", &byCount);
	if( byCount == 0 ) {
		ClearMyList();
		ResetSelection();
		m_bUpload = FALSE;
	} else {
		int nMoney = 0;
		int nWrite = 0;
		for( int i = 0 ; i < byCount; ++i) {
			CItemInfo r;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
			p = ReadPacket( p, "dwbdd", &r.nIID, &r.wIndex, &r.byPrefix, &r.wInfo, &r.nNum);
#else
			p = ReadPacket( p, "dwbbd", &r.nIID, &r.wIndex, &r.byPrefix, &r.byInfo, &r.nNum);
#endif 				

			KMacro::CItem* pItem = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
			ASSERT( pItem);
			if( !pItem)
				return p;
			if( pItem->m_nBigClass == IC_WEAPON || pItem->m_nBigClass == IC_DEFENSE || pItem->m_nBigClass == IC_TRANSFORM) {						
				p = ReadPacket( p, "bbbbbbbbbbb", 
					&r.byMaxEnd, 
					&r.byCurEnd, 
					&r.bySetGem, &r.byXAttack, &r.byXMagic, &r.byXDefense, &r.byXHit, &r.byXDodge, &r.byProtectNum, &r.byWeaponLevel, &r.byCorrectionAddNum);
			}
			else
			{
				r.byMaxEnd = r.byCurEnd = r.bySetGem = r.byXAttack = r.byXMagic = r.byXDefense = r.byXHit = r.byXDodge = r.byCorrectionAddNum = 0;
				r.byProtectNum = r.byWeaponLevel = 0;
			}

			ASSERT( nWrite < LISTSIZE);
			if( nWrite >= LISTSIZE)
				return p;

			m_vSlotPartnerList[ nWrite ].SetMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
			m_vSlotPartnerList[ nWrite ].SetInfo( r);

			// (알)둔갑술 아이템은 개수가 무조건 하나다
			if( pItem->m_nBigClass == IC_TRANSFORM)
				m_vSlotPartnerList[ nWrite ].SetSelectCount( 1);
			else
				m_vSlotPartnerList[ nWrite ].SetSelectCount( r.nNum);

			KMainCharInfo::m_vItemInfoTmp.push_back( r);
			nWrite++;

			if( pItem->m_nBigClass == IC_MONEY)
				nMoney += r.nNum;
		}

		SetText( "partnermoney", KCommaSeting::Set( nMoney));
	}
	InvalidateRect();
	return p;
}

CControlEx::CScrollFrame m_ctrlScrollFrame;
CControlEx::CSlot m_vSlotUpload[ SIZE];

CControlEx::CSlot m_vSlotPartnerList[ LISTSIZE];
CControlEx::CSlot m_vSlotMyList[ LISTSIZE];

BOOL m_bUpload;
int m_bEndTrade;
int m_nMyUploadMoney;

static int m_nDestID;
END
int View_Trade::m_nDestID = -1;


BEGIN( View_Loading)
	BYTE m_byStartCount;

	void OnCreate() {}
	void OnDelete() { 
		m_bActive = FALSE;		

		KLoadingSystem::LoadingTextureClear();

		KWindowCollector::CloseReservation( "limit15");
		KWindowCollector::CloseReservation( "limit18");
	}
	
	void OnInit() { 
		m_bActive = TRUE;
		m_byStartCount = 0;

		//XSoundSystem::PauseMusic();
		XSoundSystem::StopMusic();
		XSystem::SetPath( 0, "Data\\HyperText\\");

		// 한글Client만 나온다.
#ifndef _DEBUG
		if( !KGameSys::ChkCountryCode( KGameSys::ENG) && !KGameSys::ChkCountryCode( KGameSys::CHI))
		{
			if( KGameSys::IsAdultVersion())
			{
				if( NULL == KWindowCollector::Find( "limit18"))
					KWindowCollector::Load( "limit18");
			}
			else
			{
				if( NULL == KWindowCollector::Find( "limit15"))
					KWindowCollector::Load( "limit15");
			}
		}
#endif
		KLoadingSystem::InitLoadingTexture();

		KCamera::SetCameraAnimation( 0);
	}
	
	void OnPaint()
	{
		KSetting::op.m_nShow_honorGrade;
		KLoadingSystem::DrawLoadingTexture();

		switch( m_byStartCount)
		{
			case 0:
				m_byStartCount = 1;
				break;
			case 1:
				{
#ifndef _DEBUG
					CheckCRC( 3000);
#endif
					BOOL bOK;
                    bOK = KSocket::WritePacketAutoCrc(C2S_LOADPLAYER, "ddd", KMainCharInfo::m_nPID, KMainCharInfo::m_nGID, KSetting::op.m_nShow_honorGrade);

					if( bOK) {  // 로깅 성공시
						WRITELOG( "View_Charsel::LoadPlayer SUCCESS\n");
					} 
                    else {      // 로깅 실패시
						WRITELOG( "View_Charsel::LoadPlayer FAIL\n");

						Close();
						DestroyCreatures();
						KWindowCollector::CloseAll();
						KWindowCollector::MBox( 163, MB_OK);
						KWindowCollector::Load( "login");
					}
                    // 아무것도 하지 않게 만든다 자동으로 로딩이 완료되면 게임 시작
					m_byStartCount = 2;
				} 
                break;
		}
		PaintWithDC();	
	}

	static BOOL m_bActive;
END
BOOL View_Loading::m_bActive = FALSE;

BEGIN( View_Logo)
	void SetFocus(){}
END

BEGIN( View_LogoCenter)
	void SetFocus(){}
END



BEGIN( View_Limit15)
	void SetFocus(){}
	void OnCancel(){ Close();}
END

BEGIN( View_Limit18)
	void SetFocus(){}
	void OnCancel(){ Close();}
END

BEGIN( View_Info)


	enum
	{
		SLOTX = 8,
		SLOTY = 2,
		BORDER = 4,
		PAGE = 2
	};

	CControlEx::CSlot m_vBuffSlot_A[ SLOTX * SLOTY];
	CControlEx::CSlot m_vBuffSlot_B[ SLOTX * SLOTY];
	CControlEx::CSlot m_vBuffSlot_C[ SLOTX * SLOTY];	

	CControlEx::CTab m_tab;
	CControlEx::CScrollFrame m_BuffFrame_A;
	CControlEx::CScrollFrame m_BuffFrame_B;
	CControlEx::CScrollFrame m_BuffFrame_C;

	void OnLink( LPCSTR szName, lisp::var param)
	{
		BYTE byKind;
		if( stricmp( szName,"+0") == 0)
		{
			byKind = P_STR;
		}
		else if( stricmp( szName, "+1") == 0)
		{
			byKind = P_HTH;
		}
		else if( stricmp( szName, "+2") == 0)
		{
			byKind = P_INT;
		}
		else if( stricmp( szName, "+3") == 0)
		{
			byKind = P_WIS;
		}
		else if( stricmp( szName, "+4") == 0)
		{
			byKind = P_DEX;
		}
		else if( stricmp( szName, "honor") == 0)
		{
			// 명예창 팝업
			KWindowCollector::CloseReservation( "honor" );

			KHyperView* pView = (KHyperView*)( KWindowCollector::Find( "honor" ) );
			if ( pView == NULL )
			{
				KWindowCollector::Load( "honor");
			}

			return;
		}
		else if( stricmp( szName, "sinsu") == 0)
		{
			// 신수창 팝업
			KWindowCollector::CloseReservation( "transform" );

			KHyperView* pView = (KHyperView*)( KWindowCollector::Find( "transform" ) );
			if ( pView == NULL )
			{
				KWindowCollector::Load( "transform");
			}

			return;
		}
		else
			return KHyperView::OnLink( szName, param);

        KSocket::WritePacketAutoCrc(C2S_UPDATEPROPERTY, "b", byKind);
	}


	void OnInit()
	{
		const int interval = 24 + BORDER;
		int nFrameWidth = interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER+16;
		int nFrameHeight = interval * PAGE  + BORDER;

		m_BuffFrame_A.m_nCellHeight	= interval;
		m_BuffFrame_A.m_nPage		= interval * PAGE;
		m_BuffFrame_A.m_nFull		= interval * SLOTY;

		m_BuffFrame_B.m_nCellHeight	= interval;
		m_BuffFrame_B.m_nPage		= interval * PAGE;
		m_BuffFrame_B.m_nFull		= interval * SLOTY;

		m_BuffFrame_C.m_nCellHeight	= interval;
		m_BuffFrame_C.m_nPage		= interval * PAGE;
		m_BuffFrame_C.m_nFull		= interval * SLOTY;

		// 텝 생성
		m_tab.Create( this, m_ptWindow.x + 3, m_ptWindow.y + 270, nFrameWidth, nFrameHeight );
		m_tab.AddPage( &m_BuffFrame_A, "1" );
		m_tab.AddPage( &m_BuffFrame_B, "2" );
		m_tab.AddPage( &m_BuffFrame_C, "3" );

		int x, y;
		for( x = 0; x < SLOTX; ++x)
		{
			for( y = 0 ; y < SLOTY; ++y)
			{
				m_vBuffSlot_A[ y * SLOTX + x].Create( 
					&m_BuffFrame_A,
					BORDER + m_BuffFrame_A.m_ptWindow.x + interval * x+2,
					BORDER + m_BuffFrame_A.m_ptWindow.y + interval * y,
					CSlot::SKILL_BUFF, y * SLOTX + x);

				m_vBuffSlot_B[ y * SLOTX + x].Create( 
					&m_BuffFrame_B,
					BORDER + m_BuffFrame_B.m_ptWindow.x + interval * x+2,
					BORDER + m_BuffFrame_B.m_ptWindow.y + interval * y,
					CSlot::SKILL_BUFF, y * SLOTX + x);

				m_vBuffSlot_C[ y * SLOTX + x].Create( 
					&m_BuffFrame_C,
					BORDER + m_BuffFrame_C.m_ptWindow.x + interval * x+2,
					BORDER + m_BuffFrame_C.m_ptWindow.y + interval * y,
					CSlot::SKILL_BUFF, y * SLOTX + x);
			}
		}

		m_tab.SelectPage( 0);
		OnSetType( 0);


		UpdateData();
	}


	void ShowButtons( BOOL bShow)
	{
		HyperElement::CButton* pButton0 = (HyperElement::CButton*) FindElement( "+0");
		HyperElement::CButton* pButton1 = (HyperElement::CButton*) FindElement( "+1");
		HyperElement::CButton* pButton2 = (HyperElement::CButton*) FindElement( "+2");
		HyperElement::CButton* pButton3 = (HyperElement::CButton*) FindElement( "+3");
		HyperElement::CButton* pButton4 = (HyperElement::CButton*) FindElement( "+4");
		if( pButton0) pButton0->m_bShow = bShow;
		if( pButton1) pButton1->m_bShow = bShow;
		if( pButton2) pButton2->m_bShow = bShow;
		if( pButton3) pButton3->m_bShow = bShow;
		if( pButton4) pButton4->m_bShow = bShow;
	}

	void OnCancel()
	{
		Close();
	}

	void UpdateData()
	{
		using namespace KMainCharInfo;
		char buf[ MAX_PATH];

		SetText( "name", KMainCharInfo::m_szName.c_str());

		KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( m_byJob);
		if( pJobSys)
		{
			SetText( "job", pJobSys->m_szName.c_str());
			SetText( "gpos", pJobSys->GetGrade(m_byGrade));
		}

		if( KMainCharInfo::m_nGID != 0 && strlen( KGuildSystem::m_GuildInfo.m_strGuildName.c_str()) > 0)
		{
			SetText( "guildname", KGuildSystem::m_GuildInfo.m_strGuildName.c_str());
			if( KGuildSystem::GetMyGuildClass())
				SetText( "guildclass", KGuildSystem::GetMyGuildClass());		
		}

		SetTexti( "level", m_byLevel);

		_snprintf( buf, MAX_PATH, "%d/%d", (int) KGameSys::m_nHP, KGameSys::m_nMaxHP);
		SetText( "hp", buf);

		_snprintf( buf, MAX_PATH, "%d/%d", (int) KGameSys::m_nMP, KGameSys::m_nMaxMP);
		SetText( "mp", buf);
		
        SetTexti( "str", m_byStr);
        SetTexti( "hth", m_byHth);
        SetTexti( "int", m_byInt);
        SetTexti( "wis", m_byWis);
        SetTexti( "dex", m_byDex);

		_snprintf( buf, MAX_PATH, "%d~%d", m_wMinattack, m_wMaxattack);
		SetText( "attack", buf);

		_snprintf( buf, MAX_PATH, "%d~%d", m_wMinmagic, m_wMaxmagic);
		SetText( "mattack", buf);

		SetTexti( "hit", m_wHit);
		SetTexti( "evasion", m_wDodge);
		SetTexti( "defense", m_wDefense);
		
		SetTexti( "abs", m_byAbsorb);
		SetTexti( "point", m_wPupoint);

		SetTexti( "fire", m_byFire);
		SetTexti( "ice", m_byIce);
		SetTexti( "light", m_byLightning);
		SetTexti( "palsy", m_byPalsy);
		SetTexti( "curse", m_byCurse);

		SetTexti( "ser", m_wContribute);
	
		ShowButtons( m_wPupoint > 0);		
	
		InvalidateRect();
	}

	void OnPaint()
	{
 		PaintWithDC();

		for ( int i = 0; i < SLOTX * SLOTY; ++i )
		{
			int nPage = m_tab.GetPage();
			if ( nPage == 0 && m_vBuffSlot_A[ i ].m_pMacro )
			{
				m_vBuffSlot_A[ i ].OnPaint();
			}
			else if ( nPage == 1 && m_vBuffSlot_B[ i ].m_pMacro )
			{
				m_vBuffSlot_B[ i ].OnPaint();
			}
			else if ( nPage == 2 && m_vBuffSlot_C[ i ].m_pMacro )
			{
				m_vBuffSlot_C[ i ].OnPaint();
			}
		}

	}

	void OnSetType( BYTE byType)
	{
		for( int i = 0; i < SLOTX*SLOTY; ++i)
		{
			m_vBuffSlot_A[i].ClearMacro();
			m_vBuffSlot_B[i].ClearMacro();
			m_vBuffSlot_C[i].ClearMacro();
		}

		int nCount = 0;
		for( KBStateSystem::t_BStateInfo::iterator it = KBStateSystem::m_BStateInfo.begin(); it != KBStateSystem::m_BStateInfo.end(); ++it)
		{
			int nBuffIndex = KBStateSystem::GetBuffIndex( (*it).m_n64BState, KBStateSystem::CHARINFO);
			__int64 n64BuffTime = KBStateSystem::GetTime_BState( (*it).m_n64BState);
			if( nBuffIndex != 0)
			{
				if( nCount < 16)
					SetBuff( nBuffIndex, n64BuffTime, (*it).m_byType, 0);
				else if( nCount >= 16 && nCount < 32)
					SetBuff( nBuffIndex, n64BuffTime, (*it).m_byType, 1);
				else if( nCount >= 32 && nCount < 48)
					SetBuff( nBuffIndex, n64BuffTime, (*it).m_byType, 2);
			}
		}


		InvalidateRect();		
	}

	int ClearSlot_SkillBuff( DWORD dwKey, BYTE byPage)
	{
		// 사라진 버프는 지우고 Sort를 하자
		if( byPage == 0)
		{
			int i;
			for( i=0; i<SLOTX*SLOTY; i++)	
			{
				if( i == 0 && !m_vBuffSlot_A[i].m_pMacro)
					break;

				KMacro::CSkillBuff* pSkillBuff = KMacro::FindSkillBuff( dwKey);
				if( m_vBuffSlot_A[i].m_pMacro && dwKey == ((KMacro::CSkillBuff*)m_vBuffSlot_A[i].m_pMacro)->m_byIndex)
				{
					m_vBuffSlot_A[i].ClearMacro();
					m_vBuffSlot_A[i].m_bDisabled = TRUE;
					for( int j=0; j<SLOTX*SLOTY-1; j++)	
					{
						if( !m_vBuffSlot_A[j].m_pMacro && m_vBuffSlot_A[j+1].m_pMacro)
						{
							m_vBuffSlot_A[j].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, ((KMacro::CSkillBuff*)m_vBuffSlot_A[j+1].m_pMacro)->m_byIndex);
							m_vBuffSlot_A[j].m_bDisabled = FALSE;

							m_vBuffSlot_A[j+1].ClearMacro();
							m_vBuffSlot_A[j+1].m_bDisabled = TRUE;
						}
						else if( !m_vBuffSlot_A[j].m_pMacro && !m_vBuffSlot_A[j+1].m_pMacro)
							break;
					}
					break;
				}
			}

			for( i=0; i<SLOTX*SLOTY; i++)	
			{
				if( !m_vBuffSlot_A[i].m_pMacro)
					return i;
			}
		}
		else if( byPage == 1)
		{
			int i;
			for( i=0; i<SLOTX*SLOTY; i++)	
			{
				if( i == 0 && !m_vBuffSlot_B[i].m_pMacro)
					break;

				KMacro::CSkillBuff* pSkillBuff = KMacro::FindSkillBuff( dwKey);
				if( m_vBuffSlot_B[i].m_pMacro && dwKey == ((KMacro::CSkillBuff*)m_vBuffSlot_B[i].m_pMacro)->m_byIndex)
				{
					m_vBuffSlot_B[i].ClearMacro();
					m_vBuffSlot_B[i].m_bDisabled = TRUE;
					for( int j=0; j<SLOTX*SLOTY-1; j++)	
					{
						if( !m_vBuffSlot_B[j].m_pMacro && m_vBuffSlot_B[j+1].m_pMacro)
						{
							m_vBuffSlot_B[j].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, ((KMacro::CSkillBuff*)m_vBuffSlot_B[j+1].m_pMacro)->m_byIndex);
							m_vBuffSlot_B[j].m_bDisabled = FALSE;

							m_vBuffSlot_B[j+1].ClearMacro();
							m_vBuffSlot_B[j+1].m_bDisabled = TRUE;
						}
						else if( !m_vBuffSlot_B[j].m_pMacro && !m_vBuffSlot_B[j+1].m_pMacro)
							break;
					}
					break;
				}
			}

			for( i=0; i<SLOTX*SLOTY; i++)	
			{
				if( !m_vBuffSlot_B[i].m_pMacro)
					return i;
			}
		}
		else if( byPage == 2)
		{
			for( int i=0; i<SLOTX*SLOTY; i++)	
			{
				if( i == 0 && !m_vBuffSlot_C[i].m_pMacro)
					break;

				KMacro::CSkillBuff* pSkillBuff = KMacro::FindSkillBuff( dwKey);
				if( m_vBuffSlot_C[i].m_pMacro && dwKey == ((KMacro::CSkillBuff*)m_vBuffSlot_C[i].m_pMacro)->m_byIndex)
				{
					m_vBuffSlot_C[i].ClearMacro();
					m_vBuffSlot_C[i].m_bDisabled = TRUE;
					for( int j=0; j<SLOTX*SLOTY-1; j++)	
					{
						if( !m_vBuffSlot_C[j].m_pMacro && m_vBuffSlot_C[j+1].m_pMacro)
						{
							m_vBuffSlot_C[j].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, ((KMacro::CSkillBuff*)m_vBuffSlot_C[j+1].m_pMacro)->m_byIndex);
							m_vBuffSlot_C[j].m_bDisabled = FALSE;

							m_vBuffSlot_C[j+1].ClearMacro();
							m_vBuffSlot_C[j+1].m_bDisabled = TRUE;
						}
						else if( !m_vBuffSlot_C[j].m_pMacro && !m_vBuffSlot_C[j+1].m_pMacro)
							break;
					}
					break;
				}
			}

			for( i=0; i<SLOTX*SLOTY; i++)	
			{
				if( !m_vBuffSlot_C[i].m_pMacro)
					return i;
			}
		}

		return 0;
	}

	void SetBuff( BYTE byIndex, __int64 n64Time, BYTE byType, BYTE byPage)
	{	
		// 같은 버프가 있으면 갱신
		int i = Chk_SkillBuff( byIndex, byPage);
		if( byPage == 0)
		{
			KMacro::CSkillBuff* pSkillBuff=NULL;
			if( i != -1)
			{
				pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_A[i].m_pMacro;
				pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);
				return;
			}

			i = ClearSlot_SkillBuff( byIndex, byPage);		
			m_vBuffSlot_A[i].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, byIndex);
			m_vBuffSlot_A[i].m_bDisabled = FALSE;

			pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_A[i].m_pMacro;
			if( pSkillBuff)	
				pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);
		}
		else if( byPage == 1)
		{
			// 같은 버프가 있으면 갱신
			KMacro::CSkillBuff* pSkillBuff=NULL;
			if( i != -1)
			{
				pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_B[i].m_pMacro;
				pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);
				return;
			}

			i = ClearSlot_SkillBuff( byIndex, byPage);		
			m_vBuffSlot_B[i].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, byIndex);
			m_vBuffSlot_B[i].m_bDisabled = FALSE;

			pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_B[i].m_pMacro;
			if( pSkillBuff)	
				pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);
		}
		else if( byPage == 2)
		{
			// 같은 버프가 있으면 갱신
			KMacro::CSkillBuff* pSkillBuff=NULL;
			if( i != -1)
			{
				pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_C[i].m_pMacro;
				pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);
				return;			
			}

			i = ClearSlot_SkillBuff( byIndex, byPage);		
			m_vBuffSlot_C[i].SetMacro( KMacro::CMacroBase::MT_SKILLBUFF, byIndex);
			m_vBuffSlot_C[i].m_bDisabled = FALSE;

			pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_C[i].m_pMacro;
			if( pSkillBuff)	
				pSkillBuff->SetSkillBuffTime( n64Time, byType, TRUE);
		}
	}

	int Chk_SkillBuff( BYTE byIndex, BYTE byPage)
	{
		// 기존에 같은 버프가 있으면 같은 버프가 있는 슬롯을 인덱스를 준다.
		for( int i=0; i<SLOTX*SLOTY; i++)	
		{
			if( byPage == 0)
			{
				KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_A[i].m_pMacro;
				if( pSkillBuff && pSkillBuff->m_byIndex == byIndex)					
					return i;				
			}
			else if( byPage == 1)
			{
				KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_B[i].m_pMacro;
				if( pSkillBuff && pSkillBuff->m_byIndex == byIndex)					
					return i;				
			}
			else if( byPage == 2)
			{
				KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_vBuffSlot_C[i].m_pMacro;
				if( pSkillBuff && pSkillBuff->m_byIndex == byIndex)					
					return i;				
			}
		}

		return -1;
	}
END

BEGIN( View_Inventory)

	enum layout 
    {
		OFFSETX = 5,
		OFFSETY = 5,
		BORDER = 1,
		SLOTX = 6,
		SLOTY_NORMAL = 12,
		SLOTY_QUEST = 12,
        PAGE = 4,

		WEARSLOT = 13,		
		LINE = 1,
		SCROLLOFFSET = 2,
	};

	enum WearSlotID 
    {
		WSI_GAUNTLET	= 0,
		WSI_HELMET		= 1,
		WSI_SWORD		= 2,
		WSI_SHIELD		= 3,
		WSI_UPPERARMOR	= 4,
		WSI_LOWERARMOR	= 5,
		WSI_BOOTS		= 6,
		WSI_DECO0		= 7,
		WSI_DECO1		= 8,
		WSI_DECO2		= 9,
		WSI_TRANSFORM	= 10,
		WSI_MASK		= 11,
		WSI_FLAG	    = 12
	};

    void OnCancel() 
    {
		Close();
	}

    /// 아이템 장착 슬롯을 생성한다.
	void CreateWearSlot( int nSlot, float x, float y, LPCTSTR pBGName = NULL) 
    {
		if( pBGName)
			m_vWearSlot[ nSlot].m_bg.Load( pBGName);

		m_vWearSlot[ nSlot].Create(
			this,
			int( BORDER + ( BORDER + LAYOUT_ICON_SIZE) * x + m_ptWindow.x + OFFSETX),
			int( BORDER + ( BORDER + LAYOUT_ICON_SIZE) * y + m_ptWindow.y + OFFSETY),
			CSlot::WEAR_INVENTORY, nSlot);
	}

	void OnInit() 
    {
        //-----------------------------------------------------------------------------
        // 인벤토리 슬롯 생성 ( 새 UI 에선 따로 분리 )
        //-----------------------------------------------------------------------------

        // 아이템 파괴 슬롯!
		m_Trash.Create( this,
			            BORDER + ( BORDER + LAYOUT_ICON_SIZE) * 5 + m_ptWindow.x + OFFSETX,
			            BORDER + ( BORDER + LAYOUT_ICON_SIZE) * 2 + m_ptWindow.y + OFFSETY,
			            CSlot::TRASH, 0);
		m_Trash.m_bg.Load( "trash");

		CreateWearSlot( WSI_GAUNTLET,	0, 0, "slotbg_gauntlet"); // 장갑
		CreateWearSlot( WSI_HELMET,		1, 0, "slotbg_helmet"  ); // 투구

		CreateWearSlot( WSI_SWORD,		0, 1, "slotbg_weapon"  ); // 무기
		CreateWearSlot( WSI_UPPERARMOR, 1, 1, "slotbg_upper"   ); // 갑옷( 상의 )
		CreateWearSlot( WSI_SHIELD,		2, 1, "slotbg_shield"  ); // 방패

		CreateWearSlot( WSI_LOWERARMOR, 1, 2, "slotbg_lower"   ); // 갑옷( 하의 )
		CreateWearSlot( WSI_BOOTS,		2, 2, "slotbg_boots"   ); // 장화

		CreateWearSlot( WSI_DECO0, 3.5f, 0 );
		CreateWearSlot( WSI_DECO1, 3.5f, 1 );
		CreateWearSlot( WSI_DECO2, 3.5f, 2 );

		CreateWearSlot( WSI_TRANSFORM, 5, 0 ); // 신수
		CreateWearSlot( WSI_MASK,      2, 0 );
		CreateWearSlot( WSI_FLAG,      5, 1 ); // 부깃발
        //-----------------------------------------------------------------------------

        // 슬롯 사이의 간격
		const int interval = LAYOUT_ICON_SIZE + BORDER;

		int nFrameWidth = interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2;

        // 총 탭 높이
		int nFrameHeight = interval * PAGE + BORDER;

        // 일반 텝 설정
		m_CommonFrame.m_nCellHeight	= interval;
		m_CommonFrame.m_nPage		= interval * PAGE;
		m_CommonFrame.m_nFull		= interval * SLOTY_NORMAL;
        // 퀘템 설정
		m_QuestFrame.m_nCellHeight	= interval;
		m_QuestFrame.m_nPage		= interval * PAGE;
		m_QuestFrame.m_nFull		= interval * SLOTY_QUEST;

        // 텝 생성
		m_tab.Create( this, m_ptWindow.x, m_ptWindow.y + 110, nFrameWidth, nFrameHeight);
		m_tab.AddPage( &m_CommonFrame, KMsg::Get( 260) );
		m_tab.AddPage( &m_QuestFrame, KMsg::Get( 264) );
	
        //일반 아이템창 생성
        for( int x = 0; x < SLOTX; ++x)
		{
			for( int y = 0 ; y < SLOTY_NORMAL; ++y)
			{
				m_vCommonSlot[ y * SLOTX + x].Create( &m_CommonFrame,
                                                      BORDER + m_CommonFrame.m_ptWindow.x + interval * x,
					                                  BORDER + m_CommonFrame.m_ptWindow.y + interval * y,
					                                  CSlot::INVENTORY, y * SLOTX + x
                                                     );
			}
		}

        //과제 아이템창 생성
		for( int x = 0; x < SLOTX; ++x)
		{
			for( int y = 0 ; y < SLOTY_QUEST; ++y)
			{
				m_vQuestSlot[ y * SLOTX + x].Create( &m_QuestFrame,
					                                 BORDER + m_QuestFrame.m_ptWindow.x + interval * x,
					                                 BORDER + m_QuestFrame.m_ptWindow.y + interval * y,
					                                 CSlot::INVENTORY, y * SLOTX + x
                                                    );
			}
		}

        // 처음 페이지 설정
		m_tab.SelectPage( 0);

        // 슬롯에 아이템에 아이템을 넣는다.
		UpdateData();
	}

    /// 모든 슬롯을 비운다.
	void ClearSlot() 
    {
		int i;
		for( i = 0; i < WEARSLOT; ++i)
			m_vWearSlot[ i].ClearMacro();
		for( i = 0; i < SLOTX * SLOTY_NORMAL; ++i){
			m_vCommonSlot[ i].ClearMacro();
			m_vCommonSlot[ i].SetSelectCount( 0);
			m_vCommonSlot[ i].SetSelectWear( 0);			
		}
		for( i = 0; i < SLOTX * SLOTY_QUEST; ++i){
			m_vQuestSlot[ i].ClearMacro();
			m_vQuestSlot[ i].SetSelectCount( 0);
		}
	}

	void OnLink( LPCSTR szName, lisp::var param )
	{
		if ( stricmp( szName,"post" ) == 0 )
		{
            // 친구창            
            KHyperView* pView = (KHyperView*)( KWindowCollector::Find( "Community" ) );
            if ( pView == NULL )
            {
                KWindowCollector::Load( "Community" );
            }

			return;
		}
		else if ( stricmp( szName, "bazaa") == 0 )
		{
			// 개인 상점
			KWindowCollector::CloseReservation( "bazaa" );

			KHyperView* pView = (KHyperView*)( KWindowCollector::Find( "bazaa" ) );
			if ( pView == NULL )
			{
				KWindowCollector::Load( "bazaa" );
			}

			return;
		}
		else
		{
			return KHyperView::OnLink( szName, param );
		}
	}

    /// 현재 모든 슬롯을 비우고 새로 셋팅 시킨다
	void UpdateData() 
    {
		int nCommon = 0;
		int nQuest = 0;
		DWORD i = 0, k = 0;

        // 슬롯 정리
		ClearSlot();

        // 캐릭터 정보에 들어있는 정보를 바탕으로 슬롯 설정
		for( i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i) 
        {
			CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);

			if( !pItemDB) continue;			

            // 장착할 아이템이라면 장착 슬롯에 넣는다.
			if( r.IsWearItem()) 
            {
				ASSERT( pItemDB);

				if( pItemDB) 
                {
					int nDest = -1;
					switch( pItemDB->m_nSmallClass) 
                    {
						case ISC_BOOTS:			nDest = WSI_BOOTS;		break;
						case ISC_GAUNTLET:		nDest = WSI_GAUNTLET;	break;
						case ISC_LOWERARMOR:	nDest = WSI_LOWERARMOR; break;
						case ISC_UPPERARMOR:	nDest = WSI_UPPERARMOR; break;
						case ISC_HELMET:		nDest = WSI_HELMET;		break;
						case ISC_SWORD:			nDest = WSI_SWORD;		break;
						case ISC_SWORD2HAND:	nDest = WSI_SWORD;		break;
						case ISC_BOW:			nDest = WSI_SWORD;		break;
						case ISC_SHIELD:		nDest = WSI_SHIELD;		break;
						case ISC_WAND:			nDest = WSI_SWORD;		break;
						case ISC_NECKLACE:		nDest = WSI_DECO0;		break;
						case ISC_RING:			nDest = WSI_DECO1;		break;
						case ISC_TRINKET:		nDest = WSI_DECO2;		break;
						case ISC_COCOON:		nDest = WSI_TRANSFORM;	break;							
						case ISC_MASK:			nDest = WSI_MASK;		break;
						case ISC_STANDARD:		nDest = WSI_FLAG;		break;
						default :
							ASSERT( 0);
					}

					if( nDest != -1) 
                    {
						m_vWearSlot[ nDest].SetMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
						m_vWearSlot[ nDest].SetInfo( r);


					}
				}
			} 
            else 
            {
                // 퀘스트는 과제 창에 넣는다.
				if( pItemDB->m_nBigClass == IC_QUEST && nQuest < SLOTX*SLOTY_QUEST)
                {
					m_vQuestSlot[ nQuest].SetMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
					m_vQuestSlot[ nQuest].SetInfo( r);
					nQuest++;
				}
                // 나머지는 일반 창에 넣는다.
				else if( nCommon < SLOTX*SLOTY_NORMAL) 
                {
					m_vCommonSlot[ nCommon].SetMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
					m_vCommonSlot[ nCommon].SetInfo( r);
					nCommon++;				
				}
			}
		}


        // 금전 설정
		SetText( "money", KCommaSeting::Set( KMainCharInfo::m_nMoney));

        // 화면 갱신
		InvalidateRect();
	}

    /// 선택한 슬롯을 초기화 한다.
	void ResetSection()	
    {
		for( int i = 0 ; i < SLOTX * SLOTY_NORMAL; ++i) {
			m_vCommonSlot[ i].SetSelectCount( 0);
			m_vCommonSlot[ i].SetSelectWear( 0);
		}
	}

	void OnPaint()
	{
		PaintWithDC();

        // 현재 페이지에 따라 일반 or 과제 슬롯을 페이트 한다.
		for (int i=0; i<SLOTX * SLOTY_NORMAL; i++)	
		{
			int nPage = m_tab.GetPage();

			if( nPage == 0 && m_vCommonSlot[i].m_pMacro)
				m_vCommonSlot[i].OnPaint();
			else if( nPage == 1 && m_vQuestSlot[i].m_pMacro)
				m_vQuestSlot[i].OnPaint();	
		}

	}

	CSlot m_vWearSlot[ WEARSLOT];
	CSlot m_vCommonSlot[ SLOTX * SLOTY_NORMAL];
	CSlot m_vQuestSlot[ SLOTX * SLOTY_QUEST];
	CSlot m_Trash;

	CControlEx::CTab m_tab;
	CControlEx::CScrollFrame m_CommonFrame;
	CControlEx::CScrollFrame m_QuestFrame;

END

BEGIN( View_Store2)
enum
{ 
	BORDER = 1,
	SLOTX = 6,
	SLOTY = 12,
	PAGE = 6,
	SIZE = (SLOTX*SLOTY),
};


static int m_nStore;
CControlEx::CScrollFrame m_ctrlBuyFrame;	
CControlEx::CSlot m_vBuySlot[ SIZE];

CControlEx::CScrollFrame m_ctrlSellFrame;
CControlEx::CSlot m_vSellSlot[ SIZE];

BOOL IsScript() { return TRUE;}

void OnInit()
{

	// 깃발 상인이면 문장이 있는 군주이외 사람은 살 수 없다.
	if ( View_Store2::m_nStore == 36 )
	{
		if ( KMainCharInfo::GetGuildID() == 0 || !KMainCharInfo::m_bGuildMaster ||
			KGuildSystem::m_GuildInfo.m_byPenaltyLevel < 3 || CGame_Character::m_Master->m_flagMarkIndex == 0)
		{
			KWindowCollector::MBox( 804, MB_OK);
			Close();
		}
	}

	KGameSys::MoveLock();

	CPosition* pctrlBuy = (CPosition*) FindElement( "posBuy");
	CPosition* pctrlSell = (CPosition*) FindElement( "posSell");

	ASSERT( pctrlBuy && pctrlSell);
	if( !pctrlBuy || !pctrlSell)
		return;

	const int interval = LAYOUT_ICON_SIZE + BORDER;
	RECT rcFrame = { 0, 0, 0, 0};

	rcFrame.left	= m_ptWindow.x + pctrlBuy->m_ptPosition.x;
	rcFrame.top		= m_ptWindow.y + pctrlBuy->m_ptPosition.y;
	rcFrame.right	= rcFrame.left + interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
		rcFrame.bottom	= rcFrame.top  + interval * PAGE  + BORDER;

	m_ctrlBuyFrame.m_nCellHeight	= interval;
	m_ctrlBuyFrame.m_nPage			= interval * PAGE;
	m_ctrlBuyFrame.m_nFull			= interval * SLOTY;

	m_ctrlBuyFrame.Create( this, &rcFrame);

	OffsetRect( 
		&rcFrame, 
		pctrlSell->m_ptPosition.x - pctrlBuy->m_ptPosition.x,
		pctrlSell->m_ptPosition.y - pctrlBuy->m_ptPosition.y);

	m_ctrlSellFrame.m_nCellHeight	= interval;
	m_ctrlSellFrame.m_nPage			= interval * PAGE;
	m_ctrlSellFrame.m_nFull			= interval * SLOTY;

	m_ctrlSellFrame.Create( this, &rcFrame);

	for( int i = 0 ; i < SIZE; ++i) {
		m_vBuySlot[ i].Create( &m_ctrlBuyFrame, 
			m_ptWindow.x + pctrlBuy->m_ptPosition.x + interval * ( i % SLOTX) + BORDER,
			m_ptWindow.y + pctrlBuy->m_ptPosition.y + interval * ( i / SLOTX) + BORDER,
			CSlot::STOREBUY, i);

		m_vSellSlot[ i].Create( &m_ctrlSellFrame, 
			m_ptWindow.x + pctrlSell->m_ptPosition.x + interval * ( i % SLOTX) + BORDER,
			m_ptWindow.y + pctrlSell->m_ptPosition.y + interval * ( i / SLOTX) + BORDER,
			CSlot::STORESELL, i);
	}


	SetTexti( "thispoint", KMainCharInfo::honorinfo.RewardThis + KMainCharInfo::honorinfo.RewardPrev);
	SetTexti( "taxrate", KGameSys::m_byTaxRate);
	// 공성전 세율을 가져온다.
    KSocket::WritePacketAutoCrc(C2S_ITEMLIST, "d", View_Script::m_nNpcID);


	UpdateData();
}


void ResetSlots() 
{
	for( int i = 0 ; i < SIZE; ++i) 
	{
		m_vBuySlot[ i].ClearMacro();
		m_vBuySlot[ i].SetSelectCount( 0);
		m_vBuySlot[ i].m_nSelMax = 0;

		m_vSellSlot[ i].ClearMacro();
		m_vSellSlot[ i].SetSelectCount( 0);
		m_vSellSlot[ i].m_nSelMax = 0;
	}
}

void ResetSection() // 상점에서 아이템을 클릭했을때...( diob)
{
	for( int i = 0 ; i < SIZE; ++i) 
	{
		m_vBuySlot[ i].SetSelectCount( 0);
		m_vSellSlot[ i].SetSelectCount( 0);
	}

	ChangeSelCount();
}

void OnPaint()
{
	PaintWithDC();
	for( int i=0; i<SLOTX*SLOTY; i++)	
	{
		if( m_vBuySlot[i].m_pMacro)
			m_vBuySlot[i].OnPaint();
		if( m_vSellSlot[i].m_pMacro)
			m_vSellSlot[i].OnPaint();
	}		
}

void UpdateData()
{
	ResetSlots();

	int nDest = 0;
	for( unsigned int i = 0 ; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
	{
		CSlot& r = m_vSellSlot[ nDest];
		CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
		KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
		if( pItem &&
			pItem->m_nBigClass != IC_MONEY &&
			pItem->m_nBigClass != IC_QUEST &&
			!info.IsWearItem() && 
			pItem->m_nSell > 0) {
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
				nDest++;
			}
	}

	KMacro::CStore* pStore = KMacro::FindStore( View_Store2::m_nStore);
	if( NULL != pStore)
	{
		for( unsigned int i = 0 ; i < SIZE; ++i)
		{
			CSlot& r = m_vBuySlot[ i];
			if( i < pStore->m_vItemList.size()) {
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, pStore->m_vItemList[ i]);
				r.m_nSelMax = 9999;

				KMacro::CItem* pItem = ( KMacro::CItem*) r.m_pMacro;
				if( pItem)
				{
					if( KGameSys::ChkCountryCode( KGameSys::ENG) && !(pItem->m_byCountry & KMacro::CItem::ENG))
						r.ClearMacro();
					if( KGameSys::ChkCountryCode( KGameSys::CHI) && !(pItem->m_byCountry & KMacro::CItem::CHI))
						r.ClearMacro();
				}
			}				
		}
	}

	SetText( "money", KCommaSeting::Set( KMainCharInfo::m_nMoney));
	ChangeSelCount();
}

void ChangeSelCount()
{
	int nSellMoney = 0;
	__int64 nBuyMoney = 0;			
	__int64	n64RateMoney = 0;

	for( int i = 0 ; i < SIZE; ++i) {
		KMacro::CItem* pBuyItem = ( KMacro::CItem*) m_vBuySlot[ i].m_pMacro;

		KMacro::CItem* pSellItem = ( KMacro::CItem*) m_vSellSlot[ i].m_pMacro;

		if( pBuyItem && ( m_vBuySlot[ i].GetSelectCount() >= 1))
		{
			n64RateMoney = static_cast<__int64>((m_vBuySlot[ i].GetSelectCount() * pBuyItem->m_nBuy));
			n64RateMoney *=static_cast<__int64>( KGameSys::m_byTaxRate/100);
			if((n64RateMoney) > 2147483646 || (n64RateMoney) < 0 )
			{
				KGameSys::AddInfoMessage( KMsg::Get(1388), TEXTCOLOR_RED);					
				m_vBuySlot[ i].m_nSelCount = 1;
			}

			nBuyMoney += m_vBuySlot[ i].GetSelectCount() * pBuyItem->m_nBuy;
		}

		//if((nBuyMoney*KGameSys::m_byTaxRate/100) > 2147483646 || (nBuyMoney*KGameSys::m_byTaxRate/100) < 0 )
		//{
		//	KGameSys::AddInfoMessage( KMsg::Get(1388), TEXTCOLOR_RED);
		//	break;
		//}

		if( pSellItem && ( m_vSellSlot[ i].GetSelectCount() >= 1))
		{
			int nSell=pSellItem->m_nSell;

			// 인첸트나 접두사가 붙는 아이템은 가격 계산 방식이 틀리다.
			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_vSellSlot[ i].m_nItemID);		
			if( pItemInfo)
			{
				int nEnchantedCount_A=0, nEnchantedCount_B=0;
				KMacro::CPrefix* pPrefix = ( KMacro::CPrefix*) KMacro::FindMacro( KMacro::CMacroBase::MT_PREFIX, pItemInfo->byPrefix);
				BOOL bEnchanted = ( pItemInfo->byXAttack || pItemInfo->byXDefense || pItemInfo->byXDodge || pItemInfo->byXHit || pItemInfo->byXMagic);

				KMacro::CItem *pItemDB = KMacro::FindItem( pItemInfo->wIndex);
				if( pItemDB)
				{
					if( pPrefix) 
						nSell += ( pSellItem->m_nSell * pPrefix->m_nSell)/100;
					if( bEnchanted)	
					{
						if( pItemDB->m_nSmallClass == ISC_SWORD || pItemDB->m_nSmallClass == ISC_BOW || pItemDB->m_nSmallClass == ISC_SWORD2HAND
							)
						{					
							nEnchantedCount_A = pItemInfo->byXAttack;
							nEnchantedCount_B = pItemInfo->byXHit;
							nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
							nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);

							nEnchantedCount_A = pItemInfo->byXDefense;
							nEnchantedCount_B = pItemInfo->byXDodge;
							nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
							nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);
						}
						else if (pItemDB->m_nSmallClass == ISC_WAND)
						{					
							nEnchantedCount_A = pItemInfo->byXAttack;
							nEnchantedCount_B = pItemInfo->byXHit;
							nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
							nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);

							nEnchantedCount_A = pItemInfo->byXMagic;
							nEnchantedCount_B = pItemInfo->byXDodge;
							nSell += ( (nEnchantedCount_A*nEnchantedCount_A*nEnchantedCount_A) * 100);
							nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);

							nEnchantedCount_A = pItemInfo->byXDefense;				
							nSell += ( 2 * (nEnchantedCount_B*nEnchantedCount_B*nEnchantedCount_B) * 100);
						}			
					}
				}		
			}	
			nSellMoney += m_vSellSlot[ i].GetSelectCount() * nSell;				
		}
	}

	nBuyMoney = static_cast<__int64>(nBuyMoney * KGameSys::m_byTaxRate/100);

	SetText( "valueBuy", KCommaSeting::Set( nBuyMoney));
	SetText( "valueSell", KCommaSeting::Set( nSellMoney));

	InvalidateRect();
}

void OnMessage( int nMessageID, CControl* pCtrl)
{
	if( CM_SLOT_CLICK == nMessageID && pCtrl)
	{
		View_SelCountSimple::Show( NULL, NULL, View_SelCountSimple::ITEM_STORE_SELL );	// sea 20061218

		CSlot* pSlot = ( CSlot*) pCtrl;
		KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;

		if( NULL == pItem)
		{
			ResetSection();
			return;
		}
		else
		{
		}

		BOOL bControl = 0xFFF0 & GetAsyncKeyState( VK_CONTROL);			
		if( !bControl)
			ResetSection();

		if( pItem && pItem->IsPlural() && pSlot->m_nSelMax > 1)
			View_SelCountSimple::Show( this, pSlot, 4);
		else
		{
			if( pSlot->GetSelectCount() == 0)
				pSlot->SetSelectCount( 1);
			else
				pSlot->SetSelectCount( 0);

			ChangeSelCount();
		}
	}

	if( CM_SLOT_SELCOUNT == nMessageID)
	{
		ChangeSelCount();
	}
}

void OnLButtonDown(POINT pt, WPARAM wParam)
{
	KHyperView::OnLButtonDown( pt, wParam);
	View_SelCountSimple::Show( NULL, NULL);
}

void OnDelete()
{
	View_SelCountSimple::Show( NULL, NULL);
	KGameSys::ReleaseMoveLock();
}

void OnLink( LPCSTR szName, lisp::var varParameter)
{
	if( stricmp( szName, "onbuy") == 0)
		OnBuy();
	else if( stricmp( szName, "onsell") == 0)
	{
		OnSell();
	}
	else 
		KHyperView::OnLink( szName, varParameter);
}

void OnBuy()
{
	int nCount = 0;
	int nMoney = 0;
	BOOL bHonor = false;

	for( int i = 0 ; i < SIZE; ++i)
	{
		CSlot& r = m_vBuySlot[ i];

		if( r.GetSelectCount() > 0 && r.m_pMacro)
		{
			ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));
			KMacro::CItem* pItem = (KMacro::CItem*) r.m_pMacro;

			nCount++;
			nMoney += r.GetSelectCount() * (pItem->m_nBuy*KGameSys::m_byTaxRate)/100;
		}
	}

	if( KMainCharInfo::m_nMoney < nMoney)
	{
		KWindowCollector::MBox( 157, MB_OK);
		return;
	}

	if( nCount > 255 || nCount < 1)
		return;

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;

	//KGameSys::AddInfoMessage( KMsg::Make( 1242, View_Script::m_nNpcID).c_str(), TEXTCOLOR_INFOMSG);
	p = WritePacket( p, "dbb", View_Script::m_nNpcID, KGameSys::m_byTaxRate, nCount);


	for( int i = 0 ; i < SIZE; ++i)
	{
		CSlot& r = m_vBuySlot[ i];
		if( r.GetSelectCount() > 0)
		{
			ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));
			KMacro::CItem* pItem = (KMacro::CItem*) r.m_pMacro;				
			if( pItem)
			{
				DWORD dwIndex = pItem->GetIndex();
				pItem = KMacro::FindItem( dwIndex);



				p = WritePacket( p, "ww", dwIndex, r.GetSelectCount() );
			}
		}
	}


	if(bHonor == FALSE)
	{
        KSocket::WritePacketAutoCrc(C2S_BUYITEM, "m", &buffer, p - pBegin);
	}
	else if(bHonor == TRUE)
	{
		// honor가 true 인 경우...
		if( bHonor == TRUE )
		{
		}
	}

	ResetSection();
	bHonor = FALSE;
}

void OnSell()
{
	int nCount = 0;
	for( int i = 0 ; i < SIZE; ++i)
	{
		CSlot& r = m_vSellSlot[ i];
		if( r.GetSelectCount() > 0 && r.m_pMacro)
			nCount++;
	}

	if( nCount > 255 || nCount < 1)
		return;

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;

	p = WritePacket( p, "db", View_Script::m_nNpcID, nCount);

	for( int i = 0 ; i < SIZE; ++i)
	{
		CSlot& r = m_vSellSlot[ i];
		if( r.GetSelectCount() > 0)
		{
			ASSERT( KMainCharInfo::FindItemFromIID( r.m_nItemID));

			p = WritePacket( p, "dw", r.m_nItemID, r.GetSelectCount());
		}
	}
    KSocket::WritePacketAutoCrc(C2S_SELLITEM, "m", pBegin, p - pBegin);

	ResetSection();
}

void OnSetType( BYTE byType) 
{ 
	InvalidateRect(); 
}

char* ProcessPacket( char* p)
{
	BYTE byTaxRate;
	p=ReadPacket( p, "b", &byTaxRate);

	KGameSys::m_byTaxRate = byTaxRate;
	SetTexti( "taxrate", KGameSys::m_byTaxRate);
	InvalidateRect();

	return p;
}
END
int View_Store2::m_nStore = 4;


BEGIN( View_Storehouse)
enum { 
	BORDER = 1,
	SLOTX = 6,
	SLOTY = 12,
	PAGE = 6,
	SIZE = (SLOTX*SLOTY),
};

CControlEx::CScrollFrame m_ctrlDownFrame;
CControlEx::CScrollFrame m_ctrlUpFrame;
CControlEx::CSlot m_vDownSlot[ SIZE];
CControlEx::CSlot m_vUpSlot[ SIZE];

BOOL IsScript() { return TRUE;}

void OnInit() {

	KGameSys::MoveLock();

	CPosition* pctrlDown = (CPosition*) FindElement( "posDown");
	CPosition* pctrlUp = (CPosition*) FindElement( "posUp");

	ASSERT( pctrlDown && pctrlUp);
	if( !pctrlDown || !pctrlUp)
		return;

	const int interval = LAYOUT_ICON_SIZE + BORDER;

	RECT rcFrame = { 0, 0, 0, 0};

	rcFrame.left	= m_ptWindow.x + pctrlDown->m_ptPosition.x;
	rcFrame.top		= m_ptWindow.y + pctrlDown->m_ptPosition.y;
	rcFrame.right	= rcFrame.left + interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
		rcFrame.bottom	= rcFrame.top  + interval * PAGE  + BORDER;

	m_ctrlDownFrame.m_nCellHeight	= interval;
	m_ctrlDownFrame.m_nPage			= interval * PAGE;
	m_ctrlDownFrame.m_nFull			= interval * SLOTY;

	m_ctrlDownFrame.Create( this, &rcFrame);

	OffsetRect( 
		&rcFrame, 
		pctrlUp->m_ptPosition.x - pctrlDown->m_ptPosition.x,
		pctrlUp->m_ptPosition.y - pctrlDown->m_ptPosition.y);

	m_ctrlUpFrame.m_nCellHeight		= interval;
	m_ctrlUpFrame.m_nPage			= interval * PAGE;
	m_ctrlUpFrame.m_nFull			= interval * SLOTY;

	m_ctrlUpFrame.Create( this, &rcFrame);

	for( int i = 0 ; i < SIZE; ++i) {
		m_vDownSlot[ i].Create( &m_ctrlDownFrame, 
			m_ptWindow.x + pctrlDown->m_ptPosition.x + interval * ( i % SLOTX) + BORDER,
			m_ptWindow.y + pctrlDown->m_ptPosition.y + interval * ( i / SLOTX) + BORDER,
			CSlot::STOREHOUSE_DOWN, i);

		m_vUpSlot[ i].Create( &m_ctrlUpFrame, 
			m_ptWindow.x + pctrlUp->m_ptPosition.x + interval * ( i % SLOTX) + BORDER,
			m_ptWindow.y + pctrlUp->m_ptPosition.y + interval * ( i / SLOTX) + BORDER,
			CSlot::STOREHOUSE_UP, i);
	}


	UpdateData();
}

void ResetSlots() {
	for( int i = 0 ; i < SIZE; ++i) {
		m_vDownSlot[ i].ClearMacro();
		m_vDownSlot[ i].SetSelectCount( 0);
		m_vDownSlot[ i].m_nSelMax = 0;

		m_vUpSlot[ i].ClearMacro();
		m_vUpSlot[ i].SetSelectCount( 0);
		m_vUpSlot[ i].m_nSelMax = 0;
	}
}

void ResetSection() {
	for( int i = 0 ; i < SIZE; ++i) {
		m_vDownSlot[ i].SetSelectCount( 0);
		m_vUpSlot[ i].SetSelectCount( 0);
	}

	ChangeSelCount();
}

void UpdateData() {
	ResetSlots();

	int nDest = 0;
	for( unsigned int i = 0 ; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
	{
		CSlot& r = m_vUpSlot[ nDest];
		CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
		KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
		ASSERT( pItem);
		if( pItem && !info.IsWearItem()) {
			r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
			r.SetInfo( info);
			r.m_nSelMax = info.nNum;
			nDest++;
		}
	}

	for( unsigned int i = 0 ; i < SIZE; ++i)
	{
		CSlot& r = m_vDownSlot[ i];

		if( i < KMainCharInfo::m_vStoreHouseInfo.size()) {
			CItemInfo& info = KMainCharInfo::m_vStoreHouseInfo[ i];

			KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
			ASSERT( pItem);
			if( pItem){
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
			}
		}
	}

	SetTexti( "money", KMainCharInfo::m_nMoney);
	ChangeSelCount();
}

void ChangeSelCount() {
	int nUpMoney = 0;
	int nDownMoney = 0;

	for( int i = 0 ; i < SIZE; ++i) {
		KMacro::CItem* pDownItem = ( KMacro::CItem*) m_vDownSlot[ i].m_pMacro;
		KMacro::CItem* pUpItem = ( KMacro::CItem*) m_vUpSlot[ i].m_pMacro;

		if( pDownItem && ( m_vDownSlot[ i].GetSelectCount() >= 1) && pDownItem->m_nBigClass == IC_MONEY)
			nDownMoney += m_vDownSlot[ i].GetSelectCount();

		if( pUpItem && ( m_vUpSlot[ i].GetSelectCount() >= 1) && pUpItem->m_nBigClass == IC_MONEY)
			nUpMoney += m_vUpSlot[ i].GetSelectCount();
	}

	SetTexti( "valueDown", nDownMoney);
	SetTexti( "valueUp", nUpMoney);

	InvalidateRect();
}

void OnMessage( int nMessageID, CControl* pCtrl) {
	if( CM_SLOT_CLICK == nMessageID && pCtrl) {
		View_SelCountSimple::Show( NULL, NULL);

		CSlot* pSlot = ( CSlot*) pCtrl;
		KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;
		if( NULL == pItem) {
			ResetSection();
			return;
		}

		BOOL bControl = 0xFFF0 & GetAsyncKeyState( VK_CONTROL);			
		if( !bControl)
			ResetSection();

		if( pItem && pItem->IsPlural())
			View_SelCountSimple::Show( this, pSlot);
		else {
			if( pSlot->GetSelectCount() == 0)
				pSlot->SetSelectCount( 1);
			else
				pSlot->SetSelectCount( 0);

			ChangeSelCount();
		}
	}

	if( CM_SLOT_SELCOUNT == nMessageID)
		ChangeSelCount();
}

void OnLButtonDown(POINT pt, WPARAM wParam) {
	KHyperView::OnLButtonDown( pt, wParam);
	View_SelCountSimple::Show( NULL, NULL);
}

void OnDelete() {
	View_SelCountSimple::Show( NULL, NULL);
	KGameSys::ReleaseMoveLock();
}

void OnLink( LPCSTR szName, lisp::var varParameter) {
	if( stricmp( szName, "ondown") == 0)
		OnDown();
	else if( stricmp( szName, "onup") == 0)
		OnUp();
	else
		KHyperView::OnLink( szName, varParameter);
}

void OnDown() {
	int nCount = 0;
	for( int i = 0 ; i < SIZE; ++i) {
		CSlot& r = m_vDownSlot[ i];
		if( r.GetSelectCount() > 0 && r.m_pMacro) {
			ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));
			KMacro::CItem* pItem = (KMacro::CItem*) r.m_pMacro;
			nCount++;
		}
	}

	if( nCount > 255 || nCount < 1)
		return;

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;

	p = WritePacket( p, "b", nCount);

	for( int i = 0 ; i < SIZE; ++i)
	{
		CSlot& r = m_vDownSlot[ i];
		if( r.GetSelectCount() > 0) {
			ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));
			KMacro::CItem* pItem = (KMacro::CItem*) r.m_pMacro;
			DWORD dwIndex = pItem->GetIndex();

			p = WritePacket( p, "ww", dwIndex, r.GetSelectCount());
		}
	}
	ResetSection();
}

void OnUp() {
	int nCount = 0;
	for( int i = 0 ; i < SIZE; ++i) {
		CSlot& r = m_vUpSlot[ i];
		if( r.GetSelectCount() > 0 && r.m_pMacro)
			nCount++;
	}

	if( nCount > 255 || nCount < 1)
		return;

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;

	p = WritePacket( p, "b", nCount);

	for( int i = 0 ; i < SIZE; ++i) {
		CSlot& r = m_vUpSlot[ i];
		if( r.GetSelectCount() > 0) {
			ASSERT( KMainCharInfo::FindItemFromIID( r.m_nItemID));

			p = WritePacket( p, "dw", r.m_nItemID, r.GetSelectCount());
		}
	}

	ResetSection();
}

void OnSetType( BYTE byType)
{
	InvalidateRect();
}
END

/**
 *  초기 서버 선택창
 * \param View_SelServer 
 * \return 
 */
BEGIN( View_SelServer)
	BOOL m_bChangeLimitMark;


	void OnInit()
	{
		WRITELOG( "View_SelServer::OnInit\n");

		//KMainCharInfo::m_nSelServer = g_nServer;
        
        // 현재 접속 상태일때만 끊는다.
        KSocket::DisConnect();
        KSocket::DestroySocket();

		KWorldEffectSystem::ChkStateKey( 0, 0);

		if (!MMap::IsLoaded()) {
			MMap::Load("Map\\login_map", 0, 6);
			XSystem::m_originPatchX = 0;
			XSystem::m_originPatchY = 6;
		}

		KGameSys::LoginEffect( TRUE);

		KCamera::SetCameraState( KCamera::CAMERA_LOGIN);
		DestroyCreatures();
		KGameSys::EndPlay();

		POINT pos;
		pos.x = (KWindowCollector::GetViewWidth()/2) -(m_sizeWindow.cx/2);
		pos.y = KWindowCollector::GetViewHeight() -(m_sizeWindow.cy + 110);
		OnMove( pos);


		HyperElement::CList* pServerList = (HyperElement::CList*) FindElement( "server");
		if( pServerList)
		{
			if( KGameSys::m_byTestClient & KGameSys::KOR_TEST || KGameSys::GetClientCountryCode() != 1)
				pServerList->SetCurSel(0);
			else
				pServerList->SetCurSel(1);
		}

		XSoundSystem::PlayMusic("bgm001");

#ifdef _DEBUG
		int nAutoLogin = GetPrivateProfileInt( "login", "autologin", 0, "./debug.ini");
		if( nAutoLogin)
		{
			int server = GetPrivateProfileInt( "login", "server", -1, "./debug.ini");
			if( server != -1 && server < int( KMacro::m_ServerVec.size()))
			{
				KMainCharInfo::m_nSelServer = server;
				Close();
				KWindowCollector::Load( "login");
				return;
			}
		}
#endif
		if( pServerList) {
			for( KMacro::t_ServerVec::iterator it = KMacro::m_ServerVec.begin(); it != KMacro::m_ServerVec.end(); ++it)
			{				
				KMacro::ServerListItem& rItem = (*it);

#ifdef _DEBUG
				pServerList->AddString( rItem.name.c_str(), TEXTCOLOR_GENERAL );
#else

				if( KGameSys::m_bDebugClient)
					pServerList->AddString( rItem.name.c_str(), TEXTCOLOR_GENERAL );
				else
				{
					if( KGameSys::m_byTestClient & KGameSys::CHI_TEST)
					{
						if( rItem.byNB == 0)
							pServerList->AddString( rItem.name.c_str(), TEXTCOLOR_GENERAL );
					}
					else
					{
						if( rItem.byNB != 0)
							pServerList->AddString( rItem.name.c_str(), TEXTCOLOR_GENERAL );					
					}
				}
#endif
			}			
		}
		m_bChangeLimitMark = FALSE;

		// 한글Client만 나온다.
		if( KGameSys::GetClientCountryCode() == 1)
		{
			if( NULL == KWindowCollector::Find( "limit18"))
				KWindowCollector::Load( "limit18");

			if( NULL == KWindowCollector::Find( "limit18warning"))
				KWindowCollector::Load( "limit18warning");
		}
        

	}
	
	void OnOK() {
		HyperElement::CList* pServerList = (HyperElement::CList*) FindElement( "server");
		KMainCharInfo::m_nSelServer = pServerList->GetCurSel();

        // 서버가 선택되었다면 무조건 로깅상태로 만든다.
		if( KMainCharInfo::m_nSelServer != -1) {
			Close();
			KWindowCollector::Load( "login");
		}
	}

	void OnCancel()
	{
		KWindowCollector::GameExit();
	}

	void OnLink( LPCSTR szName, lisp::var param)
	{
		if( stricmp( szName,"ok") == 0)
		{
			OnOK();
		}
		else if( stricmp( szName, "exit") == 0)
		{
			OnCancel();
		}
	}

	void OnMessage( int nType, CControl* pFrom){	
		switch( nType)
		{
            // 서버의 리스트를 선택할때(이동시)
			case CM_LIST_SELCHANGE: //diob=등급표시: 서버선택시 등급표시
				{				
					BOOL bFlag = FALSE;
					HyperElement::CList* pServerList = (HyperElement::CList*) FindElement( "server");
					if( pServerList->GetCurSel() <= 1)		
						bFlag = FALSE;		
					else		
						bFlag = TRUE;		

					if( bFlag != m_bChangeLimitMark)
					{
						m_bChangeLimitMark = bFlag;

						if( KGameSys::m_nACP == 949)
						{
							if( m_bChangeLimitMark)
							{
								View_Limit18* pLimitMark = (View_Limit18*) KWindowCollector::Find( "limit18");
								if( pLimitMark)
									pLimitMark->OnCancel();

								if( NULL == KWindowCollector::Find( "limit15"))		
									KWindowCollector::Load( "limit15");	
							}
							else
							{
								View_Limit15* pLimitMark = (View_Limit15*) KWindowCollector::Find( "limit15");
								if( pLimitMark)
									pLimitMark->OnCancel();

								if( NULL == KWindowCollector::Find( "limit18"))		
									KWindowCollector::Load( "limit18");	
							}
						}
					}
				} break;
            // 서버의 리스트를 더블클릭시(확인과 동일)
			case CM_LIST_DBCLICK:
				{
					BOOL bFlag = FALSE;
					HyperElement::CList* pServerList = (HyperElement::CList*) FindElement( "server");
					int nCur = pServerList->GetCurSel();
					if( nCur <= 1)		
						bFlag = FALSE;		
					else		
						bFlag = TRUE;		

					if( bFlag != m_bChangeLimitMark)
					{
						m_bChangeLimitMark = bFlag;

						if( KGameSys::m_nACP == 949)
						{
							if( m_bChangeLimitMark)
							{
								View_Limit18* pLimitMark = (View_Limit18*) KWindowCollector::Find( "limit18");
								if( pLimitMark)
									pLimitMark->OnCancel();

								if( NULL == KWindowCollector::Find( "limit15"))
									KWindowCollector::Load( "limit15");	
							}
							else
							{
								View_Limit15* pLimitMark = (View_Limit15*) KWindowCollector::Find( "limit15");
								if( pLimitMark)
									pLimitMark->OnCancel();

								if( NULL == KWindowCollector::Find( "limit18"))		
									KWindowCollector::Load( "limit18");	
							}
						}
					}

					if( nCur >= 0)
					{
						OnOK();
					}
				} break;
		}
	}
END

BEGIN( View_OptionMain)

	void OnCreate()
	{
		KHyperView* pView = (KHyperView*)( KWindowCollector::Find( "partysmall" ) );
		if ( pView != NULL )
		{
			KWindowCollector::CloseReservation( "partysmall" );
		}
	}

	void OnCancel()
	{
		Close();
	}

	void OnLink( LPCSTR szName, lisp::var param)
	{
		if( stricmp( szName, "gameexit") == 0)
		{

//#ifdef _SDW_DEBUG	// 새로운 자객 시스템
			if( !( CGame_Character::m_Master->m_dwGState & CGS_ONPK)
				)		
			{
				KWindowCollector::MBox( 110, MB_YESNO, KWindowCollector::ACTION_CALLGAMEEXIT);			
			}
			else
				KGameSys::AddInfoMessage( KMsg::Get( 1111), TEXTCOLOR_FAILED);

//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06  //대포 시스템
			if( CGame_Character::m_Master->m_dwGState & CGS_INVINCIBLE )
			{
				CGame_Character::m_Master->m_dwGState &= ~CGS_INVINCIBLE;
			}

			CGame_Character::m_nCannonID = -1;

			m_bMoveLockCannon = FALSE;
			m_bCannonReady = FALSE;
			m_byCannonRtating = 0;

			m_fCannonFirstRotate = 0.0f;
			m_fCannonTransperRotate = 0.0f;
			m_bCannonRangeCheck = FALSE;

//#endif

//#else
//			KWindowCollector::MBox( 110, MB_YESNO, KWindowCollector::ACTION_CALLGAMEEXIT);	
//#endif				
			Close();
		}
		else if( stricmp( szName, "cancel") == 0)
			Close();

		else if( stricmp( szName, "selchar") == 0)
		{
//#ifdef _SDW_DEBUG	// 새로운 자객 시스템
				if( !(CGame_Character::m_Master->m_dwGState & CGS_ONPK)
					)
				{
					if( VERSION( 4, 6, 23, 13))
					{
                        KSocket::WritePacketAutoCrc(C2S_RESTART, "b", 1);
					}
					else
					{
                        KSocket::WritePacketAutoCrc(C2S_RESTART, "");
					}
				}
				else
					KGameSys::AddInfoMessage( KMsg::Get( 1111), TEXTCOLOR_FAILED);


//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06  //대포 시스템
			if( CGame_Character::m_Master->m_dwGState & CGS_INVINCIBLE)
			{
				CGame_Character::m_Master->m_dwGState &= ~CGS_INVINCIBLE;
			}

			CGame_Character::m_nCannonID = -1;

			m_bMoveLockCannon = FALSE;
			m_bCannonReady = FALSE;
			m_byCannonRtating = 0;

			m_fCannonFirstRotate = 0.0f;
			m_fCannonTransperRotate = 0.0f;
			m_bCannonRangeCheck = FALSE;
//#endif
//#else
//			if( VERSION( 4, 6, 23, 13))		
//				KSocket::WritePacket( C2S_RESTART, "b", 1);
//			else
//				KSocket::WritePacket( C2S_RESTART, "");
//#endif
			Close();
		}
		else if( stricmp( szName, "graphicsop") == 0)
		{
			KWindowCollector::CloseReservation( "graphics_option");
			KWindowCollector::Load( "graphics_option");
			Close();
		} 
		else if( stricmp( szName, "soundop") == 0)
		{
			KWindowCollector::CloseReservation( "sound_option");
			KWindowCollector::Load( "sound_option");
			Close();
		}
		else if( stricmp( szName, "gamesetup") == 0)
		{
			KWindowCollector::CloseReservation( "gameetc_option");
			KWindowCollector::Load( "gameetc_option");
			Close();
		}
		else
			KHyperView::OnLink( szName, param);
	}
END


BEGIN(View_MBOK)
	int m_nType;
	int m_nAction;
	int m_nDest;
	int m_nDest2;
	
	void OnInit() {
		TRACE( "View_MBOX::OnInit\n");		
		POINT pos;
 		pos.x = KWindowCollector::GetViewWidth() - m_sizeWindow.cx -70;
 		pos.y = KWindowCollector::GetViewHeight() - m_sizeWindow.cy -70;
 		OnMove( pos);
	}

	void OnDelete()
	{
		TRACE( "View_MBOX::OnDelete\n");
	}

	void OnLink( LPCSTR szName, lisp::var param)
	{
		if( m_nType & MB_OK)
		{
			OnOK();
			return;
		}

		if ( stricmp( szName, "ok" ) == 0 )
		{
			OnOK();
		}
		else if( stricmp( szName, "cancel") == 0)
		{
			OnCancel();
		}
		else
		{
			KHyperView::OnLink( szName, param);
		}
	}

	void OnCancel()
	{
		if (m_nType & MB_YESNO) 
        {
			switch(m_nAction)
			{
			case KWindowCollector::ACTION_TRADE:
				{
                    KSocket::WritePacketAutoCrc(C2S_ANS_ASKTRADE, "bd", 0, m_nDest);
					KGameSys::AddInfoMessage( KMsg::Get( 187));
				}
				break;
			case KWindowCollector::ACTION_PARTY:
				{
                    KSocket::WritePacketAutoCrc(C2S_ANS_ASKPARTY, "bd", 0, m_nDest);
				}
				break;
			case KWindowCollector::ACTION_PVP:
				{
					CGameTarget* pTarget = CGame_Character::FindCharacter( m_nDest);
					if( pTarget && pTarget->m_byKind == CK_PLAYER)
					{
                        KSocket::WritePacketAutoCrc(C2S_ANS_ASKPVP, "bd", 0, m_nDest);
						KGameSys::AddInfoMessage( KMsg::Make( 516, pTarget->m_pCharaterName).c_str());
					}				
				}break;			  
			case KWindowCollector::ACTION_MLM:
				{
                    KSocket::WritePacketAutoCrc(C2S_MLM, "bdb", MLM_M_REPLYFROMCLNT, m_nDest, 0);
				}
				break;
			case KWindowCollector::ACTION_USEREVIVEITEM:
				break;
			case KWindowCollector::ACTION_BUYSTALLITEM_ANS:
				KGameSys::CancelStallItem();
				break;
			case KWindowCollector::ACTION_CHANGEFACE:
				{
					View_ChangeFace* pView = ( View_ChangeFace*)KWindowCollector::Find("changeface");
					if( pView)
					{
						pView->OnOffHelmet( TRUE);
						pView->EndChangeFace();						
					}
				} break;

			case KWindowCollector::ACTION_COOKUPBOARD:
				{
					View_CookUpBoard* pView = (View_CookUpBoard*)KWindowCollector::Find("cub");
					if( pView)
					{
						pView->OnSetCount(-1);
					}
					Close();
				}
				break;




			case KWindowCollector::ACTION_RESTORE_EXP:
				{
					Close();
				}
				break;
			}

			Close();
		}
		else
			OnOK();
	}

	void OnOK()
	{
		switch( m_nAction)
		{
		case KWindowCollector::ACTION_RELOGIN:
			KWindowCollector::CloseAll();
			KWindowCollector::Load( "login");
			break;

		case KWindowCollector::ACTION_SELSERVER:
			KWindowCollector::CloseAll();

			if( !KGameSys::m_bDebugClient)
			{
				if( KGameSys::m_byTestClient & KGameSys::KOR_TEST)
					KWindowCollector::GameExit();
				else
					KWindowCollector::Load( "selserver");
			}
			else
				KWindowCollector::Load( "selserver");

			break;

		case KWindowCollector::ACTION_TRASH:
			{
                KSocket::WritePacketAutoCrc(C2S_TRASHITEM, "d", m_nDest);
				Close();
			}
			break;

		case KWindowCollector::ACTION_DELETECHAR:
			{
                KSocket::WritePacketAutoCrc(C2S_DELPLAYER, "d", m_nDest);
				Close();				
			}
			break;

		case KWindowCollector::ACTION_GAMEEXIT:
			KWindowCollector::GameExit();
			Close();
			break;
		case KWindowCollector::ACTION_CALLGAMEEXIT:
			{


                KSocket::WritePacketAutoCrc(C2S_GAMEEXIT, "");

				Close();
			}
			break;
		case KWindowCollector::ACTION_TRADE:
			{
                KSocket::WritePacketAutoCrc(C2S_ANS_ASKTRADE, "bd", 1, m_nDest);
				Close();
			}
			break;
		case KWindowCollector::ACTION_PARTY:
			{
                KSocket::WritePacketAutoCrc(C2S_ANS_ASKPARTY, "bd", 1, m_nDest);
				Close();			
			}
			break;
		case KWindowCollector::ACTION_MLM:
			{
                KSocket::WritePacketAutoCrc(C2S_MLM, "bdb", MLM_M_REPLYFROMCLNT, m_nDest, 1);
				Close();
			}
			break;
		case KWindowCollector::ACTION_MLMOUT:
			{
                KSocket::WritePacketAutoCrc(C2S_MLM , "bd", MLM_M_BREAKRELATION, m_nDest);
				Close();
			}
			break;    
		case KWindowCollector::ACTION_ENCHANTITEM:
			{
				View_EnchantItem *p;

				Close();

				CItemInfo *pItemInfo = KMainCharInfo::FindItemFromIID(m_nDest2);
				KMacro::CItem *pItem = KMacro::FindItem(pItemInfo->wIndex);

				CItemInfo *pItemInfo2 = KMainCharInfo::FindItemFromIID(m_nDest);
				KMacro::CItem *pItem2 = KMacro::FindItem(pItemInfo2->wIndex);
				// 연마제가 적용된 아이템또는 연마제 아이템을 사용할때는 그냥 넘어간다.



#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
				if( !(pItemInfo->wInfo & ITEM_PROTECTED) && !pItem2->m_byProtect)
				{
					if (!(m_nType & MB_ICONWARNING) && pItemInfo->byCurEnd <= 5 && pItem && pItem->m_nBigClass != IC_ORNAMENT)
					{
						KWindowCollector::MBox(KMsg::Make(300).c_str(),MB_YESNO | MB_ICONWARNING,KWindowCollector::ACTION_ENCHANTITEM,m_nDest,m_nDest2);
						break;
					}
				}
#else
				if( !(pItemInfo->byInfo & ITEM_PROTECTED) && !pItem2->m_byProtect)
				{
					if (!(m_nType & MB_ICONWARNING) && pItemInfo->byCurEnd <= 5 && pItem && pItem->m_nBigClass != IC_ORNAMENT)
					{
						KWindowCollector::MBox(KMsg::Make(300).c_str(),MB_YESNO | MB_ICONWARNING,KWindowCollector::ACTION_ENCHANTITEM,m_nDest,m_nDest2);
						break;
					}
				}
#endif 
				

				if (KWindowCollector::Find("enchantitem_ex"))
					KWindowCollector::CloseReservation("enchantitem_ex");
				p = (View_EnchantItem *)KWindowCollector::Load("enchantitem_ex");
				p->SetIID(m_nDest,m_nDest2);
				p->OnSetType( 0);
			}
			break;
		case KWindowCollector::ACTION_PROTECTENCHANTITEM:
			{
				View_EnchantItem *p;

				Close();

				CItemInfo *pItemInfo = KMainCharInfo::FindItemFromIID(m_nDest2);
				KMacro::CItem *pItem = KMacro::FindItem(pItemInfo->wIndex);

				CItemInfo *pItemInfo2 = KMainCharInfo::FindItemFromIID(m_nDest);
				KMacro::CItem *pItem2 = KMacro::FindItem(pItemInfo2->wIndex);

				if (KWindowCollector::Find("enchantitem_ex"))
					KWindowCollector::CloseReservation("enchantitem_ex");
				p = (View_EnchantItem *)KWindowCollector::Load("enchantitem_ex");
				p->SetIID(m_nDest,m_nDest2);
				p->OnSetType( 1);
			}
			break;
		case KWindowCollector::ACTION_REPAIRITEM:
			{
                KSocket::WritePacketAutoCrc(C2S_ENCHANTITEM, "dd", m_nDest, m_nDest2);
				Close();
			}
			break;
		case KWindowCollector::ACTION_PVP:
			{
                KSocket::WritePacketAutoCrc(C2S_ANS_ASKPVP, "bd", 1, m_nDest);
				Close();
			}
			break;
		case KWindowCollector::ACTION_COPYPLAYER: 
			{
				KWindowCollector::CloseAll();
				KWindowCollector::Load( "login");
			} break;
		case KWindowCollector::ACTION_BILLINGALERT:
			{
				KWindowCollector::CloseAll();

				if( !KGameSys::m_bDebugClient)
				{
					if( KGameSys::m_byTestClient & KGameSys::KOR_TEST)
						KWindowCollector::GameExit();
					else
						KWindowCollector::Load( "selserver");			
				}
				else
					KWindowCollector::Load( "selserver");
			} break;
		case KWindowCollector::ACTION_USEREVIVEITEM:
			{
				if( KMainCharInfo::m_dwGState & CGS_KO)
				{
                    KSocket::WritePacketAutoCrc(C2S_USEITEM, "d", m_nDest);
				}
				Close();
			} break;
		case KWindowCollector::ACTION_SAVEPOSITION_ADD:
			{
				if( strlen( KSavePosSystem::m_strTempName.c_str()) > 0)	
				{
                    KSocket::WritePacketAutoCrc( C2S_SETMYTELPT, "bs", 0, KSavePosSystem::m_strTempName.c_str() );
				}
				
				Close();
			} break;
		case KWindowCollector::ACTION_SAVEPOSITION_DELETE:
			{
				if( strlen( KSavePosSystem::m_strTempName.c_str()) > 0)
				{
                    KSocket::WritePacketAutoCrc( C2S_SETMYTELPT, "bs", 1, KSavePosSystem::m_strTempName.c_str() );
					KSavePosSystem::Delete_SavePos( KSavePosSystem::m_strTempName.c_str());
				}
				Close();
			} break;
		case KWindowCollector::ACTION_SAVEPOSITION_MOVE:
			{
				if( strlen( KSavePosSystem::m_strTempName.c_str()) > 0)
				{
                    KSocket::WritePacketAutoCrc( C2S_SETMYTELPT, "bs", 3, KSavePosSystem::m_strTempName.c_str() );
					KWindowCollector::CloseReservation( "saveposition");
				}
				Close();
			} break;
		case KWindowCollector::ACTION_WEAPONUPGRADE_DESTROY:
			{
				if (KWindowCollector::Find("enchantitem_ex"))
					KWindowCollector::CloseReservation("enchantitem_ex");
				View_EnchantItem* p = ( View_EnchantItem*)KWindowCollector::Load("enchantitem_ex");
				p->SetIID(m_nDest,m_nDest);
				p->OnSetType( 2);

				Close();
			} break;
		case KWindowCollector::ACTION_WEAPONUPGRADE_RATEUP:
			{
				if (KWindowCollector::Find("enchantitem_ex"))
					KWindowCollector::CloseReservation("enchantitem_ex");
				View_EnchantItem* p = ( View_EnchantItem*)KWindowCollector::Load("enchantitem_ex");
				p->SetIID(m_nDest,m_nDest);
				p->OnSetType( 3);

				Close();
			} break;
		case KWindowCollector::ACTION_WEAPONUPGRADE_LEVEL:
			{
				if (KWindowCollector::Find("enchantitem_ex"))
					KWindowCollector::CloseReservation("enchantitem_ex");
				View_EnchantItem* p = ( View_EnchantItem*)KWindowCollector::Load("enchantitem_ex");
				p->SetIID(m_nDest,m_nDest);
				p->OnSetType( 4);

				Close();
			} break;
		case KWindowCollector::ACTION_BUYSTALLITEM_ANS:
			{
				KGameSys::BuyStallItem();
				Close();
			} break;
		case KWindowCollector::ACTION_CHANGEFACE:
			{
				View_ChangeFace* pView = ( View_ChangeFace*)KWindowCollector::Find("changeface");
				if( pView)
				{
					pView->OnOffHelmet( TRUE);
					pView->EndChangeFace();
                    KSocket::WritePacketAutoCrc(C2S_EVENT , "bbb", EVENT_CHANGEFACE, m_nDest, m_nDest2);
				}
				Close();
			} break;
		case KWindowCollector::ACTION_DELETECHAR_FAIL:
			{
				ReleaseCapture();
				Control::CContext::UnlockCapture();
				Close();
			} break;
		case KWindowCollector::ACTION_CHANGEGRADE:
			{
                KSocket::WritePacketAutoCrc(C2S_MOD2NDJOB, "b", m_nDest);
				Close();
			}
			break;
		case KWindowCollector::ACTION_EXCHANGEOFMONEY:
			{
                KSocket::WritePacketAutoCrc(C2S_EX_GEUMJUN_JAMOJUN, "bb", m_nDest, m_nDest2);
				Close();
			}
			break;	
		case KWindowCollector::ACTION_COOKUPBOARD:
			{	
				View_CookUpBoard* pView = (View_CookUpBoard*)KWindowCollector::Find("cub");
				if( pView)
				{
					pView->OnSelClear();
				}
				Close();			
			}
			break;
		case KWindowCollector::ACTION_ITEMMIXING:
			{
				//View_ItemMixing* pView = (View_ItemMixing*)KWindowCollector::Find("mix");
				//if( pView)
				//{
				//	pView->Send_Data();
				//}
				View_EnchantItem *p;

				Close();	


				if (KWindowCollector::Find("enchantitem_ex"))
					KWindowCollector::CloseReservation("enchantitem_ex");
				p = (View_EnchantItem *)KWindowCollector::Load("enchantitem_ex");
				p->OnSetType( 5);
				
			}
			break;





		case KWindowCollector::ACTION_RESTORE_EXP:
			{
				View_Production_Bar* pView = (View_Production_Bar*)( KWindowCollector::Find( "productionbar") );
				if ( pView == NULL )
				{
					pView = (View_Production_Bar*)( KWindowCollector::Load( "productionbar") );
					pView->OnSetType( 10 );
					pView->UpdataProgress();
				}

				Close();
			}
			break;
		default:
			Close();
		}
	}

	void UpdateData()
	{
		switch( m_nAction)
		{
			case KWindowCollector::ACTION_WEAPONUPGRADE_DESTROY:
			case KWindowCollector::ACTION_WEAPONUPGRADE_RATEUP:
			case KWindowCollector::ACTION_WEAPONUPGRADE_LEVEL:
			case KWindowCollector::ACTION_CHANGEFACE:
			case KWindowCollector::ACTION_DELETECHAR_FAIL:
				{
					ReleaseCapture();
					Control::CContext::UnlockCapture();

					SetCapture();
					Control::CContext::LockCapture();
				} break;
			case KWindowCollector::ACTION_CALLGAMEEXIT:
				{
					POINT pos;
					pos.x = KWindowCollector::GetViewWidth()/2 - m_sizeWindow.cx/2;
					pos.y = KWindowCollector::GetViewHeight()/2 - m_sizeWindow.cy/2;
					OnMove( pos);
				} break;	
		}
	}

END

BEGIN( View_Chatting)

	void OnLButtonDown(POINT pt, WPARAM wParam){
		m_ptFrom = pt;
		SetCapture();
	}

	void OnLButtonUp(POINT pt, WPARAM wParam){
		KGameSys::OnChattingFocus();
	}

	void OnMouseMove(POINT pt, WPARAM wParam)
	{
		if (wParam & MK_LBUTTON && m_ptFrom.x != -1 && this == CContext::GetCapture()) {
			POINT ptNew = { m_ptWindow.x + pt.x - m_ptFrom.x, m_ptWindow.y + pt.y - m_ptFrom.y};
			OnMove( ptNew);
			m_ptFrom = pt;

			OnSize( KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight() -ANGERHEIGHT);
		} else {
			ReleaseCapture();
		}
	}
	
	CControl* OnControlFromPoint(POINT pt) {
		CControl *pControl = CControl::OnControlFromPoint(pt);
		if( pControl)
			return pControl;

		if( PtInRect( &m_rcClip, pt)) 
			return this;
		return 0;
	}
	
	void OnCancel() {
		CContext::SetFocus( NULL);
	}


	void OnOK() {
		char vStr[ 128];
		GetText( "input", vStr, 127);

		if( vStr[ 0] == 0) {
			CContext::SetFocus( NULL);
			return;
		}

		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "input");
		if( pEdit) pEdit->m_editor.Clear();
	

		if( KCommand::ProcessCommand( vStr))
			return;

#ifdef _SOCKET_TEST
        KSocket::WritePacketAutoCrc(C2S_CHATTING, "s", vStr);
#endif
	}
END




/**
 * 로그인 창 정의
 * \param View_Login 
 * \return 
 */
BEGIN( View_Login)	

	void OnDelete() {
		TRACE( "View_Login Deleted\n");
	}


	void OnInit() {
		WRITELOG( "View_Login::OnInit ENTER\n");

		KCamera::SetCameraState( KCamera::CAMERA_LOGIN);
		DestroyCreatures();
		KGameSys::EndPlay();	

		KSocket::DisConnect();
		KSocket::DestroySocket();

		KMainCharInfo::m_bLoginEnable = false;
		
		KSocket::CreateSocket();

		POINT pos;
		pos.x = (KWindowCollector::GetViewWidth()/2) -(m_sizeWindow.cx/2);
		pos.y = KWindowCollector::GetViewHeight() -(m_sizeWindow.cy + 110);
		OnMove( pos);

		// 테스트 서버는 서버 선택없이 바로 로그인창으로 간다.
        // 정식버전일 경우(테섭외에)
		if( !KGameSys::m_bDebugClient)
		{
			if( KGameSys::m_byTestClient & KGameSys::KOR_TEST)
			{
				int nCount=0;
				for( KMacro::t_ServerVec::iterator it = KMacro::m_ServerVec.begin(); it != KMacro::m_ServerVec.end(); ++it)
				{
					KMacro::ServerListItem& rItem = (*it);
					if( rItem.byNB == 0)
					{
						KMainCharInfo::m_nSelServer = nCount;
						break;
					}
					nCount+=1;
				}
			}
			else if( KGameSys::m_byTestClient & KGameSys::CHI_TEST)
			{
				int nCount=0;
				for( KMacro::t_ServerVec::iterator it = KMacro::m_ServerVec.begin(); it != KMacro::m_ServerVec.end(); ++it)
				{
					KMacro::ServerListItem& rItem = (*it);
					if( rItem.byNB != 0)					
						nCount+=1;
				}
				KMainCharInfo::m_nSelServer += nCount;
			}
		}

/*		if( !KGameSys::m_bDebugClient && KGameSys::GetClientCountryCode() == 2)
		{
			KMainCharInfo::m_nSelServer = 0;
		}*/

		BOOL bFlag=FALSE;

		if( KMainCharInfo::m_nSelServer != -1 && KMainCharInfo::m_nSelServer < int( KMacro::m_ServerVec.size()) )
		{
			KMacro::ServerListItem& rItem = KMacro::m_ServerVec[KMainCharInfo::m_nSelServer];

			if( !KSocket::ConnectServer( rItem.ip.c_str(), rItem.port))
			{
				Close();
				KWindowCollector::MBox( 4, MB_OK, KWindowCollector::ACTION_SELSERVER);
			} 
            else 
            {
                // 시간 동기화 체크!!!! 스피드 핵때문일듯
				int nAppTime = (int)(DXUtil_Timer( TIMER_GETAPPTIME ) * 1000.0f);

				SYSTEMTIME SystemTime_Local;
				SYSTEMTIME SystemTime_Standard;
				::GetLocalTime( &SystemTime_Local);
				::GetSystemTime( &SystemTime_Standard);				

				char data[512];
				memset(data, 0, 512);
				GetLocaleInfo(LOCALE_SYSTEM_DEFAULT, LOCALE_SENGLANGUAGE, data, 511);
				GetLocaleInfo(LOCALE_SYSTEM_DEFAULT, LOCALE_ICOUNTRY, data, 511);
				GetLocaleInfo(LOCALE_SYSTEM_DEFAULT, LOCALE_IDEFAULTLANGUAGE, data, 511);

                int nQ = 0;

                KSocket::WritePacketAutoCrc(C2S_CONNECT, "d", nAppTime);

			}
			bFlag=TRUE;
		}

		CharSelSystem::m_bLogin = FALSE;

		if( !bFlag)
			OnCancel();
		
		KGameSys::LoginEffect( TRUE);

		WRITELOG( "View_Login::OnInit LEAVE\n");
	}

    void OnPaint( HDC hdc, LPRECT prcClip)
    {
        KHyperView::OnPaint(hdc, prcClip);
    }

	/**
	 *  창의 이벤트와 연결시켜주는 역할
	 * \param szName 
	 * \param param 
	 */
	void OnLink( LPCSTR szName, lisp::var param)
	{
		if( stricmp( szName,"OK") == 0)
		{
			OnOK();
		}
		else if( stricmp( szName, "EXIT") == 0)
		{
			OnCancel();
		}
	}

    /// "확인" 을 눌렀을 시 실행
	void OnOK() {
		if( KMainCharInfo::m_bLoginEnable)
		{
			std::string id, pass;
			GetText( "id", &id);
			GetText( "pass", &pass);

			if( id.empty()) {
				KWindowCollector::MBox( 7, MB_OK);
				return;
			}			
			if( pass.empty()) {
				KWindowCollector::MBox( 15, MB_OK);
				return;
			}
			if( id.size() > LEN_ID) {
				KWindowCollector::MBox( 2, MB_OK);
				return;
			}
			if( pass.size() > LEN_PWD) {
				KWindowCollector::MBox( 3, MB_OK);
				return;
			}

			BOOL bOK;
            bOK = KSocket::WritePacketAutoCrc( C2S_LOGIN, "ss", id.c_str(), pass.c_str() );
			if( bOK) {
				HyperElement::CButton* m_pButton = ( HyperElement::CButton*) FindElement( "OK");
				if( m_pButton)
					m_pButton->m_bDisabled = TRUE;

				WRITELOG( "Login::OnOK Send SUCCESS\n");

                // 현재 창을 닫는다.!!!
				Close();
			} else {
				WRITELOG( "Login::OnOK Send FAIL\n");
				KWindowCollector::MBox( 163, MB_OK);
			}

            // 캐릭터 셀렉 시스템으로 이동하기 위한 변수 설정!
			CharSelSystem::m_bLogin = TRUE;
		}
	}

	void OnCancel()
	{
		Close();
		if( !KGameSys::m_bDebugClient)
		{
			if( KGameSys::m_byTestClient & KGameSys::KOR_TEST)
				KWindowCollector::GameExit();
			else
				KWindowCollector::Load( "selserver");
		}
		else
			KWindowCollector::Load( "selserver");
	}

	void OnSetType( BYTE byType)
	{
#ifndef _DEBUG
		// 한글Client만 나온다.
		if( !KGameSys::ChkCountryCode( KGameSys::ENG) && !KGameSys::ChkCountryCode( KGameSys::CHI))
		{		
			if( KGameSys::IsAdultVersion())
			{
				KWindowCollector::CloseReservation( "limit15");
				if( NULL == KWindowCollector::Find( "limit18"))
					KWindowCollector::Load( "limit18");
			}
			else
			{
				KWindowCollector::CloseReservation( "limit18");
				if( NULL == KWindowCollector::Find( "limit15"))
					KWindowCollector::Load( "limit15");
			}
		}
#endif
	}
END


#define EDITABLE_PROPERTY_COUNT 5
#define EDITABLE_SHAPE_COUNT 2
// #define JOB_COUNT 3

struct BASEPROPERTY
{
	BYTE property[EDITABLE_PROPERTY_COUNT];	// Str, Hth, Int, Wis, Dex
	short snHP;
	short snMP;
} g_baseproperty[CLASS_NUM] = { 
	{ 18, 16, 8, 8, 10, 20, 12},
	{ 8, 10, 18, 16, 8, 12, 20},
	{ 14, 10, 8, 10, 18, 18, 14} };


BEGIN( View_Chargen)

	// 변수
	enum 
	{
		SHAPE_BASE = 1,

		MAX_SHAPE = 3,
		MAX_FACE = 6,
		MAX_HAIR = 6
	};

	char m_nameFilter[4096*2];
	bool m_bNameFilterRead;

	stCharShape m_stCharShape;

    BYTE m_vEdited[ EDITABLE_PROPERTY_COUNT];

	int m_nPoint;
	int m_nJob;
	int m_vShape[ EDITABLE_SHAPE_COUNT];

	float m_fEndTime;
	float m_fStartTime;
	BOOL m_bFadeIn;
	BOOL m_bChkFade;



	void OnCreate()
	{
		m_bNameFilterRead = false;
	}


	void OnInit()
	{
		WRITELOG( "View_Chargen::OnInit ENTER\n");

		InitNameFilter();

		DestroyCreatures();

		SetTexti( "a", 1);
		SetTexti( "b", 1);

		WRITELOG( "View_Chargen::OnInit LEAVE\n");

        // 본섭 일 때
		if( !KGameSys::m_bDebugClient)
		{
            // 본섭 이라면 불러오기 버튼을 숨긴다.
			if( !(KGameSys::m_dwSystem & ( 1 << SYS_TESTSRV)))
			{
				CElement* pElement = FindElement( "charmove");
				if( pElement) pElement->m_bShow = FALSE;
			}	
            // 테섭 이라면 생성 버튼을 숨긴다.
			else
			{
				CElement* pElement = FindElement( "ok");
				if( pElement) pElement->m_bShow = FALSE;
			}
		}

		m_fStartTime = g_fCurrentTime;
		m_fEndTime = 1.0f + m_fStartTime;
		m_bChkFade = TRUE;
		m_bDisabled = TRUE;

		if( CharSelSystem::m_bLogin)
		{			
			KCamera::SetCameraAnimation( 225);
			m_bFadeIn = TRUE;
			CharSelSystem::m_bLogin = FALSE;
		}
		else
		{
			m_bFadeIn = FALSE;
			MovePlay(); // DEF_THIEF_DIOB_081002
		}

	}


	void InitNameFilter()
	{		
		char *ptr;

		if (m_bNameFilterRead)
			return;

#ifdef _DEBUG		
		int size;
		FILE *fp = fopen("Config\\namefilter.txt", "rb");
		fseek(fp, 0, SEEK_END);
		size = ftell(fp);
		fseek(fp, 0, SEEK_SET);
		fread(m_nameFilter, size, 1, fp);
		fclose(fp);
#else
		XFileZip file;
		if (!file.Open("Data\\Config\\namefilter.dat"))
			return;

		file.Read(m_nameFilter, file.GetLength());
		Decode(KAL_CONFIG_DECODE_NUMBER, (BYTE *)m_nameFilter, file.GetLength());
		file.Close();
#endif

		ptr	= m_nameFilter;
		while (1)
		{
			int len = strcspn(ptr, "\r\n\0");
			if (!len)
				break;
			ptr[len] = '\0';
			ptr += (len + 2);
		}

		m_bNameFilterRead = true;
	}

	bool CheckNameFilter(const char *name)
	{
		char *src;
		int len;

		if (!m_bNameFilterRead)
			return false;

		src = (char *)name;
		while (*src >= '0' && *src <= '9')
			src++;

		len = strcspn(src, "0123456789");

		for (char *ptr = m_nameFilter; *ptr; )
		{
			if (!strnicmp(src, ptr, len))
				return true;

			ptr = ptr + strlen(ptr) + 2;
		}

		return false;
	}

	void OnCharSel( int id)
	{
		WRITELOG( "View_Chargen::OnCharSel ENTER\n");

		CList* pList = ( CList*) FindElement( "job");
		if( pList) {
			pList->SetCurSel( id);
			SelectJob( id);
		}

		WRITELOG( "View_Chargen::OnCharSel LEAVE\n");
	}

	void SelectJob( int job )
	{
		WRITELOG( "View_Chargen::SelectJob ENTER\n");

		CList* pList = ( CList*) FindElement( "job");
		if( pList)
		{
			if( job != -1)
			{
				m_stCharShape.byJob = pList->GetCurSel();
				m_nJob = job;
				ResetBase();
				KCamera::SetCameraAnimation(0);
				KCamera::SetCameraState( KCamera::CAMERA_CHARSEL_VIEW_ONE, m_nJob);
			}
			else
			{
				KCamera::SetCameraState( KCamera::CAMERA_CHARSEL_VIEW_ALL, CLASS_NUM/2);
			}
		}


		WRITELOG( "View_Chargen::SelectJob LEAVE\n");
	}

	void OnMessage( int nType, CControl *pFrom)
	{
        if( nType == CControl::CM_LIST_SELCHANGE)
        {
            CList* pList = ( CList*) FindElement( "job");
            if( pList)
            {
                SelectJob( pList->GetCurSel());
            }
        }

	}


	void OnLink( LPCSTR szName, lisp::var param)
	{
		if (stricmp(szName, "ok") == 0)
		{
			if( m_nJob == -1)
			{
				KWindowCollector::MBox( 6, MB_OK);
				return;
			}
			if( m_nPoint != 0)
			{
				KWindowCollector::MBox( 20, MB_OK);
				return;
			}



			std::string name;
			GetText( "playername", &name);

			if (CheckNameFilter(name.c_str()))
			{
				KWindowCollector::MBox( 1186, MB_OK);
				return;
			}

			if( name.size() > LEN_NAME){
				KWindowCollector::MBox( 7, MB_OK);
				return;
			}
			if( g_cFilter.bad( name.c_str())) {
				KWindowCollector::MBox( 332, MB_OK);
				return;
			}

            KSocket::WritePacketAutoCrc(C2S_NEWPLAYER, "sbbbbbbbb", name.c_str(), (BYTE)m_nJob, m_vEdited[ 0], m_vEdited[ 1], m_vEdited[ 2], m_vEdited[ 3], m_vEdited[ 4], m_vShape[ 0], m_vShape[ 1] );

		}
		else if( stricmp( szName, "cancel") == 0)
		{	
			OnCancel();
		}
		else if( stricmp( szName, "charmove") == 0)
		{	
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "char_move");
			if( !pView)
				KWindowCollector::Load( "char_move");
		}
		else if(szName[ 0] == '+' || szName[ 0] == '-' )
		{
			if( m_nJob == -1)
				return;

			BOOL bPlus = ( szName[ 0] == '+');
			if( isdigit( szName[ 1]))
			{
				int nPorperty = szName[ 1] - '0';
				ASSERT( 0 <= nPorperty && nPorperty < EDITABLE_PROPERTY_COUNT);

				if( nPorperty != -1)
				{
					if( bPlus)
					{
						BYTE cur = GetProperty( nPorperty);
						//BOOL bOver = BOOL( cur >= 20);
						BOOL bOver = false;
						if( bOver && m_nPoint < 2)
						{
							if( m_nPoint == 1)
								KWindowCollector::MBox( 5, MB_OK);
							return;
						}
						else if( m_nPoint < 1)
							return;

						m_vEdited[ nPorperty]++;
						m_nPoint-= bOver?2:1;
					}
					else
					{
						BYTE cur = GetProperty( nPorperty);
						if( g_baseproperty[ m_nJob].property[ nPorperty] < cur)
						{
							//BOOL bOvered = BOOL( cur > 20);
							BOOL bOvered = false;
							m_vEdited[ nPorperty]--;
							m_nPoint+= bOvered?2:1;
						}
						else return;
					}

					BYTE cur = GetProperty( nPorperty);
					SetTexti( &szName[ 1], cur);
					SetTexti( "point", m_nPoint);
				}
			}
			else if( isalpha( szName[ 1]))
			{
				int nShape = szName[ 1] - 'a';
				ASSERT( 0 <= nShape && nShape < EDITABLE_SHAPE_COUNT);

				int nMax = MAX_HAIR;
				if( nShape == 0)
					nMax = MAX_FACE;

				if( bPlus)
				{
					if( m_vShape[ nShape] < nMax)
						m_vShape[ nShape]++;
					else
						m_vShape[ nShape] = 1;
				}
				else
				{ 
					if( m_vShape[ nShape] > 1)
						m_vShape[ nShape]--;
					else
						m_vShape[ nShape] = nMax;
				}

				char ident[2] = "0";
				ident[ 0] = 'a' + nShape;
				SetTexti( ident, m_vShape[ nShape]);

				CGameTarget* pTarget = CGame_Character::FindCharacter( m_nJob);
				if( pTarget->m_byKind == CK_PLAYER)
				{
					CGameUser* pUser = (CGameUser*) pTarget;
					if( pUser)
					{
						pUser->m_ClothesItem[ 4] = m_vShape[ 0]; // face
						pUser->m_ClothesItem[ 5] = m_vShape[ 1]; // helmet
						pUser->OnChangedPart();
					}
				}

				KCamera::SetCameraState( KCamera::CAMERA_CHARSEL_VIEW_FACE, m_nJob);
			}
		}
	}

	void OnCancel()
	{
		WRITELOG( "View_Chargen::OnCancel\n");

		KWindowCollector::CloseAll();		
		KWindowCollector::Load( "login");
	}

	BYTE GetProperty( int nProperty)
	{
		ASSERT( 0 <= nProperty && nProperty < EDITABLE_PROPERTY_COUNT);
		ASSERT( m_nJob != -1);

		return g_baseproperty[ m_nJob].property[ nProperty] + m_vEdited[ nProperty];
	}

	void ResetBase()
	{
		m_nPoint = 5;
		char ident[2] = "0";

		for( int i = 0 ; i < EDITABLE_PROPERTY_COUNT; ++i)
		{
			m_vEdited[ i] = 0;
			ident[ 0] = '0' + i;
			SetTexti( ident, GetProperty( i));
		}

		for( int i = 0 ; i < EDITABLE_SHAPE_COUNT; ++i)
		{
			ident[ 0] = 'a' + i;
			SetTexti( ident, m_vShape[ i]);
		}

		SetTexti( "point", m_nPoint);
		SetTexti( "a", 1);
		SetTexti( "b", 1);

		for( int i = 0; i < EDITABLE_SHAPE_COUNT; ++i)
			m_vShape[ i] = SHAPE_BASE ;

		for( int i = 0 ; i < CLASS_NUM; ++i)
		{
			CGameTarget* pTarget = CGame_Character::FindCharacter( i );
			if( pTarget->m_byKind == CK_PLAYER)
			{
				CGameUser* pUser = (CGameUser*) pTarget;
				if( pUser)
				{
					pUser->m_ClothesItem[ 4] = 1; // face
					pUser->m_ClothesItem[ 5] = 1; // helmet
					pUser->OnChangedPart();
				}
			}
		}
	}

	void OnPaint()
	{
		if( m_bChkFade)
		{
			BYTE bAlpha;
			float fValue;

			if ( m_fEndTime > g_fCurrentTime )
				fValue = (m_fEndTime - g_fCurrentTime) / (m_fEndTime - m_fStartTime);
			else
				fValue = 0;

			if( m_bFadeIn)
			{
				// fade in
				bAlpha = (BYTE)((1.0 - fValue) * 255);
				if( fValue == 0)
				{
					m_fStartTime = g_fCurrentTime;
					m_fEndTime = 1.5f + m_fStartTime;
					m_bFadeIn = FALSE;
					MovePlay();
					KCamera::SetCameraAnimation(0);
				}
			}
			else
			{
				// fade out
				bAlpha = (BYTE) (fValue * 255);

				if( fValue == 0)
				{
					m_bChkFade = FALSE;
					m_bDisabled = FALSE;

					// 중국 유료화 관련
					if( KGameSys::ChkCountryCode( KGameSys::CHI) && KGameSys::m_dwSystem & ( 1 << SYS_BILLING))
					{
						if( !KWindowCollector::Find( "billinginfo"))
							KWindowCollector::Load( "billinginfo");
					}
				}
			}

			FillRectWithD3D( 
								0, 
								0, 
								( float) KWindowCollector::GetViewWidth(), 
								( float) KWindowCollector::GetViewHeight(),
								D3DCOLOR_RGBA( 0, 0, 0, bAlpha));
		}

		if( !m_bChkFade)
			PaintWithDC();

	}




	void MovePlay()
	{
		KGameSys::LoginEffect( FALSE);
		KCamera::SetCameraState( KCamera::CAMERA_CHARSEL_VIEW_ALL, CLASS_NUM/2); // 무사, 주술사, 궁수

		m_nJob = -1;
		for( int i = 0; i < EDITABLE_SHAPE_COUNT; ++i)
			m_vShape[ i] = SHAPE_BASE;

		// 여기서 직업별로 캐릭터를 만들어서 보여주고 카메라를 조정해 줘야 함.
		for( int i = 0 ; i < CLASS_NUM; ++i)
		{
			CHARDESC desc;
			desc.bySpecies = desc.byJob = i;
			desc.nPID = i;
			desc.byKind = CK_PLAYER;

			D3DXVECTOR3 vCenter(ToClient( 150, 0), 3010, ToClient( 153, 0));
			D3DXVECTOR3 vPos;
			switch (i)
			{
				case 0:
					vPos = D3DXVECTOR3(140.423f, 3010.000f, 214.284f);
					break;
				case 1:
					vPos = D3DXVECTOR3(150.000f, 3010.000f, 214.284f);
					break;
				case 2:
					vPos = D3DXVECTOR3(160.785f, 3010.000f, 214.284f);
					break;
			}			

			if ( i == 0 )
			{
				HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
				XSystem::SetCenter( vPos);				
				XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;
				XSystem::WaitLoading();
				SetCursor(hCursor);
			}
			vPos.y = XEngine::GetFloor( vPos.x, vPos.z);

			CGameTarget * pTarget = CGame_Character::CreateUser( &desc, vPos); // DEF_THIEF_DIOB_081002
			pTarget->m_Rotate = CGame_Character::CalcRotateYaw(vPos, vCenter);
			pTarget->ModelPosition();
		}
	}
END

BEGIN(View_FishBar)

	HyperElement::CProgressBar	*m_pProgressBar;
    
    /**
     * 시간 관리 구조체
     * 
     * \par requirements
     * win98 or later\n
     * win2k or later\n
     * MFC\n
     * \date 2007-10-12
     * \write 
     * \author oen
     * \bug
     */
    struct _Timer
    {  
        enum _PLACE
        {
            PLACE_FISHING_NORMAL    = 0,    // 10분짜리 낚시터
            PLACE_FISHING_HIGH      = 1,    // 25분짜리 낚시터
            PLACE_FLAG_SYSTEM       = 2,    // 시나 3-3 플레그 시스템
        };

        typedef std::map<int, int> FishingWaitTable;
        typedef std::map<int, int>::iterator FishingWaitTable_Iterator;        

        //!  분을 틱으로(1/1000초) 변환
        inline int Tick2Min(int tickCount_) { return (tickCount_ * 60000); }
        //!  초를 틱으로(1/1000초) 변환
        inline int Tick2Sec(int tickCount_) { return (tickCount_ * 1000); }
        //!  낚시터를 입력(낚시터 상수로)
        void setFishingPlace(int num_) { m_ePlace = _PLACE(num_); }
        //!  시간 배수 입력
        void setTimes(int nTimes_) { m_nTimes = nTimes_; }
        //!  대기 시간 출력(반드시 낚시터와 시간배수가 설정되어 있어야 한다)
        int getWaitTime()
        {
            if (m_mapWaitTimeTable.find(m_ePlace) != m_mapWaitTimeTable.end()) 
                return ((m_mapWaitTimeTable.find(m_ePlace)->second) / m_nTimes);
            else 
                // 기본값 설정
                //return ((m_mapWaitTimeTable.find(FISHING_PLACE_NORMAL)->second) / m_nTimes);;
                // 기본값 없게하려면
                return 0;
        }

        int                 m_nTimes;                   // 시간 배수(2배로 줄이거나 늘리거나 이 수를사용)       
        _PLACE              m_ePlace;                   // 장소   
        FishingWaitTable    m_mapWaitTimeTable;         // 시간 테이블
    
        _Timer()
        {
            // 타임 테이블 설정!!!
            m_mapWaitTimeTable.insert(std::make_pair(PLACE_FISHING_NORMAL,  Tick2Min(10)));   // 10분짜리 낚시터
            m_mapWaitTimeTable.insert(std::make_pair(PLACE_FISHING_HIGH,    Tick2Min(25)));   // 25분짜리 낚시터
            m_mapWaitTimeTable.insert(std::make_pair(PLACE_FLAG_SYSTEM,     Tick2Min(10)));   // 플레그 시스템
            
            // 시간 배수 기본값 1
            m_nTimes = 1;
        }
    }_timer;
 
    char    buf[10];                                    // 퍼센티지(%) 표시 변수
    int     m_fWaitTime;                                // 한타임 낚시 시간
    int     m_nStartTime;                               // 시작 시간

	void OnInit()
	{
		if( (KMainCharInfo::m_dwGState & CGS_ONPK) || (KMainCharInfo::m_dwGState & CGS_ONPVP))
		{
			KGameSys::AddInfoMessage( KMsg::Get(535), TEXTCOLOR_INFOMSG);
			OnCancel();
		}
		else
		{
            // 낚시시 못 움직이도록 한다.
			KGameSys::MoveLock();

            // 프로그래스바 생성 및 설정
			m_pProgressBar = (HyperElement::CProgressBar *)m_pRoot->FindElement("bar");
			m_pProgressBar->m_bar.SetProgress(0.f);

            // 프로그래스바의 색깔 설정
			m_pProgressBar->m_bar.m_nBrush = CProgress::ENCHANTIMG;	
			
			UpdateData();
		}
	}

	void OnDelete()
	{
        // 움직임을 푼다.
		KGameSys::ReleaseMoveLock();

        // 끝냈다고 서버에 알려준다 
        KSocket::WritePacketAutoCrc(C2S_QUESTJOB_END, "");
	}

	void OnCancel()
	{
        // 뭔가 윈도우가 뛰워져 있으면 닫는다
		if( KWindowCollector::CloseTop())
			return;

        // 아무것도 없으면 옵션 윈도우를 뛰운다
		if( NULL == KWindowCollector::Find( "optionmain"))
			KWindowCollector::Load( "optionmain");		
	}

	void OnLink( LPCTSTR szName, lisp::var var) {
        // 어획 중지!!
		if( stricmp( szName, "FishEnd") == 0)
		{			
			Close();
		}
	}

    /**
     *  인터페이스 함수로써 특정 셋팅을 하기 위해 사용
     * \param byType 낚시터 구분 상수
     */
    void OnSetType( BYTE byType)
    {
        // 낚시터 선정
        _timer.setFishingPlace(byType);

        // 특수 아이템 사용시 시간을 절반으로 줄인다.
        if( KBStateSystem::Chk_BState( CBS_FISHADD200) || KGameSys::m_byPCBang == 1)
        {
            _timer.setTimes( 2);
		}


#ifdef TEMP_FISHINH_O70910
        // 기본 시간 10분 
        // 코스모 시간 5초 600000 / 120 = 5000
        _timer.setTimes(120);
#endif

        // 시작 시간을 설정
        m_nStartTime = GetTickCount();

        // 대기 시간 설정
        m_fWaitTime = _timer.getWaitTime();

        // 화면 갱신
        InvalidateRect();
    }

    /**
     *  완료시 호출
     */
    virtual void OnCompleted() {}

	void OnPaint()
	{
        // 경과시간
		float fProgress = (float)((GetTickCount() - m_nStartTime));        

        // 대기시간보다 크다면 100%에서 응답이 올때까지  대기상태
		if (fProgress > m_fWaitTime)
        {
		    fProgress = (float)( m_fWaitTime );
            OnCompleted();
        }

        // 상태가 0이하가되면 다시 실행(아마도 이런일은 없을듯, 새로 할때는 새로생성)
		else if (fProgress < 0.0f)
		{
			fProgress = 0.0f;			
            m_nStartTime = GetTickCount();
		}

        // 비율 계산
        float fRatio = fProgress / m_fWaitTime;               

        // 프로그래스바 갱신
		if (m_pProgressBar)
			m_pProgressBar->m_bar.SetProgress(fRatio);

        // 퍼센티지 입력
        _snprintf(buf, 10, "%d%%",  (int)(fRatio * 100.0f));
        SetText( "Per", buf);
        
        // 화면갱신
		PaintWithDC();
		InvalidateRect();
	}
END



//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
BEGIN( View_CannonReadyBar)

	HyperElement::CProgressBar	*m_pProgressBar;
	int m_nTime;
	float m_fWaitTime;

	void OnInit()
	{
		m_pProgressBar = (HyperElement::CProgressBar *)m_pRoot->FindElement("bar");
		m_pProgressBar->m_bar.SetProgress(0.f);
		m_pProgressBar->m_bar.m_nBrush = CProgress::ENCHANTIMG;	// 임시
		m_nTime = GetTickCount();
		
		UpdateData();
	}

	void OnDelete()
	{

	}

	void OnCancel()
	{
		if( KWindowCollector::CloseTop())
		{			
			return;
		}
	}

	void UpdateData()
	{
		m_nTime = GetTickCount();
		InvalidateRect();

		m_fWaitTime = 8.0f;

		CGameTarget* pCannon = NULL;
		pCannon = CGame_Character::FindCharacter(CGame_Character::m_nCannonID);

		if(pCannon)
		{
			if( KGameSys::GetCannonID( ((CGameMonster*)pCannon)->m_nCodeNo ) )
			{
				if( ((CGameMonster*)pCannon)->m_nCodeNo == 319 )
				{
					m_fWaitTime = 6.0f;
				}
				else if( ((CGameMonster*)pCannon)->m_nCodeNo == 320 )
				{
					m_fWaitTime = 6.0f;
				}
				else if( ((CGameMonster*)pCannon)->m_nCodeNo == 321 )
				{
					m_fWaitTime = 4.0f;
				}
			}
		}
	}

	void OnPaint()
	{
		if(KGameSys::m_bCannonReady == TRUE && KGameSys::m_bCannonContinue != 2)
		{
			float fProgress =( (float)(GetTickCount() - m_nTime ) / 1000.0f );

			if( m_pProgressBar)
				m_pProgressBar->m_bar.SetProgress( fProgress / m_fWaitTime );		

			char buf[128]={0,};
			_snprintf( buf, 128, "%3d%%", (int)( fProgress * ( 100.0f / m_fWaitTime )));
			SetText( "Per", buf);

			PaintWithDC();

			InvalidateRect();

			if((int)( fProgress * ( 100.0f/m_fWaitTime)) > 100.0f)
			{
				OnCancel();

				if(CGame_Character::m_Master)
				{
					//int nx = ToServer(CGame_Character::m_Master->m_vMove.x, XSystem::m_originPatchX);
					//int nz = ToServer(CGame_Character::m_Master->m_vMove.z, XSystem::m_originPatchY);
					int nx = ToServer(CGame_Character::m_Master->m_vMove.x, XSystem::m_originPatchX);
					int nz = ToServer(CGame_Character::m_Master->m_vMove.z, XSystem::m_originPatchY);

                    KSocket::WritePacketAutoCrc(C2S_SIEGEGUNCONTROL, "bdd", 4, nx, nz);

					if(KGameSys::m_bCannonContinue != 0)
					{
						if(KGameSys::m_bCannonContinue == 2)
						{
						}
						else
						{
                            KGameSys::m_bCannonContinue = 2;
							KGameSys::m_bCannonReady = 0;
						}
					}
					else
						KGameSys::m_bCannonReady = FALSE; //발사 패킷을 보내고 나면 이 변수는 0이 된다.
				}
			}
		}
		else
		{
			KGameSys::m_bCannonReady = FALSE;
			OnCancel();
		}
	}
END
//#endif



BEGIN( View_Bazaa)
enum { 
	BORDER = 1,
	SLOTX = 6,
	SLOTY = 12,
	PAGE = 5,
	SIZE = (SLOTX*SLOTY),
	SELLUPDATA = 0,
	SELL = 1,
	BUY = 2,
	LISTSIZE = 16,
};
char m_szTitle[MAX_PATH];
BYTE m_byWindowType;
int  m_nID;
int  m_nVersion;

CControlEx::CScrollFrame m_ctrlBuyFrame;
CControlEx::CScrollFrame m_ctrlSellFrame;
CControlEx::CSlot m_vMySlot[ SIZE];
CControlEx::CSlot m_vSellSlot[ SIZE];

BOOL IsScript() { return TRUE;}

void OnInit()
{
	if( !(KMainCharInfo::m_dwGState & CGS_ONSTALL))
		KGameSys::MoveLock();

	CPosition* pctrlMessage = (CPosition*) FindElement( "posMessage");
	CPosition* pctrlStart = (CPosition*) FindElement( "posStart");

	ASSERT( pctrlMessage && pctrlStart);
	if( !pctrlMessage || !pctrlStart)
		return;

	const int interval = LAYOUT_ICON_SIZE + BORDER;

	RECT rcFrame = { 0, 0, 0, 0};

	// pctrlMessage
	rcFrame.left	= m_ptWindow.x + pctrlMessage->m_ptPosition.x;
	rcFrame.top		= m_ptWindow.y + pctrlMessage->m_ptPosition.y;
	rcFrame.right	= rcFrame.left + interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
		rcFrame.bottom	= rcFrame.top  + interval * PAGE  + BORDER;

	m_ctrlBuyFrame.m_nCellHeight	= interval;
	m_ctrlBuyFrame.m_nPage			= interval * PAGE;
	m_ctrlBuyFrame.m_nFull			= interval * SLOTY;

	m_ctrlBuyFrame.Create( this, &rcFrame);

	// pctrlStart
	OffsetRect( 
		&rcFrame, 
		pctrlStart->m_ptPosition.x - pctrlMessage->m_ptPosition.x,
		pctrlStart->m_ptPosition.y - pctrlMessage->m_ptPosition.y);

	m_ctrlSellFrame.m_nCellHeight	= interval;
	m_ctrlSellFrame.m_nPage			= interval * PAGE;
	m_ctrlSellFrame.m_nFull			= interval * SLOTY;

	m_ctrlSellFrame.Create( this, &rcFrame);

	for( int i = 0 ; i < SIZE; ++i)
	{
		m_vSellSlot[ i].Create( &m_ctrlBuyFrame, 
			m_ptWindow.x + pctrlMessage->m_ptPosition.x + interval * ( i % SLOTX) + BORDER,
			m_ptWindow.y + pctrlMessage->m_ptPosition.y + interval * ( i / SLOTX) + BORDER,
			CSlot::BAZAA_MYSLOT, i);

		m_vMySlot[ i].Create( &m_ctrlSellFrame, 
			m_ptWindow.x + pctrlStart->m_ptPosition.x + interval * ( i % SLOTX) + BORDER,
			m_ptWindow.y + pctrlStart->m_ptPosition.y + interval * ( i / SLOTX) + BORDER,
			CSlot::BAZAA_SELL, i);
	}		
	sprintf( m_szTitle, "");	

	if( !( KMainCharInfo::m_dwGState & CGS_ONSTALL))
		m_byWindowType = SELL;
	else
		m_byWindowType = SELLUPDATA;

	UpdateData();
}

char* ProcessPacket( char* p)
{
	BYTE byCount, byType;
	int nWrite=0;
	DWORD dwPrice=0;

	p = ReadPacket( p, "bd", &byType, &m_nID);
	if( m_nID == CGame_Character::m_Master->m_CharaterID)
		m_byWindowType = SELLUPDATA;
	else 
		m_byWindowType = BUY;

	if( byType == 1)	// 메세지
		return p;

	p = ReadPacket( p, "db", &m_nVersion, &byCount);//m_nVersion

	// 판매 아이템이 없으면 자동 종료
	if( m_nID == CGame_Character::m_Master->m_CharaterID && byCount == 0)
	{			
		OnBazaaEnd();
	}

	KMainCharInfo::m_vItemInfoTmp.clear();
	ResetSlots( TRUE);		
	for( BYTE b = 0; b < byCount; ++b){
		CItemInfo info;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
		p = ReadPacket( p, "dwbddbbbbbbbbbbb",
			&info.nIID,
			&info.wIndex,
			&info.byPrefix,
			&info.wInfo,
			&info.nNum,
			&info.byMaxEnd,
			&info.byCurEnd,
			&info.bySetGem,
			&info.byXAttack,
			&info.byXMagic,
			&info.byXDefense,
			&info.byXHit,
			&info.byXDodge,
			&info.byProtectNum,
			&info.byWeaponLevel,
			&info.byCorrectionAddNum);
#else
		p = ReadPacket( p, "dwbbdbbbbbbbbbbb",
			&info.nIID,
			&info.wIndex,
			&info.byPrefix,
			&info.byInfo,
			&info.nNum,
			&info.byMaxEnd,
			&info.byCurEnd,
			&info.bySetGem,
			&info.byXAttack,
			&info.byXMagic,
			&info.byXDefense,
			&info.byXHit,
			&info.byXDodge,
			&info.byProtectNum,
			&info.byWeaponLevel,
			&info.byCorrectionAddNum);
#endif 

		p = ReadPacket( p, "d", &dwPrice);

		KMacro::CItem* pItem = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
		ASSERT( pItem);
		if( !pItem)
			return p;

		ASSERT( nWrite < LISTSIZE);
		if( nWrite >= LISTSIZE)
			return p;


		m_vSellSlot[ nWrite ].SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
		m_vSellSlot[ nWrite ].SetInfo( info);
		m_vSellSlot[ nWrite ].SetSelectCount( 0);
		m_vSellSlot[ nWrite ].SetSelectPrice( dwPrice);

		if( pItem->m_nBigClass == IC_TRANSFORM)
			m_vSellSlot[ nWrite ].m_nSelMax = 1;
		else
			m_vSellSlot[ nWrite ].m_nSelMax = info.nNum;

		KMainCharInfo::m_vItemInfoTmp.push_back( info);
		nWrite++;	
	}		
	UpdateData();		

	return p;
}

void OnPaint()
{
	PaintWithDC();

	for( int i=0; i<SLOTX*SLOTY; i++)	
	{
		if( m_vMySlot[i].m_pMacro)
			m_vMySlot[i].OnPaint();
		if( m_vSellSlot[i].m_pMacro)
			m_vSellSlot[i].OnPaint();
	}

	// 만약 A가 켜져 있다면 최상위로 포커스를 준다.
	KHyperView* pView = (KHyperView*) KWindowCollector::Find("mbyesno_trade");
	if (pView)
		pView->BringControlToTop();

}

void UpdateData()
{
	ResetSlots( FALSE);
	int nDest = 0;

	// 판매할 목록 슬롯에 아이템 등록
	for( unsigned int i = 0; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
	{
		CSlot& r = m_vMySlot[ nDest];
		CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
		KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
		if( pItem &&
			pItem->m_nBigClass != IC_MONEY &&
			pItem->m_nBigClass != IC_QUEST &&
			pItem->m_nSmallClass != ISC_STANDARD &&
			!info.IsWearItem() &&
			!(info.wInfo & ITEM_OWN)) {


				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
				nDest++;
			}
#else
		if( pItem &&
			pItem->m_nBigClass != IC_MONEY &&
			pItem->m_nBigClass != IC_QUEST &&
			pItem->m_nSmallClass != ISC_STANDARD &&
			!info.IsWearItem() &&
			!(info.byInfo & ITEM_OWN)) {
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
				r.SetInfo( info);
				r.m_nSelMax = info.nNum;
				nDest++;
			}
#endif 

	}

	SetText( "money", KCommaSeting::Set( KMainCharInfo::m_nMoney));

	CElement* pElement = NULL;
	if( m_byWindowType == SELLUPDATA)
	{
		HyperElement::CButton* pButton = NULL;
		pButton = ( HyperElement::CButton*) FindElement( "onStart");
		pButton->SetText( KMsg::Get( 369));
	}			
	else if( m_byWindowType == BUY)
	{
		pElement = FindElement( "onStart");
		if( pElement) pElement->m_bShow = FALSE;
		pElement = FindElement( "onMessage");
		if( pElement) pElement->m_bShow = FALSE;
		pElement = FindElement( "onItemMoveToleft");
		if( pElement) pElement->m_bShow = FALSE;

		HyperElement::CButton* pButton = NULL;
		pButton = ( HyperElement::CButton*) FindElement( "onItemMoveToRight");
		pButton->SetText( KMsg::Get( 359));
	}
	else {			
		pElement = FindElement( "onEnd");
		if( pElement) pElement->m_bShow = FALSE;	
	}
	ChangeSelCount();		
}

void ChangeSelCount() 
{
	int nSellMoney = 0;
	int nBuyMoney = 0;

	// 판매할려고 설정한 아이템을 선택해서 가격(자기가 설정한)을 확인함.
	for( int i = 0; i < SIZE; ++i) {			
		KMacro::CItem* pSellItem = ( KMacro::CItem*) m_vSellSlot[ i].m_pMacro;
		if( pSellItem && ( m_vSellSlot[ i].GetSelectCount() >= 1)) {
			if( m_byWindowType == SELL || m_byWindowType == SELLUPDATA)
				nSellMoney = m_vSellSlot[ i].GetSelectPrice();
			else
				nSellMoney += m_vSellSlot[ i].GetSelectPrice() * m_vSellSlot[ i].GetSelectCount();				
		}
	}

	SetText( "valueSell", KCommaSeting::Set( nSellMoney));

	InvalidateRect();
}

void OnMessage( int nMessageID, CControl* pCtrl)
{        
	// 현재 선택창이라면 선택창을 닫는다.
	KWindowCollector::CloseReservation("mbyesno_trade");

	if( CM_SLOT_CLICK == nMessageID && pCtrl) 
	{
		View_SelCountSimple::Show( NULL, NULL);			// 개수/가격 설정 창 지우고

		CSlot* pSlot = ( CSlot*) pCtrl;
		KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;
		if( NULL == pItem) 
		{
			ResetSection();
			return;
		}
		if( m_byWindowType == BUY)
		{
			BOOL bControl = 0xFFF0 & GetAsyncKeyState( VK_CONTROL);			
			if( !bControl)
				ResetSection();
		}
		else
			ResetSection();										// 모든 Slot->SelectCount 초기화

		BOOL bFlag = FALSE;
		for ( int i=0; i< SIZE; ++i )
		{
			CSlot* pSlotTemp = &m_vMySlot[ i ];
			if( pSlotTemp == pSlot)
				bFlag = TRUE;
		}

		if( pItem)
		{
			if( m_byWindowType == SELL || m_byWindowType == SELLUPDATA)
			{
				if( pItem->IsPlural() && bFlag && pSlot->m_nSelMax > 1)
				{
					View_SelCountSimple::Show( this, pSlot, View_SelCountSimple::ITEM_PRICE);	// 아이템 개수가 여러개 이면 개수설정( 내 인벤에서 판매목록으로 옮길때만.)
				}
				else if( bFlag)
				{
					View_SelCountSimple::Show( this, pSlot, View_SelCountSimple::ITEM_END);
					if( pSlot->GetSelectCount() == 0)
					{
						pSlot->SetSelectCount( 1);
						ChangeSelCount();
					}
					else
						pSlot->SetSelectCount( 0);
				}
				else if( !bFlag)
				{
					if( pSlot->GetSelectCount() == 0)
					{
						pSlot->SetSelectCount( 1);
						ChangeSelCount();
					}
					else
						pSlot->SetSelectCount( 0);
				}
			}
			else if( m_byWindowType == BUY)
			{
				if( pItem->IsPlural() && !bFlag)
				{
					View_SelCountSimple::Show( this, pSlot, View_SelCountSimple::ITEM_MOVE);	// 아이템 개수가 여러개 이면 개수설정( 내 인벤에서 판매목록으로 옮길때만.)
				}
				else if( !bFlag)
				{
					if( pSlot->GetSelectCount() == 0)
					{
						pSlot->SetSelectCount( 1);
						ChangeSelCount();
					}
					else
						pSlot->SetSelectCount( 0);
				}
			}
		}
	}

	if( CM_SLOT_SELCOUNT == nMessageID) 
	{
		ChangeSelCount();	
	}
}

void OnLButtonDown(POINT pt, WPARAM wParam)
{
	KHyperView::OnLButtonDown( pt, wParam);
	View_SelCountSimple::Show( NULL, NULL);
}

void OnDelete()
{
	View_SelCountSimple::Show( NULL, NULL);

	if( ( m_byWindowType != SELLUPDATA) && !IsMovable())
		KGameSys::ReleaseMoveLock();
	else if( ( m_byWindowType == SELLUPDATA) && IsMovable())		
		KGameSys::MoveLock();		

	if( ( m_byWindowType == SELLUPDATA) && !IsMovable())
	{
		// 판매 중간에 판매할려는 아이템이 하나도 없는 상태에서 창을 닫으면.
		BOOL bFlag = TRUE;
		for( int i = 0 ; i < SIZE; ++i) {
			CSlot& r = m_vSellSlot[ i];
			if( r.m_pMacro) {
				ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));
				bFlag = FALSE;
				break;
			}
		}
		if( bFlag)
		{ 
            KSocket::WritePacketAutoCrc(C2S_SWITCHSTALL, "b", 0);
			KGameSys::ReleaseMoveLock();
		}
	}

	KHyperView* pView = (KHyperView*) KWindowCollector::Find( "bazaatitle");
	if( pView)
		pView->OnCancel();
}

void OnCancel()
{
	if( m_byWindowType == SELL)
		OnBazaaEnd();
	else		
		Close();
}

void OnLink( LPCSTR szName, lisp::var varParameter)
{
	// 현재 선택창이라면 선택창을 닫는다.
	KWindowCollector::CloseReservation("mbyesno_trade");

	if( stricmp( szName, "onItemMoveToRight") == 0)			
		OnSellCancel_ANS();								// 내 인벤에서 판매 목록으로
	else if( stricmp( szName, "onItemMoveToleft") == 0)			
	{
		OnSell();										// 판매 목록에서 내 인벤으로
	}
	else if( stricmp( szName, "onMessage") == 0)			
		OnSetTitle();									// 메세지 설정
	else if( stricmp( szName, "onStart") == 0)		
	{
		if( m_byWindowType == SELL)
			OnBazaaStart();								// 개인상점 시작
		else if( m_byWindowType == SELLUPDATA)
			OnBazaaEnd();
	}								// 개인상점 종료
	else if( stricmp( szName, "cancel") == 0)
	{			
		if( m_byWindowType == SELL)
			OnBazaaEnd();
		else if( m_byWindowType == BUY)
			Close();
		else
			Close();
	}
	else
		KHyperView::OnLink( szName, varParameter);
}

void OnSetTitle() 
{	
	if( !KWindowCollector::Find( "bazaatitle"))							
		KWindowCollector::Load( "bazaatitle");	
}

void OnBazaaStart()
{
	if( m_byWindowType == SELL && strlen( m_szTitle) > 0)	
	{
		BOOL bFlag = TRUE;
		for( int i = 0; i < SIZE; ++i) {
			CSlot& r = m_vSellSlot[ i];
			if( r.m_pMacro) {
				ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));
				// 시작하기 전에 죽었는가 확인하자
				if( CGame_Character::m_Master->m_iDie)
				{
					Close();
					return;
				}

				// m_dwGState로 판단
				if( !KGameSys::ChkOnActionGState( CGame_Character::m_Master, CGS_ONSTALL))
				{
					KGameSys::AddInfoMessage( KMsg::Get( 317));
					OnBazaaEnd();
					return;
				}

				// 그외 상태로 판단(파티중, 거래, )
				if( KPartySystem::IsParty() || KWindowCollector::Find( "trade") ) {
					KGameSys::AddInfoMessage( KMsg::Get( 317));
					OnBazaaEnd();
					return;
				}

                KSocket::WritePacketAutoCrc(C2S_SWITCHSTALL, "b", m_byWindowType);
				m_byWindowType = SELLUPDATA;
				bFlag = FALSE;
				Close();
				break;
			}
		}

		if( bFlag) {
			KWindowCollector::MBox( 312, MB_OK);		// 팔려고 하는 아이템이 없다
		}
	}
	else if( strlen( m_szTitle) <= 0) {
		KWindowCollector::MBox( 311, MB_OK);			// 상정명을 입력하지 않았다.
	}
}

void OnBazaaEnd()
{
	if( m_byWindowType == SELLUPDATA) {
        KSocket::WritePacketAutoCrc(C2S_SWITCHSTALL, "b", m_byWindowType);
		m_byWindowType = SELL;
		Close();
	}
	else if( m_byWindowType == SELL) {
        KSocket::WritePacketAutoCrc(C2S_SWITCHSTALL, "b", 0);
		Close();
	}
}

/**
*  판매 해도 되는 지 체크한다.
*/
bool ChkSell()
{
	int nCount = 0, i, j;

	// 총 사이즈 만큼 루핑 하면서 슬롯에 넣는다.
	for( i = 0 ; i < SIZE; ++i) 
	{
		CSlot& r = m_vMySlot[ i];

		if( r.GetSelectCount() > 0 && r.m_pMacro) 
		{
			nCount++;

			// 개인상점 등록된 아이템인지 확인 
			for( j = 0; j < SIZE; ++j) 
			{
				CSlot& rPut = m_vSellSlot[ j];

				if( rPut.m_nItemID == r.m_nItemID)
				{		
					KWindowCollector::MBox( 316, MB_OK);
					ResetSection();
					nCount = 0;

					return false;
				}
			}
			break;
		}
	}

	// 가격이 있는지 본다.
	for( i = 0 ; i < SIZE; ++i) 
	{
		CSlot& r = m_vMySlot[ i];

		if( r.GetSelectCount() > 0 && r.GetSelectPrice()<=0)
		{
			KWindowCollector::MBox( 670, MB_OK);
			ResetSection();
			nCount = 0;
			return false;
		}
	}

	// 갯수가 1개도 없을 경우 출력한다.
	if( nCount < 1) 
	{
		KWindowCollector::MBox( 330, MB_OK);
		return false;
	}
	else if( nCount > 16)   // 16개 이상일 경우 역시 출력?
	{			
		KWindowCollector::MBox( 331, MB_OK);
		return false;
	}

	return true;
}

/**
*  판매등록 클릭시 호출 된다.
*/
void OnSell()
{
	if (!ChkSell())
		return;

	Register_Sell();
}

/**
*  실질적으로 판매 등록한다.
*/
void Register_Sell()
{
	// 중간에 개발자도 모를 변형이 존재할 수 있으므로 다시 체크 안전성 강화
	if (!ChkSell())
		return;

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;

	// 해당 상태에 따라 패킷으로 서버에 알려준다.
	for(int i = 0 ; i < SIZE; ++i) 
	{
		CSlot& r = m_vMySlot[i];

		if (r.GetSelectCount() > 0) 
		{
			KSocket::WritePacketAutoCrc(C2S_SETSTALLINFO, "bddd", 0, r.m_nItemID, r.GetSelectCount(), r.GetSelectPrice());

			for(int j = 0; j < SIZE; ++j) 
			{	
				CSlot& rPut = m_vSellSlot[ j];
				if (!rPut.GetMacro()) 
				{
					m_vSellSlot[ j].SetMacro( m_vMySlot[ i].GetMacro());
					m_vSellSlot[ j].m_nItemID = m_vMySlot[ i].m_nItemID;
					m_vSellSlot[ j].m_nSelMax = m_vMySlot[ i].GetSelectCount();
					m_vSellSlot[ j].SetSelectPrice( m_vMySlot[ i].GetSelectPrice());						
					break;
				}
			}

			break;
		}
	}

	// 등록되면 목록을 초기화 시킨다.
	ResetSection();
}

void OnSellCancel_ANS()
{
	if( m_byWindowType != BUY)
		OnSellCancel();
	else
	{
		BOOL bFlag=FALSE;
		int nMoney=0;
		std::strstream s;
		for( int i = 0; i < SIZE; ++i)
		{
			CSlot& r = m_vSellSlot[ i];
			if( r.GetSelectCount() > 0)
			{					
				KMacro::CItem* pItem = ( KMacro::CItem*) r.m_pMacro;					
				CItemInfo* pItemInfo = KMainCharInfo::FindTmpItemFromIID( r.m_nItemID);
				if( pItem && pItemInfo){						
					nMoney += r.GetSelectCount() * r.GetSelectPrice();
					if( bFlag)
						s << ", ";

					BOOL bEnchanted = (pItemInfo->byXAttack || pItemInfo->byXDefense || pItemInfo->byXDodge || pItemInfo->byXHit || pItemInfo->byXMagic);
					CPrefix *pPrefix = (CPrefix*) KMacro::FindMacro( KMacro::CMacroBase::MT_PREFIX, pItemInfo->byPrefix);
					// 인챈트 정보
					if (bEnchanted)
					{
						KMacro::CItem *pItemDB = KMacro::FindItem(pItemInfo->wIndex);
						if (pItemDB->m_nBigClass == IC_WEAPON)
						{
							if (pItemDB->m_nSmallClass == ISC_SWORD || pItemDB->m_nSmallClass == ISC_BOW || pItemDB->m_nSmallClass == ISC_SWORD2HAND
								)
							{
								if (pItemInfo->byXAttack)
									s << "+" << (int)pItemInfo->byXAttack << " ";
								if (pItemInfo->byXHit || pItemInfo->byXMagic)
									s << KMsg::Get(302);
							}
							else if (pItemDB->m_nSmallClass == ISC_WAND)
							{
								if (pItemInfo->byXMagic)
									s << "+" << (int)pItemInfo->byXMagic << " ";
								if (pItemInfo->byXAttack || pItemInfo->byXHit)
									s << KMsg::Get(302);
							}
							else
							{
								s << "???? ";
							}
						}
						else if (pItemDB->m_nBigClass == IC_DEFENSE)
						{
							if (pItemInfo->byXDefense)
								s << "+" << (int)pItemInfo->byXDefense << " ";
							if (pItemInfo->byXDodge)
								s << KMsg::Get(302);
						}
						else
						{
							TRACE("invalid enchant item\n");
						}
					}

					// prefix
					if (pPrefix)
					{
						s << KMsg::Get( KMsg::T_PREFIX, pItemInfo->byPrefix) << " ";
					}

					s << pItem->GetItemName();

					if( r.GetSelectCount() > 1)
						s << "(" << (int)r.GetSelectCount() << ")";

					bFlag = TRUE;
				}
			}
		}
		s << std::ends;

		if( bFlag)
			KWindowCollector::MBox( KMsg::Make( 1070, s.str(), nMoney).c_str(), MB_YESNO, KWindowCollector::ACTION_BUYSTALLITEM_ANS);			
	}		
}

void OnSellCancel()
{
	int nCount = 0, nMoney = 0;		
	for( int i = 0 ; i < SIZE; ++i) {
		CSlot& r = m_vSellSlot[ i];
		if( r.GetSelectCount() > 0 && r.m_pMacro) {
			ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));			
			nCount++;
			nMoney += r.GetSelectCount() * r.GetSelectPrice();
		}
	}

	if( m_byWindowType == BUY) {
		if( KMainCharInfo::m_nMoney < nMoney) {
			KWindowCollector::MBox( 157, MB_OK);	// 금액이 부족하다
			return;
		}
	}

	if( nCount < 1) {
		KWindowCollector::MBox( 330, MB_OK);
		return;
	}
	else if( nCount > 16)
		return;		

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;

	if( m_byWindowType == BUY)
	{
		p = WritePacket( p, "ddb", m_nID, m_nVersion, nCount);
	}

	for( int i = 0; i < SIZE; ++i)
	{
		CSlot& r = m_vSellSlot[ i];
		if( r.GetSelectCount() > 0) {				
			ASSERT( r.m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM));

			if( m_byWindowType == SELL || m_byWindowType == SELLUPDATA)	{
				// 파는 사람이 판매 목록에서 제거
                KSocket::WritePacketAutoCrc(C2S_SETSTALLINFO, "bd", 1, r.m_nItemID);
				r.ClearMacro();
				r.SetSelectCount( 0);
				r.SetSelectPrice( 0);
				break;
			}
			else {					
				p = WritePacket( p, "dd", r.m_nItemID, r.GetSelectCount());
			}

			// 모두 다 팔렸으면 slot에서 제거 아니면 개수 조정
			if( r.GetSelectCount() >= r.m_nSelMax) {
				r.ClearMacro();
				r.SetSelectCount( 0);
				r.SetSelectPrice( 0);
			}
			else {
				r.m_nSelMax -= r.GetSelectCount();
				r.SetSelectCount( 0);				
			}
		}
	}
	if( m_byWindowType == BUY)
	{
        KSocket::WritePacketAutoCrc(C2S_BUYITEMATSTALL, "m", &buffer, p - pBegin);
	}
	ResetSection();
}

void ResetSlots( BOOL bFlag)
{
	for( int i = 0 ; i < SIZE; ++i) {				
		m_vMySlot[ i].SetSelectCount( 0);
		m_vMySlot[ i].m_nSelMax = 0;
		m_vMySlot[ i].ClearMacro();
		if( bFlag) {			
			m_vSellSlot[ i].SetSelectCount( 0);
			m_vSellSlot[ i].m_nSelMax = 0;
			m_vSellSlot[ i].ClearMacro();				
		}
	}
}

void ResetSection()
{
	for( int i = 0 ; i < SIZE; ++i) {
		m_vMySlot[ i].SetSelectCount( 0);
		m_vSellSlot[ i].SetSelectCount( 0);
	}
	ChangeSelCount();
}

void ResetMessage()
{
	if( m_byWindowType == SELLUPDATA)
	{
        KSocket::WritePacketAutoCrc(C2S_GETSTALLINFO, "bd", 1, CGame_Character::m_Master->m_CharaterID);
	}
}

void OnSetType( BYTE byType) { InvalidateRect(); }

END



BEGIN(View_MBYESNO_TRADE)

    void OnLink (LPCSTR szName, lisp::var param) 
    {
        if (stricmp( szName, "ok") == 0)
        {
            // 확실히 할지 의사를 물어 본다.
            KHyperView* pView = (KHyperView*) KWindowCollector::Find("bazaa");

            // ok 면 등록 시켜주자
            if (pView)
                ((View_Bazaa*)pView)->Register_Sell();
        }

        Close();
    }

END


BEGIN( View_BazaaTitle)
	void OnInit()
	{
		View_Bazaa* pBazaa = (View_Bazaa*) KWindowCollector::Find( "bazaa");
		if( pBazaa)				
			SetText( "title", pBazaa->m_szTitle);		

		UpdateData();
	}

	void OnLButtonDown(POINT pt, WPARAM wParam)
	{				
		KHyperView::OnLButtonDown( pt, wParam);
	}

	void OnCancel()	{ Close(); }

	void OnOK()
	{
		SendTitle();
		Close();
	}

	void OnLink( LPCTSTR szName, lisp::var var)
	{
		if( stricmp( szName, "ok") == 0)
		{
			SendTitle();
			Close();
		}
		else KHyperView::OnLink( szName, var);
	}	

	void SendTitle()
	{
		View_Bazaa* pBazaa = (View_Bazaa*)( KWindowCollector::Find( "bazaa") );
		if ( pBazaa )
		{
			GetText( "title", pBazaa->m_szTitle, MAX_PATH);
			if( strlen( pBazaa->m_szTitle) > 0)		
			{
                KSocket::WritePacketAutoCrc(C2S_SETSTALLINFO, "bs", 2, pBazaa->m_szTitle);
				pBazaa->ResetMessage();

			}	
		}
	}
END


BEGIN( View_GuildMain)
void OnInit()
{
	if( KMainCharInfo::GetGuildID() == 0)
		Close();

	int nPoint = KGuildSystem::m_GuildInfo.m_nPoint;
	if( nPoint != 0)
		nPoint/=10000;
	SetText( "0", KGuildSystem::m_GuildInfo.m_strGuildName.c_str());
	SetTexti( "1", KGuildSystem::m_GuildInfo.m_byPenaltyLevel);
	SetTexti( "2", nPoint);
	SetTexti( "3", KGuildSystem::m_GuildInfo.m_nExp);
	SetTexti( "4", KGuildSystem::m_GuildInfo.m_nMemberNumber);
	SetTexti( "5", KGuildSystem::m_GuildInfo.m_nMoney);		

	if( !KMainCharInfo::m_bGuildMaster)
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "guildinfo4");
		if( pButton)	pButton->m_bShow = FALSE;	
	}
	else
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "out");
		if( pButton)	pButton->SetText(KMsg::Get( 505));
	}

	InvalidateRect();		
}

void OnCancel() { Close();}

void UpdateData()
{
	int nPoint = KGuildSystem::m_GuildInfo.m_nPoint;
	if( nPoint != 0)
		nPoint/=10000;
	SetText( "0", KGuildSystem::m_GuildInfo.m_strGuildName.c_str());
	SetTexti( "1", KGuildSystem::m_GuildInfo.m_byPenaltyLevel);
	SetTexti( "2", nPoint);
	SetTexti( "3", KGuildSystem::m_GuildInfo.m_nExp);
	SetTexti( "4", KGuildSystem::m_GuildInfo.m_nMemberNumber);
	SetTexti( "5", KGuildSystem::m_GuildInfo.m_nMoney);

	InvalidateRect();
}

void OnLink( LPCSTR szName, lisp::var varParameter)
{
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "guildinfo2") == 0)
	{
		KGuildSystem::LinkPage( pt, 2);
		OnCancel();
	}
	else if( stricmp( szName, "guildinfo3") == 0)
	{
		KGuildSystem::LinkPage( pt, 3);
		OnCancel();
	}
	else if( stricmp( szName, "guildinfo4") == 0)
	{
		KGuildSystem::LinkPage( pt, 4);
		OnCancel();
	}
	else if( stricmp( szName, "guildinfo5") == 0)
	{
		KGuildSystem::LinkPage( pt, 5);
		OnCancel();
	}
	else if( stricmp( szName, "close") == 0)
	{
		OnCancel();
	}
	else if( stricmp( szName, "out") == 0)
	{
		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
		if( !pView )
		{
			pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
			pView->OnSetType( 7);			
		}
		OnCancel();
	}
	else
		KHyperView::OnLink( szName, varParameter);
}

END




BEGIN( View_GuildPeople)
void OnInit() {
	if( !KMainCharInfo::m_bGuildMaster)
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "guildinfo4");
		if( pButton)	pButton->m_bShow = FALSE;	
	}
	else
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "out");
		if( pButton)	pButton->SetText(KMsg::Get( 505));
	}

	HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
	HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");
	HyperElement::CList* pkList02 = (HyperElement::CList*) FindElement( "list02");
	if( pkList00 && pkList01 && pkList02)
	{
		pkList00->m_listbox.m_nMaxElement = 100;
		pkList01->m_listbox.m_nMaxElement = 100;
		pkList02->m_listbox.m_nMaxElement = 100;
	}		
}

void OnCancel() { Close();}

void UpdateData()
{		
	SetList();
	InvalidateRect();
}

void OnMessage( int nType, CControl* pFrom){	
	switch( nType)
	{
	case CM_LIST_CLICK:
	case CM_LIST_SELCHANGE:
		{				
			CListBox* pListBox = ( CListBox*) pFrom;
			HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
			HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");
			HyperElement::CList* pkList02 = (HyperElement::CList*) FindElement( "list02");
			if( pListBox && pkList00 && pkList01 && pkList02)
			{		
				int nCur = pListBox->GetCurSel();
				pkList00->SetCurSel( nCur);
				pkList01->SetCurSel( nCur);
				pkList02->SetCurSel( nCur);										
			}
		} break;
	case CM_SCROLL_MOVE:
		{
			HyperElement::CList* pList = (HyperElement::CList*) FindElement( "list02");
			if( pList)
			{
				int nScrollPos = pList->m_listbox.GetScrollPos();

				pList = (HyperElement::CList*) FindElement( "list00");
				pList->m_listbox.SetScrollPos( nScrollPos);

				pList = (HyperElement::CList*) FindElement( "list01");
				pList->m_listbox.SetScrollPos( nScrollPos);
			}
		}
	}

	InvalidateRect();
}

void OnLink( LPCSTR szName, lisp::var varParameter) {
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "guildinfo1") == 0) {
		KGuildSystem::LinkPage( pt, 1);
		OnCancel();
	} else if( stricmp( szName, "guildinfo3") == 0) {
		KGuildSystem::LinkPage( pt, 3);
		OnCancel();
	} else if( stricmp( szName, "guildinfo4") == 0) {
		KGuildSystem::LinkPage( pt, 4);
		OnCancel();
	} else if( stricmp( szName, "guildinfo5") == 0) {
		KGuildSystem::LinkPage( pt, 5);
		OnCancel();
	} else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} else if( stricmp( szName, "out") == 0) {
		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
		if( !pView )
		{
			pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
			pView->OnSetType( 7);			
		}
		OnCancel();
	} else if( stricmp( szName, "a") == 0) {
		KGuildSystem::Sort_InGuildMember( 0);
		UpdateData();
	} else if( stricmp( szName, "b") == 0) {
		KGuildSystem::Sort_InGuildMember( 1);
		UpdateData();
	} else if( stricmp( szName, "c") == 0) {
		KGuildSystem::Sort_InGuildMember( 2);
		UpdateData();
	} else KHyperView::OnLink( szName, varParameter);
}

void SetList()
{
	HyperElement::CList* pCookList00 = (HyperElement::CList*) FindElement( "list00");
	HyperElement::CList* pCookList01 = (HyperElement::CList*) FindElement( "list01");
	HyperElement::CList* pCookList02 = (HyperElement::CList*) FindElement( "list02");
	if( pCookList00 && pCookList01 && pCookList02) 
	{
		pCookList00->AllClear();
		pCookList01->AllClear();
		pCookList02->AllClear();
		pCookList00->SetCurSel(0);
		pCookList01->SetCurSel(0);
		pCookList02->SetCurSel(0);

		for( KGuildSystem::v_GuildMember::iterator it = KGuildSystem::m_GuildMember.begin(); it != KGuildSystem::m_GuildMember.end(); ++it)
		{
			if( (*it).m_byClass == 1)
				SetText( "0", (*it).m_strName.c_str());
			else if( (*it).m_byClass == 2)
				SetText( "1", (*it).m_strName.c_str());

			if( (*it).m_byLevel != 0)
			{
				pCookList00->AddString( KGuildSystem::m_GuildInfo.m_strClass[(*it).m_byClass-1].c_str(), TEXTCOLOR_GENERAL);				
				pCookList01->AddString( (*it).m_strName.c_str(), TEXTCOLOR_GENERAL );
				char chTemp[10];
				sprintf( chTemp, "%d", (*it).m_byLevel);
				pCookList02->AddString( chTemp, TEXTCOLOR_GENERAL );
			}
			else
			{
				pCookList00->AddString( KGuildSystem::m_GuildInfo.m_strClass[(*it).m_byClass-1].c_str(), RGB( 150,150,150));
				pCookList01->AddString( (*it).m_strName.c_str(), RGB( 150,150,150) );
				pCookList02->AddString( " ", TEXTCOLOR_GENERAL );
			}					
		}				
	}
}
END




BEGIN( View_GuildAlliance)
enum { MAX_LIST = 8,};

void OnInit() {
	char buf[ MAX_PATH];
	CElement* pElement = NULL;
	int i;

	for( i = 0; i < MAX_LIST; ++i) {	
		sprintf( buf, "a%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
		sprintf( buf, "b%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
	}

	if( !KMainCharInfo::m_bGuildMaster)
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "guildinfo4");
		if( pButton)	pButton->m_bShow = FALSE;		
	}
	else
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "out");
		if( pButton)	pButton->SetText(KMsg::Get( 505));
	}

	InvalidateRect();		
}

void OnCancel() { Close();}

void UpdateData()
{
	if( !KGuildSystem::m_GuildInfo.m_bAlliance)
	{
		InvalidateRect();
		return;
	}

	time_t t = KGuildSystem::m_GuildInfo.m_nAllianceDate;
	struct tm *Time = localtime( &t);		
	SetText( "0", KMsg::Make( 549, 1900+Time->tm_year, Time->tm_mon+1, Time->tm_mday, Time->tm_hour, Time->tm_min).c_str());

	int nCount=0;
	char buf[ MAX_PATH];
	CElement* pElement = NULL;

	for( int i = 0; i < MAX_LIST; ++i) {	
		sprintf( buf, "a%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
		sprintf( buf, "b%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
	}

	for( KGuildSystem::v_GuildAlliance::iterator it = KGuildSystem::m_GuildAlliance.begin(); it != KGuildSystem::m_GuildAlliance.end(); ++it)
	{
		sprintf( buf, "a%01d", nCount);
		pElement = FindElement( buf);
		if( pElement)
		{
			pElement->m_bShow = TRUE;
			SetText( buf, (*it).m_strGuildName.c_str());
		}

		sprintf( buf, "b%01d", nCount);
		pElement = FindElement( buf);
		if( pElement)
		{
			pElement->m_bShow = TRUE;
			SetText( buf, (*it).m_strMasterName.c_str());
		}		
		nCount+=1;
	}

	InvalidateRect();
}

void OnLink( LPCSTR szName, lisp::var varParameter) {
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "guildinfo1") == 0) {
		KGuildSystem::LinkPage( pt, 1);
		OnCancel();
	} else if( stricmp( szName, "guildinfo2") == 0) {
		KGuildSystem::LinkPage( pt, 2);
		OnCancel();
	} else if( stricmp( szName, "guildinfo4") == 0) {
		KGuildSystem::LinkPage( pt, 4);
		OnCancel();
	} else if( stricmp( szName, "guildinfo5") == 0) {
		KGuildSystem::LinkPage( pt, 5);
		OnCancel();
	} else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} else if( stricmp( szName, "out") == 0) {
		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
		if( !pView )
		{
			pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
			pView->OnSetType( 7);			
		}
		OnCancel();
	} else KHyperView::OnLink( szName, varParameter);
}

END



BEGIN( View_GuildCommission)
void OnInit(){
	for(int i=0; i<20; i++)
	{	
		char chTemp[10];
		sprintf( chTemp, "%d", i);
		HyperElement::CElement* pElement = FindElement( chTemp);
		if( pElement)				
			((HyperElement::CCheckButton*)pElement)->m_bCheck = FALSE;				
	}

	if( !KMainCharInfo::m_bGuildMaster)
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "guildinfo4");
		if( pButton)	pButton->m_bShow = FALSE;	
	}
	else
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "out");
		if( pButton)	pButton->SetText(KMsg::Get( 505));
	}

	LoadOption();
	InvalidateRect();		
}

void OnCancel() { Close();}

void UpdateData()
{
	LoadOption();
	InvalidateRect();
}

void OnLink( LPCSTR szName, lisp::var varParameter)
{
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "guildinfo1") == 0) {
		KGuildSystem::LinkPage( pt, 1);
		OnCancel();
	} else if( stricmp( szName, "guildinfo2") == 0) {
		KGuildSystem::LinkPage( pt, 2);
		OnCancel();
	} else if( stricmp( szName, "guildinfo3") == 0) {
		KGuildSystem::LinkPage( pt, 3);
		OnCancel();
	} else if( stricmp( szName, "guildinfo5") == 0) {
		KGuildSystem::LinkPage( pt, 5);
		OnCancel();
	} else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} else if( stricmp( szName, "out") == 0) {
		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
		if( !pView )
		{
			pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
			pView->OnSetType( 7);			
		}
		OnCancel();
	} else if( stricmp( szName, "save") == 0) {
		SaveOption();
	} else if( stricmp( szName, "reset") == 0) {
		ResetOption();
	} else	{			
		KHyperView::OnLink( szName, varParameter);
	}
}

void LoadOption()
{
	int i, nCount=0;
	BYTE byChkBit=1;
	for( i=0; i<20; i++)
	{		
		char chTemp[10] = {0,};
		sprintf( chTemp, "%d", i);	
		HyperElement::CElement* pElement = FindElement( chTemp);	
		if( pElement)			
			((HyperElement::CCheckButton*)pElement)->m_bCheck = FALSE;			
	}

	for(int i=0; i<5; i++)
	{		
		BYTE nType;
		char chTemp[10] = {0,};

		if( i == 0)			nType = 1;
		else if( i == 1)	nType = 2;
		else if( i == 2)	nType = 4;
		else if( i == 3)	nType = 8;
		else if( i == 4)	nType = 16;


		sprintf( chTemp, "%d", nCount);
		nCount+=1;
		HyperElement::CElement* pElement = FindElement( chTemp);
		if( pElement)
		{	
			if( KGuildSystem::m_GuildInfo.m_nSubLeaderAble & nType)
				((HyperElement::CCheckButton*)pElement)->m_bCheck = TRUE;
		}			

		sprintf( chTemp, "%d", nCount);
		nCount+=1;
		pElement = FindElement( chTemp);
		if( pElement)
		{
			if( KGuildSystem::m_GuildInfo.m_nTenAble & nType)					
				((HyperElement::CCheckButton*)pElement)->m_bCheck = TRUE;	
		}

		sprintf( chTemp, "%d", nCount);
		nCount+=1;
		pElement = FindElement( chTemp);
		if( pElement)
		{
			if( KGuildSystem::m_GuildInfo.m_nRegularAble & nType)					
				((HyperElement::CCheckButton*)pElement)->m_bCheck = TRUE;					
		}
	}		
}

void SaveOption()
{
	int nCount=0;
	BYTE byChkBit=1;
	KGuildSystem::m_GuildInfo.m_nSubLeaderAble = 0;
	KGuildSystem::m_GuildInfo.m_nCenturionAble = 0;
	KGuildSystem::m_GuildInfo.m_nTenAble = 0;
	KGuildSystem::m_GuildInfo.m_nRegularAble = 0;
	KGuildSystem::m_GuildInfo.m_nTempAble = 0;

	for(int i=0; i<5; i++)
	{					
		BYTE nType;
		char chTemp[10] = {0,};

		if( i == 0)			nType = GUILD_CONFLUX;
		else if( i == 1)	nType = GUILD_BANISH;
		else if( i == 2)	nType = GUILD_NOTICE;
		else if( i == 3)	nType = GUILD_APPOINTMENT;
		else if( i == 4)	nType = GUILD_TITLE;

		sprintf( chTemp, "%d", nCount);
		nCount+=1;
		HyperElement::CElement* pElement = FindElement( chTemp);
		if( pElement)
		{
			if( 1 == ((HyperElement::CCheckButton*)pElement)->m_bCheck)
				KGuildSystem::m_GuildInfo.m_nSubLeaderAble += (1<<nType);	
		}			

		sprintf( chTemp, "%d", nCount);
		nCount+=1;
		pElement = FindElement( chTemp);
		if( pElement)
		{
			if( 1 == ((HyperElement::CCheckButton*)pElement)->m_bCheck)
				KGuildSystem::m_GuildInfo.m_nTenAble += (1<<nType);				
		}

		sprintf( chTemp, "%d", nCount);
		nCount+=1;
		pElement = FindElement( chTemp);
		if( pElement)
		{
			if( 1 == ((HyperElement::CCheckButton*)pElement)->m_bCheck)
				KGuildSystem::m_GuildInfo.m_nRegularAble += (1<<nType);			
		}			
	}

    KSocket::WritePacketAutoCrc(C2S_GUILD, "bddddd", G_SETSKILLABLE, KGuildSystem::m_GuildInfo.m_nSubLeaderAble, KGuildSystem::m_GuildInfo.m_nCenturionAble, KGuildSystem::m_GuildInfo.m_nTenAble, KGuildSystem::m_GuildInfo.m_nRegularAble, KGuildSystem::m_GuildInfo.m_nTempAble);
}

void ResetOption()
{
	KGuildSystem::m_GuildInfo.m_nSubLeaderAble = GUILD_SUBLEADER_DEFAULT_SKILL;
	KGuildSystem::m_GuildInfo.m_nCenturionAble = GUILD_CENTURION_DEFAULT_SKILL;
	KGuildSystem::m_GuildInfo.m_nTenAble = GUILD_TEN_DEFAULT_SKILL;
	KGuildSystem::m_GuildInfo.m_nRegularAble = GUILD_REGULAR_DEFAULT_SKILL;
	KGuildSystem::m_GuildInfo.m_nTempAble = GUILD_TEMP_DEFAULT_SKILL;

	UpdateData();
}
END



BEGIN( View_GuildNotice )
void OnInit() {

	if( !KMainCharInfo::m_bGuildMaster)
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "guildinfo4");
		if( pButton)	pButton->m_bShow = FALSE;	
	}
	else
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "out");
		if( pButton)	pButton->SetText(KMsg::Get( 505));
	}

	InvalidateRect();		
}

void OnCancel() { Close();}

void UpdateData()
{
	SetText( "notice", KGuildSystem::m_GuildInfo.m_strGuildNotice.c_str());		

	InvalidateRect();
}

void OnLink( LPCSTR szName, lisp::var varParameter) {
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "guildinfo1") == 0) {
		KGuildSystem::LinkPage( pt, 1);
		OnCancel();
	} else if( stricmp( szName, "guildinfo2") == 0) {
		KGuildSystem::LinkPage( pt, 2);
		OnCancel();
	} else if( stricmp( szName, "guildinfo3") == 0) {
		KGuildSystem::LinkPage( pt, 3);
		OnCancel();
	} else if( stricmp( szName, "guildinfo4") == 0) {
		KGuildSystem::LinkPage( pt, 4);
		OnCancel();
	} else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} else if( stricmp( szName, "out") == 0) {
		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
		if( !pView )
		{
			pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
			pView->OnSetType( 7);			
		}
		OnCancel();
	} else if( stricmp( szName, "ok") == 0) {		
		char buf[MAX_PATH]={0,};
		GetText( "title", buf, MAX_PATH);	

        KSocket::WritePacketAutoCrc(C2S_GUILD, "bs", G_TODAYMESSAGE, buf);

	} else KHyperView::OnLink( szName, varParameter);
}
END


BEGIN( View_GuildMsgBox2)
	enum
	{
		MSG_GUILD_JOIN = 1,
		MSG_GUILD_ALLIANCE = 2
	};

	BYTE m_byType;
	int	m_nGID;
	int m_nPID;
	int m_nDate;
	HyperElement::CButton* m_pButtonOK;
	HyperElement::CButton* m_pButtonCencal;

	void OnInit() {
		m_nGID = 0;
		m_nDate = 0;
		m_pButtonOK = ( HyperElement::CButton*) FindElement( "ok");
		m_pButtonCencal = ( HyperElement::CButton*) FindElement( "cencal");

		UpdateData();		
	}

	void OnCancel()
	{
		if( KWindowCollector::CloseTop())
			return;

		if( NULL == KWindowCollector::Find( "optionmain"))
			KWindowCollector::Load( "optionmain");						
	}
	
	void UpdateData()
	{
		InvalidateRect();
	}

	void OnSetType( BYTE byType)
	{
		m_byType = byType;
		switch( m_byType)
		{
			case MSG_GUILD_JOIN:
				m_pButtonOK->SetText( KMsg::Get( 490));
				m_pButtonCencal->SetText( KMsg::Get( 491));
				break;
			case MSG_GUILD_ALLIANCE:
				m_pButtonOK->SetText( KMsg::Get( 490));
				m_pButtonCencal->SetText( KMsg::Get( 491));
				break;			
		}		

		UpdateData();
	}

	char* ProcessPacket( char* p)
	{
		if( m_byType == MSG_GUILD_JOIN)
		{
			char* szGuildName=NULL;			
			p=ReadPacket( p, "dds", &m_nGID, &m_nPID, &szGuildName);				
			SetText( "title", KMsg::Make( 492, szGuildName).c_str());
		}
		else if( m_byType == MSG_GUILD_ALLIANCE)
		{			
			char* szName=NULL;									
			p=ReadPacket( p, "dsd", &m_nGID, &szName, &m_nDate);

			time_t t = m_nDate;
			struct tm *Time = localtime( &t);

			std::strstream s;
			s << KMsg::Make( 572, szName, 1900+Time->tm_year, Time->tm_mon+1, Time->tm_mday, Time->tm_hour, Time->tm_min).c_str() << std::ends;
		
			SetText( "title", s.str());
		}

		UpdateData();

		return p;
	}

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( stricmp( szName, "ok") == 0) {
			ButtonDownChk( 1);		
		} else if( stricmp( szName, "cencal") == 0) {
			ButtonDownChk( 2);			
		} else KHyperView::OnLink( szName, varParameter);		
	}

	void ButtonDownChk( BYTE bySelect)
	{
		switch( m_byType)
		{
			case MSG_GUILD_JOIN:
				{
					if( bySelect == 1)
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bddb", G_CONFLUX_ANSWER, m_nGID, m_nPID, 1);
					}
					else
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bddb", G_CONFLUX_ANSWER, m_nGID, m_nPID, 0);
					}

					Close();
				} break;
			case MSG_GUILD_ALLIANCE:
				{
					if( bySelect == 1)
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bddb", G_ALLIANCEANSWER, m_nGID, m_nDate, 1);
					}
					if( bySelect == 2)
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bddb", G_ALLIANCEANSWER, m_nGID, m_nDate, 0);
					}

					Close();					
				} break;
		}

		if( !m_pButtonOK || !m_pButtonCencal)
			return;

		m_pButtonOK->m_bDisabled = TRUE;
		m_pButtonCencal->m_bDisabled = TRUE;
	}
END


BEGIN( View_GuildMsgBox)
	enum
	{
		MSG_GUILD_CREATE_A = 1,
		MSG_GUILD_CREATE_B = 2,
		MSG_GUILD_CREATE_C = 3,
		MSG_GUILD_CREATE_D = 4,
		MSG_GUILD_CREATE_E = 5,
		MSG_GUILD_EXP = 6,
		MSG_GUILD_SECESSION = 7,
		MSG_GUILD_CLOSE = 8,
		MSG_GUILD_CREATE_B_2 = 9
	};

	BYTE m_byType;
	HyperElement::CButton* m_pButtonOK;
	HyperElement::CButton* m_pButtonCencal;
	char m_chGuildName[MAX_PATH];
	int m_nEXP;

	void OnInit()
	{
		SetText( "title", KMsg::Get( 422));
		m_byType = MSG_GUILD_CREATE_A;
		m_nEXP = 0;

		m_pButtonOK = ( HyperElement::CButton*) FindElement( "ok");
		m_pButtonCencal = ( HyperElement::CButton*) FindElement( "cencal");

		KGameSys::MoveLock();

		UpdateData();		
	}

	void OnCancel()
	{ 
		if( KWindowCollector::CloseTop())
			return;

		if( NULL == KWindowCollector::Find( "optionmain"))
			KWindowCollector::Load( "optionmain");
	}

	void OnDelete()
	{
		KGameSys::ReleaseMoveLock();
	}

	void UpdateData() {	InvalidateRect(); }

	void OnSetType( BYTE byType)
	{
		m_byType = byType;
		if( !m_pButtonOK || !m_pButtonCencal)
			return;

		m_pButtonOK->m_bDisabled = FALSE;
		m_pButtonCencal->m_bDisabled = FALSE;

		switch( m_byType)
		{
			case MSG_GUILD_CREATE_A:
				{			
					SetText( "title", KMsg::Get( 422));
					m_pButtonOK->SetText( KMsg::Get( 420));
					m_pButtonOK->m_bShow = TRUE;

					m_pButtonCencal->SetText( KMsg::Get( 100));
					m_pButtonCencal->m_bShow = TRUE;	
				} break;
			case MSG_GUILD_CREATE_B:
				{	
					SetText( "title", KMsg::Get( 423));				
					m_pButtonOK->m_bShow = FALSE;
				
					m_pButtonCencal->SetText( KMsg::Get( 421));
					m_pButtonCencal->m_bShow = TRUE;	
				} break;
			case MSG_GUILD_CREATE_B_2:
				{
					m_pButtonOK->SetText( KMsg::Get( 498));
					m_pButtonOK->m_bShow = TRUE;
					m_pButtonCencal->m_bShow = TRUE;
				} break;
			case MSG_GUILD_CREATE_C:
				{
					SetText( "title", KMsg::Get( 424));
					m_pButtonOK->SetText( KMsg::Get( 418));
					m_pButtonOK->m_bShow = TRUE;
				
					m_pButtonCencal->SetText( KMsg::Get( 419));
					m_pButtonCencal->m_bShow = TRUE;					
				} break;
			case MSG_GUILD_CREATE_D:
				{
					SetText( "title", KMsg::Get( 425));
					m_pButtonOK->SetText( KMsg::Get( 418));
					m_pButtonOK->m_bShow = TRUE;
					
					m_pButtonCencal->SetText( KMsg::Get( 419));
					m_pButtonCencal->m_bShow = TRUE;					
				} break;
			case MSG_GUILD_CREATE_E:
				{					
					m_pButtonOK->SetText( KMsg::Get( 99));
					m_pButtonOK->m_bShow = TRUE;
				
					m_pButtonCencal->SetText( KMsg::Get( 100));
					m_pButtonCencal->m_bShow = TRUE;					
				} break;
			case MSG_GUILD_SECESSION:
				{
					// 군주는 탈퇴가 아니라 부 해체가 된다.
					if( KMainCharInfo::m_bGuildMaster)
					{
						SetText( "title", KMsg::Get( 506));

						m_pButtonOK->SetText( KMsg::Get( 99));
						m_pButtonOK->m_bShow = TRUE;
					
						m_pButtonCencal->SetText( KMsg::Get( 100));
						m_pButtonCencal->m_bShow = TRUE;
					}
					else
					{
						SetText( "title", KMsg::Get( 489));

						m_pButtonOK->SetText( KMsg::Get( 99));
						m_pButtonOK->m_bShow = TRUE;
					
						m_pButtonCencal->SetText( KMsg::Get( 100));
						m_pButtonCencal->m_bShow = TRUE;
					}
				} break;
			case MSG_GUILD_CLOSE:
				{
					Close();
				} break;
		}
		UpdateData();
	}

	void OnLink( LPCSTR szName, lisp::var varParameter)
	{		
		if( stricmp( szName, "ok") == 0) {
			ButtonDownChk( 1);		
		} else if( stricmp( szName, "cencal") == 0) {
			ButtonDownChk( 2);			
		} else KHyperView::OnLink( szName, varParameter);		
	}

	char* ProcessPacket( char* p)
	{
		if( m_byType == MSG_GUILD_CREATE_E)
		{
			strcpy( m_chGuildName, p);		
			SetText( "title", KMsg::Make( 426, m_chGuildName, m_chGuildName).c_str());
		}
		else if( m_byType == MSG_GUILD_EXP)
		{
			m_nEXP = _tstoi( p);
			if( m_nEXP == 0)			// 전체 기부
				SetText( "title", KMsg::Get( 482));
			else if( m_nEXP == 1)		// 10% 기부
				SetText( "title", KMsg::Get( 483));
		}
		UpdateData();

		return p;
	}

	void ButtonDownChk( BYTE bySelect)
	{
		switch( m_byType)
		{
			case MSG_GUILD_CREATE_A:
				{
					if( bySelect == 1)
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_CREATE_TRIAL);
					}
					else
						Close();
				} break;
			case MSG_GUILD_CREATE_B:
				{
					if( bySelect == 2)
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bb", G_CREATE_CONSENT_ANSWER, 0);
						Close();			 
					}
				} break;
			case MSG_GUILD_CREATE_B_2:
				{
					if( bySelect == 1)
					{
						KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildname");
						if( !pView )						
							pView = (KHyperView*) KWindowCollector::Load( "guildname");			 
					}
					else
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bb", G_CREATE_CONSENT_ANSWER, 0);
					}
					Close();
				} break;
			case MSG_GUILD_CREATE_C:
				{
					if( bySelect == 1)
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bb", G_CREATE_CONSENT_ANSWER, 1);
						Close();
					}
					else
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bb", G_CREATE_CONSENT_ANSWER, 0);
						Close();				 
					}
				} break;
			case MSG_GUILD_CREATE_D:
				{
					Close();				 
				} break;
			case MSG_GUILD_CREATE_E:
				{
					if( bySelect == 1)
					{
                        KSocket::WritePacketAutoCrc(C2S_GUILD, "bs", G_CREATE_GUILDNAME, m_chGuildName);
					}
					else
					{
						KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildname");
						if( !pView )						
							pView = (KHyperView*) KWindowCollector::Load( "guildname");							
					}
					Close();
				} break;
			case MSG_GUILD_EXP:
				{
					if( bySelect == 1)
					{
						if( m_nEXP == 0)			// 전체 기부			
						{
                            KSocket::WritePacketAutoCrc(C2S_GUILD, "bb", G_EXPADD, 100);
						}
						else if( m_nEXP == 1)		// 10% 기부
						{
                            KSocket::WritePacketAutoCrc(C2S_GUILD, "bb", G_EXPADD, 10);
						}
					}
					Close();
				} break;
			case MSG_GUILD_SECESSION:
				{
					if( KMainCharInfo::m_bGuildMaster)
					{
						if( bySelect == 1)
						{
                            KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_DISSOLUTION);
						}
					}
					else
					{
						if( bySelect == 1)
						{
                            KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_SECESSION);
						}
					}
					Close();				
				} break;
		}

		if( !m_pButtonOK || !m_pButtonCencal)
			return;

		m_pButtonOK->m_bDisabled = TRUE;
		m_pButtonCencal->m_bDisabled = TRUE;
	}
END


BEGIN( View_GuildName)
	void OnInit() {
		SetText( "count", "");

		KGameSys::MoveLock();

		InvalidateRect();		
	}

	void OnDelete()
	{
		KGameSys::ReleaseMoveLock();
	}

	void OnCancel()
	{
		if( KWindowCollector::CloseTop())
			return;

		if( NULL == KWindowCollector::Find( "optionmain"))
			KWindowCollector::Load( "optionmain");			
	}

	void OnLink( LPCSTR szName, lisp::var varParameter)
	{	
		if( stricmp( szName, "ok") == 0) {
			char buf[ MAX_PATH];

			GetText( "count", buf, MAX_PATH);
			if( strlen( buf) <= LEN_NEWGUILDNAME && strlen( buf) > 0)
			{
				if( g_cFilter.bad( buf)) {
					KWindowCollector::MBox( 441, MB_OK);
					return;
				}

				KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
				if( !pView )
				{
					pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
					pView->OnSetType( 5);
					pView->ProcessPacket( buf);
				}
				else
				{
					pView->OnSetType( 5);
					pView->ProcessPacket( buf);
				}	
				Close();		
			}
		} else if( stricmp( szName, "cancel") == 0) {
            KSocket::WritePacketAutoCrc(C2S_GUILD, "bb", G_CREATE_CONSENT_ANSWER, 0);
			Close();
		} else KHyperView::OnLink( szName, varParameter);		
	}

	void OnSetType( BYTE byType)
	{
		if( byType == 8)
			Close();
	}
END


BEGIN( View_GuildExp)
	void OnInit() {		
		if( KMainCharInfo::m_nGID == 0)		
		{
			KWindowCollector::MBox( 497, MB_OK);
			Close();			
		}
		else
		{
			SetText( "title", KMsg::Get( 481));
			InvalidateRect();		
		}
	}

	void OnCancel() { Close();}

	void OnLink( LPCSTR szName, lisp::var varParameter)
	{		
		if( stricmp( szName, "b1") == 0) {
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
			if( !pView )
			{
				pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
				pView->OnSetType( 6);			
			}
			else		
				pView->OnSetType( 6);				

			pView->ProcessPacket( "0");
			OnCancel();
		} else if( stricmp( szName, "b2") == 0) {
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
			if( !pView )
			{
				pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
				pView->OnSetType( 6);			
			}
			else		
				pView->OnSetType( 6);				
		
			pView->ProcessPacket( "1");
			OnCancel();
		} else if( stricmp( szName, "b3") == 0) {
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);		
	}
END



BEGIN( View_CastleInfo)

	class CAttack_GuildListType
	{
		public:
			CAttack_GuildListType()
			{
				m_strGuildName = "";
				m_strLeaderName = "";
				m_nAID = 0;
				m_byMaster = 0;
				m_bSort = FALSE;
			}
			std::string m_strGuildName;
			std::string m_strLeaderName;

			int m_nAID;
			BYTE m_byMaster;
			BOOL m_bSort;
	};
	typedef std::vector< CAttack_GuildListType> v_AListType;
	v_AListType AListType;

	void OnInit() {
		KGameSys::MoveLock();
		
		// 창을 만들때 공성전 참가 리스트를 요청한다
        KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_WAR_DECLARE_LIST, View_Script::m_nNpcID);
	}
	
	void OnCancel() { Close(); }

	void OnDelete() { KGameSys::ReleaseMoveLock(); }

	void UpdateData() {	InvalidateRect(); }

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( stricmp( szName, "ok") == 0) {
            KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_WAR_DECLARE, View_Script::m_nNpcID);
			OnCancel();			
		} else if( stricmp( szName, "close") == 0) {			
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);
	}

	char* ProcessPacket( char* p)
	{
		HyperElement::CList* pAttList = (HyperElement::CList*) FindElement( "attlist");
		HyperElement::CList* pDefList = (HyperElement::CList*) FindElement( "deflist");
		if( pAttList && pDefList) {
			pAttList->SetCurSel(-1);
			pDefList->SetCurSel(-1);

			BYTE byDefenseCount, byAttackCount;
			int i;
			p=ReadPacket( p, "bb", &byDefenseCount, &byAttackCount);

            // 수성 정보 입력
			for( i=0; i<byDefenseCount; i++)
			{			
				char* szGuildName=NULL;
				char* szLeaderName=NULL;
				p=ReadPacket( p, "ss", &szGuildName, &szLeaderName);			

				char szLine[MAX_PATH]={0,};
				// 수성측 동맹 맹주는 첫번째다
				if( strlen( szGuildName) > 0 && strlen( szLeaderName) > 0)
				{			
					if( i == 0)
					{
						sprintf( szLine, "%s [%s]", szGuildName, szLeaderName);				
						pDefList->AddString( szLine, RGB(255,255,215));
					}
					else				
					{
						sprintf( szLine, "  %s [%s]", szGuildName, szLeaderName);				
						pDefList->AddString( szLine, TEXTCOLOR_GENERAL);
					}
				}
			}

			AListType.clear();

            // 공성 정보 입력
			for( i=0; i<byAttackCount; i++)
			{
				CAttack_GuildListType ALType;
				BYTE  byType;
				int	  AID;
				char* szGuildName=NULL;
				char* szLeaderName=NULL;
				p=ReadPacket( p, "bdss", &byType, &AID, &szGuildName, &szLeaderName);			

				ALType.m_byMaster = byType;
				ALType.m_nAID = AID;
				ALType.m_strGuildName = szGuildName;
				ALType.m_strLeaderName = szLeaderName;
				ALType.m_bSort = FALSE;

				if( strlen( szGuildName) > 0 && strlen( szLeaderName) > 0)
					AListType.insert( AListType.end(), ALType);
			}
						
            // 정렬?
            // 군주가 존재하고 군주 밑에 연맹들이 존재한다.
            // 군주 유무는 m_byMaster를 통해 알 수 있다.
			for (unsigned int nSize = 0; nSize < AListType.size(); nSize++)
			{			
				int nSortAID = 0;

				v_AListType::iterator it;				

                // AID는 Association 동맹 id인듯
				for (it = AListType.begin(); it != AListType.end(); ++it)
				{
					// 소트가 안된 동맹이나 비동맹 맹주(군주)를 찾아서 리스트에 추가하고 AID를 가지고 있자
					if (!(*it).m_bSort && (*it).m_byMaster)
					{
						nSortAID = (*it).m_nAID;						

						char szLine[MAX_PATH]={0,};
						sprintf( szLine, "%s [%s]", (*it).m_strGuildName.c_str(), (*it).m_strLeaderName.c_str());				
						pAttList->AddString( szLine, RGB(255,255,215));

						(*it).m_bSort = TRUE;
						break;
					}
				}

				// 위에서 찾은 동맹 AID가 있으면(동맹이 있으면)
				if( nSortAID != 0)
				{
					for( it = AListType.begin(); it != AListType.end(); ++it)
					{
						// 동맹 맹주외에 소트가 안된 부를 찾아서 리스트에 추가
						if( nSortAID == (*it).m_nAID && !(*it).m_bSort && !(*it).m_byMaster)
						{
							char szLine[MAX_PATH]={0,};					
							sprintf( szLine, "  %s [%s]", (*it).m_strGuildName.c_str(), (*it).m_strLeaderName.c_str());	
							pAttList->AddString( szLine, TEXTCOLOR_GENERAL);

							(*it).m_bSort = TRUE;
						}
					}
				}				
			}

			UpdateData();
		}

		return p;
	}
END

BEGIN( View_Gatekeeper)
	void OnInit() {	KGameSys::MoveLock(); }		

	void OnDelete()	{ KGameSys::ReleaseMoveLock(); }

	void OnCancel() { Close();}

	void OnLink( LPCSTR szName, lisp::var param) {
		if( stricmp( szName, "opena") == 0) {	
            KSocket::WritePacketAutoCrc(C2S_GUILD, "bdb", G_CASTLEGATE_SETLIMIT, View_Script::m_nNpcID, 0);
			Close();
		} else if( stricmp( szName, "openb") == 0) {
            KSocket::WritePacketAutoCrc(C2S_GUILD, "bdb", G_CASTLEGATE_SETLIMIT, View_Script::m_nNpcID, 1);
			Close();
		} else if( stricmp( szName, "openc") == 0) {
            KSocket::WritePacketAutoCrc(C2S_GUILD, "bdb", G_CASTLEGATE_SETLIMIT, View_Script::m_nNpcID, 2);
			Close();
		} else if( stricmp( szName, "teleport") == 0) {
            KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_CASTLEGATENPC, View_Script::m_nNpcID);
			Close();
		} else if( stricmp( szName, "cancel") == 0)	{
			Close();
		} else 
			KHyperView::OnLink( szName, param);
	}
END


BEGIN( View_Chatting_Setup)
	void OnInit() 
	{
		// Create Tab Part
		m_tab.Create( this, m_ptWindow.x +1, m_ptWindow.y +1, m_sizeWindow.cx -6, m_sizeWindow.cy -35);

		m_SettingPage.PresetFont( m_hFont, m_nFontHeight);
		m_MsgSettingPage.PresetFont( m_hFont, m_nFontHeight);
		m_SettingPage.Load( "chatting_option2");
		m_MsgSettingPage.Load( "msg_option2");
		m_tab.AddPage( &m_SettingPage, KMsg::Get(722));
		m_tab.AddPage( &m_MsgSettingPage, KMsg::Get(697));

		m_tab.SelectPage( 0);

		LoadSetting();

		UpdateData();
	}

	void OnMessage( int nType, CControl* pFrom)
	{
		if( nType == CM_CHECKBUTTON_CLICK) 
			SaveSetting();
		else if( nType == CM_VIEW_LBDOWN)
		{
			CHyperView* pHyperView = ( CHyperView*) pFrom;
			HyperElement::CButton* pButton = (HyperElement::CButton*) pHyperView->m_pTrackElement;

			// 채팅 옵션 초기화를 선택하면 초기화~
			HyperElement::CButton* pDefaultButton = (HyperElement::CButton*) m_SettingPage.m_pRoot->FindElement( "default_chatting");			
			if( pDefaultButton == pButton)
			{
				KChattingSystem::DefaultSetting( 0);
				LoadSetting();
				SaveSetting();
			}

			pDefaultButton = (HyperElement::CButton*) m_MsgSettingPage.m_pRoot->FindElement( "default_msg");
			if( pDefaultButton == pButton)
			{
				KChattingSystem::DefaultSetting( 1);
				LoadSetting();
				SaveSetting();
			}
		}
	}

	void LoadSetting()
	{
		int i;
		int n = KChattingSystem::MAX_CHATTING_OPTION;
		for( i = 0; i < n; ++i){
			if( m_SettingPage.m_pRoot){
				HyperElement::CElement* pElement = m_SettingPage.m_pRoot->FindElement( KChattingSystem::m_vTable[ i].name);
				if( pElement)
					((HyperElement::CCheckButton*)pElement)->m_bCheck = KChattingSystem::m_vTable[ i].check;
			}
		}

		n = KChattingSystem::MAX_MESSAGE_OPTION;
		for( i = 0; i < n; ++i){
			if( m_MsgSettingPage.m_pRoot){
				HyperElement::CElement* pElement = m_MsgSettingPage.m_pRoot->FindElement( KChattingSystem::m_vMessageTable[ i].name);
				if( pElement)
				{
					((HyperElement::CCheckButton*)pElement)->m_bCheck = KChattingSystem::m_vMessageTable[ i].check;
					KGameSys::m_bShowMsg[ i] = KChattingSystem::m_vMessageTable[ i].check;
				}
			}
		}

		m_MsgSettingPage.InvalidateRect();	
		m_SettingPage.InvalidateRect();
	}

	void SaveSetting()
	{
		int i;
		int n = KChattingSystem::MAX_CHATTING_OPTION;
		for( i = 0; i < n; ++i){
			if( m_SettingPage.m_pRoot){
				HyperElement::CElement* pElement = m_SettingPage.m_pRoot->FindElement( KChattingSystem::m_vTable[ i].name);
				if( pElement)
					KChattingSystem::m_vTable[ i].check =  ( 1 == ((HyperElement::CCheckButton*)pElement)->m_bCheck);
			}
			WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), KChattingSystem::m_vTable[ i].name, KChattingSystem::m_vTable[ i].check, "./setting.ini");
		}

		n = KChattingSystem::MAX_MESSAGE_OPTION;
		for( i = 0; i < n; ++i){
			if( m_MsgSettingPage.m_pRoot){
				HyperElement::CElement* pElement = m_MsgSettingPage.m_pRoot->FindElement( KChattingSystem::m_vMessageTable[ i].name);
				if( pElement)
				{
					KChattingSystem::m_vMessageTable[ i].check =  ( 1 == ((HyperElement::CCheckButton*)pElement)->m_bCheck);
					KGameSys::m_bShowMsg[ i] = KChattingSystem::m_vMessageTable[ i].check;
				}
			}
			WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), KChattingSystem::m_vMessageTable[ i].name, KChattingSystem::m_vMessageTable[ i].check, "./setting.ini");
		}
	}

	CControlEx::CButton m_DefaultButton;
	CControlEx::CTab	m_tab;
	CHyperView			m_SettingPage;
	CHyperView			m_MsgSettingPage;
END

BEGIN( View_Management)
	BYTE m_byTyep;

	void OnInit() 
	{
        KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_CASTLEINFO, View_Script::m_nNpcID);

		HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "button0");
		if( pButton)	pButton->m_bShow = FALSE;
		pButton = (HyperElement::CButton*) FindElement( "button1");
		if( pButton)	pButton->m_bShow = FALSE;
		pButton = (HyperElement::CButton*) FindElement( "button2");
		if( pButton)	pButton->m_bShow = FALSE;
		pButton = (HyperElement::CButton*) FindElement( "button3");
		if( pButton)	pButton->m_bShow = FALSE;

		m_byTyep = 0;

		KGameSys::MoveLock();
	}	

	void OnLink( LPCSTR szName, lisp::var varParameter) {		
		if( stricmp( szName, "button0") == 0) {	
			;
		} else if( stricmp( szName, "button1") == 0) {
			;
		} else if( stricmp( szName, "button2") == 0) {
			;
		} else if( stricmp( szName, "button3") == 0) {
			;
		} else if( stricmp( szName, "button4") == 0) {
			if( !KWindowCollector::Find( "taxchange"))
				KWindowCollector::Load( "taxchange");					
		} else if( stricmp( szName, "button5") == 0) {
            KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_TAX_LEVY, View_Script::m_nNpcID);
		} else if( stricmp( szName, "close") == 0) {
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);
	}

	char* ProcessPacket( char* p)
	{
		if( m_byTyep == 0)
		{
			BYTE byTaxRate;
			int nTax;

			p=ReadPacket( p, "bd", &byTaxRate, &nTax);

			SetTexti( "level4", byTaxRate);
			SetTexti( "value4", nTax);
			SetTexti( "level0", 1);
			SetTexti( "value0", 3000);
			SetTexti( "level1", 1);
			SetTexti( "value1", 10000);
			SetTexti( "level2", 1);
			SetTexti( "value2", 0);
			SetTexti( "level3", 1);
			SetTexti( "value3", 0);
		}
		else if( m_byTyep == 1)		// 세금 조율
		{
			BYTE byTaxRate;
			p=ReadPacket( p, "b", &byTaxRate);
			SetTexti( "level4", byTaxRate);
		}
		else if( m_byTyep == 2)		// 세금 징수
		{
			SetTexti( "value4", 0);
		}		

		UpdateData();

		return p;
	}

	void OnDelete() { KGameSys::ReleaseMoveLock();	}

	void UpdateData() { InvalidateRect(); }

	void OnSetType( BYTE byType) {	m_byTyep = byType;	}
END


BEGIN( View_TaxChange)
	void OnInit() 
	{
		SetText( "title", KMsg::Get( 727));
	}

	void OnLink( LPCSTR szName, lisp::var varParameter) {		
		if( stricmp( szName, "ok") == 0) {	
			char buf[MAX_PATH]={0,};
			GetText( "count", buf, MAX_PATH);
			int count = _tstoi( buf);
			if( count >= 85 && count <= 115)
			{
                KSocket::WritePacketAutoCrc(C2S_GUILD, "bdb", G_TAX_RATE_CONTROL, View_Script::m_nNpcID, count);
				Close();
			}
			else
				KWindowCollector::MBox( 605, MB_OK);

		} else if( stricmp( szName, "cencal") == 0) {
			Close();
		} else KHyperView::OnLink( szName, varParameter);
	}
END

// 쪽지를 보낸 후 처리 뷰
BEGIN( View_Friend_Post_Msg)
	enum
	{	
		FRIEND_DEL,
		SEND_MAIL,
		GETITEM,
		PAY,
		REPLY_MAIL,
		RETURN_MAIL,
		DEL_MAIL
	};

	BOOL m_bOK;
	BYTE m_byCount;
	BYTE m_byType;
	std::string m_str;
	int  m_nIID;
	int	 m_nItemNum;
	int  m_nPay;
	int	 m_nMailIndex;

	void OnInit()
	{
		m_bOK = FALSE;
		m_byCount = 0;
		m_nIID = 0;
		m_nPay = 0;

		SetCapture();
		Control::CContext::LockCapture();
	}

	void OnDelete()
	{
		ReleaseCapture();
		Control::CContext::UnlockCapture();
	}

	void UpdateData() {	InvalidateRect(); }

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( stricmp( szName, "ok") == 0) {
			switch( m_byType)
			{
				case FRIEND_DEL:
					{
						if( m_bOK)
						{
							// 친구 목록에서 선택된 친구를 삭제한다.
							PACKETBUFFER buffer;
							char* pBegin = ( char*) &buffer;
							char* p = pBegin;
							
							p=WritePacket( p, "bb", FRD_M_DELETE, m_byCount);		// 선택된 친구 개수

							KFriendSystem::t_FriendInfo::iterator it;
							for( it = KFriendSystem::m_FriendList.begin(); it != KFriendSystem::m_FriendList.end(); ++it)
							{	
								if( (*it).m_bSel)
								{
									int n = (*it).m_nPID;

									p=WritePacket( p, "d", n);
								}
							}
                            KSocket::WritePacketAutoCrc(C2S_FRD, "m", pBegin, p - pBegin);
							OnCancel();
						}
					} break;
				case SEND_MAIL:
				case REPLY_MAIL:
					{
                        // 보낼 아이템 ID가 없고 최소 돈 이 없을때
						if( m_nIID == -1 && KMainCharInfo::m_nMoney < 5)
						{
                            // msg(157) == "자모전이 부족합니다"
							KWindowCollector::MBox( 157, MB_OK);
							OnCancel();
							return;
						}
                        // 보낼 아이템 ID가 존재시 지불 돈 계산
						else if( m_nIID != -1)
						{
							if( KGameSys::ChkCountryCode(KGameSys::ENG))
							{
								if (KMainCharInfo::m_byLevel < 21)
								{
									KWindowCollector::MBox( 1176, MB_OK);
									OnCancel();
									return;
								}
							}
							CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_nIID);
							if( pItemInfo)
							{	
								int nPay = 100;
								// 보내는 아이템이 돈이면
								if( pItemInfo->wIndex == 31)
									nPay = m_nItemNum+100;									
							
                                // 가진돈이 지불할 돈보다 적을 때
								if( KMainCharInfo::m_nMoney < nPay)
								{
									KWindowCollector::MBox( 157, MB_OK);
									OnCancel();
									return;
								}
							}
							else
							{
                                // DB에 아이템이 존재하지 않을때
								KWindowCollector::MBox( 972, MB_OK);
								OnCancel();
								return;
							}
						}	
						
                        // 패킷 생성
						WORD wLen = (WORD)m_str.size();
						BYTE byListSize = (BYTE)KMailSystem::m_RecvNameList.size();
						KMailSystem::t_RecvName::iterator it = KMailSystem::m_RecvNameList.begin();
						PACKETBUFFER buffer;
						char* pBegin = ( char*) &buffer;
						char* p = pBegin;

                        // 보낼 아이템이 없을 때 = 쪽지만 보낼때
						if( m_nIID == -1)
						{
							// 일반 쪽지를 만듬(ID는 빼고)
							p = WritePacket( p,	"bbsb",	MAIL_M_SEND, MAIL_T_GENERAL, m_str.c_str(),	byListSize);

                            // 생성 된 스트링에 보내는 ID명 추가
							for( ; it != KMailSystem::m_RecvNameList.end(); it++)
							{
								p = WritePacket( p, "s", (*it).m_strName.c_str());
							}

                            KSocket::WritePacketAutoCrc(C2S_MAIL, "m", &buffer, p - pBegin);
						}
                        // 아이템 존재시
						else if( m_nIID != -1)
						{
							if( KGameSys::ChkCountryCode(KGameSys::ENG))
							{
								if (KMainCharInfo::m_byLevel < 21)
								{
									KWindowCollector::MBox( 1176, MB_OK);
									OnCancel();
									return;
								}
							}
							CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_nIID);
							// 아이템
							if( pItemInfo)
							{			
								//메일 해킹 시도
                                KSocket::WritePacketAutoCrc(C2S_MAIL, "bbssdwbdd", MAIL_M_SEND, MAIL_T_PARCEL, m_str.c_str(), (*it).m_strName.c_str(), m_nIID, pItemInfo->wIndex, pItemInfo->byPrefix, m_nItemNum,	m_nPay);
							}
						}
						KWindowCollector::CloseReservation( "friend_post_send");
						OnCancel();
					} break;
				case GETITEM:
					{
						// 가지고 있는 돈이 착불금보다 작다
						if( KMainCharInfo::m_nMoney < m_nPay)
						{
							KWindowCollector::MBox( 157, MB_OK);
							OnCancel();
							return;
						}
                        KSocket::WritePacketAutoCrc(C2S_MAIL, "bd", MAIL_M_ITEMRECV, m_nMailIndex);
						OnCancel();
					} break;
				case PAY:
					{					
						OnCancel();
					} break;
				case RETURN_MAIL:
					{
						// 편지를 반송
						KWindowCollector::CloseReservation( "friend_post_read");
                        KSocket::WritePacketAutoCrc(C2S_MAIL, "bd", MAIL_M_RETURN, m_nMailIndex);
						OnCancel();
					} break;
				case DEL_MAIL:
					{
						// 편지를 삭제
						KWindowCollector::CloseReservation( "friend_post_read");
                        KSocket::WritePacketAutoCrc(C2S_MAIL, "bd", MAIL_M_DELETE, m_nMailIndex);
						OnCancel();
					} break;
			}
		} else if( stricmp( szName, "close") == 0) {
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);
	}
			
	void OnSetType( BYTE byType)
	{
		m_byType = byType;
		switch( byType)
		{	
			case FRIEND_DEL:
				{
					std::strstream s;
					KFriendSystem::t_FriendInfo::iterator it;
					for( it = KFriendSystem::m_FriendList.begin(); it != KFriendSystem::m_FriendList.end(); ++it)
					{	
						if( (*it).m_bSel)
						{	
							if( m_byCount != 0)
								s << ", ";

							s << (*it).m_strName.c_str();
							m_byCount++;
						}
					}
					if( m_byCount > 0)
					{
						s << KMsg::Get( 889) << std::ends;
						SetText( "message", s.str());

						m_bOK = TRUE;
					}
					else
					{
						s << KMsg::Get( 890) << std::ends;
						KWindowCollector::MBox( s.str(), MB_OK);				
					}
				} break;
			case SEND_MAIL:
				break;
			case GETITEM:				
				break;
			case REPLY_MAIL:
				break;
			case PAY:
				break;
			case RETURN_MAIL:
				SetText( "message", KMsg::Get( 952));
				break;
			case DEL_MAIL:
				SetText( "message", KMsg::Get( 953));
				break;
		}

		UpdateData();
	}

	void SetSendMail( LPCTSTR lpStr, int nIID, int nItemNum, int nPay)
	{
		m_str = lpStr;
		m_nIID = nIID;
		m_nItemNum = nItemNum;
		m_nPay = nPay;

		std::strstream s;
		char enter = '\n';

		int nMsg=945;

        // 보낼 사람들의 리스트
        std::string nameList;
        // 보낼 아이템 이름
        std::string itemName;
        // 보낼 돈 문자열
        char money[MAX_PATH] = {0};

        // 보낼 사람들 이름을 적는다.
        for (KMailSystem::t_RecvName::iterator it = KMailSystem::m_RecvNameList.begin(); it != KMailSystem::m_RecvNameList.end(); ++it)
        {
            nameList += it->m_strName;
            nameList += " ";
        }

        // 보낼 아이템 이름을 얻는다.
        if (nIID != -1)
            itemName = KMsg::Get(KMsg::T_ITEMNAME, (KMacro::FindItem(KMainCharInfo::FindItemFromIID(nIID)->wIndex))->m_nName);

        // 기본 메시지 선택
		if( m_byType == SEND_MAIL)
			nMsg = 945;
		else if( m_byType == REPLY_MAIL)
			nMsg = 954;
        
        // 내용은 무조건 있다고 본다! (그러므로 경우의 수는 4가지)
		if( nIID == -1 && nPay <= 0)        // 지불금도 없고 아이템이 없고 
		{
			if( m_byType == SEND_MAIL)
				nMsg = 977;
			else if( m_byType == REPLY_MAIL)
				nMsg = 978;

			s << KMsg::Get( nMsg);
		}
		else if( nIID != -1 && nPay <= 0)   // 지불금이 없고 아이템이 있고
		{
			s << KMsg::Get(943) << enter;
			s << KMsg::Get(nMsg);
		}
		else if( nIID == -1 && nPay > 0)    // 지불금이 있고 아이템이 없고
		{
			s << KMsg::Make(944, KCommaSeting::Set( nPay)).c_str() << enter;
			s << KMsg::Get( nMsg);
		}
		else if( nIID != -1 && nPay > 0)    // 지불금이 있고 아이템이 있고
		{
			s << KMsg::Get(943) << enter;
			s << KMsg::Make(944, KCommaSeting::Set(nPay)).c_str() << enter;
			s << KMsg::Get(nMsg);
		}
		s << std::ends;

		SetText( "message", s.str());

		UpdateData();
	}

	void GetItem( int nIndex, int nPay)
	{
		m_nMailIndex = nIndex;
		m_nPay = nPay;

		std::strstream s;
		char enter = '\n';

		s << KMsg::Get( 948) << enter;
		if( m_nPay > 0)
			s << KMsg::Make( 949, KCommaSeting::Set( m_nPay)).c_str();

		s << std::ends;

		SetText( "message", s.str());

		UpdateData();
	}

	void Return( int nIndex) {	m_nMailIndex = nIndex;	}

	void Delete( int nIndex) {	m_nMailIndex = nIndex;	}
END





BEGIN( View_Friend_Post)
CControlEx::CTab m_tab;	
CControlEx::CScrollFrame m_SelectFrame;
BOOL m_bAllSelect;
BOOL m_bInit;	

void OnInit()
{
	// 3초 동안 열지 못하는것 막음
	m_bInit = TRUE;
	// 등록된 친구목록(로그인상태) 요청
	if( GetTickCount() - KGameSys::m_nFriendListUpdateTime > 3000)
	{
		m_bInit = FALSE;
		KGameSys::m_nFriendListUpdateTime = GetTickCount();
	}
	else
	{
		KWindowCollector::MBox( 976, MB_OK);
		Close();
		return;
	}

	if( KMainCharInfo::m_dwGState & CGS_PRAY)
	{
		AddInfoMessage(KMsg::Get(1441), TEXTCOLOR_ORANGE );
		Close();
		return;
	}

	CPosition* pctrl = (CPosition*) FindElement( "poslist");
	m_SelectFrame.m_bDisabled = TRUE;

	m_tab.Create( this, m_ptWindow.x + pctrl->m_ptPosition.x, m_ptWindow.y + pctrl->m_ptPosition.y, 50, 195);
	m_tab.AddPage( &m_SelectFrame, KMsg::Get( 884));
	m_tab.SetButtonWidth( 46);	
	m_tab.SelectPage( 0);

	// "친구 차단" 버튼을 숨겨둔다.
	HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "button2");
	if( pButton) pButton->m_bShow = FALSE;

	SetText( "name", KMsg::Get( 885));
	SetText( "sel", KMsg::Get( 886));

	if(!m_bInit)
	{
        KSocket::WritePacketAutoCrc(C2S_FRD, "b", FRD_M_REFRESH);
	}

	m_bAllSelect    = FALSE;
	m_bInit         = TRUE;

	UpdateList();
}

void OnDelete()
{
	// 선택 초기화
	KFriendSystem::SetSelectAll_Friend( FALSE);		
}	

void OnCancel() { Close(); }

void UpdateData() 
{	
	InvalidateRect(); 
}

void OnLink( LPCSTR szName, lisp::var varParameter) { 
	// 친구 등록
	if( stricmp( szName, "button0") == 0) {
		if( !KWindowCollector::Find( "friend_post_Add"))
		{
			KHyperView* pView = ( KHyperView*) KWindowCollector::Load( "friend_post_Add");
			if( pView)
				pView->OnSetType( 0);
		}			
	} 
	// 친구 삭제
	else if( stricmp( szName, "button1") == 0) {
		BOOL bFlag = FALSE;
		KFriendSystem::t_FriendInfo::iterator it;
		for( it = KFriendSystem::m_FriendList.begin(); it != KFriendSystem::m_FriendList.end(); ++it)
		{	
			if( (*it).m_bSel)
			{
				bFlag = TRUE;
				break;
			}	
		}
		if( bFlag)
		{
			KHyperView* pView = ( KHyperView*) KWindowCollector::Find( "friend_post_Msg");
			if( !pView)
				pView = ( KHyperView*) KWindowCollector::Load( "friend_post_Msg");

			if( pView)
				pView->OnSetType( 0);
		}
		else
			KWindowCollector::MBox( 890, MB_OK);
	} 
	// 쪽지 / 소포 보내기
	else if( stricmp( szName, "button3") == 0) {				// button3 이 쪽지/소포 보내기...창이 열린다...            
		if( !KWindowCollector::Find( "friend_post_send"))
		{
			KHyperView* pView = ( KHyperView*) KWindowCollector::Load( "friend_post_send");
			if( pView)
				pView->OnSetType( 0);

			OnCancel();
		}
	} 
	// 쪽지 보관함
	else if( stricmp( szName, "button4") == 0) {
		if( !KWindowCollector::Find( "friend_post_keep"))
			KWindowCollector::Load( "friend_post_keep");
	} 
	// 목록 갱신
	else if( stricmp( szName, "button5") == 0) {
		if( GetTickCount() - KGameSys::m_nFriendListUpdateTime > 3000)
		{
            KSocket::WritePacketAutoCrc(C2S_FRD, "b", FRD_M_REFRESH);
			KGameSys::m_nFriendListUpdateTime = GetTickCount();
		}
	} 
	// 닫기
	else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} 
	// 디폴트
	else KHyperView::OnLink( szName, varParameter);
}

void OnMessage( int nType, CControl* pFrom){	
	switch( nType)
	{
	case CM_LIST_CLICK:
	case CM_LIST_SELCHANGE:
		{				
			CListBox* pListBox = ( CListBox*) pFrom;
			HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
			HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");				
			if( pListBox && pkList00 && pkList01)
			{		
				int nCur = pListBox->GetCurSel();
				pkList00->SetCurSel( nCur);
				pkList01->SetCurSel( nCur);
			}
		} break;
	case CM_LIST_DBCLICK:
		{
			CListBox* pListBox = ( CListBox*) pFrom;
			HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
			HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");				
			if( pListBox && pkList00 && pkList01)
			{		
				int nCur = pListBox->GetCurSel();
				// 리스트 선택
				if( nCur >= 0)
				{							
					pkList00->SetCurSel( nCur);		// 밑에서 선택한 줄을 문자를 읽어와야 하기에...

					std::string str;
					str = pkList00->m_listbox.GetSelText();
					if( str.size() > 0)
					{							
						KFriendSystem::SetSelect_Friend( str.c_str());
						UpdateList();
					}
				}

				pkList00->SetCurSel( nCur);
				pkList01->SetCurSel( nCur);
			}
		} break;
	case CM_SCROLL_MOVE:
		{
			HyperElement::CList* pList = (HyperElement::CList*) FindElement( "list01");
			if( pList)
			{
				int nScrollPos = pList->m_listbox.GetScrollPos();

				pList = (HyperElement::CList*) FindElement( "list00");
				pList->m_listbox.SetScrollPos( nScrollPos);					
			}
		} break;
	case CM_TAB_SELPAGE:
		{
			if( !m_bInit)
				return;

			CTab* pTab = ( CTab*) pFrom;
			if( pTab == &m_tab)
			{
				// 전체 선택
				m_bAllSelect = !m_bAllSelect;
				KFriendSystem::SetSelectAll_Friend( m_bAllSelect);

				UpdateList();
			}
		} break;
	}

	//		UpdateData();	// sea 20061128 소포렉 때문에 
}

char* ProcessPacket( char* p)
{
	p = KFriendSystem::RefreshList_Friend( p);
	UpdateList();		
	return p;
}

void UpdateList()
{
	SetFriendList();		
	UpdateData();
}

void SetFriendList()
{
	HyperElement::CList* pList00 = (HyperElement::CList*) FindElement( "list00");
	HyperElement::CList* pList01 = (HyperElement::CList*) FindElement( "list01");		
	if( pList00 && pList01)
	{				
		pList00->SetCurSel(-1);
		pList01->SetCurSel(-1);
		pList00->AllClear();
		pList01->AllClear();			

		KFriendSystem::t_FriendInfo::iterator it;			
		for( it = KFriendSystem::m_FriendList.begin(); it != KFriendSystem::m_FriendList.end(); ++it)
		{					
			char szSelect[MAX_PATH]={0,};

			// 선택 여부
			if( (*it).m_bSel)	sprintf( szSelect, " %s", KMsg::Get( 886));
			else				sprintf( szSelect, " ");

			// 접속 여부
			DWORD dwColor = TEXTCOLOR_GENERAL;
			switch( (*it).m_byState)
			{
			case 0: // 비접속
				dwColor = RGB( 150,150,150);
				break;
			case 1: // 접속
				dwColor = TEXTCOLOR_GENERAL;
				break;
			}

			pList00->AddString( (*it).m_strName.c_str(), dwColor);
			pList01->AddString( szSelect, TEXTCOLOR_GENERAL);
		}
	}

	UpdateData();
}
END





BEGIN( View_Friend_Post_Send)
	enum
	{
		NORMAL,
		REPLY,
	};

	CControlEx::CSlot m_vSlot;
	BYTE m_byType;
	int  m_nPay;
    //bool m_bMoney;    

	void OnInit()
	{
		CPosition* pctrl1 = (CPosition*) FindElement( "pos1");
		// 아이템을 등록할 슬롯 생성
		m_vSlot.Create( this,
			m_ptWindow.x + pctrl1->m_ptPosition.x,
			m_ptWindow.y + pctrl1->m_ptPosition.y,
			CSlot::TRADE_MYSLOT, 0);

		HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "setmoney");
		if( pButton) pButton->m_bShow = FALSE;

		m_nPay = 0;		
        g_nPay = 0;	
		SetTexti( "money", 0);	

        g_bMoney = FALSE;
		KMailSystem::m_RecvNameList.clear();
		std::vector< KMailSystem::CRecvName>().swap( KMailSystem::m_RecvNameList);
	}

	void UpdateData() {	InvalidateRect(); }

	void OnPaint()
	{
		PaintWithDC();

		if( m_vSlot.m_pMacro)
			m_vSlot.OnPaint();	
	}

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		HyperElement::CList* pList = (HyperElement::CList*) FindElement( "receive");

        // 쪽지를 보낼 경우 
		if( stricmp( szName, "send") == 0) {

            // 쪽지 내용 캐치
			std::string str;
			GetText("contents", &str);

            // 쪽지 내용 글자수 제한
			if (str.size() > 250)
			{
				KWindowCollector::MBox( 938, MB_OK);
				return;
			}	
            // 수신자가 최소 1명이상 일때로 제한
			else if( KMailSystem::m_RecvNameList.size() <= 0)
			{
				KWindowCollector::MBox( 960, MB_OK);
				return;
			}
            // 슬롯과 돈 모두 없을때 제한
			else if( m_vSlot.m_pMacro == NULL && m_nPay > 0)
			{
				KWindowCollector::MBox( 963, MB_OK);
				return;
			}

            // 쪽지 처리 뷰어 호출
			View_Friend_Post_Msg* Msg = ( View_Friend_Post_Msg*) KWindowCollector::Load( "friend_post_msg");

            // 메시지타입 선택
			if (Msg)
			{
				switch( m_byType)
				{
					case NORMAL:		
						Msg->OnSetType( 1);		// 일반 편지 보내기
						break;
					case REPLY:
						Msg->OnSetType( 4);		// 답장 보내기
						break;
				}

                // 슬롯 유무에 따라 보내는 함수 선택
				if (m_vSlot.m_pMacro)				
					Msg->SetSendMail(str.c_str(), m_vSlot.m_nItemID, m_vSlot.m_nSelCount, m_nPay);
				else
					Msg->SetSendMail(str.c_str(), -1, 0, -1);
			}            
		}
        // 유저 추가시
        else if( stricmp( szName, "adduser") == 0) {
			// 아이템이 첨부된 상태에서 수신자를 2명이상 추가할 수 없다.
			if( m_vSlot.m_pMacro && KMailSystem::m_RecvNameList.size() >= 1)
			{
				KWindowCollector::MBox( 907, MB_OK);
				return;
			}

			if( !KWindowCollector::Find( "friend_post_Add"))
			{
				KHyperView* pView = ( KHyperView*) KWindowCollector::Load( "friend_post_Add");
				if( pView)
					pView->OnSetType( 1);
			}
		} 
        // 아이템 추가시
        else if( stricmp( szName, "addpost") == 0) {

			// 영문은 레벨 11이상 
			if( KGameSys::ChkCountryCode( KGameSys::ENG) && KMainCharInfo::m_byLevel <= 10)
			{
				KWindowCollector::MBox( 1176, MB_OK);
				//KGameSys::AddInfoMessage( KMsg::Make(897, 21).c_str(), TEXTCOLOR_FAILED);				
				return;
			}


			// 수신자가 2명이상이면 아이템을 추가할 수 없다.
			if( KMailSystem::m_RecvNameList.size() >= 2)
			{
				KWindowCollector::MBox( 906, MB_OK);
				return;		
			}

			SetTexti( "money", 0);	

			if( !KWindowCollector::Find( "friend_post_selectitem"))
				KWindowCollector::Load( "friend_post_selectitem");
		} 
        // 유저 삭제시
        else if( stricmp( szName, "deluser") == 0) {
			if( pList)
			{
				// 수신자명단에서 선택된 사람 삭제
				int nCur = pList->GetCurSel();
				for( KMailSystem::t_RecvName::iterator it = KMailSystem::m_RecvNameList.begin(); it != KMailSystem::m_RecvNameList.end(); ++it)
				{	
					if( nCur==0)
					{
						KMailSystem::m_RecvNameList.erase( it);
						UpdataRecvList();
						return;
					}
					nCur-=1;
				}
			}
			
		} 
        // 아이템 삭제시
        else if( stricmp( szName, "delpost") == 0) {
			SetItemSlot( -1, -1);
		} 
        // 머니 추가시
        else if( stricmp( szName, "setmoney") == 0) {
			View_SelCountNormal::Show( this);
		}
        // 닫기시
        else if( stricmp( szName, "close") == 0) {
			View_SelCountNormal::Show( NULL);	
			OnCancel();
		} 
        // 내부처리
        else KHyperView::OnLink( szName, varParameter);
	}

	void OnSetCount( int nCount)
	{        
        // 아이템에 돈이 있다면
        // 지불할 돈을 설정할 수 없다고 알려준다.
        if (g_bMoney)
        {
            //KWindowCollector::MBox("돈이 이미 아이템에 있습니다.!", MB_OK);
            View_SelCountNormal::Show( NULL);
            g_nPay = 0;
            Close();
            return;
        }
        
        g_nPay = nCount;

		m_nPay = nCount;
		SetText( "money", KCommaSeting::Set( nCount));

		UpdateData();
	}

	void OnMessage( int nType, CControl* pFrom)
	{
		switch( nType)
		{
			case CM_SLOT_CLICK:
				CSlot* pSlot = (CSlot*) pFrom;
				if( pSlot == &m_vSlot)
				{

					// 영문은 레벨 11이상 
					if( KGameSys::ChkCountryCode( KGameSys::ENG) && KMainCharInfo::m_byLevel <= 10)
					{
						KGameSys::AddInfoMessage( KMsg::Make(897, 11).c_str(), TEXTCOLOR_FAILED);				
						return;
					}

					
					// 수신자가 2명이상이면 아이템을 추가할 수 없다.
					if( KMailSystem::m_RecvNameList.size() >= 2)
					{
						KWindowCollector::MBox( 906, MB_OK);
						return;		
					}

					if( !KWindowCollector::Find( "friend_post_selectitem"))
						KWindowCollector::Load( "friend_post_selectitem");

				} break;
		}
	}

	void OnSetType( BYTE byType)
	{
		m_byType = byType;
		switch( byType)
		{
			case NORMAL:
				{
					SetText( "text1", KMsg::Get( 940));

					InsertName();
				} break;
			case REPLY:
				{
					HyperElement::CButton* pButton = NULL;
					pButton = (HyperElement::CButton*) FindElement( "adduser");
					if( pButton) pButton->m_bShow = FALSE;
					pButton = (HyperElement::CButton*) FindElement( "deluser");
					if( pButton) pButton->m_bShow = FALSE;
					pButton = (HyperElement::CButton*) FindElement( "send");
					if( pButton) pButton->SetText( KMsg::Get( 942));

					SetText( "text1", KMsg::Get( 941));

					UpdateData();
				} break;
		}		
	}

	void SetItemSlot( int nIID, int nSelCount)
	{       
		m_nPay = 0;	// 착불금 초기화
		// 슬롯을 초기화 및 설정
		if( nIID == -1 && nSelCount == -1)
		{
			m_vSlot.ClearMacro();
			CSlot& r = m_vSlot;
			r.m_nSelMax = 0;
			r.m_nSelCount = 0;

			// 아이템이 없으면 착불금을 설정할 수 없다.
			HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "setmoney");
			if( pButton) pButton->m_bShow = FALSE;
		}
		else
		{
            // 지불 비용이 존재하면 돈을 소포로 보낼 수 없다.

			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( nIID);
			if( pItemInfo)
			{
				

                // 돈을 아이템으로 등록하려 할때 
                // 이미 지불돈이 들어 있다면 알려준다.
                if (pItemInfo->wIndex == 31 &&
                    g_nPay != 0)
                {
                    Close();
                    //KWindowCollector::MBox("지불할 돈이 이미 있습니다.!", MB_OK);                    
                }
                else
                {
                    m_vSlot.ClearMacro();

				    CSlot& r = m_vSlot;
				    r.SetMacro( KMacro::CMacroBase::MT_ITEM, pItemInfo->wIndex);
				    r.SetInfo( *pItemInfo);
				    r.m_nSelMax = nSelCount;
				    r.m_nSelCount = nSelCount;
                }

				HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "setmoney");

				if( pItemInfo->wIndex == 31)	// 돈은 소포로 보낼수 없게 하기 위해 버튼을 안보한다.
				{
                    g_bMoney = TRUE;
					if( pButton) pButton->m_bShow = FALSE;
				}
				else
				{                    
                    g_bMoney = FALSE;
					if( pButton) pButton->m_bShow = TRUE;
				}				
			}
		}

		UpdateData();
	}

	void AddNameString( LPCTSTR pName)
	{
		// 수신자 사람수 제한(우선은 그냥 30명으로)
		if( KMailSystem::m_RecvNameList.size() > 30)
		{
			KWindowCollector::MBox( 908, MB_OK);
			return;
		}

		HyperElement::CList* pList = (HyperElement::CList*) FindElement( "receive");
		if( pList)
		{
			for( KMailSystem::t_RecvName::iterator it = KMailSystem::m_RecvNameList.begin(); it != KMailSystem::m_RecvNameList.end(); ++it)
			{
				if( !strcmp( (*it).m_strName.c_str(), pName))
				{
					KWindowCollector::MBox( KMsg::Make( 905, pName).c_str(), MB_OK);
					pList->SetCurSel( -1);
					return;
				}
			}
			pList->AddString( pName, TEXTCOLOR_GENERAL);
			pList->OnVScroll( SB_BOTTOM);
			pList->SetCurSel( -1);

			KMailSystem::CRecvName recvname;
			recvname.m_strName = pName;
			KMailSystem::m_RecvNameList.insert( KMailSystem::m_RecvNameList.end(), recvname);
		}

		UpdateData();
	}

	void InsertName()
	{	        
		KMailSystem::m_RecvNameList.clear();
		HyperElement::CList* pList = (HyperElement::CList*) FindElement( "receive");
		if( !pList)
			return;

		KFriendSystem::t_FriendInfo::iterator it;
		for( it = KFriendSystem::m_FriendList.begin(); it != KFriendSystem::m_FriendList.end(); ++it)
		{
			if( (*it).m_bSel)
			{
				KMailSystem::CRecvName recvname;
				recvname.m_strName = (*it).m_strName;
				KMailSystem::m_RecvNameList.insert( KMailSystem::m_RecvNameList.end(), recvname);

				pList->AddString( (*it).m_strName.c_str(), TEXTCOLOR_GENERAL);
			}
			// 수신자 사람수 제한(우선은 그냥 30명으로) 
			if( KMailSystem::m_RecvNameList.size() > 30)
			{
				KWindowCollector::MBox( 908, MB_OK);
				break;
			}
		}

		UpdateData();
	}

	void UpdataRecvList()
	{
		HyperElement::CList* pList = (HyperElement::CList*) FindElement( "receive");
		if( !pList)
			return;

		pList->AllClear();
		pList->SetCurSel( -1);

		for( KMailSystem::t_RecvName::iterator it = KMailSystem::m_RecvNameList.begin(); it != KMailSystem::m_RecvNameList.end(); ++it)
			pList->AddString( (*it).m_strName.c_str(), TEXTCOLOR_GENERAL);
		UpdateData();
	}
END


BEGIN( View_Friend_Post_ADD)
	BYTE m_byType;

	void UpdateData() {	InvalidateRect(); }

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( stricmp( szName, "ok") == 0) {
			ChkName();
		} else if( stricmp( szName, "close") == 0) {
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);
	}

	void OnOK() {	ChkName();	}

	void OnSetType( BYTE byType)
	{
		if( byType == 0)
		{
			SetText( "title", KMsg::Get( 887));
		}
		else if( byType == 1)
		{
			SetText( "title", KMsg::Get( 888));
		}
		m_byType = byType;

		UpdateData();
	}

	void ChkName()
	{
		char buf[ MAX_PATH]={0,};
		GetText( "name", buf, MAX_PATH);
		if( strlen( buf) > 0 )
		{
			switch( m_byType)
			{
				case 0:
					{
						// 친구로 등록 한다.
						if( KFriendSystem::Chk_Friend( buf))
							KWindowCollector::MBox( KMsg::Make( 891, buf).c_str(), MB_OK);	// 이미 등록된 사람
						else if( KFriendSystem::Get_ListSize_Friend() >= 30)
							KWindowCollector::MBox( KMsg::Make( 892, buf).c_str(), MB_OK);	// 등록가능한 인원수 제한에 걸림				
						else if( strlen( buf) > LEN_PLAYERNAME)
							KWindowCollector::MBox( KMsg::Get( 7), MB_OK);					// 글자수					
						else if( !strcmp( CGame_Character::m_Master->m_pCharaterName, buf))
							KWindowCollector::MBox( KMsg::Get( 895), MB_OK);				// 자기자신은 등록 불가능
						else
						{
                            KSocket::WritePacketAutoCrc(C2S_FRD, "bs", FRD_M_INSERT, buf);
							OnCancel();
						}
					} break;
				case 1:
					{
						if( strlen( buf) > LEN_PLAYERNAME)
							KWindowCollector::MBox( KMsg::Get( 7), MB_OK);					// 글자수					
						else if( !strcmp( CGame_Character::m_Master->m_pCharaterName, buf))
							KWindowCollector::MBox( KMsg::Get( 895), MB_OK);				// 자기자신은 등록 불가능
						else
						{
							View_Friend_Post_Send* pView = ( View_Friend_Post_Send*) KWindowCollector::Find( "friend_post_send");
							if( pView)
								pView->AddNameString( buf);							
							OnCancel();
						}
					} break;
			}
		}
	}
END

BEGIN( View_Friend_Post_SelectItem)
	enum {
		BORDER = 1,					//@ 슬롯 간의 간격
		SLOTX = 6,					//@ X 축 슬롯 개수
		SLOTY = 12,
		PAGE = 6,					//@ Y축 슬롯 개수
		OFFSETX = 5,
		OFFSETY = 5,
		SIZE = (SLOTX * SLOTY),
	};

	void OnInit() {	
		const int nSlotSize = LAYOUT_ICON_SIZE + BORDER;
		RECT rcFrame = { m_ptWindow.x + OFFSETX, 
			m_ptWindow.y + OFFSETY, 
			m_ptWindow.x + OFFSETX + nSlotSize  * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
			m_ptWindow.y + OFFSETX + nSlotSize  * PAGE + BORDER};

		m_Frame.m_nCellHeight = nSlotSize;
		m_Frame.m_nPage		= nSlotSize * PAGE;
		m_Frame.m_nFull		= nSlotSize * SLOTY;

		m_Frame.Create( this, &rcFrame);

		for( int i = 0 ; i < SIZE; ++i) {
			m_vSlot[ i].Create( &m_Frame, 
				m_Frame.m_ptWindow.x + nSlotSize * ( i % SLOTX) + BORDER,
				m_Frame.m_ptWindow.y + nSlotSize * ( i / SLOTX) + BORDER,
				CSlot::STOREHOUSE_UP, i
				);
		}

		UpdateData();
	}

	void OnPaint()
	{
		PaintWithDC();
		for( int i=0; i<SIZE; i++)
		{
			if( m_vSlot[i].m_pMacro)
				m_vSlot[i].OnPaint();
		}
	}

	void UpdateData()
	{
		int nDest = 0;
		for( unsigned int i = 0 ; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
		{
			CSlot& r = m_vSlot[ nDest];
			CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
			KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
			if( pItem                               &&
				pItem->m_nBigClass != IC_QUEST      &&
				pItem->m_nSmallClass != ISC_STANDARD&&
				!info.IsWearItem()                  &&
				!(info.wInfo & ITEM_OWN)) {

					r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
					r.SetInfo( info);
					r.m_nSelMax = info.nNum;
					nDest++;
				}
#else
			if( pItem &&
				pItem->m_nBigClass != IC_QUEST &&
				pItem->m_nSmallClass != ISC_STANDARD &&
				!info.IsWearItem() &&
				!(info.byInfo & ITEM_OWN)) {
					r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
					r.SetInfo( info);
					r.m_nSelMax = info.nNum;
					nDest++;
				}
#endif 
			
		}
		InvalidateRect();
	}

	void OnDelete() {}

	void OnMessage( int nMessageID, CControl* pCtrl) {

		if( CM_SLOT_CLICK == nMessageID && pCtrl) {
			View_SelCountSimple::Show( NULL, NULL);

			CSlot* pSlot = ( CSlot*) pCtrl;
			KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;

			if( NULL == pItem)
				return;

			ResetSelection();

			if( pItem && pItem->IsPlural() && pSlot->m_nSelMax > 1)
				View_SelCountSimple::Show( this, pSlot);
			else {
				if( pSlot->GetSelectCount() == 0)
					pSlot->SetSelectCount( 1);
				else
					pSlot->SetSelectCount( 0);
			}
		} else if ( CM_SLOT_SELCOUNT == nMessageID) {
			InvalidateRect();
		}

	}

	void ResetSelection() {
		for( int i = 0; i < SIZE; ++i)
			m_vSlot[ i].SetSelectCount( 0);

		InvalidateRect();
	}

	void OnLButtonDown(POINT pt, WPARAM wParam) {
		KHyperView::OnLButtonDown( pt, wParam);
		View_SelCountSimple::Show( NULL, NULL);
	}

	/**
	 *  아이템 선택 창에서 선택시 실행된다.
	 * \param szName 
	 * \param varParameter 
	 */
	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( stricmp( szName, "ok") == 0) {
			BOOL bSelectItem = FALSE;
			for( int i = 0 ; i < SIZE; ++i) {
				CSlot& r = m_vSlot[ i];
				if( r.GetSelectCount() > 0 && r.m_pMacro)
				{			
                    // 포스트 센트슬롯에 등록!!!
					View_Friend_Post_Send* pView = ( View_Friend_Post_Send*) KWindowCollector::Find( "friend_post_send");
					if( pView)
					{                
						pView->SetItemSlot( r.m_nItemID, r.m_nSelCount);
						bSelectItem = TRUE;
						break;
					}
				}
			}

			if( !bSelectItem)
				return;	

			OnCancel();
		} else if( stricmp( szName, "close") == 0) {
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);
	}

	void OnSetType( BYTE byType) {	InvalidateRect();	}

	CControlEx::CScrollFrame m_Frame;
	CControlEx::CSlot m_vSlot[ SIZE];
END

//--------------------------------------------------------------------------------------------------------------//
// View_Friend_Post_Read - 쪽지 읽기 클래스
//--------------------------------------------------------------------------------------------------------------//
BEGIN( View_Friend_Post_Read)

	BYTE m_byType;	
	int m_sendtime;
	int m_deltime;
	std::string m_strName;
	std::string m_strMsg;
	int m_nPay;
	int m_nIID;
	int m_nIndex;
	CControlEx::CSlot m_vSlot;

	void OnInit()
	{
		CPosition* pctrl1 = (CPosition*) FindElement( "pos1");
		// 아이템을 등록할 슬롯 생성
		m_vSlot.Create( this,
			m_ptWindow.x + pctrl1->m_ptPosition.x,
			m_ptWindow.y + pctrl1->m_ptPosition.y,
			CSlot::TRADE_MYSLOT, 0);

		HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "payment");
		if( pButton) pButton->m_bShow = FALSE;
		pButton = (HyperElement::CButton*) FindElement( "getitem");
		if( pButton) pButton->m_bShow = FALSE;
		pButton = (HyperElement::CButton*) FindElement( "return");
		if( pButton) pButton->m_bShow = FALSE;
	}

	void UpdateData() {	InvalidateRect(); }

	void OnPaint()
	{
		PaintWithDC();

		if( m_vSlot.m_pMacro)
			m_vSlot.OnPaint();	
	}

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( stricmp( szName, "getitem") == 0) {
			// 아이템 가져오기
			OpenMsgBox( 2);
		} else if( stricmp( szName, "payment") == 0) {
			// 지불
			OpenMsgBox( 3);
		} else if( stricmp( szName, "reply") == 0) {
			// 답장
			View_Friend_Post_Send* pView = ( View_Friend_Post_Send*) KWindowCollector::Find( "friend_post_send");
			if( !pView)	
				pView = ( View_Friend_Post_Send*) KWindowCollector::Load( "friend_post_send");
	
			if( pView)
			{
				pView->OnSetType( 1);
				pView->AddNameString( m_strName.c_str());
			}
			OnCancel();
		} 
		else if( stricmp( szName, "return") == 0) {
			// 반송
			OpenMsgBox( 5);
		} else if( stricmp( szName, "del") == 0) {
			// 삭제
			if( m_byType != MAIL_T_NOTICE && m_byType != MAIL_T_GENERAL)
			{
				KWindowCollector::MBox( 959, MB_OK);
				return;
			}
			OpenMsgBox( 6);
		} else if( stricmp( szName, "close") == 0) {
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);
	}

	char* ProcessPacket( char* p)
	{	
		int nMID=0;
		BYTE byMType=0;
		int nIID=0;
		WORD wLen=0;
		char Msg[512]={0,};
		
		p = ReadPacket( p, "dbdw", &nMID, &byMType, &nIID, &wLen);
		p = ReadPacket( p, "m", &Msg, wLen);
		
		if( nIID)
		{
			// 개수가 한개인 아이템
			KMainCharInfo::m_vItemInfoTmp.clear();

			CItemInfo info;

			info.nIID = nIID;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
            p = ReadPacket( p, "wbddbbbbbbbbbbb",		
				&info.wIndex,				
				&info.byPrefix,
				&info.wInfo,
				&info.nNum,
				&info.byMaxEnd,
				&info.byCurEnd,
				&info.bySetGem,
				&info.byXAttack,
				&info.byXMagic,
				&info.byXDefense,
				&info.byXHit,
				&info.byXDodge,
				&info.byProtectNum,
				&info.byWeaponLevel,
				&info.byCorrectionAddNum);
#else

            p = ReadPacket( p, "wbbdbbbbbbbbbbb",								
				&info.wIndex,				
				&info.byPrefix,
				&info.byInfo,
				&info.nNum,
				&info.byMaxEnd,
				&info.byCurEnd,
				&info.bySetGem,
				&info.byXAttack,
				&info.byXMagic,
				&info.byXDefense,
				&info.byXHit,
				&info.byXDodge,
				&info.byProtectNum,
				&info.byWeaponLevel,
				&info.byCorrectionAddNum);
#endif
			
			KMainCharInfo::m_vItemInfoTmp.push_back( info);

			KMacro::CItem* pItem = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);			
			if( !pItem)
				return p;

			m_vSlot.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
			m_vSlot.SetInfo( info);
			m_vSlot.SetSelectCount( 0);
		}
		else if( KMailSystem::ChkParcelMail( nMID))
		{
			// 개수가 여러개인 아이템
			CItemInfo info;
			info.wIndex = KMailSystem::GetItemIndex( nMID);
			info.nNum = KMailSystem::GetItemNum( nMID);

			KMainCharInfo::m_vItemInfoTmp.clear();
			KMainCharInfo::m_vItemInfoTmp.push_back( info);

			KMacro::CItem* pItem = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);			
			if( !pItem)
				return p;

			m_vSlot.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
			m_vSlot.SetInfo( info);
			m_vSlot.SetSelectCount( 0);
		}

		m_nIndex = nMID;
		m_byType = byMType;

		SetText( "contents", Msg);

		SetMailInfo();
		KMailSystem::ChangeState_Mail( nMID);

		return p;
	}

	void OnSetType( BYTE byType) { 	UpdateData(); }

	void SetItemSlot( int nIID, int nSelCount)
	{
		// 슬롯을 초기화 및 설정
		if( nIID == -1 && nSelCount == -1)
		{
			m_vSlot.ClearMacro();
			CSlot& r = m_vSlot;
			r.m_nSelMax = 0;
			r.m_nSelCount = 0;
		}
		else
		{
			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( nIID);
			if( pItemInfo)
			{
				m_vSlot.ClearMacro();
				CSlot& r = m_vSlot;
				r.SetMacro( KMacro::CMacroBase::MT_ITEM, pItemInfo->wIndex);
				r.SetInfo( *pItemInfo);
				r.m_nSelMax = nSelCount;
				r.m_nSelCount = nSelCount;
			}
		}
		UpdateData();
	}
		 
	void SetMailIndex( int nIndex) { m_nIndex = nIndex;	}

	void ClearSlot_Pay()
	{
		SetItemSlot( -1, -1);
		m_nPay = 0;
		SetText( "msg", " ");
	}

	void SetMailInfo()
	{		
		BOOL bFlag=FALSE;		
		for( KMailSystem::t_Mailinfo::iterator it = KMailSystem::m_MailList.begin(); it != KMailSystem::m_MailList.end(); ++it)
		{
			if( (*it).m_nIndex == m_nIndex)
			{				
				m_byType = (*it).m_byType;
				m_strName = (*it).m_strSName;
				m_nPay = (*it).m_nPay;
				m_nIID = (*it).m_nIID;
				// 읽지 않은 편지는 삭제(반송)시간을 조절해준다.
				if( (*it).m_byStatus == 0)
				{
					time_t Now;
					time( &Now);
					struct tm *NTime = localtime( &Now);
					NTime->tm_hour += 1;
					Now = mktime( NTime);
					(*it).m_dwDelTime = m_deltime = Now;
				}
				else
					m_deltime = (*it).m_dwDelTime;

				m_sendtime = (*it).m_dwSendTime;
				
				bFlag = TRUE;
				break;
			}			
		}

		// 일치하는 메일이 없으면...
		if( !bFlag)
			return;

		HyperElement::CButton* pButton = NULL;
		int ntypeMsg;
		DWORD dwTypeColor;
		BOOL bShowReturnButton = TRUE;
		switch( m_byType)
		{
			case MAIL_T_NOTICE:
				{
					ntypeMsg = 918;
					dwTypeColor = KMailSystem::TYPECOLOR01;
					bShowReturnButton = FALSE;
				} break;
			case MAIL_T_GENERAL:
				{
					ntypeMsg = 914;
					dwTypeColor = KMailSystem::TYPECOLOR01;
					bShowReturnButton = FALSE;
				} break;
			case MAIL_T_PARCEL:	// 소포
				{

					// 착불금이 없으면 그냥 선물이다
					if( m_nPay <= 0)
						ntypeMsg = 916;
					else
						ntypeMsg = 915;
					dwTypeColor = KMailSystem::TYPECOLOR01;
				} break;
			case MAIL_T_PAY:
				{
					ntypeMsg = 973;
					dwTypeColor = KMailSystem::TYPECOLOR01;
					bShowReturnButton = FALSE;
				} break;
			case MAIL_T_RETURN:
				{
					ntypeMsg = 917;
					dwTypeColor = KMailSystem::TYPECOLOR01;
					bShowReturnButton = FALSE;
				} break;

		}

		pButton = (HyperElement::CButton*) FindElement( "return");
		if( pButton) pButton->m_bShow = bShowReturnButton;

		// 첨부된 아이템이 있으면 아이템 받기 버튼 활성
		if( m_byType != MAIL_T_NOTICE && m_byType != MAIL_T_GENERAL)
		{
			pButton = (HyperElement::CButton*) FindElement( "getitem");
			if( pButton) pButton->m_bShow = TRUE;
		}
		if( m_vSlot.m_pMacro == NULL)
		{
			pButton = (HyperElement::CButton*) FindElement( "getitem");
			if( pButton) pButton->m_bShow = FALSE;
		}

		HyperElement::CLabel* pLabel= (HyperElement::CLabel*) FindElement( "type");
		if( pLabel)
			pLabel->m_nColor = dwTypeColor;

		SetText( "type", KMsg::Get( ntypeMsg));

		SetText( "name", m_strName.c_str());

		// 보낸 날짜
		time_t Send=m_sendtime;
		struct tm *STime = localtime( &Send);
        SetText( "sendtime", KMsg::Make( 932, 1900+STime->tm_year, STime->tm_mon+1, STime->tm_mday, STime->tm_hour+9, STime->tm_min).c_str());

		// 현제 시간
		time_t Now;
		time( &Now);
		struct tm *NTime = localtime( &Now);
		BYTE NMon = NTime->tm_mon;
		BYTE NDay = NTime->tm_mday;
		BYTE NHour = NTime->tm_hour;
		BYTE NMin = NTime->tm_min;

		// 삭제시간
		time_t End=m_deltime;		
		struct tm *ETime = localtime( &End);
		BYTE EMon = ETime->tm_mon;
		BYTE EDay = ETime->tm_mday;
		BYTE EHour = ETime->tm_hour;
		BYTE EMin = ETime->tm_min;
		
		// 반송은 삭제시간이 없음
		if( m_byType != MAIL_T_RETURN && m_byType != MAIL_T_PAY)
		{
			switch( m_byType)
			{
				case MAIL_T_NOTICE:
				case MAIL_T_GENERAL:
					{
						if( EMon - NMon >= 1)
							EDay += (EMon - NMon)*30;
						else if( EDay - NDay >= 2)
							SetText( "deltime", KMsg::Make( 933, EDay - NDay).c_str());
						else if( EDay - NDay == 1 && EHour - NHour >= 0)
							SetText( "deltime", KMsg::Make( 933, EDay - NDay).c_str());

						else if( EDay - NDay == 1 && EHour - NHour < 0)
							SetText( "deltime", KMsg::Make( 934, (24+EHour) - NHour).c_str());
						else if ( EDay - NDay <= 0 && EHour - NHour > 0 && EMin - NMin >= 0)
							SetText( "deltime", KMsg::Make( 934, EHour - NHour).c_str());
						else if ( EDay - NDay <= 0 && EHour - NHour == 1 && EMin - NMin < 0)
							SetText( "deltime", KMsg::Make( 935, (60+EMin) - NMin).c_str());
						else if ( EDay - NDay <= 0 && EHour - NHour <= 0 && EMin - NMin > 0)
							SetText( "deltime", KMsg::Make( 935, EMin - NMin).c_str());
					} break;
				case MAIL_T_PARCEL:
				case MAIL_T_PAY:
					{
						if( EMon - NMon >= 1)
							EDay += (EMon - NMon)*30;
						else if( EDay - NDay >= 2)
							SetText( "deltime", KMsg::Make( 1074, EDay - NDay).c_str());
						else if( EDay - NDay == 1 && EHour - NHour >= 0)
							SetText( "deltime", KMsg::Make( 1074, EDay - NDay).c_str());

						else if( EDay - NDay == 1 && EHour - NHour < 0)
							SetText( "deltime", KMsg::Make( 1075, (24+EHour) - NHour).c_str());
						else if ( EDay - NDay <= 0 && EHour - NHour > 0 && EMin - NMin >= 0)
							SetText( "deltime", KMsg::Make( 1075, EHour - NHour).c_str());
						else if ( EDay - NDay <= 0 && EHour - NHour == 1 && EMin - NMin < 0)
							SetText( "deltime", KMsg::Make( 1076, (60+EMin) - NMin).c_str());
						else if ( EDay - NDay <= 0 && EHour - NHour <= 0 && EMin - NMin > 0)
							SetText( "deltime", KMsg::Make( 1076, EMin - NMin).c_str());
					} break;
			}
		}

		if( m_nPay > 0)
			SetText( "msg", KMsg::Make( 936, KCommaSeting::Set( m_nPay)).c_str());

		UpdateData();		
	}

	void OpenMsgBox( BYTE byType)
	{
		View_Friend_Post_Msg* pView = ( View_Friend_Post_Msg*) KWindowCollector::Find( "friend_post_msg");
		if( !pView)	
			pView = ( View_Friend_Post_Msg*) KWindowCollector::Load( "friend_post_msg");	
		if( pView)
		{
			pView->OnSetType( byType);

			switch( byType)
			{
				case 2:
					pView->GetItem( m_nIndex, m_nPay);	// 아이템 받기
					break;			
				case 5:				
					pView->Return( m_nIndex);	// 반송
					break;
				case 6:
					pView->Delete( m_nIndex);	// 삭제
					break;	
			}
		}
	}
END

 //--------------------------------------------------------------------------------------------------------------//
 // View_Friend_Post_Keep - 쪽지 보관함 뷰 클래스
 //--------------------------------------------------------------------------------------------------------------//
BEGIN( View_Friend_Post_Keep)	
	int	  m_nCur;	

	void OnInit()
	{
        // #test10 3초 동안 열지 못하는것 막음  

		// 받은 쪽지 가져오기
		if( GetTickCount() - KGameSys::m_nMailListUpdateTime > 3000)
		{
            KMailSystem::RequestMailList();
			KGameSys::m_nMailListUpdateTime = GetTickCount();
		}		
        // #test10 3초 동안 열지 못하는것 막음  
		else
		{
			KWindowCollector::MBox( 976, MB_OK);
			Close();
			return;
		}
		m_nCur = -1;
		
		KMailSystem::ClearMailList();
		UpdateMailList();
	}
	
	void OnCancel() { Close(); }

	void OnDelete()	{}

	void UpdateData() {	InvalidateRect(); }

	void OnLink( LPCSTR szName, lisp::var varParameter) {
		if( stricmp( szName, "num") == 0) {
		} else if( stricmp( szName, "type") == 0) {
			KMailSystem::SortMail( 0);
			UpdateMailList();
		} else if( stricmp( szName, "name") == 0) {
			KMailSystem::SortMail( 1);
			UpdateMailList();
		} else if( stricmp( szName, "date") == 0) {
			KMailSystem::SortMail( 2);
			UpdateMailList();
		} else if( stricmp( szName, "read") == 0) {
			OpenReadMailWindow();
		} else if( stricmp( szName, "refresh") == 0) {
			// 받은 쪽지 가져오기
            // #test10 3초 동안 열지 못하는것 막음  
			if( GetTickCount() - KGameSys::m_nMailListUpdateTime > 3000)
			{
                KMailSystem::ClearMailList();
                KMailSystem::RequestMailList();
				KGameSys::m_nMailListUpdateTime = GetTickCount();
			}	
			else
			{
				KWindowCollector::MBox( 976, MB_OK);				
				return;
			}
		} else if( stricmp( szName, "close") == 0) {
			OnCancel();
		} else KHyperView::OnLink( szName, varParameter);
	}

	void OnMessage( int nType, CControl* pFrom){	
		switch( nType)
		{
			case CM_LIST_CLICK:
			case CM_LIST_SELCHANGE:
				{
					CListBox* pListBox = ( CListBox*) pFrom;
					HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
					HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");
					HyperElement::CList* pkList02 = (HyperElement::CList*) FindElement( "list02");
					HyperElement::CList* pkList03 = (HyperElement::CList*) FindElement( "list03");
					if( pListBox && pkList00 && pkList01 && pkList02 && pkList03)
					{
						m_nCur = pListBox->GetCurSel();

						// 리스트 선택
						pkList00->SetCurSel( m_nCur);
						pkList01->SetCurSel( m_nCur);
						pkList02->SetCurSel( m_nCur);
						pkList03->SetCurSel( m_nCur);						
					}
				} break;
			case CM_LIST_DBCLICK:
				{
					CListBox* pListBox = ( CListBox*) pFrom;
					HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
					HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");
					HyperElement::CList* pkList02 = (HyperElement::CList*) FindElement( "list02");
					HyperElement::CList* pkList03 = (HyperElement::CList*) FindElement( "list03");
					if( pListBox && pkList00 && pkList01 && pkList02 && pkList03)
					{
						m_nCur = pListBox->GetCurSel();

						// 리스트 선택
						pkList00->SetCurSel( m_nCur);
						pkList01->SetCurSel( m_nCur);
						pkList02->SetCurSel( m_nCur);
						pkList03->SetCurSel( m_nCur);

						if( m_nCur >= 0)
							OpenReadMailWindow();			
					}
				} break;				 
			case CM_SCROLL_MOVE:
				{
					HyperElement::CList* pList = (HyperElement::CList*) FindElement( "list03");
					if( pList)
					{
						int nScrollPos = pList->m_listbox.GetScrollPos();

						pList = (HyperElement::CList*) FindElement( "list00");
						pList->m_listbox.SetScrollPos( nScrollPos);
						pList = (HyperElement::CList*) FindElement( "list01");
						pList->m_listbox.SetScrollPos( nScrollPos);
						pList = (HyperElement::CList*) FindElement( "list02");
						pList->m_listbox.SetScrollPos( nScrollPos);
					}
				} break;
		}

		UpdateData();
	}

	char* ProcessPacket( char* p) {	 return p; }

	void UpdateMailList()
	{
		HyperElement::CList* pList00 = (HyperElement::CList*) FindElement( "list00");
		HyperElement::CList* pList01 = (HyperElement::CList*) FindElement( "list01");
		HyperElement::CList* pList02 = (HyperElement::CList*) FindElement( "list02");
		HyperElement::CList* pList03 = (HyperElement::CList*) FindElement( "list03");
		if( pList00 && pList01 && pList02 && pList03)
		{				
			pList00->SetCurSel(-1);
			pList01->SetCurSel(-1);
			pList02->SetCurSel(-1);
			pList03->SetCurSel(-1);

			pList00->AllClear();
			pList01->AllClear();
			pList02->AllClear();
			pList03->AllClear();
						
			int nCount=1;
			for( KMailSystem::t_Mailinfo::iterator it = KMailSystem::m_MailList.begin(); it != KMailSystem::m_MailList.end(); ++it)
			{
				DWORD dwColor = TEXTCOLOR_GENERAL;
				int nMsg;			 

				// 쪽지의 종류 확인
				switch( (*it).m_byType)
				{
					case MAIL_T_GENERAL:	nMsg = 914;	break;
					case MAIL_T_PARCEL:
						{
							if( (*it).m_nPay <= 0)
								nMsg = 916;
							else
								nMsg = 915;
						} break;
					case MAIL_T_PAY:		nMsg = 973;	break;
					case MAIL_T_RETURN:		nMsg = 917;	break;
					case MAIL_T_NOTICE:		nMsg = 918;	break;
				}

				// 현제 시간
				time_t Now;
				time( &Now);
				struct tm *NTime = localtime( &Now);
				BYTE NMon = NTime->tm_mon;
				BYTE NDay = NTime->tm_mday;
				BYTE NHour = NTime->tm_hour;
				BYTE NMin = NTime->tm_min;

				// 삭제시간
				time_t End=(*it).m_dwDelTime;		
				struct tm *ETime = localtime( &End);
				BYTE EMon = ETime->tm_mon;
				BYTE EDay = ETime->tm_mday;
				BYTE EHour = ETime->tm_hour;
				BYTE EMin = ETime->tm_min;

				if( (*it).m_byType != MAIL_T_RETURN && (*it).m_byType != MAIL_T_PAY)
				{
					if( EMon - NMon >= 1)
						EDay += (EMon - NMon)*30;
						
					if( ( EDay - NDay == 0) || ( ( EDay - NDay == 1) && EHour - NHour <= 0))
					{
						if( (*it).m_byType == MAIL_T_PARCEL)					
							dwColor = RGB( 150,150,150);					
						else					
							dwColor = RGB( 170, 0, 0);					
					}	
				}

				pList00->AddString( KCommaSeting::Set(nCount), dwColor);
				pList01->AddString( KMsg::Get( nMsg), dwColor);
				pList02->AddString( (*it).m_strSName.c_str(), dwColor);

				time_t t = (*it).m_dwSendTime;
				struct tm *Time = localtime( &t);
                pList03->AddString( KMsg::Make( 932, 1900+Time->tm_year, Time->tm_mon+1, Time->tm_mday, Time->tm_hour+9, Time->tm_min).c_str(), dwColor);
				nCount++;
			}
		}
		UpdateData();
	}

	void OpenReadMailWindow()
	{
		if( m_nCur != -1)
		{
			View_Friend_Post_Read* pView = ( View_Friend_Post_Read*) KWindowCollector::Find( "friend_post_read");
			if( !pView)
				pView = ( View_Friend_Post_Read*) KWindowCollector::Load( "friend_post_read");

			if( pView)
			{
				int nCount=0;
				for( KMailSystem::t_Mailinfo::iterator it = KMailSystem::m_MailList.begin(); it != KMailSystem::m_MailList.end(); ++it)
				{
					if( nCount == m_nCur)
					{
                        KSocket::WritePacketAutoCrc(C2S_MAIL, "bd", MAIL_M_GETMSG, (*it).m_nIndex);
						break;
					}					
					nCount++;
				}				
			}
			m_nCur = -1;
		}
	}
END


BEGIN( View_Charsel_Info)
	enum { MAXCOUNT = 5};



	void PositionForViewport()
	{
		POINT pos;
		pos.x = 5;
		pos.y = KWindowCollector::GetViewHeight() -m_sizeWindow.cy;
		OnMove( pos);
	}

	void OnInit()
	{
		KCamera::SetCameraAnimation( 0);

		PositionForViewport();

		KWindowCollector::CloseAll();

		KGameSys::InitMoveLock();

		SetCameraIndex();

		m_nOldSel = m_nSel = 2;

		m_bStartCharAni = FALSE;
		m_byChkFade = 0;
		m_bDisabled = TRUE;

		// 로그인에만 IN,OUT을 한다
		if( CharSelSystem::m_bLogin)
		{				
			m_bFadeIn = TRUE;
			CharSelSystem::m_bLogin = FALSE;
		}
		else
		{
			KGameSys::LoginEffect( FALSE);
			SetCharPosition();
			m_bFadeIn = FALSE;
			XSoundSystem::StopMusic();
			XSoundSystem::PlayMusic("bgm001");

			// 중국 유료화 관련
			if( KGameSys::ChkCountryCode( KGameSys::CHI) && KGameSys::m_dwSystem & ( 1 << SYS_BILLING))
			{
				if( !KWindowCollector::Find( "billinginfo"))
					KWindowCollector::Load( "billinginfo");
			}
			if( !KWindowCollector::Find( "charsel_create"))
				KWindowCollector::Load( "charsel_create");

            // 삭제 창을 연다.
			if( !KWindowCollector::Find( "charsel_delete"))
				KWindowCollector::Load( "charsel_delete");

            // 삭제된 사람이 없다면 복구 창을 닫는다.
			if (CharDelSystem::m_numDeletedCharInfo == 0)
			{
				KHyperView *hv = (KHyperView *)KWindowCollector::Find("charsel_delete");
				if (hv)
					hv->Destroy();
			}
			if( !KWindowCollector::Find( "charsel_select"))
				KWindowCollector::Load( "charsel_select");			
			
			m_byChkFade = 2;
			m_bDisabled = FALSE;
		}		
	}

	void UpdateData()	{ InvalidateRect();	}

	void OnOK()
	{		
		GameStart();
	}

	void OnCancel()
	{
		DestroyCreatures();
		KWindowCollector::CloseAll();
		KWindowCollector::Load( "login");
	}

	void Close()
	{
		KHyperView::Close();
	}

	void OnSelJob()
	{
		if( m_nSel == -1) {
			SetText( "name", "");
			SetText( "0", "");
			SetText( "1", "");
			SetText( "2", "");
			SetText( "3", "");
			SetText( "4", "");
		} else {
			SetSelInfo();
		
			int nIndex = GetCharIndex();
			KCamera::SetCameraState( KCamera::CAMERA_CHARSEL_VIEW_ALL, CharSelSystem::m_vInfo[ nIndex].nPID);
			KCamera::SetCameraAnimation( GetCharSelCameraIndex());
		}
	}

    // 현재 선택된 정보를 나열한다.
	void SetSelInfo()
	{
		char buf[ MAX_PATH]={0,};
		int nIndex = GetCharIndex();
//		sprintf( buf, "%s LV%d", CharSelSystem::m_vInfo[ nIndex].name.c_str(), CharSelSystem::m_vInfo[ nIndex].byLevel);
		sprintf( buf, "%s", CharSelSystem::m_vInfo[ nIndex].name.c_str());

		SetText( "name", buf);
	
		sprintf( buf, "LV%d", CharSelSystem::m_vInfo[ nIndex].byLevel);

		// sea 20061016 추가 서버 통합으로 인해서
		SetText( "5", buf);
        SetTexti( "0", CharSelSystem::m_vInfo[ nIndex].byStr);
        SetTexti( "1", CharSelSystem::m_vInfo[ nIndex].byHth);
        SetTexti( "2", CharSelSystem::m_vInfo[ nIndex].byInt);
        SetTexti( "3", CharSelSystem::m_vInfo[ nIndex].byWis);
        SetTexti( "4", CharSelSystem::m_vInfo[ nIndex].byDex);
	}


	void OnCharSel( int id)	{	return; }

	void LoadPlayer( int dest)
	{
		KMainCharInfo::m_nPID = CharSelSystem::m_vInfo[ dest].nPID;
		KMainCharInfo::m_szName = CharSelSystem::m_vInfo[ dest].name;

		KMainCharInfo::m_byJob = CharSelSystem::m_vInfo[ dest].byJob;
		KMainCharInfo::m_byLevel = CharSelSystem::m_vInfo[ dest].byLevel;
		KMainCharInfo::m_nGID = CharSelSystem::m_vInfo[ dest].nGID;
		KMainCharInfo::m_byFace = CharSelSystem::m_vInfo[ dest].byFace;
		KMainCharInfo::m_byHair = CharSelSystem::m_vInfo[ dest].byHair;
		
		KWindowCollector::CloseAll();		
		KWindowCollector::Load( "loading");	
	}

	void SetCharPosition()
	{
		if( CharSelSystem::m_nCount == 0)
		{
			KWindowCollector::CloseAll();
			KWindowCollector::Load( "chargen");			
			return;
		}

		for( int i = 0 ; i < CharSelSystem::m_nCount; ++i)
		{
			D3DXVECTOR3 vCenter(ToClient( 150, 0), 3010, ToClient( 153, 0));
			D3DXVECTOR3 vPos;

			switch (i)
			{
				case 0:					
					vPos = D3DXVECTOR3(182.14f, 3030.27f, 191.303f);
					break;
				case 1:
					vPos = D3DXVECTOR3(150, 3022.27f, 203);
					break;
				case 2:
					vPos = D3DXVECTOR3(199.241f, 3022.27f, 161.683f);
					break;
				case 3:
					vPos = D3DXVECTOR3(111.433f, 3022.27f, 198.963f);
					break;
				case 4:
					vPos = D3DXVECTOR3(201.965f, 3022.27f, 123.000f);
					break;
			}	

			if( i == 0)
			{
				HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
				XSystem::SetCenter( vPos);
				KCamera::SetCameraState( KCamera::CAMERA_CHARSEL_VIEW_ALL, CharSelSystem::m_vInfo[ i].nPID);
				XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;
				XSystem::WaitLoading();
				SetCursor(hCursor);
			}

			vPos.y = XEngine::GetFloor( vPos.x, vPos.z);
			
			CGameTarget * pTarget = CGame_Character::FindCharacter( CharSelSystem::m_vInfo[ i].nPID);
			if( pTarget)
			{
				pTarget->m_vPosi = vPos;
				pTarget->m_Rotate = CGame_Character::CalcRotateYaw(vPos, vCenter);
				pTarget->ModelPosition();
			}
		}
		SetSelInfo();

#ifdef _DEBUG
		static bool first = true;
		if( first)
		{
			int nAutoLogin = GetPrivateProfileInt( "login", "autologin", 0, "./debug.ini");
			if( nAutoLogin && CharSelSystem::m_nCount != 0)
			{
				int player = GetPrivateProfileInt( "login", "player", -1, "./debug.ini");
				if( player != -1 && player < CharSelSystem::m_nCount)
				{
					LoadPlayer( player);
				}
			}
			first = false;
		}
#endif		
	}

	void CreateChar()
	{
		int nMaxChar = 5;

		if( KGameSys::ChkCountryCode( KGameSys::ENG) || KGameSys::ChkCountryCode( KGameSys::CHI))
			nMaxChar = 3;
		

		if( CharSelSystem::m_nCount < nMaxChar) {
			KWindowCollector::CloseAll();
			KWindowCollector::Load( "chargen"); // DEF_THIEF_DIOB_081002
		} else {
			KWindowCollector::MBox( 21, MB_OK);
		}		
	}

	void DeleteChar()
	{
		int nIndex = GetCharIndex();
		if( -1 < nIndex && nIndex < CharSelSystem::m_nCount){
			KWindowCollector::MBox( 105, MB_YESNO, KWindowCollector::ACTION_DELETECHAR, CharSelSystem::m_vInfo[ nIndex].nPID);
		}	
	}

	void GameStart()
	{		
		if( KCamera::IsCameraAnimation())
			return;

		WRITELOG( "View_Charsel::OnOK\n");
		int nIndex = GetCharIndex();
		if( -1 < nIndex && nIndex < CharSelSystem::m_nCount){
			if( !m_bStartCharAni)
			{
				GameStartCharAni();
				g_fxEntityManager.AddFxToTarget("Ch_Se", CharSelSystem::m_vInfo[ nIndex].nPID);
			} 
		} else {
			KWindowCollector::MBox( 1, MB_OK);
		}
	}

	void SelectChar( BYTE byFlag)
	{
		if( KCamera::IsCameraAnimation() || m_bStartCharAni)
			return;

		switch( byFlag)
		{
            // 왼쪽 이동
			case 0:
				{
					m_nSel--;
					int nIndex = GetCharIndex();
					if( nIndex < 0)
					{
						m_nSel++;
						return;
					}					
					CGameUser* pUser = (CGameUser*)CGame_Character::FindCharacter( CharSelSystem::m_vInfo[ nIndex].nPID);
					if( pUser == NULL)
					{
						m_nSel++;
						return;
					}
				} break;
            // 오른쪽 이동
			case 1:
				{
					m_nSel++;
					int nIndex = GetCharIndex();
					if( nIndex < 0)
					{
						m_nSel--;
						return;
					}
					
					CGameUser* pUser = (CGameUser*)CGame_Character::FindCharacter( CharSelSystem::m_vInfo[ nIndex].nPID);
					if( pUser == NULL)
					{
						m_nSel--;
						return;
					}
				} break;				
		}

		OnSelJob();
	}

	void GameStartCharAni()
	{	
		for( int i = 0; i < CharSelSystem::m_nCount; ++i)
		{
			CGameUser* pUser = (CGameUser*)CGame_Character::FindCharacter( CharSelSystem::m_vInfo[ i].nPID);
			int nIndex = GetCharIndex();
			if( pUser && i == nIndex)
			{				
				if( pUser->m_JobNo == PC_MAGE)
					pUser->ModelChange( 7, 5);
				else if( pUser->m_JobNo == PC_ARCHER)
					pUser->ModelChange( 7, 11);
				else if( pUser->m_JobNo == PC_KNIGHT)
					pUser->ModelChange( 7, 32);
				
			//	KCamera::SetCameraAnimation( GetCharStartCameraIndex());
				m_bStartCharAni = TRUE;
				m_nStartAniTime = GetTickCount();
				break;
			}
		}
	}

	void OnPaint()
	{
		switch( m_byChkFade)
		{
			case 0:
				{
					m_fStartTime = g_fCurrentTime;
					m_fEndTime = 1.0f + m_fStartTime;
					m_byChkFade =1;

					if( m_bFadeIn == TRUE)
						KCamera::SetCameraAnimation( 225);
				} break;
			case 1:
				{
					BYTE bAlpha;
					float fValue;

					if ( m_fEndTime > g_fCurrentTime )
						fValue = (m_fEndTime - g_fCurrentTime) / (m_fEndTime - m_fStartTime);
					else
						fValue = 0;

					if( m_bFadeIn)
					{
						// fade in
						bAlpha = (BYTE)((1.0 - fValue) * 255);
						if( fValue == 0)
						{
							m_fStartTime = g_fCurrentTime;
							m_fEndTime = 1.2f + m_fStartTime;
							m_bFadeIn = FALSE;

							KGameSys::LoginEffect( FALSE);
							KCamera::SetCameraAnimation(0);
							SetCharPosition();
						}
					}
					else
					{
						// fade out
						bAlpha = (BYTE) (fValue * 255);

						if( fValue == 0)
						{			
							// 중국 유료화 관련
							if( KGameSys::ChkCountryCode( KGameSys::CHI) && KGameSys::m_dwSystem & ( 1 << SYS_BILLING))
							{
								if( !KWindowCollector::Find( "billinginfo"))
									KWindowCollector::Load( "billinginfo");
							}
							if( !KWindowCollector::Find( "charsel_create"))
								KWindowCollector::Load( "charsel_create");

                            // 삭제 창을 연다.
							if( !KWindowCollector::Find( "charsel_delete"))
								KWindowCollector::Load( "charsel_delete");

                            // 삭제된 사람이 없다면 복구 창을 닫는다.
							if (CharDelSystem::m_numDeletedCharInfo == 0)
							{
								KHyperView *hv = (KHyperView *)KWindowCollector::Find("charsel_delete");
								if (hv)
									hv->Destroy();
							}

							if( !KWindowCollector::Find( "charsel_select"))
								KWindowCollector::Load( "charsel_select");							
							
							m_byChkFade = 2;
							m_bDisabled = FALSE;
						}
					}

					FillRectWithD3D( 
						0, 
						0, 
						( float) KWindowCollector::GetViewWidth(), 
						( float) KWindowCollector::GetViewHeight(),
						D3DCOLOR_RGBA( 0, 0, 0, bAlpha));
				} break;
		}

		if( m_byChkFade != 1)
        {
			PaintWithDC();
        }

		// 캐릭터 선택 후 애니메이션 시작
		if( m_bStartCharAni)
		{
			if( GetTickCount() - m_nStartAniTime > 1500)
			{
				m_bStartCharAni = FALSE;
				int nIndex = GetCharIndex();	// 몇번째 캐릭터가 선택 되었는지 확인
				LoadPlayer( nIndex);				
			}
		}
	}


	void SetCameraIndex()
	{
		m_nCameraList[0].nSelIndex[0] = 222;	// 왼쪽(1)->왼쪽(2)
		m_nCameraList[0].nSelIndex[1] = 222;	// 왼쪽(1)->왼쪽(2)
		m_nCameraList[0].nStartIndex = 224;

		m_nCameraList[1].nSelIndex[0] = 223;	// 중앙->왼쪽(1)
		m_nCameraList[1].nSelIndex[1] = 219;	// 왼쪽(2)->왼쪽(1)
		m_nCameraList[1].nStartIndex = 221;

		m_nCameraList[2].nSelIndex[0] = 220;	// 왼쪽(1)->중앙
		m_nCameraList[2].nSelIndex[1] = 214;	// 오른쪽(1)->중앙
		m_nCameraList[2].nStartIndex = 212;

		m_nCameraList[3].nSelIndex[0] = 213;	// 중앙->오른쪽(1)
		m_nCameraList[3].nSelIndex[1] = 217;	// 오른쪽(2)->오른쪽(1)
		m_nCameraList[3].nStartIndex = 215;

		m_nCameraList[4].nSelIndex[0] = 216;	// 오른쪽(1)->오른쪽(2)
		m_nCameraList[4].nSelIndex[1] = 216;	// 오른쪽(1)->오른쪽(2)
		m_nCameraList[4].nStartIndex = 218;


		m_byCharPos[0] = 4;
		m_byCharPos[1] = 2;
		m_byCharPos[2] = 0;
		m_byCharPos[3] = 1;
		m_byCharPos[4] = 3;
	}


	int GetCharSelCameraIndex()
	{		
		int n=0;
		if( m_nOldSel < m_nSel)		n = 0;
		else						n = 1;
		m_nOldSel = m_nSel;		
		return m_nCameraList[m_nSel].nSelIndex[n];
	}


	int GetCharStartCameraIndex()
	{
		return m_nCameraList[m_nSel].nStartIndex;
	}

	int GetCharIndex()
	{
		if( m_nSel < 0)
			return -1;

		if( m_nSel >= MAXCOUNT)
			return -1;

		return m_byCharPos[ m_nSel];
	}

	typedef struct
	{
		int nSelIndex[2];
		int nStartIndex;
	} t_CameraIndex;

	int m_nSel;
	int m_nOldSel;	
	int m_nStartAniTime;
	BOOL m_bStartCharAni;
	t_CameraIndex m_nCameraList[ MAXCOUNT];
	BYTE m_byCharPos[ MAXCOUNT];
	float m_fStartTime;
	float m_fEndTime;
	BYTE m_byChkFade;
	BOOL m_bFadeIn;
END


BEGIN( View_Charsel_Create)


	void PositionForViewport()
	{
		POINT pos;
		pos.x = KWindowCollector::GetViewWidth() -(m_sizeWindow.cx+5);
		pos.y = KWindowCollector::GetViewHeight()-m_sizeWindow.cy;
		OnMove( pos);
	}

	void OnInit()
	{
        // 윈도우를 적당하게 이동 시킨다.
		PositionForViewport();

        // 테섭 버전일 경우 불러오기 버튼을 보이게 하고 생성 삭제 버튼을 숨기고
        // 본섭은 그 반대
		if( !KGameSys::m_bDebugClient)
		{
            // 본섭
			if( !(KGameSys::m_dwSystem & ( 1 << SYS_TESTSRV)))
			{
				CElement* pElement = FindElement( "charmove");
				if( pElement) pElement->m_bShow = FALSE;
			}	
            // 테섭
			else
			{
				CElement* pElement = FindElement( "create");
				if( pElement) pElement->m_bShow = FALSE;
				pElement = FindElement( "delete");
				if( pElement) pElement->m_bShow = FALSE;
			}
		}


	}

	void UpdateData()
	{
		InvalidateRect();
	}

	void OnCancel()
	{
		DestroyCreatures();
		KWindowCollector::CloseAll();

		if ( KGameSys::m_byTestClient )
		{
			KWindowCollector::Load( "login");
		}
		else
		{
			KWindowCollector::Load( "selserver");
		}
	}

	void Close()
	{
		WRITELOG( "View_Charsel::Close\n");
		KHyperView::Close();
	}

	void OnLink( LPCSTR szName, lisp::var param)
	{
		View_Charsel_Info* pView = (View_Charsel_Info*) KWindowCollector::Find( "charsel_info");

		if( stricmp( szName, "create") == 0) {
			if( pView)
				pView->CreateChar();
		} else if( stricmp( szName, "delete") == 0) {
			if( pView)
				pView->DeleteChar();
		} else if( stricmp( szName, "charmove") == 0) {			
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "char_move");
			if( !pView)
				KWindowCollector::Load( "char_move");
		} else if( stricmp( szName, "cancel") == 0) {
			OnCancel();
		}

	}
END


BEGIN( View_Charsel_Select)


	void PositionForViewport()
	{
		POINT pos;
		pos.x = KWindowCollector::GetViewWidth()/2 -(m_sizeWindow.cx/2);
		pos.y = KWindowCollector::GetViewHeight()  -(m_sizeWindow.cy+15);
		OnMove( pos);
	}

	void OnInit()
	{
		PositionForViewport();

	}

	void UpdateData()
	{
		InvalidateRect();
	}

	void OnOK()
	{
		View_Charsel_Info* pView = (View_Charsel_Info*) KWindowCollector::Find( "charsel_info");
		if( pView)
			pView->OnOK();		
	}

	void OnCancel() {}

	void OnLink( LPCSTR szName, lisp::var param) {
		View_Charsel_Info* pView = (View_Charsel_Info*) KWindowCollector::Find( "charsel_info");
		if( !pView)
			return;

		if( stricmp( szName, "left") == 0) {
			pView->SelectChar( 0);
		} else if( stricmp( szName, "right") == 0) {
			pView->SelectChar( 1);
		} else if( stricmp( szName, "select") == 0) {
			pView->GameStart();
		}
	}

	void OnKeyDown(UINT nChar)
	{
		View_Charsel_Info* pView = (View_Charsel_Info*)( KWindowCollector::Find( "charsel_info") );
		if ( !pView )
			return;

		switch( nChar )
		{
			case VK_LEFT:
				pView->SelectChar( 0);
				break;
			case VK_RIGHT:
				pView->SelectChar( 1);
				break;
			case VK_RETURN:
				OnOK();
				break;
		}
	}
END

BEGIN( View_Charsel_Delete)
	int m_nCur;

	void PositionForViewport()
	{
		POINT pos;
		pos.x = KWindowCollector::GetViewWidth() - (m_sizeWindow.cx);
		pos.y = 0;
		OnMove( pos);
	}

	void OnInit()
	{
		PositionForViewport();

		m_nCur = -1;

		UpdateData();
	}

	void UpdateData()
	{
		// 0 : 무사, 1 : 주술사, 2 : 궁수
		static int nGradeArray[] = {23, 24, 25};

		HyperElement::CList *pList00 = (HyperElement::CList*)FindElement( "list00");
		HyperElement::CList *pList01 = (HyperElement::CList*)FindElement( "list01");
		HyperElement::CList *pList02 = (HyperElement::CList*)FindElement( "list02");
		HyperElement::CList *pList03 = (HyperElement::CList*)FindElement( "list03");

		if (pList00 && pList01 && pList02 && pList03)
		{				
			pList00->SetCurSel(-1);
			pList01->SetCurSel(-1);
			pList02->SetCurSel(-1);
			pList03->SetCurSel(-1);

			pList00->AllClear();
			pList01->AllClear();
			pList02->AllClear();
			pList03->AllClear();

			for (int i=0; i < CharDelSystem::m_numDeletedCharInfo; i++)
			{
				pList00->AddString(va("%d", CharDelSystem::m_deletedCharInfo[i].byLevel), TEXTCOLOR_GENERAL);
				pList01->AddString(CharDelSystem::m_deletedCharInfo[i].name.c_str(), TEXTCOLOR_GENERAL);
				pList02->AddString(KMsg::Make(nGradeArray[CharDelSystem::m_deletedCharInfo[i].byJob]).c_str(), TEXTCOLOR_GENERAL);
				pList03->AddString(va("%d", CharDelSystem::m_deletedCharInfo[i].byRemainDays), TEXTCOLOR_GENERAL);
			}
		}

		InvalidateRect();
	}

	void OnLink( LPCSTR szName, lisp::var param) 
	{
		if( stricmp( szName, "restore") == 0) 
		{
			if (m_nCur != -1)
			{
                KSocket::WritePacketAutoCrc(C2S_RESTOREPLAYER, "d", CharDelSystem::m_deletedCharInfo[m_nCur].nPID);
			}
			else
				KWindowCollector::MBox(1182, MB_OK);
		}
		else
			KHyperView::OnLink( szName, param );
	}

	void OnMessage( int nType, CControl* pFrom)
	{	
		switch( nType)
		{
		case CM_LIST_CLICK:
		case CM_LIST_SELCHANGE:
			{
				CListBox* pListBox = ( CListBox*) pFrom;
				HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
				HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");
				HyperElement::CList* pkList02 = (HyperElement::CList*) FindElement( "list02");
				HyperElement::CList* pkList03 = (HyperElement::CList*) FindElement( "list03");
				if( pListBox && pkList00 && pkList01 && pkList02 && pkList03)
				{
					m_nCur = pListBox->GetCurSel();

					// 리스트 선택
					pkList00->SetCurSel( m_nCur);
					pkList01->SetCurSel( m_nCur);
					pkList02->SetCurSel( m_nCur);
					pkList03->SetCurSel( m_nCur);
				}
			}
			break;
		}
	}

	void OnKeyDown(UINT nChar) { }

END


BEGIN( View_TestWindow)
	CTexture* m_pTexture;
	int m_nSlotEffect_Count;
	int m_nSlotEffect_Time;

	void OnInit()
	{
		XSystem::SetPath( 0, "");

		char szFileName[MAX_PATH+1];
		sprintf( szFileName, "Data\\HyperText\\sloteffect000.GTX");
		m_pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

		m_nSlotEffect_Count = 0;
		m_nSlotEffect_Time = GetTickCount();
	}

	void OnDelete()
	{
		SAFE_RELEASE( m_pTexture);
	}

	void OnPaint()
	{		
		RECT rcDraw;
		rcDraw.left   = m_ptWindow.x;
		rcDraw.top    = m_ptWindow.y;
		rcDraw.right  = m_ptWindow.x+64;
		rcDraw.bottom = m_ptWindow.y+64;

		float fLeft, fRight;

		// 기본 Count는 0.1초마다 하지만 다시 Count가 0으로 가면 0.5초후에 다시 Count 한다. 
		unsigned int nTickTime = 100;
		if( m_nSlotEffect_Count == 0)
			nTickTime = 500;

		if( GetTickCount() - m_nSlotEffect_Time > nTickTime)
		{
			m_nSlotEffect_Time = GetTickCount();

			m_nSlotEffect_Count++;
			if( m_nSlotEffect_Count >= CSlotEffect::EFF_FRAME)
				m_nSlotEffect_Count = 0;
		}
		fLeft = (float)(100.0f/(float)CSlotEffect::EFF_IMGTOTALSIZE * CSlotEffect::EFF_SIZE * m_nSlotEffect_Count)/100.0f;
		fRight = (float)(100.0f/(float)CSlotEffect::EFF_IMGTOTALSIZE * CSlotEffect::EFF_SIZE * (m_nSlotEffect_Count+1))/100.0f;
		
		if( m_pTexture)
		{
			FillRectClipWithD3D( 
				(float)rcDraw.left, 
				(float)rcDraw.top, 
				(float)rcDraw.right,
				(float)rcDraw.bottom,
				(float)fLeft, 
				(float)0.0f, 
				(float)fRight, 
				(float)1.0f,					
				D3DCOLOR_ARGB( 255, 255, 255, 255), 
				m_pTexture->m_pTexture,
				0.0f,
				TRUE);
		}

		PaintWithDC();
		InvalidateRect();
	}
END






/*
#ifdef DEF_S34_DIOB_080424
#include "KGameSys_cpp/KGameSys_cpp_S34.h"
#endif
*/




#include "KGameSys_cpp/KGameSys_cpp_End.h"