#include "Interactable.h"
#include "Room.h"
#include "Player.h"
#include "Item.h"
#include "Utils.h"
#include "Monster.h"
#include "Localization.h"
#include "Terminal.h"
#include <algorithm>
#include <iostream>

namespace {
    void applyDoorUnlocks(Room& room, const std::vector<std::string>& flags) {
        const std::string prefix = "unlock_door:";
        for (const auto& f : flags) {
            if (f == "unlock_door") {
                for (auto& [dir, ex] : room.exits) {
                    ex.hidden = false;
                    if (ex.door && ex.door->isLocked) {
                        ex.door->isLocked = false;
                        ex.door->isOpen = true;
                    }
                }
            } else if (f.rfind(prefix, 0) == 0) {
                const std::string targetDoorId = f.substr(prefix.size());
                for (auto& [dir, ex] : room.exits) {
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
    }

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

    std::string resolveTargetItemId(const std::string& keyOrName) {
        item ref = getItem(keyOrName);
        return !ref.id.empty() ? toLowerNorwegian(ref.id) : toLowerNorwegian(keyOrName);
    }

    std::vector<std::shared_ptr<item>>::iterator findInInventory(
        std::vector<std::shared_ptr<item>>& inventory, const std::string& name) {
        const std::string wantedId = resolveTargetItemId(name);
        const std::string wantedRaw = toLowerNorwegian(name);
        return std::find_if(inventory.begin(), inventory.end(), [&](const std::shared_ptr<item>& i) {
            return i && (getItemId(*i) == wantedId || toLowerNorwegian(i->name) == wantedRaw);
        });
    }

    const InteractSolution* pickSolution(const Interactable& it, const std::string& lowerInput, std::vector<std::shared_ptr<item>>& inventory, const player& p) {
        for (const auto& s : it.solutions) {
            if (!s.requiresFlag.empty() && !p.hasFlag(s.requiresFlag)) continue; // <-- NY SJEKK
            if (s.maxItemCount > 0 && !s.giveItem.empty()) {
                const std::string wantedId = resolveTargetItemId(s.giveItem);
                const std::string wantedRaw = toLowerNorwegian(s.giveItem);
                int count = static_cast<int>(std::count_if(inventory.begin(), inventory.end(), [&](const std::shared_ptr<item>& i) {
                    return i && (getItemId(*i) == wantedId || toLowerNorwegian(i->name) == wantedRaw);
                }));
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
        if (it.id == "u3_poster_u4_door") {
            term::showImageSplash(
                "assets/u4_door.png", // <-- Bytt til nøyaktig filnavn på bildet ditt i assets/
                Loc::str("ui.u4_splash.caption", "U3 // BAK DEN GAMLE 1988-PLAKATEN"),
                Loc::str("ui.u4_splash.prompt", "Trykk ENTER eller SPACE for å fortsette...")
            );
        }
        for (const auto& spellName : it.teachesSpells) {
            p.knownSpells.insert(spellName);
        }
        for (const auto& f : it.setsFlags) p.setFlag(f);
        applySolvedState(room, p);

        if (!it.solvedText.empty()) std::cout << "\n" << colorizeBrackets(it.solvedText) << "\n";
        for (const auto& name : it.rewardItems) {
            if (it.rewardsToInventory) {
                inventory.push_back(std::make_shared<item>(getItem(name)));
            } else {
                room.items.push_back(getItem(name));
            }
        }
        if (!it.rewardText.empty()) std::cout << colorizeBrackets(it.rewardText) << "\n";
        if (it.rewardXp > 0) p.gainXp(it.rewardXp);

        if (!it.spawnMonsterName.empty() && room.occupant == nullptr) {
            monsterManual manual;
            room.occupant = manual.getMonsterBlueprint(it.spawnMonsterLevel, it.spawnMonsterName);
        }

        applyDoorUnlocks(room, it.setsFlags);
    }

    void runInteractable(player& p, Room& room, const Interactable& it, std::vector<std::shared_ptr<item>>& inventory, const std::string& lowerInput) {
        if (!it.requiresFlag.empty() && !p.hasFlag(it.requiresFlag)) {
            std::cout << (it.lockedText.empty()
                ? Loc::str("ui.interact.locked_default", "Du kan ikke bruke denne enda.")
                : it.lockedText) << "\n";
            return;
        }
        if (p.hasFlag(it.solvedFlagName())) {
            std::cout << (it.alreadySolvedText.empty()
                ? Loc::str("ui.interact.already_solved_default", "Det er ikke mer å gjøre her.")
                : it.alreadySolvedText) << "\n";
            return;
        }

        const InteractSolution* sol = pickSolution(it, lowerInput, inventory, p);
        if (!sol) {
            std::cout << (it.noSolutionText.empty()
                ? Loc::str("ui.interact.no_solution_default", "Du vet ikke helt hvordan du skal gripe dette an.")
                : it.noSolutionText) << "\n";
            return;
        }

        const bool hasCheck = !sol->stat.empty() && sol->dc > 0;
        int d20 = 0;
        int mod = 0;
        int roll = 0;
        if (hasCheck) {
            d20 = rollDice(20);
            mod = statModifier(p, sol->stat);
            roll = d20 + mod;
        }

        if (!sol->startText.empty()) std::cout << "\n" << fillTokens(sol->startText, roll, sol->dc) << "\n";

        if (hasCheck) {
            std::string statUpper = sol->stat;
            std::transform(statUpper.begin(), statUpper.end(), statUpper.begin(), ::toupper);
            std::string rollLabel = Loc::fmt("ui.interact.skill_check",
                "Ferdighetssjekk ({stat})", {{"stat", statUpper}});
            animateDiceRoll(rollLabel, 20, d20, mod, sol->dc);
        }

        if (hasCheck && roll < sol->dc) {
            if (!sol->failText.empty()) std::cout << fillTokens(sol->failText, roll, sol->dc) << "\n";
            if (sol->failDamage > 0) p.playerHP = std::max(1, p.playerHP - sol->failDamage);

            if (!sol->failSpawnMonsterName.empty()) {
                if (room.occupant == nullptr) {
                    monsterManual manual;
                    room.occupant = manual.getMonsterBlueprint(sol->failSpawnMonsterLevel, sol->failSpawnMonsterName);
                } else {
                    std::cout << Loc::fmt("ui.interact.monster_blocks",
                        "({monster} sperrer fortsatt veien!)",
                        {{"monster", room.occupant->name}}) << "\n";
                }
            }
            return;
        }

        if (sol->consumesItem) {
            auto itemIt = findInInventory(inventory, sol->requiresItem);
            if (itemIt != inventory.end()) inventory.erase(itemIt);
        }
        if (!sol->successText.empty()) {
            std::string formatted = colorizeBrackets(sol->successText);
            if (!it.spawnMonsterName.empty()) {
                std::cout << ui::YELLOW << formatted << ui::RESET << "\n";
            } else {
                std::cout << formatted << "\n";
            }
        }

        if (sol->costKB > 0) {
            if (p.dataBalanceKB < sol->costKB) {
                std::cout << ui::RED << Loc::fmt("ui.interact.insufficient_bandwidth",
                    "Du har ikke nok båndbredde. Du mangler {missing}.",
                    {{"missing", formatDataCurrency(sol->costKB - p.dataBalanceKB)}})
                    << "\n" << ui::RESET;
                return;
            }
            p.dataBalanceKB -= sol->costKB;
            std::cout << ui::GRAY << "(-" << formatDataCurrency(sol->costKB) << ")" << ui::RESET << "\n";
        } else if (sol->costKB < 0) {
            long long gain = -sol->costKB;
            p.dataBalanceKB += gain;
            std::cout << ui::GREEN << Loc::fmt("ui.interact.bandwidth_gained",
                "(+{amount} båndbredde mottatt!)",
                {{"amount", formatDataCurrency(gain)}}) << "\n" << ui::RESET;
        }

        if (!sol->giveItem.empty()) {
            bool filledExistingCup = false;
            if (toLowerNorwegian(sol->giveItem) == "dobbel espresso" && !room.liquidSource.empty()) {
                for (auto& invItem : inventory) {
                    if (invItem && getItemId(*invItem) == "item_coffee_mug" && !invItem->isFilled) {
                        fillContainer(*invItem, room.liquidSource);
                        std::string msg = room.fillText.empty()
                            ? Loc::str("ui.items.filled_default", "Du fyller {item}.")
                            : room.fillText;
                        replaceAll(msg, "{item}", invItem->name);
                        std::cout << msg << "\n";
                        filledExistingCup = true;
                        break;
                    }
                }
            }

            if (!filledExistingCup) {
                if (toLowerNorwegian(sol->giveItem) == "dobbel espresso") {
                    size_t maxEspresso = p.hasFlag("hse_cup_waiver") ? 3 : 2;
                    size_t currentEspresso = std::count_if(inventory.begin(), inventory.end(), [](const auto& it) {
                        return it && getItemId(*it) == "item_double_espresso";
                    });
                    if (currentEspresso >= maxEspresso) {
                        std::cout << ui::YELLOW << Loc::fmt("ui.items.max_double_espresso",
                            "Du har allerede {max} løse doble espressoer balansert mellom fingrene. HMS-reglementet nekter deg å bære flere uten søl!",
                            {{"max", std::to_string(maxEspresso)}}) << "\n" << ui::RESET;
                        return;
                    }
                }

                item spawned = getItem(sol->giveItem);
                inventory.push_back(std::make_shared<item>(spawned));
                std::cout << Loc::fmt(sol->costKB > 0 ? "ui.interact.vending_got" : "ui.interact.received_item",
                    sol->costKB > 0 ? "[AUTOMAT] Du fikk: {item}" : "[MOTTATT] Du fikk: {item}",
                    {{"item", spawned.name}}) << "\n";
            }
        }

        for (const auto& f : sol->setsFlags) {
            p.setFlag(f);
        }
        applyDoorUnlocks(room, sol->setsFlags);

        markSolved(p, room, it, inventory);
    }
}

void applySolvedState(Room& room, const player& p) {
    for (const auto& it : room.interactables) {
        if (!p.hasFlag(it.solvedFlagName())) continue;
        for (const auto& change : it.sceneryAfter) {
            for (const auto& alias : change.aliases) {
                room.scenery[toLowerNorwegian(alias)] = change.text;
            }
        }
        applyDoorUnlocks(room, it.setsFlags);
    }

    if (room.id == "open_office_four") {
        // 1. Lagringsmedier (.type = "lore") på skrivebordet
        if (p.hasFlag("read_prod_backup_2019")) {
            std::string usbDesc = Loc::str("ui.desk.usb_on_desk",
                "En Kingston DataTraveler 4GB merket 'PROD BACKUP 2019' ligger ved siden av tastaturet. Innholdet er kopiert til arkivet.");
            room.scenery["minnepinne"] = usbDesc;
            room.scenery["usb"] = usbDesc;
            room.scenery["usb stick"] = usbDesc;
        }
        if (p.hasFlag("read_floppy_1999")) {
            std::string floppyDesc = Loc::str("ui.desk.floppy_on_desk",
                "En slitt 3.5\" diskett med håndskrevet etikett 'PRIVAT - IKKE SLETT' ligger oppå kabinettet.");
            room.scenery["diskett"] = floppyDesc;
            room.scenery["floppy"] = floppyDesc;
            room.scenery["floppy disk"] = floppyDesc;
        }

        // 2. Bokhyllen over pulten (.type = "book")
        static const std::vector<std::pair<std::string, std::string>> shelfBooks = {
            { "read_synergy_manifest",       "Synergiens Manifest (v4.2)" },
            { "read_mimir_audit",            "Mimir Sikkerhetsrevisjon (1999)" },
            { "read_postmortem_2016",        "Post-Mortem Rapport #404 (2016)" },
            { "read_hms_u3",                 "HMS-instruks for U3 (1988)" },
            { "read_manager_diary",          "Notater fra en mellomleder" },
            { "read_sindre_hr_file",         "HR-notat #09-412: Sindre (2009)" },
            { "read_bobby_tables_log",       "DB-Incident #2007-11 (Bobby Tables)" },
            { "read_hms_circular",           "HMS-rundskriv #14: Kaffe og automater" },
            { "read_vending_servicelog",     "Vedlikeholdslogg: Vareautomat #2" },
            { "read_endless_standup_log",    "Protokoll: Daglig Standup #1 402" },
            { "read_board_minutes_2025",     "Styreprotokoll: Geiranger (2025)" },
            { "read_consultant_report_2026", "McKinsley: Prosjekt Optimal Fremtid" },
            { "read_mimir_v7_changelog",     "Mimir Kernel Endringslogg (1999–2026)" }
        };

        std::vector<std::string> storedTitles;
        for (const auto& [flag, fallbackTitle] : shelfBooks) {
            if (p.hasFlag(flag)) {
                storedTitles.push_back(Loc::str("lore_books." + flag + ".header", fallbackTitle));
            }
        }

        if (!storedTitles.empty()) {
            std::string desc = Loc::str("ui.desk.bookshelf_header",
                "En liten stålhylle over arbeidsstasjonen din. Her har du arkivert:") + "\n";
            for (const auto& title : storedTitles) {
                desc += "  * " + title + "\n";
            }
            desc.pop_back();

            room.scenery["bokhylle"] = desc;
            room.scenery["hylle"] = desc;
            room.scenery["bookshelf"] = desc;
            room.scenery["shelf"] = desc;
        }
    }
}

bool tryInteract(player& p, Room& room, std::vector<std::shared_ptr<item>>& inventory, const std::string& lowerInput, InteractMode mode) {
    if (room.interactables.empty()) return false;

    const std::string firstWord = lowerInput.substr(0, lowerInput.find(' '));
    if (isLookVerb(firstWord)) return false;

    for (const auto& it : room.interactables) {
        if (!it.requiresFlag.empty() && !p.hasFlag(it.requiresFlag) && it.lockedText.empty()) {
            continue;
        }
        if (!containsAny(lowerInput, it.nouns) && !equalsAny(lowerInput, it.commands)) continue;
        if (mode == InteractMode::ExplicitVerbsOnly && !hasExplicitSolution(it, lowerInput, inventory)) continue;

        runInteractable(p, room, it, inventory, lowerInput);
        return true;
    }
    return false;
}
