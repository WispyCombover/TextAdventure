#pragma once
#include <string>
#include <map>
#include <vector>
#include <memory>
#include <optional>
#include "Item.h"
#include "Player.h"

enum class TriggerEffect {
    None,
    Enrage,             // +dmg, -AC (aggresjon)
    Stunned,            // Mister neste runde ... kanskje -AC?
    Vulnerable,         // Får en ny weakness, eller bare dropp i AC
    SelfDestruct        // Monsteret selvdestruerer i frustrasjon
};

struct PhraseTrigger {
    std::string phrase = "";
    std::string message = "";
    std::string asciiArt = "";          // Spesial-ASCII som vises når triggeren slår til!
    std::string mimirComment = "";      // Valgfri reaksjon fra Mimir
    TriggerEffect effect = TriggerEffect::None;
    int damageMod = 0;                  // Endring i dmg
    int acMod = 0;                      // Endring i AC
    int xpBonus = 0;                    // Ekstra XP for å ha knekt koden
    std::string addedWeakness = "";     // Valgfri weakness
    bool triggered = false;
};

struct lootEntry {
    item dropItem;
    int dropChancePercent;  // 1 - 100
};

struct bossAbility {
    std::string name;
    std::string message;
    int cooldown = 0;
    int currentCooldown = 0;
    int damageDiceCount = 0;
    int damageDiceSides = 0;
    int bonusDamage = 0;
    std::string damageType;

    // Saving throw (tom saveStat = treffer automatisk)
    std::string saveStat;      // f.eks. "int", "con", "dex", "str"
    int saveDC = 0;            // f.eks. 13
    std::string saveSuccessText;
    std::string saveFailText;

    //Status debuff - valgfri
    StatusType statusType = StatusType::focused;
    std::string statusName;
    int statusTurns = 0;
    int statusMagnitude = 0;
};

struct monster {
    std::string id;             // OK. Begynner å preppe med sikte på Steam
    std::string name;
    std::vector<std::string> aliases;
    std::string description;
    int level;
    int hp;
    int maxHp;
    int attackDamage;           //Fast bonus som legges til terningkast. Kan være 0 eller negativ
    int damageDiceCount = 0;    //Damage dice = damageDiceCount d damageDiceSides + attackDamage
    int damageDiceSides = 0;
    int xpReward;
    int monsterAC;
    std::vector<std::string> weaknesses;        //Slik kan ekstra damagtypes faktisk ha noe å si, og valg av våpen blir et strategisk poeng
    std::vector<std::string> resistances;
    std::string attackMessage;
    bool isUniqueBoss = false;

    //LOOT
    long long minDataReward = 0;  // I ant kB
    long long maxDataReward = 0;  // I ant kB
    std::string asciiArt;      // Liten 4-6 linjers ASCII-skisse
    std::string fieldNote;     // Morsom "tidbit" til logboken
    std::vector<lootEntry> lootTable;

    std::optional<bossAbility> specialMove;

    std::optional<PhraseTrigger> phraseTrigger;
    int dc = 0;



};

inline double averageDamage(const monster& m) {
    return m.attackDamage + m.damageDiceCount * (m.damageDiceSides +1) / 2.0;
}

inline std::string damageText(const monster& m) {
    std::string s;
    if (m.damageDiceCount > 0) s = std::to_string(m.damageDiceCount) + "d" + std::to_string(m.damageDiceSides);
    if (m.attackDamage != 0 || s.empty()) {
        if (!s.empty() && m.attackDamage > 0) s += "+";
        s += std::to_string(m.attackDamage);
    }
    return s;
}

class monsterManual {
    private:
        std::map<int, std::vector<monster>> blueprintDatabase;
    
    public:
        monsterManual();
        std::unique_ptr<monster> getMonsterBlueprint(int level, const std::string& name);
        std::unique_ptr<monster> getRandomMonster(int level);
        const std::map<int, std::vector<monster>>& blueprints() const { return blueprintDatabase; }
};

void printBestiary(const player& p);