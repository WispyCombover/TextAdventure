#include "Interactable.h"
#include "Room.h"
#include "Player.h"
#include "Item.h"
#include "Utils.h"
#include "Monster.h"
#include <algorithm>
#include <iostream>

namespace {
    bool containsAny(const std::string& text, const std::vector<std::string>& words) {
        return std::any_of(words.begin(), words.end(), [&text](const std::string& w) {
            return !w.empty() && text.find(toLowerNorwegian(w)) != std::string::npos;
        });
    }

    bool equalsAny(const std::string& text, const std::vector<std::string>& words) {
        return std::any_of(words.begin(), words.end(), [&text](const std::string& w) {
            return toLowerNorwegian(w) == text;
        });
    }

    bool isLookVerb(const std::string& word) {
        return word == "undersøk" || word == "inspiser" || word == "se" ||
               word == "look" || word == "examine" || word == "inspect";
    }

    int statModifier(const player& p, const std::string& stat) {
        const std::string s = toLowerNorwegian(stat);
        if (s == "str") return p.getModifier(p.str);
        if (s == "dex") return p.getModifier(p.dex);
        if (s == "con") return p.getModifier(p.con);
        if (s == "int" || s == "intel") return p.getModifier(p.intel);
        return 0;
    }

    void replaceAll(std::string& text, const std::string& from, const std::string& to) {
        size_t pos = 0;
        while ((pos = text.find(from, pos)) != std::string::npos) {
            text.replace(pos, from.size(), to);
            pos += to.size();
        }
    }

    std::string fillTokens(std::string text, int roll, int dc) {
        replaceAll(text, "{roll}", std::to_string(roll));
        replaceAll(text, "{dc}", std::to_string(dc));
        return text;
    }

    std::vector<std::shared_ptr<item>>::iterator findInInventory(std::vector<std::shared_ptr<item>>& inventory, const std::string& name) {
        const std::string wanted = toLowerNorwegian(name);
        return std::find_if(inventory.begin(), inventory.end(), [&wanted](const std::shared_ptr<item>& i) {
            return toLowerNorwegian(i->name) == wanted;
        });
    }

    const InteractSolution* pickSolution(const Interactable& it, const std::string& lowerInput, std::vector<std::shared_ptr<item>>& inventory) {
        for (const auto& s : it.solutions) {
            if (s.maxItemCount > 0 && !s.giveItem.empty()) {
                const std::string wanted = toLowerNorwegian(s.giveItem);
                int count = std::count_if(inventory.begin(), inventory.end(), [&wanted](const std::shared_ptr<item>& i) {
                    return toLowerNorwegian(i->name) == wanted;
                });
                if (count >= s.maxItemCount) continue;
            }
            if (!s.verbs.empty() && !containsAny(lowerInput, s.verbs)) continue;
            if (!s.requiresItem.empty() && findInInventory(inventory, s.requiresItem) == inventory.end()) continue;
            if (!s.forbidsItem.empty() && findInInventory(inventory, s.forbidsItem) != inventory.end()) continue;
            return &s;
        }
        return nullptr;
    }

    bool hasExplicitSolution(const Interactable& it, const std::string& lowerInput, std::vector<std::shared_ptr<item>>& inventory) {
        for (const auto& s : it.solutions) {
            if (s.verbs.empty() || !containsAny(lowerInput, s.verbs)) continue;
            if (!s.requiresItem.empty() && findInInventory(inventory, s.requiresItem) == inventory.end()) continue;
            return true;
        }
        return false;
    }

    void markSolved(player& p, Room& room, const Interactable& it, std::vector<std::shared_ptr<item>>& inventory) {
        if (!it.repeatable) {
            p.setFlag(it.solvedFlagName());
        }
        for (const auto& f : it.setsFlags) p.setFlag(f);
        applySolvedState(room, p);

        if (!it.solvedText.empty()) std::cout << "\n" << it.solvedText << "\n";
        for (const auto& name : it.rewardItems) {
            if (it.rewardsToInventory) {
                inventory.push_back(std::make_shared<item>(getItem(name)));
            } else {
                room.items.push_back(getItem(name));
            }
        }
        if (!it.rewardText.empty()) std::cout << it.rewardText << "\n";
        if (it.rewardXp > 0) p.gainXp(it.rewardXp);

        if (!it.spawnMonsterName.empty() && room.occupant == nullptr) {
            monsterManual manual;
            room.occupant = manual.getMonsterBlueprint(it.spawnMonsterLevel, it.spawnMonsterName);
        }

        if (std::find(it.setsFlags.begin(), it.setsFlags.end(), "unlock_door") != it.setsFlags.end()) {
            for (auto& [dir, ex] : room.exits) {
                ex.hidden = false;
                if (ex.door && ex.door->isLocked) {
                    ex.door->isLocked = false;
                    ex.door->isOpen = true;
                }
            }
        }
    }


