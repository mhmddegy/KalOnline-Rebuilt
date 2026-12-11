#include "StdAfx.h"
#include "XSound.h"
#include "XFile.h"
#include "lisp.h"
#include "kgamesys.h"
#include "KGameSysex.h"

#define STREAMING_SECOND	1

bool operator == (const WAVEFORMATEX& left, const WAVEFORMATEX& right)
{
	if((left.nAvgBytesPerSec == right.nAvgBytesPerSec) &&
		(left.nBlockAlign == right.nBlockAlign) &&
		(left.nChannels == right.nChannels) &&
		(left.nSamplesPerSec == right.nSamplesPerSec) &&
		(left.wBitsPerSample == right.wBitsPerSample) &&
		(left.wFormatTag == right.wFormatTag) &&
		(left.cbSize == right.cbSize))
		return true;
	return false;
}

bool operator == (const DSBUFFERDESC& left, const DSBUFFERDESC& right)
{
	if((left.dwBufferBytes == right.dwBufferBytes) &&
		(left.dwFlags == right.dwFlags) &&
		(*left.lpwfxFormat == *right.lpwfxFormat))
		return true;
	return false;
}

LPDIRECTSOUND8 XSoundSystem::m_pDirectSound;
DSCAPS	XSoundSystem::m_dscaps;
LPDIRECTSOUNDBUFFER XSoundSystem::m_pPrimaryBuffer;
LPDIRECTSOUND3DLISTENER8	XSoundSystem::m_pListener;
BOOL	XSoundSystem::m_bSoftware;

BOOL	XSoundSystem::m_bSound3D;

XSound	*XSoundSystem::m_pMusic;
CLink	XSoundSystem::m_linkStream;
D3DXVECTOR3	XSoundSystem::m_vPosition;
D3DXVECTOR2	XSoundSystem::m_vOrientation;
HWND	XSoundSystem::m_hWnd;
CLink	XSoundSystem::m_linkPlay;
CLink	XSoundSystem::m_linkStop;
int		XSoundSystem::m_nBuffer;
int		XSoundSystem::m_nMaxSound;
int		XSoundSystem::m_nMaxBuffer;
int		XSoundSystem::m_nBgmVolume;
int		XSoundSystem::m_nEffectVolume;
DWORD	XSoundSystem::m_dwSetProperty;
char	XSoundSystem::m_szMusicName[MAX_PATH];

static XSoundSystem	TimerSystem;
static XSoundSystem SetPropertySystem;
static XSoundSystem PlayMusicSystem;

class XSoundPtr
{
public:
	typedef	std::vector<XSoundPtr> XSoundPtrVector;
	typedef XSoundPtrVector::iterator iterator;
	typedef	std::pair<iterator, iterator> iterator_pair;

	XSound *m_pSound;

	XSoundPtr(XSound *pSound) : m_pSound(pSound) {}
	int operator - (XSound *pSound) const 
	{ 
		int nCmp;
		if ((nCmp = stricmp(m_pSound->m_szPath, pSound->m_szPath)) != 0)
			return nCmp;
		return (WORD) m_pSound->m_dwFlags - (WORD) pSound->m_dwFlags;
	}
};

static XSoundPtr::XSoundPtrVector	SoundMap;

struct XSoundTable
{
	enum { VOLUME = 1, MIN_DISTANCE = 2, MAX_DISTANCE = 4};
	std::string m_strName;
	DWORD	m_dwBits;
	DWORD	m_dwMask;
	DWORD	m_dwFlags;
	LONG	m_nVolume;
	float	m_fMinDistance;
	float	m_fMaxDistance;

	int		operator - (const char *str) const { return stricmp(m_strName.c_str(), str); }
	BOOL	Init(lisp::var param);
	
	typedef	std::vector<XSoundTable> TableVector;
	static TableVector	Table;
};

XSoundTable::TableVector XSoundTable::Table;

BOOL	XSoundTable::Init(lisp::var param)
{
	m_strName = (LPCSTR) param.pop();
	m_dwBits = 0;
	m_dwMask = ~0;
	m_dwFlags = 0;
	for ( ; !param.null(); ) {
		lisp::var arg = param.pop();
		LPCSTR name = arg.pop();
		if (stricmp(name, "3D") == 0) {
			m_dwMask &= ~XSound::SOUND3D;
			m_dwFlags |= XSound::SOUND3D;
		}
		else if (stricmp(name, "loop") == 0) {
			m_dwMask &= ~XSound::LOOPING;
			m_dwFlags |= XSound::LOOPING;
		}
		else if (stricmp(name, "volume") == 0) {
			m_dwBits |= VOLUME;
			m_nVolume = (int) arg.pop();
		}
		else if (stricmp(name, "MinDistance") == 0) {
			m_dwBits |= MIN_DISTANCE;
			m_fMinDistance = (float) arg.pop();
		}
		else if (stricmp(name, "MaxDistance") == 0) {
			m_dwBits |= MAX_DISTANCE;
			m_fMaxDistance = (float) arg.pop();
		}
		else {
			TRACE("Unknown param name '%s'\n", name);
			BREAK();
			return FALSE;
		}
	}
	return TRUE;
}


BOOL	XCreateSound(lisp::var param)
{
	XSoundTable table;
	LPCSTR szName = (LPCSTR) param.get(0);
	std::pair<XSoundTable::TableVector::iterator, XSoundTable::TableVector::iterator> range = 
		::equal_range(XSoundTable::Table.begin(), XSoundTable::Table.end(), szName);
	if (range.first != range.second) {
		TRACE("Error Same Model exist object.txt -> %s\n", szName);
		ASSERT(0 && "Error Same Model exist object.txt");
		return TRUE;
	}
	if (!table.Init(param))
		return FALSE;
	XSoundTable::Table.insert(range.first, table);
	return TRUE;
}

BOOL XSoundSystem::Initialize(HWND hWnd)
{
	m_hWnd = hWnd;
	m_pDirectSound = 0;
	m_pMusic = 0;
	if (KSetting::op.m_nBgmVolume == 0 && KSetting::op.m_nEffectVolume == 0)
	{
		return FALSE;
	}

	m_bSound3D = (KSetting::op.m_nSoundType == 0) ? TRUE : FALSE;

	if (KSetting::op.m_nBgmVolume)
		m_nBgmVolume = (5 - KSetting::op.m_nBgmVolume) * -1000; //(int)(1000.0 * log10( KSetting::op.m_nBgmVolume * 0.2));
	else
		m_nBgmVolume = DSBVOLUME_MIN;
	if (KSetting::op.m_nEffectVolume)
		m_nEffectVolume = (5 - KSetting::op.m_nEffectVolume) * -1000; //(int)(1000.0 * log10( KSetting::op.m_nEffectVolume * 0.2));
	else
		m_nEffectVolume = DSBVOLUME_MIN;
	
	m_vPosition = D3DXVECTOR3(0, 0, 0);
	m_vOrientation = D3DXVECTOR2(0, 1);
	m_dwSetProperty = 0;

	if (!OnInitialize())
		return FALSE;
	PauseMusic();

	return TRUE;
}

