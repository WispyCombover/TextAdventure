#include "Consumables.h"
#include "Utils.h"
#include "CommandHandlers.h"
#include "Localization.h"
#include <algorithm>
#include <iostream>

namespace {
    constexpr int kCoffeCupHeal = 7;       //HP fra full kaffekopp - ned til 7 fra 8
}

void useConsumable(player& p, const item& it) {
    int amount = it.effectFlatBonus;
    for (int i = 0; i < it.effectDiceCount; ++i) {
        amount += rollDice(it.effectDiceSides);
    }

    if (!it.consumeText.empty()) {
        std::cout << it.consumeText << "\n";
    }

    switch (it.effect) {
        case itemEffect::healHp: {
            int oldHp = p.playerHP;
            p.playerHP = std::min(p.playerMaxHP, p.playerHP + amount);
            std::cout << Loc::fmt("ui.consumables.heal_hp",
                "Du gjenvinner {gain} HP! ({hp}/{maxHp})",
                {
                    {"gain", std::to_string(p.playerHP - oldHp)},
                    {"hp", std::to_string(p.playerHP)},
                    {"maxHp", std::to_string(p.playerMaxHP)}
                }) << "\n";
            break;
        }

        case itemEffect::restoreMana: {
            int oldMana = p.playerMana;
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + amount);
            std::cout << Loc::fmt("ui.consumables.restore_mana",
                "Du gjenvinner {gain} Mana! ({mp}/{maxMp})",
                {
                    {"gain", std::to_string(p.playerMana - oldMana)},
                    {"mp", std::to_string(p.playerMana)},
                    {"maxMp", std::to_string(p.playerMaxMana)}
                }) << "\n";
            break;
        }

        case itemEffect::caffeineRush: {
            p.playerHP = std::min(p.playerMaxHP, p.playerHP + amount);
            p.addEffect(StatusType::caffeineRush,
                Loc::str("ui.status.caffeine_rush", "Koffeinsjokk"), 3, 2);
            std::cout << Loc::fmt("ui.consumables.caffeine_rush",
                "Du får +{amount} HP og [Koffeinsjokk] (+2 angrep/skade) i 3 runder!",
                {{"amount", std::to_string(amount)}}) << "\n";
            break;
        }

        case itemEffect::sugarCrash: {
            p.playerHP = std::max(0, p.playerHP - amount);
            p.addDot("Poisoned", 3, 1, 4, "poison");
            std::cout << ui::RED << Loc::fmt("ui.consumables.sugar_crash",
                "Du tar {dmg} skade og blir [Poisoned] (1d4 skade i 3 runder)! ({hp}/{maxHp})",
                {
                    {"dmg", std::to_string(amount)},
                    {"hp", std::to_string(p.playerHP)},
                    {"maxHp", std::to_string(p.playerMaxHP)}
                }) << ui::RESET << "\n";
            break;
        }

        case itemEffect::focusBoost: {
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + amount);
            p.addEffect(StatusType::focused,
                Loc::str("ui.status.hyperfocus", "Hyperfokus"), 3, 2);
            std::cout << Loc::fmt("ui.consumables.focus_boost",
                "Du gjenvinner {amount} Mana og får [Hyperfokus] (+2 på magi) i 3 runder!",
                {{"amount", std::to_string(amount)}}) << "\n";
            break;
        }

        case itemEffect::firewallBoost: {
            p.addEffect(StatusType::firewalled,
                Loc::str("ui.status.firewall_shield", "Brannmur-skjold"), 3, 2);
            std::cout << Loc::str("ui.consumables.firewall_boost",
                "Du aktiverer en midlertidig sikkerhetspatch og får [Brannmur-skjold] (+2 AC) i 3 runder!") << "\n";
            break;
        }

        case itemEffect::none:
        default:
            std::cout << Loc::str("ui.consumables.nothing_happens",
                "Det skjer egentlig ingenting.") << "\n";
            break;
    }
}

