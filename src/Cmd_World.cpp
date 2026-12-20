#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "Consumables.h"
#include "Interactable.h"
#include "Mimir.h"
#include "Room.h"
#include "RoomBlueprint.h"
#include "Utils.h"
#include "Terminal.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <iterator>
#include <string>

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

    // 1. Sjekk inventory (eksakt treff returneres umiddelbart)
    for (size_t i = 0; i < inventory.size(); ++i) {
        std::string lower = toLowerNorwegian(inventory[i]->name);
        if (lower == cleanTarget) {
            return MatchTarget{ MatchTarget::Kind::Inventory, inventory[i]->name, i, "" };
        }
        if (lower.find(cleanTarget) != std::string::npos &&
            std::find(seenInv.begin(), seenInv.end(), lower) == seenInv.end()) {
            seenInv.push_back(lower);
            matches.push_back({ MatchTarget::Kind::Inventory, inventory[i]->name + " (i sekken)", i, "" });
        }
    }

    // 2. Sjekk synlige items i rommet
    for (size_t i = 0; i < currentRoom->items.size(); ++i) {
        std::string lower = toLowerNorwegian(currentRoom->items[i].name);
        if (lower == cleanTarget) {
            return MatchTarget{ MatchTarget::Kind::RoomItem, currentRoom->items[i].name, i, "" };
        }
        if (lower.find(cleanTarget) != std::string::npos) {
            matches.push_back({ MatchTarget::Kind::RoomItem, currentRoom->items[i].name + " (i rommet)", i, "" });
        }
    }

    // 3. Sjekk scenery
    for (const auto& [key, desc] : currentRoom->scenery) {
        std::string lowerKey = toLowerNorwegian(key);
        if (lowerKey == cleanTarget) {
            return MatchTarget{ MatchTarget::Kind::Scenery, key, 0, key };
        }
        if (lowerKey.find(cleanTarget) != std::string::npos || cleanTarget.find(lowerKey) != std::string::npos) {
            matches.push_back({ MatchTarget::Kind::Scenery, key, 0, key });
        }
    }

    if (matches.empty()) return std::nullopt;
    if (matches.size() == 1) return matches[0];

    std::cout << "Flere ting matcher '" << cleanTarget << "'. " << promptContext << "\n";
    for (size_t i = 0; i < matches.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << matches[i].label << "\n";
    }
    std::cout << "  [0] Avbryt\n> ";

    std::string choice;
    //std::getline(std::cin, choice);
    term::readLine(choice);
    choice = toLowerNorwegian(trimCopy(choice));

    try {
        int num = std::stoi(choice);
        if (num == 0) return MatchTarget{ MatchTarget::Kind::Scenery, "__CANCELLED__", 0, "" };
        if (num >= 1 && static_cast<size_t>(num) <= matches.size()) {
            return matches[num - 1];
        }
    } catch (...) {}

    std::cout << "Ugyldig valg.\n";
    return MatchTarget{ MatchTarget::Kind::Scenery, "__CANCELLED__", 0, "" };
}

static bool isNumericCode(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); });
}

