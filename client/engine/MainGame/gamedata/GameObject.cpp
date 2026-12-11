#include "stdafx.h"
#include "GameObject.h"
#include "GameUser.h"
#include "../Resource.h"
#include "../lisp.h"
#include "../utility.h"
#include "../Model.h"
#include "../XParser.h"
#include "../LEngine.h"

static char *g_npcClothesDir	= "Data\\Npc\\Clothes\\";

namespace GameObject
{
	std::string  m_strViewFile;
	std::string  m_strBone;
	std::string  m_strClothes[10];
	std::string  m_strMotion;
	std::string  m_strWeapon;
	std::string  m_strShield;
	std::string	 m_strFlag;
	int  m_iBone_Gubun[3];

    char m_GO_sJob[GO_JOB+1] = "WRM";
    char m_GO_sSpecies[GO_SPECIES+1] = "SGB";
	char m_GO_sClothes_Gubun[GO_PART+1] = "SGPAFH";
	

	LPD3DXEFFECT        m_pEffectMotionBlur;
	CTexture *			m_pTraceTexture[5];
	
	enum Token { T_END, T_VARIABLE, T_STRING, T_INTEGER, T_NEWLINE, T_EQUAL, T_COMMA, T_COLON, T_OPEN, T_CLOSE, T_ERROR };
	FILE	*m_pFile;
	int		m_nLine;
	lisp::var	m_varRoot;
	lisp::var	m_varView[3];
	std::string	m_strSymbol;
	LPCSTR	GetSymbol() { return m_strSymbol.c_str(); }
	int	GetLine() { return m_nLine; }
	Token		GetToken();
	lisp::var	Load();
	
	BOOL		Load(LPCSTR szPath);
	void		ConvertView0_Clothes();
	void		ConvertView0_Motion();
	void		ConvertView0_Bone();
	void		ConvertView0_Weapon();
	void		ConvertView0_Shield();

	std::string	GetIndent(int indentLevel);	
}

