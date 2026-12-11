#include "stdafx.h"
#include "resource.h"
#include "MMap.h"
#include "MapHeader.h"
#include "XFile.h"
#include "LEngine.h"
#include "main.h"
#include "roam.h"
#include "KGameSys.h"
#include "KGameSysex.h"
#include "GameData/GameCharacter.h"
#include "GameData/GameUser.h"

#ifndef _SOCKET_TEST

// 0 ~ 63 
#define GET_PATCH_X(rgnx, mapx)		((rgnx) * 16 + (mapx) - 8)
#define GET_PATCH_Y(rgny, mapy)		((rgny) * 16 + (mapy) - 8)

typedef struct editMode_s {
	char		*name;
	char		index;
} editMode_t;

static HWND			g_hDlgMapEditor;

static editMode_t	g_editModes[] = { {"못가는곳", 0}, {"포탈지역", 1}, {"마을속성", 2}, {"안전지역", 3}, {"공성지역", 4}, {"수성지역", 5} };

static int			g_editMode = 0;
static int			g_drawMode = 0;
static int			g_brushSize = 1;
static int			g_curSelRgnX = 0;
static int			g_curSelRgnY = 0;
static int			g_curSelMapX = 8;
static int			g_curSelMapY = 8;
static int			g_curCursorPatchX = -1;
static int			g_curCursorPatchY = -1;
static char			g_szPortalName[64];
static int			g_portalTarget[3];
static bool			g_updatePortalList = false;

static void ClientToCell(int *x, int *y)
{
	D3DXVECTOR2 vec2((*x * 2 + 1) / (float)g_pMyD3DApp->m_d3dpp.BackBufferWidth - 1.0f, 
		-(*y * 2 + 1) / (float)g_pMyD3DApp->m_d3dpp.BackBufferHeight + 1.0f);
	D3DXVECTOR3 vFrom(vec2.x * XSystem::m_vNear.x, vec2.y * XSystem::m_vNear.y, XSystem::m_vNear.z);
	D3DXVECTOR3 vTo(vec2.x * XSystem::m_vFar.x, vec2.y * XSystem::m_vFar.y, XSystem::m_vFar.z);
	D3DXVECTOR3 vOut;

	D3DXVec3TransformCoord(&vFrom, &vFrom, &XSystem::m_mViewInv);
	D3DXVec3TransformCoord(&vTo, &vTo, &XSystem::m_mViewInv);
	XEngine::Pick(&vOut, vFrom, vTo);

	*x = (int)((vOut.x - (int)floor(vOut.x / (SVMAP_SIZE*2)) * (SVMAP_SIZE*2)) / SVMAP_CELL_SIZE);
	*y = (int)((vOut.z - (int)floor(vOut.z / (SVMAP_SIZE*2)) * (SVMAP_SIZE*2)) / SVMAP_CELL_SIZE);	
}

static void FindValidPosition(int inx, int iny, int *outx, int *outy)
{
	int startx = (inx / SVMAP_SIZE) * SVMAP_SIZE;
	int starty = (iny / SVMAP_SIZE) * SVMAP_SIZE;
	int endx = startx + SVMAP_SIZE;
	int endy = starty + SVMAP_SIZE;

	for (int y = starty; y < endy; y += 128)
	{
		for (int x = startx; x < endx; x += 128)
		{
			CGame_Character::m_Master->m_vPosi.x = ToClient(x, XSystem::m_originPatchX);
			CGame_Character::m_Master->m_vPosi.z = ToClient(y, XSystem::m_originPatchY);
			CGame_Character::m_Master->m_vPosi.y = 0;
			CGame_Character::m_Master->m_vAttack = CGame_Character::m_Master->m_vPosi;

			XSystem::SetCenter(CGame_Character::m_Master->m_vPosi);
			XSystem::WaitLoading();

			if (XEngine::GetFloor(ToClient(x, XSystem::m_originPatchX), ToClient(y, XSystem::m_originPatchY)) > 0.f)
			{
				*outx = x;
				*outy = y;
				return;
			}
		}
	}

	*outx = inx;
	*outy = iny;
}