static void printPlayerDeskDescription(const player& p) {
    std::string desc = "Din egen arbeidsstasjon. Den bærer tydelig preg av lange dager og altfor mange hastesaker.\n\n";

    switch (p.background) {
        case Background::SelfTaught:
            desc += "På pulten ligger en hjemmelaget ... ett eller annet ... drevet av en Raspberry Pi og en skog av kabler og blinkende lysdioder, et mekanisk tastatur uten bokstaver på tastene, og en kaffekopp dekket av klistremerker fra obskure Linux-distroer.";
            break;
        case Background::Support:
            desc += "Arbeidsstasjonen din er utstyrt med en Dymo label-maker, buntbånd i tre størrelser, et krus med teksten 'Har du prøvd å skru den av og på?' og en pent stablet haug med patchekabler.";
            break;
        case Background::Student:
            desc += "Halve pulten er dekket av tunge pensumbøker i algoritmer og datastrukturer, en kopp med hurtignudler og en utskrift av en øving med rød tusj i margen.";
            break;
        case Background::NepotismHire:
            desc += "Pulten er mistenkelig strøken. Tastaturet ser ut til å være helt ubrukt, ved siden av ligger et innrammet bilde av styrelederen på golftur, og en gullforgylt kaffekopp med teksten 'Verdens beste nevø' står midt på skriveunderlaget.";
            break;
        case Background::VibeCoder:
            desc += "På skrivebordet ligger tre ark med utskrevne prompt-maler, på tastaturet er Ctrl-, C- og V-tastene slitt helt ned til plastikken, og ved siden av ligger en notatblokk der det bare står 'Be KI-en fikse det' med store bokstaver.";
            break;
        default:
            desc += "Pulten er dekket av kabler, halvtomme kaffekopper og uåpnede Jira-tickets.";
            break;
    }

    if (p.pcFriedTicks > 0) {
        desc += " Skjermen til PC-en din er kullsvart, og det stiger en tynn stripe grå røyk opp fra USB-porten.";
    } else if (p.hasFlag("pc_unlocked")) {
        desc += " PC-en din står fremdeles vidåpen og ulåst med skrivebordet fremme – stikk i strid med samtlige instrukser fra SecOps.";
    } else {
        desc += " Skjermen til PC-en din viser 'LOGG INN'.";
    }

    desc += "\n\nUnder skjermen henger en gul post-it-lapp, og en skuff under bordplaten er låst med en RFID-leser.";
    printWrapped(desc);
}

    //Sikre at spilleren alltid har tilgang på en kaffekopp
void handleRoomRespawns(Room* room, const std::vector<std::shared_ptr<item>>& inventory) {
    if (room == nullptr || room->id != "spawn") {
        return;
    }

    //Sjekk om det allerede er en kopp i rommet
    bool cupInRoom = std::any_of(room->items.begin(), room->items.end(), [](const item& it) {
        return toLowerNorwegian(it.name) == "kaffekopp";
    });
    
    //Sjekk om spilleren allerede har en kaffekopp (hmm, bør det være mulig å slenge en bråte kopper i sekken så lenge de er isFilled = false?)
    bool cupInInventory = std::any_of(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& it) {
        return toLowerNorwegian(it->name) == "kaffekopp";
    });

    //Hvis det ikke er en kopp i rommet eller i sekken, spawn en ny
    if (!cupInRoom && !cupInInventory) {
        room->items.push_back(getItem("kaffekopp"));
    }

}

} // namespace

void handleExamine(const std::string &targetName, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory, const player& p)
{
    if (targetName.empty()) {
        std::cout << "Hva vil du undersøke nærmere?\n";
        return;
    }

    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));
    stripPrefix(cleanTarget, "på");
    if (cleanTarget.empty()) {
        std::cout << "Hva vil du undersøke nærmere?\n";
        return;
    }

    // Spillerens eget skrivebord har spesiallogikk
    if (currentRoom->id == "open_office_four" &&
        (cleanTarget == "skrivebord" || cleanTarget == "pult" || cleanTarget == "arbeidsstasjon"))
    {
        printPlayerDeskDescription(p);
        return;
    }

    auto match = resolveExamineOrLookTarget(cleanTarget, currentRoom, inventory, "Hva vil du undersøke?");
    if (!match) {
        std::cout << "Du finner ingenting uvanlig ved '" << targetName << "'.\n";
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
            std::cout << "Du roter litt rundt og finner: [" << foundItem.name << "]! (Lagt til i sekken)\n";
            inventory.push_back(std::make_shared<item>(foundItem));

            const std::string foundName = hiddenIt->second;
            std::erase_if(currentRoom->hiddenItems, [&foundName](const auto& entry) { return entry.second == foundName; });
        }
    }
}


