#include "HudSync.h"
#include "Terminal.h"
#include "Player.h"
#include "Room.h"
#include "Item.h"
#include "Localization.h"
#include "Utils.h"
#include "CommandHandlers.h"
#include <cctype>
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
    if (id.find("_u4") != std::string::npos || id.rfind("u4_", 0) == 0)
        return Loc::str("ui.hud.floors.u4", "U4 // EDB-SENTRALEN (1988)");
    if (id.find("_u3") != std::string::npos || id.rfind("u3_", 0) == 0 || id.find("basement") != std::string::npos)
        return Loc::str("ui.hud.floors.u3", "U3 // LEGACY BASEMENT");
    if (id.find("_u2") != std::string::npos || id.find("archive") != std::string::npos)
        return Loc::str("ui.hud.floors.u2", "U2 // PAPIRARKIVET");
    if (id.find("_u1") != std::string::npos || id.rfind("u1_", 0) == 0 || id.find("mail") != std::string::npos ||
        id == "locked_cage" || id == "loading_bay")
        return Loc::str("ui.hud.floors.u1", "U1 // POSTMOTTAKET");
    if (id.find("_f2") != std::string::npos || id.find("canteen") != std::string::npos || id.find("meeting") != std::string::npos ||
        id == "room_404" || id == "scope_creep_lounge" || id == "endless_standup" ||
        id == "works_on_my_machine" || id == "nda_bunker" || id == "reply_all" || id == "synergy_sanctum")
        return Loc::str("ui.hud.floors.f2", "2. ETASJE // KANTINE & MØTER");
    if (id.find("_f3") != std::string::npos || id.rfind("dc_", 0) == 0 || id.find("datacenter") != std::string::npos ||
        id == "crac_corridor" || id == "cooling_plant" || id == "server_graveyard" ||
        id == "ups_corridor" || id == "generator_room" || id == "noc" || id == "db_hall" ||
        id == "mainframe_hall" || id == "root_vault")
        return Loc::str("ui.hud.floors.f3", "3. ETASJE // DATASENTER");
    if (id.find("_f4") != std::string::npos || id.rfind("hr_", 0) == 0 ||
        id == "shadow_it_closet" || id == "hms_clinic")
        return Loc::str("ui.hud.floors.f4", "4. ETASJE // HR");
    if (id.find("_f5") != std::string::npos || id.rfind("f5_", 0) == 0)
        return Loc::str("ui.hud.floors.f5", "5. ETASJE // ØKONOMI");
    if (id.find("_f6") != std::string::npos || id.rfind("f6_", 0) == 0)
        return Loc::str("ui.hud.floors.f6", "6. ETASJE // LEDELSE");
    if (id.find("_f7") != std::string::npos || id.rfind("f7_", 0) == 0)
        return Loc::str("ui.hud.floors.f7", "7. ETASJE // STYRET");
    return Loc::str("ui.hud.floors.f1", "1. ETASJE // IT-AVDELINGEN");
}

