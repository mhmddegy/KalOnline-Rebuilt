#include "stdafx.h"
#include <atlstr.h>
#include <io.h>
#include "main.h"
#include "model.h"
#include "XMacro.h"
#include "Effect/Effect_Sprite/Effect_Sprite.h"
#include "Effect/Effect_Fx/Effect_Fx.h"
#include "GameData/GameUser.h"
#include "GameData/GameObject.h"
#include "EffectEditor.h"
#include "resource.h"

#ifndef _SOCKET_TEST

// particle editor limitation
#define MAX_COUNT			512
#define MAX_FADE			1.f
#define MAX_TIME			60.f
#define MAX_TRAILTIME		1.f
#define MAX_BUNCHING		1.f
#define MAX_GRAVITY			400.f
#define MAX_SPEED			800.f
#define MAX_ROTATION		360.f
#define MAX_SIZE			256.f
#define MAX_ASPECT			128.f
#define MAX_LETTER			256
#define MAX_EXTEND			250


//class cEffectEditor {
//public:
//	cEffectEditor();
//	~cEffectEditor();
//
//	void				Toggle();
//
//	void				UpdateParticleData(bool data = true);
//	void				UpdateFxData(bool data = true);
//	void				UpdateSeqData(bool data = true);
//	void				UpdateModelViewData(bool data = true);
//
//	bool				m_showEffectEditor;
//
//	int					m_testParticleStage;
//	char				m_szNewParticleName[64];
//	char				m_szNewParticleFilename[64];
//	char				m_szNewParticleCopyName[64];
//
//	int					m_testFxStage;
//	char				m_szNewFxName[64];
//	char				m_szNewFxFilename[64];
//
//	CString				m_strClothDirPath;
//	CString				m_strMotionDirPath;
//	CString				m_strWeaponDirPath;
//
//	HWND				m_hEffectEditorWnd;
//	HWND				m_hTabCtrl;
//	int					m_currentTab;
//
//	HWND				m_hDlgParticleEditor;
//	HWND				m_hDlgFxEditor;
//	HWND				m_hDlgSeqEditor;
//	HWND				m_hdlgModelView;	// sea 20051130
//
//	CRect				g_rcTabSize;	
//
//	BOOL				g_EffectExtend;
//
//#ifdef DEF_EFFECT_BOX_ESCAFLOWNE_2006_03_16				// 이펙트툴 에미터
//	HWND				m_hBoxDlghWnd;		// 아이템 이펙트 박스
//
//	int					m_nBoxCheckX;		// 아이템 이펙트 박스에서 박스를 이동 시키기 위한 이동축 선택값.
//	int					m_nBoxCheckY;
//	int					m_nBoxCheckZ;
//
//	int					m_nBoxDirectionX;	// 아이템 이펙트 박스에서 박스의 방향값을 변경 하기 위한 변수
//	int					m_nBoxDirectionY;
//	int					m_nBoxDirectionZ;
//#endif
//
//#ifdef DEF_EFFECT_ORIENTATION_ANGLE_ESCAFLOWNE_2006_05_02		// 이펙트 X, Y, Z 축의 회전
//	HWND				m_hEffect_XYZ;		// 이펙트 X, Y, Z 축을 회전 시키기 위한 다이알 로그 박스 핸들
//#endif // DEF_EFFECT_ORIENTATION_ANGLE_ESCAFLOWNE_2006_05_02		// 이펙트 X, Y, Z 축의 회전
//
//	HWND				m_hDlgTab[4];
//
//	COLORREF			m_sampleColor;
//	COLORREF			m_sampleFadeColor;
//
//	WNDPROC				m_sampleColorWndProc;
//	WNDPROC				m_sampleFadeColorWndProc;	
//#ifdef DEF_EFFECTTOOL_COLOR_SEA_2006_05_09						// 이펙트 툴에 컬러 2 추가 
//	COLORREF			m_ChangeColor;
//	WNDPROC				m_ChangeColorWndProc;
//#endif
//};

cEffectEditor::cEffectEditor() 
{
	m_showEffectEditor	= false; 
	g_EffectExtend = FALSE;
	m_testParticleStage	= 0;
	m_testFxStage	= 0;

	m_hDlgTab[0]	= NULL;
	m_hDlgTab[1]	= NULL;
	m_hDlgTab[2]	= NULL;
	m_hDlgTab[3]	= NULL;


}

cEffectEditor::~cEffectEditor()
{}

cEffectEditor g_effectEditor;

void cEffectEditor::UpdateParticleData( bool data)
{
	prtShaderStage_t	*stage;
	char				text[64];
	int					sel;
	int					i;

	if (!g_particleShaderManager.m_testParticleShader)
		return;

	stage = &g_particleShaderManager.m_testParticleShader->stages[m_testParticleStage];
	g_particleShaderManager.m_nSelectStage = m_testParticleStage;

	if (data == true) // Control -> Data
	{
		// Depthhack
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DEPTHHACK), text, sizeof(text));
		g_particleShaderManager.m_testParticleShader->depthHack = (float)atof(text);

		// CullDistance
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CULL_DISTANCE), text, sizeof(text));
		g_particleShaderManager.m_testParticleShader->cullDistance = (float)atof(text);

		// Attached
		if (SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_ATTACHED, BM_GETCHECK, 0, 0))
			g_particleShaderManager.m_testParticleShader->attached = true;
		else
			g_particleShaderManager.m_testParticleShader->attached = false;
		
		// Texture
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TEXTURE), text, sizeof(text));
		strcpy(stage->textureName, text);
		if (stage->texture)
		{
			if (stricmp(stage->texture->m_szName, stage->textureName))
				SAFE_RELEASE(stage->texture);
		}
				
		// Anim Frames
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ANIM_FRAMES), text, sizeof(text));
		stage->numFrames = atoi(text);

		// Anim Fps
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ANIM_FPS), text, sizeof(text));
		stage->animFps = atoi(text);

		// BlendFunc
		sel = SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_GETCURSEL, 0, 0);
		stage->blendFunc = sel;

		// AlphaFunc
		sel = SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_GETCURSEL, 0, 0);
		stage->alphaFunc = sel;

		// Shader Func
		sel = SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_SHADER, CB_GETCURSEL, 0, 0);
		stage->shaderFunc = sel;
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SHADER_PARMS), text, sizeof(text));
		ParseVectors(text, 4, stage->shaderFuncValue);

		// Color
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_COLOR), text, sizeof(text));
		ParseVectors(text, 4, stage->color);

		// Fade Color
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_FADE_COLOR), text, sizeof(text));
		ParseVectors(text, 4, stage->fadeColor);
		// Fade
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_FADE), text, sizeof(text));
		stage->fade = (float)atof(text);


		// Count
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_COUNT), text, sizeof(text));        
		stage->count = atoi(text);

		// Time
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TIME), text, sizeof(text));
		stage->time = (float)atof(text);

		// Bunching
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_BUNCHING), text, sizeof(text));
		stage->bunching = (float)atof(text);

		// Trace
		if (SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_TRACE, BM_GETCHECK, 0, 0))
			stage->trace = true;
		else
			stage->trace = false;

		// Flare
		if (SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_FLARE, BM_GETCHECK, 0, 0))
			stage->flare = true;
		else
			stage->flare = false;

		// Cycles
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CYCLES), text, sizeof(text));
		stage->cycles = atoi(text);

		// Dead time
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DEADTIME), text, sizeof(text));
		stage->deadTime = (float)atof(text);

		// Time offset
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TIMEOFFSET), text, sizeof(text));
		stage->timeOffset = (float)atof(text);

		// Trails
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TRAILS), text, sizeof(text));
        stage->trails = max(min(atoi(text), MAX_PARTICLE_SHADER_STAGES), 0);

		sprintf(text, "%d", stage->trails);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TRAILS), text);

		// Trail time
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TRAILTIME), text, sizeof(text));
		stage->trailTime = (float)atof(text);

		// Trail cut
		if (SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_TRAILCUT, BM_GETCHECK, 0, 0))
			stage->trailCut = true;
		else
			stage->trailCut = false;


		// Gravity
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_GRAVITY), text, sizeof(text));
		stage->gravity = (float)atof(text);

		// Distribution		
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DISTRIBUTION_VALUE), text, sizeof(text));
		if (stage->distribution == DISTRIBUTION_BOX)
			ParseVectors(text, 3, stage->distributionValue);
		else
			ParseVectors(text, 4, stage->distributionValue);

		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_PARTICLE_OFFSET), text, sizeof(text));
		ParseVectors(text, 3, g_particleShaderManager.m_testParticleShader->v_Viewvalue);

		// Initial angle
		if (SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_INITIAL_ANGLE, BM_GETCHECK, 0, 0))
			stage->hasInitialAngle = true;
		else
			stage->hasInitialAngle = false;
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_INITIAL_ANGLE), text, sizeof(text));
		stage->initialAngle = (float)atof(text);

		// Offset
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_OFFSET), text, sizeof(text));
		ParseVectors(text, 3, stage->offset);

		// Direction / Orientation
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DIRECTION_VALUE), text, sizeof(text));
		stage->directionValue[0] = (float)atof(text);

		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DIRECTION_VECTOR), text, sizeof(text));
		ParseVectors(text, 3, &stage->directionValue[1]);

		// Speed0, Speed1
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SPEED0), text, sizeof(text));
		stage->speed.start = (float)atof(text);
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SPEED1), text, sizeof(text));
		stage->speed.end = (float)atof(text);

		// Rotation0, Rotation1
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ROTATION0), text, sizeof(text));
		stage->rotation.start = (float)atof(text);
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ROTATION1), text, sizeof(text));
		stage->rotation.end = (float)atof(text);

		// Size0, Size1
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SIZE0), text, sizeof(text));
		stage->size.start = (float)atof(text);
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SIZE1), text, sizeof(text));
		stage->size.end = (float)atof(text);


		// Aspect0, Aspect1
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ASPECT0), text, sizeof(text));
		stage->aspect.start = (float)atof(text);
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ASPECT1), text, sizeof(text));
		stage->aspect.end = (float)atof(text);




		// Custom Path
		sel = SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_GETCURSEL, 0, 0);
		stage->customPath = sel;
		GetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CUSTOM_PATH_PARMS), text, sizeof(text));
		if (stage->customPath == CUSTOM_PATH_CONE)
			ParseVectors(text, 3, stage->customPathValue);
		else if (stage->customPath == CUSTOM_PATH_SPHERICAL || stage->customPath == CUSTOM_PATH_FILES)
			ParseVectors(text, 3, stage->customPathValue);
		else if (stage->customPath == CUSTOM_PATH_HELIX)
			ParseVectors(text, 5, stage->customPathValue);
		
		// 새 파라미터들로 테스트 파티클 개체 리셋!
        g_particleEntityManager.ResetAllParticles();
	}
	else // Data -> Control
	{
		// File
		sprintf(text, "%s%s", PARTICLE_EDIT_PATH, g_particleShaderManager.m_testParticleShader->filename);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_PARTICLE_FILE), text);

		// Particle
		sel = SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_FINDSTRING, -1, (LPARAM)g_particleShaderManager.m_testParticleShader->name);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_SETCURSEL, sel, 0);

		// Depthhack
		sprintf(text, "%.3f", g_particleShaderManager.m_testParticleShader->depthHack);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DEPTHHACK), text);

		// CullDistance
		sprintf(text, "%.3f", g_particleShaderManager.m_testParticleShader->cullDistance);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CULL_DISTANCE), text);

		// Attached
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_ATTACHED, BM_SETCHECK, g_particleShaderManager.m_testParticleShader->attached, 0);

		// Stages
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_LIST_STAGES, LB_RESETCONTENT, 0, 0);
		for (i=0; i < g_particleShaderManager.m_testParticleShader->numStages; i++)
		{
			if (!g_particleShaderManager.m_testParticleShader->stages[i].show)
				sprintf(text, "stage %02d (HIDE)", i);
			else
				sprintf(text, "stage %02d", i);
			SendDlgItemMessage(m_hDlgParticleEditor, IDC_LIST_STAGES, LB_ADDSTRING, 0, (LPARAM)text);
		}
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_LIST_STAGES, LB_SETCURSEL, m_testParticleStage, 0);

		// Texture
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TEXTURE), stage->textureName);
		
		// Anim Frames
		sprintf(text, "%d", stage->numFrames);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ANIM_FRAMES), text);

		// Anim Fps
		sprintf(text, "%d", stage->animFps);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ANIM_FPS), text);

		// BlendFunc
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_SETCURSEL, stage->blendFunc, 0);

		// AlphaFunc
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_SETCURSEL, stage->alphaFunc, 0);

		// ShaderFunc
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_SHADER, CB_SETCURSEL, stage->shaderFunc, 0);
		sprintf(text, "%.3f %.3f %.3f %.3f", stage->shaderFuncValue[0], stage->shaderFuncValue[1], stage->shaderFuncValue[2], stage->shaderFuncValue[3]);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SHADER_PARMS), text);

		// Color
		sprintf(text, "%.3f %.3f %.3f %.3f", stage->color.x, stage->color.y, stage->color.z, stage->color.w);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_COLOR), text);
		m_sampleColor = RGB((int)(255 * stage->color.x), (int)(255 * stage->color.y), (int)(255 * stage->color.z));
		InvalidateRect(GetDlgItem(m_hDlgParticleEditor, IDC_COLOR_SAMPLE), NULL, TRUE);

		// Fade Color
		sprintf(text, "%.3f %.3f %.3f %.3f", stage->fadeColor.x, stage->fadeColor.y, stage->fadeColor.z, stage->fadeColor.w);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_FADE_COLOR), text);
		m_sampleFadeColor = RGB((int)(255 * stage->fadeColor.x), (int)(255 * stage->fadeColor.y), (int)(255 * stage->fadeColor.z));
		InvalidateRect(GetDlgItem(m_hDlgParticleEditor, IDC_FADE_COLOR_SAMPLE), NULL, TRUE);
		// Fade
		sprintf(text, "%.3f", stage->fade);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_FADE), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_FADE, TBM_SETPOS, TRUE, (LPARAM)(stage->fade / MAX_FADE * 1000.f));



		// Count
		sprintf(text, "%d", stage->count);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_COUNT), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_COUNT, TBM_SETPOS, TRUE, (LPARAM)((float)stage->count / MAX_COUNT * 1000.f));

		// Time
		sprintf(text, "%.3f", stage->time);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TIME), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_TIME, TBM_SETPOS, TRUE, (LPARAM)(stage->time / MAX_TIME * 1000.f));

		// Bunching
		sprintf(text, "%.3f", stage->bunching);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_BUNCHING), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_BUNCHING, TBM_SETPOS, TRUE, (LPARAM)(stage->bunching / MAX_BUNCHING * 1000.f));

		// Trace
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_TRACE, BM_SETCHECK, stage->trace, 0);

		// Flare
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_FLARE, BM_SETCHECK, stage->flare, 0);

		// Cycles
		sprintf(text, "%d", stage->cycles);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CYCLES), text);

		// Dead time
		sprintf(text, "%.3f", stage->deadTime);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DEADTIME), text);

		// Time offset
		sprintf(text, "%.3f", stage->timeOffset);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TIMEOFFSET), text);

		// Trails
		sprintf(text, "%d", stage->trails);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TRAILS), text);

		// Trail time
		sprintf(text, "%.3f", stage->trailTime);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TRAILTIME), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_TRAILTIME, TBM_SETPOS, TRUE, (LPARAM)(stage->trailTime / MAX_TRAILTIME * 1000.f));

		// Trail cut
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_TRAILCUT, BM_SETCHECK, stage->trailCut, 0);
		// Gravity
		sprintf(text, "%.3f", stage->gravity);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_GRAVITY), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_GRAVITY, TBM_SETPOS, TRUE, (LPARAM)((stage->gravity / MAX_GRAVITY + 1.f) * 0.5f * 1000.f));

		// Distribution
		CheckRadioButton(m_hDlgParticleEditor, IDC_RADIO_DISTRIBUTION_BOX, IDC_RADIO_DISTRIBUTION_CYLINDER, 
			IDC_RADIO_DISTRIBUTION_BOX + stage->distribution);

		if (stage->distribution == DISTRIBUTION_BOX)
			sprintf(text, "%.3f %.3f %.3f", stage->distributionValue[0], stage->distributionValue[1], stage->distributionValue[2]);
		else
			sprintf(text, "%.3f %.3f %.3f %.3f", stage->distributionValue[0], stage->distributionValue[1], stage->distributionValue[2], stage->distributionValue[3]);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DISTRIBUTION_VALUE), text);

		// Initial angle
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_INITIAL_ANGLE, BM_SETCHECK, stage->hasInitialAngle, 0);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_INITIAL_ANGLE), stage->hasInitialAngle);
		sprintf(text, "%.3f", stage->initialAngle);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_INITIAL_ANGLE), text);
		
		// Offset
		sprintf(text, "%.3f %.3f %.3f", stage->offset.x, stage->offset.y, stage->offset.z);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_OFFSET), text);

		// Direction / Orientation
		CheckRadioButton(m_hDlgParticleEditor, IDC_RADIO_DIRECTION_CONE, IDC_RADIO_DIRECTION_OUTWARD, 
			IDC_RADIO_DIRECTION_CONE + stage->direction);

		sprintf(text, "%.3f", stage->directionValue[0]);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DIRECTION_VALUE), text);

		sprintf(text, "%.3f %.3f %.3f", stage->directionValue[1], stage->directionValue[2], stage->directionValue[3]);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DIRECTION_VECTOR), text);

		if (stage->direction == DIRECTION_CONE)
			SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_DIRECTION_VALUE), "Angle");
		else
			SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_DIRECTION_VALUE), "Bias");

		CheckRadioButton(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_VIEW, IDC_RADIO_ORIENTATION_Z, 
			IDC_RADIO_ORIENTATION_VIEW + stage->orientation);

		// Speed0, Speed1
		sprintf(text, "%.3f", stage->speed.start);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SPEED0), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_SPEED0, TBM_SETPOS, TRUE, (LPARAM)((stage->speed.start / MAX_SPEED + 1.f) * 0.5f * 1000.f));
		sprintf(text, "%.3f", stage->speed.end);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SPEED1), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_SPEED1, TBM_SETPOS, TRUE, (LPARAM)((stage->speed.end / MAX_SPEED + 1.f) * 0.5f * 1000.f));

		// Rotation0, Rotation1
		sprintf(text, "%.3f", stage->rotation.start);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ROTATION0), text);		
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_ROTATION0, TBM_SETPOS, TRUE, (LPARAM)(stage->rotation.start / MAX_ROTATION * 1000.f));
		sprintf(text, "%.3f", stage->rotation.end);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ROTATION1), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_ROTATION1, TBM_SETPOS, TRUE, (LPARAM)(stage->rotation.end / MAX_ROTATION * 1000.f));

		// Size0, Size1
		sprintf(text, "%.3f", stage->size.start);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SIZE0), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_SIZE0, TBM_SETPOS, TRUE, (LPARAM)(stage->size.start / MAX_SIZE * 1000.f));
		sprintf(text, "%.3f", stage->size.end);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SIZE1), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_SIZE1, TBM_SETPOS, TRUE, (LPARAM)(stage->size.end / MAX_SIZE * 1000.f));


		// Aspect0, Aspect1
		sprintf(text, "%.3f", stage->aspect.start);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ASPECT0), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_ASPECT0, TBM_SETPOS, TRUE, (LPARAM)(stage->aspect.start / MAX_ASPECT * 1000.f));
		sprintf(text, "%.3f", stage->aspect.end);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ASPECT1), text);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_SLIDER_ASPECT1, TBM_SETPOS, TRUE, (LPARAM)(stage->aspect.end / MAX_ASPECT * 1000.f));

		// Custom Path
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_SETCURSEL, stage->customPath, 0);
		if (stage->customPath == CUSTOM_PATH_CONE)
			sprintf(text, "%.3f %.3f %.3f", 
				stage->customPathValue[0], stage->customPathValue[1], stage->customPathValue[2]);
		else if (stage->customPath == CUSTOM_PATH_SPHERICAL || stage->customPath == CUSTOM_PATH_FILES)
			sprintf(text, "%.3f %.3f %.3f", 
				stage->customPathValue[0], stage->customPathValue[1], stage->customPathValue[2]);
		else if (stage->customPath == CUSTOM_PATH_HELIX)
			sprintf(text, "%.3f %.3f %.3f %.3f %.3f", 
				stage->customPathValue[0], stage->customPathValue[1], stage->customPathValue[2], stage->customPathValue[3], stage->customPathValue[4]);		
		else
			sprintf(text, "");
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CUSTOM_PATH_PARMS), text);

		switch (stage->customPath)
		{
			case CUSTOM_PATH_CONE:
				SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_CUSTOM_PATH_PARMS_DESC), "radialSpeed innerConeSize outerConeSize");
				break;
			case CUSTOM_PATH_SPHERICAL:
			case CUSTOM_PATH_FILES:
				SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_CUSTOM_PATH_PARMS_DESC), "radialSpeed axialSpeed size");
				break;
			case CUSTOM_PATH_HELIX:
				SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_CUSTOM_PATH_PARMS_DESC), "radialSpeed axialSpeed sizeX sizeY sizeZ");
				break;
			case CUSTOM_PATH_STANDARD:
				SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_CUSTOM_PATH_PARMS_DESC), "");
				break;
		}

		sprintf(text, "%.3f %.3f %.3f", g_particleShaderManager.m_testParticleShader->v_Viewvalue.x, g_particleShaderManager.m_testParticleShader->v_Viewvalue.y, g_particleShaderManager.m_testParticleShader->v_Viewvalue.z);		
