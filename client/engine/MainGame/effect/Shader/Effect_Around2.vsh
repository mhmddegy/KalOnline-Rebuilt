
// #include "shader_constants.h"

// the screen projection
// lifespan, current time, 1.0f/lifespan, lives_elapsed
#define CV_TIME			0	
// origin of particle system in view space
#define CV_ORIGIN		1	
// gravity vector of particle system in view space
#define CV_GRAVITY		2	
// current wind vector in view space
#define CV_WIND			3	
// location of particle system attractor in view space
#define CV_MAGNET		4	

// r,g,b,a of starting vertex colors
#define CV_COLOR_A		5	
// r,g,b,a of ending vertex colors
#define CV_COLOR_B		6	
// starting and ending scale and rotation for the particle
#define CV_SCALE_AND_SPIN	7	
// starting and ending pull of the magnet location
#define CV_MAGNET_EFFECT	8	
// starting and ending pull of the wind direction
#define CV_WIND_EFFECT		9	

// x,y offset and U,V coordinates of vertex 0
#define CV_VERTEX_0		13	
// x,y offset and U,V coordinates of vertex 1
#define CV_VERTEX_1		14	
// x,y offset and U,V coordinates of vertex 2
#define CV_VERTEX_2		15	


// particle weights (trajectory, gravity, wind, magnet) 
#define CV_TRAJECTORY_ACCEL		16	
#define CV_GRAVITY_ACCEL		17	

#define CV_TRAJECTORY_SPEED		19	
#define CV_MAGNET_STRENGTH		20	

// #define CV_WORLDVIEW_0 23
// #define CV_WORLDVIEW_1 24
// #define CV_WORLDVIEW_2 25
// #define CV_WORLDVIEW_3 26

#define CV_PROJ_0 30
#define CV_PROJ_1 31
#define CV_PROJ_2 32
#define CV_PROJ_3 33

// sizeof vector table (16), sizeof sincos table (32), ?? ,?? 
#define CV_CONSTANTS	37

// most powerful light data
#define CV_LIGHT1_POSITION		38
#define CV_LIGHT1_DIFFUSE		39
#define CV_LIGHT1_ATTENUATION	40
#define CV_LIGHT1_RANGE			41

// average of all additional lights
#define CV_LIGHT2_POSITION		42
#define CV_LIGHT2_DIFFUSE		43
#define CV_LIGHT2_ATTENUATION	44
#define CV_LIGHT2_RANGE			45

#define CV_SINCOS_TABLE_0			48
#define CV_SINCOS_TABLE_1			49
#define CV_SINCOS_TABLE_2			50
#define CV_SINCOS_TABLE_3			51
#define CV_SINCOS_TABLE_4			52
#define CV_SINCOS_TABLE_5			53
#define CV_SINCOS_TABLE_6			54
#define CV_SINCOS_TABLE_7			55
#define CV_SINCOS_TABLE_8			56
#define CV_SINCOS_TABLE_9			57
#define CV_SINCOS_TABLE_10			58
#define CV_SINCOS_TABLE_11			59
#define CV_SINCOS_TABLE_12			60
#define CV_SINCOS_TABLE_13			61
#define CV_SINCOS_TABLE_14			62
#define CV_SINCOS_TABLE_15			63
#define CV_SINCOS_TABLE_16			64
#define CV_SINCOS_TABLE_17			65
#define CV_SINCOS_TABLE_18			66
#define CV_SINCOS_TABLE_19			67
#define CV_SINCOS_TABLE_20			68
#define CV_SINCOS_TABLE_21			69
#define CV_SINCOS_TABLE_22			70
#define CV_SINCOS_TABLE_23			71
#define CV_SINCOS_TABLE_24			72
#define CV_SINCOS_TABLE_25			73
#define CV_SINCOS_TABLE_26			74
#define CV_SINCOS_TABLE_27			75
#define CV_SINCOS_TABLE_28			76
#define CV_SINCOS_TABLE_29			77
#define CV_SINCOS_TABLE_30			78
#define CV_SINCOS_TABLE_31			79

