#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "GameSettings.h"

struct item;
struct Recipe;
class Room;
struct monster;
struct NPC;

struct spell; // forward declaration

class Loc {
public:
    // Loads lang/no.json or lang/en.json and updates quick-action buttons
    static bool setLanguage(Language lang);
    static Language currentLanguage();

    // General UI strings: Loc::str("ui.door_locked", "Døren er låst.")
    static std::string str(const std::string& dotPath, const std::string& fallback = "");

    // Formatted strings with {key} placeholders
    static std::string fmt(const std::string& dotPath,
                           const std::string& fallback,
                           const std::unordered_map<std::string, std::string>& vars);

    // Checks if player input verb matches a canonical verb group in JSON (e.g. "break", "clean")
    static bool matchesVerbGroup(const std::string& inputVerbLower, const std::string& groupKey);

    // Non-destructive overlays (leaves C++ Norwegian text intact if JSON key is missing)
    static void applyToItem(item& it);
    static void applyToRecipe(Recipe& rec);
    static void applyToRoom(Room& room);
    static void applyToMonster(monster& m);
    static void applyToNpc(NPC& npc, const std::string& factoryKey);
    static void applyToSpell(spell& s);
};
