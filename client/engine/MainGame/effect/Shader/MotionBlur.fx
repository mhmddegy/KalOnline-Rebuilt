//
// Shaders used by the MotionBlur D3D sample
//
// Note: This effect file does not work with EffectEdit.
//

VertexShader MotionBlur = asm
{
    vs.1.1

    dcl_position0 v0   // v0 = position
    dcl_normal0 v1   // v1 = normal
    dcl_texcoord0 v2   // v2 = texture coordinate

    // The following constants are set externally
    // c0 ...c3  = world matrix, previous frame
    // c4 ...c7  = world matrix, current frame
    // c8 ...c11 = projection matrix
    // c12.x     = trail length
    // c12.y     = 0
    // c12.z     = 1
    // c12.w     = Weapon Value

    //-------------------------------------------------------------------------
    // POSITION
    //-------------------------------------------------------------------------

    m4x4 r0, v0, c0
    // r0.xyz = POSITION of previous frame

    m4x4 r1, v0, c4
    // r1.xyz = POSITION of current frame

    m3x3 r2.xyz, v1, c4
    // r2.xyz = N = NORMAL of current frame

    sub r3, r1, r0
    dp3 r4.x, r3.xyz, r3.xyz
    rsq r4.x, r4.x
    mul r3, r3, r4.x
    dp3 r4.x, r2.xyz, r3.xyz
    // r3.xyz = M = normalized moving vector
    // r4.x = (N dot M)

    slt r4.y, r4.x, c12.y
    mul r4.y, r4.y, c12.x
    mad r1.xyz, -r3, r4.y, r1
    // if N points toward M, leave current POSITION unchanged
    // else                , offset current POSITION with (-M * trail length)

	// Weapon Value
	slt r1.w, v0.z, c12.w

    m4x4 oPos, r1, c8

    // POSITION in clipping space

    //-------------------------------------------------------------------------
    // DIFFUSE
    //-------------------------------------------------------------------------

    mov oD0.xyz, -r2.z

    // oD0.xyz = DIFFUSE color, assuming fixed light direction (0, 0, -1)

    sge oD0.w, r4.x, c12.y  // oD0.w = (r4.x >= 0 ? 1 : 0 )
    // if (N dot M) < 0, oD0.w = 0
    // else            , oD0.w = 1
    ; Copy texture coordinate
	mov oT0, v2
};

VertexShader NoMotionBlur = asm
{
    vs.1.1

    dcl_position0 v0   // v0 = position
    dcl_normal0   v1   // v1 = normal
    dcl_texcoord0 v2   // v2 = texture coordinate

    // The following constants are set externally
    // c4 ...c7  = world matrix, current frame
    // c8 ...c11 = projection matrix
    // c12.z     = 1

    //-------------------------------------------------------------------------
    // POSITION
    //-------------------------------------------------------------------------

    m4x4 r1, v0, c4
    m4x4 oPos, r1, c8

    //-------------------------------------------------------------------------
    // DIFFUSE
    //-------------------------------------------------------------------------

    m3x3 r2.xyz, v1, c4

    mov oD0.xyz, -r2.z
    mov oD0.w, c12.z
    // oD0.xyz = DIFFUSE color, assuming fixed light direction (0, 0, -1)
    // oD0.w   = 1.0f = alpha (opaque)
    ; Copy texture coordinate
	mov oT0, v2
};

technique MotionBlur
{
    pass p0
    {
        VertexShader = (MotionBlur);
        AlphaBlendEnable = True;
        SrcBlend = SrcAlpha;
        DestBlend = One;//InvSrcAlpha;
    }
    //pass p1
    //{
    //    VertexShader = (NoMotionBlur);
    //}
}
