#if	defined(SKINMESH0)
	#define RIGID
#elif	defined(SKINMESH1)
	#define BLEND1
#elif	defined(SKINMESH2)
	#define BLEND2
#elif	defined(SKINMESH3)
	#define BLEND3
#elif	defined(SKINMESH4)
	#define BLEND4
#elif 	defined(SPECULAR0)
	#define RIGID
	#define SPECULAR
#elif 	defined(SPECULAR1)
	#define BLEND1
	#define SPECULAR
#elif	defined(SPECULAR2)
	#define BLEND2
	#define SPECULAR
#elif	defined(SPECULAR3)
	#define BLEND3
	#define SPECULAR
#elif	defined(SPECULAR4)
	#define BLEND4
	#define SPECULAR
#elif	defined(SHADOW0)
	#define RIGID
	#define SHADOW
#elif	defined(SHADOW1)
	#define BLEND1
	#define SHADOW
#elif	defined(SHADOW2)
	#define BLEND2
	#define SHADOW
#elif	defined(SHADOW3)
	#define BLEND3
	#define SHADOW
#elif	defined(SHADOW4)
	#define BLEND4
	#define SHADOW
#else
	#error Undefined 
	Undefined
#endif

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
; c0	  = {1, power, 0, 765.01};
; c1	  = light direction
; c2-c5   = projection matrix
; c6	  = ambient color
; c7	  = diffuse color
; c8	  = specular color
; c9      = {fog_end, fog_ratio, 0, 0 }
; c12-c95 = world-view matrix palette
;------------------------------------------------------------------------------
;------------------------------------------------------------------------------
; oPos	  = Output position
; oD0	  = Diffuse
; oD1	  = Specular
; oT0	  = texture coordinates
;------------------------------------------------------------------------------

dcl_position v0;
#ifndef	RIGID
	#ifndef	BLEND1
		dcl_blendweight v1;
	#endif
	dcl_blendindices v2;
#endif
dcl_normal v3;
dcl_texcoord0 v4;

// Compensate for lack of UBYTE4 on Geforce3
#ifndef	RIGID
	mul r1,v2.zyxw,c0.wwww
	//mul r1,v2,c0.wwww
#endif


//first compute the last blending weight
#ifdef	BLEND4
	dp3 r0.w,v1.xyz,c0.xxx 
	sub r0.w,c0.x,r0.w
#elif defined(BLEND3)
	sub r0.w,c0.x,v1.x
	sub r0.w,r0.w,v1.y
#elif defined(BLEND2)
	sub r0.w,c0.x,v1.x; 
#endif

#ifdef	RIGID
	m4x3 r4.xyz,v0,c12;
	#ifndef	SHADOW
		m3x3 r5.xyz,v3,c12; 
	#endif
#else
	//Set 1
	mov a0.x,r1.x
	m4x3 r4.xyz,v0,c[a0.x + 12];
	#ifndef	SHADOW
		m3x3 r5.xyz,v3,c[a0.x + 12]; 
	#endif

	#ifndef	BLEND1
		//blend them
		mul r4.xyz,r4.xyz,v1.xxxx
		#ifndef	SHADOW
			mul r5.xyz,r5.xyz,v1.xxxx
		#endif

		//Set 2
		mov a0.x,r1.y
		m4x3 r2.xyz,v0,c[a0.x + 12];
		#ifndef	SHADOW
			m3x3 r3.xyz,v3,c[a0.x + 12];
		#endif

		#ifndef	BLEND2
			//add them in
			mad r4.xyz,r2.xyz,v1.yyyy,r4;
			#ifndef	SHADOW
				mad r5.xyz,r3.xyz,v1.yyyy,r5;
			#endif
					
			//Set 3
			mov a0.x,r1.z
			m4x3 r2.xyz,v0,c[a0.x + 12];
			#ifndef	SHADOW
				m3x3 r3.xyz,v3,c[a0.x + 12];
			#endif

			#ifndef	BLEND3
				//add them in
				mad r4.xyz,r2.xyz,v1.zzzz,r4;
				#ifndef	SHADOW
					mad r5.xyz,r3.xyz,v1.zzzz,r5;
				#endif

				//Set 4
				mov a0.x,r1.w
				m4x3 r2.xyz,v0,c[a0.x + 12];
				#ifndef	SHADOW
					m3x3 r3.xyz,v3,c[a0.x + 12];
				#endif
			#endif
		#endif

		//add them in
		mad r4.xyz,r2.xyz,r0.wwww,r4;
		#ifndef	SHADOW
			mad r5.xyz,r3.xyz,r0.wwww,r5;
		#endif
	#endif
#endif

//compute position
#ifdef	SHADOW
	mov r4.w,c0.x
	mov oPos, r4
	mov oD0, r4.z
#else
	mov r4.w,c0.x
	m4x4 oPos,r4,c2

	// normalize normals
	dp3 r5.w, r5, r5;
	rsq r5.w, r5.w;
	mul r5, r5, r5.w;

	; Do the lighting calculation
	#ifndef	SPECULAR
		dp3 r1.x, r5, c1      ; normal dot light
		//lit r1, r1
		//mul r0, r1.y, c8      ; Multiply with diffuse
		max r1.x, r1.x, c0.z
		mul r0, r1.x, c7      ; Multiply with diffuse
		add r0, r0, c6        ; Add in ambient
		min oD0, r0, c0.x     ; clamp if > 1
		mov oD1, c0.zzzz     ; output specular
	#else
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
	#endif

	; Copy texture coordinate
	mov oT0, v4

	mul r2, r4.z, r4.z
	mul r3, r2, c9.x
	exp r1, r3

//	add r0.x, -r4.z, c9.x
//	mul r1.x, r0.x, c9.y
	
	max r1.x, r1.x, c0.z       ; clamp fog to > 0.0
	min oFog, r1.x, c0.x     ; clamp fog to < 1.0	
#endif