    void runInteractable(player& p, Room& room, const Interactable& it, std::vector<std::shared_ptr<item>>& inventory, const std::string& lowerInput) {
        if (p.hasFlag(it.solvedFlagName())) {
            std::cout << (it.alreadySolvedText.empty() ? "Det er ikke mer å gjøre her.\n" : it.alreadySolvedText + "\n");
            return;
        }

        const InteractSolution* sol = pickSolution(it, lowerInput, inventory);
        if (!sol) {
            std::cout << (it.noSolutionText.empty() ? "Du vet ikke helt hvordan du skal gripe dette an.\n" : it.noSolutionText + "\n");
            return;
        }

        const bool hasCheck = !sol->stat.empty() && sol->dc > 0;
        int roll = 0;
        if (hasCheck) roll = rollDice(20) + statModifier(p, sol->stat);

        if (!sol->startText.empty()) std::cout << "\n" << fillTokens(sol->startText, roll, sol->dc) << "\n";

        if (hasCheck && roll < sol->dc) {
            if (!sol->failText.empty()) std::cout << fillTokens(sol->failText, roll, sol->dc) << "\n";
            if (sol->failDamage > 0) p.playerHP = std::max(1, p.playerHP - sol->failDamage);

            if (!sol->failSpawnMonsterName.empty()) {
                if (room.occupant == nullptr) {
                    monsterManual manual;
                    room.occupant = manual.getMonsterBlueprint(sol->failSpawnMonsterLevel, sol->failSpawnMonsterName);
                } else {
                    std::cout << "(" << room.occupant->name << " sperrer fortsatt veien!)\n";
                }

            }
            return;
        }

        if (sol->consumesItem) {
            auto itemIt = findInInventory(inventory, sol->requiresItem);
            if (itemIt != inventory.end()) inventory.erase(itemIt);
        }
        if (!sol->successText.empty()) std::cout << sol->successText << "\n";
        
        if (sol->costKB > 0) {
            if (p.dataBalanceKB < sol->costKB) {
                std::cout << ui::RED << "Du har ikke nok båndbredde. Du mangler "
                        << formatDataCurrency(sol->costKB - p.dataBalanceKB)
                        << ".\n" << ui::RESET;
                return;          // Abort – do not give the item
            }
            p.dataBalanceKB -= sol->costKB;
            std::cout << ui::GRAY << "(-" << formatDataCurrency(sol->costKB) << ")" << ui::RESET << "\n";
        }

        if (!sol->giveItem.empty()) {
            inventory.push_back(std::make_shared<item>(getItem(sol->giveItem)));
            std::cout << "[AUTOMAT] Du fikk: " << sol->giveItem << "\n";
        }

        markSolved(p, room, it, inventory);
    }
}

void applySolvedState(Room& room, const player& p) {
    for (const auto& it : room.interactables) {
        if (!p.hasFlag(it.solvedFlagName())) continue;
        for (const auto& change : it.sceneryAfter) {
            for (const auto& alias : change.aliases) room.scenery[alias] = change.text;
        }
        if (std::find(it.setsFlags.begin(), it.setsFlags.end(), "unlock_door") != it.setsFlags.end()) {
            for (auto& [dir, ex] : room.exits) {
                ex.hidden = false;
                if (ex.door && ex.door->isLocked) {
                    ex.door->isLocked = false;
                    ex.door->isOpen = true;
                }
            }
        }
    }
}

bool tryInteract(player& p, Room& room, std::vector<std::shared_ptr<item>>& inventory, const std::string& lowerInput, InteractMode mode) {
    if (room.interactables.empty()) return false;

    // "undersøk skriver" og "se skriver" skal vise vanlig scenery-tekst
    const std::string firstWord = lowerInput.substr(0, lowerInput.find(' '));
    if (isLookVerb(firstWord)) return false;

    for (const auto& it : room.interactables) {
        if (!it.requiresFlag.empty() && !p.hasFlag(it.requiresFlag)) continue;
        if (!containsAny(lowerInput, it.nouns) && !equalsAny(lowerInput, it.commands)) continue;
        if (mode == InteractMode::ExplicitVerbsOnly && !hasExplicitSolution(it, lowerInput, inventory)) continue;

        runInteractable(p, room, it, inventory, lowerInput);
        return true;
    }
    return false;
}
