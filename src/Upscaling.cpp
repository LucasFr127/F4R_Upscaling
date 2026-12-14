#include "Upscaling.hpp"
#include "UpscalingDevice.hpp"
#include "PCH.hpp"
#if F4R_HAS_STREAMLINE
#include "Streamline.hpp"
#endif
#if F4R_HAS_XESS
#include "XeSS.hpp"
#endif

#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <string_view>

namespace F4R_Upscaling
{
	namespace
	{
		float Halton(std::int32_t a_index, std::int32_t a_base)
		{
			float f = 1.0f, result = 0.0f;
			for (std::int32_t currentIndex = a_index; currentIndex > 0;) {
				f /= static_cast<float>(a_base);
				result = result + f * static_cast<float>(currentIndex % a_base);
				currentIndex = static_cast<std::uint32_t>(floorf(static_cast<float>(currentIndex) / static_cast<float>(a_base)));
			}
			return result;
		}

		std::int32_t GetJitterPhaseCount(std::int32_t a_renderWidth, std::int32_t a_displayWidth, float a_basePhaseCount)
		{
			const std::int32_t jitterPhaseCount =
				std::int32_t(a_basePhaseCount * pow(static_cast<float>(a_displayWidth) / static_cast<float>(a_renderWidth), 2.0f));
			return jitterPhaseCount;
		}

		void GetJitterOffset(float* a_outX, float* a_outY, std::int32_t a_index, std::int32_t a_phaseCount)
		{
			const float x = Halton((a_index % a_phaseCount) + 1, 2) - 0.5f;
			const float y = Halton((a_index % a_phaseCount) + 1, 3) - 0.5f;
			*a_outX = x;
			*a_outY = y;
		}

	}

	Upscaling& Upscaling::GetSingleton()
	{
		static Upscaling instance;
		return instance;
	}

	Upscaling::~Upscaling()
	{
		for (int i = 0; i < 320; i++) {
			SafeRelease(biasedSamplerStates[i]);
			SafeRelease(originalSamplerStates[i]);
		}
		SafeRelease(hbaoDepthBackedUp);
		SafeRelease(hbaoDepthShader);
		SafeRelease(mvFixShader);
		SafeRelease(rcasShader);
		SafeRelease(rcasCB);
		ReleaseSeamResources();
		SafeRelease(depthOverrideShader);
		SafeRelease(linearDepthShader);
		SafeRelease(linearDepthCB);
		for (std::uint32_t i = 0; i < D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT; ++i) {
			SafeRelease(savedPassRTVs[i]);
		}
		SafeRelease(savedPassDSV);
		SafeRelease(depthOverrideBackup);
		ReleaseProxyTargets();
		depthOverrideTexture.reset();
	}

	void Upscaling::Init()
	{
		if (initialized) {
			F4R_Upscaling::g_logger->LogWarning("Init called twice: ignoring (hooks already installed)");
			return;
		}
		initialized = true;
		ResetProxyPassProfiles();

		InstallHooks();
		UpdateGameSettings();
	}

