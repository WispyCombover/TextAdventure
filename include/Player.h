#define NOMINMAX
#pragma once
#include <string>
#include <memory>
#include <vector>
#include <iostream>
#include <algorithm>
#include "Item.h"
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
    crunchPanicked         // -2 på alle angrep og -2 AC (The Deadline Monster)
};

struct StatusEffect {
    StatusType type;
    std::string name;
    int turnsRemaining;
    int magnitude;          // Styrke på effekt (+2 f.eks)
};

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
    int playerHP = 20;  //Man starter på level 1, men kanskje 20HP er lavt?
    int playerMaxHP = 20;
    long long dataBalanceKB = 1024;  //Spilleren starter med 1MB (om det er for lite/mye kan vi justere)
    int playerBaseDamage = 2;
    int xpToNextLevel = 35;
    int playerAC = 10;

    int playerMana = 10;
    int playerMaxMana = 10;
    int caffeineTurns = 0;
    bool sudoActive = false;   //Settes av sudo, forbrukes av spell
    std::shared_ptr<item> equippedWeapon = nullptr;
    std::set<std::string> knownSpells;      //Selvforklarende - kjente spells
    std::vector<StatusEffect> activeEffects;
    std::set<std::string> seenMonsters;     //Møtt i kamp (Låser opp oppførng i logboken + ASCII)
    std::set<std::string> defeatedMonsters;  //Beseiret (Låser opp feltnotat og svakheter)

    // === STATS ===
    int str = 10;
    int dex = 10;
    int con = 10;
    int intel = 10;

    Background background = Background::None;
    Specialization spec = Specialization::None;

    int restCooldown = 0;
    // Generelle verdens- og puzzle-flagg. Lagres i lagringsfilen.
    // Konvensjon: "solved:<interactable-id>" settes automatisk når et puzzle løses.
    std::set<std::string> flags;
    bool hasFlag(const std::string& f) const { return flags.count(f) > 0; }
    void setFlag(const std::string& f) { flags.insert(f); }

    void rest(bool isSafeZone);
    void chooseBackground();
    void chooseSpecialization();


    int getModifier(int statValue) const {
        return (statValue - 10) / 2;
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

    //Sjekk om spilleren har en aktiv effekt
    void tickEffects() {
        bool crashPending = false;

        for (auto it = activeEffects.begin(); it != activeEffects.end(); ) {
           
            if (--it->turnsRemaining <= 0) {
                std::cout << "[Status] Effekten '" << it->name << "' har gått ut.\n";
                if (it->type == StatusType::caffeineRush) crashPending = true;
                it = activeEffects.erase(it);
            } else {
                ++it;
            }
        }

        if (crashPending) {
            std::cout << "[Status] Hendene dine skjelver... Du får [Sukkerkrasj] (-2 angrep) i 1 runde!\n";
            addEffect(StatusType::sugarCrash, "Sukkerkrasj", 1, -2);
        }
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

    std::string getBackgroundName() const;
    std::string getSpecializationName() const;
    void printStats() const;

    bool godMode = false;
};