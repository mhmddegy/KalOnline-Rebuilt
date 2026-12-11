
vs.1.1

;------------------------------------------------------------------------------
; v0 = position
; v1 = blend weights
; v2 = blend indices
; v3 = normal
; v4 = texture coordinates
;------------------------------------------------------------------------------

;------------------------------------------------------------------------------
; r0.w = Last blend weight
; r1 = Blend indices
; r2 = Temp position
; r3 = Temp normal
; r4 = Blended position in camera space
; r5 = Blended normal in camera space
;------------------------------------------------------------------------------

;------------------------------------------------------------------------------
; Constants specified by the app;
;
; c12-c95 = world-view matrix palette
; c8	  = specular color
; c7	  = diffuse color
; c6	  = ambient color
; c2-c5   = projection matrix
; c1	  = light direction
; c0	  = {1, power, 0, 1020.01};
;------------------------------------------------------------------------------

;------------------------------------------------------------------------------
; oPos	  = Output position
; oD0	  = Diffuse
; oD1	  = Specular
; oT0	  = texture coordinates
;------------------------------------------------------------------------------

dcl_position v0;
dcl_blendweight v1;
dcl_blendindices v2;
dcl_normal v3;
dcl_texcoord0 v4;

// Compensate for lack of UBYTE4 on Geforce3
mul r1,v2.zyxw,c0.wwww
//mul r1,v2,c0.wwww


//first compute the last blending weight
dp3 r0.w,v1.xyz,c0.xxx; 
add r0.w,-r0.w,c0.x

//Set 1
mov a0.x,r1.x
m4x3 r4.xyz,v0,c[a0.x + 12];
m3x3 r5.xyz,v3,c[a0.x + 12]; 

//blend them
mul r4.xyz,r4.xyz,v1.xxxx
mul r5.xyz,r5.xyz,v1.xxxx

//Set 2
mov a0.x,r1.y
m4x3 r2.xyz,v0,c[a0.x + 12];
m3x3 r3.xyz,v3,c[a0.x + 12];

//add them in
mad r4.xyz,r2.xyz,v1.yyyy,r4;
mad r5.xyz,r3.xyz,v1.yyyy,r5;
		
//Set 3
mov a0.x,r1.z
m4x3 r2.xyz,v0,c[a0.x + 12];
m3x3 r3.xyz,v3,c[a0.x + 12];

//add them in
mad r4.xyz,r2.xyz,v1.zzzz,r4;
mad r5.xyz,r3.xyz,v1.zzzz,r5;

//Set 4
mov a0.x,r1.w
m4x3 r2.xyz,v0,c[a0.x + 12];
m3x3 r3.xyz,v3,c[a0.x + 12];

//add them in
mad r4.xyz,r2.xyz,r0.wwww,r4;
mad r5.xyz,r3.xyz,r0.wwww,r5;

//compute position
mov r4.w,c0.x
m4x4 oPos,r4,c2

// normalize normals
dp3 r5.w, r5, r5;
rsq r5.w, r5.w;
mul r5, r5, r5.w;

; Do the lighting calculation
dp3 r1.x, r5, c1      ; normal dot light
dp3 r4.w, r4, r4		;
rsq r4.w, r4.w;
mul r4, r4, r4.w;		; normalized vertex from camera
add r4, -r4, c1			;
dp3 r4.w, r4, r4;
rsq r4.w, r4.w			; normalized halfwar vector
mul r4, r4, r4.w;
dp3 r1.y, r4, r5		; normal dot half
mov r1.w, c0.y			
lit r1, r1
mul r0, r1.y, c7      ; Multiply with diffuse
add r0, r0, c6        ; Add in ambient
min oD0, r0, c0.x     ; clamp if > 1
mul oD1, r1.z, c8	  ; Multiply with specular

; Copy texture coordinate
mov oT0, v4

; compute fog factor f = (fog_end - dist) * (1/(fog_end-fog_start))

add r0.x, -r4.z, c9.x
mul r1.x, r0.x, c9.y
max r1.x, r1.x, c0.z       ; clamp fog to > 0.0
min oFog, r1.x, c0.x     ; clamp fog to < 1.0
