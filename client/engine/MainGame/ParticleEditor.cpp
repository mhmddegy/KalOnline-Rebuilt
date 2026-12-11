#include "stdafx.h"
#include "main.h"
#include "ParticleEditor.h"
#include "Effect/Effect_Sprite/Effect_Sprite.h"
#include "resource.h"

#define MAX_COUNT		1024
#define MAX_FADE		1.f
#define MAX_TIME		10.f
#define MAX_BUNCHING	1.f
#define MAX_GRAVITY		300.f
#define MAX_SPEED		300.f
#define MAX_ROTATION	360.f
#define MAX_SIZE		128.f
#define MAX_ASPECT		128.f

bool					g_showParticleEditor = false;

static int				g_testStage = 0;
static char				g_szNewParticleName[64];
static char				g_szNewPartcleFilename[64];
static char				g_szNewParticleCopyName[64];

static HWND				g_hDlgEditor;
static HWND				g_hStaticParticleFile;
static HWND				g_hStaticColorSample;
static HWND				g_hStaticFadeColorSample;
static HWND				g_hStaticCustomPathParmsDesc;
static HWND				g_hListStages;
static HWND				g_hCheckInitialAngle;
static HWND				g_hEditDepthHack;
static HWND				g_hEditTexture;
static HWND				g_hEditAnimFrames;
static HWND				g_hEditAnimFps;
static HWND				g_hEditColor;
static HWND				g_hEditFadeColor;
static HWND				g_hEditFade;
static HWND				g_hEditCount;
static HWND				g_hEditTime;
static HWND				g_hEditBunching;
static HWND				g_hEditCycles;
static HWND				g_hEditDeadTime;
static HWND				g_hEditTimeOffset;
static HWND				g_hEditTrails;
static HWND				g_hEditTrailTime;
static HWND				g_hEditGravity;
static HWND				g_hEditDistributionValue;
static HWND				g_hEditInitialAngle;
static HWND				g_hEditOffset;
static HWND				g_hEditDirectionValue;
static HWND				g_hEditSpeed0;
static HWND				g_hEditSpeed1;
static HWND				g_hEditRotation0;
static HWND				g_hEditRotation1;
static HWND				g_hEditSize0;
static HWND				g_hEditSize1;
static HWND				g_hEditAspect0;
static HWND				g_hEditAspect1;
static HWND				g_hEditCustomPathParms;
static HWND				g_hComboParticle;
static HWND				g_hComboBlendFunc;
static HWND				g_hComboAlphaFunc;
static HWND				g_hComboCustomPath;
static HWND				g_hSliderFade;
static HWND				g_hSliderCount;
static HWND				g_hSliderTime;
static HWND				g_hSliderBunching;
static HWND				g_hSliderGravity;
static HWND				g_hSliderSpeed0;
static HWND				g_hSliderSpeed1;
static HWND				g_hSliderRotation0;
static HWND				g_hSliderRotation1;
static HWND				g_hSliderSize0;
static HWND				g_hSliderSize1;
static HWND				g_hSliderAspect0;
static HWND				g_hSliderAspect1;

static WNDPROC			_SampleColorWndProc;
static WNDPROC			_SampleFadeColorWndProc;

static COLORREF			g_sampleColor;
static COLORREF			g_sampleFadeColor;

static void ParseVectors(char *text,int components,float *vec)
{
	char *token;
	int	i;

	token = strtok(text," ");
	for (i=0; i < components; i++)
	{
		if (!token || !token[0])
		{
			TRACE("missing vector element");
			*vec++ = 0.f;
		}
		else
		{
			*vec++ = (float)(float)atof(token);
			token = strtok(NULL," ");
		}
	}
}

