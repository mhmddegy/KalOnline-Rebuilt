#include "StdAfx.h"
#include "XModel.h"
#include "lisp.h"
#include "Utility.h"

#if !defined( TERRAIN_EDITOR)
#include "XScript.h"
#include "LEngine.h"
#include "KGameSys.h"
#include "KGameSysex.h"
#include "GameData/GameUser.h"
#include "GameData/GameEffect.h"
//#include "Effect/Effect_Explosion/Effect_Explosion.h"
#include "XSound.h"
#endif


#define EXTENT0	(50.0f * METER)
#define EXTENT1 (100.0f * METER)
#define EXTENT2 (120.0f * METER)

XModelTable::TableVector XModelTable::Table;

BOOL	XModelTable::Init(lisp::var param)
{
	lisp::var outside = param.get("outside").cdr();
	if (!outside.null()) {
		m_pOutside = new XModelTable;
		if (!m_pOutside->Init(outside)) {
			delete m_pOutside;
			return FALSE;
		}
	}
	else
		m_pOutside = 0;

	m_strName = (LPCSTR) param.get(0);
	lisp::var extent = param.get("extent").cdr();
	int len = extent.length();
	if (len >= 3) {
		m_vExtent[0] = (float)(int) extent.pop();
		m_vExtent[1] = (float)(int) extent.pop();
		m_vExtent[2] = (float)(int) extent.pop();
	}
	else if (len == 2) {
		m_vExtent[1] = (float)(int) extent.pop();
		m_vExtent[2] = (float)(int) extent.pop();
		m_vExtent[0] = max(EXTENT0, m_vExtent[1] * 0.4f);
		m_vExtent[0] = min(m_vExtent[0], 300.0f * METER);
	}
	else if (len == 1) {
		m_vExtent[1] = (float)(int) extent.pop();
		m_vExtent[2] = m_vExtent[1] * 1.2f;
		m_vExtent[0] = max(EXTENT0, m_vExtent[1] * 0.4f);
		m_vExtent[0] = min(m_vExtent[0], 300.0f * METER);
	}
	else {
		m_vExtent[0] = EXTENT0;
		m_vExtent[1] = EXTENT1;
		m_vExtent[2] = EXTENT2;
	}

	lisp::var localization = param.get("localization").cdr();
	if (!localization.null())
	{
		strcpy(m_localizationString, (LPCTSTR)localization.pop());
	}
	else
	{
		m_localizationString[0] = '\0';
	}

	particleInfo_t info;
	lisp::var particle = param.get("particle").cdr();
	while (!particle.null() && particle.consp())
	{
		info.name = (LPCTSTR)particle.pop();
		info.effectbone = (int)particle.pop();
		info.offset[0] = (float)particle.pop();
		info.offset[1] = (float)particle.pop();
		info.offset[2] = (float)particle.pop();
		m_prtInfoVector.insert(m_prtInfoVector.end(),info);
	}
	
#ifndef	TERRAIN_EDITOR
	lisp::var varScript = param.get("script").cdr();
	if (!varScript.null()) 
		m_varScript = XScript::CompileMeshes(varScript);
#endif
	if (m_varScript.null())
		m_varScript = 0;
	return TRUE;
}

XModelTable *XModelTable::Find(LPCSTR szName)
{
	XModelTable::TableVector::iterator it = ::equal(XModelTable::Table.begin(), XModelTable::Table.end(), szName);
	if (it == XModelTable::Table.end())
		return 0;
	return &*it;
}

BOOL	XCreateModel(lisp::var param)
{
	XModelTable table;
	LPCSTR szName = (LPCSTR) param.get(0);
	std::pair<XModelTable::TableVector::iterator, XModelTable::TableVector::iterator> range = 
		::equal_range(XModelTable::Table.begin(), XModelTable::Table.end(), szName);

	if (range.first != range.second)
	{
		TRACE("Error Same Model exist object.txt -> %s\n", szName);
		ASSERT(0 && "Error Same Model exist object.txt");
		return TRUE;
	}

	if (!table.Init(param))
		return FALSE;

	XModelTable::Table.insert(range.first, table);

	return TRUE;
}

void	FreeModelTable()
{
	for (XModelTable::TableVector::iterator it = XModelTable::Table.begin(); it != XModelTable::Table.end(); it++)
	{
		XModelTable *pOutside;
		for ( ; (pOutside = it->m_pOutside) != 0; )
		{
			it->m_pOutside = pOutside->m_pOutside;
			if (pOutside->m_varScript.empty())
				pOutside->m_varScript.destroy();
			delete pOutside;
		}
		if (!it->m_varScript.empty())
			it->m_varScript.destroy();
	}
}

