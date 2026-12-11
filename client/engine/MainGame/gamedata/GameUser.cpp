#include "stdafx.h"
#include "GameUser.h"
#include "GameMonster.h"
#include "GameEffect.h"
#include "GameSkill.h"
#include "../roam.h"
#include "../KGameSys.h"
#include "../KGameSysEx.h"
#include "../XSound.h"
#include "../KSocket.h"

static char *g_userClothesDir	= "Data\\Model\\Clothes\\";
static char *g_userMotionDir	= "Data\\Model\\Motion\\";
static char *g_userWeaponDir	= "Data\\Item\\Weapon\\";
static char *g_userFlagDir		= "Data\\Item\\Flag\\";

CGameUser::CGameUser()
{
	m_SpeciesNo = 0;
	m_JobNo = 0;
	m_ModeNo = 1;
	
	m_MotionNo[0] = m_MotionNo[1] = 0;

	ClearParts();

#ifdef _SOCKET_TEST
	m_byEnd = 0;
	m_byKind = -1;
#endif
	m_iDie = 0;
	memset( szGamerName, 0, sizeof( szGamerName));
	memset( szGamerGuildName, 0, sizeof( szGamerGuildName));
	memset( szGamerGuildClass, 0, sizeof( szGamerGuildClass));
	memset( vResultVec3, 0, sizeof vResultVec3 );

	m_byHair = 1;
	m_byFace = 1;
	m_bSkillAttackSuccess = 0;	
	m_nTargetID_PvP = 0;

	m_metamoType = METAMO_ORIGIN; // 원형
	m_metamoLevel = 0;			
	m_byAttackType=0;

	m_pFlagMarkTexture = NULL;
	m_hFlagParticle = -1;

	m_hWeaponParticle = -1;


	m_hDefenseParticle = -1;
	m_hSetItemFx = -1;

	

	m_numSubTargets = 0;

	m_petModel = NULL;
	m_petYawTime = 1000;
	m_petMoveTime = 1000;

	m_petParticle = -1;

	m_oldRotate = 0.0f;
	nEffectCount = 0;
}

CGameUser::~CGameUser()
{
	DetachPet();

	SAFE_RELEASE(m_pFlagMarkTexture);
	if (m_hFlagParticle != -1)
		g_particleEntityManager.RemoveParticle(m_hFlagParticle, true);	
	DeleteWeaponEffect();



	DeleteDefenceEffect();


 
}

void CGameUser::ClearParts()
{
	m_WeaponNo[0] = m_WeaponNo[1] = m_ShieldNo[0] = m_ShieldNo[1] = 0;
	memset(m_ClothesItem, 0, sizeof(m_ClothesItem));
	memset(m_ClothesGubun, 0, sizeof(m_ClothesGubun));
}

void	CGameUser::OnChangedBone()
{
	char szTempName[MAX_PATH];

	if (m_metamoType != METAMO_ORIGIN)
	{
		if (m_metamoLevel < 3)
			wsprintf(szTempName, "%sTGB%02d_Bone", g_userMotionDir, m_metamoType);
		else
			wsprintf(szTempName, "%sTGD%02d_Bone", g_userMotionDir, m_metamoType);
	}
	else
		wsprintf(szTempName, "%sT%c_Bone", g_userMotionDir, GameObject::m_GO_sJob[m_JobNo]);	

#ifndef _SOCKET_TEST
	if (!GameObject::m_strBone.empty())
		strcpy(szTempName, GameObject::m_strBone.c_str());
#endif	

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
	Load(szTempName);
	ASSERT(m_pBone);

	float scale = 1.0f;
	if (m_pKMacroCode)
		scale = m_pKMacroCode->scale[0];
	InitModel(m_vPosi, scale);
}

void	CGameUser::OnChangedAni()
{
	ClearEffectParticles();

	if (m_nAnim) {
		ASSERT(m_nAnim == 1);
		FreeAnim(0);
	}

	if (!GameObject::m_strMotion.empty())
		Load(GameObject::m_strMotion.c_str());

	ASSERT(m_nAnim == 1);
	m_fMotionNo = -1;
	m_bShieldRender = true;
}
void	CGameUser::OnChangedWeapon()
{
	m_ModelWeapon.Destroy();
	m_ModelShield.Destroy();
	m_ModelFlag.Destroy();
	SAFE_RELEASE(m_pFlagMarkTexture);

	g_particleEntityManager.RemoveParticle(m_hFlagParticle, true);
	m_hFlagParticle = -1;	
	
	//if (m_hWeaponParticle != -1)
	//{
	//	g_particleEntityManager.RemoveParticle(m_hWeaponParticle, true);
	//	m_hWeaponParticle = -1;
	//	nEffectCount =0;
	//}
	DeleteWeaponEffect();

#ifdef _SOCKET_TEST
	
	if (m_metamoType == METAMO_ORIGIN)
	{
		if (m_WeaponNo[0] )
		{
			m_ModelWeapon.Load(va("%sP%c_S%d_%02d", g_userWeaponDir, GameObject::m_GO_sSpecies[m_SpeciesNo], m_WeaponNo[0], m_WeaponNo[1]), CModelFile::SHADER);
			if (!m_ModelWeapon.m_nMesh )
			{
				m_ModelWeapon.Load(va("%sP%c_S%d_%02d", g_userWeaponDir, GameObject::m_GO_sSpecies[m_SpeciesNo], 1, 1));
			}
		}
		if (m_ModelWeapon.m_nMesh) 
			m_ModeNo = 1;
		else
			m_ModeNo = 0;

		if (m_SpeciesNo == 2 )
		{
			m_ModelShield.Load(va("%sPB_B1_01", g_userWeaponDir));
		}
		else if (m_SpeciesNo == 0 && m_ShieldNo[0] )
		{
			m_ModelShield.Load(va("%sP%c_B%d_%02d", g_userWeaponDir, GameObject::m_GO_sSpecies[m_SpeciesNo], m_ShieldNo[0], m_ShieldNo[1]));
			if (!m_ModelShield.m_nMesh && m_ShieldNo[1] > 1 )
			{
				m_ShieldNo[1] = 1;
				m_ModelShield.Load(va("%sP%c_B%d_%02d", g_userWeaponDir, GameObject::m_GO_sSpecies[m_SpeciesNo], m_ShieldNo[0], m_ShieldNo[1]));
			}
		}

		if (m_FlagNo[0])
		{
			if (m_flagMarkIndex > 0 && m_FlagNo[1] >= 1 && m_FlagNo[1] <= 6) // 길드 문장 조합 깃발
			{
				m_ModelFlag.Load(va("%sMotion\\Flag_Bone", g_userFlagDir));
				m_ModelFlag.Load(va("%sMotion\\Flag_0_a_01", g_userFlagDir));

				m_ModelFlag.Load(va("%sClothes\\Flag_%02d", g_userFlagDir, m_FlagNo[1]));
				m_ModelFlag.PlayAnimation(0, 0);

				XSystem::SetPath(0, g_userFlagDir);
				m_pFlagMarkTexture = CTexture::Load(va("Clothes\\Tex\\flag_c_%02d.gtx", m_flagMarkIndex), 0);
				assert(m_pFlagMarkTexture);

				assert(m_flagInnerColorIndex >= 1 && m_flagInnerColorIndex <= 16);
				assert(m_flagOuterColorIndex >= 1 && m_flagOuterColorIndex <= 16);

				m_flagInnerColor = KGameSys::m_flagColorMap[m_flagInnerColorIndex-1];
				m_flagOuterColor = KGameSys::m_flagColorMap[m_flagOuterColorIndex-1];
			}
			else
			{
				m_ModelFlag.Load(va("%sMotion\\EFlag_Bone", g_userFlagDir));
				m_ModelFlag.Load(va("%sMotion\\EFlag_0_a_01", g_userFlagDir));

				m_ModelFlag.Load(va("%sClothes\\EFlag_%02d", g_userFlagDir, m_FlagNo[1]));
				m_ModelFlag.PlayAnimation(0, 0);							
			}			

			//TRACE("Flag Equipped (%d %d)\n", m_FlagNo[0], m_FlagNo[1]);
		}
	}

	if (m_ActionNo == 1 )
	{
		ModelChange(0);
	}
	else if (m_ActionNo > -1 )
	{
		int iAcNo = m_ActionNo;
		m_ActionNo = -1;
		ModelChange(iAcNo);
	}

#else

	if (!GameObject::m_strWeapon.empty())
		m_ModelWeapon.Load(GameObject::m_strWeapon.c_str());
	if (!GameObject::m_strShield.empty())
		m_ModelShield.Load(GameObject::m_strShield.c_str());
	if (!GameObject::m_strFlag.empty())
		m_ModelFlag.Load(GameObject::m_strFlag.c_str());

#endif
}

