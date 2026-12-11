#include "stdafx.h"
#include "XScript.h"
#include "Utility.h"
#include "Model.h"

namespace XScript
{
	CMesh	*m_pMesh;
	lisp::var	m_varParams;
	ID3DXEffect *m_pEffect;
	int	m_nCommand;
}
using namespace XScript;
using namespace lisp;

enum TOKEN { 
	// null
	TOKEN_NULL,
	// instruction
	TOKEN_CALL,
	TOKEN_EFFECT,
	TOKEN_SETINT,
	TOKEN_CREATETEXTURE,
	TOKEN_ASSERT,
	// function or predicate
	TOKEN_IF,
	TOKEN_LIST,
	TOKEN_VERTEXTYPE,
	TOKEN_PARAM,
	TOKEN_TEXTURENAME,
	TOKEN_BONECOUNT,
	TOKEN_ADD,
	TOKEN_SUB,
	TOKEN_MUL,
	TOKEN_DIV,
	TOKEN_MOD,
	TOKEN_GT,
	TOKEN_GE,
	TOKEN_LT,
	TOKEN_LE,
	TOKEN_LIGHTDIRECTION,
	TOKEN_PROJMATRIX,
	TOKEN_WORLDVIEWMATRIX,
	TOKEN_AMBIENTCOLOR,
	TOKEN_DIFFUSECOLOR,
	TOKEN_FOG,
	TOKEN_AND,
	TOKEN_OR,
	TOKEN_BIT_AND,
	TOKEN_BIT_OR,
};

struct TOKEN_DECL 
{
	const char *name;
	TOKEN token;
	int operator - (const char *str) const { return stricmp(name, str); }
};

TOKEN_DECL g_vTokenDecl[] = {
	//	case insensitive
	"ADD",				TOKEN_ADD,
	"AmbientColor",		TOKEN_AMBIENTCOLOR,
	"AND",				TOKEN_AND,
	"Assert",			TOKEN_ASSERT,
	"BIT-AND",			TOKEN_BIT_AND,
	"BIT-OR",			TOKEN_BIT_OR,
	"BoneCount",		TOKEN_BONECOUNT,
	"Call",				TOKEN_CALL,
	"CreateTexture",	TOKEN_CREATETEXTURE,
	"DiffuseColor",		TOKEN_DIFFUSECOLOR,
	"DIV",				TOKEN_DIV,
	"Effect",		TOKEN_EFFECT,
	"Fog",				TOKEN_FOG,
	"GE",			TOKEN_GE,
	"GT",			TOKEN_GT,
	"IF",			TOKEN_IF,
	"LE",			TOKEN_LE,
	"LightDirection", TOKEN_LIGHTDIRECTION,
	"List",			TOKEN_LIST,
	"LT",			TOKEN_LT,
	"MOD",			TOKEN_MOD,
	"MUL",			TOKEN_MUL,
	"OR",			TOKEN_OR,
	"Param",		TOKEN_PARAM,
	"ProjMatrix", TOKEN_PROJMATRIX,
	"SetInt",		TOKEN_SETINT,
	"SUB",			TOKEN_SUB,
	"TextureName",	TOKEN_TEXTURENAME,
	"VertexType",	TOKEN_VERTEXTYPE,
	"WorldViewMatrix", TOKEN_WORLDVIEWMATRIX,
};

class _cons_nofree : public _cons
{
public:
	_cons_nofree(var car, var cdr) : _cons(car, cdr) {}
	virtual void destroy() { m_cdr.destroy(); delete this; }
};

var CompileList(var varList);

struct SCRIPT_DECL {
	std::string name;
	lisp::var code;
	int operator - (const char *str) const { return name.compare(str); }
};

typedef std::vector<SCRIPT_DECL> SCRIPT_DECL_VECTOR;

SCRIPT_DECL_VECTOR g_vScriptDecl;

