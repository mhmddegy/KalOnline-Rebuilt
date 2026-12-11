vs_1_1

dcl_position	v0
dcl_texcoord0	v1

dp4		oPos.x, c0, v0
dp4		oPos.y, c1, v0
dp4		oPos.z, c2, v0
dp4		oPos.w, c3, v0

add		oT0.xy, v1.xy, c4.xy
add		oT1.xy, v1.xy, c4.zw
add		oT2.xy, v1.xy, c5.xy
add		oT3.xy, v1.xy, c5.zw