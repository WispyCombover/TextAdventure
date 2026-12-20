// include/SteamIntegration.h
#pragma once
#include <string>

namespace steam {

// Call on main thread before opening raylib window
bool init();

// Call once per frame inside Terminal.cpp's raylib loop
void runCallbacks();

// Call on exit
void shutdown();

// Maps internal IDs (e.g., "egg_usb_killer_pc", "boss_deadline_monster") to Steam Achievement API names
void unlockAchievement(const std::string& internalId);

// Steam Cloud Remote Storage helpers (falls back to false if Steam is offline/disabled)
bool cloudWrite(const std::string& fileName, const std::string& data);
bool cloudRead(const std::string& fileName, std::string& outData);
bool cloudExists(const std::string& fileName);

} // namespace steam
