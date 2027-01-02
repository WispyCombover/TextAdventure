#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "Consumables.h"
#include "Interactable.h"
#include "Mimir.h"
#include "Room.h"
#include "RoomBlueprint.h"
#include "Utils.h"
#include "Terminal.h"
#include "Localization.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <iterator>
#include <string>
#include <sstream>
#include <cstdint>

namespace {

struct MatchTarget {
    enum class Kind { Inventory, RoomItem, Scenery };
    Kind kind;
    std::string label;
    size_t index = 0;
    std::string sceneryKey;
};

std::optional<MatchTarget> resolveExamineOrLookTarget(
    const std::string& cleanTarget,
    const Room* currentRoom,
    const std::vector<std::shared_ptr<item>>& inventory,
    const std::string& promptContext)
{
    std::vector<MatchTarget> matches;
    std::vector<std::string> seenInv;

    const std::string inInvSuffix  = Loc::str("ui.world.in_inventory_suffix", " (i sekken)");
    const std::string inRoomSuffix = Loc::str("ui.world.in_room_suffix", " (i rommet)");

    for (size_t i = 0; i < inventory.size(); ++i) {
        std::string lower = toLowerNorwegian(inventory[i]->name);
        if (lower == cleanTarget || getItemId(*inventory[i]) == cleanTarget) {
            return MatchTarget{ MatchTarget::Kind::Inventory, inventory[i]->name, i, "" };
        }
        if (lower.find(cleanTarget) != std::string::npos &&
            std::find(seenInv.begin(), seenInv.end(), lower) == seenInv.end()) {
            seenInv.push_back(lower);
            matches.push_back({ MatchTarget::Kind::Inventory, inventory[i]->name + inInvSuffix, i, "" });
        }
    }

    for (size_t i = 0; i < currentRoom->items.size(); ++i) {
        std::string lower = toLowerNorwegian(currentRoom->items[i].name);
        if (lower == cleanTarget || getItemId(currentRoom->items[i]) == cleanTarget) {
            return MatchTarget{ MatchTarget::Kind::RoomItem, currentRoom->items[i].name, i, "" };
        }
        if (lower.find(cleanTarget) != std::string::npos) {
            matches.push_back({ MatchTarget::Kind::RoomItem, currentRoom->items[i].name + inRoomSuffix, i, "" });
        }
    }

    for (const auto& [key, desc] : currentRoom->scenery) {
        std::string lowerKey = toLowerNorwegian(key);
        if (lowerKey == cleanTarget) {
            return MatchTarget{ MatchTarget::Kind::Scenery, key, 0, key };
        }
        if (lowerKey.find(cleanTarget) != std::string::npos || cleanTarget.find(lowerKey) != std::string::npos) {
            matches.push_back({ MatchTarget::Kind::Scenery, key, 0, key });
        }
    }

    if (matches.empty()) {
        for (const auto& [key, desc] : currentRoom->scenery) {
            if (fuzzyMatches(cleanTarget, key)) {
                matches.push_back({ MatchTarget::Kind::Scenery, key, 0, key });
            }
        }
        for (size_t i = 0; i < currentRoom->items.size(); ++i) {
            if (fuzzyMatches(cleanTarget, currentRoom->items[i].name)) {
                matches.push_back({ MatchTarget::Kind::RoomItem, currentRoom->items[i].name + inRoomSuffix, i, "" });
            }
        }
    }

    if (matches.empty()) return std::nullopt;
    if (matches.size() == 1) return matches[0];

    std::cout << Loc::fmt("ui.world.multiple_matches",
        "Flere ting matcher '{query}'. {context}",
        { {"query", cleanTarget}, {"context", promptContext} }) << "\n";
    for (size_t i = 0; i < matches.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << matches[i].label << "\n";
    }
    std::cout << "  [0] " << Loc::str("ui.commands.cancel", "Avbryt") << "\n> ";

    std::string choice;
    term::readLine(choice);
    choice = toLowerNorwegian(trimCopy(choice));

    try {
        int num = std::stoi(choice);
        if (num == 0) return MatchTarget{ MatchTarget::Kind::Scenery, "__CANCELLED__", 0, "" };
        if (num >= 1 && static_cast<size_t>(num) <= matches.size()) {
            return matches[num - 1];
        }
    } catch (...) {}

    std::cout << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << "\n";
    return MatchTarget{ MatchTarget::Kind::Scenery, "__CANCELLED__", 0, "" };
}

bool isNumericCode(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); });
}

