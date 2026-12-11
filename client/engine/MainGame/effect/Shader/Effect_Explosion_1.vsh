; This code does the particle updates based on time
;	that is passed in through a constant
;

//#include "constants.h"
#define	CVP_LIGHT_DIRECTION			0

#define CV_WORLDVIEWPROJ_0			1
#define CV_WORLDVIEWPROJ_1			2
#define CV_WORLDVIEWPROJ_2			3
#define CV_WORLDVIEWPROJ_3			4

#define CV_WORLD_0					5
#define CV_WORLD_1					6
#define CV_WORLD_2					7
#define CV_WORLD_3					8

#define CV_EYE_POSITION				9
#define CV_CONVENIENCE				10

#define CV_ZERO						c[CV_CONVENIENCE].x
#define CV_HALF						c[CV_CONVENIENCE].y
#define CV_ONE						c[CV_CONVENIENCE].z
#define CV_TWO						c[CV_CONVENIENCE].w

#define CV_PERIODOCITY				11

#define CV_SCREEN_WH				12

#define CV_TABLE_MULTIPLIER			13

#define CV_PARTICLE_CONSTANTS		16

// start of particle constant area
#define CV_PARVAR_DIRECTION_TIME		16
#define CV_PARVAR_SPIN_TIME				17
#define CV_PARVAR_VELOCITY_TIME			18
#define CV_PARVAR_WEIGHT_TIME			19
#define CV_PARVAR_COLOR_TRANSP_TIME		20

#define CV_PARVAR_DIRECTION_LOC			21
#define CV_PARVAR_DIRECTION_0			c[a0.x + CV_PARVAR_DIRECTION_LOC + 0]
#define CV_PARVAR_DIRECTION_1			c[a0.x + CV_PARVAR_DIRECTION_LOC + 1]

#define CV_PARVAR_SV_LOC				26
#define CV_PARVAR_SPIN					c[a0.x + CV_PARVAR_SV_LOC + 0].x
#define CV_PARVAR_SPIN_ACCELERATION		c[a0.x + CV_PARVAR_SV_LOC + 0].y
#define CV_PARVAR_VELOCITY				c[a0.x + CV_PARVAR_SV_LOC + 0].z
#define CV_PARVAR_ACCELERATION			c[a0.x + CV_PARVAR_SV_LOC + 0].w

#define	CV_PARVAR_VW_LOC				30
#define CV_PARVAR_PREV_VELOCITY			c[a0.x + CV_PARVAR_VW_LOC + 0].x
#define CV_PARVAR_WEIGHT				c[a0.x + CV_PARVAR_VW_LOC + 0].y
#define CV_PARVAR_GRAVITY				c[a0.x + CV_PARVAR_VW_LOC + 0].z
#define CV_PARVAR_PREV_WEIGHT			c[a0.x + CV_PARVAR_VW_LOC + 0].w

#define CV_PARVAR_SPINC_LOC				34
#define CV_PARVAR_PREV_SPIN				c[a0.x + CV_PARVAR_SPINC_LOC].x
#define CV_PARVAR_ALIGN_DIR				c[a0.x + CV_PARVAR_SPINC_LOC].y
#define CV_PARVAR_NOT_ALIGN_DIR			c[a0.x + CV_PARVAR_SPINC_LOC].z

#define CV_PARVAR_COLOR_TRANSP_LOC		38
#define CV_PARVAR_COLOR_TRANSP_0		c[a0.x + CV_PARVAR_COLOR_TRANSP_LOC + 0]
#define CV_PARVAR_COLOR_TRANSP_1		c[a0.x + CV_PARVAR_COLOR_TRANSP_LOC + 1]


#define CV_PARVAR_STIMES				43
#define CV_PARVAR_DIRECTION_START_TIME	c[a0.x + CV_PARVAR_STIMES].x
#define CV_PARVAR_COLOR_START_TIME		c[a0.x + CV_PARVAR_STIMES].y
#define CV_PARVAR_DIRECTION_DELTA_TIME	c[a0.x + CV_PARVAR_STIMES].z
#define CV_PARVAR_COLOR_DELTA_TIME		c[a0.x + CV_PARVAR_STIMES].w


#define CV_PI_DATA						47
#define CV_PI							c[CV_PI_DATA].x
#define CV_PI_TABLE_HALF				c[CV_PI_DATA].y
#define CV_2PI							c[CV_PI_DATA].z
#define CV_ONE_OVER_2PI					c[CV_PI_DATA].w