BOOL	XSoundSystem::OnInitialize()
{
	m_linkStream.Initialize();
	m_linkPlay.Initialize();
	m_linkStop.Initialize();

	if (FAILED(DirectSoundCreate8(NULL, &m_pDirectSound, 0))) {
		m_pDirectSound = 0;
		goto fail;
	}
	if (FAILED(m_pDirectSound->SetCooperativeLevel(m_hWnd, DSSCL_PRIORITY)))
		goto fail;
	m_dscaps.dwSize = sizeof(DSCAPS);
	if (FAILED(m_pDirectSound->GetCaps(&m_dscaps)))
		goto fail;
	m_bSoftware = (m_dscaps.dwFreeHwMixingStreamingBuffers < PLAY_BUFFER);
	m_nMaxBuffer = HW_BUFFER;
	m_nMaxSound = PLAY_BUFFER;
	m_nBuffer = 0;

    // Get the primary buffer 
    DSBUFFERDESC dsbd;
    ZeroMemory( &dsbd, sizeof(DSBUFFERDESC) );
    dsbd.dwSize        = sizeof(DSBUFFERDESC);
    dsbd.dwFlags       = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
       
    if( FAILED(m_pDirectSound->CreateSoundBuffer( &dsbd, &m_pPrimaryBuffer, NULL ) ) )
        goto fail;
	if (FAILED(m_pPrimaryBuffer->QueryInterface(IID_IDirectSound3DListener8, (void**)&m_pListener)))
		goto fail;

    WAVEFORMATEX wfx;
    ZeroMemory( &wfx, sizeof(WAVEFORMATEX) ); 
    wfx.wFormatTag      = (WORD) WAVE_FORMAT_PCM; 
    wfx.nChannels       = (WORD) 2; 
    wfx.nSamplesPerSec  = (DWORD) 44100; 
    wfx.wBitsPerSample  = (WORD) 16; 
    wfx.nBlockAlign     = (WORD) (wfx.wBitsPerSample / 8 * wfx.nChannels);
    wfx.nAvgBytesPerSec = (DWORD) (wfx.nSamplesPerSec * wfx.nBlockAlign);

    if( FAILED(m_pPrimaryBuffer->SetFormat(&wfx) ) )
        goto fail;

	//m_pListener->SetDistanceFactor(10000.0f, DS3D_DEFERRED);
	//m_pListener->SetRolloffFactor(1.0f, DS3D_DEFERRED);
	//m_pListener->CommitDeferredSettings();
	return TRUE;
fail:
	OnTerminate();
	return FALSE;
}

void	XSoundSystem::Terminate()
{
	if (!m_pDirectSound)
		return;

	PlayMusicSystem.WaitMessage();

	if (m_pMusic)
	{
		m_pMusic->Destroy();
		m_pMusic = 0;
	}
	OnTerminate();
}

void	XSoundSystem::OnTerminate()
{
	for ( ; ; )
	{
		if (SoundMap.empty())
			break;
		XSound *pSound = SoundMap.front().m_pSound;

		if ( pSound != NULL )
		{
			pSound->Unload();
			if (pSound->m_dwFlags & XSound::AUTO_DESTROY)
				CMemoryPool<sizeof(XSound)>::Free(pSound);
		}
	}

	TimerSystem.FgCancelTimer();
	SetPropertySystem.FgCancelTimer();
	SAFE_RELEASE(m_pListener);
	SAFE_RELEASE(m_pPrimaryBuffer);
	SAFE_RELEASE(m_pDirectSound);
}

void	XSoundSystem::OnSetProperty()
{
	if (m_dwSetProperty & SET_POSITION) {
		m_pListener->SetPosition(m_vPosition.x, m_vPosition.y, m_vPosition.z, DS3D_DEFERRED); 
	}
	if (m_dwSetProperty & SET_ORIENTATION) {
		m_pListener->SetOrientation(m_vOrientation.x, 0, m_vOrientation.y, 0, 1, 0, DS3D_DEFERRED);
	}
	m_pListener->CommitDeferredSettings();
	m_dwSetProperty = 0;
}

void	XSoundSystem::SetPosition(const D3DXVECTOR3 &vPosition)
{
	if (!m_pListener)
		return;

	m_vPosition = vPosition * (1.0f / METER);
#if 1
	if (m_dwSetProperty == 0) {
		m_dwSetProperty |= SET_POSITION;
		SetPropertySystem.FgAddTimer((FUNCTION) &XSoundSystem::OnSetProperty, 100);
	}
#else
	m_pListener->SetPosition(m_vPosition.x, m_vPosition.y, m_vPosition.z, DS3D_IMMEDIATE); 
#endif
}

void	XSoundSystem::SetOrientation(const D3DXVECTOR3 &vOrientation)
{
	if (!m_pListener)
		return;

	D3DXVECTOR2 vOrient(vOrientation.x, vOrientation.z);
	D3DXVec2Normalize(&m_vOrientation, &vOrient);
	if (m_dwSetProperty == 0) {
		m_dwSetProperty |= SET_ORIENTATION;
		SetPropertySystem.FgAddTimer((FUNCTION) &XSoundSystem::OnSetProperty, 100);
	}
}

void	XSoundSystem::PlayMusic(LPCSTR szName)
{
	strcpy(m_szMusicName, szName);
	if (!XSoundSystem::m_pDirectSound || !KSetting::op.m_nBgmVolume) {
		return;
	}
	if (m_pMusic) {
		m_pMusic->Destroy();
		m_pMusic = 0;
	}
	if ((PlayMusicSystem.GetStatus() & XMessage::MASK) == 0) {
		PlayMusicSystem.SetPriority(0x10000);
		PlayMusicSystem.FgPostMessage((FUNCTION) &XSoundSystem::OnPlayMusic);
	}
}