bool isDeskTarget(const std::string& cleanTarget) {
    return cleanTarget == "skrivebord" ||
           cleanTarget == "pult" ||
           cleanTarget == "arbeidsstasjon" ||
           cleanTarget == "desk" ||
           cleanTarget == "workstation";
}

void printPlayerDeskDescription(const player& p) {
    std::string desc = Loc::str("ui.desk.intro",
        "Din egen arbeidsstasjon. Den bærer tydelig preg av lange dager og altfor mange hastesaker.") + "\n\n";

    switch (p.background) {
        case Background::SelfTaught:
            desc += Loc::str("ui.desk.bg_selftaught",
                "På pulten ligger en hjemmelaget ... ett eller annet ... drevet av en Raspberry Pi og en skog av kabler og blinkende lysdioder, et mekanisk tastatur uten bokstaver på tastene, og en kaffekopp dekket av klistremerker fra obskure Linux-distroer.");
            break;
        case Background::Support:
            desc += Loc::str("ui.desk.bg_support",
                "Arbeidsstasjonen din er utstyrt med en Dymo label-maker, buntbånd i tre størrelser, et krus med teksten 'Har du prøvd å skru den av og på?' og en pent stablet haug med patchekabler.");
            break;
        case Background::Student:
            desc += Loc::str("ui.desk.bg_student",
                "Halve pulten er dekket av tunge pensumbøker i algoritmer og datastrukturer, en kopp med hurtignudler og en utskrift av en øving med rød tusj i margen.");
            break;
        case Background::NepotismHire:
            desc += Loc::str("ui.desk.bg_nepotism",
                "Pulten er mistenkelig strøken. Tastaturet ser ut til å være helt ubrukt, ved siden av ligger et innrammet bilde av styrelederen på golftur, og en gullforgylt kaffekopp med teksten 'Verdens beste nevø' står midt på skriveunderlaget.");
            break;
        case Background::VibeCoder:
            desc += Loc::str("ui.desk.bg_vibecoder",
                "På skrivebordet ligger tre ark med utskrevne prompt-maler, på tastaturet er Ctrl-, C- og V-tastene slitt helt ned til plastikken, og ved siden av ligger en notatblokk der det bare står 'Be KI-en fikse det' med store bokstaver.");
            break;
        default:
            desc += Loc::str("ui.desk.bg_default",
                "Pulten er dekket av kabler, halvtomme kaffekopper og uåpnede Jira-tickets.");
            break;
    }

    if (p.pcFriedTicks > 0) {
        desc += " " + Loc::str("ui.desk.pc_fried",
            "Skjermen til PC-en din er kullsvart, og det stiger en tynn stripe grå røyk opp fra USB-porten.");
    } else if (p.hasFlag("pc_unlocked")) {
        desc += " " + Loc::str("ui.desk.pc_unlocked",
            "PC-en din står fremdeles vidåpen og ulåst med skrivebordet fremme – stikk i strid med samtlige instrukser fra SecOps.");
    } else {
        desc += " " + Loc::str("ui.desk.pc_locked",
            "Skjermen til PC-en din viser 'LOGG INN'.");
    }

    desc += "\n\n" + Loc::str("ui.desk.outro",
        "Under skjermen henger en gul post-it-lapp, og en skuff under bordplaten er låst med en RFID-leser.");
    printWrapped(desc);
}

void handleRoomRespawns(Room* room, const std::vector<std::shared_ptr<item>>& inventory) {
    if (room == nullptr || room->id != "spawn") {
        return;
    }

    bool cupInRoom = std::any_of(room->items.begin(), room->items.end(), [](const item& it) {
        return getItemId(it) == "item_coffee_mug";
    });

    bool cupInInventory = hasItemWithId(inventory, "item_coffee_mug");

    if (!cupInRoom && !cupInInventory) {
        room->items.push_back(getItem("item_coffee_mug"));
    }
}

} // namespace

