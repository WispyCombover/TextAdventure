#define NOMINMAX
#pragma once
#include <string>
#include <memory>
#include <vector>
#include <iostream>
#include <algorithm>
#include "Item.h"
#include "Localization.h"
#include <map>
#include <set>

class Room;

enum class StatusType {
    caffeineRush,           // +2 på hit-dice og dmg
    focused,                // +2 på spell-attack / redusert manakost
    sugarCrash,
    firewalled,
    chrooted,              // -2 på hit-dice
    kpiEvaluated,          // -2 angrep, -1 AC (Erke-Fasilitatoren)
    segfaulted,            // -2 AC (Rogue Pointer)
    paperCut,              // -1 skade / blødning (The Paper Jam)
    tangled,               // -2 DEX / -2 kastevåpen og AC (Stale Backup Tape)
    scopeCreeped,          // -1 mana-regenerering eller -2 INT-spells (final_v3_ENDELIG(2).docx)
    buriedInPaper,         // -2 angrep og -2 AC (The Retention Policy)
    sqlInjected,           // Tar ekstra skade / mister 2 AC (Bobby Tables)
    spaghettiLocked,       // -3 angrep (The Legacy Monolith)
    crunchPanicked,         // -2 på alle angrep og -2 AC (The Deadline Monster)
    dazzled
};

struct StatusEffect {
    StatusType type;
    std::string name;
    int turnsRemaining;
    int magnitude;          // Styrke på effekt (+2 f.eks)
};

struct DotEffect {
    std::string name;       //"Burning", "Poisoned", "Bleed"
    int turnsRemaining = 0;
    int diceCount = 1;
    int diceSides = 4;
    std::string damageType; //"fire", "poison", "piercing"
};

struct StatusProfile {
    int attack = 0;         //Treffsjanse - både melee og ranged
    int throwAttack = 0;    //Treffsjanse kun kastevåpen
    int damage = 0;         //Skadebonus - både melee og ranged
    int spell = 0;          //Spell-dmg bonus
    int ac = 0;             
    int damageTaken = 0;    // Debuff - tar ekstra skade
};

const StatusProfile* statusProfile(StatusType type);
std::string describeEffect(const StatusEffect& e);

//inline constexpr int kXpToLevelUp[] = {25, 60, 110, 170};
int xpNeededForLevel(int level);

enum class Background {
    None,
    SelfTaught,         //Selvlært koder ( INT / DEX )
    Support,            //Drift og support ( STR / CON )
    Student  ,           //Informatikkstudent ( CON / INT)
    NepotismHire,
    VibeCoder
};

enum class Specialization {
    None,
    Backend,
    Frontend,
    Sysadmin,
    AgileCoach,
    PRConsultant
};

struct player {
    std::string name;  //Trenger en start game funksjon som ber om spillerens navn
    int playerLvl = 1;
    int playerXP = 0;
    int playerHP = 26;  //Man starter på level 1, men kanskje 20HP er lavt?
    int playerMaxHP = 26;
    long long dataBalanceKB = 1536;  //Spilleren starter med 1.5MB (om det er for lite/mye kan vi justere)
    int playerBaseDamage = 2;
    int xpToNextLevel = 100;
    int playerAC = 10;

    int playerMana = 12;
    int playerMaxMana = 12;
    int caffeineTurns = 0;
    bool sudoActive = false;   //Settes av sudo, forbrukes av spell
    std::shared_ptr<item> equippedWeapon = nullptr;
    std::set<std::string> knownSpells;      //Selvforklarende - kjente spells
    std::set<std::string> knownRecipes;
    std::vector<StatusEffect> activeEffects;
    std::set<std::string> seenMonsters;     //Møtt i kamp (Låser opp oppførng i logboken + ASCII)
    std::set<std::string> defeatedMonsters;  //Beseiret (Låser opp feltnotat og svakheter)
    std::set<std::string> discoveredTriggers;  //Har utløst en trigger i kamp (Låser opp feltnotat og svakheter)

    // === STATS ===
    int str = 10;
    int dex = 10;
    int con = 10;
    int intel = 10;

    Background background = Background::None;
    Specialization spec = Specialization::None;

    int restCooldown = 0;
    int pcFriedTicks = 0;

