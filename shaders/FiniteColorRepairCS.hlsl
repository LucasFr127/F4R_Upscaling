cbuffer ColorSanitizeConstants : register(b0)
{
	float2 ActiveExtent;
	float2 Jitter;
};

Texture2D<float4> ColorInput : register(t0);
RWTexture2D<float4> ColorTarget : register(u0);

bool IsFiniteSample(float4 a_color)
{
	return all((asuint(a_color) & 0x7F800000) != 0x7F800000);
}

[numthreads(8, 8, 1)]
void main(uint3 a_dispatchId : SV_DispatchThreadID)
{
	if (any(a_dispatchId.xy >= uint2(ActiveExtent)))
		return;

	const float4 color = ColorInput[a_dispatchId.xy];
	if (IsFiniteSample(color))
	{
		ColorTarget[a_dispatchId.xy] = color;
		return;
	}

	const int2 maxCoord = int2(ActiveExtent) - 1;
	float4 sum = 0.0;
	float count = 0.0;
	[loop] for (int radius = 1; radius <= 16 && count == 0.0; radius *= 2)
	{
		[unroll] for (int tap = 0; tap < 4; ++tap)
		{
			const int2 offset = int2(
				(tap & 1) ? 0 : (tap == 0 ? -radius : radius),
				(tap & 1) ? (tap == 1 ? -radius : radius) : 0);
			const float4 neighbor = ColorInput[clamp(int2(a_dispatchId.xy) + offset, 0, maxCoord)];
			if (IsFiniteSample(neighbor))
			{
				sum += neighbor;
				count += 1.0;
			}
		}
	}
	ColorTarget[a_dispatchId.xy] = count > 0.0 ? sum / count : 0.0;
}
