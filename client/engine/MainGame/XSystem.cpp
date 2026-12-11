#include "StdAfx.h"
#include "XSystem.h"
#if !defined( MODELVIEW) && !defined( TERRAIN_EDITOR)
#include "XEngine.h"
#include "KGameSys.h"
#include "KGameSysex.h"
#include "XSound.h"
#include "MMap.h"
#include "SunLight.h"
#include "XFont.h"
#endif
#include "Utility.h"
#include "XEngine.h"
#include "dds.h"
#include "roam.h"
bool g_bOverBright = false;
#include <algorithm>
#include "security/CFileIO.h"

#define SHADOW_EPSILON	0.01f
#define SHADOW_HEIGHT (32.0f * METER)
//#define SHADOW_LENGTH (4.0f * METER)
#define SHADOW_LENGTH(fRadius) ((fRadius) * 2.5f)


D3DXPLANE	XSystem::m_vPlaneView[6];
D3DXPLANE	XSystem::m_vPlaneWorld[10];
D3DXPLANE	XSystem::m_vPlaneIndoor[6];
D3DXMATRIXA16	XSystem::m_mView;
D3DXMATRIXA16	XSystem::m_mViewInv;
D3DXMATRIXA16	XSystem::m_mViewProj;
D3DXMATRIXA16	XSystem::m_mViewProjTrans;
D3DXMATRIXA16	XSystem::m_mViewProjInvTrans;
D3DXMATRIXA16	XSystem::m_mProj;
D3DXMATRIXA16	XSystem::m_mProjTrans;
D3DXVECTOR3 XSystem::m_vCamera;       
D3DXVECTOR3 XSystem::m_vCenter;       
D3DXVECTOR3 XSystem::m_vNear;   
D3DXVECTOR3 XSystem::m_vFar;   
D3DXVECTOR3 XSystem::m_vWorldNLT;
D3DXVECTOR3 XSystem::m_vWorldNRT;
D3DXVECTOR3 XSystem::m_vWorldNLB;
D3DXVECTOR3 XSystem::m_vWorldNRB;
D3DXVECTOR3	XSystem::m_vLightWorld;
D3DXVECTOR3	XSystem::m_vLightView;
D3DXMATRIXA16 XSystem::m_mLightView;
D3DMATERIAL9	XSystem::m_material;
float XSystem::m_fFovy;
float XSystem::m_fAspect;
DWORD	XSystem::m_dwFlags;
int		XSystem::m_nWireFrame;
DWORD	XSystem::m_dwTimeDiff;
float	XSystem::m_fShadowDistance;

int	XSystem::m_originPatchX = 32;
int	XSystem::m_originPatchY = 32;

//angles
float XSystem::m_fYaw;
float XSystem::m_fPitch;
float XSystem::m_fZoom;

BOOL XSystem::m_bInit = FALSE;
int		XSystem::m_nResource;
int		XSystem::m_nCache;
CLink	XSystem::m_linkCache;
int XSystem::m_nFrameNumber;
int XSystem::m_nRenderNumber;
D3DXMATRIXA16 XSystem::m_mIdentity;
D3DXVECTOR3	*XSystem::m_pVertex;
D3DXVECTOR3	*XSystem::m_pVertexBegin;
D3DXVECTOR3	*XSystem::m_pVertexEnd;

HFONT	XSystem::m_hFont;
IDirect3DDevice9* XSystem::m_pDevice = NULL;
IDirect3DBaseTexture9	*XSystem::m_pDecal;
D3DCAPS9	XSystem::m_caps;
DWORD	XSystem::m_dwOSVersion;
float	XSystem::m_fFPS;
CD3DFont	*XSystem::m_pFont;
ID3DXFont* XSystem::m_pFontUI;	// 우선 UI쪽에서 급하게 쓸거 -_-;
BOOL	XSystem::m_bLowest = FALSE;
LPDIRECT3DVERTEXBUFFER9 XSystem::m_pVB;
LPDIRECT3DVERTEXBUFFER9 XSystem::m_pSW_VB;
unsigned XSystem::m_nBgThreadId;

char XSystem::m_szPaths[ XSystem::PATH_COUNT][ XSystem::NAME_SIZE + 1] = { NULL, };

#ifndef	_SOCKET_TEST
D3DXVECTOR3	XSystem::m_vExtent;
#endif
#ifdef	_DEBUG
CTexture *XSystem::m_pSample;
LPD3DXMESH XSystem::m_pBox = NULL;
#endif
CTexture	*XSystem::m_pWhite;

typedef	deque<XMessage *> MessageQueue;
static CLink g_hash[256];
static XSystem	System;
static char m_ddsEndata[8];
static HANDLE	g_bg_thread;



class XMessageQueue
{
public:
	class XTimerElement
	{
	public:
		DWORD m_dwTime;
		XMessage* m_pMessage;

		XTimerElement(XMessage *pMessage, DWORD dwTime)
			: m_dwTime( dwTime), m_pMessage(pMessage) {}

			bool operator < (const XTimerElement& element) const
			{
				return (LONG)+( m_dwTime - element.m_dwTime) > 0;
			}
	};

	class XElement
	{
	public:
		DWORD m_dwPriority;
		XMessage* m_pMessage;

		XElement(XMessage *pMessage, DWORD dwPriority)
			: m_dwPriority(dwPriority), m_pMessage(pMessage) {}

			bool operator < (const XElement& element) const
			{
				return (LONG)+( m_dwPriority - element.m_dwPriority) > 0;
			}
	};

	typedef	priority_queue<XElement> MessageQueue;
	typedef priority_queue<XTimerElement> TimerQueue;

	MessageQueue	m_queue;
	TimerQueue		m_timer;
	HANDLE			m_hEvent;
	XLock			m_lock;
	XMessage		*m_pPendingMessage;
	DWORD			m_dwPendingPriority;

	XMessageQueue();
	~XMessageQueue();
	void	PostMessage(XMessage *pMessage, DWORD *pdwPriority);
	void	WaitMessage(XMessage *pMessage, DWORD dwPriority);
	BOOL	RaisePriority(XMessage *pMessage, DWORD dwPriority);
	void	AddTimer(XMessage *pMessage, DWORD dwTime);
	BOOL	CancelTimer(XMessage *pMessage);
	void	SetStatus(XMessage *pMessage, DWORD dwStatus);
};

XMessageQueue Foreground;
XMessageQueue Background;

class XSysMessage : public XMessage
{
public:
	void	Terminate();
};

static XSysMessage SysMessage;

char	*XCallee::GetType()
{
	return 0;
}

void XMessage::FgPostMessage(FUNCTION pFunction, DWORD dwPriority) 
{
	m_pFunction = pFunction;
	Foreground.PostMessage(this, &dwPriority);
}

void XMessage::BgPostMessage(FUNCTION pFunction, DWORD dwPriority)
{
	m_pFunction = pFunction;
	Background.PostMessage(this, &dwPriority);
}

void	XMessage::RaisePriority(DWORD dwPriority)
{
}

void	XMessage::FgAddTimer(FUNCTION pFunction, DWORD dwTime)
{
	m_pFunction = pFunction;
	Foreground.AddTimer(this, dwTime);
}

void	XMessage::BgAddTimer(FUNCTION pFunction, DWORD dwTime)
{
	m_pFunction = pFunction;
	Background.AddTimer(this, dwTime);
}

BOOL	XMessage::FgCancelTimer()
{
	return Foreground.CancelTimer(this);
}

BOOL	XMessage::BgCancelTimer()
{
	return Background.CancelTimer(this);
}

void	XMessage::WaitMessage()
{
	RaisePriority(0);
	Foreground.WaitMessage(this, 0);
}

void	XMessage::SetStatus(DWORD dwStatus) 
{
	Foreground.SetStatus(this, dwStatus);
}

void	XPriorityMessage::RaisePriority(DWORD dwPriority)
{
	if (dwPriority >= m_dwPriority)
		return;
	m_dwPriority = dwPriority;
	if (Background.RaisePriority(this, dwPriority))
		return;
	Foreground.RaisePriority(this, dwPriority);
}

void	XPriorityMessage::FgPostMessage(FUNCTION function)
{
	m_pFunction = function;
	Foreground.PostMessage(this, &m_dwPriority);
}

void	XPriorityMessage::BgPostMessage(FUNCTION function)
{
	m_pFunction = function;
	Background.PostMessage(this, &m_dwPriority);
}

void	XPriorityMessage::SetStatus(DWORD dwStatus) 
{
	m_dwPriority = 0;
	Foreground.SetStatus(this, dwStatus);
}

XMessageQueue::XMessageQueue()
{
	m_hEvent = CreateEvent(0, TRUE, FALSE, 0);
	m_pPendingMessage = 0;
}

XMessageQueue::~XMessageQueue()
{
	CloseHandle(m_hEvent);
}

void	XMessageQueue::PostMessage(XMessage *pMessage, DWORD *pdwPriority)
{
	m_lock.Enter();
	DWORD	dwPriority = *pdwPriority;
	ASSERT(dwPriority < 0xffffffff);
	m_queue.push(XElement(pMessage, dwPriority));
	if (dwPriority < m_dwPendingPriority) {
		m_lock.Leave();
		SetEvent(m_hEvent);
	}
	else
		m_lock.Leave();
}

BOOL	XMessageQueue::RaisePriority(XMessage *pMessage, DWORD dwPriority)
{
	m_lock.Enter();
	for (MessageQueue::iterator it = m_queue.begin(); it != m_queue.end(); it++) {
		if (it->m_pMessage == pMessage) {
			if (dwPriority < it->m_dwPriority) {
				it->m_dwPriority = dwPriority;
				m_queue.raise(it);
			}
			if (dwPriority < m_dwPendingPriority) {
				m_lock.Leave();
				SetEvent(m_hEvent);
			}
			else
				m_lock.Leave();
			return TRUE;
		}
	}
	m_lock.Leave();
	return FALSE;
}

void	XMessageQueue::AddTimer(XMessage *pMessage, DWORD dwTime)
{
	dwTime += GetTickCount();
	m_lock.Enter();
	BOOL bWakeUp = (m_timer.empty() || (long)(m_timer.top().m_dwTime - dwTime) > 0);
	m_timer.push(XTimerElement(pMessage, dwTime));
	m_lock.Leave();
	if (bWakeUp)
		SetEvent(m_hEvent);
}

BOOL	XMessageQueue::CancelTimer(XMessage *pMessage)
{
	m_lock.Enter();
	for (TimerQueue::iterator it = m_timer.begin(); it != m_timer.end(); it++) {
		if (it->m_pMessage == pMessage) {
			m_timer.erase(it);
			m_lock.Leave();
			return TRUE;
		}
	}
	m_lock.Leave();
	return FALSE;
}

void	XMessageQueue::WaitMessage(XMessage *pMessage, DWORD dwPriority)
{
	BOOL bRun;
	m_lock.Enter();
	for ( ; ; ) {
		if (pMessage)
		{
			if ((pMessage->GetStatus() & XMessage::MASK) == 0) 
				break;
			bRun = FALSE;
			for ( ;!m_queue.empty(); ) 
			{
				XElement top = m_queue.top();
				if (top.m_dwPriority > dwPriority)
					break;
				m_queue.pop();
				m_lock.Leave();
				(top.m_pMessage ->* (top.m_pMessage->m_pFunction))();
				bRun = TRUE;
				m_lock.Enter();
			}
		}
		// [2008_6_11 임영일] 이 위치에서 뻑이난다. queue pop처리하면서 문제 발생하는 것 같음 -> 삭제처리(pMessage가 Null이 아닐 때만 처리하도록 수정)
		else
		{
			DWORD dwEndTick = GetTickCount() + 30;
			for ( ;!m_queue.empty(); ) 
			{
				XElement top = m_queue.top();		
				m_queue.pop();
				m_lock.Leave();				
				(top.m_pMessage ->* (top.m_pMessage->m_pFunction))();
				m_lock.Enter();
				if (top.m_dwPriority > 0 && (long)(GetTickCount() - dwEndTick) >= 0) {
					break;
				}
			}
		}
		int nWait;
		for ( ; ; ) 
		{
			if (m_timer.empty()) {
				nWait = INFINITE;
				break;
			}
			nWait = m_timer.top().m_dwTime - GetTickCount();
			if (nWait > 0) 
				break;
			XMessage *pMsg = m_timer.top().m_pMessage;
			m_timer.pop();
			m_lock.Leave();
			(pMsg ->* (pMsg->m_pFunction))();
			bRun = TRUE;
			m_lock.Enter();
		}

		if (!pMessage)
			break;
		if (!bRun) {
			m_pPendingMessage = pMessage;
			m_dwPendingPriority = dwPriority+1;
			ResetEvent(m_hEvent);
			m_lock.Leave();
#ifdef	_DEBUG
			if (this == &Foreground) {
				if (nWait > 10000)
					nWait = 10000;
				DWORD dwCode = WaitForSingleObject(m_hEvent, nWait);
				ASSERT(dwCode != WAIT_TIMEOUT || nWait < 10000);
			}
			else {
				WaitForSingleObject(m_hEvent, nWait);
			}
#else
			WaitForSingleObject(m_hEvent, nWait);
#endif

			m_lock.Enter();
			m_pPendingMessage = 0;
			m_dwPendingPriority = 0;
		}
	}
	m_lock.Leave();
}

