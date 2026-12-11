#include "StdAfx.h"
#include "GameCharacter.h"
#include "GameObject.h"
#include "GameUser.h"
#include "GameMonster.h"
#include "GameNpc.h"
#include "GameItem.h"
#include "GameEffect.h"
#include "../main.h"
#include "../roam.h"
#include "../Effect/Effect_Particle/Effect_Particle.h"
#include "../Effect/Effect_Explosion/Effect_Explosion.h"
#include "../KGameSys.h"
#include "../KGameSysEx.h"
#include "../XFont.h"
#include "../KControl.h"	// g_cEvent
#include "../XSound.h"
#ifdef _SOCKET_TEST
#include "../KSocket.h"
#endif
#include "../LEngine.h"


#define  RUN_SPEED	1.5

#ifdef _DEBUG
BYTE	Game_DebugAttack=0;
#endif

namespace CGame_Character {
	CGameUser *	m_Master = NULL;
//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
	int m_nCannonID = -1;
	//	CGameUser *	m_Master_Cannon = NULL;
//#endif

	DWORD		m_DebugID = 0;
	bool		m_bAttackAuto = 0;
	FLOAT		m_fAttackTime = 0;
	bool		m_bFollow = false;
	bool		m_bGetItemFailed = true;
	BYTE		m_bSkillCast = 0;

	FLOAT		m_fSkillTime = 0.0f;

	BOOL		m_bComboSkill = FALSE;
	BYTE		m_byComboLevel = 0;
	BYTE		m_byUseComboSkill = 0;
	BOOL		m_bReturnSkill_DontMove = false;
	BOOL		m_bNextAttackTime_IsSkill = FALSE;
	int			m_nNextAttackTime_SkillNumber = -1;
	BYTE		m_byRenderFlag = 0;
	
	KMacro::CJobSystem *m_pJobSys = 0;

	typedef std::pair<int, TargetInfo> t_TargetInfoItem;
	t_TargetInfoMap m_TargetInfoMap;

    CGameTarget *	AddCharacter(DWORD FindID, BYTE byKind);
    TargetInfo *	FindCharacterInfo(DWORD FindID);



}

//------------------------------------------------------------------------------------------------

CGameTarget::~CGameTarget()
{
	SAFE_DELETE(m_pFont);
	SAFE_DELETE(m_pFontEX);

	Destroy();
}

void CGameTarget::Destroy()
{
	if (m_hDustSprite != -1)
	{
		g_particleEntityManager.RemoveParticle(m_hDustSprite, false);
		m_hDustSprite = -1;		
	}

	if (m_pPreSkill)
	{
		pG_EffectGroup.DestroyEffect(m_pPreSkill);
		m_pPreSkill = 0;
	}

	if (m_pPrevEffect)
	{
		g_effectEntityManager.DeleteEffect(m_pPrevEffect);
		m_pPrevEffect = NULL;
	}

	if (m_PlaySound)
	{
		m_PlaySound->Destroy();
		m_PlaySound = 0;
	}


#ifdef _DEBUG
	ASSERT(this != CGame_Character::m_Master);
	if (CGame_Character::m_DebugID == m_CharaterID)
		TRACE("[INFO] CGameTarget::Destroy() KIND(%d) ID(%d)\n", m_byKind, m_CharaterID);
#endif
	CModel::RemoveModel();
}

D3DXMATRIX *CGameTarget::GetEffectBoneMatrix(int index)
{
	D3DXMATRIX *matrix;

#ifndef _TOOL
	assert(index >= 0 && index < EFFECTBONE_COUNT);

	UpdateEffectBoneMatrix();
	matrix = &m_effectBoneMatrix[index];
#else
    // 툴을 사용할 때는 전역적인 본 TM에 접근할 필요가 있다.
    matrix = &(CModel::s_vMatrix[index]);
#endif

	return matrix;
}

D3DXVECTOR3 *CGameTarget::GetEffectBoneTranslation(int index)
{
	D3DXVECTOR3 *vector;

#ifndef _TOOL
	assert(index >= 0 && index < EFFECTBONE_COUNT);

	UpdateEffectBoneMatrix();
	vector = (D3DXVECTOR3 *)&m_effectBoneMatrix[index]._41;
#else
    // 툴을 사용할 때는 전역적인 본 TM에 접근할 필요가 있다.
    vector = (D3DXVECTOR3 *)&CModel::s_vMatrix[index]._41;
#endif

	return vector;
}

void CGameTarget::UpdateEffectBoneMatrix()
{
	if (!m_effectBoneMatrixUpdated)
	{
		ProcessTransform();

		for (int i=0; i < EFFECTBONE_COUNT; i++)
			m_effectBoneMatrix[i] = CModel::s_vMatrix[m_pKMacroBone->bone[i]]; //diob=monsterbone타겟

		m_effectBoneMatrixUpdated = true;
	}
}

void CGameTarget::SetBlinkTimer(int milliseconds)
{
	m_blinkTimer = milliseconds;
	m_blinkTime = 0;
}

void CGameTarget::SetBlendInTimer(int milliseconds)
{
	m_blendInTimer = milliseconds;
	m_blendInTime = 0;
}

void CGameTarget::SetBlendOutTimer(int milliseconds)
{
	m_blendOutTimer = milliseconds;
	m_blendOutTime = 0;
}


void CGameTarget::ClearEffectParticles()
{
	int i;

	for (i = 0; i < m_numPrtHandles; i++)
	{
		g_particleEntityManager.RemoveParticle(m_prtHandles[i], false);
	}

	m_numPrtHandles = 0;


}

// -------------------
// 충돌체크 true: 충돌
// -------------------
BOOL	CGameTarget::Chk_CollidePoint()
{
	switch( m_byKind )
	{
	case CK_NPC:
		{

			if (m_dwGState & NGS_OPENDOOR)
				return FALSE;
			else
				return TRUE;
		}
		break;
	}
	return TRUE;
}

/**
 *  픽쉘단위 충돌 테스트 
 *  마우스가 움직일 때마다 체크한다.
 */
void	CGameTarget::CollidePoint()
{
	if( m_n64MState & CMS_HIDE
		|| m_n64MState & CMS_HIDE_CANNON //#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
		) return;

	if (XEngine::m_nAction & (XEngine::CAMERA | XEngine::FLOOR))
		return;

	if (XEngine::m_nAction != XEngine::COLLISION && this == CGame_Character::m_Master)
	{
		SHORT mchKeyAlt = ((0xFFF0 & GetAsyncKeyState(VK_MENU)) ? 1 : 0);
		SHORT mchKeyRbut = ((0xFFF0 & GetAsyncKeyState(VK_RBUTTON)) ? 1 : 0);
		if (mchKeyAlt == 0 || mchKeyRbut == 0)
			return;
	}

	if (XEngine::m_nAction == XEngine::PICK)
	{
		if (m_iDie >= 4 && m_byKind != CK_PLAYER)
			;
		else
			if (Chk_CollidePoint())
				CModel::CollidePoint();
	}
	else if (XEngine::m_nAction == XEngine::COLLISION && m_iDie < 2)
	{
		if (Chk_CollidePoint())
			CModel::CollidePoint();
	}	
}

void	CGameTarget::CollideRect()
{		
}

void	CGameTarget::CollideBox()
{
	if( m_n64MState & CMS_HIDE
		|| m_n64MState & CMS_HIDE_CANNON // DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
		) return;

	if (XEngine::m_nAction & (XEngine::CAMERA | XEngine::FLOOR))
	{
		if (m_byKind == CK_NPC)
		{

			if (m_pKMacroCode->codeno == 28)
			{
				// 문 NPC 가 닫혔을 경우 카메라와 충돌
				if (!(m_dwGState & NGS_OPENDOOR))
					CStaticModel::CollideBox();
			}
			
		}

		return;
	}

    // 죽은 상태가 아니라면?
	if (m_iDie < 4)
	{
		// 충돌 체크가 가능한지
		if (Chk_CollideBox())
            // 가능하다면 충돌 체크
			CStaticModel::CollideBox();		
	}

	return;
}

/**
 *  캐릭터의 현재 방향을 노멀벡터로 리턴한다.
 * \return 
 */
D3DXVECTOR3 CGameTarget::GetCharacterDir()
{
    D3DXVECTOR3 dir;

    D3DXVec3Normalize(&dir, (D3DXVECTOR3 *)&m_matRotPos._41);

    return dir;
}

// -------------------
// 충돌체크 true: 충돌
// -------------------
BOOL	CGameTarget::Chk_CollideBox()
{
	switch (m_byKind)
	{
		case CK_PLAYER:
			{
				// 자객상태에서 상대와 충돌 체크.
				if ((m_dwGState & CGS_ONPK) || (CGame_Character::m_Master->m_dwGState & CGS_ONPK))
					return TRUE;
				else
					return FALSE;
			} break;
		case CK_MONSTER:
			{
				if (((CGameMonster*)this)->m_byRace == MR_MAGIC)
					return FALSE;
				if (((CGameMonster*)this)->m_nCodeNo == 315 || 
					((CGameMonster*)this)->m_nCodeNo == 312 || 
					((CGameMonster*)this)->m_nCodeNo == 330 || 
					((CGameMonster*)this)->m_nCodeNo == 331 ||
					((CGameMonster*)this)->m_nCodeNo == 340 ) // 화염초, 알은 충돌체크 안함 // sea 2006-01-20 포탄도 충돌체크 안함 
					return FALSE;
			} break;
		case CK_NPC:
			{

				if ((m_dwGState & NGS_OPENDOOR))
					return FALSE;
				else
					return TRUE;



			}
			break;
	}


	return TRUE;
}

void CGameTarget::ProcessTransform() //diob=루프: 타겟 본 위치 업데이트
{
	CModel::ProcessTransform();

    if (!m_pKMacroBone) return;

	if (!m_effectBoneMatrixUpdated)
	{
		for (int i=0; i < EFFECTBONE_COUNT; i++)
			m_effectBoneMatrix[i] = CModel::s_vMatrix[m_pKMacroBone->bone[i]];

		m_effectBoneMatrixUpdated = true;
	}
}

void CGameTarget::RenderFlag(int flags)
{
	if (g_cEvent.IsActive())
	{
		if (m_byKind != CK_NPC && this != CGame_Character::m_Master)
			return;
	}

	if (CGame_Character::m_Master && CGame_Character::m_Master->m_n64MState & CMS_DESTROYSIGHT)
	{
		if (this != CGame_Character::m_Master)
			return;
	}
}

// -------------
// 타겟 투명처리
// -------------
void CGameTarget::Render()
{

	
	m_nFrameNumber = XSystem::m_nFrameNumber;


    m_bRender=true;
	CModel::Render();

	if (m_pKMacroCode)
	{
		for (int n=0; n < m_pKMacroCode->numParticles; n++)
		{
			KMacro::particleInfo_t *prtinfo = &m_pKMacroCode->particles[n];
			m_prtBundle.AddParticleToTargetBone(this, prtinfo->name.c_str(), 
				m_CharaterID, prtinfo->effectbone, false, *(D3DXVECTOR3 *)prtinfo->offset);            
		}


        if (!m_bFxPlay)
        {
            for (int n=0; n < m_pKMacroCode->numFX; n++)
            {
                KMacro::particleInfo_t *prtinfo = &m_pKMacroCode->fx[n];
                m_hFX[n] = m_fxBundle.AddFxToTarget(prtinfo->name.c_str(), m_CharaterID);
            }

            m_bFxPlay = true;
        }
	}
}

bool CGameTarget::IsFX(int handle_)
{
    if (g_fxEntityManager.IsFx(handle_))
        return true;
    
    return false;
}

void	CGameTarget::RenderShadow()
{
	CModel::RenderShadow();	
}

//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포
BOOL    CGameTarget::RotateCharacter(float fTime)
{
#ifdef _SOCKET_TEST
	float speed = 0.02f;

	if (this != CGame_Character::m_Master)
	{
		if( m_byKind == CK_MONSTER )
		{
			float fTempThisRotate = this->m_Rotate;
			float fTempLastRotate = this->m_fLastRotate;

			BOOL bCheck01 = FALSE;

			if( fTempThisRotate < 0.0f && fTempLastRotate < 0.0f )
			{
				fTempThisRotate = (D3DX_PI * 2.0f) + fTempThisRotate;
				fTempLastRotate = (D3DX_PI * 2.0f) + fTempLastRotate;

				bCheck01 = TRUE;
			}

			if(!bCheck01)
			{
				if(fTempThisRotate >= 0.0f && fTempLastRotate >= 0.0f && m_byRotateGubun == 1 && fTempLastRotate > fTempThisRotate)
				{
					fTempThisRotate = (D3DX_PI * 2.0f) + fTempThisRotate;
				}
				else if(fTempThisRotate >= 0.0f && fTempLastRotate >= 0.0f && m_byRotateGubun == 2 && fTempLastRotate < fTempThisRotate)
				{
					fTempLastRotate = (D3DX_PI * 2.0f) + fTempLastRotate;
				}
				else if(fTempThisRotate < 0.0f && fTempLastRotate >= 0.0f && m_byRotateGubun == 1)
				{
					fTempThisRotate = (D3DX_PI * 2.0f) + fTempThisRotate;
				}
//				else if(fTempThisRotate < 0.0f && fTempLastRotate >= 0.0f && m_byRotateGubun == 2)
//				{
//				}
				else if(fTempThisRotate >= 0.0f && fTempLastRotate < 0.0f && m_byRotateGubun == 1)
				{
				}
				else if(fTempThisRotate >= 0.0f && fTempLastRotate < 0.0f && m_byRotateGubun == 2)
				{
					fTempLastRotate = (D3DX_PI * 2.0f) + fTempLastRotate;
				}
			}



			if(m_byRotateGubun == 1)
			{
				if(fTempThisRotate - speed <= fTempLastRotate)
				{
					this->m_Rotate = m_fLastRotate;
					this->m_byRotateGubun = 0;  //대포 회전 중지

					if(this->m_CharaterID == CGame_Character::m_nCannonID)
					{
						//KGameSys::ReleaseMoveLock();
						KGameSys::m_fCannonTransperRotate = this->m_Rotate;
						KGameSys::m_byCannonRtating = 2;  //대포가 회전중 멈춘 상태가 되면 장전 상태가 되도록 한다.

                        KSocket::WritePacketAutoCrc(C2S_SIEGEGUNCONTROL, "b", 3);
					}

					//대포 회전 중지 패킷을 보낸다.
				}
				else
				{
					this->m_Rotate -= speed;

					if(this->m_CharaterID == CGame_Character::m_nCannonID)
					{
						KGameSys::m_fCannonTransperRotate = this->m_Rotate;
						KGameSys::m_byCannonRtating = 1;  //대포가 회전중 멈춘 상태가 되면 장전 상태가 되도록 한다.
					}
				}
			}
			else if(m_byRotateGubun == 2)
			{
				if(fTempThisRotate + speed >= fTempLastRotate)
				{
					this->m_Rotate = m_fLastRotate;
					this->m_byRotateGubun = 0;  //대포 회전 중지

					if(this->m_CharaterID == CGame_Character::m_nCannonID)
					{
						//KGameSys::ReleaseMoveLock();
						KGameSys::m_fCannonTransperRotate = this->m_Rotate;
						KGameSys::m_byCannonRtating = 2;  //대포가 회전중 멈춘 상태가 되면 장전 상태가 되도록 한다.
               
                        KSocket::WritePacketAutoCrc(C2S_SIEGEGUNCONTROL, "b", 3);
					}

					//대포 회전 중지 패킷을 보낸다.
				}
				else
				{
					this->m_Rotate += speed;

					if(this->m_CharaterID == CGame_Character::m_nCannonID)
					{
						KGameSys::m_fCannonTransperRotate = this->m_Rotate;
						KGameSys::m_byCannonRtating = 1;  //대포가 회전중 멈춘 상태가 되면 장전 상태가 되도록 한다.
					}
				}
			}
			ModelPosition();
		}
		return TRUE;
	}
#endif

	return FALSE;
}
//#endif

/**
 *  타켓을 이동시킨다.
 * \param fTime 
 * \return 
 */
BOOL	CGameTarget::MoveCharacter( float fTime)
{
	float dx, dz;
	float speed = 0;
	float mRange;
	dx = m_vPosi.x - m_vMove.x;
	dz = m_vPosi.z - m_vMove.z;
    // 이동 거리 계산
	mRange = sqrtf( dx * dx + dz * dz);

    // 이동 스피드를 계산한다?
    // 이동 거리가 1 이상일 때
	if( mRange > 1.0f)
	{
		// 유저 or 몬스터 일 때
		if( m_byKind == CK_PLAYER || m_byKind == CK_MONSTER)
		{
            /*
			speed = 40.0f;
			if( m_bRun) speed *= RUN_SPEED;
			//if( m_bRun) speed = 32000.0f / m_pKMacroCode->speedno[1];
			//else        speed = 32000.0f / m_pKMacroCode->speedno[0];
			*/

            // 스턴 상태이거나 스탑 상태이거나 잠자는 상태 일때는 움직이지 않는다.
			if( m_n64MState & CMS_STUN || m_n64MState & CMS_MOVESTOP || m_n64MState & CMS_SLEEP
				) speed = 0;

            // 스피드 값이 존재할 때 (스피드 값은 변경 사항이 있을 때 서버에서 전송해 준다)
            // 스피드 값은 이동거리 비율이다. 즉 0 이면 100%이고 20 이면 20% 줄이라는 뜻이다.
            // 이름이 speedvalue 보다 speedRate 나 speedRatio 이 더 나았을 수도
            // 이름으로 잘못 추측하지 않도록 주의
			if (m_speedValue)//m_n64MState & CMS_MOVESPEED || m_n64MState & CMS_HASTE)
			{
				int tick;
				int index;

                // 캐릭터가 뛰고 있을 때
				index = m_bRun ? 1 : 0;

                // 현재 이동 비율과 대쉬 스피드?를 더해서 총 이동 비율을 구한다.
				int nAddSpeed = m_nDashSpeed + m_speedValue;

                // 총 이동 비율이 있을 때 이동량 매크로의 값을 100분율로 나누어 틱당 이동량 계산
                // 여기소 변수명 tick 보다는 tickSpeedRate 나 tickSpeedRatio 가 나을듯 아니면 주석이라도 해놓던가                 
				if (nAddSpeed > 0)
					tick = (int)(100.f * m_pKMacroCode->speedno[index] / (nAddSpeed + 100));
				else
					tick = (int)((100 - nAddSpeed) * m_pKMacroCode->speedno[index] / 100.f);

                // 32000 은 뭔지 모르겠지만 전체 이동 거리를 32000으로 두고
                // 현재 이동 비율만큼을 나누어 실제 속도(틱당)를 구한다.
                // 이 속도는 틱당 이동 속도 임을 이해하자.
				speed = 32000.0f / tick;
			}
			else
			{
				int tick;

                // 스피드가 없을 때는 데쉬 스피드로 이동을 계산?
				if (m_bRun)
					tick = (int)(100.f * m_pKMacroCode->speedno[1] / (m_nDashSpeed + 100));
                else
					tick = (int)(100.f * m_pKMacroCode->speedno[0] / (m_nDashSpeed + 100));

                speed = 32000.0f / tick;
            }
		}
		else
		{
			ASSERT(0);
		}
	}

    // 속도가 있고 마스터가 아닐 때
    // 유저이거나 몬스터 npc 이다.
	if( speed > 0 && this != CGame_Character::m_Master)
	{
        // 몬스터는 뛰기 걷기 모션이 아닐 때 스피드를 2배 늘려주고
        // 유저는 걷기가 아닐 때 2배 모션을 늘려준다?

		int  iFast=0;

		if( m_byKind == CK_MONSTER )
		{
			if (m_ActionNo != 1 && m_ActionNo != 2)
				iFast = 2;
		}

		else if (m_byKind == CK_PLAYER)
		{
			if (m_ActionNo != 1)
				iFast =2;
		}

		if (iFast)
		{
#ifdef _DEBUG
			if (CGame_Character::m_DebugID == m_CharaterID)
			{
				float delaytime = mRange / speed ;
				TRACE("MoveCharacter FAST MOVE -> ID(%d), Range(%3.1f), time(%8.3f), delay(%5.3f)\n", m_CharaterID, mRange, g_fCurrentTime, delaytime);
			}
#endif
			speed *=iFast;
		}
	}

    // 마스터 일 때
	if( this == CGame_Character::m_Master)
	{
		int nMove = -1;        

        // 현재 위치에서 이동량 계산
		//if (speed) 
		dx = m_vPosi.x - m_vMove.x;
		dz = m_vPosi.z - m_vMove.z;
		if (m_matRotPos._31*dx + m_matRotPos._33*dz <= 0)
			speed = 0;
		
		nMove = XEngine::MovePlayer(&m_vPosi, m_matRotPos, speed, fTime, &m_bOnGround);		

        // 유저가 움직인다면
		if( nMove >= 0)
		{
            // 움직이는 방향 설정
			float fRotate	= CGame_Character::CalcRotateYaw(m_vMove, m_vPosi);

            // 거리 설정
			mRange = sqrtf(dx*dx + dz*dz);

			*(D3DXVECTOR3 *) &m_matRotPos._41 = m_vPosi;

			if (fabs(fRotate-m_Rotate) > D3DX_PI / 2) {
				//nMove = -1;
				m_vMove = m_vPosi;
			} 
			else if (mRange > 64.0f && fRotate != m_Rotate)
			{
				m_Rotate = fRotate;
				m_Pitch = CGame_Character::CalcRotatePitch(m_vMove, m_vPosi);
				ModelPosition();
			}
		}
#ifdef _SOCKET_TEST
        // 유저가 움직이고 선택된게 있다면
		if( nMove >= 0 && KGameSys::m_nSelAction == KGameSys::SK_LBUTTON && KGameSys::m_nSelUID)
		{
			CGameTarget* pTarget = CGame_Character::FindCharacter(KGameSys::m_nSelUID);
			if (pTarget)
			{
				dx = m_vPosi.x - pTarget->m_vMove.x;
				dz = m_vPosi.z - pTarget->m_vMove.z;
				mRange = sqrtf(dx*dx + dz*dz);
				if (mRange < pTarget->m_fEdgeZ * 2)
				{
					m_vMove = m_vPosi;
					//nMove = -1;
				}
			}
		}

        // 서버에 메시지를 날린
		CGame_Character::Send_Move(nMove);
#endif
		if( nMove < 0)
		{
			m_MoveGubun = 0;
			if( m_ActionNo == 1) ModelChange( 0); // DEF_THIEF_DIOB_081002 // 걷기/뛰기
			return false;
		}
		else
			return true;
	}
    // 마스터가 아니고 이동 스피드가 있을 때 이동 시켜 준다.    
	else if( speed)
	{
		float rangeT, rangeM;
		rangeT = speed * fTime;
		if (mRange < rangeT)
			rangeM = mRange;
		else
			rangeM = rangeT;

		m_Rotate = CGame_Character::CalcRotateYaw(m_vMove, m_vPosi);
		m_Pitch = CGame_Character::CalcRotatePitch(m_vMove, m_vPosi);
		m_vPosi.x -= (rangeM * sinf(m_Rotate));
		m_vPosi.z -= (rangeM * cosf(m_Rotate));
		m_vPosi.y += (rangeM * sinf(m_Pitch));


		ModelPosition();

		return true;
	}
    // 이동 스피드가 없을 때
	else
	{
		m_vPosi = m_vMove;
		ModelPosition();

		//MoveEnd();
		m_MoveGubun = 0;
		if( m_byKind == CK_MONSTER)
		{
			m_dwWalk = 0;
			if( m_AttackAfterNo)
			{
				m_AttackAfterNo = 0;
				ModelAttack( m_AttackID, 0xffff, m_bAttackSuccess, 0);
			}
			else if( m_iDie == 0 && ( m_ActionNo == 1 || m_ActionNo == 2))
			{
				if( m_byEnd) ModelChange( 0); // DEF_THIEF_DIOB_081002 // 걷기/뛰기
				else         m_dwWalk = 300;
			}
		}
		else if( m_byKind == CK_PLAYER)
		{
			if( m_AttackAfterNo)
			{
				m_AttackAfterNo = 0;
				ModelAttack( m_AttackID, 0xffff, m_bAttackSuccess, 0);
			}
			else if( m_byEnd && m_iDie == 0 && m_ActionNo == 1) ModelChange( 0); // DEF_THIEF_DIOB_081002 // 걷기/뛰기
		}
		else ASSERT(0);

		return false;
	}
}

void	CGameTarget::MoveEnd()
{
	if (m_MoveGubun == 0 || this != CGame_Character::m_Master) return;

	m_MoveGubun = 0;
#ifdef _DEBUG
	TRACE("MoveEnd() -> ID(%d), ActionNo(%d), time(%8.3f)\n", m_CharaterID, m_ActionNo, g_fCurrentTime);
#endif
	if (m_iDie == 0)
	{
		if (!m_byEnd || m_vMove != m_vPosi)
		{			
			m_vMove=m_vPosi;
#ifdef _SOCKET_TEST
			CGame_Character::Send_Move(-1);
#endif
			ModelPosition();
		}
	}
}

void CGameTarget::ModelPosition()
{
	if( KGameSys::ChkCastleMonster( this)
		) return;


	D3DXMATRIX mScale;
	D3DXMATRIX mRotation;

	if( !m_pKMacroCode) return;


	D3DXMatrixScaling(&mScale, m_pKMacroCode->scale[0], m_pKMacroCode->scale[0], m_pKMacroCode->scale[0]);
	if (m_pKMacroCode->boneno == 3)
		D3DXMatrixRotationYawPitchRoll(&mRotation, m_Rotate, m_Pitch, 0);
	else
		D3DXMatrixRotationY(&mRotation, m_Rotate);
	D3DXMatrixMultiply(&m_matrix, &mRotation, &mScale);	

	D3DXVECTOR3	vCenter;
	D3DXVec3TransformNormal(&vCenter, &m_vCenterOffset, &m_matrix);
	vCenter += m_vPosi;
	MoveCenter(vCenter);

	m_matrix._41 = m_vPosi.x;
	m_matrix._42 = m_vPosi.y;
	m_matrix._43 = m_vPosi.z;

	m_matRotPos = mRotation;
	m_matRotPos._41 = m_vPosi.x;
	m_matRotPos._42 = m_vPosi.y;
	m_matRotPos._43 = m_vPosi.z;

	D3DXMatrixInverse(&m_inverse, NULL, &m_matrix);
}

