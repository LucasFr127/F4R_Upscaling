struct VSOutput
{
	float4 Position : SV_POSITION;
	float2 TexCoord : TEXCOORD0;
};

VSOutput main(uint a_vertexId : SV_VertexID)
{
	VSOutput output;
	const float2 corner = float2((a_vertexId << 1) & 2, a_vertexId & 2);
	output.TexCoord = corner;
	output.Position = float4(corner * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
	return output;
}
