#ifndef _EFFECT_POLYLINE_H_INCLUDED_
#define _EFFECT_POLYLINE_H_INCLUDED_

#include "../../XSystem.h"

typedef struct polyLinePoint_s {
	D3DXVECTOR3			point;			// 위치
	D3DXVECTOR3			cameraDir;		// 카메라 단위 벡터
	D3DXVECTOR3			tangentDir;		// 접선 단위 벡터
	float				alpha;			// 알파
} polyLinePoint_t;

/**
 *  선과 관련된 이펙트 처리 함수
 * \param *points 
 * \param numPoints 
 * \param *texture 
 * \param color 
 * \param tilingFactor 
 * \param lineWidth 
 * \param scrollTime 
 */
void DrawPolyLine(polyLinePoint_t *points, int numPoints, const CTexture *texture, D3DCOLOR color, 
				  float tilingFactor = 1.0f, float lineWidth = 2.0f, float scrollTime = 0.0f);

#endif