static void UpdateData(bool data)
{
	static int svx = -1;
	static int svy = -1;
	char text[256];
	
	if (data) 
	{
		// brush size
		GetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_BRUSHSIZE), text, sizeof(text));
		g_brushSize = atoi(text);
	}
	else
	{
		if (g_curCursorPatchX < 0 || g_curCursorPatchX > 63 || g_curCursorPatchY < 0 || g_curCursorPatchY > 63)
		{
			SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_MAPX), "");
			SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_MAPY), "");
		}
		else
		{
			sprintf(text, "%d", g_curCursorPatchX);
			SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_MAPX), text);
			sprintf(text, "%d", g_curCursorPatchY);
			SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_MAPY), text);
		}

        // 맵 정보 로드
		mapInfo_t *mapInfo = MMap::GetMapInfo(GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));

        // 맵 이름 설정
		if (mapInfo)
			SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_MAPNAME), mapInfo->mapname);
		else
			SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_MAPNAME), "");

		int newsvx = (GET_PATCH_X(g_curSelRgnX, g_curSelMapX) & ~1) * SVMAP_SIZE + SVMAP_SIZE;
		int newsvy = (GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) & ~1) * SVMAP_SIZE + SVMAP_SIZE;

		bool poschanged = false;    // 위치 변경 유무
		bool terrainArea;           // 던전 유무

		if (newsvx != svx || newsvy != svy)
		{
			svx = newsvx;
			svy = newsvy;

			poschanged = true;

			if (((GET_PATCH_X(g_curSelRgnX, g_curSelMapX) < MAP_START || GET_PATCH_X(g_curSelRgnX, g_curSelMapX) >= MAP_END)) ||
				((GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) < MAP_START || GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) >= MAP_END)))
				terrainArea = false;
			else
				terrainArea = true;

			int patchx = GET_PATCH_X(g_curSelRgnX, g_curSelMapX);
			int patchy = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY);

			if (terrainArea)
			{
				if (MMap::IsLoaded())
					MMap::Unload();

				if (!Terrain::IsLoaded())
					Terrain::LoadMap("DATA\\MAPS\\n");

				XSystem::m_originPatchX = 32;
				XSystem::m_originPatchY = 32;
			}
			else
			{
				Terrain::UnloadMap();
				
				MMap::Load(NULL, GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));

				XSystem::m_originPatchX = GET_PATCH_X(g_curSelRgnX, g_curSelMapX) & ~1;
				XSystem::m_originPatchY = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) & ~1;
			}
						
			MMap::SetSvMapCoord(GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));
		}

		if (CGame_Character::m_Master && poschanged)
		{
			CGame_Character::m_Master->m_vPosi.x = ToClient(svx, XSystem::m_originPatchX);
			CGame_Character::m_Master->m_vPosi.z = ToClient(svy, XSystem::m_originPatchY);
			CGame_Character::m_Master->m_vPosi.y = 0;
			CGame_Character::m_Master->m_vAttack = CGame_Character::m_Master->m_vPosi;

			XSystem::SetCenter(CGame_Character::m_Master->m_vPosi);
			XSystem::WaitLoading();
		
			CGame_Character::m_Master->m_vPosi.x = ToClient(svx, XSystem::m_originPatchX);
			CGame_Character::m_Master->m_vPosi.z = ToClient(svy, XSystem::m_originPatchY);
			CGame_Character::m_Master->m_vPosi.y = XEngine::GetFloor(ToClient(svx, XSystem::m_originPatchX), ToClient(svy, XSystem::m_originPatchY));
			CGame_Character::m_Master->ModelChange(0);
			CGame_Character::m_Master->ModelPosition();
			XSystem::SetCenter(CGame_Character::m_Master->m_vPosi);
			XSystem::WaitLoading();

			CGame_Character::m_Master->m_vServerPt[0] = svx;
			CGame_Character::m_Master->m_vServerPt[2] = svy;
			CGame_Character::m_Master->m_vServerPt[1] = ToServerY(CGame_Character::m_Master->m_vPosi.y);			
		}

		if (poschanged || g_updatePortalList)
		{
			// 현재 있는 지역의 포탈 리스트만 등록
			SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_RESETCONTENT, 0, 0);
			portal_t *portalList = MMap::GetPortalList();
			for (portal_t *p = portalList->next; p != portalList; p = p->next)
			{
				int patchx = GET_PATCH_X(g_curSelRgnX, g_curSelMapX) & ~1;
				int patchy = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) & ~1;

				RECT patchRect = { patchx * SVMAP_TILE_COUNT, patchy * SVMAP_TILE_COUNT, (patchx + 2) * SVMAP_TILE_COUNT, (patchy + 2) * SVMAP_TILE_COUNT };
				if (PtInRect(&patchRect, *(POINT *)&p->srcRect.left) || PtInRect(&patchRect, *(POINT *)&p->srcRect.right))
					SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_ADDSTRING, 0, (LPARAM)p->name);
			}

			g_updatePortalList = false;
		}

		CheckRadioButton(g_hDlgMapEditor, IDC_RADIO_DRAW, IDC_RADIO_FILL, IDC_RADIO_DRAW + g_drawMode);

		sprintf(text, "%d", g_brushSize);
		SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_BRUSHSIZE), text);		

        // 무조건 그리기 모드로 되어 있는 것 수정
		if (g_editMode == 1 && g_drawMode != 0)
			SendMessage(g_hDlgMapEditor, WM_COMMAND, IDC_RADIO_DRAW, 0);

		sprintf(text, "%d", mapInfo->mapIndex);
		SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_MAPINDEX), text);

        // 각 버튼 상태 설정
		EnableWindow(GetDlgItem(g_hDlgMapEditor, IDC_RADIO_FILL), g_editMode != 1 ? TRUE : FALSE);
		EnableWindow(GetDlgItem(g_hDlgMapEditor, IDC_BUTTON_CLEAR_SVMAP), g_editMode != 1 ? TRUE : FALSE);
		
		EnableWindow(GetDlgItem(g_hDlgMapEditor, IDC_BUTTON_AUTOGEN_SVMAP), g_editMode == 0 ? TRUE : FALSE);

		EnableWindow(GetDlgItem(g_hDlgMapEditor, IDC_BUTTON_FILLBUFFER_CLEAR), g_drawMode == 2 ? TRUE : FALSE);
		EnableWindow(GetDlgItem(g_hDlgMapEditor, IDC_BUTTON_FILLBUFFER_INVERSE), g_drawMode == 2 ? TRUE : FALSE);
		EnableWindow(GetDlgItem(g_hDlgMapEditor, IDC_BUTTON_FILLBUFFER_OR), g_drawMode == 2 ? TRUE : FALSE);
	}	

	YEngine::EnterAndLeave();
}

static void MakeMinimap(int patchx, int patchy)
{
	// 2 의 배수 단위로 잘라준다
	patchx &= ~1;
	patchy &= ~1;

    // 맵 정보 로드
    mapInfo_t *mapInfo = MMap::GetMapInfo(GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));

    if (mapInfo)
    {
        char szFileName[MAX_PATH];
        int nCount = 0;
        for (int y = 1; y >= 0; --y)
        {
            for (int x = 0; x < 2; ++x) 
            {
                LPDIRECT3DTEXTURE9 pMinimapTexture = XEngine::CreateMinimapTextureEx(patchx + x, patchy + y, 256);

                if (!pMinimapTexture)
                {
                    MessageBox(g_hDlgMapEditor, "CreateMinimapTexture 함수가 NULL 을 리턴했습니다.", "에러", MB_OK);
                    break;
                }

                char* pFileName = strstr(mapInfo->mapname, "\\");
                sprintf( szFileName, "minimap_Dungeon_%s_%03d.bmp", ++pFileName, nCount++);
                D3DXSaveTextureToFile(szFileName, D3DXIFF_BMP, pMinimapTexture, NULL);
                pMinimapTexture->Release();
            }
        }
    }
    else
    {
        LPDIRECT3DTEXTURE9 pMinimapTexture = XEngine::CreateMinimapTexture(patchx, patchy, 512);
        if (!pMinimapTexture)
        {
            MessageBox(g_hDlgMapEditor, "CreateMinimapTexture 함수가 NULL 을 리턴했습니다.", "에러", MB_OK);
            return;
        }
	 
        D3DXSaveTextureToFile(va("n_%03d_%03d.bmp", patchx, patchy), D3DXIFF_BMP, pMinimapTexture, NULL);
        pMinimapTexture->Release();
    }
}

