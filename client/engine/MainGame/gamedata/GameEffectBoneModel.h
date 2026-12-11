
#include "../Model.h"
#include "../XMacro.h"

#ifndef _GAME_EFFECTBONEMODEL_H
#define _GAME_EFFECTBONEMODEL_H

/**
 *	이펙터본을 가질 수 있는 모델들의 인터페이스를 정의한다.
 *	
 * \date 2008-11-26
 * \developer oen 
 */
class CGameEffectBoneModel
    : public CModel
{
public:
    CGameEffectBoneModel();
    virtual ~CGameEffectBoneModel();


    KMacro::BoneInfo*	m_pKMacroBone;          //@ 모델 본 정보
    KMacro::CodeInfo*	m_pKMacroCode;          //@ 모델 코드 정보 ( 모델 전체 정보 )
    float				m_Rotate;               //@ 회전 값
    DWORD				m_CharaterID;           //@ 고유 id

    /**
     *	이펙터본의 TM을 출력한다.
     * \param index 출력할 이펙트 본 인덱스 ( 반드시 자신이 가진 본 수 내에서 호출 해야 한다. ( 이것은 예외 처리 될 수 없다. 최대 값은 MODEL_MAX_BONE ) )
     * \return 이펙터 본 TM
     */
    virtual D3DXMATRIX* GetEffectBoneMatrix(int nBoneIndex) = 0;

    /**
     *	이펙터 본 TM의 위치 값을 출력
     * \param index 출력할 이펙트 본 인덱스 ( 반드시 자신이 가진 본 수 내에서 호출 해야 한다. ( 이것은 예외 처리 될 수 없다. 최대 값은 MODEL_MAX_BONE ) )
     * \return 위치 이동 벡터
     */
    virtual D3DXVECTOR3* GetEffectBoneTranslation(int nBoneIndex) = 0;
};

#endif
