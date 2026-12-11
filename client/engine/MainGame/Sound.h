#pragma once

#include "KGameSys.h"
#include "Texture.h"
#include "XFile.h"
#include "dsutil.h"

class CSoundBuffer : public CResource {
public:
	CSoundBuffer();
	~CSoundBuffer();

	CSound		*m_pWaveSound;
	CLink		m_linkSort;

	void		Destroy();

	static CLink	m_link;
	static CLink	*m_pInsertLink;
	
	static CSoundBuffer	*Load(const char *szName);
	static void			Init();
	static void			Free();
};

class CGameSound {
public:	
	CSoundBuffer	*m_pSoundBuffer;
	bool		m_bDelete;
	
	CLink		m_linkSort;
	FLOAT		m_fSort;
	std::string	m_PathName;
	LONG		m_lVolume;
	LONG		m_lPan;

	CGameSound() : m_pSoundBuffer(NULL), m_bDelete(false) {};
	~CGameSound();

	void		Stop();
	bool		LoadAndPlay();
};

class CGameSoundGroup {
public:
	CGameSoundGroup()
	{
		m_pSoundManager = NULL;		// DirectSound manager class
		m_pBackMusic=0;

		m_link.Initialize();
		m_pLink = &m_link;
		m_fSort = 0.0f;

		m_initialized = false;
	}
	~CGameSoundGroup()
	{
	}

	bool	m_initialized;
	CLink	m_link;
	FLOAT	m_fSort;
	CLink	*m_pLink;

	CSoundManager	*m_pSoundManager;        // DirectSound manager class

	CSound			*m_pBackMusic;
	//CGameSound*	m_First;

	CLSID			clsidCurrentDMO;

	HRESULT			InitAudio( HWND hWnd );
	HRESULT			CleanupAudio();
	void			BackPlay(LPCSTR szPath);
	void			BackStop();
	
	CGameSound		*PlayAudio(LPCSTR szPath,float x,float y,float z);
	CGameSound		*PlayAudio(LPCSTR szPath,D3DXVECTOR3 &position)
	{
		return PlayAudio(szPath,position.x,position.y,position.z);
	}
	void			PlayLocal(LPCSTR szPath); // UI 용 2D 사운드 
	//void			GroupFrame();

	void			StopAudio(CGameSound* pSound, bool bChk = true);	

	void			Flush();
};

extern CGameSoundGroup  pG_SoundGroup;