#include "CommandHandler.h"
#include "Combat.h"
#include "saveLoad.h"
#include "NPC.h"
#include "Utils.h"
#include "Room.h"
#include "WorldBuilder.h"
#include "Player.h"
#include "Item.h"
#include "Consumables.h"
#include "Spells.h"
#include "Interactable.h"
#include <iostream>
#include <algorithm>
#include <cctype>
#include <iterator>
#include <string>
#include <limits>
#include <filesystem>

static bool stripPrefix(std::string& s, const std::string& prefix) {
    if (s != prefix && s.rfind(prefix + " ", 0) != 0) return false;
    size_t first = s.find_first_not_of(' ', prefix.size());
    s.erase(0, first == std::string::npos ? s.size() : first ) ;
    return true;
}

static bool isNumericCode(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); });
}


std::string getSlotName(int slot) {
    switch (slot) {
        case 1: return "Hode";
        case 2: return "Kropp";
        case 3: return "Armer";
        case 4: return "Ben";
        case 5: return "Skjold";
        default: return "Ukjent";
    }
}

void printPlayerDeskDescription(const player& p) {
    std::string desc;
    if (p.background == Background::NepotismHire) {
        std::string desc = "Din egen arbeidsstasjon. Den ser nesten helt urørt ut, som om den aldri har opplevd en eneste hastesak.\n\n";
    } else {
           std::string desc = "Din egen arbeidsstasjon. Den bærer tydelig preg av lange dager og altfor mange hastesaker.\n\n";
    }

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

    desc += "\n\nUnder skjermen henger en gul post-it-lapp, og en skuff under bordplaten er låst med en RFID-leser.";
    printWrapped(desc);
}


bool isItemEquipped(const player& p, const std::shared_ptr<item>& it) {
    if (p.equippedWeapon == it) return true;
    for (const auto& [slot, armourPiece] : p.equippedArmour) {
        if (armourPiece == it) return true;
    }
    return false;
}

