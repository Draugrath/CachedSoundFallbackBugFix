#include "PCH.h"
#include "Cache.h"
#include "Settings.h"

namespace Cache
{
	namespace
	{
		using Find_t = void*(RE::BSAudioManager*, std::uint64_t, std::uint32_t, std::uint32_t, std::uint32_t);

		REL::Relocation<Find_t*> g_find;

		void* FindThunk(RE::BSAudioManager* a_manager, std::uint64_t a_resource, std::uint32_t, std::uint32_t, std::uint32_t a_flags)
		{
			return g_find(a_manager, a_resource, 0, 0, a_flags);
		}
	}

	void Install()
	{
		if (REL::Module::IsVR()) {
			logger::warn("VR is not supported; nothing changed");
			return;
		}

		const REL::Relocation<std::uintptr_t> site{ REL::RelocationID(66462, 67726), REL::Relocate(0x144, 0x145) };
		const REL::Relocation<std::uintptr_t> find{ REL::RelocationID(66474, 67738) };

		const auto address = site.address();
		const auto* bytes = reinterpret_cast<const std::uint8_t*>(address);
		std::int32_t rel = 0;
		std::memcpy(&rel, bytes + 1, sizeof(rel));
		if (bytes[0] != 0xE8 || address + 5 + rel != find.address()) {
			logger::error("Unexpected code at the cache lookup; fallback fix not installed");
			return;
		}

		SKSE::AllocTrampoline(14);
		g_find = SKSE::GetTrampoline().write_call<5>(address, FindThunk);
		logger::info("Fallback fix installed: a sound only reuses its own cached file");
	}

	void ApplyLimits()
	{
		auto* manager = RE::BSAudioManager::GetSingleton();
		if (!manager) {
			logger::error("No audio manager; cache sizes unchanged");
			return;
		}

		const auto& settings = Settings::GetSingleton();
		logger::info("Cache before: largest file {} bytes, cache {} bytes, cap {} bytes",
			manager->maxSizeForCachedSound, manager->maxCacheSize, manager->maxAudioCacheSize);

		const auto file = settings.largestFileKB * 1024u;
		const auto cache = settings.cacheMB * 1024u * 1024u;
		manager->maxSizeForCachedSound = (std::max)(manager->maxSizeForCachedSound, file);
		manager->maxAudioCacheSize = (std::max)(manager->maxAudioCacheSize, cache);
		manager->maxCacheSize = (std::max)(manager->maxCacheSize, cache);

		logger::info("Cache after: largest file {} bytes, cache {} bytes, cap {} bytes",
			manager->maxSizeForCachedSound, manager->maxCacheSize, manager->maxAudioCacheSize);
	}
}
