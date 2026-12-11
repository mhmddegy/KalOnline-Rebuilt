//-----------------------------------------------------------------------------
// File: ShadowMap.fx
//
// Desc: Effect file for high dynamic range cube mapping sample.
//
// Copyright (c) Microsoft Corporation. All rights reserved.
//-----------------------------------------------------------------------------


#define SHADOW_SIZE 128
//#define FAST

float4x4 g_mWorldViewProj;
float4x3 g_mToLightProj;  // Transform from model space to light projection space
texture  g_txShadow;
float	g_fColor;
float	g_fMaxDistance;

sampler2D g_samShadow =
sampler_state
{
    Texture = <g_txShadow>;
#ifdef	FAST
    MinFilter = Linear;
    MagFilter = Linear;
#else
    MinFilter = Point;
    MagFilter = Point;
#endif
    MipFilter = Point;
    AddressU = Clamp;
    AddressV = Clamp;
};




//-----------------------------------------------------------------------------
// Vertex Shader: VertScene
// Desc: Process vertex for scene
//-----------------------------------------------------------------------------
void VertScene( float4 iPos : POSITION,
                out float4 oPos : POSITION,
                out float3 vPosLight : TEXCOORD0 )
{
    //
    // Transform position to screen space
    //
    oPos = mul( iPos, g_mWorldViewProj);

    //
    // Transform the position to light projection space, or the
    // projection space as if the camera is looking out from
    // the spotlight.
    //
    vPosLight = mul( iPos, g_mToLightProj );
}




//-----------------------------------------------------------------------------
// Pixel Shader: PixScene
// Desc: Process pixel (do per-pixel lighting) for enabled scene
//-----------------------------------------------------------------------------
float4 PixScene(float3 vPosLight : TEXCOORD0 ) : COLOR
{
    // Pixel is in lit area. Find out if it's
    // in shadow using 2x2 percentage closest filtering

	// transform to texel space

	//read in bilerp stamp, doing the shadow checks
#ifdef	FAST
	float tex = tex2D( g_samShadow, vPosLight.xy) - vPosLight.z;
	float LightAmount = ( tex < 0)? g_fColor: 0.0f;  
#else
	float tex = tex2D( g_samShadow, vPosLight.xy + float2(-0.5/SHADOW_SIZE, -0.5/SHADOW_SIZE)) - vPosLight.z;
	float2 texelpos = SHADOW_SIZE * vPosLight.xy + float2(0.5, 0.5);
	
	// Determine the lerp amounts           
	float2 lerps = frac( texelpos );
	float sourcevals[4];
	sourcevals[0] = ( tex < 0)? g_fColor: 0.0f;  
	sourcevals[1] = (tex2D( g_samShadow, vPosLight.xy + float2(0.5/SHADOW_SIZE, -0.5/SHADOW_SIZE) )  < vPosLight.z )? g_fColor: 0.0f;  
	sourcevals[2] = (tex2D( g_samShadow, vPosLight.xy + float2(-0.5/SHADOW_SIZE, 0.5/SHADOW_SIZE) ) < vPosLight.z )? g_fColor: 0.0f;  
	sourcevals[3] = (tex2D( g_samShadow, vPosLight.xy + float2(0.5/SHADOW_SIZE, 0.5/SHADOW_SIZE) )  < vPosLight.z )? g_fColor: 0.0f;  
	
	// lerp between the shadow values to calculate our light amount
	float LightAmount = lerp( lerp( sourcevals[0], sourcevals[1], lerps.x ),
								lerp( sourcevals[2], sourcevals[3], lerps.x ),
								lerps.y );
#endif
	clip(float2(1.0 - vPosLight.z, tex + g_fMaxDistance));
    return float4(LightAmount, LightAmount, LightAmount, LightAmount);
}


//-----------------------------------------------------------------------------
// Technique: RenderScene
// Desc: Renders scene objects
//-----------------------------------------------------------------------------
technique RenderScene
{
    pass p0
    {
        VertexShader = compile vs_1_1 VertScene();
        PixelShader = compile ps_2_0 PixScene();
		AlphaBlendEnable = True;
		AlphaTestEnable = True;
		AlphaRef = 8;
		SrcBlend = Zero;
		DestBlend = InvSrcAlpha;
    }
}