void GameObject::InitDevice()
{
	HRESULT hr;

	if (m_strViewFile.empty())
		m_strViewFile = "ViewData\\Default.txt";

	m_pEffectMotionBlur = NULL;
	
	memset(m_pTraceTexture, 0, sizeof(m_pTraceTexture));

#ifdef _DEBUG
	LPD3DXEFFECTCOMPILER pCompiler;
	hr = D3DXCreateEffectCompilerFromFile("Effect\\Shader\\MotionBlur.fx", NULL, NULL, 0, &pCompiler, NULL);
	if (SUCCEEDED(hr)) {

		LPD3DXBUFFER pBuffer;
		pCompiler->CompileEffect(0, &pBuffer, NULL);
		
		HANDLE hFile = CreateFile("Data\\Shader\\MotionBlur.fxo", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
		if (hFile != INVALID_HANDLE_VALUE)
		{
			DWORD dwFileSize = pBuffer->GetBufferSize();
			ASSERT(WriteFile(hFile, (void*)pBuffer->GetBufferPointer(), dwFileSize, &dwFileSize, NULL));
			CloseHandle(hFile);
		}

		pBuffer->Release();
		pCompiler->Release();
	}
#endif
	hr = D3DXCreateEffectFromFile(XSystem::m_pDevice, "Data\\Shader\\MotionBlur.fxo", 0, 0, 0, 0, &m_pEffectMotionBlur, 0);
	ASSERT_IF_FAILED(hr);
}

void	GameObject::DeleteDevice()
{
	SAFE_RELEASE(m_pEffectMotionBlur);
}

void	GameObject::RestoreDevice()
{
    if( m_pEffectMotionBlur != NULL )
        m_pEffectMotionBlur->OnResetDevice();
	for ( int iNo=0; iNo<5; iNo++ )
	{
		char szStr[64];
		sprintf(szStr, "Data\\Effect\\Tex\\Motion_%02d.dds", iNo);
		GameObject::m_pTraceTexture[iNo] = CTexture::Load(szStr, 0);
		if ( GameObject::m_pTraceTexture[iNo] == 0 || GameObject::m_pTraceTexture[iNo]->m_pTexture == 0 )
			ASSERT(0);
	}
}
void	GameObject::InvalidateDevice()
{
    if( m_pEffectMotionBlur != NULL )
        m_pEffectMotionBlur->OnLostDevice();

	for ( int iNo=0; iNo<5; iNo++ )
	{
		if ( m_pTraceTexture[iNo] )
		{
			m_pTraceTexture[iNo]->Release();
			m_pTraceTexture[iNo] = 0;
		}
	}
}
//////////////////////////////////////////
//////////////////////////////////////////

void	GameObject::ConvertView0_Clothes()
{
	lisp::var clothes_list = m_varView[0].get("clothes");
	if ( clothes_list.null() ) return;

	lisp::var clothes_count = clothes_list.get("filename").cdr();
	int iNo = 0;
	for ( ; !clothes_count.null(); ) {
		lisp::var clothes = clothes_count.pop().cdr();
		m_strClothes[iNo] = (LPCSTR)clothes.pop();
		++iNo;
	}
//	ASSERT(iNo == GO_PART);
}

void	GameObject::ConvertView0_Motion()
{
	lisp::var motion_list = m_varView[0].get("motion");
	if ( motion_list.null() ) return;

	m_strMotion = (LPCSTR)motion_list.get("filename").get(1);
}

void	GameObject::ConvertView0_Bone()
{
	lisp::var bone_list = m_varView[0].get("bone");
	if ( bone_list.null() ) return;
	LPCSTR buffer;

	m_strBone = (LPCSTR)bone_list.get("filename").get(1);

	buffer = (LPCSTR)bone_list.get("bonegubun").get(1);
	m_iBone_Gubun[0] = CToken::tokenint(buffer, 0);
	m_iBone_Gubun[1] = CToken::tokenint(buffer, 1);
	m_iBone_Gubun[2] = CToken::tokenint(buffer, 2);
}

void	GameObject::ConvertView0_Weapon()
{
	lisp::var weapon_list = m_varView[0].get("weapon");
	if ( weapon_list.null() ) return;

	m_strWeapon = (LPCSTR)weapon_list.get("filename").get(1);
}

void	GameObject::ConvertView0_Shield()
{
	lisp::var shield_list = m_varView[0].get("shield");
	if ( shield_list.null() ) return;

	m_strShield = (LPCSTR)shield_list.get("filename").get(1);
}

////////////////////////////////////////

void	GameObject::LoadFile(LPCSTR szPath)
{
	m_strBone="";
	m_strMotion="";
	m_strWeapon="";
	m_strShield="";
	for ( int iNo=0; iNo<10; ++iNo) 
		m_strClothes[iNo]="";
	//m_bAttack=false;
	m_iBone_Gubun[0]=m_iBone_Gubun[1]=m_iBone_Gubun[2]=0;

	m_varRoot=0;	
	
	if ( Load(szPath) == FALSE )	return;

	m_varView[0] = m_varRoot.get("View0");

	if ( !m_varView[0].null() )
	{
		ConvertView0_Clothes();
		ConvertView0_Motion();
		ConvertView0_Bone();
		ConvertView0_Weapon();
		ConvertView0_Shield();
	}

	//char *p;
	
	//for (int i = 0; i < 8; i++)
	//{
	//	p = strstr(m_strClothes[i].c_str(), "Data\\");
	//	m_strClothes[i] = p ? p : "";
	//}

	//p = strstr(m_strBone.c_str(), "Data\\");
	//m_strBone = p ? p : "";
	//p = strstr(m_strMotion.c_str(), "Data\\");	
	//m_strMotion = p ? p : "";
	//p = strstr(m_strWeapon.c_str(), "Data\\");
	//m_strWeapon = p ? p : "";
	//p = strstr(m_strShield.c_str(), "Data\\");
	//m_strShield = p ? p : "";

	m_varRoot.destroy();
	m_strViewFile = szPath;
}

BOOL	GameObject::Load(LPCSTR szPath)
{
	lisp::var var;

	m_nLine = 1;

	XParser parser;
	var = parser.Load(szPath);
	if (!var.listp())
		goto FAIL_TO_LOAD;

	m_varRoot = var;

	return TRUE;

FAIL_TO_LOAD:
	//MessageBox(0, szPath, "Load file open error", MB_ICONERROR);
	return FALSE;
}

// Return an indentation string
std::string GameObject::GetIndent(int indentLevel)
{
	std::string indentString = "";
	for (int i=0; i<indentLevel; i++) {
		indentString += "\t";
	}

	return indentString;
}

void	GameObject::SaveFile(LPCSTR szPath)
{
	int indentLevel = 0;
	std::string strindent;

	lisp::var var;
	m_pFile = fopen(szPath, "wb");
	if (!m_pFile) {
		goto fail;
	}

	// View 0
	{
		strindent = GetIndent(indentLevel);
		fprintf(m_pFile,"%s(%s\n", strindent.c_str(), "View0"); 
		indentLevel++;

		// bone
		{
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s\n", strindent.c_str(), "bone");

			indentLevel++;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s \"%s\")\n", strindent.c_str(), "filename", m_strBone.c_str());
			fprintf(m_pFile,"%s(%s \"%d %d %d\")\n", strindent.c_str(), "bonegubun", m_iBone_Gubun[0], m_iBone_Gubun[1], m_iBone_Gubun[2]);

			indentLevel--;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s)\n", strindent.c_str());
		}

		// motion
		{
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s\n", strindent.c_str(), "motion");

			indentLevel++;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s \"%s\")\n", strindent.c_str(), "filename", m_strMotion.c_str());

			indentLevel--;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s)\n", strindent.c_str());
		}

		// clothes
		{
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s\n", strindent.c_str(), "clothes");

			{
				indentLevel++;
				strindent = GetIndent(indentLevel);

				fprintf(m_pFile,"%s(%s \"%s\")\n", strindent.c_str(), "knamecount", "신발(S) 장갑(G) 바지(P) 갑옷(A) 얼굴(F) 투구(H)");
				fprintf(m_pFile,"%s(%s\n", strindent.c_str(), "filename");

				indentLevel++;
				strindent = GetIndent(indentLevel);
				for ( int i=0; i<10; ++i )
				{
					fprintf(m_pFile,"%s(%d \"%s\")\n", strindent.c_str(), i, m_strClothes[i].c_str());
				}
				indentLevel--;
				strindent = GetIndent(indentLevel);
				fprintf(m_pFile,"%s)\n", strindent.c_str());

			}

			indentLevel--;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s)\n", strindent.c_str());
		}

		// weapon
		{
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s\n", strindent.c_str(), "weapon");

			indentLevel++;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s \"%s\")\n", strindent.c_str(), "filename", m_strWeapon.c_str());

			indentLevel--;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s)\n", strindent.c_str());
		}

		// shield
		{
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s\n", strindent.c_str(), "shield");

			indentLevel++;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s(%s \"%s\")\n", strindent.c_str(), "filename", m_strShield.c_str());

			indentLevel--;
			strindent = GetIndent(indentLevel);
			fprintf(m_pFile,"%s)\n", strindent.c_str());
		}
		indentLevel--;
		strindent = GetIndent(indentLevel);
		fprintf(m_pFile,"%s)\n", strindent.c_str());
	}
	fclose(m_pFile);
	m_strViewFile = szPath;
	return;
