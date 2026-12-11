#include "stdafx.h"
#include "GameUser.h"
#include "GameNpc.h"
#include "../roam.h"
#include "../../common/common.h"
#include "../KGameSys.h"
#include "../KGameSysEx.h"
#include "../XFont.h"
#include "../KSocket.h"
#include "../mmap.h"

static char *g_npcClothesDir	= "Data\\Npc\\Clothes\\";
static char *g_npcMotionDir		= "Data\\Npc\\Motion\\";
static char *g_npcFlagDir	= "Data\\Npc\\";	// 공성병기 sea 200601


CGameNpc::~CGameNpc()
{	// sea 2006-01-19 공성전 NPC 깃발 플래그 이미지 풀어주기 
	SAFE_RELEASE(m_pFlagMarkTexture);

}

void CGameNpc::OnChangedBone()
{
	if (m_pBone)
	{
		XEngine::RemoveObject(this);
		
		m_pBone->Release();
		m_pBone = 0;

		if (m_pCollision)
		{
			m_pCollision->Release();
			m_pCollision = 0;
		}
	}

    // 본 넘버가 없을 때는 패스
    if (!m_pKMacroCode->boneno)
        return;


    Load(va("%sT%03d_Bone", g_npcMotionDir, m_pKMacroCode->boneno));



	ASSERT(m_pBone);

	float scale = 1.0f;
	if (m_pKMacroCode)
		scale = m_pKMacroCode->scale[0];

	InitModel(m_vPosi, scale);
}

void CGameNpc::OnChangedPart()
{
	BOOL ret;

	for (int i = 0; i < m_nMesh; i++) 
		m_vpMesh[i]->Release();

	ASSERT(m_pBone);

	m_nMesh = 0;



	for (i=0; i < m_pKMacroBone->part[0]; i++)
	{
        // 겹쳐서 버텍스를 사용할 수 있도록 한다.
        if (m_pKMacroCode->bonenoEx != 0)
            ret = Load(va("%sN%03d_B%d", g_npcClothesDir, m_pKMacroCode->bonenoEx, i+1));
        else
		    ret = Load(va("%sN%03d_B%d", g_npcClothesDir, m_pKMacroCode->codeno, i+1));


	}
	
	for (i=0; i < m_pKMacroBone->part[1]; i++) 
	{
		ret = Load(va("%sN%03d_P%d", g_npcClothesDir, m_pKMacroCode->codeno, i+1));	


	}
}

