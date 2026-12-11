#include "stdafx.h"
#include "GameUser.h"
#include "GameMonster.h"
#include "../roam.h"
#include "GameEffect.h"
#include "GameSkill.h"
#include "../XSystem.h"
#include "../../common/common.h"
#include "../KGameSys.h"
#include "../kgamesysex.h"
#include "../KSocket.h"

static char *g_monsterClothesDir = "Data\\Monster\\Clothes\\";
static char *g_monsterMotionDir  = "Data\\Monster\\Motion\\";


void CGameMonster::OnChangedBone() // DEF_S34_DIOB_080424_20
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


	Load(va("%sT%03d_Bone", g_monsterMotionDir, m_pKMacroCode->boneno));
	
	ASSERT(m_pBone);

	float scale = 1.0f;
	if (m_pKMacroCode)
		scale = m_pKMacroCode->scale[0];

	InitModel(m_vPosi, scale);
}

void CGameMonster::OnChangedPart() // DEF_S34_DIOB_080424_20
{
	BOOL ret;

	for (int i = 0; i < m_nMesh; i++)
		m_vpMesh[i]->Release();

	ASSERT(m_pBone);



	m_nMesh = 0;
 
    // 동일 본을 사용하나 본의 파트 정보와 파트가 다를 경우 따로 로딩
    for (i = 0; i < m_pKMacroCode->part[0]; ++i)
    {
        ret = Load(va("%sM%03d_B%d", g_monsterClothesDir, m_pKMacroCode->codeno, i+1));

    }

    // 참수가 가능 할 경우 참수 목을 읽는다.
    for (i = 0; i < m_pKMacroCode->part[1]; ++i)
    {
        if (KSetting::op.m_nHigh_Effect == 1)
        {
            if (m_Gubun_bBeheaded && KGameSys::IsAdultVersion() && KSetting::op.m_nEffect == 0)
            {
                ret = Load(va("%sM%03d_H2", g_monsterClothesDir, m_pKMacroCode->codeno));

            }
            else
            {
                for (i = 0; i < m_pKMacroCode->part[1]; ++i)
                {
                    if (i != 1)
                    {
                        ret = Load(va("%sM%03d_H%d", g_monsterClothesDir, m_pKMacroCode->codeno, i+1));

                    }
                }
            }
        }
        else
        {
            for (i = 0; i < m_pKMacroCode->part[1]; ++i)
            {
                if (i != 1)
                {
                    ret = Load(va("%sM%03d_H%d", g_monsterClothesDir, m_pKMacroCode->codeno, i+1));

                }
            }
        }
    }
	
    // 파트를 읽었을 경우 아래 본에 파트를 읽지 않는다.
    if (m_pKMacroCode->part[0]) return;

	for (i=0; i<m_pKMacroBone->part[0]; ++i)
	{
		ret = Load(va("%sM%03d_B%d", g_monsterClothesDir, m_pKMacroCode->codeno, i+1));


		ASSERT(ret);
	}

	if (m_pKMacroBone->part[1])
	{
		if (KSetting::op.m_nHigh_Effect == 1)
		{
			if (m_Gubun_bBeheaded && KGameSys::IsAdultVersion() && KSetting::op.m_nEffect == 0)
			{
				ret = Load(va("%sM%03d_H2", g_monsterClothesDir, m_pKMacroCode->codeno));

			}
			else
			{
				for (i=0; i<m_pKMacroBone->part[1]; ++i)
				{
					if (i != 1)
					{
						ret = Load(va("%sM%03d_H%d", g_monsterClothesDir, m_pKMacroCode->codeno, i+1));

					}
				}
			}
		}
		else
		{
			for (i=0; i<m_pKMacroBone->part[1]; ++i)
			{
				if (i != 1)
				{
					ret = Load(va("%sM%03d_H%d", g_monsterClothesDir, m_pKMacroCode->codeno, i+1));

				}
			}
		}
	}
}


