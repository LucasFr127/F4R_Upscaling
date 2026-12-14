#include "PCH.hpp"
#include "Upscaling.hpp"
#include "HooksRuntime.hpp"

namespace
{
	using namespace RE;
	using namespace RE::BSGraphics;
	using namespace F4R_Upscaling;

	using SetUseDynViewportAsDefaultFunc = void(RE::BSGraphics::RenderTargetManager*, bool);
	SetUseDynViewportAsDefaultFunc* g_originalSetUseDynViewportAsDefault = nullptr;

	void Hook_SetUseDynViewportAsDefault(RE::BSGraphics::RenderTargetManager* a_this, bool a_enabled)
	{
		auto& up = Upscaling::GetSingleton();
		g_originalSetUseDynViewportAsDefault(a_this, up.upsclEnabled ? true : a_enabled);
	}

	using UpdateTemporalDataFunc = void(RE::BSGraphics::State*);
	UpdateTemporalDataFunc* g_originalUpdateTemporalData = nullptr;

	void Hook_UpdateTemporalData(RE::BSGraphics::State* a_state)
	{
		Upscaling::GetSingleton().ConfigureTemporalState();
		g_originalUpdateTemporalData(a_state);
	}

	bool CallsInto(std::uintptr_t a_callSite, std::uintptr_t a_target)
	{
		if (*reinterpret_cast<const std::uint8_t*>(a_callSite) != 0xE8) {
			return false;
		}
		const auto displacement = *reinterpret_cast<const std::int32_t*>(a_callSite + 1);
		return a_callSite + 5 + static_cast<std::ptrdiff_t>(displacement) == a_target;
	}
}

namespace F4R_Upscaling
{
	void InstallDrawWorldBeginHooks()
	{
		const auto viewportCall = ResolveAddr(RE::ID::DrawWorld::Begin, 0x26, RE::ID::DrawWorld::Begin, 0x26);
		const auto viewportTarget = REL::Relocation{ RE::ID::BSGraphics::RenderTargetManager::SetUseDynamicResolutionViewportAsDefaultViewport }.GetAddress();
		if (CallsInto(viewportCall, viewportTarget)) {
			auto result = F4SE::GetTrampoline()->WriteCall5(viewportCall, reinterpret_cast<std::uintptr_t>(&Hook_SetUseDynViewportAsDefault));
			g_originalSetUseDynViewportAsDefault = reinterpret_cast<SetUseDynViewportAsDefaultFunc*>(result);
			LogHookResult("DrawWorldBegin_SetDynamicViewport", result);
		}
		else {
			F4R_Upscaling::g_logger->LogWarning(
				"DrawWorldBegin_SetDynamicViewport: call site 0x{:X} does not target the expected function; skipping",
				viewportCall);
		}

		const auto temporalCall = ResolveAddr(RE::ID::DrawWorld::Begin, 0x3C1, RE::ID::DrawWorld::Begin, 0x38C);
		const auto temporalTarget = REL::Relocation{ RE::ID::BSGraphics::State::UpdateTemporalData }.GetAddress();
		if (CallsInto(temporalCall, temporalTarget)) {
			auto result = F4SE::GetTrampoline()->WriteCall5(temporalCall, reinterpret_cast<std::uintptr_t>(&Hook_UpdateTemporalData));
			g_originalUpdateTemporalData = reinterpret_cast<UpdateTemporalDataFunc*>(result);
			LogHookResult("DrawWorldBegin_UpdateTemporalData", result);
		}
		else {
			F4R_Upscaling::g_logger->LogWarning(
				"DrawWorldBegin_UpdateTemporalData: call site 0x{:X} does not target the expected function; skipping",
				temporalCall);
		}
	}
}
