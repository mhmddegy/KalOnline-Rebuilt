#include "StdAfx.h"
#include "../Effect_Sprite/Effect_Sprite.h"
#include "../../GameData/GameCharacter.h"
#include "../../GameData/GameUser.h"
#include "../../GameData/GameEffect.h"
#include "effect_fx.h"
#include "../../XSound.h"
#include "../../utility.h"

CFxShaderManager	g_fxShaderManager;

static fxShader_t	g_curFxShader;

CFxShaderManager::CFxShaderManager()
{
	m_testFxShader = NULL;
}

int CFxShaderManager::ScriptHash_Key(const char *name)
{
	int hash, i;
	int	letter;

	hash = 0;
	for (i=0; name[i]; i++)
	{
		letter = tolower(name[i]);
		if (letter == '.')
			break;
		else if (letter == '\\')
			letter = '/';

		hash += letter * (119+i);
	}
	hash &= (SCRIPTHASH_SIZE-1);

	return hash;
}

fxScript_t *CFxShaderManager::ScriptHash_Find(const char *name)
{
	fxScript_t	*script;
	int			hash;

	hash = ScriptHash_Key(name);
	for (script = m_scriptHash[hash]; script; script = script->nextHash)
	{
		if (!stricmp(name, script->name))
			return script;
	}

	return NULL;
}

void CFxShaderManager::ScriptHash_Add(const char *name, fxScript_t *script)
{
	int	hash;

	hash = ScriptHash_Key(name);

	strcpy(script->name, name);
	script->nextHash = m_scriptHash[hash];
	m_scriptHash[hash] = script;
}

void CFxShaderManager::ScriptHash_Remove(const char *name)
{
	fxScript_t	**prev, *cur;
	int			hash;

	hash = ScriptHash_Key(name);

	prev = &m_scriptHash[hash];

	for (cur = m_scriptHash[hash]; cur; cur = cur->nextHash)
	{
		if (!stricmp(name, cur->name))
		{
			*prev = cur->nextHash;
			break;
		}
		prev = &cur->nextHash;
	}
}

int CFxShaderManager::ShaderHash_Key(const char *name)
{
	int hash, i;
	int	letter;

	hash = 0;
	for (i=0; name[i]; i++)
	{
		letter = tolower(name[i]);
		if (letter == '.')
			break;
		else if (letter == '\\')
			letter = '/';

		hash += letter * (119+i);
	}
	hash &= (SHADERHASH_SIZE-1);

	return hash;
}

fxShader_t *CFxShaderManager::ShaderHash_Find(const char *name)
{
	fxShader_t	*shader;
	int	hash;

	hash = ShaderHash_Key(name);
	for (shader = m_fxShaderHash[hash]; shader; shader=shader->nextHash)
	{
		if (!stricmp(shader->name, name))
			return shader;
	}

	return NULL;
}

void CFxShaderManager::ShaderHash_Add(fxShader_t *shader)
{
	int	hash;

	hash = ShaderHash_Key(shader->name);

	shader->nextHash = m_fxShaderHash[hash];
	m_fxShaderHash[hash] = shader;
}

void CFxShaderManager::ShaderHash_Remove(fxShader_t *shader)
{
	fxShader_t	**prev, *cur;
	int			hash;

	hash = ShaderHash_Key(shader->name);

	prev = &m_fxShaderHash[hash];

	for (cur = m_fxShaderHash[hash]; cur; cur = cur->nextHash)
	{
		if (!stricmp(shader->name, cur->name))
		{
			*prev = cur->nextHash;
			break;
		}
		prev = &cur->nextHash;
	}
}

// ( x y z ... )
static bool ParseParenthesesElements(char **data_p, int num_component, float *out)
{
	char *token;
	int	i;

	token = ParseEx(data_p, false);
	if (strcmp(token, "("))
	{
		TRACE("missing parenthesis in fx shader '%s'\n", g_curFxShader.name);
		return false;
	}

	for (i=0; i < num_component; i++)
	{
		token = ParseEx(data_p, false);
		if (!token[0])
		{
			TRACE("missing element in fx shader '%s'\n", g_curFxShader.name);
			return false;
		}
		*out++ = (float)atof(token);
	}

	token = ParseEx(data_p, false);
	if (strcmp(token, ")"))
	{
		TRACE("missing parenthesis in fx shader '%s'\n", g_curFxShader.name);
		return false;
	}

	return true;
}