//		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_VIEW_PARTICLE_OFFSET), text);
		SetWindowText(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_PARTICLE_OFFSET), text);

		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_WIREFRAME, BM_SETCHECK, (WPARAM)g_particleEntityManager.m_showWireFrame, 0);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_FREEZE, BM_SETCHECK, (WPARAM)g_particleEntityManager.m_freeze, 0);
		SendDlgItemMessage(m_hDlgParticleEditor, IDC_CHECK_FIX_POSITION, BM_SETCHECK, (WPARAM)g_particleEntityManager.m_fixPosition, 0);


		// 박스 로테이트를 위한 다이알로그 초기화 ///////////////////////////////////////////////////////////////////////




		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TEXTURE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ANIM_FRAMES), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ANIM_FPS), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_COMBO_SHADER), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SHADER_PARMS), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_COLOR), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_FADE_COLOR), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_FADE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_COUNT), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TIME), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_BUNCHING), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CYCLES), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DEADTIME), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TIMEOFFSET), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TRAILS), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_TRAILTIME), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_GRAVITY), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_DISTRIBUTION_BOX), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_DISTRIBUTION_SPHERE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_DISTRIBUTION_CYLINDER), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_DIRECTION_CONE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_DIRECTION_OUTWARD), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_VIEW), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_VIEWY), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_AIMED), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_AIMED_Y), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_X), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_Y), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_RADIO_ORIENTATION_Z), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_CHECK_INITIAL_ANGLE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_OFFSET), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DISTRIBUTION_VALUE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_PARTICLE_OFFSET), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DIRECTION_VECTOR), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_DIRECTION_VALUE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SPEED0), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SPEED1), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ROTATION0), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ROTATION1), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SIZE0), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_SIZE1), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ASPECT0), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_ASPECT1), stage->show);

        EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH), stage->show);
		EnableWindow(GetDlgItem(m_hDlgParticleEditor, IDC_EDIT_CUSTOM_PATH_PARMS), stage->show);
	}
}



static BOOL NewParticleDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HWND		hTemp;

    char				buffer[16384];

	char		*ptr;
	int			count;
	int			i;

	switch (msg)
	{
		case WM_INITDIALOG:
			// 카피용 파티클 리스트 만들기
			hTemp = GetDlgItem(hWnd, IDC_COMBO_PARTICLE);

			count = g_particleShaderManager.GetParticleNameList(buffer, sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendMessage(hTemp, CB_ADDSTRING, 0, (LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}
			SendMessage(hTemp, CB_SETCURSEL, 0, 0);

			EnableWindow(hTemp, false);
			
			// 파티클 파일 리스트 만들기
			hTemp = GetDlgItem(hWnd, IDC_COMBO_PARTICLE_FILE);

			count = GetFileList(PARTICLE_EDIT_PATH, ".txt", buffer, sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendMessage(hTemp, CB_ADDSTRING, 0, (LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}
			SendMessage(hTemp, CB_SETCURSEL, 0, 0);
			
			CenterWindow(hWnd, NULL);
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDC_CHECK_COPY_FROM:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					EnableWindow(GetDlgItem(hWnd, IDC_COMBO_PARTICLE), check);
					return TRUE;
				}
				case IDOK:
				{
					GetWindowText(GetDlgItem(hWnd, IDC_EDIT_PARTICLE_NAME), g_effectEditor.m_szNewParticleName, sizeof(g_effectEditor.m_szNewParticleName));
					if (!g_effectEditor.m_szNewParticleName[0])
					{
						MessageBox(hWnd, "Particle name length must be greater than 0", "Error", MB_OK | MB_ICONSTOP);
						return TRUE;
					}

					if (g_particleShaderManager.IsExistParticleName(g_effectEditor.m_szNewParticleName))
					{
						MessageBox(hWnd, "Same particle name already exist", "Error", MB_OK | MB_ICONSTOP);
						return TRUE;
					}
					
					int check = SendMessage(GetDlgItem(hWnd, IDC_CHECK_COPY_FROM), BM_GETCHECK, 0, 0);
					if (check)
						GetWindowText(GetDlgItem(hWnd, IDC_COMBO_PARTICLE), g_effectEditor.m_szNewParticleCopyName, sizeof(g_effectEditor.m_szNewParticleCopyName));
					else
						g_effectEditor.m_szNewParticleCopyName[0] = 0;

					GetWindowText(GetDlgItem(hWnd, IDC_COMBO_PARTICLE_FILE), g_effectEditor.m_szNewParticleFilename, sizeof(g_effectEditor.m_szNewParticleFilename));

					EndDialog(hWnd, 1);
					return TRUE;
				}
				case IDCANCEL:
				{
					EndDialog(hWnd, 0);
					return TRUE;
				}
			}
			break;
	}

	return FALSE;
}

static LRESULT SampleColorWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT		ps;
	RECT			rect;
	HDC				hDC;
	HBRUSH			hBrush;

	switch (msg)
	{
		case WM_PAINT:
			hBrush = CreateSolidBrush(g_effectEditor.m_sampleColor);

			hDC = BeginPaint(hWnd, &ps);

			SelectObject(hDC, hBrush);

			GetClientRect(hWnd, &rect);
			FillRect(hDC, &rect, hBrush);

			EndPaint(hWnd, &ps);

			DeleteObject(hBrush);		
			return 0;
	}

	return CallWindowProc(g_effectEditor.m_sampleColorWndProc, hWnd, msg, wParam, lParam);
}


static LRESULT SampleFadeColorWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			RECT rect;	
			HBRUSH hBrush;
			HDC hDC;

			hDC = BeginPaint(hWnd, &ps);

			hBrush = CreateSolidBrush(g_effectEditor.m_sampleFadeColor);
			SelectObject(hDC, hBrush);

			GetClientRect(hWnd, &rect);
			FillRect(hDC, &rect, hBrush);

			EndPaint(hWnd, &ps);

			DeleteObject(hBrush);
			return 0;
		}
	}

	return CallWindowProc(g_effectEditor.m_sampleFadeColorWndProc, hWnd, msg, wParam, lParam);
}

static BOOL RenameDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	char text[256];
	int index;

	switch (msg)
	{
		case WM_INITDIALOG:
			// 현재 파티클 이름 가져 오기 
			index = SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_FINDSTRING, -1, (LPARAM)g_particleShaderManager.m_testParticleShader->name);
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_GETLBTEXT, (WPARAM)index, (LPARAM)text);

			// 현재 파티클 이름 보여주기 
			SetWindowText(GetDlgItem(hWnd, IDC_EDIT_OLDNAME), text);

			CenterWindow(hWnd, NULL);
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDOK:
					GetWindowText(GetDlgItem(hWnd, IDC_EDIT_NEWNAME), g_effectEditor.m_szNewParticleName, sizeof(g_effectEditor.m_szNewParticleName));

					if( !g_effectEditor.m_szNewParticleName[0])
					{	// 이름이 없을 경우
						MessageBox(hWnd, "Particle name length must be greater than 0", "Error", MB_OK | MB_ICONSTOP);
						return TRUE;
					}

					if (g_particleShaderManager.IsExistParticleName(g_effectEditor.m_szNewParticleName))
					{	// 존재한다
						MessageBox(hWnd, "Same particle name already exist", "Error", MB_OK | MB_ICONSTOP);		
						return TRUE;
					}

					EndDialog(hWnd, 1);
					return TRUE;
				case IDCANCEL:
					EndDialog(hWnd, 0);
					return TRUE;
			}
	}

	return FALSE;
}

static BOOL ParticleEditorDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	static OPENFILENAME	ofn;
	static CHOOSECOLOR	cc;
	static COLORREF		crCustomColors[16];
	RECT				rect, parentRect;
	float				red, green, blue, alpha;
	char				text[64];

	char				buffer[16384];

	char				*ptr;
	int					count;
	int					i;

	switch (msg)
	{
		case WM_INITDIALOG:
			GetWindowRect(g_effectEditor.m_hEffectEditorWnd, &parentRect);
			GetWindowRect(g_effectEditor.m_hTabCtrl, &rect);
			OffsetRect(&rect, -parentRect.left, -parentRect.top);
			SetWindowPos(hWnd, HWND_TOP, rect.left+1, rect.top+1, 0, 0, SWP_NOSIZE);

			g_effectEditor.m_hDlgParticleEditor = hWnd;
		
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_RESETCONTENT, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_ADDSTRING, 0, (LPARAM)"NO BLENDFUNC");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_ADDSTRING, 0, (LPARAM)"BLEND");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_ADDSTRING, 0, (LPARAM)"ADD");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_ADDSTRING, 0, (LPARAM)"ADDBLEND");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_ADDSTRING, 0, (LPARAM)"MODULATE");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_ADDSTRING, 0, (LPARAM)"MODULATE2X");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_BLENDFUNC, CB_SETCURSEL, 0, 0);

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_RESETCONTENT, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_ADDSTRING, 0, (LPARAM)"NO ALPHAFUNC");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_ADDSTRING, 0, (LPARAM)"GT0");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_ADDSTRING, 0, (LPARAM)"GE128");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_ADDSTRING, 0, (LPARAM)"LT128");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_ALPHAFUNC, CB_SETCURSEL, 0, 0);

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_RESETCONTENT, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_ADDSTRING, 0, (LPARAM)"Standard");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_ADDSTRING, 0, (LPARAM)"Cone");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_ADDSTRING, 0, (LPARAM)"Spherical");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_ADDSTRING, 0, (LPARAM)"Files");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_ADDSTRING, 0, (LPARAM)"Helix");			
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_CUSTOM_PATH, CB_SETCURSEL, 0, 0);

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_SHADER, CB_RESETCONTENT, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_SHADER, CB_ADDSTRING, 0, (LPARAM)"NO SHADER");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_SHADER, CB_ADDSTRING, 0, (LPARAM)"BumpEnvMap");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_SHADER, CB_ADDSTRING, 0, (LPARAM)"HeatHaze");
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_SHADER, CB_SETCURSEL, 0, 0);

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_FADE, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_COUNT, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_TIME, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_BUNCHING, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_TRAILTIME, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_GRAVITY, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_SPEED0, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_SPEED1, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_ROTATION0, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_ROTATION1, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_SIZE0, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_SIZE1, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));

			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_ASPECT0, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_SLIDER_ASPECT1, TBM_SETRANGE, 0, (LPARAM)MAKELONG(0, 1000));
			
			g_effectEditor.m_sampleColorWndProc = (WNDPROC)SetWindowLong(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_COLOR_SAMPLE), GWL_WNDPROC, (LONG)SampleColorWndProc);
			g_effectEditor.m_sampleFadeColorWndProc = (WNDPROC)SetWindowLong(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_FADE_COLOR_SAMPLE), GWL_WNDPROC, (LONG)SampleFadeColorWndProc);
			
			SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_RESETCONTENT, 0, 0);
			count = g_particleShaderManager.GetParticleNameList(buffer, sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_ADDSTRING, 0, (LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}
			
			if (!g_particleShaderManager.m_testParticleShader)
			{
				// 첫번째 파티클을 선택
				SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_SETCURSEL, 0, 0);
				SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_GETLBTEXT, 0, (LPARAM)text);
				g_particleShaderManager.m_testParticleShader = g_particleShaderManager.FindParticleShader(text);
			}


			g_effectEditor.UpdateParticleData(false);
            SendMessage(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_CHECK_EFFECT_ON_OFF), BM_SETCHECK, BST_CHECKED, 0);
			return TRUE;
		case WM_CLOSE:
            if (MessageBox(NULL, "정말로 끝내겠습니까?", "종료", MB_YESNO) == IDNO) return 0;
			return TRUE;
		case WM_DESTROY:
			SetWindowLong(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_COLOR_SAMPLE), GWL_WNDPROC, (LONG)g_effectEditor.m_sampleColorWndProc);
			SetWindowLong(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_FADE_COLOR_SAMPLE), GWL_WNDPROC, (LONG)g_effectEditor.m_sampleFadeColorWndProc);
			return TRUE;		
		case WM_HSCROLL:
			switch (GetDlgCtrlID((HWND)lParam))
			{
				case IDC_SLIDER_COUNT:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%d", (int)((pos / 1000.f) * MAX_COUNT));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_COUNT), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_FADE:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_FADE));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_FADE), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_TIME:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_TIME));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_TIME), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_BUNCHING:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_BUNCHING));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_BUNCHING), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_TRAILTIME:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_TRAILTIME));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_TRAILTIME), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_GRAVITY:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)(((pos / 1000.f) - 0.5f) * 2.f * MAX_GRAVITY));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_GRAVITY), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_SPEED0:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)(((pos / 1000.f) - 0.5f) * 2.f * MAX_SPEED));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_SPEED0), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_SPEED1:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)(((pos / 1000.f) - 0.5f) * 2.f * MAX_SPEED));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_SPEED1), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_ROTATION0:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_ROTATION));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_ROTATION0), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_ROTATION1:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_ROTATION));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_ROTATION1), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_SIZE0:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_SIZE));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_SIZE0), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_SIZE1:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_SIZE));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_SIZE1), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}

				case IDC_SLIDER_ASPECT0:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_ASPECT));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_ASPECT0), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_SLIDER_ASPECT1:
				{
					int pos = SendMessage((HWND)lParam, TBM_GETPOS, 0, 0);
					sprintf(text, "%.3f", (float)((pos / 1000.f) * MAX_ASPECT));
					SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_ASPECT1), text);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
			}			
			break;
		case WM_NOTIFY:
			switch (LOWORD(wParam))
			{
				case IDC_SPIN_CYCLES:
				{
					LPNMUPDOWN pnmud = (LPNMUPDOWN)lParam;
					if (pnmud->hdr.code == UDN_DELTAPOS)
					{
						int value;
						
						GetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_CYCLES), text, sizeof(text));
						value = atoi(text) - pnmud->iDelta;
						value = max(value, 0);

						sprintf(text, "%d", value);
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_CYCLES), text);
						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}
				case IDC_SPIN_TRAILS:
				{
					LPNMUPDOWN pnmud = (LPNMUPDOWN)lParam;
					if (pnmud->hdr.code == UDN_DELTAPOS)
					{
						int value;
						
						GetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_TRAILS), text, sizeof(text));	
						value = atoi(text) - pnmud->iDelta;
						value = max(min(value, MAX_PARTICLE_TRAILS), 0);

						sprintf(text, "%d", value);
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_TRAILS), text);
						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}
			}
			return FALSE;
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
                case IDC_CHECK_EFFECT_ON_OFF:
                    {
                        bool checked = true;
                        if (BST_CHECKED != SendMessage((HWND)lParam, BM_GETCHECK, IDC_CHECK_EFFECT_ON_OFF, 0))
                            checked = false;

                        g_particleEntityManager.SetVisible(g_particleEntityManager.m_hTestParticle, checked);
                    }
                    return TRUE;
				case IDC_COMBO_PARTICLE:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
						SendMessage((HWND)lParam, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)text);
						g_particleShaderManager.m_testParticleShader = g_particleShaderManager.FindParticleShader(text);
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_LIST_STAGES, LB_SETCURSEL, 0, 0);
						g_effectEditor.m_testParticleStage = 0;
						g_effectEditor.UpdateParticleData(false);
						g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle, g_particleShaderManager.m_testParticleShader->name);
					}
					return TRUE;
				}
				case IDC_COMBO_BLENDFUNC:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
						g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].blendFunc = sel;
						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}
				case IDC_COMBO_ALPHAFUNC:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
						g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].alphaFunc = sel;
						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}
				case IDC_COMBO_SHADER:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
//						g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].shader = sel;
						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}
				case IDC_COMBO_CUSTOM_PATH:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
						g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].customPath = sel;
						g_effectEditor.UpdateParticleData(false);						
						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}
				case IDC_LIST_STAGES:
				{
					if (HIWORD(wParam) == LBN_SELCHANGE)
					{
						g_effectEditor.m_testParticleStage = SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_LIST_STAGES, LB_GETCURSEL, 0, 0);
						g_effectEditor.UpdateParticleData(false);
					}
					return TRUE;
				}
				case IDC_CHECK_ATTACHED:
				{
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_CHECK_TRACE:
				{
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_CHECKFADE:
				{
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_CHECK_TRAILCUT:
				{
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_CHECK_FLARE:
				{
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_CHECK_INITIAL_ANGLE:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					EnableWindow(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_INITIAL_ANGLE), check);
					g_effectEditor.UpdateParticleData();
					return TRUE;
				}
				case IDC_RADIO_DISTRIBUTION_BOX:
				case IDC_RADIO_DISTRIBUTION_SPHERE:
				case IDC_RADIO_DISTRIBUTION_CYLINDER:
				{


					g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].distribution = 
						(int)LOWORD(wParam) - IDC_RADIO_DISTRIBUTION_BOX;
					g_effectEditor.UpdateParticleData(false);
					g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle);
					return TRUE;
				}
				case IDC_RADIO_DIRECTION_CONE:
				case IDC_RADIO_DIRECTION_OUTWARD:
				{
					g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].direction =
						(int)LOWORD(wParam) - IDC_RADIO_DIRECTION_CONE;
					g_effectEditor.UpdateParticleData(false);
					g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle);
					return TRUE;
				}
				case IDC_RADIO_ORIENTATION_VIEW:
				case IDC_RADIO_ORIENTATION_VIEWY:
				case IDC_RADIO_ORIENTATION_AIMED:
				case IDC_RADIO_ORIENTATION_AIMED_Y:
				case IDC_RADIO_ORIENTATION_X:
				case IDC_RADIO_ORIENTATION_Y:
				case IDC_RADIO_ORIENTATION_Z:
				{


					g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].orientation =
						(int)LOWORD(wParam) - IDC_RADIO_ORIENTATION_VIEW;
					g_effectEditor.UpdateParticleData(false);
					g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle);
					return TRUE;
				}
