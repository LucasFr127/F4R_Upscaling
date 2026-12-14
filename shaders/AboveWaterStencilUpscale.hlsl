cbuffer NearestExtentConstants : register(b0)
{
	float2 SamplingExtent;
};

Texture2D<uint2> StencilSource : register(t0);

struct VSOutput
{
	float4 Position : SV_POSITION;
	float2 TexCoord : TEXCOORD0;
};

void main(VSOutput a_input)
{
	uint width;
	uint height;
	StencilSource.GetDimensions(width, height);
	const uint2 source = min(
		uint2(a_input.Position.xy * (SamplingExtent / float2(width, height))),
		uint2(SamplingExtent) - 1);
	if (StencilSource[source].g != 255)
		discard;
}