bool	CGameMonster::SetMove(D3DXVECTOR3 & vPick, char state)
{
	vPick.y = XEngine::GetFloor(vPick.x, vPick.z);
	m_vMove = vPick;	
	m_Rotate = CGame_Character::CalcRotateYaw(m_vMove, m_vPosi);
	m_Pitch = CGame_Character::CalcRotatePitch(m_vMove, m_vPosi);
	//m_vPosi.y = XEngine::GetFloor(m_vPosi.x, m_vPosi.z);

	ModelPosition();


    if (state)
        ModelChange(2);
    else
        ModelChange(1);
	m_dwWalk = 0;
	m_MoveGubun = 1;	// 이동
	m_bRun = state;

	return true;
}

/**
 *  일반공격 기술을 여러개 가진놈은 여러개중 랜덤하게 플레이 시킨다.
 * \return 랜덤 수
 */
int CGameMonster::GetRandAttack()
{
	int motionType = m_pKMacroCode->motion[GO_ATTACK] - 'A';
	if (m_pKMacroBone->motion[motionType] > 1) 
		return (rand() % m_pKMacroBone->motion[motionType] + 1);
	return 1;
}

int		CGameMonster::ActionType(int nAcNo, BYTE byRest)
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
			m_Gubun_bBeheaded = true;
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

void CGameMonster::CollidePoint()
{ 
	// 성문 몬스터가 아니면 충돌체크 안함 
	if (XEngine::m_nAction & XEngine::COLLISION && m_nCodeNo != 101)
		return;

	CGameTarget::CollidePoint();
}

#ifndef _SOCKET_TEST
void CGameMonster::ModelAttack(D3DXVECTOR3 & vPick)
{
	MoveEnd();

	m_Rotate = CGame_Character::CalcRotateYaw(vPick, m_vPosi);
	m_vAttack = vPick;
	ModelPosition();
	ModelChange(GO_ATTACK, 1);
}
#endif

void CGameMonster::FrameMove(DWORD dwTime)
{


	CGameTarget::FrameMove(dwTime);

	// 등장신이 있는 몬스터(어르신)
	if (m_bAdventMotion)
	{
		m_bAdventMotion = FALSE;
		ModelChange(GO_SKILL, 1);
	}

    // 몇몇 몬스터는 공격시 이펙터를 붙여준다.
    if (m_bAttack)
    {
        switch(m_pKMacroCode->codeno)
        {
        case 421:
            // 녹두병 암살자 공격 액션 13번 프레임에 이펙터를 상대에게 부착한다.
            if (m_nKeyFrame == 13)
            {
                const skillEffect_t* se = 0;
                if (se = FindSkillEffect(3, 1, 72))
                    g_effectEntityManager.CreateEffect((effectType_t)se->effect, m_CharaterID, m_AttackID, m_bAttackSuccess);
            }
            break;
        }
    }
}

void CGameMonster::OnAnimationComplete()
{

	if (m_ActionNo <= 2)
	{

        // 기본적으로 해당 애니를 리플레이 시킨다.
		PlayAniRepeat();
	}
	else if (m_ActionNo == 3 || m_ActionNo == 4)
	{
		m_iDie = 8;
		//PlayAniRepeat();
	}	

	else if ((m_dwGState &CGS_SIEGEGUNCONTROL ) && KGameSys::GetCannonID( m_pKMacroCode->codeno ))
	{
		ModelChange(1);
	}
	else
	{
		if (m_vpAnim[0]->m_iAniLoopNo > 0)
		{
			PlayAniRepeat();
		}
		else if (m_MoveGubun && m_iDie == 0 && !(m_ActionNo == 1 || m_ActionNo == 2))
		{
			if (m_bRun)
				ModelChange(2);
			else
				ModelChange(1);
		}		
		else
		{
			ModelChange(0); // DEF_THIEF_DIOB_081002 // 걷기/뛰기 //
		}
	}
}

/**
 * 몬스터 모델 상태를 변경한다
 * \param mAcNo 기본 모델 상태 값들 총 10가지 세부 사항은 문서 참조
 * \param mAcSubNo 기본 모델에 따른 추가적 상태 즉 7번이 스킬이라면 추가적으로 어떤 스킬일지를 나타낸다.
 * \param byType 타입?
 */