//				case IDC_ENVELOPE_SPEED:
//				case IDC_ENVELOPE_ROTATION:
//				case IDC_ENVELOPE_SIZE:
//				case IDC_ENVELOPE_ASPECT:
//				{
///*					if (DialogBox((HINSTANCE)GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_ENVELOPE_EDIT), 
//						hWnd, (DLGPROC)EnvelopeEditDlgProc))
//					{
//
//					}
//					return TRUE;*/
//				}
				case IDC_TEXTURE:
				{
                    char filename[256] = {0};
                    char fullfilename[1024] = {0};
                    char initialDir[1024] = {0};
                    char cwd[1024] = {0};

                    _getcwd(cwd, sizeof(cwd));
                    sprintf(initialDir, "%s\\Data\\Effect\\Tex", cwd);
					//memset( filename, 0, sizeof( filename ) );
                    memset(&ofn, 0, sizeof(OPENFILENAME));
                    ofn.lStructSize = sizeof(OPENFILENAME);
                    ofn.lpstrFileTitle = filename;
                    ofn.nMaxFileTitle = sizeof(filename);
                    ofn.lpstrTitle = "Find Texture File..";
                    ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
                    ofn.hwndOwner = hWnd;
                    ofn.lpstrFilter = "Texture Files (*.DDS, *.GTX)\0*.dds;*.gtx\0All Files (*.*)\0*.*\0\0";
                    ofn.lpstrInitialDir = initialDir;
                    ofn.lpstrFile = fullfilename;
                    ofn.nMaxFile = sizeof(fullfilename);

                    if (GetOpenFileName(&ofn) == IDOK)
                    {
						// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
                        _chdir(cwd);
                        sprintf(text, "Data\\Effect\\Tex\\%s", filename);
                        SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_TEXTURE), text);
                        g_effectEditor.UpdateParticleData();
                    }

					return TRUE;
				}
				case IDC_COLOR:
				{
					GetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_COLOR), text, sizeof(text));
					sscanf(text, "%f %f %f %f", &red, &green, &blue, &alpha);

					memset(&cc, 0, sizeof(cc));
					cc.lStructSize = sizeof(cc);
					cc.hwndOwner = hWnd;
					cc.rgbResult = RGB((int)(red * 255), (int)(green * 255), (int)(blue * 255));
					cc.lpCustColors = crCustomColors;
					cc.Flags = CC_RGBINIT | CC_FULLOPEN;					
					if (ChooseColor(&cc) == IDOK)
					{
						red = GetRValue(cc.rgbResult) / 255.f;
						green = GetGValue(cc.rgbResult) / 255.f;
						blue = GetBValue(cc.rgbResult) / 255.f;

						sprintf(text, "%.3f %.3f %.3f %.3f", red, green, blue, alpha);
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_COLOR), text);

						g_effectEditor.m_sampleColor = cc.rgbResult;
						InvalidateRect(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_COLOR_SAMPLE), NULL, TRUE);
						
						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}

				case IDC_FADE_COLOR:
				{
					GetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_FADE_COLOR), text, sizeof(text));
					sscanf(text, "%f %f %f %f", &red, &green, &blue, &alpha);
					
					memset(&cc, 0, sizeof(cc));
					cc.lStructSize = sizeof(cc);
					cc.hwndOwner = hWnd;
					cc.rgbResult = RGB((int)(red * 255), (int)(green * 255), (int)(blue * 255));
					cc.lpCustColors = crCustomColors;
					cc.Flags = CC_RGBINIT | CC_FULLOPEN;					
					if (ChooseColor(&cc) == IDOK)
					{
						red = GetRValue(cc.rgbResult) / 255.f;
						green = GetGValue(cc.rgbResult) / 255.f;
						blue = GetBValue(cc.rgbResult) / 255.f;

						sprintf(text, "%.3f %.3f %.3f %.3f", red, green, blue, alpha);
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_EDIT_FADE_COLOR), text);

						g_effectEditor.m_sampleFadeColor = cc.rgbResult;
						InvalidateRect(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_FADE_COLOR_SAMPLE), NULL, TRUE);

						g_effectEditor.UpdateParticleData();
					}
					return TRUE;
				}
				case IDC_ADD_STAGE:
				{
					if (g_particleShaderManager.m_testParticleShader->numStages == MAX_PARTICLE_SHADER_STAGES)
					{
						MessageBox(hWnd, "No more particle shader stage", "Notification", MB_OK | MB_ICONSTOP);
						TRACE("MAX_PARTICLE_SHADER_STAGES\n");
						return TRUE;
					}

					if (MessageBox(hWnd, "Are you sure you want to copy this stage ?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						g_particleShaderManager.CopyStage(g_particleShaderManager.m_testParticleShader, g_effectEditor.m_testParticleStage);					
					}
					else
					{
						g_particleShaderManager.AddStage(g_particleShaderManager.m_testParticleShader);												
					}					
					g_effectEditor.UpdateParticleData(false);
					//g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle);
					g_particleEntityManager.ResetAllParticles();

					return TRUE;
				}
				case IDC_DEL_STAGE:
				{
					if (g_particleShaderManager.m_testParticleShader->numStages == 1)
					{
						MessageBox(hWnd, "One stage should be exist at least", "Notification", MB_OK | MB_ICONSTOP);
						return TRUE;
					}

					if (MessageBox(hWnd, "Are you sure you want to remove this stage ?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						g_particleShaderManager.DeleteStage(g_particleShaderManager.m_testParticleShader, g_effectEditor.m_testParticleStage);
						if (g_effectEditor.m_testParticleStage == g_particleShaderManager.m_testParticleShader->numStages)
							g_effectEditor.m_testParticleStage = g_particleShaderManager.m_testParticleShader->numStages - 1;
						g_effectEditor.UpdateParticleData(false);
						//g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle);
						g_particleEntityManager.ResetAllParticles();
					}					
					return TRUE;
				}
				case IDC_UP_STAGE:
				case IDC_DOWN_STAGE:
				{
					bool bupdown;
					
					if( (IDC_UP_STAGE == LOWORD(wParam)))
						bupdown = true;
					else
						bupdown = false;
					//if (g_particleShaderManager.m_testParticleShader->numStages == 1)
					//{
					//	MessageBox(hWnd, "One stage should be exist at least", "Notification", MB_OK | MB_ICONSTOP);
					//	return TRUE;
					//}

					if (g_effectEditor.m_testParticleStage== 0  && bupdown == true)
					{
						MessageBox(hWnd, "위로 올리지못함(맨 위이므로)", "Notification", MB_OK | MB_ICONSTOP);
						return TRUE;
					}
					else if (g_particleShaderManager.m_testParticleShader->numStages == g_effectEditor.m_testParticleStage  && bupdown == false)
					{
						MessageBox(hWnd, "아래로 올리지못함(맨 아래이므로)", "Notification", MB_OK | MB_ICONSTOP);
						return TRUE;
					}
					else
//					if (MessageBox(hWnd, "Are you sure you want to remove this stage ?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						g_particleShaderManager.ChangeStage(g_particleShaderManager.m_testParticleShader, g_effectEditor.m_testParticleStage, bupdown);			
						g_effectEditor.UpdateParticleData(false);
						g_particleEntityManager.ResetAllParticles();
					}					
					return TRUE;
				}
				case IDC_HIDE_STAGE:
				{
					g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].show = false;
					g_effectEditor.UpdateParticleData(false);
					return TRUE;
				}
				case IDC_SHOW_STAGE:
				{
					g_particleShaderManager.m_testParticleShader->stages[g_effectEditor.m_testParticleStage].show = true;
					g_effectEditor.UpdateParticleData(false);
					return TRUE;
				}
				case IDC_SHOW_SELECTED_STAGE_ONLY:
				{
					for (i=0; i < g_particleShaderManager.m_testParticleShader->numStages; i++)
					{
						if (i == g_effectEditor.m_testParticleStage)
							g_particleShaderManager.m_testParticleShader->stages[i].show = true;
						else
							g_particleShaderManager.m_testParticleShader->stages[i].show = false;
					}

					g_effectEditor.UpdateParticleData(false);
					return TRUE;
				}
				case IDC_SHOW_ALL_STAGES:
				{
					for (i=0; i < g_particleShaderManager.m_testParticleShader->numStages; i++)
						g_particleShaderManager.m_testParticleShader->stages[i].show = true;						
					g_effectEditor.UpdateParticleData(false);
					return TRUE;
				}
				case IDC_EXTEND:
				{
					g_effectEditor.g_EffectExtend = !g_effectEditor.g_EffectExtend;
					GetClientRect(g_effectEditor.m_hEffectEditorWnd, &rect);
					
					if( g_effectEditor.g_EffectExtend )	// 확장
					{
						// 계산된 크기만큼 탭 컨트롤 크기 변경
						SetWindowPos(g_effectEditor.m_hTabCtrl, NULL, rect.left, rect.top, rect.right+MAX_EXTEND, rect.bottom, SWP_NOZORDER);						
						MoveWindow(g_effectEditor.m_hEffectEditorWnd, rect.left, rect.top, rect.right+MAX_EXTEND+6, g_effectEditor.g_rcTabSize.bottom, TRUE);
					}
					else								// 기본 사이즈 
					{
						// 계산된 크기만큼 탭 컨트롤 크기 변경
						SetWindowPos(g_effectEditor.m_hTabCtrl, NULL, rect.left, rect.top, rect.right-MAX_EXTEND, rect.bottom, SWP_NOZORDER);
						MoveWindow(g_effectEditor.m_hEffectEditorWnd, rect.left, rect.top, rect.right-MAX_EXTEND+6, g_effectEditor.g_rcTabSize.bottom, TRUE);
					}
					return TRUE;
				}
				case IDC_NEW:
				{
					if (DialogBox((HINSTANCE)GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_NEW_PARTICLE), 
						NULL, (DLGPROC)NewParticleDlgProc))
					{
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_ADDSTRING, 0, (LPARAM)g_effectEditor.m_szNewParticleName);
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_SELECTSTRING, 0, (LPARAM)g_effectEditor.m_szNewParticleName);

						g_particleShaderManager.m_testParticleShader = g_particleShaderManager.NewParticleShader(g_effectEditor.m_szNewParticleName, g_effectEditor.m_szNewParticleFilename);

						if (g_effectEditor.m_szNewParticleCopyName[0])
						{
							prtShader_t *src = g_particleShaderManager.FindParticleShader(g_effectEditor.m_szNewParticleCopyName);
							g_particleShaderManager.m_testParticleShader->depthHack = src->depthHack;
							g_particleShaderManager.m_testParticleShader->numStages = src->numStages;
							for (i=0; i < src->numStages; i++)
							{
								memcpy(&g_particleShaderManager.m_testParticleShader->stages[i], &src->stages[i], sizeof(prtShaderStage_t));
								XSystem::SetPath(0, "");
								g_particleShaderManager.m_testParticleShader->stages[i].texture = CTexture::Load(src->stages[i].textureName, 0);
							}
						}
						else
						{
							g_particleShaderManager.AddStage(g_particleShaderManager.m_testParticleShader);
						}


						g_effectEditor.m_testParticleStage = 0;
						g_effectEditor.UpdateParticleData(false);
						g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle, g_effectEditor.m_szNewParticleName);
					}
					return TRUE;
				}
				case IDC_ITEM_BOX:
				{

					return TRUE;
				}
				case IDC_EFFECT_XYZ:
				{

					return TRUE;
				}
				case IDC_SAVE:
				{
					g_effectEditor.UpdateParticleData();
					g_particleShaderManager.WriteParticleShader(g_particleShaderManager.m_testParticleShader->filename);
					return TRUE;
				}
				case IDC_EXPORT_TO_TEXT:
				{
					char filename[256];
					char initialDir[1024];
					char cwd[1024];		

					_getcwd(cwd, sizeof(cwd));
					sprintf(initialDir, "%s\\Data\\Effect\\Sprite", cwd);
					memset(filename, 0, sizeof(filename));
					memset(&ofn, 0, sizeof(OPENFILENAME));
					ofn.lStructSize = sizeof(OPENFILENAME);
					ofn.Flags = OFN_OVERWRITEPROMPT;
					ofn.hwndOwner = hWnd;
					ofn.lpstrFile = filename;
					ofn.lpstrTitle = "Save As...";
					ofn.lpstrFilter = "Text file(.TXT;)\0*.TXT;\0\0";
					ofn.nMaxFile = sizeof(filename);
					ofn.lpstrInitialDir = initialDir;
					if (GetSaveFileName(&ofn) == IDOK)
					{
						// HACK: GetSaveFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
						_chdir(cwd);
						g_effectEditor.UpdateParticleData();
						g_particleShaderManager.WriteParticleShader(g_particleShaderManager.m_testParticleShader->filename, filename);
					}
					return TRUE;
				}
				case IDC_SAVE_ALL:
				{
					g_effectEditor.UpdateParticleData();
					g_particleShaderManager.WriteAllParticleShaders();
					return TRUE;
				}
				case IDC_DELETE:
				{
					if (MessageBox(hWnd, "Are you sure you want to remove this particle ?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						int index;

						index = SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_FINDSTRING, -1, (LPARAM)g_particleShaderManager.m_testParticleShader->name);
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_DELETESTRING, index, 0);
						
						g_particleShaderManager.DeleteParticleShader(g_particleShaderManager.m_testParticleShader);

						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_SETCURSEL, 0, 0);
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_GETLBTEXT, (WPARAM)0, (LPARAM)text);
						g_particleShaderManager.m_testParticleShader = g_particleShaderManager.FindParticleShader(text);
						g_effectEditor.m_testParticleStage = 0;

						g_effectEditor.UpdateParticleData(false);
						
						g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle, g_particleShaderManager.m_testParticleShader->name);
						return TRUE;
					}
					return TRUE;
				}
				case IDC_RENAME:
				{
					if (DialogBox((HINSTANCE)GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_RENAME), 
						NULL, (DLGPROC)RenameDlgProc))
					{
						int index;

						index = SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_FINDSTRING, -1, (LPARAM)g_particleShaderManager.m_testParticleShader->name);
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_GETLBTEXT, (WPARAM)index, (LPARAM)text);
						
						g_particleShaderManager.RenameParticleShader(text, g_effectEditor.m_szNewParticleName);
							
						// 목록에 추가
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_ADDSTRING, 0, (LPARAM)g_effectEditor.m_szNewParticleName);
						// 이전 파티클 이름 목록에서 삭제
						SendDlgItemMessage(g_effectEditor.m_hDlgParticleEditor, IDC_COMBO_PARTICLE, CB_DELETESTRING, 0, (LPARAM)text);

						g_effectEditor.m_testParticleStage = 0;
						
						g_effectEditor.UpdateParticleData(false);
						g_particleEntityManager.ResetParticle(g_particleEntityManager.m_hTestParticle, g_effectEditor.m_szNewParticleName);
					}	
					return TRUE;
				}
				//case IDC_MOVE_POSITIVE_X:
				//	g_particleEntityManager.m_testParticleOffset.x += 5;
				//	g_effectEditor.UpdateParticleData();
				//	g_effectEditor.UpdateParticleData(false);
				//	return TRUE;
				//case IDC_MOVE_NEGATIVE_X:
				//	g_particleEntityManager.m_testParticleOffset.x -= 5;
				//	g_effectEditor.UpdateParticleData();
				//	g_effectEditor.UpdateParticleData(false);
				//	return TRUE;
				//case IDC_MOVE_POSITIVE_Y:
				//	g_particleEntityManager.m_testParticleOffset.y += 5;
				//	g_effectEditor.UpdateParticleData();
				//	g_effectEditor.UpdateParticleData(false);
				//	return TRUE;
				//case IDC_MOVE_NEGATIVE_Y:
				//	g_particleEntityManager.m_testParticleOffset.y -= 5;
				//	g_effectEditor.UpdateParticleData();
				//	g_effectEditor.UpdateParticleData(false);
				//	return TRUE;
				//case IDC_MOVE_POSITIVE_Z:
				//	g_particleEntityManager.m_testParticleOffset.z += 5;
				//	g_effectEditor.UpdateParticleData();
				//	g_effectEditor.UpdateParticleData(false);
				//	return TRUE;
				//case IDC_MOVE_NEGATIVE_Z:
				//	g_particleEntityManager.m_testParticleOffset.z -= 5;
				//	g_effectEditor.UpdateParticleData();
				//	g_effectEditor.UpdateParticleData(false);
				//	return TRUE;
				case IDC_CHECK_WIREFRAME:
					g_particleEntityManager.m_showWireFrame = !g_particleEntityManager.m_showWireFrame;
					return TRUE;
				case IDC_CHECK_FREEZE:
					g_particleEntityManager.m_freeze = !g_particleEntityManager.m_freeze;
					return TRUE;
				case IDC_CHECK_FIX_POSITION:
					g_particleEntityManager.m_fixPosition = !g_particleEntityManager.m_fixPosition;
					return TRUE;
				case IDC_APPLY:
					g_effectEditor.UpdateParticleData();
					g_effectEditor.UpdateParticleData(false); // 슬라이더 조절
					return TRUE;	
			}
			return FALSE;
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////////////////////////////////