void handleCode(const std::string &codeInput, Room *currentRoom)
{
    if (currentRoom->scenery.find("kodepanel") == currentRoom->scenery.end())
    {
        std::cout << "Det er ikke noe kodepanel her.\n";
        return;
    }

    if (codeInput.empty())
    {
        std::cout << "Hvilken kode vil du taste inn? (F.eks. '1234')\n";
        return;
    }
    
    //Finn alle utganger i rommet som har en numerisk kdoe som keyName
    Room::Exit *matchingExit = nullptr;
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
        std::cout << "Kodepanelet ser ikke ut til å være koblet til noen låst dør her.\n";
        return;
    }

    if (matchingExit && matchingExit->door)
    {
        if (!matchingExit->door->isLocked)
        {
            std::cout << "Panelet lyser allerede grønt. Døren er ulåst!\n";
        }
        else
        {
            matchingExit->door->isLocked = false;
            matchingExit->door->isOpen = true;
            std::cout << "*BIIIP!* Kodepanelet blinker grønt, og låsen inn til " << matchingExit->destination->name << " klikker opp!\n";
        }
    }
    else
    {
        std::cout << "*BRRRZT!* Rødt lys. Feil kode.\n";
    }
}

void printRoomDescription(const Room *room, const std::string& bannerMsg)
{
    ui::clearScreen();
    ui::printSectionHeader(room->name);
    //std::cout << "\n------------------------------------------\n";
    //std::cout << "[" << room->name << "]\n";
    //std::cout << room->description << "\n";

    if (!bannerMsg.empty()) {
        std::cout << ui::GREEN << bannerMsg << ui::RESET << "\n";
    }

    printWrapped(room->description);

    if (!room->items.empty())
    {
        std::cout << "\nDu ser følgende gjenstander her:\n";
        for (const auto &item : room->items)
        {
            std::cout << ui::YELLOW << "- " << item.name << ui::RESET << "\n";
        }
    }
    //Sjekker hazards i rommet
    if (!room->hazards.empty()) {
        std::cout << "På gulvet ligger det strødd: ";
        for (size_t i = 0; i < room->hazards.size(); ++i) {
            std::cout << ui::YELLOW << room->hazards[i].name << ui::RESET << (i + 1 < room->hazards.size() ? ", " : ".\n");
        }
    }
        if (!room->npcs.empty())
    {
        std::vector<const NPC*> visibleNpcs;
        std::vector<const NPC*> audibleNpcs;
        for (const auto &npc : room->npcs) {
            if (npc->isVoiceOnly) audibleNpcs.push_back(npc.get());
            else                  visibleNpcs.push_back(npc.get());
        }

        if (!visibleNpcs.empty()) {
            std::cout << "\nDu ser følgende skikkelser her:\n";
            for (const auto *npc : visibleNpcs) {
                std::cout << ui::GREEN << "- " << npc->name << ui::RESET << "\n";
            }
        }
        if (!audibleNpcs.empty()) {
            std::cout << "\nDu hører:\n";
            for (const auto *npc : audibleNpcs) {
                std::cout << ui::GREEN << "- " << npc->name << ui::RESET << "\n";
            }
        }
    }

}

// Felles for alt som flytter spilleren til et nytt rom (gå, trapp, ...).
void arriveInRoom(player& p, Room*& currentRoom, Room* destination, const ItemList& inventory)
{
    p.lastRoom = currentRoom;
    currentRoom = destination;

    //Håndterer respawns for items - og kanskje monstre dersom jeg vil introdusere muligheten for farming
    handleRoomRespawns(currentRoom, inventory);
    restockVendingMachines(currentRoom);
    printRoomDescription(currentRoom);

    //Exploration XP og Mimir-kommentar - kun første gang rommet oppdages/besøkes
    if (!currentRoom->visited)
    {
        currentRoom->visited = true;
        if (currentRoom->discoveryXP > 0)
        {
            std::cout << "\n[UTFORSKET] Du oppdaget " << currentRoom->name << "! (+" << currentRoom->discoveryXP << " XP)\n";
            p.gainXp(currentRoom->discoveryXP);
        }
        mimir::react(mimir::Event::FirstVisit, p, currentRoom);
    }
}

