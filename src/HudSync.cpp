#include "HudSync.h"
#include "Terminal.h"
#include "Player.h"
#include "Room.h"
#include "Item.h"
#include "Utils.h"
#include <queue>
#include <set>
#include <unordered_map>
#include <utility>

namespace {

// Maps standard compass/door exit names to grid offsets; named doors fall back to nearest free neighbor
std::pair<int, int> directionToOffset(const std::string& rawDir) {
    const std::string d = toLowerNorwegian(trimCopy(rawDir));
    if (d == "nord" || d == "north" || d == "n") return {  0, -1 };
    if (d == "sør"  || d == "south" || d == "s") return {  0,  1 };
    if (d == "øst"  || d == "east"  || d == "e" || d == "ø") return {  1,  0 };
    if (d == "vest" || d == "west"  || d == "w" || d == "v") return { -1,  0 };
    return { 0, 0 };
}

std::string detectFloorLabel(const std::string& roomId) {
    const std::string id = toLowerNorwegian(roomId);
    if (id.find("_u3") != std::string::npos || id.find("basement") != std::string::npos) return "U3 // LEGACY BASEMENT";
    if (id.find("_u2") != std::string::npos || id.find("archive")  != std::string::npos) return "U2 // PAPIRARKIVET";
    if (id.find("_u1") != std::string::npos || id.find("mail")     != std::string::npos) return "U1 // POSTMOTTAKET";
    if (id.find("_f2") != std::string::npos || id.find("canteen")  != std::string::npos || id.find("meeting") != std::string::npos)
        return "2. ETASJE // KANTINE & MØTER";
    if (id.find("_f3") != std::string::npos || id.find("datacenter") != std::string::npos) return "3. ETASJE // DATASENTER";
    if (id.find("_f4") != std::string::npos || id.find("hr_")      != std::string::npos) return "4. ETASJE // HR";
    if (id.find("_f5") != std::string::npos) return "5. ETASJE // ØKONOMI";
    if (id.find("_f6") != std::string::npos) return "6. ETASJE // LEDELSE";
    if (id.find("_f7") != std::string::npos) return "7. ETASJE // STYRET";
    return "1. ETASJE // IT-AVDELINGEN";
}

std::vector<term::MinimapNode> buildFloorMinimap(const Room* startRoom) {
    std::vector<term::MinimapNode> nodes;
    if (!startRoom) return nodes;

    struct QueueEntry {
        const Room* room;
        int x;
        int y;
    };

    std::unordered_map<const Room*, std::pair<int, int>> coords;
    std::set<std::pair<int, int>> occupied;
    std::queue<QueueEntry> q;

    coords[startRoom] = { 0, 0 };
    occupied.insert({ 0, 0 });
    q.push({ startRoom, 0, 0 });

    // Preferred fallback offsets for named meeting-room doors (e.g. "rubber duck sanctum", "dør")
    static const std::pair<int, int> kFallbackDirs[] = {
        { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 },
        { 1, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 }
    };

    while (!q.empty() && nodes.size() < 32) {
        QueueEntry cur = q.front();
        q.pop();

        const Room* r = cur.room;
        term::MinimapNode node;
        node.id = r->id;
        node.label = r->name;
        node.gridX = cur.x;
        node.gridY = cur.y;
        node.isCurrent = (r == startRoom);
        node.hasMonster = (r->occupant != nullptr && r->occupant->hp > 0);
        node.hasNpc = !r->npcs.empty();
        node.hasItems = !r->items.empty();

        // Deduplicate multiple exit aliases pointing to the same destination room
        std::set<const Room*> seenNeighbors;

        for (const auto& [dir, exit] : r->exits) {
            if (exit.hidden || !exit.destination) continue;
            // Stop BFS at stairwell floor transitions so each floor draws cleanly on its own radar
            if (r->id.rfind("stairwell_", 0) == 0 && exit.destination->id.rfind("stairwell_", 0) == 0) {
                continue;
            }

            const Room* dest = exit.destination;
            if (!seenNeighbors.insert(dest).second) continue;

            // Fog of war: only plot visited rooms or immediate visible neighbors of visited rooms
            if (!r->visited && !dest->visited) continue;

            int nx = cur.x;
            int ny = cur.y;

            auto existingIt = coords.find(dest);
            if (existingIt != coords.end()) {
                nx = existingIt->second.first;
                ny = existingIt->second.second;
            } else {
                auto [dx, dy] = directionToOffset(dir);
                if (dx != 0 || dy != 0) {
                    int tryX = cur.x + dx;
                    int tryY = cur.y + dy;
                    if (occupied.count({ tryX, tryY })) {
                        // Extend corridor by 1 step if an adjacent slot is already taken
                        tryX += dx;
                        tryY += dy;
                    }
                    if (!occupied.count({ tryX, tryY })) {
                        nx = tryX;
                        ny = tryY;
                    }
                }
                if (nx == cur.x && ny == cur.y) {
                    for (const auto& [fdx, fdy] : kFallbackDirs) {
                        if (!occupied.count({ cur.x + fdx, cur.y + fdy })) {
                            nx = cur.x + fdx;
                            ny = cur.y + fdy;
                            break;
                        }
                    }
                }

                coords[dest] = { nx, ny };
                occupied.insert({ nx, ny });
                if (dest->visited) {
                    q.push({ dest, nx, ny });
                }
            }

            bool isLocked = (exit.door && exit.door->isLocked);
            node.edges.push_back({ nx - cur.x, ny - cur.y, isLocked });
        }

        nodes.push_back(std::move(node));
    }

    return nodes;
}

} // namespace

void syncHud(const player& p,
             const Room* currentRoom,
             const std::vector<std::shared_ptr<item>>& inventory) {
    term::HudState hud;
    hud.playerName = p.name;
    hud.level = p.playerLvl;
    hud.hp = p.playerHP;
    hud.maxHp = p.playerMaxHP;
    hud.mana = p.playerMana;
    hud.maxMana = p.playerMaxMana;
    hud.ac = p.getTotalAC();
    hud.bandwidthText = formatDataCurrency(p.dataBalanceKB);
    hud.equippedWeapon = p.equippedWeapon ? p.equippedWeapon->name : "Ingen";

    for (const auto& it : inventory) {
        if (!it) continue;
        std::string label = it->name;
        if (it->isFilled) label += " (full)";
        hud.inventoryItems.push_back(std::move(label));
    }

    for (const auto& eff : p.activeEffects) {
        hud.activeEffects.push_back(eff.name + " (" + std::to_string(eff.turnsRemaining) + ")");
    }

    if (currentRoom) {
        hud.floorLabel = detectFloorLabel(currentRoom->id);
        hud.roomName = currentRoom->name;
        hud.minimap = buildFloorMinimap(currentRoom);
    }

    term::updateHud(hud);
}