BOOL	XScript::CreateScript(lisp::var param)
{
	SCRIPT_DECL decl;
	decl.name = (LPCSTR) param.get(0);
	std::pair<SCRIPT_DECL_VECTOR::iterator, SCRIPT_DECL_VECTOR::iterator> range = 
		::equal_range(g_vScriptDecl.begin(), g_vScriptDecl.end(), decl.name.c_str());
	if (range.first != range.second) {
		BREAK();
		return FALSE;
	}
	decl.code = CompileList(param.get("code").cdr());
	g_vScriptDecl.insert(range.first, decl);
	return TRUE;
}

void	XScript::FreeScript()
{
	for (SCRIPT_DECL_VECTOR::iterator it = g_vScriptDecl.begin(); it != g_vScriptDecl.end(); it++) {
		it->code.destroy();
	}
}


TOKEN	ToToken(LPCSTR szName)
{
	TOKEN_DECL *pDecl = equal(g_vTokenDecl, &g_vTokenDecl[sizeof(g_vTokenDecl)/sizeof(TOKEN_DECL)], szName);
	if (pDecl == &g_vTokenDecl[sizeof(g_vTokenDecl)/sizeof(TOKEN_DECL)]) 
		return TOKEN_NULL;
	return pDecl->token;
}

var get(var varList, TOKEN token)
{
	for ( ; !varList.null(); ) {
		var v = varList.pop();
		if ((int) v.car() == token)
			return v;
	}
	return nil;
}

var CompileObject(var varObject)
{
	if (!varObject.consp())
		return varObject.copy();
	
	var car = varObject.pop();
	if (car.stringp()) {
		TOKEN token = ToToken(car);
		ASSERT(token != TOKEN_NULL);
		if (token == TOKEN_CALL) {

			LPCSTR szName = varObject.pop();
			var code;
			SCRIPT_DECL_VECTOR::iterator it = ::equal(g_vScriptDecl.begin(), g_vScriptDecl.end(), szName);
			if (it != g_vScriptDecl.end()) {
				code = it->code;
			}
			else {
				BREAK();
			}
			return new _cons(new _integer(token), new _cons_nofree(code, CompileList(varObject)));
		}
		return new _cons(new _integer(token), CompileList(varObject));
	}
	if (!car.listp()) 
		return new _cons(new _integer(TOKEN_LIST), new _cons(car, CompileList(varObject)));
	return new _cons(CompileObject(car), CompileList(varObject));
}

var CompileList(var varList)
{
	if (varList.null())
		return nil;
	var car = varList.pop();
	return new _cons(CompileObject(car), CompileList(varList));
}

var CompileMesh(var varMesh)
{
	var varAttribute = varMesh.pop();
	ASSERT(varMesh.null());
	LPCSTR szAttribute = varAttribute.pop();
	
	if (stricmp(szAttribute, "code") == 0) {
		return new _cons(CompileList(varAttribute), nil);
	}
	if (stricmp(szAttribute, "script") == 0) {
		LPCSTR szName = varAttribute.pop();
		SCRIPT_DECL_VECTOR::iterator it = ::equal(g_vScriptDecl.begin(), g_vScriptDecl.end(), szName);
		if (it == g_vScriptDecl.end()) {
			BREAK();
			return nil;
		}
		return new _cons_nofree(it->code, CompileList(varAttribute));
	}
	BREAK();
	return nil;
}

var XScript::CompileMeshes(var varMeshes)
{	
	var varOut;
	var *pOut = &varOut;
	for ( ; !varMeshes.null() ; ) {
		var varMesh = varMeshes.pop();
		*pOut = new _cons(
					new _cons(
						varMesh.car().copy(),
						CompileList(varMesh.cdr())),
					nil);
		pOut = &pOut->cdr();

	}
	return varOut;
}

static union { 
	char integer[sizeof(_integer)];
	char string[sizeof(_string)];
} 
g_buffer;

var var_int(int n)
{
	return new (&g_buffer) _integer(n);
}

var var_string(LPCSTR str)
{
	static std::string strBuffer;
	strBuffer = str;
	return new (&g_buffer) _string(strBuffer.c_str());
}

