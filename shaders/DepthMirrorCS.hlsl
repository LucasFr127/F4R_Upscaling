Texture2D<float> DepthSource : register(t0);
RWTexture2D<float> DepthTarget : register(u0);

[numthreads(8, 8, 1)]
void main(uint3 dtid : SV_DispatchThreadID)
{
	uint2 size;
	DepthSource.GetDimensions(size.x, size.y);
	if (dtid.x >= size.x || dtid.y >= size.y)
		return;
	DepthTarget[dtid.xy] = DepthSource[dtid.xy];
}