void	XSoundSystem::OnPlayMusic()
{
	if (!m_szMusicName[0]) {
		SetStatus(FAIL);
		return;
	}

	ASSERT(!m_pMusic);

	char szPath[MAX_PATH];
	wsprintf(szPath,"Data\\Sound\\%s.wav", m_szMusicName);
	XSound::Param param;
	ZeroMemory(&param, sizeof(param));
	param.szPath = szPath;
	param.dwFlags = XSound::LOOPING;
	param.nVolume = m_nBgmVolume;
	m_pMusic = XSound::Create(&param);
	SetStatus(OK);
}

void	XSoundSystem::StopMusic()
{
	m_szMusicName[0] = 0;
	if (m_pMusic) {
		m_pMusic->Destroy();
		m_pMusic = 0;
	}
}

void	XSoundSystem::PauseMusic()
{
	if (!XSoundSystem::m_pDirectSound) {
		return;
	}
	for (CLink *pLink = m_linkPlay.m_pNext; pLink != &m_linkPlay; pLink = pLink->m_pNext) {
		XSound *pSound = LINK_POINTER(pLink, XSound, m_link);
		ASSERT(pSound->m_pDSBuffer);
		pSound->Stop();
	}
	if (m_pMusic) {
		m_pMusic->Destroy();
		m_pMusic = 0;
	}
	if (KSetting::op.m_nBgmVolume && m_szMusicName[0] && (PlayMusicSystem.GetStatus() & XMessage::MASK) == 0) {
		PlayMusicSystem.SetPriority(0x10000);
		PlayMusicSystem.FgPostMessage((FUNCTION) &XSoundSystem::OnPlayMusic);
	}
}


XSound *XSoundSystem::PlaySound(LPCSTR szName, const D3DXVECTOR3& vPos, BOOL bAutoDestroy, BYTE bySoundCount)
{
	if (!m_pDirectSound || !KSetting::op.m_nEffectVolume || !szName[0])
		return 0;

	char szBuff[MAX_PATH];
	char szPath[MAX_PATH];

	XSound::Param param;
	param.szPath = szPath;
 	param.dwFlags = XSound::SOUND3D;
	param.fMinDistance = 1.0f;
	param.vPosition = vPos * (1.0f / METER);
	param.nVolume = 0;
	param.nPan = 0;
	float fMaxDistanceSq = 50 * 50;

	strcpy(szBuff, szName);
	char *p = strchr(szBuff, ')');
	int	len;
	if (p) {
		*p = 0;
		len = p - szBuff;
	}
	else
		len = strlen(szBuff);
	len -= 2;
	if (len >= 0 && stricmp(&szBuff[len], "_L") == 0) {
		szBuff[len] = 0;
		if (!bAutoDestroy) {
			param.dwFlags |= XSound::LOOPING;
		}
		else {
			BREAK();
			param.dwFlags |= XSound::AUTO_DESTROY;
		}
	}
	else {
		param.dwFlags |= XSound::AUTO_DESTROY;
	}

	sprintf(szPath,"Data\\Sound\\%s.wav", szBuff);

	D3DXVECTOR3 vDiff = param.vPosition - m_vPosition;
	param.fPriority = D3DXVec3LengthSq(&vDiff);

	XSoundTable::TableVector::iterator it = 
		::equal(XSoundTable::Table.begin(), XSoundTable::Table.end(), szBuff);
	if (it != XSoundTable::Table.end()) {
		param.dwFlags &= it->m_dwMask;
		param.dwFlags |= it->m_dwFlags;
		if (it->m_dwBits & XSoundTable::VOLUME) {
			param.nVolume += it->m_nVolume;
		}
		if (it->m_dwBits & XSoundTable::MIN_DISTANCE) {
			param.fMinDistance = it->m_fMinDistance;
		}
		if (it->m_dwBits & XSoundTable::MAX_DISTANCE) {
			fMaxDistanceSq = it->m_fMaxDistance * it->m_fMaxDistance;
		}
	}

	param.nVolume += m_nEffectVolume;
	if (param.fPriority > fMaxDistanceSq)
		return 0;

	if (!m_bSound3D)
	{
		param.dwFlags &= ~XSound::SOUND3D;
		float distance = sqrtf(param.fPriority);
		if (distance > param.fMinDistance)
		{
			param.nVolume += (long)((distance / param.fMinDistance) * (-301.03f * 0.3f));
			if (param.nVolume < DSBVOLUME_MIN)
				return 0;
			float dot = m_vOrientation.y * vDiff.x - m_vOrientation.x * vDiff.z;
			param.nPan = (long)(dot * (6 * 301.03f) / distance);
		}
	}

	return XSound::Create(&param);
}

XSound *XSoundSystem::GetLRUSound()
{
	CLink *pLink = m_linkStop.m_pNext;
	ASSERT(pLink != &m_linkStop);
	return LINK_POINTER(pLink, XSound, m_link);
}

IDirectSoundBuffer8*	XSoundSystem::AcquireBuffer(const DSBUFFERDESC& desc)
{
	IDirectSoundBuffer8 *pBuffer;
	if (m_nBuffer >= m_nMaxBuffer) {
		XSound *pLRU = GetLRUSound();
		//TRACE("%p %f UNLOAD %d\n", pLRU, pLRU->m_fPriority, m_nBuffer);
		//if (pLRU) 
		{
			if (desc == pLRU->m_BufferDesc) {
				pBuffer = pLRU->m_pDSBuffer;
				pBuffer->AddRef();
				m_nBuffer++;
				pLRU->Unload();
				if (pLRU->m_dwFlags & XSound::AUTO_DESTROY) 
					CMemoryPool<sizeof(XSound)>::Free(pLRU);
				return pBuffer;
			}
			pLRU->Unload();
			if (pLRU->m_dwFlags & XSound::AUTO_DESTROY) 
				CMemoryPool<sizeof(XSound)>::Free(pLRU);
		}
	}
	// Create a buffer normally
	IDirectSoundBuffer* pDSBuffer;
	HRESULT hr = m_pDirectSound->CreateSoundBuffer(&desc, &pDSBuffer, NULL);
	if(FAILED(hr))
	{		
		if (m_nBuffer > m_nMaxSound) {
			m_nMaxBuffer--;
		}
		return 0;
	}

	// Get the IDirectSoundBuffer8 interface
	hr = pDSBuffer->QueryInterface(IID_IDirectSoundBuffer8, (void**)&pBuffer);
	// Release the temporary DirectSoundBuffer interface
	pDSBuffer->Release();
	if(FAILED(hr)) {
		return 0;
	}
	m_nBuffer++;
	return pBuffer;
}