static void UpdateData(bool data)
{
	prtShaderStage_t	*stage;
	char				text[64];
	int					sel;
	int					i;

	stage = &ParticleManager::g_testParticleShader->stages[g_testStage];

	if (data == true) // Control -> Data
	{
		// Depthhack
		GetWindowText(g_hEditDepthHack,text,sizeof(text));
		ParticleManager::g_testParticleShader->depthHack = (float)atof(text);

		// Texture
		GetWindowText(g_hEditTexture,text,sizeof(text));
		strcpy(stage->textureName,text);
		if (!stage->texture || (stage->texture && stricmp(stage->texture->m_szName,text)))
		{
			if (stage->texture)
				stage->texture->Release();

			CResource::SetPath(0,"");
			stage->texture = CTexture::Load(stage->textureName,0);
		}
		
		// Anim Frames
		GetWindowText(g_hEditAnimFrames,text,sizeof(text));
		stage->numFrames = atoi(text);

		// Anim Fps
		GetWindowText(g_hEditAnimFps,text,sizeof(text));
		stage->animFps = atoi(text);

		// BlendFunc
		sel = SendMessage(g_hComboBlendFunc,CB_GETCURSEL,0,0);
		stage->blendFunc = sel;

		// AlphaFunc
		sel = SendMessage(g_hComboAlphaFunc,CB_GETCURSEL,0,0);
		stage->alphaFunc = sel;

		// Color
		GetWindowText(g_hEditColor,text,sizeof(text));
		ParseVectors(text,4,stage->color);

		// Fade Color
		GetWindowText(g_hEditFadeColor,text,sizeof(text));
		ParseVectors(text,4,stage->fadeColor);

		// Fade
		GetWindowText(g_hEditFade,text,sizeof(text));
		stage->fade = (float)atof(text);

		// Count
		GetWindowText(g_hEditCount,text,sizeof(text));
		stage->count = atoi(text);

		// Time
		GetWindowText(g_hEditTime,text,sizeof(text));
		stage->time = (float)atof(text);

		// Bunching
		GetWindowText(g_hEditBunching,text,sizeof(text));
		stage->bunching = (float)atof(text);

		// Cycles
		GetWindowText(g_hEditCycles,text,sizeof(text));
		stage->cycles = atoi(text);

		// Dead time
		GetWindowText(g_hEditDeadTime,text,sizeof(text));
		stage->deadTime = (float)atof(text);

		// Time offset
		GetWindowText(g_hEditTimeOffset,text,sizeof(text));
		stage->timeOffset = (float)atof(text);

		// Trails
		GetWindowText(g_hEditTrails,text,sizeof(text));
		stage->trails = max(min(atoi(text),MAX_PARTICLE_TRAILS),0);
		sprintf(text,"%d",stage->trails);
		SetWindowText(g_hEditTrails,text);

		// Trail time
		GetWindowText(g_hEditTrailTime,text,sizeof(text));
		stage->trailTime = (float)atof(text);

		// Gravity
		GetWindowText(g_hEditGravity,text,sizeof(text));
		stage->gravity = (float)atof(text);

		// Distribution
		if (SendMessage(g_hCheckInitialAngle,BM_GETCHECK,0,0))
			stage->hasInitialAngle = true;
		else
			stage->hasInitialAngle = false;
		GetWindowText(g_hEditInitialAngle,text,sizeof(text));
		stage->initialAngle = (float)atof(text);

		GetWindowText(g_hEditDistributionValue,text,sizeof(text));
		if (stage->distribution == DISTRIBUTION_BOX || stage->distribution == DISTRIBUTION_CYLINDER)
			ParseVectors(text,3,stage->distributionValue);
		else
			ParseVectors(text,4,stage->distributionValue);

		GetWindowText(g_hEditOffset,text,sizeof(text));
		ParseVectors(text,3,stage->offset);

		// Direction / Orientation
		GetWindowText(g_hEditDirectionValue,text,sizeof(text));
		stage->directionValue[0] = (float)atof(text);

		// Speed0, Speed1
		GetWindowText(g_hEditSpeed0,text,sizeof(text));
		stage->speed[0] = (float)atof(text);
		GetWindowText(g_hEditSpeed1,text,sizeof(text));
		stage->speed[1] = (float)atof(text);

		// Rotation0, Rotation1
		GetWindowText(g_hEditRotation0,text,sizeof(text));
		stage->rotation[0] = (float)atof(text);
		GetWindowText(g_hEditRotation1,text,sizeof(text));
		stage->rotation[1] = (float)atof(text);

		// Size0, Size1
		GetWindowText(g_hEditSize0,text,sizeof(text));
		stage->size[0] = (float)atof(text);
		GetWindowText(g_hEditSize1,text,sizeof(text));
		stage->size[1] = (float)atof(text);

		// Aspect0, Aspect1
		GetWindowText(g_hEditAspect0,text,sizeof(text));
		stage->aspect[0] = (float)atof(text);
		GetWindowText(g_hEditAspect1,text,sizeof(text));
		stage->aspect[1] = (float)atof(text);
			
		// Custom Path
		sel = SendMessage(g_hComboCustomPath,CB_GETCURSEL,0,0);
		stage->customPath = sel;
		GetWindowText(g_hEditCustomPathParms,text,sizeof(text));
		if (stage->customPath == CUSTOM_PATH_FILES)
			ParseVectors(text,3,stage->customPathValue);
		else if (stage->customPath == CUSTOM_PATH_HELIX)
			ParseVectors(text,5,stage->customPathValue);		
		
		// 새 파라미터들로 테스트 파티클 개체 리셋!
		ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle);
	}
	else // Data -> Control
	{
		EnableWindow(g_hEditTexture,stage->show);
		EnableWindow(g_hEditAnimFrames,stage->show);
		EnableWindow(g_hEditAnimFps,stage->show);
		EnableWindow(g_hComboBlendFunc,stage->show);
		EnableWindow(g_hComboAlphaFunc,stage->show);
		EnableWindow(g_hEditColor,stage->show);
		EnableWindow(g_hEditFadeColor,stage->show);
		EnableWindow(g_hEditFade,stage->show);
		EnableWindow(g_hEditCount,stage->show);
		EnableWindow(g_hEditTime,stage->show);
		EnableWindow(g_hEditBunching,stage->show);
		EnableWindow(g_hEditCycles,stage->show);
		EnableWindow(g_hEditDeadTime,stage->show);
		EnableWindow(g_hEditTimeOffset,stage->show);
		EnableWindow(g_hEditTrails,stage->show);
		EnableWindow(g_hEditTrailTime,stage->show);
		EnableWindow(g_hEditGravity,stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_DISTRIBUTION_BOX),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_DISTRIBUTION_SPHERE),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_DISTRIBUTION_CYLINDER),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_DIRECTION_CONE),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_DIRECTION_OUTWARD),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_ORIENTATION_VIEW),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_ORIENTATION_VIEWY),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_ORIENTATION_AIMED),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_ORIENTATION_X),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_ORIENTATION_Y),stage->show);
		EnableWindow(GetDlgItem(g_hDlgEditor,IDC_RADIO_ORIENTATION_Z),stage->show);
		EnableWindow(g_hCheckInitialAngle,stage->show);
		EnableWindow(g_hEditOffset,stage->show);
		EnableWindow(g_hEditDistributionValue,stage->show);
		EnableWindow(g_hEditDirectionValue,stage->show);
		EnableWindow(g_hEditSpeed0,stage->show);
		EnableWindow(g_hEditSpeed1,stage->show);
		EnableWindow(g_hEditRotation0,stage->show);
		EnableWindow(g_hEditRotation1,stage->show);
		EnableWindow(g_hEditSize0,stage->show);
		EnableWindow(g_hEditSize1,stage->show);
		EnableWindow(g_hEditAspect0,stage->show);
		EnableWindow(g_hEditAspect1,stage->show);
		EnableWindow(g_hComboCustomPath,stage->show);
		EnableWindow(g_hEditCustomPathParms,stage->show);
		
		// File
		sprintf(text,"%s%s",PARTICLE_PATH,ParticleManager::g_testParticleShader->filename);
		SetWindowText(g_hStaticParticleFile,text);

		// Depthhack
		sprintf(text,"%.3f",ParticleManager::g_testParticleShader->depthHack);
		SetWindowText(g_hEditDepthHack,text);

		// Stages
		SendMessage(g_hListStages,LB_RESETCONTENT,0,0);
		for (i=0; i < ParticleManager::g_testParticleShader->numStages; i++)
		{
			if (!ParticleManager::g_testParticleShader->stages[i].show)
				sprintf(text,"stage %02d (HIDE)",i);
			else
				sprintf(text,"stage %02d",i);
			SendMessage(g_hListStages,LB_ADDSTRING,0,(LPARAM)text);
		}
		SendMessage(g_hListStages,LB_SETCURSEL,g_testStage,0);

		// Texture
		if (stage->texture)
			SetWindowText(g_hEditTexture,stage->texture->m_szName);
		
		// Anim Frames
		sprintf(text,"%d",stage->numFrames);
		SetWindowText(g_hEditAnimFrames,text);

		// Anim Fps
		sprintf(text,"%d",stage->animFps);
		SetWindowText(g_hEditAnimFps,text);

		// BlendFunc
		SendMessage(g_hComboBlendFunc,CB_SETCURSEL,stage->blendFunc,0);

		// AlphaFunc
		SendMessage(g_hComboAlphaFunc,CB_SETCURSEL,stage->alphaFunc,0);

		// Color
		sprintf(text,"%.3f %.3f %.3f %.3f",stage->color.x,stage->color.y,stage->color.z,stage->color.w);
		SetWindowText(g_hEditColor,text);
		g_sampleColor = RGB((int)(255 * stage->color.x),(int)(255 * stage->color.y),(int)(255 * stage->color.z));
		InvalidateRect(g_hStaticColorSample,NULL,TRUE);

		// Fade Color
		sprintf(text,"%.3f %.3f %.3f %.3f",stage->fadeColor.x,stage->fadeColor.y,stage->fadeColor.z,stage->fadeColor.w);
		SetWindowText(g_hEditFadeColor,text);
		g_sampleFadeColor = RGB((int)(255 * stage->fadeColor.x),(int)(255 * stage->fadeColor.y),(int)(255 * stage->fadeColor.z));
		InvalidateRect(g_hStaticFadeColorSample,NULL,TRUE);

		// Fade
		sprintf(text,"%.3f",stage->fade);
		SetWindowText(g_hEditFade,text);
		SendMessage(g_hSliderFade,TBM_SETPOS,TRUE,(LPARAM)(stage->fade / MAX_FADE * 1000.f));

		// Count
		sprintf(text,"%d",stage->count);
		SetWindowText(g_hEditCount,text);
		SendMessage(g_hSliderCount,TBM_SETPOS,TRUE,(LPARAM)((float)stage->count / MAX_COUNT * 1000.f));

		// Time
		sprintf(text,"%.3f",stage->time);
		SetWindowText(g_hEditTime,text);
		SendMessage(g_hSliderTime,TBM_SETPOS,TRUE,(LPARAM)(stage->time / MAX_TIME * 1000.f));

		// Bunching
		sprintf(text,"%.3f",stage->bunching);
		SetWindowText(g_hEditBunching,text);
		SendMessage(g_hSliderBunching,TBM_SETPOS,TRUE,(LPARAM)(stage->bunching / MAX_BUNCHING * 1000.f));

		// Cycles
		sprintf(text,"%d",stage->cycles);
		SetWindowText(g_hEditCycles,text);

		// Dead time
		sprintf(text,"%.3f",stage->deadTime);
		SetWindowText(g_hEditDeadTime,text);

		// Time offset
		sprintf(text,"%.3f",stage->timeOffset);
		SetWindowText(g_hEditTimeOffset,text);

		// Trails
		sprintf(text,"%d",stage->trails);
		SetWindowText(g_hEditTrails,text);

		// Trail time
		sprintf(text,"%.3f",stage->trailTime);
		SetWindowText(g_hEditTrailTime,text);

		// Gravity
		sprintf(text,"%.3f",stage->gravity);
		SetWindowText(g_hEditGravity,text);
		SendMessage(g_hSliderGravity,TBM_SETPOS,TRUE,(LPARAM)((stage->gravity / MAX_GRAVITY + 1.f) * 0.5f * 1000.f));

		// Distribution
		if (stage->distribution == DISTRIBUTION_BOX || stage->distribution == DISTRIBUTION_CYLINDER)
			sprintf(text,"%.3f %.3f %.3f",stage->distributionValue[0],stage->distributionValue[1],stage->distributionValue[2]);
		else
			sprintf(text,"%.3f %.3f %.3f %.3f",stage->distributionValue[0],stage->distributionValue[1],stage->distributionValue[2],stage->distributionValue[3]);
		SetWindowText(g_hEditDistributionValue,text);

		SendMessage(g_hCheckInitialAngle,BM_SETCHECK,stage->hasInitialAngle,0);
		EnableWindow(g_hEditInitialAngle,stage->hasInitialAngle);
		sprintf(text,"%.3f",stage->initialAngle);
		SetWindowText(g_hEditInitialAngle,text);
		
		sprintf(text,"%.3f %.3f %.3f",stage->offset.x,stage->offset.y,stage->offset.z);
		SetWindowText(g_hEditOffset,text);

		CheckRadioButton(g_hDlgEditor,IDC_RADIO_DISTRIBUTION_BOX,IDC_RADIO_DISTRIBUTION_CYLINDER,
			IDC_RADIO_DISTRIBUTION_BOX + stage->distribution);

		// Direction / Orientation
		CheckRadioButton(g_hDlgEditor,IDC_RADIO_DIRECTION_CONE,IDC_RADIO_DIRECTION_OUTWARD,
			IDC_RADIO_DIRECTION_CONE + stage->direction);

		sprintf(text,"%.3f",stage->directionValue[0]);
		SetWindowText(g_hEditDirectionValue,text);

		CheckRadioButton(g_hDlgEditor,IDC_RADIO_ORIENTATION_VIEW,IDC_RADIO_ORIENTATION_Z,
			IDC_RADIO_ORIENTATION_VIEW + stage->orientation);

		// Speed0, Speed1
		sprintf(text,"%.3f",stage->speed[0]);
		SetWindowText(g_hEditSpeed0,text);
		SendMessage(g_hSliderSpeed0,TBM_SETPOS,TRUE,(LPARAM)((stage->speed[0] / MAX_SPEED + 1.f) * 0.5f * 1000.f));
		sprintf(text,"%.3f",stage->speed[1]);
		SetWindowText(g_hEditSpeed1,text);
		SendMessage(g_hSliderSpeed1,TBM_SETPOS,TRUE,(LPARAM)((stage->speed[1] / MAX_SPEED + 1.f) * 0.5f * 1000.f));

		// Rotation0, Rotation1
		sprintf(text,"%.3f",stage->rotation[0]);
		SetWindowText(g_hEditRotation0,text);		
		SendMessage(g_hSliderRotation0,TBM_SETPOS,TRUE,(LPARAM)(stage->rotation[0] / MAX_ROTATION * 1000.f));
		sprintf(text,"%.3f",stage->rotation[1]);
		SetWindowText(g_hEditRotation1,text);
		SendMessage(g_hSliderRotation1,TBM_SETPOS,TRUE,(LPARAM)(stage->rotation[1] / MAX_ROTATION * 1000.f));

		// Size0, Size1
		sprintf(text,"%.3f",stage->size[0]);
		SetWindowText(g_hEditSize0,text);
		SendMessage(g_hSliderSize0,TBM_SETPOS,TRUE,(LPARAM)(stage->size[0] / MAX_SIZE * 1000.f));
		sprintf(text,"%.3f",stage->size[1]);
		SetWindowText(g_hEditSize1,text);
		SendMessage(g_hSliderSize1,TBM_SETPOS,TRUE,(LPARAM)(stage->size[1] / MAX_SIZE * 1000.f));

		// Aspect0, Aspect1
		sprintf(text,"%.3f",stage->aspect[0]);
		SetWindowText(g_hEditAspect0,text);
		SendMessage(g_hSliderAspect0,TBM_SETPOS,TRUE,(LPARAM)(stage->aspect[0] / MAX_ASPECT * 1000.f));
		sprintf(text,"%.3f",stage->aspect[1]);
		SetWindowText(g_hEditAspect1,text);
		SendMessage(g_hSliderAspect1,TBM_SETPOS,TRUE,(LPARAM)(stage->aspect[1] / MAX_ASPECT * 1000.f));

		// Custom Path
		SendMessage(g_hComboCustomPath,CB_SETCURSEL,stage->customPath,0);
		if (stage->customPath == CUSTOM_PATH_FILES)
			sprintf(text,"%.3f %.3f %.3f",
			stage->customPathValue[0],stage->customPathValue[1],stage->customPathValue[2]);
		else if (stage->customPath == CUSTOM_PATH_HELIX)
			sprintf(text,"%.3f %.3f %.3f %.3f %.3f",
			stage->customPathValue[0],stage->customPathValue[1],stage->customPathValue[2],stage->customPathValue[3],stage->customPathValue[4]);
		else
			sprintf(text,"");
		SetWindowText(g_hEditCustomPathParms,text);
	}
}

