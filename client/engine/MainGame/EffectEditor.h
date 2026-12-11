#ifndef _EFFECT_EDITOR_H_INCLUDED_
#define _EFFECT_EDITOR_H_INCLUDED_

#ifndef _SOCKET_TEST

#include <string>
#include <atlstr.h>

void ToggleEffectEditor();

class cEffectEditor {
public:
    cEffectEditor();
    ~cEffectEditor();

    void				Toggle();

    void				UpdateParticleData(bool data = true);
    void				UpdateFxData(bool data = true);
    void				UpdateSeqData(bool data = true);
    void				UpdateModelViewData(bool data = true);

    bool				m_showEffectEditor;

    int					m_testParticleStage;
    char				m_szNewParticleName[64];
    char				m_szNewParticleFilename[64];
    char				m_szNewParticleCopyName[64];

    int					m_testFxStage;
    char				m_szNewFxName[64];
    char				m_szNewFxFilename[64];


    CString				m_strClothDirPath;
    CString				m_strMotionDirPath;
    CString				m_strWeaponDirPath;

    HWND				m_hEffectEditorWnd;
    HWND				m_hTabCtrl;
    int					m_currentTab;

    HWND				m_hDlgParticleEditor;
    HWND				m_hDlgFxEditor;
    HWND				m_hDlgSeqEditor;
    HWND				m_hdlgModelView;	// sea 20051130

    CRect				g_rcTabSize;	

    BOOL				g_EffectExtend;



    HWND				m_hDlgTab[4];

    COLORREF			m_sampleColor;
    COLORREF			m_sampleFadeColor;

    WNDPROC				m_sampleColorWndProc;
    WNDPROC				m_sampleFadeColorWndProc;	

    int                 m_nEffectboneIndex;     // 이펙트 본 인덱스
    int                 m_nExtension;           // 그냥 확장 변수
    D3DXVECTOR3         m_vWeaponEffectOffset;    
};

extern cEffectEditor g_effectEditor;

#endif // _SOCKET_TEST

#endif // _EFFECT_EDITOR_H_INCLUDED_