void CGameMonster::ModelChange(int mAcNo, int mAcSubNo, BYTE byType)
{
	ClearEffectParticles();

    // 액션이 0 번 이하는 존재하지 않는다.
	if (mAcNo < 0)
		return;

    // 현재 죽은 상태라면
	if (m_iDie)
	{

		// 죽기(3), 참수죽기(4)
		if (mAcNo != 3 && mAcNo != 4)
		{
			return;
		}
	}

    if (mAcNo > 2 && mAcNo < 8)
    {
        int ik = 0;
    }

    // 입력 받은 상태값이 공격 상태라면 서브 행동을 랜덤하게 선택
    // 예를들면 어르신 같은 경우 2개의 일반공격 패턴이 있어 그 중 한개를 선택적
	if (mAcNo == GO_ATTACK)
	{
		mAcSubNo = GetRandAttack();
		m_bAttack = true;
	}
	else
		m_bAttack = false;

    // 현재 입력 상태가 예전 상태와 같고 
    // 현재 입력된 서브 상태도 예전 서브 상태와 같다면
	if (m_ActionNo == mAcNo && m_AcSubNo == mAcSubNo)
	{
        // 입력 상태가 2 이상이면 0 애니 플래이?
		if (mAcNo > 2)
			PlayAnimation(0, 0);
		//ModelPosition();
		return;
	}

#ifdef _SOCKET_TEST

    // 움직임 상태가 1과 같다면?
	if (m_MoveGubun == 1)
	{        
        // 1번은 걷기 2번은 뛰기 이다.
        // 현재 입력 상태가 1이나 2가 아니면 움직임을 끝낸다.
		if (mAcNo != 1 && mAcNo != 2)
			MoveEnd();
	}
#endif

    // 애니가 0 이 아니면 프리 애니 0 실행
	if (m_nAnim) {
		ASSERT(m_nAnim == 1);
		FreeAnim(0);
	}

    // 모션 -1로 설정?
	m_fMotionNo = -1;
	
    static char szTempName[MAX_PATH] = {0};

    // 주석을 잘 달아라 주석도 실력이다.!!!
    // 파일 이름 정하는 규칙을 잘 알아야 한다.!!!
    // macro.txt 의 몬스터 본 정보와 jobsystem.txt 의 몬스터 스킬 정보의 action가 조합되어 파일이름을 결정한다.!!!
    // 서브넘버(mAcSubNo)와 메인넘버(mAcNo)의 개념만 안다면 쉽게 알수 있지만 모른다면 헤맬수 있다.
    // 메인넘버는 모든 캐릭터 행동 패턴 10가지 이다. 자세한건 문서참조
    // 서브 패턴은 각 메인 패턴의 확장이라고 생각하면 되겠다.



	// 걷기행동, 무기종류, 상체
	wsprintf(szTempName, "%sT%03d_%d_%c_%02d", g_monsterMotionDir, m_pKMacroCode->boneno, mAcNo, m_pKMacroCode->motion[mAcNo], mAcSubNo);





    // 모션 파일(애니파일) 로드
    Load(szTempName);


    // 데이터 로드 실패시 기본 파일 로드!
	if (m_nAnim == 0 && mAcSubNo != 1)
	{
		wsprintf(szTempName, "%sT%03d_%d_%c_01", g_monsterMotionDir, m_pKMacroCode->boneno, mAcNo, m_pKMacroCode->motion[mAcNo]);
		Load(szTempName);
	}


	ASSERT(m_nAnim == 1);
	
	if (m_nAnim == 0)
		return;
	if (m_ActionNo < 0 || m_Gubun_bBeheaded)
		PlayAnimation(0, 0);
	else if (mAcNo == m_ActionNo)
		PlayAnimation(0, 0);
	//else if (mAcNo == GO_ATTACK)
	//	PlayAnimation(0, 0);
	//else if (mAcNo == 4)
	//	PlayAnimation(0, 300);
	else if (mAcNo == 0 && (m_ActionNo == 1 || m_ActionNo == 2 || m_ActionNo == GO_ATTACK || m_ActionNo == GO_SKILL))
		PlayAnimation(0, 300);
	else
		PlayAnimation(0, 0);

	m_ActionNo = mAcNo;
	m_AcSubNo = mAcSubNo;
	
	// 공성전용 성문과 깃발은 데미지시 회전 없음
	if (!KGameSys::ChkCastleMonster(this))
		ModelPosition();


		if (mAcNo == 3 || mAcNo == 4)
	{
		m_iDie = 4;
		if (m_nCurHP)
		{
			KGameSys::OnDamage(m_CharaterID, 0, 0, m_AttackID, 0);
			m_nCurHP = 0;
		}
#ifdef _SOCKET_TEST
		KGameSys::OnDamage(m_CharaterID, 0, 0, m_AttackID, 0); // DEF_S34_DIOB_080424_13
#endif

		if( mAcNo == 4 && m_bRender && ( !KGameSys::IsAdultVersion()
			|| KGameSys::ChkCountryCode( KGameSys::CHI)
			))
		{
			D3DXMATRIX matWorld;
			D3DXMATRIX *vMatrix;

			vMatrix = GetEffectBoneMatrix(EFFECTBONE_HEAD);

			D3DXMatrixIdentity(&matWorld);
			D3DXMatrixRotationYawPitchRoll(&matWorld, m_Rotate, m_Pitch, 0);
			matWorld._41 = vMatrix->_41;
			matWorld._42 = vMatrix->_42;
			matWorld._43 = vMatrix->_43;
			pG_EffectGroup.AddTarget("effect_behead", m_CharaterID, &matWorld);
		}
	}
	else if (mAcNo == 9)   
	{
        // 참수 후 상태일 때 이펙트 제거 및 죽음 상태로
        // 아니면 보물상자 몬스터 같은 경우 이펙터 제거할 때 사용 된다.

		m_iDie = 2;
	}

	if (m_iDie)
	{
#ifdef _DEBUG
		if (Game_DebugAttack == _DEBUG_ATTACK_)
		{
			bool bAttack = false;
			if (!CGame_Character::m_Master)
				bAttack = false;
			else if (m_AttackID == CGame_Character::m_Master->m_CharaterID)
				bAttack = true;
			else if (m_AttackID == 0 && m_CharaterID == CGame_Character::m_Master->m_AttackID)
			{
				m_AttackID = CGame_Character::m_Master->m_CharaterID;
				bAttack = true;
			}

			if (bAttack)
			{
				if (m_iDie == 2) // && KGameSys::GetSelSkillActionNumber() == 1)
				{
					TRACE("Auto Skill Start-> ID(%d), time(%8.3f)\n", m_CharaterID, g_fCurrentTime);
					float dx, dz, len;
					dx = fabs(CGame_Character::m_Master->m_vPosi.x - m_vMove.x);
					dz = fabs(CGame_Character::m_Master->m_vPosi.z - m_vMove.z);
					len = sqrtf(dx*dx + dz*dz);
					if (len > 48)
					{
						if (KGameSys::GetSelSkillActionNumber() == 1)
							KGameSys::OnRButtonDown(this, m_vPosi, 0);
					}
					else
					{                  
                        KSocket::WritePacketAutoCrc(C2S_SKILL, "bbd", 1, CK_MONSTER, m_CharaterID);
					}					
				}
			}
		}
#endif //_DEBUG

		if (CGame_Character::m_Master && m_CharaterID == CGame_Character::m_Master->m_AttackID)
		{
			CGame_Character::m_bAttackAuto = false;
			CGame_Character::m_fAttackTime = 0;
			CGame_Character::m_Master->m_AttackID = 0;
			//if (CGame_Character::m_Master->m_bSkillNo > 1)
			//	CGame_Character::Send_Move(-2);
		}
	}
}