void CGameUser::OnChangedPart()
{	
	char szTempName[256];	
	BOOL bLoad;
	int iPartNo;

	const char *DefensePrtName;
	char szEf_DefenseName[MAX_PATH]={0, };
	int nFullSet =0;
	int nLevel =0;



	for (int i = 0; i < m_nMesh; i++) 
		m_vpMesh[i]->Release();

	m_nMesh = 0;

#ifndef _SOCKET_TEST

	if (!GameObject::m_strClothes[0].empty())
	{
		for (iPartNo=0; iPartNo < 10; iPartNo++)
		{
			if (!GameObject::m_strClothes[iPartNo].empty())
			{
				bLoad = Load(GameObject::m_strClothes[iPartNo].c_str());
			}
		}

		return;
	}

#endif
	
	// 변신후..
	if (m_metamoType != METAMO_ORIGIN)
	{
		if (m_metamoLevel < 3)
		{
			for (i = 1; i <= 10; i++)
			{
				bLoad = Load(va("%sGB%02d_B%02d", g_userClothesDir, m_metamoType, i));
			}
		}
		else
		{
			for (i = 1; i <= 10; i++)
			{
				bLoad = Load(va("%sGD%02d_B%02d", g_userClothesDir, m_metamoType, i));
			}
		}
	}
	else
	{
		for (iPartNo=0; iPartNo<GO_PART; ++iPartNo)
		{
			if (iPartNo == 5)
			{
				ChangeHelmetOption();
			}
			else
			{
				if (m_ClothesGubun[iPartNo] > 0 || m_ClothesItem[iPartNo] > 0)
					wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], m_ClothesGubun[iPartNo], GameObject::m_GO_sClothes_Gubun[iPartNo], m_ClothesItem[iPartNo]);
				else
					wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[iPartNo], m_PartNo[iPartNo]);

				//diob=궁수 치마(P) "_t" 틴버전(setting.ini에 tHigh_Effect2)
				if (m_JobNo == 2 && iPartNo == 2 && (!KGameSys::IsAdultVersion() || KSetting::op.m_nHigh_Effect2==0) )
					strcat(szTempName, "_t");

				bLoad = Load(szTempName);

				if (bLoad == FALSE && m_PartNo[iPartNo] > 0)
				{
					Load(va("%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[iPartNo], m_PartNo[iPartNo]));
				}
				else if( bLoad == TRUE )
				{		// if( bLoad == TRUE )
					if( m_hSetItemFx == -1 )
					{						
						if( m_nSetItem > 0 )			// 셋트 아이템을 착용했을경우 
						{
							if( KSetting::op.m_nEffect != 2)			// 이펙트 옵션이 '하'이면 안나오게 
							{
								switch(m_nSetItem) {
								case 46:
									nLevel = 46;
									nFullSet = 1;
									break;
								case 50:
									nLevel = 50;
									nFullSet = 1;
									break;
								case 55:
									nLevel = 55;
									nFullSet = 1;
									break;
								case 60:
									nLevel = 60;
									nFullSet = 1;
									break;
								case 460:
									nLevel = 46;
									nFullSet = 2;
									break;
								case 500:
									nLevel = 50;
									nFullSet = 2;
									break;
								case 550:
									nLevel = 55;
									nFullSet = 2;
									break;
								case 600:
									nLevel = 60;
									nFullSet = 2;
									break;
								}
								sprintf(szEf_DefenseName, "ef_setitem_%02d%02d%02d", nFullSet, nLevel, this->m_JobNo);
								DefensePrtName =  szEf_DefenseName;
								if( DefensePrtName)			// 이펙트 이름이 있으면 
								{
///									if (CGame_Character::m_Master && m_CharaterID == CGame_Character::m_Master->m_CharaterID)
									if( m_CharaterID)
										m_hSetItemFx = g_fxEntityManager.AddFxToTarget(DefensePrtName, m_CharaterID, false);
								}
							}
							else
							{
								DeleteDefenceEffect();
							}
						}
						else
						{
							DeleteDefenceEffect();
						}
					}
				}
			}			
		}
	}


}

void CGameUser::ChangeHelmetOption()
{
	char szTempName[MAX_PATH];
	int nPartNo = 5;

	if (m_metamoType != METAMO_ORIGIN)	
		return;

	BOOL bShowHelmet = FALSE;
	switch( KSetting::op.m_ShowHelmet)
	{
		case 1:		// 내 투구 안보임
			{
				if (this != CGame_Character::m_Master)
					bShowHelmet = TRUE;
				else
				{
					if ((m_ClothesGubun[nPartNo] == 100) 
						)
					{
						bShowHelmet = TRUE;
					}
					else
					{
						if (m_ClothesItem[nPartNo] > 0)
							wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[nPartNo], m_byHair); //, m_ClothesItem[nPartNo]);
						else
							wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[nPartNo], m_byHair);
					}
				}
			} break;
		case 2:		// 전체 투구 안보임
			{
				if ((m_ClothesGubun[nPartNo] == 100) 
					)
					bShowHelmet = TRUE;
				else
				{
					if (m_ClothesItem[nPartNo] > 0)
						wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[nPartNo], m_byHair ); // m_ClothesItem[nPartNo]);
					else
						wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[nPartNo], m_byHair);
				}
			} break;
		default:	// 전체 투구 보임
			{
				bShowHelmet = TRUE;				
			} break;
	}

	if (bShowHelmet)
	{
		if (m_ClothesGubun[nPartNo] > 0 || m_ClothesItem[nPartNo] > 0 )
			wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], m_ClothesGubun[nPartNo], GameObject::m_GO_sClothes_Gubun[nPartNo], m_ClothesItem[nPartNo]);
		else
			wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[nPartNo], m_PartNo[nPartNo]);
	}

	BOOL bLoad = Load( szTempName );
	if (bLoad == FALSE && m_PartNo[nPartNo] > 0 )
	{
		wsprintf(szTempName, "%sC%c_%d_%c%02d", g_userClothesDir, GameObject::m_GO_sJob[m_JobNo], 0, GameObject::m_GO_sClothes_Gubun[nPartNo], m_PartNo[nPartNo]);
		Load( szTempName );
	}	
}

void CGameUser::Metamorphose(int type, int level)
{
	effectType_t etype;
	
	switch (type == METAMO_ORIGIN ? m_metamoType : type)
	{
		case METAMO_YUNGSANG:
			etype = ET_METAMO_FOG_YUNGSANG;
			break;
		case METAMO_GUNCHI:
			etype = ET_METAMO_FOG_GUNCHI;
			break;
		case METAMO_TUGUK:
			etype = ET_METAMO_FOG_TUGUK;
			break;
	}
	
	g_effectEntityManager.CreateEffect(etype, m_CharaterID, m_CharaterID, 0);

	m_metamoType = type;
	m_metamoLevel = level;	
	
	if (type == METAMO_ORIGIN) // 원래 플레이어로 변신
	{
		CGame_Character::m_pJobSys = KMacro::CJobSystem::Find(CGame_Character::m_Master->m_JobNo);

		m_pKMacroCode = KMacro::FindCharacterInfo(m_JobNo);
		ASSERT(m_pKMacroCode);
		m_pKMacroBone = KMacro::FindCharacterBoneInfo(m_SpeciesNo);
		ASSERT(m_pKMacroBone);

		OnChangedBone();
		OnChangedPart();

		ModelChange(0); // 플레이어 변신 모션은 따로 없다

		m_prtBundle.RemoveAll();
	}
	else
	{
		CGame_Character::m_pJobSys = KMacro::CJobSystem::Find(100+m_metamoType);

		m_pKMacroCode = KMacro::FindShinsuInfo(type, level);
		ASSERT(m_pKMacroCode);
		
		m_pKMacroBone = KMacro::FindShinsuBoneInfo(type, level);
		ASSERT(m_pKMacroBone);

		OnChangedBone();
		OnChangedPart();

		ModelChange(9, level == 3 ? 2 : 1); // 변신 모션 (신수로 변신시 이펙트 들어간 모션)

		m_prtBundle.RemoveAll();
/*
		for ( int n=0; n<m_pKMacroCode->numParticles; n++)
		{
			KMacro::particleInfo_t *prtinfo = &m_pKMacroCode->particles[n];
			m_prtBundle.AddParticleToTargetBone(this, prtinfo->name.c_str(), 
				m_CharaterID, prtinfo->effectbone, *(D3DXVECTOR3 *)prtinfo->offset);
		}*/
	}

	m_fEdgeZ = m_vEdge.z * 1.5f * m_pKMacroCode->scale[0];

	ModelPosition();

	OnChangedWeapon();		
}

