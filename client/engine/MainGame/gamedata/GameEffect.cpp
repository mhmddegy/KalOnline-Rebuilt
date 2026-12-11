#include "stdafx.h"
#include "GameEffect.h"
#include "GameUser.h"
#include "../main.h"
#include "../Effect/Effect_Explosion/Effect_Explosion.h"
#include "../Effect/Effect_Particle/Effect_Particle.h"
#include "../kgamesys.h"
#include "../kgamesysex.h"
#include "../XSound.h"

CGameEffectGroup	pG_EffectGroup;

BOOL CGameEffect::Add(const char *filename, DWORD targetId, BYTE bGubun)
{
	char Buffer[MAX_PATH];
	
	if (bGubun == 0)
		wsprintf(Buffer, "Data\\Effect\\%s", filename);
	else if (bGubun == 1)
		wsprintf(Buffer, "Data\\Skill\\%s", filename);
	
	char *pPos = strchr(Buffer, ')');
	if (pPos)
		*pPos = 0;

	Load(Buffer);

	m_TargetId = targetId;

	return (m_nMesh);
}

void CGameEffect::OnAnimationComplete()
{
	if (m_vpAnim[0]->m_iAniLoopNo > 0) // DEF_THIEF_DIOB_081002 거점이동
	{
		//PlayAniRepeat();
		PlayAnimationEx(0, m_vpAnim[0]->m_iAniLoopNo, m_dwTime);
	}
	else
	{
		m_bComplete = true;
	}	
}

void CGameEffect::OnAnimationOption(CKeyFrame *pKeyFrame)
{
	if (pKeyFrame->m_strSoundNo)
	{
		XSoundSystem::PlaySound( pKeyFrame->m_strSoundNo, m_vPosi, TRUE);
	}
	if (strstr(pKeyFrame->m_szOption, "(*EFFECT_"))
	{
		char *szFind;
		szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_PATICLE");
		if (szFind)
		{
			CGameTarget *pTarget;

			pTarget = CGame_Character::FindCharacter(m_TargetId);
			if (pTarget)
			{
				// 문, 깃발 일때
				if (pTarget->m_byKind == CK_MONSTER && 
					(((CGameMonster *)pTarget)->m_nCodeNo == 100 || ((CGameMonster *)pTarget)->m_nCodeNo == 101					
					//|| ((CGameMonster *)pTarget)->m_nCodeNo == 352 || ((CGameMonster *)pTarget)->m_nCodeNo == 353			// 시나리오 3 20061025 sea 
					//|| ((CGameMonster *)pTarget)->m_nCodeNo == 354 || ((CGameMonster *)pTarget)->m_nCodeNo == 355			// DEF_SCENARIO3_1_SEA_20060901
					//|| ((CGameMonster *)pTarget)->m_nCodeNo == 357 || ((CGameMonster *)pTarget)->m_nCodeNo == 358			// DEF_SCENARIO3_BLUEYALU_20060901
					//|| ((CGameMonster *)pTarget)->m_nCodeNo == 359 || ((CGameMonster *)pTarget)->m_nCodeNo == 360			// 탑 때릴때 피안나오게 하기 위해서 
					))
				{
					D3DXVECTOR3 vWorld;
					vWorld = *(D3DXVECTOR3 *)&m_matrix._41;
					vWorld.y += vWorld.y - XEngine::GetFloor(vWorld.x, vWorld.z);
					g_particleEntityManager.AddParticle("stone_crashdust", vWorld);
					return;
				}
				else if(((CGameMonster *)pTarget)->m_nCodeNo == 369 || ((CGameMonster *)pTarget)->m_nCodeNo == 370)
				{
					g_particleEntityManager.AddParticle("test_daemon_att", *pTarget->GetEffectBoneTranslation(EFFECTBONE_EFFECT));
					return;
				}

			}

			if (KGameSys::IsAdultVersion())
			{
				szFind += 16;
				int   iGubun = CToken::tokenint(szFind, 0) ;
				if (iGubun == 9)
				{
					float mTime = CToken::tokenfloat(szFind, 1) ;
					int   iLength = CToken::tokenint(szFind, 2) ;
					float fSize = CToken::tokenint(szFind, 3) * 1.0f ;
					float fGravity = CToken::tokenfloat(szFind, 4) ;
					float fVariance = CToken::tokenfloat(szFind, 5) ;

					D3DXVECTOR4 pOut;
					D3DXVECTOR3 vTemp1, vTemp2;
					vTemp1 = (D3DXVECTOR3)(&m_matrix._41);
					// x ->상하 y -> 우좌 z -> 앞뒤
					vTemp2 = D3DXVECTOR3(0, 0, -1.0f);
					D3DXVec3Transform(&pOut, &vTemp2, &m_matrix);
					D3DXVECTOR3 vWorld = (D3DXVECTOR3)pOut;
					float fHeight;
					#if	defined( MODELVIEW)
						fHeight = vWorld.y;
					#else
						fHeight = vWorld.y - XEngine::GetFloor(vWorld.x, vWorld.z);
					#endif
					if (fHeight > 0)
					{
						D3DXVECTOR3 direction = vWorld - vTemp1;
						D3DXVECTOR4 mHalfGravity(0.0f, fGravity, 0.0f, 0.0f);
						D3DXVECTOR4 rndVariance = D3DXVECTOR4(fabs(direction.z)*fVariance, fabs(direction.x)*fVariance, fVariance, 1.0f);						

						CEffect_Particle::AddParticle(vWorld, rndVariance, direction, mHalfGravity, fHeight, mTime, iLength, fSize, 0);
					}
				}
			}
		}

		szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_FX");
		if (szFind)
		{
			szFind += 11; //+= strlen("(*EFFECT_FX")

			const char *rawname = CToken::tokenchar(szFind, 0);
			char name[256];
			int pos = strcspn(rawname, ")");

			strncpy(name, rawname, pos);
			name[pos] = 0;

			g_fxEntityManager.AddFx(name, m_vPosi);
		}
	}
}