static bool ParseStage(fxShaderStage_t *stage, char **data_p)
{
	char	*token;

	memset(stage, 0, sizeof(fxShaderStage_t));
	stage->show = true;


	while (*data_p)
	{
		token = ParseEx(data_p, true);

		if (!token[0])
		{
			TRACE("no concluding '}' in fx shader %s\n", g_curFxShader.name);
			return false;
		}
		else if (token[0] == '}')
		{
			break;
		}
		else if (!stricmp(token, "particle"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				strcpy(stage->particleName, token);				
			}
			else
			{
				TRACE("missing parameters for particle in fx shader '%s'", g_curFxShader.name);
			}
		}
		else if (!stricmp(token, "model"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				strcpy(stage->modelName, token);
			}
			else
			{
				TRACE("missing parameters for model in fx shader '%s'", g_curFxShader.name);
			}
		}
		else if (!stricmp(token, "sound"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				strcpy(stage->soundName, token);
			}
			else
			{
				TRACE("missing parameters for sound in fx shader '%s'", g_curFxShader.name);
			}
		}
		else if (!stricmp(token, "effectBoneIndex"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->effectBoneIndex = atoi(token);
			}
			else
			{
				TRACE("missing parameters for effectBone in fx shader '%s'", g_curFxShader.name);
			}
		}
		else if (!stricmp(token, "useEffectBoneRotation"))
		{
			stage->useEffectBoneRotation = true;
		}
		else if (!stricmp(token, "delay"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->delay = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for delay in fx shader '%s'", g_curFxShader.name);
			}
		}
		else if (!stricmp(token, "duration"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->duration = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for duration in fx shader '%s'", g_curFxShader.name);
			}
		}
		else if (!stricmp(token, "restart"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->restart = atoi(token);
			}
			else
			{
				TRACE("missing parameters for restart in fx shader '%s'", g_curFxShader.name);
			}
		}		
		else if (!stricmp(token, "offset"))
		{
			ParseParenthesesElements(data_p, 3, (float *)stage->offset);
		}
		else
		{
			TRACE("ParseStage: invalid token '%s'\n", token);
			SkipRestOfLine(data_p);
		}
	}

	return true;
}

bool CFxShaderManager::IsExistFxName(const char *name)
{
	if (ShaderHash_Find(name) || ScriptHash_Find(name))
		return true;

	return false;
}

void CFxShaderManager::DeleteFxShader(fxShader_t *shader)
{
	char filename[256];
	int handle;

	if (!shader)
		return;

	strcpy(filename, shader->filename);

	ShaderHash_Remove(shader);
	ScriptHash_Remove(shader->name);

	handle = shader->handle;
	free(m_fxShaders[handle]);
	m_fxShaders[handle] = NULL;

	WriteFxShader(filename);
}

fxShader_t *CFxShaderManager::NewFxShader(const char *name, const char *filename)
{
	fxScript_t *script;

	memset(&g_curFxShader, 0, sizeof(g_curFxShader));
	strcpy(g_curFxShader.name, name);
	strcpy(g_curFxShader.filename, filename);
	g_curFxShader.numStages = 0;

	script = (fxScript_t *)malloc(sizeof(fxScript_t));
	strcpy(script->filename, filename);
	strcpy(script->name, name);
	script->ptr = NULL;
	ScriptHash_Add(name, script);

	return GenerateFxShader();
}

void CFxShaderManager::AddStage(fxShader_t *shader)
{
	fxShaderStage_t *stage;

	if (shader->numStages == MAX_FX_SHADER_STAGES)
	{
		TRACE("MAX_FX_SHADER_STAGES");
		return;
	}

	stage = &shader->stages[shader->numStages];
	shader->numStages++;

	memset(stage, 0, sizeof(fxShaderStage_t));
	stage->effectBoneIndex = -1;
	stage->useEffectBoneRotation = false;
	stage->show = true;
	stage->delay = 0.f;
	stage->duration = 3.f;
}

void CFxShaderManager::DeleteStage(fxShader_t *shader, int stage)
{
	if (stage >= shader->numStages)
	{
		ASSERT(0);
		return;
	}

    // 스테이지 끝이라면
	if (stage == shader->numStages - 1)
	{
		memset(&shader->stages[stage], 0, sizeof(fxShaderStage_t));
		shader->numStages--;
	}
	else
	{
        // 그외에는 다 이동
		memmove(&shader->stages[stage], &shader->stages[stage+1], sizeof(fxShaderStage_t) * (shader->numStages-1 - stage));
		shader->numStages--;
	}

#ifdef _TOOL
    shader->nDeleteState = stage;
#endif
}


void CFxShaderManager::CopyStage(fxShader_t *shader, int stage)
{
	AddStage(shader);

	if (stage >= shader->numStages)
	{
		ASSERT(0);
		return;
	}

	memcpy(&shader->stages[shader->numStages-1], &shader->stages[stage], sizeof(prtShaderStage_t));		
}

int CFxShaderManager::NewFxShaderHandle()
{
	int i;

	for (i=0; i < MAX_FX_SHADERS; i++)
		if (!m_fxShaders[i])
			return i;

	TRACE("NewFxShaderHandle: not enough fx shader handle");
	ASSERT(0);

	return -1;
}