static float extent_table[] =
{
	1.0f,
	0.85f,
	0.7f
};

#ifndef	TERRAIN_EDITOR
static bool CheckLocalization(char *str)
{
	int len = strlen(str);
	
	for (int i = 0; i < len; i++)
	{
		switch (str[i])
		{
		case 'c':
			if( KGameSys::GetClientCountryCode() == 3)				
				return true;
			break;
		case 'e':
			if( KGameSys::GetClientCountryCode() == 2)				
				return true;
			break;
		case 'k':
			if( KGameSys::GetClientCountryCode() == 1)				
				return true;
			break;
		}
	}
	return false;
}
#endif


XBaseModel	*XBaseModel::Create(LPCSTR szName, const D3DXMATRIX &matrix)
{
	XModelTable *xmt = XModelTable::Find(szName);
#ifndef	TERRAIN_EDITOR
	if (xmt && xmt->m_localizationString[0])
	{
		if (!CheckLocalization(xmt->m_localizationString))
			return NULL;
	}
#endif
	
	const char *ptr = strchr(szName, '[');
	if( ptr) {
		ptr++;
		// NOTE: 'c' 는 문제 생길수 있음
		if (*ptr == 'a')	{
			XModel *pModel = XConstruct<XModel>();
			strcpy(pModel->m_szName, szName);
			pModel->m_matrix = matrix;
			float fDeterminant;
			D3DXMatrixInverse(&pModel->m_inverse, &fDeterminant, &matrix);
			if (fDeterminant < 0)
				pModel->m_dwFlags |= XStaticModel::F_REFLECT_TRANSFORM;
			if (xmt) {
#ifndef TERRAIN_EDITOR
				pModel->m_prtInfoVector = xmt->m_prtInfoVector;
#endif
				pModel->m_varScript = xmt->m_varScript;

			}
			pModel->InitXModel(xmt, matrix, extent_table[KSetting::op.m_nTerrain]);
			return pModel;

		}
		if (*ptr == 's')	{            
			XSoundModel *pModel = XConstruct<XSoundModel>();
			strcpy(pModel->m_szName, szName);
			pModel->m_matrix = matrix;
			if (xmt) {
#ifndef TERRAIN_EDITOR
				pModel->m_prtInfoVector = xmt->m_prtInfoVector;
#endif
				pModel->m_varScript = xmt->m_varScript;
			}
			pModel->InitXModel(xmt, matrix, 1.0f);
			return pModel;
		}
	}
	{
        XStaticModel *pStaticModel = 0;
		pStaticModel = XConstruct<XStaticModel>();
		strcpy(pStaticModel->m_szName, szName);
		pStaticModel->m_matrix = matrix;
		float fDeterminant;
		D3DXMatrixInverse(&pStaticModel->m_inverse, &fDeterminant, &matrix);
		if (fDeterminant < 0)
			pStaticModel->m_dwFlags |= XStaticModel::F_REFLECT_TRANSFORM;
		if (xmt) {
#ifndef TERRAIN_EDITOR
			pStaticModel->m_prtInfoVector = xmt->m_prtInfoVector;
#endif
			pStaticModel->m_varScript = xmt->m_varScript;
		}
		pStaticModel->InitXModel(xmt, matrix, extent_table[KSetting::op.m_nTerrain]);
		return pStaticModel;
	}
}

void	XBaseModel::InitXModel(XModelTable *pTable, const D3DXMATRIX &matrix, float ratio)
{
	if (pTable) {
		if (pTable->m_pOutside) {
			XBaseModel *pModel = Create(pTable->m_pOutside->m_strName.c_str(), matrix);
			m_pOuter = pModel;

		}
		memcpy(m_vModelExtent, pTable->m_vExtent, sizeof(m_vModelExtent));
	}
	else {
		m_vModelExtent[0] = EXTENT0;
		m_vModelExtent[1] = EXTENT1;
		m_vModelExtent[2] = EXTENT2;
	}
	m_vModelExtent[1] *= ratio;
	m_vModelExtent[2] *= ratio;
	m_vModelExtent[0] = min(m_vModelExtent[0], m_vModelExtent[1]);
	D3DXVECTOR2 vCenter2(matrix._41, matrix._43);
	SetYCenter(vCenter2);
	m_vYExtent = D3DXVECTOR2(m_vModelExtent[1], m_vModelExtent[1]);
	YEngine::InsertObjectA(this);
	Enter();
}