void	CGameEffect::ProcessTransform()
{
	if (m_szOption[0] &&  strstr((char *)m_szOption, _T("(*Billboard)")))
	{
		D3DXMATRIXA16 matTempWorld;
		D3DXMatrixRotationYawPitchRoll(&matTempWorld, XSystem::m_fYaw, -XSystem::m_fPitch, 0);
		matTempWorld._41 = m_matrix._41;
		matTempWorld._42 = m_matrix._42;
		matTempWorld._43 = m_matrix._43;
		m_matrix = matTempWorld;
	}
	CModel::ProcessTransform();
}

void CGameEffectGroup::DestroyAll()
{
	CGameEffect* ModelTemp;

	while ( m_pRoot != NULL )
	{
		ModelTemp = m_pRoot->m_pNext;
		delete m_pRoot;
		m_pRoot = ModelTemp;
	}

	m_pRoot = NULL;
}

void CGameEffectGroup::DestroyEffect(CGameEffect * pModel)
{
	if (!pModel) return;

	CGameEffect * pTemp, * pPrev, * pNext;
	pTemp = m_pRoot;
	pPrev = 0;
	while (pTemp)
	{
		pNext = pTemp->m_pNext;
		if (pModel == pTemp)
		{
			if (pPrev)
				pPrev->m_pNext = pNext;
			else
				m_pRoot = pNext;
			delete pTemp;
			return;
		}
		else
			pPrev = pTemp;
		pTemp = pNext;
	}
	return;
}