var eval(var expression)
{
	if (!expression.consp())
		return expression;

	var params = expression.cdr();
	
	TOKEN nFunction = (TOKEN) (int) expression.car();
	switch (nFunction) {
		case TOKEN_NULL:
			ASSERT(expression.car().listp());
			return expression;
		case TOKEN_LIST:
			return params;
		case TOKEN_IF:
			{
				int nCondition = eval(params.pop());
				if (!nCondition)
					params.pop();
				return eval(params.car());
			}
			break;
		case TOKEN_TEXTURENAME:
			return var_string(m_pMesh->GetTextureName((int) eval(params.pop())));
		case TOKEN_VERTEXTYPE:
			{
				return var_int(m_pMesh->m_nVertexType);
			}
		case TOKEN_PARAM:
			{
				int n = eval(params.pop());
				var varParams = m_varParams;
				m_varParams = varParams.car();
				var ret = eval(varParams.cdr().get(n));
				m_varParams = varParams;
				return ret;
			}
		case TOKEN_BONECOUNT:
			return var_int(m_pMesh->m_nBoneIndex);
		case TOKEN_ADD:
			{
				int n = 0;
				for ( ; !params.null() ; ) {
					n += (int) eval(params.pop());
				}
				return var_int(n);
			}
		case TOKEN_SUB:
			{
				int n = eval(params.pop());
				if (params.null()) 
					n = -n;
				for ( ; !params.null() ; ) {
					n -= (int) eval(params.pop());
				}
				return var_int(n);
			}
		case TOKEN_MUL:
			{
				int n = 1;
				for ( ; !params.null() ; ) {
					n *= (int) eval(params.pop());
				}
				return var_int(n);
			}
		case TOKEN_DIV:
			{
				int n = eval(params.pop());
				for ( ; !params.null() ; ) {
					n /= (int) eval(params.pop());
				}
				return var_int(n);
			}
		case TOKEN_MOD:
			{
				int n = eval(params.pop());
				n %= (int) eval(params.pop());
				return var_int(n);
			}
		case TOKEN_GT:
			{
				int i = eval(params.pop());
				for ( ; !params.null(); ) {
					int j = eval(params.pop());
					if (!(i > j))
						return var_int(0);
					i = j;
				}
				return var_int(1);
			}
		case TOKEN_GE:
			{
				int i = eval(params.pop());
				for ( ; !params.null(); ) {
					int j = eval(params.pop());
					if (!(i >= j))
						return var_int(0);
					i = j;
				}
				return var_int(1);
			}
		case TOKEN_LT:
			{
				int i = eval(params.pop());
				for ( ; !params.null(); ) {
					int j = eval(params.pop());
					if (!(i < j))
						return var_int(0);
					i = j;
				}
				return var_int(1);
			}
		case TOKEN_LE:
			{
				int i = eval(params.pop());
				for ( ; !params.null(); ) {
					int j = eval(params.pop());
					if (!(i <= j))
						return var_int(0);
					i = j;
				}
				return var_int(1);
			}
			
		case TOKEN_AND:
			{
				for ( ; !params.null(); ) {
					int i = eval(params.pop());
					if (!i)
						return var_int(0);
				}
				return var_int(1);
			}
		case TOKEN_OR:
			{
				for ( ; !params.null(); ) {
					int i = eval(params.pop());
					if (i)
						return var_int(1);
				}
				return var_int(0);
			}
		case TOKEN_BIT_AND:
			{
				int n = ~0;
				for ( ; !params.null() ; ) {
					n &= (int) eval(params.pop());
				}
				return var_int(n);
			}
		case TOKEN_BIT_OR:
			{
				int n = 0;
				for ( ; !params.null() ; ) {
					n |= (int) eval(params.pop());
				}
				return var_int(n);
			}
	}
	BREAK();
	return nil;
}

struct SetIntRecord
{
	TOKEN	token;
	D3DXHANDLE	hParameter;
	INT	n;
};

struct SetXRecord
{
	TOKEN	token;
	D3DXHANDLE	hParameter;
};

