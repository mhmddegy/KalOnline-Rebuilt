vs_1_1

dcl_position	v0
dcl_color		v1
dcl_texcoord0	v2

dp4		r0.x, c0, v0
dp4		r0.y, c1, v0
dp4		r0.z, c2, v0
dp4		r0.w, c3, v0
mov		oPos, r0

add		oT0, v2, c4.yz		// scroll bumpmap texture coordinates
mov		oT1, r0				// background texture coordinates (clip coordinates before divide by w)
mul		oT2, v1, c4.xxxx	// scale deform magnitude