void	XMessageQueue::SetStatus(XMessage *pMessage, DWORD dwStatus)
{
	// lock is necessary in order to wake up pending thread. 
	// refer to XMessageQueue::WaitMessage
	m_lock.Enter();
	*(DWORD *)&pMessage->m_pFunction = dwStatus; 
	XMessage *pPendingMessage = m_pPendingMessage;
	m_lock.Leave();
	if (pMessage == pPendingMessage)
		SetEvent(m_hEvent);
}

void	XSysMessage::Terminate()
{
	ASSERT(XSystem::IsBackground());
	SetStatus(OK);
}

void	XEventList::FireEvent()
{
	for ( ; ; ) {
		CLink *pLink = m_link.m_pNext;
		if (pLink == &m_link)
			break;
		XEvent *pEvent = LINK_POINTER(pLink, XEvent, m_link);
		pLink->Remove();
		pLink->Initialize();
		((pEvent->m_pOwner)->*(pEvent->m_pFunction))();
	}
}

void	XEvent::AddEvent(XCallee *pOwner, XCallee::FUNCTION pFunction, XEventList *pEventList)
{
	m_pOwner = pOwner;
	m_pFunction = pFunction;
	m_link.PushBack(&pEventList->m_link);
}

void	XEvent::RemoveEvent()
{
	m_link.Remove();
	m_link.Initialize();
}


void XSystem::AdvanceFrameTime(float elapsedSeconds)
{
	// Keep sub-millisecond time for the next frame when rendering above 1000 FPS.
	static double remainder = 0.0;
	const double elapsedMilliseconds = remainder + elapsedSeconds * 1000.0;
	m_dwTimeDiff = static_cast<DWORD>(elapsedMilliseconds);
	remainder = elapsedMilliseconds - m_dwTimeDiff;
}

void XSystem::SetProjection(const D3DXMATRIX &mProj, FLOAT fovy, FLOAT Aspect, 
							FLOAT zn, FLOAT zf) 
{
	m_mProj = mProj;
	D3DXMatrixTranspose(&m_mProjTrans, &m_mProj);
	m_fFovy = fovy;
	m_fAspect = Aspect;

	fovy *= 0.5f;
	float tany = tanf(fovy);
	float cosy = 1 / sqrtf(tany*tany+1);
	float siny = cosy * tany;
	float tanx = tany * Aspect;
	float cosx = 1 / sqrtf(tanx*tanx+1);
	float sinx = cosx * tanx;

	m_vNear.x = tanx * zn;
	m_vNear.y = tany * zn;
	m_vNear.z = zn;
	m_vFar.x = tanx * zf;
	m_vFar.y = tany * zf;
	m_vFar.z = zf;

	m_vPlaneView[P_FAR] = D3DXPLANE(0, 0, -1, zf); 
	m_vPlaneView[P_NEAR] = D3DXPLANE(0, 0, 1, -zn); 
	m_vPlaneView[P_LEFT] = D3DXPLANE(cosx, 0, sinx, 0); 
	m_vPlaneView[P_RIGHT] = D3DXPLANE(-cosx, 0, sinx, 0); 
	m_vPlaneView[P_UP] = D3DXPLANE(0, -cosy, siny, 0); 
	m_vPlaneView[P_DOWN] = D3DXPLANE(0, cosy, siny, 0); 
}

//-----------------------------------------------------------------------
//
// gets the curent view transofrmation matrix and
// computes the planes (according to the perspective specs)
// extracts the possision of the camera
// 
void XSystem::SetViewTransform(D3DXMATRIX &mView)
{
	m_mView = mView;
	D3DXMatrixMultiply(&m_mViewProj, &mView, &m_mProj);
	D3DXMatrixTranspose(&m_mViewProjTrans, &m_mViewProj);

	D3DXMatrixInverse(&m_mViewProjInvTrans,NULL,&m_mViewProj);
	D3DXMatrixTranspose(&m_mViewProjInvTrans,&m_mViewProjInvTrans);

	D3DXVec3TransformNormal(&m_vLightView, &m_vLightWorld, &mView);
	D3DXMatrixTranspose(&m_mViewInv, &mView);

	for (int i = 0; i < 6; i++)
	{
		D3DXPlaneTransform(&m_vPlaneWorld[i], &m_vPlaneView[i], &m_mViewInv);

		if ( i == P_FAR )
		{
			D3DXPLANE planeTemp = m_vPlaneView[ P_FAR ];
			planeTemp.d = FAR_Z_INDOOR_OBJECT;

			D3DXPlaneTransform(&m_vPlaneIndoor[ P_FAR ], &planeTemp, &m_mViewInv);
		}
		else
		{
			D3DXPlaneTransform(&m_vPlaneIndoor[i], &m_vPlaneView[i], &m_mViewInv);
		}
	}

	D3DXVECTOR3 v = -*(D3DXVECTOR3 *) &mView._41;
	D3DXVec3TransformNormal(&m_vCamera, &v, &m_mViewInv);
	*(D3DXVECTOR3 *) &m_mViewInv._41 = m_vCamera;
	m_mViewInv._14 = m_mViewInv._24 = m_mViewInv._34 = 0;

	// World Near...
	D3DXVECTOR3 vWorldNLT( -m_vNear.x, m_vNear.y, m_vNear.z);
	D3DXVECTOR3 vWorldNRT( m_vNear.x, m_vNear.y, m_vNear.z);
	D3DXVECTOR3 vWorldNLB( -m_vNear.x, -m_vNear.y, m_vNear.z);
	D3DXVECTOR3 vWorldNRB( m_vNear.x, -m_vNear.y, m_vNear.z);
	D3DXVec3TransformCoord( &m_vWorldNLT, &vWorldNLT, &m_mViewInv);
	D3DXVec3TransformCoord( &m_vWorldNRT, &vWorldNRT, &m_mViewInv);
	D3DXVec3TransformCoord( &m_vWorldNLB, &vWorldNLB, &m_mViewInv);
	D3DXVec3TransformCoord( &m_vWorldNRB, &vWorldNRB, &m_mViewInv);

#if !defined( MODELVIEW) && !defined( TERRAIN_EDITOR)
	XFont::OnChangeCamera();
	XSoundSystem::SetOrientation(*(D3DXVECTOR3 *) &m_mViewInv._31);
	// 뷰 공간안에 존재할 때 카메라 처리를 수행한다.
	MMap::OnSetCamera();
#endif

	m_bInit = TRUE;
}

void	XSystem::SetCenter(const D3DXVECTOR3 &vCenter)
{
	m_vCenter = vCenter;

	m_dwFlags |= SET_CAMERA | SET_CENTER;
#if !defined( MODELVIEW) && !defined( TERRAIN_EDITOR)
	XSoundSystem::SetPosition(vCenter);
#endif
}

void	XSystem::SetShadowDistance(float fShadowDistance)
{
	XSystem::m_fShadowDistance = fShadowDistance;
	//fShadowDistance += METER;
	m_vPlaneWorld[P_SHADOW_L].d = -m_vCenter.x + fShadowDistance;
	m_vPlaneWorld[P_SHADOW_R].d = m_vCenter.x + fShadowDistance;
	m_vPlaneWorld[P_SHADOW_B].d = -m_vCenter.z + fShadowDistance;
	m_vPlaneWorld[P_SHADOW_T].d = m_vCenter.z + fShadowDistance;
}

void	XSystem::SetLightDirection(const D3DXVECTOR3 &vDirection)
{ 
	m_vLightWorld = vDirection; 
	D3DXVec3TransformNormal(&m_vLightView, &m_vLightWorld, &m_mView);
	D3DXMatrixLookAtLH(&m_mLightView, &D3DXVECTOR3(0, 0, 0), &vDirection, &D3DXVECTOR3(0, 1, 0));
}

void	XSystem::SetGlobalLight()
{
	m_dwFlags |= USE_GLOBAL_LIGHT;

	D3DLIGHT9 d3dLight;
	memset(&d3dLight, 0, sizeof(d3dLight));
	d3dLight.Type = D3DLIGHT_DIRECTIONAL;
	d3dLight.Ambient = D3DXCOLOR(1, 1, 1, 1);
	d3dLight.Diffuse = D3DXCOLOR(1, 1, 1, 1);
	d3dLight.Specular = D3DXCOLOR(1, 1, 1, 1);
	d3dLight.Direction = D3DXVECTOR3(0, -1, 0);
	m_pDevice->SetLight(0, &d3dLight);
	m_pDevice->LightEnable(0, TRUE);
	SetLightDirection(*(D3DXVECTOR3 *) &d3dLight.Direction);

	D3DMATERIAL9 mtrl;
	mtrl.Ambient = D3DXCOLOR(0.5f, 0.5f, 0.5f, 1);
	mtrl.Diffuse = D3DXCOLOR(1, 1, 1, 1);
	mtrl.Specular = D3DXCOLOR(1, 1, 1, 1);
	mtrl.Emissive = D3DXCOLOR(0, 0, 0, 1);
	mtrl.Power = 10;
	m_pDevice->SetMaterial( &mtrl );
	SetMaterial(mtrl);
}
//-----------------------------------------------------------------------
//
// checks if a vector is in the view frustum 
//
bool XSystem::IsVectorIn(const D3DXVECTOR3 &vec)
{
	// if inside all planes then view frustum :)
	for( int i = 0; i < 6; ++i )
	{
		{
			if (D3DXPlaneDotCoord( &m_vPlaneWorld[ i ], &vec ) < 0 )
			{
				return false;
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------
//
// checks if a sphere with center "vec" and radius is in the
// XSystem or is outside or intersects it?
//
BYTE XSystem::IsSphereIn(const D3DXVECTOR3 &vec,float radius)
{
	//inital resut = in
	BYTE res = 2;
	float f;

	for ( int i = 0 ; i < 6; ++i )
	{
		{
			//compute distance to plane
			f = D3DXPlaneDotCoord( &m_vPlaneWorld[ i ], &vec );
		}

		//avoiding the abs	saves one check... :)
		if (f<0) {
			if (-f < radius) res=1; //intersects
			else return 0; //outside completely
		}
		else {
			if (f < radius) res=1; //intersects
		}
	}
	return res;
}

//-----------------------------------------------------------------------
//
// checks sphere but with squared radius
//
BYTE XSystem::IsSphereInSQ(const D3DXVECTOR3 &vec,float sqradius)
{
	//inital resut = in
	BYTE res = 2;
	float f;

	for ( int i = 0; i < 6; ++i )
	{
		{
			//compute distance to plane
			f = D3DXPlaneDotCoord( &m_vPlaneWorld[ i ], &vec );
		}

		if (f<0) {
			if (f*f < sqradius) res=1; //intersects
			else return 0; //outside completely
		}
		else {
			if (f*f < sqradius) res=1; //intersects
		}
	}
	return res;
}

//-----------------------------------------------------------------------
//
// intersecting the XSystem with cylinder up orientated
//
// binf - the BYTE that has the six bits for the six planes
//		  if the bit is 0 for a plane then skip the check
//
int XSystem::IsCapsuleUpIn(const D3DXVECTOR3 &center, float height, float radius, int flag)
{
	int shift = 1;
	for( int i = 0; i < 6; i++, shift <<= 1 )
	{
		if (flag & shift)
		{
			float d1 = 0.f;
			float d2 = 0.f;

			{
				d1 = D3DXPlaneDotCoord( &m_vPlaneWorld[ i ], &center );
				d2 = d1 + ( m_vPlaneWorld[ i ].b * height );
			}

			if (d1 >= radius) {
				if (d2 >= radius) {
					flag &= ~shift;
				}
			}
			else if (d1 < -radius) {
				if (d2 < -radius) {
					return -1;
				}
			}
		}
	}

	return flag;
}

int XSystem::IsCapsuleUpInShadow(const D3DXVECTOR3 &center, float height, float radius, int flag)
{
	int shift = 1;
	for(int i=0; i< 10; i++, shift <<= 1)
	{
		if (flag & shift)
		{
			float d1 = 0.f;
			float d2 = 0.f;

			{
				d1 = D3DXPlaneDotCoord( &m_vPlaneWorld[ i ], &center );
				d2 = d1+ ( m_vPlaneWorld[ i ].b * height ); 
			}

			if (d1 >= radius) {
				if (d2 >= radius) {
					flag &= ~shift;
				}
			}
			else if (d1 < -radius) {
				if (d2 < -radius) {
					return -1;
				}
			}
		}

	}
	return flag;
}

/*
// 1. 인던 지형
// 2.
*/
BOOL XSystem::IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent)
{
	for( int i = 0; i < 6; ++i )
	{
		D3DXPLANE* plane = NULL;

		{
			plane = &m_vPlaneWorld[ i ];
		}

		float r = extent.x * fabsf(plane->a) + extent.y * fabsf(plane->b) + extent.z * fabsf(plane->c);
		float d = D3DXPlaneDotCoord(plane, &center);

		if (d + r < 0)
		{
			return FALSE;
		}
	}

	return TRUE;
}

int XSystem::IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag)
{
	int shift = 1;
	for(int i=0; i < 6; i++, shift <<= 1)
	{
		if (flag & shift)
		{
			D3DXPLANE* plane = NULL;

			{
				plane = &m_vPlaneWorld[ i ];
			}

			float r = extent.x * fabsf(plane->a) + extent.y * fabsf(plane->b) + extent.z * fabsf(plane->c);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r) {
				flag &= ~shift;
			}
			else if (d < -r) {
				return -1;
			}
		}

	}
	return flag;
}

/*
// 1. 인던 오브젝트
// 2.
*/
int XSystem::IsBoxIn(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag)
{
	//	ASSERT(matrix._12 == 0 && matrix._21 == 0 && matrix._22 == 1 && matrix._23 == 0 && matrix._32 == 0);
	int shift = 1;
	for(int i=0; i < 6; i++, shift <<= 1)
	{
		if (flag & shift)
		{
			D3DXPLANE* plane = NULL;

			{
				plane = &m_vPlaneWorld[ i ];
			}

			float r = extent.x * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._11))
				+ extent.y * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._21)) 
				+ extent.z * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._31));
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r)
			{
				flag &= ~shift;
			}
			else if (d < -r)
			{
				return -1;
			}
		}
	}

	return flag;
}