void handleMove(const std::string &direction, player &p, Room *&currentRoom, const std::vector<std::shared_ptr<item>>& inventory)
{
    std::string cleanDir = toLowerNorwegian(direction);

    if (currentRoom->exits.count(cleanDir))
    {
        Room::Exit &exit = currentRoom->exits[cleanDir];
        if (exit.hidden)
        {
            std::cout << "Du kan ikke gå den veien.\n";
            return;
        }
        if (exit.door)
        {
            if (exit.door->id == "lift")
            {
                std::cout << "Heisdørene står bom fast, og det henger en lapp på dem: 'UTE AV DRIFT – Går i uendelig løkke mellom 2. og 3. etasje (JIRA-404).'\n";
                return;
            }
            if (exit.door->isLocked && p.hasFlag("unlock_door:" + exit.door->id)) {
                exit.door->isLocked = false;
            }
            if (exit.door->isLocked)
            {
                std::cout << "Døren er låst.\n";
                return;
            }
            if (!exit.door->isOpen)
            {
                std::cout << "Døren er lukket. Du må åpne den først.\n";
                return;
            }
        }
        
        arriveInRoom(p, currentRoom, exit.destination, inventory);
    }
    else
    {
        std::cout << "Du kan ikke gå den veien.\n";
    }
}

bool handleStairwell(
    player &p,
    Room *&currentRoom,
    const std::vector<std::unique_ptr<Room>> &allRooms,
    const std::vector<std::shared_ptr<item>> &inventory,
    const std::string &lowerInput)
{
    // Sjekk om spilleren er i et rom med tilgang til hovedtrappen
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

    bool wantsStairs = (lowerInput == "trapp" || lowerInput == "trappen" ||
                        lowerInput == "etasje" || lowerInput == "etasjer" ||
                        lowerInput == "gå opp" || lowerInput == "gå ned" ||
                        lowerInput == "opp" || lowerInput == "ned");

    if (!wantsStairs)
    {
        return false;
    }

    struct FloorOption {
        std::string label;
        std::string targetRoomId;
        std::string requiredItem; // Tom = åpen
        std::string lockReason;
    };

    const std::vector<FloorOption> floors = {
        { "5. etasje - Ledelse",          "stairwell_f5", "root-adgangskort", "LÅST: Krever Root-adgangskort" },
        { "4. etasje - HR og bedriftshelse", "stairwell_f4", "", "" },
        { "3. etasje - Datasenter",          "stairwell_f3", "Adgangskort nivå 5", "LÅST: Krever Adgangskort nivå 5" },
        { "2. etasje - Kantina & Møterom",   "stairwell_f2", "",                 "" },
        { "1. etasje - IT-avdelingen",       "stairwell_f1", "",                 "" },
        { "U1 - Postmottaket",               "stairwell_u1", "",                 "" },
        { "U2 - Papirarkivet",               "stairwell_u2", "",                 "" },
        { "U3 - The Legacy Basement",        "stairwell_u3", "ståldørnøkkel",    "LÅST: Krever Ståldørnøkkel" }
    };

    auto findRoomById = [&allRooms](const std::string &id) -> Room* {
        for (const auto &r : allRooms) {
            if (r->id == id) return r.get();
        }
        return nullptr;
    };

    auto hasItem = [&inventory](const std::string &wanted) -> bool {
        if (wanted.empty()) return true;
        std::string w = toLowerNorwegian(wanted);
        for (const auto &it : inventory) {
            if (toLowerNorwegian(it->name).find(w) != std::string::npos) return true;
        }
        return false;
    };

    std::cout << "\n=== HOVEDTRAPPEN ===\n";
    std::cout << "Hvilken etasje vil du gå til?\n";

    for (size_t i = 0; i < floors.size(); ++i)
    {
        Room *dest = findRoomById(floors[i].targetRoomId);
        std::cout << "  " << (i + 1) << ". " << floors[i].label;

        if (dest == currentRoom) {
            std::cout << " [Du er her]";
        } else if (!dest) {
            std::cout << " [Under ombygging]";
        } else if (!hasItem(floors[i].requiredItem)) {
            std::cout << " [" << floors[i].lockReason << "]";
        }
        std::cout << "\n";
    }
    std::cout << "  0. Avbryt\n";
    //std::cout << "Velg etasje (tall): > ";

    int choice = 0;
    if (!promptInt("Velg etasje (tall): > ", choice)) {
        return true; // Returnerer true fordi trappe-kommandoen ble håndtert
    }

    //std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    if (choice == 0)
    {
        std::cout << "Du blir stående i trappegangen.\n";
        return true;
    }

    if (choice < 1 || static_cast<size_t>(choice) > floors.size())
    {
        std::cout << "Ugyldig etasjevalg.\n";
        return true;
    }

    const auto &selected = floors[choice - 1];
    Room *destRoom = findRoomById(selected.targetRoomId);

    if (!destRoom)
    {
        std::cout << "Etasjen er stengt av med sperrebånd ('Under utvikling').\n";
        return true;
    }
    if (destRoom == currentRoom)
    {
        std::cout << "Du er allerede i denne etasjen!\n";
        return true;
    }
    if (!hasItem(selected.requiredItem))
    {
        std::cout << "Døren inn til " << selected.label << " er låst (" << selected.lockReason << ").\n";
        return true;
    }

    arriveInRoom(p, currentRoom, destRoom, inventory);

    return true;
}