fxShader_t *CFxShaderManager::GenerateFxShader()
{
	fxShader_t	*shader;
	int handle;
	int i;

	handle = NewFxShaderHandle();
	shader = m_fxShaders[handle] = (fxShader_t *)malloc(sizeof(fxShader_t));
	memset(shader, 0, sizeof(fxShader_t));
	shader->handle = handle;
	strcpy(shader->name, g_curFxShader.name);
	strcpy(shader->filename, g_curFxShader.filename);
#ifndef _SOCKET_TEST
	strcpy(shader->description, g_curFxShader.description);
#endif
#ifdef _TOOL
    shader->nDeleteState = -1;
#endif

	shader->numStages = g_curFxShader.numStages;	
	
	for (i = 0; i < shader->numStages; i++)
		memcpy(&shader->stages[i], &g_curFxShader.stages[i], sizeof(fxShaderStage_t));		
	
	ShaderHash_Add(shader);

	return shader;
}

fxShader_t *CFxShaderManager::FindFxShader(const char *name)
{
	fxShader_t *shader;
	fxScript_t	*script;
	char		*data_p;
	char		*token;

	shader = ShaderHash_Find(name);
	if (shader)
		return shader;

	script = ScriptHash_Find(name);
	if (!script)
		return NULL;

	// set default fx shader value
	memset(&g_curFxShader, 0, sizeof(g_curFxShader));
	strcpy(g_curFxShader.name, name);
	strcpy(g_curFxShader.filename, script->filename);
	g_curFxShader.numStages = 0;
	
	data_p = script->ptr;

	token = ParseEx(&data_p, true);
	if (token[0] != '{')
	{
		TRACE("expecting '{', found '%s' instead in fx shader '%s'\n", token, g_curFxShader.name);
		return NULL;
	}

	while (*data_p)
	{
		token = ParseEx(&data_p, true);

		if (!token[0])
		{
			TRACE("no concluding '}' in fx shader %s\n", g_curFxShader.name);
			break;
		}
		else if (token[0] == '}')
		{
			break;
		}
		else if (token[0] == '{')
		{
			// new stage
			if (!ParseStage(&g_curFxShader.stages[g_curFxShader.numStages++], &data_p))
				break;
		}
		else if (!stricmp(token, "description"))
		{
			token = ParseEx(&data_p, false);
#ifndef _SOCKET_TEST
			if (token)
			{
				strcpy(g_curFxShader.description, token);
			}
#endif
		}		
		else
		{
			ASSERT(0);
		}
	}

	return GenerateFxShader();
}

void CFxShaderManager::WriteFxShader(const char *shaderfilename, const char *savefilename)
{
	char				filename[64];
	fxShader_t *		shader;
	fxShaderStage_t *	stage;
	fxScript_t *			s;
	FILE *				fp;
	int					i, j;

	if (!savefilename)
		sprintf(filename, "%s%s", FX_EDIT_PATH, shaderfilename);
	else
		sprintf(filename, "%s", savefilename);

	fp = fopen(filename, "wb");

	for (i = 0; i < SCRIPTHASH_SIZE; i++)
	{
		for (s = m_scriptHash[i]; s; s = s->nextHash)
		{
			// 같은 파일이름의 FX 쉐이더만 모아서 저장
			if (strcmp(s->filename, shaderfilename))
				continue;

			shader = FindFxShader(s->name);
						
			fprintf(fp, "\n\"%s\"\n", shader->name);
			fprintf(fp, "{\n");

#ifndef _SOCKET_TEST
			fprintf(fp, "\tdescription	\"%s\"\n", shader->description);
#endif
			
			for (j=0; j < shader->numStages; j++)
			{
				stage = &shader->stages[j];

				fprintf(fp, "\t{\n");
				
				if (stage->particleName)
				{
					fprintf(fp, "\t\tparticle	\"%s\"\n", stage->particleName);
				}
				
				if (stage->modelName)
				{
					fprintf(fp, "\t\tmodel		\"%s\"\n", stage->modelName);
				}

				if (stage->soundName)
				{
					fprintf(fp, "\t\tsound		\"%s\"\n", stage->soundName);
				}

				fprintf(fp, "\t\teffectBoneIndex    %d\n", stage->effectBoneIndex);
				if (stage->useEffectBoneRotation)
					fprintf(fp, "\t\tuseEffectBoneRotation\n");

				
				fprintf(fp, "\t\tdelay		%f\n", stage->delay);
				fprintf(fp, "\t\tduration	%f\n", stage->duration);
				fprintf(fp, "\t\trestart	%d\n", stage->restart);
												
				fprintf(fp, "\t\toffset		( %f %f %f )\n", stage->offset.x, stage->offset.y, stage->offset.z);				


				fprintf(fp, "\t}\n");				
			}

			fprintf(fp, "}\n");			
		}		
	}

	fclose(fp);	
}

void CFxShaderManager::WriteAllFxShaders()
{
	fxScript_t					*s;
	std::vector<std::string>	savedFileList;
	int							i, j;

	for (i = 0; i < SCRIPTHASH_SIZE; i++)
	{
		for (s = m_scriptHash[i]; s; s = s->nextHash)
		{
			for (j = 0; j < (int)savedFileList.size(); j++)
			{
				if (!stricmp(savedFileList[j].c_str(), s->filename))
					break;
			}

			if (j == savedFileList.size())
			{
				savedFileList.push_back(s->filename);
				WriteFxShader(s->filename);
			}
		}
	}
}