#define CV_UV_TABLE_V0_FRAME0		80
#define CV_UV_TABLE_V0_FRAME1		81
#define CV_UV_TABLE_V0_FRAME2		82
#define CV_UV_TABLE_V0_FRAME3		83
#define CV_UV_TABLE_V1_FRAME0		84
#define CV_UV_TABLE_V1_FRAME1		85
#define CV_UV_TABLE_V1_FRAME2		86
#define CV_UV_TABLE_V1_FRAME3		87
#define CV_UV_TABLE_V2_FRAME0		88
#define CV_UV_TABLE_V2_FRAME1		89
#define CV_UV_TABLE_V2_FRAME2		90
#define CV_UV_TABLE_V2_FRAME3		91

// Vertex components
// (x_direction, y_direction, z_direction, [vertex number + birthtime])
// the last parameter is the whole number of the vertex (0,1, or 2) plus the fraction part of the birth offset (0-0.999)
#define V_PARTICLE	v0 

// origin is used by particle shader #2 as the birth position
#define V_ORIGIN	v1 


; Vertex components
; (x_direction, y_direction, z_direction, [vertex number + birthtime])
; the last parameter is the whole number of the vertex (0,1, or 2) plus the birth offset (0-0.999)
; V_PARTICLE	v0 

#define direction r0
#define lifescale r1
#define halflife r2
#define lifetime r3

#define traj_weight r4
#define grav_weight r5
#define weight2 r6
#define weight3 r7

#define temp1 r8
#define temp2 r9
#define temp3 r10
#define temp4 r11
#define origin r11

vs.1.1

;
; section 1: Load and setup data
;

;
; Transform direction vector into view space
;

dcl_position0      v0;
dcl_position1      v1;

mul temp1, V_PARTICLE, c[CV_TRAJECTORY_SPEED]

; dp3 direction.x, temp1, c[CV_WORLDVIEW_0]
; dp3 direction.y, temp1, c[CV_WORLDVIEW_1]
; dp3 direction.z, temp1, c[CV_WORLDVIEW_2]
mov direction, temp1
slt direction.w, direction.x, direction.x

; Transform Origin to view space
; dp4 origin.x, V_ORIGIN, c[CV_WORLDVIEW_0]
; dp4 origin.y, V_ORIGIN, c[CV_WORLDVIEW_1]
; dp4 origin.z, V_ORIGIN, c[CV_WORLDVIEW_2]
; dp4 origin.w, V_ORIGIN, c[CV_WORLDVIEW_3]
mov origin, V_ORIGIN

;
; compute time. Add our birthtime offset (held as the fractional part of V_PARTICLE.w)
; to the current time held in c[CV_TIME].w. The fractional part of the result is our current
; lifescale in the range (0-0.999). To get this value, we use expp to strip away the whole part
; of the number, leaving just the fractional part in time.y
; 
add temp1, V_PARTICLE, c[CV_TIME]
expp lifescale, temp1

; now compute our life time in seconds by multiplying the particle lifespan held in c[CV_TIME].x
; with our scalar lifescale
mul lifetime, lifescale.y, c[CV_TIME].x

; we also need to store our half-life in terms of seconds. To do this, we multiply our 
; fractional lifescale by half the particle lifetime in seconds - which is held in c[CV_TIME].y
; halflife is stored in the w component only, all other components are zero'ed so we can easily
; combine this register with the accleration values during their load
slt halflife, direction, direction
mul halflife.w, lifescale.y, c[CV_TIME].y


;
; section 2: compute movement scalars
;
; we use the pseudo function "position = (vector * lifetime)*(acceleration^halflife)" 
; to approximate a position from a vector, time value and acceleration rate. 
;

; load in the acceleration rates into the y component, and set the w component to the 
; half-life value using the add function, since accel.w = 0 and halflife.xyz = 0 we can do this
; shuffle with the add function
add temp1, c[CV_TRAJECTORY_ACCEL], halflife
add temp2, c[CV_GRAVITY_ACCEL], halflife

