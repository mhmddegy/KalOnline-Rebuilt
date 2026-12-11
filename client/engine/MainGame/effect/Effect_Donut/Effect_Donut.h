#ifndef _EFFECT_DONUT_H_INCLUDED_
#define _EFFECT_DONUT_H_INCLUDED_

#include "../../XSystem.h"

void DrawDonut(D3DXVECTOR3 &origin, float radius1, float radius2, float offsetY1, float offsetY2, int tess, 
			   CTexture *texture, D3DCOLOR color, float alpha, float tilingFactor = 4.f, float scrollTime = 0.f);

#endif