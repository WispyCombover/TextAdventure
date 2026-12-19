#pragma once
#include <string>
#include <vector>
#include <unordered_map>

class Loc {
    public:
        static bool loadLanguage(const std::string& langCode);
        static const std::string& activeLang();

        static std::string str(const std::string& key);
        static std::string fmt(const std::string& key,
                               const std::unordered_map<std::string, std::string>& vars);

        static void applyToItem(struct item& it);
        static void applyToRoom(struct Room& room);
        static void applyToMonster(struct monster& m);
        static void applyToNpc(struct NPC& npc);

        static bool matchesVerbsGroup(const std::string& inputVerb, const std::string& groupKey);
};