bool	CGameUser::SetMove(D3DXVECTOR3 & vPick)
{
#ifdef _SOCKET_TEST
	if (CGame_Character::m_Master == this) {

		int nPatchX = int( vPick.x + ( MAP_SIZE * CELL_SIZE * PATCH_SIZE / 2)) / ( MAP_SIZE * CELL_SIZE);
		int nPatchY = int( vPick.z + ( MAP_SIZE * CELL_SIZE * PATCH_SIZE / 2)) / ( MAP_SIZE * CELL_SIZE);
		if (NULL == KMacro::FindMapInfo( nPatchX, nPatchY) )
			return false;
		if (CGame_Character::m_fAttackTime + 0.3f > g_fCurrentTime )
			return false;
		//CGame_Character::Send_Move( -1);
	}
#endif

	//float dx, dz;
	//dx = m_vPosi.x - vPick.x;
	//dz = m_vPosi.z - vPick.z;
	m_vMove = vPick;
	m_Rotate = CGame_Character::CalcRotateYaw(m_vMove, m_vPosi);
	m_Pitch = CGame_Character::CalcRotatePitch(m_vMove, m_vPosi);
	ModelPosition();

	if (m_dwGState & CGS_OPENBOX)
	{
		;
	}
	else
	{
		if (Chk_DashSkillCast()==0)
			ModelChange(1);		
	}
	
	m_MoveGubun = 1;	// 이동

	return true;
}

void CGameUser::SetotherEffect(DWORD dMState, int targetID)
{
	CGameTarget *pTarget = CGame_Character::FindCharacter(targetID);
	if (pTarget)
	{
		switch (dMState)
		{
			case CMS_HASTE: // 극표술
				g_effectEntityManager.CreateEffect(ET_HASTE, m_CharaterID, targetID, 1);
				break;
		}
	}	
}

#ifdef _SOCKET_TEST

int CGameUser::GetRandAttack()
{
	if (m_metamoType != METAMO_ORIGIN)
	{
		// 신수 공격 애니는 랜덤으로 선택
		return RANDOM_INT(1, 3);
	}
	else
	{
		// 무사의 경우 일반 공격이 2가지 버전이 있다.
		// 랜덤으로 2가지 버전을 선택하게 하자.
		if (m_JobNo == PC_KNIGHT && m_byWeaponType == 0)
		{
			if (m_pKMacroBone->motion[0]*(1+m_byAttackType) <= m_AcSubNo)
			{			
				m_byAttackType = RANDOM_INT(0, 6)%2;
				if (m_byAttackType == 1)
					m_AcSubNo = 3;
				else
					m_AcSubNo = 0;
			}

			int nInitCount=1;
			if (m_byAttackType == 1)
				nInitCount = 4;
			
			if (m_ActionNo == GO_ATTACK && m_pKMacroBone->motion[0]*(1+m_byAttackType) > m_AcSubNo)
				return m_AcSubNo + 1;
			else
				return nInitCount;
		}
		else
		{
			if (m_ActionNo == GO_ATTACK && m_pKMacroBone->motion[0] > m_AcSubNo)
				return m_AcSubNo + 1;	
		}
	}

	return 1;
}