void handleExamine(const std::string& targetName, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory, const player& p)
{
    if (targetName.empty()) {
        std::cout << Loc::str("ui.world.examine_what", "Hva vil du undersøke nærmere?") << "\n";
        return;
    }

    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));
    stripPrefix(cleanTarget, "på");
    stripPrefix(cleanTarget, "at");
    stripPrefix(cleanTarget, "on");
    if (cleanTarget.empty()) {
        std::cout << Loc::str("ui.world.examine_what", "Hva vil du undersøke nærmere?") << "\n";
        return;
    }

    if (currentRoom->id == "open_office_four" && isDeskTarget(cleanTarget))
    {
        printPlayerDeskDescription(p);
        return;
    }

    auto match = resolveExamineOrLookTarget(
        cleanTarget, currentRoom, inventory,
        Loc::str("ui.world.examine_prompt", "Hva vil du undersøke?"));
    if (!match) {
        std::cout << Loc::fmt("ui.world.examine_nothing",
            "Du finner ingenting uvanlig ved '{target}'.", { {"target", targetName} }) << "\n";
        return;
    }
    if (match->label == "__CANCELLED__") return;

    if (match->kind == MatchTarget::Kind::Inventory) {
        inspectItem(*inventory[match->index]);
    }
    else if (match->kind == MatchTarget::Kind::RoomItem) {
        inspectItem(currentRoom->items[match->index]);
    }
    else if (match->kind == MatchTarget::Kind::Scenery) {
        const std::string& key = match->sceneryKey;
        printWrapped(currentRoom->scenery.at(key));

        auto hiddenIt = currentRoom->hiddenItems.find(key);
        if (hiddenIt != currentRoom->hiddenItems.end()) {
            item foundItem = getItem(hiddenIt->second);
            std::cout << Loc::fmt("ui.world.found_hidden_item",
                "Du roter litt rundt og finner: [{item}]! (Lagt til i sekken)",
                { {"item", foundItem.name} }) << "\n";
            inventory.push_back(std::make_shared<item>(foundItem));

            const std::string foundKey = hiddenIt->second;
            std::erase_if(currentRoom->hiddenItems, [&foundKey](const auto& entry) {
                return entry.second == foundKey;
            });
        }
    }
}

void handleCode(const std::string& codeInput, Room* currentRoom)
{
    bool hasKeypad = (currentRoom->scenery.find("kodepanel") != currentRoom->scenery.end() ||
                      currentRoom->scenery.find("keypad") != currentRoom->scenery.end());
    if (!hasKeypad)
    {
        std::cout << Loc::str("ui.world.no_keypad", "Det er ikke noe kodepanel her.") << "\n";
        return;
    }

    if (codeInput.empty())
    {
        std::cout << Loc::str("ui.world.enter_code_prompt", "Hvilken kode vil du taste inn? (F.eks. '1234')") << "\n";
        return;
    }

    Room::Exit* matchingExit = nullptr;
    bool hasAnyKeypadDoor = false;

    for (auto& [dir, exit] : currentRoom->exits)
    {
        if (exit.door && isNumericCode(exit.door->keyName))
        {
            hasAnyKeypadDoor = true;
            if (exit.door->keyName == codeInput)
            {
                matchingExit = &exit;
                break;
            }
        }
    }

    if (!hasAnyKeypadDoor)
    {
        std::cout << Loc::str("ui.world.keypad_unconnected",
            "Kodepanelet ser ikke ut til å være koblet til noen låst dør her.") << "\n";
        return;
    }

    if (matchingExit && matchingExit->door)
    {
        if (!matchingExit->door->isLocked)
        {
            std::cout << Loc::str("ui.world.keypad_already_unlocked",
                "Panelet lyser allerede grønt. Døren er ulåst!") << "\n";
        }
        else
        {
            matchingExit->door->isLocked = false;
            matchingExit->door->isOpen = true;
            std::cout << Loc::fmt("ui.world.keypad_success",
                "*BIIIP!* Kodepanelet blinker grønt, og låsen inn til {room} klikker opp!",
                { {"room", matchingExit->destination->name} }) << "\n";
        }
    }
    else
    {
        std::cout << Loc::str("ui.world.keypad_fail", "*BRRRZT!* Rødt lys. Feil kode.") << "\n";
    }
}