#define CV_PI_TABLE1					c[CV_PI_DATA+1]
#define CV_PI_TABLE2					c[CV_PI_DATA+2]


///////////////////////////////////////////////////////////

#define PARTICLE_POSITION		v0.xyz
#define PARTICLE_VELOCITY		v0.w
#define PARTICLE_DIRECTION		v1.xyz
#define PARTICLE_WEIGHT			v1.w
#define PARTICLE_SPIN			v2.x
#define PARTICLE_XYOFFSET		v2.yz
#define PARTICLE_START_TIME		v2.w
#define	PARTICLE_INIT_ALIGN		v3.x
#define PARTICLE_DUMMY			v3.y
#define PARTICLE_TEXTURE_COORD	v3.zw

#define DEST_TEX_COORD			oT0
#define DEST_COLOR_DIFFUSE		oD0

#define DEST_INTERP_DIRECTION	r2
#define DEST_INTERP_SPIN		r3.xy
#define DEST_INTERP_SPINX		r3.x
#define DEST_INTERP_SPINY		r3.y
#define DEST_INTERP_VELOCITY	r3.w
#define DEST_INTERP_WEIGHT		r3.z
#define DEST_INTERP_COLOR		r4

#define PERIODOCITY				r7.x
#define PERIODOCITY_SQR			r7.y

	vs.1.1

	dcl_position0      v0;
	dcl_position1      v1;
	dcl_position2      v2;
	dcl_position3      v3;


	add	r0, c[CV_PERIODOCITY].x, PARTICLE_START_TIME
	// see if time is > particle start time
	sge	r11, r0, CV_ZERO
	mul	r7, r11, r0
	// square periodocity
	mul	r7.y, r7.x, r7.x

	// set 1's where PERIODOCITY > timestamps
	sge	r0, PERIODOCITY, c[CV_PARVAR_DIRECTION_TIME]
	sge	r1, PERIODOCITY, c[CV_PARVAR_SPIN_TIME]
	sge	r2, PERIODOCITY, c[CV_PARVAR_VELOCITY_TIME]
	sge	r3, PERIODOCITY, c[CV_PARVAR_WEIGHT_TIME]
	sge r4, PERIODOCITY, c[CV_PARVAR_COLOR_TRANSP_TIME]

	// create indices to look up into tables
	dp3	r5.x, r0, CV_ONE
	dp3	r5.y, r1, CV_ONE
	dp3	r5.z, r2, CV_ONE
	dp3	r5.w, r3, CV_ONE
	dp3	r6.x, r4, CV_ONE

	// lookup direction interpolant
	mov	a0.x, r5.x
	sub	r1, PERIODOCITY, CV_PARVAR_DIRECTION_START_TIME
	mov	r0, CV_PARVAR_DIRECTION_1
	mul	r8, r1, CV_PARVAR_DIRECTION_DELTA_TIME
	sub	r9, r0, CV_PARVAR_DIRECTION_0
	mad	DEST_INTERP_DIRECTION, r8, r9, CV_PARVAR_DIRECTION_0

	// calculate spin tn = periodocity, a = acceleration, v0 = initial spin
	//	c = vertex multiplier
	// spin = c * ((v0 * tn) + (1/2 * a * tn^2) + lastSpin end solution)
	mov	a0.x, r5.y
	mul	r8, PERIODOCITY_SQR, CV_PARVAR_SPIN_ACCELERATION
	mov r9, CV_PARVAR_PREV_SPIN
	mad	r0, PERIODOCITY, CV_PARVAR_SPIN, r9
	mad	r1, r8, CV_HALF, r0

	mul	r1, r1, PARTICLE_SPIN
	// scale to by PI and add in intial alignment rotation
	mad r1, r1, CV_PI, PARTICLE_INIT_ALIGN

	// convert spin to 2d vector, x = cos(angle) * x + sin(angle) * y, y = -sin(angle) * x + cos(angle) * y

	// bring argument into -pi .. +pi range
	mad	r0.x, r1.x, CV_ONE_OVER_2PI, CV_PI_TABLE_HALF
	expp r0.y, r0.x
	mad	r0.x, r0.y, CV_2PI, -CV_PI
	// generate 1, (r0.x)^2 .. (r0.x)^6 taylor series, r2.xyzw
	dst	r8.xy, r0.x, r0.x
	mul	r8.z, r8.y, r8.y
	mul	r8.w, r8.y, r8.z

	// generate r0.x, (r0.x)^3 .. (r0.x)^7 taylor series
	mul	r0, r8, r0.x

	// compute sin(r0.x)
	dp4	r0.y, r0, CV_PI_TABLE2
	// now compute cos(r0.x)
	dp4	r0.x, r8, CV_PI_TABLE1

	// make -sin
	mov	r0.z, -r0.y
	// zero out w component
	slt	r0.w, r0, r0

	dp3	DEST_INTERP_SPINX, r0.xyww, PARTICLE_XYOFFSET
	dp3	DEST_INTERP_SPINY, r0.zxww, PARTICLE_XYOFFSET

	// calculate velocity tn = periodocity, a = acceleration, v0 = initial velocity
	//	c = vertex multiplier
	// velocity = c * ((v0 * tn) + (1/2 * a * tn^2) + lastVelocity end solution)
	mov	a0.x, r5.z
	mul	r8, PERIODOCITY_SQR, CV_PARVAR_ACCELERATION
	mov r9, CV_PARVAR_PREV_VELOCITY
	mad	r0, PERIODOCITY, CV_PARVAR_VELOCITY, r9
	mad	DEST_INTERP_VELOCITY, r8, CV_HALF, r0

	// calculate weight tn = periodocity, g = gravity, v0 = initial weight (velocity)
	//	c = vertex multiplier
	// weightvelocity = c * ((v0 * tn) + (1/2 * g * tn^2) + lastWeight end solution)
	mov	a0.x, r5.w
	mul	r8, PERIODOCITY_SQR, CV_PARVAR_GRAVITY
	mov r9, CV_PARVAR_PREV_WEIGHT
	mad	r0, PERIODOCITY, CV_PARVAR_WEIGHT, r9
	mad	DEST_INTERP_WEIGHT, r8, CV_HALF, r0

	// finally, lookup color interpolant
	mov	a0.x, r6.x
	sub	r1, PERIODOCITY, CV_PARVAR_COLOR_START_TIME
	mov	r0, CV_PARVAR_COLOR_TRANSP_1
	mul	r8, r1, CV_PARVAR_COLOR_DELTA_TIME
	sub	r9, r0, CV_PARVAR_COLOR_TRANSP_0
	mad	DEST_INTERP_COLOR, r8, r9, CV_PARVAR_COLOR_TRANSP_0

	// add time step direction to initial direction
	add	r5, DEST_INTERP_DIRECTION, PARTICLE_DIRECTION

	// multiply velocity * accleration (velocity scale)
	mul	r10, PARTICLE_VELOCITY, DEST_INTERP_VELOCITY
	// no multiply velocity * direction
	mul	r0, r10, r5

	// calculate weight * gravity
	mul	r9, DEST_INTERP_WEIGHT, PARTICLE_WEIGHT
	// make direction vector in y only, first zero out everything
	mov	r6, CV_ZERO
	// now multiply y direction * gravity/weight calculation, but only affect r6.y
	mul	r6.y, -CV_ONE, r9

	// add (velocity * direction) + (gravity(weight) * y-direction)
	add	r8, r0, r6

	// now add in position
	add	r1, r8, PARTICLE_POSITION

	// don't update position yet, if not time not > 0.0f
	mul	r1, r1, r11
	mov r1.w, CV_ONE


;transform position
	dp4 r0.x, r1, c[CV_WORLDVIEWPROJ_0]
	dp4 r0.y, r1, c[CV_WORLDVIEWPROJ_1]
	dp4 r0.z, r1, c[CV_WORLDVIEWPROJ_2]
	dp4 r0.w, r1, c[CV_WORLDVIEWPROJ_3]

	add	r0.xy, r0.xy, DEST_INTERP_SPIN
	mov	oPos, r0

; Output texture coordinates
	; alpha contains fadeout value/ color
	mul DEST_COLOR_DIFFUSE, r11, DEST_INTERP_COLOR
    mov	DEST_COLOR_DIFFUSE.x, CV_ONE
    mov	DEST_COLOR_DIFFUSE.y, CV_ONE
    mov	DEST_COLOR_DIFFUSE.z, CV_ONE

	mov DEST_TEX_COORD.xy, PARTICLE_TEXTURE_COORD
	mov	DEST_TEX_COORD.zw, CV_ONE