CGameEffect * CGameEffectGroup::AddTarget(const char *fname, DWORD TargetId, D3DXMATRIX * matWorld, BYTE bGubun, D3DXMATRIX * pTargetMatrix)
{
	CGameTarget* pTarget = 0;
	if (TargetId)
	{
		pTarget = CGame_Character::FindCharacter(TargetId);
		if (!pTarget)
			return 0;
	}
	CGameEffect * EffectTemp = new  CGameEffect;
	if (EffectTemp->Add(fname, TargetId, bGubun) == FALSE)
	{
		delete EffectTemp;
		return NULL;
	}
	EffectTemp->m_pNext = m_pRoot;
	m_pRoot = EffectTemp;

	if (pTarget)
	{
		EffectTemp->m_TargetId = TargetId;
		if (pTargetMatrix)
		{
			EffectTemp->m_bScale = true;
			float fScale = pTarget->m_pKMacroBone->target[3] * pTarget->m_pKMacroCode->scale[0] / 16;
			D3DXMatrixScaling(&EffectTemp->m_matScale, fScale, fScale, fScale);
			EffectTemp->m_pTargetMatrix = pTargetMatrix;
		}
		else
			EffectTemp->m_pTargetMatrix = &pTarget->m_matrix;

		if (matWorld)
		{
			EffectTemp->m_bCalcPos = true;
			EffectTemp->m_vCalcPosi.x = matWorld->_41 - EffectTemp->m_pTargetMatrix->_41;
			EffectTemp->m_vCalcPosi.y = matWorld->_42 - EffectTemp->m_pTargetMatrix->_42;
			EffectTemp->m_vCalcPosi.z = matWorld->_43 - EffectTemp->m_pTargetMatrix->_43;
		}
		else
			matWorld = EffectTemp->m_pTargetMatrix;
	}

#ifdef _DEBUG
	if (EffectTemp->m_pTargetMatrix)
	{
		if (EffectTemp->m_pTargetMatrix != &pTarget->m_matrix && 
			EffectTemp->m_pTargetMatrix != pTarget->GetEffectBoneMatrix(0))
		{
			EffectTemp->m_bComplete = true;
			ASSERT(0);
		}
	}
#endif

	ASSERT(matWorld);
	if (EffectTemp->m_bScale)
	{
		D3DXMatrixMultiply(&EffectTemp->m_matrix, matWorld, &EffectTemp->m_matScale);
	}
	else
		EffectTemp->m_matrix = *matWorld;
	EffectTemp->m_vPosi = D3DXVECTOR3(matWorld->_41, matWorld->_42, matWorld->_43);

	EffectTemp->PlayAnimation(0, 0);

	return EffectTemp;
}

void CGameEffectGroup::GroupFrameMove(DWORD dwTime)
{
	CGameEffect * ModelTemp=m_pRoot;
	CGameEffect * pPrev, * pNext;
	pPrev = 0;
	while (ModelTemp != NULL)
	{
		if (ModelTemp->m_TargetId && !ModelTemp->m_bComplete)
		{
			CGameTarget* pTarget = CGame_Character::FindCharacter(ModelTemp->m_TargetId);
			if (pTarget && ModelTemp->m_pTargetMatrix)
			{
				//ModelTemp->m_matrix = pTarget->m_matrix;
				//ModelTemp->m_matrix = *ModelTemp->m_pTargetMatrix;
				if (ModelTemp->m_pTargetMatrix != &pTarget->m_matrix &&
					ModelTemp->m_pTargetMatrix != pTarget->GetEffectBoneMatrix(0))
				{
					ModelTemp->m_bComplete=true;
					ModelTemp->m_bRender = false;
					ASSERT(0);
				}
				else if (ModelTemp->m_bCalcPos == true)
				{
					ModelTemp->m_matrix._41 = ModelTemp->m_pTargetMatrix->_41 + ModelTemp->m_vCalcPosi.x;
					ModelTemp->m_matrix._42 = ModelTemp->m_pTargetMatrix->_42 + ModelTemp->m_vCalcPosi.y;
					ModelTemp->m_matrix._43 = ModelTemp->m_pTargetMatrix->_43 + ModelTemp->m_vCalcPosi.z;
				}
				else
				{
					ModelTemp->m_matrix._41 = ModelTemp->m_pTargetMatrix->_41;
					ModelTemp->m_matrix._42 = ModelTemp->m_pTargetMatrix->_42;
					ModelTemp->m_matrix._43 = ModelTemp->m_pTargetMatrix->_43;
				}
				ModelTemp->m_vPosi = D3DXVECTOR3(ModelTemp->m_matrix._41, ModelTemp->m_matrix._42, ModelTemp->m_matrix._43);
				//ModelTemp->m_vPosi = pTarget->m_vPosi;
			}
			else
				ModelTemp->m_bComplete=true;
		}
		if (ModelTemp->m_bComplete==false)
		{
			int flag=0x3f;
			flag = XSystem::IsBoxIn(ModelTemp->m_vPosi, ModelTemp->m_vEdge, ModelTemp->m_matrix, flag);
			if (flag < 0)
				ModelTemp->m_bRender = false;
			else
				ModelTemp->m_bRender = true;

			ModelTemp->FrameMove(dwTime);
		}
		pNext=ModelTemp->m_pNext;
		if (ModelTemp->m_bComplete)
		{
			if (pPrev)
				pPrev->m_pNext = pNext;
			else
				m_pRoot = pNext;
			delete ModelTemp;
		}
		else
		{
			pPrev = ModelTemp;
		}
		ModelTemp = pNext;
	}

	return;
}