void printRoomDescription(const Room* room, const std::string& bannerMsg)
{
    ui::clearScreen();
    ui::printSectionHeader(room->name);

    if (!bannerMsg.empty()) {
        std::cout << ui::GREEN << bannerMsg << ui::RESET << "\n";
    }

    printWrapped(room->description);

    if (!room->items.empty())
    {
        std::cout << "\n" << Loc::str("ui.world.items_here", "Du ser følgende gjenstander her:") << "\n";
        for (const auto& it : room->items)
        {
            std::cout << ui::YELLOW << "- " << it.name << ui::RESET << "\n";
        }
    }

    if (!room->hazards.empty()) {
        std::cout << Loc::str("ui.world.hazards_here", "På gulvet ligger det strødd: ");
        for (size_t i = 0; i < room->hazards.size(); ++i) {
            std::cout << ui::YELLOW << room->hazards[i].name << ui::RESET
                      << (i + 1 < room->hazards.size() ? ", " : ".\n");
        }
    }

    if (!room->npcs.empty())
    {
        std::vector<const NPC*> visibleNpcs;
        std::vector<const NPC*> audibleNpcs;
        for (const auto& npc : room->npcs) {
            if (npc->isVoiceOnly) audibleNpcs.push_back(npc.get());
            else                  visibleNpcs.push_back(npc.get());
        }

        if (!visibleNpcs.empty()) {
            std::cout << "\n" << Loc::str("ui.world.npcs_here", "Du ser følgende skikkelser her:") << "\n";
            for (const auto* npc : visibleNpcs) {
                std::cout << ui::GREEN << "- " << npc->name << ui::RESET << "\n";
            }
        }
        if (!audibleNpcs.empty()) {
            std::cout << "\n" << Loc::str("ui.world.voices_here", "Du hører:") << "\n";
            for (const auto* npc : audibleNpcs) {
                std::cout << ui::GREEN << "- " << npc->name << ui::RESET << "\n";
            }
        }
    }
}

void arriveInRoom(player& p, Room*& currentRoom, Room* destination, const ItemList& inventory)
{
    p.lastRoom = currentRoom;
    currentRoom = destination;

    handleRoomRespawns(currentRoom, inventory);
    restockVendingMachines(currentRoom);
    printRoomDescription(currentRoom);

    if (!currentRoom->visited)
    {
        currentRoom->visited = true;
        if (currentRoom->discoveryXP > 0)
        {
            std::cout << "\n" << Loc::fmt("ui.world.discovered_room",
                "[UTFORSKET] Du oppdaget {room}! (+{xp} XP)",
                { {"room", currentRoom->name}, {"xp", std::to_string(currentRoom->discoveryXP)} }) << "\n";
            p.gainXp(currentRoom->discoveryXP);
        }
        mimir::react(mimir::Event::FirstVisit, p, currentRoom);
    }
}