int XSystem::IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, int flag)
{
	int shift = 1;
	for(int i=0; i < 10; i++, shift <<= 1) {
		if (flag & shift) {
			D3DXPLANE	*plane = &m_vPlaneWorld[i];
			float r = extent.x * fabsf(plane->a) + extent.y * fabsf(plane->b) + extent.z * fabsf(plane->c);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r) {
				flag &= ~shift;
			}
			else if (d < -r) {
				return -1;
			}
		}

	}
	return flag;
}

int XSystem::IsBoxInShadow(const D3DXVECTOR3 &center, const D3DXVECTOR3 &extent, const D3DXMATRIX &matrix, int flag)
{
	//	ASSERT(matrix._12 == 0 && matrix._21 == 0 && matrix._22 == 1 && matrix._23 == 0 && matrix._32 == 0);
	int shift = 1;
	for(int i=0; i < 10; i++, shift <<= 1) {
		if (flag & shift) {
			D3DXPLANE	*plane = &m_vPlaneWorld[i];
			float r = extent.x * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._11))
				+ extent.y * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._21)) 
				+ extent.z * fabsf(D3DXPlaneDotNormal(plane, (D3DXVECTOR3 *)&matrix._31));
			//			float r = extent.x * fabsf(plane->a * matrix._11 + plane->c * matrix._13)
			//				    + extent.y * fabsf(plane->b)
			//					+ extent.z * fabsf(plane->a * matrix._31 + plane->c * matrix._33);
			float d = D3DXPlaneDotCoord(plane, &center);

			if (d >= r) {
				flag &= ~shift;
			}
			else if (d < -r) {
				return -1;
			}
		}

	}
	return flag;
}

int XSystem::IsCircleUpIn(float x, float z, float radius, int flag)
{
	// if (flag == 0) return 0; // inside
	int shf=1;
	for( int i = 0; i < 6; i++, shf<<=1 )
	{
		if (flag & shf)
		{
			float d = 0.f;

			{
				d = m_vPlaneWorld[i].a * x + m_vPlaneWorld[i].c * z + m_vPlaneWorld[i].d; //D3DXPlaneDotCoord(plane[i], center); 
			}

			if ( d >= radius) {
				// inside
				flag &= ~shf;
			}
			else if (d <= -radius)  {
				// outside
				return -1;
			}
		}
	}
	return flag;
}

HRESULT XSystem::D3DUtil_CreateTexture2(LPDIRECT3DDEVICE9 pd3dDevice_,
										CHAR* textureFilePath_,
										LPDIRECT3DTEXTURE9* ppTexture_, 
										D3DFORMAT d3dFormat_, 
										D3DCOLOR colorKey_,
										int width_,
										int height_,
										int mipLevels_)
{
	USES_CONVERSION;

	return D3DXCreateTextureFromFileEx( pd3dDevice_, 
		(A2T)(textureFilePath_),
		width_, 
		height_, 
		mipLevels_, 
		D3DPOOL_DEFAULT, 
		d3dFormat_, 
		D3DPOOL_MANAGED, 
		//D3DX_FILTER_TRIANGLE|D3DX_FILTER_MIRROR, 
		//D3DX_FILTER_TRIANGLE|D3DX_FILTER_MIRROR, 
		D3DX_DEFAULT,
		D3DX_DEFAULT,
		colorKey_, 
		NULL, 
		NULL, 
		ppTexture_);
}

#define INCODE1 0xf102  // bmp 파일 헤더 인코더
#define INCODE2 0xa0e5  // bmp 파일 정보 헤더 인코더

bool XSystem::LoadTexture(LPDIRECT3DDEVICE9 pd3dDevice, 
						  char* filename, 
						  LPDIRECT3DTEXTURE9* ppTexture,
						  bool bUseTransparency, 
						  D3DCOLOR TransparencyColor)
{
	// 파일 오픈
	CCppFileIO file(filename, CFileIO::Bin_OnlyRead);

	// 파일 사이즈 출력
	int pDataSize = file.getSize();

	// 사이즈로 부터 메모리 할당
	char* pOri = (char*)_alloca(pDataSize);

	// 이동 변수 선언
	char* pData = pOri;

	// 파일 로딩
	file.read((char *)pData, pDataSize);

	// 제어 변수 선언
	char* pHead = 0;
	int pSize = 0;    
	int nDecode = 0;

	// 디코딩
	for (int j = 0; j < 2; j++)
	{
		// bmp 파일 헤더
		if (j == 0)
		{
			pHead = (char*)((BITMAPFILEHEADER *)pData);
			pSize = sizeof(BITMAPFILEHEADER);  
			nDecode = INCODE1;
			pData += pSize;
		}
		// bmp 파일 정보 헤더
		else if (j == 1)
		{
			pHead = (char*)((BITMAPINFOHEADER *)pData);
			pSize = sizeof(BITMAPINFOHEADER);
			nDecode = INCODE2;
			pSize += pSize;
		}

		// 디코딩
		for (int i = 0; i < pSize; i++ )
		{
			*pHead++ = (*pHead)^nDecode;
		}
	}

	file.fileClose();

	D3DCOLOR     transparencycolor;

	if( bUseTransparency )  transparencycolor = TransparencyColor | 0xff000000; // 왜 0xff000000을 넣는 것일까?
	// 알파값이 ff면 불투명으로 처리
	// 불투명하게 하기위해?
	else      transparencycolor = 0;

	if (FAILED(
		D3DXCreateTextureFromFileInMemoryEx(
		pd3dDevice,
		(void*)pOri,
		pDataSize, 
		D3DX_DEFAULT,
		D3DX_DEFAULT, 
		0,
		0,
		D3DFMT_UNKNOWN, 
		D3DPOOL_MANAGED,
		D3DX_FILTER_TRIANGLE|D3DX_FILTER_MIRROR, 
		D3DX_FILTER_TRIANGLE|D3DX_FILTER_MIRROR, 
		transparencycolor,
		NULL,
		NULL,
		ppTexture
		)
		)
		)
	{
		return false;
	}

	return true;
}

void	XSystem::Destroy()
{
	System.SetStatus(OK);
}

void	XSystem::OnTimeout()
{
	System.SetStatus(FAIL);
}

#if	!defined(MODELVIEW)
void	XSystem::WaitLoading()
{
	TRACE("WaitLoading Begin %d (%.2f %.2f)\n", GetTickCount(), XSystem::m_vCenter.x, XSystem::m_vCenter.z);
#if !defined(TERRAIN_EDITOR)
	XSoundSystem::PauseMusic();
#endif
	YEngine::EnterAndLeave();
	TRACE("WaitLoading End %d\n", GetTickCount());
}
#endif

void	XSystem::LockVertex()
{
	m_pVB->Lock(0, 0, (void **) &m_pVertex, D3DLOCK_DISCARD);
	m_pVertexBegin = m_pVertex;
	m_pVertexEnd = m_pVertex + VB_SIZE/sizeof(D3DXVECTOR3)-2;
}

void	XSystem::UnlockVertex()
{
	m_pVB->Unlock();
	m_pDevice->SetStreamSource(0, m_pVB, 0, sizeof(D3DXVECTOR3));

	D3DXMATRIXA16 mTexture;
	int nTri = (m_pVertex - m_pVertexBegin)/3;
#ifndef	_SOCKET_RELEASE
#endif
	if (nTri) {
#ifndef	_SOCKET_RELEASE
		if (XSystem::m_nWireFrame == 1) {
			XSystem::m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
			XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		}
#endif
		m_pDevice->DrawPrimitive(D3DPT_TRIANGLELIST, 0, nTri);
#ifndef	_SOCKET_RELEASE
		if (XSystem::m_nWireFrame == 2) {
			XSystem::m_pDevice->SetTexture(0, 0);
			XSystem::m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
			XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
			if (XSystem::m_caps.RasterCaps & D3DPRASTERCAPS_DEPTHBIAS) {
				float fDepthBias = -0.001f;
				XSystem::m_pDevice->SetRenderState(D3DRS_DEPTHBIAS, *(DWORD *)&fDepthBias);
			}
			m_pDevice->DrawPrimitive(D3DPT_TRIANGLELIST, 0, nTri);

			XSystem::m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
			XSystem::m_pDevice->SetRenderState(D3DRS_DEPTHBIAS, 0);
			XSystem::m_pDevice->SetTexture(0, XSystem::m_pDecal);
		}
		XSystem::m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
#endif
	}
}

LPDIRECT3DVERTEXSHADER9 XSystem::VertexShader[VT_END];
LPDIRECT3DVERTEXSHADER9 XSystem::VertexShaderSpecular[VT_END];
static LPDIRECT3DVERTEXSHADER9 VShader[10];

int	XSystem::VertexSize[VT_END] = { 
	sizeof(GB_VERTEX_RIGID),
		sizeof(GB_VERTEX_BLEND1),
		sizeof(GB_VERTEX_BLEND2),
		sizeof(GB_VERTEX_BLEND3),
		sizeof(GB_VERTEX_BLEND4), 
		sizeof(GB_VERTEX_RIGID_DOUBLE),
};


D3DVERTEXBLENDFLAGS	XSystem::VertexBlendFlags[VT_END] = {
	D3DVBF_DISABLE,
		D3DVBF_0WEIGHTS,
		D3DVBF_1WEIGHTS,
		D3DVBF_2WEIGHTS,
		D3DVBF_3WEIGHTS,
		D3DVBF_DISABLE,
};