static int CenterWindow(HWND hChild,HWND hParent)
{
	RECT rcParent, rcChild;
	long x, y, w, h;

	if (!hParent) 
		hParent = GetDesktopWindow();

	GetWindowRect(hParent,&rcParent);
	GetWindowRect(hChild,&rcChild);

	w=rcChild.right-rcChild.left;
	h=rcChild.bottom-rcChild.top;

	x = LONG((rcParent.right-w)/2);
	y = LONG((rcParent.bottom-h)/2);

	return MoveWindow(hChild,x,y,w,h,TRUE);
}

static BOOL NewParticleDlgProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
	HWND		hTemp;
	char		buffer[4096];
	char		*ptr;
	int			count;
	int			i;
	
	switch (msg)
	{
		case WM_INITDIALOG:
			// 카피용 파티클 리스트 만들기
			hTemp = GetDlgItem(hWnd,IDC_COMBO_PARTICLE);
			
			count = ParticleManager::GetParticleNameList(buffer,sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendMessage(hTemp,CB_ADDSTRING,0,(LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}
			SendMessage(hTemp,CB_SETCURSEL,0,0);

			EnableWindow(hTemp,false);
			
			// 파티클 파일 리스트 만들기
			hTemp = GetDlgItem(hWnd,IDC_COMBO_PARTICLE_FILE);

			count = GetFileList(PARTICLE_PATH,".dat",buffer,sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendMessage(hTemp,CB_ADDSTRING,0,(LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}
			SendMessage(hTemp,CB_SETCURSEL,0,0);
			
			CenterWindow(hWnd,NULL);
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDC_CHECK_COPY_FROM:
				{
					int check = SendMessage((HWND)lParam,BM_GETCHECK,0,0);
					EnableWindow(GetDlgItem(hWnd,IDC_COMBO_PARTICLE),check);
					return TRUE;
				}
				case IDOK:
				{
					GetWindowText(GetDlgItem(hWnd,IDC_EDIT_PARTICLE_NAME),g_szNewParticleName,sizeof(g_szNewParticleName));
					if (!g_szNewParticleName[0])
					{
						MessageBox(hWnd,"Particle name length must be greater than 0","Error",MB_OK | MB_ICONSTOP);
						return TRUE;
					}

					if (ParticleManager::IsExistParticleName(g_szNewParticleName))
					{
						MessageBox(hWnd,"Same particle name already exist","Error",MB_OK | MB_ICONSTOP);
						return TRUE;
					}
					
					int check = SendMessage(GetDlgItem(hWnd,IDC_CHECK_COPY_FROM),BM_GETCHECK,0,0);
					if (check)
						GetWindowText(GetDlgItem(hWnd,IDC_COMBO_PARTICLE),g_szNewParticleCopyName,sizeof(g_szNewParticleCopyName));
					else
						g_szNewParticleCopyName[0] = 0;

					GetWindowText(GetDlgItem(hWnd,IDC_COMBO_PARTICLE_FILE),g_szNewPartcleFilename,sizeof(g_szNewPartcleFilename));

					EndDialog(hWnd,1);
					return TRUE;
				}
				case IDCANCEL:
				{
					EndDialog(hWnd,0);
					return TRUE;
				}
			}
			break;
	}

	return FALSE;
}

static LRESULT SampleColorWndProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT		ps;
	RECT			rect;
	HDC				hDC;
	HBRUSH			hBrush;

	switch (msg)
	{
		case WM_PAINT:
			hBrush = CreateSolidBrush(g_sampleColor);

			hDC = BeginPaint(hWnd,&ps);

			SelectObject(hDC,hBrush);

			GetClientRect(hWnd,&rect);
			FillRect(hDC,&rect,hBrush);

			EndPaint(hWnd,&ps);

			DeleteObject(hBrush);		
			return 0;
	}

	return CallWindowProc(_SampleColorWndProc,hWnd,msg,wParam,lParam);
}

static LRESULT SampleFadeColorWndProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
		case WM_PAINT:
		{
			PAINTSTRUCT ps;
			RECT rect;	
			HBRUSH hBrush;
			HDC hDC;

			hDC = BeginPaint(hWnd,&ps);

			hBrush = CreateSolidBrush(g_sampleFadeColor);
			SelectObject(hDC,hBrush);

			GetClientRect(hWnd,&rect);
			FillRect(hDC,&rect,hBrush);

			EndPaint(hWnd,&ps);

			DeleteObject(hBrush);
			return 0;
		}
	}

	return CallWindowProc(_SampleFadeColorWndProc,hWnd,msg,wParam,lParam);
}