fail:
	MessageBox(0, szPath, "Save file open error", MB_ICONERROR);
	return;
}

CGameObjectT::~CGameObjectT()
{
    XEngine::RemoveObject(this);
}

void CGameObjectT::FreeModel()
{
    XBaseModel::FreeModel();
    XDestruct(this);
}

void CGameObjectT::OnEnter()
{
    CStaticModel::Load(m_szName, CModelFile::NO_CACHE | CModelFile::SHADER, this, (XCallee::FUNCTION) &CGameObjectT::OnLoadModel, GetModelPriority());
}

void	CGameObjectT::OnLeave()
{
    XEngine::RemoveObject(this);
    Destroy();
}

void	CGameObjectT::OnWait()
{
    CModelFile *pModelFile = m_pModelFile;
    pModelFile->AddRef();
    TRACE("XModel::OnWait (tick=%d name='%s' priority=%d)\n", GetTickCount(), m_szName, pModelFile->GetPriority());
    pModelFile->WaitMessage();
    TRACE("\tXModel::OnWait (tick=%d name='%s')\n", GetTickCount(), m_szName);
    pModelFile->Release();
}

void	CGameObjectT::OnLoadModel()
{
    // XEngine에 등록 해주어야 랜더링 되어 화면에 출력된다.
    //if (!m_pCollision)
    //{
        CModel::OnLoadModel();
        XBaseModel::OnLoadModel();
    //}
}

void CGameObjectT::DrawDecal(int nFlags)
{
    // 오브젝트 일 때만 데칼을 허용 한다.
    CStaticModel::DrawDecal(nFlags);
}
