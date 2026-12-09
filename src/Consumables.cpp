#include "Consumables.h"
#include "Utils.h"
#include <algorithm>
#include <iostream>

namespace {
    constexpr int kCoffeCupHeal = 7;       //HP fra full kaffekopp - ned til 8 fra 10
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
            std::cout << "Du gjenvinner " << (p.playerHP - oldHp) << " HP! (" << p.playerHP << "/" << p.playerMaxHP << ")\n";
            break;
        }

        case itemEffect::restoreMana: {
            int oldMana = p.playerMana;
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + amount);
            std::cout << "Du gjenvinner " << (p.playerMana - oldMana) << " Mana! (" << p.playerMana << "/" << p.playerMaxMana << ")\n";
            break;
        }

        case itemEffect::caffeineRush: {
            p.playerHP = std::min(p.playerMaxHP, p.playerHP + amount);
            p.addEffect(StatusType::caffeineRush, "Koffeinsjokk", 3, 2);
            std::cout << "Du får +" << amount << " HP og [Koffeinsjokk] (+2 angrep/skade) i 3 runder!\n";
            break;
        }
        
        case itemEffect::sugarCrash: {
            p.playerHP = std::max(0, p.playerHP - amount);
            p.addDot("Poisoned", 3, 1, 4, "poison");
            std::cout << ui::RED << "Du tar " << amount << " skade og blir [Poisoned] (1d4 skade i 3 runder)! ("
                      << p.playerHP << "/" << p.playerMaxHP << ")" << ui::RESET << "\n";
            break;
        }


        case itemEffect::focusBoost: {
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + amount);
            p.addEffect(StatusType::focused, "Hyperfokus", 3, 2);
            std::cout << "Du gjenvinner " << amount << " Mana og får [Hyperfokus] (+2 på magi) i 3 runder!\n";
            break;
        }

        case itemEffect::firewallBoost: {
            p.addEffect(StatusType::firewalled, "Brannmur-skjold", 3, 2);
            std::cout << "Du aktiverer en midlertidig sikkerhetspatch og får [Brannmur-skjold] (+2 AC) i 3 runder!\n";
            break;
        }

        case itemEffect::none:
        default:
            std::cout << "Det skjer egentlig ingenting.\n";
            break;
    }
}

bool drinkItem(player& p, std::vector<std::shared_ptr<item>>& inventory, const std::string& itemName) {
    std::string wanted = toLowerNorwegian(itemName.empty() ? "kaffekopp" : itemName);

    auto it = std::find_if(inventory.begin(), inventory.end(), [&wanted](const std::shared_ptr<item>& i) { return toLowerNorwegian(i->name) == wanted; });
    if (it == inventory.end()) {
        std::cout << "Du har ingen '" << wanted << "' i sekken.\n";
        return false;
    }

    std::shared_ptr<item> selected = *it;

    if (selected->type == "consumable") {
        useConsumable(p, *selected);
        inventory.erase(it);
        return true;
    }

        if (toLowerNorwegian(selected->name) == "kaffekopp") {
        if (!selected->isFilled) {
            std::cout << "Koppen er dessverre tom. Du må finne en kaffemaskin for å fylle den.\n";
            return false;
        }

        // Spesialhåndtering hvis koppen er fylt med dobbel espresso!
        if (selected->contents == "dobbel espresso") {
            emptyContainer(*selected);

            if (selected->isExplosiveCup) {
                int recoilDmg = rollDice(6);
                p.playerHP = std::max(1, p.playerHP - recoilDmg); // Overlever på 1 HP så man ikke dør av en slurk
                p.playerMana = p.playerMaxMana;
                p.addEffect(StatusType::caffeineRush, "OVERKLOKKET PULS", 4, 4);
                p.addEffect(StatusType::focused, "GUDDOMMELIG FOKUS", 4, 4);

                std::cout << "DU DRIKKER DET?! Trykkbeholderen slipper ut et øredøvende *PSSSSHT!* rett ned i halsen din!\n";
                std::cout << "Hjertet ditt slår i 300 BPM! Du tar " << recoilDmg << " skade av rent sjokk (HP: " << p.playerHP << "/" << p.playerMaxHP << "), men får FULL MANA og +4 på både angrep, skade og magi i 4 runder!\n";
            } else {
                int healAmount = 6 + selected->bonusHeal;
                p.playerHP = std::min(p.playerMaxHP, p.playerHP + healAmount);
                p.addEffect(StatusType::caffeineRush, "Koffeinsjokk", 3, 2);
                std::cout << "Du styrter den doble espressoen fra koppen! (+" << healAmount << " HP og [Koffeinsjokk] i 3 runder)\n";
            }
            return true;
        }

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
        std::cout << "Du tar en slurk rykende varm kaffe. Du får tilbake " << healAmount << " HP! (HP: " << p.playerHP << "/" << p.playerMaxHP << ")\n";

        if (manaGain > 0) {
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + manaGain);
            std::cout << "Koffeinet setter fart på spørringene dine (+" << manaGain << " Mana)!\n";
        }
        return true;
    }


    std::cout << "Du ikan ikke drikke " << selected->name << ".\n";
    return false;
}

