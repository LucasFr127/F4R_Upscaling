Texture2D<float> DepthSource : register(t0);

RWTexture2D<float> LinearDepthTarget : register(u0);

cbuffer DepthLinearizeConstants : register(b0)
{
	uint2 screenExtent;
	uint2 renderExtent;
	float4 depthPlanes;
};

float ViewDistance(float depth)
{
	return (depthPlanes.w / (-depth * depthPlanes.z + depthPlanes.x));
}

[numthreads(8, 8, 1)] void main(uint3 dispatchID : SV_DispatchThreadID) {
	if (any(dispatchID.xy >= screenExtent))
		return;

	float depth = DepthSource[dispatchID.xy * renderExtent / screenExtent];

	LinearDepthTarget[dispatchID.xy] = ViewDistance(depth);
}