std::vector<term::MinimapNode> buildFloorMinimap(const Room* startRoom) {
    std::vector<term::MinimapNode> nodes;
    if (!startRoom) return nodes;

    struct QueueEntry {
        const Room* room;
        int x;
        int y;
    };

    struct DirectExitInfo {
        std::string cmd;
        bool isLocked = false;
    };
    std::unordered_map<const Room*, DirectExitInfo> directExits;
    const bool isEn = (Loc::currentLanguage() == Language::English);

    for (const auto& [dir, exit] : startRoom->exits) {
        if (!exit.destination || exit.hidden) continue;
        if (startRoom->id.rfind("stairwell_", 0) == 0 && exit.destination->id.rfind("stairwell_", 0) == 0) continue;

        bool locked = (exit.door && exit.door->isLocked);
        auto it = directExits.find(exit.destination);
        std::string low = toLowerNorwegian(trimCopy(dir));
        bool isCompass = (low == "nord" || low == "sør" || low == "øst" || low == "vest" ||
                          low == "north" || low == "south" || low == "east" || low == "west");

        if (it == directExits.end() || isCompass) {
            directExits[exit.destination] = { (isEn ? "go " : "gå ") + dir, locked };
        }
    }

    const std::string startFloor = detectFloorLabel(startRoom->id);
    std::unordered_map<const Room*, std::pair<int, int>> coords;

    // Skreddersydd rutenett for 1. etasje slik at den asymmetriske rundgangen
    // (3 steg opp i vest vs 4 steg ned i øst + alle møterom) tegnes 100 % uten overlapp
    static const std::unordered_map<std::string, std::pair<int, int>> kFloor1Layout = {
        // Søndre korridor + møterom
        { "supply_room",           { -4,  0 } },
        { "corridor_west",         { -2,  0 } },
        { "rubber_duck_sanctum",   { -1, -1 } },
        { "spawn",                 {  0,  1 } },
        { "corridor",              {  0,  0 } },
        { "sala_segfault",         {  1, -1 } },
        { "corridor_east",         {  2,  0 } },
        { "copy_room_one",         {  2, -2 } },
        { "the_bikeshed",          {  2,  2 } },

        // Vestre kontorlandskap
        { "open_office_one",       { -2, -2 } },
        { "open_office_two",       { -2, -4 } },

        // Nordre korridor + møterom & heis
        { "restrooms_it",          { -4, -6 } },
        { "northern_corridor_one", { -2, -6 } },
        { "northern_corridor_mid", {  0, -6 } },
        { "elevator_f1",           {  0, -4 } },
        { "the_hotfix_hotel",      { -1, -7 } },
        { "service_unavailable",   {  1, -7 } },
        { "northern_corridor_two", {  4, -6 } },

        // Østre kontorlandskap + IT-support + Trappegang
        { "it_support",            {  2, -4 } },
        { "open_office_three",     {  4, -4 } },
        { "open_office_four",      {  4, -2 } },
        { "stairwell_f1",          {  4,  0 } }
    };

    if (startFloor == Loc::str("ui.hud.floors.f1", "1. ETASJE // IT-AVDELINGEN")) {
        std::queue<const Room*> q1;
        std::set<const Room*> seen1;
        q1.push(startRoom);
        seen1.insert(startRoom);

        while (!q1.empty()) {
            const Room* r = q1.front();
            q1.pop();

            auto layoutIt = kFloor1Layout.find(r->id);
            if (layoutIt != kFloor1Layout.end()) {
                coords[r] = layoutIt->second;
            }

            if (!r->visited) continue;

            for (const auto& [dir, exit] : r->exits) {
                if (exit.hidden || !exit.destination) continue;
                const Room* dest = exit.destination;
                if (detectFloorLabel(dest->id) != startFloor) continue;
                if (seen1.insert(dest).second) {
                    q1.push(dest);
                }
            }
        }
    } else {
        // Velg et fast anker-rom på etasjen (helst et som har kompassutganger)
        static std::unordered_map<std::string, const Room*> floorAnchors;
        const Room* anchorRoom = startRoom;
        auto anchorIt = floorAnchors.find(startFloor);
        if (anchorIt != floorAnchors.end() && anchorIt->second != nullptr) {
            anchorRoom = anchorIt->second;
        } else {
            // Hvis startRoom bare har dør-utgang (f.eks. spawn), bruk naborommet med kompassutganger som anker
            bool hasCompass = false;
            for (const auto& [dir, exit] : startRoom->exits) {
                auto [dx, dy] = directionToOffset(dir);
                if (dx != 0 || dy != 0) { hasCompass = true; break; }
            }
            if (!hasCompass) {
                for (const auto& [dir, exit] : startRoom->exits) {
                    if (exit.destination && detectFloorLabel(exit.destination->id) == startFloor) {
                        anchorRoom = exit.destination;
                        break;
                    }
                }
            }
            floorAnchors[startFloor] = anchorRoom;
        }

        std::set<std::pair<int, int>> occupied;

        coords[anchorRoom] = { 0, 0 };
        occupied.insert({ 0, 0 });

        static const std::pair<int, int> kFallbackDirs[] = {
            { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 },
            { 0, -1 }, { 0, 1 }, { 1, 0 }, { -1, 0 }
        };

        // Pass 0: Legg ut alle kompass-forbindelser med steglengde 2 (gir romslig rutenett)
        // Pass 1: Plasser navngitte dører (møterom, toalett, rekvisita) på ledige sideruter
        for (int pass = 0; pass < 2; ++pass) {
            std::queue<QueueEntry> passQ;
            std::set<const Room*> visitedInPass;

            passQ.push({ anchorRoom, 0, 0 });
            visitedInPass.insert(anchorRoom);

            while (!passQ.empty() && coords.size() < 45) {
                QueueEntry cur = passQ.front();
                passQ.pop();
                const Room* r = cur.room;

                for (const auto& [dir, exit] : r->exits) {
                    if (exit.hidden || !exit.destination) continue;
                    const Room* dest = exit.destination;
                    if (detectFloorLabel(dest->id) != startFloor) continue;
                    if (!r->visited && !dest->visited) continue;

                    auto [dx, dy] = directionToOffset(dir);
                    bool isCompass = (dx != 0 || dy != 0);

                    if (pass == 0 && !isCompass) continue;

                    if (coords.find(dest) == coords.end()) {
                        int nx = cur.x;
                        int ny = cur.y;

                        if (isCompass) {
                            int step = 2;
                            int tryX = cur.x + dx * step;
                            int tryY = cur.y + dy * step;
                            while (occupied.count({ tryX, tryY })) {
                                tryX += dx;
                                tryY += dy;
                            }
                            nx = tryX;
                            ny = tryY;
                        } else {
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
                    }

                    if (dest->visited && visitedInPass.insert(dest).second) {
                        auto [dx2, dy2] = coords[dest];
                        passQ.push({ dest, dx2, dy2 });
                    }
                }
            }
        }
    }
    // Sentrer alltid kameraet rundt rommet spilleren står i akkurat nå (startRoom -> 0,0)
    int offsetX = 0;
    int offsetY = 0;
    auto curIt = coords.find(startRoom);
    if (curIt != coords.end()) {
        offsetX = curIt->second.first;
        offsetY = curIt->second.second;
    }

    for (const auto& [r, pos] : coords) {
        term::MinimapNode node;
        node.id = r->id;
        node.label = r->name;
        node.gridX = pos.first - offsetX;
        node.gridY = pos.second - offsetY;
        node.isCurrent = (r == startRoom);
        node.hasMonster = (r->occupant != nullptr && r->occupant->hp > 0);
        node.hasNpc = !r->npcs.empty();
        node.hasItems = !r->items.empty();

        auto dirIt = directExits.find(r);
        if (dirIt != directExits.end()) {
            node.clickCmd = dirIt->second.cmd;
            node.isLocked = dirIt->second.isLocked;
        }

        std::set<const Room*> seenNeighbors;
        for (const auto& [dir, exit] : r->exits) {
            if (exit.hidden || !exit.destination) continue;
            const Room* dest = exit.destination;
            if (!seenNeighbors.insert(dest).second) continue;

            auto destPosIt = coords.find(dest);
            if (destPosIt == coords.end()) continue;

            bool isLocked = (exit.door && exit.door->isLocked);
            node.edges.push_back({
                destPosIt->second.first - pos.first,
                destPosIt->second.second - pos.second,
                isLocked
            });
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
    hud.equippedWeapon = p.equippedWeapon ? p.equippedWeapon->name : Loc::str("ui.hud.none", "Ingen");
    hud.floorLabel = Loc::str("ui.hud.floors.f1", "1. ETASJE // IT-AVDELINGEN");

    const bool isEn = (Loc::currentLanguage() == Language::English);

    auto formatFilledTag = [](const item& it) -> std::string {
        if (!it.isFilled) return "";
        std::string c = toLowerNorwegian(trimCopy(it.contents));
        if (c == "dobbel espresso" || c == "double espresso") {
            return Loc::str("ui.hud.filled_espresso", " (espresso)");
        }
        if (c == "kaffe" || c == "coffee") {
            return Loc::str("ui.hud.filled_coffee", " (kaffe)");
        }
        if (c == "vann" || c == "water") {
            return Loc::str("ui.hud.filled_water", " (vann)");
        }
        return Loc::str("ui.hud.full_tag", " (full)");
    };

    struct InvGroup {
        int priority = 5;
        std::string name;
        std::string tag;
        term::Color col = term::Color::Default;
        std::string filledTag;
        bool isReadable = false;
        bool isUnread = false;
        int count = 1;
    };

    std::vector<InvGroup> groupedInv;

    for (const auto& it : inventory) {
        if (!it) continue;

        bool equipped = isItemEquipped(p, it);
        if (!equipped && p.equippedWeapon && p.equippedWeapon->name == it->name) equipped = true;
        if (!equipped) {
            for (const auto& [slot, armourPiece] : p.equippedArmour) {
                if (armourPiece && armourPiece->name == it->name) {
                    equipped = true;
                    break;
                }
            }
        }
        if (equipped) continue;

        int prio = 5;
        std::string tag = "[*] ";
        term::Color col = term::Color::Default;

        const std::string itemId = getItemId(*it);
        const std::string itemType = toLowerNorwegian(it->type);

        if (itemType == "consumable" || (it->isContainer && it->isFilled)) {
            prio = 0;
            tag = "[+] ";
            col = term::Color::Green;
        } else if (itemType == "weapon") {
            prio = 1;
            tag = "[W] ";
            col = term::Color::Red;
        } else if (itemType == "armour" || itemType == "shield") {
            prio = 2;
            tag = "[A] ";
            col = term::Color::Cyan;
        } else if (it->isQuestItem) {
            prio = 3;
            tag = "[!] ";
            col = term::Color::Yellow;
        } else if (itemType == "spellpage" || itemType == "book" ||
                   itemId == "item_floppy_disk" || itemId == "item_usb_prod_backup_2019" ||
                   !it->teachesRecipe.empty()) {
            prio = 4;
            tag = "[?] ";
            col = term::Color::Magenta;
        }

        bool isReadable = (itemType == "spellpage" || itemType == "book" ||
                           itemId == "item_mythical_man_month");
        bool unread = isItemUnread(p, *it);
        std::string fTag = formatFilledTag(*it);

        bool merged = false;
        for (auto& grp : groupedInv) {
            if (grp.name == it->name && grp.filledTag == fTag &&
                grp.isUnread == unread && grp.tag == tag) {
                grp.count++;
                merged = true;
                break;
            }
        }
        if (!merged) {
            groupedInv.push_back({ prio, it->name, tag, col, std::move(fTag), isReadable, unread, 1 });
        }
    }

    std::sort(groupedInv.begin(), groupedInv.end(), [](const InvGroup& a, const InvGroup& b) {
        if (a.priority != b.priority) return a.priority < b.priority;
        if (a.isUnread != b.isUnread) return a.isUnread > b.isUnread;
        return toLowerNorwegian(a.name) < toLowerNorwegian(b.name);
    });

    for (const auto& grp : groupedInv) {
        std::string label = grp.tag + grp.name + grp.filledTag;
        if (grp.count > 1) label += " (x" + std::to_string(grp.count) + ")";
        if (grp.isUnread) label += Loc::str("ui.hud.unread_tag", " [ULEST]");

        std::string lookCmd = (isEn ? "look " : "se ") + grp.name;
        std::string useCmd  = (grp.isReadable ? (isEn ? "read " : "les ") : (isEn ? "use " : "bruk ")) + grp.name;

        hud.inventoryEntries.push_back({ std::move(label), std::move(lookCmd), std::move(useCmd), grp.col });
    }

    for (const auto& eff : p.activeEffects) {
        hud.activeEffects.push_back(eff.name + " (" + std::to_string(eff.turnsRemaining) + ")");
    }

    if (currentRoom) {
        hud.floorLabel = detectFloorLabel(currentRoom->id);
        hud.roomName = currentRoom->name;
        hud.minimap = buildFloorMinimap(currentRoom);

        static std::string lastRoomId;
        bool enteredNewRoom = (currentRoom->id != lastRoomId);
        lastRoomId = currentRoom->id;

        bool hasLivingMonster = (currentRoom->occupant != nullptr && currentRoom->occupant->hp > 0);

        // 1. State-driven flicker: stays active until the local anomaly/problem is solved
        if ((currentRoom->id == "sala_segfault" && hasLivingMonster) ||
            (currentRoom->id == "mainframe_hall" && hasLivingMonster) ||
            (currentRoom->id == "u3_monolith_hall" && hasLivingMonster) ||
            (currentRoom->id == "cooling_plant" && !p.hasFlag("dc_cooling"))) {
            hud.ambientInstability = 0.32f;
        }

        // 2. One-shot entry glitch: fires once upon entering corrupted/broken rooms
        if (enteredNewRoom) {
            if (currentRoom->id == "room_404" || currentRoom->id == "sala_segfault") {
                term::triggerGlitch(0.75f, 1.6f);
                term::playSound(term::SoundCue::CritFail);
            } else if (currentRoom->id == "service_unavailable" ||
                       currentRoom->id == "elevator_f1" ||
                       currentRoom->id == "elevator_f2") {
                term::triggerGlitch(0.45f, 0.9f);
            }
        }

        // 1. Utganger (Cyan) - slå sammen aliaser og prioriter kompassretning
        auto isCompassDir = [](const std::string& d) {
            std::string low = toLowerNorwegian(trimCopy(d));
            return low == "nord" || low == "sør" || low == "øst" || low == "vest" ||
                   low == "north" || low == "south" || low == "east" || low == "west";
        };

        struct ExitGroup {
            std::string primaryDir;
            std::vector<std::string> aliases;
            bool isLocked = false;
            bool isClosed = false;
        };

        std::vector<ExitGroup> exitGroups;
        std::unordered_map<const Room*, size_t> destToGroup;

        for (const auto& [dir, exit] : currentRoom->exits) {
            if (!exit.destination) continue;
            if (exit.hidden && !exit.destination->visited) continue;

            if (currentRoom->id.rfind("stairwell_", 0) == 0 && exit.destination->id.rfind("stairwell_", 0) == 0) continue;

            auto it = destToGroup.find(exit.destination);
            if (it == destToGroup.end()) {
                destToGroup[exit.destination] = exitGroups.size();
                bool locked = (exit.door && exit.door->isLocked);
                bool closed = (exit.door && !exit.door->isOpen);
                exitGroups.push_back({ dir, {}, locked, closed });
            } else {
                auto& grp = exitGroups[it->second];
                if (isCompassDir(dir) && !isCompassDir(grp.primaryDir)) {
                    if (grp.primaryDir.size() > 1) {
                        grp.aliases.insert(grp.aliases.begin(), grp.primaryDir);
                    }
                    grp.primaryDir = dir;
                } else if (dir.size() > 1) {
                    grp.aliases.push_back(dir);
                }
            }
        }

        const std::string lockedTag = Loc::str("ui.hud.locked_tag", " [Låst]");
        const std::string closedTag = Loc::str("ui.hud.closed_tag", " [Lukket]");

        for (const auto& grp : exitGroups) {
            std::string lbl = grp.primaryDir;
            if (!grp.aliases.empty()) {
                lbl += " (" + grp.aliases[0] + ")";
            }
            if (grp.isLocked) {
                lbl += lockedTag;
            } else if (grp.isClosed) {
                lbl += closedTag;
            }
            std::string goCmd;
            if (grp.isLocked) {
                goCmd = (isEn ? "go " : "gå ") + grp.primaryDir;
            } else if (grp.isClosed) {
                goCmd = (isEn ? "open " : "åpne ") + grp.primaryDir;
            } else {
                goCmd = (isEn ? "go " : "gå ") + grp.primaryDir;
            }

            std::string lookCmd = (isEn ? "look " : "se ") + grp.primaryDir;
            hud.roomEntities.push_back({ lbl, goCmd, lookCmd, term::Color::Cyan });
        }

        // 2. NPC-er i rommet (Grønn) - dedupliser etter navn
        std::set<std::string> seenNpcs;
        for (const auto& npc : currentRoom->npcs) {
            if (!npc || !seenNpcs.insert(npc->name).second) continue;
            std::string talkCmd = (isEn ? "talk " : "snakk ") + npc->name;
            std::string lookCmd = (isEn ? "look " : "se ") + npc->name;
            hud.roomEntities.push_back({ npc->name, talkCmd, lookCmd, term::Color::Green });
        }

        // 3. Gjenstander på gulvet/bordet (Gul)
        for (const auto& it : currentRoom->items) {
            std::string takeCmd = (isEn ? "take " : "ta ") + it.name;
            std::string lookCmd = (isEn ? "look " : "se ") + it.name;
            hud.roomEntities.push_back({ it.name, takeCmd, lookCmd, term::Color::Yellow });
        }

        // 4. Interaktive objekter & viktige detaljer (Magenta)
        std::set<std::string> listedTargets;
        for (const auto& ent : hud.roomEntities) {
            listedTargets.insert(toLowerNorwegian(ent.label));
        }

        const std::string useTag      = Loc::str("ui.hud.use_tag", " [Bruk]");
        const std::string interactTag = Loc::str("ui.hud.interact_tag", " [Interaktiv]");

        // A. Uutførte puzzles / automater
        for (const auto& it : currentRoom->interactables) {
            if (!it.repeatable && p.hasFlag(it.solvedFlagName())) continue;
            if (!it.requiresFlag.empty() && !p.hasFlag(it.requiresFlag) && it.lockedText.empty()) continue;
            if (it.nouns.empty()) continue;

            std::string displayNoun = it.nouns.front();
            std::string lowNoun = toLowerNorwegian(displayNoun);
            if (!listedTargets.insert(lowNoun).second) continue;

            std::string actVerb = isEn ? "use " : "bruk ";
            if (it.id == "synergy_door_puzzle") {
                actVerb = isEn ? "knock " : "bank ";
            } else if (!it.solutions.empty() && !it.solutions.front().verbs.empty()) {
                const std::string& firstVerb = it.solutions.front().verbs.front();
                if (firstVerb.find(' ') != std::string::npos) {
                    actVerb = isEn ? "look " : "se ";
                } else {
                    actVerb = firstVerb + " ";
                }
            }

            std::string leftCmd  = actVerb + displayNoun;
            std::string rightCmd = (isEn ? "look " : "se ") + displayNoun;
            std::string label    = displayNoun + (it.repeatable ? useTag : interactTag);

            hud.roomEntities.push_back({ label, leftCmd, rightCmd, term::Color::Magenta });
        }

        // B. Viktige faste installasjoner i rommet (både norske og engelske scenery-nøkler)
        struct FixtureDef {
            const char* keyword;
            const char* noCmd;
            const char* enCmd;
        };
        static const std::vector<FixtureDef> kKeyFixtures = {
            { "kaffemaskin",      "fyll kaffekopp", "fill coffee mug" },
            { "coffee machine",   "fyll kaffekopp", "fill coffee mug" },
            { "espressomaskin",   "fyll kaffekopp", "fill coffee mug" },
            { "espresso machine", "fyll kaffekopp", "fill coffee mug" },
            { "kaffetrakter",     "fyll kaffekopp", "fill coffee mug" },
            { "coffee maker",     "fyll kaffekopp", "fill coffee mug" },
            { "vannkjøler",       "fyll kaffekopp", "fill coffee mug" },
            { "water cooler",     "fyll kaffekopp", "fill coffee mug" },
            { "vask",             "fyll kaffekopp", "fill coffee mug" },
            { "sink",             "fyll kaffekopp", "fill coffee mug" },
            { "kodepanel",        "se kodepanel",   "look keypad" },
            { "keypad",           "se kodepanel",   "look keypad" },
            { "pc",               "logg inn",       "login" },
            { "oversikt",         "se oversikt",    "look overview" },
            { "overview",         "se oversikt",    "look overview" }
        };

        std::set<std::string> seenFixtureDescs;
        for (const auto& fix : kKeyFixtures) {
            auto scIt = currentRoom->scenery.find(fix.keyword);
            if (scIt == currentRoom->scenery.end()) continue;
            if (!seenFixtureDescs.insert(scIt->second).second) continue;
            if (!listedTargets.insert(fix.keyword).second) continue;

            std::string label = fix.keyword;
            label[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(label[0])));
            std::string leftCmd  = isEn ? fix.enCmd : fix.noCmd;
            std::string rightCmd = std::string(isEn ? "look " : "se ") + fix.keyword;

            hud.roomEntities.push_back({ label, leftCmd, rightCmd, term::Color::Magenta });
        }

        // Kontekstuelle Quickbar-knapper basert på om spilleren er i kamp eller utforsker
        std::vector<std::string> actions;
        if (hasLivingMonster) {
            actions = isEn
                ? std::vector<std::string>{ "attack", "cast", "item", "flee" }
                : std::vector<std::string>{ "angrip", "cast", "item", "flykt" };
        } else {
            actions = isEn
                ? std::vector<std::string>{ "look", "bag", "status", "help" }
                : std::vector<std::string>{ "se", "sekk", "status", "hjelp" };

            if (currentRoom->id.rfind("stairwell_", 0) == 0) {
                actions.push_back(isEn ? "stairs" : "trapp");
            } else if (currentRoom->id == "open_office_four") {
                actions.push_back(isEn ? "login" : "logg inn");
            }
        }
        term::setQuickActions(actions);
    }

    term::updateHud(hud);
}