bool drinkItem(player& p, std::vector<std::shared_ptr<item>>& inventory, const std::string& itemName) {
    std::string wanted = trimCopy(itemName).empty() ? "item_coffee_mug" : itemName;
    std::string wantedLower = toLowerNorwegian(wanted);

    // Hvis spilleren skriver 'drink water' / 'drikk vann' eller 'drink coffee' / 'drikk kaffe',
    // sjekk om en fylt kaffekopp i sekken inneholder nettopp den væsken!
    if (wantedLower == "vann" || wantedLower == "water" ||
        wantedLower == "kaffe" || wantedLower == "coffee") {
        for (const auto& invItem : inventory) {
            if (invItem && getItemId(*invItem) == "item_coffee_mug" && invItem->isFilled) {
                std::string c = toLowerNorwegian(trimCopy(invItem->contents));
                bool wantsWater = (wantedLower == "vann" || wantedLower == "water");
                bool hasWater   = (c == "vann" || c == "water");
                if (wantsWater == hasWater) {
                    wanted = "item_coffee_mug";
                    break;
                }
            }
        }
    }

    auto idxOpt = resolveInventoryItem(wanted, inventory,
        Loc::str("ui.consumables.drink_prompt", "Hvilken vil du drikke?"));
    if (!idxOpt) {
        return false;
    }

    auto it = inventory.begin() + *idxOpt;
    std::shared_ptr<item> selected = *it;
    std::string itemType = toLowerNorwegian(selected->type);

    if (itemType == "consumable" || itemType == "potion") {
        useConsumable(p, *selected);
        inventory.erase(it);
        return true;
    }

    if (getItemId(*selected) == "item_coffee_mug") {
        if (!selected->isFilled) {
            std::cout << Loc::str("ui.consumables.cup_empty",
                "Koppen er dessverre tom. Du må finne en kaffemaskin for å fylle den.") << "\n";
            return false;
        }

        std::string contentsLower = toLowerNorwegian(trimCopy(selected->contents));

        // 1. Vann i koppen
        if (contentsLower == "vann" || contentsLower == "water") {
            int healAmount = rollDice(4) + 1;
            p.playerHP = std::min(p.playerMaxHP, p.playerHP + healAmount);
            emptyContainer(*selected);

            std::cout << Loc::fmt("ui.consumables.water_sip",
                "Du tar en slurk lunkent springvann fra kaffekoppen. Forfriskende, om enn litt tamt. Du gjenvinner {heal} HP! (HP: {hp}/{maxHp})",
                {
                    {"heal", std::to_string(healAmount)},
                    {"hp", std::to_string(p.playerHP)},
                    {"maxHp", std::to_string(p.playerMaxHP)}
                }) << "\n";
            return true;
        }

        // 2. Dobbel espresso i koppen
        if (contentsLower == "dobbel espresso" || contentsLower == "double espresso") {
            emptyContainer(*selected);

            if (selected->isExplosiveCup) {
                int recoilDmg = rollDice(6);
                p.playerHP = std::max(1, p.playerHP - recoilDmg);
                p.playerMana = p.playerMaxMana;
                p.addEffect(StatusType::caffeineRush,
                    Loc::str("ui.status.overclocked_pulse", "OVERKLOKKET PULS"), 4, 4);
                p.addEffect(StatusType::focused,
                    Loc::str("ui.status.godlike_focus", "GUDDOMMELIG FOKUS"), 4, 4);

                std::cout << Loc::str("ui.consumables.explosive_espresso_1",
                    "DU DRIKKER DET?! Trykkbeholderen slipper ut et øredøvende *PSSSSHT!* rett ned i halsen din!") << "\n";
                std::cout << Loc::fmt("ui.consumables.explosive_espresso_2",
                    "Hjertet ditt slår i 300 BPM! Du tar {dmg} skade av rent sjokk (HP: {hp}/{maxHp}), men får FULL MANA og +4 på både angrep, skade og magi i 4 runder!",
                    {
                        {"dmg", std::to_string(recoilDmg)},
                        {"hp", std::to_string(p.playerHP)},
                        {"maxHp", std::to_string(p.playerMaxHP)}
                    }) << "\n";
            } else {
                int healAmount = 6 + selected->bonusHeal;
                p.playerHP = std::min(p.playerMaxHP, p.playerHP + healAmount);
                p.addEffect(StatusType::caffeineRush,
                    Loc::str("ui.status.caffeine_rush", "Koffeinsjokk"), 3, 2);
                std::cout << Loc::fmt("ui.consumables.double_espresso",
                    "Du styrter den doble espressoen fra koppen! (+{heal} HP og [Koffeinsjokk] i 3 runder)",
                    {{"heal", std::to_string(healAmount)}}) << "\n";
            }
            return true;
        }

        // 3. Vanlig kaffe i koppen
        int healAmount = kCoffeCupHeal + std::max(0, p.getModifier(p.con)) + selected->bonusHeal;
        if (p.spec == Specialization::Sysadmin) {
            healAmount += 3;
        }

        p.playerHP = std::min(p.playerMaxHP, p.playerHP + healAmount);
        int manaGain = selected->bonusMana;
        if (p.spec == Specialization::Backend) {
            manaGain += 3;
        }

        emptyContainer(*selected);
        std::cout << Loc::fmt("ui.consumables.coffee_sip",
            "Du tar en slurk rykende varm kaffe. Du får tilbake {heal} HP! (HP: {hp}/{maxHp})",
            {
                {"heal", std::to_string(healAmount)},
                {"hp", std::to_string(p.playerHP)},
                {"maxHp", std::to_string(p.playerMaxHP)}
            }) << "\n";

        if (manaGain > 0) {
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + manaGain);
            std::cout << Loc::fmt("ui.consumables.coffee_mana",
                "Koffeinet setter fart på spørringene dine (+{mana} Mana)!",
                {{"mana", std::to_string(manaGain)}}) << "\n";
        }
        return true;
    }

    std::cout << Loc::fmt("ui.consumables.cannot_drink",
        "Du kan ikke drikke {item}.", {{"item", selected->name}}) << "\n";
    return false;
}