int CFxShaderManager::GetFxNameList(char *buffer, int bufferSize)
{
	fxScript_t *script;
	char *dest;
	int count;
	int len;
	int i;

	count = 0;

	dest = buffer;

	for (i = 0; i < SCRIPTHASH_SIZE; i++)
	{
		for (script = m_scriptHash[i]; script; script = script->nextHash)
		{
			len = strlen(script->name);

			if (dest + len + 1 - buffer > bufferSize)
			{
				TRACE("CFxShaderManager::GetFxNameList: full bufferSize\n");
				ASSERT(0);
				break;
			}

			strcpy(dest, script->name);
			dest[len] = 0;
			dest += len + 1; 

			count++;
		}
	}

	return count;
}

void CFxShaderManager::Init()
{	
	char		filelist[1024];
	char		*name;
	char		filename[256];
	char		*scripts[256];
	int			size[256];
	int			numfiles;
	bool		bDecode;
	fxScript_t	*script;
	int			totalSize = 0;
	char		*token;
	char		*data_p;
	char		*ptr;
	FILE		*fp;
	int			i;

	memset(m_fxShaders, 0, sizeof(m_fxShaders));
	memset(m_fxShaderHash, 0, sizeof(m_fxShaderHash));

	{
		numfiles = GetFileList(FX_GAME_PATH, ".dat", filelist, sizeof(filelist));
		bDecode = TRUE;	
	}

	if (!numfiles)
		TRACE("CFxShaderManager::Init: no fxs\n");

	name = filelist;

	for (i=0; i < numfiles; i++)
	{
		sprintf(filename, "%s%s", (bDecode ? FX_GAME_PATH : FX_EDIT_PATH), name);
		name += strlen(name) + 1;

		fp = fopen(filename, "rb");
		if (!fp)
			continue;

		fseek(fp, 0, SEEK_END);
		size[i] = ftell(fp);
		scripts[i] = (char *)malloc(size[i]+1);
		fseek(fp, 0, SEEK_SET);

		fread(scripts[i], size[i], 1, fp);
		scripts[i][size[i]] = ' ';

		if (bDecode)
			Decode(4, (BYTE *)scripts[i], size[i]);
		fclose(fp);

		totalSize += size[i];
	}

	m_scripts = (char *)malloc(totalSize+numfiles+1);
	memset(m_scripts, 0, totalSize+numfiles+1);
	ptr = m_scripts;
	for (i = 0; i < numfiles; i++)
	{
		memcpy(ptr, scripts[i], size[i]+1);
		ptr += size[i]+1;
		free(scripts[i]);
	}

	data_p = m_scripts;

	while (1)
	{
		ptr = data_p;

		token = ParseEx(&data_p, true);

		if (!token[0])
			break;

		script = (fxScript_t *)malloc(sizeof(fxScript_t));
		script->ptr = data_p;

		totalSize = 0;
		name = filelist;

		for (i=0; i < numfiles; i++)
		{
			totalSize += (size[i] + 1); 
			if (data_p - m_scripts < totalSize)
			{
				strcpy(script->filename, name);
				break;
			}

			name += strlen(name) + 1;
		}

		if (!ScriptHash_Find(token))
		{
			ScriptHash_Add(token, script);
		}
		else
		{
			free(script);
		}

		SkipBracedSection(&data_p);
	}
}

void CFxShaderManager::Shutdown()
{
	int i;

	for (i=0; i < MAX_FX_SHADERS; i++)
	{
		if (m_fxShaders[i])
			free(m_fxShaders[i]);		
	}

	free(m_scripts);
	m_scripts = NULL;

	for (i=0; i < SCRIPTHASH_SIZE; i++)
	{
		fxScript_t *script = m_scriptHash[i];
		while (script)
		{
			fxScript_t *next = script->nextHash;
			free(script);
			script = next;
		}			
		m_fxShaderHash[i] = NULL;
	}

	for (i=0; i < SHADERHASH_SIZE; i++)
	{
		fxShader_t *shader = m_fxShaderHash[i];
		while (shader)
		{
			fxShader_t *next = shader->nextHash;
			free(shader);
			shader = next;
		}
		m_scriptHash[i] = NULL;
	}
}

//-------------------------------------------------------------------------------------------------

CFxEntityManager		g_fxEntityManager;

CFxEntityManager::CFxEntityManager()
{
	int i;

	for (i=0; i < MAX_FX_ENTITIES; i++)
		m_pEntities[i] = NULL;
	m_pEntityList = NULL;
	m_numEntities = 0;

	m_hTestFx = -1;

	m_fElapsedTime = 0.f;	
}

int CFxEntityManager::GetNewHandle()
{
	int i;

	for (i=0; i < MAX_FX_ENTITIES; i++)
		if (!m_pEntities[i])
			break;

	if (i != MAX_FX_ENTITIES)
		return i;

	return -1;
}


#ifdef _TOOL
void CFxEntityManager::Clear()
{
    CFxEntity *ent, *next;

    for (ent = m_pEntityList; ent; ent = next)
    {
        next = ent->m_next;
        RemoveFx(ent->m_hEntity);
    }
}
#endif

