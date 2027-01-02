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
#include "Mimir.h"
#include "EasterEggs.h"
#include <iostream>
#include <algorithm>
#include <cctype>

#include "CommandHandler.h"

namespace {

struct CombatQuickbarGuard {
    CombatQuickbarGuard() {
        if (Loc::currentLanguage() == Language::English) {
            term::setQuickActions({ "attack", "cast", "item", "flee" });
        } else {
            term::setQuickActions({ "angrip", "cast", "item", "flykt" });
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

struct CombatHudGuard {
    const player& p;
    Room*& currentRoom;
    const std::vector<std::shared_ptr<item>>& inventory;

    ~CombatHudGuard() {
        syncHud(p, currentRoom, inventory);
    }
};

std::string monsterKey(const monster& m) {
    return makeSlug(m.name);
}

bool hasMonsterEntry(const std::set<std::string>& set, const monster& m) {
    return set.count(m.name) > 0 || set.count(monsterKey(m)) > 0;
}

void recordMonsterEntry(std::set<std::string>& set, const monster& m) {
    set.insert(m.name);
    set.insert(monsterKey(m));
}

bool matchesCmd(const std::string& input, std::initializer_list<const char*> cmds) {
    for (const char* cmd : cmds) {
        if (input == cmd) return true;
    }
    return false;
}

bool startsWithCmd(const std::string& input, std::initializer_list<const char*> prefixes, std::string& outArg) {
    for (const char* prefix : prefixes) {
        std::string p(prefix);
        if (input == p) {
            outArg.clear();
            return true;
        }
        if (input.size() > p.size() && input.compare(0, p.size(), p) == 0 && input[p.size()] == ' ') {
            outArg = trimCopy(input.substr(p.size() + 1));
            return true;
        }
    }
    return false;
}

bool isDoubleEspresso(const std::string& contents) {
    std::string c = toLowerNorwegian(trimCopy(contents));
    return c == "dobbel espresso" || c == "double espresso";
}

} // namespace

void updateRoomAfterBossDefeat(Room* room) {
    if (!room) return;

    if (room->id == "sala_segfault") {
        room->description = Loc::str("rooms.sala_segfault.description_defeated",
            "Møterommet ser ut til å ha krasjet midt i en kvartalspresentasjon. Stoler ligger veltet, "
            "dokumenter flyr rundt som konfetti, og prosjektoren på veggen viser en blendende blåskjerm. "
            "Midt i rommet er det nå bare en svidd flekk der den løse pekeren kortsluttet. Utgangen er tilbake gjennom DØR.");
    }
    else if (room->id == "synergy_sanctum") {
        room->description = Loc::str("rooms.synergy_sanctum.description_defeated",
            "Rommet er nå stille, kun opplyst av det kalde blå lyset fra projektoren som viser en "
            "roterende 3D-graf uten tall på aksene. De fire mellomlederne har rømt i panikk, "
            "og alteret av tomme espresso-kapsler og flipoveren står forlatt. "
            "Midt på alteret hviler den hellige boken på en pute. Utgangen er tilbake gjennom DØR.");
    }
    else if (room->id == "hr_secret_wing") {
        room->npcs.clear(); // Kari forsvinner etter å ha blitt beseiret!
    }
    else if (room->id == "f5_deadline_hall") {
        room->description = Loc::str("rooms.f5_deadline_hall.description_defeated",
            "Du står i den store, halvsirkelformede salen under den gigantiske nedtellingsklokken som fortsatt blinker "
            "'Q4 LEVERANSE: T-MINUS 00:00:01'. Midt i salen ligger restene av The Deadline Monster spredt rundt alteret "
            "av uleste e-poster, mens den tykke, glødende grønne fiberkabelen fortsetter oppover gjennom taket mot 6. etasje. "
            "Mot VEST ligger Regnskapslandskapet, mot ØST ligger Kontraktsgalleriet, og mot NORD vokter porten trappen til 6. etasje.");
        mimir::say(Loc::str("combat.deadline_no_keys",
            "Vent litt... De ligger ikke her. Deadlinemonsteret svelget bare en halvspist timeliste og en tom nøkkelring! "
            "Loggene viser at produksjonsnøklene ble revokert og lastet opp til Mimir Core v7.0 i 7. etasje kl. 09:00 i morges. "
            "Du må skaffe signert fullmakt fra Juridisk i østfløyen for å komme deg videre oppover."));
    }
    else if (room->id == "f5_controlling_wing") {
        room->description = Loc::str("rooms.f5_controlling_wing.description_defeated",
            "Et kjølig kontorlandskap der veggene er tapetsert med lameller av utskrevne Excel-ark i skriftstørrelse 4. "
            "De tre ultrabrede skjermene midt i rommet viser nå bare en frossen 'Microsoft Excel svarer ikke'-dialog etter "
            "at regneark-lichen krasjet. Mot NORD leder en dør inn til Revisjonsarkivet, mens Regnskapslandskapet ligger mot ØST.");
    }
    else if (room->id == "f5_legal_wing") {
        room->description = Loc::str("rooms.f5_legal_wing.description_defeated",
            "Et tungt, mørkt rom med bokhyller fra gulv til tak fulle av Norges Lover og EU-direktiver. Gulvet er strødd "
            "med strimlede konsulentfakturaer uten PO-nummer etter oppgjøret med fakturaspøkelset. Mot NORD ligger Arkivhvelvet "
            "bak en tung hvelvdør, mens Kontraktsgalleriet er tilbake mot VEST.");
    }
    else if (room->id == "f6_vision_room") {
        room->description = Loc::str("rooms.f6_vision_room.description_defeated",
            "Et mørklagt auditorium der en gigantisk 8K-projektor lyser opp veggen med lysbilde 412 av 900. "
            "Rundt talerstolen ligger hundrevis av krøllete PowerPoint-lysbilder strødd utover gulvet etter at revisoren "
            "forsvant i en sky av manglende dokumentasjon. Utgangen er tilbake mot SØR.");
    }
    else if (room->id == "f7_process_hall") {
        room->description = Loc::str("rooms.f7_process_hall.description_defeated",
            "En blendende hvit sal der de selvskrivende ISO-9001-flytskjemaene på veggene har frosset i en uendelig feilmelding. "
            "Passasjen forbi den blinkende overvåkingskonsollen mot NORD står nå åpen inn mot Legacy-broen. "
            "Glassatriet ligger tilbake mot ØST.");
    }
    else if (room->id == "f7_mimir_core_sanctum") {
        room->description = Loc::str("rooms.f7_mimir_core_sanctum.description_defeated",
            "Du står i den katedralhøye kjernesalen under kuppeltaket av mørkt glass. Midt i rommet roterer MIMIR CORE v7.0 "
            "nå rolig og lavmælt i sikker hvilemodus, mens tusenvis av holografiske møteinnkallelser har sluknet. "
            "Bak kjernen mot NORD står døren åpen ut mot Utrullingsterrassen. Kjerneslusen er tilbake mot SØR.");
        room->safeZone = true;
    }
}

static void onMonsterDefeated(monster* m, player& p, Room* currentRoom) {
    if (m->isUniqueBoss) {
        steam::unlockAchievement("boss_" + monsterKey(*m));
    }
    if (m->id == "unclaimed_white_toyota") {
        triggerEasterEgg(p, "white_toyota");
        p.setFlag("white_toyota_towed");
    }
    if (m->id == "arch_facilitator" || m->id == "erke_fasilitatoren" ||
        (currentRoom && currentRoom->id == "synergy_sanctum")) {
        p.setFlag("synergy_sanctum_cleared");
    }
    p.gainXp(m->xpReward);

    updateRoomAfterBossDefeat(currentRoom);

    if (m->maxDataReward > 0) {
        long long droppedKB = rollRange(m->minDataReward, m->maxDataReward);

        if (droppedKB > 0) {
            p.dataBalanceKB += droppedKB;
            std::cout << Loc::fmt("ui.combat.loot_data",
                "[LOOT] Du høstet {amount} fra restene av {monster}!",
                { {"amount", formatDataCurrency(droppedKB)}, {"monster", m->name} }) << "\n";
        }
    }

    for (const auto& entry : m->lootTable) {
        if (rollDice(100) <= entry.dropChancePercent) {
            currentRoom->items.push_back(entry.dropItem);
            std::cout << Loc::fmt("ui.combat.loot_item",
                "[LOOT] {monster} mistet: {item}!",
                { {"monster", m->name}, {"item", entry.dropItem.name} }) << "\n";
        }
    }

    currentRoom->occupant = nullptr;
}

static void applyItemDot(std::vector<DotEffect>& targetDots, const item& weapon, const std::string& targetName) {
    if (weapon.dotTurns <= 0 || weapon.dotName.empty()) return;

    for (auto& d : targetDots) {
        if (d.name == weapon.dotName) {
            d.turnsRemaining = std::max(d.turnsRemaining, weapon.dotTurns);
            std::cout << ui::YELLOW << Loc::fmt("ui.combat.dot_refreshed",
                "[DoT] {target} er fortsatt [{dot}] ({turns} runder)!",
                { {"target", targetName}, {"dot", weapon.dotName}, {"turns", std::to_string(d.turnsRemaining)} })
                << "\n" << ui::RESET;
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
    std::cout << ui::YELLOW << Loc::fmt("ui.combat.dot_applied",
        "[DoT] {target} er nå [{dot}] ({count}d{sides} {type} i {turns} runder)!",
        {
            {"target", targetName},
            {"dot", weapon.dotName},
            {"count", std::to_string(weapon.dotDiceCount)},
            {"sides", std::to_string(weapon.dotDiceSides)},
            {"type", weapon.dotDamageType},
            {"turns", std::to_string(weapon.dotTurns)}
        }) << "\n" << ui::RESET;
}

static bool hasDrinkable(const std::vector<std::shared_ptr<item>>& inventory) {
    return std::any_of(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        if (!i) return false;
        std::string t = toLowerNorwegian(i->type);
        return t == "consumable" || t == "potion" || (getItemId(*i) == "item_coffee_mug" && i->isFilled);
    });
}

static bool canReload(const std::vector<std::shared_ptr<item>>& inventory) {
    bool hasReloadableWeapon = std::any_of(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        return i && i->maxAmmo > 0 && i->ammo < i->maxAmmo;
    });
    bool hasAmmoBox = hasItemWithId(inventory, "item_box_of_staples");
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
    struct TacticalNote {
        std::string text;
        std::string color;
    };
    std::vector<TacticalNote> notes;

    if (m.hp > 0) {
        if (m.hp <= m.maxHp / 4) {
            notes.push_back({ Loc::fmt("ui.combat.tactical.monster_critical",
                "{monster} er kritisk skadet", { {"monster", m.name} }), ui::GREEN });
        } else if (m.hp <= m.maxHp / 2) {
            notes.push_back({ Loc::fmt("ui.combat.tactical.monster_bloodied",
                "{monster} er blodig (<50% HP)", { {"monster", m.name} }), ui::YELLOW });
        }
    }

    if (p.playerHP <= p.playerMaxHP / 4) {
        notes.push_back({ Loc::fmt("ui.combat.tactical.player_critical",
            "du er kritisk skadet ({hp}/{max} HP)",
            { {"hp", std::to_string(p.playerHP)}, {"max", std::to_string(p.playerMaxHP)} }), ui::RED + ui::BOLD });
    }

    bool playerHasAdvantage = !monsterDots.empty()
                           || monsterDazzledTurns > 0
                           || monsterDemoralizedTurns > 0
                           || p.attackFromEffects() > 0
                           || p.acFromEffects() > 0;

    bool playerDisadvantaged = p.attackFromEffects() < 0
                            || p.acFromEffects() < 0
                            || !p.activeDots.empty();

    if (playerHasAdvantage && !playerDisadvantaged) {
        notes.push_back({ Loc::str("ui.combat.tactical.advantage", "du har overtaket"), ui::GREEN });
    } else if (playerDisadvantaged && !playerHasAdvantage) {
        notes.push_back({ Loc::str("ui.combat.tactical.disadvantage", "du er på defensiven"), ui::RED });
    }

    if (!room.hazards.empty()) {
        notes.push_back({ Loc::fmt("ui.combat.tactical.hazard",
            "gulvet er farlig ({hazard})", { {"hazard", room.hazards.front().name} }), ui::YELLOW });
    }

    if (m.specialMove.has_value() && m.specialMove->currentCooldown <= 0) {
        notes.push_back({ Loc::fmt("ui.combat.tactical.charging",
            "{monster} lader opp et spesialangrep!", { {"monster", m.name} }), ui::RED + ui::BOLD });
    }

    if (hasMonsterEntry(p.defeatedMonsters, m) && !m.weaknesses.empty()) {
        std::string weakList;
        for (size_t i = 0; i < m.weaknesses.size(); ++i) {
            weakList += m.weaknesses[i];
            if (i + 1 < m.weaknesses.size()) weakList += ", ";
        }
        notes.push_back({ Loc::fmt("ui.combat.tactical.weaknesses",
            "svakheter: {list}", { {"list", weakList} }), ui::YELLOW });
    }

    if (hasMonsterEntry(p.discoveredTriggers, m) && m.phraseTrigger.has_value() && !m.phraseTrigger->triggered) {
        notes.push_back({ Loc::fmt("ui.combat.tactical.trigger",
            "trigger: \"{phrase}\"", { {"phrase", m.phraseTrigger->phrase} }), ui::MAGENTA });
    }

    if (!notes.empty()) {
        std::string header = Loc::str("ui.combat.tactical.header", "[TAKTISK OVERSIKT]: ");
        std::string fullLine = header;
        for (size_t i = 0; i < notes.size(); ++i) {
            std::string entry = notes[i].text;
            if (i == 0 && !entry.empty()) {
                entry[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(entry[0])));
            }
            fullLine += entry + (i + 1 < notes.size() ? " | " : "");
        }

        std::string wrapped = wordWrap(fullLine, 76);
        if (wrapped.rfind(header, 0) == 0) {
            wrapped.replace(0, header.size(), ui::CYAN + ui::BOLD + header + ui::RESET + ui::YELLOW);
        } else {
            wrapped = ui::YELLOW + wrapped;
        }
        std::cout << wrapped << ui::RESET << "\n";
    }
}

bool handleCombat(player& p, Room*& currentRoom, std::vector<std::shared_ptr<item>>& inventory) {
    syncHud(p, currentRoom, inventory);
    CombatQuickbarGuard quickbarGuard;
    CombatHudGuard hudGuard{ p, currentRoom, inventory };
    p.clearFlag("combat_timestop_1");
    p.clearFlag("combat_timestop_2");
    monster* m = currentRoom->occupant.get();
    if (!m) return true;

    std::cout << "\n" << ui::RED << ui::BOLD
              << Loc::str("ui.combat.encounter_banner", "!!! SKREKK OG GRU !!!")
              << ui::RESET << "\n";
    std::cout << ui::YELLOW << Loc::fmt("ui.combat.encounter_intro",
        "Du møter på en {monster}!",
        { {"monster", std::string(ui::RED) + ui::BOLD + m->name + ui::RESET + ui::YELLOW} })
        << ui::RESET << "\n";
    std::cout << m->description << " " << ui::GREEN
              << "(HP: " << m->hp << "/" << m->maxHp << ")" << ui::RESET << "\n";
    std::cout << ui::GRAY << "---------------------------------------" << ui::RESET << "\n";
    recordMonsterEntry(p.seenMonsters, *m);
    if (hasMonsterEntry(p.defeatedMonsters, *m) && !m->fieldNote.empty()) {
        std::cout << ui::MAGENTA << Loc::str("ui.combat.field_note_prefix", "[FELTNOTAT]: ")
                  << ui::RESET << m->fieldNote << "\n";
    }

    std::vector<DotEffect> monsterDots;

    int monsterDazzledTurns = 0;
    int monsterDemoralizedTurns = 0;
    const int baseMonsterAttackDamage = m->attackDamage;

    while (m->hp > 0 && p.playerHP > 0) {
        syncHud(p, currentRoom, inventory);
        bool monsterStunnedThisTurn = false;
        if (p.hasFlag("combat_timestop_2")) {
            p.clearFlag("combat_timestop_2");
            p.setFlag("combat_timestop_1");
            monsterStunnedThisTurn = true;
        } else if (p.hasFlag("combat_timestop_1")) {
            p.clearFlag("combat_timestop_1");
            monsterStunnedThisTurn = true;
        }

        std::string prompt = "\n" + Loc::str("ui.combat.prompt_base",
            "Hva gjør du? [angrip / flykt / kast <gjenstand>");
        if (hasDrinkable(inventory)) prompt += Loc::str("ui.combat.prompt_drink", " / drikk <gjenstand>");
        if (canReload(inventory))    prompt += Loc::str("ui.combat.prompt_reload", " / lad");
        if (hasSpellbook(inventory)) prompt += Loc::str("ui.combat.prompt_magic", " / cast <formel> / bok");
        prompt += "]";

        size_t bracketPos = prompt.find('[');
        if (bracketPos != std::string::npos) {
            prompt.insert(bracketPos, ui::CYAN);
            prompt += ui::RESET;
        }
        std::cout << prompt << "\n> ";

        std::string combatInput;
        if (!term::readLine(combatInput)) {
            return false;
        }
        combatInput = toLowerNorwegian(trimCopy(combatInput));

        if (matchesCmd(combatInput, { "avslutt", "quit" })) {
            return false;
        }

        if (matchesCmd(combatInput, { "sekk", "inventar", "inv", "inventory", "i" })) {
            if (inventory.empty()) {
                std::cout << Loc::str("ui.combat.inv_empty", "Sekken din er tom.") << "\n";
            } else {
                std::cout << Loc::str("ui.combat.inv_header", "I sekken har du:") << "\n";
                for (const auto& it : inventory) {
                    std::cout << "- " << it->name;
                    if (isItemEquipped(p, it)) {
                        std::cout << " " << Loc::str("ui.combat.equipped_tag", "[Utstyrt]");
                    }
                    std::cout << "\n";
                }
            }
            continue;
        }

        std::string arg;
        bool doThrow = false;
        std::string throwArg;

        // TRIGGER-PHRASES
        if (m->phraseTrigger.has_value() && !m->phraseTrigger->triggered &&
            !m->phraseTrigger->phrase.empty() &&
            combatInput.find(toLowerNorwegian(m->phraseTrigger->phrase)) != std::string::npos) {

            PhraseTrigger& trig = *m->phraseTrigger;
            trig.triggered = true;
            recordMonsterEntry(p.discoveredTriggers, *m);

            std::cout << "\n" << ui::YELLOW << ui::BOLD
                      << "========================================================\n"
                      << Loc::str("ui.combat.trigger_banner", "   [!] KRITISK INNSIKT // ANOMALI MANIPULERT [!]") << "\n"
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
                recordMonsterEntry(p.defeatedMonsters, *m);
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }
        }
        else if (startsWithCmd(combatInput, { "si", "say" }, arg)) {
            std::cout << ui::GRAY << "[MIMIR]: " << ui::RESET
                      << Loc::str("ui.combat.say_no_effect",
                          "'Ord har makt på dette kontoret, men akkurat de ordene hadde null effekt.'") << "\n";
        }
        else if (startsWithCmd(combatInput, { "kast", "throw" }, arg)) {
            doThrow = true;
            throwArg = arg;
        }
        // DRIKKE
        else if (startsWithCmd(combatInput, { "drikk", "drink" }, arg)) {
            if (!drinkItem(p, inventory, arg)) continue;
        }
        // LADE
        else if (startsWithCmd(combatInput, { "lad", "reload" }, arg)) {
            if (!handleReload(arg, inventory)) continue;
        }
        // UTSTYR / EQUIP
        else if (startsWithCmd(combatInput, { "utstyr", "bruk", "equip", "use" }, arg)) {
            if (arg.empty()) {
                std::cout << Loc::str("ui.combat.equip_what", "Hva vil du utstyre?") << "\n";
                continue;
            }
            auto idxOpt = resolveInventoryItem(arg, inventory,
                Loc::str("ui.combat.equip_what", "Hva vil du utstyre?"));
            if (!idxOpt) continue;

            std::shared_ptr<item> chosen = inventory[*idxOpt];
            std::string type = toLowerNorwegian(chosen->type);
            if (type == "weapon" || type == "våpen") {
                p.equippedWeapon = chosen;
                std::cout << Loc::fmt("ui.combat.weapon_switched",
                    "Du byttet våpen til: {item}!", { {"item", chosen->name} }) << "\n";
            } else {
                std::cout << Loc::str("ui.combat.combat_equip_only_weapon",
                    "Du kan bare bytte våpen eller drikke i kamp!") << "\n";
                continue;
            }
        }
        // SPELLCASTING
        else if (startsWithCmd(combatInput, { "cast" }, arg)) {
            castResult r = castSpell(p, arg, m, currentRoom, inventory);

            if (toLowerNorwegian(arg).find("duck") != std::string::npos && r == castResult::Cast) {
                m->attackDamage = std::max(0, baseMonsterAttackDamage - 3);
                monsterDemoralizedTurns = 3;
            }

            if (!spellUsedTurn(r)) continue;

            if (r == castResult::Escaped) {
                currentRoom = p.lastRoom;
                printRoomDescription(currentRoom);
                return true;
            }

            if (r == castResult::PlayerDied) {
                std::cout << "\n=== GAME OVER ===\n";
                std::cout << Loc::str("ui.combat.death_own_spell",
                    "Du døde av din egen trylleformel. Mimir logger deg ut, og du tør sverge på at du så ham riste på hodet.") << "\n";
                return false;
            }
            if (m->hp <= 0) {
                recordMonsterEntry(p.defeatedMonsters, *m);
                std::cout << Loc::fmt("ui.combat.defeated_magic",
                    "Du beseiret {monster} med magi! Veien videre er klar.",
                    { {"monster", m->name} }) << "\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }
        }
        // ITEM-MENY (når spilleren klikker 'item' eller skriver 'item' i kamp)
        else if (matchesCmd(combatInput, { "item", "items", "gjenstand" })) {
            struct CombatItemEntry {
                size_t invIndex;
                std::string actionLabel;
                bool isThrowable;
                bool isDrinkable;
            };

            std::vector<CombatItemEntry> usable;
            for (size_t i = 0; i < inventory.size(); ++i) {
                const auto& it = inventory[i];
                if (!it) continue;
                std::string t = toLowerNorwegian(it->type);
                bool drinkable = (t == "consumable" || t == "potion" || (getItemId(*it) == "item_coffee_mug" && it->isFilled));
                bool throwable = it->throwable;
                bool isWeapon  = (t == "weapon" || t == "våpen") && (p.equippedWeapon != it);

                if (drinkable) {
                    usable.push_back({ i, Loc::str("ui.combat.act_drink", "Drikk"), false, true });
                } else if (throwable) {
                    usable.push_back({ i, Loc::str("ui.combat.act_throw", "Kast"), true, false });
                } else if (isWeapon) {
                    usable.push_back({ i, Loc::str("ui.combat.act_equip", "Bytt våpen til"), false, false });
                }
            }

            if (usable.empty()) {
                std::cout << Loc::str("ui.combat.no_usable_items",
                    "Du har ingen brukbare gjenstander for kamp i sekken.") << "\n";
                continue;
            }

            std::cout << "\n" << ui::CYAN << ui::BOLD
                      << Loc::str("ui.combat.item_menu_header", "=== VELG GJENSTAND I KAMP ===")
                      << ui::RESET << "\n";

            std::vector<std::string> quickNums = { "0" };
            for (size_t i = 0; i < usable.size(); ++i) {
                std::cout << "  " << ui::YELLOW << "[" << (i + 1) << "]" << ui::RESET << " "
                          << usable[i].actionLabel << ": " << inventory[usable[i].invIndex]->name << "\n";
                if (i < 9) quickNums.push_back(std::to_string(i + 1));
            }
            std::cout << "  " << ui::GRAY << "[0] " << Loc::str("ui.commands.cancel", "Avbryt") << ui::RESET << "\n> ";

            const auto prevActions = term::getQuickActions();
            term::setQuickActions(quickNums);
            std::string rawChoice;
            bool ok = term::readLine(rawChoice);
            term::setQuickActions(prevActions);

            if (!ok) return false;
            rawChoice = trimCopy(rawChoice);
            if (rawChoice == "0" || rawChoice.empty()) continue;

            size_t pick = 0;
            try { pick = std::stoul(rawChoice); } catch (...) { pick = 0; }
            if (pick < 1 || pick > usable.size()) {
                std::cout << ui::RED << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << ui::RESET << "\n";
                continue;
            }

            const auto& chosen = usable[pick - 1];
            const std::string chosenName = inventory[chosen.invIndex]->name;

            if (chosen.isDrinkable) {
                if (!drinkItem(p, inventory, chosenName)) continue;
            } else if (chosen.isThrowable) {
                doThrow = true;
                throwArg = chosenName;
            } else {
                p.equippedWeapon = inventory[chosen.invIndex];
                std::cout << Loc::fmt("ui.combat.weapon_switched",
                    "Du byttet våpen til: {item}!", { {"item", chosenName} }) << "\n";
            }
        }
        else if (matchesCmd(combatInput, { "bok", "spellbook", "spells", "magi" })) {
            listSpells(p, inventory);
            continue;
        }
        // ANGRIP / ATTACK
        else if (matchesCmd(combatInput, { "angrip", "slå", "attack", "hit", "strike" })) {
            if (p.equippedWeapon != nullptr && p.equippedWeapon->maxAmmo > 0) {
                if (p.equippedWeapon->ammo <= 0) {
                    std::cout << "\n" << Loc::fmt("ui.combat.out_of_ammo",
                        "*KLIKK!* {weapon} er helt tom for ammunisjon! Du må bytte våpen eller bruke noe annet.",
                        { {"weapon", p.equippedWeapon->name} }) << "\n";
                    continue;
                }
                p.equippedWeapon->ammo--;
            }

            AttackRoll a = rollToHit(playerMeleeAttackBonus(p), m->monsterAC);

            std::cout << "\n";
            animateDiceRoll(Loc::str("ui.combat.attack_roll_label", "Angrepskast (D20)"), 20, a.roll, a.total - a.roll, m->monsterAC);

            if (a.hit) {
                if (p.equippedWeapon != nullptr) {
                    if (p.equippedWeapon->isRanged) {
                        std::cout << Loc::fmt("ui.combat.ranged_attack",
                            "Du sikter og fyrer av et skudd med {weapon}!",
                            { {"weapon", p.equippedWeapon->name} });
                        if (p.equippedWeapon->maxAmmo > 0) {
                            std::cout << " " << Loc::fmt("ui.combat.ammo_left",
                                "({ammo}/{max} igjen)",
                                {
                                    {"ammo", std::to_string(p.equippedWeapon->ammo)},
                                    {"max", std::to_string(p.equippedWeapon->maxAmmo)}
                                });
                        }
                        std::cout << "\n";
                    } else {
                        std::cout << Loc::fmt("ui.combat.melee_attack",
                            "Du angriper med din {weapon}!",
                            { {"weapon", p.equippedWeapon->name} }) << "\n";
                    }
                } else {
                    std::cout << Loc::str("ui.combat.unarmed_attack",
                        "Du har ikke valgt et våpen, og slår løs med bare knyttnevene!") << "\n";
                }

                int damageDealt = rollPlayerMeleeDamage(p, *m, a.crit);
                m->hp -= damageDealt;
                if (a.crit) {
                    std::cout << ui::YELLOW << ui::BOLD << Loc::fmt("ui.combat.melee_crit",
                        "CRITICAL HIT! Du gjorde {dmg} skade på {monster}.",
                        { {"dmg", std::to_string(damageDealt)}, {"monster", m->name} })
                        << ui::RESET << "\n";
                } else {
                    std::cout << ui::GREEN << Loc::fmt("ui.combat.melee_hit",
                        "Du traff! Du gjorde {dmg} skade på {monster}.",
                        { {"dmg", std::to_string(damageDealt)}, {"monster", m->name} })
                        << ui::RESET << "\n";
                }

                if (p.equippedWeapon != nullptr &&
                    toLowerNorwegian(p.equippedWeapon->extraDamageType) == "dazzling") {
                    monsterDazzledTurns = 1;
                    std::cout << ui::YELLOW << Loc::fmt("ui.combat.dazzling",
                        "[DAZZLING] En eksplosjon av 16,8 millioner RGB-farger blender {monster}! (-4 på neste angrep)",
                        { {"monster", m->name} }) << "\n" << ui::RESET;
                }
                else if (p.equippedWeapon != nullptr) {
                    applyItemDot(monsterDots, *p.equippedWeapon, m->name);
                }

                if (m->hp <= 0) {
                    recordMonsterEntry(p.defeatedMonsters, *m);
                    std::cout << Loc::fmt("ui.combat.defeated_melee",
                        "Du beseiret {monster}! Veien videre er klar.",
                        { {"monster", m->name} }) << "\n";
                    onMonsterDefeated(m, p, currentRoom);
                    return true;
                }
            } else if (a.fumble) {
                std::cout << ui::RED << ui::BOLD << Loc::str("ui.combat.fumble",
                    "FUMBLE! Du snubler i dine egne argumenter, mister balansen og skader deg selv!")
                    << ui::RESET << "\n";
                p.playerHP -= 2;
                std::cout << ui::RED << Loc::fmt("ui.combat.fumble_dmg",
                    "Du tok 2 skade. Din HP: {hp}/{max}",
                    { {"hp", std::to_string(p.playerHP)}, {"max", std::to_string(p.playerMaxHP)} })
                    << ui::RESET << "\n";
            } else {
                std::cout << ui::GRAY << Loc::str("ui.combat.miss",
                    "Bom! Angrepet ditt preller av eller blir blokkert!")
                    << ui::RESET << "\n";
            }
        }
        // FLYKT / FLEE
        else if (matchesCmd(combatInput, { "flykt", "løp", "røm", "flee", "run", "escape" })) {
            if (p.lastRoom == nullptr) {
                std::cout << "\n" << Loc::str("ui.combat.cannot_flee",
                    "Det er ingen steder å flykte! Du må kjempe!") << "\n";
                continue;
            }

            AttackRoll escapeRoll = rollToHit(p.getModifier(p.dex), m->dc);
            std::cout << "\n";
            animateDiceRoll(Loc::str("ui.combat.flee_roll_label", "Fluktforsøk (DEX)"), 20, escapeRoll.roll, p.getModifier(p.dex), m->dc);

            if (escapeRoll.hit) {
                currentRoom = p.lastRoom;
                printRoomDescription(currentRoom, "\n" + Loc::str("ui.combat.flee_success",
                    "Du kaster deg rundt og slipper unna uten en skramme!"));
                return true;
            } else {
                std::cout << ui::RED << Loc::fmt("ui.combat.flee_hesitate",
                    "Du nøler et brøkdels sekund på vei ut, og {monster} får inn et gratis angrep i ryggen din!",
                    { {"monster", m->name} }) << ui::RESET << "\n";

                AttackRoll oppAttack = rollToHit(monsterAttackBonus(*m), p.getTotalAC());
                if (oppAttack.hit) {
                    int dmg = p.adjustIncomingDamage(rollMonsterDamage(*m, oppAttack.crit));
                    p.playerHP -= dmg;
                    if (dmg >= p.playerMaxHP / 4) {
                        term::playSound(term::SoundCue::HeavyHit);
                        term::triggerShake(12.0f, 0.35f);
                    }
                    std::cout << ui::RED << Loc::fmt("ui.combat.flee_hit",
                        "AU! Du tar {dmg} skade mens du bråsnur og flykter tappert! (HP: {hp}/{max})",
                        {
                            {"dmg", std::to_string(dmg)},
                            {"hp", std::to_string(p.playerHP)},
                            {"max", std::to_string(p.playerMaxHP)}
                        }) << ui::RESET << "\n";

                    if (p.playerHP <= 0) {
                        std::cout << "\n=== GAME OVER ===\n";
                        std::cout << Loc::str("ui.combat.death_flee",
                            "Du ble felt i fluktforsøket. Mimir loggfører dette som feilet 'exit-strategi'.") << "\n";
                        return false;
                    }
                } else {
                    std::cout << Loc::str("ui.combat.flee_dodge",
                        "Flaks! Klørne sneier bare laptop-sekken din idet du smetter unna!") << "\n";
                }

                currentRoom = p.lastRoom;
                printRoomDescription(currentRoom, "\n" + Loc::str("ui.combat.flee_stumble",
                    "Du snubler anpusten tilbake til forrige rom!"));
                return true;
            }
        }
        else {
            std::cout << "\n" << Loc::str("ui.combat.hesitate",
                "Du nøler, og det koster deg dyrt...") << "\n";
        }

        // THROWABLES (fra 'kast <gjenstand>' eller 'item'-menyen)
        if (doThrow) {
            if (throwArg.empty()) {
                std::cout << "\n" << Loc::str("ui.combat.throw_what", "Hva vil du kaste? (Bruk: 'kast <gjenstand>')") << "\n";
                continue;
            }

            auto idxOpt = resolveInventoryItem(throwArg, inventory,
                Loc::str("ui.combat.throw_prompt", "Hva vil du kaste?"));
            if (!idxOpt) {
                continue;
            }

            auto it = inventory.begin() + *idxOpt;
            std::shared_ptr<item> thrownItem = *it;

            if (!thrownItem->throwable) {
                std::cout << "\n" << Loc::fmt("ui.combat.cannot_throw",
                    "Du kan ikke kaste en {item}. Det gir ingen mening!",
                    { {"item", thrownItem->name} }) << "\n";
                continue;
            }

            std::cout << "\n" << Loc::fmt("ui.combat.throw_attempt",
                "Du sikter og kaster din {item} hardt mot {monster}!",
                { {"item", thrownItem->name}, {"monster", m->name} }) << "\n";

            AttackRoll toss = rollToHit(playerThrowAttackBonus(p), m->monsterAC);

            if (toss.hit) {
                if (toss.crit) {
                    std::cout << ui::YELLOW << ui::BOLD
                              << Loc::str("ui.combat.throw_crit", "CRITICAL HIT! Et perfekt kast!")
                              << ui::RESET << "\n";
                }

                int totalDamage = rollPlayerThrowDamage(p, *thrownItem, *m, toss.crit);

                if (!thrownItem->throwHitText.empty()) {
                    std::cout << thrownItem->throwHitText << "\n";
                } else {
                    std::cout << Loc::fmt("ui.combat.throw_hit",
                        "Du treffer {monster} med {item} for {dmg} {type}-skade!",
                        {
                            {"monster", m->name},
                            {"item", thrownItem->name},
                            {"dmg", std::to_string(totalDamage)},
                            {"type", thrownItem->damageType}
                        }) << "\n";
                }

                bool triggersExtra = (thrownItem->extraDiceCount > 0) && (!thrownItem->isContainer || thrownItem->isFilled);

                if (triggersExtra) {
                    if (!thrownItem->throwFilledText.empty()) {
                        std::cout << thrownItem->throwFilledText << "\n";
                    }
                    if (thrownItem->throwAcReduction > 0) {
                        m->monsterAC = std::max(0, m->monsterAC - thrownItem->throwAcReduction);
                        if (!thrownItem->throwAcReductionText.empty()) {
                            std::cout << Loc::fmt("ui.combat.throw_ac_reduced",
                                "{monster} mister {ac} AC! (Ny AC: {new_ac}).",
                                {
                                    {"monster", m->name},
                                    {"ac", std::to_string(thrownItem->throwAcReduction)},
                                    {"new_ac", std::to_string(m->monsterAC)}
                                }) << "\n";
                        }
                    }
                } else if (thrownItem->isContainer && !thrownItem->isFilled) {
                    if (!thrownItem->throwEmptyText.empty()) {
                        std::cout << thrownItem->throwEmptyText << "\n";
                    } else {
                        std::cout << Loc::fmt("ui.combat.throw_empty",
                            "{item} var tom og treffer med et tørt 'KLONK'!",
                            { {"item", thrownItem->name} }) << "\n";
                    }
                }

                m->hp -= totalDamage;
                std::cout << ui::GREEN << Loc::fmt("ui.combat.throw_total_dmg",
                    "Totalt gjorde kastet {dmg} skade på {monster}.",
                    { {"dmg", std::to_string(totalDamage)}, {"monster", m->name} })
                    << ui::RESET << "\n";
                applyItemDot(monsterDots, *thrownItem, m->name);

            } else {
                std::cout << "\n" << ui::GRAY << Loc::fmt("ui.combat.throw_miss",
                    "Du bommet grovt! {item} seilte forbi monsteret.",
                    { {"item", thrownItem->name} }) << ui::RESET << "\n";

                if (thrownItem->isExplosiveCup && thrownItem->isFilled && isDoubleEspresso(thrownItem->contents)) {
                    int splashDmg = std::max(1, rollPlayerThrowDamage(p, *thrownItem, *m, false) / 2);
                    m->hp -= splashDmg;
                    std::cout << "\n" << ui::YELLOW << ui::BOLD << Loc::fmt("ui.combat.explosive_cup_splash",
                        "KABOOM!! Koppen treffer veggen rett bak {monster} og detonerer likevel! Trykkbølgen gjør {dmg} skade!",
                        { {"monster", m->name}, {"dmg", std::to_string(splashDmg)} }) << ui::RESET << "\n";
                }
            }

            if (p.equippedWeapon == thrownItem) {
                p.equippedWeapon = nullptr;
            }

                        if (thrownItem->destroyOnThrow && rollDice(100) <= thrownItem->breakChancePercent) {
                std::cout << "\n" << ui::YELLOW << ui::BOLD << Loc::fmt("ui.combat.throw_destroyed",
                    "KRAASJ! Din {item} ble ødelagt i sammenstøtet!",
                    { {"item", thrownItem->name} }) << ui::RESET << "\n";

                if (thrownItem->spawnsHazardOnThrow) {
                    currentRoom->addHazard(
                        thrownItem->hazardName,
                        thrownItem->hazardDiceCount,
                        thrownItem->hazardDiceSides,
                        thrownItem->hazardDamageType,
                        thrownItem->hazardCharges
                    );
                    std::cout << ui::YELLOW << Loc::fmt("ui.combat.throw_spawns_hazard",
                        "Rester etter {item} sprer seg og danner {hazard} på gulvet!",
                        { {"item", thrownItem->name}, {"hazard", thrownItem->hazardName} }) << ui::RESET << "\n";
                }
                inventory.erase(it);
            } else {
                if (thrownItem->isContainer && thrownItem->isFilled) {
                    emptyContainer(*thrownItem);
                }
                std::cout << Loc::fmt("ui.combat.throw_landed",
                    "{item} landet på gulvet i rommet.",
                    { {"item", thrownItem->name} }) << "\n";
                currentRoom->items.push_back(*thrownItem);
                inventory.erase(it);
            }

            if (m->hp <= 0) {
                recordMonsterEntry(p.defeatedMonsters, *m);
                std::cout << Loc::fmt("ui.combat.defeated_throw",
                    "Du beseiret {monster} med et velrettet kast! Veien videre er klar.",
                    { {"monster", m->name} }) << "\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }
        }

        if (p.playerHP <= 0) {
            std::cout << "\n=== GAME OVER ===\n";
            std::cout << Loc::str("ui.combat.death_fumble",
                "Du snublet i dine egne føtter. Mimir logger deg ut uten kommentar.") << "\n";
            return false;
        }

        // Monsterets tur
        if (m->hp > 0) {
            for (auto hazIt = currentRoom->hazards.begin(); hazIt != currentRoom->hazards.end(); ) {
                int hazardDmg = 0;
                for (int i = 0; i < hazIt->damageDiceCount; ++i) {
                    hazardDmg += rollDice(hazIt->damageDiceSides);
                }
                hazardDmg = applyDamageModifiers(hazardDmg, hazIt->damageType, *m);
                m->hp -= hazardDmg;

                std::cout << "\n" << ui::GREEN << Loc::fmt("ui.combat.hazard_hit",
                    "AU! {monster} tråkker rett på {hazard} og tar {dmg} {type}-skade!",
                    {
                        {"monster", m->name},
                        {"hazard", hazIt->name},
                        {"dmg", std::to_string(hazardDmg)},
                        {"type", hazIt->damageType}
                    }) << ui::RESET << "\n";

                hazIt->charges--;
                if (hazIt->charges <= 0) {
                    std::cout << Loc::fmt("ui.combat.hazard_cleared",
                        "({hazard} er nå sparket utover og utgjør ingen fare lenger.)",
                        { {"hazard", hazIt->name} }) << "\n";
                    hazIt = currentRoom->hazards.erase(hazIt);
                } else {
                    ++hazIt;
                }

                if (m->hp <= 0) break;
            }

            if (m->hp <= 0) {
                recordMonsterEntry(p.defeatedMonsters, *m);
                std::cout << Loc::fmt("ui.combat.defeated_hazard",
                    "{monster} kollapser etter å ha tråkket på fellene på gulvet! Veien videre er klar.",
                    { {"monster", m->name} }) << "\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }

            for (auto dotIt = monsterDots.begin(); dotIt != monsterDots.end(); ) {
                int dotDmg = 0;
                for (int i = 0; i < dotIt->diceCount; ++i) {
                    dotDmg += rollDice(dotIt->diceSides);
                }
                dotDmg = applyDamageModifiers(dotDmg, dotIt->damageType, *m);
                m->hp -= dotDmg;

                std::cout << ui::YELLOW << Loc::fmt("ui.combat.monster_dot_tick",
                    "[{dot}] {monster} tar {dmg} {type}-skade!",
                    {
                        {"dot", dotIt->name},
                        {"monster", m->name},
                        {"dmg", std::to_string(dotDmg)},
                        {"type", dotIt->damageType}
                    }) << ui::RESET << "\n";

                dotIt->turnsRemaining--;
                if (dotIt->turnsRemaining <= 0) {
                    std::cout << ui::GRAY << Loc::fmt("ui.combat.monster_dot_expired",
                        "({monster} er ikke lenger [{dot}].)",
                        { {"monster", m->name}, {"dot", dotIt->name} }) << "\n" << ui::RESET;
                    dotIt = monsterDots.erase(dotIt);
                } else {
                    ++dotIt;
                }

                if (m->hp <= 0) break;
            }

            if (m->hp <= 0) {
                recordMonsterEntry(p.defeatedMonsters, *m);
                std::cout << Loc::fmt("ui.combat.defeated_dot",
                    "{monster} bukker under for skadene over tid! Veien videre er klar.",
                    { {"monster", m->name} }) << "\n";
                onMonsterDefeated(m, p, currentRoom);
                return true;
            }

            if (monsterStunnedThisTurn) {
                std::cout << Loc::fmt("ui.combat.monster_stunned",
                    "{monster} er fortsatt helt satt ut og gjør ingenting denne runden!",
                    { {"monster", m->name} }) << "\n";
            } else if (p.getEffectBonus(StatusType::chrooted) > 0) {
                std::cout << Loc::fmt("ui.combat.monster_chrooted",
                    "{monster} kaster seg mot veggene i chroot-fengselet og kommer ingen vei. Angrepet forsvinner ut i intet.",
                    { {"monster", m->name} }) << "\n";
            } else if (m->specialMove.has_value() && m->specialMove->currentCooldown <= 0) {
                bossAbility& move = *m->specialMove;
                std::cout << ui::MAGENTA << Loc::fmt("ui.combat.boss_move_header",
                    "[BOSS-TREKK: {move}] ", { {"move", move.name} }) << ui::RESET << move.message << "\n";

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
                std::cout << ui::RED << Loc::fmt("ui.combat.boss_move_dmg",
                    "Du tar {dmg} {type}-skade! Din HP: {hp}/{max}",
                    {
                        {"dmg", std::to_string(moveDmg)},
                        {"type", move.damageType},
                        {"hp", std::to_string(p.playerHP)},
                        {"max", std::to_string(p.playerMaxHP)}
                    }) << ui::RESET << "\n";

                if (!saved && move.statusTurns > 0) {
                    p.addEffect(move.statusType, move.statusName, move.statusTurns, move.statusMagnitude);
                    const StatusEffect applied{ move.statusType, move.statusName, move.statusTurns, move.statusMagnitude };
                    std::cout << ui::YELLOW << Loc::fmt("ui.combat.status_applied",
                        "[Status] Du er nå [{status}] i {turns} runder ({effect})!",
                        {
                            {"status", move.statusName},
                            {"turns", std::to_string(move.statusTurns)},
                            {"effect", describeEffect(applied)}
                        }) << ui::RESET << "\n";
                }

                move.currentCooldown = move.cooldown;

                if (p.playerHP <= 0) {
                    std::cout << "\n=== GAME OVER ===\n";
                    std::cout << Loc::str("ui.combat.death_boss_move",
                        "Du ble evaluert ut av produksjon. Mimir arkiverer deg under 'Uplanlagt avgang'.") << "\n";
                    return false;
                }
            } else {
                if (m->specialMove.has_value() && m->specialMove->currentCooldown > 0) {
                    m->specialMove->currentCooldown--;
                }

                std::cout << m->name << " " << m->attackMessage << "\n";

                int dazzlePenalty = (monsterDazzledTurns > 0) ? -4 : 0;
                if (monsterDazzledTurns > 0) {
                    std::cout << ui::GRAY << Loc::fmt("ui.combat.dazzle_penalty",
                        "({monster} myser fortsatt mot det skarpe RGB-lyset: -4 på treff)",
                        { {"monster", m->name} }) << "\n" << ui::RESET;
                    monsterDazzledTurns--;
                }

                AttackRoll b = rollToHit(monsterAttackBonus(*m) + dazzlePenalty, p.getTotalAC());

                animateDiceRoll(Loc::fmt("ui.combat.monster_attack_label",
                    "{monster} angriper (D20)", { {"monster", m->name} }),
                    20, b.roll, b.total - b.roll, p.getTotalAC());

                if (b.hit) {
                    int totalMonsterDamage = p.adjustIncomingDamage(rollMonsterDamage(*m, b.crit));
                    p.playerHP -= totalMonsterDamage;
                    std::cout << ui::RED;
                    if (b.crit) {
                        std::cout << Loc::fmt("ui.combat.monster_crit",
                            "CRITICAL HIT! Du tok {dmg} skade! Din HP: {hp}/{max}",
                            {
                                {"dmg", std::to_string(totalMonsterDamage)},
                                {"hp", std::to_string(p.playerHP)},
                                {"max", std::to_string(p.playerMaxHP)}
                            }) << ui::RESET << "\n";
                    } else {
                        std::cout << Loc::fmt("ui.combat.monster_hit",
                            "AU! Du tok {dmg} skade! Din HP: {hp}/{max}",
                            {
                                {"dmg", std::to_string(totalMonsterDamage)},
                                {"hp", std::to_string(p.playerHP)},
                                {"max", std::to_string(p.playerMaxHP)}
                            }) << ui::RESET << "\n";
                    }
                    if (p.playerHP <= 0) {
                        std::cout << "\n=== GAME OVER ===\n";
                        std::cout << Loc::str("ui.combat.death_monster",
                            "Deadlinemonsteret vant denne gangen. Mimir er skuffet og logger deg ut!") << "\n";
                        return false;
                    }
                } else {
                    std::cout << Loc::fmt("ui.combat.monster_miss",
                        "Flaks! Du dukker unna angrepet til {monster}.",
                        { {"monster", m->name} }) << "\n";
                }
            }
        }
        p.tickEffects();

        if (!p.activeEffects.empty()) {
            std::cout << Loc::str("ui.combat.active_effects", "Aktive effekter: ");
            for (const auto& eff : p.activeEffects) {
                std::string unit = (eff.turnsRemaining == 1)
                    ? Loc::str("ui.combat.turn_unit", "runde")
                    : Loc::str("ui.combat.turns_unit", "runder");
                std::cout << "[" << eff.name << " (" << eff.turnsRemaining << " " << unit << ")] ";
            }
            std::cout << "\n";
        }

        for (auto dotIt = p.activeDots.begin(); dotIt != p.activeDots.end(); ) {
            int dotDmg = 0;
            for (int i = 0; i < dotIt->diceCount; ++i) {
                dotDmg += rollDice(dotIt->diceSides);
            }
            dotDmg = p.adjustIncomingDamage(dotDmg);
            p.playerHP -= dotDmg;

            std::cout << ui::RED << Loc::fmt("ui.combat.player_dot_tick",
                "[{dot}] Du tar {dmg} skade! (HP: {hp}/{max})",
                {
                    {"dot", dotIt->name},
                    {"dmg", std::to_string(dotDmg)},
                    {"hp", std::to_string(p.playerHP)},
                    {"max", std::to_string(p.playerMaxHP)}
                }) << ui::RESET << "\n";

            dotIt->turnsRemaining--;
            if (dotIt->turnsRemaining <= 0) {
                std::cout << ui::GRAY << Loc::fmt("ui.combat.player_dot_expired",
                    "(Effekten [{dot}] har gitt seg.)", { {"dot", dotIt->name} }) << "\n" << ui::RESET;
                dotIt = p.activeDots.erase(dotIt);
            } else {
                ++dotIt;
            }
        }

        if (p.playerHP <= 0) {
            std::cout << "\n=== GAME OVER ===\n";
            std::cout << Loc::str("ui.combat.death_dot",
                "Du bukket under for etterskjelvene. Mimir logger dette som 'ubehandlet teknisk gjeld'.") << "\n";
            return false;
        }

        if (monsterDemoralizedTurns > 0) {
            monsterDemoralizedTurns--;
            if (monsterDemoralizedTurns == 0) {
                m->attackDamage = baseMonsterAttackDamage;
                std::cout << ui::GRAY << Loc::fmt("ui.combat.demoralize_expired",
                    "({monster} har ristet av seg tvilen og slår med full styrke igjen.)",
                    { {"monster", m->name} }) << "\n" << ui::RESET;
            }
        }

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
        syncHud(p, currentRoom, inventory);
    }
    return true;
}
