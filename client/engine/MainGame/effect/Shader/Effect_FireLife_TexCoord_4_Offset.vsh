vs.1.1

;------------------------------------------------------------------------------
; v0 = position
; v1 = texture coordinates
;------------------------------------------------------------------------------

;------------------------------------------------------------------------------
; oPos	  = Output position
; oT0	  = texture coordinates
;------------------------------------------------------------------------------

dcl_position  v0
dcl_texcoord0 v1


; Transform vertex-position to clip-space
dp4 oPos.x, v0, c[0]
dp4 oPos.y, v0, c[1]
dp4 oPos.z, v0, c[2]
dp4 oPos.w, v0, c[3]

add oT0, c[10], v1
add oT1, c[11], v1
add oT2, c[12], v1
add oT3, c[13], v1