CFxEntity *CFxEntityManager::GetEntityByHandle(int handle)
{
	if (handle < 0 || handle > MAX_FX_ENTITIES-1)
		return NULL;

	if (!m_pEntities[handle])
		return NULL;

	return m_pEntities[handle];
}



void CFxEntity::Process(float frametime)
{
	fxShaderStage_t *stage;	
	D3DXMATRIX		mat;
	float			cycleTime;
	float			cur_timeFrac;
	int				cur_cycles;
	int				s;

	m_time += frametime;

	for (s=0; s < m_fxShader->numStages; s++)
	{
		stage = &m_fxShader->stages[s];
	
        // 현재 사이클 타임 계산
		cycleTime = stage->delay + stage->duration;
		if (stage->duration > 0)
			cur_cycles = (int)(m_time / (stage->delay + stage->duration));
		else
			cur_cycles = 0;
		cur_timeFrac = m_time - cur_cycles * cycleTime;

        // 값이 잘못됬을때
		if (cur_timeFrac < stage->delay || cur_cycles > m_fx[s].cycle)
		{
			if (m_fx[s].particle != -1)
			{
				g_particleEntityManager.RemoveParticle(m_fx[s].particle, false);
				m_fx[s].particle = -1;
			}

			if (m_fx[s].model)
			{
				m_fx[s].model->RemoveModel();
				SAFE_DELETE(m_fx[s].model);
			}

			if (m_fx[s].sound)
			{
				if (m_fx[s].sound != (XSound *)0xFFFFFFFF)
					m_fx[s].sound->Destroy();
				m_fx[s].sound = NULL;
			}

			m_fx[s].alive = false;
			m_fx[s].cycle = cur_cycles;
		}

        // 실행 중이며 딜래이 상태일때(아마 타켓이 이동하면 같이 이동하도록 하게 하는듯)
		if (cur_timeFrac >= stage->delay)
		{            
            // 타켓이 죽어도 이펙트를 재생할 때를 위해 수정
			if (m_hasTargetID && !m_bContinued)
			{
                CGameTarget *pTarget = CGame_Character::FindCharacter(m_targetID);

				if (stage->effectBoneIndex >= 0)
				{
                    // 캐릭터의 본에 이펙터를 삽입한다.
					if (stage->useEffectBoneRotation)
						mat = *pTarget->GetEffectBoneMatrix(stage->effectBoneIndex);
					else
						mat = pTarget->m_matrix;
    				
					*((D3DXVECTOR3 *)&mat._41) = *pTarget->GetEffectBoneTranslation(stage->effectBoneIndex);
				}
				else
				{
					mat = pTarget->m_matrix;
				}
			}
            // m_bContinued가 true시 타켓의 위치정보를 mat에 삽입 FX 위치를 계산
			else if (m_bContinued)
			{
				mat = m_matTarget;
			}
            else
            {
                mat = m_matWorld;
            }
    		
			mat._41 += mat._11 * stage->offset.x + mat._21 * stage->offset.y + mat._31 * stage->offset.z;
			mat._42 += mat._12 * stage->offset.x + mat._22 * stage->offset.y + mat._32 * stage->offset.z;
			mat._43 += mat._13 * stage->offset.x + mat._23 * stage->offset.y + mat._33 * stage->offset.z;

            // 처음 한번만 실행
			if ((!m_fx[s].alive && stage->restart) || !m_fx[s].generated)
			{
				m_fx[s].generated = true;
				m_fx[s].alive = true;
				
				if (stage->show)
				{
					if (m_fx[s].particle == -1 && stage->particleName[0])
					{
                        if (m_hasTargetID && stage->effectBoneIndex >= -1)
                        {
                            // m_bContinued가 true시 파티클을 생성할때 m_bContinued정보와 위치를 추가적으로 전달
                            bool _conti = false;

                            if (m_bContinued)
                            {
                                _conti = m_bContinued;
                            }


                            m_fx[s].particle = g_particleEntityManager.AddParticleToTargetBone(stage->particleName, m_targetID, 
                                                                                                stage->effectBoneIndex, 
                                                                                                stage->useEffectBoneRotation, stage->offset, false, false,
                                                                                                _conti, m_matTarget
                                                                                                );
                        }
						else
                        {
							m_fx[s].particle = g_particleEntityManager.AddParticle(stage->particleName, *(D3DXVECTOR3 *)&mat._41, mat, false);
                        }
					}

					if (!m_fx[s].model && stage->modelName[0])
					{
						BOOL ret;

						m_fx[s].model = new CEffectAniModel;
#ifndef _SOCKET_TEST
						ret = m_fx[s].model->Load(stage->modelName, CResource::NO_CACHE);
#else
						ret = m_fx[s].model->Load(stage->modelName);
#endif
						if (ret)
						{
							m_fx[s].model->PlayAnimation(0, 0);
						}
						else
						{
							delete m_fx[s].model;
							m_fx[s].model = NULL;
						}
					}
					
					if (!m_fx[s].sound && stage->soundName[0])
					{
						if (!strcmp(&stage->soundName[strlen(stage->soundName)-2], "_L"))
						{
							m_fx[s].sound = XSoundSystem::PlaySound(stage->soundName, *(D3DXVECTOR3 *)&mat._41, FALSE);
						}
						else
						{
							XSoundSystem::PlaySound(stage->soundName, *(D3DXVECTOR3 *)&mat._41, TRUE);
							m_fx[s].sound = (XSound *)0xFFFFFFFF; // played
						}
					}
				}
			}

			if (m_fx[s].model)
			{
                m_fx[s].model->m_matrix = mat;
				m_fx[s].model->FrameMove((DWORD)(frametime * 1000.f));
			}
		}
	}
}

