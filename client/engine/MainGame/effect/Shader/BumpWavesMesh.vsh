vs.1.1

; c0-c2 = view inverse
; c3-c6 = proj*view
; c8 = t offset

; c9 = vertex position left top
; c10 = vertex position right top
; c11 = vertex position left bottom
; c12 = vertex position right bottom

; c13 = diffuse
; c14 = distortion transform , x = offset_x, y = offset_y, z = scale

dcl_position	v0
dcl_normal		v1
dcl_texcoord0	v2

m4x4 oPos, v0, c3 ; transform position to the projection space

; Compute vertex position in the camera space - this is our texture coordinates
dp4 r0.x, v0, c0 
dp4 r0.y, v0, c1 
dp4 r0.z, v0, c2 

; Do the rest of texture transform (first part was combined with the camera matrix) 
rcp r0.z, r0.z 

mad oT1.x, r0.x, r0.z, c8.x
mad oT1.y, r0.y, r0.z, c8.y 

// mov oT0.xy, r2.xz    ; Copy input texture coordinates for the stage 0;
mad oT0.x, r2.x, c14.z, c14.x
mad oT0.y, r2.z, c14.z, c14.y

mov oD0, c13