void cEffectEditor::UpdateFxData(bool data)
{
	fxShaderStage_t		*stage;
	char				text[1024];
	int					sel;
	int					i;

	if (!g_fxShaderManager.m_testFxShader)
		return;

	stage = &g_fxShaderManager.m_testFxShader->stages[m_testFxStage];

	if( data == true) // Control -> Data
	{
		// Description
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DESCRIPTION), g_fxShaderManager.m_testFxShader->description, sizeof(g_fxShaderManager.m_testFxShader->description));

		// EffectBone
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_EFFECTBONE), text, sizeof(text));
		stage->effectBoneIndex = atoi(text);		


		// UseEffectBoneRotation
		if (SendDlgItemMessage(m_hDlgFxEditor, IDC_CHECK_USEEFFECTBONEROTATION, BM_GETCHECK, 0, 0))
			stage->useEffectBoneRotation = true;
		else
			stage->useEffectBoneRotation = false;

		// Particle
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_PARTICLE), text, sizeof(text));
		strcpy(stage->particleName, text);
		
		// Model
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_MODEL), text, sizeof(text));
		strcpy(stage->modelName, text);

		// Sound
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_SOUND), text, sizeof(text));
		strcpy(stage->soundName, text);

		// Offset
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_OFFSET), text, sizeof(text));
		ParseVectors(text, 3, stage->offset);
		
		// Delay
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DELAY), text, sizeof(text));
		stage->delay = (float)atof(text);

		// Duration
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DURATION), text, sizeof(text));
		stage->duration = (float)atof(text);
		
		// Restart
		if (SendDlgItemMessage(m_hDlgFxEditor, IDC_CHECK_RESTART, BM_GETCHECK, 0, 0))
			stage->restart = 1;
		else
			stage->restart = 0;
		
		// Rotate
		GetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_ROTATE), text, sizeof(text));
		stage->rotate = (float)atof(text);

				
		g_fxEntityManager.ResetFx(g_fxEntityManager.m_hTestFx);
	}
	else // Data -> Control
	{
		// File
		sprintf(text, "%s%s", FX_EDIT_PATH, g_fxShaderManager.m_testFxShader->filename);
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_FX_FILE), text);

		// Fx
		sel = SendDlgItemMessage(m_hDlgFxEditor, IDC_COMBO_FX, CB_FINDSTRING, -1, (LPARAM)g_fxShaderManager.m_testFxShader->name);
		SendDlgItemMessage(m_hDlgFxEditor, IDC_COMBO_FX, CB_SETCURSEL, sel, 0);

		// Description
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DESCRIPTION), g_fxShaderManager.m_testFxShader->description);

		// Stages
		SendDlgItemMessage(m_hDlgFxEditor, IDC_LIST_STAGES, LB_RESETCONTENT, 0, 0);
		for (i=0; i < g_fxShaderManager.m_testFxShader->numStages; i++)
		{
			if (!g_fxShaderManager.m_testFxShader->stages[i].show)
				sprintf(text, "stage %02d (HIDE)", i);
			else
				sprintf(text, "stage %02d", i);
			SendDlgItemMessage(m_hDlgFxEditor, IDC_LIST_STAGES, LB_ADDSTRING, 0, (LPARAM)text);
		}
		SendDlgItemMessage(m_hDlgFxEditor, IDC_LIST_STAGES, LB_SETCURSEL, m_testFxStage, 0);
		
		// Particle
		bool check = stage->particleName[0] ? TRUE : FALSE;
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_PARTICLE), stage->particleName);
		SendDlgItemMessage(m_hDlgFxEditor, IDC_CHECK_PARTICLE, BM_SETCHECK, check, 0);		
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_PARTICLE), check);		

		// Model
		check = stage->modelName[0] ? TRUE : FALSE;
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_MODEL), stage->modelName);
		SendDlgItemMessage(m_hDlgFxEditor, IDC_CHECK_MODEL, BM_SETCHECK, check, 0);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_MODEL), check);

		// Sound
		check = stage->soundName[0] ? TRUE : FALSE;
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_SOUND), stage->soundName);
		SendDlgItemMessage(m_hDlgFxEditor, IDC_CHECK_SOUND, BM_SETCHECK, check, 0);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_SOUND), check);		

		// EffectBone
		sprintf(text, "%d", stage->effectBoneIndex);
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_EFFECTBONE), text);


		// UseEffectBoneRotation
		SendDlgItemMessage(m_hDlgFxEditor, IDC_CHECK_USEEFFECTBONEROTATION, BM_SETCHECK, stage->useEffectBoneRotation, 0);
				
		// Offset
		sprintf(text, "%.3f %.3f %.3f", stage->offset.x, stage->offset.y, stage->offset.z);
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_OFFSET), text);

		// Delay
		sprintf(text, "%.3f", stage->delay);
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DELAY), text);

		// Duration
		sprintf(text, "%.3f", stage->duration);
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DURATION), text);

		// Restart
		SendDlgItemMessage(m_hDlgFxEditor, IDC_CHECK_RESTART, BM_SETCHECK, stage->restart, 0);
		
		// Rotate
		sprintf(text, "%.3f", stage->rotate);
		SetWindowText(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_ROTATE), text);


		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_COMBO_PARTICLE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_PARTICLE), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_MODEL), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_SOUND), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_MODEL), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_SOUND), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_OFFSET), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DELAY), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_DURATION), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_CHECK_RESTART), stage->show);
		EnableWindow(GetDlgItem(m_hDlgFxEditor, IDC_EDIT_ROTATE), stage->show);
	}
}

static BOOL NewFxDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	HWND		hTemp;

    char		buffer[4096];
	char		*ptr;
	int			count;
	int			i;
	
	switch (msg)
	{
		case WM_INITDIALOG:
			hTemp = GetDlgItem(hWnd, IDC_COMBO_FX_FILE);

			count = GetFileList(FX_EDIT_PATH, ".txt", buffer, sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendMessage(hTemp, CB_ADDSTRING, 0, (LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}
			SendMessage(hTemp, CB_SETCURSEL, 0, 0);
			
			CenterWindow(hWnd, NULL);
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDOK:
				{
					GetWindowText(GetDlgItem(hWnd, IDC_EDIT_FX_NAME), g_effectEditor.m_szNewFxName, sizeof(g_effectEditor.m_szNewFxName));
					if (!g_effectEditor.m_szNewFxName[0])
					{
						MessageBox(hWnd, "Fx name length must be greater than 0", "Error", MB_OK | MB_ICONSTOP);
						return TRUE;
					}

					if (g_fxShaderManager.IsExistFxName(g_effectEditor.m_szNewFxName))
					{
						MessageBox(hWnd, "Same fx name already exist", "Error", MB_OK | MB_ICONSTOP);
						return TRUE;
					}

										
					GetWindowText(GetDlgItem(hWnd, IDC_COMBO_FX_FILE), g_effectEditor.m_szNewFxFilename, sizeof(g_effectEditor.m_szNewFxFilename));

					EndDialog(hWnd, 1);
					return TRUE;
				}
				case IDCANCEL:
				{
					EndDialog(hWnd, 0);
					return TRUE;
				}
			}
			break;
	}

	return FALSE;
}

static BOOL FxEditorDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	static OPENFILENAME	ofn;
	RECT				rect, parentRect;
	char				text[64];

    char				buffer[16384];

	char				*ptr;
	int					count;
	int					i;
	
	switch (msg)
	{
		case WM_INITDIALOG:
			GetWindowRect(g_effectEditor.m_hEffectEditorWnd, &parentRect);
			GetWindowRect(g_effectEditor.m_hTabCtrl, &rect);
			
			OffsetRect(&rect, -parentRect.left, -parentRect.top);		

			SetWindowPos(hWnd, HWND_TOP, rect.left+1, rect.top+1, 0, 0, SWP_NOSIZE);

            g_effectEditor.m_hDlgFxEditor = hWnd;

			SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_RESETCONTENT, 0, 0);
			count = g_fxShaderManager.GetFxNameList(buffer, sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_ADDSTRING, 0, (LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}

			if (!g_fxShaderManager.m_testFxShader)
			{
				// 첫번째 FX 를 선택
				SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_SETCURSEL, 0, 0);
				SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_GETLBTEXT, 0, (LPARAM)text);
				g_fxShaderManager.m_testFxShader = g_fxShaderManager.FindFxShader(text);
			}								

			g_effectEditor.UpdateFxData(false);
			return TRUE;
		case WM_CLOSE:
            if (MessageBox(NULL, "정말로 끝내겠습니까?", "종료", MB_YESNO) == IDNO) return 0;
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDC_COMBO_FX:
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
						SendMessage((HWND)lParam, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)text);
						g_fxShaderManager.m_testFxShader = g_fxShaderManager.FindFxShader(text);
						SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_LIST_STAGES, LB_SETCURSEL, 0, 0);
						g_effectEditor.m_testFxStage = 0;
						g_effectEditor.UpdateFxData(false);
						g_fxEntityManager.ResetFx(g_fxEntityManager.m_hTestFx, g_fxShaderManager.m_testFxShader->name);
					}				
					return TRUE;
				case IDC_LIST_STAGES:
					{
						if (HIWORD(wParam) == LBN_SELCHANGE)
						{
							g_effectEditor.m_testFxStage = SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_LIST_STAGES, LB_GETCURSEL, 0, 0);
							g_effectEditor.UpdateFxData(false);
						}
						return TRUE;
					}
				case IDC_ADD_STAGE:
				{
					if (g_fxShaderManager.m_testFxShader->numStages == MAX_PARTICLE_SHADER_STAGES)
					{
						MessageBox(hWnd, "No more fx shader stage", "Notification", MB_OK | MB_ICONSTOP);
						TRACE("MAX_FX_SHADER_STAGES\n");
						return TRUE;
					}

//					g_fxShaderManager.AddStage(g_fxShaderManager.m_testFxShader);
					if (MessageBox(hWnd, "Are you sure you want to copy this stage ?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						g_fxShaderManager.CopyStage(g_fxShaderManager.m_testFxShader, g_effectEditor.m_testParticleStage);					
					}
					else
					{
						g_fxShaderManager.AddStage(g_fxShaderManager.m_testFxShader);												
					}
					
					g_effectEditor.UpdateFxData(false);
					g_fxEntityManager.ResetFx(g_fxEntityManager.m_hTestFx);

					return TRUE;
				}
				case IDC_DEL_STAGE:
				{
					if (g_fxShaderManager.m_testFxShader->numStages == 1)
					{
						MessageBox(hWnd, "One stage should be exist at least", "Notification", MB_OK | MB_ICONSTOP);
						return TRUE;
					}

					if (MessageBox(hWnd, "Are you sure you want to remove this stage ?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						g_fxShaderManager.DeleteStage(g_fxShaderManager.m_testFxShader, g_effectEditor.m_testFxStage);
						if (g_effectEditor.m_testFxStage == g_fxShaderManager.m_testFxShader->numStages)
							g_effectEditor.m_testFxStage = g_fxShaderManager.m_testFxShader->numStages - 1;
						g_effectEditor.UpdateFxData(false);
						g_fxEntityManager.ResetFx(g_fxEntityManager.m_hTestFx);
					}					
					return TRUE;
				}
				case IDC_HIDE_STAGE:
				{
					g_fxShaderManager.m_testFxShader->stages[g_effectEditor.m_testFxStage].show = false;
					g_effectEditor.UpdateFxData(false);
					return TRUE;
				}
				case IDC_SHOW_STAGE:
				{
					g_fxShaderManager.m_testFxShader->stages[g_effectEditor.m_testFxStage].show = true;
					g_effectEditor.UpdateFxData(false);
					return TRUE;
				}
				case IDC_SHOW_SELECTED_STAGE_ONLY:
				{					 
					for (i=0; i < g_fxShaderManager.m_testFxShader->numStages; i++)
					{
						if (i == g_effectEditor.m_testFxStage)
							g_fxShaderManager.m_testFxShader->stages[i].show = true;
						else
							g_fxShaderManager.m_testFxShader->stages[i].show = false;
					}

					g_effectEditor.UpdateFxData(false);
					return TRUE;
				}
				case IDC_SHOW_ALL_STAGES:
				{
					for (i=0; i < g_fxShaderManager.m_testFxShader->numStages; i++)
						g_fxShaderManager.m_testFxShader->stages[i].show = true;
					g_effectEditor.UpdateFxData(false);
					return TRUE;
				}				
				case IDC_NEW:
				{
					if (DialogBox((HINSTANCE)GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_NEW_FX), 
						NULL, (DLGPROC)NewFxDlgProc))
					{
						SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_ADDSTRING, 0, (LPARAM)g_effectEditor.m_szNewFxName);
						SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_SELECTSTRING, 0, (LPARAM)g_effectEditor.m_szNewFxName);

						g_fxShaderManager.m_testFxShader = g_fxShaderManager.NewFxShader(g_effectEditor.m_szNewFxName, g_effectEditor.m_szNewFxFilename);
						
						g_fxShaderManager.AddStage(g_fxShaderManager.m_testFxShader);
						
						g_effectEditor.m_testFxStage = 0;
						g_effectEditor.UpdateFxData(false);
						g_fxEntityManager.ResetFx(g_fxEntityManager.m_hTestFx, g_effectEditor.m_szNewFxName);
					}
					return TRUE;
				}
				case IDC_SAVE:
				{
					g_effectEditor.UpdateFxData();
					g_fxShaderManager.WriteFxShader(g_fxShaderManager.m_testFxShader->filename);
					return TRUE;
				}
				case IDC_EXPORT_TO_TEXT:
				{
					char filename[256];
					char initialDir[1024];
					char cwd[1024];		

					_getcwd(cwd, sizeof(cwd));
					sprintf(initialDir, "%s\\Data\\Effect\\Fx", cwd);
					memset(filename, 0, sizeof(filename));
					memset(&ofn, 0, sizeof(OPENFILENAME));
					ofn.lStructSize = sizeof(OPENFILENAME);
					ofn.Flags = OFN_OVERWRITEPROMPT;
					ofn.hwndOwner = hWnd;
					ofn.lpstrFile = filename;
					ofn.lpstrTitle = "Save As...";
					ofn.lpstrFilter = "Text file(.TXT;)\0*.TXT;\0\0";
					ofn.nMaxFile = sizeof(filename);
					ofn.lpstrInitialDir = initialDir;
					if (GetSaveFileName(&ofn) == IDOK)
					{
						// HACK: GetSaveFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
						_chdir(cwd);
						g_effectEditor.UpdateFxData();
						g_fxShaderManager.WriteFxShader(g_fxShaderManager.m_testFxShader->filename, filename);
					}
					return TRUE;
				}
				case IDC_SAVE_ALL:
				{
					g_effectEditor.UpdateFxData();
					g_fxShaderManager.WriteAllFxShaders();
					return TRUE;
				}
				case IDC_DELETE:
				{
					if (MessageBox(hWnd, "Are you sure you want to remove this fx ?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						int index;

						index = SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_FINDSTRING, -1, (LPARAM)g_fxShaderManager.m_testFxShader->name);
						SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_DELETESTRING, index, 0);
						
						g_fxShaderManager.DeleteFxShader(g_fxShaderManager.m_testFxShader);

						SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_SETCURSEL, 0, 0);
						SendDlgItemMessage(g_effectEditor.m_hDlgFxEditor, IDC_COMBO_FX, CB_GETLBTEXT, (WPARAM)0, (LPARAM)text);
						g_fxShaderManager.m_testFxShader = g_fxShaderManager.FindFxShader(text);
						g_effectEditor.m_testFxStage = 0;

						g_effectEditor.UpdateFxData(false);
						
						g_fxEntityManager.ResetFx(g_fxEntityManager.m_hTestFx, g_fxShaderManager.m_testFxShader->name);
						return TRUE;
					}
				}
				case IDC_CHECK_USEEFFECTBONEROTATION:
					g_effectEditor.UpdateFxData();
					return TRUE;
				case IDC_CHECK_RESTART:
					g_effectEditor.UpdateFxData();
					return TRUE;
				case IDC_APPLY:
					g_effectEditor.UpdateFxData();
					return TRUE;
			}
			return FALSE;
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////////////////////////////////

void cEffectEditor::UpdateSeqData(bool data)
{
	char text[256];
	char findStr[256];
	KMacro::CodeInfo *info;
	int sel;
	int i, j;

	if (data == true) // Control -> Data
	{
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_BONE), text, sizeof(text));
		GameObject::m_strBone = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH0), text, sizeof(text));
		GameObject::m_strClothes[0] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH1), text, sizeof(text));
		GameObject::m_strClothes[1] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH2), text, sizeof(text));
		GameObject::m_strClothes[2] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH3), text, sizeof(text));
		GameObject::m_strClothes[3] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH4), text, sizeof(text));
		GameObject::m_strClothes[4] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH5), text, sizeof(text));
		GameObject::m_strClothes[5] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH6), text, sizeof(text));
		GameObject::m_strClothes[6] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH7), text, sizeof(text));
		GameObject::m_strClothes[7] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH8), text, sizeof(text));
		GameObject::m_strClothes[8] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH9), text, sizeof(text));
		GameObject::m_strClothes[9] = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_WEAPON), text, sizeof(text));
		GameObject::m_strWeapon = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_SHIELD), text, sizeof(text));
		GameObject::m_strShield = text;
		GetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_ANIMATION), text, sizeof(text));
		GameObject::m_strMotion = text;	
	}
	else // Data -> Control
	{
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_BONE), GameObject::m_strBone.c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH0), GameObject::m_strClothes[0].c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH1), GameObject::m_strClothes[1].c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH2), GameObject::m_strClothes[2].c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH3), GameObject::m_strClothes[3].c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH4), GameObject::m_strClothes[4].c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH5), GameObject::m_strClothes[5].c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH6), GameObject::m_strClothes[6].c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH7), GameObject::m_strClothes[7].c_str());		
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH8), GameObject::m_strClothes[8].c_str());		
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_MESH9), GameObject::m_strClothes[9].c_str());		
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_WEAPON), GameObject::m_strWeapon.c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_SHIELD), GameObject::m_strShield.c_str());
		SetWindowText(GetDlgItem(m_hDlgSeqEditor, IDC_EDIT_ANIMATION), GameObject::m_strMotion.c_str());

		SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_SETCURSEL, (WPARAM)GameObject::m_iBone_Gubun[0], 0);		
		
		SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_RESETCONTENT, 0, 0);

		switch (GameObject::m_iBone_Gubun[0])
		{ 
			case 0: // 0 캐릭터
				for (i=0; i < 10; i++)
				{
					info = KMacro::FindCharacterInfo(i);
					if (info)
					{
						sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno); // DEF_THIEF_DIOB_081002
						SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_ADDSTRING, 0, (LPARAM)text);
					}
				}
				info = KMacro::FindCharacterInfo(GameObject::m_iBone_Gubun[2]);
				if (info)
					sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
				break;
			case 1: // 1 몬스터
				for (i=0; i < 1000; i++)
				{
					info = KMacro::FindMonsterInfo(i);
					if (info)
					{
						sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
						SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_ADDSTRING, 0, (LPARAM)text);
					}
				}
				info = KMacro::FindMonsterInfo(GameObject::m_iBone_Gubun[2]);
				if (info)
					sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
				break;
			case 2: // 2 NPC
				for (i=0; i < 1000; i++)
				{
					info = KMacro::FindNpcInfo(i);
					if (info)
					{
						sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
						SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_ADDSTRING, 0, (LPARAM)text);
					}
				}
				info = KMacro::FindNpcInfo(GameObject::m_iBone_Gubun[2]);
				if (info)
					sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
				break;
			case 3: // 3 신수
				for (i=0; i < 10; i++)
				{
					for (j=1; j <= 3; j++)
					{
						info = KMacro::FindShinsuInfo(i, j);

						if (info)
						{
							sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
							SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_ADDSTRING, 0, (LPARAM)text);
						}
					}
				}
				// HACK!!
				info = KMacro::FindShinsuInfo(GameObject::m_iBone_Gubun[2] % 10, GameObject::m_iBone_Gubun[2] / 10);
				if (info)
					sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
				break;
		}

		if (info)
			sel = SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_FINDSTRING, 0, (LPARAM)findStr);		
		else
			sel = 0;


		SendDlgItemMessage(m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_SETCURSEL, sel, 0);
	}
}

static void LoadData()
{
	char text[64];
	
	CGame_Character::m_Master->RemoveModel();

	if (GameObject::m_iBone_Gubun[0] == 0)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(GameObject::m_iBone_Gubun[2]);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindCharacterBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno);
	}
	else if (GameObject::m_iBone_Gubun[0] == 1)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = 0;
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindMonsterInfo(GameObject::m_iBone_Gubun[2]);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindMonsterBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno);
	}
	else if (GameObject::m_iBone_Gubun[0] == 2)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = 0;
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindNpcInfo(GameObject::m_iBone_Gubun[2]);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindNpcBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno);
	}
	else if (GameObject::m_iBone_Gubun[0] == 3)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = 0;
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindShinsuInfo(GameObject::m_iBone_Gubun[2] % 10, GameObject::m_iBone_Gubun[2] / 10);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindShinsuInfo(0, 1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindShinsuBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno % 10, CGame_Character::m_Master->m_pKMacroCode->boneno / 10);
	}
	else
	{
		ASSERT(0);
	}

	ASSERT(CGame_Character::m_Master->m_pKMacroCode && CGame_Character::m_Master->m_pKMacroBone);

	CGame_Character::m_Master->OnChangedBone();
	CGame_Character::m_Master->OnChangedPart();
	CGame_Character::m_Master->OnChangedWeapon();
	CGame_Character::m_Master->OnChangedAni();

	//CGame_Character::m_Master->ModelChange(0);
	CGame_Character::m_Master->PlayAnimation(0, 0);
	CGame_Character::m_Master->ModelPosition();

	sprintf(text, "%d", CGame_Character::m_Master->m_nBoneData); // 본 개수
	SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_NUMBONES), text);
	sprintf(text, "%d", CGame_Character::m_Master->m_nKeyFrame); // 키프레임 개수
	SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_NUMKEYFRAMES), text);
	sprintf(text, "%d", CGame_Character::m_Master->m_nAnim); // 애니메이션 시간
	SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_TIME), text);	

}

