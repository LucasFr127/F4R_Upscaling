cbuffer DepthResolveConstants : register(b0)
{
	float2 SamplingExtent;
	float2 JitterUv;
	row_major float4x4 NearInverse;
	row_major float4x4 WorldProjection;
	uint ClipDepthEnabled;
	float3 ClipDepthPadding;
};

SamplerState LinearClamp : register(s0);

Texture2D<float4> RefractionSource : register(t0);
Texture2D<float> DepthSource : register(t1);

struct VSOutput
{
	float4 Position : SV_POSITION;
	float2 TexCoord : TEXCOORD0;
};

struct PSOutput
{
	float4 Refraction : SV_Target0;
	float Depth : SV_Depth;
};

bool LiesInFirstPersonRange(float a_depth)
{
	return a_depth <= 0.01;
}

float ProjectionFromPartition(float a_depth, bool a_firstPerson)
{
	return a_firstPerson ? a_depth * 100.0 : mad(a_depth, 1.01, -0.01);
}

float RestoreClipDepth(float a_depth, float2 a_ndc,
	row_major float4x4 a_nearInverse, row_major float4x4 a_worldProjection)
{
	if (a_depth >= 1.0)
		return 1.0;
	const bool firstPerson = LiesInFirstPersonRange(a_depth);
	const float projected = ProjectionFromPartition(a_depth, firstPerson);
	if (!firstPerson)
		return projected;
	const float4 view = mul(a_nearInverse, float4(a_ndc, projected, 1.0));
	const float4 clip = mul(a_worldProjection, view);
	return saturate(clip.z / clip.w);
}

PSOutput main(VSOutput a_input)
{
	uint width;
	uint height;
	DepthSource.GetDimensions(width, height);
	const float2 allocation = float2(width, height);
	const float2 sourceScale = SamplingExtent / allocation;
	const float2 maxSourceUv = (SamplingExtent - 0.5) / allocation;

	float2 uv = clamp(a_input.TexCoord * sourceScale, 0.0, maxSourceUv);
	uv = clamp(uv - JitterUv, 0.0, maxSourceUv);

	float depth = DepthSource.SampleLevel(LinearClamp, uv, 0);
	if (ClipDepthEnabled != 0)
	{
		const float2 activeUv = (uv * allocation) / SamplingExtent;
		const float2 ndc = activeUv * float2(2.0, -2.0) + float2(-1.0, 1.0);
		depth = RestoreClipDepth(depth, ndc, NearInverse, WorldProjection);
	}

	PSOutput output;
	output.Refraction = RefractionSource.SampleLevel(LinearClamp, uv, 0);
	output.Depth = depth;
	return output;
}