// NOTE: gubun (0: 시전준비, 1: 시전, 2: 시전 추가 대상)
void CGameUser::ModelSkill(BYTE bySkill, int targetID, BYTE gubun, WORD wCurHP, WORD wCurHP_ADD, BYTE bSuccess)
{	
	BOOL bModelChange=TRUE;

	// 시전 준비 스킬 해제
	if (m_pPreSkill)
	{
		pG_EffectGroup.DestroyEffect(m_pPreSkill);
		m_pPreSkill = NULL;
	}

	if (m_PlaySound)
	{
		m_PlaySound->Destroy();
		m_PlaySound = NULL;
	}

	if (bySkill >= 64 && !KGameSys::IsTransformSkill( bySkill))
		m_pMacroSkill = KMacro::FindShinsuSkill( m_metamoType, bySkill);
	else
		m_pMacroSkill = KMacro::FindSkill(bySkill, m_JobNo);

	ASSERT(m_pMacroSkill);
	if (!m_pMacroSkill)
		return;

#ifdef _SOCKET_TEST
	if (bModelChange)
		MoveEnd();
#endif

	if (this == CGame_Character::m_Master && m_pMacroSkill->GetPileSkillType() == 2)
	{
		if (gubun == 0)
		{
			KGameSys::m_byPileSkill_TypeB_Cast = 1;
			// 모아서 쏘기
			if (KGameSys::ChkCountryCode( KGameSys::KOR))
				KGameSys::SetPileSkillTime( 2800);
			else
				KGameSys::SetPileSkillTime( 3300);
		}	
		else if (gubun == 1)
		{
			// 모아서 사용하는 기술 초기화
			KGameSys::m_byPileSkill_TypeB_Cast = 0;
			KGameSys::HidePileSkillBar( TRUE);
		}
	}

	CGameTarget *pTarget = CGame_Character::FindCharacter(targetID);
#ifdef _SDW_DEBUG	// 기술 구성 수정
	if (pTarget)
	{
		m_AttackID = targetID;
		if ((gubun == 1 || gubun == 2) && bySkill > 1 )
		{			
			BOOL bShowDamage = TRUE;
			// 데미지 표시를 해야하는 기술인지 확인
			if (m_pMacroSkill->m_byDamageType != 1)
				bShowDamage = FALSE;

			if ((this->m_CharaterID == targetID) &&  m_JobNo == PC_ARCHER && bySkill == 13)
			{
				bShowDamage = 0;
				bModelChange = FALSE;
			}

			if (bShowDamage) // 일반 데미지
			{
				m_bAttackSuccess = bSuccess;
				if (m_JobNo == PC_MAGE && ( bySkill == 2 || bySkill == 25))
					KGameSys::OnDamage( targetID, wCurHP, wCurHP_ADD, m_CharaterID, bSuccess, TRUE, TRUE);
				else
					KGameSys::OnDamage( targetID, wCurHP, wCurHP_ADD, m_CharaterID, bSuccess, TRUE);
			}
		}
		
		if (bModelChange)
		{
			m_vAttack = *pTarget->GetEffectBoneTranslation(EFFECTBONE_SPINE1);
			if (m_CharaterID != targetID)
				m_Rotate = CGame_Character::CalcRotateYaw(m_vAttack, m_vPosi);
			ModelPosition();
		}
	}
#else
	if (pTarget )
	{
		m_AttackID = targetID;
		if ((gubun == 1 || gubun == 2) && bySkill > 1 )
		{			
			int msgType = 1;
			if (m_JobNo == PC_MAGE )
			{	
				if (bySkill == 5 || bySkill == 8 || bySkill == 10 || bySkill == 22 || bySkill == 28 || bySkill == 29 ||
					 bySkill == 57 || bySkill == 58)
					msgType = 0;
			}
			else if (m_JobNo == PC_KNIGHT )
			{	
				if (bySkill == 4 || bySkill == 8 || bySkill == 10)
					msgType = 0;
			}
			else if (m_JobNo == PC_ARCHER )
			{
				if (bySkill == 7 || bySkill == 10)
					msgType = 0;
			}

			if (( this->m_CharaterID == targetID) && bySkill == 13)
			{
				msgType = 0;
				bModelChange = FALSE;
			}

			// 변신기술
			if (bySkill == 100 || bySkill == 101 || bySkill == 102)
				msgType = 0;

			if (msgType == 1) // 일반 데미지
			{
				m_bAttackSuccess = bSuccess;
				if (m_JobNo == PC_MAGE && ( bySkill == 2 || bySkill == 25))
					KGameSys::OnDamage( targetID, wCurHP, wCurHP_ADD, m_CharaterID, bSuccess, TRUE, TRUE);
				else
					KGameSys::OnDamage( targetID, wCurHP, wCurHP_ADD, m_CharaterID, bSuccess, TRUE);
			}
		}
		//m_pAttackTarget = pTarget;
		if (bModelChange)
		{
			m_vAttack = *pTarget->GetEffectBoneTranslation(EFFECTBONE_SPINE1);  //diob=몸통 //diob=참수일때 들어오더라...
			if (m_CharaterID != targetID)
				m_Rotate = CGame_Character::CalcRotateYaw(m_vAttack, m_vPosi);
			ModelPosition();
		}
	}
#endif

	if (gubun < 3 && m_pMacroSkill->m_byMotion[gubun])
	{
		if (bModelChange)
		{
			if (m_bSkillNo == 0 )
				m_bSkillNo = bySkill;
			ModelChange(GO_SKILL, m_pMacroSkill->m_byMotion[gubun]); //, true);		
		}
	}
	
	if (pTarget)
	{
		if (gubun == 0) // 시전 준비
		{
			const skillEffect_t *se;
			if (se = FindSkillEffect(m_metamoLevel > 0 ? 255 : m_JobNo, 0, m_pMacroSkill->m_nSkillAction))
			{
				m_pPrevEffect = g_effectEntityManager.CreateEffect((effectType_t)se->effect, m_CharaterID, m_AttackID, m_bAttackSuccess, 0.f, false);
			}
		
			// TODO: 아래코드는 이전 이펙트들 교체하면 삭제할것
			if (m_pMacroSkill->m_szEffectName[0].length())
			{
				D3DXMATRIX *pMatOrigin = GetEffectBoneMatrix(EFFECTBONE_EFFECT);
				if (abs(XSystem::m_nFrameNumber - m_nFrameNumber) <= 1)
				{
					m_pPreSkill = pG_EffectGroup.AddTarget(m_pMacroSkill->m_szEffectName[0].c_str(), m_CharaterID, pMatOrigin, 1, pMatOrigin);
					if (m_PlaySound)
						m_PlaySound->Destroy();
					m_PlaySound = XSoundSystem::PlaySound(m_pMacroSkill->m_szSound[0].c_str(), m_vPosi, FALSE);
				}
			}
			else if (m_pMacroSkill->m_szEffectName[2].length())
			{
				if (abs(XSystem::m_nFrameNumber - pTarget->m_nFrameNumber) <= 1)
					pG_EffectGroup.AddTarget( m_pMacroSkill->m_szEffectName[2].c_str(), targetID, 0, 1);
			}
		}
		else if (gubun == 2) // 광역 스킬의 부분 발동
		{	
			// 환격술은 스킬이 발동되기전에 서버에서 추가대상 리스트가 먼저 다 날라온다
			if (m_JobNo == PC_MAGE && m_pMacroSkill->m_nSkillAction == 41)
			{
				if (m_numSubTargets < sizeof(m_subTargets) / sizeof(m_subTargets[0]))
					m_subTargets[m_numSubTargets++] = m_AttackID;
			}
			else
			{
				const skillEffect_t *se;
				se = FindSkillEffect(m_metamoLevel > 0 ? 255 : m_JobNo, 1, m_pMacroSkill->m_nSkillAction);
				if (se)
				{
					// 광역 스킬의 부분 발동 이펙트
					g_effectEntityManager.CreateEffect((effectType_t)se->effect2, m_CharaterID, m_AttackID, m_bAttackSuccess);
				}
			}
		}
		else if (gubun == 1) // 일반 발동
		{
			if (m_pPrevEffect)
			{
				// 시전 이펙트 제거
				g_effectEntityManager.DeleteEffect(m_pPrevEffect);
				m_pPrevEffect = NULL;
			}

			// 신비한 화살은 따로 처리
			if (m_JobNo == PC_ARCHER && m_pMacroSkill->m_nSkillAction == 21)
			{
				g_effectEntityManager.CreateEffect(ET_MYSTIC_ARROW, m_CharaterID, m_AttackID, m_bAttackSuccess, 0.0f);
				g_effectEntityManager.CreateEffect(ET_MYSTIC_ARROW, m_CharaterID, m_AttackID, m_bAttackSuccess, 0.333333f);
				g_effectEntityManager.CreateEffect(ET_MYSTIC_ARROW, m_CharaterID, m_AttackID, m_bAttackSuccess, 0.666666f);
			}
			else
			{
				const skillEffect_t *se;
				se = FindSkillEffect(m_metamoLevel > 0 ? 255 : m_JobNo, 1, m_pMacroSkill->m_nSkillAction);
				if (se)
				{
					// 스킬 발동 이펙트
					g_effectEntityManager.CreateEffect((effectType_t)se->effect, m_CharaterID, m_AttackID, m_bAttackSuccess);

					// 환격술은 타겟에서 다른타겟으로 퍼진다
					if (m_JobNo == PC_MAGE && m_pMacroSkill->m_nSkillAction == 41)
					{
						for (int i=0; i < m_numSubTargets; i++)
							if (m_AttackID != m_subTargets[i])
								g_effectEntityManager.CreateEffect((effectType_t)se->effect2, m_AttackID, m_subTargets[i], m_bAttackSuccess);
						m_numSubTargets = 0;
					}
					else
					{
						// 추가대상 발동 이펙트
						for (int i=0; i < m_numSubTargets; i++)
							g_effectEntityManager.CreateEffect((effectType_t)se->effect2, m_CharaterID, m_subTargets[i], m_bAttackSuccess);
					}
				}
			}			
		}			

		if (wCurHP_ADD)
		{
			g_effectEntityManager.CreateEffect(ET_PALSY_DAMAGE, m_CharaterID, m_AttackID, m_bAttackSuccess);			
		}
	}

#ifdef _DEBUG
	if (Game_DebugAttack == _DEBUG_ATTACK_ && pTarget)
	{
		if (this == CGame_Character::m_Master)
		{
			TRACE( "ModelSkill, Target=%d, time(%8.3f)\n", m_AttackID, g_fCurrentTime);
			if ((gubun == 1 || gubun == 2) && bySkill > 1 && pTarget->m_byKind == CK_MONSTER && pTarget->m_iDie )
				CGame_Character::Debug_Item(pTarget);
		}
		else if (this->m_byKind == CK_PLAYER && this != CGame_Character::m_Master
			&& pTarget->m_byKind == CK_MONSTER && pTarget->m_CharaterID == CGame_Character::m_Master->m_AttackID )
		{
			CGame_Character::m_bAttackAuto = false;
			CGame_Character::m_Master->m_AttackID = 0;
			CGame_Character::Send_Move(-2);
		}
	}
#endif // _DEBUG
}




int CGameUser::ActionType(int nAcNo, BYTE byRest)
{
	switch (nAcNo)
	{
		case AT_COMMON:
			return 0;
		case AT_GENERAL:
			return 6;
		case AT_DIE:
			return 2;
		case AT_ATTACK:
			return 8;
		case AT_DEFENSE:
			return 3;
		case AT_SKILL:
			return 7;
		case AT_DAMAGE:
			return 4;
		case AT_BEHEADED:
			return 2;
	}

	ASSERT(0);
	return nAcNo;
}

#endif

#ifndef _SOCKET_TEST
void CGameUser::ModelAttack(D3DXVECTOR3 & vPick)
{
	m_Rotate = CGame_Character::CalcRotateYaw(vPick, m_vPosi);
	m_vAttack = vPick;
	m_bAttackSuccess = 1;
	ModelPosition();
	ModelChange(GO_ATTACK, 1);
}
#endif

void CGameUser::OnAnimationComplete()
{
	m_fMotionNo = -1;
	m_iTraceCount=0;

//	TRACE("OnAnimationCompelete %d\n", m_ActionNo);

	m_bShieldRender = true;
	if (m_vpAnim[0]->m_iAniLoopNo > 0)
	{
		//m_dwTime += pAnim->m_iAniLoopNo;
		if (m_ActionNo == 2 )
			m_iDie = 8;
		PlayAniRepeat();
	}
	else if (m_ActionNo <= 1 )
		PlayAniRepeat();
	else
	{		
		ModelChange(0, 1, 1);
	}
}

//////////////////////////////////////////////////////////////////////////
// sea 20051031 캐릭터 애니메이션 추가 서버에서 보내주는 것을 받아서 애니메이션 실행 
void CGameUser::CharacterAnimation( int mAcNo, int mAcSubNo)
{
	ModelChange(mAcNo, mAcSubNo);
}
// 기본(0) 이동(1) 죽기(2) 회피(3) 데미지(4) 휴식(5) 생활(6) 기술(7) 공격(8) 애니메이션[동작] (10)