static BOOL SeqEditorDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{	
	static OPENFILENAME	ofn;
	static char			script[65536];
	RECT				rect, parentRect;
	char				text[64];
	FILE				*fp;

	switch (msg)
	{
		case WM_INITDIALOG:
			GetWindowRect(g_effectEditor.m_hEffectEditorWnd, &parentRect);
			GetWindowRect(g_effectEditor.m_hTabCtrl, &rect);
			OffsetRect(&rect, -parentRect.left, -parentRect.top);
			SetWindowPos(hWnd, HWND_TOP, rect.left+1, rect.top+1, 0, 0, SWP_NOSIZE);

			g_effectEditor.m_hDlgSeqEditor = hWnd;

			SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_RESETCONTENT, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_ADDSTRING, 0, (LPARAM)"캐릭터");
			SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_ADDSTRING, 0, (LPARAM)"몬스터");
			SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_ADDSTRING, 0, (LPARAM)"NPC");
			SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_ADDSTRING, 0, (LPARAM)"신수");
			SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_SETCURSEL, 0, 0);			

			if( GameObject::m_strBone == "")
				GameObject::LoadFile("ViewData\\Default.txt");

			LoadData();
			g_effectEditor.UpdateSeqData(false);
			return TRUE;
		case WM_PAINT:
			//LoadData();
			//g_effectEditor.UpdateSeqData(false);
            //SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);
			break;
		case WM_CLOSE:
		{
            if (MessageBox(NULL, "정말로 끝내겠습니까?", "종료", MB_YESNO) == IDNO) return 0;
			return TRUE;
		}
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDC_COMBO_BONETYPE:
					{
						if (HIWORD(wParam) == CBN_SELCHANGE)
						{
							int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
							SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)text);
							GameObject::m_iBone_Gubun[0] = sel;
							LoadData();
							g_effectEditor.UpdateSeqData(false);
						}
						return TRUE;
					}
				case IDC_COMBO_BONETYPE2:
					{
						if (HIWORD(wParam) == CBN_SELCHANGE)
						{
							int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
							SendDlgItemMessage(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_BONETYPE2, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)text);
							text[strcspn(text, " ")] = 0;
							GameObject::m_iBone_Gubun[2] = atoi(text);
							LoadData();
							g_effectEditor.UpdateSeqData(false);
						}
						return TRUE;
					}
				case IDC_OPEN_VIEWDATA:
					{
						char filename[256] = {0};
                        char fullfilename[1024] = {0};
						char initialDir[1024] = {0};
						char cwd[1024] = {0};

						_getcwd(cwd, sizeof(cwd));
						sprintf(initialDir, "%s\\ViewData", cwd);
						memset(&ofn, 0, sizeof(OPENFILENAME));
						ofn.lStructSize = sizeof(OPENFILENAME);
						ofn.lpstrFileTitle = filename;
                        ofn.nMaxFileTitle = sizeof(filename);
						ofn.lpstrTitle = "Find TXT File..";
						ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
						ofn.hwndOwner = hWnd;
						ofn.lpstrFilter = "TXT Files (*.TXT)\0*.txt\0All Files (*.*)\0*.*\0";
						ofn.lpstrInitialDir = initialDir;
                        ofn.lpstrFile = fullfilename;
                        ofn.nMaxFile = sizeof(fullfilename);

						if (GetOpenFileName(&ofn) == IDOK)
						{
							_chdir(cwd);
							//sprintf(text, "ViewData\\%s", filename);
							GameObject::LoadFile(fullfilename);
							LoadData();
							g_effectEditor.UpdateSeqData(false);
                            // Reload
                            SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);
						}

						return TRUE;
					}
				case IDC_SAVE_VIEWDATA:
					{
						char filename[256];
						char initialDir[1024];
						char cwd[1024];

						_getcwd(cwd, sizeof(cwd));
						sprintf(initialDir, "%s\\ViewData", cwd);
						memset(filename, 0, sizeof(filename));
						memset(&ofn, 0, sizeof(OPENFILENAME));
						ofn.lStructSize = sizeof(OPENFILENAME);
						ofn.Flags = OFN_OVERWRITEPROMPT;
						ofn.hwndOwner = hWnd;
						ofn.lpstrFile = filename;
						ofn.lpstrTitle = "Save As...";
						ofn.lpstrFilter = "Text file(.TXT;)\0*.TXT;\0\0";
						ofn.nMaxFile = sizeof(filename);
						ofn.lpstrInitialDir = initialDir;
						if (GetSaveFileName(&ofn) == IDOK)
						{
							// HACK: GetSaveFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
							_chdir(cwd);
							g_effectEditor.UpdateSeqData();
							GameObject::SaveFile(filename);
						}
						return TRUE;
					}
				case IDC_WEAPON:
					{
						char szFilter[] = "GB Files (*.GB)\0*.gb;\0All Files (*.*)\0*.*\0\0";
						char filename[256];
						char initialDir[1024];
						char cwd[1024];

						_getcwd(cwd, sizeof(cwd));
						sprintf(initialDir, "%s\\Data\\Item\\Weapon", cwd);
						memset(filename, 0, sizeof(filename));
						memset(&ofn, 0, sizeof(ofn));
						ofn.lStructSize = sizeof(ofn);
						ofn.lpstrFileTitle = filename;
						ofn.lpstrTitle = "Find GB File..";
						ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
						ofn.hwndOwner = hWnd;
						ofn.lpstrFilter = szFilter;
						ofn.nMaxFileTitle = sizeof(filename);
						ofn.lpstrInitialDir = initialDir;
						if (GetOpenFileName(&ofn) == IDOK)
						{
							// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
							_chdir(cwd);
							sprintf(text, "Data\\Item\\Weapon\\%s", filename);
							SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_WEAPON), text);
							g_effectEditor.UpdateSeqData();
						}
						return TRUE;
					}
				case IDC_SHIELD:
					{
						char szFilter[] = "GB Files (*.GB)\0*.gb;\0All Files (*.*)\0*.*\0\0";
						char filename[256];
						char initialDir[1024];
						char cwd[1024];

						_getcwd(cwd, sizeof(cwd));
						sprintf(initialDir, "%s\\Data\\Item\\Weapon", cwd);
						memset(filename, 0, sizeof(filename));
						memset(&ofn, 0, sizeof(ofn));
						ofn.lStructSize = sizeof(ofn);
						ofn.lpstrFileTitle = filename;
						ofn.lpstrTitle = "Find GB File..";
						ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
						ofn.hwndOwner = hWnd;
						ofn.lpstrFilter = szFilter;
						ofn.nMaxFileTitle = sizeof(filename);
						ofn.lpstrInitialDir = initialDir;
						if (GetOpenFileName(&ofn) == IDOK)
						{
							// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
							_chdir(cwd);
							sprintf(text, "Data\\Item\\Weapon\\%s", filename);
							SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SHIELD), text);
							g_effectEditor.UpdateSeqData();
						}
						return TRUE;
					}
				case IDC_MOTION:
					{
						char szFilter[] = "GB Files (*.GB)\0*.gb;\0All Files (*.*)\0*.*\0\0";
						char subDir[256];
						char filename[256];
						char initialDir[1024];
						char cwd[1024];

						int sel = SendMessage(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_COMBO_CHARACTER_TYPE), CB_GETCURSEL, 0, 0);
						
						_getcwd(cwd, sizeof(cwd));
						sprintf(initialDir, "%s\\Data");
						memset(filename, 0, sizeof(filename));
						memset(&ofn, 0, sizeof(ofn));
						ofn.lStructSize = sizeof(ofn);
						ofn.lpstrFileTitle = filename;
						ofn.lpstrTitle = "Find GB File..";
						ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
						ofn.hwndOwner = hWnd;
						ofn.lpstrFilter = szFilter;
						ofn.nMaxFileTitle = sizeof(filename);
						ofn.lpstrInitialDir = initialDir;
						if (GetOpenFileName(&ofn) == IDOK)
						{
							// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
							_chdir(cwd);
							sprintf(text, "Data\\%s\\Motion\\%s", subDir, filename);
							SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_MOTION), text);
							g_effectEditor.UpdateSeqData();
						}
						return TRUE;
					}				
				case IDC_LOAD:
					{
						g_effectEditor.UpdateSeqData();
						
						CGame_Character::m_Master->RemoveModel();

#ifdef _TOOL
                        g_fxEntityManager.Clear();
                        g_particleEntityManager.Clear();
#endif
						
						CGame_Character::m_Master->OnChangedBone();
						CGame_Character::m_Master->OnChangedPart();
						CGame_Character::m_Master->OnChangedWeapon();
						CGame_Character::m_Master->OnChangedAni();


						CGame_Character::m_Master->PlayAnimation(0, 0);
						CGame_Character::m_Master->ModelPosition();

						sprintf(text, "%d", CGame_Character::m_Master->m_nBoneData); // 본 개수
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_NUMBONES), text);
						sprintf(text, "%d", CGame_Character::m_Master->m_nKeyFrame); // 키프레임 개수
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_NUMKEYFRAMES), text);
						sprintf(text, "%d", CGame_Character::m_Master->m_nAnim); // 애니메이션 시간
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_TIME), text);

						if (!GameObject::m_strMotion.empty())
						{
							memset(script, 0, sizeof(script));
							SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script);

							char basename[256];
							StripExtension(GameObject::m_strMotion.c_str(), basename);
							fp = fopen(va("%s.txt", basename), "rb");
							if (fp)
							{
								fseek(fp, 0, SEEK_END);
								int size = ftell(fp);
								fseek(fp, 0, SEEK_SET);
								fread(script, size, 1, fp);
								SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script);
								fclose(fp);
							}
							
							fp = fopen(va("%s.gt", basename), "rb");
							if (!fp)
							{
								EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), FALSE);
								EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_SAVE_AND_APPLY_SCRIPT), FALSE);
							}
							else
							{
								EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), TRUE);
								EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_SAVE_AND_APPLY_SCRIPT), TRUE);
								fclose(fp);
							}
						}
						else
						{
							memset(script, 0, sizeof(script));
							SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script);
							SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_LOG), script);
						}

						SendMessage(hWnd, WM_COMMAND, IDC_SHOW_LOG, 0);

						return TRUE;
					}
				case IDC_SAVE_AND_APPLY_SCRIPT:
					{
						char outPath[64];
						char srcFile[64];
						int i;

						if (!GameObject::m_strMotion.empty())
						{
							// txt 저장
							char basename[256];
							StripExtension(GameObject::m_strMotion.c_str(), basename);
							fp = fopen(va("%s.txt", basename), "wb");
							GetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script, sizeof(script));
							int size = strlen(script);
							fwrite(script, size, 1, fp);
							fclose(fp);

							// 이제 GameConvert.exe 에 사용할 argument 들을 만든다

							// 확장자를 뺀 GT 이름 
							strcpy(srcFile, basename);
							
							// 저장할 GB 파일 outPath 구하기
							strcpy(outPath, GameObject::m_strMotion.c_str());
							i = strlen(GameObject::m_strMotion.c_str()) - 1;

							while (1)
							{
								if (i == 0)
								{
									outPath[0] = '.';
									outPath[1] = 0;
									break;
								}

								if (outPath[i] == '\\')
								{
									outPath[i+1] = 0;
									break;
								}

								i--;
							}

							// 모션 GT -> GB 컨버팅
							char arg[16];
							sprintf(arg, "*%d", CGame_Character::m_Master->m_nBoneData);
							_spawnl(_P_WAIT, "GameConvert", "GameConvert", "-a", arg, srcFile, outPath, NULL);							
						}
						else
						{							
							SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script);							
						}

						// Reload
						SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);
					}
				case IDC_SHOW_LOG:
					{
						memset(script, 0, sizeof(script));
						SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_LOG), script);

						if (!GameObject::m_strMotion.empty())
						{
							char basename[256];
							StripExtension(GameObject::m_strMotion.c_str(), basename);
							fp = fopen(va("%s.log", basename), "rb");
							if (fp)
							{
								fseek(fp, 0, SEEK_END);
								int size = ftell(fp);
								fseek(fp, 0, SEEK_SET);
								memset(script, 0, sizeof(script));
								fread(script, size, 1, fp);							
								SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_LOG), script);
								fclose(fp);								
							}
						}

						return TRUE;
					}
			}
			break;
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////////////////////

// sea 20051130
// ModelView tab add 
#define CLOTH_MAX 10

class ModelView_Texture {
public:
	void Clear() { for(int i= 0; i< 50 ; i++ ) m_strFilename[i] = ""; }

public:
	int					m_nLimitCount;
	CString				m_strFilename[100];
	CString				m_strListname[100];
};

ModelView_Texture Clothtex[CLOTH_MAX];
ModelView_Texture Motiontex;
ModelView_Texture Weapontex;
ModelView_Texture Shildtex;

static int g_nChoiceSel;
static int g_nModelSel;
static int g_nModelListSel;
static bool g_Monsterflag = FALSE;
static bool g_fileopen = FALSE;
static int g_bLoadData = FALSE;


static void ClearData()
{
	for ( int iNo=0; iNo<CLOTH_MAX; iNo++) 
	{
		GameObject::m_strClothes[iNo]="";	
		Clothtex[iNo].Clear();
	}

	Motiontex.Clear();
	Weapontex.Clear();
	Shildtex.Clear();
	GameObject::m_strMotion = "";
	GameObject::m_strWeapon = "";
	GameObject::m_strShield = "";
	GameObject::m_strBone = "";
}


static void ComboChangeModel(int sel)
{
	if( GameObject::m_iBone_Gubun[0] == 0)
	{
		if( g_nModelSel <= 6)
		{
			GameObject::m_strClothes[g_nModelSel] = Clothtex[g_nModelSel].m_strFilename[sel];
		}
		else if( g_nModelSel == 7)
		{
			if( Weapontex.m_nLimitCount > sel )
			{
				GameObject::m_strWeapon = Weapontex.m_strFilename[sel];
			}
			else 
			{
				GameObject::m_strShield = Shildtex.m_strFilename[sel-  Weapontex.m_nLimitCount];
			}
			
		}
		else if( g_nModelSel == 8)
		{
			GameObject::m_strMotion = Motiontex.m_strFilename[sel];
		}
	}
//	else if( GameObject::m_iBone_Gubun[0] != 2)
	else
	{
		GameObject::m_strMotion = Motiontex.m_strFilename[sel];
	}
}

static void LoadComboBoxData(int nSel)
{
	int i ; 
	char text[256];	

	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_RESETCONTENT, 0, 0);
	if( nSel <= 6 )
	{
		if( nSel == 6)
		{
			GameObject::m_strClothes[0] = Clothtex[0].m_strFilename[0];
		}
		else if( nSel == 0)
		{
			GameObject::m_strClothes[6] = "";
		}


		for( i =0; i < Clothtex[nSel].m_nLimitCount; i++)
		{			
			sprintf(text, Clothtex[nSel].m_strFilename[i]);
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
		}	
	}
	else if( nSel == 7 )
	{
		if( GameObject::m_iBone_Gubun[0] == 1)
		{
			for( i =0; i < 	Weapontex.m_nLimitCount ; i++)
			{
				sprintf(text, Weapontex.m_strFilename[i]);
				SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
			}	
		}
		else
		{
			for( i =0; i < 	Weapontex.m_nLimitCount ; i++)
			{
				sprintf(text, Weapontex.m_strFilename[i]);
				SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
			}	
			for( i =0; i < 	Shildtex.m_nLimitCount ; i++)
			{
				sprintf(text, Shildtex.m_strFilename[i]);
				SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
			}	
		}
	}
	else if( nSel == 8 )
	{
		for( i =0; i < 	Motiontex.m_nLimitCount ; i++)
		{
			sprintf(text, Motiontex.m_strFilename[i]);
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
		}	
	}
//	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_SETCURSEL, 0, 0);			
}

static void LoadModel() // DEF_THIEF_DIOB_081002
{
	WIN32_FIND_DATA wfd;
	HANDLE hFile;
	BOOL bResult = TRUE;
	BOOL bShield  = FALSE;
	int ncnt = 0;
	int ncount[10];
	CString strfile;
	CString strp, strp2;
	CString strWeapon, strWeapon1;
	CString strShild;
	CString strb;		// str bone 
	CString strb2;		// str bone 
	char text[256];
	//g_effectEditor.m_strMotionDirPath

	ClearData();
	for ( int iNo=0; iNo<10; iNo++) 
	{		
		ncount[iNo] =0;
	}

	strp = g_effectEditor.m_strClothDirPath;
	strp.AppendFormat("*.gb");

	strp2.Format("%s", strp);

	// 옷 불러오기 
	hFile = FindFirstFile(strp, &wfd);
	if(hFile)
	{
		strp.Format("C%c", tolower(GameObject::m_GO_sJob[g_nChoiceSel]) );
		strp2.Format("c%c", tolower(GameObject::m_GO_sJob[g_nChoiceSel]) );
		while(bResult)
		{			
			sprintf(text, "%s", wfd.cFileName );
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0 || strfile.Find(strp2) == 0)
			{		
				if(strfile.Find("_h") != -1 )
				{
					if(strfile.Find("_0_h01") != -1)
					{
//						Clothtex[6].m_strFilename[ncount[6]++] = "";
//						Clothtex[0].m_strFilename[ncount[0]++] = "";
						Clothtex[6].m_strFilename[ncount[6]++] = g_effectEditor.m_strClothDirPath+text;
						Clothtex[0].m_strFilename[ncount[0]++] = g_effectEditor.m_strClothDirPath+text;
					}
					else if(strfile.Find("_h01") != -1)
					{
						Clothtex[6].m_strFilename[ncount[6]++] = g_effectEditor.m_strClothDirPath+text;
					}
					else
					{
						Clothtex[0].m_strFilename[ncount[0]++] = g_effectEditor.m_strClothDirPath+text;
					}
				}
				else if( strfile.Find("_f") != -1)
				{
					Clothtex[1].m_strFilename[ncount[1]++] = g_effectEditor.m_strClothDirPath+text;
				}
				else if( strfile.Find("_a") != -1)
				{
					Clothtex[2].m_strFilename[ncount[2]++] = g_effectEditor.m_strClothDirPath+text;
				}
				else if( strfile.Find("_p") != -1)
				{
					Clothtex[3].m_strFilename[ncount[3]++] = g_effectEditor.m_strClothDirPath+text;
				}
				else if( strfile.Find("_g") != -1)
				{
					Clothtex[4].m_strFilename[ncount[4]++] = g_effectEditor.m_strClothDirPath+text;
				}
				else if( strfile.Find("_s") != -1)
				{
					Clothtex[5].m_strFilename[ncount[5]++] = g_effectEditor.m_strClothDirPath+text;
				}				
			}
			bResult  = FindNextFile(hFile, &wfd);
		}
		FindClose(hFile);
	}

	for( iNo = 0; iNo< CLOTH_MAX; iNo++)
	{
		GameObject::m_strClothes[iNo] = Clothtex[iNo].m_strFilename[0];			
		Clothtex[iNo].m_nLimitCount = ncount[iNo];
	}
