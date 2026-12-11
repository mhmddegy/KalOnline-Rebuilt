#include "StdAfx.h"
#include "effect_sprite.h"
#include "../Shader.h"
#include "../../main.h"
#include "../../XSystem.h"
#include "../../GameData/GameUser.h"
#include "../../kgamesys.h"
#include "../../kgamesysex.h"
#include "../../utility.h"
#include "../../d3dfont.h"

#define MAX_PARTICLE_VERTS		(VB_SIZE / sizeof(prtVert_t))

#define DEFAULT_CULL_DISTANCE	1024

// 파티클 버텍스 구조체
typedef struct prtVert_s {
	D3DXVECTOR3				xyz;
	DWORD					color;
	D3DXVECTOR2				st; 
} prtVert_t;


CParticleShaderManager		g_particleShaderManager;

static prtShader_t			g_curParticleShader;
static int					g_visibleFrameCount = 0;

CParticleShaderManager::CParticleShaderManager()
{
	m_testParticleShader = NULL;
}

int CParticleShaderManager::ScriptHash_Key(const char *name)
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

prtScript_t *CParticleShaderManager::ScriptHash_Find(const char *name)
{
	prtScript_t	*script;
	int			hash;

	hash = ScriptHash_Key(name);
	for (script = m_scriptHash[hash]; script; script = script->nextHash)
	{
		if (!stricmp(name, script->name))
			return script;
	}

	return NULL;
}

void CParticleShaderManager::ScriptHash_Add(const char *name, prtScript_t *script)
{
	int	hash;

	hash = ScriptHash_Key(name);

	strcpy(script->name, name);
	script->nextHash = m_scriptHash[hash];
	m_scriptHash[hash] = script;
}