void	XBaseModel::InitXModel(const D3DXVECTOR3 &vCenter, const D3DXVECTOR3 &vExtent)
{
	// MMap version
	float ratio = extent_table[KSetting::op.m_nTerrain];
	m_vModelExtent[0] = max(vExtent.x, vExtent.z) + 10 * METER;
	m_vModelExtent[1] = m_vModelExtent[0] + XSystem::m_fogMaxEnd;//FIXME
	m_vModelExtent[2] = m_vModelExtent[1] + 20 * METER;
	D3DXVECTOR2 vCenter2(vCenter.x, vCenter.z);
	SetYCenter(vCenter2);
	m_vYExtent = D3DXVECTOR2(m_vModelExtent[1], m_vModelExtent[1]);
	YEngine::InsertObjectA(this);
	Enter();
}


void	XBaseModel::FreeModel()
{
	if (m_nState & ST_LOADED) {
		YEngine::RemoveObjectB(this);
	}
	else {
		YEngine::RemoveObjectA(this);
		if (m_nState & (ST_POST_LOADED | ST_POST_UNLOAD)) {
			m_linkPost.Remove();
		}
	}
}

void	XBaseModel::Enter()
{
    // 모델의 반경안에 들어가야 처리된다.
	if (IsInside()) {
		if (m_nState & (ST_UNLOAD)) {
			m_nState = ST_LOADING;
			YEngine::RemoveObjectA(this);
			m_vYExtent = D3DXVECTOR2(m_vModelExtent[0], m_vModelExtent[0]);
			YEngine::InsertObjectA(this);
			OnEnter();
		}
		else if (m_nState & ST_LOADING) {
			m_nState = ST_WAIT_LOADING;
			YEngine::RemoveObjectA(this);
			OnWait();
		}
		else if (m_nState & (ST_POST_LOADED)) {
			YEngine::RemoveObjectA(this);
		}
#ifdef	_DEBUG
		else {
			BREAK();
		}
#endif
	}
}

void	XBaseModel::Leave()
{
	if (!IsInside()) {
		if (m_nState & ST_LOADED) {
			m_nState = ST_POST_UNLOAD;
			YEngine::RemoveObjectB(this);
			YEngine::PostObject(this);
		}
#ifdef	_DEBUG
		else {
			BREAK();
		}
#endif
	}
}

void	XBaseModel::OnLoadModel()
{
	if (m_nState & (ST_LOADING | ST_WAIT_LOADING)) {
		if (YEngine::m_nState & (YEngine::ST_NOTHING)) {
			YEngine::RemoveObjectA(this);
			m_nState = ST_LOADED;
			m_vYExtent = D3DXVECTOR2(m_vModelExtent[2], m_vModelExtent[2]);
			YEngine::InsertObjectB(this);

			if (m_pOuter) {
				if (m_pOuter->m_nState & (ST_LOADED)) {
					m_pOuter->m_nState = ST_REPLACED;
					m_pOuter->OnLeave();
					YEngine::RemoveObjectB(m_pOuter);
				}
				else if (m_pOuter->m_nState & (ST_UNLOAD)) {
					m_pOuter->m_nState = ST_REPLACED;
					YEngine::RemoveObjectA(m_pOuter);
				}
				else if (m_pOuter->m_nState & (ST_LOADING | ST_POST_LOADED | ST_POST_UNLOAD)) {
					m_pOuter->m_nState = ST_REPLACED;
					YEngine::RemoveObjectA(m_pOuter);
					m_pOuter->OnLeave();
				}
#ifdef	_DEBUG
				else {
					BREAK();
				}
#endif
			}
		}
		else {
			m_nState = ST_POST_LOADED;
			YEngine::PostObject(this);
		}
	}
#ifdef	_DEBUG
	else {
		BREAK();
	}
#endif
}