void handleMove(const std::string& direction, player& p, Room*& currentRoom, const std::vector<std::shared_ptr<item>>& inventory)
{
    std::string cleanDir = toLowerNorwegian(trimCopy(direction));

    // 1. Null-pointer dereference!
    if (cleanDir == "0x0" || cleanDir == "0x00000000" || cleanDir == "nullptr" || cleanDir == "null") {
        std::cout << ui::RED << ui::BOLD
                  << Loc::str("ui.world.nullptr_crash",
                      "[SEGMENTATION FAULT (CORE DUMPED)]: Du forsøkte å dereferere 0x00000000! "
                      "Virkeligheten vrenger seg et brøkdels sekund før kjernen ruller deg tilbake (-2 HP).")
                  << ui::RESET << "\n";
        p.playerHP = std::max(1, p.playerHP - 2);
        return;
    }

    // 2. Gå direkte til en minneadresse (0x...) hvis et naborom har den adressen!
    if (cleanDir.rfind("0x", 0) == 0) {
        for (const auto& [dirName, exit] : currentRoom->exits) {
            if (exit.hidden || !exit.destination) continue;
            std::ostringstream addrStream;
            addrStream << "0x" << std::hex << reinterpret_cast<uintptr_t>(exit.destination);
            if (toLowerNorwegian(addrStream.str()) == cleanDir) {
                cleanDir = dirName; // Rut om til vanlig dørbevegelse (så låser/bosser respekteres!)
                break;
            }
        }
    }

    if (!currentRoom->exits.count(cleanDir)) {
        for (const auto& [dirName, exit] : currentRoom->exits) {
            if (exit.hidden) continue;
            if (fuzzyMatches(cleanDir, dirName)) {
                cleanDir = dirName;
                break;
            }
        }
    }

    if (currentRoom->exits.count(cleanDir))
    {
        Room::Exit& exit = currentRoom->exits[cleanDir];
        if (exit.hidden)
        {
            std::cout << Loc::str("ui.world.cannot_go", "Du kan ikke gå den veien.") << "\n";
            return;
        }
        if (exit.door)
        {
            if (exit.door->id == "lift")
            {
                std::cout << Loc::str("ui.world.lift_broken",
                    "Heisdørene står bom fast, og det henger en lapp på dem: 'UTE AV DRIFT – Går i uendelig løkke mellom 2. og 3. etasje (JIRA-404).'") << "\n";
                return;
            }
            if (exit.door->isLocked && p.hasFlag("unlock_door:" + exit.door->id)) {
                exit.door->isLocked = false;
            }
            if (exit.door->isLocked)
            {
                if (isNumericCode(exit.door->keyName)) {
                    std::cout << Loc::str("ui.world.door_locked_keypad",
                        "Døren er låst med et kodepanel (bruk 'tast <kode>').") << "\n";
                } else if (!exit.door->keyName.empty()) {
                    std::cout << Loc::str("ui.world.door_locked_key",
                        "Døren er låst med kortleser eller nøkkellås (bruk 'lås opp <retning>').") << "\n";
                } else {
                    std::cout << Loc::str("ui.world.door_locked",
                        "Døren er låst.") << "\n";
                }
                return;
            }
            if (!exit.door->isOpen)
            {
                std::cout << Loc::str("ui.world.door_closed", "Døren er lukket. Du må åpne den først.") << "\n";
                return;
            }
        }

        arriveInRoom(p, currentRoom, exit.destination, inventory);
    }
    else
    {
        std::cout << Loc::str("ui.world.cannot_go", "Du kan ikke gå den veien.") << "\n";
    }
}

