#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "NPC.h"
#include "Utils.h"
#include "Monster.h"
#include "Terminal.h"
#include "Localization.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <iterator>
#include <string>

namespace {

struct ScopedQuickNumbers {
    std::vector<std::string> prev;
    ScopedQuickNumbers(int minVal, int maxVal) : prev(term::getQuickActions()) {
        std::vector<std::string> nums;
        const int cap = std::min(maxVal, 9);
        for (int i = minVal; i <= cap; ++i) {
            nums.push_back(std::to_string(i));
        }
        if (!nums.empty()) {
            term::setQuickActions(nums);
        }
    }
    ~ScopedQuickNumbers() {
        term::setQuickActions(prev);
    }
};

static void printNpcDialogue(const std::string& npcName, std::string text, const std::string& playerName) {
    std::cout << "\n" << ui::CYAN << ui::BOLD << "[" << npcName << "]:" << ui::RESET << "\n";

    const std::string resolvedName = playerName.empty() ? "du" : playerName;
    size_t pos = 0;
    while ((pos = text.find("{name}", pos)) != std::string::npos) {
        text.replace(pos, 6, resolvedName);
        pos += resolvedName.size();
    }

    const std::string wrapped = wordWrap(text, 78, "  ");

    std::string out;
    bool inAction = false;
    for (char c : wrapped) {
        if (c == '*') {
            if (!inAction) {
                out += ui::GRAY;
                out += '*';
                inAction = true;
            } else {
                out += '*';
                out += ui::RESET;
                inAction = false;
            }
        } else {
            out += c;
        }
    }
    if (inAction) {
        out += ui::RESET;
    }
    std::cout << out << "\n\n";
}

static long long resolveItemKB(const item& it) {
    if (auto kb = convertToKB(it.value, it.currency)) {
        return *kb;
    }
    std::cerr << "[DEBUG] Advarsel: Ukjent valutaenhet '" << it.currency
              << "' på gjenstand '" << it.name << "'!\n";
    return 0LL;
}

void buyFromMerchant(NPC& npc, player& p, std::vector<std::shared_ptr<item>>& inventory) {
    while (true) {
        std::cout << "\n" << ui::CYAN << ui::BOLD << "--- " << npc.name << "s Butikk ---" << ui::RESET << "\n";
        std::cout << "Din saldo: " << ui::GREEN << formatDataCurrency(p.dataBalanceKB) << ui::RESET << "\n\n";

        if (npc.shopInventory.empty()) {
            std::cout << ui::GRAY << "Butikken er helt tom! Kom tilbake en annen gang." << ui::RESET << "\n";
            return;
        }

        for (size_t i = 0; i < npc.shopInventory.size(); ++i) {
            const auto& shopItem = npc.shopInventory[i];
            long long basePriceKB = resolveItemKB(shopItem);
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

        int choice = 0;
        {
            ScopedQuickNumbers qn(0, static_cast<int>(npc.shopInventory.size()));
            if (!promptInt("Velg vare (tast inn tallverdi): > ", choice)) {
                return;
            }
        }

        if (choice == 0) {
            std::cout << "Du avslutter handelen.\n";
            break;
        }

        if (choice > 0 && static_cast<size_t>(choice) <= npc.shopInventory.size()) {
            item selectedItem = npc.shopInventory[choice - 1];
            long long priceInKB = resolveItemKB(selectedItem);
            if (p.wearsPatagoniaVest()) {
                priceInKB = (priceInKB * 3) / 2;
            }

            if (p.dataBalanceKB >= priceInKB) {
                p.dataBalanceKB -= priceInKB;
                inventory.push_back(std::make_shared<item>(selectedItem));
                npc.shopInventory.erase(npc.shopInventory.begin() + (choice - 1));
                std::cout << ui::GREEN << "Du kjøpte " << selectedItem.name << "!" << ui::RESET << "\n";
            } else {
                std::cout << ui::RED << "Du har ikke nok båndbredde! Du mangler "
                          << formatDataCurrency(priceInKB - p.dataBalanceKB) << "." << ui::RESET << "\n";
            }
        } else {
            std::cout << ui::RED << "Ugyldig varenummer." << ui::RESET << "\n";
        }
    }
}

void sellToMerchant(NPC& npc, player& p, std::vector<std::shared_ptr<item>>& inventory) {
    while (true) {
        std::cout << "\n--- Selg til " << npc.name << " ---\n";
        std::cout << "Din saldo: " << formatDataCurrency(p.dataBalanceKB) << "\n\n";

        if (inventory.empty()) {
            std::cout << "Ryggsekken din er helt tom!\n";
            return;
        }

        for (size_t i = 0; i < inventory.size(); ++i) {
            const auto& currentItem = inventory[i];
            long long baseValueKB = resolveItemKB(*currentItem);
            long long sellPriceKB = baseValueKB / 2;
            if (p.wearsPatagoniaVest()) {
                sellPriceKB = std::max(1LL, sellPriceKB / 2);
            }

            bool isEquipped = isItemEquipped(p, currentItem);

            std::cout << (i + 1) << ". " << currentItem->name;
            if (isEquipped) {
                std::cout << " [Utstyrt]";
            }

            if (currentItem->isQuestItem || sellPriceKB <= 0) {
                std::cout << " [Kan ikke selges]\n";
            } else {
                std::cout << " (Selg for: " << formatDataCurrency(sellPriceKB) << ")\n";
            }
        }

        std::cout << "0. Tilbake til butikkmeny\n";

        int choice = 0;
        {
            ScopedQuickNumbers qn(0, static_cast<int>(inventory.size()));
            if (!promptInt("Velg vare å selge: > ", choice)) {
                return;
            }
        }

        if (choice == 0) {
            break;
        }

        if (choice > 0 && static_cast<size_t>(choice) <= inventory.size()) {
            std::shared_ptr<item> selectedItem = inventory[choice - 1];
            long long sellPriceKB = resolveItemKB(*selectedItem) / 2;
            if (p.wearsPatagoniaVest()) {
                sellPriceKB = std::max(1LL, sellPriceKB / 2);
            }

            if (selectedItem->isQuestItem) {
                std::cout << npc.name << ": \"Den der ser altfor viktig ut til at jeg tør å ta den.\"\n";
                continue;
            }
            if (sellPriceKB <= 0) {
                std::cout << npc.name << ": \"Det der er bare søppel! Jeg gir deg ikke én byte for det!\"\n";
                continue;
            }

            if (p.equippedWeapon != nullptr && p.equippedWeapon == selectedItem) {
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
        } else {
            std::cout << "Ugyldig varenummer.\n";
        }
    }
}

void handleShop(NPC& npc, player& p, std::vector<std::shared_ptr<item>>& inventory) {
    if (p.wearsPatagoniaVest()) {
        std::cout << ui::YELLOW << "\n[" << npc.name << "]: «Åh, se på gullkortet og Patagonia-vesten. "
                  << "For deg gjelder egen 'Konsulent- & Styrehonorar-tariff': +50 % på kjøp og halv pris ved innbytte!»\n"
                  << ui::RESET;
    }

    while (true) {
        std::cout << "\n=== " << npc.name << "s Båndbredde-børs ===\n";
        std::cout << "Din saldo: " << formatDataCurrency(p.dataBalanceKB) << "\n";
        std::cout << "1. Kjøp utstyr\n";
        std::cout << "2. Selg gjenstander\n";
        std::cout << "0. Forlat butikken\n";

        int choice = 0;
        {
            ScopedQuickNumbers qn(0, 2);
            if (!promptInt("Valg: > ", choice, "Skriv inn 1, 2 eller 0.")) {
                return;
            }
        }

        if (choice == 0) {
            std::cout << "Du forlater butikken.\n";
            break;
        } else if (choice == 1) {
            buyFromMerchant(npc, p, inventory);
        } else if (choice == 2) {
            sellToMerchant(npc, p, inventory);
        } else {
            std::cout << "Ugyldig valg.\n";
        }
    }
}

}  // namespace

void handleTalk(const std::string& targetName, Room* currentRoom, player& p,
                std::vector<std::shared_ptr<item>>& inventory) {
    if (targetName.empty()) {
        std::cout << Loc::str("ui.social.talk_who", "Hvem vil du snakke med?") << "\n";
        return;
    }

    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));
    stripPrefix(cleanTarget, "med");
    stripPrefix(cleanTarget, "to");
    stripPrefix(cleanTarget, "with");
    cleanTarget = trimCopy(cleanTarget);

