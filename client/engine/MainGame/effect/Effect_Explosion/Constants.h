/******************************************************************************

  Copyright (C) 1999, 2000 NVIDIA Corporation
  This file is provided without support, instruction, or implied warranty of any
  kind.  NVIDIA makes no guarantee of its fitness for a particular purpose and is
  not liable under any circumstances for any damages or loss whatsoever arising
  from the use or inability to use this file or items derived from it.

******************************************************************************/


#define	CVP_LIGHT_DIRECTION			0

#define CV_WORLDVIEWPROJ_0			1
#define CV_WORLDVIEWPROJ_1			2
#define CV_WORLDVIEWPROJ_2			3
#define CV_WORLDVIEWPROJ_3			4

#define CV_WORLD_0					5
#define CV_WORLD_1					6
#define CV_WORLD_2					7
#define CV_WORLD_3					8

#define CV_EYE_POSITION				9
#define CV_CONVENIENCE				10

#define CV_ZERO						c[CV_CONVENIENCE].x
#define CV_HALF						c[CV_CONVENIENCE].y
#define CV_ONE						c[CV_CONVENIENCE].z
#define CV_TWO						c[CV_CONVENIENCE].w

#define CV_PERIODOCITY				11

#define CV_SCREEN_WH				12

#define CV_TABLE_MULTIPLIER			13

#define CV_PARTICLE_CONSTANTS		16

// start of particle constant area
#define CV_PARVAR_DIRECTION_TIME		16
#define CV_PARVAR_SPIN_TIME				17
#define CV_PARVAR_VELOCITY_TIME			18
#define CV_PARVAR_WEIGHT_TIME			19
#define CV_PARVAR_COLOR_TRANSP_TIME		20

#define CV_PARVAR_DIRECTION_LOC			21
#define CV_PARVAR_DIRECTION_0			c[a0.x + CV_PARVAR_DIRECTION_LOC + 0]
#define CV_PARVAR_DIRECTION_1			c[a0.x + CV_PARVAR_DIRECTION_LOC + 1]

#define CV_PARVAR_SV_LOC				26	
#define CV_PARVAR_SPIN					c[a0.x + CV_PARVAR_SV_LOC + 0].x
#define CV_PARVAR_SPIN_ACCELERATION		c[a0.x + CV_PARVAR_SV_LOC + 0].y
#define CV_PARVAR_VELOCITY				c[a0.x + CV_PARVAR_SV_LOC + 0].z
#define CV_PARVAR_ACCELERATION			c[a0.x + CV_PARVAR_SV_LOC + 0].w

#define	CV_PARVAR_VW_LOC				30
#define CV_PARVAR_PREV_VELOCITY			c[a0.x + CV_PARVAR_VW_LOC + 0].x
#define CV_PARVAR_WEIGHT				c[a0.x + CV_PARVAR_VW_LOC + 0].y
#define CV_PARVAR_GRAVITY				c[a0.x + CV_PARVAR_VW_LOC + 0].z
#define CV_PARVAR_PREV_WEIGHT			c[a0.x + CV_PARVAR_VW_LOC + 0].w

#define CV_PARVAR_SPINC_LOC				34
#define CV_PARVAR_PREV_SPIN				c[a0.x + CV_PARVAR_SPINC_LOC].x
#define CV_PARVAR_ALIGN_DIR				c[a0.x + CV_PARVAR_SPINC_LOC].y
#define CV_PARVAR_NOT_ALIGN_DIR			c[a0.x + CV_PARVAR_SPINC_LOC].z

#define CV_PARVAR_COLOR_TRANSP_LOC		38
#define CV_PARVAR_COLOR_TRANSP_0		c[a0.x + CV_PARVAR_COLOR_TRANSP_LOC + 0]
#define CV_PARVAR_COLOR_TRANSP_1		c[a0.x + CV_PARVAR_COLOR_TRANSP_LOC + 1]


#define CV_PARVAR_STIMES				43
#define CV_PARVAR_DIRECTION_START_TIME	c[a0.x + CV_PARVAR_STIMES].x
#define CV_PARVAR_COLOR_START_TIME		c[a0.x + CV_PARVAR_STIMES].y
#define CV_PARVAR_DIRECTION_DELTA_TIME	c[a0.x + CV_PARVAR_STIMES].z
#define CV_PARVAR_COLOR_DELTA_TIME		c[a0.x + CV_PARVAR_STIMES].w


#define CV_PI_DATA						47
#define CV_PI							c[CV_PI_DATA].x
#define CV_PI_TABLE_HALF				c[CV_PI_DATA].y
#define CV_2PI							c[CV_PI_DATA].z
#define CV_ONE_OVER_2PI					c[CV_PI_DATA].w

#define CV_PI_TABLE1					c[CV_PI_DATA+1]
#define CV_PI_TABLE2					c[CV_PI_DATA+2]