void CGameTarget::ModelPosition_Init()
{
	D3DXMATRIX mScale;
	D3DXMATRIX mRotation;
	
	D3DXMatrixScaling(&mScale, m_pKMacroCode->scale[0], m_pKMacroCode->scale[0], m_pKMacroCode->scale[0]);
	if (m_pKMacroCode->boneno == 3)
		D3DXMatrixRotationYawPitchRoll(&mRotation, m_Rotate, m_Pitch, 0);
	else
		D3DXMatrixRotationY(&mRotation, m_Rotate);
	D3DXMatrixMultiply(&m_matrix, &mRotation, &mScale);	

	D3DXVECTOR3	vCenter;
	D3DXVec3TransformNormal(&vCenter, &m_vCenterOffset, &m_matrix);
	vCenter += m_vPosi;
	MoveCenter(vCenter);

	m_matrix._41 = m_vPosi.x;
	m_matrix._42 = m_vPosi.y;
	m_matrix._43 = m_vPosi.z;

	m_matRotPos = mRotation;
	m_matRotPos._41 = m_vPosi.x;
	m_matRotPos._42 = m_vPosi.y;
	m_matRotPos._43 = m_vPosi.z;

	D3DXMatrixInverse(&m_inverse, NULL, &m_matrix);
}


void CGameTarget::FrameMove( DWORD dwTime)
{
	KGameSys::ChkSystemCorrupt();


	
	if (m_blinkTimer > 0)
	{
		m_blinkTime += dwTime;

		if ((m_blinkTime / m_blinkTimer) & 1)
			m_fBlendOpacity = (float)(m_blinkTime % m_blinkTimer) / m_blinkTimer;
		else
			m_fBlendOpacity = 1.0f - (float)(m_blinkTime % m_blinkTimer) / m_blinkTimer;
	}
	else
	{
		m_fBlendOpacity = 1.0f;
	}

	if (m_blendInTimer != m_blendInTime)
	{
		m_blendInTime += dwTime;
		if (m_blendInTime > m_blendInTimer)
			m_blendInTime = m_blendInTimer;		

		m_fBlendOpacity = (float)m_blendInTime / m_blendInTimer;		
	}

	if (m_blendOutTimer != m_blendOutTime)
	{
		m_blendOutTime += dwTime;
		if (m_blendOutTime > m_blendOutTimer)
			m_blendOutTime = m_blendOutTimer;

		m_fBlendOpacity = 1.0f - (float)m_blendOutTime / m_blendOutTimer;
	}	
	

	if (m_fBlendOpacity != 1.0f)
		m_dwFlags |= F_BLEND_OPACITY;
	else
		m_dwFlags &= ~F_BLEND_OPACITY;

	if (m_pFont)
	{		
		if (( !(m_dwGState & CGS_ONPK) && !KMainCharInfo::m_bCastle) || m_byKind != CK_PLAYER)
			m_bShowName = FALSE;
		
		
        // 디버그 시스템에서 사용하는데 이건 거의 사용안한다.
		if (KDebugingSystem::m_bShowMonsterName)
		{
			if( m_byKind == CK_MONSTER )
				m_bShowName = TRUE;

			if (m_bShowName)
			{
				D3DXVECTOR3 v = *GetEffectBoneTranslation(EFFECTBONE_HEAD) + D3DXVECTOR3(0, m_pKMacroCode->scale[1], 0);
				m_pFont->SetWorld(&v);
			}
			else if (m_bRender && ((m_dwLife > dwTime) && !m_bShowName))
			{
				m_dwLife -= dwTime;

				D3DXVECTOR3 v = *GetEffectBoneTranslation(EFFECTBONE_HEAD) + D3DXVECTOR3(0, m_pKMacroCode->scale[1], 0);
				m_pFont->SetWorld(&v);
			}
			else
			{
				m_dwLife = 0;		
				SAFE_DELETE(m_pFont);
			}
		}
		else
		{
            // 캐릭터의 닉네임을 표시해 준다.
			if (m_bRender && m_bShowName && (m_byKind == CK_PLAYER))
			{
				D3DXVECTOR3 v = *GetEffectBoneTranslation(EFFECTBONE_HEAD) + D3DXVECTOR3(0, m_pKMacroCode->scale[1], 0);
				m_pFont->SetWorld(&v);
			}
            // 캐릭터외 몬스터등의 닉네임을 표시 해 준다.
			else if (m_bRender && ((m_dwLife > dwTime) && !m_bShowName)) // DEF_S34_DIOB_080424_08
			{
				m_dwLife -= dwTime;

                D3DXVECTOR3 v = *GetEffectBoneTranslation(EFFECTBONE_HEAD) + D3DXVECTOR3(m_pKMacroCode->scale[2], m_pKMacroCode->scale[1], m_pKMacroCode->scale[3]);
				m_pFont->SetWorld(&v);
			}
			else
			{
				m_dwLife = 0;		
				SAFE_DELETE(m_pFont);
			}
		}
	}
	else
	{
		if (m_bRender && m_byKind == CK_PLAYER)
		{
			// 자객상태이거나 자기자신이 공성전 중일때는...
			if (m_dwGState & CGS_ONPK)
			{
				if(m_n64MState != CMS_HIDE_CANNON)
				{
					SetTip(m_pCharaterName, KGameSys::TEXTCOLOR_RED, 0, 1);
				}
			}
			else if (KMainCharInfo::m_bCastle)
			{
				std::strstream line;
				line << "[" << m_pCharaterName << "]" << std::ends;
				if(m_n64MState != CMS_HIDE_CANNON)
				{
					SetTip(line.str(), KGameSys::TEXTCOLOR_RED, 0, 1);
				}
			}
		}
	}

	if (m_pFontEX)
	{
		// 밑에 주석을 풀면 현재 화면에 보이는 캐릭터의 좌판명만 보인다.
//		if (m_bRender)			
//			m_pFontEX->m_bRender = TRUE;
//		else
//			m_pFontEX->m_bRender = FALSE;

		if (m_byKind == CK_PLAYER && (m_dwGState & CGS_ONSTALL))
		{
			D3DXVECTOR3 v = *GetEffectBoneTranslation(EFFECTBONE_HEAD) + D3DXVECTOR3(0, m_pKMacroCode->scale[1] + 3.0f, 0);
			m_pFontEX->SetWorld(&v);
		}
		else
		{
			SAFE_DELETE(m_pFontEX);		
		}
	}

	if (m_DamageTime)
	{
		if (m_DamageTime > dwTime)
			m_DamageTime -= dwTime;
		else
			m_DamageTime = 0;
	}

	double animationMilliseconds = dwTime;
	if (m_byKind == CK_PLAYER)
	{
		if (m_bRun && m_ActionNo == 1)
		{
			animationMilliseconds *= RUN_SPEED;
		}	

        // 캐릭터가 현재 위치와 이동위치가 동일 할 때?
		if (m_ActionNo == 1 && m_vMove == m_vPosi)
		{
			if (m_nDontMove_Count == 0)			
				m_nDontMove_Count = GetTickCount();			
			else if (GetTickCount() - m_nDontMove_Count > 5000)
			{
				ModelChange(0);
				m_nDontMove_Count = 0;
			}
		}
		else
			m_nDontMove_Count = 0;

			//dwTime =  DWORD(dwTime * m_pKMacroCode->speedno[0]/m_pKMacroCode->speedno[1]);
		if (m_MoveGubun == 0 && m_bSkillNo > 1 && m_ActionNo == GO_SKILL && m_AttackID)
		{
			CGameTarget * pTarget =  CGame_Character::FindCharacter(m_AttackID);
			if (pTarget)
			{
				m_vAttack = *GetEffectBoneTranslation(EFFECTBONE_SPINE1); // DEF_THIEF_DIOB_081002 거점이동
				float fRotate = CGame_Character::CalcRotateYaw(m_vAttack, m_vPosi);
				if (m_Rotate != fRotate)
					ModelPosition();
			}
		}
	}
	else if( m_byKind == CK_MONSTER )
	{
		if (m_dwWalk && m_MoveGubun == 0 && m_iDie == 0 && (m_ActionNo == 1 || m_ActionNo == 2))
		{
			if (m_dwWalk > dwTime)
			{
				m_dwWalk -= dwTime;
			}
			else
			{
				m_dwWalk = 0;
#ifdef _DEBUG
				if (CGame_Character::m_DebugID == m_CharaterID)
					TRACE("MoveCharacter -> Walk END ID(%d), time(%8.3f)\n", m_CharaterID, g_fCurrentTime);
#endif
				ModelChange(0); // DEF_THIEF_DIOB_081002 // 걷기/뛰기 //
			}
		}
		//if (m_ActionNo == 2)
		//	dwTime =  DWORD(dwTime * 800.0f/m_pKMacroCode->speedno[1]);
		//else if (m_ActionNo == 1)
		//	dwTime =  DWORD(dwTime * 1600.0f/m_pKMacroCode->speedno[0]);		
	}
	else if (m_byKind == CK_NPC) {}
	else { ASSERT( 0); }
	BOOL bShowEffect = FALSE;
	if( abs( XSystem::m_nFrameNumber - m_nFrameNumber) <= 1) bShowEffect = TRUE;
	m_dwFlags &= ~F_FORCE_AMBIENT;
	////////////////////////////////////////////////////////////////////////// 파티클 해제
	if( !( m_n64MState & CMS_POISON) && m_hPoisonSprite != -1)						{ g_particleEntityManager.RemoveParticle( m_hPoisonSprite, false); m_hPoisonSprite = -1; }
	if( ! (m_n64MState & CMS_STUN) && m_hStunSprite != -1)							{ g_particleEntityManager.RemoveParticle( m_hStunSprite, false); m_hStunSprite = -1; }
	////////////////////////////////////////////////////////////////////////// FX 해제
	if( !( m_n64MState & CMS_SLEEP) && m_hSleepFx != -1)							{ g_fxEntityManager.RemoveFx( m_hSleepFx); m_hSleepFx = -1; }
	if( !( m_n64MState & CMS_CTDEFENSEPER) && m_hDefensePerFx != -1)				{ g_fxEntityManager.RemoveFx( m_hDefensePerFx); m_hDefensePerFx = -1; }
	if( !( m_n64MState & CMS_MOVESTOP) && m_hMoveStopFx != -1)						{ g_fxEntityManager.RemoveFx( m_hMoveStopFx); if( bShowEffect) g_fxEntityManager.AddFxToTarget( "effect_ef083a2", m_CharaterID); m_hMoveStopFx = -1; }
	//////////////////////////////////////////////////////////////////////////
	if( m_nCurHP > 0
        )
	{
		if( m_n64MState & CMS_MOVESPEED || m_n64MState & CMS_HASTE || m_speedValue)
		{
			int index, tick;
			index = m_ActionNo == 2 ? 1 : 0;
			if( m_speedValue > 0 && m_ActionNo == 1) tick = ( int)( 100.f * m_pKMacroCode->speedno[ index] / ( m_speedValue + 100));
			else if( m_speedValue < 0) tick = ( int)( ( 100 - m_speedValue) * m_pKMacroCode->speedno[ index] / 100.f);
			else tick = m_pKMacroCode->speedno[ index];
			animationMilliseconds *= static_cast<double>(m_pKMacroCode->speedno[index]) / tick;
		}
		if( m_n64MState & CMS_POISON)                     { if( m_hPoisonSprite == -1 && bShowEffect) m_hPoisonSprite = g_particleEntityManager.AddParticleToTargetBone( "poison_bubble", m_CharaterID, EFFECTBONE_SPINE1, false, D3DXVECTOR3( 0, 0, 0), false); }
		if( m_n64MState & CMS_STUN)
		{
			if( m_hStunSprite == -1 && bShowEffect)
				m_hStunSprite = g_particleEntityManager.AddParticleToTargetBone( "stun", m_CharaterID, EFFECTBONE_HEAD, false, D3DXVECTOR3( 0, 7, 0), false);
		}
		if( m_n64MState & CMS_SLEEP)                      { if( m_hSleepFx == -1 && bShowEffect)      m_hSleepFx = g_fxEntityManager.AddFxToTarget( "effect_ef114a", m_CharaterID, false); }
		if( m_n64MState & CMS_CTDEFENSEPER)               { if( m_hDefensePerFx == -1 && bShowEffect) m_hDefensePerFx = g_fxEntityManager.AddFxToTarget( "effect_ef025", m_CharaterID, false); }
		if( m_n64MState & CMS_MOVESTOP)                   { if( m_hMoveStopFx == -1 && bShowEffect)   m_hMoveStopFx = g_fxEntityManager.AddFxToTarget( "effect_ef083a", m_CharaterID, false); }

		//
		// ambient 색 바꾸기, 여러개가 겹칠경우 평균색을 구함
		//
		D3DXCOLOR colors[ 3];
		int numColors = 0;
		if( m_n64MState & CMS_MOVESPEED || m_n64MState & CMS_MOVESTOP) { colors[ numColors++] = D3DXCOLOR(0.f, 0.5f, 0.5f, 1.f); m_dwFlags |= F_FORCE_AMBIENT; }
		if( m_n64MState & CMS_POISON) { colors[ numColors++] = D3DXCOLOR(0.f, 0.5f, 0.0f, 1.f); m_dwFlags |= F_FORCE_AMBIENT; }
		if( numColors > 0)
		{
			int i;
			m_ambientColor = D3DXCOLOR( 0.f, 0.f, 0.f, 0.f);
			for( i=0; i < numColors; i++) m_ambientColor += colors[ i];
			m_ambientColor.r /= numColors;
			m_ambientColor.g /= numColors;
			m_ambientColor.b /= numColors;
			m_ambientColor.a = 1.f;
		}
	}
#ifdef _SOCKET_TEST
	if (this == CGame_Character::m_Master)
	{
		if (this->m_iDie == 0)
		{
			if (CGame_Character::m_bNextAttackTime_IsSkill)
			{
				CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;
				if (CGame_Character::m_fSkillTime < g_fCurrentTime)
					CGame_Character::Send_Skill(CGame_Character::m_nNextAttackTime_SkillNumber , 0);
			}
            // 캐스팅 상태가 아니고 스킬 사용 상태일 때 몹에게 쫓아가거나 스킬을 발동한다.
			else if (m_ActionNo == GO_SKILL && CGame_Character::m_bSkillCast == 0)
			{
				CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;


				//if (KGameSys::m_nSelKind == CK_MONSTER)
				{
					if( CGame_Character::m_fSkillTime < g_fCurrentTime)
					{
						if( KGameSys::m_byPileSkill_TypeB_Cast == 1)
							KGameSys::DrawPileSkillBar();
						else
							CGame_Character::Send_Skill( CGame_Character::m_Master->m_bSkillNo , 1); // 도적 ★ 거점이동 //.발동
					}
					else if (KGameSys::m_byPileSkill_TypeB_Cast == 1)
						KGameSys::DrawPileSkillBar();
					else if (KGameSys::m_byPileSkill_TypeB_Cast == 2)
						CGame_Character::Send_Skill(CGame_Character::m_Master->m_bSkillNo , 1);
				}					
			}
			else if (CGame_Character::m_bAttackAuto)
			{
				if (KGameSys::m_nSelAction == KGameSys::SK_LBUTTON)
				{
					if( KGameSys::m_nSelKind == CK_MONSTER )
					{
						CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;
						float s_diff = g_fCurrentTime - CGame_Character::m_fAttackTime;
						float s_delay = m_fWeaponDelay;
					//	s_delay = CGame_Character::m_pJobSys->m_fDelayTime;

						if (CGame_Character::m_Master->m_nAddAttackSpeed)
						{
							if (CGame_Character::m_Master->m_nAddAttackSpeed > 0)
								s_delay = (float)(100.f * s_delay / (CGame_Character::m_Master->m_nAddAttackSpeed + 100));
							else
								s_delay = (float)((100 - CGame_Character::m_Master->m_nAddAttackSpeed) * s_delay / 100.f);
						}

						if (s_diff > s_delay)
						{
							if (KGameSys::SendAttack())
							{
								//TRACE("Auto Attack True -> ID(%d), time(%8.3f)\n", KGameSys::m_nSelUID, g_fCurrentTime);
								if (CGame_Character::m_Master->m_ActionNo == 8)
									return;
							}
							else
							{
								//TRACE("Auto Attack False -> ID(%d), time(%8.3f)\n", KGameSys::m_nSelUID, g_fCurrentTime);
								//CGame_Character::m_bAttackAuto = false;
								SHORT mchKey = ((0xFFF0 & GetAsyncKeyState(VK_SHIFT)) ? 1 : 0);
								CGameTarget* pTarget = CGame_Character::FindCharacter(KGameSys::m_nSelUID);
								if (pTarget && pTarget->m_iDie == 0)
									KGameSys::OnLButtonDown(pTarget, pTarget->m_vPosi, mchKey);
							}
						}
					}
					else if (KGameSys::m_nSelKind == CK_PLAYER)
					{				
						if (KGameSys::IsPlayerAttack())
						{
							CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;
							float s_diff = g_fCurrentTime - CGame_Character::m_fAttackTime;
							float s_delay = m_fWeaponDelay;						

							if (s_diff > s_delay)
							{
								if (KGameSys::SendAttack_Player())
								{							
									if (CGame_Character::m_Master->m_ActionNo == 8)
										return;
								}
								else
								{							
									SHORT mchKey = ((0xFFF0 & GetAsyncKeyState(VK_SHIFT)) ? 1 : 0);
									CGameTarget* pTarget = CGame_Character::FindCharacter(KGameSys::m_nSelUID);
									if (pTarget && pTarget->m_iDie == 0)
										KGameSys::OnLButtonDown(pTarget, pTarget->m_vPosi, mchKey);
								}
							}
						}
						else
						{
							CGame_Character::m_bAttackAuto = false;
							CGame_Character::Send_Move(-2);
						}							
					}
					else
					{
						CGame_Character::m_bAttackAuto = false;
						CGame_Character::Send_Move(-2);
					}
				}
				else if (KGameSys::m_nSelAction == KGameSys::SK_RBUTTON)
				{
					KMacro::CSkill* pSkill = 0;
					BYTE	bSkillNo = KGameSys::GetSelSkillActionNumber();

					//if (CGame_Character::m_Master->m_bSkillNo == KGameSys::GetSelSkillActionNumber())
					if (CGame_Character::m_Master->m_bSkillNo == 0 || CGame_Character::m_Master->m_bSkillNo == bSkillNo)
                           if( bSkillNo >= 64)
      
							pSkill = KMacro::FindShinsuSkill(CGame_Character::m_Master->m_metamoType, bSkillNo);
						else
							pSkill = KMacro::FindSkill(bSkillNo);

					if( ( KGameSys::m_nSelKind == CK_MONSTER || KGameSys::m_nSelKind == CK_PLAYER )
						&& pSkill && pSkill->m_byMotion[2] == KMacro::CSkill::SA_ATTACKAUTO && CGame_Character::m_bSkillCast != 0 )
					{
						if (KGameSys::m_nSelKind == CK_PLAYER)
						{
							if (KGameSys::IsPlayerAttack())
							{
								CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;
								if (pSkill->WantShowTimer() == FALSE)
								{
									CGame_Character::m_bAttackAuto = false;
									CGame_Character::Send_Skill(bSkillNo, 0);
								}
							}
							else
							{
								CGame_Character::m_bAttackAuto = false;
								CGame_Character::Send_Move(-2);
							}
						}
						else if (KGameSys::m_nSelKind == CK_MONSTER )
						{
							CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;
							if (pSkill->WantShowTimer() == FALSE)
							{
								CGame_Character::m_bAttackAuto = false;
								CGame_Character::Send_Skill(bSkillNo, 0);
							}
						}
					}
					else
					{
#ifdef _DEBUG
						TRACE("AttackAuto, fail 2, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif
						CGame_Character::m_bAttackAuto = false;
						CGame_Character::Send_Move(-2);							
					}					
				}
				else
				{
#ifdef _DEBUG
					TRACE("AttackAuto, fail 3, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif
					CGame_Character::m_bAttackAuto = false;
					CGame_Character::Send_Move(-2);
				}
			}
		}
		ReactBattleSystem::SetTarget();
	}
#endif // _SOCKET_TEST

	animationMilliseconds += m_animationMillisecondRemainder;
	const DWORD animationTime = static_cast<DWORD>(animationMilliseconds);
	m_animationMillisecondRemainder = animationMilliseconds - animationTime;
	CModel::FrameMove(animationTime);

	m_effectBoneMatrixUpdated = false;
}

// 화염 폭풍, 얼음 폭풍, 번개 폭풍
void	CGameTarget::OnAnimationOption(CKeyFrame *pKeyFrame)
{

	char * szFind;
	char * szFind_NR;

	if (pKeyFrame->m_fMotionNo > -1.0f)
	{
		m_fMotionNo = pKeyFrame->m_fMotionNo;
	}
	if (pKeyFrame->m_strSoundNo)
	{
		// 걷기/뛰기 사운드를 읽을때 착용하고 있는 신발을 등급을 확인하고 등급에 맞는 사운드로 읽는다.
		if (KGameSys::m_bDebugClient)
		{
			if (strstr(pKeyFrame->m_szOption, "(*SOUND efc001)"))
			{
				if (m_byKind == CK_PLAYER)
				{
					CGameUser *pUser = (CGameUser *)this;
					char soundName[32];

					if (pUser->m_metamoType != METAMO_ORIGIN)
					{
						sprintf(soundName, "exstep%d", RANDOM_INT(1, 4));
					}
					else
					{
						if (!pUser->m_ClothesGubun[0])
						{
							sprintf(soundName, "footstep%d", RANDOM_INT(1, 4));
						}
						else
						{
							//KMacro::CItem* pItem = KMacro::FindItem(m_nBootsItemIndex);
							if (pUser->m_JobNo == 0)
								sprintf(soundName, "ironstep%d", RANDOM_INT(1, 4));
							else
								sprintf(soundName, "lthrstep%d", RANDOM_INT(1, 4));
						}
					}

					XSoundSystem::PlaySound(soundName, m_vPosi, TRUE);
				}
			}
			else
				XSoundSystem::PlaySound(pKeyFrame->m_strSoundNo, m_vPosi, TRUE);
		}
		else
			XSoundSystem::PlaySound(pKeyFrame->m_strSoundNo, m_vPosi, TRUE);
	}

	BOOL bShowEffect = FALSE;
	CGameTarget *pAttackTarget = CGame_Character::FindCharacter(m_AttackID);
	if (!m_nFrameNumber || abs(XSystem::m_nFrameNumber - m_nFrameNumber) <= 1 ||
		(pAttackTarget && abs(XSystem::m_nFrameNumber - pAttackTarget->m_nFrameNumber) <= 1))
		bShowEffect = TRUE;

//	int d = abs(XSystem::m_nFrameNumber - m_nFrameNumber);
//	if (d != 0)
//		KGameSys::AddNoticeString(va("D=%d %s", d, m_pCharaterName), KGameSys::TEXTCOLOR_GREEN);

	if (strstr(pKeyFrame->m_szOption, "(*EFFECT_"))
	{
		D3DXMATRIX matWorld, matAttack;
		float mRotate, mPitch;

		D3DXMATRIX *matEffect = GetEffectBoneMatrix(EFFECTBONE_EFFECT);

		D3DXMatrixIdentity(&matAttack);

		// Effect Position
		if (m_ActionNo == GO_ATTACK || m_ActionNo == GO_SKILL)
		{
			D3DXVECTOR3 vFrom, vTo, vPick;
			float fLen = 0;
			CGameTarget* pAttackTarget = CGame_Character::FindCharacter(m_AttackID);
			if (pAttackTarget)
			{
				D3DXMATRIX * vMatrix[2];
				vMatrix[0] = GetEffectBoneMatrix(EFFECTBONE_SPINE1); // DEF_THIEF_DIOB_081002 공격
				vMatrix[1] = pAttackTarget->GetEffectBoneMatrix(EFFECTBONE_HEAD);
				vFrom = D3DXVECTOR3(vMatrix[0]->_41, vMatrix[0]->_42, vMatrix[0]->_43);
				vTo = D3DXVECTOR3(vMatrix[1]->_41, vMatrix[1]->_42, vMatrix[1]->_43);
				D3DXVECTOR3 vTemp = vTo - vFrom;
				fLen = fabs(D3DXVec3Length(&vTemp));
				if (fLen > 8)
				{
					D3DXVec3Normalize(&vTemp, &vTemp);
					vTemp *= 4;
					vFrom += vTemp;
					vTo -= vTemp;
				}
				else if (fLen > 4)
				{
					D3DXVec3Normalize(&vTemp, &vTemp);
					vTemp *= 4;
					vFrom += vTemp;
				}
			}
			else
			{
				D3DXMATRIX * vMatrix;
				vMatrix = GetEffectBoneMatrix(EFFECTBONE_EFFECT);
				vTo.x = vMatrix->_41;
				vTo.y = vMatrix->_42;
				vTo.z = vMatrix->_43;
				vFrom = m_vPosi;
				vFrom.y = vTo.y;
			}

			XEngine::ACTION action=XEngine::COLLISION;
			vPick=D3DXVECTOR3(0, 0, 0);
			D3DXVECTOR3 vWorld;
			if (XEngine::Pick(&vPick, vFrom, vTo, action))
				vWorld = vPick ;
			else
				vWorld = vTo;

			if (fLen > 4) // (pTarget && pTarget->m_iDie == 0)
			{
				mRotate = CGame_Character::CalcRotateYaw(vFrom, vWorld);
				mPitch = CGame_Character::CalcRotatePitch(vFrom, vWorld);//+D3DX_PI;
			}
			else
			{
				mRotate = m_Rotate;
				mPitch = m_Pitch+D3DX_PI;
			}
			D3DXMatrixRotationYawPitchRoll(&matAttack, mRotate, 0, 0);
			matAttack._41 = vWorld.x;
			matAttack._42 = vWorld.y;
			matAttack._43 = vWorld.z;
		}
		else
		{
				mRotate = m_Rotate;
				mPitch = m_Pitch+D3DX_PI;
			D3DXMatrixRotationYawPitchRoll(&matAttack, mRotate, 0, 0);
			matAttack._41 = matEffect->_41;
			matAttack._42 = matEffect->_42;
			matAttack._43 = matEffect->_43;
		}

		D3DXMatrixRotationYawPitchRoll(&matWorld, mRotate, mPitch, 0);
		matWorld._41 = matEffect->_41;
		matWorld._42 = matEffect->_42;
		matWorld._43 = matEffect->_43;
		
		if (bShowEffect)
		{
			if (pKeyFrame->m_strEffectModel)
			{
				BYTE gubun = 0;


#ifdef _SOCKET_TEST
                // 공격이 성공하고 타켓이 있을 때 
				if (m_bAttackSuccess && pAttackTarget)
#endif

				{
					if (strnicmp(pKeyFrame->m_strEffectModel, "skill_", 6) == 0)
						gubun = 1;
					if (strnicmp(pKeyFrame->m_strEffectModel, "effect_attack", 13) == 0 
						|| strnicmp(pKeyFrame->m_strEffectModel, "skill_", 6) == 0)
					{
						if (m_bRender)
						{
							if (m_bAttackSuccess & 2 && gubun == 0)
							{
								char szAttack[64];
								strcpy(szAttack, pKeyFrame->m_strEffectModel);
								if (szAttack[strlen(szAttack)-1] == ')')
									szAttack[strlen(szAttack)-1] = 0;
								strcat(szAttack, "_c");
								
								pG_EffectGroup.AddTarget(szAttack, m_AttackID, &matAttack, gubun);
							}
							else
							{


                                // 공격시에 피튀기는 이펙트를 붙여준다.
								pG_EffectGroup.AddTarget(pKeyFrame->m_strEffectModel, m_AttackID, &matAttack, gubun);
							}

							if (m_bAttackSuccess & 8)
								g_fxEntityManager.AddFxToTarget("palsy dmg2", m_AttackID);
						}
					}
					else if (m_bRender)
					{
						pG_EffectGroup.AddTarget(pKeyFrame->m_strEffectModel, m_AttackID, &matWorld, gubun);
					}
				}
			}
			if (strstr(pKeyFrame->m_szOption, "(*EFFECT_ARROW)")) // 화살 이펙트( diob)
			{
				{
					/*
					1.시전 이펙트 생성
					2.주 이펙트 생성 시에
					2번 만들어져서 OnCrash()의 ActionDamage()가 두번 호출된다. 이를 방지하기 위한 처리
					스킬 27번은 강력한 침묵이라는 달궁 스킬이다. 몬가 Flow의 전체적이 리뉴얼이 필요하다.
					*/

					CGameTarget* pAttackTarget = CGame_Character::FindCharacter( m_CharaterID );
					if ( pAttackTarget->m_bSkillNo != 27 )
					{
						g_effectEntityManager.CreateEffect(ET_ARROW, m_CharaterID, m_AttackID, m_bAttackSuccess);
					}
				}
			}
			else if (strstr(pKeyFrame->m_szOption, "(*EFFECT_STONE)"))
			{
				g_effectEntityManager.CreateEffect(ET_STONE, m_CharaterID, m_AttackID, m_bAttackSuccess);
			}

			szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_EXPLOSION");
			if (m_bRender && szFind)
			{
				int iEffectNo = atoi(szFind+18);
				if (KGameSys::IsAdultVersion() || iEffectNo != EXPLOSION_ATTACK)
					CEffect_Explosion::AddExplosion(iEffectNo, matWorld, m_CharaterID, GetEffectBoneMatrix(EFFECTBONE_HEAD));
			}

			szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_BEHEAD");
			// 중문버젼은 성인버젼이랑 상관없이 참수시 피가 나오게 한다
			if( m_bRender && szFind && ( KGameSys::IsAdultVersion() || KGameSys::ChkCountryCode( KGameSys::CHI)))
			{
				szFind += 15;
				ASSERT( m_byKind == CK_MONSTER );
				D3DXVECTOR3  direction = D3DXVECTOR3(-sinf(m_Rotate), 1.5f, -cosf(m_Rotate));
				direction *= 5;

				D3DXVECTOR4  rndVariance(fabs(direction.z), fabs(direction.x), 15.f, 1.0f);
				D3DXVECTOR4 mHalfGravity(0.0f, -6.0f, 0.0f, 0.0f);
				int   iGubun = CToken::tokenint(szFind, 0) ;
				float mTime = CToken::tokenfloat(szFind, 1) ;
				int   iLength = CToken::tokenint(szFind, 2) ;
				float fSize = CToken::tokenint(szFind, 3) * 1.0f ;
				// 몸통
				if (iGubun == 0)
				{
					D3DXVECTOR4 pOut;
					D3DXVECTOR3 vTemp1, vTemp2, vTemp3;
					D3DXMATRIX * vMatrix;
					vMatrix = GetEffectBoneMatrix(EFFECTBONE_SPINE1);
					vTemp1.x = vMatrix->_41;
					vTemp1.y = vMatrix->_42;
					vTemp1.z = vMatrix->_43;

					// x ->상하 y -> 우좌 z -> 앞뒤
					vTemp2 = D3DXVECTOR3(1, 0, 0.0f);
					D3DXVec3Transform(&pOut, &vTemp2, vMatrix);
					D3DXVECTOR3 vWorld = (D3DXVECTOR3)pOut;
					if (vWorld.y <= m_vPosi.y)
						vWorld.y = 1;

					float fHeight = vWorld.y - m_vPosi.y;
					if (fHeight > 0)
					{
						//iLength = (int)(dwTime * m_pGCode->scale) ;
						direction = vWorld - vTemp1;
						rndVariance = D3DXVECTOR4(fabs(direction.z)*20.0f, fabs(direction.x)*20.0f, 20.f, 1.0f);
						mHalfGravity = D3DXVECTOR4(0.0f, -6.0f, 0.0f, 0.0f);

						CEffect_Particle::AddParticle(vWorld, rndVariance, direction, mHalfGravity, fHeight, mTime, iLength, fSize, 0);
					}
				}
				// 머리
				if (iGubun == 1)
				{
					D3DXVECTOR3 vWorld = D3DXVECTOR3(&matEffect->_41);
					float fHeight = vWorld.y - m_vPosi.y;
					if (fHeight > 0)
					{
						float   random;
						random = D3DX_PI * 2.0f * static_cast<float>(rand())/RAND_MAX;
						direction = D3DXVECTOR3(-sinf(random), 1.0f, -cosf(random));
						D3DXVECTOR4  rndVariance(fabs(direction.z)*5.0f, fabs(direction.x)*5.0f, 15.f, 1.0f);
						D3DXVec3Normalize(&direction, &direction);
						D3DXVECTOR4 mHalfGravity(0.0f, -6.0f, 0.0f, 0.0f);

						CEffect_Particle::AddParticle(vWorld, rndVariance, direction, mHalfGravity, fHeight, mTime, iLength, fSize, 0);

					}
				}
			}
			if (strstr(pKeyFrame->m_szOption, "(*EFFECT_DAMAGE)"))
			{
                // 회피가 될때 발동 되어 지는 액션이다.
                // 공격을 하는 id를 넘겨주면 해당 id를 가진 타켓이 회피를 하게 된다.
                // 기본 모션(0번액션) 일 때만 회피가 발동이 되므로 주의!
				CGame_Character::ActionDamage(m_AttackID, this); // DEF_S34_DIOB_080424_13
			}


			if (m_bRender)
			{
				if (szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_SPRITE_CAMERA_CENTER"))
				{
					szFind += 29; //+= strlen("(*EFFECT_SPRITE_CAMERA_CENTER")

					const char *rawname = CToken::tokenchar(szFind, 0);
					char name[256];
					int pos = strcspn(rawname, ")");

					strncpy(name, rawname, pos);
					name[pos] = 0;

					if (m_numPrtHandles < MAX_EFFECT_PARTICLES)
					{
						m_prtHandles[m_numPrtHandles] = g_particleEntityManager.AddParticleToCameraCenter(name);
						m_numPrtHandles++;
					}
				}

				if (szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_SPRITE"))
				{
					szFind += 15; //+= strlen("(*EFFECT_SPRITE")

					const char *rawname = CToken::tokenchar(szFind, 0);
					char name[256];
					int pos = strcspn(rawname, " ");

					strncpy(name, rawname, pos);
					name[pos] = 0;

					int effectBoneIndex = CToken::tokenint(szFind, 1);
					ASSERT(effectBoneIndex < EFFECTBONE_COUNT);

					D3DXVECTOR3 offset;
					offset.x = CToken::tokenfloat(szFind, 2);
					offset.y = CToken::tokenfloat(szFind, 3);
					offset.z = CToken::tokenfloat(szFind, 4);

					if (m_numPrtHandles < MAX_EFFECT_PARTICLES)
					{
						m_prtHandles[m_numPrtHandles] = g_particleEntityManager.AddParticleToTargetBone(name, m_CharaterID, effectBoneIndex, false, offset);
						m_numPrtHandles++;
					}
				}

				if (szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_BLEND_IN"))
				{
					szFind += 17; //+= strlen("(*EFFECT_BLEND_IN")

					const char *rawname = CToken::tokenchar(szFind, 0);
					char value[256];
					int pos = strcspn(rawname, ")");

					strncpy(value, rawname, pos);
					value[pos] = 0;

					int ms = atoi(value);

					SetBlendInTimer(ms);
				}

				if (szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_BLEND_OUT"))
				{
					szFind += 18; //+= strlen("(*EFFECT_BLEND_OUT")

					const char *rawname = CToken::tokenchar(szFind, 0);
					char value[256];
					int pos = strcspn(rawname, ")");

					strncpy(value, rawname, pos);
					value[pos] = 0;

					int ms = atoi(value);

					SetBlendOutTimer(ms);
				}

				if (szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_FX"))
				{
					szFind += 11; //+= strlen("(*EFFECT_FX")

					const char *rawname = CToken::tokenchar(szFind, 0);
					char name[256];
					int pos = strcspn(rawname, ")");

					strncpy(name, rawname, pos);
					name[pos] = 0;


                    g_fxEntityManager.AddFxToTarget(name, m_CharaterID);
				}
				if (szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_FX_TARGET"))
				{
					if (m_AttackID && CGame_Character::FindCharacter(m_AttackID))
					{
						szFind += 18; //+= strlen("(*EFFECT_FX_TARGET")

						const char *rawname = CToken::tokenchar(szFind, 0);
						char name[256];
						int pos = strcspn(rawname, ")");

						strncpy(name, rawname, pos);
						name[pos] = 0;

						g_fxEntityManager.AddFxToTarget(name, m_AttackID);
					}
				}

				if (szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_QUAKE"))
				{
					szFind += 14;

					const char *rawname = CToken::tokenchar(szFind, 0);
					char value[256];
					int pos = strcspn(rawname, ")");

					strncpy(value, rawname, pos);
					value[pos] = 0;

					float time = CToken::tokenfloat(szFind, 1);

					int intensity = atoi(value);
					g_pMyD3DApp->EventEarthQuake(*(D3DXVECTOR3 *)&m_matrix._41, (float)intensity / 1000.f, time);
				}

			}
		}
	}

	if (bShowEffect)
	{
		if (szFind = strstr(pKeyFrame->m_szOption, "(*PROJECTILE"))
		{
			szFind += 12; //+= strlen("(*PROJECTILE");

			int type = CToken::tokenint(szFind, 0);
			int effectBoneIndex = CToken::tokenint(szFind, 1);

			g_effectEntityManager.CreateEffect((effectType_t)type, m_CharaterID, m_AttackID, m_bAttackSuccess);
		}
		if (strstr(pKeyFrame->m_szOption, "(*SKILL_EXPLOSION)") && m_byKind == CK_PLAYER && m_bSkillNo && m_pMacroSkill)
		{
			D3DXMATRIX *matEffect = GetEffectBoneMatrix(EFFECTBONE_EFFECT);
			if (m_pMacroSkill->m_byExplosionNo[0])
				CEffect_Explosion::AddExplosionSub(m_pMacroSkill->m_byExplosionNo[0], *matEffect, 0, m_CharaterID, matEffect);
		}
		if( m_bRender && strstr( pKeyFrame->m_szOption, "(*BEHEAD)") && ( !KGameSys::IsAdultVersion() || KGameSys::ChkCountryCode( KGameSys::CHI)))
		{
			CGameTarget* pTarget = CGame_Character::FindCharacter(m_AttackID);
			if (pTarget)
			{
				float mRotate = CGame_Character::CalcRotateYaw(
					*pTarget->GetEffectBoneTranslation(EFFECTBONE_HEAD), 
					*GetEffectBoneTranslation(EFFECTBONE_HEAD));

				D3DXMATRIX matWorld, matWorld1, matWorld2, matRot;
				D3DXMatrixTranslation(&matWorld1, 5, 0, 0);
				D3DXMatrixRotationY(&matRot, mRotate);
				D3DXMatrixMultiply(&matWorld1, &matWorld1, &matRot);

				D3DXMatrixTranslation(&matWorld2, 5, 0, 0);
				D3DXMatrixRotationYawPitchRoll(&matRot, mRotate, -D3DX_PI/2, D3DX_PI);
				D3DXMatrixMultiply(&matWorld2, &matWorld2, &matRot);

				D3DXMatrixTranslation(&matWorld, pTarget->GetEffectBoneTranslation(EFFECTBONE_HEAD)->x, pTarget->GetEffectBoneTranslation(EFFECTBONE_HEAD)->y, pTarget->GetEffectBoneTranslation(EFFECTBONE_HEAD)->z);
				D3DXMatrixMultiply(&matWorld1, &matWorld1, &matWorld);
				D3DXMatrixMultiply(&matWorld2, &matWorld2, &matWorld);
				CShaderExplosion * pTemp;
				pTemp = CEffect_Explosion::AddExplosion(EXPLOSION_BEHEAD, matWorld1, m_CharaterID, GetEffectBoneMatrix(EFFECTBONE_HEAD));
				pTemp = CEffect_Explosion::AddExplosion(EXPLOSION_BEHEAD, matWorld2, m_CharaterID, GetEffectBoneMatrix(EFFECTBONE_HEAD));
			}
		}
	}
	if (strstr(pKeyFrame->m_szOption, "(*SHIELD"))
	{
		if (strstr(pKeyFrame->m_szOption, "(*SHIELD 0)"))
            m_bShieldRender = false;
		else
			m_bShieldRender = true;
	}


}

void	CGameTarget::PlayAniRepeat()
{
	PlayAnimationEx(0, m_vpAnim[0]->m_iAniLoopNo, m_dwTime);
	m_effectBoneMatrixUpdated = false;
}

/**
 *  bDirection 배열 중에 1인 값을 가진 값을 호출 해 준다. ?
 * \param iDataNo 해당 본 넘버
 */
void	CGameTarget::ProcessDirection(BYTE iDataNo) //diob=몬스터타겟
{
	// m_bDirection
	bool bDirection;
	if (m_ActionNo == GO_ATTACK) // || m_ActionNo == GO_SKILL)
		bDirection = true;
	else
		bDirection = false;

	if (!bDirection && !m_DamageTime)
	{
		memset(m_bDirection, 0, MODEL_MAX_BONE);
		return;
	}

	FLOAT fYaw=0;
	FLOAT fPitch=0;
	FLOAT fRoll=0;

	D3DXMATRIX *vMatrix = &s_vMatrix[iDataNo];

	if (bDirection)
	{
		float localYaw=0;
		float localPitch=0;
		float localRoll=0;
		float localValue[2];

		//D3DXVECTOR3	vAttack;
		//if (pTarget)
		//	vAttack = D3DXVECTOR3(&pTarget->m_vMatrixEffect[EFFECTBONE_HEAD]._41);
		//else
		//	vAttack = m_vAttack;

		localYaw = CGame_Character::CalcNormalizeAngle(vMatrix->_31, vMatrix->_33);
		localPitch = CGame_Character::CalcNormalizeAngle(-vMatrix->_32, (vMatrix->_33/cosf(localYaw)));
		localRoll = CGame_Character::CalcNormalizeAngle(vMatrix->_12, vMatrix->_22);

		localYaw = CGame_Character::RadianLimit(localYaw - D3DX_PI);
		localPitch = CGame_Character::RadianLimit(-localPitch);
		localRoll = CGame_Character::RadianLimit(D3DX_PI / 2 - localRoll);

		D3DXVECTOR3  vPosi(vMatrix->_41, vMatrix->_42, vMatrix->_43);
		localValue[0] = CGame_Character::CalcRotateYaw(m_vAttack, vPosi);
		localValue[1] = CGame_Character::CalcRotatePitch(m_vAttack, vPosi);
		localValue[0] = CGame_Character::RadianLimit(localValue[0]);
		localValue[1] = CGame_Character::RadianLimit(localValue[1]);

		if (iDataNo == m_pKMacroBone->bone[EFFECTBONE_HEAD]) // Head
		{
			float mValue = CGame_Character::RadianLimit(localValue[0] - localYaw);
			if (fabs(mValue) < D3DX_PI / 2)
			{
				float mCos = localValue[1] * cosf(mValue);
				fYaw += CGame_Character::RadianLimit(mCos - localPitch) / 2;
				fPitch -= CGame_Character::RadianLimit((m_Rotate-localValue[0]) - localRoll) / 2;
			}
		}
		else if (iDataNo == m_pKMacroBone->bone[EFFECTBONE_SPINE1]) // Spine1 //diob=몸통
		{
			float mValue = CGame_Character::RadianLimit(localValue[0] - localYaw); //m_Rotate);
			fYaw += CGame_Character::RadianLimit(localValue[1] * cosf(mValue) - localPitch) / 2;
			fRoll += CGame_Character::RadianLimit(localValue[1] * sinf(mValue) - localRoll) / 2;
		}
		else
			return;
	}
    // 데미지를 받고 있을 때 데미지 시간 동안 호출 된다.
	else if (m_DamageTime)
	{
        // 현재 넘어온 본 넘버와 헤더의 본 넘버가 같을 때
        // 머리의 본을 뒤로 젖히게 해준다.
		if (iDataNo == m_pKMacroBone->bone[EFFECTBONE_HEAD])
		{
            // ?
			float fValue = sinf(m_DamageTime / 400.f * D3DX_PI);

            // ?
			fYaw += (m_pKMacroBone->damage[0]) * fValue;
			fPitch += (m_pKMacroBone->damage[1]) * fValue;
		}
        // 현재 본 넘버가 몸통과 같다면
        // 몸통을 뒤로 젖혀 준다.
		else if (iDataNo == m_pKMacroBone->bone[EFFECTBONE_SPINE1]) // Spine1 //diob=몸통
		{
			float fValue = sinf(m_DamageTime/400.f*D3DX_PI);

			fYaw += (m_pKMacroBone->damage[2])*fValue;
			fPitch += (m_pKMacroBone->damage[3])*fValue;
		}
		else
			return;
	}
	else
		return;

	if (!fYaw && !fPitch && !fRoll) return;
	fYaw = CGame_Character::RadianLimit(fYaw);
	fPitch = CGame_Character::RadianLimit(fPitch);
	fRoll = CGame_Character::RadianLimit(fRoll);

	D3DXMATRIX matWorld;
	D3DXMatrixRotationYawPitchRoll(&matWorld, fYaw, fPitch, fRoll);
	D3DXMatrixMultiply(vMatrix, &matWorld, vMatrix);
}

/**
 *  현재 타켓의 상태를 설정하고 공격 모션을 취하게 한다.
 * \param targetID 공격 타켓 아이디
 * \param wCurHP 데미지 (HP에 속으면 안된다)
 * \param bSuccess 성공 타입(화살 공격시에는 flag로 사용된다.) 다양하게 사용되는 듯?
 * \param bGubun 공격 타입
 */
void CGameTarget::ModelAttack(int targetID, WORD wCurHP, BYTE bSuccess, BYTE bGubun)
{
#ifdef _SOCKET_TEST

	// BYTE bGubun  0:Move  1:SendAttack  S2C_ATTACK
	CGameTarget* pTarget;

	if (targetID == 0)
		targetID = m_AttackID;

    // 타켓을 찾는다.
	pTarget = CGame_Character::FindCharacter(targetID);

    // 타켓이 존재하지 않고 죽은 상태일 때
	if (!pTarget || pTarget->m_iDie) // || pTarget->m_iDie > 2)
		return;

	{
        // 공격 아이디 설정
		m_AttackID = targetID;
		//m_pAttackTarget = pTarget;

        // 공격 성공 상태 설정
		m_bAttackSuccess = bSuccess;

        // 공격 하는 자가 마스터라면
		if (this == CGame_Character::m_Master)
		{
			if (bGubun != S2C_ATTACK || m_ActionNo != GO_ATTACK)
			{
				ModelChange(GO_ATTACK, 1);
			}
		}
		else
		{
			if (m_MoveGubun)
			{
				m_AttackAfterNo = GO_ATTACK;
				return;
			}
			else
			{
                // 어택할 타켓 위치 입력
				m_vAttack.x = pTarget->m_vPosi.x;
				m_vAttack.z = pTarget->m_vPosi.z;
				m_vAttack.y = pTarget->GetEffectBoneTranslation(EFFECTBONE_HEAD)->y;				

                // 타켓 종류가
				switch (m_byKind)
				{ 
					// 몬스터라면
					case CK_MONSTER:
						if (KGameSys::ChkCastleMonster(this)
							) // 공성전용 성문과 깃발은 데미지시 회전 없음
						{

						}
						else if (((CGameMonster *)this)->m_nCodeNo == 317) // 시나리오2 보스몹 합체형은 공격시 회전만 없음
						{							
							ModelPosition();
							ModelChange(GO_ATTACK, 1); //, true); 꽁수!!!
							g_effectEntityManager.CreateEffect((effectType_t)ET_SUNKEN, m_CharaterID, targetID, bSuccess);
						}


						else
						{
							if( !KGameSys::GetCannonID( ((CGameMonster*)pTarget)->m_nCodeNo ) )
							{
								m_Rotate = CGame_Character::CalcRotateYaw(pTarget->m_vPosi, m_vPosi);
							}
							ModelPosition();
							ModelChange(GO_ATTACK, 1); //, true);				
							
						}
						break;
					default:
                        // 시나리오2 보스몹 합체형은 공격시 회전만 없음
                        //if ( !KGameSys::GetCannonID( ((CGameMonster*)pTarget)->m_nCodeNo ) )
                        // 기본 공격 처리 (몹)
                        // 타켓을 따라 회전 한다.
                        {
							m_Rotate = CGame_Character::CalcRotateYaw(pTarget->m_vPosi, m_vPosi);
						}
                        // 위치 변경 및 공격 이동형 변경
						ModelPosition();
						ModelChange(GO_ATTACK, 1); //, true);
						break;
				}				
			}
		}
	}

#ifdef _DEBUG
	if (Game_DebugAttack == _DEBUG_ATTACK_)
	{
		if( this->m_byKind == CK_MONSTER && pTarget == CGame_Character::m_Master )
		{
			CGame_Character::Debug_Rest(this);
		}
		if (pTarget)
		{
			if( this->m_byKind == CK_PLAYER && this != CGame_Character::m_Master
				&& pTarget->m_byKind == CK_MONSTER && pTarget->m_CharaterID == CGame_Character::m_Master->m_AttackID )
			{
				if (pTarget->m_AttackID != CGame_Character::m_Master->m_CharaterID)
				{
					CGame_Character::m_bAttackAuto = false;
					CGame_Character::m_Master->m_AttackID = 0;
					CGame_Character::Send_Move(-2);
				}
			}
			else if (this == CGame_Character::m_Master && pTarget->m_byKind == CK_MONSTER && pTarget->m_iDie)
			{
				CGame_Character::Debug_Item(pTarget);
			}
		}
	}
#endif

#endif
}


void CGameTarget::GStateModelChange(__int64 dwOldGState, __int64 dwNewGState)
{   
          

	if (this != CGame_Character::m_Master)
	{
		// on
		if (!(dwOldGState & CGS_OPENBOX) && (dwNewGState & CGS_OPENBOX)) // DEF_S34_DIOB_080424_10
			ModelChange(9, 4);

		if (!(dwOldGState & CGS_ONSTALL) && (dwNewGState & CGS_ONSTALL))
			ModelChange(5, 1);

	}

/*
	if (dwGState & CGS_KO)
	{
		int iAcNo = ActionType(9, 0);
		ModelChange(iAcNo, 0);
	}
*/
	// off
	if ((dwOldGState & CGS_OPENBOX) && !(dwNewGState & CGS_OPENBOX)) // DEF_S34_DIOB_080424_10
		ModelChange(0);

//#ifdef _SDW_DEBUG	// 새로운 자객 시스템
	// 상태로 자객탈 착용
	

	if ((!(dwOldGState & CGS_ONPK) && (dwNewGState & CGS_ONPK)) ||
		((dwOldGState & CGS_ONPK) && !(dwNewGState & CGS_ONPK)))
	{
		int nItemIndex = 0;
		switch (((CGameUser*)this)->m_JobNo)
		{
			case PC_KNIGHT:		nItemIndex = 363; break;
			case PC_ARCHER:		nItemIndex = 364; break;
			case PC_MAGE:		nItemIndex = 365; break;
		}		

		KMacro::CItem* pItemHelmet = KMacro::FindItem(m_nHelmetItemIndex);
		KMacro::CItem* pItemMask = KMacro::FindItem(nItemIndex);
		if (pItemMask)
		{
			if (!(dwOldGState & CGS_ONPK) && (dwNewGState & CGS_ONPK))
			{						
				if (pItemHelmet)
					pItemHelmet->WearItem((CGameUser*)this, 0);					

				pItemMask->WearItem((CGameUser*)this, 1);
			}
			else if ((dwOldGState & CGS_ONPK) && !(dwNewGState & CGS_ONPK))
			{
				pItemMask->WearItem((CGameUser*)this, 0);

				if (pItemHelmet)
					pItemHelmet->WearItem((CGameUser*)this, 1);	
			}
		}
	}
//#endif
}

void CGameTarget::OnChangeGState()
{

}

/////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////

CGameTarget * CGame_Character::FindCharacter(DWORD  FindID)
{
    t_TargetInfoMap::iterator it = m_TargetInfoMap.find(FindID);
    if (it != m_TargetInfoMap.end())
	{
		return (*it).second.m_pTarget ;
	}

	return 0;
}

CGameTarget* CGame_Character::FindGameTargetIndex(int type_, int index_)
{    
    // 해당 타입과 인덱스가 동일한 타켓을 찾는다.
    for (t_TargetInfoMap::iterator it = m_TargetInfoMap.begin(); it != m_TargetInfoMap.end(); it++)
    {
        if (it->second.m_pTarget->m_byKind == type_ &&
            it->second.m_pTarget->m_pKMacroCode->codeno == index_)
        {
            return it->second.m_pTarget;
        }
    }

	return NULL;
}

CGame_Character::TargetInfo* CGame_Character::FindCharacterInfo(DWORD  FindID)
{
    t_TargetInfoMap::iterator it = m_TargetInfoMap.find(FindID);
    if (it != m_TargetInfoMap.end())
	{
		return &(*it).second;
	}
	return 0;
}

CGameTarget * CGame_Character::FindCharacterName(const char* name)
{
	CGameTarget * pTarget;

	for (t_TargetInfoMap::iterator it = m_TargetInfoMap.begin(); it != m_TargetInfoMap.end(); ++it)
	{
		pTarget = (*it).second.m_pTarget;
		if (pTarget && strcmp(pTarget->m_pCharaterName, name) == 0)
			return pTarget;
	}

	return NULL;
}

CGameTarget * CGame_Character::FindCharacterName_Near(const char* name)
{
	int nID=-1;
	float fL=-1;

	CGameTarget * pTarget;
	for (t_TargetInfoMap::iterator it = m_TargetInfoMap.begin(); it != m_TargetInfoMap.end(); ++it)
	{
		pTarget = (*it).second.m_pTarget;
		if (pTarget && strcmp(pTarget->m_pCharaterName, name) == 0)
		{
			float dx, dz, dRange;
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vPosi.x);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vPosi.z);
			dRange = sqrtf(dx*dx + dz*dz);
			if ((fL == -1 || fL > dRange) && pTarget->m_nCurHP > 0)
			{
				nID = pTarget->m_CharaterID;
				fL = dRange;
			}			
		}
	}

	if (nID != -1)
		return FindCharacter(nID);

	return NULL;
}

CGameTarget * CGame_Character::FindCharacter_Near()
{
	int nID=-1;
	float fL=-1;

	CGameTarget * pTarget;
	for (t_TargetInfoMap::iterator it = m_TargetInfoMap.begin(); it != m_TargetInfoMap.end(); ++it)
	{
		pTarget = (*it).second.m_pTarget;
		if( pTarget && pTarget->m_byKind == CK_MONSTER )
		{
			float dx, dz, dRange;
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vPosi.x);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vPosi.z);
			dRange = sqrtf(dx*dx + dz*dz);
			if ((fL == -1 || fL > dRange) && pTarget->m_nCurHP > 0)
			{
				nID = pTarget->m_CharaterID;
				fL = dRange;
			}			
		}
	}

	if (nID != -1)
		return FindCharacter(nID);

	return NULL;
}

CGameTarget * CGame_Character::FindFromPtr(CStaticModel* ptr)
{
	for (t_TargetInfoMap::iterator it = m_TargetInfoMap.begin(); it != m_TargetInfoMap.end(); ++it)
	{
		if ((*it).second.m_pTarget == ptr)
			return (CGameTarget *)ptr;
	}
	return NULL;
}


void CGame_Character::ChangeCharacter_GuildName(char* szChkName, char* szChangeName)
{
	for (t_TargetInfoMap::iterator it = m_TargetInfoMap.begin(); it != m_TargetInfoMap.end(); ++it)
	{
		CGameTarget * pTarget = (*it).second.m_pTarget;
		if (pTarget && !strcmp(pTarget->m_pCharaterGuildName, szChkName))
			sprintf(pTarget->m_pCharaterGuildName, "%s", szChangeName);
	}
}

void CGame_Character::Destroy(bool bTeleport)
{
	if (!bTeleport)
        m_Master = 0;

	for (CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end();)
	{
		if (!bTeleport || CGame_Character::m_Master != (*it).second.m_pTarget)		
			it = CGame_Character::m_TargetInfoMap.erase(it);		
		else		
			++it;		
	}


	//m_TargetInfoMap.clear();
}

bool CGame_Character::DeleteCharacter(DWORD  FindID)
{
    CGameTarget *pTarget = FindCharacter(FindID);
	if (pTarget)
	{
		pTarget->m_prtBundle.RemoveAll();
		pTarget->m_fxBundle.RemoveAll();
	}

    t_TargetInfoMap::iterator it = m_TargetInfoMap.find(FindID);
    if (it != m_TargetInfoMap.end())
    {
        m_TargetInfoMap.erase(it);
		return true;
	}

	return false;
}

CGameTarget* CGame_Character::AddCharacter(DWORD  FindID, BYTE byKind)
{
	CGameTarget * pTemp=0;

	if (FindCharacter(FindID))
	{
		ASSERT(0);
		DeleteCharacter(FindID);
	}

	if (byKind == CK_PLAYER)
	{
		pTemp = (CGameTarget *) new CGameUser;
	}
	else if( byKind == CK_MONSTER )
	{
		pTemp = (CGameTarget *) new CGameMonster;
	}
	else if (byKind == CK_NPC)
	{
		pTemp = (CGameTarget *) new CGameNpc;
	}
	//else if (m_byKind == CK_HORSE) ;

	if (!pTemp)
	{
		TRACE("Error CGame_Character::AddCharacter byKind = %d\n", byKind);
		ASSERT(0);
		return 0;
	}

	pTemp->m_CharaterID = FindID;
	pTemp->m_byKind = byKind;

	CGame_Character::t_TargetInfoItem item;
	item.first = FindID;

    m_TargetInfoMap.insert(item);
    CGame_Character::TargetInfo * itkey = FindCharacterInfo(FindID);
    itkey->m_pTarget = pTemp;
	
	return pTemp;
}


//CGame_Character::TargetInfo* CGame_Character::FindCharacterInfo(DWORD  FindID)
//{
//	t_TargetInfoMap::iterator it = m_TargetInfoMap.find(FindID);
//	if (it != m_TargetInfoMap.end())
//	{
//		return &(*it).second;
//	}
//	return 0;
//}

CGameTarget * CGame_Character::CreateUser(PCHARDESC pDesc, D3DXVECTOR3 & vPos)
{
	//TRACE("CGame_Character::CreateUser() Start\n");
	//char szKeyName[32];

	int  iSize;
	char Buffer[32];
	
	BOOL bCreated = TRUE;
	pDesc->byKind = CK_PLAYER;

	CGameTarget * pTarget = FindCharacter(pDesc->nPID);

#ifdef _DEBUG
	if (pTarget && pTarget != CGame_Character::m_Master)
	{
		TRACE("Error CreateUser Find(%d)\n", pDesc->nPID);
		ASSERT(0);
	}
	//TRACE("CreateUser ID(%d), time(%8.3f)\n", pDesc->nPID, g_fCurrentTime);
#endif

	// 임시
	if (!pTarget)
	{
		pTarget = AddCharacter(pDesc->nPID, pDesc->byKind);
		if (pDesc->byHero == 1)
		{
			m_Master = (CGameUser *)pTarget;
			m_Master->m_JobNo = pDesc->byJob;
			CGame_Character::m_pJobSys = KMacro::CJobSystem::Find(m_Master->m_JobNo);
			////pG_SoundGroup.BackStop();
			//pG_SoundGroup.BackPlay("bgm003");
		}
	}
	else if (pTarget &&  m_Master != pTarget)
	{
#ifdef _DEBUG
		ASSERT(0);
#endif
		bCreated = FALSE;
	}

	if (pTarget)
	{
		CGameUser * ModelTemp = (CGameUser *)pTarget;

		ModelTemp->m_JobNo = pDesc->byJob;
		ModelTemp->m_SpeciesNo = pDesc->bySpecies;
		ModelTemp->m_iDie = 0;

		ModelTemp->m_pCharaterName	= ModelTemp->szGamerName;
		//ModelTemp->m_pCharaterGuildName	= ModelTemp->szGamerGuildName;
		//ModelTemp->m_pCharaterGuildClassName = ModelTemp->szGamerGuildClass;

		// level 이 0 이면 신수변신 안한상태
		if (pDesc->byMetamoLevel == 0)
		{
			ModelTemp->m_pKMacroCode = KMacro::FindCharacterInfo(ModelTemp->m_JobNo);
			ModelTemp->m_pKMacroBone = KMacro::FindCharacterBoneInfo(ModelTemp->m_SpeciesNo);
		}
		else
		{
			ModelTemp->m_metamoType = pDesc->byMetamoType;
			ModelTemp->m_metamoLevel = pDesc->byMetamoLevel;

			ModelTemp->m_pKMacroCode = KMacro::FindShinsuInfo(pDesc->byMetamoType, pDesc->byMetamoLevel);
			ModelTemp->m_pKMacroBone = KMacro::FindShinsuBoneInfo(pDesc->byMetamoType, pDesc->byMetamoLevel);
		}

		for (int i=0; i<GO_PART; ++i)
			ModelTemp->m_PartNo[i] = pDesc->byPart;

		ModelTemp->m_MotionNo[0] = pDesc->byMotion;
		ModelTemp->m_MotionNo[1] = pDesc->byMotion;

		ModelTemp->m_WeaponNo[0] = pDesc->byWeapon;
		ModelTemp->m_WeaponNo[1] = 1;

		ModelTemp->m_ShieldNo[0] = pDesc->byShield;
		ModelTemp->m_ShieldNo[1] = pDesc->byShield;

		ModelTemp->m_FlagNo[0] = 0;
		ModelTemp->m_FlagNo[1] = 0;

		iSize = sizeof(Buffer);

		for (int i=0; i<GO_PART; ++i)
		{
			//wsprintf(szKeyName, "Clothes_%d_G", i);
			ModelTemp->m_ClothesGubun[i] = pDesc->byArmor;
			//wsprintf(szKeyName, "Clothes_%d_S", i);
			ModelTemp->m_ClothesItem[i] = 1; //pDesc->byCloth;
		}

		ModelTemp->m_Rotate = 0;
//		ModelTemp->m_vPosi.x = pDesc->fPosX;	// 임시 !!!
//		ModelTemp->m_vPosi.z = pDesc->fPosZ;
		// ModelTemp->m_vPosi.y = XEngine::GetFloor(ModelTemp->m_vPosi.x, ModelTemp->m_vPosi.z);
//		ModelTemp->m_vPosi.y = pDesc->fPosY;

//		if (pDesc->byHero == 1)
//		{
//			XSystem::SetCenter(ModelTemp->m_vPosi);
//			YEngine::EnterAndLeave4();
//		}

		ModelTemp->m_ActionNo = -1;

//		D3DXVECTOR3 vPick, vFrom, vTo ;
//		vFrom = vTo = ModelTemp->m_vPosi;
//		vFrom.y += 12;
//		vTo.y -= 12;
//		vPick=D3DXVECTOR3(0, 0, 0);
//		XEngine::Pick(&vPick, vFrom, vTo);
//		if (vPick.y != 0)
//			ModelTemp->m_vPosi.y = vPick.y ;

//		ModelTemp->m_vMove = ModelTemp->m_vAttack = ModelTemp->m_vPosi;

		//wsprintf(szTempName, "%sT%c_Bone", m_DirUserMotion, GameObject::m_GO_sJob[ModelTemp->m_JobNo]);
		//ModelTemp->Load(szTempName);
		ModelTemp->m_vServerPt[0] = ToServer(vPos.x, XSystem::m_originPatchX);
		ModelTemp->m_vServerPt[2] = ToServer(vPos.z, XSystem::m_originPatchY);
		ModelTemp->m_vServerPt[1] = ToServerY(vPos.y);		
		ModelTemp->m_vPosi = ModelTemp->m_vAttack = ModelTemp->m_vMove = ToClientV(ModelTemp->m_vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);

		ModelTemp->OnChangedBone();
		ModelTemp->OnChangedWeapon();

		ModelTemp->m_dwGState = pDesc->dwGState;
		ModelTemp->m_n64MState = pDesc->n64MState;


		//bool bLoop = false;
		if (ModelTemp->m_dwGState & CGS_KO)
		{
			pDesc->byAction = 2; // bLoop = true
		}
		else if (ModelTemp->m_dwGState & CGS_REST)
		{
			pDesc->byAction = 5; // bLoop = true
		}
		ModelTemp->ModelChange(pDesc->byAction); // DEF_THIEF_DIOB_081002 선택 모델 불러온다.

//		ModelTemp->ModelPosition();
		ModelTemp->OnChangedPart();
		ModelTemp->m_fEdgeZ = ModelTemp->m_vEdge.z * 1.5f;		
	}
	//TRACE("CGame_Character::CreateUser() End\n");
	return pTarget;
}

/**
 *  몬스터 생성
 * \param pDesc 몬스터 정보 
 * \param vPos 몬스터 위치
 * \return 몬스터 클래스 주소
 */
CGameTarget * CGame_Character::CreateMonster(PMONSTERDESC pDesc, D3DXVECTOR3 & vPos) // DEF_S34_DIOB_080424_20
{
	int  iSize;
	char Buffer[32];
	BOOL bCreated = TRUE;

    // 몬스터 아이디를 찾는다.
    CGameTarget * pTarget = FindCharacter(pDesc->nPID);

	CGameMonster * ModelTemp=0;

	// 몬스터가 아이디가 이미 존재할 시 에러
	if (pTarget != 0)
	{
		bCreated = FALSE;
		ModelTemp = (CGameMonster *)pTarget;
	}
	else
	{
        // 몬스터 정보와 본 정보
		KMacro::CodeInfo*   pKMacroCode=0;
		KMacro::BoneInfo*	pKMacroBone=0;

        // 몬스터 정보를 찾아온다.
		pKMacroCode = KMacro::FindMonsterInfo(pDesc->nCodeNo);

        // 몬스터 본 정보를 찾아온다.
		if (pKMacroCode)
			pKMacroBone = KMacro::FindMonsterBoneInfo(pKMacroCode->boneno);

        // 몬스터를 추가한다.
		if (pKMacroCode && pKMacroBone)
			pTarget = AddCharacter(pDesc->nPID, pDesc->byKind);
        // 정상적인 추가시 몬스터의 정보와 본 정보 이름을 입력 한다.
		if (pTarget)
		{
			ModelTemp = (CGameMonster *)pTarget;
			pTarget->m_pKMacroCode = pKMacroCode;
			pTarget->m_pKMacroBone = pKMacroBone;
			ModelTemp->m_pCharaterName = pKMacroCode->name.c_str();			
		}
	}

	if (ModelTemp)
	{
        // 몬스터 모션 정보 입력?
		ModelTemp->m_MotionNo[0] = pDesc->byMotion;
		ModelTemp->m_MotionNo[1] = pDesc->byMotion;

		iSize = sizeof(Buffer);

        // 참수 상태를 false 로 설정
		ModelTemp->m_Gubun_bBeheaded = false;

        // 회전과 액션넘버 설정?
		ModelTemp->m_Rotate = 0;

        // 기본 애니는 -1 이다?
		ModelTemp->m_ActionNo = -1;

        // 성문일때는 절대 높이에 위치 시켜 오브젝트와 충돌 안하도록 한다.
		if (pDesc->nCodeNo == 101)
			vPos.y = Terrain::GetHeight(vPos.x, vPos.z);
		else
			vPos.y = XEngine::GetFloor(vPos.x, vPos.z);


        // 몬스터 위치 설정
		ModelTemp->m_vServerPt[0] = ToServer(vPos.x, XSystem::m_originPatchX);
		ModelTemp->m_vServerPt[2] = ToServer(vPos.z, XSystem::m_originPatchY);
		ModelTemp->m_vServerPt[1] = ToServerY(vPos.y);

        // 위치 어택 움직을 현재 위치로 초기화 한다.
		ModelTemp->m_vPosi = ModelTemp->m_vAttack = ModelTemp->m_vMove = ToClientV(ModelTemp->m_vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);

        // 본을 설정한다.!!!
		ModelTemp->OnChangedBone();

        // 상태 값 설정
		ModelTemp->m_dwGState = pDesc->dwGState;
		ModelTemp->m_n64MState = pDesc->n64MState;


        // 몬스터 상태가 KO(죽음) 상태거나 KNEE(참수상태?) 일때 액션(행동, 모션, 애니)를 설정한다.
		if (ModelTemp->m_dwGState & CGS_KO)
			pDesc->byAction = 3;
		else if (ModelTemp->m_dwGState & CGS_KNEE)
			pDesc->byAction = 9;

		
        // 기본 모션 입력
		ModelTemp->CGameMonster::ModelChange(pDesc->byAction);

        // 모델 파츠를 설정(껍데기?)
		ModelTemp->OnChangedPart();

        // 모델 Z 보정 거리 설정
		ModelTemp->m_fEdgeZ = ModelTemp->m_vEdge.z * 1.5f * ModelTemp->m_pKMacroCode->scale[0];

        // 참수 상태 일 때는 애니 컴플리트를 실행.(기본 애니로 갈껀데?)
		if (pDesc->dwGState & CGS_KNEE)
			ModelTemp->OnAnimationComplete(); 

        // 331번 몬스터 는 애니매이션과 사운드를 부착한다?
		if (pDesc->nCodeNo == 331) // 포탄 출현 이펙트
		{
			g_particleEntityManager.AddParticle("explosion", ModelTemp->m_vPosi);
			XSoundSystem::PlaySound("cannon00", ModelTemp->m_vPosi, TRUE);
		}

        // 몬스터 텍스트 컬러 설정?
		ModelTemp->m_textColor = RGB(255, 255, 200);

        // 기본적으로 3000 블렌드 시간이다.
		ModelTemp->SetBlendInTimer(3000);

	}


	// 생성된 몬스터 리턴
	return pTarget;
}

CGameTarget * CGame_Character::CreateNpc(int nPID, BYTE  nShape, WORD wIndex, D3DXVECTOR3 & vPos)
{
	int  iSize;
	char Buffer[32];
	
	BOOL bCreated = TRUE;

	CGameTarget * pTarget = FindCharacter(nPID);
	CGameNpc * ModelTemp=0;

	// 임시
	if (pTarget != 0)
	{
		bCreated = FALSE;
		ModelTemp = (CGameNpc *)pTarget;
	}
	else
	{
		KMacro::CodeInfo*   pKMacroCode=0;
		KMacro::BoneInfo*	pKMacroBone=0;
		pKMacroCode = KMacro::FindNpcInfo(nShape);

        // npc 본 정보를 입력
		if (pKMacroCode)
			pKMacroBone = KMacro::FindNpcBoneInfo(pKMacroCode->boneno);

		if (pKMacroCode)
			pTarget = AddCharacter(nPID, CK_NPC);

		if (pTarget)
		{
			ModelTemp = (CGameNpc *)pTarget;
			ModelTemp->m_pKMacroCode = pKMacroCode;
			ModelTemp->m_pKMacroBone = pKMacroBone;
			ModelTemp->m_pCharaterName = KMsg::Get(KMsg::T_NPCNAME, wIndex);
			ModelTemp->m_nShape = nShape;
		}
        else
        {
            return NULL;
		}
	}

	if (ModelTemp)
	{
		int byAction = 0;

		ModelTemp->m_MotionNo[0] = byAction;
		ModelTemp->m_MotionNo[1] = byAction;

		iSize = sizeof(Buffer);

		ModelTemp->m_Gubun_bBeheaded = false;

		ModelTemp->m_Rotate = 0;

		ModelTemp->m_ActionNo = -1;

		ModelTemp->m_vServerPt[0] = ToServer(vPos.x, XSystem::m_originPatchX);
		ModelTemp->m_vServerPt[2] = ToServer(vPos.z, XSystem::m_originPatchY);
		ModelTemp->m_vServerPt[1] = ToServerY(vPos.y);		
		ModelTemp->m_vPosi = ModelTemp->m_vAttack = ModelTemp->m_vMove = ToClientV(ModelTemp->m_vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);

        // bone 및 모델링 로딩
        ModelTemp->OnChangedBone();
        ModelTemp->CGameNpc::ModelChange(byAction);
        ModelTemp->OnChangedPart();

		ModelTemp->m_fEdgeZ = ModelTemp->m_vEdge.z * 1.5f * ModelTemp->m_pKMacroCode->scale[0];
		ModelTemp->m_textColor = RGB(180, 150, 255);
	}

	return pTarget;
}

bool CGame_Character::GroupFrameMove(float m_fElapsedTime, DWORD dwTime)
{
//	static int count = 0;
	bool bRet = false;

	if (m_Master && m_Master->m_MoveGubun)
		bRet = true;

	int iCurrent = 0;
	for (CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end();)
	{
		CGameTarget * pTemp = NULL;
		pTemp = (*it).second.m_pTarget;
		
		if (pTemp->m_MoveGubun)
		{
			pTemp->MoveCharacter(m_fElapsedTime);
		}
//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06
		if(pTemp->m_byRotateGubun)
		{
			pTemp->RotateCharacter(m_fElapsedTime);
		}
//#endif
		else if (pTemp->m_MoveGubun == 0 && pTemp->m_byEnd == 1 &&pTemp->Chk_DashSkillCast() == 2)
		{
			if (m_Master != pTemp)
			{
				pTemp->ModelSkill(pTemp->m_byDashSkill_Index, 
								   pTemp->m_nDashSkill_TargetID, 
								   1, 
								   pTemp->m_wDashSkill_CurHP, 
								   pTemp->m_wDashSkill_CurHP_ADD, 
								   pTemp->m_byDashSkill_Success);
				pTemp->End_DashSkill();
			}
		}

//#ifdef DEF_CANNON_ANGLE_KENSHIN_2006_01_24 // 대포 시스템
		if( CGame_Character::m_Master && (CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON) && CGame_Character::m_nCannonID != -1)
		{
			int nnntest = 0;
		}
//#endif

		pTemp->ModelPosition();
        
        if (pTemp->m_byKind == CK_PLAYER)
		{
			pTemp->FrameMove(dwTime);

//			if (pTemp->m_MoveGubun && pTemp->m_matrix._42 < WATER_POS_Y && (count&7)==7)
//				g_particleEntityManager.AddParticleEntity("water_ripple", D3DXVECTOR3(pTemp->m_matrix._41, WATER_POS_Y+0.01f, pTemp->m_matrix._43));
//			count++;
				
			if (pTemp->m_MoveGubun && (pTemp->m_bRun || (pTemp->m_n64MState & CMS_HASTE)) && 
				((CGameUser *)pTemp)->m_metamoType != METAMO_GUNCHI)
			{
				if (pTemp->m_hDustSprite == -1)
				{
					if (XSystem::m_nFrameNumber - pTemp->m_nFrameNumber <= 1)
						pTemp->m_hDustSprite = g_particleEntityManager.AddParticleToTargetBone("dust", pTemp->m_CharaterID, EFFECTBONE_SPINE1, false, D3DXVECTOR3(0, -10.0, 0));
					//TRACE("ADD DUST %d\n", pTemp->m_hDustSprite);
				}
			}
			else
			{
				if (pTemp->m_hDustSprite != -1)
				{
					g_particleEntityManager.RemoveParticle(pTemp->m_hDustSprite, false);
					//TRACE("REMOVE DUST %d\n", pTemp->m_hDustSprite);
					pTemp->m_hDustSprite = -1;					
				}
			}			
		}
		else if( pTemp->m_byKind == CK_MONSTER )
		{
			((CGameMonster *)pTemp)->FrameMove(dwTime);
		}
		else if (pTemp->m_byKind == CK_NPC)
		{
			pTemp->FrameMove(dwTime);
		}
		else
		{
			ASSERT(0);
		}

		if( pTemp->m_byKind == CK_MONSTER && pTemp->m_iDie == 8 )
		{
			it = CGame_Character::m_TargetInfoMap.erase(it);
		}
		else
		{
			++it;			
		}
	}


	if (bRet)
	{
		m_Master->ModelPosition();
		XSystem::SetCenter(m_Master->m_vPosi);
#ifdef _SOCKET_TEST
		if (KGameSys::OnMoveEnd())
		{
			if (m_Master->m_MoveGubun == 1)
			{
				CGame_Character::Send_Move(-1);
				m_Master->m_MoveGubun = 0;
			}
			if (m_Master->m_ActionNo == 1)
				m_Master->ModelChange(0);
		}
		else if (KGameSys::m_nSelUID > -1)
		{
			CGameTarget* pMonster = FindCharacter(KGameSys::m_nSelUID);

            // 캐릭터가 현재 위치와 이동 위치가 다를 때 이동 시킨다
			if (pMonster && m_Master->m_vMove != pMonster->m_vPosi)
			{
				m_Master->m_vMove = pMonster->m_vPosi;
				m_Master->m_Rotate = CGame_Character::CalcRotateYaw(m_Master->m_vMove, m_Master->m_vPosi);
				m_Master->m_Pitch = CGame_Character::CalcRotatePitch(m_Master->m_vMove, m_Master->m_vPosi);
				m_Master->ModelPosition();
			}
		}
#endif
	}

//	if (bRet)
//	{
//		m_Master->ModelPosition();
//		XSystem::SetCenter(m_Master->m_vPosi);
//#ifdef _SOCKET_TEST
//		if (KGameSys::OnMoveEnd())
//		{
//			if (m_Master->m_MoveGubun == 1)
//			{
//				CGame_Character::Send_Move(-1);
//				m_Master->m_MoveGubun = 0;
//			}
//			if (m_Master->m_ActionNo == 1)
//				m_Master->ModelChange(0);
//		}
//		else if (KGameSys::m_nSelUID > -1)
//		{
//			CGameTarget* pMonster = FindCharacter(KGameSys::m_nSelUID);
//			if (pMonster && m_Master->m_vMove != pMonster->m_vPosi)
//			{
//				m_Master->m_vMove = pMonster->m_vPosi;
//				m_Master->m_Rotate = CGame_Character::CalcRotateYaw(m_Master->m_vMove, m_Master->m_vPosi);
//				m_Master->m_Pitch = CGame_Character::CalcRotatePitch(m_Master->m_vMove, m_Master->m_vPosi);
//				m_Master->ModelPosition();
//			}
//		}
//#endif
//	}

#if	defined(_DEBUG) && defined(_SOCKET_TEST)
	if (Game_DebugAttack == _DEBUG_ATTACK_ && CGame_Character::m_Master)
	{
		if (!CGame_Character::m_Master->m_MoveGubun
			&& KSocket::m_fWriteTime + 3 < g_fCurrentTime)
		{
			bool bChk=true;
			if (CGame_Character::m_Master->m_bRest)
			{
				if (KGameSys::m_nHP != KGameSys::m_nMaxHP  || KGameSys::m_nMP != KGameSys::m_nMaxMP)
					bChk=false;
			}
			else if (KGameSys::m_nMP < KGameSys::m_nMaxMP * 0.8)
			{
				bChk=false;
				CGame_Character::Send_Rest();
			}
			if (bChk) //&& KSocket::m_fWriteTime + 6 < g_fCurrentTime)
				Debug_Target(1000);
			KSocket::m_fWriteTime = g_fCurrentTime + 2;
		}
		else if( CGame_Character::m_Master->m_MoveGubun 
			&& KGameSys::m_nSelUID > 0 && KGameSys::m_nSelKind == CK_MONSTER
			&& CGame_Character::m_fAttackTime + 10 < g_fCurrentTime )
		{
			CGame_Character::m_fAttackTime = g_fCurrentTime - 3;
			Debug_Target(1000);
		}
	}
#endif //_DEBUG

	return bRet;
}


HRESULT CGame_Character::InvalidateDeviceObjects()
{
	for (t_TargetInfoMap::iterator it = m_TargetInfoMap.begin(); it != m_TargetInfoMap.end(); ++it)
	{
		CGameTarget * pTemp = (*it).second.m_pTarget;

		if ( pTemp == NULL )
		{
			continue;
		}

		if (pTemp->m_hDustSprite != -1)
		{
			g_particleEntityManager.RemoveParticle(pTemp->m_hDustSprite, false);
			pTemp->m_hDustSprite = -1;
		}

		if (pTemp->m_pPreSkill)
		{
			pG_EffectGroup.DestroyEffect(pTemp->m_pPreSkill);
			pTemp->m_pPreSkill = 0;
		}

		if (pTemp->m_pPrevEffect)
		{
			g_effectEntityManager.DeleteEffect(pTemp->m_pPrevEffect);
			pTemp->m_pPrevEffect = NULL;
		}

		if (pTemp->m_PlaySound)
		{
			pTemp->m_PlaySound->Destroy();
			pTemp->m_PlaySound = 0;
		}
	}

	return S_OK;
}

/**
 *  서버에게 움직였다는 메시지를 날린다(유저용)
 * \param nMove 움직임 유무
 * \param bAttack 
 */
void CGame_Character::Send_Move(int nMove, bool bAttack)
{
#ifdef _SOCKET_TEST
	if (!m_Master || !KGameSys::InGamePlay())
		return;

	if (nMove == -2)
	{
		m_Master->ModelChange(0, 1); // DEF_THIEF_DIOB_081002 // 걷기/뛰기
    
        KSocket::WritePacketAutoCrc(C2S_ACTION, "b", AT_COMMON);

		return;
	}

	m_Master->m_byEnd = (nMove < 0) ? 1 : 0;
	
	int nx = ToServer(m_Master->m_vPosi.x, XSystem::m_originPatchX);
	int nz = ToServer(m_Master->m_vPosi.z, XSystem::m_originPatchY);
	int ny = ToServerY(m_Master->m_vPosi.y);

	int dx = nx - m_Master->m_vServerPt[ 0];
	int dy = ny - m_Master->m_vServerPt[ 1];
	int dz = nz - m_Master->m_vServerPt[ 2];

	double length = sqrt(pow(dx, 2) + pow(dy/10, 2) + pow(dz, 2));

	if (bAttack && length == 0)
		bAttack = false;

	double move_METER=METER;
	if (m_Master->m_bRun)
	{
		move_METER = (METER*RUN_SPEED);
	}

	//float fGetMapHeight;

	if (nMove < 0 || length > move_METER || bAttack)
	{
		BOOL bValid = (CHAR_MIN <= dx && dx <= CHAR_MAX) &&
				(CHAR_MIN <= dy && dy <= CHAR_MAX) &&
				(CHAR_MIN <= dz && dz <= CHAR_MAX);

		if (!bValid)
		{
			TRACE("이동량이 한계를 초과합니다. 패킷을 여러번 보내서 해결합니다.\n");

			//m_vPosi = ToClientV(m_vServerPt);
			//m_vMove = m_vPosi;
			//ModelPosition();
			
			int tx = dx;
			int ty = dy;
			int tz = dz;

			while (tx != 0 || ty != 0 || tz != 0) {

				char x, y, z;

				if (CHAR_MIN > tx) x = CHAR_MIN;
				else if (CHAR_MAX < tx) x = CHAR_MAX;
				else x = tx;

				if (CHAR_MIN > ty) y = CHAR_MIN;
				else if (CHAR_MAX < ty) y = CHAR_MAX;
				else y = ty;

				if (CHAR_MIN > tz) z = CHAR_MIN;
				else if (CHAR_MAX < tz) z = CHAR_MAX;
				else z = tz;


				ASSERT(x <= 64 && z <= 64);
                KSocket::WritePacketAutoCrc(m_Master->m_byEnd ? C2S_MOVE_END : C2S_MOVE_ON, "bbb", x, z, y);
				tx -= x;
				ty -= y;
				tz -= z;
			}
		}
		else
		{

			ASSERT(dx <= 64 && dz <= 64);
 
            KSocket::WritePacketAutoCrc(m_Master->m_byEnd ? C2S_MOVE_END : C2S_MOVE_ON, "bbb", dx, dz, dy);
		}

		m_Master->m_vServerPt[ 0] = nx;
		m_Master->m_vServerPt[ 1] = ny;
		m_Master->m_vServerPt[ 2] = nz;

		KHyperView* pView = NULL;
		if ( pView = (KHyperView*)( KWindowCollector::Find( "map" ) ) )
		{
			pView->InvalidateRect();
		}
		else if ( pView = (KHyperView*)( KWindowCollector::Find( "map2" ) ) )
		{
			pView->InvalidateRect();
		}
		//TRACE("CGame_Character::Send_Move(%d, %d, %d, %d)\n", dx, dz, dy, m_Master->m_byEnd);

	}
	else
	{
		int ntemp = 0;
	}

	if (m_Master->m_byEnd)
	{
		if (m_Master->Chk_DashSkillCast() != 0)
			;
		else
		{
			m_Master->m_MoveGubun = 0;
			if (m_Master->m_ActionNo == 1)
			{
				m_Master->ModelChange(0);
			}
		}
	}

#endif
}


float  CGame_Character::CalcRotateYaw(D3DXVECTOR3 & m_vP1, D3DXVECTOR3 & m_vP0)
{
	float dx, dz, angle;

	dx = m_vP0.x - m_vP1.x;
	dz = m_vP0.z - m_vP1.z;

	if (dz == 0 && dx == 0)
		angle = 0; 
	else if (dz < 0)
		angle = atanf(dx / dz) + D3DX_PI ;
	else if (dz == 0)
	{
		if (dx > 0) angle = D3DX_PI / 2;
		else angle = -D3DX_PI / 2;
	}
	else
		angle = atanf(dx / dz);
	return angle;
}

//#ifdef DEF_CANNON_ANGLE_KENSHIN_2006_01_24 // 대포 시스템
void CGame_Character::CalcCannonAngle(float fFirstLookDegree, D3DXVECTOR3* pvLeft, D3DXVECTOR3* pvRigth)
{
	float fLeftDegree, fRigthtDefree, fCannonRotateLimit;
	D3DXVECTOR3 Vec3result1, Vec3result2;
	D3DXMATRIXA16 Rotation1, Rotation2;
	D3DXVECTOR3 Vec3Front  = D3DXVECTOR3(0.0f, 0.0f, 1800.0f);
	D3DXVECTOR3 Up_Vec  = D3DXVECTOR3(0.0f, 1.0f, 0.0f);

	fCannonRotateLimit = (D3DX_PI * 2.0f) * (60.0f / 360.0f);

	fLeftDegree = fFirstLookDegree - fCannonRotateLimit + D3DX_PI;
	fRigthtDefree = fFirstLookDegree + fCannonRotateLimit + D3DX_PI;


	D3DXMatrixRotationAxis(&Rotation1, &Up_Vec, fLeftDegree);
	D3DXMatrixRotationAxis(&Rotation2, &Up_Vec, fRigthtDefree);

	D3DXVec3TransformCoord(pvLeft, &Vec3Front, &Rotation1);
	(*pvLeft).y -= 100.0f;
	Vec3Front  = D3DXVECTOR3(0.0f, 0.0f, 1800.0f);

	D3DXVec3TransformCoord(pvRigth, &Vec3Front, &Rotation2);
	(*pvRigth).y -= 40.0f;
}
//#endif

//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06
BOOL CGame_Character::CalcLeftRightUpdate(float fNowDegree, float fClikDegree, BOOL* bLeftAndRigetCheck)
{
	if(fNowDegree < 0.0f)
	{
		fNowDegree = (D3DX_PI * 2.0f) + fNowDegree;
	}

	if(fClikDegree < 0.0f)
	{
		fClikDegree = (D3DX_PI * 2.0f) + fClikDegree;
	}

	if(fNowDegree == fClikDegree)
	{
		return FALSE; //0이면 현지점과 클릭지점이 같다. (움직일 필요 없음)
	}

	if(fNowDegree >= D3DX_PI && fNowDegree < (D3DX_PI * 2.0f))
	{
		if(fClikDegree < fNowDegree && fClikDegree >= (fNowDegree - D3DX_PI))
		{
			*bLeftAndRigetCheck = 0;
			return TRUE;
		}
		else
		{
			*bLeftAndRigetCheck = 1;
			return TRUE;
		}
	}
	else if(fNowDegree < D3DX_PI && fNowDegree >= 0.0f)
	{
		if(fClikDegree > fNowDegree && fClikDegree < (fNowDegree + D3DX_PI))
		{
			*bLeftAndRigetCheck = 1;
			return TRUE;
		}
		else
		{
			*bLeftAndRigetCheck = 0;
			return TRUE;
		}
	}

	return FALSE;
}

BYTE CGame_Character::CalcDegreeAndLeftRight(float fFirstLookDegree, float fNowDegree, float fClikDegree, BOOL* bLeftAndRigetCheck)
{  
	//0 범위를 벋어남,  1 범위 보다 안에 있음,  2 최종 범위값과 같은 위치에 있음.

	float fCannonRotateLimit;  //좌,우 60도
	float fRigthLimit;
	float fLeftLimit;

	float fRangeCheck0;


	float fleftClikc = 0.0f;
	float fRigthClikc = 0.0f;

	fCannonRotateLimit = (D3DX_PI * 2.0f) * (60.0f / 360.0f);

	fRigthLimit = fFirstLookDegree + fCannonRotateLimit;
	fLeftLimit = fFirstLookDegree - fCannonRotateLimit;


	if(fLeftLimit >= 0.0f && fRigthLimit >= 0.0f)
	{
		fRangeCheck0 = fClikDegree;
	}
	else
	{
		if(fClikDegree > fRigthLimit)
		{
			fRangeCheck0 = ((D3DX_PI * 2.0f) * -1.0f) + fClikDegree;
		}
		else
		{
			fRangeCheck0 = fClikDegree;
		}
	}

	if(fFirstLookDegree < 0.0f)
	{
		if(fNowDegree > fRigthLimit)
		{
			fNowDegree = ((D3DX_PI * 2.0f) * -1.0f) + fNowDegree;
		}
	}

	if(fRangeCheck0 < fRigthLimit && fRangeCheck0 > fLeftLimit) 
	{
		if(fRangeCheck0 > fLeftLimit && fRangeCheck0 < fNowDegree)
		{
			*bLeftAndRigetCheck = 0;
			return 1;
		}
		else if(fRangeCheck0 < fRigthLimit && fRangeCheck0 > fNowDegree)
		{
			*bLeftAndRigetCheck = 1;
			return 1;
		}
		else if(fRangeCheck0 == fNowDegree || fRangeCheck0 == fNowDegree)
		{
			return 2;
		}
	}
	else
	{
		return 0;
	}
/*	

	if(fFirstLookDegree < 0.0f)
	{
		fFirstLookDegree = (D3DX_PI * 2.0f) + fFirstLookDegree ;
	}

	fRigthLimit = fFirstLookDegree + fCannonRotateLimit;
	fLeftLimit = fFirstLookDegree - fCannonRotateLimit;


	if( fleftClikc < fLeftLimit && fRigthClikc > fRigthLimit )
	{
		return 0;  //범위 밖을 클릭 했을 경우
	}
	else
	{
		if( fleftClikc == fleftNowDegree || fRigthClikc == fRightNowDegree)
		{
			return 2;
		}
		else if( fleftClikc < fleftNowDegree && fleftClikc >= fLeftLimit )
		{
			*bLeftAndRigetCheck = 0;
			return 1;
		}
		else if( fRigthClikc > fRightNowDegree && fRigthClikc <= fRigthLimit )
		{
			*bLeftAndRigetCheck = 1;
			return 1;
		}
	}
*/	
	return 0;
}
//#endif

float  CGame_Character::CalcRotatePitch(D3DXVECTOR3 & m_vP1, D3DXVECTOR3 & m_vP0)
{
	float dx, dy, dz, length, angle;

	dx = m_vP1.x - m_vP0.x;
	dy = m_vP1.y - m_vP0.y;
	dz = m_vP1.z - m_vP0.z;

	length = sqrtf(dx*dx + dz*dz);

	if (dy == 0 && length == 0)
		angle = 0;
	else if (length == 0)
	{
		if (dy > 0) angle = D3DX_PI / 2;
		else angle = -D3DX_PI / 2;
	}
	else
		angle = atanf(dy / length);

	return angle;
}

/**
 *  서버에서 날려주는 방향 정보로 클라이언트에서 사용하는 방향으로 수정
 * \param wDir x 정보와 z 정보를 가진 방향 정보값
 * \return 방향
 */
float  CGame_Character::CalcRotateYawDir(WORD wDir)
{
	float angle;

    // 앞의 2바이트는 x 좌표 뒤의 2바이트는 y좌표이다.
	char x = wDir >> 8;
	char y = wDir & 0xFF;
	float dx = float(-x);
	float dz = float(-y);

	//ASSERT(dz);
	//if (dz == 0.0f)
	//	return 0;

    // 아래 공식을 유도 하려면 코탄젠트가 무언지 알아야 한다. 모르면 구글 고고싱!
    // 둘다 0이면 각도는 0 이다.
	if (dx == 0 && dz == 0)
		angle = 0;
    // z각도가 0 이하이면( 코탄제트 각도에 파이(360도)를 더해준다.
	else if (dz < 0)
		angle = atanf(dx / dz) + D3DX_PI ;
    // z각도가 0 이면 (0으로 나눌수 없으므로) 각도가 180도 인데 x의 값에 따라 양수냐 음수냐가 변동된다.
	else if (dz == 0)
	{
		if (dx > 0) angle = D3DX_PI / 2;
		else angle = -D3DX_PI / 2;
	}
    // 나머지는 z를 x로 나누어 해당 각도로 코탄젠트 시켜 각도를 얻는다.
	else
		angle = atanf(dx / dz);

	return angle;
}

void CGame_Character::Send_Rest()
{
#ifdef _SOCKET_TEST
	if (!KGameSys::InGamePlay() || !m_Master || m_Master->m_iDie || (m_Master->m_dwGState & CGS_ONSTALL))
		return;

	if (KWindowCollector::Find("bazaa"))
		return;

	if (m_Master->m_bRun)
	{
        KSocket::WritePacketAutoCrc(C2S_SKILL, "bb", 0, !m_Master->m_bRun);
	}

	//if (CGame_Character::m_fSkillTime > g_fCurrentTime)
	//	return;
	if (!m_Master->m_bRest)
	{
		CGame_Character::m_Master->m_AttackID = 0;
		CGame_Character::m_bAttackAuto = false;
	}
	//KMsg::BitChangeInfo(m_Master->m_bRest, !m_Master->m_bRest, 1, KMacro::SystemName(6), KGameSys::TEXTCOLOR_BLUE);
	//m_Master->m_bRest = !m_Master->m_bRest;
	TRACE("CGame_Character::Send_Rest() [%d], time(%8.3f)\n", !m_Master->m_bRest, g_fCurrentTime);
	
    KSocket::WritePacketAutoCrc(C2S_REST, "b", !m_Master->m_bRest);
#endif // end _SOCKET_TEST
}


// sea add 20051026 character animation 
// 캐릭터의 인사나 웃기등 행동에 관한 애니메이션
void CGame_Character::Action_Animation(int nAni)
{
#ifdef _SOCKET_TEST
	if (!KGameSys::InGamePlay() || !m_Master || m_Master->m_iDie || (m_Master->m_dwGState & CGS_ONSTALL))
		return;

	if (KWindowCollector::Find("bazaa"))
		return;

	if (m_Master->m_bRun)
	{ 
        KSocket::WritePacketAutoCrc(C2S_SKILL, "bb", 0, !m_Master->m_bRun);
	}

	if (!m_Master->m_bRest)
	{
		CGame_Character::m_Master->m_AttackID = 0;
		CGame_Character::m_bAttackAuto = false;
	}
	TRACE("CGame_Character::Action_Animation() [%d], time(%8.3f)\n", !m_Master->m_bRest, g_fCurrentTime);
	
	KSocket::WritePacketAutoCrc(C2S_PLAYER_ANIMATION, "db", CGame_Character::m_Master->m_CharaterID,  nAni-1);

#endif
}


void CGame_Character::Send_ComboSkill()
{
	if (m_bComboSkill)
		Send_Skill(0, 255);
}

BOOL CGame_Character::Reset_ComboSkill(int nType)
{
#ifdef _SOCKET_TEST
	if (nType != 0)
	{
		if (m_byUseComboSkill == nType)
			return FALSE;
	}

	m_bComboSkill = FALSE;
	m_byComboLevel = 0;
	m_byUseComboSkill = 0;
	
	m_bNextAttackTime_IsSkill = false;
	m_nNextAttackTime_SkillNumber = -1;
	m_bReturnSkill_DontMove = false;

	CGame_Character::m_bAttackAuto = false;

	Reset_RangeSkill();

	if (nType != -1 && CGame_Character::m_Master->m_bSkillNo != nType)
	{
		if (CGame_Character::m_Master->m_bSkillNo != 0)
		{    
            KSocket::WritePacketAutoCrc(C2S_ACTION, "b", AT_COMMON);
		}

		Reset_PileSkill();
	}
#endif
	return TRUE;
}

void CGame_Character::Reset_PileSkill()
{
	KGameSys::m_byPileSkill_TypeB_Cast = 0;
	KGameSys::HidePileSkillBar(TRUE);
}

void CGame_Character::Reset_RangeSkill()
{
	CGame_Character::m_Master->m_byRangeSkillIndex = 0;
	CGame_Character::m_Master->m_byRangeSkillCast = 0;
	CGame_Character::m_Master->m_vPosRangeSkill.x = 0;
	CGame_Character::m_Master->m_vPosRangeSkill.z = 0;
}


BOOL CGame_Character::Chk_SkillCast()
{
	if (CGame_Character::m_Master->m_bSkillNo > 0 && CGame_Character::m_bSkillCast == 0)
		return FALSE;

	if (CGame_Character::m_Master->Chk_DashSkillCast())
		return FALSE;

	return TRUE;
}

BOOL CGame_Character::Chk_BuffSkill(BYTE bySkill)
{
	BOOL bBuffUse = TRUE;
	CGameTarget * pTarget = CGame_Character::FindCharacter( KGameSys::m_nSelUID);

	switch( CGame_Character::m_Master->m_JobNo)
	{
		case PC_MAGE:
			{
				// 원거리 보호
				if (pTarget && (pTarget->m_n64MState & CMS_PROTECTRANGE) && bySkill == 5)
					return FALSE;
				// 명상
				if ((KMainCharInfo::m_n64MState & CMS_MEDITATION) && (bySkill == 15))
					return FALSE;
				// 상태 인염술, 인해술, ... 
				if ((KMainCharInfo::m_n64MState & CMS_STONE) && (bySkill == 17 || bySkill == 18 || bySkill == 19 || bySkill == 20 || bySkill == 21 || bySkill == 63 ))
					return FALSE;
				// 극표술
				if (pTarget && (pTarget->m_n64MState & CMS_HASTE) && bySkill == 26)
					return FALSE;
				// 무기강화
				if (pTarget && (pTarget->m_n64MState & CMS_INCHANTWEAPON) && bySkill == 38)
					return FALSE;
				// 방어강화
				if (pTarget && (pTarget->m_n64MState & CMS_AURADEFENSE) && bySkill == 39)
					return FALSE;
			} break;
		case PC_ARCHER:
			{
				// 뛰어난 기회 포착
				if ((KMainCharInfo::m_n64MState & CMS_FATALCHANCE) && (bySkill == 7))
					return FALSE;
				// 근력 강화
				if ((KMainCharInfo::m_n64MState & CMS_ATTACKMINUP) && (bySkill == 10))
					return FALSE;
				// 시야 봉쇄
				if (pTarget && (pTarget->m_n64MState & CMS_DESTROYSIGHT) && bySkill == 44)
					return FALSE;
			} break;
		case PC_KNIGHT:
			{
				// 집중력 강화
				if ((KMainCharInfo::m_n64MState & CMS_HITUP) && (bySkill == 10))
					return FALSE;

				// 보호하기(파티멤버에게 사용가능)
				if (bySkill == 14)
				{
					if (!KPartySystem::IsParty())
					{
						KGameSys::AddInfoMessage(KMsg::Get(510), KGameSys::TEXTCOLOR_FAILED);
						return FALSE;
					}			
					
					if (pTarget)
					{		
						for (KPartySystem::t_party::iterator it = KPartySystem::m_vParty.begin(); it != KPartySystem::m_vParty.end(); ++it)
						{
							if (!strcmp((*it).name.c_str(), pTarget->m_pCharaterName))					
							{						
								if ((pTarget->m_n64MState & CMS_PROTECT) || CGame_Character::m_Master == pTarget)
									return FALSE;
								else
									return TRUE;				
							}
						}
						// 파티원이 아니면
						KGameSys::AddInfoMessage(KMsg::Get(510), KGameSys::TEXTCOLOR_FAILED);
						return FALSE;
					}
				}

				// 방어의 기운
				if ((KMainCharInfo::m_n64MState & CMS_DEFENSEPER) && (bySkill == 18))
					return FALSE;
			} break;
	}	

	return TRUE;
}

/*
******************************************************************

함    수    명 : Send_Skill

설          명 : 스킬을 사용 하기 위한 함수
                 입력으로 스킬의 id를 넘겨준다.

******************************************************************
*/
BOOL CGame_Character::Send_Skill(BYTE bySkill, BYTE bGubun) //.시전 //.발동
{

    // 가장 먼저 게임중인가 와 살아 있는가를 체크하자!
#ifdef _SOCKET_TEST

	if (!KGameSys::InGamePlay() || !m_Master || m_Master->m_iDie)
	{
#ifdef _DEBUG
		TRACE("CGame_Character::Send_Skill fail 1, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif
		goto fail;
	}

	// 먼저 공격 가능 시간을 체크하자.(콤보기술은 지금공격과 다음공격을 시간차이를 보지 않는다)
	if (bySkill == 1 || (CGame_Character::m_Master->m_JobNo == PC_MAGE && bySkill == 8))	
		;
	else if (CGame_Character::m_fAttackTime && !m_bComboSkill && bGubun == 0)
	{
		if (g_fCurrentTime - CGame_Character::m_fAttackTime < CGame_Character::m_Master->m_fWeaponDelay)
		{
			m_nNextAttackTime_SkillNumber = bySkill;
			m_bNextAttackTime_IsSkill = TRUE;
			return TRUE;
		}
	}
	m_bNextAttackTime_IsSkill = FALSE;

	if (bySkill >= 255)
		goto fail;

	// 좌판 상태에서는 스킬을 사용할 수 없음
	if (KMainCharInfo::m_dwGState & CGS_ONSTALL)
	{
		CGame_Character::Reset_ComboSkill();
		return TRUE;
	}



	// 주술사가 강력한 침묵 & 침묵이 걸렸을때 스킬 시전 못하게
	if ((bySkill != 0 && bySkill != 1 && bySkill != 11) &&
		CGame_Character::m_Master->m_JobNo == PC_MAGE )
	{
		if ( (CGame_Character::m_Master->m_n64MState & CMS_MAGICSTOP) ||
			( KMainCharInfo::m_n64MState & CMS_SILENCESHOT ) )
		{
			KGameSys::AddInfoMessage(KMsg::Get(584), KGameSys::TEXTCOLOR_FAILED);
			return FALSE;
		}
	}


	if (CGame_Character::m_Master->m_n64MState & CMS_STUN || CGame_Character::m_Master->m_n64MState & CMS_SLEEP
		)
	{
		TRACE( "Send_Skill _기절씁니다 \t");
		TRACE( "User : %s, %x \n", CGame_Character::m_Master->m_pCharaterName, CGame_Character::m_Master->m_n64MState);
		CGame_Character::m_Master->ModelChange(0);
		Reset_ComboSkill();
		Reset_PileSkill();
		return FALSE;
	}

	// 지금 사용중인(시전중인)기술과 같은 기술을 또 사용할려고 하면...
	if (CGame_Character::m_Master->m_ActionNo == GO_SKILL
		&& CGame_Character::m_Master->m_bSkillNo == bySkill && CGame_Character::m_bSkillCast == bGubun)
	{
#ifdef _DEBUG
		TRACE("CGame_Character::Send_Skill fail 2, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif
		CGame_Character::Reset_ComboSkill(-1);
		return TRUE;
	}
	// 둔갑술 신수는 중국은 막자...아마도
	if( bySkill == 102 && KGameSys::ChkCountryCode( KGameSys::CHI))
    {
		KGameSys::AddInfoMessage(KMsg::Get(675), KGameSys::TEXTCOLOR_FAILED);
		CGame_Character::m_bAttackAuto = false;
		return FALSE;
	}

	// 기수(깃발을 든 사람)는 둔갑술을 사용할 수 없습니다.
	if (CGame_Character::m_Master->m_FlagNo[0] != 0)
	{
		if( bySkill >= 100)
		{
			KGameSys::AddInfoMessage(KMsg::Get(808), KGameSys::TEXTCOLOR_FAILED);			
			return FALSE;
		}
	}

	// 변신후 사용하는 기술이면(둔갑술 기술은 아님)
	if( CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM) {
        if( bySkill >= 64 && !KGameSys::IsTransformSkill( bySkill))
        {
			if( !( CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM)) {
				KGameSys::AddInfoMessage( KMsg::Get( 648), KGameSys::TEXTCOLOR_FAILED);
				return FALSE;
			}

			KMacro::CSkill* pSkill = KMacro::FindShinsuSkill( CGame_Character::m_Master->m_metamoType, bySkill);

			if( pSkill) {
				if( ( pSkill->m_byJobLimit - 100) != CGame_Character::m_Master->m_metamoType)
				{
					KGameSys::AddInfoMessage( KMsg::Get( 649), KGameSys::TEXTCOLOR_FAILED);
					return FALSE;
				}

				if( pSkill->m_byGradeLimit > CGame_Character::m_Master->m_metamoLevel)
				{
					KGameSys::AddInfoMessage( KMsg::Get( 698), KGameSys::TEXTCOLOR_FAILED);
					return FALSE;
				}
			}
			else {
				KGameSys::AddInfoMessage( KMsg::Get( 684), KGameSys::TEXTCOLOR_FAILED);
				return FALSE;
			}
		}		

		// 변신후에 변신전 기술을 사용할려고 하면...
        if( bySkill < 64 && bySkill != 0 && bySkill != 1 && bySkill != 11)
		{
			KGameSys::AddInfoMessage( KMsg::Get( 657), KGameSys::TEXTCOLOR_FAILED);
			return FALSE;
		}
	}

	// 점령전 관련 몬스터면...
	CGameTarget * pTargetChk = CGame_Character::FindCharacter(KGameSys::m_nSelUID);
	if( pTargetChk && ( pTargetChk->m_byKind == CK_MONSTER) && KGameSys::ChkCastleMonster( pTargetChk))
	{
		// 문, 깃발, 용병 몬스터중 같은 동맹(부)은 공격하지 않는다
		if( KGuildSystem::Chk_AllianceGuildMember( ( char*)pTargetChk->m_pCharaterGuildName))
		{
			if( !( KMainCharInfo::m_dwGState & CGS_ONPK))
			{
				CGame_Character::m_bAttackAuto = false;
				Reset_ComboSkill();
				Reset_PileSkill();
				return FALSE;
			}
		}

		// 점령전도 아니고 PK상태도 아니면 공격할 수 없다
		if(!KMainCharInfo::m_bCastle && !( KMainCharInfo::m_dwGState & CGS_ONPK))
		{
			CGame_Character::m_bAttackAuto = false;
			Reset_ComboSkill();
			Reset_PileSkill();
			return FALSE;
		}
	}

	if( pTargetChk && ( pTargetChk->m_byKind == CK_MONSTER) && KGameSys::ChkEventBoxMonster( pTargetChk))
	{
		CGame_Character::m_bAttackAuto = false;
		Reset_ComboSkill();
		Reset_PileSkill();
		return FALSE;
	}


	// Combo 스킬
	if (CGame_Character::m_Master->m_JobNo == PC_KNIGHT
		)
	{
		if (!m_bComboSkill)
		{
			KMacro::CSkill* pSkill = KMacro::FindSkill(bySkill);			
			if (pSkill && pSkill->m_byCombo[0])
			{
				KMacro::CSkill* pSkillChk = KMacro::FindSkill(bySkill);
				if (pSkillChk->WantShowTimer())				
					return FALSE;						

				m_bComboSkill = TRUE;
				m_byComboLevel = 0;
				m_byUseComboSkill = bySkill;

				bySkill = pSkill->m_byCombo[m_byComboLevel];

				if (pSkillChk && pSkillChk->m_byMotion[0] == 0)				
					m_byComboLevel+=1;						
			}	
		}
		else if (m_bComboSkill && m_byUseComboSkill != 0)
		{
			KMacro::CSkill* pSkill = KMacro::FindSkill(m_byUseComboSkill);
			if (pSkill)
			{
				if (m_byComboLevel == 0 && pSkill->WantShowTimer())
					return TRUE;

				if (pSkill->m_byCombo[m_byComboLevel] == 0 && pSkill->m_byMotion[2] == KMacro::CSkill::SA_ATTACKAUTO)
				{
					m_byComboLevel = 0;
					CGame_Character::m_bAttackAuto = true;
					return TRUE;
				}
				else if (pSkill->m_byCombo[m_byComboLevel] == 0 && pSkill->m_byMotion[2] != KMacro::CSkill::SA_ATTACKAUTO)
				{
					Reset_ComboSkill();
					Reset_PileSkill();
				}
				else if (pSkill->m_byCombo[m_byComboLevel] != 0)
				{
					bySkill = pSkill->m_byCombo[m_byComboLevel];
					KMacro::CSkill* pSkillChk = KMacro::FindSkill(bySkill);
					if (pSkillChk && pSkillChk->m_byMotion[0] == 0)
						m_byComboLevel+=1;
					else if (pSkillChk && pSkillChk->m_byMotion[0] != 0 && bGubun == 1 && CGame_Character::m_bSkillCast == 0)			
						m_byComboLevel+=1;
					else if (pSkillChk && pSkillChk->m_byMotion[0] != 0 && bGubun == 255 && CGame_Character::m_bSkillCast == 1)					
						bGubun = 0;					
					else if (pSkillChk && pSkillChk->m_byMotion[0] != 0 && bGubun == 255 && CGame_Character::m_bSkillCast == 0)
						return TRUE;
				}
			}
		}		
	}

	KMacro::CSkill* pSkill;
    // 변신전 기술과 변신후 기술은 다르다
	if (bySkill >= 64 && !KGameSys::IsTransformSkill(bySkill))
        pSkill = KMacro::FindShinsuSkill(CGame_Character::m_Master->m_metamoType, bySkill);	
	else
		pSkill = KMacro::FindSkill(bySkill);	

	// 스킬이 없다
	ASSERT(pSkill);
	if (NULL == pSkill)
		goto fail;

	// 스킬이름이 없다.
	LPCTSTR pSkillName = pSkill->GetName();
	ASSERT(pSkillName);
	if (NULL == pSkillName)
		goto fail;


	// 중복된 스킬(버프)은 연속으로 사용할 수 없음
	if (!Chk_BuffSkill(bySkill))
	{
		Reset_ComboSkill();
		Reset_PileSkill();
		KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
		return TRUE;
	}


    //------------------------
    // 실제 스킬 사용 부분
    //------------------------
    
	// 기본 기술인 '전력질주', '앉기'
	if( bySkill == 0)
	{
		if( m_Master->m_bRest)
			KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
		else
		{  
            KSocket::WritePacketAutoCrc(C2S_SKILL, "bb", bySkill, !m_Master->m_bRun);
		}

		Reset_ComboSkill();
		Reset_PileSkill();
		return TRUE;
	}
	else if (bySkill == 11)
	{
		if (!m_Master->m_bOnGround)
			return FALSE;

		CGame_Character::Send_Rest();
		Reset_ComboSkill();
		Reset_PileSkill();
		return TRUE;
	}


	// 사용할려는 기술의 레벨이 1이상(배운기술)이여야 함
	int skilllevel = KMainCharInfo::LearnSkillLevel( bySkill);
	KMacro::CSkill::m_n_EVALREF_SKILLLEVEL = skilllevel;

    if ((skilllevel < 1) && (bySkill < 64))
    {
		CGame_Character::m_bAttackAuto = false;
		KGameSys::AddInfoMessage( KMsg::Make (126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
		goto fail;
	}

	BOOL bUseSkill = FALSE;
	int nPileSkillType = pSkill->GetPileSkillType();
	switch (nPileSkillType)
	{
		case 1:	// 모아서 사용하는 기술중 다른 기술로 기술점수를 모아서 사용하는 기술은 모은 기술 점수가 있어야 사용가능
			{
				if (pSkill->m_nPileCount == 0)
				{
					KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
					KGameSys::AddInfoMessage( KMsg::Make( 732, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
					goto fail;
				}
			} break;
		case 2:	// 모아서 사용하는 기술중 시간에 따른 기술 점수를 축적하는 타입
			{
				if (KGameSys::m_byPileSkill_TypeB_Cast == 1)
					return TRUE;
				else if (KGameSys::m_byPileSkill_TypeB_Cast == 2)
				{
					// 시간에 따른 점수가 1이상이여야 사용가능
					if (KGameSys::GetPileSkillBarCount() == 0)
					{
						KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
						goto fail;
					}
					else
					{
						if (CGame_Character::m_Master->m_JobNo == PC_ARCHER)
						{
							// 특정 기술의 시전은 SU_ONCE 형태이지만 발사는 SU_USE형태로 바뀐다.
							if (nPileSkillType == 2)
							{
								if (KGameSys::m_byPileSkill_TypeB_Cast == 2)
									bUseSkill = TRUE;
							}
						}
					}
				}
			} break;
	}

	CGameTarget * pTarget = 0;
	if ((pSkill->m_nType == KMacro::CSkill::ST_ACTIVE && pSkill->m_nUsage == KMacro::CSkill::SU_USE) || bUseSkill)
		pTarget = CGame_Character::FindCharacter(KGameSys::m_nSelUID);

	if (pTarget && pTarget->m_iDie != 0 && pTarget->m_byKind == CK_MONSTER && bySkill != 1)
	{   
        KSocket::WritePacketAutoCrc(C2S_ACTION, "b", AT_COMMON);
	}


	// 공격할 수 없는 플레이어 & 몬스터
	if (pTarget && pTarget->m_byKind == CK_MONSTER && (pTarget->m_dwGState & CGS_INVINCIBLE))
	{		
		CGame_Character::m_bAttackAuto = false;		
		goto fail;
	}

	CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;    // 공격 몹 아이디 선택
	//CGame_Character::m_bAttackAuto = false;

	BOOL bRangeSkill = FALSE;
	if( CGame_Character::m_Master->m_JobNo == PC_MAGE)
	{
		// ------------------
        // 범위마법 타켓팅!!!
        // ------------------

		// 번개 폭풍(43) 얼음 폭풍(45) 발화술(47) 화염의 폭풍(48)
        if( ( bySkill == 43 || bySkill == 45 || bySkill == 47 || bySkill == 48) &&
			CGame_Character::m_Master->m_byRangeSkillCast == 0)
		{
			CGame_Character::m_Master->m_byRangeSkillCast = 1;
			CGame_Character::m_Master->m_byRangeSkillIndex = bySkill;
			return TRUE;
		}
        // -------------------------
        // 범위 마법 시전 전 체크!!!
        // -------------------------
		else if( bySkill == CGame_Character::m_Master->m_byRangeSkillIndex && CGame_Character::m_Master->m_byRangeSkillCast == 2)
		{
			// 거리 체크
			float dx, dz, dy, dlen;
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - CGame_Character::m_Master->m_vPosRangeSkill.x);
			dy = fabs(CGame_Character::m_Master->m_vPosi.y - CGame_Character::m_Master->m_vPosRangeSkill.z);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - CGame_Character::m_Master->m_vPosRangeSkill.y);
			dlen = sqrtf(dx*dx + dz*dz);
			float distance = ( float)pSkill->EvaluateParameter( pSkill->m_vCompare[ 1]);

			if (dlen > distance)
            {
				CGame_Character::m_bFollow = true;
				return FALSE;
			}

			CGame_Character::m_Master->m_vMove = CGame_Character::m_Master->m_vPosi;
			CGame_Character::Send_Move(-1);
			CGame_Character::m_Master->ModelPosition();

			bRangeSkill = TRUE;
			bUseSkill = TRUE;
			pTarget = CGame_Character::m_Master;
		}
	}
	else if (CGame_Character::m_Master->m_JobNo == PC_ARCHER)
	{
        if ((bySkill == 42) &&	CGame_Character::m_Master->m_byRangeSkillCast == 0)

		{
			CGame_Character::m_Master->m_byRangeSkillCast = 1;
			CGame_Character::m_Master->m_byRangeSkillIndex = bySkill;
			return TRUE;
		}
		else if (bySkill == CGame_Character::m_Master->m_byRangeSkillIndex && CGame_Character::m_Master->m_byRangeSkillCast == 2)
		{
			bRangeSkill = TRUE;
			bUseSkill = TRUE;
			pTarget = CGame_Character::m_Master;
		}
	}

	// 대상 체크	
	bool bChk = false;

	// 둔갑술 기술은 직업 관계없이 사용 가능
	if( bySkill == 100 || bySkill == 101 || bySkill == 102)
        bChk = true;

#ifdef _SDW_DEBUG	// 기술 구성 수정
	switch (pSkill->m_byDamageType)
	{
		case pSkill->DAMAGETYPE_SELF: // 자기 자신에게만 사용하는 기술
			{
				switch (CGame_Character::m_Master->m_JobNo)
				{
					case PC_ARCHER:
						{
							// 광역 범위 지정 기술
							if (bRangeSkill)
								bChk = true;

							// 궁수 모아서쏘기
							if (bySkill == 16)
							{
								if (!bUseSkill)
									bChk = true;
								else
								{
									if (pTarget && pTarget->m_byKind == CK_MONSTER)
										bChk = true;
									else if (pTarget && pTarget->m_byKind == CK_PLAYER)
									{
										if (KGameSys::IsPlayerAttack())
											bChk = true;
									}
								}
							}
							else
								bChk = true;
						} break;
					case PC_MAGE:
					case PC_KNIGHT:
						bChk = true;
						break;
				}
			} break;
		case pSkill->DAMAGETYPE_NORMALATTACK: // 상대에게 일반공격용 기술
			{
				if (pTarget && pTarget->m_byKind == CK_MONSTER)
					bChk = true;
				else if (pTarget && pTarget->m_byKind == CK_PLAYER)
				{
					if (KGameSys::IsPlayerAttack())
						bChk = true;
				}

				switch (CGame_Character::m_Master->m_JobNo)
				{
					case PC_KNIGHT:
						{
							// 무사 방패 전용스킬
							if( KMainCharInfo::GetWearShield() == 0 && ( bySkill == 22 // 방패치기
								)) { KGameSys::AddInfoMessage( KMsg::Make( 792, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); bChk = false; }
							// 무사 양손검 전용스킬
							else if ( CGame_Character::m_Master->m_byWeaponType != 1 && ( bySkill == 25 // 일섬
								)) { KGameSys::AddInfoMessage( KMsg::Make( 1018, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); bChk = false; }
						} break;
				}
			} break;
		case pSkill->DAMAGETYPE_BUFF: // 버프
			{
				if (pSkill->m_byTargetKind & pSkill->TARGET_USE)
				{
					if (pTarget && pTarget->m_byKind == CK_PLAYER)
					{
						switch (CGame_Character::m_Master->m_JobNo)
						{
							case PC_ARCHER:
							case PC_MAGE:
								bChk = true;
								break;
							case PC_KNIGHT:
								{
									// 파티원에게 사용하는 기술
									if (bySkill == 14 && KPartySystem::Chk_PartyMember((char*)pTarget->m_pCharaterName))
										bChk = true;							
									else if (bySkill == 26 && CGame_Character::m_Master != pTarget)
										bChk = true;
									else 
										bChk = true;
								} break;
						}
					}
				}
				if (pSkill->m_byTargetKind & pSkill->TARGET_MONSTER)
				{
					if (pTarget && pTarget->m_byKind == CK_MONSTER)
						bChk = true;
				}
			} break;
		case pSkill->DAMAGETYPE_DBUFF: // 디버프
			{
				if (pSkill->m_byTargetKind & pSkill->TARGET_USE)
				{
					if (pTarget && pTarget->m_byKind == CK_PLAYER)
					{
						// 상대와 전투(자객, 공성전, 대결) 상태에서만 사용가능한 기술
						if (!KGameSys::IsPlayerAttack())
						{
							bChk = false;
							break;
						}

						switch (CGame_Character::m_Master->m_JobNo)
						{
							case PC_ARCHER:
								{									
									if (bySkill == 15 || bySkill == 27)
									{
										// 침묵의 화살 & 강력한 침묵의 화살은 주술사에게만 통한다
										if (((CGameUser*)pTarget)->m_JobNo != PC_MAGE)	
										{
											KGameSys::AddInfoMessage(KMsg::Get(585), KGameSys::TEXTCOLOR_FAILED);
											bChk = false;
										}
										else if (((CGameUser*)pTarget)->m_JobNo == PC_MAGE)
											bChk = true;
									}									
									else if (bySkill == 33)
									{
										// 사정거리 감소
										if (((CGameUser*)pTarget)->m_JobNo == PC_ARCHER)
											bChk = true;
									}
									else
										bChk = true;
								} break;
							case PC_MAGE:
							case PC_KNIGHT:
								bChk = true;
								break;
						}
					}
				}
				if (pSkill->m_byTargetKind & pSkill->TARGET_MONSTER)
				{
					if (pTarget && pTarget->m_byKind == CK_MONSTER)
						bChk = true;
				}
			} break;
		default:
			break;
	}

#else

	// 신수 기술중 자기 자신한테 사용하는 기술
    if (bySkill == 65 || bySkill == 66 || bySkill == 69 || bySkill == 72)
        bChk = true;


	if (CGame_Character::m_Master->m_JobNo == PC_MAGE)
	{
		// 주술사의 자기자신에게 사용하는 기술(치유, 명상, 인해술..., 빙염술, 항전복술)
		if ((bySkill == 8 || bySkill == 15 || bySkill == 17 || bySkill == 18 || bySkill == 19 || bySkill == 20 || bySkill == 21 ||
			bySkill == 63 || bySkill == 24 || bySkill == 28 || bySkill == 57 || bySkill == 58 || bRangeSkill))
		{
			bChk = true;
		}
		else if( pTarget)
		{
			// 주술사의 상대방에게 사용하는 기술(회복술, 소생술, 전흔술, 극표술...)
			if( ( bySkill == 5 || bySkill == 10 || bySkill == 16 || bySkill == 22 || bySkill == 26 || bySkill == 29 ||
				  bySkill == 34 || bySkill == 35 || bySkill == 38 || bySkill == 39 || bySkill == 49 || bySkill == 50 ||
				  bySkill == 51 || bySkill == 52 || bySkill == 53 || bySkill == 54 || bySkill == 55 || bySkill == 54 ||
				  bySkill == 55 || bySkill == 59))
			{
				if( pTarget->m_byKind == CK_PLAYER)
					bChk = true;
			}
			else
			{
				if( pTarget->m_byKind == CK_MONSTER)
					bChk = true;
				else if( pTarget->m_byKind == CK_PLAYER)
				{
					if( KGameSys::IsPlayerAttack())
						bChk = true;
				}
			}		
		}
	}
	else if( CGame_Character::m_Master->m_JobNo == PC_ARCHER )
	{
		// 치명적 기회, wild strength(궁수16번기술인 '모아서쏘기'는 시전형태와 발사 형태가 틀리다)
		if (bySkill == 7 || bySkill == 10 ||  bySkill == 24 || bySkill == 25 || bySkill == 26 || bySkill == 28 ||
			bySkill == 29 || bySkill == 31 ||  bySkill == 24 || bySkill == 25 || bySkill == 26 || bySkill == 28 ||
			 (bySkill == 16 && !bUseSkill) || bRangeSkill)
		{
				bChk = true;
		}
		else
		{
			if (pTarget)
			{
				switch (pTarget->m_byKind)
				{
					case CK_MONSTER:
						{
							if (bySkill != 15 && bySkill != 35)
								bChk = true;
						} break;
					case CK_PLAYER:
						{
							if (bySkill == 15 || bySkill == 27)
							{
								if (((CGameUser*)pTarget)->m_JobNo != PC_MAGE)	
								{
									KGameSys::AddInfoMessage(KMsg::Get(585), KGameSys::TEXTCOLOR_FAILED);
									bChk = false;
								}
								else if (KGameSys::IsPlayerAttack() && ((CGameUser*)pTarget)->m_JobNo == PC_MAGE)	
									bChk = true;
							}
							else if (bySkill == 33)
							{
								if (KGameSys::IsPlayerAttack() && ((CGameUser*)pTarget)->m_JobNo == PC_ARCHER)
									bChk = true;
								else																	
									bChk = false;								
							}
							else
							{
								if (KGameSys::IsPlayerAttack())
									bChk = true;
							}							
						} break;
				}
			}
		}
	}
	else if( CGame_Character::m_Master->m_JobNo == PC_KNIGHT)
	{
		// wild accuracy, 개인방어, 물리방어, 회복의 외침
		if( bySkill == 10 ||
			bySkill == 18 ||
			bySkill == 19 ||
			bySkill == 23 ||
			bySkill == 24 ||
			bySkill == 27 ||
			bySkill == 28 ||
			bySkill == 29 ||
			bySkill == 31 ||
			bySkill == 32 ||
			bySkill == 33 ||
			bySkill == 34 )
			bChk = true;
		else
		{
			if( pTarget)
			{
				switch( pTarget->m_byKind)
				{
					case CK_MONSTER:
						{
							if( bySkill != 15 && bySkill != 26)
								bChk = true;
						} break;
					case CK_PLAYER:
						{
							if( bySkill == 14 && KPartySystem::Chk_PartyMember( ( char*) pTarget->m_pCharaterName))
								bChk = true;
							else if( bySkill == 35)
								bChk = true;
							else if( bySkill == 26 && CGame_Character::m_Master != pTarget)
								bChk = true;

							if( KGameSys::IsPlayerAttack())
								bChk = true;
						} break;
				}

				// 무사 방패 전용스킬
				if( KMainCharInfo::GetWearShield() == 0 && ( bySkill == 22 // 방패치기
					)) { KGameSys::AddInfoMessage( KMsg::Make( 792, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); bChk = false; }
				// 무사 양손검 전용스킬
				else if( CGame_Character::m_Master->m_byWeaponType != 1 && ( bySkill == 25 // 일섬
					)) { KGameSys::AddInfoMessage( KMsg::Make( 1018, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); bChk = false; }
		    }
		}
	}
	else if (KGameSys::m_nSelKind == CK_MONSTER)
	{
		bChk = true;
	}
#endif

	if (bChk == false)
	{
		CGame_Character::m_bAttackAuto = false;
		CGame_Character::m_Master->m_AttackID = 0;
		KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); // 도적 신수 스킬
#ifdef _DEBUG
		TRACE("CGame_Character::Send_Skill fail 5, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif	
		goto fail;
	}

	bool bRet = true;

	if( bGubun == 0)
	{
		// MP Check
		int iComp=0;
		if (!pSkill->m_vCompare[0].null())
			iComp = (int)pSkill->EvaluateParameter(pSkill->m_vCompare[0]);		

		// Anger Check
		int nAnger = (int)pSkill->EvaluateParameter( pSkill->m_vCompare[4]);
		if( KGameSys::m_nAnger <= nAnger)
		{
			KGameSys::AddInfoMessage( KMsg::Get( 650), KGameSys::TEXTCOLOR_FAILED); // ( sys 650 "분노가 부족합니다.")
			CGame_Character::Send_Move(-2);
			bRet = false;
		}

		if (KGameSys::m_nMP < iComp)
		{
#ifdef _DEBUG
			TRACE("CGame_Character::Send_Skill fail 6, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif
			KGameSys::AddInfoMessage(KMsg::Get(201), KGameSys::TEXTCOLOR_FAILED);
			CGame_Character::Send_Move(-2);
			bRet = false;
		}
		// 시간체크
		else if (pSkill->WantShowTimer())
		{
			if (!m_bComboSkill)
			{
#ifdef _DEBUG
				TRACE("CGame_Character::Send_Skill fail 7, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#else
				bRet = false;
#endif
			}
		}
		else if (bySkill == 1 || (CGame_Character::m_Master->m_JobNo == PC_MAGE && bySkill == 8))
		{
			bRet = true;
		}

		// 궁수 희생의 일격
		if (bRet && (CGame_Character::m_Master->m_JobNo == PC_ARCHER && bySkill == 6))
		{			
			int iSkillHp = 5 + (2 * skilllevel) ;
			if (KGameSys::m_nHP <= iSkillHp )
				bRet = false;
		}

		if (bRet == false)
		{
			KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
#ifdef _DEBUG
			TRACE("CGame_Character::Send_Skill fail 9, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif		
			goto fail;
		}
	}

	// 대쉬 기술의 공격초과 시간 체크
	if (CGame_Character::m_Master->Chk_DashSkill(bySkill))
	{
		if (!CGame_Character::m_Master->Chk_DashSkillAttackDelay())
			goto fail;
	}

	if( ( pSkill->m_nType == KMacro::CSkill::ST_ACTIVE && pSkill->m_nUsage == KMacro::CSkill::SU_USE) || bUseSkill)
	{
		if (!pTarget)
		{
			if (!bRangeSkill)
				bRet = false;
		}
		else if (bySkill == 1)
		{
			if (pTarget->m_iDie != 2)
				bRet = false;
		}
		// 소생술은 상대가 죽어있어야 하고 플레이어에게 사용한다.
		else if( pTarget->m_byKind == CK_PLAYER && ( ( ( bySkill == 16 || bySkill == 34) && CGame_Character::m_Master->m_JobNo == PC_MAGE) || ( bySkill == 35 && CGame_Character::m_Master->m_JobNo == PC_KNIGHT))) {
			if( pTarget->m_iDie == 0) bRet = false;
		}
		else if( pTarget->m_iDie != 0) {
			CGame_Character::m_bAttackAuto = false;
			bRet = false;
		}

		if( KMainCharInfo::GetWearWeapon() == 0) {
			KGameSys::AddInfoMessage( KMsg::Make( 406, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
			CGame_Character::Send_Move(-2);
			Reset_ComboSkill();
			Reset_PileSkill();
			return TRUE;
		}

		if (bRet == false)
		{
#ifdef _DEBUG
			TRACE("CGame_Character::Send_Skill fail 10, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif
			KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); //diob=참수 등
			CGame_Character::Send_Move(-2);
			Reset_ComboSkill();
			Reset_PileSkill();
			return TRUE;
		}

#ifdef _DEBUG
		if (Game_DebugAttack == _DEBUG_ATTACK_ && pTarget->m_AttackID && pTarget->m_AttackID != CGame_Character::m_Master->m_CharaterID)
		{
			CGame_Character::m_bAttackAuto = false;
			CGame_Character::m_Master->m_AttackID = 0;			
			goto fail;
		}
#endif
		// 거리체크
		float distance=0;
		if (!pSkill->m_vCompare[1].null())
		{
			//KMacro::CSkill::m_n_EVALREF_SKILLLEVEL = skilllevel;
			distance = (float)pSkill->EvaluateParameter(pSkill->m_vCompare[1]);
			if (distance)
			{
				if (!bRangeSkill)
					distance += pTarget->m_fEdgeZ;

				// 궁수의 롱샷이라는 기술이 있으면 공격 거리가 멀어진다.
				if (CGame_Character::m_Master->m_JobNo == PC_ARCHER)
				{					
					if (KMainCharInfo::Chk_ArcherSkill_LongShot())
					{
						BYTE byLevel = KMainCharInfo::Get_ArcherSkill_LongShot_Level();
						distance += (byLevel * 20);
					}
				}
				else if (CGame_Character::m_Master->m_JobNo == PC_MAGE)
				{
					// 주술사 스킬중 사정거리 증가 패시브 기술이 있으면
					if ((bySkill == 10 || bySkill == 22 || bySkill == 29 || bySkill == 35)	&& 
						KMainCharInfo::Chk_MageSkill_ReinforceSight())
					{
						// 회복계열 스킬 사정거리 상승
						distance += 40;
					}
					else if (bySkill == 40 && KMainCharInfo::Chk_MageSkill_ControlAppetite())
					{
						// 영혼 파괴술 사정거리 상승
						distance += 50;
					}
				}
			}
		}

		// 거리체크
		float dx, dz, dy, dlen;
		if (!bRangeSkill)
		{
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vMove.x); // 선인 // 거리체크
			dy = fabs(CGame_Character::m_Master->m_vPosi.y - pTarget->m_vMove.y);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vMove.z);
		}
		else
		{
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - CGame_Character::m_Master->m_vPosRangeSkill.x);
			dy = fabs(CGame_Character::m_Master->m_vPosi.y - CGame_Character::m_Master->m_vPosRangeSkill.z);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - CGame_Character::m_Master->m_vPosRangeSkill.y);
		}

		// 우선 무사만 3차원으로 거리를 체크한다.
		dlen = sqrtf(dx*dx + dz*dz);
		if (pTarget->m_byKind == CK_PLAYER)
		{
			if( CGame_Character::m_Master->m_JobNo == PC_KNIGHT
				)
				dlen = sqrtf(dx*dx + dy*dy + dz*dz);
		}
		if (!KGameSys::ChkObjectCrash_Point(pTarget))
			return FALSE;	

		if (CGame_Character::m_Master->Chk_DashSkill(bySkill) && CGame_Character::m_Master->Chk_DashSkillCast())		
		{
			// 대쉬 기술이면서 시전중이면 대쉬용 거리를 체크한다.
			if (!CGame_Character::m_Master->Chk_DashSkillRange(dlen, 1))
				return FALSE;
		}
		else if( bGubun == 0)
		{
			if( distance == 0)
			{
				KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
#ifdef _DEBUG
				TRACE("CGame_Character::Send_Skill fail 11, SkillTime(%.3f), time(%.3f)\n", CGame_Character::m_fSkillTime, g_fCurrentTime);
#endif
				goto fail;
			}
			else if (dlen > distance) {
				CGame_Character::m_bFollow = true;
				Reset_ComboSkill(); 
				Reset_PileSkill();

				return FALSE;
			}

			// 대쉬 기술은 거리가 너무 가까우면 사용할 수 없다.
			if (CGame_Character::m_Master->Chk_DashSkill(bySkill))
			{
				if (!CGame_Character::m_Master->Chk_DashSkillRange(dlen, 0))			
					goto fail;
			}

			CGame_Character::m_fAttackTime = g_fCurrentTime;
		}
		else if (distance > 0)
		{
			if (dlen > distance + 32) {
				KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
				goto fail;
			}
		}
		CGame_Character::m_Master->m_AttackID = KGameSys::m_nSelUID;

		if (CGame_Character::m_Master->m_bRun)
		{ 
            KSocket::WritePacketAutoCrc(C2S_SKILL, "bb", 0, !CGame_Character::m_Master->m_bRun);
		}

		// TODO: 거리 prediction
		// 궁수의 독화살은 화살 아이템이 있어야한다 
		if (CGame_Character::m_Master->m_JobNo == PC_ARCHER && bySkill == 13)
		{
			BOOL bItemFlag = FALSE;			
			for (DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
			{						
				CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
				if (r.wIndex == 360) 
				{
					bItemFlag = TRUE;
					break;
				}
			}
			if (!bItemFlag)
			{
				KGameSys::AddInfoMessage(KMsg::Get(479), KGameSys::TEXTCOLOR_FAILED);
				return FALSE;
			}
		}	

        // 마우스 클릭시 실행되는 스킬 저장한다.
		CGame_Character::m_Master->m_bSkillNo = bySkill;

		// 시전체크
		float delay1 = pSkill->EvaluateParameter( pSkill->m_vCompare[2])/1000.f;
		float delay2 = pSkill->EvaluateParameter( pSkill->m_vCompare[3])/1000.f;
		if (bGubun == 0 && delay1)
		{
			TRACE("CGame_Character::Send_Skill C2S_PRESKILL(%d, %d), distance(%.1f), time(%8.3f)\n", bySkill, bGubun, distance, g_fCurrentTime);
			CGame_Character::m_bSkillCast = 0;
			CGame_Character::m_fSkillTime = g_fCurrentTime+delay1;  
            KSocket::WritePacketAutoCrc(C2S_PRESKILL, "bd", bySkill, pTarget->m_CharaterID);
			if (CGame_Character::m_Master->Chk_DashSkill(bySkill))							
				return FALSE;			
			else
				return TRUE;
		}

		TRACE("CGame_Character::Send_Skill C2S_SKILL(%d, %d), time(%8.3f)\n", bySkill, bGubun, g_fCurrentTime);
		CGame_Character::m_bSkillCast = 1;
		CGame_Character::m_fSkillTime = g_fCurrentTime+delay2;

		if (!m_bComboSkill)
		{
			// 무사의 연계기의 마지막은 제외
			if (CGame_Character::m_Master->m_JobNo == PC_KNIGHT	)
			{
				if (bySkill != 9 && bySkill != 13)
					pSkill->BeginDelayTimer();
			}
			else
				pSkill->BeginDelayTimer(); //DIOB 쿨타임
		}
		else
		{
			KMacro::CSkill* pSkillTemp = KMacro::FindSkill(m_byUseComboSkill);
			if (pSkillTemp && !pSkillTemp->WantShowTimer())
			{
				// 최대 5단콤보
				for (int nIndex=0; nIndex<5; nIndex++)
				{
					if (pSkillTemp->m_byCombo[nIndex] == 0)
						break;

					KMacro::CSkill* pSkillTempDelay =  KMacro::FindSkill(pSkillTemp->m_byCombo[nIndex]);
					if (pSkillTempDelay)
					{
						pSkillTempDelay->SetComboDelay(pSkillTemp->GetDelayTime());
						pSkillTempDelay->BeginDelayTimer();
					}
				}
				pSkillTemp->BeginDelayTimer();
			}
		}

		// 궁수의 독화살은 독화살 아이템이 있어야한다
		if (CGame_Character::m_Master->m_JobNo == PC_ARCHER && bySkill == 13)
		{
			BOOL bItemFlag = FALSE;			
			for (DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
			{						
				CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
				if (r.wIndex == 360) 
				{
					// 궁수인 경우 뒤에 독화살 IID를 보내주자.
                    KSocket::WritePacketAutoCrc(C2S_SKILL, "bbdd", bySkill, pTarget->m_byKind, pTarget->m_CharaterID, r.nIID);	
					bItemFlag = TRUE;
					break;
				}
			}
			if (!bItemFlag)
			{
				KGameSys::AddInfoMessage(KMsg::Get(479), KGameSys::TEXTCOLOR_FAILED);
				return FALSE;
			}
		}
		else
		{
			
            if (bySkill >= 64)  //64번부터 신수기술
			{
				if (bySkill == 71)
				{
					D3DXVECTOR3 vec;

					vec = pTarget->m_vMove - CGame_Character::m_Master->m_vPosi;
					dlen = sqrtf(vec.x*vec.x + vec.z*vec.z);	// 2D 거리

					//D3DXVec3Normalize(&v, &v);
					//v *= 34.0f;		
					//dx = fabs((pTarget->m_vMove.x - v.x) - CGame_Character::m_Master->m_vPosi.x);
					//dz = fabs((pTarget->m_vMove.z - v.z) - CGame_Character::m_Master->m_vPosi.z);
					//dlen = sqrtf(dx*dx + dz*dz);

					int dx, dy, dz;

					if (dlen <= 34.0f)
					{
						dx = dy = dz = 0;
					}
					else
					{
						dx = ToServer(pTarget->m_vMove.x, XSystem::m_originPatchX) - ToServer(CGame_Character::m_Master->m_vPosi.x, XSystem::m_originPatchX);
						dz = ToServer(pTarget->m_vMove.z, XSystem::m_originPatchY) - ToServer(CGame_Character::m_Master->m_vPosi.z, XSystem::m_originPatchY);
						dy = ToServerY(vec.y);
					}             
                    KSocket::WritePacketAutoCrc(C2S_TRANSFORMSKILL, "bbdbbb", bySkill, pTarget->m_byKind, pTarget->m_CharaterID, dx, dz, dy);	
					// 특정 기술은 사용할때 이동을 할 수 없도록 한다.
					m_bReturnSkill_DontMove = true;
				}
				else
				{          
                    KSocket::WritePacketAutoCrc(C2S_TRANSFORMSKILL, "bbd", bySkill, pTarget->m_byKind, pTarget->m_CharaterID);
				}
			}
			else
			{
				// 범위(지역 선택)기술과 일반 기술은 틀리다.
				if (!bRangeSkill)
				{          
                    KSocket::WritePacketAutoCrc(C2S_SKILL, "bbd", bySkill, pTarget->m_byKind, pTarget->m_CharaterID); // 선인
				}
				else
				{
					int nx = ToServer(CGame_Character::m_Master->m_vPosRangeSkill.x, XSystem::m_originPatchX);
					int nz = ToServer(CGame_Character::m_Master->m_vPosRangeSkill.y, XSystem::m_originPatchY);       
                    KSocket::WritePacketAutoCrc(C2S_SKILL, "bdd", bySkill, nx, nz);
					Reset_RangeSkill();
				}
			}
		}

		if (!m_bComboSkill)
		{
			if (pSkill->m_byMotion[2] == KMacro::CSkill::SA_ATTACKAUTO)
				CGame_Character::m_bAttackAuto = true;
		}

		return TRUE;
	}
	else if( pSkill->m_nType == KMacro::CSkill::ST_ACTIVE && pSkill->m_nUsage == KMacro::CSkill::SU_ONCE)
	{
		if( KMainCharInfo::GetWearWeapon() == 0)
		{
			KGameSys::AddInfoMessage(KMsg::Make(406, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
			CGame_Character::Send_Move(-2);
			Reset_ComboSkill();
			Reset_PileSkill();
			return TRUE;
		}	

		if( bRet == false)
		{
			KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED);
			CGame_Character::Send_Move(-2);
			Reset_ComboSkill();
			Reset_PileSkill();
			return TRUE;
		}

		CGame_Character::m_Master->m_bSkillNo = bySkill;

		int nStep = -1;
			 if( bySkill == 100) nStep = 0;
		else if( bySkill == 101) nStep = 1;
		else if( bySkill == 102) nStep = 2;
		// 시전체크
		float delay1 = pSkill->EvaluateParameter( pSkill->m_vCompare[2])/1000.f;
		float delay2 = pSkill->EvaluateParameter( pSkill->m_vCompare[3])/1000.f;
		if( bGubun == 0 && delay1)
		{
			CGame_Character::m_bSkillCast = 0;
			CGame_Character::m_fSkillTime = g_fCurrentTime+delay1;

			// 현 상태가 신수면
			if( ( CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM) && nStep != -1)
			{          
                KSocket::WritePacketAutoCrc( C2S_TRANSFORM, "bd", 2, ( nStep + 1) );
				return TRUE;
			}

			if( nStep != -1)
			{			
				// 아이템 있는지 확인
				BYTE byTResult = KGameSys::IsTransformItem( nStep);
				if( byTResult == 2) // 아이템이 있고 사용가능한 레벨
				{
					// 분노량을 체크해서 사용할 수 있는 단계인지 본다.
					if( KGameSys::IsTransformStep( nStep))
					{         
                        KSocket::WritePacketAutoCrc( C2S_TRANSFORM, "bd", 0, ( nStep + 1) );
						return TRUE;
					}
					else
					{
						KGameSys::AddInfoMessage( KMsg::Make( 655, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); // ( sys 655 "분노가 부족해서 %1기술을 사용할 수 없습니다.")
						return FALSE;
					}
				}
				else if( byTResult == 1) // 아이템은 있으나 사용할 수 없는 레벨
				{
					KGameSys::AddInfoMessage( KMsg::Make( 669, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); // ( sys 669 "신수의 레벨이 낮아 %1기술을 사용할 수 없습니다.")
					return FALSE;
				}
				else
				{
					KGameSys::AddInfoMessage( KMsg::Get( 674), KGameSys::TEXTCOLOR_FAILED); // ( sys 674 "둔갑술은 신수 아이템을 착용해야만 사용할 수 있습니다.")
					return FALSE;
				}
			}
			else if (nStep == -1)
			{
                KSocket::WritePacketAutoCrc( C2S_PRESKILL, "bd", bySkill, CGame_Character::m_Master->m_CharaterID);
				return TRUE;
			}
		}

		TRACE("CGame_Character::Send_Skill C2S_SKILL(%d, %d), time(%8.3f)\n", bySkill, bGubun, g_fCurrentTime);
		CGame_Character::m_bSkillCast = 1;
		CGame_Character::m_fSkillTime = g_fCurrentTime+delay2;
		pSkill->BeginDelayTimer();

		CGame_Character::m_bSkillCast = 1;
		pSkill->BeginDelayTimer();

		// 신수 변신은 다른 방식이다!(아이템 있는지 확인한다)
		// 아이템 있는지 확인
		if( nStep != -1)
		{	
			BYTE byTResult = KGameSys::IsTransformItem( nStep);
			if( KGameSys::IsTransformStep( nStep) && ( byTResult == 2))
			{          
                KSocket::WritePacketAutoCrc( C2S_TRANSFORM, "bd", 1, ( nStep + 1) );
			}
			else
			{        
                KSocket::WritePacketAutoCrc( C2S_ACTION, "b", AT_COMMON);
			}
		}
		else
		{
            if (bySkill >= 64)
			{      
                KSocket::WritePacketAutoCrc(C2S_TRANSFORMSKILL, "b", bySkill);
			}
			else
			{     
                KSocket::WritePacketAutoCrc(C2S_SKILL, "b", bySkill);
			}
		}

		return TRUE;
	}
	else
	{
		ASSERT(0);
	}
fail:
#endif // #ifdef _SOCKET_TEST
	CGame_Character::Send_Move(-2);
	CGame_Character::Reset_ComboSkill();
	CGame_Character::Reset_PileSkill();
   	return FALSE;
}

CGameDropItem *CGame_Character::FindNearItem(int fmax)
{
	CGameDropItem *pTemp, *pItem;
	float dx, dz, len, min;
	pItem = NULL;

	for (CGame_Item::t_ItemInfoMap::iterator it = CGame_Item::m_ItemInfoMap.begin(); it != CGame_Item::m_ItemInfoMap.end(); ++it)
	{
		pTemp = (*it).second.m_pItem;

		dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTemp->m_vPosi.x);
		dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTemp->m_vPosi.z);
		len = sqrtf(dx*dx + dz*dz);
		if (len < fmax && (!pItem || min > len))
		{
			min = len;
			pItem = pTemp;
		}		
	}
	return pItem;
}

//////////////////////////////////////
#ifdef _DEBUG
//////////////////////////////////////
void CGame_Character::Debug_Target(int fmax)
{
#ifdef _SOCKET_TEST
	if (Game_DebugAttack != _DEBUG_ATTACK_)
		return;

	if (!CGame_Character::m_Master || KGameSys::GetSelSkillActionNumber() < 2)
		return;

	// 거리체크
	int skilldistance = 0;
	if (CGame_Character::m_Master->m_JobNo == 1 && KGameSys::GetSelSkillActionNumber() > 1)
	{
		KMacro::CSkill* pSkill = KMacro::FindSkill(KGameSys::GetSelSkillActionNumber());

		int skilllevel = KMainCharInfo::LearnSkillLevel(pSkill->m_nSkillAction);
		KMacro::CSkill::m_n_EVALREF_SKILLLEVEL = skilllevel;

		if (!pSkill->m_vCompare[1].null())
		{
			skilldistance = (int)pSkill->EvaluateParameter(pSkill->m_vCompare[1]);
		}

	}

	CGameTarget * pTarget, * pTemp;
	float dx, dz, dy, len;
	pTarget = CGame_Character::FindCharacter(CGame_Character::m_Master->m_AttackID);
	float min = 0;

	//if (!pTarget || pTarget->m_iDie || pTarget->m_byKind != CK_MONSTER)
	{
		pTarget = 0;
		for (CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end(); ++it)
		{
			pTemp = (*it).second.m_pTarget;
			if (pTemp->m_byKind == CK_MONSTER && pTemp->m_ActionNo < 2 
				&& pTemp->m_iDie == 0 && pTemp->m_AttackID == 0 
				&& pTemp->m_nCurHP == pTemp->m_nMaxHP
				&& KMainCharInfo::m_byLevel >= pTemp->m_pKMacroCode->levelno
				&& KMainCharInfo::m_byLevel < pTemp->m_pKMacroCode->levelno + 13)
			{
				dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTemp->m_vPosi.x);
				dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTemp->m_vPosi.z);
				dy = fabs(CGame_Character::m_Master->m_vPosi.y - pTemp->m_vPosi.y);
				len = sqrtf(dx*dx + dz*dz);
				if (len < fmax)
				{
					if (dy < 32 || (dy <  64 && len > dy * 3 ))
					{
						//len = fabs(sqrtf(dx*dx + dz*dz) - skilldistance);
						if (!pTarget || min > len)
						{
							D3DXVECTOR3 vFrom = CGame_Character::m_Master->m_vPosi;
							D3DXVECTOR3 vTo = pTemp->m_vPosi;
							D3DXVECTOR3 vPick(0, 0, 0);
							bool bChk = true;
							XCollision::m_pModel = NULL;
							vFrom.y += 10;
							vTo.y += 10;
							if (XEngine::Pick(&vPick, vFrom, vTo))
							{
								if (XCollision::m_pModel != pTemp)
									bChk = false;
							}
							if (bChk)
							{
								min = len;
								pTarget = pTemp;
							}
						}
					}
				}
			}
		}
	}
	if (pTarget)
	{
		//TRACE("Auto Attack Start-> ID(%d), time(%8.3f)\n", pTarget->m_CharaterID, g_fCurrentTime);

		//if (min > skilldistance + 240)
		//{
		//	if (!m_Master->m_bRun)
		//		KSocket::WritePacket(C2S_SKILL, "bb", 0, !m_Master->m_bRun);
		//}

		if (skilldistance)
		{
			KGameSys::OnRButtonDown(pTarget, pTarget->m_vPosi, 0);
			//SelUID(pTarget->m_CharaterID, CK_MONSTER, KGameSys::SK_RBUTTON);
			//bRChk =  CGame_Character::Send_Skill(KGameSys::GetSelSkillActionNumber());
		}
		else
			KGameSys::OnLButtonDown(pTarget, pTarget->m_vPosi, 0);
	}
#endif
}

void CGame_Character::Debug_Rest(CGameTarget * pThis)
{
#ifdef _SOCKET_TEST
	if (Game_DebugAttack != _DEBUG_ATTACK_)
		return;

	if (KGameSys::m_nHP < KGameSys::m_nMaxHP - 100)
	{
		if (CGame_Character::m_Master->m_JobNo == 1)
		{
			KMacro::CSkill* pSkill = 0;
			if (KMainCharInfo::LearnSkillLevel(10))
				pSkill = KMacro::FindSkill(10);
			else if (KMainCharInfo::LearnSkillLevel(8))
				pSkill = KMacro::FindSkill(8);
			if (pSkill && !pSkill->WantShowTimer())
			{
				//BYTE nSkill = (BYTE)pSkill->GetIndex();
				int skilllevel = KMainCharInfo::LearnSkillLevel(pSkill->m_nSkillAction);
				KMacro::CSkill::m_n_EVALREF_SKILLLEVEL = skilllevel;
				int nValue = (int)pSkill->EvaluateParameter(pSkill->m_vParam[0]);
				int nCompareMp = (int)pSkill->EvaluateParameter(pSkill->m_vCompare[0]);
				if (KGameSys::m_nHP <= KGameSys::m_nMaxHP - nValue && KGameSys::m_nMP > nCompareMp * 2)
				{
					//CGame_Character::Send_Skill(nSkill);
					//KSocket::WritePacket(C2S_PRESKILL, "bd", nSkill, CGame_Character::m_Master->m_CharaterID);
					pSkill->BeginDelayTimer();               
                    KSocket::WritePacketAutoCrc(C2S_SKILL, "bbd", pSkill->m_nSkillAction, CK_PLAYER, CGame_Character::m_Master->m_CharaterID);
				}
			}
		}
	}


	if (pThis && pThis->m_iDie == 0)
	{
		CGameTarget * pAttack = 0;
		if (CGame_Character::m_Master->m_AttackID != pThis->m_CharaterID)
			pAttack = CGame_Character::FindCharacter(CGame_Character::m_Master->m_AttackID);
		if (pAttack)
		{
			if (pAttack->m_byKind != CK_MONSTER || pAttack->m_iDie)
				pAttack = 0;
			else if (pAttack->m_nCurHP == pAttack->m_nMaxHP)
				pAttack = 0;
			else if (pAttack->m_AttackID != CGame_Character::m_Master->m_CharaterID)
				pAttack = 0;
		}

		if (pAttack == 0)
		{
			BOOL bRChk = FALSE;
			if (CGame_Character::m_Master->m_JobNo == 1 && KGameSys::GetSelSkillActionNumber() > 1)
			{
				//bRChk = KGameSys::OnRButtonDown(pThis, pThis->m_vPosi, 0);
				SelUID(pThis->m_CharaterID, CK_MONSTER, KGameSys::SK_RBUTTON);
				bRChk =  CGame_Character::Send_Skill(KGameSys::GetSelSkillActionNumber());
			}
			if (!bRChk)
				KGameSys::OnLButtonDown(pThis, pThis->m_vPosi, 0);
		}
		else
		{
			TRACE("Auto Attack false-> ID(%d), time(%8.3f)\n", pThis->m_CharaterID, g_fCurrentTime);
		}
	}
#endif
}

//////////////////////////////////////////////////////////////////////////
void CGame_Character::Debug_Item(CGameTarget * pTarget)
{
#ifdef _SOCKET_TEST
	if (Game_DebugAttack != _DEBUG_ATTACK_)
		return;

	CGameDropItem * pTemp, * pItem;
	float dx, dz, len; //, min;
	pItem = NULL;
	bool bItem = true;

	for (CGame_Item::t_ItemInfoMap::iterator it = CGame_Item::m_ItemInfoMap.begin(); it != CGame_Item::m_ItemInfoMap.end(); ++it)
	{
		pTemp = (*it).second.m_pItem;

		dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTemp->m_vPosi.x);
		dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTemp->m_vPosi.z);
		len = sqrtf(dx*dx + dz*dz);

		if (len < 32)
		{
			// 서버 타일 좌표로.
			int nx = ToServer(pTemp->m_vPosi.x, XSystem::m_originPatchX) >> 5 ;
			int nz = ToServer(pTemp->m_vPosi.z, XSystem::m_originPatchY) >> 5;
            KSocket::WritePacketAutoCrc(C2S_PICKUPITEM, "ddd", pTemp->m_ItemID, nx, nz);
			pItem = NULL;
			bItem = false;
		}
		else
		{
			dx = fabs(pTarget->m_vMove.x - pTemp->m_vPosi.x);
			dz = fabs(pTarget->m_vMove.z - pTemp->m_vPosi.z);
			if (sqrtf(dx*dx + dz*dz) < 32)
			{
				if (len <= 64)
				{
					// 서버 타일 좌표로.
					int nx = ToServer(pTemp->m_vPosi.x, XSystem::m_originPatchX) >> 5 ;
					int nz = ToServer(pTemp->m_vPosi.z, XSystem::m_originPatchY) >> 5;
                    KSocket::WritePacketAutoCrc(C2S_PICKUPITEM, "ddd", pTemp->m_ItemID, nx, nz);
				}
				else
				{
					//CGame_Character::Send_Item(180);
					pItem = pTemp;
				}
			}
			//pTemp = pTemp->Next;
		}
	}
	if (pItem)
	{
		XCollision::m_pModel = pItem;
		KGameSys::SelUID(pItem->m_ItemID, CK_ITEM, KGameSys::SK_LBUTTON);
		D3DXVECTOR3 vPick = pItem->m_vPosi;
		vPick.x = floorf(vPick.x);
		vPick.y = floorf(vPick.y);
		vPick.z = floorf(vPick.z);
		CGame_Character::m_fAttackTime = 0;
		CGame_Character::m_Master->SetMove(vPick);
		//KGameSys::OnLButtonDown(0, pItem->m_vPosi, 0);
	}
#endif
}

#endif //_DEBUG

BOOL CGame_Character::Send_Item(int fmax)
{
#ifdef _SOCKET_TEST

	CGameDropItem * pItem = FindNearItem(fmax);
	if (pItem)
	{
		TRACE("Auto Item -> time(%.3f)\n", g_fCurrentTime);
		XCollision::m_pModel = pItem;
		KGameSys::OnLButtonDown(0, pItem->m_vPosi, 0);
		m_bGetItemFailed = true;
		return TRUE;
	} else {
		if (m_bGetItemFailed)
		{
			m_bGetItemFailed = false;
			KGameSys::AddInfoMessage(KMsg::Get(192), KGameSys::TEXTCOLOR_GENERAL, KGameSys::MSG_ITEMGET);
		}
	}
#endif
	return FALSE;
}

/**
 *  유저가 공격 할 때 데미지 프레임에서 호출된다.
 * \param TargetID 데미지를 맞게 되는 타켓 id
 * \param pThis 공격하는 타켓(유저)
 */
void CGame_Character::ActionDamage( DWORD TargetID, CGameTarget* pThis) // DEF_S34_DIOB_080424_06 // DEF_S34_DIOB_080424_13
{
	CGameTarget* pTarget = CGame_Character::FindCharacter( TargetID);

	if( pThis && pTarget && pTarget->m_iDie == 0 && pTarget->m_bRender)
	{
        // 공격이 성공 했을 때
		if( pThis->m_bAttackSuccess & 1)
		{
			BOOL bDirection = TRUE;

			// 몬스터 이고 데미지 다이렉션이 없다면 목을 틀지 않는다.
			if (  pTarget->m_byKind == CK_MONSTER && 
				((CGameMonster*)pTarget)->m_pKMacroCode->damage_direction == 0)
				bDirection = FALSE;

			if (bDirection)
			{
				pTarget->m_bDirection[pTarget->m_pKMacroBone->bone[EFFECTBONE_HEAD]] = 1; //diob=몬스터타겟
				pTarget->m_bDirection[pTarget->m_pKMacroBone->bone[EFFECTBONE_SPINE1]] = 1;

			}
			pTarget->m_DamageTime = 400;

			if (((CGameMonster*)pTarget)->m_nCodeNo == 369 && pTarget->m_byKind == CK_MONSTER)
			{
				((CGameMonster*)pTarget)->ModelChange(6);                
			}

		}
        // 공격이 성공 하지 않았을 때 이므로 회피 했을 때이다.
		else // DEF_S34_DIOB_080424_13
		{
			BYTE bySubAni = 1;

            // 주인공 캐릭터는 회피 하였다고 알려준다.
			if (pThis == CGame_Character::m_Master)
			{
                
                KGameSys::AddInfoMessage(KMsg::Get(139), KGameSys::TEXTCOLOR_ORANGE, KGameSys::MSG_DAMAGE);


			}
            // 주인공이 타켓일 경우에는
			else if( pTarget == CGame_Character::m_Master)
			{
				int nMsg;
				if (pThis->m_bAttackSuccess & 4)
				{
					if (CGame_Character::m_Master->m_JobNo == 0)
					{
						if (CGame_Character::m_Master->m_byWeaponType == 0)
							nMsg = 370;
						else
						{
							nMsg = 787;
							bySubAni = 2;
						}
					}
					else if (CGame_Character::m_Master->m_JobNo == 2)
						nMsg = 381;
				}
				else
					nMsg = 140;

                KGameSys::AddInfoMessage(KMsg::Get(nMsg), KGameSys::TEXTCOLOR_ORANGE, KGameSys::MSG_DAMAGE); // DEF_S34_DIOB_080424_18
            }

            // 현재 액션이 0번 가만히 있을 때 일 경우
			if (pTarget->m_ActionNo == 0)
			{
				//어그리 , 대포 회전 막기 2006_02_16_KENSHIN
				if( !(KGameSys::GetCannonID( ((CGameMonster*)pTarget)->m_nCodeNo )) )
				{
					pTarget->m_Rotate = CGame_Character::CalcRotateYaw(pThis->m_vPosi, pTarget->m_vPosi);
				}

				pTarget->m_Pitch = CGame_Character::CalcRotatePitch(pThis->m_vPosi, pTarget->m_vPosi);

				if (pTarget->m_byKind == CK_MONSTER)
				{
					if (!KGameSys::ChkCastleMonster(pTarget) && 
						((CGameMonster *)pTarget)->m_nCodeNo != 213 && 
						((CGameMonster *)pTarget)->m_nCodeNo != 315 &&
						((CGameMonster *)pTarget)->m_nCodeNo != 312 &&
						((CGameMonster *)pTarget)->m_nCodeNo != 330 &&
						((CGameMonster *)pTarget)->m_nCodeNo != 339 &&
						!(KGameSys::GetCannonID( ((CGameMonster*)pTarget)->m_nCodeNo ))

						)
					{
						// 공성전용 성문과 깃발은 (회피)데미지시 회전 없음 // DEF_S34_DIOB_080424_06
						pTarget->ModelPosition();
						pTarget->ModelChange(5);
					}
				}
				else if (pTarget->m_byKind == CK_PLAYER)
				{


					pTarget->ModelPosition();
					pTarget->ModelChange(3, bySubAni);
			
                }
			} // end if 액션이 0번일 때
		} // end else 공격 이 성공하지 못했을 때
	} // end if 타켓이 존재하고 죽지 않았을 때
}

void CGame_Character::Set_RenderFlag(BYTE byFlag)
{
	m_byRenderFlag = byFlag;
}

BOOL CGame_Character::Chk_RenderFlag(CGameTarget* pTarget)
{
	if (CGame_Character::m_Master && CGame_Character::m_Master->m_n64MState & CMS_DESTROYSIGHT)
	{
		if (pTarget != CGame_Character::m_Master)
			return FALSE;
	}

	if (!pTarget)
		return FALSE;

	switch (pTarget->m_byKind)
	{
		case CK_PLAYER:
			{
				if (pTarget == CGame_Character::m_Master)
					return TRUE;

				if (m_byRenderFlag & RENDERFLAG_PLAYER)
					return FALSE;
			} break;
		case CK_MONSTER:
			{
				if (m_byRenderFlag & RENDERFLAG_MONSTER)
					return FALSE;
			} break;
		case CK_NPC:
			{
				if (m_byRenderFlag & RENDERFLAG_NPC)
					return FALSE;
			} break;
	}

	return TRUE;
}

void CGameTarget::SetTip(LPCTSTR pString, DWORD color, DWORD dwLife, BOOL bShowName)
{


	SAFE_DELETE(m_pFont);

	if (pString && *pString != 0)
	{
		m_bShowName = bShowName;
		if (bShowName)
		{
			if ((m_dwGState & CGS_ONPK) && m_byKind == CK_PLAYER)
			{
				if (m_dwGState & CGS_PKSTATEOPEN)
					m_pFont = XFont::Create(m_pCharaterName, KGameSys::TEXTCOLOR_RED, XFont::CENTER | XFont::UPPER);
				else
					m_pFont = XFont::Create(KMsg::Get(548), KGameSys::TEXTCOLOR_RED, XFont::CENTER | XFont::UPPER);
			}
			else
			{
				if (strlen(m_pCharaterGuildName) > 0 && strlen(m_pCharaterGuildClassName) > 0 && !(m_dwGState & CGS_ONPK) && m_byKind == CK_PLAYER)
				{
					// 공성전일때 같은 길드원이나 동맹이면 이름이 파란색, 그외 빨간색(내가 임시 길드원이 아니야 한다.)
					if (KMainCharInfo::m_bCastle && KGuildSystem::Chk_GuildWarGID(m_dwGID) && KMainCharInfo::m_nGuildClass != 6)				
					{
						if (KGuildSystem::Chk_GuildMember((char*)m_pCharaterName) || 
							KGuildSystem::Chk_AllianceGuildMember((char*)m_pCharaterGuildName))
						{
							if (m_dwGState & CGS_KO || m_iDie != 0)
							{
								if(m_n64MState != CMS_HIDE_CANNON)
								{
									m_pFont = XFont::CreateEX(pString, KMsg::Make(503, m_pCharaterGuildClassName, m_pCharaterGuildName).c_str(), RGB(130, 130, 130), XFont::CENTER | XFont::UPPER);
								}
								else
								{
									m_bShowName = FALSE;
								}
							}
							else
							{
								if(m_n64MState != CMS_HIDE_CANNON)
								{
									m_pFont = XFont::CreateEX(pString, KMsg::Make(503, m_pCharaterGuildClassName, m_pCharaterGuildName).c_str(), KGameSys::TEXTCOLOR_BLUE, XFont::CENTER | XFont::UPPER);
								}
								else
								{
									m_bShowName = FALSE;
								}
							}
						}
						else
						{
							if (m_dwGState & CGS_KO || m_iDie != 0)
								return;
							else
								m_pFont = XFont::CreateEX(pString, KMsg::Make(503, m_pCharaterGuildClassName, m_pCharaterGuildName).c_str(), KGameSys::TEXTCOLOR_RED, XFont::CENTER | XFont::UPPER);
						}
					}
					else				
						m_bShowName = FALSE;
				}
				else
					m_bShowName = FALSE;
			}
		}
		else
		{			
			if (m_byKind == CK_PLAYER && !(m_dwGState & CGS_ONPK) && m_pCharaterGuildName[0])
			{	// 플레이어일때				
				const std::string guildLabel = m_pCharaterGuildClassName[0]
					? KMsg::Make(503, m_pCharaterGuildClassName, m_pCharaterGuildName)
					: m_pCharaterGuildName;
				if (KMainCharInfo::m_bCastle && KGuildSystem::Chk_GuildWarGID(m_dwGID) && KMainCharInfo::m_nGuildClass != 6)				
				{	// 공성전일때 같은 길드원이나 동맹이면 이름이 파란색, 그외 빨간색(내가 임시 길드원이 아니야 한다.)			
					if (KGuildSystem::Chk_GuildMember((char*)m_pCharaterName) || 
						KGuildSystem::Chk_AllianceGuildMember((char*)m_pCharaterGuildName))
					{
						if (m_dwGState & CGS_KO || m_iDie != 0)
							m_pFont = XFont::CreateEX(pString, guildLabel.c_str(), RGB(130, 130, 130), XFont::CENTER | XFont::UPPER);
						else
							m_pFont = XFont::CreateEX(pString, guildLabel.c_str(), KGameSys::TEXTCOLOR_BLUE, XFont::CENTER | XFont::UPPER);
					}
					else
					{
						if (m_dwGState & CGS_KO || m_iDie != 0)
							return;
						else
							m_pFont = XFont::CreateEX(pString, guildLabel.c_str(), KGameSys::TEXTCOLOR_RED, XFont::CENTER | XFont::UPPER);
					}
				}
				else	// 일반상태일때				
					m_pFont = XFont::CreateEX(pString, guildLabel.c_str(), color, XFont::CENTER | XFont::UPPER);
			}
			else if( strlen(m_pCharaterGuildName) > 0 && m_byKind == CK_MONSTER )	// 몬스터일때
			{
				if( strlen(m_pCharaterGuildClassName) > 0 && (m_dwGState & CGS_SIEGEGUNCONTROL))
				{	// 탑승했을 경우 
					if(KGuildSystem::Chk_AllianceGuildMember((char*)m_pCharaterGuildName))
						m_pFont = XFont::CreateEX(pString, KMsg::Make(1226, m_pCharaterGuildClassName).c_str(), KGameSys::TEXTCOLOR_YELLOW, XFont::CENTER | XFont::UPPER);
					else 
						m_pFont = XFont::CreateEX(pString, KMsg::Make(1226, m_pCharaterGuildClassName).c_str(), KGameSys::TEXTCOLOR_PUPIL, XFont::CENTER | XFont::UPPER);
				}
				else
				{	// 탑승 안했을 경우 
					if(KGuildSystem::Chk_AllianceGuildMember((char*)m_pCharaterGuildName))						
						m_pFont = XFont::Create(pString, KGameSys::TEXTCOLOR_YELLOW, XFont::CENTER | XFont::UPPER);
					else 
						m_pFont = XFont::Create(pString, KGameSys::TEXTCOLOR_PUPIL, XFont::CENTER | XFont::UPPER);
				}
			}
			else
			{
				// PK모드이면 이름을 '자객'이라고 표시하고 글자색은 빨간색으로.
				if ((m_dwGState & CGS_ONPK) && m_byKind == CK_PLAYER)
				{
					std::strstream s;
					if (m_dwGState & CGS_PKSTATEOPEN)
						s << pString << std::ends;
					else
						s << "[" << KMsg::Get(548) << "] " << pString << std::ends;

					m_pFont = XFont::Create(s.str(), KGameSys::TEXTCOLOR_RED, XFont::CENTER | XFont::UPPER);
				}
				else
				{
					// 공성전에서 길드원이아닌 사람은 다 적으로 간주
					// 동맹원이나 같은 길드원은 전부 길드에 가입된 상태이기 때문에 길드에 가입되지 않은 상태면
					// 당연히 같은 동맹원이나 길드원이 아니다.
					if (KMainCharInfo::m_bCastle && m_byKind == CK_PLAYER && KGuildSystem::Chk_GuildWarGID(m_dwGID))
					{
						int nChk = KGuildSystem::Chk_GuildMember_Case((char*)m_pCharaterName, 6);
						if (nChk == 1)			// 같은 길드원이고 임시원이 아님
						{
							if (m_dwGState & CGS_KO || m_iDie != 0)
								m_pFont = XFont::Create(pString, RGB(130, 130, 130), XFont::CENTER | XFont::UPPER);
							else
								m_pFont = XFont::Create(pString, KGameSys::TEXTCOLOR_BLUE, XFont::CENTER | XFont::UPPER);
						}
						else if (nChk == 0)		// 같은 길드원이지만 임시길드원
							m_pFont = XFont::Create(pString, color, XFont::CENTER | XFont::UPPER);
						else
						{
							if (KGuildSystem::Chk_AllianceGuildMember_ID(m_dwGID))		// 같은 동맹 길드
							{
								if (m_dwGState & CGS_KO || m_iDie != 0)
									m_pFont = XFont::Create(pString, RGB(130, 130, 130), XFont::CENTER | XFont::UPPER);
								else
									m_pFont = XFont::Create(pString, KGameSys::TEXTCOLOR_BLUE, XFont::CENTER | XFont::UPPER);
							}
							else				// 그외 상대 길드
							{
								if (m_dwGState & CGS_KO || m_iDie != 0)
									return;
								else
									m_pFont = XFont::Create(pString, KGameSys::TEXTCOLOR_RED, XFont::CENTER | XFont::UPPER);
							}
						}
					}
					else	
						m_pFont = XFont::Create(pString, color, XFont::CENTER | XFont::UPPER);
				}			
			}
		}

        // 기본 몬스터 및 캐릭터 닉 네임을 표시한다.
		if (m_pFont)
		{
			D3DXVECTOR3 v = *GetEffectBoneTranslation(EFFECTBONE_HEAD) + D3DXVECTOR3(m_pKMacroCode->scale[2], m_pKMacroCode->scale[1], m_pKMacroCode->scale[3]);
			m_pFont->SetWorld(&v);
		}

		m_dwLife = dwLife;
	}
}


void CGameTarget::SetTipEX(LPCTSTR pString, DWORD color)
{
	SAFE_DELETE(m_pFontEX);
	if (pString && *pString != 0)	
		m_pFontEX = XFont::Create(pString, color, XFont::CENTER | XFont::UPPER);	
}

void CGameTarget::DeleteSetTip()
{
	SAFE_DELETE(m_pFont);
}

void CGameTarget::DeleteSetTipEX()
{
	SAFE_DELETE(m_pFontEX);
}

void CGameTarget::SetWeaponItemIndex(WORD ItemIndex)
{
	// 착용하고 있는 무기 아이템 번호를 가지고 있고
	m_nWeaponItemIndex = ItemIndex;

	// 무기의 타입과 공격 속도를 가지고 있자.
	KMacro::CItem* pItemDB = (KMacro::CItem*) KMacro::FindMacro(KMacro::CMacroBase::MT_ITEM, ItemIndex);

	if (!pItemDB)
	{
		m_fWeaponDelay = 0.7f;
		m_byWeaponType = 0;
	}
	else
	{
		m_fWeaponDelay = pItemDB->m_fWeaponDelay;
		m_byWeaponType = pItemDB->m_nSmallClass == ISC_SWORD2HAND ? 1:0;
	}	
}
WORD CGameTarget::GetWeaponItemIndex()
{
	return m_nWeaponItemIndex;
}

void CGameTarget::SetHelmetItemIndex(WORD ItemIndex)
{	
	m_nHelmetItemIndex = ItemIndex;
}

void CGameTarget::SetBootsItemIndex(WORD ItemIndex)
{
	m_nBootsItemIndex = ItemIndex;
}

void CGameTarget::SetWeaponItemInfo( __int64 dwGSate)
{
//	m_nMagicStone = nStone;

    // 64비트 전체를 dwgsate로 체운다.
	__int64 dwGSateShift;
	dwGSateShift = dwGSate << 32;
	dwGSateShift = dwGSateShift >> 32;

    // 아이템이 믹스 상태라면
	if (dwGSateShift & CGS_MIX)
	//if( dwGSate & CGS_DARK ||
	//	dwGSate & CGS_SAINT ||
	//	dwGSate & CGS_FLAME ||
	//	dwGSate & CGS_ICE ||
	//	dwGSate & CGS_LIGHT ||
	//	dwGSate & CGS_POISON ||
	//	dwGSate & CGS_PARAL ||
	//	dwGSate & CGS_POWER ||
	//	dwGSate & CGS_TECH	||
	//	dwGSate & CGS_FANTA ||
	//	dwGSate & CGS_BLOOD )
	{
        // 아이템이 2단계 믹스 상태라면
		if( dwGSateShift& CGS_MIX_LEVEL2)
		{
            // 16진수 상위 3자리 + 10 하여 2단계를 구분한다.
			m_nMagicStone = (int)(dwGSateShift&(~CGS_MIX_LEVEL2));
			m_nMagicStone = m_nMagicStone/CGS_DARK;
			m_nMagicStone += 10;
		}
		else
			m_nMagicStone = (int)(dwGSateShift/CGS_DARK);
	}
	else
	{

		if (m_nMagicStone != 0)
			((CGameUser *)this)->DeleteWeaponEffect();

		m_nMagicStone = 0;
	}

}

void CGameTarget::SetDefenscItemInfo(__int64 dwGSate)
//#else	// DEF_SETITEM_CHANGECODE_SEA_20060612
//void CGameTarget::SetDefenscItemInfo(DWORD dwGSate)
//#endif	// DEF_SETITEM_CHANGECODE_SEA_20060612
{
	//	m_nMagicStone = nStone;

	__int64 dwGSateShift;
	dwGSateShift = dwGSate >> 32;
	dwGSateShift = dwGSateShift << 32;
	switch(dwGSateShift) {
	case CGS_MIX_HALFSETDEF_46:			m_nSetItem = 46;	break;
	case CGS_MIX_FULLSETDEF_46:			m_nSetItem = 460;	break;
	case CGS_MIX_HALFSETDEF_50:			m_nSetItem = 50;	break;
	case CGS_MIX_FULLSETDEF_50:			m_nSetItem = 500;	break;
	case CGS_MIX_HALFSETDEF_55:			m_nSetItem = 55;	break;
	case CGS_MIX_FULLSETDEF_55:			m_nSetItem = 550;	break;	
	case CGS_MIX_HALFSETDEF_60:			m_nSetItem = 60;	break; //diob=화주아이템
	case CGS_MIX_FULLSETDEF_60:			m_nSetItem = 600;	break; //diob=화주아이템풀세트
	default:
		{
			if( m_nSetItem != 0)
				((CGameUser *)this)->DeleteDefenceEffect();

			m_nSetItem = 0;
		}
		break;
	}
}

BOOL CGameTarget::Chk_DashSkill(BYTE bySkill)
{
	switch (m_byKind)
	{
		case CK_PLAYER:
			{
				int	nJobNo = ((CGameUser*)this)->m_JobNo;
				if (nJobNo == PC_KNIGHT)
				{
					if (bySkill == 21)	// 대쉬 기술
						return TRUE;
				}
			} break;
	}

	return FALSE;
}

BOOL CGameTarget::Chk_DashSkillRange(float flen , BYTE byType)
{
	// 대쉬 기술을 시전중이면(시전은 이동)
	if (byType)
	{
		if (m_byDashkSkillCast == 1)
		{
			float fRange=30;
			KMacro::CItem* pItem = KMainCharInfo::GetWearWeapon();
			if (pItem)
				fRange = pItem->m_wRange;

			// 공격 가능 거리는 가지고 있는 무기거리를 기본으로 한다.
			if (flen > fRange)
			{
			//	CGame_Character::m_bFollow = true;			
			//	CGame_Character::m_Master->m_MoveGubun = 1;

				return FALSE;
			}
			else
			{
				CGame_Character::m_bFollow = false;
				CGame_Character::m_Master->m_MoveGubun = 0;
				return TRUE;
			}
		}
	}
	else if (m_byDashkSkillCast == 0)
	{
		// 대쉬 시전 기술은 대상과 거리가 60이상이여만 한다.
		if (flen < 60)
		{
			KGameSys::AddInfoMessage(KMsg::Get(776), KGameSys::TEXTCOLOR_FAILED);
			return FALSE;
		}
		else
			return TRUE;
	}

	return FALSE;
}

BYTE CGameTarget::Chk_DashSkillCast()
{
	return m_byDashkSkillCast;
}

void CGameTarget::Set_DashSkillCast(BYTE bySkill, int ntargetID, WORD wCurHP, WORD wCurHP_ADD, BYTE bySuccess)
{
	m_byDashSkill_Index = bySkill;
	m_nDashSkill_TargetID = ntargetID;
	m_wDashSkill_CurHP = wCurHP;
	m_wDashSkill_CurHP_ADD = wCurHP_ADD;
	m_byDashSkill_Success = bySuccess;

	m_byDashkSkillCast = 2;
}

void CGameTarget::End_DashSkill()
{	
	if (m_byDashkSkillCast == 0)
		return;

	m_byDashkSkillCast = 0;
	m_nDashSpeed = 0;

	if (this == CGame_Character::m_Master)
	{
		m_nDashSkillAttackDelayTime = -1;

		KGameSys::SelUID(-1, SK_NONE, SK_NONE);
		m_vAttack = m_vMove = m_vPosi;
		ModelPosition();
		CGame_Character::m_Master->m_MoveGubun = 1;
	}
}

void CGameTarget::Start_DashSkill(int nID)
{
	CGameTarget* pTarget = CGame_Character::FindCharacter(nID);
	if (pTarget)
	{
		m_byDashkSkillCast = 1;
		m_nDashSpeed = KGameSys::m_nTempMoveSpeed;

		if (this == CGame_Character::m_Master)
		{
			CGame_Character::m_bFollow = true;
			CGame_Character::m_Master->m_MoveGubun = 1;
			CGame_Character::m_Master->m_vMove = pTarget->m_vPosi;

			m_nDashSkillAttackDelayTime = GetTickCount();
		}		
	}
}

BOOL CGameTarget::Chk_DashSkillAttackDelay()
{
	if (m_nDashSkillAttackDelayTime == -1)
		return TRUE;

	if (GetTickCount() - m_nDashSkillAttackDelayTime > 1500)
	{
		KGameSys::AddInfoMessage(KMsg::Get(777), KGameSys::TEXTCOLOR_FAILED);
		return FALSE;
	}

	return TRUE;
}

BOOL CGameTarget::Chk_RangeSkillCast()
{
	if (CGame_Character::m_Master->m_byRangeSkillCast == 2 &&
		CGame_Character::m_Master->m_byRangeSkillIndex != 0)
		return TRUE;

	return FALSE;
}

void	CGameTarget::OnCollectLight()
{
	LEngine::CollectLight(m_vCenter);
	m_vLightDirection = LEngine::m_vDirection;
	m_vLightColor = LEngine::m_vColor;
}

void	CGameTarget::OnPreRender()
{
	LEngine::SetLight(m_vLightColor, m_vLightDirection);
}
