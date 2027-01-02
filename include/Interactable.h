#pragma once
#include <memory>
#include <string>
#include <vector>

class Room;
struct player;
struct item;

// Feltrekkefølgen MÅ følges i designated initializers: verbs, requiresItem, ...
struct InteractSolution {
    std::vector<std::string> verbs;     // Treffer dersom input inneholder ett av ordene. Tom = passer alltid
    std::string requiresItem = "";      // Må ligge i sekken
    bool consumesItem = false;          // Fjernes fra sekken ved suksess

    std::string stat = "";              // "str", "dex", "con" eller "int". Tom = ingen sjekk
    int dc = 0;                         // d20 + modifier må være >= dc
    int failDamage = 0;                 // HP tapt ved feil (aldri under 1)

    std::string startText = "";         // Skrives før sjekken. {roll} og {dc} fylles inn
    std::string successText = "";
    std::string failText = "";          // Skrives ved mislykket sjekk. {roll} og {dc} fylles inn

    long long costKB = 0;
    std::string giveItem = "";
    std::string forbidsItem = "";
    int maxItemCount = 0;

    std::string failSpawnMonsterName = "";
    int failSpawnMonsterLevel = 0;
    std::vector<std::string> setsFlags;
    std::string requiresFlag = "";
    std::string forbidsFlag = "";
};

// Endrer en scenery-beskrivelse når puzzlet er løst
struct SceneryChange {
    std::vector<std::string> aliases;
    std::string text;
};


// Feltrekkefølgen MÅ følges i designated initializers.
struct Interactable {
    std::string id;                             // Unik, brukes i lagringsfilen (flagget "solved:<id>")
    std::vector<std::string> nouns;             // Input som inneholder ett av disse ordene sikter på denne
    std::vector<std::string> commands;          // Hele kommandoer som også teller (f.eks. "fiks")
    std::string requiresFlag = "";              // Kun tilgjengelig når spilleren har dette flagget
    std::string lockedText;

    std::vector<InteractSolution> solutions;
    std::string noSolutionText = "";            // Når ingen løsning passer (mangler f.eks. gjenstand)

    std::string alreadySolvedText = "";
    std::string solvedText = "";                // Skrives når puzzlet løses
    std::vector<std::string> rewardItems;       // Havner på gulvet i rommet
    std::string rewardText = "";
    int rewardXp = 0;
    std::vector<std::string> setsFlags;         // Ekstra flagg som settes ved løsning
    std::vector<SceneryChange> sceneryAfter;    // Scenery som endres ved løsning (også etter lasting)

    std::string solvedFlagName() const { return "solved:" + id; }

    bool rewardsToInventory = false;
    std::vector<std::string> teachesSpells;

    std::string spawnMonsterName = "";
    int spawnMonsterLevel = 0;

    bool repeatable = false;
};

enum class InteractMode {
    Any,                // Alle løsninger kan treffe (også de uten verbs)
    ExplicitVerbsOnly   // Kun løsninger med eksplisitte verbs. Brukes FØR innebygde kommandoer
};


bool tryInteract(player& p, Room& room, std::vector<std::shared_ptr<item>>& inventory, const std::string& lowerInput,
                 InteractMode mode = InteractMode::Any);


void applySolvedState(Room& room, const player& p);
