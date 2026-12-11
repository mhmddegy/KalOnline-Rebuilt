#pragma once
#include "lisp.h"

class CMesh;

namespace XScript
{
	BOOL	CreateScript(lisp::var param);	
	void	FreeScript();

	lisp::var CompileMeshes(lisp::var varMeshes);

}