void	XSoundSystem::FreeBuffer(IDirectSoundBuffer8* pBuffer)
{
	pBuffer->Release();
	m_nBuffer--;
}


void	XSoundSystem::OnTimer()
{
	for (; ; ) {
		CLink *pLink = m_linkStream.m_pNext;
		if (pLink == &m_linkStream) {
			return;
		}
		XSound *pSound = LINK_POINTER(pLink, XSound, m_linkStream);
		int nWait = pSound->m_dwStreamTime - GetTickCount();
		if (nWait > 0) {
			FgAddTimer((FUNCTION) &XSoundSystem::OnTimer, nWait);
			break;
		}
		pLink->Remove();
		pLink->PushBack(&m_linkStream);
		pSound->ServiceBuffer();
		pSound->m_dwStreamTime = GetTickCount() + STREAMING_SECOND * 250;
	}
}

void	XSoundSystem::InsertStream(XSound *pSound)
{
	if (m_linkStream.Empty()) {
		TimerSystem.FgAddTimer((FUNCTION) &XSoundSystem::OnTimer, STREAMING_SECOND * 250);
	}
	pSound->m_dwStreamTime = GetTickCount() + STREAMING_SECOND * 250;
	pSound->m_linkStream.PushBack(&m_linkStream);
}

void	XSoundSystem::RemoveStream(XSound *pSound)
{
	pSound->m_linkStream.Remove();
	pSound->m_linkStream.Initialize();
}

void	XSoundSystem::InsertSound(XSound *pSound)
{
	pSound->m_link.PushBack(&m_linkPlay);
	XSoundPtr::iterator it = ::upper_bound(SoundMap.begin(), SoundMap.end(), pSound);
	SoundMap.insert(it, XSoundPtr(pSound));
}

void	XSoundSystem::RemoveSound(XSound *pSound)
{
	pSound->m_link.Remove();
	pSound->m_link.Initialize();
#if 0
	XSoundPtr::iterator it = ::lower_bound(SoundMap.begin(), SoundMap.end(), pSound);
#else
	XSoundPtr::iterator it = SoundMap.begin();
#endif
	for ( ; ; ) {
		if (it == SoundMap.end()) {
			BREAK();
			break;
		}
		if (it->m_pSound == pSound) {
			SoundMap.erase(it);
			break;
		}
		it++;
	}
}

BOOL	XSoundSystem::AcquireSound(XSound *pSound)
{
	int nPlaying = 0;
	XSound *pPlaying = pSound;
	XSound *pSameStop = 0;
	XSound *pSamePlay = 0;


	for (CLink *pLink = m_linkPlay.m_pNext; pLink != &m_linkPlay; ) {
		XSound *pSnd = LINK_POINTER(pLink, XSound, m_link);
		pLink = pLink->m_pNext;
		ASSERT(pSnd->m_pDSBuffer);
		if (pSnd->IsPlaying()) {
			nPlaying++;
			if (pPlaying->m_fPriority < pSnd->m_fPriority) {
				pPlaying = pSnd;
			}
		}
		else {
			pSnd->m_link.Remove();
			pSnd->m_link.PushBack(&m_linkStop);
		}
	}
	if (nPlaying >= m_nMaxSound) {
		// stop maximum m_fPriority
		if (pPlaying == pSound) {
			TRACE("%s(%f) is ignored\n", pSound->m_szPath, sqrt(pSound->m_fPriority)); 
			return TRUE;
		}
		pPlaying->Stop();
		pPlaying->m_link.Remove();
		pPlaying->m_link.PushBack(&m_linkStop);
		TRACE("%s(%f) stopped\n", pPlaying->m_szPath, sqrt(pPlaying->m_fPriority));
	}
	XSoundPtr::iterator_pair range = ::equal_range(SoundMap.begin(), SoundMap.end(), pSound); 
	for (; range.first != range.second; range.first++) {
		XSound *pSnd = range.first->m_pSound;
		if (!pSnd->IsPlaying()) {
			pSameStop = pSnd;
			break;
		}
		else if ((pSnd->m_dwFlags & (XSound::STREAMING | XSound::SOUND3D)) == 0)
			pSamePlay = pSnd;

	}
	if (pSameStop == 0) {
		// Some sound cards have bug that DuplicateSoundBuffer() do not work for 3D Sound
		if (pSamePlay) {
			ASSERT(!pSamePlay->m_hmmio);
			XSound *pTemp = (XSound *) _alloca(sizeof(XSound));
			XSound::Copy(pTemp, pSamePlay);
			pTemp->m_pDSBuffer->AddRef();
			if (m_nBuffer >= m_nMaxBuffer) {
				XSound *pLRU = GetLRUSound();
				pLRU->Unload();
				//TRACE("%p %f unload %d\n", pLRU, pLRU->m_fPriority, m_nBuffer);
				if (pLRU->m_dwFlags & XSound::AUTO_DESTROY) 
					CMemoryPool<sizeof(XSound)>::Free(pLRU);
			}

			IDirectSoundBuffer* pDSBuffer;
			HRESULT hr = m_pDirectSound->DuplicateSoundBuffer(pTemp->m_pDSBuffer, &pDSBuffer);
			pTemp->m_pDSBuffer->Release();
			if(FAILED(hr))
			{
				TRACE("DuplicateSoundBuffer error %x\n", hr);
				return FALSE;
			}

			// Get the IDirectSoundBuffer8 interface
			hr = pDSBuffer->QueryInterface(IID_IDirectSoundBuffer8, (void**)&pTemp->m_pDSBuffer);
			pDSBuffer->Release();
			if(FAILED(hr)) {
				TRACE("Can't get sound interface %x\n", hr);
				return FALSE;
			}

			m_nBuffer++;
			XSound::Copy(pSound, pTemp);
			InsertSound(pSound);
			pSound->m_linkStream.Initialize();
			if (pSound->m_dwFlags & XSound::SOUND3D) {
				hr = pSound->m_pDSBuffer->QueryInterface(IID_IDirectSound3DBuffer8, (void**)&pSound->m_p3DBuffer);
				if (FAILED(hr)) {
					TRACE("Can't get 3d sound interface from duplicated one %x\n", hr);
					FreeBuffer(pSound->m_pDSBuffer);
					pSound->m_pDSBuffer = 0;
					return FALSE;
				}				
			}
			//TRACE("%s duplicated\n", pSound->m_szPath);
			return TRUE;
		}
		return FALSE;
	}
	// acquire oldest same file
	SAFE_RELEASE(pSameStop->m_p3DBuffer);
	pSameStop->m_link.Remove();
	
	XSound *pTemp = (XSound *) _alloca(sizeof(XSound));
	
	XSound::Copy(pTemp, pSameStop);
	XSound::Copy(pSameStop, pSound);
	XSound::Copy(pSound, pTemp);

	pSound->m_link.PushBack(&m_linkPlay);
	pSound->m_linkStream.Initialize();
	pSameStop->m_link.Initialize();
	pSameStop->m_linkStream.Initialize();

	memmove(&*range.first, &*range.first+1, (range.second - range.first - 1) * sizeof(XSoundPtr));
	range.second[-1].m_pSound = pSound;

	if (pSameStop->m_dwFlags & XSound::AUTO_DESTROY) {
		CMemoryPool<sizeof(XSound)>::Free(pSameStop);
	}
	if (pSound->m_dwFlags & XSound::SOUND3D) {
		HRESULT hr = pSound->m_pDSBuffer->QueryInterface(IID_IDirectSound3DBuffer8, (void**)&pSound->m_p3DBuffer);
		if (FAILED(hr)) {
			TRACE("Can't get 3d sound interface %x\n", hr);
			FreeBuffer(pSound->m_pDSBuffer);
			pSound->m_pDSBuffer = 0;
			return FALSE;
		}		
	}
	//TRACE("%p %f <-- %p Move\n", pSound, pSound->m_fPriority, pSameStop);
	return TRUE;
}

