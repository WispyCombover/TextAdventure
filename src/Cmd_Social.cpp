#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "NPC.h"
#include "Utils.h"
#include "Monster.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <iterator>
#include <string>

namespace {

static void printNpcDialogue(const std::string& npcName, const std::string& text) {
    std::cout << "\n" << ui::CYAN << ui::BOLD << "[" << npcName << "]:" << ui::RESET << "\n";

    // Bryt linjer FØR fargekoder legges på (ANSI-koder teller ellers som synlige tegn i wordWrap)
    const std::string wrapped = wordWrap(text, 78, "  ");

    // *handlinger* mellom stjerner vises i grått
    std::string out;
    bool inAction = false;
    for (char c : wrapped) {
        if (c == '*') {
            if (!inAction) { out += ui::GRAY; out += '*'; inAction = true; }
            else           { out += '*'; out += ui::RESET; inAction = false; }
        } else {
            out += c;
        }
    }
    if (inAction) out += ui::RESET;     // uavsluttet *handling* skal ikke farge resten av skjermen
    std::cout << out << "\n\n";
}

void buyFromMerchant(NPC &npc, player &p, std::vector<std::shared_ptr<item>> &inventory)
{
    while (true)
    {
        std::cout << "\n" << ui::CYAN << ui::BOLD << "--- " << npc.name << "s Butikk ---" << ui::RESET << "\n";
        std::cout << "Din saldo: " << ui::GREEN << formatDataCurrency(p.dataBalanceKB) << ui::RESET << "\n\n";

        if (npc.shopInventory.empty())
        {
            std::cout << ui::GRAY << "Butikken er helt tom! Kom tilbake en annen gang." << ui::RESET << "\n";
            return;
        }

                for (size_t i = 0; i < npc.shopInventory.size(); ++i)
        {
            const auto &shopItem = npc.shopInventory[i];
            long long basePriceKB = convertToKB(shopItem.value, shopItem.currency);
            long long displayPriceKB = p.wearsPatagoniaVest() ? (basePriceKB * 3) / 2 : basePriceKB;

            std::cout << ui::YELLOW << (i + 1) << ". " << ui::RESET
                      << ui::BOLD << shopItem.name << ui::RESET
                      << " (" << ui::GREEN << formatDataCurrency(displayPriceKB) << ui::RESET;
            if (p.wearsPatagoniaVest()) {
                std::cout << ui::RED << " [Styre-påslag]" << ui::RESET;
            }
            std::cout << ")\n";
            if (!shopItem.description.empty()) {
                printWrapped("   " + shopItem.description);
            }
            std::cout << "\n";
        }

        std::cout << ui::YELLOW << "0." << ui::RESET << " Forlat butikken\n";
        std::cout << "Velg vare (tast inn tallverdi): > ";

        int choice;
        if (!(std::cin >> choice))
        {
            if (std::cin.eof()) return;   // stdin lukket (Ctrl+D): avslutt menyen i stedet for å løkke for alltid
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << ui::RED << "Ugyldig valg. Skriv et tall." << ui::RESET << "\n";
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
            if (p.wearsPatagoniaVest()) {
                priceInKB = (priceInKB * 3) / 2; // +50 % prisstraff
            }

            if (p.dataBalanceKB >= priceInKB)
            {

                p.dataBalanceKB -= priceInKB;
                inventory.push_back(std::make_shared<item>(selectedItem));
                npc.shopInventory.erase(npc.shopInventory.begin() + (choice - 1));
                std::cout << ui::GREEN << "Du kjøpte " << selectedItem.name << "!" << ui::RESET << "\n";
            }
            else
            {
                std::cout << ui::RED << "Du har ikke nok båndbredde! Du mangler " 
                          << formatDataCurrency(priceInKB - p.dataBalanceKB) << "." << ui::RESET << "\n";
            }
        }
        else
        {
            std::cout << ui::RED << "Ugyldig varenummer." << ui::RESET << "\n";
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
            if (p.wearsPatagoniaVest()) {
                sellPriceKB = std::max(1LL, sellPriceKB / 2); // Ytterligere 50 % kutt
            }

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
            if (std::cin.eof()) return;   // stdin lukket (Ctrl+D): avslutt menyen i stedet for å løkke for alltid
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
            if (p.wearsPatagoniaVest()) {
                sellPriceKB = std::max(1LL, sellPriceKB / 2);
            }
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
    if (p.wearsPatagoniaVest()) {
        std::cout << ui::YELLOW << "\n[" << npc.name << "]: «Åh, se på gullkortet og Patagonia-vesten. "
                  << "For deg gjelder egen 'Konsulent- & Styrehonorar-tariff': +50 % på kjøp og halv pris ved innbytte!»\n" << ui::RESET;
    }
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
            if (std::cin.eof()) return;   // stdin lukket (Ctrl+D): avslutt menyen i stedet for å løkke for alltid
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

} // namespace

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

    if (p.wearsPatagoniaVest() && !foundNPC->vestReaction.empty())
    {
        printNpcDialogue(foundNPC->name, foundNPC->vestReaction);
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
        printNpcDialogue(foundNPC->name, node.npcText);

        std::vector<dialogueOption *> visible;
        for (auto &opt : node.options)
        {
            if (opt.requiresState != -1 && opt.requiresState != foundNPC->questState) continue;
            if (!opt.requiresItem.empty() && findInInventory(opt.requiresItem) == inventory.end()) continue;
            if (opt.requiresVest && !p.wearsPatagoniaVest()) continue;
            if (opt.forbidsVest && p.wearsPatagoniaVest()) continue;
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
            if (std::cin.eof()) return;   // stdin lukket (Ctrl+D): avslutt menyen i stedet for å løkke for alltid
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
                    printNpcDialogue(foundNPC->name, foundNPC->dialogueTree[chosenOption.nextNodeIndex].npcText);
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
            if (!chosenOption.spawnMonsterName.empty()) {
                monsterManual manual;
                currentRoom->occupant = manual.getMonsterBlueprint(
                    chosenOption.spawnMonsterLevel,
                    chosenOption.spawnMonsterName
                );
                currentRoom->npcs.clear();
                break;
            }
            if (chosenOption.removesNpc) {
                currentRoom->npcs.clear();
                break;
            }
            currentNode = chosenOption.nextNodeIndex;
        }
        else
        {
            std::cout << "Ugyldig valg.\n";
        }
    }

}