static BOOL EditorDlgProc( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
	static OPENFILENAME	ofn;
	static CHOOSECOLOR	cc;
	static COLORREF		crCustomColors[16];
	float				red, green, blue, alpha;
	char				text[64];
	char				buffer[4096];
	char				*ptr;
	int					count;
	int					i;

	switch (msg)
	{
		case WM_INITDIALOG:
			g_hDlgEditor = hWnd;

			g_hStaticParticleFile = GetDlgItem(g_hDlgEditor,IDC_PARTICLE_FILE);
			g_hStaticColorSample = GetDlgItem(g_hDlgEditor,IDC_COLOR_SAMPLE);
			g_hStaticFadeColorSample = GetDlgItem(g_hDlgEditor,IDC_FADE_COLOR_SAMPLE);
			g_hStaticCustomPathParmsDesc = GetDlgItem(g_hDlgEditor,IDC_CUSTOM_PATH_PARMS_DESC);

			g_hListStages = GetDlgItem(g_hDlgEditor,IDC_LIST_STAGES);

			g_hCheckInitialAngle = GetDlgItem(g_hDlgEditor,IDC_CHECK_INITIAL_ANGLE);
			
			g_hComboBlendFunc = GetDlgItem(g_hDlgEditor,IDC_COMBO_BLENDFUNC);
			SendMessage(g_hComboBlendFunc,CB_ADDSTRING,0,(LPARAM)"NO BLENDFUNC");
			SendMessage(g_hComboBlendFunc,CB_ADDSTRING,0,(LPARAM)"BLEND");
			SendMessage(g_hComboBlendFunc,CB_ADDSTRING,0,(LPARAM)"ADD");
			SendMessage(g_hComboBlendFunc,CB_ADDSTRING,0,(LPARAM)"ADDBLEND");
			SendMessage(g_hComboBlendFunc,CB_ADDSTRING,0,(LPARAM)"MODULATE");
			SendMessage(g_hComboBlendFunc,CB_ADDSTRING,0,(LPARAM)"MODULATE2X");
			SendMessage(g_hComboBlendFunc,CB_SETCURSEL,0,0);

			g_hComboAlphaFunc = GetDlgItem(g_hDlgEditor,IDC_COMBO_ALPHAFUNC);
			SendMessage(g_hComboAlphaFunc,CB_ADDSTRING,0,(LPARAM)"NO ALPHAFUNC");
			SendMessage(g_hComboAlphaFunc,CB_ADDSTRING,0,(LPARAM)"GT0");
			SendMessage(g_hComboAlphaFunc,CB_ADDSTRING,0,(LPARAM)"GE128");
			SendMessage(g_hComboAlphaFunc,CB_ADDSTRING,0,(LPARAM)"LT128");
			SendMessage(g_hComboAlphaFunc,CB_SETCURSEL,0,0);

			g_hComboCustomPath = GetDlgItem(g_hDlgEditor,IDC_COMBO_CUSTOM_PATH);
			SendMessage(g_hComboCustomPath,CB_ADDSTRING,0,(LPARAM)"Standard");
			SendMessage(g_hComboCustomPath,CB_ADDSTRING,0,(LPARAM)"Files");
			SendMessage(g_hComboCustomPath,CB_ADDSTRING,0,(LPARAM)"Helix");
			SendMessage(g_hComboCustomPath,CB_SETCURSEL,0,0);

			g_hEditDepthHack = GetDlgItem(g_hDlgEditor,IDC_EDIT_DEPTHHACK);
			g_hEditTexture = GetDlgItem(g_hDlgEditor,IDC_EDIT_TEXTURE);
			g_hEditAnimFrames = GetDlgItem(g_hDlgEditor,IDC_EDIT_ANIM_FRAMES);
			g_hEditAnimFps = GetDlgItem(g_hDlgEditor,IDC_EDIT_ANIM_FPS);
			g_hEditColor = GetDlgItem(g_hDlgEditor,IDC_EDIT_COLOR);
			g_hEditFadeColor = GetDlgItem(g_hDlgEditor,IDC_EDIT_FADE_COLOR);
			g_hEditFade = GetDlgItem(g_hDlgEditor,IDC_EDIT_FADE);
			g_hEditCount = GetDlgItem(g_hDlgEditor,IDC_EDIT_COUNT);
			g_hEditTime = GetDlgItem(g_hDlgEditor,IDC_EDIT_TIME);
			g_hEditBunching = GetDlgItem(g_hDlgEditor,IDC_EDIT_BUNCHING);
			g_hEditCycles = GetDlgItem(g_hDlgEditor,IDC_EDIT_CYCLES);
			g_hEditDeadTime = GetDlgItem(g_hDlgEditor,IDC_EDIT_DEADTIME);
			g_hEditTimeOffset = GetDlgItem(g_hDlgEditor,IDC_EDIT_TIMEOFFSET);
			g_hEditTrails = GetDlgItem(g_hDlgEditor,IDC_EDIT_TRAILS);
			g_hEditTrailTime = GetDlgItem(g_hDlgEditor,IDC_EDIT_TRAILTIME);
			g_hEditGravity = GetDlgItem(g_hDlgEditor,IDC_EDIT_GRAVITY);
			g_hEditDistributionValue = GetDlgItem(g_hDlgEditor,IDC_EDIT_DISTRIBUTION_VALUE);
			g_hEditInitialAngle = GetDlgItem(g_hDlgEditor,IDC_EDIT_INITIAL_ANGLE);
			g_hEditOffset = GetDlgItem(g_hDlgEditor,IDC_EDIT_OFFSET);
			g_hEditDirectionValue = GetDlgItem(g_hDlgEditor,IDC_EDIT_DIRECTION_VALUE);
			g_hEditSpeed0 = GetDlgItem(g_hDlgEditor,IDC_EDIT_SPEED0);
			g_hEditSpeed1 = GetDlgItem(g_hDlgEditor,IDC_EDIT_SPEED1);
			g_hEditRotation0 = GetDlgItem(g_hDlgEditor,IDC_EDIT_ROTATION0);
			g_hEditRotation1 = GetDlgItem(g_hDlgEditor,IDC_EDIT_ROTATION1);
			g_hEditSize0 = GetDlgItem(g_hDlgEditor,IDC_EDIT_SIZE0);
			g_hEditSize1 = GetDlgItem(g_hDlgEditor,IDC_EDIT_SIZE1);
			g_hEditAspect0 = GetDlgItem(g_hDlgEditor,IDC_EDIT_ASPECT0);
			g_hEditAspect1 = GetDlgItem(g_hDlgEditor,IDC_EDIT_ASPECT1);
			g_hEditCustomPathParms = GetDlgItem(g_hDlgEditor,IDC_EDIT_CUSTOM_PATH_PARMS);

			g_hSliderFade = GetDlgItem(g_hDlgEditor,IDC_SLIDER_FADE);
			SendMessage(g_hSliderFade,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderCount = GetDlgItem(g_hDlgEditor,IDC_SLIDER_COUNT);
			SendMessage(g_hSliderCount,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderTime = GetDlgItem(g_hDlgEditor,IDC_SLIDER_TIME);
			SendMessage(g_hSliderTime,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderBunching = GetDlgItem(g_hDlgEditor,IDC_SLIDER_BUNCHING);
			SendMessage(g_hSliderBunching,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderGravity = GetDlgItem(g_hDlgEditor,IDC_SLIDER_GRAVITY);
			SendMessage(g_hSliderGravity,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderSpeed0 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_SPEED0);
			SendMessage(g_hSliderSpeed0,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));
			g_hSliderSpeed1 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_SPEED1);
			SendMessage(g_hSliderSpeed1,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderRotation0 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_ROTATION0);
			SendMessage(g_hSliderRotation0,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));
			g_hSliderRotation1 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_ROTATION1);
			SendMessage(g_hSliderRotation1,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderSize0 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_SIZE0);
			SendMessage(g_hSliderSize0,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));
			g_hSliderSize1 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_SIZE1);
			SendMessage(g_hSliderSize1,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			g_hSliderAspect0 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_ASPECT0);
			SendMessage(g_hSliderAspect0,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));
			g_hSliderAspect1 = GetDlgItem(g_hDlgEditor,IDC_SLIDER_ASPECT1);
			SendMessage(g_hSliderAspect1,TBM_SETRANGE,0,(LPARAM)MAKELONG(0,1000));

			_SampleColorWndProc = (WNDPROC)SetWindowLong(g_hStaticColorSample,GWL_WNDPROC,(LONG)SampleColorWndProc);
			_SampleFadeColorWndProc = (WNDPROC)SetWindowLong(g_hStaticFadeColorSample,GWL_WNDPROC,(LONG)SampleFadeColorWndProc);
			
			g_hComboParticle = GetDlgItem(g_hDlgEditor,IDC_COMBO_PARTICLE);
			count = ParticleManager::GetParticleNameList(buffer,sizeof(buffer));
			ptr = buffer;
			for (i = 0; i < count; i++)
			{
				SendMessage(g_hComboParticle,CB_ADDSTRING,0,(LPARAM)ptr);
				ptr = ptr + strlen(ptr) + 1;
			}
			
			// 첫번째 파티클을 선택
			SendMessage(g_hComboParticle,CB_SETCURSEL,0,0);
			SendMessage(g_hComboParticle,CB_GETLBTEXT,0,(LPARAM)text);
			ParticleManager::g_testParticleShader = ParticleManager::FindParticleShader(text);

			UpdateData(FALSE);
			return TRUE;
		case WM_CLOSE:
			ToggleParticleEditor();
			return TRUE;
		case WM_HSCROLL:
			switch (GetDlgCtrlID((HWND)lParam))
			{
				case IDC_SLIDER_COUNT:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%d",(int)((pos / 1000.f) * MAX_COUNT));
					SetWindowText(g_hEditCount,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_FADE:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_FADE));
					SetWindowText(g_hEditFade,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_TIME:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_TIME));
					SetWindowText(g_hEditTime,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_BUNCHING:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_BUNCHING));
					SetWindowText(g_hEditBunching,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_GRAVITY:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)(((pos / 1000.f) - 0.5f) * 2.f * MAX_GRAVITY));
					SetWindowText(g_hEditGravity,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_SPEED0:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)(((pos / 1000.f) - 0.5f) * 2.f * MAX_SPEED));
					SetWindowText(g_hEditSpeed0,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_SPEED1:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)(((pos / 1000.f) - 0.5f) * 2.f * MAX_SPEED));
					SetWindowText(g_hEditSpeed1,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_ROTATION0:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_ROTATION));
					SetWindowText(g_hEditRotation0,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_ROTATION1:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_ROTATION));
					SetWindowText(g_hEditRotation1,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_SIZE0:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_SIZE));
					SetWindowText(g_hEditSize0,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_SIZE1:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_SIZE));
					SetWindowText(g_hEditSize1,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_ASPECT0:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_ASPECT));
					SetWindowText(g_hEditAspect0,text);
					UpdateData(TRUE);
					return TRUE;
				}
				case IDC_SLIDER_ASPECT1:
				{
					int pos = SendMessage((HWND)lParam,TBM_GETPOS,0,0);
					sprintf(text,"%.3f",(float)((pos / 1000.f) * MAX_ASPECT));
					SetWindowText(g_hEditAspect1,text);
					UpdateData(TRUE);
					return TRUE;
				}
			}			
			break;
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDC_COMBO_PARTICLE:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam,CB_GETCURSEL,0,0);
						SendMessage((HWND)lParam,CB_GETLBTEXT,(WPARAM)sel,(LPARAM)text);
						ParticleManager::g_testParticleShader = ParticleManager::FindParticleShader(text);
						SendMessage(g_hListStages,LB_SETCURSEL,0,0);
						g_testStage = 0;
						UpdateData(FALSE);
						ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle,ParticleManager::g_testParticleShader->name);
					}				
					return TRUE;
				}
				case IDC_COMBO_BLENDFUNC:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam,CB_GETCURSEL,0,0);
						ParticleManager::g_testParticleShader->stages[g_testStage].blendFunc = sel;
						UpdateData(TRUE);
					}
					return TRUE;
				}
				case IDC_COMBO_ALPHAFUNC:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam,CB_GETCURSEL,0,0);
						ParticleManager::g_testParticleShader->stages[g_testStage].alphaFunc = sel;
						UpdateData(TRUE);
					}
					return TRUE;
				}
				case IDC_COMBO_CUSTOM_PATH:
				{
					if (HIWORD(wParam) == CBN_SELCHANGE)
					{
						int sel = SendMessage((HWND)lParam,CB_GETCURSEL,0,0);
						ParticleManager::g_testParticleShader->stages[g_testStage].customPath = sel;
						UpdateData(FALSE);

						switch (sel)
						{
							case CUSTOM_PATH_FILES:
								SetWindowText(g_hStaticCustomPathParmsDesc,"radialSpeed axialSpeed size");
								break;
							case CUSTOM_PATH_HELIX:
								SetWindowText(g_hStaticCustomPathParmsDesc,"radialSpeed axialSpeed sizeX sizeY sizeZ");
								break;
							case CUSTOM_PATH_STANDARD:
								SetWindowText(g_hStaticCustomPathParmsDesc,"");
								break;
						}
						UpdateData(TRUE);
					}
					return TRUE;
				}
				case IDC_LIST_STAGES:
				{
					if (HIWORD(wParam) == LBN_SELCHANGE)
					{
						g_testStage = SendMessage(g_hListStages,LB_GETCURSEL,0,0);
						UpdateData(FALSE);
					}
					return TRUE;
				}
				case IDC_CHECK_INITIAL_ANGLE:
				{
					int check = SendMessage((HWND)lParam,BM_GETCHECK,0,0);
					EnableWindow(g_hEditInitialAngle,check);
					return TRUE;
				}
				case IDC_RADIO_DISTRIBUTION_BOX:
				case IDC_RADIO_DISTRIBUTION_SPHERE:
				case IDC_RADIO_DISTRIBUTION_CYLINDER:
				{
					ParticleManager::g_testParticleShader->stages[g_testStage].distribution = 
						(int)LOWORD(wParam) - IDC_RADIO_DISTRIBUTION_BOX;
					UpdateData(FALSE);
					ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle);
					return TRUE;
				}
				case IDC_RADIO_DIRECTION_CONE:
				case IDC_RADIO_DIRECTION_OUTWARD:
				{
					ParticleManager::g_testParticleShader->stages[g_testStage].direction =
						(int)LOWORD(wParam) - IDC_RADIO_DIRECTION_CONE;
					UpdateData(FALSE);
					ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle);
					return TRUE;
				}
				case IDC_RADIO_ORIENTATION_VIEW:
				case IDC_RADIO_ORIENTATION_VIEWY:
				case IDC_RADIO_ORIENTATION_AIMED:
				case IDC_RADIO_ORIENTATION_X:
				case IDC_RADIO_ORIENTATION_Y:
				case IDC_RADIO_ORIENTATION_Z:
				{
					ParticleManager::g_testParticleShader->stages[g_testStage].orientation =
						(int)LOWORD(wParam) - IDC_RADIO_ORIENTATION_VIEW;
					UpdateData(FALSE);
					ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle);
					return TRUE;
				}
				case IDC_TEXTURE:
				{
					char szFilter[] = "Texture Files (*.DDS, *.GTX)\0*.dds;*.gtx\0All Files (*.*)\0*.*\0\0";
					char filename[256];
					char initialDir[1024];
					char cwd[1024];
					
					_getcwd(cwd,sizeof(cwd));
					sprintf(initialDir,"%s\\Data\\Effect\\Tex",cwd);
					memset(filename,0,sizeof(filename));
					memset(&ofn,0,sizeof(ofn));
					ofn.lStructSize = sizeof(ofn);
					ofn.lpstrFileTitle = filename;
					ofn.lpstrTitle = "Find Texture File..";
					ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
					ofn.hwndOwner = hWnd;
					ofn.lpstrFilter = szFilter;
					ofn.nMaxFileTitle = sizeof(filename);
					ofn.lpstrInitialDir = initialDir;
					if (GetOpenFileName(&ofn) == IDOK)
					{
						// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
						_chdir(cwd);
						sprintf(text,"Data/Effect/Tex/%s",filename);
						SetWindowText(g_hEditTexture,text);
						UpdateData(TRUE);
					}
					return TRUE;
				}
				case IDC_COLOR:
				{
					GetWindowText(g_hEditColor,text,sizeof(text));
					sscanf(text,"%f %f %f %f",&red,&green,&blue,&alpha);

					memset(&cc,0,sizeof(cc));
					cc.lStructSize = sizeof(cc);
					cc.hwndOwner = hWnd;
					cc.rgbResult = RGB((int)(red * 255),(int)(green * 255),(int)(blue * 255));
					cc.lpCustColors = crCustomColors;
					cc.Flags = CC_RGBINIT | CC_FULLOPEN;					
					if (ChooseColor(&cc) == IDOK)
					{
						red = GetRValue(cc.rgbResult) / 255.f;
						green = GetGValue(cc.rgbResult) / 255.f;
						blue = GetBValue(cc.rgbResult) / 255.f;

						sprintf(text,"%.3f %.3f %.3f %.3f",red,green,blue,alpha);
						SetWindowText(g_hEditColor,text);

						g_sampleColor = cc.rgbResult;
						InvalidateRect(g_hStaticColorSample,NULL,TRUE);
						
						UpdateData(TRUE);
					}
					return TRUE;
				}
				case IDC_FADE_COLOR:
				{
					GetWindowText(g_hEditFadeColor,text,sizeof(text));
					sscanf(text,"%f %f %f %f",&red,&green,&blue,&alpha);
					
					memset(&cc,0,sizeof(cc));
					cc.lStructSize = sizeof(cc);
					cc.hwndOwner = hWnd;
					cc.rgbResult = RGB((int)(red * 255),(int)(green * 255),(int)(blue * 255));
					cc.lpCustColors = crCustomColors;
					cc.Flags = CC_RGBINIT | CC_FULLOPEN;					
					if (ChooseColor(&cc) == IDOK)
					{
						red = GetRValue(cc.rgbResult) / 255.f;
						green = GetGValue(cc.rgbResult) / 255.f;
						blue = GetBValue(cc.rgbResult) / 255.f;

						sprintf(text,"%.3f %.3f %.3f %.3f",red,green,blue,alpha);
						SetWindowText(g_hEditFadeColor,text);

						g_sampleFadeColor = cc.rgbResult;
						InvalidateRect(g_hStaticFadeColorSample,NULL,TRUE);

						UpdateData(TRUE);
					}
					return TRUE;
				}
				case IDC_ADD_STAGE:
				{
					if (ParticleManager::g_testParticleShader->numStages == MAX_PARTICLE_SHADER_STAGES)
					{
						MessageBox(hWnd,"No more particle shader stage","Notification",MB_OK | MB_ICONSTOP);
						TRACE("MAX_PARTICLE_SHADER_STAGES\n");
						return TRUE;
					}

					ParticleManager::AddStage(ParticleManager::g_testParticleShader);
					
					UpdateData(FALSE);
					ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle);

					return TRUE;
				}
				case IDC_DEL_STAGE:
				{
					if (ParticleManager::g_testParticleShader->numStages == 1)
					{
						MessageBox(hWnd,"One stage should be exist at least","Notification",MB_OK | MB_ICONSTOP);
						return TRUE;
					}

					if (MessageBox(hWnd,"Are you sure you want to remove this stage ?","Confirmation",MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						ParticleManager::DeleteStage(ParticleManager::g_testParticleShader,g_testStage);
						UpdateData(FALSE);
						ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle);
					}					
					return TRUE;
				}
				case IDC_HIDE_STAGE:
				{
					ParticleManager::g_testParticleShader->stages[g_testStage].show = false;
					UpdateData(FALSE);
					return TRUE;
				}
				case IDC_SHOW_STAGE:
				{
					ParticleManager::g_testParticleShader->stages[g_testStage].show = true;
					UpdateData(FALSE);
					return TRUE;
				}
				case IDC_NEW:
				{
					if (DialogBox((HINSTANCE)GetModuleHandle(NULL),MAKEINTRESOURCE(IDD_NEW_PARTICLE),
						NULL,(DLGPROC)NewParticleDlgProc))
					{
						SendMessage(g_hComboParticle,CB_ADDSTRING,0,(LPARAM)g_szNewParticleName);
						SendMessage(g_hComboParticle,CB_SELECTSTRING,0,(LPARAM)g_szNewParticleName);

						ParticleManager::g_testParticleShader = ParticleManager::NewParticleShader(g_szNewParticleName,g_szNewPartcleFilename);

						if (g_szNewParticleCopyName[0])
						{
							prtShader_t *src = ParticleManager::FindParticleShader(g_szNewParticleCopyName);
							ParticleManager::g_testParticleShader->depthHack = src->depthHack;
							ParticleManager::g_testParticleShader->numStages = src->numStages;
							for (i=0; i < src->numStages; i++)
							{
								memcpy(&ParticleManager::g_testParticleShader->stages[i],&src->stages[i],sizeof(prtShaderStage_t));
								ParticleManager::g_testParticleShader->stages[i].texture = CTexture::Load(src->stages[i].textureName,0);
							}
						}
						else
						{
							ParticleManager::AddStage(ParticleManager::g_testParticleShader);
						}

						g_testStage = 0;
						UpdateData(FALSE);
						ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle,g_szNewParticleName);
					}
					return TRUE;
				}
				case IDC_SAVE:
				{
					UpdateData(TRUE);
					ParticleManager::WriteParticleShader(ParticleManager::g_testParticleShader);
					return TRUE;
				}
				case IDC_SAVE_AS:
				{
					char filename[256];
					char initialDir[1024];
					char cwd[1024];		

					_getcwd(cwd,sizeof(cwd));
					sprintf(initialDir,"%s\\Data\\Effect\\Sprite",cwd);
					memset(filename,0,sizeof(filename));
					memset(&ofn,0,sizeof(OPENFILENAME));
					ofn.lStructSize = sizeof(OPENFILENAME);
					ofn.Flags = OFN_OVERWRITEPROMPT;
					ofn.hwndOwner = hWnd;
					ofn.lpstrFile = filename;
					ofn.lpstrTitle = "Save As...";
					ofn.lpstrFilter = "Particle file(.DAT;.TXT;)\0*.DAT;*.TXT;\0\0";
					ofn.nMaxFile = sizeof(filename);
					ofn.lpstrInitialDir = initialDir;
					if (GetSaveFileName(&ofn) == IDOK)
					{
						// HACK: GetSaveFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
						_chdir(cwd);
						UpdateData(TRUE);
						ParticleManager::WriteParticleShader(ParticleManager::g_testParticleShader,filename);
					}
					return TRUE;
				}
				case IDC_SAVE_ALL:
				{
					UpdateData(TRUE);
					ParticleManager::WriteAllParticleShaders();
					return TRUE;
				}
				case IDC_DELETE:
				{
					if (MessageBox(hWnd,"Are you sure you want to remove this particle ?","Confirmation",MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						int index;

						index = SendMessage(g_hComboParticle,CB_FINDSTRING,0,(LPARAM)ParticleManager::g_testParticleShader->name);
						SendMessage(g_hComboParticle,CB_DELETESTRING,index,0);
						
						ParticleManager::DeleteParticleShader(ParticleManager::g_testParticleShader);

						SendMessage(g_hComboParticle,CB_SETCURSEL,0,0);
						SendMessage(g_hComboParticle,CB_GETLBTEXT,(WPARAM)0,(LPARAM)text);
						ParticleManager::g_testParticleShader = ParticleManager::FindParticleShader(text);
						g_testStage = 0;

						UpdateData(FALSE);
						
						ParticleEntityManager::ResetParticle(ParticleEntityManager::g_hTestParticle,ParticleManager::g_testParticleShader->name);
						return TRUE;
					}
				}
				case IDC_MOVE_POSITIVE_X:
					ParticleEntityManager::g_testParticleOffset.x += 5;
					UpdateData(TRUE);
					return TRUE;
				case IDC_MOVE_NEGATIVE_X:
					ParticleEntityManager::g_testParticleOffset.x -= 5;
					UpdateData(TRUE);
					return TRUE;
				case IDC_MOVE_POSITIVE_Y:
					ParticleEntityManager::g_testParticleOffset.y += 5;
					UpdateData(TRUE);
					return TRUE;
				case IDC_MOVE_NEGATIVE_Y:
					ParticleEntityManager::g_testParticleOffset.y -= 5;
					UpdateData(TRUE);
					return TRUE;
				case IDC_MOVE_POSITIVE_Z:
					ParticleEntityManager::g_testParticleOffset.z += 5;
					UpdateData(TRUE);
					return TRUE;
				case IDC_MOVE_NEGATIVE_Z:
					ParticleEntityManager::g_testParticleOffset.z -= 5;
					UpdateData(TRUE);
					return TRUE;
				case IDC_CHECK_WIREFRAME:
					ParticleEntityManager::g_showWireFrame = !ParticleEntityManager::g_showWireFrame;
					return TRUE;
				case IDC_CHECK_FREEZE:
					ParticleEntityManager::g_freeze = !ParticleEntityManager::g_freeze;
					return TRUE;
				case IDC_APPLY:
					UpdateData(TRUE);
					UpdateData(FALSE); // 슬라이더 조절
					return TRUE;	
			}
			return FALSE;
	}

	return FALSE;
}

void ToggleParticleEditor()
{
	static bool particleEditorCreated = false;

	g_showParticleEditor = !g_showParticleEditor;

	if (g_showParticleEditor)
	{
		if (!particleEditorCreated)
		{
			particleEditorCreated = true;

			CreateDialog((HINSTANCE)GetModuleHandle(NULL),MAKEINTRESOURCE(IDD_PARTICLE_EDITOR),
				g_pMyD3DApp->m_hWnd,(DLGPROC)EditorDlgProc);
		}

		ShowWindow(g_hDlgEditor,SW_SHOW);

		if (ParticleEntityManager::g_hTestParticle == -1)
			ParticleEntityManager::g_hTestParticle = 
			ParticleEntityManager::AddParticle(ParticleManager::g_testParticleShader->name,D3DXVECTOR3(0,0,0),false);
	}
	else
	{
		ShowWindow(g_hDlgEditor,SW_HIDE);

		if (ParticleEntityManager::g_hTestParticle != -1)
		{
			ParticleEntityManager::RemoveParticle(ParticleEntityManager::g_hTestParticle,true);
			ParticleEntityManager::g_hTestParticle = -1;
		}
	}
}