void	XBaseModel::OnPostProcess()
{
	if (m_nState & (ST_POST_LOADED)) {
		m_nState = ST_LOADED;
		YEngine::RemoveObjectA(this);
		m_vYExtent = D3DXVECTOR2(m_vModelExtent[2], m_vModelExtent[2]);
		YEngine::InsertObjectB(this);

		if (m_pOuter) {
			if (m_pOuter->m_nState & (ST_LOADED)) {
				m_pOuter->m_nState = ST_REPLACED;
				m_pOuter->OnLeave();
				YEngine::RemoveObjectB(m_pOuter);
			}
			else if (m_pOuter->m_nState & (ST_UNLOAD)) {
				m_pOuter->m_nState = ST_REPLACED;
				YEngine::RemoveObjectA(m_pOuter);
			}
			else if (m_pOuter->m_nState & (ST_LOADING | ST_POST_LOADED | ST_POST_UNLOAD)) {
				m_pOuter->m_nState = ST_REPLACED;
				YEngine::RemoveObjectA(m_pOuter);
				m_pOuter->OnLeave();
			}
#ifdef	_DEBUG
			else {
				BREAK();
			}
#endif
		}
	}
	else if (m_nState & (ST_POST_UNLOAD)) {
		m_nState = ST_UNLOAD;
		OnLeave(); // Patch::OnLeave() can call YEngine::RemoveObjectB() for each m_pModelList
		m_vYExtent = D3DXVECTOR2(m_vModelExtent[1], m_vModelExtent[1]);
		YEngine::InsertObjectA(this);
		if (m_pOuter) {
			ASSERT(m_pOuter->m_nState & (ST_REPLACED));
			m_pOuter->m_nState = ST_LOADING;
			m_pOuter->m_vYExtent = D3DXVECTOR2(m_pOuter->m_vModelExtent[0], m_pOuter->m_vModelExtent[0]);
			YEngine::InsertObjectA(m_pOuter);
			m_pOuter->OnEnter();
		}
	}
#ifdef _DEBUG
	else {
		BREAK();
	}
#endif
}

DWORD	XBaseModel::GetModelPriority()
{
#if !defined(TERRAIN_EDITOR)
	if (KSetting::op.m_nObjectLoadtype)
		return 0;

#ifndef	_SOCKET_TEST
	int dx = (int) (fabsf(m_vYCenter.x - XSystem::m_vCenter.x) - m_vModelExtent[0] - XSystem::m_vExtent.x);
	int dy = (int) (fabsf(m_vYCenter.y - XSystem::m_vCenter.z) - m_vModelExtent[0] - XSystem::m_vExtent.z);
#else
	int dx = (int) (fabsf(m_vYCenter.x - XSystem::m_vCenter.x) - m_vModelExtent[0]);
	int dy = (int) (fabsf(m_vYCenter.y - XSystem::m_vCenter.z) - m_vModelExtent[0]);
#endif

	maximize(dx, dy);
	maximize(dx, 0);
	return dx;
#else
	return 0;
#endif
}

XStaticModel::~XStaticModel()
{
	XEngine::RemoveObject(this);
}

void	XStaticModel::FreeModel()
{
	XBaseModel::FreeModel();
	XDestruct(this);
}

#if 0
void XStaticModel::InitXModel(const D3DXMATRIX &matrix, float ratio)
{
	XModelTable::TableVector::iterator it = ::equal(XModelTable::Table.begin(), XModelTable::Table.end(), m_szName);
	if (it != XModelTable::Table.end())
	{
		XBaseModel::InitXModel(&*it, matrix, ratio);
	}
	else
	{
		XBaseModel::InitXModel(0, matrix, ratio);
	}
}
#endif

void	XStaticModel::OnEnter()
{
	CStaticModel::Load(m_szName, CModelFile::NO_CACHE, this, (XCallee::FUNCTION) &XStaticModel::OnLoadModel, GetModelPriority());
}

void	XStaticModel::OnLeave()
{
		XEngine::RemoveObject(this);
		Destroy();
}

void	XStaticModel::OnWait()
{
	CModelFile *pModelFile = m_pModelFile;
	pModelFile->AddRef();
	TRACE("XStaticModel::OnWait (tick=%d name='%s' priority=%d)\n", GetTickCount(), m_szName, pModelFile->GetPriority());
	pModelFile->WaitMessage();
	TRACE("\tXStaticModel::OnWait (tick=%d name='%s')\n", GetTickCount(), m_szName);
	pModelFile->Release();
}