static void MakeMobsetmap(int patchx, int patchy)
{
	// 2 의 배수 단위로 잘라준다
	patchx &= ~1;
	patchy &= ~1;

	LPDIRECT3DTEXTURE9 pMinimapTexture = XEngine::CreateMinimapTexture(patchx, patchy, 1024);
	if (!pMinimapTexture)
	{
		MessageBox(g_hDlgMapEditor, "CreateMinimapTexture 함수가 NULL 을 리턴했습니다.", "에러", MB_OK);
		return;
	}

	// 현재는 기존 네이밍 방식대로 'n' 을 사용한다
	D3DXSaveTextureToFile(va("n_mobset_%03d_%03d.bmp", patchx, patchy), D3DXIFF_BMP, pMinimapTexture, NULL);

	pMinimapTexture->Release();
}

bool MapEditor_MsgProc(UINT msg, WPARAM wParam, LPARAM lParam)
{
	static POINT ptStart, ptEnd;
	int i, j;

	switch (msg)
	{
		case WM_LBUTTONDOWN:
		case WM_MOUSEMOVE:
		{
			if (wParam & MK_LBUTTON)
			{
				if (wParam & MK_CONTROL)
				{
					int x = GET_X_LPARAM(lParam);
					int y = GET_Y_LPARAM(lParam);

					ClientToCell(&x, &y);

                    // 브러시의 중점 계산
					x -= (g_brushSize / 2);
					y -= (g_brushSize / 2);

					// 포탈 그리기 모드일때
					if (g_editMode == 1)
					{
						for (i = 0; i < g_brushSize; i++)
							for (j = 0; j < g_brushSize; j++)
								MMap::SetTMap(x + i, y + j, g_editMode);
					}
					else if (g_drawMode == 0)
					{
                        // 브러시 사이즈만큼 쓴다.
						for (i = 0; i < g_brushSize; i++)
							for (j = 0; j < g_brushSize; j++)
								MMap::SetSvMap(x + i, y + j, g_editMode);
					}
					else if (g_drawMode == 1)
					{
						for (i = 0; i < g_brushSize; i++)
							for (j = 0; j < g_brushSize; j++)
								MMap::ResetSvMap(x + i, y + j, g_editMode);
					}

					return TRUE;
				}
			}
			break;
		}
		case WM_LBUTTONUP:
		{
			if (wParam & MK_CONTROL)
			{
				int x = GET_X_LPARAM(lParam);
				int y = GET_Y_LPARAM(lParam);

				ClientToCell(&x, &y);

				if (g_drawMode == 2)
					MMap::FillTMap(x, y, g_editMode);

				return TRUE;
			}
			break;
		}

#ifdef _TOOL
        case WM_KEYDOWN:
            {
                if ( wParam == 'Z' )
                {
                    MMap::SwitchingHide();
                    return TRUE;
                }
                break;
            }        
#endif
	}

	return FALSE;
}

static VOID CALLBACK TimerProc(HWND hWnd, UINT uMsg, UINT idEvent, DWORD dwTime)
{
	RECT cr;
	POINT pt;

	GetCursorPos(&pt);
	GetClientRect(hWnd, &cr);

	ClientToScreen(hWnd, (POINT *)&cr.left);
	ClientToScreen(hWnd, (POINT *)&cr.right);

	if (!PtInRect(&cr,pt))
		SendMessage(hWnd, WM_NCMOUSEMOVE, 0, MAKELONG(pt.x, pt.y));	
}

static BOOL CALLBACK EditPortalDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	char text[64];

	switch (msg)
	{
		case WM_INITDIALOG:
		{			
			SetWindowText(GetDlgItem(hWnd, IDC_EDIT1), g_szPortalName);

			sprintf(text, "%d", g_portalTarget[0]);
			SetWindowText(GetDlgItem(hWnd, IDC_EDIT2), text);

			sprintf(text, "%d", g_portalTarget[1]);
			SetWindowText(GetDlgItem(hWnd, IDC_EDIT3), text);

			sprintf(text, "%d", g_portalTarget[2]);
			SetWindowText(GetDlgItem(hWnd, IDC_EDIT4), text);

			SetTimer(hWnd, 1, 100, TimerProc);
			return TRUE;
		}
		case WM_COMMAND:
		{
			switch (LOWORD(wParam))
			{
				case IDOK:
				{
					GetWindowText(GetDlgItem(hWnd, IDC_EDIT1), g_szPortalName, sizeof(g_szPortalName));

					GetWindowText(GetDlgItem(hWnd, IDC_EDIT2), text, sizeof(text));
					g_portalTarget[0] = atoi(text);

					GetWindowText(GetDlgItem(hWnd, IDC_EDIT3), text, sizeof(text));
					g_portalTarget[1] = atoi(text);

					GetWindowText(GetDlgItem(hWnd, IDC_EDIT4), text, sizeof(text));
					g_portalTarget[2] = atoi(text);

					if (!g_szPortalName[0])
					{
						MessageBox(hWnd, "이름이 없습니다", "알림", MB_OK);
						return TRUE;
					}
					
					EndDialog(hWnd, 1);
					return TRUE;
				}
				case IDCANCEL:
				{
					EndDialog(hWnd, 0);
					return TRUE;
				}
                case IDUPDATE:
                {
                    portal_t *portal = MMap::FindPortal(g_szPortalName);

                    if (portal)
                    {
                        RECT rect = {SVMAP_TILE_COUNT*2, SVMAP_TILE_COUNT*2, 0, 0};

                        // 타일단위
                        for (int y = 0; y < SVMAP_TILE_COUNT*2; y++)
                        {
                            for (int x = 0; x < SVMAP_TILE_COUNT*2; x++)
                            {
                                // GetTMap 함수의 매개변수는 셀단위지만, 내부적으로는 타일단위
                                // 이미 서버맵에 저장된 포탈은 제외한다. 새로 만든 포탈만 만들 수 있다.
                                if (MMap::GetTMap(x * SVMAP_CELL_COUNT_PER_TILE, y * SVMAP_CELL_COUNT_PER_TILE, 1))
                                {
                                    if (x < rect.left)
                                        rect.left = x;
                                    if (x >= rect.right)
                                        rect.right = x + 1;
                                    if (y < rect.top)
                                        rect.top = y;
                                    if (y >= rect.bottom)
                                        rect.bottom = y + 1;
                                }
                            }
                        }

                        if (IsRectEmpty(&rect))
                        {
                            MessageBox(hWnd, "영역이 없습니다.", "확인", MB_OK);
                            return TRUE;
                        }

                        int patchx = GET_PATCH_X(g_curSelRgnX, g_curSelMapX) & ~1;
                        int patchy = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) & ~1;

                        OffsetRect(&rect, patchx * SVMAP_TILE_COUNT, patchy * SVMAP_TILE_COUNT);
                        portal->srcRect = rect;

                        MMap::SaveMapInfo();

                        MMap::ApplyTMap(g_editMode, TMAP_OR);
                        MMap::ClearTMap();

                        MessageBox(hWnd, "포탈지역이 수정되어 서버맵이 수정되었습니다\n서버맵을 저장합니다.", "확인", MB_OK);
                        MMap::SaveCurrentSvMap();

                        g_updatePortalList = true;
                        UpdateData(false);
                    }
                    else
                    {
                        MessageBox(hWnd, "포탈이 없습니다.", "확인", MB_OK);
                    }

                    return TRUE;
                }
			}	
		}
	}

	return FALSE;
}