XSound*	XSound::Create(XSound::Param *param)
{
	DWORD dwFlags = param->dwFlags;
	XSound *pSound = new (CMemoryPool<sizeof(XSound)>::Alloc()) XSound(param);

	pSound->OnCreate();
	return (dwFlags & AUTO_DESTROY) ? 0 : pSound;
}

void	XSound::Copy(XSound *pTo, XSound *pFrom)
{
//	char	m_szPath[MAX_PATH];
	pTo->m_dwFlags &= ~(STREAMING); pTo->m_dwFlags |= (pFrom->m_dwFlags & (STREAMING));
	memcpy(&pTo->m_file, &pFrom->m_file, sizeof(XFileEx));

	pTo->m_hmmio = pFrom->m_hmmio;
	pTo->m_dwSize = pFrom->m_dwSize;
	pTo->m_bEOF = pFrom->m_bEOF;
	memcpy(&pTo->m_DestFormat, &pFrom->m_DestFormat, sizeof(WAVEFORMATEX));
	memcpy(&pTo->m_ck, &pFrom->m_ck, sizeof(MMCKINFO));
	memcpy(&pTo->m_ckRiff, &pFrom->m_ckRiff, sizeof(MMCKINFO));
	memcpy(&pTo->m_mmioinfo, &pFrom->m_mmioinfo, sizeof(MMIOINFO));

	pTo->m_pDSBuffer = pFrom->m_pDSBuffer;
	pTo->m_nSourceSize = pFrom->m_nSourceSize;
	pTo->m_nDataCursor = pFrom->m_nDataCursor;
	pTo->m_nBytesPlayed = pFrom->m_nBytesPlayed;
	pTo->m_nLastReadPos = pFrom->m_nLastReadPos;
	pTo->m_dwStreamTime = pFrom->m_dwStreamTime;
	memcpy(&pTo->m_BufferDesc, &pFrom->m_BufferDesc, sizeof(DSBUFFERDESC));
	memcpy(&pTo->m_WaveFormat, &pFrom->m_WaveFormat, sizeof(WAVEFORMATEX));
	memcpy(&pTo->m_Caps, &pFrom->m_Caps, sizeof(DSBCAPS));
}

XSound::XSound(const XSound::Param *param)
{
	strcpy(m_szPath, param->szPath);
	m_dwFlags = param->dwFlags;
	m_fPriority = param->fPriority;
	m_vPosition = param->vPosition;
	m_fMinDistance = param->fMinDistance;
	m_nVolume = param->nVolume;
	m_nPan = param->nPan;
//	m_bDestroy = FALSE;
}

void	XSound::OnCreate()
{
	WaveInit();
	Clear();
//	if (m_bDestroy) 
//		goto fail;
	if (XSoundSystem::AcquireSound(this)) {
		SetProperties();
		if (!Play())
			goto fail;
	}
	else {
		if (!m_file.Open(m_szPath)) {
			BREAK();
			goto fail;
		}
		if (!DoLoad()) 
			goto fail;
	}
	return;
fail:
	if ((m_dwFlags & AUTO_DESTROY) && !m_pDSBuffer)
		CMemoryPool<sizeof(XSound)>::Free(this);
}

void	XSound::WaveInit()
{
	memset(&m_ck, 0, sizeof(MMCKINFO));
	memset(&m_ckRiff, 0, sizeof(MMCKINFO));
	m_hmmio   = NULL;
	m_dwSize  = 0;
	m_bEOF = FALSE;
	memset(&m_DestFormat, 0, sizeof(WAVEFORMATEX));
}

BOOL	XSound::WaveOpen(char * pbData, DWORD dwDataSize)
{
	// Indicate to read from a memory buffer
	MMIOINFO mmioInfo;
	ZeroMemory( &mmioInfo, sizeof(mmioInfo) );
	mmioInfo.fccIOProc = FOURCC_MEM;
	mmioInfo.cchBuffer = dwDataSize;
	mmioInfo.pchBuffer = (CHAR*) pbData;

	// Open the memory buffer
	m_hmmio = mmioOpen(NULL, &mmioInfo, MMIO_READ);

	return OpenMMIO();
}

BOOL	XSound::OpenMMIO()
{
	// Read the wave header file
	if(!ReadMMIO())
	{
		// ReadMMIO will fail if its an not a wave file
		mmioClose(m_hmmio, 0);
		return FALSE;
	}

	// Reset the file to prepare for reading
	if(!Reset())
	{
		mmioClose(m_hmmio, 0);
		return FALSE;
	}

	m_dwSize = m_ck.cksize;
	return TRUE;
}