bool handleStairwell(
    player& p,
    Room*& currentRoom,
    const std::vector<std::unique_ptr<Room>>& allRooms,
    const std::vector<std::shared_ptr<item>>& inventory,
    const std::string& lowerInput)
{
    bool isStairRoom = (currentRoom->id == "stairwell_f1" ||
                        currentRoom->id == "stairwell_f2" ||
                        currentRoom->id == "stairwell_f3" ||
                        currentRoom->id == "stairwell_f4" ||
                        currentRoom->id == "stairwell_f5" ||
                        currentRoom->id == "stairwell_u1" ||
                        currentRoom->id == "stairwell_u2" ||
                        currentRoom->id == "stairwell_u3");

    if (!isStairRoom)
    {
        return false;
    }

    bool wantsStairs = Loc::matchesVerbGroup(lowerInput, "stairs") ||
                       lowerInput == "gå opp" || lowerInput == "gå ned" ||
                       lowerInput == "opp" || lowerInput == "ned" ||
                       lowerInput == "go up" || lowerInput == "go down" ||
                       lowerInput == "up" || lowerInput == "down";

    if (!wantsStairs)
    {
        return false;
    }

    struct FloorOption {
        std::string code;           // Det som vises i [ ] og sendes til quickActions
        std::vector<std::string> aliases; // Alle måter spilleren kan skrive det på
        std::string labelKey;
        std::string fallbackLabel;
        std::string targetRoomId;
        std::string requiredItemId;
        std::string lockReasonKey;
        std::string fallbackLockReason;
    };

    const bool isEn = (Loc::currentLanguage() == Language::English);
    const std::vector<FloorOption> floors = {
        { "5",  { "5" },                  "ui.floors.f5", "5. etasje - Økonomi, Controlling & Juridisk", "stairwell_f5", "item_root_keycard",    "ui.floors.lock_f5", "LÅST: Krever Root-adgangskort" },
        { "4",  { "4" },                  "ui.floors.f4", "4. etasje - HR og bedriftshelse",             "stairwell_f4", "",                     "",                  "" },
        { "3",  { "3" },                  "ui.floors.f3", "3. etasje - Datasenter",                      "stairwell_f3", "item_keycard_level_5", "ui.floors.lock_f3", "LÅST: Krever Adgangskort nivå 5" },
        { "2",  { "2" },                  "ui.floors.f2", "2. etasje - Kantina & Møterom",               "stairwell_f2", "",                     "",                  "" },
        { "1",  { "1" },                  "ui.floors.f1", "1. etasje - IT-avdelingen",                   "stairwell_f1", "",                     "",                  "" },
        { isEn ? "B1" : "U1", { "u1", "b1", "-1" }, "ui.floors.u1", "U1 - Postmottaket",                 "stairwell_u1", "",                     "",                  "" },
        { isEn ? "B2" : "U2", { "u2", "b2", "-2" }, "ui.floors.u2", "U2 - Papirarkivet",                 "stairwell_u2", "",                     "",                  "" },
        { isEn ? "B3" : "U3", { "u3", "b3", "-3" }, "ui.floors.u3", "U3 - The Legacy Basement",          "stairwell_u3", "item_steel_door_key",  "ui.floors.lock_u3", "LÅST: Krever Ståldørnøkkel" }
    };

    auto findRoomById = [&allRooms](const std::string& id) -> Room* {
        for (const auto& r : allRooms) {
            if (r->id == id) return r.get();
        }
        return nullptr;
    };

    std::cout << "\n" << ui::CYAN << ui::BOLD << "=== " << Loc::str("ui.floors.header", "HOVEDTRAPPEN") << " ===" << ui::RESET << "\n";
    std::cout << Loc::str("ui.floors.prompt", "Hvilken etasje vil du gå til?") << "\n\n";

    std::vector<std::string> quickButtons = { "0" };
    for (const auto& fl : floors)
    {
        Room* dest = findRoomById(fl.targetRoomId);
        std::string label = Loc::str(fl.labelKey, fl.fallbackLabel);
        bool isHere = (dest == currentRoom);
        bool isLocked = (dest && !fl.requiredItemId.empty() && !hasItemWithId(inventory, fl.requiredItemId));

        std::string paddedCode = (fl.code.size() == 1) ? (" " + fl.code) : fl.code;
        std::cout << "  " << ui::BOLD << "[" << paddedCode << "]" << ui::RESET << " "
                  << (isLocked ? ui::GRAY : "") << label << ui::RESET;

        if (isHere) {
            std::cout << " " << ui::GREEN << ui::BOLD << Loc::str("ui.floors.here", "[Du er her]") << ui::RESET;
        } else if (!dest) {
            std::cout << " " << ui::YELLOW << Loc::str("ui.floors.wip", "[Under ombygging]") << ui::RESET;
        } else if (isLocked) {
            std::cout << " " << ui::RED << "[" << Loc::str(fl.lockReasonKey, fl.fallbackLockReason) << "]" << ui::RESET;
        }
        std::cout << "\n";
        quickButtons.push_back(fl.code);
    }
    std::cout << "\n  " << ui::GRAY << "[ 0] " << Loc::str("ui.floors.cancel", "Avbryt") << ui::RESET << "\n\n";
    std::cout << Loc::str("ui.floors.select_prompt", "Velg etasje: > ");

    const auto prevActions = term::getQuickActions();
    term::setQuickActions(quickButtons);

    std::string rawChoice;
    bool ok = term::readLine(rawChoice);
    term::setQuickActions(prevActions);

    if (!ok) return true;

    std::string choice = toLowerNorwegian(trimCopy(rawChoice));
    if (choice == "0" || choice == "avbryt" || choice == "cancel" || choice.empty())
    {
        std::cout << Loc::str("ui.floors.stay", "Du blir stående i trappegangen.") << "\n";
        return true;
    }

    const FloorOption* selected = nullptr;
    for (const auto& fl : floors) {
        if (std::find(fl.aliases.begin(), fl.aliases.end(), choice) != fl.aliases.end()) {
            selected = &fl;
            break;
        }
    }

    if (!selected)
    {
        std::cout << Loc::str("ui.floors.invalid", "Ugyldig etasjevalg.") << "\n";
        return true;
    }

    Room* destRoom = findRoomById(selected->targetRoomId);

    if (!destRoom)
    {
        std::cout << Loc::str("ui.floors.closed_wip",
            "Etasjen er stengt av med sperrebånd ('Under utvikling').") << "\n";
        return true;
    }
    if (destRoom == currentRoom)
    {
        std::cout << Loc::str("ui.floors.already_here", "Du er allerede i denne etasjen!") << "\n";
        return true;
    }
    if (!selected->requiredItemId.empty() && !hasItemWithId(inventory, selected->requiredItemId))
    {
        std::string label = Loc::str(selected->labelKey, selected->fallbackLabel);
        std::string reason = Loc::str(selected->lockReasonKey, selected->fallbackLockReason);
        std::cout << Loc::fmt("ui.floors.locked_msg",
            "Døren inn til {floor} er låst ({reason}).",
            { {"floor", label}, {"reason", reason} }) << "\n";
        return true;
    }

    arriveInRoom(p, currentRoom, destRoom, inventory);
    return true;
}