void	XStaticModel::OnLoadModel()
{
	CStaticModel::OnLoadModel();
#ifdef	_DEBUG
	if (XObject::m_parent) {
		D3DXVECTOR2	vExtent;
		vExtent.x = m_vExtent.x + fabsf(m_vCenter.x - m_vYCenter.x);
		vExtent.y = m_vExtent.z + fabsf(m_vCenter.z - m_vYCenter.y);
		if (vExtent.x > m_vModelExtent[0] || vExtent.y > m_vModelExtent[0]) {
			TRACE("too large object (name=%s size=(%.0f %.0f) x-extent=(%.0f %.0f) y-extent(%.0f %.0f %.0f)\n", 
				m_szName, m_vExtent.x, m_vExtent.z, vExtent.x, vExtent.y, 
				m_vModelExtent[0], m_vModelExtent[1], m_vModelExtent[2]);
			BREAK();
		}
	}
#endif
	if( !m_pModelFile || m_pModelFile && (m_pModelFile->m_dwFlags & CModelFile::CRC)) {
#ifdef	_SOCKET_RELEASE
		if( CGame_Character::m_Master)
		{
//			KWindowCollector::MBox( KMsg::Make( 1051, m_szName).c_str(), MB_OK, KWindowCollector::ACTION_GAMEEXIT);
			KGameSys::NoObjectModel( m_szName);

			KGameSys::AddNoticeString( FormatString("loading '%s' is failed %d %d", m_szName, 
				ToServer(CGame_Character::m_Master->m_vPosi.x, XSystem::m_originPatchX), 
				ToServer(CGame_Character::m_Master->m_vPosi.z, XSystem::m_originPatchY)).c_str(), KGameSys::TEXTCOLOR_INFOMSG);

			KGameSys::AddNoticeString( KMsg::Get( 1031), KGameSys::TEXTCOLOR_INFOMSG);
		}		
#else
		MessageBox(0, FormatString("file '%s' is corrupted", m_szName).c_str(), "", MB_ICONERROR);
#endif
	}
	XBaseModel::OnLoadModel();
}


#ifndef TERRAIN_EDITOR
void	XStaticModel::OnCollectLight()
{
	LEngine::CollectLight(m_vCenter);
	m_vLightDirection = LEngine::m_vDirection;
	m_vLightColor = LEngine::m_vColor;
	*(D3DXVECTOR3 *) &m_vLightColor *= 0.75f;
}

void	XStaticModel::OnPreRender()
{
	LEngine::SetLight(m_vLightColor, m_vLightDirection);
}
#endif

XModel::~XModel()
{
	XEngine::RemoveObject(this);
}

void	XModel::FreeModel()
{

	XBaseModel::FreeModel();
	XDestruct(this);
}


void	XModel::OnEnter()
{
	CStaticModel::Load(m_szName, CModelFile::NO_CACHE | CModelFile::SHADER, this, 
		(XCallee::FUNCTION) &XModel::OnLoadModel, GetModelPriority());
}

void	XModel::OnLeave()
{
	XEngine::RemoveObject(this);
	Destroy();
}

void	XModel::OnWait()
{
	CModelFile *pModelFile = m_pModelFile;
	pModelFile->AddRef();
	TRACE("XModel::OnWait (tick=%d name='%s' priority=%d)\n", GetTickCount(), m_szName, pModelFile->GetPriority());
	pModelFile->WaitMessage();
	TRACE("\tXModel::OnWait (tick=%d name='%s')\n", GetTickCount(), m_szName);
	pModelFile->Release();
}

void	XModel::OnLoadModel()
{
	CModel::OnLoadModel();
#ifdef	_DEBUG
	if (XObject::m_parent) {
		D3DXVECTOR2	vExtent;
		vExtent.x = m_vExtent.x + fabsf(m_vCenter.x - m_vYCenter.x);
		vExtent.y = m_vExtent.z + fabsf(m_vCenter.z - m_vYCenter.y);
		if (vExtent.x > m_vModelExtent[0] || vExtent.y > m_vModelExtent[0]) {
			TRACE("too large object (name=%s size=(%.0f %.0f) x-extent=(%.0f %.0f) y-extent(%.0f %.0f %.0f)\n", 
				m_szName, m_vExtent.x, m_vExtent.z, vExtent.x, vExtent.y, 
				m_vModelExtent[0], m_vModelExtent[1], m_vModelExtent[2]);
			BREAK();
		}
	}
#endif
	if( !m_pModelFile || m_pModelFile && (m_pModelFile->m_dwFlags & CModelFile::CRC)) {
#ifdef	_SOCKET_RELEASE
		if( CGame_Character::m_Master)
		{
//			KWindowCollector::MBox( KMsg::Make( 1051, m_szName).c_str(), MB_OK, KWindowCollector::ACTION_GAMEEXIT);
			KGameSys::NoObjectModel( m_szName);

			KGameSys::AddNoticeString( FormatString("loading '%s' is failed %d %d", m_szName, 
				ToServer(CGame_Character::m_Master->m_vPosi.x, XSystem::m_originPatchX), 
				ToServer(CGame_Character::m_Master->m_vPosi.z, XSystem::m_originPatchY)).c_str(), KGameSys::TEXTCOLOR_INFOMSG);

			KGameSys::AddNoticeString( KMsg::Get( 1031), KGameSys::TEXTCOLOR_INFOMSG);
		}		
#else
		MessageBox(0, FormatString("file '%s' is corrupted", m_szName).c_str(), "", MB_ICONERROR);
#endif
	}
	XBaseModel::OnLoadModel();


}