void CGameMonster::RenderFlag(int flag)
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
			m_bRender=false;
			return; 
		}
	}

	if (XEngine::m_nAction & XEngine::RENDER_WATER) 
	{ 
		m_bRender=false; 
		return; 
	}

	m_bRender = true;

	// 특정 몬스터는 먼저 그려서 인원수 제한에 걸리지 않도록 하자.
	if (m_nCodeNo != 100 && m_nCodeNo != 101
		&&m_nCodeNo != 369 && m_nCodeNo != 370)
		XSortCharacter::Insert(this);
	else {
		Render();		
	}
}

void CGameMonster::RenderFlagShadow(int flag)
{

    if (m_nCodeNo == 101 || m_nCodeNo == 100 || m_nCodeNo == 369 || m_nCodeNo == 370 || m_nCodeNo == 374 || m_byRace == MR_MAGIC)
		return;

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

			Terrain::RenderDecal(m_matrix._41, m_matrix._43, m_pKMacroCode->scale[0] * 8.f, XSystem::m_pTexture_SimpleShadow->m_pTexture);
		}

		return;		
	}

	CGameTarget::RenderFlagShadow(flag);
}




// NOTE: gubun (0: 시전준비, 1: 시전, 2: 시전 추가 대상)
void CGameMonster::ModelSkill(BYTE bySkill, int targetID, BYTE gubun, WORD wCurHP, WORD wCurHP_ADD, BYTE bSuccess)
{

	BOOL bModelChange = TRUE;

	// 시전 준비 스킬 해제
	if (m_pPreSkill)
	{
		pG_EffectGroup.DestroyEffect(m_pPreSkill);
		m_pPreSkill = NULL;
	}

    // 해당 몬스터 스킬 정보를 얻는다.
 	m_pMacroSkill = KMacro::FindMonsterSkill(bySkill);

	ASSERT(m_pMacroSkill);

	if (!m_pMacroSkill)
		return;

#ifdef _SOCKET_TEST
	if (bModelChange)
		MoveEnd();
#endif


	if (gubun >= 2)
		bModelChange = FALSE;

#ifdef _SDW_DEBUG
	if (gubun == 0)
		KGameSys::AddNoticeString(m_pMacroSkill->m_szName.c_str(), KGameSys::TEXTCOLOR_GREEN);
#endif

	CGameTarget *pTarget = CGame_Character::FindCharacter(targetID);

    //-------------------------------------------------------------------------------------------------------------------------------------------
    // 모델링 변경 & 데미지 처리
    //-------------------------------------------------------------------------------------------------------------------------------------------


	if (pTarget)
	{	
		m_AttackID = targetID;

		if (bySkill == 9 || bySkill == 10 || bySkill == 11)			
			bModelChange = FALSE;

        // 모델이 변경된다면
		if (bModelChange)	
		{
            // 타켓 설정
            //diob=몸통 //diob=몬스터가 공격할때 들어오더라...
			m_vAttack = *pTarget->GetEffectBoneTranslation(EFFECTBONE_SPINE1);

            // 21 ~ 24번 스킬은 jobsystem 참고
            // 시나리오2 합체형 보스몹 스킬은 회전안함
			if (m_CharaterID != targetID && bySkill != 21 && bySkill != 22 && bySkill != 23 && bySkill != 24)
			{
                // 대포 어그리 2006_02_16_KENSHIN
				if(!(KGameSys::GetCannonID( this->m_nCodeNo )))
				{
					m_Rotate = CGame_Character::CalcRotateYaw(m_vAttack, m_vPosi);
				}
			}

			ModelPosition();

            // 몬스터 스킬 정보에 있는 모션으로 첸지
			ModelChange(GO_SKILL, m_pMacroSkill->m_byMotion[gubun]);
		}

        // 데미지 계산
		KGameSys::OnDamage(targetID, wCurHP, wCurHP_ADD, m_CharaterID, bSuccess, TRUE); // DEF_S34_DIOB_080424_13
	}

    //-------------------------------------------------------------------------------------------------------------------------------------------
    // 스킬 플로우 처리
    //-------------------------------------------------------------------------------------------------------------------------------------------
    
	if (pTarget)
	{
		if (gubun == 0) // 시전 준비
		{
			const skillEffect_t *se;
			if (se = FindSkillEffect(3, 0, m_pMacroSkill->m_nSkillAction))
			{
				m_pPrevEffect = g_effectEntityManager.CreateEffect((effectType_t)se->effect, m_CharaterID, m_AttackID, m_bAttackSuccess, 0.f, false);
			}
		}
		else if (gubun == 2) // 추가대상
		{
			// 스킬이 발동되기전에 서버에서 추가대상 리스트가 먼저 다 날라온다
			if (m_numSubTargets < sizeof(m_subTargets) / sizeof(m_subTargets[0]))
				m_subTargets[m_numSubTargets++] = m_AttackID;
		}
		else if (gubun == 1) // 발동
		{
			if (m_pPrevEffect)
			{
				// 시전 이펙트 제거
				g_effectEntityManager.DeleteEffect(m_pPrevEffect);
				m_pPrevEffect = NULL;
			}
			
			const skillEffect_t *se;
			se = FindSkillEffect(3, 1, m_pMacroSkill->m_nSkillAction);
			if (se)
			{
				// 스킬 발동 이펙트
				g_effectEntityManager.CreateEffect((effectType_t)se->effect, m_CharaterID, m_AttackID, m_bAttackSuccess);

				// 추가대상 발동 이펙트
				for (int i=0; i < m_numSubTargets; i++)
					g_effectEntityManager.CreateEffect((effectType_t)se->effect2, m_CharaterID, m_subTargets[i], m_bAttackSuccess);
			}

			m_numSubTargets = 0;
		}
	}
}


