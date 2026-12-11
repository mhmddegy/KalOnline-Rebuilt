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

def	c16, 1.0, 1.0, 1.0, 1.0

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

; Compute vertex position in the camera space - this is our texture coordinates
dp4 r0.x, r1, c0 
dp4 r0.y, r1, c1 
dp4 r0.z, r1, c2 

; Do the rest of texture transform (first part was combined with the camera matrix) 
rcp r0.z, r0.z 

mad oT1.x, r0.x, r0.z, c8.x
mad oT1.y, r0.y, r0.z, c8.y 

// mov oT0.xy, r2.xz    ; Copy input texture coordinates for the stage 0;
mad oT0.x, r2.x, c14.z, c14.x
mad oT0.y, r2.z, c14.z, c14.y
/*
sub r2, c15, r1
dp3 r3, r2, r2
rcp r3, r3.x
mul r2, r2, r3.x

mov r0, c16
sub r0.w, r0.y, r2.y
mov oD0, r0*/
mov oD0, c13

/* original
dcl_position v0
dcl_color v3	
dcl_texcoord v4

m4x4 oPos, v0, c3 ; transform position to the projection space

; Compute vertex position in the camera space - this is our texture coordinates
dp4 r0.x, v0, c0 
dp4 r0.y, v0, c1 
dp4 r0.z, v0, c2 

; Do the rest of texture transform (first part was combined with the camera matrix) 
rcp r0.z, r0.z 

mad oT1.x, r0.x, r0.z, c8.x
mad oT1.y, r0.y, r0.z, c8.y 

mov oT0.xy, v4     ; Copy input texture coordinates for the stage 0;

mov oD0, v3
*/