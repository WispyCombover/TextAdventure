#include "CombatRules.h"
#include "Utils.h"
#include "Localization.h"
#include <algorithm>
#include <iostream>

namespace {
    int rollAnimatedSum(const std::string& label, int count, int sides, bool crit, int flatBonus = 0) {
        int rolls = crit ? count * 2 : count;
        if (rolls <= 0) return flatBonus;

        std::vector<int> results;
        results.reserve(rolls);
        int total = 0;
        for (int i = 0; i < rolls; ++i) {
            int r = rollDice(sides);
            results.push_back(r);
            total += r;
        }

        std::string fullLabel = label + " (" + std::to_string(rolls) + "d" + std::to_string(sides) + ")";
        animateMultiDiceRoll(fullLabel, sides, results, flatBonus, 0);
        return total + flatBonus;
    }

    bool hasType(const std::vector<std::string>& list, const std::string& type) {
        std::string target = toLowerNorwegian(type);
        return std::any_of(list.begin(), list.end(), [&target](const std::string& entry) {
            return toLowerNorwegian(entry) == target;
        });
    }
}

int applyDamageModifiers(int baseDamage, const std::string& damageType, const monster& m) {
    if (damageType.empty() || baseDamage <= 0) return baseDamage;

    if (hasType(m.weaknesses, damageType)) {
        std::cout << "  -> " << Loc::fmt("ui.combat.weakness_hit",
            "SVAKHET! {monster} tåler {type} dårlig! (Dobbel skade)",
            {{"monster", m.name}, {"type", damageType}}) << "\n";
        return baseDamage * 2;
    }
    if (hasType(m.resistances, damageType)) {
        std::cout << "  -> " << Loc::fmt("ui.combat.resistance_hit",
            "RESISTANS! {monster} motstår {type}! (Halv skade)",
            {{"monster", m.name}, {"type", damageType}}) << "\n";
        return std::max(1, baseDamage / 2);
    }
    return baseDamage;
}

AttackRoll rollToHit(int attackBonus, int targetAC) {
    AttackRoll r;
    r.roll = rollDice(20);
    r.total = r.roll + attackBonus;
    r.crit = (r.roll == 20);
    r.fumble = (r.roll == 1);
    r.hit = r.crit || (!r.fumble && r.total >= targetAC);
    return r;
}

int playerMeleeAttackBonus(const player& p) {
    if (p.equippedWeapon && p.equippedWeapon->isRanged) {
        return playerThrowAttackBonus(p);
    }
    int bonus = p.playerLvl
        + p.attackFromEffects()
        + p.getModifier(p.str);
    if (p.hasFlag("perk_double_commit")) bonus += 1;
    return bonus;
}

int playerThrowAttackBonus(const player& p) {
    int bonus = p.playerLvl
        + p.attackFromEffects()
        + p.throwAttackFromEffects()
        + p.getModifier(p.dex);

    if (p.spec == Specialization::Frontend) {
        bonus += 2;
    }
    if (p.hasFlag("perk_double_commit")) bonus += 1;
    return bonus;
}

int monsterAttackBonus(const monster& m) {
    int bonus = m.level * 2;
    if (m.isUniqueBoss) {
        bonus += 2;
    }
    return bonus;
}

int rollPlayerMeleeDamage(const player& p, const monster& m, bool crit) {
    bool isRanged = (p.equippedWeapon && p.equippedWeapon->isRanged);

    int flatBonus = p.playerBaseDamage
        + p.damageFromEffects()
        + (isRanged ? p.getModifier(p.dex) : p.getModifier(p.str));

    if (!isRanged && p.spec == Specialization::Sysadmin) {
        flatBonus += 2;
    } else if (isRanged && p.spec == Specialization::Frontend) {
        flatBonus += 2;
    }

    if (!p.equippedWeapon) {
        return applyDamageModifiers(flatBonus, "bludgeoning", m);
    }

    if (p.hasFlag("perk_double_commit")) flatBonus += 2;
    if (p.hasFlag("perk_middle_manager")) flatBonus = std::max(0, flatBonus - 1);

    const item& w = *p.equippedWeapon;
    int primaryDmg = rollAnimatedSum(
        Loc::str("ui.combat.weapon_damage_label", "Våpenskade"),
        w.damageDiceCount, w.damageDiceSides, crit, flatBonus);
    int totalDamage = applyDamageModifiers(primaryDmg, w.damageType, m);

    if (w.extraDiceCount > 0) {
        if (!w.isContainer || w.isFilled) {
            int extraDmg = rollAnimatedSum(
                Loc::fmt("ui.combat.extra_damage_label", "Ekstraskade ({type})", {{"type", w.extraDamageType}}),
                w.extraDiceCount, w.extraDiceSides, crit, 0);
            totalDamage += applyDamageModifiers(extraDmg, w.extraDamageType, m);
        }
    }
    return totalDamage;
}


int rollPlayerThrowDamage(const player& p, const item& thrownItem, const monster& m, bool crit) {
    int flatBonus = p.getModifier(p.dex) + p.damageFromEffects();
    if (p.spec == Specialization::Frontend) {
        flatBonus += 2;
    }

    int diceCount = (thrownItem.damageDiceCount > 0) ? thrownItem.damageDiceCount : 1;
    int diceSides = (thrownItem.damageDiceSides > 0) ? thrownItem.damageDiceSides : 4;
    std::string dmgType = thrownItem.damageType.empty() ? "bludgeoning" : thrownItem.damageType;

    int baseDmg = rollAnimatedSum(
        Loc::str("ui.combat.throw_damage_label", "Kasteskade"),
        diceCount, diceSides, crit, flatBonus);
    int totalDamage = applyDamageModifiers(std::max(1, baseDmg), dmgType, m);

    if (thrownItem.extraDiceCount > 0) {
        if (getItemId(thrownItem) != "item_coffee_mug" || thrownItem.isFilled) {
            int extraDmg = rollAnimatedSum(
                Loc::fmt("ui.combat.extra_damage_label", "Ekstraskade ({type})", {{"type", thrownItem.extraDamageType}}),
                thrownItem.extraDiceCount, thrownItem.extraDiceSides, crit, 0);
            totalDamage += applyDamageModifiers(extraDmg, thrownItem.extraDamageType, m);
        }
    }
    return totalDamage;
}

int rollMonsterDamage(const monster& m, bool crit) {
    int rolled = rollAnimatedSum(
        Loc::fmt("ui.combat.monster_damage_label", "{monster} skade", {{"monster", m.name}}),
        m.damageDiceCount, m.damageDiceSides, crit, m.attackDamage);
    return std::max(0, rolled);
}

bool rollSavingThrow(const player& p, const std::string& stat, int dc) {
    int statVal = 10;
    std::string label = "STAT";

    if (stat == "str") { statVal = p.str; label = "STR"; }
    else if (stat == "dex") { statVal = p.dex; label = "DEX"; }
    else if (stat == "con") { statVal = p.con; label = "CON"; }
    else if (stat == "int") { statVal = p.intel; label = "INT"; }

    int roll = rollDice(20);
    int mod = p.getModifier(statVal);
    int total = roll + mod;
    bool success = (roll == 20) || (roll != 1 && total >= dc);

    animateDiceRoll("  [" + label + " Saving Throw]", 20, roll, mod, dc);

    return success;
}