void CGameEffectGroup::GroupRender()
{
	if (!m_pRoot)
		return;

	//XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
	CGameEffect * ModelTemp=m_pRoot;
	while (ModelTemp != NULL)
	{
		if (ModelTemp->m_bRender && !ModelTemp->m_bComplete)
			ModelTemp->Render();
		ModelTemp = ModelTemp->m_pNext;
	}
	//XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
}

void CEffectStaticModel::Render()
{
	int			flag = 0x3f;
	D3DXVECTOR3 vEdge(10.f, 10.f, 10.f);
	float		dx, dz;
	float		maxDist;

	flag = XSystem::IsBoxIn(*(D3DXVECTOR3 *)&m_matrix._41, vEdge, flag);
	if (flag >= 0)
	{
		if (CGame_Character::m_Master)
		{
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - m_matrix._41);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - m_matrix._43);

			if (KSetting::op.m_nEffect == 0)
				maxDist = 256;
			else if (KSetting::op.m_nEffect == 1)
				maxDist = 128;
			else if (KSetting::op.m_nEffect == 2)
				maxDist = 64;

			if (sqrtf(dx*dx + dz*dz) < maxDist)
				CStaticModel::Render();
		}
	}
}

void CEffectAniModel::OnAnimationComplete()
{
	m_animationComplelte = true;
}

void CEffectAniModel::FrameMove(DWORD frametime)
{
	if (!m_animationComplelte)
		CModel::FrameMove(frametime);
}

void CEffectAniModel::Render()
{
	int			flag = 0x3f;
	D3DXVECTOR3 vEdge(10.f, 10.f, 10.f);
	float		dx, dz;
	float		maxDist;

	if (m_animationComplelte)
		return;

	flag = XSystem::IsBoxIn(*(D3DXVECTOR3 *)&m_matrix._41, vEdge, flag);
	if (flag >= 0)
	{
		if (CGame_Character::m_Master)
		{
			dx = fabs(CGame_Character::m_Master->m_vPosi.x - m_matrix._41);
			dz = fabs(CGame_Character::m_Master->m_vPosi.z - m_matrix._43);

			if (KSetting::op.m_nEffect == 0)
				maxDist = 256;
			else if (KSetting::op.m_nEffect == 1)
				maxDist = 128;
			else if (KSetting::op.m_nEffect == 2)
				maxDist = 64;

			if (sqrtf(dx*dx + dz*dz) < maxDist)
				CModel::Render();
		}
	}
}

//------------------------------------------------------------------------------------------------

CGameScreenOverlay g_screenOverlay;

