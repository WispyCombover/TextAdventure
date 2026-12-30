#include <unordered_map>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <nlohmann/json.hpp>
#include "WorldBuilder.h"
#include "RoomBlueprint.h"
#include "Item.h"
#include "Monster.h"
#include "NPC.h"
#include "Player.h"
#include "Room.h"
#include "Utils.h"
#include "Localization.h"

static std::string getMemoryAddress(const Room* roomPtr) {
    std::ostringstream oss;
    uintptr_t addr = reinterpret_cast<uintptr_t>(roomPtr);
    oss << "0x" << std::uppercase << std::hex << std::setfill('0') << std::setw(sizeof(void*) * 2) << addr;
    return oss.str();
}

static std::string injectAddress(std::string text, const Room* targetRoom) {
    const std::string addrStr = getMemoryAddress(targetRoom);
    size_t pos = 0;
    while ((pos = text.find("{ADDR}", pos)) != std::string::npos) {
        text.replace(pos, 6, addrStr);
        pos += addrStr.size();
    }
    return text;
}

template <typename T>
static void appendAll(std::vector<T>& dest, const std::vector<T>& src) {
    dest.insert(dest.end(), src.begin(), src.end());
}

Room* buildWorld(std::vector<std::unique_ptr<Room>>& allRooms) {
    std::unordered_map<std::string, Room*> roomLookup;
    std::unordered_map<std::string, std::shared_ptr<Room::Door>> doorLookup;
    monsterManual manual;

    std::vector<DoorBlueprint> allDoors;
    std::vector<RoomBlueprint> allBlueprints;

    appendAll(allDoors, getFloorU4Doors());
    appendAll(allBlueprints, getFloorU4Rooms());

    appendAll(allDoors, getFloorU3Doors());
    appendAll(allBlueprints, getFloorU3Rooms());

    appendAll(allBlueprints, getFloorU2Rooms());

    appendAll(allDoors, getFloorU1Doors());
    appendAll(allBlueprints, getFloorU1Rooms());

    appendAll(allDoors, getFloor1Doors());
    appendAll(allBlueprints, getFloor1Rooms());

    appendAll(allDoors, getFloor2Doors());
    appendAll(allBlueprints, getFloor2Rooms());

    appendAll(allDoors, getFloor3Doors());
    appendAll(allBlueprints, getFloor3Rooms());

    appendAll(allDoors, getFloor4Doors());
    appendAll(allBlueprints, getFloor4Rooms());

    appendAll(allDoors, getFloor5Doors());
    appendAll(allBlueprints, getFloor5Rooms());

    appendAll(allDoors, getFloor6Doors());
    appendAll(allBlueprints, getFloor6Rooms());

    appendAll(allDoors, getFloor7Doors());
    appendAll(allBlueprints, getFloor7Rooms());

    for (const auto& db : allDoors) {
        auto door = std::make_shared<Room::Door>();
        door->id = db.id;
        door->isLocked = db.locked;
        door->keyName = db.keyName;
        doorLookup[db.id] = door;
    }

    for (const auto& bp : allBlueprints) {
        auto room = std::make_unique<Room>(bp.name, bp.description);
        room->discoveryXP = bp.discoveryXP;
        room->visited = bp.startsVisited;
        room->id = bp.id;
        room->safeZone = bp.safeZone;
        room->liquidSource = bp.liquidSource;
        room->fillText = bp.fillText;
        room->interactables = bp.interactables;

        for (const auto& itemName : bp.items) {
            room->items.push_back(getItem(itemName));
        }

        for (const auto& sc : bp.scenery) {
            for (const auto& alias : sc.aliases) {
                std::string key = toLowerNorwegian(alias);
                room->scenery[key] = sc.description;
                if (!sc.hiddenItem.empty()) {
                    room->hiddenItems[key] = sc.hiddenItem;
                }
            }
        }

        if (!bp.monsterPool.empty()) {
            if (rollDice(100) <= bp.monsterChancePercent) {
                const auto& pick = bp.monsterPool[rollIndex(bp.monsterPool.size())];
                room->occupant = manual.getMonsterBlueprint(pick.first, pick.second);
            }
        } else if (bp.randomMonsterLevel > 0) {
            room->occupant = manual.getRandomMonster(bp.randomMonsterLevel);
        } else if (bp.fixedMonsterLevel > 0) {
            room->occupant = manual.getMonsterBlueprint(bp.fixedMonsterLevel, bp.fixedMonsterName);
        }

        for (const auto& makeNpc : bp.npcFactories) {
            auto npc = makeNpc();
            if (npc && !npc->id.empty()) {
                Loc::applyToNpc(*npc, npc->id);
            }
            room->npcs.push_back(std::move(npc));
        }

        roomLookup[bp.id] = room.get();
        allRooms.push_back(std::move(room));
    }

    for (const auto& bp : allBlueprints) {
        Room* current = roomLookup.at(bp.id);

        for (const auto& ex : bp.exits) {
            Room* dest = roomLookup.at(ex.targetRoomId);
            std::shared_ptr<Room::Door> door = ex.doorId.empty() ? nullptr : doorLookup.at(ex.doorId);
            current->exits[ex.direction] = { dest, door, ex.inspectText, ex.hidden };
        }

        Loc::applyToRoom(*current);

        // Synkroniser hiddenItems og {ADDR} på oversatte scenery-aliaser via indeks
        const auto* jsonScenery = Loc::raw("rooms." + bp.id + ".scenery");
        for (size_t idx = 0; idx < bp.scenery.size(); ++idx) {
            const auto& sc = bp.scenery[idx];

            std::vector<std::string> allAliases;
            for (const auto& alias : sc.aliases) {
                allAliases.push_back(toLowerNorwegian(alias));
            }
            if (jsonScenery && jsonScenery->is_array() && idx < jsonScenery->size()) {
                const auto& jSc = (*jsonScenery)[idx];
                if (jSc.is_object() && jSc.contains("aliases") && jSc["aliases"].is_array()) {
                    for (const auto& jAlias : jSc["aliases"]) {
                        if (jAlias.is_string()) {
                            allAliases.push_back(toLowerNorwegian(jAlias.get<std::string>()));
                        }
                    }
                }
            }

            if (!sc.hiddenItem.empty()) {
                for (const auto& key : allAliases) {
                    if (current->scenery.count(key) > 0) {
                        current->hiddenItems[key] = sc.hiddenItem;
                    }
                }
            }

            if (!sc.addressTargetId.empty()) {
                Room* addrRoom = roomLookup.at(sc.addressTargetId);
                for (const auto& key : allAliases) {
                    auto it = current->scenery.find(key);
                    if (it != current->scenery.end()) {
                        it->second = injectAddress(it->second, addrRoom);
                    }
                }
            }
        }

        for (const auto& ex : bp.exits) {
            Room* dest = roomLookup.at(ex.targetRoomId);
            for (auto& [dir, roomEx] : current->exits) {
                if (roomEx.destination == dest) {
                    if (roomEx.description.find("{ADDR}") != std::string::npos) {
                        roomEx.description = injectAddress(roomEx.description, dest);
                    } else if (ex.appendTargetAddress) {
                        roomEx.description += getMemoryAddress(dest);
                    }
                }
            }
        }
    }

    auto getFloorKey = [](const std::string& id) -> std::string {
        if (id.rfind("u4_", 0) == 0 || id == "stairwell_u4") return "U4";
        if (id.rfind("u3_", 0) == 0 || id == "stairwell_u3") return "U3";
        if (id.rfind("archive_", 0) == 0 || id == "stairwell_u2") return "U2";
        if (id.rfind("u1_", 0) == 0 || id == "stairwell_u1" || id == "mailroom_hub" ||
            id == "parcel_shelves" || id == "locked_cage" || id == "loading_bay") return "U1";
        if (id.rfind("dc_", 0) == 0 || id == "stairwell_f3" || id == "elevator_f3" ||
            id == "crac_corridor" || id == "cooling_plant" || id == "server_graveyard" ||
            id == "ups_corridor" || id == "generator_room" || id == "noc" ||
            id == "db_hall" || id == "mainframe_hall" || id == "root_vault") return "F3";
        if (id.rfind("hr_", 0) == 0 || id == "stairwell_f4" || id == "shadow_it_closet" ||
            id == "hms_clinic") return "F4";
        if (id.rfind("f5_", 0) == 0 || id == "stairwell_f5") return "F5";
        if (id.find("_f2") != std::string::npos || id == "canteen_main" || id == "canteen_kitchen" ||
            id == "scope_creep_lounge" || id == "endless_standup" || id == "meeting_corridor_west" ||
            id == "works_on_my_machine" || id == "nda_bunker" || id == "reply_all" ||
            id == "synergy_sanctum" || id == "room_404") return "F2";
        return "F1";
    };

    auto roomHasCoffeeCup = [](const Room& r) -> bool {
        for (const auto& it : r.items) {
            if (getItemId(it) == "item_coffee_mug") return true;
        }
        for (const auto& [alias, hidden] : r.hiddenItems) {
            if (toLowerNorwegian(hidden) == "kaffekopp" || toLowerNorwegian(hidden) == "item_coffee_mug") {
                return true;
            }
        }
        return false;
    };

    static const std::vector<std::string> surfaceKeywords = {
        "skrivebord", "pult", "pulter", "bord", "skranke",
        "vaktbord", "kortbord", "arbeidsbenk", "disk",
        "desk", "desks", "table", "tables", "counter", "workbench"
    };

    auto isSuitableForCup = [&](const Room& r) -> bool {
        if (r.id.find("stairwell") != std::string::npos || r.id.find("elevator") != std::string::npos) {
            return false;
        }
        std::string descLower = toLowerNorwegian(r.description);
        for (const auto& kw : surfaceKeywords) {
            if (r.scenery.count(kw) > 0 || descLower.find(kw) != std::string::npos) {
                return true;
            }
        }
        return false;
    };

    std::unordered_map<std::string, bool> floorHasCup;
    std::unordered_map<std::string, std::vector<Room*>> floorCandidates;

    for (auto& room : allRooms) {
        std::string floor = getFloorKey(room->id);
        if (roomHasCoffeeCup(*room)) {
            floorHasCup[floor] = true;
            continue;
        }
        if (isSuitableForCup(*room)) {
            floorCandidates[floor].push_back(room.get());
            if (rollRange(1, 100) <= 40) {
                room->items.push_back(getItem("item_coffee_mug"));
                floorHasCup[floor] = true;
            }
        }
    }

    for (auto& [floor, candidates] : floorCandidates) {
        if (!floorHasCup[floor] && !candidates.empty()) {
            Room* chosen = candidates[rollIndex(candidates.size())];
            chosen->items.push_back(getItem("item_coffee_mug"));
            floorHasCup[floor] = true;
        }
    }

    return roomLookup.at("spawn");
}