//////////////////////////////////////////////////////////////////////////
// 무기 불러오기

	strp = g_effectEditor.m_strWeaponDirPath;	
	strp.AppendFormat("*.gb");
	bResult = TRUE;

	// 무기 불러오기 
	hFile = FindFirstFile(strp, &wfd);

	if( g_nChoiceSel == 1)
		bShield = FALSE;
	else 
		bShield = TRUE;
		
	for ( int iNo=0; iNo<10; iNo++) 
	{		
		ncount[iNo] =0;
	}

	if(hFile)
	{
		strWeapon.Format("P%c_S", GameObject::m_GO_sSpecies[g_nChoiceSel] );
		strWeapon1.Format("P%c_s", GameObject::m_GO_sSpecies[g_nChoiceSel] );
		if( g_nChoiceSel == 2)
			strWeapon.Format("P%c_s", GameObject::m_GO_sSpecies[g_nChoiceSel] );

			strShild.Format("P%c_B", GameObject::m_GO_sSpecies[g_nChoiceSel] );

		while(bResult)
		{			
			sprintf(text, "%s", wfd.cFileName );
			strfile.Format("%s", text);

			if( strfile.Find(strWeapon) != -1 ||  strfile.Find(strWeapon1) != -1)
			{	
				Weapontex.m_strFilename[ncount[0]++] = g_effectEditor.m_strWeaponDirPath+text;
			}
			else if(bShield && strfile.Find(strShild) != -1 )
			{
				if( g_nChoiceSel != 1)
				{
					Shildtex.m_strFilename[ncount[1]++] = g_effectEditor.m_strWeaponDirPath+text;

					if( g_nChoiceSel == 2)
						bShield = FALSE;
				}
				else
					Weapontex.m_strFilename[ncount[0]++] = g_effectEditor.m_strWeaponDirPath+text;
			}

			bResult  = FindNextFile(hFile, &wfd);
		}
		FindClose(hFile);
	}	

	Weapontex.m_nLimitCount = ncount[0];
	Shildtex.m_nLimitCount = ncount[1];
	//////////////////////////////////////////////////////////////////////////
	// 동작 불러오기 

	bResult = TRUE;

	strp = g_effectEditor.m_strMotionDirPath ;	
	strp.AppendFormat("*.gb");

	ncnt = 0;	
	hFile = FindFirstFile(strp, &wfd);

	strb.Format("T%c_Bone.gb", tolower(GameObject::m_GO_sJob[g_nChoiceSel]) ); // DEF_THIEF_DIOB_081002 // 모션
	strb2.Format("T%c_bone.gb", tolower(GameObject::m_GO_sJob[g_nChoiceSel]) );
	if(hFile)
	{
		strp.Format("T%c", tolower(GameObject::m_GO_sJob[g_nChoiceSel]) );
		while(bResult)
		{					
			sprintf(text, "%s", wfd.cFileName);
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0 )
			{
				if( strfile.Compare(strb) == 0 || strfile.Compare(strb2) == 0)
				{
					GameObject::m_strBone = g_effectEditor.m_strMotionDirPath+text;
				}
				else
				{
					Motiontex.m_strFilename[ncnt] = g_effectEditor.m_strMotionDirPath+ text;
					ncnt++;			
				}
			}			
			bResult  = FindNextFile(hFile, &wfd);	
		}
		FindClose(hFile);
	}

	GameObject::m_strMotion = Motiontex.m_strFilename[0];
	Motiontex.m_nLimitCount = ncnt;
}

static void LoadMonster()
{	
	WIN32_FIND_DATA wfd;
	HANDLE hFile;
	BOOL bResult = TRUE;	
	int ncount = 0;
	CString strfile;
	CString strp;
	CString strb;		// str bone 
	CString strb2;		// str bone 
	char text[256];
	//g_effectEditor.m_strMotionDirPath

	ClearData();

	strp = g_effectEditor.m_strClothDirPath ;	
	strp.AppendFormat("*.gb");

	// 옷 불러오기 
	hFile = FindFirstFile(strp, &wfd);
	if(hFile)
	{
		strp.Format("M%03d", GameObject::m_iBone_Gubun[2]);
		while(bResult)
		{			
			sprintf(text, "%s", wfd.cFileName );
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0)
			{
				GameObject::m_strClothes[ncount] = g_effectEditor.m_strClothDirPath+text;			
				ncount++;
			}
			bResult  = FindNextFile(hFile, &wfd);
		}
		FindClose(hFile);
	}
	//////////////////////////////////////////////////////////////////////////
	// 동작 불러오기 

	bResult = TRUE;
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_RESETCONTENT, 0, 0);

	strp = g_effectEditor.m_strMotionDirPath ;	
	strp.AppendFormat("*.gb");

	ncount = 0;	
	hFile = FindFirstFile(strp, &wfd);

	strb.Format("T%03d_Bone.gb", CGame_Character::m_Master->m_pKMacroCode->boneno);
	strb2.Format("T%03d_bone.gb", CGame_Character::m_Master->m_pKMacroCode->boneno);
	if(hFile)
	{
		strp.Format("T%03d", CGame_Character::m_Master->m_pKMacroCode->boneno);
		while(bResult)
		{					
			sprintf(text, "%s", wfd.cFileName);
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0 )
			{
				if( strfile.Compare(strb) == 0 || strfile.Compare(strb2) == 0)
				{
					GameObject::m_strBone = g_effectEditor.m_strMotionDirPath+text;
				}
				else
				{
					Motiontex.m_strFilename[ncount] = g_effectEditor.m_strMotionDirPath+ text;
					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
					ncount++;			
				}
			}			
			bResult  = FindNextFile(hFile, &wfd);	
		}
		FindClose(hFile);
	}

	Motiontex.m_nLimitCount = ncount;
	GameObject::m_strMotion = Motiontex.m_strFilename[0];
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_SETCURSEL, g_nChoiceSel, 0);
}

static void LoadMonster2()
{	
	WIN32_FIND_DATA wfd;
	HANDLE hFile;
	BOOL bResult = TRUE;	
	int ncount = 0;
	CString strfile;
	CString strp;
	CString strb;		// str bone 
	CString strb2;		// str bone 
	CString strMotion[10];
	char text[256];
	//g_effectEditor.m_strMotionDirPath

	ClearData();

	strp = g_effectEditor.m_strClothDirPath ;	
	strp.AppendFormat("*.gb");

	// 옷 불러오기 
	hFile = FindFirstFile(strp, &wfd);
	if(hFile)
	{
		strp.Format("M%03d", GameObject::m_iBone_Gubun[2]);
		while(bResult)
		{			
			sprintf(text, "%s", wfd.cFileName );
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0)
			{
				GameObject::m_strClothes[ncount] = g_effectEditor.m_strClothDirPath+text;			
				ncount++;
			}
			bResult  = FindNextFile(hFile, &wfd);
		}
		FindClose(hFile);
	}
	//////////////////////////////////////////////////////////////////////////
	// 동작 불러오기 

	bResult = TRUE;
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_RESETCONTENT, 0, 0);

	strp = g_effectEditor.m_strMotionDirPath ;	
	strp.AppendFormat("*.gb");

	ncount = 0;	
	hFile = FindFirstFile(strp, &wfd);

	strb.Format("T%03d_Bone.gb", CGame_Character::m_Master->m_pKMacroCode->boneno);
	strb2.Format("T%03d_bone.gb", CGame_Character::m_Master->m_pKMacroCode->boneno);

	for( int m = 0; m < 10; m++)
	{
		strMotion[m].Format("T%03d_%1d_%c", CGame_Character::m_Master->m_pKMacroCode->boneno, m, CGame_Character::m_Master->m_pKMacroCode->motion[m]);
	}
	if(hFile)
	{
		strp.Format("T%03d", CGame_Character::m_Master->m_pKMacroCode->boneno);
		while(bResult)
		{					
			sprintf(text, "%s", wfd.cFileName);
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0 )
			{
				if( strfile.Compare(strb) == 0 || strfile.Compare(strb2) == 0)
				{
					GameObject::m_strBone = g_effectEditor.m_strMotionDirPath+text;
				}
				else 
				{
					for( m = 0; m < 10; m++)
					{
						if( strfile.Find(strMotion[m]) != -1 )
						{
							Motiontex.m_strFilename[ncount] = g_effectEditor.m_strMotionDirPath+ text;
							SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
							ncount++;			
							break;
						}
					}
				}
			}			
			bResult  = FindNextFile(hFile, &wfd);	
		}
		FindClose(hFile);
	}

	Motiontex.m_nLimitCount = ncount;
	GameObject::m_strMotion = Motiontex.m_strFilename[0];
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_SETCURSEL, g_nChoiceSel, 0);
}

static void LoadNpc()
{
	WIN32_FIND_DATA wfd;
	HANDLE hFile;
	BOOL bResult = TRUE;	
	int ncount = 0;
	CString strfile;
	CString strp;
	CString strb;		// str bone 
	CString strb2;		// str bone 
	char text[256];
	//g_effectEditor.m_strMotionDirPath

	ClearData();
	
	strp = g_effectEditor.m_strClothDirPath ;	
	strp.AppendFormat("*.gb");

	// 옷 불러오기 
	hFile = FindFirstFile(strp, &wfd);
	if(hFile)
	{
		strp.Format("N%03d", GameObject::m_iBone_Gubun[2]);
		while(bResult)
		{			
			sprintf(text, "%s", wfd.cFileName );
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0)
			{
				GameObject::m_strClothes[ncount] = g_effectEditor.m_strClothDirPath+text;
				ncount++;
			}
			bResult  = FindNextFile(hFile, &wfd);
		}
		FindClose(hFile);
	}
	//////////////////////////////////////////////////////////////////////////
	// 동작 불러오기 

	bResult = TRUE;
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_RESETCONTENT, 0, 0);

	strp = g_effectEditor.m_strMotionDirPath ;	
	strp.AppendFormat("*.gb");

	ncount = 0;	
	hFile = FindFirstFile(strp, &wfd);

	strb.Format("T%03d_Bone.gb", CGame_Character::m_Master->m_pKMacroCode->boneno);
	strb2.Format("T%03d_bone.gb", CGame_Character::m_Master->m_pKMacroCode->boneno);

	if(hFile)
	{
		strp.Format("T%03d", CGame_Character::m_Master->m_pKMacroCode->boneno);
		while(bResult)
		{
			sprintf(text, "%s", wfd.cFileName);
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0 )
			{
				if( strfile.Compare(strb) == 0 || strfile.Compare(strb2) == 0)
				{
					GameObject::m_strBone = g_effectEditor.m_strMotionDirPath+text;
				}
				else
				{
					Motiontex.m_strFilename[ncount] = g_effectEditor.m_strMotionDirPath+ text;
					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
					ncount++;
				}
			}	
			bResult  = FindNextFile(hFile, &wfd);

		}
		FindClose(hFile);
	}

	GameObject::m_strMotion = Motiontex.m_strFilename[0];
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_SETCURSEL, 0, 0);
}

static void LoadSinsu()
{
	WIN32_FIND_DATA wfd;
	HANDLE hFile;
	BOOL bResult = TRUE;	
	int ncount = 0;
	CString strfile;
	CString strp;
	CString strb;		// str bone 
	CString strb2;		// str bone 
	char text[256];
	//g_effectEditor.m_strMotionDirPath

	ClearData();

	strp = g_effectEditor.m_strClothDirPath ;	
	strp.AppendFormat("*.gb");

	// 옷 불러오기 
	hFile = FindFirstFile(strp, &wfd);
	if(hFile)
	{
		if( GameObject::m_iBone_Gubun[2] >= 30)
			strp.Format("GD%02d", GameObject::m_iBone_Gubun[2]%10);
		else
			strp.Format("GB%02d", GameObject::m_iBone_Gubun[2]%10);
		while(bResult)
		{			
			sprintf(text, "%s", wfd.cFileName );
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0)
			{
				GameObject::m_strClothes[ncount] = g_effectEditor.m_strClothDirPath+text;			
				ncount++;
			}
			bResult  = FindNextFile(hFile, &wfd);
		}
		FindClose(hFile);
	}
	//////////////////////////////////////////////////////////////////////////
	// 동작 불러오기 

	bResult = TRUE;
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_RESETCONTENT, 0, 0);

	strp = g_effectEditor.m_strMotionDirPath ;	
	strp.AppendFormat("*.gb");

	ncount = 0;	
	hFile = FindFirstFile(strp, &wfd);

	if( GameObject::m_iBone_Gubun[2] >= 30)
	{
		strb.Format("TGD%02d_Bone.gb", GameObject::m_iBone_Gubun[2]%10);
		strb2.Format("TGD%02d_bone.gb", GameObject::m_iBone_Gubun[2]%10);
	}
	else
	{
		strb.Format("TGB%02d_Bone.gb", GameObject::m_iBone_Gubun[2]%10);
		strb2.Format("TGB%02d_bone.gb", GameObject::m_iBone_Gubun[2]%10);
	}

	if(hFile)
	{
		if( GameObject::m_iBone_Gubun[2] >= 30)
			strp.Format("TGD%02d", GameObject::m_iBone_Gubun[2]%10);
		else
			strp.Format("TGB%02d", GameObject::m_iBone_Gubun[2]%10);

		while(bResult)
		{					
			sprintf(text, "%s", wfd.cFileName);
			strfile.Format("%s", text);
			if( strfile.Find(strp) == 0 )
			{
				if( strfile.Compare(strb) == 0 || strfile.Compare(strb2) == 0)
				{
					GameObject::m_strBone = g_effectEditor.m_strMotionDirPath+text;
				}
				else
				{
					Motiontex.m_strFilename[ncount] = g_effectEditor.m_strMotionDirPath+ text;
					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_ADDSTRING, 0, (LPARAM)text);
					ncount++;			
				}
			}			
			bResult  = FindNextFile(hFile, &wfd);	
		}
		FindClose(hFile);
	}

	Motiontex.m_nLimitCount = ncount;
	GameObject::m_strMotion = Motiontex.m_strFilename[0];
	SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_MODEL, CB_SETCURSEL, g_nChoiceSel, 0);
}

static void DataSaveToList()
{
	switch(GameObject::m_iBone_Gubun[0]) 
	{
	case 0:		
		g_effectEditor.m_strMotionDirPath="Data\\Model\\Motion\\";
		g_effectEditor.m_strClothDirPath="Data\\Model\\Clothes\\";
		g_effectEditor.m_strWeaponDirPath = "Data\\Item\\Weapon\\";
		LoadModel();
		break;
	case 1:
		g_effectEditor.m_strMotionDirPath="Data\\Monster\\Motion\\";
		g_effectEditor.m_strClothDirPath="Data\\Monster\\Clothes\\";
		if( g_Monsterflag )
			LoadMonster2();
		else
			LoadMonster();
		break;
	case 2:
		g_effectEditor.m_strMotionDirPath="Data\\Npc\\Motion\\";
		g_effectEditor.m_strClothDirPath="Data\\Npc\\Clothes\\";
		LoadNpc();
		break;
	case 3:
		g_effectEditor.m_strMotionDirPath="Data\\Model\\Motion\\";
		g_effectEditor.m_strClothDirPath="Data\\Model\\Clothes\\";
		LoadSinsu();
		break;
	}
	g_bLoadData = FALSE;
}

void cEffectEditor::UpdateModelViewData(bool data)
{
	char text[256];
	char findStr[256];
	KMacro::CodeInfo *info;
	int sel;
	int i, j;

	if (data == true) // Control -> Data
	{

		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 0, (LPARAM)text);
		GameObject::m_strBone = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 1, (LPARAM)text);
		GameObject::m_strClothes[0] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 2, (LPARAM)text);
		GameObject::m_strClothes[1] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 3, (LPARAM)text);
		GameObject::m_strClothes[2] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 4, (LPARAM)text);
		GameObject::m_strClothes[3] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 5, (LPARAM)text);
		GameObject::m_strClothes[4] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 6, (LPARAM)text);
		GameObject::m_strClothes[5] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 7, (LPARAM)text);
		GameObject::m_strClothes[6] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 8, (LPARAM)text);
		GameObject::m_strClothes[7] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 9, (LPARAM)text);
		GameObject::m_strClothes[8] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 10, (LPARAM)text);
		GameObject::m_strClothes[9] = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 11, (LPARAM)text);
		GameObject::m_strWeapon = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 12, (LPARAM)text);
		GameObject::m_strShield = text;
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_GETTEXT, 13, (LPARAM)text);
		GameObject::m_strMotion = text;	
	}
	else // Data -> Control
	{

		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_RESETCONTENT, 0, 0);
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_ADDSTRING, 0, (LPARAM)GameObject::m_strBone.c_str());

		for( int nCloth =0; nCloth < CLOTH_MAX; nCloth++)
		{
			if(GameObject::m_strClothes[nCloth].c_str() != NULL )
				SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_ADDSTRING, 0, (LPARAM)GameObject::m_strClothes[nCloth].c_str());
		}
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_ADDSTRING, 0, (LPARAM)GameObject::m_strWeapon.c_str()); // DEF_THIEF_DIOB_081002 무기
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_ADDSTRING, 0, (LPARAM)GameObject::m_strShield.c_str());
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_ADDSTRING, 0, (LPARAM)GameObject::m_strMotion.c_str());
		SendDlgItemMessage(m_hdlgModelView, IDC_LIST_PATH, LB_SETCURSEL, 0, 0);			

		//		SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONETYPE, CB_SETCURSEL, (WPARAM)GameObject::m_iBone_Gubun[0], 0);		

		SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONE, CB_RESETCONTENT, 0, 0);

		switch (GameObject::m_iBone_Gubun[0])
		{ 
		case 0: // 0 캐릭터
			for (i=0; i < 10; i++)
			{
				info = KMacro::FindCharacterInfo(i);
				if (info)
				{
					sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno); // DEF_THIEF_DIOB_081002
					SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONE, CB_ADDSTRING, 0, (LPARAM)text);
				}
			}
			info = KMacro::FindCharacterInfo(GameObject::m_iBone_Gubun[2]);
			if (info)
				sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
			break;
		case 1: // 1 몬스터
			for (i=0; i < 1000; i++)
			{
				info = KMacro::FindMonsterInfo(i);
				if (info)
				{
					sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
					SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONE, CB_ADDSTRING, 0, (LPARAM)text);
				}
			}
			info = KMacro::FindMonsterInfo(GameObject::m_iBone_Gubun[2]);
			if (info)
				sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
			break;
		case 2: // 2 NPC
			for (i=0; i < 1000; i++)
			{
				info = KMacro::FindNpcInfo(i);
				if (info)
				{
					sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
					SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONE, CB_ADDSTRING, 0, (LPARAM)text);
				}
			}
			info = KMacro::FindNpcInfo(GameObject::m_iBone_Gubun[2]);
			if (info)
				sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
			break;
		case 3: // 3 신수
			for (i=0; i < 10; i++)
			{
				for (j=1; j <= 3; j++)
				{
					info = KMacro::FindShinsuInfo(i, j);

					if (info)
					{
						sprintf(text, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
						SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONE, CB_ADDSTRING, 0, (LPARAM)text);
					}
				}
			}
			// HACK!!
			info = KMacro::FindShinsuInfo(GameObject::m_iBone_Gubun[2] % 10, GameObject::m_iBone_Gubun[2] / 10);
			if (info)
				sprintf(findStr, "%03d %s Bone(%d)", info->codeno, info->name.c_str(), info->boneno);
			break;
		}

		if (info)
			g_nChoiceSel = sel = SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONE, CB_FINDSTRING, 0, (LPARAM)findStr);		
		else
			g_nChoiceSel = sel = 0;

		SendDlgItemMessage(m_hdlgModelView, IDC_COMBO_BONE, CB_SETCURSEL, sel, 0);
		SendDlgItemMessage(m_hdlgModelView, IDC_LISTKIND, LB_SETCURSEL, GameObject::m_iBone_Gubun[0], 0);
	}
}

