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
		constexpr std::array<int, 19> kPattern{ 0x48, 0x0B, 0xD0, 0x89, 0x4C, 0x24, 0x20, 0x44, 0x8B, -1, 0x58, 0x44, 0x8B, -1, 0x54, -1, 0x8B, -1, 0xE8 };

		const auto text = REL::Module::get().segment(REL::Segment::textx);
		const auto* const begin = reinterpret_cast<const std::uint8_t*>(text.pointer());
		const std::size_t size = text.size();
		std::uintptr_t    found = 0;
		int               count = 0;
		for (std::size_t i = 0; i + kPattern.size() + 4 <= size; ++i) {
			bool match = true;
			for (std::size_t k = 0; k < kPattern.size() && match; ++k) {
				match = kPattern[k] < 0 || begin[i + k] == kPattern[k];
			}
			if (match) {
				found = reinterpret_cast<std::uintptr_t>(begin + i + kPattern.size() - 1);
				++count;
			}
		}
		if (count != 1) {
			logger::error("Cache lookup found {} times (1 expected); fallback fix not installed", count);
			return;
		}

		SKSE::AllocTrampoline(14);
		g_find = SKSE::GetTrampoline().write_call<5>(found, FindThunk);
		logger::info("Fallback fix installed at offset {:X}: a sound only reuses its own cached file", found - REL::Module::get().base());
	}

	void ApplyLimits()
	{
		auto* manager = RE::BSAudioManager::GetSingleton();
		if (!manager) {
			logger::error("No audio manager; cache sizes unchanged");
			return;
		}

		auto* const ini = RE::INISettingCollection::GetSingleton();
		const auto  read = [ini](const char* a_name) -> std::int64_t {
			auto* const setting = ini ? ini->GetSetting(a_name) : nullptr;
			return setting ? static_cast<std::int64_t>(setting->data.u) : -1;
		};
		if (read("uMaxSizeForCachedSound:Audio") != manager->maxSizeForCachedSound ||
			read("uiInitialCacheSize:Audio") != manager->maxCacheSize ||
			read("uiMaxAudioCacheSize:Audio") != manager->maxAudioCacheSize) {
			logger::error("Audio manager does not match the game's audio settings; cache sizes unchanged");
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