void CFxEntityManager::FrameMove(float frametime)
{
	CFxEntity *ent, *next;
	CGameTarget	*pTarget;
	int i;	

	for (ent = m_pEntityList; ent; ent = next)
	{
		next = ent->m_next;

		if (ent->m_hasTargetID)
		{
#ifndef _SOCKET_TEST
			pTarget = (CGameTarget *)CGame_Character::m_Master;
#else

			pTarget = CGame_Character::FindCharacter(ent->m_targetID);

			if (!pTarget)
			{
                // m_bContinued가 true시 이펙트가 완료되면 삭제한다.
                // 단 RemoveFx가 포함된 파티클까지 같이 삭제하므로 파티클은 신경쓰지 않아도 된다.
                if (!ent->m_bContinued)
                {
                    RemoveFx(ent->m_hEntity);
                    continue;
                }	
                else
                {
                    // 현재 개체가 가진 쉐이더가 모두 소진되었을 때 삭제한다.
                    if (!ent->m_remove && ent->m_autoRemove)
                    {
                        for (i=0; i < ent->m_fxShader->numStages; i++)
                        {
                            //지속시간이 없으면 
                            //if (ent->m_fxShader->stages[i].duration == 0)
                            //    break;

                            // 단 현재 선택된 이펙트가 무한 반복이므로 적당한 선에서 짤라준다.
                            // m_time : 진행시간, delay : 시작시간, duration : 지속시간
                            // 현재 시간에서 시작시간를 뺀시간이 지속시간보다 작을때 현재 -2.8초씩 감쇠                         
                            if (ent->m_time - ent->m_fxShader->stages[i].delay < ent->m_fxShader->stages[i].duration - 2.8f)
                                break;
                        }

                        // 최종적으로 FX가 삭제된다.
                        if (i == ent->m_fxShader->numStages)
                        {
                            RemoveFx(ent->m_hEntity);
                            continue;
                        }
                    }
                }
			}
#endif			
		}
		else
		{
			if (ent->m_cameraCenter || (ent->m_hEntity == m_hTestFx && m_hTestFx != -1))
			{
				D3DXMatrixIdentity(&ent->m_matWorld);
				ent->m_matWorld._41 = XSystem::m_vCenter.x;
				ent->m_matWorld._42 = XSystem::m_vCenter.y;
				ent->m_matWorld._43 = XSystem::m_vCenter.z;
			}			
		}

		if (!ent->m_remove && ent->m_autoRemove)
		{
			for (i=0; i < ent->m_fxShader->numStages; i++)
			{
				if (ent->m_fxShader->stages[i].duration == 0)
					break;

				if (ent->m_time - ent->m_fxShader->stages[i].delay < ent->m_fxShader->stages[i].duration)
					break;
			}

			if (i == ent->m_fxShader->numStages)
			{
				RemoveFx(ent->m_hEntity);
				continue;
			}
		}

		ent->Process(frametime);
	}
}

void CFxEntityManager::Render()
{
	CFxEntity *ent;
	int i;


	for (ent = m_pEntityList; ent; ent = ent->m_next)
	{
		for (i=0; i < ent->m_fxShader->numStages; i++)
		{
			if (!ent->m_fxShader->stages[i].show)
				continue;

			if (ent->m_fx[i].model)
            {


				ent->m_fx[i].model->Render();
            }
		}
	}
}

int	CFxEntityManager::AddFx(const char *name, const D3DXVECTOR3 &position, bool autoRemove
                            )
{
	CFxEntity		*ent;
	fxShader_t		*shader;
	int				handle;
	int				i;

	handle = GetNewHandle();
	if (handle == -1)
		return -1;

	shader = g_fxShaderManager.FindFxShader(name);
	if (!shader)
		return -1;

	ent = new CFxEntity;
	ent->m_hEntity = handle;
	ent->m_fxShader = shader;
	ent->m_autoRemove = autoRemove;

	ent->m_targetID = 0;
	ent->m_hasTargetID = false;
	ent->m_cameraCenter = false;

	D3DXMatrixIdentity(&ent->m_matWorld);


	ent->m_matWorld._41 = position.x;
	ent->m_matWorld._42 = position.y;
	ent->m_matWorld._43 = position.z;

	ent->m_remove = 0;
	ent->m_time = 0;

	for (i=0; i < MAX_FX_SHADER_STAGES; i++)
	{
		ent->m_fx[i].particle = -1;
		ent->m_fx[i].model = NULL;
		ent->m_fx[i].sound = NULL;
		ent->m_fx[i].cycle = 0;
		ent->m_fx[i].alive = false;
		ent->m_fx[i].generated = false;
	}

	ent->m_prev = NULL;
	ent->m_next = m_pEntityList;
	if (m_pEntityList)
		m_pEntityList->m_prev = ent;
	m_pEntityList = ent;

	m_pEntities[handle] = ent;
	m_numEntities++;

	return handle;
}