static BOOL CALLBACK MapEditorDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{	
	static OPENFILENAME ofn;
	static int mapWindowSize;
	static int mapWindowGridSize;
	static int rgnWindowSize;
	static int rgnWindowGridSize;

	switch (msg)
	{
		case WM_INITDIALOG:
		{
			RECT rect;

			g_hDlgMapEditor = hWnd;

			GetClientRect(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW), &rect);
			mapWindowSize = rect.right - rect.left;
			mapWindowSize = min(rect.bottom - rect.top, mapWindowSize);
			mapWindowGridSize = mapWindowSize / 16;

			GetClientRect(GetDlgItem(g_hDlgMapEditor, IDC_RGNVIEW), &rect);
			rgnWindowSize = rect.right - rect.left;
			rgnWindowSize = min(rect.bottom - rect.top, rgnWindowSize);
			rgnWindowGridSize = rgnWindowSize / 5;

			SendDlgItemMessage(hWnd, IDC_LIST1, LB_RESETCONTENT, 0, 0);
			for (int i=0; i < sizeof(g_editModes) / sizeof(g_editModes[0]); i++)
				SendDlgItemMessage(hWnd, IDC_LIST1, LB_ADDSTRING, 0, (LPARAM)g_editModes[i].name);
			SendDlgItemMessage(hWnd, IDC_LIST1, LB_SETCURSEL, 0, 0);

			SendDlgItemMessage(hWnd, IDC_CHECK1, BM_SETCHECK, !KCommand::m_bHideUI, 0);
			SendDlgItemMessage(hWnd, IDC_CHECK2, BM_SETCHECK, KCommand::m_bShowFrame, 0);
			SendDlgItemMessage(hWnd, IDC_CHECK3, BM_SETCHECK, !KCommand::m_bHideModel, 0);
			SendDlgItemMessage(hWnd, IDC_CHECK4, BM_SETCHECK, !KCommand::m_bHideFog, 0);
			SendDlgItemMessage(hWnd, IDC_CHECK6, BM_SETCHECK, !(XSystem::m_dwFlags & XSystem::EDIT_MODE), 0);
			SendDlgItemMessage(hWnd, IDC_CHECK7, BM_SETCHECK, XSystem::m_dwFlags & XSystem::LM_HIDE, 0);
			SendDlgItemMessage(hWnd, IDC_CHECK8, BM_SETCHECK, !KCommand::m_bHideWater, 0);

			MMap::InitPortalList();
			MMap::LoadMapInfo();			

			UpdateData(false);

			return TRUE;
		}
		case WM_DESTROY: 
		{
			MMap::SaveMapInfo();
			MMap::FreePortalList();			

			HKEY hKey;
			if (!RegCreateKeyEx(HKEY_CURRENT_USER, "Software\\Inixsoft\\KalOnline", 0, NULL,
				REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, NULL))
			{
				if (!IsIconic(hWnd))
				{
					RECT rect;
					GetWindowRect(hWnd, &rect);
					DXUtil_WriteIntRegKey(hKey, TEXT("MapEditorWindow_x"), rect.left);
					DXUtil_WriteIntRegKey(hKey, TEXT("MapEditorWindow_y"), rect.top);
				}
				RegCloseKey(hKey);
			}
			return TRUE;
		}
		case WM_PAINT:
		{
			PAINTSTRUCT	ps;
			HDC	hdc;
			RECT rect;

			BeginPaint(hWnd, &ps);
			EndPaint(hWnd, &ps);

			GetWindowRect(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW), &rect);

            // 현재 찍은 좌표를 얻어온다?
			ScreenToClient(hWnd, (POINT *)&rect.left);
			ScreenToClient(hWnd, (POINT *)&rect.right);
			
			if (IntersectRect(&rect, &ps.rcPaint, &rect))
			{
                // 맵뷰의 dc를 얻어온다
				hdc = GetDC(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW));

                // 맵 상즈만큼 돌면서 라인을 그린다?
				for (int i = 0; i < mapWindowSize; i += mapWindowGridSize)
				{
					MoveToEx(hdc, i, 0, NULL);
					LineTo(hdc, i, mapWindowSize);

					MoveToEx(hdc, 0, i, NULL);
					LineTo(hdc, mapWindowSize, i);
				}								
				
                // 선택된 맵의 ?
				int x = g_curSelMapX & ~1;
				int y = g_curSelMapY & ~1;

				SelectObject(hdc, GetStockObject(WHITE_BRUSH));
				SelectObject(hdc, GetStockObject(WHITE_PEN));

                // 사각 영역 설정
				Rectangle(hdc, x * mapWindowGridSize + 1, (15 - y - 1) * mapWindowGridSize + 1, 
					(x + 2) * mapWindowGridSize, (16 - y) * mapWindowGridSize);

                // 16 x 16을 돌면서 패치를 그린다.
				for (int y = 0; y < 16; y++)
				{
					for (int x = 0; x < 16; x++)
					{
                        // 기본적으로 패치 사각형을 그린다.
						if ((GET_PATCH_X(g_curSelRgnX, x) < 0 || GET_PATCH_X(g_curSelRgnX, x) > 63) ||
							(GET_PATCH_Y(g_curSelRgnY, y) < 0 || GET_PATCH_Y(g_curSelRgnY, y) > 63))
						{
							SelectObject(hdc, GetStockObject(BLACK_BRUSH));
							SelectObject(hdc, GetStockObject(BLACK_PEN));

							Rectangle(hdc, x * mapWindowGridSize + 1, (15 - y) * mapWindowGridSize + 1, 
								(x + 1) * mapWindowGridSize, (16 - y) * mapWindowGridSize);

							continue;
						}

                        // 해당 맵 정보를 얻어온다
						mapInfo_t *mapInfo = MMap::GetMapInfo(GET_PATCH_X(g_curSelRgnX, x), GET_PATCH_Y(g_curSelRgnY, y));

                        // 점유되어 있따면 점유된 지역을 그린다
						if (mapInfo->occupied)
						{
							if (mapInfo->reserved)
							{
								SelectObject(hdc, GetStockObject(BLACK_BRUSH));
								SelectObject(hdc, GetStockObject(BLACK_PEN));
							}
							else
							{
								SelectObject(hdc, GetStockObject(DKGRAY_BRUSH));
								SelectObject(hdc, GetStockObject(BLACK_PEN));
							}

							Rectangle(hdc, x * mapWindowGridSize + 4, (15 - y) * mapWindowGridSize + 4, 
									(x + 1) * mapWindowGridSize - 3, (16 - y) * mapWindowGridSize - 3);
						}
					}
				}

				SelectObject(hdc, GetStockObject(WHITE_BRUSH));
				SelectObject(hdc, GetStockObject(WHITE_PEN));
				Rectangle(hdc, g_curSelMapX * mapWindowGridSize + 5, (15 - g_curSelMapY) * mapWindowGridSize + 5, 
					(g_curSelMapX + 1) * mapWindowGridSize - 4, (16 - g_curSelMapY) * mapWindowGridSize - 4);

				ReleaseDC(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW), hdc);
			}

			GetWindowRect(GetDlgItem(g_hDlgMapEditor, IDC_RGNVIEW), &rect);
			ScreenToClient(hWnd, (POINT *)&rect.left);
			ScreenToClient(hWnd, (POINT *)&rect.right);
			
			if (IntersectRect(&rect, &ps.rcPaint, &rect))
			{
				hdc = GetDC(GetDlgItem(g_hDlgMapEditor, IDC_RGNVIEW));

				for (int i = 0; i < rgnWindowSize; i += rgnWindowGridSize)
				{
					MoveToEx(hdc, i, 0, NULL);
					LineTo(hdc, i, rgnWindowSize);

					MoveToEx(hdc, 0, i, NULL);
					LineTo(hdc, rgnWindowSize, i);
				}

				SelectObject(hdc, GetStockObject(WHITE_BRUSH));
				SelectObject(hdc, GetStockObject(WHITE_PEN));
				Rectangle(hdc, g_curSelRgnX * rgnWindowGridSize + 1, (4 - g_curSelRgnY) * rgnWindowGridSize + 1, 
					(g_curSelRgnX + 1) * rgnWindowGridSize, (5 - g_curSelRgnY) * rgnWindowGridSize);

				ReleaseDC(GetDlgItem(g_hDlgMapEditor, IDC_RGNVIEW), hdc);
			}

			return TRUE;
		}
		case WM_TIMER:
		{
			return TRUE;
		}
		case WM_NCMOUSEMOVE:						
		case WM_MOUSEMOVE:
		{			
			POINT pt;

			pt.x = GET_X_LPARAM(lParam);
			pt.y = GET_Y_LPARAM(lParam);

			RECT rect;
			GetWindowRect(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW), &rect);
			ScreenToClient(hWnd, (POINT *)&rect.left);
			ScreenToClient(hWnd, (POINT *)&rect.right);

			if (PtInRect(&rect, pt))
			{
				g_curCursorPatchX = GET_PATCH_X(g_curSelRgnX, (pt.x - rect.left) / mapWindowGridSize);
				g_curCursorPatchY = GET_PATCH_Y(g_curSelRgnY, (rect.bottom - 1 - pt.y) / mapWindowGridSize);
				UpdateData(false);
			}
			else
			{
				g_curCursorPatchX = -1;
				g_curCursorPatchY = -1;
			}			

			return TRUE;
		}
		case WM_LBUTTONDOWN:
		{
			int x = GET_X_LPARAM(lParam);
			int y = GET_Y_LPARAM(lParam);
			bool update = false;
			
			RECT rect;
			GetWindowRect(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW), &rect);
			ScreenToClient(hWnd, (POINT *)&rect.left);
			ScreenToClient(hWnd, (POINT *)&rect.right);
			
			if (x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom)
			{
				g_curSelMapX = (x - rect.left) / mapWindowGridSize;
				g_curSelMapY = (rect.bottom - 1 - y) / mapWindowGridSize;
				
				InvalidateRect(hWnd, &rect, TRUE);

				update = true;
			}
			else
			{
				RECT rect2;
				GetWindowRect(GetDlgItem(g_hDlgMapEditor, IDC_RGNVIEW), &rect2);
				ScreenToClient(hWnd, (POINT *)&rect2.left);
				ScreenToClient(hWnd, (POINT *)&rect2.right);

				if (x >= rect2.left && x < rect2.right && y >= rect2.top && y < rect2.bottom)
				{
					g_curSelRgnX = (x - rect2.left) / rgnWindowGridSize;
					g_curSelRgnY = (rect2.bottom - 1 - y) / rgnWindowGridSize;							

					InvalidateRect(hWnd, &rect2, TRUE);
					InvalidateRect(hWnd, &rect, TRUE);

					update = true;
				}
			}

			if (update)
			{
				if (GET_PATCH_X(g_curSelRgnX, g_curSelMapX) < 0)
					g_curSelMapX = 8;
				else if (GET_PATCH_X(g_curSelRgnX, g_curSelMapX) > 63)
					g_curSelMapX = 7;

				if (GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) < 0)
					g_curSelMapY = 8;
				else if (GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) > 63)
					g_curSelMapY = 7;

				UpdateData(false);

			}
			
			return TRUE;
		}
		case WM_NOTIFY:
		{
			switch (LOWORD(wParam))
			{
				case IDC_SPIN_BRUSHSIZE:
				{
					LPNMUPDOWN pnmud = (LPNMUPDOWN)lParam;
					if (pnmud->hdr.code == UDN_DELTAPOS)
					{
						char text[32];
						int value;

						GetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_BRUSHSIZE), text, sizeof(text));
						value = atoi(text) - pnmud->iDelta;
						value = max(value,0);

						sprintf(text, "%d", value);
						SetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_BRUSHSIZE), text);
						UpdateData(TRUE);
					}
					return TRUE;
				}
			}
			return FALSE;
		}
		case WM_COMMAND:
		{
			switch (LOWORD(wParam))
			{
				case IDC_BUTTON_SETMAPINDEX:
				{
					for (int y = 0; y < 2; y++)
					{
						for (int x = 0; x < 2; x++)
						{
							int patchx = (GET_PATCH_X(g_curSelRgnX, g_curSelMapX) & ~1) + x;
							int patchy = (GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) & ~1) + y;
							mapInfo_t *mapInfo = MMap::GetMapInfo(patchx, patchy);
							if (mapInfo)
							{
								char text[64];
								GetWindowText(GetDlgItem(g_hDlgMapEditor, IDC_EDIT_MAPINDEX), text, sizeof(text));
								mapInfo->mapIndex = atoi(text);
							}
						}
					}
					return TRUE;
				}
				case IDC_BUTTON1:
				{
					int svx = GET_PATCH_X(g_curSelRgnX, g_curSelMapX) * SVMAP_SIZE;
					int svy = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) * SVMAP_SIZE;

					FindValidPosition(svx, svy, &svx, &svy);

					CGame_Character::m_Master->m_vPosi.x = ToClient(svx, XSystem::m_originPatchX);
					CGame_Character::m_Master->m_vPosi.z = ToClient(svy, XSystem::m_originPatchY);
					CGame_Character::m_Master->m_vPosi.y = XEngine::GetFloor(ToClient(svx, XSystem::m_originPatchX), ToClient(svy, XSystem::m_originPatchY));
					CGame_Character::m_Master->ModelChange(0);
					CGame_Character::m_Master->ModelPosition();
					XSystem::SetCenter(CGame_Character::m_Master->m_vPosi);
					XSystem::WaitLoading();

					CGame_Character::m_Master->m_vServerPt[0] = svx;
					CGame_Character::m_Master->m_vServerPt[2] = svy;
					CGame_Character::m_Master->m_vServerPt[1] = ToServerY(CGame_Character::m_Master->m_vPosi.y);

					return TRUE;
				}
				case IDC_LIST_EDITMODE:
					if (HIWORD(wParam) == LBN_SELCHANGE)
					{
						g_editMode = SendDlgItemMessage(hWnd, IDC_LIST_EDITMODE, LB_GETCURSEL, 0, 0);
						MMap::SetSvMapEditMode(g_editMode);
						UpdateData(false);
					}
					return TRUE;
				case IDC_EDIT_BRUSHSIZE:
					if (HIWORD(wParam) == EN_CHANGE)
					{
						char text[32];
						GetWindowText(GetDlgItem(hWnd, IDC_EDIT_BRUSHSIZE), text, sizeof(text));						
						g_brushSize = atoi(text);
					}
					return TRUE;
				case IDC_RADIO_DRAW:
				case IDC_RADIO_ERASE:
				case IDC_RADIO_FILL:
					if (LOWORD(wParam) == IDC_RADIO_FILL)
						MMap::ClearTMap();

					g_drawMode = (int)LOWORD(wParam) - IDC_RADIO_DRAW;
					UpdateData(FALSE);
					return TRUE;
				case IDC_BUTTON_CLEAR_SVMAP:
					if (MessageBox(hWnd, "현재 선택된 속성만 지워집니다.\n 계속하시겠습니까?\n", "알림", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						for (int i = 0; i < SVMAP_CELL_COUNT * 2; i++)
							for (int j = 0; j < SVMAP_CELL_COUNT * 2; j++)
								MMap::ResetSvMap(i, j, g_editMode);
					}
					return TRUE;
				case IDC_BUTTON_AUTOGEN_SVMAP:
					if (MessageBox(hWnd, "충돌 서버맵 자동생성은 기계에 따라 몇 분정도 소요될 수 있습니다.\n"
						"계속하시겠습니까?", 
						"알림", MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						MMap::GenerateSvMap();
					}
					return TRUE;
				case IDC_BUTTON_OPEN_SVMAP:
					{
						char szFilter[] = "Map Files (*.MAP)\0*.map\0All Files (*.*)\0*.*\0\0";
						char filename[256];
						char initialDir[1024];
						char cwd[1024];

						mapInfo_t *mapInfo = MMap::GetMapInfo(GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));
						if (mapInfo->occupied)
						{
							MessageBox(hWnd, "이미 점유되어있는 좌표입니다", "중단", MB_OK);
							return TRUE;
						}

						_getcwd(cwd,sizeof(cwd));
						sprintf(initialDir,"%s\\Map",cwd);
						memset(filename,0,sizeof(filename));
						memset(&ofn,0,sizeof(ofn));
						ofn.lStructSize = sizeof(ofn);
						ofn.lpstrFileTitle = filename;
						ofn.lpstrTitle = "Oepn Map..";
						ofn.Flags = OFN_HIDEREADONLY | OFN_CREATEPROMPT;
						ofn.hwndOwner = hWnd;
						ofn.lpstrFilter = szFilter;
						ofn.nMaxFileTitle = sizeof(filename);
						ofn.lpstrInitialDir = initialDir;

                        // 풀패스를 적어 주어야 한다.
                        char fullfilename[1024] = {0};
                        ofn.lpstrFile = fullfilename;
                        ofn.nMaxFile = sizeof(fullfilename);

						if (GetOpenFileName(&ofn) == IDOK)
						{
							// HACK: GetOpenFileName 에서 cwd 를 바꿔버리므로 이전 cwd 로 강제 세팅
							_chdir(cwd);
							StripExtension(filename, filename);
							if (MMap::Load(va("Map\\%s", filename), GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY)))
							{								
								int patchx = GET_PATCH_X(g_curSelRgnX, g_curSelMapX);
								int patchy = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY);

								patchx &= ~1;
								patchy &= ~1;

								//int sizex = (((int)ceilf((MMap::m_vMax.x - MMap::m_vMin.x) / SVMAP_SIZE)) + 1) & ~1;
								//int sizey = (((int)ceilf((MMap::m_vMax.z - MMap::m_vMin.z) / SVMAP_SIZE)) + 1) & ~1;

								MMap::SetMapInfo(patchx, patchy, 2, 2, va("Map\\%s", filename));								
							}

							UpdateData(false);

							CGame_Character::m_Master->m_vPosi.y = XEngine::GetFloor(
								CGame_Character::m_Master->m_vPosi.x, 
								CGame_Character::m_Master->m_vPosi.z);
							CGame_Character::m_Master->ModelPosition();
							XSystem::SetCenter(CGame_Character::m_Master->m_vPosi);

							RECT rect;
							GetWindowRect(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW), &rect);
							ScreenToClient(hWnd, (POINT *)&rect.left);
							ScreenToClient(hWnd, (POINT *)&rect.right);				
							InvalidateRect(hWnd, &rect, TRUE);
						}
						return TRUE;
					}
				case IDC_BUTTON_DELETE_SVMAP:
				{
					mapInfo_t *mapInfo = MMap::GetMapInfo(GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));
					if (mapInfo->reserved)
					{
						MessageBox(hWnd, "Terrain 예약 좌표입니다.\n지울 수 없습니다.", "중단", MB_OK);
						return TRUE;
					}

					if (MessageBox(hWnd, "정말 지우시겠습니까?\n", "확인", MB_YESNO) == IDYES)
					{
						int count = SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_GETCOUNT, 0, 0);
						if (count > 0)
						{
							if (MessageBox(g_hDlgMapEditor, "이 지역의 포탈정보도 같이 지워집니다.\n그래도 지우시겠습니까?", "확인", MB_YESNO) == IDNO)
								return TRUE;

							for (int i = 0; i < count; i++)
							{
								char text[64];
								SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_GETTEXT, i, (LPARAM)text);
								MMap::RemovePortal(text);
							}
						}

						int patchx = GET_PATCH_X(g_curSelRgnX, g_curSelMapX);
						int patchy = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY);

						MMap::ResetMapInfo(MMap::GetMapInfo(patchx, patchy));

						MMap::ClearSvMap();
						MMap::ClearTMap();
					
						UpdateData(false);

						RECT rect;
						GetWindowRect(GetDlgItem(g_hDlgMapEditor, IDC_MAPVIEW), &rect);
						ScreenToClient(hWnd, (POINT *)&rect.left);
						ScreenToClient(hWnd, (POINT *)&rect.right);				
						InvalidateRect(hWnd, &rect, TRUE);
					}

					return TRUE;
				}
				case IDC_BUTTON_SAVE_SVMAP:
				{
                    // 던전 지역은  0 ~ MAP_START or MAP_END ~ 63 지역만 쓰기로 되어 있다
                    // 나머지는 전부 아웃 도어!
// 					if (((GET_PATCH_X(g_curSelRgnX, g_curSelMapX) < MAP_START || GET_PATCH_X(g_curSelRgnX, g_curSelMapX) >= MAP_END)) &&
// 						((GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) < MAP_START || GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) >= MAP_END)))
// 					{
// 						MMap::SaveCurrentSvMap();
// 					}
// 					else
// 					{
// 						// 저장 마스킹이 틀릴수 있으므로 저장하지 말자
// 						MessageBox(hWnd, "Terrain 예약 좌표입니다.\n저장할 수 없습니다.", "중단", MB_OK);
// 						return TRUE;
// 					}

					MMap::SaveCurrentSvMap();
					return TRUE;
				}
				case IDC_BUTTON_SAVE_SVMAP_ALL:
					{
						// 함수 내에서 가능 범위를 체크한다.
// 						for ( int i = 0; i < 5; ++i )
// 						{
// 							for ( int j = 0; j < 5; ++j )
// 							{
// 								g_curSelRgnX = i;
// 								g_curSelRgnY = j;
// 
// 								for ( int n = 0; n < 16; ++n )
// 								{
// 									for ( int k = 0; k < 16; ++k )
// 									{
// 										g_curSelMapX = n;
// 										g_curSelMapY = k;
// 
// 										UpdateData( false );
// 										MMap::SaveCurrentSvMap();
// 									}
// 								}
// 							}
// 						}

						MessageBox(hWnd, "잠깐 서비스 중지중입니다..", "중단", MB_OK);

					//	MMap::SaveAllSvMap();
						return TRUE;
					}
				case IDC_BUTTON_FILLBUFFER_CLEAR:
					MMap::ClearTMap();
					return TRUE;
				case IDC_BUTTON_FILLBUFFER_INVERSE:
					MMap::ApplyTMap(g_editMode, TMAP_INVERSE);
					return TRUE;
				case IDC_BUTTON_FILLBUFFER_OR:
					MMap::ApplyTMap(g_editMode, TMAP_OR);
					return TRUE;				
				case IDC_BUTTON_GENMINIMAP:
					MakeMinimap(GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));
					return TRUE;
				case IDC_BUTTON_GENMOBSETMAP:
					ShowWindow(g_pMyD3DApp->m_hWnd, SW_MAXIMIZE);
					MakeMobsetmap(GET_PATCH_X(g_curSelRgnX, g_curSelMapX), GET_PATCH_Y(g_curSelRgnY, g_curSelMapY));
					ShowWindow(g_pMyD3DApp->m_hWnd, SW_RESTORE);
					return TRUE;
				case IDC_BUTTON_MAKE_PORTAL:
				{
					RECT rect = {SVMAP_TILE_COUNT*2, SVMAP_TILE_COUNT*2, 0, 0};

					// 타일단위
					for (int y = 0; y < SVMAP_TILE_COUNT*2; y++)
					{
						for (int x = 0; x < SVMAP_TILE_COUNT*2; x++)
						{
							// GetTMap 함수의 매개변수는 셀단위지만, 내부적으로는 타일단위
                            // 이미 서버맵에 저장된 포탈은 제외한다. 새로 만든 포탈만 만들 수 있다.
                            if (MMap::GetTMap(x * SVMAP_CELL_COUNT_PER_TILE, y * SVMAP_CELL_COUNT_PER_TILE, 1))
							{
								if (x < rect.left)
									rect.left = x;
								if (x >= rect.right)
									rect.right = x + 1;
								if (y < rect.top)
									rect.top = y;
								if (y >= rect.bottom)
									rect.bottom = y + 1;
							}
						}
					}

					if (IsRectEmpty(&rect))
					{
						MessageBox(hWnd, "영역이 없습니다.", "확인", MB_OK);
						return TRUE;
					}

					int patchx = GET_PATCH_X(g_curSelRgnX, g_curSelMapX) & ~1;
					int patchy = GET_PATCH_Y(g_curSelRgnY, g_curSelMapY) & ~1;
					
					OffsetRect(&rect, patchx * SVMAP_TILE_COUNT, patchy * SVMAP_TILE_COUNT);
				
					g_szPortalName[0] = NULL;

					if (DialogBox(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_EDIT_PORTAL), hWnd, (DLGPROC)EditPortalDlgProc))
					{
						if (MMap::FindPortal(g_szPortalName))
						{
							MessageBox(hWnd, "같은 이름의 포탈이 있습니다.", "알림", MB_OK);
							return TRUE;
						}

						MMap::AddPortal(g_szPortalName, &rect, g_portalTarget);
						MMap::SaveMapInfo();

						MMap::ApplyTMap(g_editMode, TMAP_OR);
						MMap::ClearTMap();

						MessageBox(hWnd, "포탈지역이 생성되어 서버맵이 수정되었습니다\n서버맵을 저장합니다.", "확인", MB_OK);
						MMap::SaveCurrentSvMap();

						g_updatePortalList = true;
						UpdateData(false);
					}
					return TRUE;
				}
				case IDC_BUTTON_MODIFY_PORTAL:
				{
					char text[64];
					int sel = SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_GETCURSEL, 0, 0);
					if (sel >= 0)
					{
						SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_GETTEXT, (WPARAM)sel, (LPARAM)text);

						portal_t *portal = MMap::FindPortal(text);
						if (portal)
						{
							strcpy(g_szPortalName, portal->name);
							memcpy(g_portalTarget, portal->dstVec, sizeof(int) * 3);
							
							if (DialogBox(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_EDIT_PORTAL), hWnd, (DLGPROC)EditPortalDlgProc))
							{
								strcpy(portal->name, g_szPortalName);
								memcpy(portal->dstVec, g_portalTarget, sizeof(int) * 3);

								g_updatePortalList = true;
								UpdateData(false);
							}
						}
					}
					return TRUE;
				}
				case IDC_BUTTON_DELETE_PORTAL:
				{
					char text[64];
					int sel = SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_GETCURSEL, 0, 0);
					if (sel >= 0)
					{
						SendDlgItemMessage(g_hDlgMapEditor, IDC_LIST2, LB_GETTEXT, (WPARAM)sel, (LPARAM)text);
						
						portal_t *portal = MMap::FindPortal(text);
						if (portal)
						{
							if (MessageBox(hWnd, "정말 삭제하시겠습니까?", "확인", MB_YESNO) == IDYES)
							{
								RECT rect = portal->srcRect;
								OffsetRect(&rect, 
									-(rect.left / (SVMAP_TILE_COUNT*2)) * SVMAP_TILE_COUNT*2,
									-(rect.top / (SVMAP_TILE_COUNT*2)) * SVMAP_TILE_COUNT*2);
								
								for (int y = rect.top; y < rect.bottom; y++)
									for (int x = rect.left; x < rect.right; x++)
										MMap::ResetSvMap(x * SVMAP_TILE_SIZE / SVMAP_CELL_SIZE, y * SVMAP_TILE_SIZE / SVMAP_CELL_SIZE, 1);
								
								MessageBox(hWnd, "포탈지역이 삭제되어 서버맵이 수정되었습니다\n서버맵을 저장합니다.", "확인", MB_OK);
								MMap::SaveCurrentSvMap();

								MMap::RemovePortal(text);

								MMap::SaveMapInfo();

								g_updatePortalList = true;
								UpdateData(false);
							}
						}
					}					
					return TRUE;
				}
				case IDC_BUTTON_CANCEL_MAKE_PORTAL:
				{
					MMap::ClearTMap();
					return TRUE;
				}
				case IDC_CHECK1:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					KCommand::m_bHideUI = !check;
					return TRUE;
				}
				case IDC_CHECK2:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					KCommand::m_bShowFrame = check;
					return TRUE;
				}
				case IDC_CHECK3:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					KCommand::m_bHideModel = !check;
					return TRUE;
				}
				case IDC_CHECK4:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					KCommand::m_bHideFog = !check;
					return TRUE;
				}
				case IDC_CHECK5:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					MMap::ShowSvMapDebug(check ? true : false);
					return TRUE;
				}				
				case IDC_CHECK6:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					XSystem::m_dwFlags ^= XSystem::EDIT_MODE;
					return TRUE;
				}
				case IDC_CHECK7:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					XSystem::m_dwFlags ^= XSystem::TEXTURE_HIDE;								
					return TRUE;
				}
				case IDC_CHECK8:
				{
					int check = SendMessage((HWND)lParam, BM_GETCHECK, 0, 0);
					KCommand::m_bHideWater = !check;
					return TRUE;
				}
			}
			return FALSE;
		}
	}

	return FALSE;
}