static void ModelView_LoadData()
{
	char text[64];

	
	CGame_Character::m_Master->RemoveModel();

	if (GameObject::m_iBone_Gubun[0] == 0)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(GameObject::m_iBone_Gubun[2]);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindCharacterBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno);
	}
	else if (GameObject::m_iBone_Gubun[0] == 1)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = 0;
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindMonsterInfo(GameObject::m_iBone_Gubun[2]);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindMonsterBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno);
	}
	else if (GameObject::m_iBone_Gubun[0] == 2)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = 0;
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindNpcInfo(GameObject::m_iBone_Gubun[2]);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindCharacterInfo(1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindNpcBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno);
	}
	else if (GameObject::m_iBone_Gubun[0] == 3)
	{
		CGame_Character::m_Master->m_SpeciesNo = GameObject::m_iBone_Gubun[1];
		CGame_Character::m_Master->m_JobNo = 0;
		CGame_Character::m_Master->m_ActionNo = -1;
		CGame_Character::m_Master->m_pKMacroCode = KMacro::FindShinsuInfo(GameObject::m_iBone_Gubun[2] % 10, GameObject::m_iBone_Gubun[2] / 10);
		if (!CGame_Character::m_Master->m_pKMacroCode)
			CGame_Character::m_Master->m_pKMacroCode = KMacro::FindShinsuInfo(0, 1);
		CGame_Character::m_Master->m_pKMacroBone = KMacro::FindShinsuBoneInfo(CGame_Character::m_Master->m_pKMacroCode->boneno % 10, CGame_Character::m_Master->m_pKMacroCode->boneno / 10);
	}
	else
	{
		ASSERT(0);
	}

	if(!CGame_Character::m_Master->m_pKMacroBone)
		return ;

	ASSERT(CGame_Character::m_Master->m_pKMacroCode && CGame_Character::m_Master->m_pKMacroBone);
	
	if(g_bLoadData)
		DataSaveToList();

	if( GameObject::m_strBone != "")
	{
		CGame_Character::m_Master->OnChangedBone();
		CGame_Character::m_Master->OnChangedPart();		
		CGame_Character::m_Master->OnChangedAni();
		if( GameObject::m_iBone_Gubun[0] == 0)
			CGame_Character::m_Master->OnChangedWeapon();

		//CGame_Character::m_Master->ModelChange(0);
		CGame_Character::m_Master->PlayAnimation(0, 0);
		CGame_Character::m_Master->ModelPosition();
		
		sprintf(text, "%d", CGame_Character::m_Master->m_nBoneData); // 본 개수
		SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_STATIC_NUMBONES), text);
		sprintf(text, "%d", CGame_Character::m_Master->m_nKeyFrame); // 키프레임 개수
		SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_STATIC_KEYFRAME), text);
		sprintf(text, "%03f", CGame_Character::m_Master->m_fRate ); // 애니메이션 시간
		SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SPEED), text);	
	}
}

static BOOL ModelViewEditorDlgProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam )
{	
	static OPENFILENAME	ofn;
	static char			script[65536];
	RECT				rect, parentRect;
	char				text[64];
	FILE				*fp;
	int sel;

	switch (msg)
	{
	case WM_INITDIALOG:
		{
			GetWindowRect(g_effectEditor.m_hEffectEditorWnd, &parentRect);
			GetWindowRect(g_effectEditor.m_hTabCtrl, &rect);			
			OffsetRect(&rect, -parentRect.left, -parentRect.top);
			SetWindowPos(hWnd, HWND_TOP, rect.left+1, rect.top+1, 0, 0, SWP_NOSIZE);

			g_effectEditor.m_hdlgModelView = hWnd;
			g_nChoiceSel = -1;
			g_nModelListSel= 1;
			CGame_Character::m_Master->m_fRate = 1.0;

			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LISTKIND, LB_RESETCONTENT, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LISTKIND, LB_ADDSTRING, 0, (LPARAM)"캐릭터");
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LISTKIND, LB_ADDSTRING, 0, (LPARAM)"몬스터");
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LISTKIND, LB_ADDSTRING, 0, (LPARAM)"NPC");
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LISTKIND, LB_ADDSTRING, 0, (LPARAM)"신수");
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LISTKIND, LB_SETCURSEL, 0, 0);

			//			GameObject::LoadFile("ViewData\\Model_장수_1.txt");		
			SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_LISTKIND, LBN_SELCHANGE), 0);
			ModelView_LoadData();
			g_effectEditor.UpdateModelViewData(false);
		}
		return TRUE;
	case WM_CLOSE:
		{
            if (MessageBox(NULL, "정말로 끝내겠습니까?", "종료", MB_YESNO) == IDNO) return 0;
			return TRUE;
		}
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
    //    case IDC_OBJECT_LOAD:
    //    {
    //        g_effectEditor.UpdateSeqData();

    //        CGame_Character::m_Master->RemoveModel();

    //        //CGame_Character::m_Master->OnChangedBone();
    //        CGame_Character::m_Master->OnChangedPart();
    //        //CGame_Character::m_Master->OnChangedWeapon();
    //        //CGame_Character::m_Master->OnChangedAni();
    //        //CGame_Character::m_Master->PlayAnimation(0, 0);

    //        CGame_Character::m_Master->ModelPosition();

    //        sprintf(text, "%d", CGame_Character::m_Master->m_nBoneData); // 본 개수
    //        SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_NUMBONES), text);
    //        sprintf(text, "%d", CGame_Character::m_Master->m_nKeyFrame); // 키프레임 개수
    //        SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_NUMKEYFRAMES), text);
    //        sprintf(text, "%d", CGame_Character::m_Master->m_nAnim); // 애니메이션 시간
    //        SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_STATIC_TIME), text);

    //        if (!GameObject::m_strMotion.empty())
    //        {
    //            memset(script, 0, sizeof(script));
    //            SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script);

    //            char basename[256];
    //            StripExtension(GameObject::m_strMotion.c_str(), basename);
    //            fp = fopen(va("%s.txt", basename), "rb");
    //            if (fp)
    //            {
    //                fseek(fp, 0, SEEK_END);
    //                int size = ftell(fp);
    //                fseek(fp, 0, SEEK_SET);
    //                fread(script, size, 1, fp);
    //                SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script);
    //                fclose(fp);
    //            }

    //            fp = fopen(va("%s.gt", basename), "rb");
    //            if (!fp)
    //            {
    //                EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), FALSE);
    //                EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_SAVE_AND_APPLY_SCRIPT), FALSE);
    //            }
				//			else
				//			{
				//				EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), TRUE);
				//				EnableWindow(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_SAVE_AND_APPLY_SCRIPT), TRUE);
				//				fclose(fp);
				//			}
				//		}
				//		else
				//		{
				//			memset(script, 0, sizeof(script));
				//			SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_SCRIPT), script);
				//			SetWindowText(GetDlgItem(g_effectEditor.m_hDlgSeqEditor, IDC_EDIT_LOG), script);
				//		}

				//SendMessage(hWnd, WM_COMMAND, IDC_SHOW_LOG, 0);
    //    }
    //        break;
		case IDC_LISTKIND:
			{
				if( HIWORD(wParam) ==  LBN_SELCHANGE)
				{
					int sel= SendMessage((HWND)lParam, LB_GETCURSEL, 0, 0);
					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LISTKIND, LB_GETTEXT, (WPARAM)sel, (LPARAM)text);
					GameObject::m_iBone_Gubun[0] = sel;
					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_RESETCONTENT, 0, 0);
					g_nChoiceSel = -1;
					g_bLoadData = FALSE;
					ClearData();


					ModelView_LoadData();
					g_effectEditor.UpdateModelViewData(false);	

					switch(sel)
					{		// file load basic setting 
					case 0:
						SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_BONE, CBN_SELCHANGE), 0);
						break;
					case 1:
						SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_BONE, CBN_SELCHANGE), 0);
						break;
					case 2:
						SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_BONE, CBN_SELCHANGE), 0);
						break;
					case 3:
						SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_BONE, CBN_SELCHANGE), 0);
						break;
					}	
				}
			}
			return TRUE;
		case IDC_COMBO_BONE:
			{
				if (HIWORD(wParam) == CBN_SELCHANGE)
				{
					if( g_fileopen)
					{
						sel = g_nChoiceSel;
						g_fileopen = FALSE;
					}
					else
					{
						sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
					}
					
					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_BONE, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)text);
					text[strcspn(text, " ")] = 0;
					GameObject::m_iBone_Gubun[2] = atoi(text);		// bone number 
					g_nChoiceSel = sel;
					g_bLoadData = TRUE;
					ClearData();

					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_RESETCONTENT, 0, 0);
					switch(GameObject::m_iBone_Gubun[0]) 
					{
					case 0:							
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"머리");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"얼굴");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"갑옷");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"하의");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"장갑");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"신발");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"투구(두건)");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"무기");
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"동작");
						break;
					case 1:							
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"동작");
						break;
					case 2:		// Npc 는 동작이 정해져 있음 					
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"동작");
						break;
					case 3:							
						SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_ADDSTRING, 0, (LPARAM)"동작");
						break;
					}					
					SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_SETCURSEL, 0, 0);					

					ModelView_LoadData();
					g_effectEditor.UpdateModelViewData(false);	

					if( GameObject::m_iBone_Gubun[0] == 0)
						LoadComboBoxData(0);
					else
						LoadComboBoxData(8);

					SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_LIST_MODEL, LBN_SELCHANGE), 0);
				}
			}
			return TRUE;
		case IDC_LIST_MODEL: // DEF_THIEF_DIOB_081002
			{
				if( HIWORD(wParam) == LBN_SELCHANGE)
				{					
					int sel = SendMessage( (HWND)lParam, LB_GETCURSEL, 0, 0);
					SendDlgItemMessage( g_effectEditor.m_hdlgModelView, IDC_LIST_MODEL, LB_GETTEXT, (WPARAM)sel, (LPARAM)text);
					//					GameObject::m_iBone_Gubun[0] = sel;

					if( GameObject::m_iBone_Gubun[0] == 0)
					{
						g_nModelSel = sel;
						LoadComboBoxData(sel);
					}			
//					else if(GameObject::m_iBone_Gubun[0] == 1 ||GameObject::m_iBone_Gubun[0] == 3 )
					else
						LoadComboBoxData(8);

					ModelView_LoadData();
					g_effectEditor.UpdateModelViewData(false);	

					SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_MODEL, CBN_SELCHANGE), 0);
				}
			}
			return TRUE;
		case IDC_COMBO_MODEL:
			{
				if( HIWORD(wParam) ==  CBN_SELCHANGE)
				{
					int sel = SendMessage( (HWND)lParam, CB_GETCURSEL, 0, 0);
					ComboChangeModel(sel);

					ModelView_LoadData();
					g_effectEditor.UpdateModelViewData(false);	

					if( GameObject::m_iBone_Gubun[0] == 0 && g_nModelSel == 8)
					{
						SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);
					}
//					else if(GameObject::m_iBone_Gubun[0] != 2 && GameObject::m_strBone != "")
					else if( GameObject::m_strBone != "")
					{
						// Reload						
						SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);
					}
					
				}
			}
			return TRUE;
			/*		case IDC_COMBO_BONETYPE:
			{
			if (HIWORD(wParam) == CBN_SELCHANGE)
			{
			int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_BONETYPE, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)text);
			GameObject::m_iBone_Gubun[0] = sel;
			LoadData();
			g_effectEditor.UpdateSeqData(false);
			}
			return TRUE;
			}
			case IDC_COMBO_BONETYPE2:
			{
			if (HIWORD(wParam) == CBN_SELCHANGE)
			{
			int sel = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
			SendDlgItemMessage(g_effectEditor.m_hdlgModelView, IDC_COMBO_BONETYPE2, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)text);
			text[strcspn(text, " ")] = 0;
			GameObject::m_iBone_Gubun[2] = atoi(text);
			LoadData();
			g_effectEditor.UpdateSeqData(false);
			}
			return TRUE;
			}
			*/	
		case IDC_BUTTON_OPEN:
			{
				char szFilter[] = "TXT Files (*.TXT)\0*.txt;\0All Files (*.*)\0*.*\0\0";
				char filename[256];
				char initialDir[1024];
				char cwd[1024];

				_getcwd(cwd, sizeof(cwd));
				sprintf(initialDir, "%s\\ViewData", cwd);
				memset(filename, 0, sizeof(filename));
				memset(&ofn, 0, sizeof(ofn));
				ofn.lStructSize = sizeof(ofn);
				ofn.lpstrFileTitle = filename;
				ofn.lpstrTitle = "Find TXT File..";
				ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = szFilter;
				ofn.nMaxFileTitle = sizeof(filename);
				ofn.lpstrInitialDir = initialDir;
				if (GetOpenFileName(&ofn) == IDOK)
				{
					// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
					_chdir(cwd);
					sprintf(text, "ViewData\\%s", filename);
					GameObject::LoadFile(text);
					ModelView_LoadData();
					g_effectEditor.UpdateModelViewData(false);
				}

				// Reload
//				SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);

				if( g_nChoiceSel != -1)
				{
					g_fileopen = TRUE;
					SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_BONE, CBN_SELCHANGE), MAKELPARAM(0, g_nChoiceSel));
				}

				return TRUE;
			}
		case IDC_BUTTON_SAVE:
			{
				char filename[256];
				char initialDir[1024];
				char cwd[1024];		

				_getcwd(cwd, sizeof(cwd));
				sprintf(initialDir, "%s\\ViewData", cwd);
				memset(filename, 0, sizeof(filename));
				memset(&ofn, 0, sizeof(OPENFILENAME));
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.Flags = OFN_OVERWRITEPROMPT;
				ofn.hwndOwner = hWnd;
				ofn.lpstrFile = filename;
				ofn.lpstrTitle = "Save As...";
				ofn.lpstrFilter = "Text file(.TXT;)\0*.TXT;\0\0";
				ofn.nMaxFile = sizeof(filename);
				ofn.lpstrInitialDir = initialDir;
				if (GetSaveFileName(&ofn) == IDOK)
				{
					// HACK: GetSaveFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
					_chdir(cwd);
					g_effectEditor.UpdateModelViewData();
					GameObject::SaveFile(filename);
				}
				return TRUE;
			}
		case IDC_LIST_PATH:
			{				
				if( HIWORD(wParam) == LBN_SELCHANGE)
					g_nModelListSel = SendMessage( (HWND)lParam, LB_GETCURSEL, 0, 0);
				
				if( HIWORD(wParam) == LBN_DBLCLK )
				{
					char szFilter[] = "GB Files (*.GB)\0*.gb;\0All Files (*.*)\0*.*\0\0";
					char filename[256];
					char initialDir[1024];
					char cwd[1024];
										
					int sel = SendMessage( (HWND)lParam, LB_GETCURSEL, 0, 0);

					//if( sel == 11 || sel == 12)
					//	return TRUE;

					if(sel == 0 || sel == 13)
						sprintf(initialDir, g_effectEditor.m_strMotionDirPath);
//						initialDir = g_effectEditor.m_strMotionDirPath;
					else if(sel == 11 || sel == 12)
						sprintf(initialDir, g_effectEditor.m_strWeaponDirPath);
					else 
						sprintf(initialDir, g_effectEditor.m_strClothDirPath);
//						initialDir = g_effectEditor.m_strClothDirPath;

					_getcwd(cwd, sizeof(cwd));
					
					memset(filename, 0, sizeof(filename));
					memset(&ofn, 0, sizeof(ofn));
					ofn.lStructSize = sizeof(ofn);
					ofn.lpstrFileTitle = filename;
					ofn.lpstrTitle = "Find GB File..";
					ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
					ofn.hwndOwner = hWnd;
					ofn.lpstrFilter = szFilter;
					ofn.nMaxFileTitle = sizeof(filename);
					ofn.lpstrInitialDir = initialDir;
					
					if (GetOpenFileName(&ofn) == IDOK)
					{									
						sprintf(text, "%s%s", initialDir, filename);

						if(sel == 0 )
						{
							GameObject::m_strBone = "";
							GameObject::m_strBone = text;
						}
						else if(sel == 11)
						{
							GameObject::m_strWeapon = "";
							GameObject::m_strWeapon = text;
						}
						else if(sel == 12)
						{
							GameObject::m_strShield = "";
							GameObject::m_strShield = text;
						}
						else if(sel == 13)
						{
							GameObject::m_strMotion = "";
							GameObject::m_strMotion = text;
						}
						else 
						{
							GameObject::m_strClothes[sel-1] = "";
							GameObject::m_strClothes[sel-1] = text;
						}

						_chdir(cwd);		// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅			
//						SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);
						ModelView_LoadData();
						g_effectEditor.UpdateModelViewData(false);

					}
					
					

					// Reload
					//				SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);

//					if( g_nChoiceSel != -1)
//					{
//						g_fileopen = TRUE;
//						SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_BONE, CBN_SELCHANGE), MAKELPARAM(0, g_nChoiceSel));
//					}
				}
			
				return TRUE;
			}
		case IDC_BUTTON_LISTDEL:
			{

				if(g_nModelListSel == 0 )
				{
					GameObject::m_strBone = "";
				}
				else if(g_nModelListSel == 13)
				{
					GameObject::m_strMotion = "";
				}
				else 
				{
					GameObject::m_strClothes[g_nModelListSel-1] = "";
				}
				ModelView_LoadData();
				g_effectEditor.UpdateModelViewData(false);
			}
			return TRUE;
		case IDC_CHECK_MONSTER:
			{
				if(g_Monsterflag)
					g_Monsterflag = FALSE;
				else 
					g_Monsterflag = TRUE;

				g_fileopen = TRUE;
				SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_COMBO_BONE, CBN_SELCHANGE), g_nChoiceSel);
			}	
			return TRUE;
			/*		case IDC_WEAPON:
			{
			char szFilter[] = "GB Files (*.GB)\0*.gb;\0All Files (*.*)\0*.*\0\0";
			char filename[256];
			char initialDir[1024];
			char cwd[1024];

			_getcwd(cwd, sizeof(cwd));
			sprintf(initialDir, "%s\\Data\\Item\\Weapon", cwd);
			memset(filename, 0, sizeof(filename));
			memset(&ofn, 0, sizeof(ofn));
			ofn.lStructSize = sizeof(ofn);
			ofn.lpstrFileTitle = filename;
			ofn.lpstrTitle = "Find GB File..";
			ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
			ofn.hwndOwner = hWnd;
			ofn.lpstrFilter = szFilter;
			ofn.nMaxFileTitle = sizeof(filename);
			ofn.lpstrInitialDir = initialDir;
			if (GetOpenFileName(&ofn) == IDOK)
			{
			// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
			_chdir(cwd);
			sprintf(text, "Data\\Item\\Weapon\\%s", filename);
			SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_WEAPON), text);
			g_effectEditor.UpdateSeqData();
			}
			return TRUE;
			}
			case IDC_SHIELD:
			{
			char szFilter[] = "GB Files (*.GB)\0*.gb;\0All Files (*.*)\0*.*\0\0";
			char filename[256];
			char initialDir[1024];
			char cwd[1024];

			_getcwd(cwd, sizeof(cwd));
			sprintf(initialDir, "%s\\Data\\Item\\Weapon", cwd);
			memset(filename, 0, sizeof(filename));
			memset(&ofn, 0, sizeof(ofn));
			ofn.lStructSize = sizeof(ofn);
			ofn.lpstrFileTitle = filename;
			ofn.lpstrTitle = "Find GB File..";
			ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
			ofn.hwndOwner = hWnd;
			ofn.lpstrFilter = szFilter;
			ofn.nMaxFileTitle = sizeof(filename);
			ofn.lpstrInitialDir = initialDir;
			if (GetOpenFileName(&ofn) == IDOK)
			{
			// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
			_chdir(cwd);
			sprintf(text, "Data\\Item\\Weapon\\%s", filename);
			SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SHIELD), text);
			g_effectEditor.UpdateSeqData();
			}
			return TRUE;
			}
			case IDC_MOTION:
			{
			char szFilter[] = "GB Files (*.GB)\0*.gb;\0All Files (*.*)\0*.*\0\0";
			char subDir[256];
			char filename[256];
			char initialDir[1024];
			char cwd[1024];

			int sel = SendMessage(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_COMBO_CHARACTER_TYPE), CB_GETCURSEL, 0, 0);

			_getcwd(cwd, sizeof(cwd));
			sprintf(initialDir, "%s\\Data");
			memset(filename, 0, sizeof(filename));
			memset(&ofn, 0, sizeof(ofn));
			ofn.lStructSize = sizeof(ofn);
			ofn.lpstrFileTitle = filename;
			ofn.lpstrTitle = "Find GB File..";
			ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
			ofn.hwndOwner = hWnd;
			ofn.lpstrFilter = szFilter;
			ofn.nMaxFileTitle = sizeof(filename);
			ofn.lpstrInitialDir = initialDir;
			if (GetOpenFileName(&ofn) == IDOK)
			{
			// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
			_chdir(cwd);
			sprintf(text, "Data\\%s\\Motion\\%s", subDir, filename);
			SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_MOTION), text);
			g_effectEditor.UpdateSeqData();
			}
			return TRUE;
			}
			*/
		case IDC_LOAD:
			{
				g_effectEditor.UpdateModelViewData();

				if( GameObject::m_strBone == "")
					return FALSE;


				CGame_Character::m_Master->RemoveModel();

				CGame_Character::m_Master->OnChangedBone();
				CGame_Character::m_Master->OnChangedPart();				
				CGame_Character::m_Master->OnChangedAni();
				if( GameObject::m_iBone_Gubun[0] == 0)
					CGame_Character::m_Master->OnChangedWeapon();
				
				CGame_Character::m_Master->PlayAnimation(0, 0);		// 이것은 애니메이션이 되기위해서 셋팅하는것이다. 실제 디스플레이틑 FrameMove 에서 한다 
				CGame_Character::m_Master->ModelPosition();			

				sprintf(text, "%d", CGame_Character::m_Master->m_nBoneData); // 본 개수
				SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_STATIC_NUMBONES), text);
				sprintf(text, "%d", CGame_Character::m_Master->m_nKeyFrame); // 키프레임 개수
				SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_STATIC_KEYFRAME), text);
				sprintf(text, "%03f", CGame_Character::m_Master->m_fRate); // 애니메이션 시간
				SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SPEED), text);

				if (!GameObject::m_strMotion.empty())
				{
					memset(script, 0, sizeof(script));
					SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SCRIPT2), script);

					char basename[256];
					StripExtension(GameObject::m_strMotion.c_str(), basename);
					fp = fopen(va("%s.txt", basename), "rb");
					if (fp)
					{
						fseek(fp, 0, SEEK_END);
						int size = ftell(fp);
						fseek(fp, 0, SEEK_SET);
						fread(script, size, 1, fp);
						SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SCRIPT2), script);
						fclose(fp);
					}

					fp = fopen(va("%s.gt", basename), "rb");
					if (!fp)
					{
						EnableWindow(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SCRIPT2), FALSE);
						EnableWindow(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_SAVE_AND_APPLY_SCRIPT), FALSE);
					}
					else
					{
						EnableWindow(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SCRIPT2), TRUE);
						EnableWindow(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_SAVE_AND_APPLY_SCRIPT), TRUE);
						fclose(fp);
					}
				}
				else
				{
					memset(script, 0, sizeof(script));
					SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SCRIPT2), script);
					SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_LOG2), script);
				}

				SendMessage(hWnd, WM_COMMAND, IDC_SHOW_LOG, 0);

				return TRUE;
			}
		case IDC_SAVE_AND_APPLY_SCRIPT:
			{
				char outPath[64];
				char srcFile[64];
				int i;

				if (!GameObject::m_strMotion.empty())
				{
					// txt 저장
					char basename[256];
					StripExtension(GameObject::m_strMotion.c_str(), basename);
					fp = fopen(va("%s.txt", basename), "wb");
					GetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SCRIPT2), script, sizeof(script));
					int size = strlen(script);
					fwrite(script, size, 1, fp);
					fclose(fp);

					// 이제 GameConvert.exe 에 사용할 argument 들을 만든다

					// 확장자를 뺀 GT 이름 
					strcpy(srcFile, basename);

					// 저장할 GB 파일 outPath 구하기
					strcpy(outPath, GameObject::m_strMotion.c_str());
					i = strlen(GameObject::m_strMotion.c_str()) - 1;

					while (1)
					{
						if (i == 0)
						{
							outPath[0] = '.';
							outPath[1] = 0;
							break;
						}

						if (outPath[i] == '\\')
						{
							outPath[i+1] = 0;
							break;
						}

						i--;
					}

					// 모션 GT -> GB 컨버팅
					char arg[16];
					sprintf(arg, "*%d", CGame_Character::m_Master->m_nBoneData);
					_spawnl(_P_WAIT, "GameConvert", "GameConvert", "-a", arg, srcFile, outPath, NULL);							
				}
				else
				{							
					SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SCRIPT2), script);							
				}

				// Reload
				//				SendMessage(hWnd, WM_COMMAND, IDC_LOAD, 0);
			}
		case IDC_SHOW_LOG:
			{
				memset(script, 0, sizeof(script));
				SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_LOG2), script);

				if (!GameObject::m_strMotion.empty())
				{
					char basename[256];
					StripExtension(GameObject::m_strMotion.c_str(), basename);
					fp = fopen(va("%s.log", basename), "rb");
					if (fp)
					{
						fseek(fp, 0, SEEK_END);
						int size = ftell(fp);
						fseek(fp, 0, SEEK_SET);
						memset(script, 0, sizeof(script));
						fread(script, size, 1, fp);							
						SetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_LOG2), script);
						fclose(fp);								
					}
				}

				return TRUE;
			}
		case IDC_BUTTONTIME:
			{
				g_effectEditor.UpdateModelViewData();
				GetWindowText(GetDlgItem(g_effectEditor.m_hdlgModelView, IDC_EDIT_SPEED), text, 256);
				CGame_Character::m_Master->m_fRate = (float)(atof(text));
				g_effectEditor.UpdateModelViewData(false);
			}
			return TRUE;
		}
		break;
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////////////////////////////////