BOOL	XSound::ReadMMIO()
{
	// chunk info. for general use.
	MMCKINFO        ckIn;   
	// Temp PCM structure to load in.
	PCMWAVEFORMAT   pcmWaveFormat;         

	if(mmioSeek( m_hmmio, 0, SEEK_SET ) == -1)
		return FALSE;

	if( ( 0 != mmioDescend( m_hmmio, &m_ckRiff, NULL, 0 ) ) )
		return FALSE;

	// Check to make sure this is a valid wave file
	if( (m_ckRiff.ckid != FOURCC_RIFF) ||
		(m_ckRiff.fccType != mmioFOURCC('W', 'A', 'V', 'E') ) )
		return FALSE; 

	// Search the input file for for the 'fmt ' chunk.
	ckIn.ckid = mmioFOURCC('f', 'm', 't', ' ');
	if( 0 != mmioDescend( m_hmmio, &ckIn, &m_ckRiff, MMIO_FINDCHUNK ) )
		return FALSE;

	// Expect the 'fmt' chunk to be at least as large as <PCMWAVEFORMAT>;
	// if there are extra parameters at the end, we'll ignore them
	if( ckIn.cksize < (LONG) sizeof(PCMWAVEFORMAT) )
		return FALSE;

	// Read the 'fmt ' chunk into <pcmWaveFormat>.
	if( mmioRead( m_hmmio, (HPSTR) &pcmWaveFormat, 
		sizeof(pcmWaveFormat)) != sizeof(pcmWaveFormat) )
		return FALSE;

	// Allocate the waveformatex, but if its not pcm format, read the next
	// word, and thats how many extra bytes to allocate.
	if( pcmWaveFormat.wf.wFormatTag == WAVE_FORMAT_PCM )
	{
		memcpy(&m_DestFormat, &pcmWaveFormat, sizeof(pcmWaveFormat) );
		m_DestFormat.cbSize = 0;
	}
	else
	{
		ASSERT(FALSE);
		return FALSE;
	}

	// Ascend the input file out of the 'fmt ' chunk.
	if( 0 != mmioAscend( m_hmmio, &ckIn, 0 ) )
	{
		return FALSE;
	}

	return TRUE;
}

BOOL	XSound::Reset()
{
	m_bEOF = false;

	if( m_hmmio == NULL )
		return false;

	// Seek to the data
	if( -1 == mmioSeek( m_hmmio, m_ckRiff.dwDataOffset + sizeof(FOURCC),
		SEEK_SET ) )
		return FALSE;

	// Search the input file for the 'data' chunk.
	m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
	if( 0 != mmioDescend( m_hmmio, &m_ck, &m_ckRiff, MMIO_FINDCHUNK ) )
		return FALSE;
    
	if( 0 != mmioGetInfo( m_hmmio, &m_mmioinfo, 0 ) )
		return FALSE;

	return true;
}

BOOL XSound::Read( BYTE* pDestBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead )
{
//	MMIOINFO mmioinfoIn; // current status of m_hmmio

	if( m_hmmio == NULL )
		return false;
	if( pDestBuffer == NULL || pdwSizeRead == NULL )
		return false;

	if( pdwSizeRead != NULL )
		*pdwSizeRead = 0;

//	if( 0 != mmioGetInfo( m_hmmio, &mmioinfoIn, 0 ) )
//		return FALSE;
     
	// Data member specifying how many bytes to actually
	// read out of the wave file.
	DWORD nDataIn = 0;
	BYTE* pWaveBuffer = 0;
	DWORD nStreamRead = 0;

	// If we're not decompressing data, we can directly 
	// use the buffer passed in to this function.
	pWaveBuffer = pDestBuffer;
	nDataIn = dwSizeToRead;


	// Begin reading from the actual wave data
	if( nDataIn > m_ck.cksize ) 
		nDataIn = m_ck.cksize;  
	m_ck.cksize -= nDataIn;


	DWORD nRead = 0;
	DWORD nCopySize;
	while(nRead < nDataIn)
	{
        // Copy the bytes from the io to the buffer.
        if( m_mmioinfo.pchNext == m_mmioinfo.pchEndRead )
        {
			if (0 != mmioAdvance(m_hmmio, &m_mmioinfo, MMIO_READ))
				return FALSE;

			if (m_mmioinfo.pchNext == m_mmioinfo.pchEndRead)
				return FALSE;
		}
		// Actual copy.
		nCopySize = m_mmioinfo.pchEndRead -  m_mmioinfo.pchNext;
		nCopySize = min(nCopySize, nDataIn - nRead);
		memcpy(pWaveBuffer + nRead, m_mmioinfo.pchNext, nCopySize);
		nRead += nCopySize;
		m_mmioinfo.pchNext += nCopySize;
	}

//	if( 0 != mmioSetInfo( m_hmmio, &mmioinfoIn, 0 ) )
//		return FALSE;

	// Report the number of bytes read
	if( pdwSizeRead != NULL)
		*pdwSizeRead = nDataIn;

	// Check to see if we hit the end of the file
	if(m_ck.cksize == 0)
		m_bEOF = true;

	return true;
}

void	XSound::WaveClose()
{
	mmioClose( m_hmmio, 0 );
	m_hmmio = NULL;
	m_dwSize  = 0;
	m_bEOF = false;

	m_file.Close();

}

void	XSound::Clear()
{
	m_pDSBuffer = 0;
	m_p3DBuffer = 0;
	ZeroMemory(&m_WaveFormat, sizeof(WAVEFORMATEX));
	ZeroMemory(&m_BufferDesc, sizeof(DSBUFFERDESC));
	m_BufferDesc.dwSize = sizeof(DSBUFFERDESC);
	ZeroMemory(&m_Caps, sizeof(DSBCAPS));
	m_Caps.dwSize = sizeof(DSBCAPS);
	m_nBytesPlayed = 0;
	m_nLastReadPos = 0;
	m_nDataCursor = 0;
	m_nSourceSize = 0;
	m_link.Initialize();
	m_linkStream.Initialize();
}