void ShowMapEditor(bool show)
{
	static bool mapEditorCreated = false;
	static int window_x = 0;
	static int window_y = 0;

	if (!mapEditorCreated)
	{
		mapEditorCreated = true;

		g_hDlgMapEditor = CreateDialog(GetModuleHandle(NULL),
			MAKEINTRESOURCE(IDD_MAP_EDITOR), g_pMyD3DApp->m_hWnd, MapEditorDlgProc);

		HKEY hKey;
		if (!RegCreateKeyEx(HKEY_CURRENT_USER, "Software\\Inixsoft\\KalOnline", 0, NULL, 
			REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, NULL))
		{			
			DXUtil_ReadIntRegKey(hKey, TEXT("MapEditorWindow_x"), (DWORD *)&window_x, window_x);
			DXUtil_ReadIntRegKey(hKey, TEXT("MapEditorWindow_y"), (DWORD *)&window_y, window_y);
			RegCloseKey(hKey);

			if (window_x < 0 || window_x > GetSystemMetrics(SM_CXSCREEN)-1)
				window_x = 0;
			if (window_y < 0 || window_y > GetSystemMetrics(SM_CYSCREEN)-1)
				window_y = 0;
		}

		RECT rect;
		GetWindowRect(g_hDlgMapEditor, &rect);
		int w = rect.right - rect.left;
		int h = rect.bottom - rect.top;
		MoveWindow(g_hDlgMapEditor, window_x, window_y, w, h, TRUE);
	}

	if (show)
	{
		ShowWindow(g_hDlgMapEditor, SW_SHOW);
	}
	else
	{		
		ShowWindow(g_hDlgMapEditor, SW_HIDE);
	}
}

#endif