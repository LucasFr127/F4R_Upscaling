cbuffer NearestExtentConstants : register(b0)
{
	float2 SamplingExtent;
};

Texture2D<float2> MotionSource : register(t0);
Texture2D<float4> MaterialSource : register(t1);
Texture2D<float4> VatsSource : register(t2);

struct VSOutput
{
	float4 Position : SV_POSITION;
	float2 TexCoord : TEXCOORD0;
};

struct PSOutput
{
	float2 Motion : SV_Target0;
	float4 Material : SV_Target1;
	float4 Vats : SV_Target2;
};

PSOutput main(VSOutput a_input)
{
	uint width;
	uint height;
	MotionSource.GetDimensions(width, height);
	const uint2 source = min(
		uint2(a_input.Position.xy * (SamplingExtent / float2(width, height))),
		uint2(SamplingExtent) - 1);

	PSOutput output;
	output.Motion = MotionSource[source];
	output.Material = MaterialSource[source];
	output.Vats = VatsSource[source];
	return output;
}