void CGameScreenOverlay::Init()
{
	XSystem::SetPath(0, "DATA\\Overlays\\");

	float sx = g_pMyD3DApp->m_d3dpp.BackBufferWidth / 800.f;
	float sy = g_pMyD3DApp->m_d3dpp.BackBufferHeight / 600.f;
	char szAddString[MAX_PATH]={0, };
	char szFileName[MAX_PATH]={0, };


	switch( KGameSys::GetClientCountryCode())
	{
		case 1:
			sprintf( szAddString, ".tga");
			break;
		case 2:
			sprintf( szAddString, "ENG.tga");
			break;
		case 3:
			sprintf( szAddString, "CHI.tga");
			break;
	}
		

	// 인첸트
	m_overlays[SO_ENCHANT_SUCCESS].x = sx * (800 - 380) / 2;
	m_overlays[SO_ENCHANT_SUCCESS].y = sy * 150;
	m_overlays[SO_ENCHANT_SUCCESS].width = sx * 380;
	m_overlays[SO_ENCHANT_SUCCESS].height = sy * 70;
	sprintf( szFileName, "success%s", szAddString);
	m_overlays[SO_ENCHANT_SUCCESS].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[SO_ENCHANT_FAILED].x = sx * ((800 - 380) / 2);
	m_overlays[SO_ENCHANT_FAILED].y = sy * 150;
	m_overlays[SO_ENCHANT_FAILED].width = sx * 380;
	m_overlays[SO_ENCHANT_FAILED].height = sy * 70;
	sprintf( szFileName, "failed%s", szAddString);
	m_overlays[SO_ENCHANT_FAILED].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	// PVP
	m_overlays[PVP_WINNER].x = sx * ((800 - 380) / 2);
	m_overlays[PVP_WINNER].y = sy * 150;
	m_overlays[PVP_WINNER].width = sx * 380;
	m_overlays[PVP_WINNER].height = sy * 70;
	sprintf( szFileName, "win%s", szAddString);
	m_overlays[PVP_WINNER].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[PVP_LOSER].x = sx * ((800 - 380) / 2);
	m_overlays[PVP_LOSER].y = sy * 150;
	m_overlays[PVP_LOSER].width = sx * 380;
	m_overlays[PVP_LOSER].height = sy * 70;
	sprintf( szFileName, "lose%s", szAddString);
	m_overlays[PVP_LOSER].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[PVP_DRAWN].x = sx * ((800 - 380) / 2);
	m_overlays[PVP_DRAWN].y = sy * 150;
	m_overlays[PVP_DRAWN].width = sx * 380;
	m_overlays[PVP_DRAWN].height = sy * 70;
	sprintf( szFileName, "drawn%s", szAddString);
	m_overlays[PVP_DRAWN].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	// pk
	m_overlays[PK_DETECTION_ONPK].x = sx * ((800 - 250) / 2);
	m_overlays[PK_DETECTION_ONPK].y = sy * 50;
	m_overlays[PK_DETECTION_ONPK].width = sx * 250;
	m_overlays[PK_DETECTION_ONPK].height = sy * 40;
	sprintf( szFileName, "detection_pk%s", szAddString);
	m_overlays[PK_DETECTION_ONPK].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	// LUCKY
	m_overlays[LUCKY_A].x = sx * ((800 - 194) / 2);
	m_overlays[LUCKY_A].y = sy * 100;
	m_overlays[LUCKY_A].width = sx * 194;
	m_overlays[LUCKY_A].height = sy * 47;
	sprintf( szFileName, "lucky01%s", szAddString);
	m_overlays[LUCKY_A].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[LUCKY_B].x = sx * ((800 - 347) / 2);
	m_overlays[LUCKY_B].y = sy * 100;
	m_overlays[LUCKY_B].width = sx * 347;
	m_overlays[LUCKY_B].height = sy * 93;
	sprintf( szFileName, "lucky02%s", szAddString);
	m_overlays[LUCKY_B].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[LUCKY_C].x = sx * ((800 - 418) / 2);
	m_overlays[LUCKY_C].y = sy * 100;
	m_overlays[LUCKY_C].width = sx * 418;
	m_overlays[LUCKY_C].height = sy * 139;
	sprintf( szFileName, "lucky03%s", szAddString);
	m_overlays[LUCKY_C].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[LUCKY_D].x = sx * ((800 - 450) / 2);
	m_overlays[LUCKY_D].y = sy * 100;
	m_overlays[LUCKY_D].width = sx * 450;
	m_overlays[LUCKY_D].height = sy * 150;
	sprintf( szFileName, "lucky04%s", szAddString);
	m_overlays[LUCKY_D].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	// 아이템 조합 
	m_overlays[ITEM_MIXING_SUCCESS].x = sx * (800 - 380) / 2;
	m_overlays[ITEM_MIXING_SUCCESS].y = sy * 150;
	m_overlays[ITEM_MIXING_SUCCESS].width = sx * 380;
	m_overlays[ITEM_MIXING_SUCCESS].height = sy * 70;
	sprintf( szFileName, "itemmixing%s", szAddString);
	m_overlays[ITEM_MIXING_SUCCESS].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[ITEM_MIXING_FAILED].x = sx * ((800 - 380) / 2);
	m_overlays[ITEM_MIXING_FAILED].y = sy * 150;
	m_overlays[ITEM_MIXING_FAILED].width = sx * 380;
	m_overlays[ITEM_MIXING_FAILED].height = sy * 70;
	sprintf( szFileName, "itemmixingfailed%s", szAddString);
	m_overlays[ITEM_MIXING_FAILED].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	m_overlays[MONSTER_CREATE_EVENT].x = sx * (800 - 380) / 2;
	m_overlays[MONSTER_CREATE_EVENT].y = sy * 150;
	m_overlays[MONSTER_CREATE_EVENT].width = sx * 380;
	m_overlays[MONSTER_CREATE_EVENT].height = sy * 70;
	sprintf( szFileName, "Monster_create%s", szAddString);
	m_overlays[MONSTER_CREATE_EVENT].pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);