void CGameUser::ModelChange(int mAcNo, int mAcSubNo, BYTE byType)
{	
	ClearEffectParticles();

	if (mAcNo < 0)
		return;	

	if (CGame_Character::m_Master == this && byType == 1)
	{
		if (mAcNo == 0 && m_ActionNo == GO_SKILL)
		{
			if (CGame_Character::m_Master->m_bSkillAttackSuccess == 1)
			{
				CGame_Character::Send_ComboSkill();		
			}
			else
			{
				CGame_Character::m_Master->m_bSkillAttackSuccess = 1;
				CGame_Character::Reset_ComboSkill();
//				KGameSys::AddInfoMessage( KMsg::Get( 480), KGameSys::TEXTCOLOR_BLUE);
			}
		}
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

	if (m_iDie && mAcNo != 2)
	{
#ifdef _DEBUG
		TRACE( "*Error User ModelChange UID=%d, Die(%d), %d->%d, time(%8.3f)\n", m_CharaterID, mAcNo, m_ActionNo, mAcNo, g_fCurrentTime );
#endif
		return;
	}

	if (mAcNo == 2)
	{
		//CGame_Item::AddItem(255, 0, m_vPosi);
		m_iDie = 4;
		m_nCurHP = 0;
		m_bRun = 0; // CGame_Character::Send_Rest();
		if (this == CGame_Character::m_Master )
			KGameSys::ClearHP();
	}

	if (m_ModeNo == 0 )
	{
		if (mAcNo < 2 )
			mAcSubNo = 2;
	}
	
	if (mAcNo == GO_ATTACK )
	{
#ifdef _SOCKET_TEST
		mAcSubNo = GetRandAttack();		
#endif
		m_bAttack = true;
	}
	else
	{
		m_bAttack = false;
	}

	if (mAcNo != GO_SKILL )
		m_bSkillNo = 0;

	if (mAcNo == GO_ATTACK ) // || mAcNo == GO_SKILL)
	{
		if (GameObject::m_pEffectMotionBlur ) //  && m_SpeciesNo<2
		{
			if (mAcNo == GO_ATTACK )
				m_iTraceNo = 0;
			else if (mAcNo == GO_SKILL )
				m_iTraceNo = 1;
		}
		m_bDirection[m_pKMacroBone->bone[EFFECTBONE_HEAD]] = 1;
		m_bDirection[m_pKMacroBone->bone[EFFECTBONE_SPINE1]] = 1; //diob=몸통
	}
	else if (m_iTraceNo > -1 )
		m_iTraceNo = -1;

#ifdef _DEBUG
	if (CGame_Character::m_Master == this )
	{
		//TRACE( "Character ModelChange [%d, %d]->[%d, %d], time(%8.3f)\n", m_ActionNo, m_AcSubNo, mAcNo, mAcSubNo, g_fCurrentTime );
	}
#endif

	if (m_ActionNo == mAcNo && m_AcSubNo == mAcSubNo )
	{
		if (mAcNo == 5 );
		else if (mAcNo > 1 )
			PlayAnimation(0, 0);
		//else
		//	PlayAniRepeat();
		//ModelPosition();
		return;
	}

	MoveEnd();
	
	// 걷기행동, 무기종류, 상체

	if (m_nAnim)
	{
		ASSERT(m_nAnim == 1);
		FreeAnim(0);
	}
	m_fMotionNo = -1;
	m_iTraceCount=0;

	m_bShieldRender = true;

	char szTempName[MAX_PATH];

	if (m_metamoType != METAMO_ORIGIN)
	{
//		if (mAcNo == 8)
//			mAcSubNo = RANDOM_INT(1, 3);
		if (m_metamoLevel < 3)
			wsprintf(szTempName, "%sTGB%02d_%d_%02d", g_userMotionDir, m_metamoType, mAcNo, mAcSubNo);
		else 
			wsprintf(szTempName, "%sTGD%02d_%d_%02d", g_userMotionDir, m_metamoType, mAcNo, mAcSubNo);
	}
	else
	{
//		if (!strncmp( &GameObject::m_GO_sJob[m_JobNo], "W", 1)) // 무사		
		if (m_byWeaponType == 0 || (mAcNo == 0 && mAcSubNo == 2) || (mAcNo == 1 && mAcSubNo == 2) || (mAcNo == 10 ))	// 무사의 경우 B를 찾게 된다. 그래서 
			wsprintf(szTempName, "%sT%c_%d_A_%02d", g_userMotionDir, GameObject::m_GO_sJob[m_JobNo], mAcNo, mAcSubNo);
		else
			wsprintf(szTempName, "%sT%c_%d_B_%02d", g_userMotionDir, GameObject::m_GO_sJob[m_JobNo], mAcNo, mAcSubNo);
	}
	Load(szTempName);

	// 임시
	if (m_nAnim == 0 && mAcSubNo != 1)
	{
#ifdef _DEBUG
		char szMsg[128];
		wsprintf(szMsg, "\nError Not Found User ModelChange -> %s\n", szTempName);
		TRACE( szMsg );
#endif
		if (m_metamoType != METAMO_ORIGIN)
		{
			if (m_metamoLevel < 3)
				wsprintf(szTempName, "%sTGB%02d_%d_%02d", g_userMotionDir, m_metamoType, 0, 1);
			else
				wsprintf(szTempName, "%sTGD%02d_%d_%02d", g_userMotionDir, m_metamoType, 0, 1);
		}
		else
		{
			wsprintf(szTempName, "%sT%c_%d_A_%02d", g_userMotionDir, GameObject::m_GO_sJob[m_JobNo], 0, 1);
		}
		Load(szTempName);
	}

	ASSERT(m_nAnim == 1);
	if (m_nAnim == 0)
	{
		return;
	}

#ifdef _SOCKET_TEST
	if (m_ActionNo == 5 && m_bRest && mAcNo != m_ActionNo )
	{
		if (CGame_Character::m_Master == this)
			CGame_Character::Send_Rest();
	}
#endif		

	if (m_ActionNo < 0 )
		PlayAniRepeat();	
	else if (mAcNo == 5 && (mAcSubNo == 1 || mAcSubNo == 3) && m_ActionNo == 5 && (m_AcSubNo == 1 || m_AcSubNo == 3))
		PlayAnimationEx(0, 1000, 300);		
	else if (mAcNo == m_ActionNo)
		PlayAnimation(0, 0);
	else if (mAcNo == GO_ATTACK )	
		PlayAnimation(0, 0);		
	else if (mAcNo == 0 && (m_ActionNo == 1 || m_ActionNo == GO_ATTACK || m_ActionNo == GO_SKILL || m_ActionNo == GO_ANIMATION) )		// 애니메이션에서 제자리 서기로 바꾸기 추가 
		PlayAnimation(0, 300);			// 동작을 자연스럽게 원위치로 돌리기 위해 Blend 값을 300을 준다. 
	else if (mAcNo == 5 && mAcSubNo == 2)
		PlayAnimation(0, 100);	
	else
		PlayAnimation(0, 0);

	m_effectBoneMatrixUpdated = false;
	
	m_ActionNo = mAcNo;
	m_AcSubNo = mAcSubNo;

	ModelPosition();
}

// 충돌체크
void CGameUser::GetPositionY()
{
	m_vPosi.y = XEngine::GetFloor(m_vPosi.x, m_vPosi.z);
}

//------------------------------------------------------------------------------------------------

typedef struct weaponPrtInfo_s {
	char			kind;
	int				index[2];
	const char *	particle;
} weaponPrtInfo_t;

// NOTE: 이진검색이므로 반드시 순서 지킬것!!
static const weaponPrtInfo_t g_weaponParticleTable[] = {
	{ 'S', 4, 1, "jufoot_sword_particle0" }, 
};

static const char *FindWeaponParticle(int kind, int index0, int index1)
{
	const weaponPrtInfo_t *wpi;
	int key, findkey;
	int count;
	int start, end, mid;

	findkey = (kind << 16) + (index0 << 8) + index1;
	count = sizeof(g_weaponParticleTable) / sizeof(g_weaponParticleTable[0]);
	start = 0;
	end = count - 1;

	while (start <= end)
	{
		mid = (start + end) >> 1;

		wpi = &g_weaponParticleTable[mid];
		key = (wpi->kind << 16) + (wpi->index[0] << 8) + (wpi->index[1]);
		if (findkey == key)
		{
			return wpi->particle;
		}

		if (findkey > key)
			start = mid + 1;
		else
			end = mid - 1;
	}

	return NULL;
}

//------------------------------------------------------------------------------------------------

void CGameUser::SetWeapon()
{
	int weaponBone = 0;
	int shieldBone = 0;
	//ProcessTransform();

	if (m_pKMacroBone)
	{
		weaponBone = m_pKMacroBone->part[0];
		shieldBone = m_pKMacroBone->part[1];
	}
	else
	{
		weaponBone = 0;
		shieldBone = 0;		
	}

	m_ModelWeapon.m_matrix = CModel::s_vMatrix[weaponBone];

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13

	const char *weaponPrtName;
	char szWeaponName[MAX_PATH]={0, };

	if( m_nMagicStone > 0 )			// 조합 시스템의 속성의 돌을 발랐을 경우
	{
		if( m_hWeaponParticle == -1 )		// 이펙트가 아직 안붙었을경우
		{
			if( KSetting::op.m_nEffect != 2)			// 이펙트 옵션 "하"가 아닐때
			{
				sprintf(szWeaponName, "e%c_%04d", tolower(GameObject::m_GO_sJob[this->m_JobNo]), m_nMagicStone);
				weaponPrtName =  szWeaponName;
				if( weaponPrtName)			// 이펙트 이름을 찾으면 
				{
					m_ModelWeapon.m_matrix = CModel::s_vMatrix[weaponBone];
					memset( vResultVec3, 0, sizeof vResultVec3 );

					if( m_ModelWeapon.m_vpMesh )
					{

						// 메쉬 수 많큼 for 문을 돌면서 메쉬의 이름이 "effect" 인지 찾는다.
						for( int nMeshSize = 0; nMeshSize < m_ModelWeapon.m_nMesh; nMeshSize++ )
						{
							if( !m_ModelWeapon.m_vpMesh[ nMeshSize ]->m_szName )
							{
								continue;
							}

							if( strncmp( m_ModelWeapon.m_vpMesh[ nMeshSize ]->m_szName, "effect", 6 ) != 0  )
							{
								continue;
							}	

							void* pBuffer;

							if( FAILED( m_ModelWeapon.m_vpMesh[ nMeshSize ]->m_pVertexBuffer->Lock(
								0,
								sizeof(GB_VERTEX_RIGID) * m_ModelWeapon.m_vpMesh[ nMeshSize ]->m_nVertex,
								&pBuffer, 0 ) ) )
							{
								return;
							}

							GB_VERTEX_RIGID* pV = (GB_VERTEX_RIGID*)pBuffer;


							vResultVec3[ nEffectCount ].x = pV->v.x;
							vResultVec3[ nEffectCount ].y = pV->v.y;
							vResultVec3[ nEffectCount ].z = pV->v.z;

							m_ModelWeapon.m_vpMesh[ nMeshSize ]->m_pVertexBuffer->Unlock();

							nEffectCount++;			// effect_00, effect_01 같이 여러개 늘어날때 위치의 이펙트별 저장 
						}
					}

					m_hWeaponParticle = g_particleEntityManager.AddParticle(weaponPrtName, 
						*(D3DXVECTOR3 *)&m_ModelWeapon.m_matrix._43, m_ModelWeapon.m_matrix, false);			// 파티클 붙이기 
				}
			}
			else
			{
				DeleteWeaponEffect();
			}
		}
		else		// 이미 이펙트가 붙었을 경우 
		{
			if(  KSetting::op.m_nEffect == 2)
			{
				DeleteWeaponEffect();
			}
			else
			{
				if( m_nMagicStone == 2 || m_nMagicStone == 128 || m_nMagicStone == 256 ||
					m_nMagicStone == 512 ||m_nMagicStone == 1024|| 
					m_nMagicStone == 12 || m_nMagicStone == 138 || m_nMagicStone == 266 ||
					m_nMagicStone == 522 ||m_nMagicStone == 1034)			// 무조건 손에서 나오는 이펙트 
				{
					if( m_nMagicStone == 2 || m_nMagicStone == 256 || m_nMagicStone == 512||
						m_nMagicStone == 12 || m_nMagicStone == 266 || m_nMagicStone == 522 )
					{
						D3DXMATRIX matTempUp;
						D3DXVECTOR3 vTempUp = *(D3DXVECTOR3 *)&m_ModelWeapon.m_matrix._41;

						D3DXMatrixTranslation( &matTempUp, vTempUp.x, vTempUp.y, vTempUp.z );
						g_particleEntityManager.MoveParticle(m_hWeaponParticle, *(D3DXVECTOR3 *)&m_ModelWeapon.m_matrix._41, matTempUp);	
					}
					else
					{
						g_particleEntityManager.MoveParticle(m_hWeaponParticle, *(D3DXVECTOR3 *)&m_ModelWeapon.m_matrix._41, m_ModelWeapon.m_matrix);	
					}
				}
				else
				{
					if( KMainCharInfo::m_byJob != 0)
					{
						D3DXVECTOR3 vTemp = D3DXVECTOR3( vResultVec3[0].x, vResultVec3[0].y, vResultVec3[0].z );

						// 월드 메트릭스를 곱해서 최종적으로 이펙트가 설치 될 월드 위치를 찾는다
						D3DXVec3TransformCoord(
							&vTemp,
							&vTemp,
							&m_ModelWeapon.m_matrix );
						g_particleEntityManager.MoveParticle( m_hWeaponParticle, *(D3DXVECTOR3 *)&vTemp, m_ModelWeapon.m_matrix );
					}
					else
					{
						g_particleEntityManager.MoveParticle(m_hWeaponParticle, *(D3DXVECTOR3 *)&m_ModelWeapon.m_matrix._41, m_ModelWeapon.m_matrix);	
					}	
				}
			}
		}
	}
	else
	{		
		DeleteWeaponEffect();

	}
#endif

	if (m_ShieldNo[0] > 0 && shieldBone)
	{
		m_ModelShield.m_matrix = CModel::s_vMatrix[shieldBone];
	}	

	if (m_FlagNo[0] > 0)
	{
		D3DXMATRIX matscale, mat;
		D3DXMatrixScaling(&matscale, 0.8f, 0.8f, 0.8f);
		mat = m_matrix;
		mat._41 = 0.f;
		mat._42 = 0.f;
		mat._43 = 0.f;
		D3DXMatrixMultiply(&m_ModelFlag.m_matrix, &mat, &matscale);
		*(D3DXVECTOR3 *)&m_ModelFlag.m_matrix._41 = *(D3DXVECTOR3 *)&CModel::s_vMatrix[m_pKMacroBone->bone[EFFECTBONE_SPINE1]]._41;

		if (m_flagMarkIndex > 0)
		{
			m_ModelFlag.ProcessTransform();
			m_flagOrigin = *(D3DXVECTOR3 *)&m_ModelFlag.s_vMatrix[2]._41;

			if (m_hFlagParticle == -1)
			{
				char name[256];
				wsprintf(name, "stick%02d", m_FlagNo[1]);
				m_hFlagParticle = g_particleEntityManager.AddParticle(name, m_flagOrigin, false);
			}

			g_particleEntityManager.MoveParticle(m_hFlagParticle, m_flagOrigin);
		}
	}
	else 
	{
		if (m_hFlagParticle != -1)
		{
			g_particleEntityManager.RemoveParticle(m_hFlagParticle, true);
			m_hFlagParticle = -1;
		}
	}
}

static float	pet_maxDistance = 200.0f;
static float	pet_moveDistance = 4.0f;
static int		pet_moveTimer = 500;
static int		pet_rotTimer = 1000;

static float RadianNormalize2Pi(float radian)
{
	while (radian > D3DX_PI * 2)
		radian -= D3DX_PI * 2;
	while (radian < -D3DX_PI * 2)
		radian += D3DX_PI * 2;
	return radian;
}

static float RadianNormalizePi(float radian)
{
	radian = RadianNormalize2Pi(radian);
	if (radian > D3DX_PI)
		radian -= D3DX_PI * 2;
	else if (radian < -D3DX_PI)
		radian += D3DX_PI * 2;
	return radian;
}

void CGameUser::FrameMove(DWORD dwTime)
{
	CGameTarget::FrameMove(dwTime);

	if (m_FlagNo[0] > 0)
		m_ModelFlag.FrameMove(dwTime);

	if (m_petModel)
	{		
		D3DXVECTOR3 targetPos;		

		targetPos = m_vPosi;
		targetPos.x += 2 * sinf(m_Rotate);
		targetPos.z += 2 * cosf(m_Rotate);

		D3DXVECTOR3 d = targetPos - m_petPos;
		if (D3DXVec3Length(&d) > pet_maxDistance)
			m_petPos = targetPos;

		D3DXVECTOR3 vlen = m_vPosi - m_petPos;
		float flen = D3DXVec3Length(&vlen);
		D3DXVec3Normalize(&vlen, &vlen);
		if (flen >= pet_moveDistance)
		{
			if (m_MoveGubun == 0 || flen < 25.0f)
			{
				vlen *= ((flen*flen)*0.002f);			
				m_petPos += vlen;
			}
			else if (m_MoveGubun == 1 && flen >= 25.0f)
			{			
				vlen *= 25.0f;
				m_petPos = m_vPosi;
				m_petPos -= vlen;
			}
		}
/*
		if (D3DXVec3Length(&d) > pet_moveDistance && m_petMoveTime >= pet_moveTimer)
		{
			m_pet_a = (m_petPos + targetPos);
			m_pet_b = (m_petPos - targetPos);

			m_petMoveTime = 0;
		}

		if (m_petMoveTime < pet_moveTimer)
		{
			m_petPos = (m_pet_a + m_pet_b * cosf((float)m_petMoveTime * D3DX_PI / pet_moveTimer)) * 0.5f;			
			m_petMoveTime += dwTime;			
		}
*/
		if (fabs(m_Rotate - m_oldRotate) > 0.01f)
		{
			float newRot = RadianNormalizePi(m_Rotate);
			float curRot = RadianNormalizePi(m_petYaw);

			m_pet_d1 = (curRot + newRot);
			m_pet_d2 = (curRot - newRot);
			m_petYawTime = 0;

			m_oldRotate = m_Rotate;
		}

		if (m_petYawTime < pet_rotTimer)
		{
			m_petYaw = (m_pet_d1 + m_pet_d2 * cosf((float)m_petYawTime * D3DX_PI / pet_rotTimer)) * 0.5f;
			m_petYawTime += dwTime;
		}

		D3DXMATRIX rot, scale;
		D3DXMatrixRotationYawPitchRoll(&rot, m_petYaw, 0, 0);
		
		m_petModel->m_matrix = rot;
		D3DXMatrixScaling(&scale, 1.2f, 1.2f, 1.2f);
		m_petModel->m_matrix *= scale;
		*(D3DXVECTOR3 *)&m_petModel->m_matrix._41 = m_petPos + D3DXVECTOR3(0, 20, 0);
		m_petModel->FrameMove(dwTime);

		g_particleEntityManager.MoveParticle(m_petParticle, m_petPos + D3DXVECTOR3(0, 20, 0));
	}
}

void	CGameUser::RenderFlag(int flag)
{
	if (!CGame_Character::Chk_RenderFlag( this))
		return;

	m_nRenderNumber = XSystem::m_nRenderNumber;
	ASSERT(IsValidNode());

	if (m_n64MState & CMS_HIDE)
	{

	}

	m_bRender=false;

	if (flag > 0)
	{
		flag = XSystem::IsBoxIn(m_vCenter, m_vEdge, m_matrix, flag);
		if (flag < 0 && CGame_Character::m_Master != this )
		{
			return;
		}
	}

	if (XEngine::m_nAction & XEngine::RENDER_WATER) 
	{
		return;
	}

	//m_nFrameNumber = XSystem::m_nFrameNumber;
	if (m_dwFlags & F_BLEND_OPACITY) {
		XSortTransparent::Insert(this);
	}
	else	
		XSortCharacter::Insert(this);	
}

void	CGameUser::Render() //diob= 그리기: 루프 돈다.
{
//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
	if (m_n64MState & CMS_HIDE_CANNON)  // 대포 상테인 캐릭터는 모두 그리지 않는다
	{
		m_bRender = true;
		return;
	}
//#endif

	if (m_n64MState & CMS_HIDE)
	{
		if (CGame_Character::m_Master != this)
		{
			m_bRender = true;
			return;
		}
		
		m_fBlendOpacity = 0.333f;
		m_dwFlags |= F_BLEND_OPACITY;
	}
	else
	{
		if (!m_blendInTimer && !m_blendOutTimer)
		{
			m_fBlendOpacity = 1.0f;
			m_dwFlags &= ~F_BLEND_OPACITY;
		}
	}
	
	if (KCommand::m_bHideMe)
		if (CGame_Character::m_Master && m_CharaterID == CGame_Character::m_Master->m_CharaterID)
			return;

	m_bRender=true;
	CGameTarget::Render();	

	// 신수 변신후 무기방패 렌더링 안함
	if (m_metamoLevel == 0 && m_ActionNo != 10)
	{
		XSystem::m_dwFlags |= XSystem::USE_PARENT_LIGHT;
		SetWeapon();

		if (m_WeaponNo[0] > 0)
		{
			m_ModelWeapon.m_fBlendOpacity = m_fBlendOpacity;
			m_ModelWeapon.m_dwFlags &= ~F_BLEND_OPACITY;
			m_ModelWeapon.m_dwFlags |= (m_dwFlags & F_BLEND_OPACITY);

			D3DXMatrixMultiplyTranspose(&m_matWorld_Weapon_Current, &m_ModelWeapon.m_matrix, &XSystem::m_mView);

			if (m_fMotionNo > 0 && m_iTraceNo > -1)
			{
				m_ModelWeapon.Render();
				for (int i = 0; i < m_ModelWeapon.m_nMesh; i++)
				{
					CMesh * pMesh = m_ModelWeapon.m_vpMesh[i];
	/*
					D3DXVECTOR3  vTemp;
					if (m_iTraceCount )
					{
						D3DXMATRIXA16	matWeapon = m_ModelWeapon.m_matrix;
						CMaterialData	oldMatData = *pMesh->m_pMatData;
						pMesh->m_pMatData->m_mapoption |= MATERIAL_MAP_OPACITY;
						pMesh->m_pMatData->m_specular |= 0xff;
						pMesh->m_pMatData->m_mapoption |= ~MATERIAL_MAP_ALPHA_RGB;
						pMesh->m_pMatData->m_mapoption &= ~MATERIAL_SPECULAR;

						for ( int iNo = 0; iNo<m_iTraceCount; iNo++ )
						{
							//m_ModelWeapon.m_matrix = m_matWorld_Trace[iNo];
							XSystem::m_pDevice->SetTransform(D3DTS_WORLD,  &m_matWorld_Trace[iNo]);
							pMesh->m_pMatData->m_opacity = 0.6f - (iNo*0.05f);
							pMesh->RenderStatic();
						}
						*pMesh->m_pMatData = oldMatData;

						//vTemp = D3DXVECTOR3(&m_matWorld_Trace[0]._41) - D3DXVECTOR3(&matWeapon._41);
						//if (D3DXVec3Length(&vTemp) > 2 )
						{
							for ( int iNo = 0; iNo < m_iTraceCount && iNo < 4; iNo++ )
							{
								m_matWorld_Trace[iNo+1] = m_matWorld_Trace[iNo];
							}
							m_matWorld_Trace[0] = matWeapon;
							m_iTraceCount=iNo+1;
						}
					}
					else
					{
						m_matWorld_Trace[0] = m_ModelWeapon.m_matrix;
						m_iTraceCount++;
					}*/
					
					if (GameObject::m_pTraceTexture[m_iTraceNo] )
					{
						XSystem::m_pDevice->SetVertexShaderConstantF( 0, (float*)&m_matWorld_Weapon_Prev,    4 );
						XSystem::m_pDevice->SetVertexShaderConstantF( 4, (float*)&m_matWorld_Weapon_Current, 4 );
						XSystem::m_pDevice->SetVertexShaderConstantF( 8, (float*)XSystem::m_mProjTrans, 4 );
						D3DXVECTOR4 vecMisc;

						if (m_SpeciesNo==0)
							vecMisc = D3DXVECTOR4(m_fMotionNo, 0.0f, 1.0f, 0.0f );
						else
							vecMisc = D3DXVECTOR4(m_fMotionNo, 0.0f, 1.0f, 5.0f );

						XSystem::m_pDevice->SetVertexShaderConstantF( 12, (float*)&vecMisc, 1 );

						UINT numPasses;
						UINT iPass;
						XSystem::m_pDevice->SetFVF( D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1);
						GameObject::m_pEffectMotionBlur->Begin( &numPasses, 0 );
						if (pMesh->m_dwFlags & CMesh::F_SOFTWARE)
							XSystem::m_pDevice->SetSoftwareVertexProcessing(TRUE);
						XSystem::m_pDevice->SetIndices(pMesh->m_pIndexBuffer);
						XSystem::m_pDevice->SetStreamSource(0, pMesh->m_pVertexBuffer, 0, sizeof(GB_VERTEX_RIGID));
						//XSystem::m_pDevice->SetTexture(0, pMesh->m_pTexture->m_pTexture);
						XSystem::m_pDevice->SetTexture(0, NULL);// GameObject::m_pTraceTexture[m_iTraceNo]->m_pTexture);
						for( iPass = 0; iPass < numPasses; iPass ++ )
						{
#if (D3D_SDK_VERSION > 31) // 9.0c
							GameObject::m_pEffectMotionBlur->BeginPass( iPass );				
#else
							GameObject::m_pEffectMotionBlur->Pass( iPass );
#endif
							//m_ModelWeapon.DrawPrimitiveOnly();
							XSystem::m_pDevice->DrawIndexedPrimitive(pMesh->m_nFaceType, 0, 0, pMesh->m_nVertex, 0, pMesh->m_nFace);

#if (D3D_SDK_VERSION > 31)
							GameObject::m_pEffectMotionBlur->EndPass();
#endif
						}
						if (pMesh->m_dwFlags & CMesh::F_SOFTWARE)
							XSystem::m_pDevice->SetSoftwareVertexProcessing(FALSE);
						GameObject::m_pEffectMotionBlur->End();
					}
				}
			}
			else
			{
				m_ModelWeapon.Render();
				m_iTraceCount=0;
			}

			m_matWorld_Weapon_Prev = m_matWorld_Weapon_Current;
		}

		if (m_ShieldNo[0] > 0)
		{
			if (m_SpeciesNo==0 )
				m_ModelShield.Render();
			else if (m_SpeciesNo==2 && m_ModeNo == 1 && m_bShieldRender )
				m_ModelShield.Render();
		}

		if (m_FlagNo[0] > 0)
		{		
			m_ModelFlag.SetSkin(0, m_flagInnerColor, m_pFlagMarkTexture);
			m_ModelFlag.SetSkin(1, m_flagOuterColor, NULL);
			m_ModelFlag.Render();
		}
	}

	if (m_petModel)
	{
		//m_petModel->ProcessTransform();
		m_petModel->Render();
	}

	XSystem::m_dwFlags &= ~XSystem::USE_PARENT_LIGHT;
}

void	CGameUser::RenderFlagShadow(int flag)
{
	if (m_nFrameNumber != XSystem::m_nFrameNumber)
		return;

//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
	if (m_n64MState & CMS_HIDE || m_n64MState & CMS_HIDE_CANNON || m_fBlendOpacity == 0.f)
		return;
//#else
//	if (m_n64MState & CMS_HIDE || m_fBlendOpacity == 0.f)
//		return;
//#endif
	
	if (KCommand::m_bHideMe)
		if (CGame_Character::m_Master && m_CharaterID == CGame_Character::m_Master->m_CharaterID)
			return;	

	if (flag > 0) {
		flag = XSystem::IsBoxInShadow(m_vCenter, m_vEdge, m_matrix, flag);
		if (flag < 0)
			return;
	}

	if (CGame_Character::m_Master && m_CharaterID != CGame_Character::m_Master->m_CharaterID && KSetting::op.m_nShadow != 0)
	{
		// 자기외에 다른사람은 간단한 그림자 그리기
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

	XSystem::DrawShadow(this);
}

void	CGameUser::RenderShadow()
{
	if (KSetting::op.m_nShadow != 0)
	{
		// 자기외에 다른사람은 그림자맵 생성안함
		if (CGame_Character::m_Master && m_CharaterID != CGame_Character::m_Master->m_CharaterID)
			return;
	}

	CModel::RenderShadow();
	
	if (m_ActionNo != 10)
	{		
		SetWeapon();
		if (m_WeaponNo[0] > 0 )
			m_ModelWeapon.RenderShadow();
		if (m_ShieldNo[0] > 0)
		{
			if (m_SpeciesNo==0 )
				m_ModelShield.RenderShadow();
			else if (m_ModeNo == 1 && m_SpeciesNo==2 )
				m_ModelShield.RenderShadow();
		}
		if (m_FlagNo[0] > 0)
			m_ModelFlag.RenderShadow();
	}
}

void CGameUser::ProcessDirection(BYTE iDataNo)
{
	// 일단 꽁수로..
	if (m_metamoType != METAMO_ORIGIN && m_ActionNo == GO_ATTACK)
		return;

	CGameTarget::ProcessDirection(iDataNo);
}

void CGameUser::WearItem( WORD wItemIndex)
{
	KMacro::CItem* pItem= KMacro::FindItem( wItemIndex);

	if (pItem) {
		pItem->WearItem( this);
	}
}

void CGameUser::Chk_MState( __int64 n64MState)
{
	if (!(m_n64MState & CMS_HASTE) && (n64MState & CMS_HASTE))
		SetotherEffect( CMS_HASTE, m_CharaterID);

	if (!(m_n64MState & CMS_STUN) && (n64MState & CMS_STUN))
	{
		TRACE( "Chk_MState 기절씁니다");
		TRACE( "User : %s, %x \n", CGame_Character::m_Master->m_pCharaterName, n64MState);
		CGame_Character::m_bAttackAuto = false;
		ModelChange( 0);
	}

	if (!(m_n64MState & CMS_SLEEP) && (n64MState & CMS_SLEEP))
		ModelChange( 0);

	if ((!(m_n64MState & CMS_HP) && (n64MState & CMS_HP)) || (!(m_n64MState & CMS_MP) && (n64MState & CMS_MP)))
		ModelChange( 5, 3);

	if (((m_n64MState & CMS_HP) && !(n64MState & CMS_HP)) || ((m_n64MState & CMS_MP) && !(n64MState & CMS_MP)))
		if (m_ActionNo == 5 && m_AcSubNo == 3)
			ModelChange( 5, 1);
}

void CGameUser::AttachPet(int kind)
{
	m_petModel = new CModel;
	m_petKind = kind;

	m_petModel->Load(va("Data\\Npc\\Motion\\T%03d_Bone", 914+kind));
	m_petModel->Load(va("Data\\Npc\\Motion\\T%03d_0_A_01", 914+kind));
	m_petModel->Load(va("Data\\Npc\\Motion\\T%03d_1_A_01", 914+kind));
	m_petModel->Load(va("Data\\Npc\\Clothes\\N%03d_B1", 21+kind));
	m_petModel->PlayAnimation(1);
	
	m_petYaw = 0.0f;
	m_petPos = *(D3DXVECTOR3 *)&m_matrix._41;

	m_petPos.x += 2 * sinf(m_Rotate);
	m_petPos.z += 2 * cosf(m_Rotate);	
}

void CGameUser::DetachPet()
{
	SAFE_DELETE(m_petModel);
	AddPetEffect(-1);
}

void CGameUser::AddPetEffect(int type)
{
	if (m_petParticle != -1)
		g_particleEntityManager.RemoveParticle(m_petParticle, true);

	if (type != -1)
	{
		m_petParticle = g_particleEntityManager.AddParticle("a_s10", m_petPos + D3DXVECTOR3(0, 20, 0), false);
		g_particleEntityManager.AddParticle("a_s09", m_petPos + D3DXVECTOR3(0, 20, 0), true);
	}
}


void CGameUser::DeleteWeaponEffect()
{
	if (m_hWeaponParticle != -1)
	{
		g_particleEntityManager.RemoveParticle(m_hWeaponParticle, true);
		m_hWeaponParticle = -1;
		nEffectCount =0;
	}
}


void CGameUser::DeleteDefenceEffect()
{
	if (m_hSetItemFx != -1)
	{
		g_fxEntityManager.RemoveFx(m_hSetItemFx);
		m_hSetItemFx = -1;
	}	
}
