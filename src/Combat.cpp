#include "Combat.h"
#include "CombatRules.h"
#include "Consumables.h"
#include "CommandHandlers.h"
#include "Utils.h"
#include "Monster.h"
#include "Spells.h"
#include "Room.h"
#include "Terminal.h"
#include "SteamIntegration.h"
#include "Localization.h"
#include "HudSync.h"
#include <iostream>
#include <algorithm>

#include "CommandHandler.h"

namespace {

struct CombatQuickbarGuard {
    CombatQuickbarGuard() {
        if (Loc::currentLanguage() == Language::English) {
            term::setQuickActions({ "attack", "cast", "item", "flee" });
        } else {
            term::setQuickActions({ "angrip", "magi", "sekk", "flykt" });
        }
    }

    ~CombatQuickbarGuard() {
        if (Loc::currentLanguage() == Language::English) {
            term::setQuickActions({ "look", "inv", "stats", "help" });
        } else {
            term::setQuickActions({ "se", "sekk", "status", "hjelp" });
        }
    }
};

} // namespace

void updateRoomAfterBossDefeat(Room* room) {
    if (!room) return;

    if (room->id == "sala_segfault") {
        room->description =
            "Møterommet ser ut til å ha krasjet midt i en kvartalspresentasjon. Stoler ligger veltet, "
            "dokumenter flyr rundt som konfetti, og prosjektoren på veggen viser en blendende blåskjerm. "
            "Midt i rommet er det nå bare en svidd flekk der den løse pekeren kortsluttet. Utgangen er tilbake gjennom DØR.";
    }
    else if (room->id == "f5_deadline_hall") {
        room->description =
            "Du står i den store, halvsirkelformede salen under den gigantiske nedtellingsklokken som fortsatt blinker "
            "'Q4 LEVERANSE: T-MINUS 00:00:01'. Midt i salen ligger restene av The Deadline Monster spredt rundt alteret "
            "av uleste e-poster, mens den tykke, glødende grønne fiberkabelen fortsetter oppover gjennom taket mot 6. etasje. "
            "Mot VEST ligger Regnskapslandskapet, mot ØST ligger Kontraktsgalleriet, og mot NORD vokter porten trappen til 6. etasje.";
    }
    else if (room->id == "f5_controlling_wing") {
        room->description =
            "Et kjølig kontorlandskap der veggene er tapetsert med lameller av utskrevne Excel-ark i skriftstørrelse 4. "
            "De tre ultrabrede skjermene midt i rommet viser nå bare en frossen 'Microsoft Excel svarer ikke'-dialog etter "
            "at regneark-lichen krasjet. Mot NORD leder en dør inn til Revisjonsarkivet, mens Regnskapslandskapet ligger mot ØST.";
    }
    else if (room->id == "f5_legal_wing") {
        room->description =
            "Et tungt, mørkt rom med bokhyller fra gulv til tak fulle av Norges Lover og EU-direktiver. Gulvet er strødd "
            "med strimlede konsulentfakturaer uten PO-nummer etter oppgjøret med fakturaspøkelset. Mot NORD ligger Arkivhvelvet "
            "bak en tung hvelvdør, mens Kontraktsgalleriet er tilbake mot VEST.";
    }
    else if (room->id == "f6_vision_room") {
        room->description =
            "Et mørklagt auditorium der en gigantisk 8K-projektor lyser opp veggen med lysbilde 412 av 900. "
            "Rundt talerstolen ligger hundrevis av krøllete PowerPoint-lysbilder strødd utover gulvet etter at revisoren "
            "forsvant i en sky av manglende dokumentasjon. Utgangen er tilbake mot SØR.";
    }
    else if (room->id == "f7_process_hall") {
        room->description =
            "En blendende hvit sal der de selvskrivende ISO-9001-flytskjemaene på veggene har frosset i en uendelig feilmelding. "
            "Passasjen forbi den blinkende overvåkingskonsollen mot NORD står nå åpen inn mot Legacy-broen. "
            "Glassatriet ligger tilbake mot ØST.";
    }
    else if (room->id == "f7_mimir_core_sanctum") {
        room->description =
            "Du står i den katedralhøye kjernesalen under kuppeltaket av mørkt glass. Midt i rommet roterer MIMIR CORE v7.0 "
            "nå rolig og lavmælt i sikker hvilemodus, mens tusenvis av holografiske møteinnkallelser har sluknet. "
            "Bak kjernen mot NORD står døren åpen ut mot Utrullingsterrassen. Kjerneslusen er tilbake mot SØR.";
        room->safeZone = true;
    }
}