const static D3DVERTEXELEMENT9 Decl[10][6] = 
{
	{
		{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
		{ 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
		{ 0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
		D3DDECL_END()
	},
	// vertex shader
	{
		{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
		{ 0, 12, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
		{ 0, 16, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
		{ 0, 28, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
		D3DDECL_END()
	},
		{
			{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
			{ 0, 16, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
			{ 0, 20, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
			{ 0, 32, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			D3DDECL_END()
		},
		{
			{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
			{ 0, 20, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
			{ 0, 24, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
			{ 0, 36, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			D3DDECL_END()
		},
			{
				{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
				{ 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
				{ 0, 24, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
				{ 0, 28, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
				{ 0, 40, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
				D3DDECL_END()
			},
			{
				{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
				{ 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
				{ 0, 24, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
				{ 0, 32, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
				D3DDECL_END()
			},
			// fixed		
				{
					{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
					{ 0, 12, D3DDECLTYPE_UBYTE4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
					{ 0, 16, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
					{ 0, 28, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
					D3DDECL_END()
				},
				{
					{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
					{ 0, 12, D3DDECLTYPE_FLOAT1, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
					{ 0, 16, D3DDECLTYPE_UBYTE4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
					{ 0, 20, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
					{ 0, 32, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
					D3DDECL_END()
				},
					{
						{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
						{ 0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
						{ 0, 20, D3DDECLTYPE_UBYTE4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
						{ 0, 24, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
						{ 0, 36, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
						D3DDECL_END()
					},
					{
						{ 0, 0,  D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
						{ 0, 12, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDWEIGHT, 0 },
						{ 0, 24, D3DDECLTYPE_UBYTE4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_BLENDINDICES, 0 },
						{ 0, 28, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
						{ 0, 40, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
						D3DDECL_END()
					},
};

static IDirect3DVertexDeclaration9 *VertexDecl[10];
IDirect3DVertexDeclaration9 *XSystem::VertexDeclFixed[VT_END];
IDirect3DVertexDeclaration9 *XSystem::VertexDeclVS[VT_END];

float				XSystem::m_fogMaxEnd;
float				XSystem::m_fogEnd;
float				XSystem::m_fogDensity;
DWORD				XSystem::m_fogColor;

LPDIRECT3DTEXTURE9	XSystem::m_pShadow = NULL;
LPDIRECT3DVERTEXSHADER9 XSystem::m_pShadowVShader[VT_END];

CTexture *			XSystem::m_pTexture_Decal = NULL;

#ifdef DEF_CANNONFLOORTEXTURE_KENSHIN_2006_02_09	//대포상태에서의 택스쳐
CTexture *			XSystem::m_pTexture_Decal_Cannon = NULL;
#endif

CTexture *			XSystem::m_pTexture_Decal_SkillEX = NULL;
CTexture *			XSystem::m_pTexture_SimpleShadow = NULL;

IDirect3DTexture9 *	XSystem::m_decalTexture = NULL;
D3DXVECTOR3			XSystem::m_decalOrigin = D3DXVECTOR3(0,0,0);
D3DXVECTOR3			XSystem::m_decalExtent;
bool				XSystem::m_decalAdd;
bool				XSystem::m_pointSample;

#define SHADER_PATH_DATA		"Data\\Shader"

HRESULT XSystem::LoadAndCreateVertexShader( LPCSTR strFileName, LPDIRECT3DVERTEXSHADER9 *pHandleVS)
{

	HANDLE  hFile;
	HRESULT hr = E_FAIL;
	char    strFilePath[MAX_PATH];
	ASSERT(*pHandleVS==0);


#if	defined(_DEBUG) && !defined(_SOCKET_TEST)
	{
		LPD3DXBUFFER pCode;
		D3DXMACRO	defines[2];
		defines[0].Name = strFileName;
		defines[0].Definition = "";
		defines[1].Name = 0;
		defines[1].Definition = 0;
		HRESULT hr = D3DXAssembleShaderFromFile("Effect\\Shader\\SKINMESH.vsh", defines, 0, 
#ifdef	DEBUG_VS
			D3DXSHADER_DEBUG, 
#else
			0,
#endif
			&pCode, 0);
		if (FAILED(hr)) {
			FILE *fp = fopen("Effect\\Shader\\SKINMESH.vsh", "rb");
			if (fp) {
				fclose(fp);
				BREAK();
			}
		}
		if (SUCCEEDED(hr))
		{
			hr = XSystem::m_pDevice->CreateVertexShader( (DWORD*)pCode->GetBufferPointer(), pHandleVS);
			ASSERT_IF_FAILED(hr);
#ifndef	DEBUG_VS
			wsprintf(strFilePath, SHADER_PATH_DATA "\\Model_%s.vso", strFileName);
			hFile = CreateFile(strFilePath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
			if(hFile != INVALID_HANDLE_VALUE)
			{
				DWORD dwFileSize = pCode->GetBufferSize();
				ASSERT(WriteFile(hFile, (void*)pCode->GetBufferPointer(), dwFileSize, &dwFileSize, NULL));
				CloseHandle(hFile);
			}
#endif
			pCode->Release();
			return hr;
		}
	}
#endif
	{
		wsprintf(strFilePath, SHADER_PATH_DATA "\\Model_%s.vso", strFileName);
		hFile = CreateFile(strFilePath, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
		if(hFile == INVALID_HANDLE_VALUE)
		{
#if	!( defined( MODELVIEW)||defined( TERRAIN_EDITOR))
			DMessageBox(NULL, strFilePath, "Shader File Open Error", MB_OK);
#endif
			return E_FAIL;
		}
		DWORD dwFileSize = GetFileSize(hFile, NULL);

		const DWORD* pShader = (DWORD*) _alloca(dwFileSize);
		ReadFile(hFile, (void*)pShader, dwFileSize, &dwFileSize, NULL);
		CloseHandle(hFile);
		hr = XSystem::m_pDevice->CreateVertexShader( pShader, pHandleVS);
		ASSERT_IF_FAILED(hr);
	}

	return hr;
}

#if !defined( TERRAIN_EDITOR)
void	XSystem::OnCreateShadow()
{
	static LPCSTR szVShader[] = { "SHADOW0", "SHADOW1", "SHADOW2", "SHADOW3", "SHADOW4" };
	if( 3 != KSetting::op.m_nShadow)
	{
		for (int i = 0; i < 5; i++) {
			LoadAndCreateVertexShader(szVShader[i], &m_pShadowVShader[i + VT_RIGID]);
		}
	}
}

void	XSystem::OnResetShadow()
{
	if( 3 != KSetting::op.m_nShadow)
	{
		{
			if ((m_caps.Caps2 & D3DCAPS2_CANAUTOGENMIPMAP) && (m_caps.TextureAddressCaps & D3DPTADDRESSCAPS_BORDER)) {
				HRESULT hr = D3DXCreateTexture(m_pDevice, SHADOW_SIZE, SHADOW_SIZE, 0, D3DUSAGE_RENDERTARGET | D3DUSAGE_AUTOGENMIPMAP, D3DFMT_R5G6B5, 
					D3DPOOL_DEFAULT, &m_pShadow);
			}
			else {
				D3DXCreateTexture(m_pDevice, SHADOW_SIZE, SHADOW_SIZE, 1, D3DUSAGE_RENDERTARGET, D3DFMT_R5G6B5, 
					D3DPOOL_DEFAULT, &m_pShadow);
			}
		}
	}
}

void	XSystem::OnLostShadow()
{
	SAFE_RELEASE(m_pShadow);
}

void	XSystem::OnDestroyShadow()
{
	for (int i = 0; i < 5; i++) {
		SAFE_RELEASE(m_pShadowVShader[i + VT_RIGID]);
	}
}

void	XSystem::ResetShadow()
{
	OnLostShadow();
	OnDestroyShadow();
	OnCreateShadow();
	OnResetShadow();
}
#endif

#if	!defined(TERRAIN_EDITOR)

void	XSystem::RenderShadow()
{
	D3DXVECTOR3 vDiff = XSystem::m_vCenter - XSystem::m_vCamera;

	// 카메라 중앙의 깊이값을 구한다.
	float fDistance = D3DXVec3Length(&vDiff);

	minmaximize<float>(fDistance, 8 * METER, 32 * METER);
	XSystem::SetShadowDistance(fDistance);
	XEngine::RenderShadow();
}


void	XSystem::DrawShadow(XObject *obj)
{
	D3DXMATRIXA16	mOldView;
	LPDIRECT3DSURFACE9 pOldRT;

#ifndef TERRAIN_EDITOR
	if (MMap::IsLoaded())
		obj->OnPreRender();
#endif
	float fRadius = obj->m_fRadius * 1.25f;
	maximize(fRadius, 1.5f * METER);

	D3DXVECTOR3 vCenter;
	D3DXVec3TransformNormal(&vCenter, &obj->m_vCenter, &m_mLightView);
	*(D3DXVECTOR3 *) &m_mLightView._41 = -vCenter;
	D3DXMATRIXA16 mProj;
	D3DXMatrixOrthoLH(&mProj, 2 * fRadius, 2 * fRadius, -fRadius, fRadius + SHADOW_LENGTH(fRadius));
	D3DXMatrixMultiply(&mProj, &m_mLightView, &mProj);

	XCollision::A0 = D3DXVECTOR3(m_mLightView._11, m_mLightView._21, m_mLightView._31) * fRadius;
	XCollision::A1 = D3DXVECTOR3(m_mLightView._12, m_mLightView._22, m_mLightView._32) * fRadius;
	XCollision::A2 = m_vLightWorld * (fRadius + SHADOW_LENGTH(fRadius) * 0.5f);
	XCollision::C = obj->m_vCenter + m_vLightWorld * (SHADOW_LENGTH(fRadius) * 0.5f);

	m_pDevice->EndScene();

	LPDIRECT3DSURFACE9	pShadowSurf;
	m_pDevice->GetRenderTarget(0, &pOldRT);
	if(SUCCEEDED(m_pShadow->GetSurfaceLevel( 0, &pShadowSurf)))	{
		{
			m_pDevice->SetRenderTarget( 0, pShadowSurf );
			m_pDevice->Clear(0, NULL, D3DCLEAR_TARGET, 0xffffffff, 0, 0);
			m_pDevice->SetRenderState( D3DRS_ZENABLE, FALSE);
		}
		pShadowSurf->Release();
	}
	m_pDevice->BeginScene();

	mOldView = m_mView;
	m_pDevice->SetTransform( D3DTS_PROJECTION, &m_mIdentity);
	m_pDevice->SetTransform( D3DTS_VIEW, &mProj);
	m_mView = mProj;
	{
		m_pDevice->SetRenderState( D3DRS_SHADEMODE, D3DSHADE_FLAT);
#if defined(_DEBUG)
		if (m_pSample) {
			static float v[][6] = { 
				{ -0.5f, -0.5f, 0.9f, 1.0f, 0.0f, 0.0f },
				{ SHADOW_SIZE - 0.5f, -0.5f, 0.9f, 1.0f, 1.0f, 0.0f},
				{ -0.5f, SHADOW_SIZE - 0.5f, 0.9f, 1.0f, 0.0f, 1.0f},
				{ -0.5f, SHADOW_SIZE - 0.5f, 0.9f, 1.0f, 0.0f, 1.0f},
				{ SHADOW_SIZE - 0.5f, -0.5f, 0.9f, 1.0f, 1.0f, 0.0f},
				{ SHADOW_SIZE - 0.5f, SHADOW_SIZE - 0.5f, 0.9f, 1.0f, 1.0f, 1.0f}};
				m_pDevice->SetTexture(0, m_pSample->m_pTexture);
				m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
				m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
				m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1 );
				m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
				m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
				m_pDevice->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
				m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_POINT );
				m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_POINT );

				m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLELIST, 2, v, sizeof(float) * 6);
		}
#endif
	}
	obj->RenderShadow();

	D3DXMATRIXA16	mTexture;

	mTexture = m_mView;
	m_mView = mOldView;
	m_pDevice->SetTransform( D3DTS_VIEW, &m_mView);
	m_pDevice->SetTransform( D3DTS_PROJECTION, &m_mProj);
	m_pDevice->EndScene();
	if (!MMap::IsLoaded() && !(m_caps.TextureAddressCaps & D3DPTADDRESSCAPS_BORDER)) {
		static D3DRECT vRect[4] = {
			{ 0, 0, SHADOW_SIZE, 1 },
			{ 0, SHADOW_SIZE-1, SHADOW_SIZE, SHADOW_SIZE },
			{ 0, 1, 1, SHADOW_SIZE-1 },
			{ SHADOW_SIZE-1, 1, SHADOW_SIZE, SHADOW_SIZE-1 },
		};
		m_pDevice->Clear(4, vRect, D3DCLEAR_TARGET, 0xffffffff, 0, 0);
	}
	m_pDevice->SetRenderTarget(0, pOldRT);
	pOldRT->Release();
	m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
	m_pDevice->SetRenderState( D3DRS_SHADEMODE, D3DSHADE_GOURAUD );

	m_pDevice->BeginScene();
	//D3DXMATRIXA16	mTexture;
	//  0.5     0		0
	//  0       -0.5     0
	//  0       0       1
	//  0.5     0.5     0
	mTexture._11 = mTexture._11 * 0.5f;
	mTexture._21 = mTexture._21 * 0.5f;
	mTexture._31 = mTexture._31 * 0.5f;
	mTexture._41 = mTexture._41 * 0.5f + 0.5f;
	mTexture._12 = mTexture._12 * -0.5f;
	mTexture._22 = mTexture._22 * -0.5f;
	mTexture._32 = mTexture._32 * -0.5f;
	mTexture._42 = mTexture._42 * -0.5f + 0.5f;

	m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE );
	m_pDevice->SetFVF( D3DFVF_XYZ);

	if (!MMap::IsLoaded()) {
		if (m_caps.TextureAddressCaps & D3DPTADDRESSCAPS_BORDER) {
			m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_BORDER);
			m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_BORDER);
			m_pDevice->SetSamplerState(0, D3DSAMP_BORDERCOLOR, 0xFFFFFFFF);
		}
		else {
			m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
			m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		}
	}
	m_pDevice->SetTexture(0, m_pShadow);
	m_pDecal = m_pShadow;
	m_pDevice->SetRenderState( D3DRS_SHADEMODE, D3DSHADE_FLAT);
	m_pDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE);


	{
		D3DXMatrixMultiply(&mTexture, &m_mViewInv, &mTexture);
		m_pDevice->SetTransform(D3DTS_TEXTURE0, &mTexture);
		m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
		m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);
		m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_ADD);
		m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
		m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
		m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP,   D3DTOP_DISABLE);
		m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
		m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_XRGB(127, 127, 127));

		D3DXMATRIXA16 mProj = m_mProj;
		mProj._43 *= 1 / ( 1 - SHADOW_EPSILON);
		m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		m_pDevice->SetTransform(D3DTS_PROJECTION, &mProj);
		XEngine::DrawDecal();
		m_pDevice->SetTransform(D3DTS_PROJECTION, &m_mProj);
		m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
		if (!MMap::IsLoaded()) {
			float fOldShadowDistance = m_fShadowDistance;
			D3DXVECTOR3 vOldCenter = m_vCenter;
			m_vCenter = XCollision::C;
			float x = fabsf(XCollision::A0.x) + fabsf(XCollision::A1.x) + fabsf(XCollision::A2.x);
			float z = fabsf(XCollision::A0.z) + fabsf(XCollision::A1.z) + fabsf(XCollision::A2.z);
			XSystem::SetShadowDistance(max(x, z));
			Terrain::RenderQuadShadow(0, 0, PATCH_SIZE * MAP_SIZE * CELL_SIZE/2, 0x3ff);
			m_vCenter = vOldCenter;
			XSystem::SetShadowDistance(fOldShadowDistance);
		}
	}


	//update indices of all the modified patches

	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
	m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
	m_pDevice->SetRenderState( D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
	m_pDevice->SetRenderState( D3DRS_ZWRITEENABLE, TRUE);
	m_pDevice->SetTexture(0, 0);

	XEngine::m_nAction = XEngine::RENDER_SHADOW;
}

#endif

#if	!defined(TERRAIN_EDITOR)

void XSystem::DrawDecal(const D3DXVECTOR3 &org, float size, LPDIRECT3DTEXTURE9 texture, bool add, bool pointSample)
{
	// 지형 에  데칼 그리기
	Terrain::RenderDecal(org.x, org.z, size, texture, add, pointSample);

	// 오브젝트에 데칼 그리기
	m_decalOrigin = org;
	m_decalExtent.x = size;
	m_decalExtent.y = size;
	m_decalExtent.z = size;
	m_decalTexture = texture;
	m_decalAdd = add;
	m_pointSample = pointSample;

	XCollision::A0 = D3DXVECTOR3(size, 0, 0);
	XCollision::A1 = D3DXVECTOR3(0, 0, size);
	XCollision::A2 = D3DXVECTOR3(0, -size, 0);
	XCollision::C = org;
	m_pDecal = texture;

	XSystem::DrawDecal();
}

void XSystem::DrawDecal()
{
	D3DXMATRIXA16 mat, inv, tt;

	if (!m_decalTexture)
		return;

	float invSize = 0.5f / m_decalExtent.x; // 현재는 모두 같은 사이즈이므로 x 를 사용

	mat._11 = invSize;
	mat._21 = 0.f;
	mat._31 = 0.f;
	mat._41 = -m_decalOrigin.x * invSize + 0.5f;

	mat._12 = 0.f;
	mat._22 = 0.f;
	mat._32 = invSize;	
	mat._42 = -m_decalOrigin.z * invSize + 0.5f;

	mat._13 = 0.f;
	mat._23 = 0.f;
	mat._33 = 0.f;
	mat._43 = 0.f;

	mat._14 = 0.f;
	mat._24 = 0.f;
	mat._34 = 0.f;
	mat._44 = 1.f;

	m_pDevice->SetTransform(D3DTS_VIEW, &m_mView);
	D3DXMatrixMultiply(&tt, &XSystem::m_mViewInv, &mat);
	m_pDevice->SetTransform(D3DTS_TEXTURE0, &tt);

	m_pDevice->SetTexture(0, m_decalTexture);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);

	DWORD address;
	if (m_caps.TextureAddressCaps & D3DPTADDRESSCAPS_BORDER)
	{
		D3DCOLOR borderColor = D3DCOLOR_COLORVALUE(0, 0, 0, 0);
		m_pDevice->SetSamplerState(0, D3DSAMP_BORDERCOLOR, borderColor);
		address = D3DTADDRESS_BORDER;
	}
	else
	{
		address = D3DTADDRESS_CLAMP;
	}

	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, address);
	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, address);

	m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
	m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);

	if (m_pointSample)
	{
		m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	}
	else
	{
		m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
	}

	m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

	if (m_decalAdd)
	{
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
	}
	else
	{
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	}

	m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);

	D3DXMATRIXA16 mProj = m_mProj;
	mProj._43 *= 1 / ( 1 - SHADOW_EPSILON);
	m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	m_pDevice->SetTransform(D3DTS_PROJECTION, &mProj);
	XEngine::DrawDecal();
	m_pDevice->SetTransform(D3DTS_PROJECTION, &m_mProj);
	m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);

	m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);

	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);

	m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
	m_pDevice->SetTexture(0, 0);

	m_pDevice->SetTransform(D3DTS_TEXTURE0, &m_mIdentity);
	m_pDevice->SetTransform(D3DTS_VIEW, &m_mView);
}

#endif

void XSystem::RenderDecal(const D3DXVECTOR3 &org, float size, LPDIRECT3DTEXTURE9 texture, bool add, bool pointSample)
{
	// roam 에 그리기
	Terrain::RenderDecal(org.x, org.z, size, texture, add, pointSample);

	// 오브젝트에 그리기
	m_decalOrigin = org;
	m_decalExtent.x = size;
	m_decalExtent.y = size;
	m_decalExtent.z = size;
	m_decalTexture = texture;
	m_decalAdd = add;
	m_pointSample = pointSample;
	XEngine::RenderDecal();
}


void XSystem::RenderDecal(XObject *obj)
{
	D3DXMATRIXA16 mat, inv, tt;

	if (!m_decalTexture)
		return;

	float invSize = 0.5f / m_decalExtent.x; // 현재는 모두 같은 사이즈이므로 x 를 사용

	mat._11 = invSize;
	mat._21 = 0.f;
	mat._31 = 0.f;
	mat._41 = -m_decalOrigin.x * invSize + 0.5f;

	mat._12 = 0.f;
	mat._22 = 0.f;
	mat._32 = invSize;	
	mat._42 = -m_decalOrigin.z * invSize + 0.5f;

	mat._13 = 0.f;
	mat._23 = 0.f;
	mat._33 = 0.f;
	mat._43 = 0.f;

	mat._14 = 0.f;
	mat._24 = 0.f;
	mat._34 = 0.f;
	mat._44 = 1.f;

	m_pDevice->SetTransform(D3DTS_VIEW, &m_mView);
	D3DXMatrixMultiply(&tt, &XSystem::m_mViewInv, &mat);
	m_pDevice->SetTransform(D3DTS_TEXTURE0, &tt);

	m_pDevice->SetTexture(0, m_decalTexture);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);

	DWORD address;
	if (m_caps.TextureAddressCaps & D3DPTADDRESSCAPS_BORDER)
	{
		D3DCOLOR borderColor = D3DCOLOR_COLORVALUE(0, 0, 0, 0);
		m_pDevice->SetSamplerState(0, D3DSAMP_BORDERCOLOR, borderColor);
		address = D3DTADDRESS_BORDER;
	}
	else
	{
		address = D3DTADDRESS_CLAMP;
	}

	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, address);
	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, address);

	m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
	m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEPOSITION);

	if (m_pointSample)
	{
		m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	}
	else
	{
		m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
	}

	m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

	if (m_decalAdd)
	{
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
	}
	else
	{
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	}

	m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);

	obj->RenderDecal();	

	m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);

	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
	m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);

	m_pDevice->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
	m_pDevice->SetTexture(0, 0);

	m_pDevice->SetTransform(D3DTS_TEXTURE0, &m_mIdentity);
	m_pDevice->SetTransform(D3DTS_VIEW, &m_mView);
}

#ifndef TERRAIN_EDITOR
void XSystem::ComputeFogValue(const D3DXVECTOR3 &v)
{
	if (KCommand::m_bHideFog)
	{
		m_fogEnd = 0.0f;
		m_fogDensity = 0.0f;
		m_fogColor = D3DCOLOR_RGBA(255, 255, 255, 0);
		return;
	}

	int x = ToServer(v.x, XSystem::m_originPatchX) / (MAP_SIZE * CELL_SIZE);
	int y = ToServer(v.z, XSystem::m_originPatchY) / (MAP_SIZE * CELL_SIZE);

	KMacro::MapInfo *mapInfo[4];

	mapInfo[0] = KMacro::FindMapInfo(x, y);
	if (!mapInfo[0])
	{
		m_fogEnd = 0.0f;
		m_fogDensity = 0.0001f;
		m_fogColor = D3DCOLOR_RGBA(255, 255, 255, 0);
		return;
	}

	mapInfo[1] = KMacro::FindMapInfo(x+1, y);
	mapInfo[2] = KMacro::FindMapInfo(x, y+1);
	mapInfo[3] = KMacro::FindMapInfo(x+1, y+1);

	if (!mapInfo[1] || mapInfo[0]->index != mapInfo[1]->index)
		mapInfo[1] = mapInfo[0];

	if (!mapInfo[2] || mapInfo[0]->index != mapInfo[2]->index)
		mapInfo[2] = mapInfo[0];

	if (!mapInfo[3] || mapInfo[0]->index != mapInfo[3]->index)
		mapInfo[3] = mapInfo[0];

	float offsetX = (v.x - ToClient(x * (MAP_SIZE * CELL_SIZE), XSystem::m_originPatchX)) / (MAP_SIZE * CELL_SIZE);
	float offsetY = (v.z - ToClient(y * (MAP_SIZE * CELL_SIZE), XSystem::m_originPatchY)) / (MAP_SIZE * CELL_SIZE);

	float weights[4];
	weights[0] = (1.f - offsetX) * (1.f - offsetY);
	weights[1] = offsetX * (1.f - offsetY);
	weights[2] = (1.f - offsetX) * offsetY;
	weights[3] = offsetX * offsetY;

	float r, g, b;

	if (KCommand::m_bForcedFog)
	{
		m_fogEnd = KCommand::m_fFogEnd;

		r = KCommand::m_fFogColor[0];
		g = KCommand::m_fFogColor[1];
		b = KCommand::m_fFogColor[2];
	}
	else
	{
		m_fogEnd = mapInfo[0]->fogEnd * weights[0] + 
			mapInfo[1]->fogEnd * weights[1] + 
			mapInfo[2]->fogEnd * weights[2] + 
			mapInfo[3]->fogEnd * weights[3];			

		r = mapInfo[0]->fogColor[0] * weights[0] + 
			mapInfo[1]->fogColor[0] * weights[1] + 
			mapInfo[2]->fogColor[0] * weights[2] + 
			mapInfo[3]->fogColor[0] * weights[3];
		g = mapInfo[0]->fogColor[1] * weights[0] + 
			mapInfo[1]->fogColor[1] * weights[1] + 
			mapInfo[2]->fogColor[1] * weights[2] + 
			mapInfo[3]->fogColor[1] * weights[3];
		b = mapInfo[0]->fogColor[2] * weights[0] + 
			mapInfo[1]->fogColor[2] * weights[1] + 
			mapInfo[2]->fogColor[2] * weights[2] + 
			mapInfo[3]->fogColor[2] * weights[3];
	}

	// 1 / e^(d*density)^2 = 0.00390625 (1/256 을 fog-end distance 라고 가정)
	// e^(d*density)^2 = 256
	// (d*density)^2 = 8*ln2
	// density = √8*ln2 / d
	// density = 1.9605182799 / d
	m_fogDensity = 1.9605182799f / m_fogEnd;

	if (MMap::IsLoaded())
	{
		r *= 255;
		g *= 255;
		b *= 255;
	}
	else
	{
		r *= ((KSunLight::m_dwColorSky & 0x00FF0000) >> 16);
		g *= ((KSunLight::m_dwColorSky & 0x0000FF00) >> 8);
		b *= (KSunLight::m_dwColorSky & 0x000000FF);
	}

	//TRACE("fogColor: %.2f %.2f %.2f\n", r, g, b);

	m_fogColor = D3DCOLOR_RGBA((int)r, (int)g, (int)b, 0);	
}

void XSystem::SetFog()
{
	if (!KCommand::m_bHideFog)
	{
		m_pDevice->SetRenderState(D3DRS_FOGENABLE, TRUE);
		m_pDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
		m_pDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_EXP2);

		m_pDevice->SetRenderState(D3DRS_FOGCOLOR, XSystem::m_fogColor);
		m_pDevice->SetRenderState(D3DRS_FOGDENSITY, *(DWORD *)&XSystem::m_fogDensity);
		//m_pDevice->SetRenderState(D3DRS_FOGSTART, *(DWORD *)&XSystem::m_fogStart);
		//m_pDevice->SetRenderState(D3DRS_FOGEND, *(DWORD *)&XSystem::m_fogEnd);		
	}
	else
	{
		m_pDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
	}
}


#endif

int	XSystem::GetHash(LPCSTR szName)
{
	int i = 0;
	int	nHash = 0;
	while (*szName) {
		nHash += tolower(*szName) * ++i;
		szName++;
	}
	return nHash;
}

CResource*	XSystem::Find(LPCSTR szName, DWORD dwFlags, int nHash)
{
	//quite bad search method...
	CLink *pTable = &g_hash[nHash & 255];
	for(CLink *pLink = pTable->m_pNext; pLink != pTable; pLink = pLink->m_pNext) {
		CResource *pResource = LINK_POINTER(pLink, CResource, m_link);
		if (pResource->m_nHash == nHash && stricmp(pResource->m_szName, szName) == 0 
			&& (WORD) pResource->m_dwFlags == (WORD) dwFlags) {

				if (pResource->m_nRef == 0) {
					pResource->m_linkCache.Remove();
					XSystem::m_nCache--;
				}
				pResource->AddRef();
				return pResource;
			}
	}
	return 0;
}

void XSystem::InitDevice(IDirect3DDevice9* pDevice)
{
	//@ 멤버디바이스 설정
	m_pDevice = pDevice;

	//@ 장치 정보 캡쳐
	m_pDevice->GetDeviceCaps(&m_caps);

	//@ 사용가능한 텍스처 메모리 출력
	UINT uiMem = m_pDevice->GetAvailableTextureMem();
	//@ 50M 보다 작다면 32M
	m_bLowest = uiMem < ( 1024 * 1024 * 50); // 32M
#if	!( defined( MODELVIEW)||defined( TERRAIN_EDITOR))
	if( m_bLowest) {
		KSetting::SetLowest();
	}
#endif
#if !defined( MODELVIEW) && !defined( TERRAIN_EDITOR)
	m_hFont = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), CHAR_HEIGHT);
#endif

#ifdef _DEBUG
	D3DXCreateBox( m_pDevice, 1, 1, 1, &m_pBox, NULL);
#endif
	SysMessage.SetStatus(XMessage::INVALID);
#if	!defined(TERRAIN_EDITOR)
	g_bg_thread = (HANDLE) _beginthreadex(0, 0, ThreadProc, 0, 0, &m_nBgThreadId);
	ASSERT(g_bg_thread);
#endif

	m_nResource = 1;
	System.SetStatus(INVALID);
	m_nCache = 0;
	m_linkCache.Initialize();
#if		defined(_DEBUG) && 0
	m_pSample = CTexture::Load("util.tga", CTexture::NO_MIPMAP | CTexture::NO_CACHE);
#endif
	m_pWhite = CTexture::Load("Map\\Lib\\tex\\White.dds", CTexture::NO_CACHE);
	for (int i = 0; i < 10; i++)
	{
		static const LPCSTR vName[] = 
		{	"SKINMESH0", "SKINMESH1", "SKINMESH2", "SKINMESH3", "SKINMESH4",
		"SPECULAR0", "SPECULAR1", "SPECULAR2", "SPECULAR3", "SPECULAR4"};
		HRESULT hr;
		hr = LoadAndCreateVertexShader(vName[i], &VShader[i]);
	}

	for (int i = 0; i < VT_END; i++) {
		static const int vDiffuse[] = { 0, 1, 2, 3, 4, 0};
		static const int vSpecular[] = { 5, 6, 7, 8, 9, 5};
		VertexShader[i] = VShader[vDiffuse[i]];
		VertexShaderSpecular[i] = VShader[vSpecular[i]];
	}

	int nDecl =  (m_caps.VertexShaderVersion < D3DVS_VERSION(1, 1)) ? 10 : 6;
	for (int i = 0; i < nDecl; i++) {
		m_pDevice->CreateVertexDeclaration(Decl[i], &VertexDecl[i]);
	}
	for (int i = 0; i < VT_END; i++) {
		static const int vDeclVS[] = { 0, 1, 2, 3, 4, 5 };
		static const int vDeclFixed[] = { 0, 6, 7, 8, 9, 5};
		VertexDeclVS[i] = VertexDecl[vDeclVS[i]];
		VertexDeclFixed[i] = VertexDecl[vDeclFixed[i]];
	}

	if ( m_pFontUI == NULL )
	{
		D3DXCreateFont( m_pDevice, 14, 0, FW_NORMAL, 0, false, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
			ANTIALIASED_QUALITY , DEFAULT_PITCH | FF_DONTCARE, TEXT("Arial"), &m_pFontUI );
	}

#ifndef	TERRAIN_EDITOR
	OnCreateShadow();
#endif
}

#ifdef _DEBUG
void XSystem::DrawAxis( D3DXVECTOR3* pWorld)
{
	if( m_pBox)
	{
		m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
		m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
		m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_DISABLE);
		m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
		const float scale = 100.0f;
		D3DXMATRIX m;

		// x
		D3DXMatrixScaling( &m, scale, 1, 1);
		m._41 = pWorld->x;
		m._42 = pWorld->y;
		m._43 = pWorld->z;
		m_pDevice->SetTransform( D3DTS_WORLD, &m);
		m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 255, 0, 0));
		m_pBox->DrawSubset( 0);

		// y
		D3DXMatrixScaling( &m, 1, scale, 1);
		m._41 = pWorld->x;
		m._42 = pWorld->y;
		m._43 = pWorld->z;
		m_pDevice->SetTransform( D3DTS_WORLD, &m);
		m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 0, 255, 0));
		m_pBox->DrawSubset( 0);


		// z
		D3DXMatrixScaling( &m, 1, 1, scale);
		m._41 = pWorld->x;
		m._42 = pWorld->y;
		m._43 = pWorld->z;
		m_pDevice->SetTransform( D3DTS_WORLD, &m);
		m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 255, 0, 0, 255));
		m_pBox->DrawSubset( 0);
	}
}
#endif

void	XSystem::DeleteDevice()
{
#ifndef	TERRAIN_EDITOR
	OnDestroyShadow();
#endif
	for (int i = 0; i < 10; i++) {
		SAFE_RELEASE(VShader[i]);
	}

	int nDecl =  (m_caps.VertexShaderVersion < D3DVS_VERSION(1, 1)) ? 10 : 6;
	for (int i = 0; i < nDecl; i++) {
		SAFE_RELEASE(VertexDecl[i]);
	}

#ifdef	_DEBUG
	if( m_pSample) {
		m_pSample->Release();
		m_pSample = 0;
	}

	SAFE_RELEASE( m_pBox);
#endif
	SAFE_RELEASE(m_pWhite);

	for ( ; ; ) {
		CLink	*pLink = m_linkCache.m_pNext;
		if (pLink == &m_linkCache)
			break;
		CResource *pResource = LINK_POINTER(pLink, CResource, m_linkCache);
		pLink->Remove();
		m_nCache--;
		pResource->Destroy();
	}
	m_linkCache.m_pNext = 0;

	Release();
	XSystem	system;
#ifdef	GAME
	system.FgAddTimer((FUNCTION) &XSystem::OnTimeout, 9000);
	Foreground.WaitMessage(&System, 0xfffffffe);
#endif
	ASSERT(XSystem::m_nResource == 0);
	system.FgCancelTimer();

	SysMessage.BgPostMessage((XMessage::FUNCTION) &XSysMessage::Terminate);
#ifndef	TERRAIN_EDITOR
	WaitForSingleObject(g_bg_thread, INFINITE);
	CloseHandle(g_bg_thread);
#endif

	DeleteObject(m_hFont);
	SAFE_RELEASE( m_pFontUI );
}

BOOL	XSystem::RestoreDevice()
{
	if (FAILED(m_pDevice->CreateVertexBuffer(VB_SIZE,
		D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0,
		D3DPOOL_DEFAULT, &m_pVB, 0)))
		return FALSE;

	if(m_caps.VertexShaderVersion < D3DVS_VERSION(1, 1)) {
		if (FAILED(m_pDevice->CreateVertexBuffer(VB_SIZE,
			D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY |  D3DUSAGE_SOFTWAREPROCESSING, 0,
			D3DPOOL_SYSTEMMEM, &m_pSW_VB, 0)))
			return FALSE;
	}

	if ( m_pFontUI == NULL )
	{
		D3DXCreateFont( m_pDevice, 14, 0, FW_NORMAL, 0, false, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
			ANTIALIASED_QUALITY , DEFAULT_PITCH | FF_DONTCARE, TEXT("Arial"), &m_pFontUI );
	}

#ifndef	TERRAIN_EDITOR
	OnResetShadow();
#endif

	XSystem::SetPath(0, "");
	m_pTexture_Decal = CTexture::Load("Data\\Effect\\Tex\\RenderDecal.DDS", CTexture::NO_MIPMAP);
	m_pTexture_Decal_SkillEX = CTexture::Load("Data\\Effect\\Tex\\RenderDecal.DDS", CTexture::NO_MIPMAP);
	m_pTexture_SimpleShadow = CTexture::Load("Data\\Effect\\Tex\\shadow.dds", CTexture::NO_MIPMAP);

#ifdef DEF_CANNONFLOORTEXTURE_KENSHIN_2006_02_09	//대포상태에서의 택스쳐
	m_pTexture_Decal_Cannon = CTexture::Load("Data\\Effect\\Tex\\RenderDecal_r.DDS", CTexture::NO_MIPMAP);
#endif


	return TRUE;
}

void	XSystem::InvalidateDevice()
{
#ifndef	TERRAIN_EDITOR
	OnLostShadow();
#endif
	SAFE_RELEASE(m_pVB);
	SAFE_RELEASE(m_pSW_VB);

	SAFE_RELEASE(m_pTexture_Decal);
	SAFE_RELEASE(m_pTexture_Decal_SkillEX);
	SAFE_RELEASE(m_pTexture_SimpleShadow);
#ifdef DEF_CANNONFLOORTEXTURE_KENSHIN_2006_02_09	//대포상태에서의 택스쳐
	SAFE_RELEASE(m_pTexture_Decal_Cannon);
#endif


	SAFE_RELEASE( m_pFontUI );

}

void	XSystem::ProcessMessage()
{
	Foreground.WaitMessage(0, 0);
}

unsigned	__stdcall XSystem::ThreadProc(void *)
{
	//SetThreadPriorityBoost(GetCurrentThread(), TRUE);
	//SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
	CoInitialize(NULL);
	Background.WaitMessage(&SysMessage, 0xfffffffe);
	CoUninitialize();
	return 0;
}

void	XSystem::ResetAllTextureLOD() 
{
#ifdef	_DEBUG
	int i = 0;
	for (CLink *pLink = XSystem::m_linkCache.m_pNext; pLink != &XSystem::m_linkCache; pLink = pLink->m_pNext) {
		CResource *pResource = LINK_POINTER(pLink, CResource, m_linkCache);
		TRACE("Cache: %d %s\n", i++, pResource->m_szName);
	}
#endif
	//quite bad search method...

	for( int i = 0 ; i < 256; ++i) {
		CLink *pTable = &g_hash[ i];
		for(CLink *pLink = pTable->m_pNext; pLink != pTable; pLink = pLink->m_pNext) {
			CResource *pResource = LINK_POINTER(pLink, CResource, m_link);
			pResource->ResetLOD();
		}
	}
}

//#ifdef DEF_CANNON_ANGLE_KENSHIN_2006_01_24  //대포 시스템
void XSystem::DrawColorLine(KGameSys::P3CVERTEX SData0, KGameSys::P3CVERTEX SData1)
{
	KGameSys::P3CVERTEX STest[2];
	STest[0] = SData0;
	STest[1] = SData1;

	m_pDevice->SetTransform(D3DTS_WORLD,  &XSystem::m_mIdentity);

	m_pDevice->SetFVF( D3DFVF_XYZ | D3DFVF_DIFFUSE );	
	m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
	m_pDevice->SetRenderState( D3DRS_TEXTUREFACTOR, SData0.vc );
	m_pDevice->DrawPrimitiveUP( D3DPT_LINELIST, 1, &STest, sizeof(KGameSys::P3CVERTEX) );
	m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
	m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_MODULATE );

}
//#endif

class XSystemInit 
{
public:
	XSystemInit();
};

static XSystemInit	XSystemInit;

XSystemInit::XSystemInit()
{
	XSystem::m_vPlaneWorld[XSystem::P_SHADOW_L] = D3DXPLANE(1, 0, 0, 0); 
	XSystem::m_vPlaneWorld[XSystem::P_SHADOW_R] = D3DXPLANE(-1, 0, 0, 0); 
	XSystem::m_vPlaneWorld[XSystem::P_SHADOW_B] = D3DXPLANE(0, 0, 1, 0); 
	XSystem::m_vPlaneWorld[XSystem::P_SHADOW_T] = D3DXPLANE(0, 0, -1, 0); 

	XSystem::m_fYaw = 0;
	XSystem::m_fPitch = 0;
	XSystem::m_fZoom  = 80;

	for (int i = 0; i < 256; i++) {
		g_hash[i].Initialize();
	}

	D3DXMatrixIdentity(&XSystem::m_mIdentity);
	memset(XSystem::m_szPaths, 0, sizeof( XSystem::m_szPaths));
	//SetPath( PATH_COUNT - 1, "Data\\Objects\\common\\tex\\");
	XSystem::SetPath( 1, "Data\\Objects\\common\\tex\\");
	XSystem::SetPath( 2, "Data\\Effect\\Tex\\");
	memset(m_ddsEndata, 0, sizeof(m_ddsEndata));
	wsprintf(m_ddsEndata, "DDS %c", 0x7c);

	OSVERSIONINFO	osvi;
	osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
	if (GetVersionEx(&osvi))
		XSystem::m_dwOSVersion = (osvi.dwMajorVersion << 8) + osvi.dwMinorVersion;


}

void CResource::Create(LPCSTR szName, DWORD dwFlags, int nHash)
{
	ASSERT(strlen(szName) <= XSystem::NAME_SIZE);
	strcpy(m_szName, szName);
	m_nHash = nHash;
	m_nRef = 1;
	m_dwFlags = dwFlags;
	m_pFunction = 0;
	m_link.PushFront(&g_hash[nHash & 255]);
	XSystem::AddRef();
}

void	CResource::OnFinalRelease()
{
	if ((m_dwFlags & NO_CACHE) || !XSystem::m_linkCache.m_pNext) {
		// caching is  disabled at CResource::DeleteDevice() 
		Destroy();
		return;
	}
	ASSERT(GetStatus() == OK);
	if (XSystem::m_nCache >= XSystem::CACHE_SIZE) {
		CLink *pLink = XSystem::m_linkCache.m_pNext;
		CResource *pResource = LINK_POINTER(pLink, CResource, m_linkCache);
		pLink->Remove();
		XSystem::m_nCache--;
		pResource->Destroy();
	}
	m_linkCache.PushBack(&XSystem::m_linkCache);
	XSystem::m_nCache++;
}


CResource* CResource::Wait()
{
	if (GetStatus() & XMessage::MASK) {
		WaitMessage();
	}
	if (GetStatus() != XMessage::OK) {
		Release();
		return 0;
	}
	return this;
}



void	CResource::Clear()
{
	if (m_link.Empty())
		return;
	m_link.Remove();
	m_link.Initialize();
	XSystem::Release();
}

void	CResourceFile::OnFail()
{
	m_file.Close();
	SetStatus(FAIL);
	m_xEventList.FireEvent();
	m_dwFlags |= NO_CACHE;
	Release();
}

void	CResourceFile::OnLoad()
{
	if (m_nRef == 1) {
		OnFail(); 
		return;
	}
	if (!OnCreate()) {
		m_file.Close();
		OnFail();
		return;
	}

	m_file.Close();
	SetStatus(OK);
	m_xEventList.FireEvent();
	Release();
}

void	CResourceFile::OnRead()
{
	if (!m_file.Open(m_szName)) {
		FgPostMessage((FUNCTION) &CResourceFile::OnFail);
		return;
	}
	if (m_nRef != 1)
		m_file.Touch();
	FgPostMessage((FUNCTION) &CResourceFile::OnLoad);
}

BOOL	CResourceFile::Create(LPCSTR szPath, DWORD dwFlags, DWORD nHash, DWORD dwPriority)
{
	CResource::Create(szPath, dwFlags, nHash);

	if (dwPriority) {
		AddRef();
		SetPriority(dwPriority);
		BgPostMessage((FUNCTION) &CResourceFile::OnRead);
		return TRUE;
	}

	if (!m_file.Open(szPath)) {
		OnFail();
		return FALSE;
	}
	if (!OnCreate()) {
		OnFail();
		return FALSE;
	}
	m_file.Close();
	return TRUE;
}

/**
*  텍스처를 로드 하는 함수
* \date 2008-05-15
* \author oen
* \param szName 텍스처 순수 파일명
* \param dwFlags 디코드 유무 볼륨 등의 설정 상수
* \param dwPriority ?
* \param width_ 생성 텍스처 넓이
* \param height_ 생성 텍스처 높이
* \return 생성 텍스처 주소
*/
CTexture *CTexture::Load(LPCSTR szName, DWORD dwFlags, DWORD dwPriority)
{
	//new entry for the container
	//try to create the texture
	CTexture *pTexture;
	char szPath[MAX_PATH];

	int nHash;

	for( int order = 0; ; ++order)
	{
		if (order == XSystem::PATH_COUNT)
		{
			strcpy(szPath, "Data\\Objects\\Common\\Tex\\notexture.bmp");
			dwFlags &= ~DECODE;
			break;
		}

		dwFlags &= ~DECODE;
		int n = wsprintf(szPath, "%s%s", XSystem::GetPath(order), szName);
		ASSERT(n > 4);

#if	defined(_DEBUG) || !defined(_SOCKET_TEST)
        // 던전 용 맵만 특별히 bmp 가 있는지 조사해 본다.
        // 어쩔 수 없다. dds 와 bmp를 지원해야 하지만 게임내에서 텍스처로 bmp 를 쓸 수 도 있는 것들이 있으므로
        // 던전에서 쓰는 라이트맵은 bmp 지만 dds 로 이름을 바꿔서 하도록 되어 있다.
        if (stricmp(szPath, "map\\"))
        {
            std::string strOri = szPath;
            strcpy(szPath+n-4, ".bmp");
            if (GetFileAttributes(szPath) != INVALID_FILE_ATTRIBUTES)
                break;

            strcpy( szPath, strOri.c_str() );
        }

        if (stricmp(szPath+n-4, ".dds") == 0 && GetFileAttributes(szPath) != INVALID_FILE_ATTRIBUTES)
			break;
#endif

		if (stricmp(szPath+n-4, ".GTX") == 0)
		{
			dwFlags |= DECODE;
		}
		else if (stricmp(szPath+n-4, ".DDS") == 0)
		{
			strcpy(szPath+n-4, ".GTX");
			dwFlags |= DECODE;
		}
		if (GetFileAttributes(szPath) != INVALID_FILE_ATTRIBUTES)
			break;
	}

	// 텍스처 로그
	// 텍스처가 없을 때 텍스처 이름을 알고 싶다면 여기에 break point를 지정하고 텍스처 이름을 알아내라
	// 실제 읽을 텍스처 이름은 szName 이며 최종적으로 읽을 텍스처 이름은 szPath 이다.
	// 실제 텍스처가 없을 때 notexture 텍스처를 읽으므로 notexture이 읽을 텍스처 이름이 아님을 유의하라.
	// 아래의 주석을 열어서 없는 텍스처를 알아낼 때 사용하도록.
	//std::string temp = szPath;
	//if (std::string::npos != temp.find("notexture.bmp"))
	//{
	//    int error = 0;
	//}

	nHash = XSystem::GetHash(szPath);
	if ((pTexture= (CTexture *) XSystem::Find(szPath, dwFlags, nHash)) != 0)
	{
		if (dwPriority)
		{
			pTexture->CTexture::RaisePriority(dwPriority);
			return pTexture;
		}
		return (CTexture *) pTexture->Wait();
	}

	pTexture = XConstruct<CTexture>();


	if (!pTexture->Create(szPath, dwFlags, nHash, dwPriority)) {
		return 0;
	}
	return pTexture;
}

CTexture *CTexture::LoadFullPath( LPCSTR szPath, DWORD dwFlags )
{
	CTexture *pTexture;
	int nHash;
	dwFlags &= ~DECODE;

	nHash = XSystem::GetHash(szPath);
	if ( ( pTexture= (CTexture*) XSystem::Find(szPath, dwFlags, nHash ) ) != 0 )
	{

		return (CTexture *) pTexture->Wait();
	}

	pTexture = XConstruct<CTexture>();



	if ( !pTexture->Create(szPath, dwFlags, nHash, 0 ) )
	{
		return NULL;
	}

	return pTexture;
}

void CTexture::Destroy()
{
	if (m_pTexture)
	{
		m_pTexture->Release();
		m_pTexture = 0;
	}
	CResource::Clear();
	XDestruct(this);
}

void CTexture::ResetLOD()
{
#if !defined( MODELVIEW)
	if( m_pTexture && !(m_dwFlags & NO_MIPMAP))
	{
		int nLevelCount = m_pTexture->GetLevelCount() - 1;
		minimize(nLevelCount, KSetting::op.m_nTextureLOD);
		m_pTexture->SetLOD(nLevelCount);
	}
#endif
}

#if 0
void	CTexture::OnRead()
{
	if (!m_file.Open(m_szName)) {
		FgPostMessage((FUNCTION) &CResourceFile::OnFail);
		return;
	}
	if (m_nRef != 1)
		m_file.Touch();
	FgPostMessage((FUNCTION) &CResourceFile::OnLoad);
}

void	CTexture::OnLoad()
{
	if (m_nRef == 1) {
		OnFail(); 
		return;
	}
	if (!CreateTexture(m_file.m_pViewBegin, m_file.GetLength())) {
		m_file.Close();
		OnFail();
		return;
	}
	m_file.Close();
	ResetLOD();
	SetStatus(OK);
	m_xEventList.FireEvent();
	Release();
}

void	CTexture::OnFail()
{
	SetStatus(FAIL);
	m_xEventList.FireEvent();
	m_dwFlags |= NO_CACHE;
	Release();
}
#endif

BOOL	CTexture::OnCreate()
{
	if (!CreateTexture(m_file.m_pViewBegin, m_file.GetLength()))
		return FALSE;
	ResetLOD();
	return TRUE;
}

void	CTexture::SetWCoord(float fWCoord)
{
	if (m_dwFlags & CTexture::SW_VOLUME) {
		fWCoord = fWCoord * m_nDepth - 0.5f;
		int nSlice;
		float fQuotient = floorf(fWCoord);
		float fRemainder;
		nSlice = (int) fQuotient;
		if (nSlice < 0) {
			nSlice = 0;
			fRemainder = 0;
		}
		else if (nSlice >= m_nDepth - 1) {
			nSlice = m_nDepth - 2;
			fQuotient = (float) nSlice;
			fRemainder = 1.0f;
		}
		else {
			fRemainder = fWCoord - fQuotient;
		}
		XSystem::m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_COLORVALUE(0, 0, 0, fRemainder));
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 0 );
		XSystem::m_pDevice->SetTexture(1, m_pTexture);

		D3DXMATRIXA16 mat(
			1.0f / m_nDepth, 0, 0, 0,
			0, 1, 0, 0,
			fQuotient / m_nDepth, 0, 0, 0,
			0, 0, 0, 0);
		XSystem::m_pDevice->SetTransform(D3DTS_TEXTURE0, &mat);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
		mat._31 += mat._11;
		XSystem::m_pDevice->SetTransform(D3DTS_TEXTURE1, &mat);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);

		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_BLENDFACTORALPHA);
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_CURRENT);
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_BLENDFACTORALPHA);
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
		XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_COLORARG2, D3DTA_CURRENT);
		XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
		XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
		XSystem::m_pDevice->SetTextureStageState(3, D3DTSS_COLOROP,   D3DTOP_DISABLE );

		XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_ADDRESSU,  D3DTADDRESS_WRAP);
		XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_ADDRESSV,  D3DTADDRESS_WRAP);

	}
	else {
		ASSERT(m_dwFlags & CTexture::HW_VOLUME);
		D3DXMATRIXA16 mat(
			1, 0, 0, 0,
			0, 1, 0, 0,
			0, 0, fWCoord, 0,
			0, 0, 0, 0);
		XSystem::m_pDevice->SetTransform(D3DTS_TEXTURE0, &mat);
		XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSW,  D3DTADDRESS_CLAMP);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3 );
	}
}