union CommandRecord
{
	TOKEN m_nInstruction;
	SetIntRecord SetInt;
	SetXRecord	SetX;
};

void	CMesh::PrepareCode(var varCode)
{
	for ( ; !varCode.null(); ) {
		var command = varCode.pop();
		var params = command.cdr();
		TOKEN nInstruction = (TOKEN) (int) command.car();
		switch(nInstruction) {
			case TOKEN_NULL:
				ASSERT(command.car().listp());
				PrepareCode(command);
				continue;
			case TOKEN_CALL:
				{
					_cons varParams(XScript::m_varParams, params.cdr());
					XScript::m_varParams = &varParams;
					PrepareCode(params.car());
					XScript::m_varParams = varParams.car();
				}
				continue;
			case TOKEN_IF:
				{
					int nCondition = eval(params.pop());
					if (!nCondition) 
						params.pop();
					_cons list(params.car(), nil);
					PrepareCode(&list);
				}
				continue;
			case TOKEN_CREATETEXTURE:
				{
					DWORD nIndex = eval(params.pop());
					LPCSTR szTexture = eval(params.pop());
					LoadTexture(nIndex, szTexture, CTexture::NO_CACHE);
				}
				continue;
			case TOKEN_EFFECT:
				{
					LPCSTR szEffect = eval(params.pop());
					LoadEffect(szEffect);
				}
				continue;
			case TOKEN_ASSERT:
				{
					int nPredicate = eval(params.pop());
					if (nPredicate == 0) {
						BREAK();
						return;
					}
				}
				continue;
		}
		XScript::m_nCommand++;
	}
}
void	CMesh::PrepareScript(var varMeshes)
{
	var varMesh;
	for ( ; ; ) {
		if (varMeshes.null())
			return;
		varMesh = varMeshes.pop();
		var varNames = varMesh.pop();
		if (!varNames.listp()) {
			if (stricmp(varNames, m_szName) == 0) 
				goto found;
		}
		else if (varNames.null()) {
			goto found;
		}
		else {
			for ( ; ; ) {
				if (stricmp(varNames.pop(), m_szName) == 0)
					goto found;
				if (varNames.null())
					break;
			}
		}
	}

found:

	m_varScript = varMesh;

	XScript::m_pMesh = this;
	XScript::m_nCommand = 0;

	PrepareCode(varMesh);
	if (XScript::m_nCommand) {
		m_pCommand = (char *) malloc(sizeof(CommandRecord) * XScript::m_nCommand);
		m_nCommand = XScript::m_nCommand;
	}	
}

void	CMesh::GenerateCode(var varCode)
{
	CommandRecord *pCommand = (CommandRecord *) m_pCommand + XScript::m_nCommand;
	for ( ; !varCode.null(); ) {
		var command = varCode.pop();
		TOKEN nInstruction = (TOKEN) (int) command.car();
		var params = command.cdr();
		switch(nInstruction) {
			default:
				continue;
			case TOKEN_NULL:
				ASSERT(command.car().listp());
				GenerateCode(command);
				continue;
			case TOKEN_CALL:
				{
					_cons varParams(XScript::m_varParams, params.cdr());
					XScript::m_varParams = &varParams;
					GenerateCode(params.car());
					XScript::m_varParams = varParams.car();

				}
				continue;
			case TOKEN_IF:
				{
					int nCondition = eval(params.pop());
					if (!nCondition) 
						params.pop();
					_cons list(params.car(), nil);
					GenerateCode(&list);
				}
				continue;
			case TOKEN_SETINT:
				{
					LPCSTR szName = eval(params.pop());
					((SetIntRecord *) pCommand)->hParameter = m_pEffect->GetParameterByName(NULL, szName); 
					ASSERT(((SetIntRecord *) pCommand)->hParameter);
					((SetIntRecord *) pCommand)->n = eval(params.pop()); 
				}
				break;
			case TOKEN_LIGHTDIRECTION:
			case TOKEN_WORLDVIEWMATRIX:
			case TOKEN_PROJMATRIX:
			case TOKEN_AMBIENTCOLOR:
			case TOKEN_DIFFUSECOLOR:
			case TOKEN_FOG:
				{
					LPCSTR szName = eval(params.pop());
					((SetXRecord *) pCommand)->hParameter = m_pEffect->GetParameterByName(NULL, szName);
					ASSERT(((SetIntRecord *) pCommand)->hParameter);
				}
				break;
		}
		pCommand->m_nInstruction = nInstruction;
		pCommand++;
		XScript::m_nCommand++;
	}
}