; compute (acceleration ^ half_life) and store the result as 'weights'. the results are in the z component
lit traj_weight, temp1
lit grav_weight, temp2

; scale direction and gravity vectors by the elasped time in seconds
mul direction, direction, lifetime;
mul temp1, c[CV_GRAVITY], lifetime;

; adjust direction and gravity by weight powers, sum them together and offset by the origin position in view space
mad direction, direction, traj_weight.z, origin
mad direction.xyz, temp1, grav_weight.z, direction

;
; section 3
; at this point, we have calcualted the position of the particle in view space using trajectory and gravity
; we can now add additional modifiers for wind shear and magnetic pull. This section is completely optional.
;

; calc magnet position
add temp3, c[CV_MAGNET], -direction
mul temp3, temp3, c[CV_MAGNET_STRENGTH]

; calc magnet pull
mad temp1, c[CV_MAGNET_EFFECT].y, lifescale.y, c[CV_MAGNET_EFFECT].x

; apply magnet pull
mad direction.xyz, temp3, temp1, direction

; calc wind strength
mad temp1, c[CV_WIND_EFFECT].y, lifescale.y, c[CV_WIND_EFFECT].x

; apply wind pull
mad direction.xyz, c[CV_WIND], temp1, direction


;
; section 4
;
; what we have computed at this point is the location of the particle's center. If you were using point sprites,
; you could stop here and send this data. however, we use rotating triangles as our particles, so we need to look
; up our offset from the center, rotate and scale accordingly to get the final triangle corner
;

; compute the scale and rotation for this particle
mad temp1, c[CV_SCALE_AND_SPIN].yyww, lifescale.y, c[CV_SCALE_AND_SPIN].xxzz

; apply the scale to the vertex offset and store in temp2 with z and w set to 0
mov a0.x, V_PARTICLE.w
mul temp2, c[a0.x + CV_VERTEX_0], temp1.x
slt temp2.zw, temp2, temp2

; output tex coords while we have the address loaded
;mov oT0.xy, c[a0.x + CV_VERTEX_0].zw
;mov oT1.xy, c[a0.x + CV_VERTEX_0].zw

; scale rotation angle to 0-32 range (constants.y = 1/32) to determine lookup value
mul temp4, temp1.z, c[CV_CONSTANTS].y
expp temp3, temp4
add temp3, temp4, - temp3
mul temp3, temp3, c[CV_CONSTANTS].x
add temp4, temp1.z, -temp3

; rotate offset vector using sinecos table
mov a0.x, temp4.y
dp3 temp3.x, temp2, c[a0.x + CV_SINCOS_TABLE_0].xy
dp3 temp3.y, temp2, c[a0.x + CV_SINCOS_TABLE_0].zw

; now we can add the xy offset to the position
add direction.xy, direction, temp3

; now transform viewspace position to screen and output
dp4 oPos.x, direction, c[CV_PROJ_0]
dp4 oPos.y, direction, c[CV_PROJ_1]
dp4 oPos.z, direction, c[CV_PROJ_2]
dp4 oPos.w, direction, c[CV_PROJ_3]

;
; section 5
;
; set the color and UV coordinates
;

; compute the color for this particle
mov temp1, c[CV_COLOR_B] 
mad oD0, temp1, lifescale.y, c[CV_COLOR_A]

; set the proper UV coordinates

; we need to get the whole part of V_PARTICLE.w
expp temp1, V_PARTICLE.w
add temp1, V_PARTICLE.w, -temp1.y

; multiply the vector number by four to get the lookup position
mul temp1, temp1.y, c[CV_CONSTANTS].z

; add our timescale multiplied by four to get the lookup offset
mad temp2, lifescale.y, c[CV_CONSTANTS].z, temp1

mov a0.x, temp2.x
mov oT0.xy, c[a0.x + CV_UV_TABLE_V0_FRAME0].xy
