#include "Localization.h"
#include "Item.h"
#include "Room.h"
#include "Monster.h"
#include "NPC.h"
#include "Spells.h"
#include "Terminal.h"
#include "Utils.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <filesystem>

using json = nlohmann::json;

namespace {

Language g_currentLang = Language::Norwegian;
json g_root = json::object();

std::string makeSlug(const std::string& text) {
    std::string lower = toLowerNorwegian(trimCopy(text));
    std::string out;
    bool lastUnderscore = false;

    for (size_t i = 0; i < lower.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(lower[i]);
        // UTF-8 æ (C3 A6), ø (C3 B8), å (C3 A5)
        if (c == 0xC3 && i + 1 < lower.size()) {
            unsigned char next = static_cast<unsigned char>(lower[i + 1]);
            if (next == 0xA6) { out += "ae"; lastUnderscore = false; ++i; continue; }
            if (next == 0xB8) { out += "oe"; lastUnderscore = false; ++i; continue; }
            if (next == 0xA5) { out += "aa"; lastUnderscore = false; ++i; continue; }
        }
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            out += static_cast<char>(c);
            lastUnderscore = false;
        } else if (!lastUnderscore && !out.empty()) {
            out += '_';
            lastUnderscore = true;
        }
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    return out.empty() ? "unnamed" : out;
}

const json* resolvePath(const std::string& dotPath) {
    const json* cur = &g_root;
    size_t start = 0;
    while (start < dotPath.size()) {
        size_t dot = dotPath.find('.', start);
        std::string segment = (dot == std::string::npos)
            ? dotPath.substr(start)
            : dotPath.substr(start, dot - start);

        if (!cur->is_object() || !cur->contains(segment)) {
            return nullptr;
        }
        cur = &(*cur)[segment];
        if (dot == std::string::npos) break;
        start = dot + 1;
    }
    return cur;
}

void copyIfString(const json& obj, const char* key, std::string& target) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_string()) {
        const std::string val = obj[key].get<std::string>();
        if (!val.empty()) target = val;
    }
}

void copyIfStringVec(const json& obj, const char* key, std::vector<std::string>& target) {
    if (obj.is_object() && obj.contains(key) && obj[key].is_array()) {
        std::vector<std::string> res;
        for (const auto& el : obj[key]) {
            if (el.is_string()) res.push_back(el.get<std::string>());
        }
        if (!res.empty()) target = std::move(res);
    }
}

} // namespace

const nlohmann::json* Loc::raw(const std::string& dotPath) {
    return resolvePath(dotPath);
}

bool Loc::setLanguage(Language lang) {
    g_currentLang = lang;
    const std::string filename = (lang == Language::English) ? "en.json" : "no.json";

    const std::vector<std::filesystem::path> candidates = {
        std::filesystem::path("lang") / filename,
        std::filesystem::path("..") / "lang" / filename,
        std::filesystem::path("../..") / "lang" / filename,
        std::filesystem::path("../../..") / "lang" / filename
    };

    std::ifstream in;
    std::filesystem::path usedPath;
    for (const auto& p : candidates) {
        in.open(p);
        if (in.is_open()) {
            usedPath = p;
            break;
        }
        in.clear();
    }

    if (!in.is_open()) {
        std::cerr << "[i18n] Could not open lang/" << filename
                  << " (cwd: " << std::filesystem::current_path().string() << ")\n";
        g_root = json::object();
        return false;
    }

    try {
        in >> g_root;
    } catch (const std::exception& e) {
        std::cerr << "[i18n] JSON parse error in " << usedPath.string() << ": " << e.what() << "\n";
        g_root = json::object();
        return false;
    }

    if (lang == Language::English) {
        term::setQuickActions({ "look", "inv", "stats", "help" });
    } else {
        term::setQuickActions({ "se", "sekk", "status", "hjelp" });
    }

    return true;
}

Language Loc::currentLanguage() {
    return g_currentLang;
}

std::string Loc::str(const std::string& dotPath, const std::string& fallback) {
    const json* node = resolvePath(dotPath);
    if (node && node->is_string()) {
        return node->get<std::string>();
    }
    return fallback;
}

std::string Loc::fmt(const std::string& dotPath,
                     const std::string& fallback,
                     const std::unordered_map<std::string, std::string>& vars) {
    std::string text = str(dotPath, fallback);
    for (const auto& [k, v] : vars) {
        const std::string token = "{" + k + "}";
        size_t pos = 0;
        while ((pos = text.find(token, pos)) != std::string::npos) {
            text.replace(pos, token.size(), v);
            pos += v.size();
        }
    }
    return text;
}

