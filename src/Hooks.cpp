#include "PCH.hpp"
#include "HooksRuntime.hpp"
#include "Upscaling.hpp"

namespace F4R_Upscaling
{
	void Upscaling::InstallHooks()
	{
		InstallTAAOffWhileUpscHook();

		InstallPreRenderUpdateUpscStateHook();

		InstallPostRenderUpscThenRestoreFullResHook();

		InstallSamplerStateOverrideMipBiasHook();

		InstallSamplerStateRestoreMipBiasHook();

		InstallRenderEffectRangeHook();

		InstallDeferredCompositeRenderPassHook();

		InstallDeferredCompositeFogPassHook();

		InstallDeferredCompositeEndHook();

		InstallLoadingResetDynamicResolutionHook();

		InstallImageSpaceRestoreDynamicResolutionHook();

		InstallLensFlareDepthOverrideHook();

		InstallHBAORenderHook();

		InstallSSLRSetRayStartHook();

		InstallSSRLAcquireBlurHHook();

		InstallSSRLReleaseBlurHHook();

		InstallPipboyMenuRenderHook();

		InstallDrawWorldBeginHooks();
	}
}