    if (currentRoom->id == "corridor_east" &&
        (cleanTarget == "dør" || cleanTarget == "kopirom" || cleanTarget == "kopirommet" ||
         cleanTarget == "door" || cleanTarget == "copy room")) {
        cleanTarget = (Loc::currentLanguage() == Language::English) ? "voice" : "stemme";
    }

    NPC* foundNPC = nullptr;
    for (auto& npc : currentRoom->npcs) {
        if (toLowerNorwegian(npc->name).find(cleanTarget) != std::string::npos) {
            foundNPC = npc.get();
            break;
        }
    }

    if (!foundNPC) {
        std::cout << Loc::fmt("ui.social.npc_not_found", "Finner ingen her som heter '{target}'.",
            {{"target", targetName}}) << "\n";
        return;
    }

    if (foundNPC->dialogueTree.empty()) {
        std::cout << Loc::fmt("ui.social.nothing_to_say", "{npc} har ingenting å si.",
            {{"npc", foundNPC->name}}) << "\n";
        return;
    }

    int currentNode = 0;
    if (foundNPC->questState >= 0 &&
        static_cast<size_t>(foundNPC->questState) < foundNPC->startNodeForState.size()) {
        currentNode = foundNPC->startNodeForState[foundNPC->questState];
    }

    if (p.wearsPatagoniaVest() && !foundNPC->vestReaction.empty()) {
        printNpcDialogue(foundNPC->name, foundNPC->vestReaction, p.name);
    }

