#pragma once
#include <string>
#include <vector>

enum ArmourSlot {
    SlotNone = 0,
    SlotHead = 1,
    SlotBody = 2,
    SlotArms = 3,
    SlotLegs = 4,
    SlotOffHandShield = 5
};

enum class itemEffect {
    none,
    healHp,             //Gjenoppretter HP med rollDice
    restoreMana,        //Gjenoppretter Mana med rollDice
    caffeineRush,       //Midlertidig buff (haste? bonus på hit-dice, dmg og AC?)
    sugarCrash,         //Skader spilleren litt (gammel smultring / utgått brus / etc)
    focusBoost,         //Gir statusType::focused (+2 spell i 3 runder)
    firewallBoost       //Gir statusType::firewalled (+2AC i 3 runder)
};

struct Recipe {
    std::string id;         // OK. Begynner å preppe med sikte på Steam
    std::string ingredient1;
    std::string ingredient2;
    std::string resultItem;
    std::string craftText;
    std::string category = "Feltarbeid & MacGyver";   
    std::string requiredScenery = "";                   // Tom = kan lages overalt, ellers kreves scenery-nøkkel i rommet
    std::string stationName = "";                       // Visningsnavn i oppskriftsboka (f.eks. "Din arbeidsstasjon (skrivebord)")
    std::string hint = "";                              // Viser et kryptisk hint i oppskriftsboka før den er oppdaget
};

struct item {
    std::string id;     // OK. Begynner å preppe med sikte på Steam
    std::string name;
    std::vector<std::string> aliases;
    std::string description;
    int value = 0;
    std::string currency = "kB";
    std::string type;   // "weapon", "armour", "consumable"
    int damageDiceSides = 0;
    int damageDiceCount = 0;
    std::string damageType;
    int extraDiceSides = 0;
    int extraDiceCount = 0;
    std::string extraDamageType = "";

    //Rustning
    int acBonus = 0;
    int equipSlot = SlotNone;

    // Consumable / Potion stats
    itemEffect effect = itemEffect::none;
    int effectDiceSides = 0;
    int effectDiceCount = 0;
    int effectFlatBonus = 0;        //F.eks +2 (D&D Health potion: 2d4 + 2)
    std::string consumeText = "";   //Custom flavour text for når den drikkes/spises

    bool isFilled = false;
    bool throwable = false;
    bool isQuestItem = false;  //Sett denne til true på kritiske items
    bool isContainer = false;
    std::string contents = "";
    std::string emptyDescription = "";  //Husker koppens description
    int bonusHeal = 0;
    int bonusMana = 0;
    bool isExplosiveCup = false;        //Kpop 13 - Eksplosiv med dobbel espresso

    std::string throwHitText = "";          //Melding ved treff (tom = standardmelding)
    std::string throwFilledText = "";       //Melding dersom isContainer && isFilled
    std::string throwEmptyText = "";        //Melding dersom isContainer && !isFilled
    int throwAcReduction = 0;               //F.eks 2 for glatt gulv - AOE
    std::string throwAcReductionText = "";  //Melding når AC reduseres
    bool destroyOnThrow = false;            //True dersom det er engangsting
    std::string hazardName = "";
    int hazardDiceCount = 0;
    int hazardDiceSides = 4;
    std::string hazardDamageType = "";
    int hazardCharges = 0;
    int breakChancePercent = 100;
    bool spawnsHazardOnThrow = false;
    std::string teachesSpell = "";          //Brukes kun av item->type 'spellpage'
    bool isRanged = false;
    int ammo = 0;
    int maxAmmo = 0;

    //Damage over time (DOT)
    std::string dotName = "";   //"Burning", "Bleed", "Poisoned"...
    int dotTurns = 0;
    int dotDiceCount = 0;
    int dotDiceSides = 0;
    std::string dotDamageType = ""; //"Fire", "Poison", "Slashing"

    std::string teachesRecipe = ""; //Kan spre oppskrifter rundt omkring som spilleren kan finne
};

const std::vector<Recipe>& recipeList();
const Recipe* findRecipe(const std::string& itemA, const std::string& itemB);
const Recipe* findRecipeByResult(const std::string& resultName);
const std::vector<item>& itemList();
item getItem(const std::string& name);
bool itemExists(const std::string& name);
void inspectItem(const item& it);
bool fillContainer(item& it, const std::string& liquid);
void emptyContainer(item& it);