void handleCraft(const std::string &targetInput, std::vector<std::shared_ptr<item>> &inventory)
{
    if (targetInput.empty())
    {
        std::cout << "Hva vil du kombinere? (Bruk f.eks. 'kombiner inntørket vestlandslefse med gammel smultring')\n";
        return;
    }

    std::string input = toLowerNorwegian(targetInput);
    std::string itemA, itemB;

    //Legg inn støtte for skilleord som 'med', 'og' og '+'
    const std::vector<std::string> separators = {" med ", " og ", " + "};
    bool foundSep = false;

    for (const auto &sep : separators)
    {
        size_t pos = input.find(sep);
        if (pos != std::string::npos)
        {
            itemA = input.substr(0, pos);
            itemB = input.substr(pos + sep.length());
            foundSep = true;
            break;
        }
    }

    //Trim mellomrom
    auto trim = [](std::string &s) {
        size_t start = s.find_first_not_of(" \t");
        size_t end = s.find_last_not_of(" \t");
        s = (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
    };
    trim(itemA);
    trim(itemB);

    if (!foundSep || itemA.empty() || itemB.empty ())
    {
        std::cout << "Skriv hva du vil kombinere med formen: 'kombiner <ting 1> med <ting 2>'.\n";
        return;
    }

    //Hent begge gjenstandene fra inventory
    auto itA = std::find_if(inventory.begin(), inventory.end(), [&itemA](const std::shared_ptr<item> &i) {
        return toLowerNorwegian(i->name) == itemA;
    });
    auto itB = std::find_if(inventory.begin(), inventory.end(), [&itemB](const std::shared_ptr<item> &i) {
        return toLowerNorwegian(i->name) == itemB;
    });

    if (itA == inventory.end())
    {
        std::cout << "Du har ikke '" << itemA << "' i sekken.\n";
        return;
    }
    if (itB == inventory.end())
    {
        std::cout << "Du har ikke '" << itemB << "' i sekken.\n";
        return;
    }
    if (itA == itB)
    {
        std::cout << "Du kan ikke kombinere en gjenstand med seg selv.\n";
        return;
    }

    //Special - fyll kaffekoppen med kald filterkaffe
    if ((itemA == "kaffekopp" && itemB == "kald filterkaffe") || (itemA == "kald filterkaffe" && itemB == "kaffekopp"))
    {
        auto cupIt = (itemA == "kaffekopp") ? itA : itB;
        auto coffeeIt = (itemA == "kald filterkaffe") ? itA : itB;
        if ((*cupIt)->isFilled)
        {
            std::cout << "Kaffekoppen er allerede full!\n";
            return;
        }

        fillContainer(**cupIt, "kaffe");
        inventory.erase(coffeeIt);

        std::cout << "Du heller den kalde filterkaffen oppi kaffekoppen. Væsken ryker svakt – nå gjør koppen ekstra syreskade!\n";
        return;
    }
            // Special - fyll kaffekoppen med dobbel espresso
    if ((itemA == "kaffekopp" && itemB == "dobbel espresso") || (itemA == "dobbel espresso" && itemB == "kaffekopp"))
    {
        auto cupIt = (itemA == "kaffekopp") ? itA : itB;
        auto espressoIt = (itemA == "dobbel espresso") ? itA : itB;

        if ((*cupIt)->isFilled)
        {
            std::cout << "Kaffekoppen er allerede fylt med " << (*cupIt)->contents << "! Du må drikke eller tømme den først.\n";
            return;
        }

        fillContainer(**cupIt, "dobbel espresso");
        inventory.erase(espressoIt);

        if ((*cupIt)->isExplosiveCup)
        {
            std::cout << "Du heller den doble espressoen ned i trykkbeholder-koppen og skrur igjen lokket...\n";
            std::cout << "*KLIKK-PSSSSHT!* Koppen begynner å dure illevarslende i hånden din! Den er nå ladet og ekstremt eksplosiv ved kast!\n";
        }
        else
        {
            std::cout << "Du heller den doble espressoen oppi kaffekoppen. Væsken damper intenst!\n";
        }
        return;
    }



    //Sjekk i oppskriftsdatabasen (recipeDatabase)
    const Recipe *recipe = findRecipe((*itA)->name, (*itB)->name);
    if (!recipe)
    {
        std::cout << "Du prøver å sette sammen " << (*itA)->name << " og " << (*itB)->name << ", men det gir ingen mening. Dette er ikke Minecraft!\n";
        return;
    }

    //Fjerner ingrediensene når de er brukt
    size_t indexA = std::distance(inventory.begin(), itA);
    size_t indexB = std::distance(inventory.begin(), itB);

    if (indexA > indexB)
    {
        inventory.erase(inventory.begin() + indexA);
        inventory.erase(inventory.begin() + indexB);
    }
    else
    {
        inventory.erase(inventory.begin() + indexB);
        inventory.erase(inventory.begin() + indexA);
    }

    //Legg til det ferdige resultatet
    item crafted = getItem(recipe->resultItem);
    inventory.push_back(std::make_shared<item>(crafted));

    //std::cout << "\n" << recipe->craftText << "\n";
    std::cout << "\n"; printWrapped(recipe->craftText);
    std::cout << "[Legt til i sekken: " << crafted.name << "]\n";
}

void handleExamine(const std::string &targetName, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory, const player& p)
{
    if (targetName.empty())
    {
        std::cout << "Hva vil du undersøke nærmere?\n";
        return;
    }

    std::string cleanTarget = toLowerNorwegian(targetName);
    stripPrefix(cleanTarget, "på");
    if (cleanTarget.empty())
    {
        std::cout << "Hva vil du undersøke nærmere?\n";
        return;
    }

    //Sjekk om det er et item i sekken
    auto invIt = std::find_if(inventory.begin(), inventory.end(), [&cleanTarget](const std::shared_ptr<item> &i) {
        return toLowerNorwegian(i->name) == cleanTarget;
    });
    if (invIt != inventory.end())
    {
        inspectItem(**invIt);
        return;
    }

    //Shekk om det er et synlig item i rommet
    auto roomIt = std::find_if(currentRoom->items.begin(), currentRoom->items.end(), [&cleanTarget](const item &i) {
        return toLowerNorwegian(i.name) == cleanTarget;
    });
    if (roomIt != currentRoom->items.end())
    {
        inspectItem(*roomIt);
        return;
    }

    //Er det spillerens eget skrivebordf?
    if (currentRoom->id == "open_office_four" &&
        (cleanTarget == "skrivebord" || cleanTarget == "pult" || cleanTarget == "arbeidsstasjon"))
    {
        printPlayerDeskDescription(p);
        return;
    }

    //4. sjhek om det er et scenery objekt i rommet (og om det skjuler et item)
    for (const auto &[key, desc] : currentRoom->scenery)
    {
        if (key.find(cleanTarget) != std::string::npos || cleanTarget.find(key) != std::string::npos)
        {
            //std::cout << desc << "\n";
            printWrapped(desc);

            //Sjekk om scenery objektet har et skjult item
            auto hiddenIt = currentRoom->hiddenItems.find(key);
            if (hiddenIt != currentRoom->hiddenItems.end())
            {
                item foundItem = getItem(hiddenIt->second);
                std::cout << "Du roter litt rundt og finner: [" << foundItem.name << "]! (Lagt til i sekken)\n";
                inventory.push_back(std::make_shared<item>(foundItem));

                //Flere alias kan skjule samme gjenstand (f.eks. 'bunker' og 'mapper'). Fjern alle, ellers kan den hentes flere ganger
                const std::string foundName = hiddenIt->second;
                std::erase_if(currentRoom->hiddenItems, [&foundName](const auto& entry) { return entry.second == foundName; });
            }
            return;
        }
    }

    std::cout << "Du finner ingenting uvanlig ved '" << targetName << "'.\n";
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

void buyFromMerchant(NPC &npc, player &p, std::vector<std::shared_ptr<item>> &inventory)
{
    while (true)
    {
        std::cout << "\n--- " << npc.name << "s Butikk ---\n";
        std::cout << "Din saldo: " << formatDataCurrency(p.dataBalanceKB) << "\n\n";

        if (npc.shopInventory.empty())
        {
            std::cout << "Butikken er helt tom! Kom tilbake en annen gang.\n";
            return;
        }

        for (size_t i = 0; i < npc.shopInventory.size(); ++i)
        {
            const auto &shopItem = npc.shopInventory[i];
            std::cout << (i + 1) << ". " << shopItem.name << " (" << shopItem.value << " " << shopItem.currency << ") - " << shopItem.description << "\n";
        }
        std::cout << "0. Forlat butikken\n";
        std::cout << "Velg vare (tast inn tallverdi): > ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Ugyldig valg. Skriv et tall.\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 0)
        {
            std::cout << "Du avslutter handelen.\n";
            break;
        }

        if (choice > 0 && static_cast<size_t>(choice) <= npc.shopInventory.size())
        {
            item selectedItem = npc.shopInventory[choice - 1];
            long long priceInKB = convertToKB(selectedItem.value, selectedItem.currency);

            if (p.dataBalanceKB >= priceInKB)
            {
                p.dataBalanceKB -= priceInKB;
                inventory.push_back(std::make_shared<item>(selectedItem));
                npc.shopInventory.erase(npc.shopInventory.begin() + (choice - 1));
                std::cout << "Du kjøpte " << selectedItem.name << "!\n";
            }
            else
            {
                std::cout << "Du har ikke nok båndbredde! Du mangler " << formatDataCurrency(priceInKB - p.dataBalanceKB) << ".\n";
            }
        }
        else
        {
            std::cout << "Ugyldig varenummer.\n";
        }
    }
}

void sellToMerchant(NPC &npc, player &p, std::vector<std::shared_ptr<item>> &inventory)
{
    while (true)
    {
        std::cout << "\n--- Selg til " << npc.name << " ---\n";
        std::cout << "Din saldo: " << formatDataCurrency(p.dataBalanceKB) << "\n\n";

        if (inventory.empty())
        {
            std::cout << "Ryggsekken din er helt tom!\n";
            return;
        }

        for (size_t i = 0; i < inventory.size(); ++i)
        {
            const auto &currentItem = inventory[i];
            long long baseValueKB = convertToKB(currentItem->value, currentItem->currency);
            long long sellPriceKB = baseValueKB / 2;

            bool isEquipped = isItemEquipped(p, currentItem);

            std::cout << (i + 1) << ". " << currentItem->name;
            if (isEquipped)
            {
                std::cout << " [Utstyrt]";
            }

            if (currentItem->isQuestItem || sellPriceKB <= 0)
            {
                std::cout << " [Kan ikke selges]\n";
            }
            else
            {
                std::cout << " (Selg for: " << formatDataCurrency(sellPriceKB) << ")\n";
            }
        }
        std::cout << "0. Tilbake til butikkmeny\n";
        std::cout << "Velg vare å selge: > ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Ugyldig valg. Skriv et tall.\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 0)
            break;

        if (choice > 0 && static_cast<size_t>(choice) <= inventory.size())
        {
            std::shared_ptr<item> selectedItem = inventory[choice - 1];
            long long sellPriceKB = convertToKB(selectedItem->value, selectedItem->currency) / 2;

            if (selectedItem->isQuestItem)
            {
                std::cout << npc.name << ": \"Den der ser altfor viktig ut til at jeg tør å ta den.\"\n";
                continue;
            }
            if (sellPriceKB <= 0)
            {
                std::cout << npc.name << ": \"Det der er bare søppel! Jeg gir deg ikke én byte for det!\"\n";
                continue;
            }

            if (p.equippedWeapon != nullptr && p.equippedWeapon == selectedItem)
            {
                p.equippedWeapon = nullptr;
                std::cout << "Du la bort " << selectedItem->name << " før du solgte det.\n";
            }

            
        for (auto& [slot, armourPiece] : p.equippedArmour) {
            if (armourPiece == selectedItem) {
                armourPiece = nullptr;
                std::cout << "Du tok av deg " << selectedItem->name << " før du solgte den.\n"; 
            }
        }


            p.dataBalanceKB += sellPriceKB;
            npc.shopInventory.push_back(*selectedItem);
            inventory.erase(inventory.begin() + (choice - 1));

            std::cout << "Du solgte " << selectedItem->name << " for " << formatDataCurrency(sellPriceKB) << "!\n";
        }
        else
        {
            std::cout << "Ugyldig varenummer.\n";
        }
    }
}

void handleShop(NPC &npc, player &p, std::vector<std::shared_ptr<item>> &inventory)
{
    while (true)
    {
        std::cout << "\n=== " << npc.name << "s Båndbredde-børs ===\n";
        std::cout << "Din saldo: " << formatDataCurrency(p.dataBalanceKB) << "\n";
        std::cout << "1. Kjøp utstyr\n";
        std::cout << "2. Selg gjenstander\n";
        std::cout << "0. Forlat butikken\n";
        std::cout << "Valg: > ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Skriv inn 1, 2 eller 0.\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice == 0)
        {
            std::cout << "Du forlater butikken.\n";
            break;
        }
        else if (choice == 1)
        {
            buyFromMerchant(npc, p, inventory);
        }
        else if (choice == 2)
        {
            sellToMerchant(npc, p, inventory);
        }
        else
        {
            std::cout << "Ugyldig valg.\n";
        }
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
        std::cout << "\nDu ser følgende skikkelser her:\n";
        for (const auto &npc : room->npcs)
        {
            std::cout << ui::GREEN << "- " << npc->name << ui::RESET << "\n";
        }
    }
}

void handleTalk(const std::string &targetName, Room *currentRoom, player &p, std::vector<std::shared_ptr<item>> &inventory)
{
    if (targetName.empty())
    {
        std::cout << "Hvem vil du snakke med?\n";
        return;
    }

    std::string cleanTarget = toLowerNorwegian(targetName);
    stripPrefix(cleanTarget, "med");

    if (cleanTarget.rfind("med ", 0) == 0)
    {
        cleanTarget = cleanTarget.substr(4);
    }
    if ((cleanTarget == "dør" || cleanTarget == "kopirom") && currentRoom->id == "corridor_east") {
        cleanTarget = "stemme";
    }

    NPC *foundNPC = nullptr;
    for (auto &npc : currentRoom->npcs)
    {
        if (toLowerNorwegian(npc->name).find(cleanTarget) != std::string::npos)
        {
            foundNPC = npc.get();
            break;
        }
    }

    if (!foundNPC)
    {
        std::cout << "Finner ingen her som heter '" << targetName << "'.\n";
        return;
    }

    if (foundNPC->dialogueTree.empty())
    {
        std::cout << foundNPC->name << " har ingenting å si.\n";
        return;
    }

    int currentNode = 0;
    if (foundNPC->questState >= 0 && static_cast<size_t>(foundNPC->questState) < foundNPC->startNodeForState.size())
    {
        currentNode = foundNPC->startNodeForState[foundNPC->questState];
    }

    auto findInInventory = [&inventory](const std::string &name) {
        const std::string wanted = toLowerNorwegian(name);
        return std::find_if(inventory.begin(), inventory.end(), [&wanted](const std::shared_ptr<item> &i) {
            return toLowerNorwegian(i->name) == wanted;
        });
    };

    while (currentNode != -1 && static_cast<size_t>(currentNode) < foundNPC->dialogueTree.size())
    {
        auto &node = foundNPC->dialogueTree[currentNode];
        //std::cout << "\n[" << foundNPC->name << "]: \"" << node.npcText << "\"\n";
        std::cout << "\n";
        printWrapped("[" + foundNPC->name + "]: \"" + node.npcText + "\"");
        std::cout << "\n";

        std::vector<dialogueOption *> visible;
        for (auto &opt : node.options)
        {
            if (opt.requiresState != -1 && opt.requiresState != foundNPC->questState) continue;
            if (!opt.requiresItem.empty() && findInInventory(opt.requiresItem) == inventory.end()) continue;
            visible.push_back(&opt);
        }
        if (visible.empty()) break;

        for (size_t i = 0; i < visible.size(); ++i)
        {
            std::cout << (i + 1) << ". " << visible[i]->playerText << "\n";
        }
        std::cout << "\nDitt svar (tall): > ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Skriv inn et gyldig tall.\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (choice > 0 && static_cast<size_t>(choice) <= visible.size())
        {
            dialogueOption &chosenOption = *visible[choice - 1];

            if (chosenOption.opensShop && foundNPC->isMerchant)
            {
                if (chosenOption.nextNodeIndex >= 0 && static_cast<size_t>(chosenOption.nextNodeIndex) < foundNPC->dialogueTree.size())
                {
                    std::cout << "\n[" << foundNPC->name << "]: \"" << foundNPC->dialogueTree[chosenOption.nextNodeIndex].npcText << "\"\n";
                }
                handleShop(*foundNPC, p, inventory);
                break;
            }
            if (!chosenOption.takesItem.empty())
            {
                auto it = findInInventory(chosenOption.takesItem);
                if (it != inventory.end())
                {
                    std::cout << "\n[Du ga fra deg: " << (*it)->name << "]\n";
                    inventory.erase(it);
                }
            }
            if (!chosenOption.giveItemName.empty() && !chosenOption.itemGiven)
            {
                item reward = getItem(chosenOption.giveItemName);
                inventory.push_back(std::make_shared<item>(reward));
                std::cout << "\n[Du mottok: " << reward.name << "!]\n";
                chosenOption.itemGiven = true;
            }
            if (chosenOption.setsState != -1) foundNPC->questState = chosenOption.setsState;
            if (chosenOption.xpReward > 0) {
                std::cout << "\n[OPPDRAG FULLFØRT] Du mottok " << chosenOption.xpReward << " XP!\n";
                p.gainXp(chosenOption.xpReward);
                chosenOption.xpReward = 0;
            }
            currentNode = chosenOption.nextNodeIndex;
        }
        else
        {
            std::cout << "Ugyldig valg.\n";
        }
    }
}

namespace
{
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

    void handleMove(const std::string &direction, player &p, Room *&currentRoom, const std::vector<std::shared_ptr<item>>& inventory)
    {
        std::string cleanDir = toLowerNorwegian(direction);

        if (currentRoom->exits.count(cleanDir))
        {
            Room::Exit &exit = currentRoom->exits[cleanDir];
            if (exit.door)
            {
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
            
            p.lastRoom = currentRoom;
            currentRoom = exit.destination;
            
            //Håndterer respawns for items - og kanskje monstre dersom jeg vil introdusere muligheten for farming
            handleRoomRespawns(currentRoom, inventory);

            printRoomDescription(currentRoom);

            //Exploration XP - kun første gang rommet oppdages/besøkes
            if (!currentRoom->visited) {
                currentRoom->visited = true;
                if (currentRoom->discoveryXP > 0) {
                    std::cout << "\n[UTFORSKET] Du oppdaget " << currentRoom->name << "! (*" << currentRoom->discoveryXP << " XP)\n";
                p.gainXp(currentRoom->discoveryXP);
                }
            }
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
            { "3. etasje - Ledelsen & HR",       "stairwell_f3", "root-adgangskort", "LÅST: Krever Root-adgangskort" },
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
        std::cout << "Velg etasje (tall): > ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Ugyldig valg.\n";
            return true;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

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

        p.lastRoom = currentRoom;
        currentRoom = destRoom;
        handleRoomRespawns(currentRoom, inventory);
        printRoomDescription(currentRoom);

        if (!currentRoom->visited)
        {
            currentRoom->visited = true;
            if (currentRoom->discoveryXP > 0)
            {
                std::cout << "\n[UTFORSKET] Du oppdaget " << currentRoom->name << "! (+" << currentRoom->discoveryXP << " XP)\n";
                p.gainXp(currentRoom->discoveryXP);
            }
        }

        return true;
    }

    void handleTake(const std::string &itemName, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory)
    {
        std::string cleanInput = toLowerNorwegian(itemName);
        auto it = std::find_if(currentRoom->items.begin(), currentRoom->items.end(), [&cleanInput](const item &i)
                               { return toLowerNorwegian(i.name) == cleanInput; });
        if (it != currentRoom->items.end())
        {
            inventory.push_back(std::make_shared<item>(*it));
            if (toLowerNorwegian(it->name) == "kaffekopp" &&
                (it->bonusHeal > 0 || it->bonusMana > 0 || it->damageDiceSides > 2 || it->isExplosiveCup)) {
                std::cout << "[SJELDEN KOPP] Denne kaffekoppen virker å være av uvanlig god kvalitet! Skriv 'inspiser kaffekopp' for detaljer.\n";
            }

            
            std::cout << "Du plukket opp: " << it->name << "\n";
            currentRoom->items.erase(it);
            return;
        }
        for (const auto &[key, desc] : currentRoom->scenery)
        {
            if (key.find(cleanInput) != std::string::npos)
            {
                std::cout << "Du kan ikke ta med deg " << key << " i sekken!\n";
                return;
            }
        }
        std::cout << "Den gjenstanden finnes ikke her.\n";
    }
    void handleUse(const std::string &itemName, player &p, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory)
    {
        std::string cleanInput = toLowerNorwegian(itemName);
        auto it = std::find_if(inventory.begin(), inventory.end(), [&cleanInput](const std::shared_ptr<item> &i)
                               { return toLowerNorwegian(i->name) == cleanInput; });
        if (it == inventory.end())
        {
            std::cout << "Du har ingen '" << itemName << "' i sekken.\n";
            return;
        }
        std::shared_ptr<item>selectedItem = *it;
        std::string lowerName = toLowerNorwegian(selectedItem->name);
        std::string lowerType = toLowerNorwegian(selectedItem->type);
        if (lowerType == "weapon" || lowerType == "våpen")
        {
            p.equippedWeapon = selectedItem;
            std::cout << "Du utstyrte deg med: " << selectedItem->name << "!\n";
        }
        else if (lowerType == "armour" || lowerType == "armor" || lowerType == "rustning" || lowerType == "shield" || lowerType == "skjold")
        {
            int slot = selectedItem->equipSlot;
            if (slot < 1 || slot > 5) {
                std::cout << selectedItem->name << " mangler en gyldig equipSlot (1-5).\n";
                return;
            }

            //Hvis det allerede er noe i denne sloten, bytt ut
            if (p.equippedArmour.count(slot) && p.equippedArmour[slot] != nullptr) {
                std::cout << "Du tok av deg " << p.equippedArmour[slot]->name << " (" << getSlotName(slot) << ").\n";
            }

            p.equippedArmour[slot] = selectedItem;
            std::cout << "Du tok på deg " << selectedItem->name << " [" << getSlotName(slot) << "] (+" << selectedItem->acBonus << " AC). Total AC er nå " << p.getTotalAC() << ".\n";
        }
        else if (lowerType == "consumable" || lowerType == "potion")
        {
            useConsumable(p, *selectedItem);
            inventory.erase(it);
        }
        else if (lowerType == "spellpage") {
            readSpellPage(p, inventory, selectedItem->name);
        }
        else
        {
            std::cout << "Du vet ikke helt hvordan du skal bruke " << selectedItem->name << " her.\n";
        }
    }

    void handleFill(const std::string &targetName, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory)
    {
        if (targetName.empty())
        {
            std::cout << "Hva vil du fylle?\n";
            return;
        }
        std::string cleanTarget = toLowerNorwegian(targetName);
        auto it = std::find_if(inventory.begin(), inventory.end(), [&cleanTarget](const std::shared_ptr<item> &i)
                               { return toLowerNorwegian(i->name) == cleanTarget; });
        if (it == inventory.end())
        {
            std::cout << "Du har ingen '" << targetName << "' i sekken.\n";
            return;
        }
        std::shared_ptr<item>container = *it;
        if (!container->isContainer)
        {
            std::cout << "Du kan ikke fylle " << container->name << ".\n";
            return;
        }
        if (container->isFilled)
        {
            std::cout << container->name << " er allerede full!\n";
            return;
        }
        if (currentRoom->liquidSource.empty())
        {
            std::cout << "Det er ingenting å fylle " << container->name << " med her.\n";
            return;
        }
        fillContainer(*container, currentRoom->liquidSource);

        std::string msg = currentRoom->fillText.empty() ? "Du fyller {item}." : currentRoom->fillText;
        const size_t tokenPos = msg.find("{item}");
        if (tokenPos != std::string::npos) msg.replace(tokenPos, 6, container->name);
        std::cout << msg << "\n";
    }
    void printItemDetails(const item &it)
    {
        std::cout << it.name << ": " << it.description;
        if (it.value > 0)
        {
            long long valKB = convertToKB(it.value, it.currency);
            std::cout << " (Estimert verdi: " << formatDataCurrency(valKB) << ")";
        }
        std::cout << "\n";
    }
    void handleLook(const std::string &targetName, Room *currentRoom, const std::vector<std::shared_ptr<item>> & inventory, const player& p)
    {
        if (targetName.empty())
        {
            printRoomDescription(currentRoom);
            return;
        }

        std::string cleanTarget = toLowerNorwegian(targetName);
        stripPrefix(cleanTarget, "på");

        //Sjekk items i sekken
        auto invIt = std::find_if(inventory.begin(), inventory.end(), [&cleanTarget](const std::shared_ptr<item> &i) {
            return toLowerNorwegian(i->name) == cleanTarget; });
        if (invIt != inventory.end())
        {
            printItemDetails(**invIt); 
            return;
        }
        //Sjekk items i rommet
        auto roomIt = std::find_if(currentRoom->items.begin(), currentRoom->items.end(), [&cleanTarget](const item &i) { return toLowerNorwegian(i.name) == cleanTarget; });

        if (roomIt != currentRoom->items.end())
        {
            printItemDetails(*roomIt);
            return;
        }
        //Sjekk NPCer
        for (const auto &npc : currentRoom->npcs)
        {
            if (toLowerNorwegian(npc->name).find(cleanTarget) != std::string::npos)
            {
                std::cout << "Du ser nærmere på " << npc->name << ". Hen ser opptatt ut.\n";
                return;
            }
        }
        //Sjekk utganger
        if (currentRoom->exits.count(cleanTarget))
        {
            const Room::Exit &exit = currentRoom->exits[cleanTarget];
            if (!exit.description.empty())
            {
                //std::cout << exit.description << " ";
                printWrapped(exit.description);
            }
            if (exit.door)
            {
                std::cout << "Døren er " << (exit.door->isLocked ? "låst." : (exit.door->isOpen ? "åpen." : "lukket.")) << "\n";
            }
            else
            {
                std::cout << "Veien ligger åpen mot " << exit.destination->name << ".\n";
            }
            return;
        }
        if (currentRoom->id == "open_office_four" && (cleanTarget == "skrivebord" || cleanTarget == "pult" || cleanTarget == "arbeidsstasjon"))
        {
            printPlayerDeskDescription(p);
            return;
        }
        //Sjekk scenery-objekter
        for (const auto &[key, desc] : currentRoom->scenery)
        {
            if (key.find(cleanTarget) != std::string::npos || cleanTarget.find(key) != std::string::npos)
            {
                //std::cout << desc << "\n";
                printWrapped(desc);
                return;
            }
        }
        //Fallback
        std::cout << "Du ser ingenting spesielt ved '" << targetName << "'.\n";
    }
    void handleOpen(const std::string &targetName, Room *currentRoom)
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
        }
        else if (exit.door->isLocked)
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

    // ==== EASTEREGGS =====
    struct EasterEggDef {
        std::string id;
        std::string title;
        std::string hint;
        int xp;
    };

    const std::vector<EasterEggDef> kEasterEggs = {
        { "panikk",        "Don't Panic!",              "Hva gjør man når alt går galt på kontoret?", 10 },
        { "xyzzy",         "Colossal Cave-veteran",     "Et berømt magisk ord fra 1976.", 20 },
        { "42",            "Svaret på alt",             "Selv om ingen husker selve spørsmålet.", 15 },
        { "all_your_base", "Zero Wing (1991)",          "Hvem tilhører alle basene dine?", 15 },
        { "sudo",          "Uautorisert eskalering",    "Prøv å tvinge gjennom en kommando som admin.", 15 },
        { "rm_rf",         "Fredags-cowboy",            "Den farligste Linux-kommandoen som finnes.", 20 },
        { "vim",           "Fanget i Vim",              "Hvordan avslutter man egentlig denne editoren?", 15 },
        { "git_blame",     "Speil, speil på veggen",    "Finn ut hvem som skrev den ødelagte koden.", 15 },
        { "iddqd",         "Doom-nostalgi",             "En klassisk juksekode for udødelighet.", 20 },
        { "konami",        "30 ekstra liv",             "Opp, opp, ned, ned...", 20 },
        { "dans",          "Fredagsstemning",           "Slå ut håret ved kaffemaskinen.", 10 }
    };

    void triggerEasterEgg(player& p, const std::string& id) {
        for (const auto& egg : kEasterEggs) {
            if (egg.id == id) {
                std::string flagKey = "egg_" + egg.id;
                if (p.flags.find(flagKey) == p.flags.end()) {
                    p.flags.insert(flagKey);
                    std::cout << "\n" << ui::MAGENTA << ui::BOLD
                            << "[EASTER EGG OPPDAGET: " << egg.title << "] "
                            << ui::YELLOW << "+" << egg.xp << " XP!" << ui::RESET << "\n";
                    p.gainXp(egg.xp);
                }
                return;
            }
        }
    }

    void printEasterEggLog(const player& p) {
        ui::printSectionHeader("HEMMELIGHETER & EASTER EGGS");

        size_t foundCount = 0;
        for (const auto& egg : kEasterEggs) {
            if (p.flags.count("egg_" + egg.id)) {
                foundCount++;
            }
        }

        std::cout << ui::GRAY << "Oppdagede hemmeligheter: " << ui::YELLOW << foundCount
                << "/" << kEasterEggs.size() << ui::RESET << "\n\n";

        for (const auto& egg : kEasterEggs) {
            bool found = p.flags.count("egg_" + egg.id) > 0;
            if (found) {
                std::cout << "  " << ui::GREEN << "[X] " << ui::BOLD << egg.title << ui::RESET
                        << ui::YELLOW << " (+" << egg.xp << " XP)" << ui::RESET << "\n";
            } else {
                std::cout << "  " << ui::GRAY << "[ ] ???  (Hint: " << egg.hint << ")" << ui::RESET << "\n";
            }
        }
        std::cout << "\n";
    }
}
bool processCommand(
    const std::string &input,
    player &p,
    Room *&currentRoom,
    const std::vector<std::unique_ptr<Room>> &allRooms,
    std::vector<std::shared_ptr<item>> &inventory)
{
    if (p.restCooldown > 0) {
        p.restCooldown--;
    }
    std::string lowerInput = toLowerNorwegian(input);
    if (tryInteract(p, *currentRoom, inventory, lowerInput))
    {
        return true;
    }
    if ( handleStairwell(p, currentRoom, allRooms, inventory, lowerInput))
    {
        return true;
    }
    if (lowerInput == "avslutt" || lowerInput == "quit")
    {
        std::cout << "Takk for spillet!\n";
        return false;
    }
    std::string verb = lowerInput;
    std::string target = "";
    size_t spacePos = input.find(' ');
    std::string rest = lowerInput;
    if (spacePos != std::string::npos)
    {
        verb = toLowerNorwegian(input.substr(0, spacePos));
        target = input.substr(spacePos + 1);
    }
    if (verb == "gå" || verb == "go")
    {
        if (target.empty())
        {
            std::cout << "Hvor vil du gå?\n";
        }
        else
        {
            handleMove(target, p, currentRoom, inventory);
        }
    }
    else if (verb == "åpne" || verb == "open")
    {
        if (target.empty())
        {
            std::cout << "Hva vil du åpne?\n";
        }
        else
        {
            handleOpen(target, currentRoom);
        }
    }
    else if (stripPrefix(rest, "lås opp") || verb == "unlock")
    {
        //'lås opp <x>': stripPrefix har allerede fjernet prefikset fra 'rest'. 'unlock <x>': target er alt etter første mellomrom
        if (verb == "unlock") target = toLowerNorwegian(target);
        else target = rest;

        if (target.empty())
        {
            std::cout << "Hva vil du låse opp?\n";
        }
        else{
            handleUnlock(target, currentRoom, inventory);
        }
    }
    else if (stripPrefix(rest, "ta på"))
    {
        if (rest.empty()) std::cout << "Hva vil du ta på deg?\n";
        else handleUse(rest, p, currentRoom, inventory);
    }
    else if (verb == "ta" || verb == "take")
    {
        if (target.empty())
        {
            std::cout << "Hva vil du ta?\n";
        }
        else
        {
            handleTake(target, currentRoom, inventory);
        }
    }
    else if (verb == "undersøk" || verb == "inspiser" || verb == "examine" || verb == "inspect")
    {
        handleExamine(target, currentRoom, inventory, p);
    }

    else if (lowerInput == "status" || lowerInput == "stats" || lowerInput == "utstyr" || lowerInput == "gear" || lowerInput == "profil")
    {
        p.printStats();
    }
    else if (verb == "bruk" || verb == "use" || verb == "utstyr" || verb == "equip")
    {
        if (target.empty())
        {
            std::cout << "Hva vil du bruke?\n";
        }
        else
        {
            handleUse(target, p, currentRoom, inventory);
        }
    }
    else if (verb == "fyll" || verb == "fill")
    {
        if (target.empty())
        {
            std::cout << "Hva vil du fylle?\n";
        }
        else
        {
            handleFill(target, currentRoom, inventory);
        }
    }
    else if (verb == "drikk" || verb == "drink")
    {
        drinkItem(p, inventory, target);
    }
    else if (verb == "se" || verb == "look")
    {
        if (target.empty())
        {
            printRoomDescription(currentRoom);
        }
        else
        {
            handleLook(target, currentRoom, inventory, p);
        }
    }
    else if (verb == "kombiner" || verb == "craft" || verb == "lag" || verb == "mekk")
    {
        handleCraft(target, inventory);
    }
    else if (lowerInput == "inventar" || lowerInput == "sekk" || lowerInput == "i")
    {
        if (inventory.empty())
        {
            std::cout << "Sekken din er tom.\n";
        }
        else
        {
            std::cout << "I sekken har du:\n";
            for (const auto &it : inventory)
            {
                std::cout << "- " << it->name << (it->isFilled ? " (full)" : "");
                if (isItemEquipped(p, it))
                {
                    std::cout << " [Utstyrt]";
                }
                std::cout << "\n";
            }
        }
    }
    else if (lowerInput == "saldo" || lowerInput == "lommebok" || lowerInput == "wallet")
    {
        std::cout << "Tilgjengelig båndbredde: " << formatDataCurrency(p.dataBalanceKB) << "\n";
    }
    else if (lowerInput == "lagre" || lowerInput == "save")
    {
        saveGame(p, currentRoom, allRooms, inventory);
    }
    else if (lowerInput == "last" || lowerInput == "load")
    {
        if (loadGame(p, currentRoom, allRooms, inventory))
        {
            //std::cout << "Spillet ble lastet inn.\n";
            printRoomDescription(currentRoom, "[SYSTEM] Lagret sesjon ble lastet inn.");
        }
    }
    else if (verb == "snakk" || verb == "talk" || verb == "prat")
    {
        if (target.empty())
        {
            std::cout << "Hvem vil du snakke med?\n";
        }
        else
        {
            handleTalk(target, currentRoom, p, inventory);
        }
    }
    else if (verb == "tast" || verb == "kode") {
        handleCode(target, currentRoom);
    }

    else if (lowerInput == "logg inn" || lowerInput == "sjekk pc" || lowerInput.rfind("logg inn ", 0) == 0) {
        if (currentRoom->id != "open_office_four") {
            std::cout << "Du ser ingen PC å logge inn på her.\n";
            return true;
        }

        std::string enteredPass;
        if (lowerInput.rfind("logg inn ", 0) == 0) {
            enteredPass = input.substr(9);
        } else {
            std::cout << ui::CYAN << "[MIMIR-OS LOGIN // Bruker: " << p.name << "]" << ui::RESET << "\n";
            std::cout << "Passord: > ";
            std::getline(std::cin, enteredPass);
        }
        //Trim mellomrom
        size_t pStart = enteredPass.find_first_not_of(" \t\r\n");
        size_t pEnd = enteredPass.find_last_not_of(" \t\r\n");
        enteredPass = (pStart == std::string::npos) ? "" : enteredPass.substr(pStart, pEnd - pStart +1);

        std::string expectedPass = toLowerNorwegian(p.name) + "123!";
        if (toLowerNorwegian(enteredPass) != expectedPass) {
            std::cout << ui::RED << "[ACCESS DENIED] Feil passord! " << ui::GRAY
                      << "(Hint: Kanskje du skrev det ned på en lapp ved skjermen? Stikk i strid med anmodningene fra OpSec...)" << ui::RESET << "\n";
            return true;
        }

        
         // 1. Lås opp PC-en
        std::cout << "\n" << ui::GREEN << "[ACCESS GRANTED] Velkommen tilbake, " << p.name << "!" << ui::RESET << "\n";
        if (p.flags.find("pc_unlocked") == p.flags.end()) {
            p.flags.insert("pc_unlocked");
        }

        // 2. Vis brukerens ekte Documents-mappe
        namespace fs = std::filesystem;
        std::error_code ec;
        fs::path home = std::getenv("USERPROFILE") ? std::getenv("USERPROFILE") : (std::getenv("HOME") ? std::getenv("HOME") : ".");
        fs::path docs = home / "Documents";

        if (fs::exists(docs, ec) && fs::is_directory(docs, ec)) {
            std::cout << "\n" << ui::CYAN << "[TERMINAL - LOKAL DISK C:/Users/" << p.name << "/Documents]" << ui::RESET << "\n";
            int count = 0;
            for (const auto& entry : fs::directory_iterator(docs, ec)) {
                if (count++ >= 5) break;
                std::cout << "  - " << entry.path().filename().string()
                        << ui::RED << "  [STATUS: Ubehandlet Jira-ticket]" << ui::RESET << "\n"; 
            }
            if (count == 0) {
                std::cout << "  Mappen er helt tom. Imponerende ryddig!\n";
            }
        } else {
            std::cout << "\n" << ui::CYAN << "[TERMINAL - LOKAL DISK]" << ui::RESET << "\n";
            std::cout << "  Ingen lokale filer funnet. Alt ligger trygt i skyen (sannsynligvis).\n";
        }
        std::cout << "\n";
    }
    else if (lowerInput == "bok" || lowerInput == "spellbook" || lowerInput == "trylleformler" || lowerInput == "spells") {
        listSpells(p, inventory);
    }
    else if (verb == "les" || verb == "read") {
        if (target.empty()) std::cout << "Hva vil du lese?\n";
        else readSpellPage(p, inventory, target);
    }
    else if (verb == "logbook" || verb == "loggbok" || verb == "bestiary" || verb == "monstre") {
        printBestiary(p);
    }
    else if (lowerInput == "cast" || lowerInput.rfind("cast ", 0) == 0) {
        if (lowerInput == "cast") {
            listSpells(p, inventory);
        } else {
            castResult r = castSpell(p, lowerInput.substr(5), nullptr, currentRoom, inventory);
            if (r == castResult::Escaped) {
                currentRoom = p.lastRoom;
                printRoomDescription(currentRoom);
            } else if (r == castResult::PlayerDied) {
                //std::cout << "\n=== GAME OVER ===\nDu døde av din egen trylleformel.\n";
                p.playerHP = 0;
                return false;
            }
        }
    }
    else if (lowerInput == "hvil" || lowerInput == "rest" || lowerInput == "pause")
    {
        if (currentRoom->occupant != nullptr && currentRoom->occupant->hp > 0)
        {
            std::cout << "Du kan ikke ta pause mens " << currentRoom->occupant->name << " stirrer på deg!\n";
            return true;
        }

        bool isSafeZone = currentRoom->safeZone;

        if (!isSafeZone && rollDice(100) <= 25)
        {
            std::cout << "\n[AVBRUTT!] Du rekker akkurat å lukke øynene før en kollega stikker hodet inn: 'Har du to minutter til et kjapt spørsmål?'\n";
            std::cout << "Pausen ble ødelagt, og du fikk bare hentet deg inn halvveis!\n";
            p.playerHP = std::min(p.playerMaxHP, p.playerHP + 4);
            p.restCooldown = 3;
        } else {
            p.rest(isSafeZone);
        }
    }
    else if (lowerInput == "hjelp" || lowerInput == "help" || lowerInput == "?")
    {
        ui::printSectionHeader("HJELP & KOMMANDOER");
        printWrapped("Et humoristisk teksteventyr bygget på klassisk fantasy og lette D&D-regler. "
                     "Utforsk bygget, løs gåter og overlev arbeidsdagen med tekstkommandoer.");
        std::cout << "\n";

        auto printCmd = [](const std::string& cmd, const std::string& desc) {
            std::cout << "  " << ui::YELLOW << cmd << ui::RESET << " - " << desc << "\n";
        };

        std::cout << ui::CYAN << ui::BOLD << "Bevegelse & Utforskning:" << ui::RESET << "\n";
        printCmd("gå <retning>",      "Beveg deg (f.eks. 'gå nord', 'gå øst').");
        printCmd("se [mål]",          "Se deg rundt i rommet, eller se nærmere på noe.");
        printCmd("undersøk <ting>",   "Sjekk gjenstander og omgivelser nøye for ledetråder eller loot.");
        printCmd("åpne / lås opp",    "Åpne eller lås opp en dør (f.eks. 'lås opp nord').");
        printCmd("tast <kode>",       "Tast inn en kode på et kodepanel.");
        printCmd("trapp",             "Velg etasje når du står i hovedtrappen.");

        std::cout << "\n" << ui::CYAN << ui::BOLD << "Gjenstander & Utstyr:" << ui::RESET << "\n";
        printCmd("ta <ting>",         "Plukk opp en gjenstand fra rommet.");
        printCmd("bruk / utstyr",     "Ta på rustning, utstyr våpen eller bruk en gjenstand.");
        printCmd("fyll / drikk",      "Fyll en beholder (f.eks. 'fyll kaffekopp') eller drikk innholdet.");
        printCmd("kombiner <a> med <b>", "Sett sammen to gjenstander til noe nytt.");
        printCmd("sekk (eller 'i')",   "Vis hva du bærer på.");

        std::cout << "\n" << ui::CYAN << ui::BOLD << "Sosialt & Magi:" << ui::RESET << "\n";
        printCmd("snakk <person>",    "Start en samtale eller handel med noen i rommet.");
        printCmd("bok / spells",      "Åpne trylleformelboken og se kjente formler.");
        printCmd("les <side>",        "Lær en ny trylleformel fra en løs side.");
        printCmd("cast <formel>",     "Kast en trylleformel (krever spellbook og mana).");

        std::cout << "\n" << ui::CYAN << ui::BOLD << "Karakter & System:" << ui::RESET << "\n";
        printCmd("status / stats",    "Vis HP, mana, attributes, nivå og utstyrt gear.");
        printCmd("saldo",             "Sjekk tilgjengelig båndbredde (kB/MB/GB).");
        printCmd("hvil / pause",      "Ta en pause for å gjenvinne litt HP og mana.");
        printCmd("lagre / last",      "Lagre eller last inn spillet.");
        printCmd("avslutt",           "Avslutt spillet.");
        std::cout << "\n";
    }
        else if (lowerInput == "eggs" || lowerInput == "eastereggs" || lowerInput == "hemmeligheter" || lowerInput == "egg")
    {
        printEasterEggLog(p);
    }
    else if (lowerInput == "panikk" || lowerInput == "panic")
    {
        printWrapped("Du trosser omslaget på din trofaste kopi av The Hitchhiker's Guide to the Galaxy, og lar panikken velte over deg! "
                     "De neste femten minuttene tilbringer du hulkende i nærmeste hjørne. "
                     "Tårevåt og en smule snørrete bestemmer du deg deretter for å stramme deg opp, og for å gi det et nytt forsøk.");
        triggerEasterEgg(p, "panikk");
    }
    else if (lowerInput == "xyzzy" || lowerInput == "plurgh" || lowerInput == "plugh")
    {
        std::cout << "Ingenting skjer.\n";
        triggerEasterEgg(p, "xyzzy");
    }
    else if (lowerInput == "42")
    {
        std::cout << "The answer to life, the universe and everything. And also 'what is six by nine?'\n";
        triggerEasterEgg(p, "42");
    }
    else if (lowerInput == "all your base" || lowerInput == "all your base are belong to us")
    {
        std::cout << "They set up us the bomb!\n";
        triggerEasterEgg(p, "all_your_base");
    }
    else if (lowerInput == "sudo" || lowerInput.rfind("sudo ", 0) == 0)
    {
        printWrapped("[MIMIR]: 'Brukeren " + p.name + " er ikke i sudoers-filen. Denne hendelsen vil bli rapportert til HR og ledergruppen.'");
        triggerEasterEgg(p, "sudo");
    }
    else if (lowerInput == "rm -rf /" || lowerInput == "rm -rf *" || lowerInput == "rm -rf")
    {
        printWrapped("[MIMIR]: 'Tilgang nektet. Produksjonsmiljøet er skrivebeskyttet mot fredags-cowboyer.'");
        triggerEasterEgg(p, "rm_rf");
    }
    else if (lowerInput == ":q" || lowerInput == ":q!" || lowerInput == ":wq" || lowerInput == "vim")
    {
        printWrapped("Du sitter fast i Vim. Du kommer aldri ut herfra. (Bruk 'avslutt' hvis du faktisk vil lukke spillet.)");
        triggerEasterEgg(p, "vim");
    }
    else if (lowerInput == "git blame")
    {
        printWrapped("Du kjører git blame på hele kontorbygget. Alle feilene peker tilbake på deg selv fra forrige fredag kl. 15:59.");
        triggerEasterEgg(p, "git_blame");
    }
    else if (lowerInput == "iddqd" || lowerInput == "idkfa")
    {
        printWrapped("God-mode aktivert! ...Neida. IT-budsjettet dekker dessverre ikke udødelighet i år.");
        triggerEasterEgg(p, "iddqd");
    }
    else if (lowerInput == "opp opp ned ned venstre høyre venstre høyre b a" || lowerInput == "up up down down left right left right b a")
    {
        printWrapped("En retro 8-bits fanfare lyder svakt fra PC-høyttaleren! Dessverre har du fremdeles bare ett liv.");
        triggerEasterEgg(p, "konami");
    }
    else if (lowerInput == "dans" || lowerInput == "syng")
    {
        printWrapped("Du tar en liten seiersdans midt på gulvet. En ensom takplate løsner og drysser litt støv over skuldrene dine.");
        triggerEasterEgg(p, "dans");
    }
    else
    {
        std::cout << "Ukjent kommando. Skriv 'hjelp' for en oversikt over tilgjengelige kommandoer.\n";
    }
    return true;
}