bool Loc::matchesVerbGroup(const std::string& inputVerbLower, const std::string& groupKey) {
    const json* node = resolvePath("verb_groups." + groupKey);
    if (!node || !node->is_array()) return false;
    for (const auto& v : *node) {
        if (v.is_string() && toLowerNorwegian(v.get<std::string>()) == inputVerbLower) {
            return true;
        }
    }
    return false;
}

void Loc::applyToItem(item& it) {
    const json* items = resolvePath("items");
    if (!items || !items->is_object()) return;

    const std::string key = !it.id.empty() ? it.id : makeSlug(it.name);
    if (!items->contains(key)) return;

    const json& obj = (*items)[key];
    copyIfString(obj, "name", it.name);
    copyIfString(obj, "description", it.description);
    copyIfString(obj, "consumeText", it.consumeText);
    copyIfString(obj, "throwHitText", it.throwHitText);
    copyIfString(obj, "throwFilledText", it.throwFilledText);
    copyIfString(obj, "throwEmptyText", it.throwEmptyText);
    copyIfString(obj, "throwAcReductionText", it.throwAcReductionText);
}

void Loc::applyToRecipe(Recipe& rec) {
    const json* recipes = resolvePath("recipes");
    if (!recipes || !recipes->is_object()) return;

    const std::string key = makeSlug(rec.resultItem);
    if (!recipes->contains(key)) return;

    const json& obj = (*recipes)[key];
    copyIfString(obj, "craftText", rec.craftText);
    copyIfString(obj, "category", rec.category);
    copyIfString(obj, "stationName", rec.stationName);
    copyIfString(obj, "hint", rec.hint);
}

void Loc::applyToSpell(spell& s) {
    const json* spells = resolvePath("spells");
    if (!spells || !spells->is_object()) return;

    std::string key = makeSlug(s.name);
    if (s.special == spellSpecial::SudoWish) {
        key = "sudo_wish";
    }
    if (!spells->contains(key)) return;

    const json& obj = (*spells)[key];
    copyIfString(obj, "description", s.description);
    copyIfString(obj, "castMessage", s.castMessage);
    copyIfString(obj, "fizzleMessage", s.fizzleMessage);
    copyIfString(obj, "statusName", s.statusName);
}

void Loc::applyToRoom(Room& room) {
    const json* rooms = resolvePath("rooms");
    if (!rooms || !rooms->is_object() || !rooms->contains(room.id)) return;

    const json& obj = (*rooms)[room.id];
    copyIfString(obj, "name", room.name);
    copyIfString(obj, "description", room.description);
    copyIfString(obj, "fillText", room.fillText);

    // Overlay translated scenery entries (rebuilds room.scenery map keys)
    if (obj.contains("scenery") && obj["scenery"].is_array()) {
        std::map<std::string, std::string> translatedScenery;
        for (const auto& sc : obj["scenery"]) {
            if (!sc.is_object() || !sc.contains("aliases") || !sc.contains("description")) continue;
            std::string desc = sc["description"].get<std::string>();
            for (const auto& alias : sc["aliases"]) {
                if (alias.is_string()) {
                    translatedScenery[toLowerNorwegian(alias.get<std::string>())] = desc;
                }
            }
        }
        if (!translatedScenery.empty()) {
            room.scenery = std::move(translatedScenery);
        }
    }

    // Overlay translated exit descriptions
    if (obj.contains("exits") && obj["exits"].is_array()) {
        const auto& exArr = obj["exits"];
        std::vector<std::pair<std::string, Room::Exit>> orderedExits(room.exits.begin(), room.exits.end());
        if (exArr.size() == orderedExits.size()) {
            std::map<std::string, Room::Exit> translatedExits;
            for (size_t i = 0; i < orderedExits.size(); ++i) {
                std::string dir = orderedExits[i].first;
                Room::Exit ex = orderedExits[i].second;
                if (exArr[i].is_object()) {
                    if (exArr[i].contains("direction") && exArr[i]["direction"].is_string()) {
                        std::string newDir = toLowerNorwegian(exArr[i]["direction"].get<std::string>());
                        if (!newDir.empty()) dir = newDir;
                    }
                    copyIfString(exArr[i], "inspectText", ex.description);
                }
                translatedExits[dir] = std::move(ex);
            }
            room.exits = std::move(translatedExits);
        }
    }

    // Overlay interactables by their stable .id
    if (obj.contains("interactables") && obj["interactables"].is_object()) {
        const json& interMap = obj["interactables"];
        for (auto& inter : room.interactables) {
            if (!interMap.contains(inter.id)) continue;
            const json& iObj = interMap[inter.id];
            copyIfStringVec(iObj, "nouns", inter.nouns);
            copyIfStringVec(iObj, "commands", inter.commands);
            copyIfString(iObj, "lockedText", inter.lockedText);
            copyIfString(iObj, "noSolutionText", inter.noSolutionText);
            copyIfString(iObj, "alreadySolvedText", inter.alreadySolvedText);
            copyIfString(iObj, "solvedText", inter.solvedText);
            copyIfString(iObj, "rewardText", inter.rewardText);

            if (iObj.contains("solutions") && iObj["solutions"].is_array()) {
                const auto& solArr = iObj["solutions"];
                for (size_t i = 0; i < inter.solutions.size() && i < solArr.size(); ++i) {
                    copyIfStringVec(solArr[i], "verbs", inter.solutions[i].verbs);
                    copyIfString(solArr[i], "startText", inter.solutions[i].startText);
                    copyIfString(solArr[i], "successText", inter.solutions[i].successText);
                    copyIfString(solArr[i], "failText", inter.solutions[i].failText);
                }
            }

            if (iObj.contains("sceneryAfter") && iObj["sceneryAfter"].is_array()) {
                const auto& saArr = iObj["sceneryAfter"];
                for (size_t i = 0; i < inter.sceneryAfter.size() && i < saArr.size(); ++i) {
                    if (saArr[i].is_object()) {
                        copyIfStringVec(saArr[i], "aliases", inter.sceneryAfter[i].aliases);
                        copyIfString(saArr[i], "description", inter.sceneryAfter[i].text);
                    }
                }
            }
        }
    }
}