void	CTexture::ResetWCoord()
{
	if (m_dwFlags & CTexture::SW_VOLUME) {
		XSystem::m_pDevice->SetTexture(1, 0);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);

		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE );
		XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
	}
	else {
		ASSERT(m_dwFlags & CTexture::HW_VOLUME);
		XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	}
}

BOOL	CTexture::CreateTexture(LPCVOID pSrcData, UINT nSrcDataSize)
{
	IDirect3DTexture9 *pTexture;

	if( (m_dwFlags & (CTexture::DECODE | CTexture::VOLUME)) == 0 )
	{
		// 메모리내의 파일로부터 텍스처를 생성 한다.
		if (
			FAILED(D3DXCreateTextureFromFileInMemoryEx(
			XSystem::m_pDevice,
			pSrcData,
			nSrcDataSize,
			D3DX_DEFAULT,
			D3DX_DEFAULT,
			(m_dwFlags & CTexture::NO_MIPMAP) ? 1 : 0,
			0,
			(m_dwFlags & CTexture::NOISEBUMP) ? D3DFMT_V8U8 : D3DFMT_UNKNOWN, 
			D3DPOOL_MANAGED,
			D3DX_DEFAULT,
			D3DX_DEFAULT,
			0,
			NULL,
			NULL,
			&pTexture
			))
			)
		{
			return FALSE;
		}

		m_pTexture = pTexture;

		return TRUE;
	}

	UINT nMipLevels = (m_dwFlags & CTexture::NO_MIPMAP) ? 1 : 0;

	char *pSrc = (char *) pSrcData + sizeof(DWORD);

	DDS_HEADER header = *(DDS_HEADER *) pSrc;	

	DWORD	nDepth;
	DWORD	nMipMap;

	HRESULT hr;

	if( m_dwFlags & CTexture::DECODE )
	{
		Decode(4, (BYTE *) &header + 4, 0x40);
	}

	// 파일이 밉맵을 포함하고 있는 경우는, DDSCAPS_MIPMAP 를 설정할 필요가 있다.
	nMipMap = (header.dwHeaderFlags & DDS_HEADER_FLAGS_MIPMAP) ? header.dwMipMapCount : 1;

	if (m_dwFlags & CTexture::VOLUME)
	{
		ASSERT(header.dwCubemapFlags & DDS_FLAGS_VOLUME);

		nDepth = header.dwDepth;
		m_nDepth = nDepth;

		if( XSystem::m_caps.TextureCaps & D3DPTEXTURECAPS_VOLUMEMAP )
		{
			m_dwFlags |= CTexture::HW_VOLUME;

			if( !(m_dwFlags & CTexture::DECODE) )
			{
				// 파일을 기본으로 해 볼륨 텍스처를 생성 한다.
				if( FAILED(D3DXCreateVolumeTextureFromFileInMemoryEx(
					XSystem::m_pDevice,
					pSrcData,
					nSrcDataSize, 
					D3DX_DEFAULT,
					D3DX_DEFAULT,
					D3DX_DEFAULT,
					(m_dwFlags & CTexture::NO_MIPMAP) ? 1 : 0,
					0,
					D3DFMT_UNKNOWN,
					D3DPOOL_MANAGED,
					D3DX_DEFAULT,
					D3DX_DEFAULT,
					0,
					NULL,
					NULL, 
					(LPDIRECT3DVOLUMETEXTURE9 *) &pTexture)) )
				{
					return FALSE;
				}

				m_pTexture = pTexture;

				return TRUE;
			}
		}
		else
		{
			m_dwFlags |= CTexture::SW_VOLUME;
			nMipMap = 1;
		}
	}
	else
	{
		ASSERT(!(header.dwCubemapFlags & (DDS_CUBEMAP_ALLFACES | DDS_FLAGS_VOLUME)));

		nDepth = 1;
	}

	pSrc += sizeof(DDS_HEADER);


	D3DFORMAT nSrcFormat;

	// DDS_ALPHAPIXELS 0x00000001
	// DDS_FOURCC 0x00000004
	// DDS_RGB 0x00000040

	if( header.ddspf.dwFlags & DDS_FOURCC ) 
		nSrcFormat = (D3DFORMAT) header.ddspf.dwFourCC;
	else
	{
		ASSERT(header.ddspf.dwFlags & DDS_RGB);

		if( header.ddspf.dwRGBBitCount == 32 )
		{
			ASSERT(memcmp(&header.ddspf, &DDSPF_A8R8G8B8, sizeof(DDS_PIXELFORMAT)) == 0);
			nSrcFormat = D3DFMT_A8R8G8B8;
		}
		else if( header.ddspf.dwRGBBitCount == 24 )
		{
			ASSERT(memcmp(&header.ddspf, &DDSPF_R8G8B8, sizeof(DDS_PIXELFORMAT)) == 0);
			nSrcFormat = D3DFMT_R8G8B8;
		}
		else
		{
			//ASSERT(header.ddspf.dwRGBBitCount == 16);
			if( header.ddspf.dwRBitMask == 0x7c00 )
			{
				ASSERT(memcmp(&header.ddspf, &DDSPF_A1R5G5B5, sizeof(DDS_PIXELFORMAT)) == 0);
				nSrcFormat = D3DFMT_A1R5G5B5;
			}
			else if( header.ddspf.dwRBitMask == 0x0f00 )
			{
				ASSERT(memcmp(&header.ddspf, &DDSPF_A4R4G4B4, sizeof(DDS_PIXELFORMAT)) == 0);
				nSrcFormat = D3DFMT_A4R4G4B4;
			}
			else
			{
				//ASSERT(header.ddspf.dwRBitMask == 0xf800);
				ASSERT(memcmp(&header.ddspf, &DDSPF_R5G6B5, sizeof(DDS_PIXELFORMAT)) == 0);
				nSrcFormat = D3DFMT_R5G6B5;
			}
		}
	}

	if( m_dwFlags & CTexture::HW_VOLUME )
	{
		ASSERT(header.dwCubemapFlags & DDS_FLAGS_VOLUME);

		nDepth = header.dwDepth;
		DWORD nWidth = header.dwWidth;
		DWORD nHeight = header.dwHeight;
		DWORD nMipMapCount = nMipMap - 1;

		IDirect3DVolumeTexture9 *pTexture;

		// 필요에 따라서 호출해 파라미터를 조정해, 빈 볼륨 텍스처를 생성 한다.
		hr = D3DXCreateVolumeTexture(XSystem::m_pDevice, nWidth, nHeight, nDepth, nMipLevels, 0,
			(D3DFORMAT) nSrcFormat, D3DPOOL_MANAGED, &pTexture);

		if( FAILED(hr) )
		{
			return FALSE;
		}

		UINT nLevelCount = pTexture->GetLevelCount();

		for( UINT nLevel = 0; nLevel < nLevelCount; nLevel++ )
		{
			IDirect3DVolume9 *pVolume;

			// 지정된 볼륨 텍스처의 레벨을 얻어온다.
			pTexture->GetVolumeLevel(nLevel, &pVolume);
			D3DVOLUME_DESC desc;
			pVolume->GetDesc(&desc);

			UINT nRowPitch;
			UINT nSlicePitch;
			UINT nBytes;

			for( ; ; )
			{
				if( header.ddspf.dwFlags & DDS_FOURCC )
				{
					nRowPitch = (nSrcFormat == D3DFMT_DXT1) ? ((nWidth+3)/4) * 8 : ((nWidth+3)/4) * 16;
					nSlicePitch = nRowPitch * ((nHeight+3)/4); 
				}
				else
				{
					nRowPitch = header.ddspf.dwRGBBitCount/8 * nWidth;
					nSlicePitch = nRowPitch * nHeight;
				}

				nBytes = nSlicePitch * nDepth;

				if( nMipMapCount <= 0 )
					break;

				if( !(desc.Width * 2 <= nWidth && desc.Height * 2 <= nHeight && desc.Depth * 2 <= nDepth) )
					break;

				pSrc += nBytes;

				nWidth = (nWidth + 1)/ 2;
				nHeight = (nHeight + 1)/ 2;
				nDepth = (nDepth + 1)/2;

				nMipMapCount--;
			}

			D3DBOX box = { 0, 0, nWidth, nHeight, 0, nDepth };

			// 메모리로부터 볼륨을 로드한다.
			hr = D3DXLoadVolumeFromMemory(pVolume, NULL, NULL, pSrc, nSrcFormat, nRowPitch, nSlicePitch,
				NULL, &box, 
				(desc.Width == nWidth && desc.Height == nHeight && desc.Depth == nDepth) ? 
D3DX_FILTER_NONE : D3DX_FILTER_LINEAR, 
				   0);

			ASSERT(SUCCEEDED(hr));

			pVolume->Release();

			if( nMipMapCount == 0 && nLevel == 0 && nLevelCount > 1 )
			{
				// 텍스처의 밉맵 레벨을 필터링 한다.
				hr = D3DXFilterTexture(pTexture, NULL, 0, D3DX_FILTER_BOX);
				ASSERT(SUCCEEDED(hr));

				break;
			}

			if( nMipMapCount > 0 )
			{
				pSrc += nBytes;
				nWidth = (nWidth + 1)/ 2;
				nHeight = (nHeight + 1)/ 2;
				nDepth = (nDepth + 1)/2;
				nMipMapCount--;
			}
		}

		m_pTexture = (IDirect3DTexture9 *) pTexture;

		return TRUE;
	}

	// 필요에 따라서 호출해 파라미터를 조정해 텍스처를 생성 한다.
	hr = D3DXCreateTexture(
		XSystem::m_pDevice,
		header.dwWidth * nDepth,
		header.dwHeight,
		nMipLevels,
		0,
		(D3DFORMAT) nSrcFormat,
		D3DPOOL_MANAGED,
		&pTexture);

	if( FAILED(hr) )
	{
		return FALSE;
	}

	UINT nLevelCount = pTexture->GetLevelCount();
	char *pOldSrc = pSrc;

	for( UINT nSlice = 0; nSlice < nDepth; nSlice++ )
	{
		DWORD nWidth = header.dwWidth;
		DWORD nHeight = header.dwHeight;
		DWORD nMipMapCount = nMipMap - 1;

		pSrc = pOldSrc;

		for( UINT nLevel = 0; nLevel < nLevelCount; nLevel++ )
		{
			IDirect3DSurface9 *pSurface;

			// 표면 인터페이스는 텍스쳐로부터 GetSurfaceLevel 메소드를 호출해서 얻어온다.
			// nLevel : 원하는 표면의 밉맵레벨. 최사위 레벨만을 사용하려면(가장 세밀한 것) 즉, 밉맵을 아예 사용하지 않으려면 이것을 0으로 설정.
			pTexture->GetSurfaceLevel(nLevel, &pSurface);

			D3DSURFACE_DESC desc;
			pSurface->GetDesc(&desc);

			UINT nSrcPitch;
			UINT nBytes;

			CRect rtDest((nSlice * desc.Width)/nDepth, 0, ((nSlice+1) * desc.Width)/nDepth, desc.Height);
			DWORD nDestWidth = rtDest.Width();

			for( ; ; )
			{
				// 보통, DDS 파일은 RGB 및 FOURCC 포맷의 어느 쪽인가에 한정된다.
				// 일반적으로, 그 외의 포맷은 지원하지 않는다.
				// 확실히 지원 되도록(듯이) 하려면 ,
				// RGB 포맷은 A8R8G8B8, A1R5G5B5, A4R4G4B4, R8G8B8, R5G6B5 로 한정해,
				// FOURCC 포맷은 DXT1, DXT2, DXT3, DXT4, 및 DXT5 로 한정한다.
				// 고도의 리더에서는, 가능한 경우는 그 외의 포맷도 처리된다.

				// DDS_ALPHAPIXELS 0x00000001
				// DDS_FOURCC 0x00000004
				// DDS_RGB 0x00000040

				if( header.ddspf.dwFlags & DDS_FOURCC )
				{
					// 압축한 DXTn 포맷의 경우, 각 밉맵 레벨 이미지의 사이즈는 전의 이미지의 사이즈의 4 분의 1 이며,
					// 최소 값은 8 (DXT1) 또는 16 (DXT2-5) 바이트 (이것은 정방형 텍스처에만 해당)이다.
					// 예를 들어, DXT1 라고 하는 픽셀 포맷으로, 모든 밉맵 레벨을 가지는, 256 × 256 의 메인 이미지에는, 다음의 것이 포함된다.
					// 밉맵을 생성 하면, 보통은 1 × 1 까지의 모든 레벨이 생성 된다. 툴에 따라서는, 부분적인 밉맵 체인을 지원 하고 있지 않는 경우가 있다.
					// 정방형 이외의 텍스처의 압축하고 있지 않는 사이즈 DXTn 를 계산하는 경우는, 각 밉맵 레벨에 대해 다음 공식을 사용한다.
					// max(1,width ÷ 4) x max(1,height ÷ 4) x 8 (DXT1) or 16 (DXT2-5)
					// DXT1 라고 하는 픽셀 포맷으로, 모든 밉맵 레벨을 가지는, 256 × 64 의 메인 이미지에는, 다음의 것이 들어간다.

					nSrcPitch = (nSrcFormat == D3DFMT_DXT1) ? ((nWidth+3)/4) * 8 : ((nWidth+3)/4) * 16;
					nBytes = nSrcPitch * ((nHeight+3)/4); 
				}
				else
				{
					nSrcPitch = header.ddspf.dwRGBBitCount/8 * nWidth;
					nBytes = nSrcPitch * nHeight;
				}

				if( nMipMapCount <= 0 )
					break;

				if( !(nDestWidth * 2 <= nWidth && desc.Height * 2 <= nHeight) )
					break;

				pSrc += nBytes;

				nWidth = (nWidth + 1)/ 2;
				nHeight = (nHeight + 1)/ 2;

				nMipMapCount--;
			}

			if( nDestWidth != 0 )
			{
				DWORD filter;

				if( nDestWidth == nWidth && desc.Height == nHeight )
					filter = D3DX_FILTER_NONE;
				else if( nDestWidth * 2 == nWidth && desc.Height * 2 == nHeight )
					filter = D3DX_FILTER_BOX;
				else if( nDestWidth * 2 <= nWidth && desc.Height * 2 <= nHeight )
					filter = D3DX_FILTER_LINEAR;
				else
					filter = D3DX_DEFAULT;

				// 메모리로부터 표면을 로드한다.
				hr = D3DXLoadSurfaceFromMemory(
					pSurface,
					NULL,
					&rtDest,
					pSrc,
					nSrcFormat,
					nSrcPitch,
					NULL,
					&CRect(0, 0, nWidth, nHeight),
					filter,
					0);

				ASSERT(SUCCEEDED(hr));
			}

			pSurface->Release();

			if( nMipMapCount == 0 && nLevel == 0 && nLevelCount > 1 && nDepth == 1 )
			{
				// 텍스처의 밉맵 레벨을 필터링 한다.
				hr = D3DXFilterTexture(pTexture, NULL, 0, D3DX_FILTER_BOX);
				ASSERT(SUCCEEDED(hr));

				break;
			}

			if (nMipMapCount > 0)
			{
				pSrc += nBytes;

				nWidth = (nWidth + 1)/ 2;
				nHeight = (nHeight + 1)/ 2;

				nMipMapCount--;
			}
		}
	}

	m_pTexture = pTexture;

	return TRUE;

#if 0
	char *buffer = (char *) _alloca(nSrcDataSize); 
	memcpy(buffer, pSrcData, nSrcDataSize);
	strncpy(buffer, m_ddsEndata, 8);
	Decode( 4, ( BYTE*)(buffer+8), 0x40);
	hr = D3DXCreateTextureFromFileInMemoryEx(XSystem::m_pDevice, buffer, nSrcDataSize, D3DX_DEFAULT, D3DX_DEFAULT, 
		nMipLevels, 0,
		D3DFMT_UNKNOWN,	D3DPOOL_MANAGED, D3DX_DEFAULT, D3DX_DEFAULT, 0, NULL, NULL, &pTexture);
	ASSERT(SUCCEEDED(hr));
	m_pTexture = pTexture;
	return TRUE;
#endif
}