void CGameNpc::ModelChange(int mAcNo, int mAcSubNo, BYTE byType)
{
    // 모션 정보가 없다면 모델을 바꿀 수 없다.
    if (!m_pKMacroCode->motion.size())
        return;

	if (mAcNo < 0)
		return;

	ClearEffectParticles();

	if (mAcNo == GO_ATTACK)
	{
		m_bDirection[m_pKMacroBone->bone[EFFECTBONE_HEAD]] = 1;
		m_bDirection[m_pKMacroBone->bone[EFFECTBONE_SPINE1]] = 1;

		mAcSubNo = GetRandAttack();
		m_bAttack = true;
	}
	else
	{
		m_bAttack = false;
	}

	if (m_ActionNo == mAcNo && m_AcSubNo == mAcSubNo)
	{
		if (mAcNo > 1)
			PlayAnimation(0, 0);
		//ModelPosition();
		return;
	}

#ifdef _SOCKET_TEST
	if (m_MoveGubun == 1)
	{
		if (mAcNo != 1 && mAcNo != 2)
			MoveEnd();
	}
#endif

    // 새로 로딩하기 위해 현재 애니매이션 정보 삭제
	if (m_nAnim)
	{
		ASSERT(m_nAnim == 1);
		FreeAnim(0);
	}

	m_fMotionNo = -1;

	//***********************************************************************************************//
	// - 2006-01-19  ----------------------------------------------------------------------------
	// sea 
	// 세부 사항 : 깃발 그리기 ( 공성병기를 설치하는 NPC) 의 깃발 그리기 
	// 주의점 : m_flagMarkIndex ( 처음 생성시에는 안그리기 위해서 체크 한다. )	->두번 호출 되므로 
	//			(m_dwGState &NGS_SIEGEGUNSET) && m_pKMacroCode->codeno == 29 -> 공성병기를 설치하는 NPC에 깃발이 올라가 있을때만 그린다. 
	//***********************************************************************************************//

	if (m_flagMarkIndex > 0 && (m_dwGState &NGS_SIEGEGUNSET) && m_pKMacroCode->codeno == 29 &&(!m_bFlagDraw)) // 길드 문장 조합 깃발
	{
		SAFE_RELEASE(m_pFlagMarkTexture);
		XSystem::SetPath(0, g_npcFlagDir);

		 m_pFlagMarkTexture = CTexture::Load(va("Clothes\\Tex\\flag_c_%02d.gtx",  m_flagMarkIndex), 0);
		assert( m_pFlagMarkTexture);

		assert( m_flagInnerColorIndex >= 1 &&  m_flagInnerColorIndex <= 16);
		assert( m_flagOuterColorIndex >= 1 &&  m_flagOuterColorIndex <= 16);

		m_flagInnerColor = KGameSys::m_flagColorMap[m_flagInnerColorIndex-1];
		m_flagOuterColor = KGameSys::m_flagColorMap[m_flagOuterColorIndex-1];
		m_bFlagDraw = TRUE;
	}

	BOOL rec = 0;
	// 걷기행동, 무기종류, 상체
	rec = Load(va("%sT%03d_%d_%c_%02d", g_npcMotionDir, m_pKMacroCode->boneno, mAcNo, m_pKMacroCode->motion[mAcNo], mAcSubNo)); // DEF_THIEF_DIOB_081002 // ★ 도적

	TRACE("%d, %s \n", rec, va("%sT%03d_%d_%c_%02d", g_npcMotionDir, m_pKMacroCode->boneno, mAcNo, m_pKMacroCode->motion[mAcNo], mAcSubNo));
	if (m_nAnim == 0 && mAcSubNo > 1)
		Load(va("%sT%03d_%d_%c_01", g_npcMotionDir, m_pKMacroCode->boneno, mAcNo, m_pKMacroCode->motion[mAcNo]));
	

	ASSERT(m_nAnim == 1);
	if (m_nAnim == 0)
		return;

	if (m_ActionNo < 0)
		PlayAnimation(0, 0);
	else if (mAcNo == m_ActionNo)
		PlayAnimation(0, 0);
	else if (mAcNo == GO_ATTACK)
		PlayAnimation(0, 0);
	else if (mAcNo == 0 && (m_ActionNo == 1 || m_ActionNo == GO_ATTACK || m_ActionNo == GO_SKILL))
		PlayAnimation(0, 300);
	else
		PlayAnimation(0, 0);


	m_ActionNo = mAcNo;
	m_AcSubNo = mAcSubNo;

	ModelPosition();

	if (mAcNo == 3 || mAcNo == 4)
	{
		m_iDie = 4;
		m_nCurHP = 0;
#ifdef _SOCKET_TEST
		KGameSys::OnDamage(m_CharaterID, m_nCurHP, 0, 0, 0);
#endif
	}
	else if (mAcNo == 9)
	{
		m_iDie = 2;
		m_nCurHP = 0;
		KGameSys::OnDamage(m_CharaterID, m_nCurHP, 0, 0, 0);
	}
}

bool CGameNpc::SetMove(D3DXVECTOR3 &vPick, char state)
{
	m_vMove = vPick;
	m_Rotate = CGame_Character::CalcRotateYaw(m_vMove, m_vPosi);
	m_Pitch = CGame_Character::CalcRotatePitch(m_vMove, m_vPosi);
	ModelPosition();

	if (state)
		ModelChange(2);
	else
		ModelChange(1);

	m_MoveGubun = 1;	// 이동
	return true;
}

int CGameNpc::GetRandAttack()
{
	return 1;
}

int CGameNpc::ActionType(int nAcNo, BYTE byRest)
{
	switch (nAcNo)
	{
		case AT_COMMON:
			return 0;
		case AT_GENERAL:
			return 6;
		case AT_ATTACK:
			return 8;
		case AT_DEFENSE:
			return 5;
		case AT_SKILL:
			return 7;	
		case AT_DAMAGE:
			return 6;	
		case AT_REST:
			return 0;	
		case AT_BEHEADED:
			m_Gubun_bBeheaded =true;
			OnChangedPart();
			return 4;
		case AT_DIE:
			return 3;
		case AT_MOVE:
			return 1;
		case AT_KNEE:
			return 9;
	}

	ASSERT(0);
	return nAcNo;		
}

#ifndef _SOCKET_TEST
void CGameNpc::ModelAttack(D3DXVECTOR3 &vPick)
{
	MoveEnd();

	m_Rotate = CGame_Character::CalcRotateYaw(vPick, m_vPosi);
	m_vAttack = vPick;
	ModelPosition();
	ModelChange(GO_ATTACK, 1);
}
#endif

void CGameNpc::OnAnimationComplete()
{

	if (m_pKMacroCode->codeno == 28 || m_pKMacroCode->codeno == 29 )
	{// 시나리오2 문 NPC, 비석 NPC // sea 2006-01-18 점령전 2차 패치 
		TRACE("OnAnimationComplete %d ", m_pKMacroCode->codeno);
	}
	else if (   m_pKMacroCode->codeno == 52 )
	{
        // 꼼수! sea 20070119 동작이 끝나면 틀어짐 현상이 있어 유지 동작을 만들어서 추가하는 방식으로 수정 (문제점은 못찾음)        
		if ( m_ActionNo == 5)
			ModelChange(9);
		else if(m_ActionNo == 6)
			ModelChange(0);
	}
	else
	{
		if (m_ActionNo <= 2)
		{
			PlayAniRepeat();
		}
		else if (m_ActionNo == 3 || m_ActionNo == 4)
		{
			m_iDie = 8;
		}
		else
		{
			if (m_vpAnim[0]->m_iAniLoopNo > 0)
				PlayAniRepeat();
			else
				ModelChange(0);
		}
	}
}