static void onMonsterDefeated(monster* m, player& p, Room* currentRoom) {
    if(m->isUniqueBoss) {
        steam::unlockAchievement("boss_" + toLowerNorwegian(m->name));
    }
    p.gainXp(m->xpReward);

    // Oppdater rombeskrivelsen dersom bossen var en fast del av rommet
    updateRoomAfterBossDefeat(currentRoom);

    //MONEY MONEY MONEY (kB)
    if (m->maxDataReward > 0) {
        long long droppedKB = rollRange(m->minDataReward, m->maxDataReward);

        if (droppedKB > 0) {
            p.dataBalanceKB += droppedKB;
            std::cout << "[LOOT] Du høstet " << formatDataCurrency(droppedKB) << " fra restene av " << m->name << "!\n";
        }
    }

    //ITEM DROPS
    for (const auto& entry : m->lootTable) {
        if (rollDice(100) <= entry.dropChancePercent) {
            currentRoom->items.push_back(entry.dropItem);
            std::cout << "[LOOT] " << m->name << " mistet: " << entry.dropItem.name << "!\n";
        }
    }

    currentRoom->occupant = nullptr;
}

static void applyItemDot(std::vector<DotEffect>& targetDots, const item& weapon, const std::string& targetName) {
    if (weapon.dotTurns <= 0 || weapon.dotName.empty()) return;

    for (auto& d : targetDots) {
        if (d.name == weapon.dotName) {
            d.turnsRemaining = std::max(d.turnsRemaining, weapon.dotTurns);
            std::cout << ui::YELLOW << "[DoT] " << targetName << " er fortsatt [" << weapon.dotName
                      << "] (" << d.turnsRemaining << " runder)!\n" << ui::RESET;
            return;
        }
    }

    targetDots.push_back({
        weapon.dotName,
        weapon.dotTurns,
        weapon.dotDiceCount,
        weapon.dotDiceSides,
        weapon.dotDamageType
    });
    std::cout << ui::YELLOW << "[DoT] " << targetName << " er nå [" << weapon.dotName
              << "] (" << weapon.dotDiceCount << "d" << weapon.dotDiceSides << " "
              << weapon.dotDamageType << " i " << weapon.dotTurns << " runder)!\n" << ui::RESET;
}


//Har spilleren noen consumables?
static bool hasDrinkable(const std::vector<std::shared_ptr<item>>& inventory) {
    return std::any_of(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        return i->type == "consumable" || (i->name == "kaffekopp" && i->isFilled);
    });
}

// Har spilleren et våpen som kan lades + ammunisjon i sekken?
static bool canReload(const std::vector<std::shared_ptr<item>>& inventory) {
    bool hasReloadableWeapon = std::any_of(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        return i->maxAmmo > 0 && i->ammo < i->maxAmmo;
    });
    bool hasAmmoBox = std::any_of(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        return toLowerNorwegian(i->name) == "eske med stifter";
    });
    return hasReloadableWeapon && hasAmmoBox;
}

static void printTacticalSummary(
    const player& p,
    const monster& m,
    const Room& room,
    const std::vector<DotEffect>& monsterDots,
    int monsterDazzledTurns,
    int monsterDemoralizedTurns
) {
    std::vector<std::string> notes;

    // 1. Vurder monsterets tilstand (Bloodied / Kritisk)
    if (m.hp > 0) {
        if (m.hp <= m.maxHp / 4) {
            notes.push_back(m.name + " er kritisk skadet");
        } else if (m.hp <= m.maxHp / 2) {
            notes.push_back(m.name + " er blodig (<50% HP)");
        }
    }

    // 2. Vurder spillerens helsetilstand
    if (p.playerHP <= p.playerMaxHP / 4) {
        notes.push_back("du er kritisk skadet (" + std::to_string(p.playerHP) + "/" + std::to_string(p.playerMaxHP) + " HP)");
    }

    // 3. Sjekk om spilleren eller monsteret har overtaket (buffs/debuffs)
    bool playerHasAdvantage = !monsterDots.empty()
                           || monsterDazzledTurns > 0
                           || monsterDemoralizedTurns > 0
                           || p.attackFromEffects() > 0
                           || p.acFromEffects() > 0;

    bool playerDisadvantaged = p.attackFromEffects() < 0
                            || p.acFromEffects() < 0
                            || !p.activeDots.empty();

    if (playerHasAdvantage && !playerDisadvantaged) {
        notes.push_back("du har overtaket");
    } else if (playerDisadvantaged && !playerHasAdvantage) {
        notes.push_back("du er på defensiven");
    }

    // 4. Sjekk feller på gulvet (hazards)
    if (!room.hazards.empty()) {
        notes.push_back("gulvet er farlig (" + room.hazards.front().name + ")");
    }

    // 5. Sjekk om monsterets spesialangrep er klart neste runde
    if (m.specialMove.has_value() && m.specialMove->currentCooldown <= 0) {
        notes.push_back(m.name + " lader opp et spesialangrep!");
    }

    // 6. Bestiarium-data (hvis monsteret er beseiret/analysert fra før)
    if (p.defeatedMonsters.count(m.name) && !m.weaknesses.empty()) {
        std::string weakStr = "svakheter: ";
        for (size_t i = 0; i < m.weaknesses.size(); ++i) {
            weakStr += m.weaknesses[i];
            if (i + 1 < m.weaknesses.size()) weakStr += ", ";
        }
        notes.push_back(weakStr);
    }

    // 7. Oppdaget trigger-frase (kun hvis ikke allerede utløst i denne kampen)
    if (p.discoveredTriggers.count(m.name) && m.phraseTrigger.has_value() && !m.phraseTrigger->triggered) {
        notes.push_back("trigger: \"" + m.phraseTrigger->phrase + "\"");
    }

    // Skriv ut oppsummeringen hvis det er noe relevant å melde
    if (!notes.empty()) {
        std::cout << ui::CYAN << "[TAKTISK OVERSIKT]: " << ui::RESET;
        for (size_t i = 0; i < notes.size(); ++i) {
            std::string entry = notes[i];
            if (i == 0 && !entry.empty()) {
                entry[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(entry[0])));
            }
            std::cout << entry << (i + 1 < notes.size() ? " | " : "\n");
        }
    }
}

