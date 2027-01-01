#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Player.h"
#include "Room.h"
#include "Monster.h"
#include "Item.h"

enum class spellSpecial {
    None,
    Sudo,           //Neste spell koster 0 mana og kan ikke fumble
    KillNine,       //Dreper svake monstre øyeblikkelig
    RmRf,           //Massiv skade, men sletter inventaret (unntatt quest-items)
    Escape,         //Flykter tilbake til forrige rom (ssh)
    Identify,       //Viser monsterets stats (ls -la)
    Ping,           //Sjekker nabo-rom for monstre
    Grep,           //Lister opp ting i rommet
    Nmap,           //Monstre i nabo-rom + skjulte ting her
    Locate,         //Gjenstander i nabo-rom
    Sandwich,       //Heler kun hvis sudo er aktiv
    ForkBomb,       //Legger ut en skadelig hazard i rommet
    KillStop,       //Time Stop (stuns target for 2 turns + restores mana)
    DropDatabase,   //Meteor Swarm (massive damage + strips AC + costs kB)
    SudoWish,       //Wish (once per game full heal, buffs, massive damage, post-combat hangover)
    Nice            
};


struct spell {
    std::string name;
    std::string description;
    int level = 1;
    int manaCost = 0;

    int damageDiceCount = 0;
    int damageDiceSides = 0;
    int healDiceCount = 0;
    int healDiceSides = 0;
    int acReduction = 0;        //Reduserer monster AC
    int targetDamageBoost = 0;  //Buff til monster
    int recoilDamage = 0;       //Skade på caster
    std::string damageType = "";

    std::string requiresItem = "";                  //Krever en item i sekken
    StatusType statusType = StatusType::focused;    //Status på spiller
    std::string statusName = "";
    int statusTurns = 0;
    int statusMagnitude = 0;

    bool needsTarget = false;
    spellSpecial special = spellSpecial::None;
    std::string castMessage;
    std::string fizzleMessage;  //Når man ikke har nok mana
};

enum class castResult {
    NotFound,
    NoSpellbook,
    LevelTooLow,
    NoMana,
    NoTarget,
    Cast,           //Great success! Runden er brukt
    Fumbled,        //Segfault! Runden er brukt
    Escaped,        //Spilleren flyktet
    PlayerDied,
    MissingItem
};

const std::vector<spell>& spellList();
const spell* findSpell(const std::string& name);

bool hasSpellbook(const std::vector<std::shared_ptr<item>>& inventory);
bool isSpellKnown(const player& p, const spell& s);
bool readSpellPage(player& p, std::vector<std::shared_ptr<item>>& inventory, const std::string& itemName);

void listSpells(const player& p, const std::vector<std::shared_ptr<item>>& inventory);

//Target kan være nullptr utenfor kamp
castResult castSpell(
    player& p,
    const std::string& spellName,
    monster* target,
    Room* currentRoom, // Fjernet 'const' her
    std::vector<std::shared_ptr<item>>& inventory,
    const std::vector<std::unique_ptr<Room>>* allRooms = nullptr
);

inline bool spellUsedTurn(castResult r) {
    return r == castResult::Cast || r == castResult::Fumbled || r == castResult::Escaped || r == castResult::PlayerDied;
}