int CFxEntityManager::AddFxToCameraCenter(const char *name, bool autoRemove)
{
	CFxEntity		*ent;
	fxShader_t		*shader;
	int				handle;
	int				i;

	handle = GetNewHandle();
	if (handle == -1)
		return -1;

	shader = g_fxShaderManager.FindFxShader(name);
	if (!shader)
		return -1;

	ent = new CFxEntity;
	ent->m_hEntity = handle;
	ent->m_fxShader = shader;
	ent->m_autoRemove = autoRemove;

	ent->m_targetID = 0;
	ent->m_hasTargetID = false;
	ent->m_cameraCenter = true;

	D3DXMatrixIdentity(&ent->m_matWorld);

	ent->m_remove = 0;
	ent->m_time = 0;

	for (i=0; i < MAX_FX_SHADER_STAGES; i++)
	{
		ent->m_fx[i].particle = -1;
		ent->m_fx[i].model = NULL;
		ent->m_fx[i].sound = NULL;
		ent->m_fx[i].cycle = 0;
		ent->m_fx[i].alive = false;
		ent->m_fx[i].generated = false;
	}

	ent->m_prev = NULL;
	ent->m_next = m_pEntityList;
	if (m_pEntityList)
		m_pEntityList->m_prev = ent;
	m_pEntityList = ent;

	m_pEntities[handle] = ent;
	m_numEntities++;

	return handle;
}


// 화염 폭풍, 얼음 폭풍, 번개 폭풍
int	CFxEntityManager::AddFxToTarget(const char *name, DWORD targetID, bool autoRemove, bool continued)
{
	CFxEntity		*ent;
	fxShader_t		*shader;
	int				handle;
	int				i;

	handle = GetNewHandle();
	if (handle == -1)
		return -1;

	shader = g_fxShaderManager.FindFxShader(name);
	if (!shader)
		return -1;

	ent = new CFxEntity;
	ent->m_hEntity = handle;
	ent->m_fxShader = shader;
	ent->m_autoRemove = autoRemove;

	ent->m_targetID = targetID;
	ent->m_hasTargetID = true;
	ent->m_cameraCenter = false;


    // 타켓이 사라져도 이펙트 재생할지 정보 FX 개체에 삽입
    ent->m_bContinued = continued;

    if (continued)
    {
        ent->m_matTarget = CGame_Character::FindCharacter(targetID)->m_matrix;
    }

	D3DXMatrixIdentity(&ent->m_matWorld);

	ent->m_remove = 0;
	ent->m_time = 0;


	for (i=0; i < MAX_FX_SHADER_STAGES; i++)
	{
		ent->m_fx[i].particle = -1;
		ent->m_fx[i].model = NULL;
		ent->m_fx[i].sound = NULL;
		ent->m_fx[i].cycle = 0;
		ent->m_fx[i].alive = false;
		ent->m_fx[i].generated = false;
	}

	ent->m_prev = NULL;
	ent->m_next = m_pEntityList;
	if (m_pEntityList)
		m_pEntityList->m_prev = ent;
	m_pEntityList = ent;

	m_pEntities[handle] = ent;
	m_numEntities++;

	return handle;	
}

void CFxEntityManager::RemoveFx(int hEntity)
{
	CFxEntity *ent;
	int i;

	if (hEntity == -1)
		return;

	if (m_pEntities[hEntity])
	{
		ent = m_pEntities[hEntity];

		m_pEntities[hEntity] = NULL;

		if (m_pEntityList == ent)
			m_pEntityList = ent->m_next;

		if (ent->m_prev)
			ent->m_prev->m_next = ent->m_next;
		if (ent->m_next)
			ent->m_next->m_prev = ent->m_prev;	

		for (i = 0; i < ent->m_fxShader->numStages; i++)
		{
			if (ent->m_fx[i].particle != -1)
			{
				g_particleEntityManager.RemoveParticle(ent->m_fx[i].particle, false);
				ent->m_fx[i].particle = -1;
			}

			if (ent->m_fx[i].model)
			{
				ent->m_fx[i].model->RemoveModel();
				SAFE_DELETE(ent->m_fx[i].model);
			}

			if (ent->m_fx[i].sound)
			{
				if (ent->m_fx[i].sound != (XSound *)0xFFFFFFFF)
					ent->m_fx[i].sound->Destroy();
				ent->m_fx[i].sound = NULL;
			}
		}
		SAFE_DELETE(ent);

		m_numEntities--;		
	}
}

