#pragma once

#include "PCH.h"

class Settings
{
public:
	static Settings& GetSingleton()
	{
		static Settings instance;
		return instance;
	}

	static constexpr const char* kPath = "Data/SKSE/Plugins/CachedSoundFallbackBugFix.ini";

	void Load()
	{
		std::ifstream file(kPath);
		std::string   line;
		while (std::getline(file, line)) {
			const auto equals = line.find('=');
			if (line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[' || equals == std::string::npos) {
				continue;
			}
			const auto key = Trim(line.substr(0, equals));
			const auto value = Trim(line.substr(equals + 1));
			if (key == "iLargestFileKB") {
				largestFileKB = static_cast<std::uint32_t>(std::clamp(std::atoi(value.c_str()), 4, 4096));
			} else if (key == "iCacheMB") {
				cacheMB = static_cast<std::uint32_t>(std::clamp(std::atoi(value.c_str()), 1, 1024));
			}
		}
		logger::info("Settings: largest cached file {} KB, cache {} MB", largestFileKB, cacheMB);
	}

	std::uint32_t largestFileKB{ 1024 };
	std::uint32_t cacheMB{ 64 };

private:
	static std::string Trim(const std::string& a_text)
	{
		const auto first = a_text.find_first_not_of(" \t\r");
		if (first == std::string::npos) {
			return {};
		}
		const auto last = a_text.find_last_not_of(" \t\r");
		return a_text.substr(first, last - first + 1);
	}
};