void	XModel::RenderFlag(int flag)
{
#ifdef _TOOL
    if (m_bHide) return;
#endif

	m_nRenderNumber = XSystem::m_nRenderNumber;
	ASSERT(IsValidNode());
	if (flag > 0) {
		flag = XSystem::IsBoxIn(m_vCenter, m_vEdge, m_matrix, flag);
		if (flag < 0)
			return;
	}
	
	if (XEngine::m_nAction & XEngine::RENDER) {
		FrameMove(XSystem::m_dwTimeDiff);		
	}
	if( m_dwFlags & F_CONTAIN_TRANSPARENT)
		XSortTransparent::Insert( this);
	else {
		m_nFrameNumber = XSystem::m_nFrameNumber;
		Render();
	}
}
#ifndef TERRAIN_EDITOR

void	XModel::OnCollectLight()
{
	LEngine::CollectLight(m_vCenter);
	m_vLightDirection = LEngine::m_vDirection;
	m_vLightColor = LEngine::m_vColor;
	*(D3DXVECTOR3 *) &m_vLightColor *= 0.75f;
}

void	XModel::OnPreRender()
{
	LEngine::SetLight(m_vLightColor, m_vLightDirection);
}
#endif

/*
void	XModel::OnAnimationOption(CKeyFrame *pKeyFrame)
{
	#if !defined( TERRAIN_EDITOR)
	if (strstr(pKeyFrame->m_szOption, "(*EFFECT_"))
	{
		char * szFind;
		szFind = strstr(pKeyFrame->m_szOption, "(*EFFECT_EXPLOSION");
		if (szFind)
		{
			int iEffectNo = atoi(szFind+18);
			CEffect_Explosion::AddExplosion(iEffectNo, m_matrix, 0, 0);
		}
	}
	#endif
}
*/
XSoundModel::XSoundModel()
{
	m_linkSort.Initialize();
}

XSoundModel::~XSoundModel()
{
	m_linkSort.Remove();
}

void	XSoundModel::OnAnimationOption(CKeyFrame *pKeyFrame)
{
	#if !defined( TERRAIN_EDITOR)
	if ( pKeyFrame->m_strSoundNo )
	{
		XSoundSystem::PlaySound(pKeyFrame->m_strSoundNo, *(D3DXVECTOR3 *) &m_matrix._41, TRUE);
	}
	#endif
}

void	XSoundModel::FreeModel()
{
	XBaseModel::FreeModel();
	XDestruct(this);
}

void	XSoundModel::OnEnter()
{
	CStaticModel::Load(m_szName, CModelFile::NO_CACHE, this, (XCallee::FUNCTION) &XSoundModel::OnLoadModel, GetModelPriority());
}

void	XSoundModel::OnLeave()
{
	Destroy();
}

void	XSoundModel::OnWait()
{
	CModelFile *pModelFile = m_pModelFile;
	pModelFile->AddRef();
	TRACE("XSoundModel::OnWait (tick=%d name='%s' priority=%d)\n", GetTickCount(), m_szName, pModelFile->GetPriority());
	pModelFile->WaitMessage();
	TRACE("\tXSoundModel::OnWait (tick=%d name='%s')\n", GetTickCount(), m_szName);
	pModelFile->Release();
}

void	XSoundModel::OnLoadModel()
{
	if (m_pModelFile) {
		CModel::OnLoad();
		m_linkSort.Append(&ZEngine::m_link);
		PlayAnimation(0, 0);
	}
	XBaseModel::OnLoadModel();
}

void	XSoundModel::Destroy()
{
	m_linkSort.Remove();
	m_linkSort.Initialize();
	CModel::Destroy();
}