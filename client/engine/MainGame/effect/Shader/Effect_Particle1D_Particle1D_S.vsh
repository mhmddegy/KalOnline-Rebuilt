// #include "Constants.h"
// def c[CV_BINARYCONSTANTS], 0.5f, 0.25f, 0.125f, 0.0625f	// c0: 1/2, 1/4, 1/8, 1/16

// #define CV_WORLDVIEWPROJ_0	0
// #define CV_WORLDVIEWPROJ_1	1
// #define CV_WORLDVIEWPROJ_2	2
// #define CV_WORLDVIEWPROJ_3	3
// // (0.5 0.25 0.125 0.0625)
// #define CV_BINARYCONSTANTS	4
// #define CV_TESTCONSTANTS	22


vs.1.1

dcl_position0     v0; // inFromPos
dcl_position1     v1; // inToPos
dcl_position2     v2; // radian D3DXVECTOR4(inFromSize,-inFromSize,0,0)
dcl_position3     v3; // D3DXVECTOR3(inFromSize,inToSize,invlen)

// transform this position						// r0
//
//dp4 r0.x, v0, c[0]
//dp4 r0.y, v0, c[1]
//dp4 r0.z, v0, c[2]
//dp4 r0.w, v0, c[3]
m4x4 r0, v0, c0

// transform other position						// r1
//
//dp4 r1.x, v1, c[0]
//dp4 r1.y, v1, c[1]
//dp4 r1.z, v1, c[2]
//dp4 r1.w, v1, c[3]
m4x4 r1, v1, c0

// perspective transform
rcp r4.xy,r0.z
mul r2.xy,r0.xy,r4.xy							// r2.xy: r0.xy/r0.z

rcp r4.xy,r1.z
mul r3.xy,r1.xy,r4.xy							// r3.xy: r1.xy/r1.z

// vector between P0 and P1 (2D view)
sub r4.xy,r2.xy,r3.xy



// 2D distance between positions				// r8.x
//
slt r4.z,r2.x,r2.x								// ignore z component
dp3 r4.z,r4,r4
rsq r4.w,r4.z									// r4.w: 1/length

// normalize
mul r4.xy,r4.xy,r4.w

mul r8.x,r4.w,r4.z								// r8.x: length = sqrt( sqr(r2.x-r3.x)+sqr(r2.y-r3.y) )


// move corners with radius0 and radius1
mov r5.xy,v2.x
mad r0.xy,r4.xy,r5.xy,r0.xy						// extend horizontal

mov r5.xy,-v3.y
mad r1.xy,r4.xy,r5.xy,r1.xy						// extend horizontal


rcp r11.xy,r0.z
mul r2.xy,r0.xy,r11.xy							// r2.xy: r0.xy/r0.z

rcp r11.xy,r1.z
mul r3.xy,r1.xy,r11.xy							// r3.xy: r1.xy/r1.z

// vector between P0 and P1 (2D view)
sub r11.xy,r2.xy,r3.xy
slt r11.z,r2.x,r2.x								// ignore z component
dp3 r11.z,r11,r11
rsq r11.w,r11.z									// r11.w: 1/length

mul r8.x, r11.w, r8.x




mov r5.xy,v2.y
mul r6.xy,r4.xy,r5.xy
add r0.x,r0.x,r6.y
add r0.y,r0.y,-r6.x								// extend vertical

mov oPos,r0

//fac=r8.x/(r8.x+v3.x+v3.y)
//fac=1/(1+v3.x/r8.x+v3.y/r8.x)
//fac=1/(1+v3.x*r4.w+v3.y*r4.w)

mul r8.x,r8.x,v3.z


mul r8.x,c[22].y,r8.x


// get length in a 4 bit binary form			// r3.x: ( bit3, bit2, bit1, bit0 )
//
sge r3.x, r8.x, c[4].x			// r3.x: 0 or 1, bit 3
mad r8.x, r3.x,-c[4].x, r8.x	// r8.x: length has lost a bit

sge r3.y, r8.x, c[4].y			// r3.x: 0 or 1, bit 2
mad r8.x, r3.y,-c[4].y, r8.x	// r8.x: length has lost a bit

sge r3.z, r8.x, c[4].z			// r3.x: 0 or 1, bit 1
mad r8.x, r3.z,-c[4].z, r8.x	// r8.x: length has lost a bit

sge r3.w, r8.x, c[4].w			// r3.x: 0 or 1, bit 0

// recombine bits for adressing in 4x4 array
mad r3.x,r3.x,c[4].x,v2.w
mad oT0.y,r3.y,c[4].y,r3.x

mad r3.z,r3.z,c[4].x,v2.z
mad oT0.x,r3.w,c[4].y,r3.z

