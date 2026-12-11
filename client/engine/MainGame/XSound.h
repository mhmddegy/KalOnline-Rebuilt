#pragma once


#include "XSystem.h"
#include "XFile.h"

class XSound;

class XSoundSystem : XPriorityMessage
{
public:

	enum { HW_BUFFER = 64, PLAY_BUFFER = 8};
	enum { SET_POSITION = 1, SET_ORIENTATION = 2};
	static LPDIRECTSOUND8 m_pDirectSound;
	static LPDIRECTSOUNDBUFFER m_pPrimaryBuffer;
	static LPDIRECTSOUND3DLISTENER8	m_pListener;
	static DSCAPS m_dscaps;
	static BOOL	m_bSoftware;

	static BOOL	m_bSound3D;

	static XSound* m_pMusic;
	static CLink m_linkStream;
	static D3DXVECTOR3	m_vPosition;
	static D3DXVECTOR2	m_vOrientation;
	static HWND	m_hWnd;
	static CLink	m_linkPlay;
	static CLink	m_linkStop;
	static int	m_nMaxBuffer;
	static int	m_nMaxSound;
	static int	m_nBuffer;
	static int	m_nBgmVolume;
	static int	m_nEffectVolume;
	static DWORD	m_dwSetProperty;
	static char	m_szMusicName[];


	static BOOL Initialize(HWND hWnd);
	static void Terminate();
	static void SetPosition(const D3DXVECTOR3 &vPos);
	static void	SetOrientation(const D3DXVECTOR3 &vOrientation);
	static void PlayMusic(LPCSTR szName);
	static void	StopMusic();
	static void	PauseMusic();
	static XSound *PlaySound(LPCSTR szName, const D3DXVECTOR3 &vPos, BOOL bAutoDestroy, BYTE bySoundCount=0);

	static XSound*	GetLRUSound();
	static IDirectSoundBuffer8*	AcquireBuffer(const DSBUFFERDESC& desc);
	static void	XSoundSystem::FreeBuffer(IDirectSoundBuffer8* pBuffer);
	static void	InsertStream(XSound *pSound);
	static void RemoveStream(XSound *pSound);
	static void	InsertSound(XSound *pSound);
	static void	RemoveSound(XSound *pSound);
	static BOOL	AcquireSound(XSound *pSound);
	
	static BOOL	OnInitialize();
	static void	OnTerminate();
	void	OnTimer();
	void	OnSetProperty();
	void	OnPlayMusic();
};

class XSound
{
	friend class XSoundSystem;
	friend class XSoundDestroy;
	friend class XSoundPtr;

public:
	struct Param {
		LPCSTR szPath;
		DWORD	dwFlags;
		float	fPriority;
		D3DXVECTOR3	vPosition;
		float	fMinDistance;
		LONG	nVolume;
		LONG	nPan;
	};
	enum	{ 
		SOUND3D = 1, 
		STREAMING = 0x10000, 
		LOOPING = 0x20000, 
		AUTO_DESTROY = 0x40000, 
	};

protected:

	char	m_szPath[MAX_PATH];
//	DWORD	m_bDestroy;
	DWORD	m_dwFlags;
	CLink	m_linkStream;
	CLink	m_link;
	XFileEx	m_file;
	float	m_fPriority;
	D3DXVECTOR3	m_vPosition;
	float	m_fMinDistance;
	LONG	m_nVolume;
	LONG	m_nPan;

	HMMIO			m_hmmio;	 // MM I/O handle for the WAVE
	DWORD			m_dwSize;	 // The size of the wave file
	BOOL			m_bEOF;		 // Has reached end of file?
	WAVEFORMATEX	m_DestFormat;// Pointer to WAVEFORMATEX structure
	MMCKINFO		m_ck;		 // Multimedia RIFF chunk
	MMCKINFO		m_ckRiff;	 // Use in opening a WAVE file
	MMIOINFO		m_mmioinfo; // current status of m_hmmio

	IDirectSoundBuffer8*	m_pDSBuffer; 
	IDirectSound3DBuffer8*	m_p3DBuffer; 
//	DWORD					m_nLastTimePlayed;
	DWORD					m_nSourceSize;
	DWORD					m_nDataCursor;
	DWORD					m_nBytesPlayed;
	DWORD					m_nLastReadPos;
	DWORD					m_dwStreamTime;
	DSBUFFERDESC			m_BufferDesc;
	WAVEFORMATEX			m_WaveFormat;
	DSBCAPS					m_Caps;


public:
	static XSound* Create(Param * param);
	void	Destroy();

protected:

	XSound(const Param * param);
	
	static	void Copy(XSound *pTo, XSound *pFrom);
	void	WaveInit();
	BOOL	WaveOpen(char * pbData, DWORD dwDataSize);
	BOOL	OpenMMIO();
	BOOL	ReadMMIO();
	BOOL	Reset();
	BOOL	Read( BYTE* pDestBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead );
	void	WaveClose();
	DWORD			GetSize()			{  return m_dwSize;  }
	WAVEFORMATEX*	GetFormat()			{  return &m_DestFormat;  }
	BOOL			IsEOF()				{  return m_bEOF;  }

	void	Clear();
	BOOL	DoLoad();
	BOOL	LoadSource(DWORD& nBufferSize);
	BOOL	FillBuffer();
	BOOL	Play();
	BOOL	Stop();
	BOOL	Unload();
	DWORD	GetSilenceData();
	void	ServiceBuffer();
	BOOL	IsPlaying() const;
	BOOL	SetProperties();

	void	OnCreate();
};