	void Upscaling::Update()
	{
		auto* main = RE::Main::GetSingleton();
		const bool prevEnabled = wasUpsclEnabled;
		if (main && main->gameActive) {
			PollRuntimeSettings();
			if (startupFrameGuard < 5) {
				++startupFrameGuard;
			}
		}

auto method = settings.method;
		upsclEnabled = false;
		if (method == Method::Off) {
			if (wasUpsclEnabled || fxaaStateSaved || samplerBiasActive) {
				ReturnToVanilla();
			}
			currentScale = 1.0f;
			return;
		}

#if F4R_HAS_DLSS
		if (method == Method::DLSS) {
			auto& streamline = Streamline::GetSingleton();
			if (streamline.initialized && !streamline.featureDLSS) {
				if (!dlssUnsupportedLogged) {
					settings.method = lastWorkingMethod;
					F4R_Upscaling::g_logger->LogInformation("Settings updated: method=Unsupported, falling back to {}", detail::MethodName(lastWorkingMethod));
					dlssUnsupportedLogged = true;
method = settings.method;
					resetHistory = true;
				}
			}
			else {
				dlssUnsupportedLogged = false;
			}
			if (method == Method::DLSS) {
				upsclEnabled = streamline.initialized && streamline.featureDLSS;
			}
		}
#endif
		if constexpr (kHasFSR3) {
			if (method == Method::FSR3) {
				upsclEnabled = true;
			}
		}
#if F4R_HAS_XESS
		if (method == Method::XeSS) {
			upsclEnabled = !XeSS::GetSingleton().disabled;
		}
#endif

		if (method != Method::Off && upsclEnabled) {
			lastWorkingMethod = method;
		}

		if (main && !main->gameActive) {
			upsclEnabled = false;
		}
		if (!prevEnabled && upsclEnabled) {
			resetHistory = true;
		}
		wasUpsclEnabled = upsclEnabled;

#if F4R_HAS_STREAMLINE
		Streamline::GetSingleton().UpdateLatency();
#endif

		if ((method == Method::FSR3 || method == Method::XeSS) && g_enbLoaded && !g_realDevice && !g_enbExtractionFailed) {
			ExtractRealD3D11();
		}

		auto& state = *RE::BSGraphics::State::GetSingleton();
		auto& rtMgr = *RE::BSGraphics::RenderTargetManager::GetSingleton();

		float desiredScale = 1.0f;
		if (upsclEnabled && !g_enbLoaded) {
			if (settings.qualityMode == QualityMode::Quality) {
				desiredScale = settings.qualityScale;
			}
			else if (settings.qualityMode == QualityMode::Balanced) {
				desiredScale = settings.balancedScale;
			}
			else if (settings.qualityMode == QualityMode::Performance) {
				desiredScale = settings.performanceScale;
			}
		}
		currentScale = desiredScale;

		if (currentScale < 0.999f && startupFrameGuard < 5) {
			desiredScale = 1.0f;
			currentScale = 1.0f;
		}

		{
			std::int32_t displayWidth = static_cast<std::int32_t>(state.screenWidth);
			std::int32_t renderWidth = static_cast<std::int32_t>(static_cast<float>(displayWidth) * desiredScale);
			if (renderWidth < 1) {
				renderWidth = 1;
			}
			if (upsclEnabled) {
#if F4R_HAS_FSR3
				if (method == Method::FSR3) {
					std::int32_t phaseCount = ffxFsr3GetJitterPhaseCount(renderWidth, displayWidth);
					ffxFsr3GetJitterOffset(&jitterX, &jitterY, state.frameCount, phaseCount);
				}
				else
#endif
				{
					float basePhaseCount = 8.0f;
					if constexpr (kHasXeSS) {
						if (method == Method::XeSS) {
							basePhaseCount = 16.0f;
						}
					}
					std::int32_t phaseCount = GetJitterPhaseCount(renderWidth, displayWidth, basePhaseCount);
					GetJitterOffset(&jitterX, &jitterY, state.frameCount, phaseCount);
				}

				state.offsetX = (jitterX * -2.0f) / static_cast<float>(state.screenWidth);
				state.offsetY = (jitterY * 2.0f) / static_cast<float>(state.screenHeight);
			}
		}

		{
			const bool wantSamplerBias = upsclEnabled;
			const bool scaled = desiredScale < 0.999f;
			const float scaleCompensation = scaled ? std::log2(desiredScale) : 0.0f;
			const float samplerBias = scaleCompensation + settings.anisotropicMipBias;
			samplerBiasActive = wantSamplerBias && (samplerBias != 0.0f);

			auto* samplerStates = samplerBiasActive ? GetGlobalSamplers() : nullptr;
			if (samplerStates) {
				RefreshSamplerCache(samplerStates, samplerBias);
			}
		}

		if (!upsclEnabled || desiredScale >= 0.999f) {
			rtMgr.SetDynamicResolutionState(1.0f, 1.0f, false);
		}
		else if (state.screenWidth >= 1 && state.screenHeight >= 1) {
			std::uint32_t snapW = static_cast<std::uint32_t>(static_cast<float>(state.screenWidth) * desiredScale);
			std::uint32_t snapH = static_cast<std::uint32_t>(static_cast<float>(state.screenHeight) * desiredScale);
			if (snapW < 1) {
				snapW = 1;
			}
			if (snapH < 1) {
				snapH = 1;
			}
			const float widthRatio = static_cast<float>(snapW) / static_cast<float>(state.screenWidth);
			const float heightRatio = static_cast<float>(snapH) / static_cast<float>(state.screenHeight);
			rtMgr.SetDynamicResolutionState(widthRatio, heightRatio, widthRatio != 1.0f || heightRatio != 1.0f);
		}
		else {
			rtMgr.SetDynamicResolutionState(desiredScale, desiredScale, desiredScale != 1.0f);
		}

		if (prevScale != desiredScale) {
			resetHistory = true;
			prevScale = desiredScale;
			ResetProxyPassProfiles();
		}

		if (pendingReleaseScaledTargets) {
			ReleaseScaledTargets();
			pendingReleaseScaledTargets = false;
		}

		UpdateScaledTargets(GetDynamicWidthRatio(rtMgr), GetDynamicHeightRatio(rtMgr));

		UpdateGameSettings();
		CheckResources();
		RefreshHBAOCache();
	}

}