bool handleCombat(player& p, Room*& currentRoom, std::vector<std::shared_ptr<item>>& inventory) {
    syncHud(p, currentRoom, inventory);
    CombatQuickbarGuard quickbarGuard;
    p.clearFlag("combat_timestop_1"); p.clearFlag("combat_timestop_2");
    monster* m = currentRoom->occupant.get();
    if (!m) return true; //Ingen monstre her, spillet fortsetter

    std::cout << "\n!!! SKREKK OG GRU !!!\n";
    std::cout << "Du møter på en " <<m->name <<"!\n";
    std::cout << m->description <<" (HP: " << m->hp << "/" << m->maxHp << ")\n";
    std::cout << "---------------------------------------\n";
    p.seenMonsters.insert(m->name);
    if (p.defeatedMonsters.count(m->name) && !m->fieldNote.empty()) {
        std::cout << ui::MAGENTA << "[FELTNOTAT]: " << ui::RESET << m->fieldNote << "\n";
    }

    std::vector<DotEffect> monsterDots;

    int monsterDazzledTurns = 0;
    int monsterDemoralizedTurns = 0;
    const int baseMonsterAttackDamage = m->attackDamage;


    while (m->hp > 0 && p.playerHP > 0) {
        bool monsterStunnedThisTurn = false;
        if (p.hasFlag("combat_timestop_2")) {
            p.clearFlag("combat_timestop_2");
            p.setFlag("combat_timestop_1");
            monsterStunnedThisTurn = true;
        } else if (p.hasFlag("combat_timestop_1")) {
            p.clearFlag("combat_timestop_1");
            monsterStunnedThisTurn = true;
        }

        std::string prompt = "\nHva gjør du? [angrip / flykt / kast <gjenstand> ";
        if (hasDrinkable(inventory)) prompt += " / drikk <gjenstand>";
        if (canReload(inventory)) prompt += " / lad";
        if (hasSpellbook(inventory)) prompt += " / cast <formel> / bok";
        prompt += "]\n> ";
        std::cout << prompt;

        std::string combatInput;
        //std::getline(std::cin, combatInput);
        term::readLine(combatInput);
        combatInput = toLowerNorwegian(combatInput);

        // TRIGGER-PHRASES
        if (m->phraseTrigger.has_value() && !m->phraseTrigger->triggered &&
            !m->phraseTrigger->phrase.empty() && 
            combatInput.find(m->phraseTrigger->phrase) != std::string::npos) {

            PhraseTrigger& trig = *m->phraseTrigger;
            trig.triggered = true;
            p.discoveredTriggers.insert(m->name);

            std::cout << "\n" << ui::YELLOW << ui::BOLD
                              << "========================================================\n"
                              << "   [!] KRITISK INNSIKT // ANOMALI MANIPULERT [!]\n"
                              << "========================================================"
                              << ui::RESET << "\n";
            if (!trig.asciiArt.empty()) {
                std::cout << ui::CYAN << trig.asciiArt << ui::RESET << "\n";
            }

            std::cout << ui::MAGENTA << ui::BOLD << trig.message << ui::RESET << "\n";

            if (!trig.mimirComment.empty()) {
                std::cout << "\n" << ui::GRAY << "[MIMIR]: '" << trig.mimirComment << "'" << ui::RESET << "\n";
            }

            if (trig.xpBonus > 0) {
                p.gainXp(trig.xpBonus);
            }

            m->attackDamage = std::max(0, m->attackDamage + trig.damageMod);
            m->monsterAC = std::max(0, m->monsterAC + trig.acMod);

            if (!trig.addedWeakness.empty()) {
                m->weaknesses.push_back(trig.addedWeakness);
            }

            if (trig.effect == TriggerEffect::Stunned) {
                monsterStunnedThisTurn = true;
            } else if (trig.effect == TriggerEffect::SelfDestruct) {
                m->hp = 0;
                p.defeatedMonsters.insert(m->name);
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }
        } else if (combatInput.rfind("si ", 0) == 0) {
            std::cout << ui::GRAY << "[MIMIR]: " << ui::RESET << "'Ord har makt på dette kontoret, men akkurat de ordene hadde null effekt.'\n";
        }
                // THROWABLES
        else if (combatInput == "kast" || combatInput.rfind("kast ", 0) == 0) {
            std::string itemName = (combatInput.size() > 5) ? trimCopy(combatInput.substr(5)) : "";
            if (itemName.empty()) {
                std::cout << "\nHva vil du kaste? (Bruk: 'kast <gjenstand>')\n";
                continue;
            }

            auto idxOpt = resolveInventoryItem(itemName, inventory, "Hva vil du kaste?");
            if (!idxOpt) {
                continue; // Ingen treff eller avbrutt -> mister ikke runden
            }

            auto it = inventory.begin() + *idxOpt;
            std::shared_ptr<item> thrownItem = *it;

            if (!thrownItem->throwable) {
                std::cout << "\nDu kan ikke kaste en " << thrownItem->name << ". Det gir ingen mening!\n";
                continue;
            }

            std::cout << "\nDu sikter og kaster din " << thrownItem->name << " hardt mot " << m->name << "!\n";

            AttackRoll toss = rollToHit(playerThrowAttackBonus(p), m->monsterAC);

            if (toss.hit) {
                if (toss.crit) std::cout << "CRITICAL HIT! Et perfekt kast!\n";

                int totalDamage = rollPlayerThrowDamage(p, *thrownItem, *m, toss.crit);

                // Meldinger ved treff
                if (!thrownItem->throwHitText.empty()) {
                    std::cout << thrownItem->throwHitText << "\n";
                } else {
                    std::cout << "Du treffer " << m->name << " med " << thrownItem->name << " for " << totalDamage << " " << thrownItem->damageType << "-skade!\n";
                }

                // Ekstra damage
                bool triggersExtra = (thrownItem->extraDiceCount > 0) && (!thrownItem->isContainer || thrownItem->isFilled);

                if (triggersExtra) {
                    if (!thrownItem->throwFilledText.empty()) {
                        std::cout << thrownItem->throwFilledText << "\n";
                    }
                    if (thrownItem->throwAcReduction > 0) {
                        m->monsterAC = std::max(0, m->monsterAC - thrownItem->throwAcReduction);
                        if (!thrownItem->throwAcReductionText.empty()) {
                            std::cout << m->name << " mister " << thrownItem->throwAcReduction << " AC! (Ny AC: " << m->monsterAC << ").\n";
                        }
                    }
                } else if (thrownItem->isContainer && !thrownItem->isFilled) {
                    if (!thrownItem->throwEmptyText.empty()) {
                        std::cout << thrownItem->throwEmptyText << "\n";
                    } else {
                        std::cout << thrownItem->name << " var tom og treffer med et tørt 'KLONK'!\n";
                    }
                }

                m->hp -= totalDamage;
                std::cout << "Totalt gjorde kastet " << totalDamage << " skade på " << m->name << ".\n";
                applyItemDot(monsterDots, *thrownItem, m->name);

            } else {
                std::cout << "\nDu bommet grovt! " << thrownItem->name << " seilte forbi monsteret.\n";

                // Hvis den eksplosive trykkbeholderen er fylt med dobbel espresso, smeller den i veggen bak monsteret!
                if (thrownItem->isExplosiveCup && thrownItem->isFilled && thrownItem->contents == "dobbel espresso") {
                    int splashDmg = std::max(1, rollPlayerThrowDamage(p, *thrownItem, *m, false) / 2);
                    m->hp -= splashDmg;
                    std::cout << "\nKABOOM!! Koppen treffer veggen rett bak " << m->name << " og detonerer likevel! Trykkbølgen gjør " << splashDmg << " skade!\n";
                }
            }

            // Blir gjenstanden ødelagt eller tømt etter kastet?
            if (p.equippedWeapon == thrownItem) {
                p.equippedWeapon = nullptr;
            }

            if (thrownItem->destroyOnThrow && rollDice(100) <= thrownItem->breakChancePercent) {
                std::cout << "\nKRAASJ! Din " << thrownItem->name << " ble ødelagt i sammenstøtet!\n";

                if (thrownItem->spawnsHazardOnThrow) {
                    currentRoom->addHazard(
                        thrownItem->hazardName,
                        thrownItem->hazardDiceCount,
                        thrownItem->hazardDiceSides,
                        thrownItem->hazardDamageType,
                        thrownItem->hazardCharges
                    );
                    std::cout << "Rester etter " << thrownItem->name << " sprer seg og danner " << thrownItem->hazardName << " på gulvet!\n";
                }
                inventory.erase(it);
            } else {
                // Gjenstanden overlevde kastet og lander på gulvet
                if (thrownItem->isContainer && thrownItem->isFilled) {
                    emptyContainer(*thrownItem);
                }
                std::cout << thrownItem->name << " landet på gulvet i rommet.\n";
                currentRoom->items.push_back(*thrownItem);
                inventory.erase(it);
            }

            if (m->hp <= 0) {
                p.defeatedMonsters.insert(m->name);
                std::cout << "Du beseiret " << m->name << " med et velrettet kast! Veien videre er klar.\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }
        }

        // DRIKKE - koster en runde, men kun dersom noe blir drukket
        else if (combatInput == "drikk" || combatInput.rfind("drikk ", 0) == 0) {
            std::string what = (combatInput.size() > 6) ? trimCopy(combatInput.substr(6)) : "";
            if (!drinkItem(p, inventory, what)) continue;
        }

        else if (combatInput == "lad" || combatInput.rfind("lad ", 0) == 0) {
            std::string what = (combatInput == "lad") ? "" : combatInput.substr(4);
            if (!handleReload(what, inventory)) continue;
        }

        else if (combatInput.rfind("utstyr ", 0) == 0 || combatInput.rfind("bruk ", 0) == 0) {
            std::string what = trimCopy(combatInput.substr(combatInput.find(' ') + 1));
            auto idxOpt = resolveInventoryItem(what, inventory, "Hva vil du utstyre?");
            if (!idxOpt) continue;

            std::shared_ptr<item> chosen = inventory[*idxOpt];
            std::string type = toLowerNorwegian(chosen->type);
            if (type == "weapon" || type == "våpen") {
                p.equippedWeapon = chosen;
                std::cout << "Du byttet våpen til: " << chosen->name << "!\n";
                // Tips: Bruk 'continue;' her hvis våpenbytte skal være gratis, eller la den gå videre hvis det koster 1 runde.
            } else {
                std::cout << "Du kan bare bytte våpen eller drikke i kamp!\n";
                continue;
            }
        }

        //SPELLCASTING
        else if (combatInput == "cast" || combatInput.rfind("cast ", 0) == 0) {
            if (combatInput == "cast") {
                listSpells(p, inventory);
                continue;
            }
            castResult r = castSpell(p, combatInput.substr(5), m, currentRoom, inventory);

            if (toLowerNorwegian(combatInput.substr(5)).find("duck") != std::string::npos && r == castResult::Cast) {
                m->attackDamage = std::max(0, baseMonsterAttackDamage - 3);
                monsterDemoralizedTurns = 3;
            }

            if (!spellUsedTurn(r)) continue;   //Feil input gjør ikke at man mister runden
            
            if (r == castResult::Escaped){
                currentRoom = p.lastRoom;
                printRoomDescription(currentRoom);
                return true;
            }

            if (r == castResult::PlayerDied) {
                std::cout << "\n=== GAME OVER ===\n";
                std::cout << "Du døde av din egen trylleformel. Mimir logger deg ut, og du tør sverge på at du så ham riste på hodet.\n";
                return false;
            }
            if (m->hp <= 0) {
                p.defeatedMonsters.insert(m->name);
                std::cout << "Du beseiret " << m->name << " med magi! Veien videre er klar.\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }
        }
        else if (combatInput == "bok" || combatInput == "spellbook") {
            listSpells(p, inventory);
            continue;
        }
        else if (combatInput == "angrip" || combatInput == "slå" || combatInput == "attack") {
            // Sjekk om utstyrt våpen krever ammunisjon
            if (p.equippedWeapon != nullptr && p.equippedWeapon->maxAmmo > 0) {
                if (p.equippedWeapon->ammo <= 0) {
                    std::cout << "\n*KLIKK!* " << p.equippedWeapon->name << " er helt tom for ammunisjon! Du må bytte våpen eller bruke noe annet.\n";
                    continue; // Spilleren mister ikke runden sin på et tomt klikk
                }
                p.equippedWeapon->ammo--;
            }

            AttackRoll a = rollToHit(playerMeleeAttackBonus(p), m->monsterAC);

            //std::cout << "\nDu triller en D20 for å treffe... du fikk " << a.roll << " (+ " << a.total - a.roll << " bonus) = " << a.total << " mot AC " << m->monsterAC << ".\n";
            std::cout << "\n";
            animateDiceRoll("Angrepskast (D20)", 20, a.roll, a.total - a.roll, m->monsterAC);


            if (a.hit) {
                if (p.equippedWeapon != nullptr) {
                    if (p.equippedWeapon->isRanged) {
                        std::cout << "Du sikter og fyrer av et skudd med " << p.equippedWeapon->name << "!";
                        if (p.equippedWeapon->maxAmmo > 0) {
                            std::cout << " (" << p.equippedWeapon->ammo << "/" << p.equippedWeapon->maxAmmo << " igjen)";
                        }
                        std::cout << "\n";
                    } else {
                        std::cout << "Du angriper med din " << p.equippedWeapon->name << "!\n";
                    }
                } else {
                    std::cout << "Du har ikke valgt et våpen, og slår løs med bare knyttnevene!\n";
                }

                int damageDealt = rollPlayerMeleeDamage(p, *m, a.crit);
                m->hp -= damageDealt;
                if (a.crit) {
                    std::cout << "CRITICAL HIT! Du gjorde " << damageDealt << " skade på " << m->name << ".\n";
                } else {
                    std::cout << "Du traff! Du gjorde " << damageDealt << " skade på " << m->name << ".\n";
                }

                if (p.equippedWeapon != nullptr &&
                    toLowerNorwegian(p.equippedWeapon->extraDamageType) == "dazzling") {
                    monsterDazzledTurns = 1;
                    std::cout << ui::YELLOW << "[DAZZLING] En eksplosjon av 16,8 millioner RGB-farger blender "
                              << m->name << "! (-4 på neste angrep)\n" << ui::RESET;
                }

                else if (p.equippedWeapon != nullptr) {
                    applyItemDot(monsterDots, *p.equippedWeapon, m->name);
                }

                if (m->hp <= 0) {
                    p.defeatedMonsters.insert(m->name);
                    std::cout << "Du beseiret " << m->name << "! Veien videre er klar.\n";
                    onMonsterDefeated(m, p, currentRoom);
                    return true;
                }
            } else if (a.fumble) {
                std::cout << "FUMBLE! Du snubler i dine egne argumenter, mister balansen og skader deg selv!\n";
                p.playerHP -= 2;  //Mister 2HP på en fumble - kan revideres
                std::cout << "Du tok 2 skade. Din HP: " << p.playerHP << "/" << p.playerMaxHP << "\n";
            } else {
                std::cout << "Bom! Angrepet ditt preller av eller blir blokkert!.\n";
            }
        }
        else if (combatInput == "flykt" || combatInput == "løp" || combatInput == "røm") {
            if (p.lastRoom == nullptr) {
                std::cout << "\nDet er ingen steder å flykte! Du må kjempe!\n";
                continue;
            }

            //Sjekk om spilleren faktisk klarer å flykte. DEX-check
            AttackRoll escapeRoll = rollToHit(p.getModifier(p.dex), m->dc);
            //std::cout << "\nDu prøver å rømme (triller " << escapeRoll.roll
                      //<< " + " << p.getModifier(p.dex) << " DEX = " << escapeRoll.total << " mot DC " << m->dc << ")...\n";
            std::cout << "\n";
            animateDiceRoll("Fluktforsøk (DEX)", 20, escapeRoll.roll, p.getModifier(p.dex), m->dc);


                      if (escapeRoll.hit) {
                        currentRoom = p.lastRoom;
                        printRoomDescription(currentRoom, "\nDu kaster deg rundt og slipper unna uten en skramme!");
                        return true;
                      } else {
                        std::cout << ui::RED << "Du nøler et brøkdels sekund på vei ut, og " << m->name
                                  << " får inn et gratis angrep i ryggen din!" << ui::RESET << "\n";

                        AttackRoll oppAttack = rollToHit(monsterAttackBonus(*m), p.getTotalAC());
                        if (oppAttack.hit) {
                            int dmg = p.adjustIncomingDamage(rollMonsterDamage(*m, oppAttack.crit));
                            p.playerHP -= dmg;
                            if (dmg >= p.playerMaxHP / 4) {
                                term::playSound(term::SoundCue::HeavyHit); term::triggerShake(12.0f, 0.35f);
                            }
                            std::cout << ui::RED << "AU! Du tar " << dmg << " skade mens du bråsnur og flykter tappert! (HP: "
                                      << p.playerHP << "/" << p.playerMaxHP << ")" << ui::RESET << "\n";

                            if (p.playerHP <= 0) {
                                std::cout << "\n=== GAME OVER ===\n";
                                std::cout << "Du ble felt i fluktforsøket. Mimir loggfører dette som feilet 'exit-strategi'.\n";
                                return false;
                            }
                        } else {
                            std::cout << "Flaks! Klørne sneier bare laptop-sekken din idet du smetter unna!\n";
                        }

                        // TO MULIGE VARIANTER HER...
                        // 1: Spilleren kommer seg unna etter å ha tatt risken (og eventuelt litt skade)
                        currentRoom = p.lastRoom;
                        printRoomDescription(currentRoom, "\nDu snubler anpusten tilbake til forrige rom!");
                        return true;
                        
                        // 2: Spillerens flukforsøk mislyktes, så spilleren blir værende i rommet
                        // Får teste begge deler, og se hva som flyter best
                        //continue;
                      }
        }
        else {
            std::cout << "\nDu nøler, og det koster deg dyrt...\n";
        }
        if (p.playerHP <= 0) {
            std::cout << "\n=== GAME OVER ===\n";
            std::cout << "Du snublet i dine egne føtter. Mimir logger deg ut uten kommentar.\n";
            return false;
        }

        //Monsterets tur
        if (m->hp > 0) {
            //Sjekk om monsteret tråkker på caltrops
            for (auto hazIt = currentRoom->hazards.begin(); hazIt != currentRoom->hazards.end(); ) {
                int hazardDmg = 0;
                for (int i = 0; i < hazIt->damageDiceCount; ++i) {
                    hazardDmg += rollDice(hazIt->damageDiceSides);
                }
                hazardDmg = applyDamageModifiers(hazardDmg, hazIt->damageType, *m);
                m->hp -= hazardDmg;

                std::cout << "\nAU! " << m->name << " tråkker rett på " << hazIt->name << " og tar " << hazardDmg << " " << hazIt->damageType << "-skade!\n";

                hazIt->charges--;
                if (hazIt->charges <= 0) {
                    std::cout << "(" << hazIt->name << " er nå sparket utover og utgjør ingen fare lenger.)\n";
                    hazIt = currentRoom->hazards.erase(hazIt);
                } else {
                    ++hazIt;
                }

                if (m->hp <= 0) break;
            }

            //Hvis monsteret døde av å tråkke på caltrops
            if (m->hp <=0) {
                p.defeatedMonsters.insert(m->name);
                std::cout << m->name << " kollapser etter å ha tråkket på fellene på gulvet! Veien videre er klar.\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }

            // Tick Damage over Time på monsteret
            for (auto dotIt = monsterDots.begin(); dotIt != monsterDots.end(); ) {
                int dotDmg = 0;
                for (int i = 0; i < dotIt->diceCount; ++i) {
                    dotDmg += rollDice(dotIt->diceSides);
                }
                dotDmg = applyDamageModifiers(dotDmg, dotIt->damageType, *m);
                m->hp -= dotDmg;

                std::cout << ui::YELLOW << "[" << dotIt->name << "] " << m->name
                          << " tar " << dotDmg << " " << dotIt->damageType << "-skade!" << ui::RESET << "\n";

                dotIt->turnsRemaining--;
                if (dotIt->turnsRemaining <= 0) {
                    std::cout << ui::GRAY << "(" << m->name << " er ikke lenger [" << dotIt->name << "].)\n" << ui::RESET;
                    dotIt = monsterDots.erase(dotIt);
                } else {
                    ++dotIt;
                }

                if (m->hp <= 0) break;
            }

            if (m->hp <= 0) {
                p.defeatedMonsters.insert(m->name);
                std::cout << m->name << " bukker under for skadene over tid! Veien videre er klar.\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }

            
            if (monsterStunnedThisTurn) {
                std::cout << m->name << " er fortsatt helt satt ut og gjør ingenting denne runden!\n";
            } else if (p.getEffectBonus(StatusType::chrooted) > 0) {
                std::cout << m->name << " kaster seg mot veggene i chroot-fengselet og kommer ingen vei. Angrepet forsvinner ut i intet.\n";
            } else if (m->specialMove.has_value() && m->specialMove->currentCooldown <= 0) {
                
                // === BOSS SPECIAL MOVE ===
                bossAbility& move = *m->specialMove;
                std::cout << ui::MAGENTA << "[BOSS-TREKK: " << move.name << "] " << ui::RESET << move.message << "\n";

                int moveDmg = move.bonusDamage;
                for (int i = 0; i < move.damageDiceCount; ++i) {
                    moveDmg += rollDice(move.damageDiceSides);
                }

                bool saved = false;
                if (!move.saveStat.empty()) {
                    saved = rollSavingThrow(p, move.saveStat, move.saveDC);
                    if (saved) {
                        moveDmg = std::max(1, moveDmg / 2);
                        if (!move.saveSuccessText.empty()) std::cout << ui::GREEN << move.saveSuccessText << ui::RESET << "\n";
                    } else {
                        if (!move.saveFailText.empty()) std::cout << ui::RED << move.saveFailText << ui::RESET << "\n";
                    }
                }

                moveDmg = p.adjustIncomingDamage(moveDmg);
                p.playerHP -= moveDmg;
                std::cout << ui::RED << "Du tar " << moveDmg << " " << move.damageType << "-skade! Din HP: " 
                        << p.playerHP << "/" << p.playerMaxHP << ui::RESET << "\n";

                // Påfør debuff KUN hvis spilleren feilet saving throw (eller hvis trekket ikke har save)
                if (!saved && move.statusTurns > 0) {
                    p.addEffect(move.statusType, move.statusName, move.statusTurns, move.statusMagnitude);
                    const StatusEffect applied{ move.statusType, move.statusName, move.statusTurns, move.statusMagnitude };
                    std::cout << ui::YELLOW << "[Status] Du er nå [" << move.statusName << "] i " 
                            << move.statusTurns << " runder (" << describeEffect(applied) << ")!" << ui::RESET << "\n";
                }

                move.currentCooldown = move.cooldown; // Sett cooldown

                if (p.playerHP <= 0) {
                    std::cout << "\n=== GAME OVER ===\n";
                    std::cout << "Du ble evaluert ut av produksjon. Mimir arkiverer deg under 'Uplanlagt avgang'.\n";
                    return false;
                }
            } else {
                // === VANLIG ANGREP ===
                if (m->specialMove.has_value() && m->specialMove->currentCooldown > 0) {
                    m->specialMove->currentCooldown--;
                }

                std::cout << m->name << " " << m->attackMessage << "\n";

                int dazzlePenalty = (monsterDazzledTurns > 0) ? -4 : 0;
                if (monsterDazzledTurns > 0) {
                    std::cout << ui::GRAY << "(" << m->name << " myser fortsatt mot det skarpe RGB-lyset: -4 på treff)\n" << ui::RESET;
                    monsterDazzledTurns--;
                }

                AttackRoll b = rollToHit(monsterAttackBonus(*m)+ dazzlePenalty, p.getTotalAC());

                //std::cout << m->name << " triller for å treffe deg... Det fikk " << b.total << " mot din AC " << p.getTotalAC() << ".\n";
                animateDiceRoll(m->name + " angriper (D20)", 20, b.roll, b.total - b.roll, p.getTotalAC());

                if (b.hit) {
                    int totalMonsterDamage = p.adjustIncomingDamage(rollMonsterDamage(*m, b.crit));
                    //Monsteret treffer
                    p.playerHP -= totalMonsterDamage;
                    std::cout << ui::RED;
                    if (b.crit) {
                        std::cout << "CRITICAL HIT! Du tok " << totalMonsterDamage << " skade! Din HP: " << p.playerHP << "/" << p.playerMaxHP << ui::RESET << "\n";
                    } else {
                        std::cout << "AU! Du tok " << totalMonsterDamage << " skade! Din HP: " << p.playerHP << "/" << p.playerMaxHP << ui::RESET << "\n";
                    }
                    if (p.playerHP <= 0) {
                        std::cout << "\n=== GAME OVER ===\n";
                        std::cout << "Deadlinemonsteret vant denne gangen. Mimir er skuffet og logger deg ut!\n";
                        return false;
                    }      
                } else {
                    std::cout << "Flaks! Du dukker unna angrepet til " << m->name << ".\n";
                }
            }
            
        }
        if (!p.activeEffects.empty()) {
            std::cout << "Aktive effekter: ";
            for (const auto& eff : p.activeEffects) {
                std::cout << "[" << eff.name << " (" << eff.turnsRemaining << " runder)] ";
            }
            std::cout << "\n";
        }

        // Tick Damage over Time på spilleren
        for (auto dotIt = p.activeDots.begin(); dotIt != p.activeDots.end(); ) {
            int dotDmg = 0;
            for (int i = 0; i < dotIt->diceCount; ++i) {
                dotDmg += rollDice(dotIt->diceSides);
            }
            dotDmg = p.adjustIncomingDamage(dotDmg);
            p.playerHP -= dotDmg;

            std::cout << ui::RED << "[" << dotIt->name << "] Du tar " << dotDmg
                      << " skade! (HP: " << p.playerHP << "/" << p.playerMaxHP << ")" << ui::RESET << "\n";

            dotIt->turnsRemaining--;
            if (dotIt->turnsRemaining <= 0) {
                std::cout << ui::GRAY << "(Effekten [" << dotIt->name << "] har gitt seg.)\n" << ui::RESET;
                dotIt = p.activeDots.erase(dotIt);
            } else {
                ++dotIt;
            }
        }

        if (p.playerHP <= 0) {
            std::cout << "\n=== GAME OVER ===\n";
            std::cout << "Du bukket under for etterskjelvene. Mimir logger dette som 'ubehandlet teknisk gjeld'.\n";
            return false;
        }

        if (monsterDemoralizedTurns > 0) {
            monsterDemoralizedTurns--;
            if (monsterDemoralizedTurns == 0) {
                m->attackDamage = baseMonsterAttackDamage;
                std::cout << ui::GRAY << "(" << m->name << " har ristet av seg tvilen og slår med full styrke igjen.)\n" << ui::RESET;
            }
        }
        p.tickEffects();

        if (m->hp > 0 && p.playerHP > 0) {
            printTacticalSummary(
                p,
                *m,
                *currentRoom,
                monsterDots,
                monsterDazzledTurns,
                monsterDemoralizedTurns
            );
        }
    }
    return true;
}