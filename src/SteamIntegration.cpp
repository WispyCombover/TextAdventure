#include "SteamIntegration.h"
#include <iostream>
#include <mutex>
#include <unordered_map>

#ifdef USE_STEAMWORKS
#include "steam/steam_api.h"
#endif

namespace {

std::mutex g_steamMutex;
bool g_initialized = false;

// Map internal game trigger/egg IDs -> Steamworks Partner Portal Achievement API Names
const std::unordered_map<std::string, std::string> kAchievementMap = {
    { "usb_killer_pc",                                   "ACH_USB_KILLER" },
    { "runner_beat_per",                                 "ACH_BEAT_PER" },
    { "godmode_unlocked",                                "ACH_GODMODE" },
    { "namaste_overload",                                "ACH_NAMASTE" },
    { "putt_birdie",                                     "ACH_GOLF_CEO" },
    { "drink_champagne",                                 "ACH_CHAMPAGNE" },
    { "coffee_zero",                                     "ACH_COFFEE_ZERO" },
    { "boss_rogue pointer",                              "ACH_BOSS_SEGFAULT" },
    { "boss_erke-fasilitatoren",                         "ACH_BOSS_SYNERGY" },
    { "boss_bobby tables (the dropper of databases)",    "ACH_BOSS_BOBBY" },
    { "boss_the legacy monolith",                        "ACH_BOSS_MONOLITH" },
    { "boss_krystall-kari (the toxic positivity guru)",   "ACH_BOSS_KARI" },
    { "boss_the anonymous pulse survey",                 "ACH_BOSS_SURVEY" },
    { "boss_the deadline monster",                       "ACH_BOSS_DEADLINE" },
    { "boss_the spreadsheet lich",                       "ACH_BOSS_LICH" },
    { "boss_the phantom invoice",                        "ACH_BOSS_INVOICE" },
    { "boss_the process (mimir core v7.0)",              "ACH_GAME_COMPLETE" },
    { "boss_the arch-facilitator",                      "ACH_BOSS_SYNERGY" },
    { "boss_crystal-kari (the toxic positivity guru)",   "ACH_BOSS_KARI" },

};


} // namespace

namespace steam {

bool init() {
#ifdef USE_STEAMWORKS
    std::lock_guard<std::mutex> lock(g_steamMutex);
    if (SteamAPI_Init()) {
        g_initialized = true;
        SteamUserStats()->RequestCurrentStats();
        return true;
    }
    std::cerr << "[STEAM] SteamAPI_Init() failed (is Steam running?). Running in offline mode.\n";
#endif
    return false;
}

void runCallbacks() {
#ifdef USE_STEAMWORKS
    if (g_initialized) {
        SteamAPI_RunCallbacks();
    }
#endif
}

void shutdown() {
#ifdef USE_STEAMWORKS
    std::lock_guard<std::mutex> lock(g_steamMutex);
    if (g_initialized) {
        SteamAPI_Shutdown();
        g_initialized = false;
    }
#endif
}

void unlockAchievement(const std::string& internalId) {
#ifdef USE_STEAMWORKS
    std::lock_guard<std::mutex> lock(g_steamMutex);
    if (!g_initialized) return;

    auto it = kAchievementMap.find(internalId);
    const std::string& apiName = (it != kAchievementMap.end()) ? it->second : internalId;

    bool achieved = false;
    if (SteamUserStats()->GetAchievement(apiName.c_str(), &achieved) && !achieved) {
        SteamUserStats()->SetAchievement(apiName.c_str());
        SteamUserStats()->StoreStats();
    }
#else
    (void)internalId;
#endif
}

bool cloudWrite(const std::string& fileName, const std::string& data) {
#ifdef USE_STEAMWORKS
    std::lock_guard<std::mutex> lock(g_steamMutex);
    if (!g_initialized || !SteamRemoteStorage()->IsCloudEnabledForAccount() || !SteamRemoteStorage()->IsCloudEnabledForApp()) {
        return false;
    }
    return SteamRemoteStorage()->FileWrite(fileName.c_str(), data.data(), static_cast<int32>(data.size()));
#else
    (void)fileName; (void)data;
    return false;
#endif
}

bool cloudRead(const std::string& fileName, std::string& outData) {
#ifdef USE_STEAMWORKS
    std::lock_guard<std::mutex> lock(g_steamMutex);
    if (!g_initialized || !SteamRemoteStorage()->FileExists(fileName.c_str())) {
        return false;
    }
    int32 size = SteamRemoteStorage()->GetFileSize(fileName.c_str());
    if (size <= 0) return false;

    outData.resize(static_cast<size_t>(size));
    int32 read = SteamRemoteStorage()->FileRead(fileName.c_str(), outData.data(), size);
    return read == size;
#else
    (void)fileName; (void)outData;
    return false;
#endif
}

bool cloudExists(const std::string& fileName) {
#ifdef USE_STEAMWORKS
    std::lock_guard<std::mutex> lock(g_steamMutex);
    return g_initialized && SteamRemoteStorage()->FileExists(fileName.c_str());
#else
    (void)fileName;
    return false;
#endif
}

} // namespace steam