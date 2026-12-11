// #include "Constants2.h"
// #define CV_WORLDVIEWPROJ_0   c0
// #define CV_WORLDVIEWPROJ_1   c1
// #define CV_WORLDVIEWPROJ_2   c2
// #define CV_WORLDVIEWPROJ_3   c3

// #define CV_UV_OFFSET_TO_USE  c4

// #define IN_POS      v0
// #define IN_NRM      v1
// #define IN_DIFFUSE  v2
// #define IN_TC0      v3

vs.1.1

#define	CV_CONSTS_1		    5

#define CV_T0_OFFSET		10
#define CV_T1_OFFSET		11
#define CV_T2_OFFSET		12
#define CV_T3_OFFSET		13

;------------------------------------------------------------------------------
; v0 = position
; v1 = normal
; v2 = diffuse
; v3 = texture coordinates
;------------------------------------------------------------------------------

;------------------------------------------------------------------------------
; oPos	  = Output position
; oD0	  = Diffuse
; oD1	  = Specular
; oT0	  = texture coordinates
;------------------------------------------------------------------------------

dcl_position  v0;
dcl_normal    v1;
dcl_color     v2;
dcl_texcoord0 v3;


// Transform vertex-position to clip-space
dp4 oPos.x, v0, c[0]
dp4 oPos.y, v0, c[1]
dp4 oPos.z, v0, c[2]
dp4 oPos.w, v0, c[3]

// c[CV_CONSTS_1]
// x = 0
// y = 0.5
// z = 1
// w = 2.0f

// If you want to distort the texture coordinate
//   offsets by multiplying them, set r0 here to
//   the multiplication factor, otherwise set it
//   to 1.0

mov r0, c[CV_CONSTS_1].z

// copy uv-coordinates to all four texture stages
//   and offset them according to the offsets indexed
//   by a0 and the _BASE value for each set of offsets.

mad oT0, r0, c[CV_T0_OFFSET], v3
mad oT1, r0, c[CV_T1_OFFSET], v3
mad oT2, r0, c[CV_T2_OFFSET], v3
mad oT3, r0, c[CV_T3_OFFSET], v3

mov oD0, v2