static void ActivateTab(int tab, bool active)
{	
	CRect rect;
	if (!g_effectEditor.m_hDlgTab[tab])
	{
		switch (tab)
		{
		case 0:
			g_effectEditor.m_hDlgTab[0] = CreateDialog(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_PARTICLE_EDITOR), 
				g_effectEditor.m_hEffectEditorWnd, (DLGPROC)ParticleEditorDlgProc);
			break;
		case 1:
			g_effectEditor.m_hDlgTab[1] = CreateDialog(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_FX_EDITOR), 
				g_effectEditor.m_hEffectEditorWnd, (DLGPROC)FxEditorDlgProc);			
			break;
		case 2:
			g_effectEditor.m_hDlgTab[2] = CreateDialog(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_SEQ_EDITOR), 
				g_effectEditor.m_hEffectEditorWnd, (DLGPROC)SeqEditorDlgProc);
			break;
		case 3:		// sea 20051130
			g_effectEditor.m_hDlgTab[3] = CreateDialog(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_MODELVIEW), 
				g_effectEditor.m_hEffectEditorWnd, (DLGPROC)ModelViewEditorDlgProc);
			break;
		}
	}

	if( g_effectEditor.g_EffectExtend )	// 확장
	{
		GetClientRect(g_effectEditor.m_hEffectEditorWnd, &rect);
		MoveWindow(g_effectEditor.m_hEffectEditorWnd, rect.left, rect.top, rect.right-MAX_EXTEND+6, rect.bottom+25, TRUE );
		g_effectEditor.g_EffectExtend = FALSE;
	}

	ShowWindow(g_effectEditor.m_hDlgTab[tab], active ? SW_NORMAL : SW_HIDE);

	switch (tab)
	{
	case 0:
		if (active)
		{
			if (g_particleEntityManager.m_hTestParticle == -1 && g_particleShaderManager.m_testParticleShader)
				g_particleEntityManager.m_hTestParticle = 
				g_particleEntityManager.AddParticle(g_particleShaderManager.m_testParticleShader->name, D3DXVECTOR3(0, 0, 0), false);

            bool checked = true;
            if (BST_CHECKED != SendMessage(GetDlgItem(g_effectEditor.m_hDlgParticleEditor, IDC_CHECK_EFFECT_ON_OFF), BM_GETCHECK, 0, 0))
                checked = false;
            g_particleEntityManager.SetVisible(g_particleEntityManager.m_hTestParticle, checked);


		}
		else
		{
			if (g_particleEntityManager.m_hTestParticle != -1)
			{
				g_particleEntityManager.RemoveParticle(g_particleEntityManager.m_hTestParticle, true);
				g_particleEntityManager.m_hTestParticle = -1;
			}


		}
		break;
	case 1:
		if (active)
		{
			if (g_fxEntityManager.m_hTestFx == -1)
				g_fxEntityManager.m_hTestFx = 
				//g_fxEntityManager.AddFx(g_fxShaderManager.m_testFxShader->name, D3DXVECTOR3(0, 0, 0), false);
				g_fxEntityManager.AddFxToTarget(g_fxShaderManager.m_testFxShader->name, CGame_Character::m_Master->m_CharaterID, false);
		}
		else
		{
			if (g_fxEntityManager.m_hTestFx != -1)
			{
                g_fxEntityManager.RemoveFx(g_fxEntityManager.m_hTestFx);
				g_fxEntityManager.m_hTestFx = -1;
			}
		}
		break;
	case 2:			
		break;
	case 3:
		break;
	}
}

typedef struct { 
	WORD      dlgVer; 
	WORD      signature; 
	DWORD     helpID; 
	DWORD     exStyle; 
	DWORD     style; 
	WORD      cDlgItems; 
	short     x; 
	short     y; 
	short     cx; 
	short     cy;	
} DLGTEMPLATEEX; 

static LRESULT CALLBACK EffectEditorWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	static HFONT	hFont;	
	HWND			hTmp;
	HDC				hDC;
	HRSRC			hRc;
	HGLOBAL			hGlb;	
	TCITEM			tci;
	DLGTEMPLATEEX	*pDlgTem;	
	RECT			rect = {0, };

	switch (msg)
	{
	case WM_CREATE:
		hDC = GetDC(hWnd);
		hFont = CreateFont(-MulDiv(8, GetDeviceCaps(hDC, LOGPIXELSY), 72), 0, 0, 0, FW_LIGHT, 
			FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
			FF_MODERN, "MS Shell Dlg");
		ReleaseDC(hWnd, hDC);

		g_effectEditor.m_hTabCtrl = CreateWindow(WC_TABCONTROL, "", 
			WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 
			0, 0, 0, 0, hWnd, (HMENU)0, GetModuleHandle(NULL), NULL);

		SendMessage(g_effectEditor.m_hTabCtrl, WM_SETFONT, (WPARAM)hFont, 0);

		tci.mask = TCIF_TEXT;
		tci.pszText = "Particle";
		TabCtrl_InsertItem(g_effectEditor.m_hTabCtrl, 0, &tci);

		tci.pszText = "Fx";
		TabCtrl_InsertItem(g_effectEditor.m_hTabCtrl, 1, &tci);

		tci.pszText = "Sequence";
		TabCtrl_InsertItem(g_effectEditor.m_hTabCtrl, 2, &tci);

		tci.pszText = "Model_View";			// sea 20051130
		TabCtrl_InsertItem(g_effectEditor.m_hTabCtrl, 3, &tci);

		// 첫번째 대화상자의 크기 구함
		hRc = FindResource(NULL, MAKEINTRESOURCE(IDD_PARTICLE_EDITOR), RT_DIALOG);
		hGlb = LoadResource(NULL, hRc);

		pDlgTem = (DLGTEMPLATEEX *)LockResource(hGlb);
		rect.right = pDlgTem->cx;
		rect.bottom = pDlgTem->cy;		

		// 두번째 대화상자의 크기 구하고 둘 중 큰 값을 취함
		hRc = FindResource(NULL, MAKEINTRESOURCE(IDD_FX_EDITOR), RT_DIALOG);
		hGlb = LoadResource(NULL, hRc);

		pDlgTem = (DLGTEMPLATEEX *)LockResource(hGlb);

		rect.right = min(rect.right, pDlgTem->cx);	
		rect.bottom = max(rect.bottom, pDlgTem->cy);
		
		
		// 세번째 대화상자의 크기 구하고 둘 중 큰 값을 취함
		hRc = FindResource(NULL, MAKEINTRESOURCE(IDD_SEQ_EDITOR), RT_DIALOG);
		hGlb = LoadResource(NULL, hRc);

		pDlgTem = (DLGTEMPLATEEX *)LockResource(hGlb);
		rect.right = max(rect.right, pDlgTem->cx);
		rect.bottom = max(rect.bottom, pDlgTem->cy);

		hRc = FindResource(NULL, MAKEINTRESOURCE(IDD_MODELVIEW), RT_DIALOG);		// sea 20051130
		hGlb = LoadResource(NULL, hRc);

		pDlgTem = (DLGTEMPLATEEX *)LockResource(hGlb);
		rect.right = max(rect.right, pDlgTem->cx);
		rect.bottom = max(rect.bottom, pDlgTem->cy);

		// 대화상자 단위를 픽셀 단위로 바꾼다
		hTmp = CreateDialog(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_PARTICLE_EDITOR), 
			hWnd, (DLGPROC)ParticleEditorDlgProc);
		MapDialogRect(hTmp, &rect);
		DestroyWindow(hTmp);
		
		g_effectEditor.g_rcTabSize = rect;
		g_effectEditor.g_rcTabSize.bottom = rect.bottom+50;		
	





		// 표시 영역을 윈도우 크기로 바꾼다
		TabCtrl_AdjustRect(g_effectEditor.m_hTabCtrl, TRUE, &rect);

		// 윈도우 좌표를 원점으로 옮긴다
		OffsetRect(&rect, -rect.left, -rect.top);

		// 계산된 크기만큼 탭 컨트롤 크기 변경
		SetWindowPos(g_effectEditor.m_hTabCtrl, NULL, g_effectEditor.g_rcTabSize.left, g_effectEditor.g_rcTabSize.top, g_effectEditor.g_rcTabSize.right, g_effectEditor.g_rcTabSize.bottom, SWP_NOZORDER);
		// 부모 윈도우 크기도 변경
//		SetWindowPos(hWnd, NULL, rect.left, rect.top, rect.right+9, rect.bottom+28, SWP_NOZORDER);
		SetWindowPos(hWnd, NULL, g_effectEditor.g_rcTabSize.left, g_effectEditor.g_rcTabSize.top, g_effectEditor.g_rcTabSize.right+9, g_effectEditor.g_rcTabSize.bottom+28, SWP_NOZORDER);

		g_effectEditor.m_hEffectEditorWnd = hWnd;

		g_effectEditor.m_currentTab = 0;
		ActivateTab(g_effectEditor.m_currentTab, TRUE);
		return 0;
	case WM_NOTIFY:
		switch (((LPNMHDR)lParam)->code)
		{
			case TCN_SELCHANGE:
				ActivateTab(g_effectEditor.m_currentTab, FALSE);
				g_effectEditor.m_currentTab = TabCtrl_GetCurSel(g_effectEditor.m_hTabCtrl);
				ActivateTab(g_effectEditor.m_currentTab, TRUE);
				break;
		}
		return 0;
	case WM_SIZE:
		return TRUE;
	case WM_CLOSE:
        
        if (MessageBox(NULL, "정말로 끝내겠습니까?", "종료", MB_YESNO) == IDNO) return 0;
        


		g_effectEditor.Toggle();
		return 0;
	case WM_DESTROY:
		DeleteObject(hFont);
		PostQuitMessage(0);
		/*
		HKEY hKey;
		if (!RegCreateKeyEx(HKEY_CURRENT_USER, "Software\\Inixsoft\\KalOnline", 0, NULL, 
		REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, NULL))
		{
		if (!IsIconic(hWnd))
		{
		RECT rect;
		GetWindowRect(hWnd, &rect);
		DXUtil_WriteIntRegKey(hKey, TEXT("EffectEditorWindow_x"), rect.left);
		DXUtil_WriteIntRegKey(hKey, TEXT("EffectEditorWindow_y"), rect.top);
		}
		RegCloseKey(hKey);
		}*/
		return 0;
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}

void cEffectEditor::Toggle()
{
	static bool effectEditorCreated = false;
	static int window_x = 0;
	static int window_y = 0;

	m_showEffectEditor = !m_showEffectEditor;

	if (m_showEffectEditor)
	{
		if (!effectEditorCreated)
		{
			effectEditorCreated = true;
			/*
			HKEY hKey;
			if (!RegCreateKeyEx(HKEY_CURRENT_USER, "Software\\Inixsoft\\KalOnline", 0, NULL, 
			REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, NULL))
			{			
			DXUtil_ReadIntRegKey(hKey, TEXT("EffectEditorWindow_x"), (DWORD *)&window_x, window_x);
			DXUtil_ReadIntRegKey(hKey, TEXT("EffectEditorWindow_y"), (DWORD *)&window_y, window_y);
			RegCloseKey(hKey);

			if (window_x < 0 || window_x > GetSystemMetrics(SM_CXSCREEN)-1)
			window_x = 0;
			if (window_y < 0 || window_y > GetSystemMetrics(SM_CYSCREEN)-1)
			window_y = 0;
			}*/

			WNDCLASS WndClass;
			WndClass.cbClsExtra = 0;
			WndClass.cbWndExtra = 0;
			WndClass.hbrBackground = (HBRUSH)(COLOR_BTNFACE+1);
			WndClass.hCursor = LoadCursor(NULL, IDC_ARROW);
			WndClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
			WndClass.hInstance = GetModuleHandle(NULL);
			WndClass.lpfnWndProc = (WNDPROC)EffectEditorWndProc;
			WndClass.lpszClassName = "KalEffectEditor";
			WndClass.lpszMenuName = NULL;
			WndClass.style = CS_HREDRAW | CS_VREDRAW;
			RegisterClass(&WndClass);

			CreateWindow("KalEffectEditor", "Kal Effect Editor", 
				WS_CAPTION | WS_POPUPWINDOW | WS_CLIPSIBLINGS, 
				window_x, window_y, CW_USEDEFAULT, CW_USEDEFAULT, 
				g_pMyD3DApp->m_hWnd, (HMENU)NULL, GetModuleHandle(NULL), NULL);			
		}

		ShowWindow(m_hEffectEditorWnd, SW_SHOW);
	}
	else
	{		
		ShowWindow(m_hEffectEditorWnd, SW_HIDE);

		ActivateTab(m_currentTab, FALSE);
	}
}

void ToggleEffectEditor()
{
	g_effectEditor.Toggle();
}

#endif // _SOCKET_TEST