static void printItemDetails(const item &it)
{
    std::cout << it.name << ": " << it.description;
    if (auto valKB = convertToKB(it.value, it.currency)) {
        std::cout << " (Estimert verdi: " << formatDataCurrency(*valKB) << ")";
    } else {
        std::cout << " (Ukjent valutaenhet: '" << it.currency << "')";
    }
    std::cout << "\n";
}

void handleLook(const std::string &targetName, Room *currentRoom, const std::vector<std::shared_ptr<item>> & inventory, const player& p)
{
    if (targetName.empty()) {
        printRoomDescription(currentRoom);
        return;
    }

    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));
    stripPrefix(cleanTarget, "på");
    if (cleanTarget.empty()) {
        printRoomDescription(currentRoom);
        return;
    }

    // 1. Sjekk NPCer
    for (const auto &npc : currentRoom->npcs) {
        if (toLowerNorwegian(npc->name).find(cleanTarget) != std::string::npos) {
            if (!npc->description.empty()) {
                printWrapped(npc->description);
            } else if (npc->isVoiceOnly) {
                std::cout << "Du lytter nærmere mot " << npc->name << ".\n";
            } else {
                std::cout << "Du ser nærmere på " << npc->name << ". Hen ser opptatt ut.\n";
            }
            return;
        }
    }

    // 2. Sjekk utganger
    if (currentRoom->exits.count(cleanTarget) && !currentRoom->exits[cleanTarget].hidden) {
        const Room::Exit &exit = currentRoom->exits[cleanTarget];
        if (!exit.description.empty()) {
            printWrapped(exit.description);
        }
        if (exit.door) {
            std::cout << "Døren er " << (exit.door->isLocked ? "låst." : (exit.door->isOpen ? "åpen." : "lukket.")) << "\n";
        } else {
            std::cout << "Veien ligger åpen mot " << exit.destination->name << ".\n";
        }
        return;
    }

    // 3. Spillerens eget skrivebord
    if (currentRoom->id == "open_office_four" &&
        (cleanTarget == "skrivebord" || cleanTarget == "pult" || cleanTarget == "arbeidsstasjon"))
    {
        printPlayerDeskDescription(p);
        return;
    }

    // 4. Sjekk inventory, items i rommet og scenery via felles søk
    auto match = resolveExamineOrLookTarget(cleanTarget, currentRoom, inventory, "Hva vil du se på?");
    if (!match) {
        std::cout << "Du ser ingenting spesielt ved '" << targetName << "'.\n";
        return;
    }
    if (match->label == "__CANCELLED__") return;

    if (match->kind == MatchTarget::Kind::Inventory) {
        printItemDetails(*inventory[match->index]);
    } else if (match->kind == MatchTarget::Kind::RoomItem) {
        printItemDetails(currentRoom->items[match->index]);
    } else if (match->kind == MatchTarget::Kind::Scenery) {
        const std::string& key = match->sceneryKey;
        printWrapped(currentRoom->scenery.at(key));

        if (currentRoom->hiddenItems.find(key) != currentRoom->hiddenItems.end()) {
            std::cout << ui::YELLOW
                      << "(Det ser ut til å ligge noe her som krever at du 'undersøker' nærmere...)"
                      << ui::RESET << "\n";
        }
    }
}


