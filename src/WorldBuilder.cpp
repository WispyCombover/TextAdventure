#include <unordered_map>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cstdint>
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
    size_t pos = text.find("{ADDR}");
    if (pos != std::string::npos) {
        text.replace(pos, 6, getMemoryAddress(targetRoom));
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

    //Samler alle dører og rom fra alle etasjer
    std::vector<DoorBlueprint> allDoors;
    std::vector<RoomBlueprint> allBlueprints;

    //Etasje U3 - The Legacy Basement
    appendAll(allDoors, getFloorU3Doors());
    appendAll(allBlueprints, getFloorU3Rooms());

    //Etaseje U2 - papirarkivet
    //appendAll(allDoors, getFloorU2Doors());
    appendAll(allBlueprints, getFloorU2Rooms());

    //Etasje U1 - Postmottaket
    appendAll(allDoors, getFloorU1Doors());
    appendAll(allBlueprints, getFloorU1Rooms());

    //Etasje 1 - IT
    appendAll(allDoors, getFloor1Doors());
    appendAll(allBlueprints, getFloor1Rooms());

    //Etasje 2 - Kantine og møteromjungel
    appendAll(allDoors, getFloor2Doors());
    appendAll(allBlueprints, getFloor2Rooms());

    //Etasje 3 - Datasenter
    appendAll(allDoors, getFloor3Doors());
    appendAll(allBlueprints, getFloor3Rooms());

    //Etasje 4 - HR og bedriftshelse
    appendAll(allDoors, getFloor4Doors());
    appendAll(allBlueprints, getFloor4Rooms());

    //Dører
    for (const auto& db : allDoors) {
        auto door = std::make_shared<Room::Door>();
        door->id = db.id;
        door->isLocked = db.locked;
        door->keyName = db.keyName;
        doorLookup[db.id] = door;
    }

    //Bygger alle rom og legger inn innhold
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
                room->scenery[alias] = sc.description;
                if (!sc.hiddenItem.empty()) {
                    room->hiddenItems[alias] = sc.hiddenItem;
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
            room->npcs.push_back(makeNpc());
        }

        for (const auto& makeNpc : bp.npcFactories) {
            auto npc = makeNpc();
            if (npc && !npc->id.empty()) {
                Loc::applyToNpc(*npc, npc->id);
            }
            room->npcs.push_back(std::move(npc));
        }

        // Oversetter romnavn, beskrivelse, scenery og interactables
        Loc::applyToRoom(*room);

        roomLookup[bp.id] = room.get();
        allRooms.push_back(std::move(room));
    }

    //Kobler rommene sammen og legger minneadresse
    for (const auto& bp : allBlueprints) {
        Room* current = roomLookup.at(bp.id);

        for (const auto& sc : bp.scenery) {
            if (!sc.addressTargetId.empty()) {
                Room* addrRoom = roomLookup.at(sc.addressTargetId);
                for (const auto& alias : sc.aliases) {
                    std::string key = toLowerNorwegian(alias);
                    auto it = current->scenery.find(key);
                    std::string baseText = (it != current->scenery.end()) ? it->second : sc.description;
                    current->scenery[key] = injectAddress(baseText, addrRoom);
                }
            }
        }

        for (const auto& ex : bp.exits) {
            Room* dest = roomLookup.at(ex.targetRoomId);
            std::shared_ptr<Room::Door> door = ex.doorId.empty() ? nullptr : doorLookup.at(ex.doorId);

            std::string desc = ex.inspectText;
            if (desc.find("{ADDR}") != std::string::npos) {
                desc = injectAddress(desc, dest);
            } else if (ex.appendTargetAddress) {
                desc += getMemoryAddress(dest);
            }

            current->exits[ex.direction] = { dest, door, desc, ex.hidden };
        }
    }

    //Gir en prosentvis sjanse for at et skrivebord har en gjenglemt kaffekopp
    for (auto& room: allRooms) {
        if (room->id == "spawn" || room->id == "corridor_east") {
            continue;   //Disse får allerde en kopp
        }

        //Se etter skrivebord eller pulter
        bool hasDesk = (room->scenery.count("skrivebord") > 0 ||
                         room->scenery.count("pult") > 0 ||
                         room->scenery.count("puter") > 0 ||
                         toLowerNorwegian(room->description).find("pult") != std::string::npos ||
                         toLowerNorwegian(room->description).find("skrivebord") != std::string::npos);
        if (hasDesk && rollRange(1, 100) <= 40) {   //40% sjanse for gjenlgemt kaffekopp
            room->items.push_back(getItem("kaffekopp"));
        }
    }
    return roomLookup.at("spawn");
}