    auto findInInventory = [&inventory](const std::string& wantedKeyOrName) {
        const std::string wanted = toLowerNorwegian(trimCopy(wantedKeyOrName));
        const std::string canonicalId = getItemId(getItem(wantedKeyOrName));
        return std::find_if(inventory.begin(), inventory.end(),
            [&wanted, &canonicalId](const std::shared_ptr<item>& i) {
                if (!i) return false;
                return getItemId(*i) == wanted ||
                       getItemId(*i) == canonicalId ||
                       toLowerNorwegian(i->name) == wanted;
            });
    };

    const std::string resolvedName = p.name.empty() ? "du" : p.name;

    while (currentNode != -1 && static_cast<size_t>(currentNode) < foundNPC->dialogueTree.size()) {
        auto& node = foundNPC->dialogueTree[currentNode];
        printNpcDialogue(foundNPC->name, node.npcText, p.name);

        std::vector<dialogueOption*> visible;
        for (auto& opt : node.options) {
            if (opt.requiresState != -1 && opt.requiresState != foundNPC->questState) continue;
            if (!opt.requiresItem.empty() && findInInventory(opt.requiresItem) == inventory.end()) continue;
            if (opt.requiresVest && !p.wearsPatagoniaVest()) continue;
            if (opt.forbidsVest && p.wearsPatagoniaVest()) continue;
            if (!opt.requiresFlag.empty() && !p.hasFlag(opt.requiresFlag)) continue;
            if (!opt.forbidsFlag.empty() && p.hasFlag(opt.forbidsFlag)) continue;
            visible.push_back(&opt);
        }

        if (visible.empty()) {
            break;
        }

        for (size_t i = 0; i < visible.size(); ++i) {
            std::string optText = visible[i]->playerText;
            size_t pos = 0;
            while ((pos = optText.find("{name}", pos)) != std::string::npos) {
                optText.replace(pos, 6, resolvedName);
                pos += resolvedName.size();
            }
            std::cout << (i + 1) << ". " << optText << "\n";
        }

        int choice = 0;
        {
            ScopedQuickNumbers qn(1, static_cast<int>(visible.size()));
            if (!promptInt("\nDitt svar (tall): > ", choice, "Skriv inn et gyldig tall.")) {
                return;
            }
        }

        if (choice > 0 && static_cast<size_t>(choice) <= visible.size()) {
            dialogueOption& chosenOption = *visible[choice - 1];

            if (chosenOption.setsState != -1) {
                foundNPC->questState = chosenOption.setsState;
            }

            const std::string unlockPrefix = "unlock_door:";
            for (const auto& flag : chosenOption.setsFlags) {
                p.setFlag(flag);

                if (flag.rfind(unlockPrefix, 0) == 0) {
                    const std::string targetDoorId = flag.substr(unlockPrefix.size());
                    for (auto& [dir, ex] : currentRoom->exits) {
                        if (ex.door && ex.door->id == targetDoorId) {
                            ex.hidden = false;
                            if (ex.door->isLocked) {
                                ex.door->isLocked = false;
                                ex.door->isOpen = true;
                            }
                        }
                    }
                }
            }

            if (chosenOption.triggersRespec) {
                p.respec();
            }

            if (chosenOption.opensShop && foundNPC->isMerchant) {
                if (chosenOption.nextNodeIndex >= 0 &&
                    static_cast<size_t>(chosenOption.nextNodeIndex) < foundNPC->dialogueTree.size()) {
                    printNpcDialogue(foundNPC->name,
                                      foundNPC->dialogueTree[chosenOption.nextNodeIndex].npcText,
                                      p.name);
                }
                handleShop(*foundNPC, p, inventory);
                break;
            }

            if (!chosenOption.takesItem.empty()) {
                auto it = findInInventory(chosenOption.takesItem);
                if (it != inventory.end()) {
                    std::cout << "\n[Du ga fra deg: " << (*it)->name << "]\n";
                    inventory.erase(it);
                }
            }

            if (!chosenOption.giveItemName.empty() && !chosenOption.itemGiven) {
                item reward = getItem(chosenOption.giveItemName);
                inventory.push_back(std::make_shared<item>(reward));
                std::cout << "\n[Du mottok: " << reward.name << "!]\n";
                chosenOption.itemGiven = true;
            }

            if (chosenOption.setsState != -1) {
                foundNPC->questState = chosenOption.setsState;
            }

            if (chosenOption.xpReward > 0) {
                std::cout << "\n[OPPDRAG FULLFØRT] Du mottok " << chosenOption.xpReward << " XP!\n";
                p.gainXp(chosenOption.xpReward);
                chosenOption.xpReward = 0;
            }

            if (!chosenOption.spawnMonsterName.empty()) {
                monsterManual manual;
                currentRoom->occupant = manual.getMonsterBlueprint(
                    chosenOption.spawnMonsterLevel,
                    chosenOption.spawnMonsterName);
                currentRoom->npcs.clear();
                break;
            }

            if (chosenOption.removesNpc) {
                currentRoom->npcs.clear();
                break;
            }

            currentNode = chosenOption.nextNodeIndex;
        } else {
            std::cout << "Ugyldig valg.\n";
        }
    }
}