void CParticleShaderManager::ScriptHash_Remove(const char *name)
{
	prtScript_t	**prev, *cur;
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

int CParticleShaderManager::ShaderHash_Key(const char *name)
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

prtShader_t *CParticleShaderManager::ShaderHash_Find(const char *name)
{
	prtShader_t	*shader;
	int	hash;

	hash = ShaderHash_Key(name);
	for (shader = m_particleShaderHash[hash]; shader; shader=shader->nextHash)
	{
		if (!stricmp(shader->name, name))
			return shader;
	}

	return NULL;
}

void CParticleShaderManager::ShaderHash_Add(prtShader_t *shader)
{
	int	hash;

	hash = ShaderHash_Key(shader->name);

	shader->nextHash = m_particleShaderHash[hash];
	m_particleShaderHash[hash] = shader;
}

void CParticleShaderManager::ShaderHash_Remove(prtShader_t *shader)
{
	prtShader_t	**prev, *cur;
	int			hash;

	hash = ShaderHash_Key(shader->name);

	prev = &m_particleShaderHash[hash];

	for (cur = m_particleShaderHash[hash]; cur; cur = cur->nextHash)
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
	if (strcmp(token, "("))		// string1 identical to string2 ==> "0 "
	{
		TRACE("missing parenthesis in particle shader '%s'\n", g_curParticleShader.name);
		return false;
	}

	for (i=0; i < num_component; i++)
	{
		token = ParseEx(data_p, false);
		if (!token[0])
		{
			TRACE("missing element in particle shader '%s'\n", g_curParticleShader.name);
			return false;
		}

		*out++ = (float)atof(token);
	}

	token = ParseEx(data_p, false);
	if (strcmp(token, ")"))
	{
		TRACE("missing parenthesis in particle shader '%s'\n", g_curParticleShader.name);
		return false;
	}

	return true;
}

static bool ParseStage(prtShaderStage_t *stage, char **data_p)
{
	char	*token;

	memset(stage, 0, sizeof(prtShaderStage_t));
	stage->directionValue[0] = 30.f;
	stage->directionValue[1] = 0.f;
	stage->directionValue[2] = 1.f;
	stage->directionValue[3] = 0.f;
	stage->orientation = ORIENTATION_VIEW;	
	stage->count = 10;
	stage->bunching = 1.f;
	stage->numFrames = 1;
	stage->animFps = 8;
	stage->trailTime = 1.0f;
	stage->aspect.start = 1.f;
	stage->aspect.end = 1.f;
	stage->aspect.func = ENVELOPE_LINEAR;
	stage->size.start = 1.f;
	stage->size.end = 1.f;
	stage->size.func = ENVELOPE_LINEAR;
	
	
	stage->fade = 0.5f;
	stage->fade = 0.5f;

	stage->show = true;

	// 에미터 박스의 회전 값
	stage->fRotation_X = 0.0f;
	stage->fRotation_Y = 0.0f;
	stage->fRotation_Z = 0.0f;

	stage->timecheck = false;


	while (*data_p)
	{
		token = ParseEx(data_p, true);

		if (!token[0])
		{
			TRACE("no concluding '}' in particle shader %s\n", g_curParticleShader.name);
			return false;
		}
		else if (token[0] == '}')
		{
			break;
		}
		else if (!stricmp(token, "shader") || !stricmp(token, "shaderFunc"))
		{
			token = ParseEx(data_p, false);
			if (!stricmp(token, "bumpenvmap"))
			{
				stage->shaderFunc = SHADERFUNC_BUMPENVMAP;
				ParseParenthesesElements(data_p, 3, (float *)stage->shaderFuncValue);
			}
			else if (!stricmp(token, "heathaze"))
			{
				stage->shaderFunc = SHADERFUNC_HEATHAZE;
				ParseParenthesesElements(data_p, 3, (float *)stage->shaderFuncValue);
			}
			else
			{
				TRACE("missing parameters for shader in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if( !stricmp( token, "sub_attached" ) )
		{
			stage->attached = true;
		}
		else if (!stricmp(token, "texture"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				strcpy(stage->textureName, token);
			}
			else
			{
				TRACE("missing parameters for texture in particle shader '%s'", g_curParticleShader.name);
			}
		}		
		else if (!stricmp(token, "animTexture"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->numFrames = atoi(token);
				token = ParseEx(data_p, false);
				if (token)
				{
					stage->animFps = atoi(token);
					token = ParseEx(data_p, false);
					if (token)
					{
						strcpy(stage->textureName, token);						
					}
					else
					{
						TRACE("missing parameters for animTexture in particle shader '%s'", g_curParticleShader.name);
					}
				}
				else
				{
					TRACE("missing parameters for animTexture in particle shader '%s'", g_curParticleShader.name);
				}				
			}
			else
			{
				TRACE("missing parameters for animTexture in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "blendFunc") || !stricmp(token, "blend"))
		{
			token = ParseEx(data_p, false);
			if (!stricmp(token, "blend"))
			{
				stage->blendFunc = BLENDFUNC_BLEND;
			}
			else if (!stricmp(token, "add"))
			{
				stage->blendFunc = BLENDFUNC_ADD;
			}
			else if (!stricmp(token, "addblend"))
			{
				stage->blendFunc = BLENDFUNC_ADDBLEND;
			}
			else if (!stricmp(token, "modulate"))
			{
				stage->blendFunc = BLENDFUNC_MODULATE;
			}
			else if (!stricmp(token, "modulate2x"))
			{
				stage->blendFunc = BLENDFUNC_MODULATE2X;
			}
			else
			{
				TRACE("missing parameters for blendFunc in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "alphaFunc") || !stricmp(token, "alpha"))
		{
			token = ParseEx(data_p, false);
			if (!stricmp(token, "gt0"))
			{
				stage->alphaFunc = ALPHAFUNC_GT0;
			}
			else if (!stricmp(token, "lt128"))
			{
				stage->alphaFunc = ALPHAFUNC_LT128;
			}
			else if (!stricmp(token, "ge128"))
			{
				stage->alphaFunc = ALPHAFUNC_GE128;
			}
			else
			{
				TRACE("missing parameters for alphaFunc in particle shader '%s'", g_curParticleShader.name);
			}
		}		
		else if (!stricmp(token, "time"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->time = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for time in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "deadTime"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->deadTime = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for deadTime in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "timeOffset"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->timeOffset = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for timeOffset in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "count"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->count = atoi(token);
			}
			else
			{
				TRACE("missing parameters for count in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "bunching"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->bunching = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for bunching in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "cycles"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->cycles = atoi(token);
			}
			else
			{
				TRACE("missing parameters for cycles in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "trails"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->trails = atoi(token);
			}
			else
			{
				TRACE("missing parameters for trails in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "trailTime"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->trailTime = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for trailTime in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "customPath"))
		{
			token = ParseEx(data_p, false);
			if (!stricmp(token, "cone"))
			{
				stage->customPath = CUSTOM_PATH_CONE;
				ParseParenthesesElements(data_p, 3, (float *)stage->customPathValue);
			}
			else if (!stricmp(token, "spherical"))
			{
				stage->customPath = CUSTOM_PATH_SPHERICAL;
				ParseParenthesesElements(data_p, 3, (float *)stage->customPathValue);
			}
			else if (!stricmp(token, "files"))
			{
				stage->customPath = CUSTOM_PATH_FILES;
				ParseParenthesesElements(data_p, 3, (float *)stage->customPathValue);
			}
			else if (!stricmp(token, "helix"))
			{
				stage->customPath = CUSTOM_PATH_HELIX;
				ParseParenthesesElements(data_p, 5, (float *)stage->customPathValue);
			}		
			else
			{
				TRACE("unknown custom path %s in particle shader '%s'", token, g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "distribution"))
		{
			token = ParseEx(data_p, false);
			if (!stricmp(token, "box"))
			{
				stage->distribution = DISTRIBUTION_BOX;
				ParseParenthesesElements(data_p, 3, (float *)stage->distributionValue);				
			}
			else if (!stricmp(token, "sphere"))
			{
				stage->distribution = DISTRIBUTION_SPHERE;
				ParseParenthesesElements(data_p, 4, (float *)stage->distributionValue);				
			}
			else if (!stricmp(token, "cylinder"))
			{
				stage->distribution = DISTRIBUTION_CYLINDER;
				ParseParenthesesElements(data_p, 4, (float *)stage->distributionValue);
			}
			else
			{
				TRACE("missing parameters for distribution in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "direction"))
		{
			token = ParseEx(data_p, false);
			if (!stricmp(token, "cone"))
			{
				stage->direction = DIRECTION_CONE;
				ParseParenthesesElements(data_p, 4, (float *)stage->directionValue);
			}
			else if (!stricmp(token, "outward"))
			{
				stage->direction = DIRECTION_OUTWARD;
				ParseParenthesesElements(data_p, 4, (float *)stage->directionValue);				
			}
			else
			{
				TRACE("missing parameters for direction in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "initialAngle"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->initialAngle = (float)atof(token);
				stage->hasInitialAngle = true;
			}
			else
			{
				TRACE("missing parameters for initialAngle in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "trace"))
		{
			stage->trace = true;
		}
		else if (!stricmp(token, "offset"))
		{
			ParseParenthesesElements(data_p, 3, (float *)stage->offset);
		}
		else if (!stricmp(token, "orientation"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				if (!stricmp(token, "view"))
					stage->orientation = ORIENTATION_VIEW;
				else if (!stricmp(token, "viewy"))
					stage->orientation = ORIENTATION_VIEW_Y;
				else if (!stricmp(token, "aimed"))
					stage->orientation = ORIENTATION_AIMED;
				else if (!stricmp(token, "aimedY"))
					stage->orientation = ORIENTATION_AIMED_Y;
				else if (!stricmp(token, "x"))
					stage->orientation = ORIENTATION_X;
				else if (!stricmp(token, "y"))
					stage->orientation = ORIENTATION_Y;
				else if (!stricmp(token, "z"))
					stage->orientation = ORIENTATION_Z;
			}
			else
			{
				TRACE("missing parameters for orientation in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "color"))
		{
			ParseParenthesesElements(data_p, 4, (float *)stage->color);
		}
		else if (!stricmp(token, "fadeColor"))
		{			
			ParseParenthesesElements(data_p, 4, (float *)stage->fadeColor);
		}
		else if (!stricmp(token, "fade"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->fade = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for fade in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "speed"))
		{			
			stage->speed.func = ENVELOPE_LINEAR;			
			stage->speed.scale = 1.0f;
			ParseParenthesesElements(data_p, 2, (float *)&stage->speed);
		}
		else if (!stricmp(token, "rotation"))
		{
			stage->rotation.func = ENVELOPE_LINEAR;
			stage->rotation.scale = 1.0f;
			ParseParenthesesElements(data_p, 2, (float *)&stage->rotation);
		}		
		else if (!stricmp(token, "size"))
		{
			stage->size.func = ENVELOPE_LINEAR;
			stage->size.scale = 1.0f;
			ParseParenthesesElements(data_p, 2, (float *)&stage->size);
		}	
		else if (!stricmp(token, "aspect"))
		{
			stage->aspect.func = ENVELOPE_LINEAR;
			stage->aspect.scale = 1.0f;
			ParseParenthesesElements(data_p, 2, (float *)&stage->aspect);
		}
		else if (!stricmp(token, "gravity"))
		{
			token = ParseEx(data_p, false);
			if (token)
			{
				stage->gravity = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for gravity in particle shader '%s'", g_curParticleShader.name);
			}
		}

		else
		{
			TRACE("ParseStage: invalid token '%s'\n", token);
			SkipRestOfLine(data_p);
		}		
	}

	return true;
}

bool CParticleShaderManager::IsExistParticleName(const char *name)
{
	if (ShaderHash_Find(name) || ScriptHash_Find(name))
		return true;

	return false;
}

void CParticleShaderManager::DeleteParticleShader(prtShader_t *shader)
{
	char filename[256];
	int handle;
	int i;

	if (!shader)
		return;

	strcpy(filename, shader->filename);
	
	ShaderHash_Remove(shader);
	ScriptHash_Remove(shader->name);

	for (i=0; i < shader->numStages; i++)
		SAFE_RELEASE(shader->stages[i].texture);
	
	handle = shader->handle;
	free(m_particleShaders[handle]);
	m_particleShaders[handle] = NULL;

	WriteParticleShader(filename);
}

prtShader_t *CParticleShaderManager::NewParticleShader(const char *name, const char *filename)
{
	prtScript_t *script;

	memset(&g_curParticleShader, 0, sizeof(g_curParticleShader));
	strcpy(g_curParticleShader.filename, filename);
	strcpy(g_curParticleShader.name, name);
	g_curParticleShader.depthHack = 1.f;
	g_curParticleShader.cullDistance = 768.0f;
	g_curParticleShader.numStages = 0;
	g_curParticleShader.v_Viewvalue = D3DXVECTOR3(0, 0, 0);

	script = (prtScript_t *)malloc(sizeof(prtScript_t));
	strcpy(script->filename, filename);
	strcpy(script->name, name);
	script->ptr = NULL;
	ScriptHash_Add(name, script);

	return GenerateParticleShader();
}

void CParticleShaderManager::RenameParticleShader(const char *name, const char *newname)
{
	prtShader_t *shader;
	prtScript_t *script;

	if (!newname || !newname[0])
		return;

	script = ScriptHash_Find(name);
	ScriptHash_Remove(name);
	ScriptHash_Add(newname, script);

	shader = ShaderHash_Find(name);
	ShaderHash_Remove(shader);
	strcpy(shader->name, newname);
	ShaderHash_Add(shader);

	WriteParticleShader(shader->filename);
}

void CParticleShaderManager::AddStage(prtShader_t *shader)
{
	prtShaderStage_t *stage;

	if (shader->numStages == MAX_PARTICLE_SHADER_STAGES)
	{
		TRACE("MAX_PARTICLE_SHADER_STAGES");
		return;
	}

	stage = &shader->stages[shader->numStages];
	shader->numStages++;

	memset(stage, 0, sizeof(prtShaderStage_t));
	
	strcpy(stage->textureName, "notexture");	
	stage->show = true;
	stage->count = 10;
	stage->animFps = 8;
	stage->color = D3DXVECTOR4(1.f, 1.f, 1.f, 1.f);
	stage->fadeColor = D3DXVECTOR4(1.f, 1.f, 1.f, 0.f);

	stage->directionValue[0] = 30.f;
	stage->directionValue[1] = 0.f;
	stage->directionValue[2] = 1.f;
	stage->directionValue[3] = 0.f;
	stage->trailTime = 1.0f;
	stage->time = 1.5f;
	stage->size.start = 1.f;
	stage->size.end = 1.f;
	stage->size.scale = 1.f;
	stage->size.func = ENVELOPE_LINEAR;
	stage->speed.start = 50.f;
	stage->speed.end = 0.f;
	stage->speed.scale = 1.f;
	stage->speed.func = ENVELOPE_LINEAR;
	stage->aspect.start = 1.f;
	stage->aspect.end = 1.f;
	stage->aspect.scale = 1.f;
	stage->aspect.func = ENVELOPE_LINEAR;
	stage->bunching = 1.f;
	stage->numFrames = 1;
	
	stage->fade = 0.5f;
	stage->fade = 0.5f;

	// 에미터 박스의 회전값
	stage->fRotation_X = 0.0f;
	stage->fRotation_Y = 0.0f;
	stage->fRotation_Z = 0.0f;

}

void CParticleShaderManager::DeleteStage(prtShader_t *shader, int stage)
{
	if (stage >= shader->numStages)
	{
		ASSERT(0);
		return;
	}

	SAFE_RELEASE(shader->stages[stage].texture);

	if (stage == shader->numStages - 1)
	{
		memset(&shader->stages[stage], 0, sizeof(prtShaderStage_t));
		shader->numStages--;
	}
	else
	{
		memmove(&shader->stages[stage], &shader->stages[stage+1], sizeof(prtShaderStage_t) * (shader->numStages-1 - stage));
		shader->numStages--;
	}
}

void CParticleShaderManager::ChangeStage(prtShader_t *shader, int stage, bool bstate)
{

	AddStage(shader);

	if (stage >= shader->numStages || stage == 0)
	{
		ASSERT(0);
		return;
	}


	if( bstate)		// bstate == true 
	{		
		memcpy(&shader->stages[shader->numStages-1], &shader->stages[stage-1], sizeof(prtShaderStage_t));
		memcpy(&shader->stages[stage-1], &shader->stages[stage], sizeof(prtShaderStage_t));
		memcpy(&shader->stages[stage], &shader->stages[shader->numStages-1], sizeof(prtShaderStage_t));		
	}
	else
	{
		memcpy(&shader->stages[shader->numStages-1], &shader->stages[stage+1], sizeof(prtShaderStage_t));
		memcpy(&shader->stages[stage+1], &shader->stages[stage], sizeof(prtShaderStage_t));
		memcpy(&shader->stages[stage], &shader->stages[shader->numStages-1], sizeof(prtShaderStage_t));
	}
	DeleteStage(shader, shader->numStages-1);
}

void CParticleShaderManager::CopyStage(prtShader_t *shader, int stage)
{
	AddStage(shader);
	

	if (stage >= shader->numStages)
	{
		ASSERT(0);
		return;
	}
	memcpy(&shader->stages[shader->numStages-1], &shader->stages[stage], sizeof(prtShaderStage_t));		
}

int CParticleShaderManager::NewParticleShaderHandle()
{
	int i;

	for (i=0; i < MAX_PARTICLE_SHADERS; i++)
		if (!m_particleShaders[i])
			return i;

	TRACE("NewParticleShaderHandle: not enough particle shader handle");
	ASSERT(0);

	return -1;
}

prtShader_t *CParticleShaderManager::GenerateParticleShader()
{
	prtShader_t	*shader;
	int handle;
	int i;

	handle = NewParticleShaderHandle();
	shader = m_particleShaders[handle] = (prtShader_t *)malloc(sizeof(prtShader_t));
	memset(shader, 0, sizeof(prtShader_t));
	shader->handle = handle;
	strcpy(shader->name, g_curParticleShader.name);
	strcpy(shader->filename, g_curParticleShader.filename);
	shader->depthHack = g_curParticleShader.depthHack;
	shader->cullDistance = g_curParticleShader.cullDistance;
	shader->attached = g_curParticleShader.attached;
	shader->numStages = g_curParticleShader.numStages;
	shader->v_Viewvalue = g_curParticleShader.v_Viewvalue;

	for (i = 0; i < shader->numStages; i++)
	{
		//shader->stages[i] = (prtShaderStage_t *)malloc(sizeof(prtShaderStage_t));
		memcpy(&shader->stages[i], &g_curParticleShader.stages[i], sizeof(prtShaderStage_t));		
	}

	ShaderHash_Add(shader);

	return shader;
}

prtShader_t *CParticleShaderManager::FindParticleShader(const char *name)
{
	prtShader_t *shader;
	prtScript_t	*script;
	char		*data_p;
	char		*token;

	shader = ShaderHash_Find(name);
	if (shader)
		return shader;

	script = ScriptHash_Find(name);
	if (!script)
		return NULL;

	// set default particle shader value
	memset(&g_curParticleShader, 0, sizeof(g_curParticleShader));
	strcpy(g_curParticleShader.name, name);	
	strcpy(g_curParticleShader.filename, script->filename);
	g_curParticleShader.depthHack = 1.f;
	g_curParticleShader.cullDistance = DEFAULT_CULL_DISTANCE;
	g_curParticleShader.v_Viewvalue = D3DXVECTOR3(0, 0, 0);
	
	data_p = script->ptr;
	
	token = ParseEx(&data_p, true);
	if (token[0] != '{')
	{
		TRACE("expecting '{', found '%s' instead in particle shader '%s'\n", token, g_curParticleShader.name);
		return NULL;
	}

	while (*data_p)
	{
		token = ParseEx(&data_p, true);

		if (!token[0])
		{
			TRACE("no concluding '}' in particle shader %s\n", g_curParticleShader.name);
			break;
		}
		else if (token[0] == '}')
		{
			break;
		}
		else if (token[0] == '{')
		{
			// new stage
			if (!ParseStage(&g_curParticleShader.stages[g_curParticleShader.numStages++], &data_p))
				break;
		}
		else if (!stricmp(token, "depthHack"))
		{
			token = ParseEx(&data_p, false);
			if (token)
			{
				g_curParticleShader.depthHack = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for depthHack in particle shader '%s'", g_curParticleShader.name);
			}
		}
		else if (!stricmp(token, "cullDistance"))
		{
			token = ParseEx(&data_p, false);
			if (token)
			{
				g_curParticleShader.cullDistance = (float)atof(token);
			}
			else
			{
				TRACE("missing parameters for cullDistance in particle shader '%s'", g_curParticleShader.name);
			}
		}

#if	defined(_DEBUG) && !defined(_SOCKET_TEST)
		else if (!stricmp(token, "View_Value"))
		{			
			ParseParenthesesElements(&data_p, 3, g_curParticleShader.v_Viewvalue);
		}
#endif 
		else if (!stricmp(token, "attached"))
		{
			g_curParticleShader.attached = true;
		}

	}

	return GenerateParticleShader();
}

static const char *GetBlendFuncString(int blendFunc)
{
	switch (blendFunc)
	{
		case BLENDFUNC_BLEND:
			return "blend";
		case BLENDFUNC_ADD:
			return "add";
		case BLENDFUNC_ADDBLEND:
			return "addblend";
		case BLENDFUNC_MODULATE:
			return "modulate";
		case BLENDFUNC_MODULATE2X:
			return "modulate2x";
	}

	assert(0);
	return "";
}

static const char *GetAlphaFuncString(int alphaFunc)
{
	switch (alphaFunc)
	{
		case ALPHAFUNC_GT0:
			return "gt0";
		case ALPHAFUNC_GE128:
			return "ge128";
		case ALPHAFUNC_LT128:
			return "lt128";
	}

	assert(0);
	return "";
}

static const char *GetShaderFuncString(int shaderFunc)
{
	switch (shaderFunc)
	{
		case SHADERFUNC_BUMPENVMAP:
			return "bumpenvmap";
		case SHADERFUNC_HEATHAZE:
			return "heathaze";
	}

	assert(0);
	return "";
}

static const char *GetOrientationString(int orientation)
{
	switch (orientation)
	{
		case ORIENTATION_VIEW:
			return "view";
		case ORIENTATION_VIEW_Y:
			return "viewy";
		case ORIENTATION_AIMED:
			return "aimed";
		case ORIENTATION_AIMED_Y:
			return "aimedy";
		case ORIENTATION_X:
			return "x";
		case ORIENTATION_Y:
			return "y";
		case ORIENTATION_Z:
			return "z";
	}

	assert(0);
	return "";
}

static const char *GetDistributionString(int distribution)
{
	switch (distribution)
	{
		case DISTRIBUTION_BOX:
			return "box";
		case DISTRIBUTION_SPHERE:
			return "sphere";
		case DISTRIBUTION_CYLINDER:
			return "cylinder";
	}

	assert(0);
	return "";
}

static const char *GetDirectionString(int direction)
{
	switch (direction)
	{
		case DIRECTION_CONE:
			return "cone";
		case DIRECTION_OUTWARD:
			return "outward";	
	}

	assert(0);
	return "";
}

static const char *GetCustomPathString(int customPath)
{
	switch (customPath)
	{
		case CUSTOM_PATH_STANDARD:
			return "standard";
		case CUSTOM_PATH_CONE:
			return "cone";
		case CUSTOM_PATH_SPHERICAL:
			return "spherical";
		case CUSTOM_PATH_FILES:
			return "files";
		case CUSTOM_PATH_HELIX:
			return "helix";		
	}

	assert(0);
	return "";
}

void CParticleShaderManager::WriteParticleShader(const char *shaderfilename, const char *savefilename)
{
	char				filename[64];
	prtShader_t			*shader;
	prtShaderStage_t	*stage;
	prtScript_t			*s;
	FILE				*fp;
	int					i, j;
	
	if (!savefilename)
		sprintf(filename, "%s%s", PARTICLE_EDIT_PATH, shaderfilename);
	else
		sprintf(filename, "%s", savefilename);

	fp = fopen(filename, "wb");
	ASSERT(fp);

	for (i = 0; i < SCRIPTHASH_SIZE; i++)
	{
		for (s = m_scriptHash[i]; s; s = s->nextHash)
		{
			// 같은 파일이름의 파티클 쉐이더만 모아서 저장
			if (strcmp(s->filename, shaderfilename))
				continue;

			shader = FindParticleShader(s->name);
				
			fprintf(fp, "\n\"%s\"\n", shader->name);
			fprintf(fp, "{\n");

			if (shader->depthHack != 1.f)
				fprintf(fp, "\tdepthHack\t%f\n", shader->depthHack);


			if (shader->attached)
				fprintf(fp, "\tattached\n");
			
			if (shader->cullDistance != DEFAULT_CULL_DISTANCE)
				fprintf(fp, "\tcullDistance\t%f\n", shader->cullDistance);
			if(!( shader->v_Viewvalue.x == 0 && shader->v_Viewvalue.y ==0 && shader->v_Viewvalue.z ==0))
				fprintf(fp, "\tView_Value		( %f %f %f )\n", shader->v_Viewvalue.x, shader->v_Viewvalue.y, shader->v_Viewvalue.z);

			for (j=0; j < shader->numStages; j++)
			{
				stage = &shader->stages[j];

				fprintf(fp, "\t{\n");

				if (stage->shaderFunc)
				{
					fprintf(fp, "\t\tshaderFunc	%s ", GetShaderFuncString(stage->shaderFunc));
					if (stage->shaderFunc == SHADERFUNC_BUMPENVMAP)
						fprintf(fp, "( %f %f %f )\n", stage->shaderFuncValue[0], stage->shaderFuncValue[1], stage->shaderFuncValue[2]);
					else if (stage->shaderFunc == SHADERFUNC_HEATHAZE)
						fprintf(fp, "( %f %f %f )\n", stage->shaderFuncValue[0], stage->shaderFuncValue[1], stage->shaderFuncValue[2]);
				}

				if( stage->attached )
					fprintf( fp, "\t\tsub_attached\n" );

				if (stage->numFrames > 1)
					fprintf(fp, "\t\tanimTexture	%d %d \"%s\"\n", stage->numFrames, stage->animFps, stage->textureName);
				else
					fprintf(fp, "\t\ttexture		\"%s\"\n", stage->textureName);
					
				if (stage->blendFunc)
					fprintf(fp, "\t\tblendFunc	%s\n", GetBlendFuncString(stage->blendFunc));
				
				if (stage->alphaFunc)
					fprintf(fp, "\t\talphaFunc	%s\n", GetAlphaFuncString(stage->alphaFunc));
				
				if (stage->trace)
					fprintf(fp, "\t\ttrace\n");
				
				fprintf(fp, "\t\ttime			%f\n", stage->time);
				fprintf(fp, "\t\tdeadTime		%f\n", stage->deadTime);
				fprintf(fp, "\t\ttimeOffset		%f\n", stage->timeOffset);
				fprintf(fp, "\t\tcount			%d\n", stage->count);
				fprintf(fp, "\t\tcycles			%d\n", stage->cycles);
				fprintf(fp, "\t\tbunching		%f\n", stage->bunching);
                fprintf(fp, "\t\tcolor			( %f %f %f %f )\n", stage->color.x, stage->color.y, stage->color.z, stage->color.w);
				fprintf(fp, "\t\tfadeColor		( %f %f %f %f )\n", stage->fadeColor.x, stage->fadeColor.y, stage->fadeColor.z, stage->fadeColor.w);
				fprintf(fp, "\t\tfade			%f\n", stage->fade);



				if (stage->hasInitialAngle)
					fprintf(fp, "\t\tinitialAngle	%f\n", stage->initialAngle);
				
				fprintf(fp, "\t\toffset			( %f %f %f )\n", stage->offset.x, stage->offset.y, stage->offset.z);
				fprintf(fp, "\t\tgravity		%f\n", stage->gravity);

				fprintf(fp, "\t\ttrails	%d\n", stage->trails);
				fprintf(fp, "\t\ttrailTime	%f\n", stage->trailTime);

				fprintf(fp, "\t\tdistribution	%s ", GetDistributionString(stage->distribution));
				if (stage->distribution == DISTRIBUTION_BOX)
				{
					fprintf(fp, "( %f %f %f )\n", stage->distributionValue[0], stage->distributionValue[1], stage->distributionValue[2]);

					fprintf( fp, "\t\tboxrotation	rotation " );
					fprintf( fp, "( %f %f %f )\n", stage->fRotation_X, stage->fRotation_Y, stage->fRotation_Z );
				}
				else if (stage->distribution == DISTRIBUTION_SPHERE || stage->distribution == DISTRIBUTION_CYLINDER)
				{
					fprintf(fp, "( %f %f %f %f )\n", stage->distributionValue[0], stage->distributionValue[1], stage->distributionValue[2], stage->distributionValue[3]);
				}

				if( stage->nBoxBoneIndex )
				{
					fprintf( fp, "\t\tboxboneindex	%d\n", stage->nBoxBoneIndex );
				}
				
				fprintf(fp, "\t\tdirection	%s	( %f %f %f %f )\n", GetDirectionString(stage->direction), stage->directionValue[0], stage->directionValue[1], stage->directionValue[2], stage->directionValue[3]);
				fprintf(fp, "\t\torientation	%s\n", GetOrientationString(stage->orientation));
				fprintf(fp, "\t\tspeed			( %f %f )\n", stage->speed.start, stage->speed.end/*, stage->speed.scale, stage->speed.func*/);
				fprintf(fp, "\t\trotation		( %f %f )\n", stage->rotation.start, stage->rotation.end/*, stage->rotation.scale, stage->rotation.func*/);
				fprintf(fp, "\t\tsize			( %f %f )\n", stage->size.start, stage->size.end/*, stage->size.scale, stage->size.func*/);
				fprintf(fp, "\t\taspect			( %f %f )\n", stage->aspect.start, stage->aspect.end/*, stage->aspect.scale, stage->aspect.func*/);

				if (stage->customPath != CUSTOM_PATH_STANDARD)
				{
					fprintf(fp, "\t\tcustomPath		%s ", GetCustomPathString(stage->customPath));
					if (stage->customPath == CUSTOM_PATH_CONE)
						fprintf(fp, "( %f %f %f )\n", stage->customPathValue[0], stage->customPathValue[1], stage->customPathValue[2]);
					else if (stage->customPath == CUSTOM_PATH_SPHERICAL || stage->customPath == CUSTOM_PATH_FILES)
						fprintf(fp, "( %f %f %f )\n", stage->customPathValue[0], stage->customPathValue[1], stage->customPathValue[2]);
					else if (stage->customPath == CUSTOM_PATH_HELIX)
						fprintf(fp, "( %f %f %f %f %f )\n", stage->customPathValue[0], stage->customPathValue[1], stage->customPathValue[2], stage->customPathValue[3], stage->customPathValue[4]);
				}
				
				fprintf(fp, "\t}\n");
			}
			fprintf(fp, "}\n");
		}		
	}

	fclose(fp);	
}

void CParticleShaderManager::WriteAllParticleShaders()
{
	prtScript_t					*s;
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
				WriteParticleShader(s->filename);
			}
		}
	}
}

int CParticleShaderManager::GetParticleNameList(char *buffer, int bufferSize)
{
	prtScript_t *script;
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
				TRACE("CParticleShaderManager::GetParticleNameList: full bufferSize\n");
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

void CParticleShaderManager::Init()
{	
	char		filelist[1024];
	char		*name;
	char		filename[256];
	char		*scripts[256];
	int			size[256];
	int			numfiles;
	bool		bDecode;
	prtScript_t	*script;
	int			totalSize = 0;
	char		*token;
	char		*data_p;
	char		*ptr;
	FILE		*fp;
	int			i;

	m_nSelectStage = 0;									// 이펙트 툴에서 현재 선택 된 스테이지

	memset(m_particleShaders, 0, sizeof(m_particleShaders));
	memset(m_particleShaderHash, 0, sizeof(m_particleShaderHash));


#ifndef _SOCKET_TEST
	numfiles = GetFileList(PARTICLE_EDIT_PATH, ".txt", filelist, sizeof(filelist));
	if (numfiles > 0) // txt 파일이 있으면 디코딩 안함
	{
		bDecode = FALSE;
	}
	else
#endif
	{
		numfiles = GetFileList(PARTICLE_GAME_PATH, ".dat", filelist, sizeof(filelist));
		bDecode = TRUE;
	}

	if (!numfiles)
		TRACE("CParticleShaderManager::Init: no particles\n");

	name = filelist;

	for (i=0; i < numfiles; i++)
	{		
		sprintf(filename, "%s%s", (bDecode ? PARTICLE_GAME_PATH : PARTICLE_EDIT_PATH), name);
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

		script = (prtScript_t *)malloc(sizeof(prtScript_t));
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

void CParticleShaderManager::Shutdown()
{
	int i, j;

	for (i=0; i < MAX_PARTICLE_SHADERS; i++)
	{
		if (m_particleShaders[i])
		{
			for (j=0; j < m_particleShaders[i]->numStages; j++)
			{
				SAFE_RELEASE(m_particleShaders[i]->stages[j].texture);
				//free(m_particleShaders[i]->stages[j]);
			}

			free(m_particleShaders[i]);
		}
	}

	free(m_scripts);
	m_scripts = NULL;

	for (i=0; i < SCRIPTHASH_SIZE; i++)
	{
		prtScript_t *script = m_scriptHash[i];
		while (script)
		{
			prtScript_t *next = script->nextHash;
			free(script);
			script = next;
		}			
		m_particleShaderHash[i] = NULL;
	}

	for (i=0; i < SHADERHASH_SIZE; i++)
	{
		prtShader_t *shader = m_particleShaderHash[i];
		while (shader)
		{
			prtShader_t *next = shader->nextHash;
			free(shader);
			shader = next;
		}
		m_scriptHash[i] = NULL;
	}
}

//------------------------------------------------------------------------------------------------

static float EnvelopeFunc(envelopeFunc_t *envelope, float fraction)
{
	switch (envelope->func)
	{
	case ENVELOPE_LINEAR:
		return envelope->start + (envelope->end - envelope->start) * fraction;
	case ENVELOPE_SIN:
		return envelope->start + envelope->scale * sinf(fraction * D3DX_PI * 2);
	case ENVELOPE_COS:
		return envelope->start + envelope->scale * cosf(fraction * D3DX_PI * 2);
	case ENVELOPE_INVSIN:
		return envelope->start - envelope->scale * sinf(fraction * D3DX_PI * 2);
	case ENVELOPE_INVCOS:
		return envelope->start - envelope->scale * cosf(fraction * D3DX_PI * 2);
	}

	ASSERT(0);
	return 0;
}

void CParticleEntity::Process(float frametime)
{
	prtShaderStage_t	*stage;
	particle_t			*particle;
	prtTrail_t			*trail;
	D3DXVECTOR3			worldPos;
	D3DXVECTOR3			tmp;
	D3DXMATRIXA16		rot;
	float				dist;
	float				cycleTime;
	float				genTimeFrac;
	float				elapsedTime, elapsedTime2;
	float				time;
	float				rotationPerSecond;
	float				fraction, f;	
	float				cur_timeFrac;	
	int					cur_cycles;
	int					detail;
	bool				generate;
	bool				removeNow;
	int					i, j, s;	
	static envelopeFunc_t		envelope_random[512];				// #define MAX_COUNT			512


	memset(envelope_random, 0, sizeof( envelope_random));

	m_time += frametime;

	m_visible = false;

	if (!m_remove && !m_autoRemove)
		removeNow = false;
	else
		removeNow = true;

	D3DXVec3Subtract(&tmp, &XSystem::m_vCamera, (D3DXVECTOR3 *)&m_matWorld._41);
	dist = D3DXVec3Length(&tmp);

	if (dist > m_particleShader->cullDistance)
	{
		m_visible = false;
	}
	else
	{
		m_visible = true;
		detail = 1;
	}
	
	detail = max((1 << KSetting::op.m_nEffect), 1);

	for (s=0; s < m_particleShader->numStages; s++)
	{
		stage = &m_particleShader->stages[s];

		time = m_time - stage->timeOffset;
		if (time < 0)
		{
			removeNow = false;
			continue;
		}

		cycleTime = stage->time + stage->deadTime;
		cur_cycles = (int)(time / cycleTime);
		cur_timeFrac = time - cur_cycles * cycleTime;


		if (stage->cycles && cur_cycles > stage->cycles)
			continue;

		if (m_remove == 1 && time > m_removeTime + cycleTime)
			continue;

		removeNow = false;

		for (i = 0; i < stage->count; i++)
		{
			genTimeFrac = i * stage->time * stage->bunching / stage->count;
			
			elapsedTime = cur_timeFrac - genTimeFrac;
			if (cur_cycles > 0 && elapsedTime < 0)
				elapsedTime += cycleTime;
			
			int numtrails = stage->trails;
			if (stage->orientation == ORIENTATION_AIMED || stage->orientation == ORIENTATION_AIMED_Y)
				numtrails++;
			particle = (particle_t *)((unsigned char *)m_particles[s] + i * (sizeof(particle_t) + sizeof(prtTrail_t) * numtrails));

			if (particle && elapsedTime > 0 && elapsedTime < stage->time)
			{
				generate = !particle->generated;
				
				if (cur_cycles > particle->cycle)
				{					
					if (cur_timeFrac > genTimeFrac)
					{
						if (stage->cycles && cur_cycles >= stage->cycles)
							continue;

						particle->cycle = cur_cycles;
						generate = true;
					}

					if (cur_cycles - particle->cycle > 1)
					{
						particle->cycle = cur_cycles - 1;
						generate = true;
					}
				}
			
				if (m_remove == 1 && genTimeFrac + particle->cycle * cycleTime > m_removeTime)
					continue;

				particle->alive = true;


				if (m_particleShader->attached)						// 체크 되어 있으면 이펙트가 따라 다닌다.
				{
					particle->traceMatrix[0] = m_matWorld;
				}
				else
				{
				}

				// 파티클 생성
				if (generate)
				{

					particle->generated = true;

					particle->traceMatrix[0] = m_matWorld;

					if (stage->trace)
					{
						for (j=0; j < MAX_PARTICLE_TRACE; j++)
							particle->traceMatrix[j] = m_matWorld;
					}

					if (stage->customPath == CUSTOM_PATH_CONE)
					{
						tmp.x = RANDOM_FLOAT(-1.f, 1.f);
						tmp.y = 0.0f;
						tmp.z = RANDOM_FLOAT(-1.f, 1.f);
						D3DXVec3Normalize(&tmp, &tmp);
						D3DXVec3Scale(&particle->initialPosition, &tmp, RANDOM_FLOAT(stage->customPathValue[1], stage->customPathValue[2]));
					}
					else if (stage->customPath == CUSTOM_PATH_SPHERICAL)
					{
						tmp.x = RANDOM_FLOAT(-1.f, 1.f);
						tmp.y = RANDOM_FLOAT(-1.f, 1.f);
						tmp.z = RANDOM_FLOAT(-1.f, 1.f);
						D3DXVec3Normalize(&tmp, &tmp);
						D3DXVec3Scale(&particle->initialPosition, &tmp, RANDOM_FLOAT(0.f, stage->customPathValue[2]));
					}
					else if (stage->customPath == CUSTOM_PATH_FILES)
					{
						tmp.x = RANDOM_FLOAT(-1.f, 1.f);
						tmp.y = RANDOM_FLOAT(-1.f, 1.f);
						tmp.z = RANDOM_FLOAT(-1.f, 1.f);
						D3DXVec3Normalize(&tmp, &tmp);
						D3DXVec3Scale(&particle->initialPosition, &tmp, stage->customPathValue[2]);
					}
					else if (stage->customPath == CUSTOM_PATH_HELIX)
					{
						float as, bs, z;

						particle->initialPosition.x = RANDOM_FLOAT(-stage->customPathValue[2], stage->customPathValue[2]);
						particle->initialPosition.y = RANDOM_FLOAT(-stage->customPathValue[3], stage->customPathValue[3]);

						as = stage->customPathValue[2] * stage->customPathValue[2];
						bs = stage->customPathValue[4] * stage->customPathValue[4];
						if (as > 0)
							z = sqrt((1.f - (particle->initialPosition.x * particle->initialPosition.x / as)) * bs);
						else
							z = stage->customPathValue[4];

						particle->initialPosition.z = z * (RANDOM_FLOAT(-1.f, 1.f) > 0 ? 1 : -1);

						particle->direction.y = RANDOM_FLOAT(-stage->customPathValue[1], stage->customPathValue[1]);
					}					
					else
					{
						if (stage->distribution == DISTRIBUTION_BOX)
						{
							particle->initialPosition.x = RANDOM_FLOAT(-stage->distributionValue[0], stage->distributionValue[0]);
							particle->initialPosition.y = RANDOM_FLOAT(-stage->distributionValue[1], stage->distributionValue[1]);
							particle->initialPosition.z = RANDOM_FLOAT(-stage->distributionValue[2], stage->distributionValue[2]);



						}
						else if (stage->distribution == DISTRIBUTION_SPHERE)
						{
							tmp.x = RANDOM_FLOAT(-1.f, 1.f);
							tmp.y = RANDOM_FLOAT(-1.f, 1.f);
							tmp.z = RANDOM_FLOAT(-1.f, 1.f);
							D3DXVec3Normalize(&tmp, &tmp);
							D3DXVec3Scale(&tmp, &tmp, stage->distributionValue[3]);

							particle->initialPosition.x = stage->distributionValue[0] + tmp.x;
							particle->initialPosition.y = stage->distributionValue[1] + tmp.y;
							particle->initialPosition.z = stage->distributionValue[2] + tmp.z;
						}
						else if (stage->distribution == DISTRIBUTION_CYLINDER)
						{
							float aa, bb, ab, s, c, d, r;
							float angle;
							
							aa = stage->distributionValue[0] * stage->distributionValue[0];
							bb = stage->distributionValue[2] * stage->distributionValue[2];
							ab = stage->distributionValue[0] * stage->distributionValue[2];

							angle = RANDOM_FLOAT(0.f, D3DX_PI * 2);
							s = sinf(angle);
							c = cosf(angle);
                            
							d = aa * s * s + bb * c * c;
							if (d > 0)
								r = ab / sqrt(d);
							else
								r = ab;

							// 실린더 안쪽 두께 0.0 ~ 1.0
							if (stage->distributionValue[3] > 0)
								r = RANDOM_FLOAT(r * (1.0f - stage->distributionValue[3]), r);
							
							particle->initialPosition.x = r * c;
							particle->initialPosition.y = RANDOM_FLOAT(-stage->distributionValue[1], stage->distributionValue[1]);
							particle->initialPosition.z = r * s;
						}

						if (stage->direction == DIRECTION_CONE)
						{

							// 회전 축 벡터
							tmp.x = RANDOM_FLOAT(-1.f, 1.f);
							tmp.y = 0.f;
							tmp.z = RANDOM_FLOAT(-1.f, 1.f);

							particle->direction.x = stage->directionValue[1];
							particle->direction.y = stage->directionValue[2];
							particle->direction.z = stage->directionValue[3];
							D3DXVec3Normalize(&particle->direction, &particle->direction);

							float fRandDir = D3DXToRadian(stage->directionValue[0]);

							D3DXMatrixRotationAxis( &rot, &tmp, RANDOM_FLOAT(0.f, fRandDir) );
							D3DXVec3TransformCoord(&particle->direction, &particle->direction, &rot);
							D3DXVec3Normalize(&particle->direction, &particle->direction);


						}
						else if (stage->direction == DIRECTION_OUTWARD)
						{
							particle->direction = particle->initialPosition;
							tmp.x = stage->directionValue[1];
							tmp.y = stage->directionValue[2];
							tmp.z = stage->directionValue[3];
							D3DXVec3Normalize(&tmp, &tmp);
							tmp *= stage->directionValue[0];
							particle->direction += tmp;
							D3DXVec3Normalize(&particle->direction, &particle->direction);
						}
					}
					
					if (stage->hasInitialAngle)
						particle->initialAngle = stage->initialAngle;
					else
						particle->initialAngle = RANDOM_FLOAT(-180, 180);
				}
				else
				{
					if (stage->trace)
					{
						for (j=MAX_PARTICLE_TRACE-1; j > 0; j--)
							particle->traceMatrix[j] = particle->traceMatrix[j-1];
						particle->traceMatrix[0] = m_matWorld;
					}
				}

				for (j=0; j < numtrails + 1; j++)
				{
					trail = &particle->trails[j];

					if (!stage->trace)
					{
						trail->worldMatrix = particle->traceMatrix[0];
					}
					else
					{
						trail->worldMatrix = particle->traceMatrix[(int)(31 *  (float)j / numtrails)];
					}
					
					if (j > 0)
						elapsedTime2 = elapsedTime - (stage->time * stage->trailTime) * j / numtrails;
					else
						elapsedTime2 = elapsedTime;
					
					if (stage->trailCut)
						if (elapsedTime2 < 0)
							elapsedTime2 = 0;


					fraction = elapsedTime2 / stage->time;


					// interpolate size
					trail->size = EnvelopeFunc(&stage->size, fraction);
					trail->size *= ((float)(numtrails + 1 - j) / (numtrails + 1));
					trail->size *= m_targetScale;

				

					// interpolate aspect
					trail->aspect = EnvelopeFunc(&stage->aspect, fraction);

					// interpolate rotation angle
					rotationPerSecond = EnvelopeFunc(&stage->rotation, fraction);
					trail->angle = particle->initialAngle + elapsedTime2 * rotationPerSecond * (particle->initialAngle < 0 ? -1 : 1);

					// fade color
					if (fraction < stage->fade) // fade in
					{
						f = fraction / stage->fade;
						trail->color = stage->fadeColor * (1.f - f) + stage->color * f;
					}
					else // fade out
					{
						f = (fraction - stage->fade) / (1.f - stage->fade);
						trail->color = stage->color * (1.f - f) + stage->fadeColor * f;
					}
					if (stage->customPath == CUSTOM_PATH_CONE)
					{
						float radialTheta = fraction * stage->customPathValue[0];
						float c = cos(radialTheta) * (1.0f - fraction);
						float s = sin(radialTheta) * (1.0f - fraction);

						trail->position.x = particle->initialPosition.x * c + particle->initialPosition.z * s;
						trail->position.y = 0;
						trail->position.z = particle->initialPosition.z * c - particle->initialPosition.x * s;
					}
					else if (stage->customPath == CUSTOM_PATH_SPHERICAL || stage->customPath == CUSTOM_PATH_FILES)
					{
						D3DXVECTOR3 upvec = D3DXVECTOR3(0.f, 1.f, 0.f);
						float radialTheta = fraction * stage->customPathValue[0];
						float axialTheta = fraction * stage->customPathValue[1];
						D3DXVECTOR3 axis;
						D3DXVECTOR3 vec;
						
						D3DXVec3Normalize(&tmp, &particle->initialPosition);
						D3DXVec3Cross(&axis, &upvec, &tmp);
						D3DXMatrixRotationAxis(&rot, &axis, axialTheta);
						D3DXVec3TransformCoord(&vec, &particle->initialPosition, &rot);

						float c = cos(radialTheta);
						float s = sin(radialTheta);

						trail->position.x = vec.x * c + vec.z * s;
						trail->position.y = vec.y;
						trail->position.z = vec.z * c - vec.x * s;
					}
					else if (stage->customPath == CUSTOM_PATH_HELIX)
					{
						float radialTheta = fraction * stage->customPathValue[0];
						float c = cos(radialTheta);
						float s = sin(radialTheta);

						trail->position.x = particle->initialPosition.x * c + particle->initialPosition.z * s;
						trail->position.y = particle->initialPosition.y + fraction * particle->direction.y;
						trail->position.z = particle->initialPosition.z * c - particle->initialPosition.x * s;
					}
					else
					{
						switch (stage->speed.func)
						{
							case ENVELOPE_LINEAR:
								// current distance = ∫ (0 ~ fraction) v0 + (v1 - v0) * x
								dist = stage->speed.start * fraction + (stage->speed.end - stage->speed.start) * 0.5f * fraction * fraction;
								break;

							case ENVELOPE_SIN:
								// current distance = ∫ (0 ~ fraction) v0 + s * sin * x
								dist = stage->speed.start * fraction - stage->speed.scale * cosf(fraction * D3DX_PI * 2) + stage->speed.scale;
								break;

							case ENVELOPE_COS:
								// current distance = ∫ (0 ~ fraction) v0 + s * cos * x
								dist = stage->speed.start * fraction + stage->speed.scale * sinf(fraction * D3DX_PI * 2);
								break;

							case ENVELOPE_INVSIN:
								// current distance = ∫ (0 ~ fraction) v0 - s * sin * x
								dist = stage->speed.start * fraction + stage->speed.scale * cosf(fraction * D3DX_PI * 2) - stage->speed.scale;
								break;

							case ENVELOPE_INVCOS:
								// current distance = ∫ (0 ~ fraction) v0 - s * cos * x
								dist = stage->speed.start * fraction - stage->speed.scale * sinf(fraction * D3DX_PI * 2);
								break;
						}

						trail->position = particle->initialPosition + particle->direction * dist;
					}

					trail->position += stage->offset;

					trail->position.y -= stage->gravity * fraction;

					// test cull
					if (i % detail == 0)
					{
						float squaredHalfSize;
						
						if (stage->orientation == ORIENTATION_AIMED || stage->orientation == ORIENTATION_AIMED_Y)
						{
							squaredHalfSize = trail->size * 0.5f * 2.0f;
							squaredHalfSize *= squaredHalfSize;
						}
						else
						{
							squaredHalfSize = trail->size * 0.5f;
							squaredHalfSize *= squaredHalfSize;
						}

						bool visible = false;

						D3DXVec3TransformCoord(&worldPos, &trail->position, &trail->worldMatrix);

/*
						if (stage->flare)
						{
							D3DXVECTOR3 d;
							d = worldPos - XSystem::m_vCamera;
							XEngine::m_nAction = (XEngine::ACTION)(XEngine::FLOOR | XEngine::COLLISION);
							if (!XEngine::CollidePoint(XSystem::m_vCamera, d))
								visible = true;
						}
						else */
						{
							if (XSystem::IsSphereInSQ(worldPos, squaredHalfSize + squaredHalfSize))
							{				
								visible = true;
							}
						}

						if (visible && m_visible)
						{
							trail->visibleframe = g_visibleFrameCount;
							m_visible = true;
						}
					}
				}
			}
			else if (particle)
			{
				particle->generated = false;
				particle->alive = false;
				particle->cycle = 0;
			}
		}
	}

	if( removeNow )
		g_particleEntityManager.RemoveParticle(m_hEntity, true);

}

//------------------------------------------------------------------------------------------------

CParticleEntityManager	g_particleEntityManager;

CParticleEntityManager::CParticleEntityManager()
{
	int i;

	m_hTestParticle = -1;
	m_showWireFrame = false;
	m_freeze = false;
	m_fixPosition = false;
	m_numDrawParticles = 0;	
	m_testParticleOffset = D3DXVECTOR3(0, 0, 0);

	for (i = 0; i < MAX_PARTICLE_ENTITIES; i++)
		m_pEntities[i] = NULL;
	m_pEntityList = NULL;
	m_numEntities = 0;

	m_fElapsedTime = 0.0f;

	m_pVertexBuffer = NULL;
	m_pIndexBuffer = NULL;	
	m_pBumpEnvVertexShader = NULL;
	m_pBumpEnvPixelShader = NULL;
	m_pHeatHazeMaskVertexShader = NULL;
	m_pHeatHazeMaskPixelShader = NULL;
	m_pHeatHazeTexture = NULL;

	m_bConfirmDevice = false;
	m_bRestoreDevice = false;
	m_bSoftware = true;
}

int CParticleEntityManager::GetNewHandle()
{
	int i;

	for (i=0; i < MAX_PARTICLE_ENTITIES; i++)
		if (!m_pEntities[i])
			break;

	if (i != MAX_PARTICLE_ENTITIES)
		return i;

	return -1;
}

CParticleEntity *CParticleEntityManager::GetEntityByHandle(int handle)
{
	if (handle < 0 || handle > MAX_PARTICLE_ENTITIES-1)
		return NULL;

	if (!m_pEntities[handle])
		return NULL;

	return m_pEntities[handle];
}

/**
 *  관리하는 파티클을 프레임별 제어를 담당한다.
 * \param elapsedTime 경과시간
 */
void CParticleEntityManager::FrameMove(float elapsedTime)
{
	CParticleEntity *ent, *next;
	CGameTarget *pTarget = NULL;
	
	if (!m_bRestoreDevice)
		return;
	
	if (m_hTestParticle != -1)
	{
		ent = m_pEntities[m_hTestParticle];

		if (ent && !m_fixPosition)
		{
			D3DXMatrixIdentity(&ent->m_matWorld);

			ent->m_matWorld._41 = XSystem::m_vCenter.x + m_testParticleOffset.x;
			ent->m_matWorld._42 = XSystem::m_vCenter.y + m_testParticleOffset.y;
			ent->m_matWorld._43 = XSystem::m_vCenter.z + m_testParticleOffset.z;			
			//ent->m_matWorld._41 = XSystem::m_vCenter.x + v_Viewvalue.x;
			//ent->m_matWorld._42 = XSystem::m_vCenter.y + v_Viewvalue.y;
			//ent->m_matWorld._43 = XSystem::m_vCenter.z + v_Viewvalue.z;
		}
	}

	if (m_freeze)
		return;


	g_visibleFrameCount++;

	m_fElapsedTime += elapsedTime;	

	int nStageCount = 0;

	for (ent = m_pEntityList; ent; ent = next, nStageCount++)
	{
		next = ent->m_next;

		if (!ent->m_remove)
		{
			// 타겟 캐릭터 본이 있는 경우
			if (ent->m_hasTargetID)
			{
#ifndef _SOCKET_TEST
				pTarget = (CGameTarget *)CGame_Character::m_Master;
#else
				pTarget = CGame_Character::FindCharacter(ent->m_targetID);
				
                // #0003 6-1
                // 이펙트의 타켓이 없어지더라도 m_bContinued 값이 true라면 이펙트가 재생되도록 수정
				if (!pTarget/* || (pTarget && pTarget->m_nFrameNumber != XSystem::m_nFrameNumber)*/)
				{
                    if (!ent->m_bContinued)
                    {
                        RemoveParticle(ent->m_hEntity, false);
                        continue;
                    }
				}
#endif
				
				D3DXMATRIXA16 matrix;

				if( ent->m_effectBoneIndex >= 0 )
				{
					if( ent->m_useEffectBoneRotation )
						matrix = *pTarget->GetEffectBoneMatrix( ent->m_effectBoneIndex );
					else
						matrix = pTarget->m_matrix;
											
					*((D3DXVECTOR3 *)&matrix._41) = *pTarget->GetEffectBoneTranslation( ent->m_effectBoneIndex );
				}
                // #0003 6-2
                // 타켓이 죽어 없어져 버리는 경우가 있어 타켓의 위치가 사라지므로
                // m_bContinued 값이 true라면 타켓의 위치값(즉 행렬)을 이펙터에서 보관
				else if (ent->m_bContinued)
				{
                    matrix = ent->m_matContinued;
				}
                else
				{
					matrix = pTarget->m_matrix;
				}				

                // #0003 6-3
                // m_bContinued이 true라면 이펙터의 재생 위치를 절대좌표로 수정
                if (!ent->m_bContinued)
                {
                    // 최종 이동 행렬이 완성 되었으면 회전 행렬을 곱해준다.
				    matrix._41 += matrix._11 * ent->m_offset.x + matrix._21 * ent->m_offset.y + matrix._31 * ent->m_offset.z;
				    matrix._42 += matrix._12 * ent->m_offset.x + matrix._22 * ent->m_offset.y + matrix._32 * ent->m_offset.z;
				    matrix._43 += matrix._13 * ent->m_offset.x + matrix._23 * ent->m_offset.y + matrix._33 * ent->m_offset.z;
                }
                else
                {
                    //matrix._41 += matrix._11 * ent->m_offset.x + matrix._21 * ent->m_offset.y + matrix._31 * ent->m_offset.z;
                    //matrix._42 += matrix._12 * ent->m_offset.x + matrix._22 * ent->m_offset.y + matrix._32 * ent->m_offset.z;
                    matrix._43 += 2;
                }
				
                // #0003 6-4
                // m_bContinued이 true라면 이펙터의 스케일(크기)를 절대크기로 수정한다
                if (!ent->m_bContinued)
                {
                    ent->m_targetScale = pTarget->m_pKMacroCode->scale[0];
                }
                else
                    ent->m_targetScale = 0.05f;

				ent->m_matWorld = matrix;
			}
			else
			{
				if( ent->m_cameraCenter )
				{
					D3DXMatrixIdentity( &ent->m_matWorld );

					ent->m_matWorld._41 = XSystem::m_vCenter.x;
					ent->m_matWorld._42 = XSystem::m_vCenter.y;
					ent->m_matWorld._43 = XSystem::m_vCenter.z;
				}
			}
		}

		//else 
		//{
		//	RemoveParticle(ent->m_hEntity, false);
		//	continue;
		//}
		ent->Process(elapsedTime);
	}
}

static void DepthRange(float minz, float maxz)
{
	D3DVIEWPORT9	viewport;

	viewport.X		= 0;
	viewport.Y		= 0;
	viewport.Width	= g_pMyD3DApp->m_d3dpp.BackBufferWidth;
	viewport.Height	= g_pMyD3DApp->m_d3dpp.BackBufferHeight;
	viewport.MinZ	= minz;
	viewport.MaxZ	= maxz;

	XSystem::m_pDevice->SetViewport(&viewport);
}

void CParticleEntityManager::FlushVertexBuffer(prtShaderStage_t *stage, int vbWriteOffset, int vbWriteSize)
{
	CTexture *	texture;
	int			minIndex;
	int			numVerts;
	float		shaderFuncValue[4];

	if (!stage->show)
		return;

	if (vbWriteSize <= 0)
		return;

	if (!stage->texture)
	{
		XSystem::SetPath(0, "");
		stage->texture = CTexture::Load(stage->textureName, 0);
	}

	texture = stage->texture;

	if (stage->shaderFunc)
	{		
		switch (stage->shaderFunc)
		{
			case SHADERFUNC_BUMPENVMAP:
				if (!m_pBumpEnvPixelShader || !m_pBumpEnvVertexShader || KSetting::op.m_nEffect > 0)
					return;
	
				if (!g_pMyD3DApp->UpdateBackBufferTexture())
					return;

				shaderFuncValue[0] = stage->shaderFuncValue[0];
				shaderFuncValue[1] = stage->shaderFuncValue[1] * m_fElapsedTime;
				shaderFuncValue[1] -= floorf(shaderFuncValue[1]);
				shaderFuncValue[2] = stage->shaderFuncValue[2] * m_fElapsedTime;
				shaderFuncValue[2] -= floorf(shaderFuncValue[2]);
				shaderFuncValue[3] = 0.0f;
								
				XSystem::m_pDevice->SetVertexShader(m_pBumpEnvVertexShader);
				XSystem::m_pDevice->SetVertexShaderConstantF(0, (float *)&XSystem::m_mViewProjTrans, 4);
				XSystem::m_pDevice->SetVertexShaderConstantF(4, shaderFuncValue, 1);
				
				XSystem::m_pDevice->SetPixelShader(m_pBumpEnvPixelShader);

				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);

				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_POINT);

				XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
				XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
				XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_TEXCOORDINDEX, 2);

				XSystem::m_pDevice->SetTexture(0, texture->m_pTexture);
				XSystem::m_pDevice->SetTexture(1, g_pMyD3DApp->m_pBackBufferTexture);
				break;
			case SHADERFUNC_HEATHAZE:
				if (!m_pHeatHazeMaskPixelShader || !m_pHeatHazeMaskVertexShader || KSetting::op.m_nEffect > 0)
					return;

				if (!g_pMyD3DApp->UpdateBackBufferTexture())
					return;
				
				shaderFuncValue[0] = stage->shaderFuncValue[0];
				shaderFuncValue[1] = stage->shaderFuncValue[1] * m_fElapsedTime;
				shaderFuncValue[1] -= floorf(shaderFuncValue[1]);
				shaderFuncValue[2] = stage->shaderFuncValue[2] * m_fElapsedTime;
				shaderFuncValue[2] -= floorf(shaderFuncValue[2]);
				shaderFuncValue[3] = 0.0f;

				XSystem::m_pDevice->SetVertexShader(m_pHeatHazeMaskVertexShader);
				XSystem::m_pDevice->SetVertexShaderConstantF(0, (float *)&XSystem::m_mViewProjTrans, 4);
				XSystem::m_pDevice->SetVertexShaderConstantF(4, shaderFuncValue, 1);

				XSystem::m_pDevice->SetPixelShader(m_pHeatHazeMaskPixelShader);

				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);

				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(1, D3DSAMP_MIPFILTER, D3DTEXF_POINT);

				XSystem::m_pDevice->SetSamplerState(2, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(2, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
				XSystem::m_pDevice->SetSamplerState(2, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(2, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
				XSystem::m_pDevice->SetSamplerState(2, D3DSAMP_MIPFILTER, D3DTEXF_POINT);

				XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
				XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
				XSystem::m_pDevice->SetTextureStageState(2, D3DTSS_TEXCOORDINDEX, 2);

				XSystem::m_pDevice->SetTexture(0, m_pHeatHazeTexture->m_pTexture);
				XSystem::m_pDevice->SetTexture(1, g_pMyD3DApp->m_pBackBufferTexture);
				XSystem::m_pDevice->SetTexture(2, texture->m_pTexture); // alpha mask texture
				break;
		}			
	}
	else
	{	
		XSystem::m_pDevice->SetVertexShader(0);		

		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);		

		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

		XSystem::m_pDevice->SetTexture(0, texture->m_pTexture);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);

		XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

		XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		XSystem::m_pDevice->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	}
		
	if (stage->alphaFunc)
	{
		switch (stage->alphaFunc)
		{
			case ALPHAFUNC_GT0:					
				XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
				XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAREF, 0);
				break;
			case ALPHAFUNC_GE128:
				XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
				XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAREF, 128);
				break;
			case ALPHAFUNC_LT128:
				XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_LESS);
				XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAREF, 128);
				break;
		}

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
	}

	if (stage->blendFunc)
	{
		switch (stage->blendFunc)
		{
			case BLENDFUNC_BLEND:
				XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
				XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
				break;
			case BLENDFUNC_ADD:
				XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
				XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
				break;
			case BLENDFUNC_ADDBLEND:					
				XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
				XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
				break;
			case BLENDFUNC_MODULATE:
				XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR);
				XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ZERO);
				break;
			case BLENDFUNC_MODULATE2X:
				XSystem::m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR);
				XSystem::m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);
				break;
		}

		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	}
	else
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
	}

	//XSystem::m_pDevice->SetVertexDeclaration(0);
	XSystem::m_pDevice->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
	XSystem::m_pDevice->SetStreamSource(0, m_pVertexBuffer, 0, sizeof(prtVert_t));
	XSystem::m_pDevice->SetIndices(m_pIndexBuffer);
	minIndex = vbWriteOffset / sizeof(prtVert_t);
	numVerts = vbWriteSize / sizeof(prtVert_t);
	XSystem::m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 
		minIndex, numVerts, minIndex * 3 / 2, numVerts / 2);

	if (stage->shaderFunc)
	{
		XSystem::m_pDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		XSystem::m_pDevice->SetVertexShader(0);
		XSystem::m_pDevice->SetPixelShader(0);
	}
	
	if (stage->alphaFunc)
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHAREF, 128);
	}

	if (stage->blendFunc)
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
	}

	if (m_showWireFrame)
	{
		XSystem::m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		XSystem::m_pDevice->SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB(255, 255, 255, 255));

		DepthRange(0.f, 0.f);

		XSystem::m_pDevice->SetTexture(0, NULL);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
		XSystem::m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		
		XSystem::m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 
			minIndex, numVerts, minIndex * 3 / 2, numVerts / 2);

		DepthRange(0.f, 1.f);

		XSystem::m_pDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
		XSystem::m_pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);		
	}
}

static int CDECL _CompareParticleEntity(const void *elem1, const void *elem2)
{
	CParticleEntity	*ent1 = *(CParticleEntity **)elem1;
	CParticleEntity	*ent2 = *(CParticleEntity **)elem2;

	if (ent1->m_particleShader < ent2->m_particleShader)
		return -1;
	if (ent1->m_particleShader > ent2->m_particleShader)
		return 1;
	return 0;
}

int CParticleEntityManager::GetSortedDrawEntities(CParticleEntity **drawEntities)
{
	CParticleEntity *	ent;
	int					numDrawEntities = 0;

	for (ent = m_pEntityList; ent; ent = ent->m_next)
	{
		if (ent->m_visible)
			drawEntities[numDrawEntities++] = ent;
	}

	if (!numDrawEntities)
		return 0;

	// 같은 파티클 쉐이더끼리 정렬
	qsort(drawEntities, numDrawEntities, sizeof(CParticleEntity *), _CompareParticleEntity);

	return numDrawEntities;
}

HRESULT CParticleEntityManager::Render(bool postRender)
{	
	static CParticleEntity *drawEntities[MAX_PARTICLE_ENTITIES];
	static D3DXVECTOR3		worldPos[MAX_PARTICLE_TRAILS+2];
	static D3DXVECTOR3		cameraDir[MAX_PARTICLE_TRAILS+2];
	static D3DXVECTOR3		tangentDir[MAX_PARTICLE_TRAILS+2];		
	CParticleEntity *		ent;
	int						numDrawEntities;
	particle_t *			particle;
	int						numDrawParticles;
	prtTrail_t *			trail;
	prtShader_t *			shader;
	prtShader_t *			prev_shader;
	prtShaderStage_t *		stage;
	prtVert_t				v[4], ptrv;	
	unsigned char *			ptr;
	D3DXVECTOR3				right, up, look;
	D3DXVECTOR3				upv, rightv;	
	D3DXVECTOR4				vec4;
	D3DXMATRIXA16			mat;
	D3DXMATRIXA16			identity;
	float					halfsize;
	float					s, t, s2, t2;
	DWORD					color;
	int						iEnt;
	int						startEnt;
	int						curStage;
	int						vbWriteOffset;
	int						vbWriteSize;
	int						i, j, k;
	D3DXVECTOR3			tmp;


	if (!m_bRestoreDevice)
		return E_FAIL;


	numDrawEntities = GetSortedDrawEntities((CParticleEntity **)&drawEntities);
	if (!numDrawEntities)
		return S_OK;
	
	D3DXMatrixIdentity(&identity);
	XSystem::m_pDevice->SetTransform(D3DTS_WORLD, &identity);	// 파티클은 이미 월드변환이 되어있는 상태다

	
	XSystem::m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	XSystem::m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);

	
	startEnt			= 0;
	prev_shader			= drawEntities[0]->m_particleShader;
	curStage			= 0;
	numDrawParticles	= 0;
	vbWriteOffset		= 0;
	vbWriteSize			= 0;
	iEnt				= 0;

	while (1)
	{
		int drawParticles = 0;

		for (; iEnt < numDrawEntities; iEnt++)
		{
			ent		= drawEntities[iEnt];
			shader	= ent->m_particleShader;
			stage	= &shader->stages[curStage];

			if (shader != prev_shader)
			{
				break;
			}

			if (stage->shaderFunc == SHADERFUNC_BUMPENVMAP || stage->shaderFunc == SHADERFUNC_HEATHAZE)
			{
				if (!postRender)
				{
					continue;
				}
			}
			else
			{
				if (postRender)
				{
					continue;
				}
			}

			for (i=0; i < stage->count; i++)
			{					
				int numtrails = stage->trails;
				if (stage->orientation == ORIENTATION_AIMED || stage->orientation == ORIENTATION_AIMED_Y)
					numtrails++;

				particle = (particle_t *)((unsigned char *)ent->m_particles[curStage] + i * (sizeof(particle_t) + sizeof(prtTrail_t) * numtrails));

				for (j = 0; j < stage->trails + 1; j++)
				{
					trail = &particle->trails[j];
					
					if (trail->visibleframe == g_visibleFrameCount)
					{
						if (vbWriteSize == VB_SIZE)
						{
							trail->visibleframe = g_visibleFrameCount-1;
						}
						else
						{
							vbWriteSize += sizeof(prtVert_t) * 4;
						}
					}
				}

				drawParticles++;
			}
		}
		
		
		if (vbWriteSize > 0)
		{
			if (vbWriteOffset == 0 || vbWriteOffset + vbWriteSize > VB_SIZE)
			{
				vbWriteOffset = 0;
				m_pVertexBuffer->Lock(vbWriteOffset, vbWriteSize, (void **)&ptr, D3DLOCK_DISCARD);
			}
			else
			{
				m_pVertexBuffer->Lock(vbWriteOffset, vbWriteSize, (void **)&ptr, D3DLOCK_NOOVERWRITE);
			}

			for (i=startEnt; i < iEnt; i++)
			{
				ent = drawEntities[i];
				stage = &prev_shader->stages[curStage];

				int numtrails = stage->trails;

				if (stage->orientation == ORIENTATION_AIMED || stage->orientation == ORIENTATION_AIMED_Y)
					numtrails += 1;
				
				
				for (j=0; j < stage->count; j++)
				{
					if (drawParticles <= 0)
						break;

					particle = (particle_t *)((unsigned char *)ent->m_particles[curStage] + j * (sizeof(particle_t) + sizeof(prtTrail_t) * numtrails));
					
					// 텍스쳐 좌표
					if (stage->numFrames > 1)
					{
						int frame = (int)(ent->m_time * stage->animFps) % stage->numFrames;						

						if (stage->texture && (stage->texture->m_dwFlags & CTexture::VOLUME))
						{
							s = 0.f;
							t = 0.f;
							s2 = 1.f;
							t2 = 1.f;
							stage->texture->SetWCoord((m_fElapsedTime - frame * stage->animFps) / stage->numFrames);
						}
						else
						{
							s = (float)frame / stage->numFrames;
							t = 0.f;
							s2 = s + 1.f / stage->numFrames;
							t2 = 1.f;
						}
					}
					else
					{
						s = 0.f;
						t = 0.f;
						s2 = 1.f;
						t2 = 1.f;
					}

					// 컬러
					if (g_bOverBright)
					{
						color = D3DCOLOR_COLORVALUE(
							particle->trails[0].color[0] * 0.5f, 
							particle->trails[0].color[1] * 0.5f, 
							particle->trails[0].color[2] * 0.5f, 
							particle->trails[0].color[3]);
					}
					else
					{
						color = D3DCOLOR_COLORVALUE(
							particle->trails[0].color[0], 
							particle->trails[0].color[1], 
							particle->trails[0].color[2], 
							particle->trails[0].color[3]);
					}
					
					if (stage->orientation == ORIENTATION_AIMED || stage->orientation == ORIENTATION_AIMED_Y)
					{
						for (k=0; k < numtrails + 1; k++)
						{
							trail = &particle->trails[k];

							D3DXVec3TransformCoord(&worldPos[k], &trail->position, &trail->worldMatrix);
						}

						for (k=0; k < numtrails + 1; k++)
						{
							trail = &particle->trails[k];

							if (k == 0)
							{
								cameraDir[k] = XSystem::m_vCamera - (worldPos[k+1] + worldPos[k]) * 0.5f;
								tangentDir[k] = worldPos[k+1] - worldPos[k];
							}
							else if (k == numtrails)
							{
								cameraDir[k] = XSystem::m_vCamera - (worldPos[k] + worldPos[k-1]) * 0.5f;
								tangentDir[k] = worldPos[k] - worldPos[k-1];
							}
							else 
							{
								cameraDir[k] = XSystem::m_vCamera - worldPos[k];
								tangentDir[k] = worldPos[k+1] - worldPos[k-1];
							}

							if (stage->orientation == ORIENTATION_AIMED_Y)
							{
								cameraDir[k].x = 0;
								cameraDir[k].z = 0;
							}
							
							D3DXVec3Normalize(&cameraDir[k], &cameraDir[k]);
							D3DXVec3Normalize(&tangentDir[k], &tangentDir[k]);							
						}

						for (k=0; k < numtrails; k++)
						{
							trail = &particle->trails[k];							

							if (trail->visibleframe == g_visibleFrameCount)
							{
								v[0].color = color;
								v[1].color = color;
								v[2].color = color;
								v[3].color = color;
								
								D3DXVec3Cross(&right, &tangentDir[k], &cameraDir[k]);
								D3DXVec3Normalize(&right, &right);
								right *= particle->trails[0].size * 0.5f;

								v[0].xyz = worldPos[k] - right;
								v[1].xyz = worldPos[k] + right;

								D3DXVec3Cross(&right, &tangentDir[k+1], &cameraDir[k+1]);
								D3DXVec3Normalize(&right, &right);
								right *= particle->trails[0].size * 0.5f;

								v[2].xyz = worldPos[k+1] - right;
								v[3].xyz = worldPos[k+1] + right;

								v[0].st = D3DXVECTOR2(s, (float)k/numtrails);
								v[1].st = D3DXVECTOR2(s2, (float)k/numtrails);
								v[2].st = D3DXVECTOR2(s, (float)(k+1)/numtrails);
								v[3].st = D3DXVECTOR2(s2, (float)(k+1)/numtrails);
								
								memcpy(ptr, v, sizeof(prtVert_t) * 4);
								ptr += sizeof(prtVert_t) * 4;

								numDrawParticles++;
							}
						}						
					}
					else
					{
						for (k=0; k < stage->trails + 1; k++)
						{
							trail = &particle->trails[k];							

							if (trail->visibleframe == g_visibleFrameCount)
							{
								v[0].color = color;
								v[1].color = color;
								v[2].color = color;
								v[3].color = color;

								switch (stage->orientation)
								{
									case ORIENTATION_VIEW:		// 빌보드
										right = XSystem::m_vWorldNRT - XSystem::m_vWorldNLT;
										up = XSystem::m_vWorldNLT - XSystem::m_vWorldNLB;
										break;
									case ORIENTATION_VIEW_Y:	// Y 축 정렬 빌보드
										right = XSystem::m_vWorldNRT - XSystem::m_vWorldNLT;
										up = D3DXVECTOR3(0, 1, 0);
										break;
									case ORIENTATION_X:			// X 축 정렬
										right = D3DXVECTOR3(0, 0, 1);
										up = D3DXVECTOR3(0, 1, 0);
										break;
									case ORIENTATION_Y:			// Y 축 정렬
										right = D3DXVECTOR3(1, 0, 0);
										up = D3DXVECTOR3(0, 0, 1);
										break;
									case ORIENTATION_Z:			// Z 축 정렬
										right = D3DXVECTOR3(-1, 0, 0);
										up = D3DXVECTOR3(0, 1, 0);
										break;
								}

								D3DXVec3Cross(&look, &right, &up);

								if (trail->angle)
								{
									D3DXMatrixRotationAxis(&mat, &look, -D3DXToRadian(trail->angle));
									D3DXVec3TransformCoord(&right, &right, &mat);
									D3DXVec3TransformCoord(&up, &up, &mat);
								}

								D3DXVec3Normalize(&right, &right);
								D3DXVec3Normalize(&up, &up);
								D3DXVec3Normalize(&look, &look);


								// 월드 좌표 세팅
								D3DXVec3TransformCoord( &worldPos[0], &trail->position, &trail->worldMatrix );


								if (stage->flare)
								{
									D3DXVECTOR3 vec = XSystem::m_vCamera - worldPos[0];
									float dist = D3DXVec3Length(&vec);
									halfsize = dist * (float)tan(D3DX_PI/4 * 0.5) * trail->size / 64;// MAX_SIZE/2;
								}
								else
								{
									halfsize = trail->size * 0.5f;
								}

								rightv = right * halfsize * trail->aspect;
								upv = up * halfsize;


								v[0].xyz = worldPos[0] - upv - rightv;
								v[1].xyz = worldPos[0] - upv + rightv;
								v[2].xyz = worldPos[0] + upv - rightv;
								v[3].xyz = worldPos[0] + upv + rightv;

								

								v[0].st = D3DXVECTOR2(s, t2);
								v[1].st = D3DXVECTOR2(s2, t2);
								v[2].st = D3DXVECTOR2(s, t);
								v[3].st = D3DXVECTOR2(s2, t);


								memcpy(ptr, v, sizeof(prtVert_t) * 4);
								ptr += sizeof(prtVert_t) * 4;

								numDrawParticles++;
							}
						}
					}

					drawParticles--;
				}
			}

			m_pVertexBuffer->Unlock();

			if (prev_shader->depthHack < 1.f)
				DepthRange(0.f, prev_shader->depthHack);

			FlushVertexBuffer(&prev_shader->stages[curStage], vbWriteOffset, vbWriteSize);		// DrawIndexedPrimitive

			if (prev_shader->depthHack < 1.f)
				DepthRange(0.f, 1.f);

			vbWriteOffset += vbWriteSize;
			vbWriteSize = 0;

			m_numDrawParticles += numDrawParticles;
		}

		numDrawParticles = 0;

		curStage++;

		if( curStage < prev_shader->numStages )
		{
			iEnt = startEnt;
			continue;
		}

		if( iEnt == numDrawEntities )
			break;

		curStage = 0;
		startEnt = iEnt;

		prev_shader = shader;
	}


	XSystem::m_pDevice->SetRenderState(D3DRS_LIGHTING, TRUE);
	XSystem::m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);

	return S_OK;
}


void CParticleEntityManager::Init()
{
	unsigned short *indices;
	D3DPOOL			pool;
	HRESULT			hr;
	int				i;


	if (m_bSoftware)
	{
		m_pVertexBuffer = XSystem::m_pSW_VB;
		pool = D3DPOOL_SYSTEMMEM;
	}
	else
	{
		m_pVertexBuffer = XSystem::m_pVB;
		pool = D3DPOOL_DEFAULT;
	}	

	hr = XSystem::m_pDevice->CreateIndexBuffer(sizeof(unsigned short)*MAX_PARTICLE_VERTS*6, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, pool, &m_pIndexBuffer, NULL);
	ASSERT_IF_FAILED(hr);

	hr = m_pIndexBuffer->Lock(0, sizeof(unsigned short)*MAX_PARTICLE_VERTS*6, (void **)&indices, 0);
	ASSERT_IF_FAILED(hr);

	for (i=0; i < MAX_PARTICLE_VERTS; i++)
	{
		int ioffset = i*6;
		int voffset = i*4;

		indices[ioffset] = voffset;
		indices[ioffset+1] = voffset+2;
		indices[ioffset+2] = voffset+1;
		indices[ioffset+3] = voffset+1;
		indices[ioffset+4] = voffset+2;
		indices[ioffset+5] = voffset+3;
	}

	m_pIndexBuffer->Unlock();

	if (XSystem::m_caps.VertexShaderVersion >= (DWORD)D3DVS_VERSION(1, 1) && 
		XSystem::m_caps.PixelShaderVersion >= (DWORD)D3DPS_VERSION(2, 0))
	{
		if (LoadAndCreateVertexShader("bumpenv", &m_pBumpEnvVertexShader) != D3D_OK)
			m_pBumpEnvVertexShader = NULL;

		if (LoadAndCreatePixelShader("bumpenv", &m_pBumpEnvPixelShader) != D3D_OK)
			m_pBumpEnvPixelShader = NULL;

		if (LoadAndCreateVertexShader("heatHazeMask", &m_pHeatHazeMaskVertexShader) != D3D_OK)
			m_pHeatHazeMaskVertexShader = NULL;

		if (LoadAndCreatePixelShader("heatHazeMask", &m_pHeatHazeMaskPixelShader) != D3D_OK)
			m_pHeatHazeMaskPixelShader = NULL;

		m_pHeatHazeTexture = CTexture::Load("vpring2.tga", 0);
	}
}


HRESULT CParticleEntityManager::InitDeviceObjects(IDirect3DDevice9 *pDevice)
{
	m_bSoftware = false;
	m_bConfirmDevice = true;
	m_pD3DDev = pDevice;
	m_pD3DDev->AddRef();
	g_particleShaderManager.Init();
	return S_OK;
}

HRESULT CParticleEntityManager::RestoreDeviceObjects()
{
	if (!m_bConfirmDevice) 
		return S_OK;

	Init();

	m_bRestoreDevice = true;

	return S_OK;
}

HRESULT CParticleEntityManager::InvalidateDeviceObjects()
{
	if (!m_bConfirmDevice)
		return S_OK;

	m_bRestoreDevice = false;

	SAFE_RELEASE(m_pIndexBuffer);

	SAFE_RELEASE(m_pBumpEnvVertexShader);
	SAFE_RELEASE(m_pBumpEnvPixelShader);

	SAFE_RELEASE(m_pHeatHazeMaskVertexShader);
	SAFE_RELEASE(m_pHeatHazeMaskPixelShader);
	SAFE_RELEASE(m_pHeatHazeTexture);


	return S_OK;
}

HRESULT CParticleEntityManager::DeleteDeviceObjects()
{
	CParticleEntity *ent, *next;

	if (!m_bConfirmDevice)
		return S_OK;


	SAFE_RELEASE(m_pD3DDev);	

	for (ent = m_pEntityList; ent; ent = next)
	{
		next = ent->m_next;
		RemoveParticle(ent->m_hEntity, true);
	}

	g_particleShaderManager.Shutdown();

	return S_OK;
}

int CParticleEntityManager::AddParticle(const char *name, D3DXVECTOR3 &position, bool autoRemove)
{
	D3DXMATRIX rotation;
	D3DXMatrixIdentity(&rotation);
	return AddParticle(name, position, rotation, autoRemove);
}

int CParticleEntityManager::AddParticle(const char *name, D3DXVECTOR3 &position, D3DXMATRIX &rotation, bool autoRemove)
{
	CParticleEntity *ent;
	prtShader_t		*shader;
	int				handle;
	int				size;
	int				i;

	if (KCommand::m_bNoParticle)
		return -1;

	handle = GetNewHandle();
	if (handle == -1)
		return -1;

	shader = g_particleShaderManager.FindParticleShader(name);
	if (!shader)
		return -1;

	ent = new CParticleEntity;
	ent->m_hEntity = handle;
	ent->m_particleShader = shader;
	ent->m_visible = false;
	ent->m_autoRemove = autoRemove;
	
	ent->m_targetID = 0; // no target
	ent->m_hasTargetID = false;
	ent->m_cameraCenter = false;
	ent->m_targetScale = 1.0f;

	ent->m_matWorld = rotation;
	ent->m_matWorld._41 = position.x;
	ent->m_matWorld._42 = position.y;
	ent->m_matWorld._43 = position.z;

	ent->m_remove = 0;
	ent->m_time = 0;
	ent->m_removeTime = 0;
	
	for (i = 0; i < ent->m_particleShader->numStages; i++)
	{
		int numtrails = ent->m_particleShader->stages[i].trails;
		if (ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED ||
			ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED_Y)
			numtrails += 1;
		size = (sizeof(particle_t) + sizeof(prtTrail_t) * numtrails) * ent->m_particleShader->stages[i].count;
		ent->m_particles[i] = (particle_t *)malloc(size);
		memset(ent->m_particles[i], 0, size);
	}

	for (; i < MAX_PARTICLE_SHADER_STAGES; i++)
		ent->m_particles[i] = NULL;

	ent->m_prev = NULL;
	ent->m_next = m_pEntityList;
	if (m_pEntityList)
		m_pEntityList->m_prev = ent;
	m_pEntityList = ent;

	m_pEntities[handle] = ent;
	m_numEntities++;

	return handle;
}

int CParticleEntityManager::AddParticleToCameraCenter(const char *name, bool autoRemove)
{
	CParticleEntity *ent;
	prtShader_t		*shader;
	int				handle;
	int				size;
	int				i;

	if (KCommand::m_bNoParticle)
		return -1;

	handle = GetNewHandle();
	if (handle == -1)
		return -1;

	shader = g_particleShaderManager.FindParticleShader(name);
	if (!shader)
		return -1;

	ent = new CParticleEntity;
	ent->m_hEntity = handle;
	ent->m_particleShader = shader;
	ent->m_visible = false;
	ent->m_autoRemove = autoRemove;

	ent->m_targetID = 0; // no target
	ent->m_hasTargetID = false;
	ent->m_cameraCenter = true;
	ent->m_targetScale = 1.0f;

	ent->m_remove = 0;
	ent->m_time = 0;
	ent->m_removeTime = 0;

	for (i = 0; i < ent->m_particleShader->numStages; i++)
	{
		int numtrails = ent->m_particleShader->stages[i].trails;
		if (ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED ||
			ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED_Y)
			numtrails += 1;
		size = (sizeof(particle_t) + sizeof(prtTrail_t) * numtrails) * ent->m_particleShader->stages[i].count;
		ent->m_particles[i] = (particle_t *)malloc(size);
		memset(ent->m_particles[i], 0, size);
	}

	for (; i < MAX_PARTICLE_SHADER_STAGES; i++)
		ent->m_particles[i] = NULL;

	ent->m_prev = NULL;
	ent->m_next = m_pEntityList;
	if (m_pEntityList)
		m_pEntityList->m_prev = ent;
	m_pEntityList = ent;

	m_pEntities[handle] = ent;
	m_numEntities++;

	return handle;
}

// #0003 5-1
// 파티클을 추가함에 있어서 타켓이 사라짐으로 파티클이 사라짐 현상으로
// 추가적 정보를 받도록 수정
// continued = 타켓이 죽어도 파티클 재생유무
// matContinued = 타켓이 죽으면 위치를 알수 없으므로 죽기전 타켓의 위치
int CParticleEntityManager::AddParticleToTargetBone(const char *name, DWORD targetID, int effectBoneIndex, 
                                                    bool useEffectBoneRotation, D3DXVECTOR3 &offset, bool autoRemove,
                                                    bool bNonstopPlay, bool continued, D3DXMATRIX matContinued)
{
	CParticleEntity *ent;
	prtShader_t		*shader;
	int				handle;
	int				size;
	int				i;

	if (KCommand::m_bNoParticle)
		return -1;

	handle = GetNewHandle();
	if (handle == -1)
		return -1;

	shader = g_particleShaderManager.FindParticleShader(name);
	if (!shader)
		return -1;

	ent = new CParticleEntity;
	ent->m_hEntity = handle;
	ent->m_particleShader = shader; 
	ent->m_visible = false;
	ent->m_autoRemove = autoRemove;

	ent->m_targetID = targetID;
	ent->m_hasTargetID = true;
	ent->m_effectBoneIndex = effectBoneIndex;
	ent->m_useEffectBoneRotation = useEffectBoneRotation;
	ent->m_offset = offset;
	ent->m_cameraCenter = false;
	ent->m_targetScale = 1.0f;

	ent->m_remove = 0;
	ent->m_time = 0;
	ent->m_removeTime = 0;    

    // #0003 5-2
    // 입력받은 타켓 죽어도 이펙트를 계속할지 유무 정보들을 이펙트 엔티티에 삽입
    ent->m_bContinued = continued;
    ent->m_matContinued = matContinued;
	
	for (i = 0; i < ent->m_particleShader->numStages; i++)
	{
		int numtrails = ent->m_particleShader->stages[i].trails;
		if (ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED ||
			ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED_Y)
			numtrails += 1;
		size = (sizeof(particle_t) + sizeof(prtTrail_t) * numtrails) * ent->m_particleShader->stages[i].count;
		ent->m_particles[i] = (particle_t *)malloc(size);
		memset(ent->m_particles[i], 0, size);
	}

	for (; i < MAX_PARTICLE_SHADER_STAGES; i++)
		ent->m_particles[i] = NULL;

	ent->m_prev = NULL;
	ent->m_next = m_pEntityList;
	if (m_pEntityList)
		m_pEntityList->m_prev = ent;
	m_pEntityList = ent;

	m_pEntities[handle] = ent;
	m_numEntities++;

	return handle;
}

void CParticleEntityManager::MoveParticle(int hEntity, D3DXVECTOR3 &position)
{
	CParticleEntity *ent;

	if (hEntity == -1)
		return;

	if (m_pEntities[hEntity])
	{
		ent = m_pEntities[hEntity];
		ent->m_matWorld._41 = position.x;
		ent->m_matWorld._42 = position.y;
		ent->m_matWorld._43 = position.z;
	}
}

void CParticleEntityManager::MoveParticle(int hEntity, D3DXVECTOR3 &position, D3DXMATRIX &rotation)
{
	CParticleEntity *ent;

	if (hEntity == -1)
		return;

	if (m_pEntities[hEntity])
	{
		ent = m_pEntities[hEntity];
		ent->m_matWorld = rotation;
		ent->m_matWorld._41 = position.x;
		ent->m_matWorld._42 = position.y;
		ent->m_matWorld._43 = position.z;
	}
}

void CParticleEntityManager::SetVisible(int hEntity, bool visible_)
{
	if (hEntity == -1)
		return;

	if (m_pEntities[hEntity])
		m_pEntities[hEntity]->m_visible = visible_;
}

void CParticleEntityManager::RemoveParticle(int hEntity, bool immediately)
{
	CParticleEntity *ent;
	int i;

	if (hEntity == -1)
		return;

	if (m_pEntities[hEntity])
	{
		ent = m_pEntities[hEntity];

		if (immediately)
		{
			m_pEntities[hEntity] = NULL;

			if (m_pEntityList == ent)
				m_pEntityList = ent->m_next;

			if (ent->m_prev)
				ent->m_prev->m_next = ent->m_next;
			if (ent->m_next)
				ent->m_next->m_prev = ent->m_prev;	

			for (i = 0; i < ent->m_particleShader->numStages; i++)
				free(ent->m_particles[i]);
			SAFE_DELETE(ent);

			m_numEntities--;
		}
		else
		{
			ent->m_remove = 1;
			ent->m_removeTime = ent->m_time;
		}
	}
}

void CParticleEntityManager::ResetParticle(int hEntity, const char *replace, bool restart_)
{
	CParticleEntity *ent;
	prtShader_t		*newshader = NULL;
	int				size;
	int				i;
	
	if (hEntity == -1)
		return;

	if (m_pEntities[hEntity])
	{
		ent = m_pEntities[hEntity];

		if (replace)
		{
			newshader = g_particleShaderManager.FindParticleShader(replace);
			if (!newshader)
				return;			
		}

		for (i = 0; ent->m_particles[i]; i++)
		{
			free(ent->m_particles[i]);
			ent->m_particles[i] = NULL;
		}
		
		// 파티클 쉐이더 교체
		if (newshader)
			ent->m_particleShader = newshader;
		
		ent->m_remove = 0;
		ent->m_time = 0;
		ent->m_removeTime = 0;

		for (i = 0; i < ent->m_particleShader->numStages; i++)
		{
			int numtrails = ent->m_particleShader->stages[i].trails;
			if (ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED ||
				ent->m_particleShader->stages[i].orientation == ORIENTATION_AIMED_Y)
				numtrails += 1;
			size = (sizeof(particle_t) + sizeof(prtTrail_t) * numtrails) * ent->m_particleShader->stages[i].count;
			ent->m_particles[i] = (particle_t *)malloc(size);
			ASSERT(ent->m_particles[i]);
			memset(ent->m_particles[i], 0, size);
		}

		for (; i < MAX_PARTICLE_SHADER_STAGES; i++)
			ent->m_particles[i] = NULL;
	}
}

void CParticleEntityManager::ResetAllParticles()
{
	int i;

	for (i = 0; i < m_numEntities; i++)
	{
		if (m_pEntities[i])
		{
			int hCurEntity = m_pEntities[i]->m_hEntity;
			if (hCurEntity == m_hTestParticle || m_pEntities[hCurEntity]->m_particleShader == m_pEntities[m_hTestParticle]->m_particleShader)
				ResetParticle(i);
		}
	}
}

//////////////////////////////////////////////////////////////////////////////////////////////////

void CParticleBundle::AddParticle(XObject *object, const char *name, D3DXVECTOR3 &position, D3DXMATRIX &rotation, bool bXModel)
{
	CParticleEntity *ent;
	int				ident;
	int				letter;
	int				len;
	int				i;

	if (m_numEntities >= sizeof(m_hEntities) / sizeof(int))
		return;

	// 스프라이트이름 + 오프셋 = 식별넘버 (뭔가 꽁수;)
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
			ent = g_particleEntityManager.GetEntityByHandle(m_hEntities[i]);
			if (!ent)
				m_hEntities[i] = g_particleEntityManager.AddParticle(name, position, rotation);
			return;
		}
	}

	if (!m_numEntities)
	{
		m_next = m_prtList.m_next;
		m_prtList.m_next->m_prev = this;
		m_prev = &m_prtList;
		m_prtList.m_next = this;
		m_pObject = object;		
	}

	m_ident[m_numEntities] = ident;
	m_hEntities[m_numEntities] = g_particleEntityManager.AddParticle(name, position, rotation, false);
	m_numEntities++;
}

void CParticleBundle::AddParticle(XObject *object, const char *name, D3DXVECTOR3 &position)
{
	D3DXMATRIX rotation;
	D3DXMatrixIdentity(&rotation);
	AddParticle(object, name, position, rotation);
}

void CParticleBundle::AddParticleToTargetBone(XObject *object, const char *name, DWORD targetID, int effectBoneIndex, bool useEffectBoneRotation, D3DXVECTOR3 &offset)
{
	CParticleEntity *ent;
	int				ident;
	int				letter;
	int				len;
	int				i;

	if (m_numEntities >= sizeof(m_hEntities) / sizeof(int))
		return;

	// 스프라이트이름 + 이펙트본 + 오프셋 = 식별넘버 (뭔가 꽁수;)
	ident = 0;
	len = strlen(name);
	for (i=0; i < len; i++)
	{
		letter = tolower(name[i]);
		ident += letter * (119+i);
	}
	ident = ident * 100 + effectBoneIndex + (int)(offset.x * 256 + offset.y * 128 + offset.z);

	for (i = 0; i < m_numEntities; i++)
	{
		if (ident == m_ident[i])
		{
			ent = g_particleEntityManager.GetEntityByHandle(m_hEntities[i]);
			if (!ent)
				m_hEntities[i] = g_particleEntityManager.AddParticleToTargetBone(name, targetID, effectBoneIndex, useEffectBoneRotation, offset);
			return;
		}
	}

	if (!m_numEntities)
	{
		m_next = m_prtList.m_next;
		m_prtList.m_next->m_prev = this;
		m_prev = &m_prtList;
		m_prtList.m_next = this;
		m_pObject = object;
	}

	m_ident[m_numEntities] = ident;
	m_hEntities[m_numEntities] = g_particleEntityManager.AddParticleToTargetBone(name, targetID, effectBoneIndex, useEffectBoneRotation, offset);
	m_numEntities++;
}

void CParticleBundle::RemoveAll(bool immediate)
{
	int i;

	if (m_numEntities)
	{
		m_prev->m_next = m_next;
		m_next->m_prev = m_prev;		
	}

	for (i = 0; i < m_numEntities; i++)
	{
		g_particleEntityManager.RemoveParticle(m_hEntities[i], immediate);	
		m_ident[i] = -1;
		m_hEntities[i] = -1;
	}
	m_numEntities = 0;
}

CParticleBundle CParticleBundle::m_prtList;

void CParticleBundle::Init()
{
	m_prtList.m_next = m_prtList.m_prev = &m_prtList;
}

void CParticleBundle::Free()
{
	CParticleBundle *next;
	for (CParticleBundle *ptr = m_prtList.m_next; ptr != &m_prtList; ptr = next)
	{
		next = ptr->m_next;

		ptr->RemoveAll();
	}
}

void CParticleBundle::FrameMove()
{
	CParticleBundle *next;
	for (CParticleBundle *ptr = m_prtList.m_next; ptr != &m_prtList; ptr = next)
	{
		next = ptr->m_next;
		// 프레임 넘버가 다르면 이번프레임에 보이지 않는 오브젝트다
		if (ptr->m_pObject->m_nFrameNumber != XSystem::m_nFrameNumber)
		{
			for (int i = 0; i < ptr->m_numEntities; i++)
			{
				CParticleEntity *ent;
				if (ptr->m_hEntities[i] != -1)
				{
					ent = g_particleEntityManager.GetEntityByHandle(ptr->m_hEntities[i]);
					if (ent && ent->m_visible)
						break;
				}
			}

			if (i == ptr->m_numEntities)
				ptr->RemoveAll(true);
		}
	}
}