void	CMesh::GenerateScript()
{

	XScript::m_pMesh = this;
	XScript::m_pEffect = m_pFX ? m_pFX->m_pEffect : 0;

	XScript::m_nCommand = 0;
	GenerateCode(m_varScript);
	ASSERT(m_nCommand == XScript::m_nCommand);
	if (XScript::m_pEffect)
		m_dwFlags = (m_dwFlags & ~(F_FIXEDBLEND|F_VSBLEND)) | CMesh::F_EFFECT;
}

void	CMesh::ExecuteScript()
{
	ID3DXEffect *pEffect = m_pFX ? m_pFX->m_pEffect : 0;
	CommandRecord *pCommand = (CommandRecord *) m_pCommand;
	CommandRecord *pEnd = pCommand + m_nCommand;
	for ( ; pCommand != pEnd; pCommand++) {
		switch (pCommand->m_nInstruction) {
			default:
				BREAK();
				break;
			case TOKEN_SETINT:
				pEffect->SetInt(((SetIntRecord *) pCommand)->hParameter, ((SetIntRecord *) pCommand)->n);
				break;
			case TOKEN_LIGHTDIRECTION:
				pEffect->SetVector(((SetXRecord *) pCommand)->hParameter, 
					&D3DXVECTOR4(-XSystem::m_vLightView.x, -XSystem::m_vLightView.y, -XSystem::m_vLightView.z, 0));
				break;
			case TOKEN_WORLDVIEWMATRIX:
				{
					D3DXMATRIXA16	vMatrix[MODEL_MAX_BONEINDEX];
					for (int i = 0 ; i < m_nBoneIndex; i++) {
						D3DXMatrixTranspose(&vMatrix[i], &CModel::s_vMatrixTrans[m_pBoneIndex[i]]);
					}
					pEffect->SetMatrixArray(((SetXRecord *) pCommand)->hParameter, 
						vMatrix, m_nBoneIndex);
				}
				break;
			case TOKEN_PROJMATRIX:
				pEffect->SetMatrix(((SetXRecord *) pCommand)->hParameter, 
					&XSystem::m_mProj);
				break;
			case TOKEN_AMBIENTCOLOR:
				pEffect->SetVector(((SetXRecord *) pCommand)->hParameter, 
					(D3DXVECTOR4*) &XSystem::m_material.Ambient);
				break;
			case TOKEN_DIFFUSECOLOR:
				pEffect->SetVector(((SetXRecord *) pCommand)->hParameter, 
					(D3DXVECTOR4*) &XSystem::m_material.Diffuse);
				break;
			case TOKEN_FOG:
				pEffect->SetVector(((SetXRecord *) pCommand)->hParameter, 
					&D3DXVECTOR4(XSystem::m_fogEnd, 0, 0, 0));
				break;
		}
	}

	if (pEffect) {
		UINT	nPass;
		pEffect->Begin(&nPass, 0);

		for (UINT i = 0; i < nPass; i++) {
#if (D3D_SDK_VERSION > 31) // 9.0c
			pEffect->BeginPass(i);
#else
			pEffect->Pass(i);
#endif
			XSystem::m_pDevice->DrawIndexedPrimitive(m_nFaceType, 0, 0, m_nVertex, 0, m_nFace);

#if (D3D_SDK_VERSION > 31) // 9.0c
			pEffect->EndPass();
#endif
		}
		pEffect->End();
	}
	else
		XSystem::m_pDevice->DrawIndexedPrimitive(m_nFaceType, 0, 0, m_nVertex, 0, m_nFace);

}
