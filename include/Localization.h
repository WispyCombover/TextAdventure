#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include "GameSettings.h"

struct item;
struct Recipe;
class Room;
struct monster;
struct NPC;
struct spell;

class Loc {
public:
    static bool setLanguage(Language lang);
    static Language currentLanguage();

    static std::string str(const std::string& dotPath, const std::string& fallback = "");
    static std::string fmt(const std::string& dotPath,
                           const std::string& fallback,
                           const std::unordered_map<std::string, std::string>& vars);

    // Returnerer rå JSON-node (nullptr hvis stien ikke finnes)
    static const nlohmann::json* raw(const std::string& dotPath);

    static bool matchesVerbGroup(const std::string& inputVerbLower, const std::string& groupKey);

    static void applyToItem(item& it);
    static void applyToRecipe(Recipe& rec);
    static void applyToRoom(Room& room);
    static void applyToMonster(monster& m);
    static void applyToNpc(NPC& npc, const std::string& factoryKey);
    static void applyToSpell(spell& s);
    static void applyToLoreBook(const std::string& flagName,
                                std::string& header,
                                std::string& subtitle,
                                std::vector<std::string>& paragraphs,
                                std::string& insightText,
                                std::string& damageText);
};