BOOL XSound::DoLoad()
{
	// First prepare and load the source
	DWORD nBufferSize = 0;
	if(!LoadSource(nBufferSize))
		return false;

	// Set this buffer's data size
	m_nSourceSize = GetSize();


	// Set the buffer creation flags depending on user preferences
	DWORD nFlags =
		DSBCAPS_GETCURRENTPOSITION2 | 
//		DSBCAPS_CTRLFREQUENCY | 
		DSBCAPS_CTRLVOLUME;

	// Check for 3d sound
	if(m_dwFlags & SOUND3D) {
		nFlags |= DSBCAPS_CTRL3D | DSBCAPS_MUTE3DATMAXDISTANCE;
		if(m_WaveFormat.nChannels != 1)
		{
			ASSERT(FALSE);
			TRACE("Multichannel 3D Sound\n");
			Unload();
			return FALSE;
		}
	}
	else {
		// Check for pan flag
		if(m_WaveFormat.nChannels == 1)
			nFlags |= DSBCAPS_CTRLPAN;
	}

	// Check for multichannel / 3d conflict
	
	// Determine if we should be in hardware or software
	if (XSoundSystem::m_bSoftware)
		nFlags |= DSBCAPS_LOCSOFTWARE;
	else
		nFlags |= DSBCAPS_LOCDEFER;

	// Create the actual sound buffer
	m_BufferDesc.dwFlags = nFlags;
	m_BufferDesc.lpwfxFormat = &m_WaveFormat;
	m_BufferDesc.dwBufferBytes = nBufferSize;

	m_pDSBuffer = XSoundSystem::AcquireBuffer(m_BufferDesc);
	if (!m_pDSBuffer)
		return FALSE;
	//TRACE("%p %f AcquireBuffer %d '%s'\n", this, m_fPriority, XSoundSystem::m_nBuffer, m_szPath);
	if (m_dwFlags & SOUND3D) {
		HRESULT hr = m_pDSBuffer->QueryInterface(IID_IDirectSound3DBuffer8, (void**)&m_p3DBuffer);
		if (FAILED(hr)) {
			TRACE("can't get 3d sound interface at XSound::DoLoad %x\n", hr);
			XSoundSystem::FreeBuffer(m_pDSBuffer);
			m_pDSBuffer = 0;
			return FALSE;
		}		
	}
	XSoundSystem::InsertSound(this);

	// Get the caps to determine the actual size of the created buffer
	HRESULT hr = m_pDSBuffer->GetCaps(&m_Caps);
	if(FAILED(hr))
	{
		Unload();
		return FALSE;
	}

	// Fill the entire buffer with source data
	if(!FillBuffer())
	{
		Unload();
		return false;
	}

	// We no longer need the file or reader if it's a static buffer (non-streaming)
	if(!(m_dwFlags & STREAMING))
		WaveClose();

	SetProperties();
	return Play();

}

BOOL XSound::LoadSource(DWORD& nBufferSize)
{
//	if(!m_pLoader->Open(m_Init.m_sFileName))
//		return false;
	if (!WaveOpen(m_file.m_pViewBegin, m_file.GetLength())) {
		m_file.Close();
		return FALSE;
	}

	memcpy(&m_WaveFormat, GetFormat(), sizeof(WAVEFORMATEX));

	if (m_dwFlags & STREAMING) {
		// Calculate the size of the streaming buffer.  Note that currently a one
		// second buffer is being used.
		nBufferSize = m_WaveFormat.nAvgBytesPerSec * STREAMING_SECOND;

		// Make sure we don't try to stream a file that's smaller than the
		// buffer size - this will not work, and is completely unnecessary anyhow.
		if(nBufferSize > GetSize())
		{
			// If so, just make it a static buffer and continue with a warning
			m_dwFlags &= ~STREAMING;
			nBufferSize = GetSize();
			return true;
		}
	}
	else
	{
		// calculate the size of the dsound buffer
		nBufferSize = GetSize();

		// Switch to a streaming buffer if auto stream caching is on
		// and the file is large enough...
		if( m_file.m_hMapping && nBufferSize >= m_WaveFormat.nAvgBytesPerSec * 5)
		{
			m_dwFlags |= STREAMING;
			nBufferSize = m_WaveFormat.nAvgBytesPerSec * STREAMING_SECOND;
		}
		// If buffer caching is on, force small non-looping buffers to use a
		// minimum standard size.  This will allow us to efficiently
		// reuse these buffers
#if 0
		else if (!(m_dwFlags & LOOPING) &&
			(nBufferSize < m_WaveFormat.nAvgBytesPerSec))
		{
			nBufferSize = m_WaveFormat.nAvgBytesPerSec;
		}
#endif
	}

	return true;
}

BOOL XSound::FillBuffer()
{
	// Lock the buffer
	void* pData;
	DWORD  nBytes;
	HRESULT hr;
 	hr = m_pDSBuffer->Lock(
		0,
		0,
		&pData,
		&nBytes,
		NULL,
		NULL,
		DSBLOCK_ENTIREBUFFER);
	if(FAILED(hr))
		return FALSE;

	// Fill the entire buffer with audio data from source
	DWORD nBytesToRead;
	DWORD nBytesRead;

	nBytesToRead = nBytes;

	// Note that in the case of errors, we'll still want to continue so we
	// can properly unlock the buffer again.
	Read((unsigned char*)pData, nBytesToRead, &nBytesRead);

	m_nDataCursor += nBytesRead;
	m_nDataCursor %= nBytes;

	// If we read less than the entire buffer, fill the rest with silence
	if(nBytesRead < nBytes)
		memset(((unsigned char*)pData) + nBytesRead, GetSilenceData(), nBytes - nBytesRead);

	// Unlock buffer
	hr = m_pDSBuffer->Unlock(pData, nBytes, NULL, 0);
	if(FAILED(hr))
		return FALSE;

	return true;
}

BOOL XSound::Unload()
{

	// Stop the buffer before unloading
	
	Stop();

	if (!m_pDSBuffer) {
		return TRUE;
	}


	// Release the source if it's a streaming buffer
	if(m_dwFlags & STREAMING)
	{
		WaveClose();
	}


	// Release the DirectSound buffer
	XSoundSystem::RemoveSound(this);
	XSoundSystem::FreeBuffer(m_pDSBuffer);
	m_pDSBuffer = 0;
	SAFE_RELEASE(m_p3DBuffer);
	return true;
}

DWORD XSound::GetSilenceData()
{
	if(m_WaveFormat.wBitsPerSample == 8)
		return 0x80;
	else if(m_WaveFormat.wBitsPerSample == 16)
		return 0x00;
	return 0;
}

BOOL	XSound::Play()
{

	if (!m_pDSBuffer)
		return FALSE;


	// If the sound is streaming, insert this buffer into a list managed
	// by the audio mgr which periodically calls ServiceBuffer()
	if(m_dwFlags & STREAMING)
	{
		ASSERT(m_linkStream.Empty());
		XSoundSystem::InsertStream(this);
	}

	// Begin playing the buffer.  If the looping flag is set or if the
	// buffer is streaming, begin looping playback
	HRESULT	hr = m_pDSBuffer->Play(0, 0, (m_dwFlags & (LOOPING | STREAMING)) ? DSBPLAY_LOOPING : 0);
	if(FAILED(hr))
		return FALSE;

	return true;
}