CEffectFile *CEffectFile::Load(LPCSTR szName, DWORD dwFlags, DWORD dwPriority)
{
	//new entry for the container
	//try to create the texture
	CEffectFile *pEffectFile;
	char szPath[MAX_PATH];

	int nHash;
#ifdef	_DEBUG
	wsprintf(szPath, "SCRIPT\\%s.fx", szName);
	if (GetFileAttributes(szPath) != INVALID_FILE_ATTRIBUTES) 
		; // dwFlags |= F_DEBUG;
	else
#endif
	{
		wsprintf(szPath, "SCRIPT\\%s.fxo", szName);
	}
	nHash = XSystem::GetHash(szPath);
	if ((pEffectFile= (CEffectFile *) XSystem::Find(szPath, dwFlags, nHash)) != 0) {
		if (dwPriority) {
			pEffectFile->CEffectFile::RaisePriority(dwPriority);
			return pEffectFile;
		}
		return (CEffectFile *) pEffectFile->Wait();
	}
	pEffectFile = new CEffectFile;
	if (!pEffectFile->Create(szPath, dwFlags, nHash, dwPriority)) {
		return 0;
	}
	return pEffectFile;
}

BOOL	CEffectFile::OnCreate()
{
	ID3DXEffect *pEffect;

	DWORD dwShaderFlags = 0; // = D3DXFX_NOT_CLONEABLE;
#ifdef DEBUG_VS
	//    dwShaderFlags |= D3DXSHADER_FORCE_VS_SOFTWARE_NOOPT;
	dwShaderFlags = D3DXSHADER_DEBUG | D3DXSHADER_SKIPOPTIMIZATION;
#endif
#ifdef DEBUG_PS
	dwShaderFlags |= D3DXSHADER_FORCE_PS_SOFTWARE_NOOPT;
#endif

	HRESULT hr = D3DXCreateEffect(XSystem::m_pDevice, m_file.m_pViewBegin, m_file.GetLength(), 0, 0,
		dwShaderFlags, 0, &pEffect, 0);

	ASSERT(SUCCEEDED(hr));
	m_pEffect = pEffect;
	return TRUE;
}

void	CEffectFile::Destroy()
{
	SAFE_RELEASE(m_pEffect);
	CResource::Clear();
	delete this;
}