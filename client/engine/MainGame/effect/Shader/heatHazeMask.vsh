vs_1_1

dcl_position	v0
dcl_color		v1
dcl_texcoord0	v2

def		c5, 2.5, 2.5, 0.0, 0.0
def		c6, 0.02, 0.02, 0.02, 0.0

dp4		r0.x, c0, v0
dp4		r0.y, c1, v0
dp4		r0.z, c2, v0
dp4		r0.w, c3, v0
mov		oPos, r0

mov		oT0, v2					// heat haze alpha mask texture coordinates
add		oT1, v2, c4.yz			// scroll bumpmap texture coordinates
mov		r1, c4.yz
mad		oT2, v2, c5.xy, r1.xy	// scale & scroll bumpmap texture coordinates 2
mov		oT3, r0					// background texture coordinates (clip coordinates before divide by w)

// scale deform magnitude
//rcp		r2.x, r0.w
//mul		r1, r0.z, r2.x
//min		r1, r1, c6
//mul		r1, r1, c4.x
mov		oD0, c4.x