static void printItemDetails(const item& it)
{
    std::cout << it.name << ": " << it.description;
    if (auto valKB = convertToKB(it.value, it.currency)) {
        std::cout << " " << Loc::fmt("ui.world.estimated_value",
            "(Estimert verdi: {value})", { {"value", formatDataCurrency(*valKB)} });
    } else {
        std::cout << " " << Loc::fmt("ui.world.unknown_currency",
            "(Ukjent valutaenhet: '{currency}')", { {"currency", it.currency} });
    }
    std::cout << "\n";
}

void handleLook(const std::string& targetName, Room* currentRoom, const std::vector<std::shared_ptr<item>>& inventory, const player& p)
{
    if (targetName.empty()) {
        printRoomDescription(currentRoom);
        return;
    }

    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));
    stripPrefix(cleanTarget, "på");
    stripPrefix(cleanTarget, "at");
    stripPrefix(cleanTarget, "on");
    if (cleanTarget.empty()) {
        printRoomDescription(currentRoom);
        return;
    }

    // Lar 'se 0x...' / 'look 0x...' slå opp naborom basert på minneadresse
    if (cleanTarget.rfind("0x", 0) == 0) {
        for (const auto& [dirName, exit] : currentRoom->exits) {
            if (exit.hidden || !exit.destination) continue;
            std::ostringstream addrStream;
            addrStream << "0x" << std::hex << reinterpret_cast<uintptr_t>(exit.destination);
            if (toLowerNorwegian(addrStream.str()) == cleanTarget) {
                cleanTarget = dirName;
                break;
            }
        }
    }

    for (const auto& npc : currentRoom->npcs) {
        if (toLowerNorwegian(npc->name).find(cleanTarget) != std::string::npos) {
            if (!npc->description.empty()) {
                printWrapped(npc->description);
            } else if (npc->isVoiceOnly) {
                std::cout << Loc::fmt("ui.world.listen_closer",
                    "Du lytter nærmere mot {name}.", { {"name", npc->name} }) << "\n";
            } else {
                std::cout << Loc::fmt("ui.world.look_at_npc",
                    "Du ser nærmere på {name}. Hen ser opptatt ut.", { {"name", npc->name} }) << "\n";
            }
            return;
        }
    }

    if (currentRoom->exits.count(cleanTarget) && !currentRoom->exits[cleanTarget].hidden) {
        const Room::Exit& exit = currentRoom->exits[cleanTarget];
        if (!exit.description.empty()) {
            std::string desc = exit.description;
            // Fjern duplikat-adresse på slutten hvis {ADDR} allerede er satt inn tidligere i teksten
            size_t firstAddr = desc.find("0x");
            if (firstAddr != std::string::npos) {
                size_t secondAddr = desc.find("0x", firstAddr + 2);
                if (secondAddr != std::string::npos) {
                    desc.erase(secondAddr);
                }
            }
            printWrapped(desc);
        }
        if (exit.door) {
            if (exit.door->isLocked) {
                std::cout << Loc::str("ui.world.door_is_locked", "Døren er låst.") << "\n";
            } else if (exit.door->isOpen) {
                std::cout << Loc::str("ui.world.door_is_open", "Døren er åpen.") << "\n";
            } else {
                std::cout << Loc::str("ui.world.door_is_closed", "Døren er lukket.") << "\n";
            }
        } else {
            std::cout << Loc::fmt("ui.world.path_open_to",
                "Veien ligger åpen mot {room}.", { {"room", exit.destination->name} }) << "\n";
        }
        return;
    }

    if (currentRoom->id == "open_office_four" && isDeskTarget(cleanTarget))
    {
        printPlayerDeskDescription(p);
        return;
    }

    auto match = resolveExamineOrLookTarget(
        cleanTarget, currentRoom, inventory,
        Loc::str("ui.world.look_prompt", "Hva vil du se på?"));
    if (!match) {
        std::cout << Loc::fmt("ui.world.look_nothing_special",
            "Du ser ingenting spesielt ved '{target}'.", { {"target", targetName} }) << "\n";
        return;
    }
    if (match->label == "__CANCELLED__") return;

    if (match->kind == MatchTarget::Kind::Inventory) {
        inspectItem(*inventory[match->index]);
    } else if (match->kind == MatchTarget::Kind::RoomItem) {
        inspectItem(currentRoom->items[match->index]);
    } else if (match->kind == MatchTarget::Kind::Scenery) {

        const std::string& key = match->sceneryKey;
        printWrapped(currentRoom->scenery.at(key));

        if (currentRoom->hiddenItems.find(key) != currentRoom->hiddenItems.end()) {
            std::cout << ui::YELLOW
                      << Loc::str("ui.world.hidden_item_hint",
                          "(Det ser ut til å ligge noe her som krever at du 'undersøker' nærmere...)")
                      << ui::RESET << "\n";
        }
    }
}

