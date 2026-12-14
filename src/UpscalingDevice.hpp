#pragma once

#include "Common.hpp"

#include <string_view>

namespace F4R_Upscaling
{
	namespace detail
	{
		inline constexpr std::uint32_t kScaledTargetCount = 2;

		inline constexpr std::array<std::uint32_t, kScaledTargetCount> kScaledTargets = {
			HBAOPlatformSlot::kGbufferNormal, HBAOPlatformSlot::kSSAOFinal
		};

		struct MotionVectorConstants
		{
			std::uint32_t screenWidth;
			std::uint32_t screenHeight;
			std::uint32_t renderWidth;
			std::uint32_t renderHeight;
			float cameraFar;
			float cameraNear;
			float cameraFarMinusNear;
			float cameraFarTimesNear;
		};

		struct SeamInputConstants
		{
			float samplingExtentX;
			float samplingExtentY;
			float paddingX;
			float paddingY;
		};

		struct ColorSanitizeConstants
		{
			float samplingExtentX;
			float samplingExtentY;
			float jitterX;
			float jitterY;
		};

		struct MotionViewConstants
		{
			float renderExtentX;
			float renderExtentY;
			float outputExtentX;
			float outputExtentY;
		};

		struct ViewDepthConstants
		{
			float cameraFar;
			float cameraNear;
			float cameraFarMinusNear;
			float cameraFarTimesNear;
			float bufferWidth;
			float bufferHeight;
			float inverseBufferWidth;
			float inverseBufferHeight;
		};

		struct NearestExtentConstants
		{
			float samplingExtentX;
			float samplingExtentY;
			float paddingX;
			float paddingY;
		};

		struct ClipDepthMatrices
		{
			std::array<float, 16> nearInverse{};
			std::array<float, 16> worldProjection{};
		};

		struct DepthResolveConstants
		{
			float samplingExtentX;
			float samplingExtentY;
			float jitterUvX;
			float jitterUvY;
			ClipDepthMatrices clipDepth;
			std::uint32_t clipDepthEnabled;
			float clipDepthPadding[3];
		};

		void FillViewDepthConstants(ViewDepthConstants& a_out);

		bool GetClipDepthMatrices(ClipDepthMatrices& a_out);

		struct RCASConstants
		{
			float sharpness;
			float pad0;
			float pad1;
			float pad2;
		};

		inline constexpr std::array<std::string_view, 4> kDLSSPresetLetters{
			"J", "K", "L", "M"
		};

		[[nodiscard]] ID3D11ComputeShader* CreateComputeShaderFromBytecode(
			const unsigned char* a_bytecode,
			unsigned int a_bytecodeSize,
			ID3D11Device* a_device);

		[[nodiscard]] ID3D11VertexShader* CreateVertexShaderFromBytecode(
			const unsigned char* a_bytecode,
			unsigned int a_bytecodeSize,
			ID3D11Device* a_device);

		[[nodiscard]] ID3D11PixelShader* CreatePixelShaderFromBytecode(
			const unsigned char* a_bytecode,
			unsigned int a_bytecodeSize,
			ID3D11Device* a_device);

		std::unique_ptr<Texture2D> CreateSeamTexture(
			ID3D11Device* a_device,
			std::uint32_t a_width,
			std::uint32_t a_height,
			DXGI_FORMAT a_textureFormat,
			DXGI_FORMAT a_srvFormat,
			DXGI_FORMAT a_uavFormat,
			bool a_sharedWithD3D12,
			const char* a_tag);

		std::unique_ptr<Texture2D> CreateSharpenTexture(
			ID3D11Device* a_device,
			std::uint32_t a_width,
			std::uint32_t a_height,
			DXGI_FORMAT a_textureFormat,
			DXGI_FORMAT a_srvFormat);

		std::unique_ptr<Texture2D> CreateR32Texture(
			ID3D11Device* a_device,
			std::uint32_t a_width,
			std::uint32_t a_height,
			const char* a_tag);

		void RunComputePass(
			ID3D11DeviceContext* a_ctx,
			ID3D11ComputeShader* a_shader,
			ID3D11Buffer* a_constants,
			ID3D11ShaderResourceView* const* a_srvs,
			std::uint32_t a_numSRVs,
			ID3D11UnorderedAccessView* a_uav,
			std::uint32_t a_groupX,
			std::uint32_t a_groupY);

		ID3D11Buffer* CreateConstantBuffer(
			ID3D11Device* a_device,
			std::string_view a_name,
			std::uint32_t a_size);

		std::string_view MethodName(Method a_method);

		std::string_view QualityName(QualityMode a_qualityMode);
	}
}