void Loc::applyToMonster(monster& m) {
    const json* monsters = resolvePath("monsters");
    if (!monsters || !monsters->is_object()) return;

    const std::string key = makeSlug(m.name);
    if (!monsters->contains(key)) return;

    const json& obj = (*monsters)[key];
    copyIfString(obj, "name", m.name);
    copyIfString(obj, "description", m.description);
    copyIfString(obj, "attackMessage", m.attackMessage);
    copyIfString(obj, "fieldNote", m.fieldNote);

    if (m.specialMove.has_value() && obj.contains("specialMove")) {
        const json& sm = obj["specialMove"];
        copyIfString(sm, "name", m.specialMove->name);
        copyIfString(sm, "message", m.specialMove->message);
        copyIfString(sm, "saveSuccessText", m.specialMove->saveSuccessText);
        copyIfString(sm, "saveFailText", m.specialMove->saveFailText);
        copyIfString(sm, "statusName", m.specialMove->statusName);
    }

    if (m.phraseTrigger.has_value() && obj.contains("phraseTrigger")) {
        const json& pt = obj["phraseTrigger"];
        copyIfString(pt, "phrase", m.phraseTrigger->phrase);
        copyIfString(pt, "message", m.phraseTrigger->message);
        copyIfString(pt, "mimirComment", m.phraseTrigger->mimirComment);
    }
}

void Loc::applyToNpc(NPC& npc, const std::string& factoryKey) {
    const json* npcs = resolvePath("npcs");
    if (!npcs || !npcs->is_object() || !npcs->contains(factoryKey)) {
        return;
    }

    const json& obj = (*npcs)[factoryKey];
    copyIfString(obj, "name", npc.name);
    copyIfString(obj, "description", npc.description);
    copyIfString(obj, "vestReaction", npc.vestReaction);

    if (obj.contains("dialogue") && obj["dialogue"].is_array()) {
        const auto& dArr = obj["dialogue"];

        for (size_t i = 0; i < npc.dialogueTree.size() && i < dArr.size(); ++i) {
            copyIfString(dArr[i], "npcText", npc.dialogueTree[i].npcText);

            if (dArr[i].contains("options") && dArr[i]["options"].is_array()) {
                const auto& opts = dArr[i]["options"];

                for (size_t j = 0;
                     j < npc.dialogueTree[i].options.size() && j < opts.size();
                     ++j) {
                    if (opts[j].is_string()) {
                        npc.dialogueTree[i].options[j].playerText =
                            opts[j].get<std::string>();
                    }
                }
            }
        }
    }
}