/*kj*/
/*kj*/




    m_pCurOverlay = NULL;
}


void CGameScreenOverlay::Free()
{
	SAFE_RELEASE(m_overlays[SO_ENCHANT_SUCCESS].pTexture);
	SAFE_RELEASE(m_overlays[SO_ENCHANT_FAILED].pTexture);

	SAFE_RELEASE(m_overlays[PVP_WINNER].pTexture);
	SAFE_RELEASE(m_overlays[PVP_LOSER].pTexture);
	SAFE_RELEASE(m_overlays[PVP_DRAWN].pTexture);

	SAFE_RELEASE(m_overlays[PK_DETECTION_ONPK].pTexture);

	SAFE_RELEASE(m_overlays[LUCKY_A].pTexture);
	SAFE_RELEASE(m_overlays[LUCKY_B].pTexture);
	SAFE_RELEASE(m_overlays[LUCKY_C].pTexture);
	SAFE_RELEASE(m_overlays[LUCKY_D].pTexture);

	SAFE_RELEASE(m_overlays[ITEM_MIXING_SUCCESS].pTexture);
	SAFE_RELEASE(m_overlays[ITEM_MIXING_FAILED].pTexture);
	SAFE_RELEASE(m_overlays[MONSTER_CREATE_EVENT].pTexture);




/*kj*/
/*kj*/

}

void CGameScreenOverlay::Set(int soverlay, float lifetime, DWORD color, BYTE byType)
{

	m_color = color;
	m_lifeTime = lifetime;
	m_curLifeTime = lifetime;
	m_pCurOverlay = &m_overlays[soverlay];	
	m_byType = byType;
}



void CGameScreenOverlay::FrameMove(float fElapsedTime)
{		// 화면 중앙에 그리는 이미지의 끝을 찾아줌.  

	m_curLifeTime -= fElapsedTime;

	if (m_curLifeTime < 0)
		m_pCurOverlay = NULL;

}


void CGameScreenOverlay::Render()
{
}