void CGameMonster::ProcessDirection(BYTE iDataNo)
{	
	if (!m_pKMacroCode->attack_direction)
	{
		memset(m_bDirection, 0, MODEL_MAX_BONE);
	}
	else
	{
		CGameTarget::ProcessDirection(iDataNo);
	}

}

void CGameMonster::OnChangeGState()
{
	if (m_nCodeNo == 213)
	{
		// 꽁수!!
		m_nFrameNumber = XSystem::m_nFrameNumber;

		// 도깨비 어르신
		if (m_dwGState & CGS_PREASCENSION)
			ModelSkill(8, this->m_CharaterID, 0, 0, 0, 0);
		if (m_dwGState & CGS_ASCENSION)
			ModelSkill(8, this->m_CharaterID, 1, 0, 0, 0);
	}
	else if( KGameSys::GetCannonID( m_nCodeNo ) )		// 공성병기 모양 변경 // - 2006-02-06  
	{		//m_nFrameNumber = XSystem::m_nFrameNumber;

		if ((m_dwGState & CGS_SIEGEGUNCONTROL) && !(m_dwGStateOld & CGS_SIEGEGUNCONTROL))
		{
			ModelChange(1);
			if (m_hSprite == -1)
			{
				m_hSprite = g_particleEntityManager.AddParticleToTargetBone("MonTargetHit_037", m_CharaterID, 0, false, D3DXVECTOR3(0,0,0), false);
			}
		}
		else if ((m_dwGState & CGS_SIEGEGUNDIE) && !(m_dwGStateOld & CGS_SIEGEGUNDIE))
		{	//- sea 2006-02-16 공성병기 둑을때만 이펙트 나오게 하기 
			ModelChange(3);
			if (m_hSprite == -1)
			{
				m_hSprite = g_particleEntityManager.AddParticleToTargetBone("tt", m_CharaterID, 1, false, D3DXVECTOR3(0,0,0), true);
			}
		}
		else
		{
			ModelChange(0);
			if (m_hSprite != -1)
			{
				g_particleEntityManager.RemoveParticle(m_hSprite, false);
				m_hSprite = -1;
			}
		}

		
	}
	else if (m_nCodeNo == 100)
	{
		if (m_dwGState & CGS_LORDDECLARE)
			SetBlinkTimer(500);
		else
			SetBlinkTimer(0);
	}



}