//***********************************************************************************************//
// - 2006-01-19  ----------------------------------------------------------------------------
// sea 
// 세부 사항 : 공성 병기용 NPC 를 그리기 위해서 따로 만들었음 
// 주의점 : CGameTarget::Render(); 를 넣지않으면 전체 NPC가 그려지지 않는다. 
//***********************************************************************************************//

void CGameNpc::Render()
{


	if ((m_dwGState & NGS_SIEGEGUNSET ) && m_pKMacroCode->codeno == 29 && m_bFlagDraw)
	{
		CGameTarget::SetSkin(0, m_flagInnerColor, m_pFlagMarkTexture);
		CGameTarget::SetSkin(1, m_flagOuterColor, NULL);		
	}	


    CGameTarget::Render();
}

void CGameNpc::RenderFlag(int flag)
{
	if (!CGame_Character::Chk_RenderFlag(this))
		return;

	m_nRenderNumber = XSystem::m_nRenderNumber;
	ASSERT(IsValidNode());
	if (flag > 0)
	{
		flag = XSystem::IsBoxIn(m_vCenter, m_vEdge, m_matrix, flag);
		if (flag < 0)	
		{ 
			m_bRender = false; 
			return; 
		}
	}

	if (XEngine::m_nAction & XEngine::RENDER_WATER) 
	{ 
		m_bRender = false; 
		return; 
	}
	
	Render();
//	XSortCharacter::Insert(this);
}

void CGameNpc::DrawDecal(int nFlags)
{
    // 오브젝트 일 때만 데칼을 허용 한다.
    if (m_pKMacroCode->bObject)
    {
        CStaticModel::DrawDecal(nFlags);
    }
}

void CGameNpc::RenderFlagShadow(int flag)
{
	if (KSetting::op.m_nShadow != 0)
	{
		if (KSetting::op.m_nShadow == 1)
		{
			D3DXVECTOR3 vDiff = XSystem::m_vCenter - XSystem::m_vCamera;
			float fDistance = D3DXVec3Length(&vDiff);
			minmaximize<float>(fDistance, 8 * METER, 32 * METER);
			XSystem::SetShadowDistance(fDistance);

			int flag = XSystem::IsBoxInShadow(m_vCenter, m_vExtent, 0x3ff);
			if (flag < 0)
				return;

			Terrain::RenderDecal(m_matrix._41, m_matrix._43, m_pKMacroCode->scale[0] * 8.f, 
				XSystem::m_pTexture_SimpleShadow->m_pTexture);
		}

		return;
	}

	CGameTarget::RenderFlagShadow(flag);
}

// GState 가 바뀔때 호출된다
void CGameNpc::OnChangeGState()
{
	if (m_pKMacroCode->codeno == 17) // 도깨비 어르신 9층에 있는 거울 NPC
	{
		if (m_hSprite != -1)
		{
			g_particleEntityManager.RemoveParticle(m_hSprite, false);
			m_hSprite = -1;
		}

		if (m_dwGState & (NGS_ONMIRROR | NGS_ONMIRROREX))
		{
			if (m_dwGState & NGS_ONMIRROREX)
				m_hSprite = g_particleEntityManager.AddParticleToTargetBone("tm9_mirrorlight2", m_CharaterID, 0, false, D3DXVECTOR3(0,0,0), false);
			else
				m_hSprite = g_particleEntityManager.AddParticleToTargetBone("tm9_mirrorlight", m_CharaterID, 0, false, D3DXVECTOR3(0,0,0), false);
		}
	}
	else if (m_pKMacroCode->codeno == 18) // 도깨비 어르신 9층에 있는 왕좌 NPC
	{
		if (m_hFx != -1)
		{
			g_fxEntityManager.RemoveFx(m_hFx);
			m_hFx = -1;
		}

		if (m_dwGState & NGS_THRONEEFFECT2)
			m_hFx = g_fxEntityManager.AddFxToTarget("Doggaebi_55", m_CharaterID, false);
		else if (m_dwGState & NGS_THRONEEFFECT1)
			m_hFx = g_fxEntityManager.AddFxToTarget("Doggaebi_54", m_CharaterID, false);
	}	

	else if (m_pKMacroCode->codeno == 28) 
	{
		if ((m_dwGState & NGS_OPENDOOR) && !(m_dwGStateOld & NGS_OPENDOOR))
			ModelChange(5);	// 열림
		else if (!(m_dwGState & NGS_OPENDOOR) && (m_dwGStateOld & NGS_OPENDOOR))
			ModelChange(6);	// 닫힘
		else
			ModelChange(0);
	}

}