BOOL	XSound::Stop()
{
	if(!m_pDSBuffer)
		return false;

	m_pDSBuffer->Stop();

	// If the buffer is streaming, we have a bit of extra work to do
	if(!(m_dwFlags & STREAMING))
	{
		// For an in-memory sound, simply reset the current position to the beginning
		m_pDSBuffer->SetCurrentPosition(0);
	}
	else {
		// Flag the sound for removal from the managed stream list.  This flag will
		// tell the stream to remove itself on the next call to ServiceBuffer().
		if (!m_linkStream.Empty()) {

			XSoundSystem::RemoveStream(this);
			// Reset the source to play from the beginning of the file
			Reset();

			// Reset streaming variables
			m_nBytesPlayed = 0;
			m_nLastReadPos = 0;
			m_nDataCursor = 0;

			// Make sure the buffer plays from the beginning when it starts up again
			m_pDSBuffer->SetCurrentPosition(0);

			// The next time this buffer plays, we want it set up properly with a 
			// full buffer of valid source data.
			FillBuffer();
		}
	}
	return TRUE;
}

void	XSound::Destroy()
{
//	m_bDestroy = TRUE;

	ASSERT(!(m_dwFlags & AUTO_DESTROY));
	Stop();
	m_dwFlags |= AUTO_DESTROY;
	if (!m_pDSBuffer) {
		CMemoryPool<sizeof(XSound)>::Free(this);
	}
}

void	XSound::ServiceBuffer()
{
	// If we don't have a buffer or source, no use continuing
//	if(m_bDestroy) 
//		return;

	// Get the current play and write cursors for the buffer
	DWORD dwReadCursor;
	DWORD dwWriteCursor;
	HRESULT hr = m_pDSBuffer->GetCurrentPosition(&dwReadCursor, &dwWriteCursor);

	// Calculate how many bytes have played since the last update call
	if(dwReadCursor > m_nLastReadPos)
		m_nBytesPlayed += dwReadCursor - m_nLastReadPos;
	else
		m_nBytesPlayed += (m_Caps.dwBufferBytes - m_nLastReadPos) + dwReadCursor;

	// Have we played the entire sound?  If so, take appropriate action based on
	// whether we're looping the file or not.
	if(m_nBytesPlayed >= GetSize())
	{
		if(m_dwFlags & LOOPING)
		{
			// If we're looping, just start the count back at the beginning
			m_nBytesPlayed -= GetSize();
		}
		else
		{
			// Otherwise, stop playing and processing the buffer
			Stop();
			return;
		}
	}

	// Calculate how much data can be copied to the buffer this update
	DWORD dwDataToCopy;
	if(m_nDataCursor < dwReadCursor)
		dwDataToCopy = dwReadCursor - m_nDataCursor;
	else
		dwDataToCopy = (m_Caps.dwBufferBytes - m_nDataCursor) + dwReadCursor;

	// No need to allow more than 1/2 of the buffer to be read at a time.  We're
	// reading five times a second, so this should keep up without overtaxing
	// the readers.
	if(dwDataToCopy > (m_Caps.dwBufferBytes / 2))
		dwDataToCopy = m_Caps.dwBufferBytes / 2;

	// Lock the buffer into one or two buffers
	LPVOID  pPtr1; 
	DWORD   dwBytes1; 
	LPVOID  pPtr2; 
	DWORD   dwBytes2; 
	hr = m_pDSBuffer->Lock(m_nDataCursor, dwDataToCopy, &pPtr1, 
		&dwBytes1, &pPtr2, &dwBytes2, 0);
	if(FAILED(hr))
	{
		BREAK();
		return;
	}

	// If we're at the end of the wave data...
	if(IsEOF())
	{
		// Fill the buffer with silence - we're at the end of the file
		memset(pPtr1, GetSilenceData(), dwBytes1);
		if(pPtr2)
			memset(pPtr2, GetSilenceData(), dwBytes2);
		m_nDataCursor += (dwBytes1 + dwBytes2);
	}
	// Otherwise...
	else
	{
		// Fill the buffer with wave data as needed
		DWORD dwBytesRead = 0;
		if(!Read((unsigned char*)pPtr1, dwBytes1, &dwBytesRead)) {
			BREAK();
			return;  
		}
		m_nDataCursor += dwBytesRead;
		if(pPtr2 && (dwBytes1 == dwBytesRead))
		{
			if(!Read((unsigned char*)pPtr2, dwBytes2, &dwBytesRead)) {
				BREAK();
				return;
			}
			m_nDataCursor += dwBytesRead;
		}
	}

	// Unlock the buffer now that we're done with it
	m_pDSBuffer->Unlock(pPtr1, dwBytes1, pPtr2, dwBytes2);

	// If we want to loop the stream, reset the file to the beginning
	if((m_dwFlags & LOOPING) && IsEOF())
		Reset();

	// Loop the write position around if it goes past the end of the buffer
	m_nDataCursor %= m_Caps.dwBufferBytes;

	// Set the last play cursor position for next update calculation
	m_nLastReadPos = dwReadCursor;
}

BOOL	XSound::IsPlaying() const
{
	DWORD dwStatus;
	if(m_pDSBuffer)
	{
		m_pDSBuffer->GetStatus(&dwStatus);
		if(dwStatus & DSBSTATUS_PLAYING)
			return true;
	}
	return FALSE;
}

BOOL	XSound::SetProperties()
{
	if (!m_pDSBuffer) 
		return FALSE;
	//TRACE("SetProperties %s Volume %d Pan %d MinDistance %.0f\n", m_szPath, m_nVolume, m_nPan, m_fMinDistance);
	if (FAILED(m_pDSBuffer->SetVolume(m_nVolume))) {
		BREAK();
		return FALSE;
	}
	if (m_p3DBuffer) {
		if (FAILED(m_p3DBuffer->SetMinDistance(m_fMinDistance, DS3D_DEFERRED))) {
			BREAK();
			return FALSE;
		}
		if (FAILED(m_p3DBuffer->SetPosition(m_vPosition.x, m_vPosition.y, m_vPosition.z, DS3D_DEFERRED))) {
			BREAK();
			return FALSE;
		}
		if (FAILED(XSoundSystem::m_pListener->CommitDeferredSettings()))
			return FALSE;
	}
	else {
		if (m_WaveFormat.nChannels == 1 && FAILED(m_pDSBuffer->SetPan(m_nPan))) {
			BREAK();
			return FALSE;
		}
	}
	return TRUE;
}