void CFxEntityManager::ResetFx(int hEntity, const char *replace)
{
	CFxEntity		*ent;
	fxShader_t		*newshader = NULL;
	int				i;

	if (hEntity == -1)
		return;

	if (m_pEntities[hEntity])
	{
		ent = m_pEntities[hEntity];

		if (replace)
		{
			newshader = g_fxShaderManager.FindFxShader(replace);
			if (!newshader)
				return;
		}

#ifdef _TOOL
        if (ent->m_fxShader->nDeleteState != -1)
            ent->m_fxShader->numStages++;
#endif

		for (i = 0; i < ent->m_fxShader->numStages; i++)
		{
			if (ent->m_fx[i].particle != -1)
			{
				g_particleEntityManager.RemoveParticle(ent->m_fx[i].particle, false);
				ent->m_fx[i].particle = -1;
			}

			if (ent->m_fx[i].model)
			{
				ent->m_fx[i].model->RemoveModel();
				SAFE_DELETE(ent->m_fx[i].model);
			}

			if (ent->m_fx[i].sound)
			{
				if (ent->m_fx[i].sound != (XSound *)0xFFFFFFFF)
					ent->m_fx[i].sound->Destroy();
				ent->m_fx[i].sound = NULL;
			}
		}

#ifdef _TOOL
        if (ent->m_fxShader->nDeleteState != -1)
        {
            ent->m_fxShader->numStages--;
            ent->m_fxShader->nDeleteState = -1;
        }
#endif

		// FX 쉐이더 교체
		if (newshader)
		{			
			ent->m_fxShader = newshader;
		}

		ent->m_remove = 0;
		ent->m_time = 0;

		for (i=0; i < ent->m_fxShader->numStages; i++)
		{
			ent->m_fx[i].particle = -1;
			ent->m_fx[i].model = NULL;
			ent->m_fx[i].sound = NULL;
			ent->m_fx[i].cycle = 0;
			ent->m_fx[i].alive = false;
			ent->m_fx[i].generated = false;
		}
	}
}

bool CFxEntityManager::IsFx(int handle_)
{
   if (GetEntityByHandle(handle_))
       return true;

   return false;
}

void CFxEntityManager::Init()
{
	g_fxShaderManager.Init();
}

void CFxEntityManager::Shutdown()
{
	CFxEntity *ent, *next;

	for (ent = m_pEntityList; ent; ent = next)
	{
		next = ent->m_next;
		RemoveFx(ent->m_hEntity);
	}

	g_fxShaderManager.Shutdown();
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////

void CFxBundle::AddFx(const char *name, D3DXVECTOR3 &position)
{
	CFxEntity	*ent;
	int			ident;
	int			letter;
	int			len;
	int			i;

	if (m_numEntities >= sizeof(m_hEntities) / sizeof(int))
		return;

	// FX 이름 + 오프셋 = 식별넘버 (뭔가 꽁수;)
	ident = 0;
	len = strlen(name);
	for (i=0; i < len; i++)
	{
		letter = tolower(name[i]);
		ident += letter * (119+i);
	}
	ident = ident * 100 + (int)(position.x * 256 + position.y * 128 + position.z);

	for (i = 0; i < sizeof(m_hEntities) / sizeof(int); i++)
	{
		if (ident == m_ident[i])
		{
			ent = g_fxEntityManager.GetEntityByHandle(m_hEntities[i]);
			if (!ent)
				m_hEntities[i] = g_fxEntityManager.AddFx(name, position);
			return;
		}
	}

	m_ident[m_numEntities] = ident;
	m_hEntities[m_numEntities] = g_fxEntityManager.AddFx(name, position);
	m_numEntities++;
}

int CFxBundle::AddFxToTarget(const char *name, DWORD targetID)
{
	CFxEntity	*ent;
	int			ident;
	int			letter;
	int			len;
	int			i;

	if (m_numEntities >= sizeof(m_hEntities) / sizeof(int))
		return -1;

	// 스프라이트이름 + 이펙트본 + 오프셋 = 식별넘버 (뭔가 꽁수;)
	ident = 0;
	len = strlen(name);
	for (i=0; i < len; i++)
	{
		letter = tolower(name[i]);
		ident += letter * (119+i);
	}
	ident = ident * 100 + targetID;

	for (i = 0; i < m_numEntities; i++)
	{
		if (ident == m_ident[i])
		{
			ent = g_fxEntityManager.GetEntityByHandle(m_hEntities[i]);

			if (!ent)
				m_hEntities[i] = g_fxEntityManager.AddFxToTarget(name, targetID);

			return m_hEntities[i];
		}
	}

	m_ident[m_numEntities] = ident;
	m_hEntities[m_numEntities] = g_fxEntityManager.AddFxToTarget(name, targetID);
	m_numEntities++;

    return m_hEntities[m_numEntities - 1];
}

void CFxBundle::RemoveAll()
{
	int i;

	for (i = 0; i < m_numEntities; i++)
		g_fxEntityManager.RemoveFx(m_hEntities[i]);	
	m_numEntities = 0;
}