vs.1.1

; v0.x = u
; v0.y = v
; v0.z = 1-u
; v0.w = 1-v

; c0-c2 = view inverse
; c3-c6 = proj*view
; c8 = t offset

; c9 = vertex position left top
; c10 = vertex position right top
; c11 = vertex position left bottom
; c12 = vertex position right bottom

; c13 = diffuse
; c14 = distortion transform , x = offset_x, y = offset_y, z = scale

dcl_position v0
dcl_psize v1

// DEF
def c15, 1.2, 0.1, 0, 0 //x = cos( x) 에 곱해질 값, y = 버텍스로 코사인값을 구하기 전에 곱할 값..( 이값을 작게 하면 코사인 한 구간에 더 많은 버텍스가 영향을 받는다)

def c16, 3.1415926535897932384626433832795,    0.5, 6.283185307179586476925286766559, 	0.15915494309189533576888376337251
def c17, 1.0f, -0.5, 0.041666666666666666666666666666667,  -0.0013888888888888888888888888888889
def c18, 1.0f, -0.16666666666666666666666666666667, 0.0083333333333333333333333333333333, -0.0001984126984126984126984126984127

mul r2, c9, v0.x
mul r3, c10, v0.z
add r1, r2, r3

mul r3, c11, v0.x
mul r4, c12, v0.z
add r2, r3, r4

mul r3, r1, v0.y
mul r4, r2, v1.x
add r1, r3, r4

m4x4 r2, r1, c3 ; transform position to the projection space
mov oPos, r2

mov r4, r1 //r1 = 월드공간 물 버텍스
mul r4.x, c15.y, r4.x
add r4.x, r4.x, c14.x ; c14.x = [ 0 ~ 2*PI]

// If you are less interested in precision, 
// but need more speed and do not have space in the constant memory, 
// this simple Taylor-series expansion might do the trick.  It computes cos() and sin() at the same time.
// http://developer.nvidia.com/docs/IO/1320/ATT/WhereIsThatVertexShaderInstruction.doc
; scalar r3.x = cos(r4.x), r3.y = sin(r4.x)
mad  r3.x,  r4.x, c16.w,  c16.y	; bring argument into ?pi, .., +pi range
expp r3.y,  r3.x
mad  r3.x,  r3.y, c16.z, -c16.x
dst  r2.xy, r3.x, r3.x		; generate 1, (r0.x)^2, .. (r0.x)^6
mul  r2.z,  r2.y, r2.y
mul  r2.w,  r2.y, r2.z
mul  r3,    r2,   r3.x		; generate r0.x, (r0.x)^3, .., (r0.x)^7
dp4  r3.y,  r3,   c18		; compute sin(r0.x)
dp4  r3.x,  r2,   c17		; compute cos(r0.x)

mad r1.xyz, r3.x, c15.x, r1.xyz

// 외곡을 버텍스에 적용
;m4x4 r2, r1, c3 ; transform position to the projection space
;mov oPos, r2

; Compute vertex position in the camera space - this is our texture coordinates
dp4 r0.x, r1, c0 
dp4 r0.y, r1, c1 
dp4 r0.z, r1, c2 

; Do the rest of texture transform (first part was combined with the camera matrix) 
rcp r0.z, r0.z 

mad oT1.x, r0.x, r0.z, c8.x
mad oT1.y, r0.y, r0.z, c8.y 

mov oD0, c13