void handleOpen(const std::string &targetName, Room *currentRoom, const player& p)
{
    std::string cleanTarget = toLowerNorwegian(targetName);
    if (!currentRoom->exits.count(cleanTarget))
    {
        std::cout << "Det er ingen '" << targetName << "' å åpne her.\n";
        return;
    }

    Room::Exit &exit = currentRoom->exits[cleanTarget];
    if (!exit.door)
    {
        std::cout << "Det er ingen dør der, veien er allerede åpen.\n"; 
        return;
    }
    if (exit.door->isLocked && p.hasFlag("unlock_door:" + exit.door->id)) {
    exit.door->isLocked = false;
    }
    if (exit.door->isLocked)
    {
        std::cout << "Døren er låst. Du må låse den opp først.\n";
    }
    else if (exit.door->isOpen)
    {
        std::cout << "Døren er allerede åpen.\n";
    }
    else
    {
        exit.door->isOpen = true;
        std::cout << "Du åpner døren mot " << exit.destination->name << ".\n";
    }
}

void handleUnlock(const std::string &targetName, Room *currentRoom, const std::vector<std::shared_ptr<item>> &inventory)
{
    std::string cleanTarget = toLowerNorwegian(targetName);
    if (!currentRoom->exits.count(cleanTarget))
    {
        std::cout << "Det er ingen '" << targetName << "' å låse opp her.\n";
        return;
    }

    Room::Exit &exit = currentRoom->exits[cleanTarget];
    if (!exit.door || !exit.door->isLocked)
    {
        std::cout << "Den er ikke låst.\n";
        return;
    }
    //Sjekk om spilleren har riktig nøkkel i sekken
    auto keyIt = std::find_if(inventory.begin(), inventory.end(), [&exit](const std::shared_ptr<item> &i) { return toLowerNorwegian(i->name).find(exit.door->keyName) != std::string::npos; });
    if (keyIt != inventory.end())
    {
        exit.door->isLocked = false;
        std::cout << "Du bruker " << (*keyIt)->name << " og låser opp døren!\n";

        //Fjerner "stemme fra kopirommet" når døren låses pop
        auto& npcs = currentRoom->npcs;
        npcs.erase(
            std::remove_if(npcs.begin(), npcs.end(), [](const std::unique_ptr<NPC>& npc) {
                return npc->name == "Stemme fra kopirommet";
            }),
            npcs.end()
        );
    }
    else
    {
        std::cout << "Du mangler riktig nøkkel eller adgangskort for å låse opp denne.\n";
    }
}