    std::set<std::string> flags;
    bool hasFlag(const std::string& f) const { return flags.count(f) > 0; }
    void setFlag(const std::string& f) { flags.insert(f); }
    void clearFlag(const std::string& f) { flags.erase(f); }

    void rest(bool isSafeZone);
    void chooseBackground();
    void chooseSpecialization();

    void chooseSeniorPerk();
    bool hasChosenSeniorPerk() const {
        return hasFlag("perk_double_commit") ||
               hasFlag("perk_root_cache") ||
               hasFlag("perk_ergonomic_stance") ||
               hasFlag("perk_middle_manager") ||
               hasFlag("perk_caffeine_overload");
    }

    int getModifier(int statValue) const {
        const int d = statValue - 10;
        return d >= 0 ? d / 2 : -((1 - d) / 2);
    }


    void addEffect(StatusType type, const std::string& name, int turns, int magnitude) {
        for (auto& eff : activeEffects) {
            if (eff.type == type) {
                eff.turnsRemaining = (std::max)(eff.turnsRemaining, turns);
                return;
            }
        }
        activeEffects.push_back({type, name, turns, magnitude});
    }

    std::vector<DotEffect> activeDots;

    void addDot(const std::string& name, int turns, int diceCount, int diceSides, const std::string& dmgType) {
        for (auto& d : activeDots) {
            if (d.name == name) {
                d.turnsRemaining = (std::max)(d.turnsRemaining, turns);
                return;
            }
        }
        activeDots.push_back({ name, turns, diceCount, diceSides, dmgType });
    }

    //Sjekk om spilleren har en aktiv effekt
     void tickEffects() {
        bool crashPending = false;

        for (auto it = activeEffects.begin(); it != activeEffects.end(); ) {
            if (--it->turnsRemaining <= 0) {
                std::cout << Loc::fmt("ui.player.effect_expired",
                    "[Status] Effekten '{name}' har gått ut.",
                    { {"name", it->name} }) << "\n";
                if (it->type == StatusType::caffeineRush) crashPending = true;
                it = activeEffects.erase(it);
            } else {
                ++it;
            }
        }

        if (crashPending) {
            std::cout << Loc::str("ui.player.sugar_crash_triggered",
                "[Status] Hendene dine skjelver... Du får [Sukkerkrasj] (-2 angrep) i 1 runde!") << "\n";
            addEffect(StatusType::sugarCrash,
                Loc::str("ui.status.sugar_crash", "Sukkerkrasj"), 1, -2);
        }
    }

    // Samlet effekt av alle aktive statuser, fra statusProfile()-tabellen
    int attackFromEffects() const      { return effectTotal(&StatusProfile::attack); }
    int throwAttackFromEffects() const { return effectTotal(&StatusProfile::throwAttack); }
    int damageFromEffects() const      { return effectTotal(&StatusProfile::damage); }
    int spellFromEffects() const       { return effectTotal(&StatusProfile::spell); }
    int acFromEffects() const          { return effectTotal(&StatusProfile::ac); }
    // Skade spilleren tar fra et monster, justert for statuser som sqlInjected. Aldri under 0.
    int adjustIncomingDamage(int damage) const {
        return (std::max)(0, damage - effectTotal(&StatusProfile::damageTaken));
    }

    int effectTotal(int StatusProfile::* field) const {
        int total = 0;
        for (const auto& eff : activeEffects) {
            if (const StatusProfile* prof = statusProfile(eff.type)) {
                total += (eff.magnitude * (prof->*field)) / 2;
            }
        }
        return total;
    }

    int getEffectBonus(StatusType type) const {
        for (const auto& eff : activeEffects) {
            if (eff.type == type) {
                return eff.magnitude;
            }
        }
        return 0;
    }

    Room* lastRoom = nullptr;

    //koden ligger i player.cpp - viser til funksjonen her
    void gainXp(int amount);
    void applyLevelUp();

    std::map<int, std::shared_ptr<item>> equippedArmour;

    int getTotalAC() const;

    bool wearsPatagoniaVest() const;

    std::string getBackgroundName() const;
    std::string getSpecializationName() const;
    void printStats() const;

    bool godMode = false;
    int failedGodModeAttempts = 0;

    void respec();
};