void handleOpen(const std::string& targetName, Room* currentRoom, const player& p)
{
    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));
    if (!currentRoom->exits.count(cleanTarget))
    {
        std::cout << Loc::fmt("ui.world.nothing_to_open",
            "Det er ingen '{target}' å åpne her.", { {"target", targetName} }) << "\n";
        return;
    }

    Room::Exit& exit = currentRoom->exits[cleanTarget];
    if (!exit.door)
    {
        std::cout << Loc::str("ui.world.no_door_already_open",
            "Det er ingen dør der, veien er allerede åpen.") << "\n";
        return;
    }
    if (exit.door->isLocked && p.hasFlag("unlock_door:" + exit.door->id)) {
        exit.door->isLocked = false;
    }
    if (exit.door->isLocked)
    {
        std::cout << Loc::str("ui.world.door_locked_unlock_first",
            "Døren er låst. Du må låse den opp først.") << "\n";
    }
    else if (exit.door->isOpen)
    {
        std::cout << Loc::str("ui.world.door_already_open", "Døren er allerede åpen.") << "\n";
    }
    else
    {
        exit.door->isOpen = true;
        std::cout << Loc::fmt("ui.world.door_opened",
            "Du åpner døren mot {room}.", { {"room", exit.destination->name} }) << "\n";
    }
}

void handleUnlock(const std::string& targetName, Room* currentRoom, const std::vector<std::shared_ptr<item>>& inventory)
{
    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));
    if (!currentRoom->exits.count(cleanTarget))
    {
        std::cout << Loc::fmt("ui.world.nothing_to_unlock",
            "Det er ingen '{target}' å låse opp her.", { {"target", targetName} }) << "\n";
        return;
    }

    Room::Exit& exit = currentRoom->exits[cleanTarget];
    if (!exit.door || !exit.door->isLocked)
    {
        std::cout << Loc::str("ui.world.not_locked", "Den er ikke låst.") << "\n";
        return;
    }

    std::string keyReq = toLowerNorwegian(trimCopy(exit.door->keyName));
    auto keyIt = std::find_if(inventory.begin(), inventory.end(), [&keyReq](const std::shared_ptr<item>& i) {
        if (!i || keyReq.empty()) return false;
        return getItemId(*i) == keyReq || toLowerNorwegian(i->name).find(keyReq) != std::string::npos;
    });

    if (keyIt != inventory.end())
    {
        exit.door->isLocked = false;
        std::cout << Loc::fmt("ui.doors.unlocked_with",
            "Du bruker {item} og låser opp døren!", { {"item", (*keyIt)->name} }) << "\n";

        auto& npcs = currentRoom->npcs;
        npcs.erase(
            std::remove_if(npcs.begin(), npcs.end(), [](const std::unique_ptr<NPC>& npc) {
                return npc && npc->isVoiceOnly;
            }),
            npcs.end()
        );
    }
    else
    {
        std::cout << Loc::str("ui.world.missing_key",
            "Du mangler riktig nøkkel eller adgangskort for å låse opp denne.") << "\n";
    }
}
