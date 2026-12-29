#include "saveLoad.h"
#include "Monster.h"
#include "NPC.h"
#include "Spells.h"
#include "Interactable.h"
#include "Utils.h"
#include "SteamIntegration.h"
#include "Combat.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <system_error>

namespace {

constexpr const char* kSaveFile            = "savefile.txt";
constexpr const char* kSaveMagic           = "MIMIRSAVE";
constexpr int         kSaveVersion         = 13;   // Versjonering (11: ammunisjon på gjenstander + discoveredTriggers)
constexpr int         kMinSupportedVersion = 10;   // Eldre lagringsfiler (v10) kan fortsatt lastes
constexpr int         kArmourSlots         = 5;    // slot 1..5 - se ArmourSlot i Item.h

// ===================== LAGRINGSFIL DATA =====================

struct ItemSave {
    std::string name;
    std::string contents;
    std::string emptyDescription;
    int  bonusHeal       = 0;
    int  bonusMana       = 0;
    int  damageDiceSides = 0;
    int  value           = 0;
    bool isExplosiveCup  = false;
    int  ammo            = -1;   // -1 = ikke lagret (v10-fil): behold gjenstandens standardverdi
};

struct NpcSave {
    std::string name;
    std::string given;
    std::vector<ItemSave> shop;
    int questState = 0;
};

struct DoorSave {
    std::string id;
    bool isOpen   = false;
    bool isLocked = false;
};

struct RoomSave {
    std::string id;                 // Room::id (ikke visningsnavnet)
    bool visited    = false;
    bool hasMonster = false;
    std::string monsterName;
    int monsterLevel = 0;
    int monsterHp    = 0;
    std::vector<ItemSave>    items;
    std::vector<std::string> hiddenKeys;   // skjulte gjenstander som ennå ikke er funnet
    std::vector<NpcSave>     npcs;
};

struct SaveData {
    std::string name;
    int level      = 1;
    int xp         = 0;
    int xpToNext   = 100;
    int hp         = 20;
    int maxHp      = 20;
    int mana       = 10;
    int maxMana    = 10;
    int baseDamage = 2;
    int ac         = 10;
    long long dataKB = 0;
    std::string room;

    std::vector<ItemSave> inventory;
    int weaponIdx = -1;
    int armourIdx[kArmourSlots] = {-1, -1, -1, -1, -1};

    std::vector<DoorSave> doors;
    std::vector<RoomSave> rooms;
    std::vector<std::string> spells;

    int str        = 10;
    int dex        = 10;
    int con        = 10;
    int intel      = 10;
    int background = 0;
    int spec       = 0;

    std::vector<std::string> flags;   // Player::flags
    int restCooldown = 0;
    int pcFriedTicks = 0;
    int failedGodModeAttempts = 0;

    std::vector<std::string> seenMonsters;
    std::vector<std::string> defeatedMonsters;
    std::vector<std::string> discoveredTriggers;
    std::vector<std::string> knownRecipes;
};

// ===================== LASTING =====================

class Reader {
public:
    explicit Reader(std::istream& in) : in_(in) {}

    std::string line() {
        std::string s;
        if (!std::getline(in_, s)) {
            ok_ = false;
            return "";
        }
        if (!s.empty() && s.back() == '\r') {
            s.pop_back();
        }
        return s;
    }

    long long num() {
        std::string s = line();
        try {
            size_t used = 0;
            long long v = std::stoll(s, &used);
            if (used != s.size()) {
                ok_ = false;
            }
            return v;
        } catch (...) {
            ok_ = false;
            return 0;
        }
    }

    size_t count() {
        long long n = num();
        if (n < 0 || n > 10000) {
            ok_ = false;
            return 0;
        }
        return static_cast<size_t>(n);
    }

    bool ok() const { return ok_; }

    int version = kSaveVersion;   // Settes av readSave() etter at versjonslinjen er lest

private:
    std::istream& in_;
    bool ok_ = true;
};

ItemSave readItem(Reader& r) {
    ItemSave s;
    s.name             = r.line();
    s.contents         = r.line();
    s.emptyDescription = r.line();
    std::replace(s.emptyDescription.begin(), s.emptyDescription.end(), '|', '\n');
    s.bonusHeal        = static_cast<int>(r.num());
    s.bonusMana        = static_cast<int>(r.num());
    s.damageDiceSides  = static_cast<int>(r.num());
    s.value            = static_cast<int>(r.num());
    s.isExplosiveCup   = (r.num() != 0);
    if (r.version >= 11) {
        s.ammo = static_cast<int>(r.num());
    }
    return s;
}

bool readSave(std::istream& in, SaveData& d) {
    Reader r(in);

    if (r.line() != kSaveMagic) return false;

    const long long fileVersion = r.num();
    if (fileVersion < kMinSupportedVersion || fileVersion > kSaveVersion) {
        return false;
    }
    r.version = static_cast<int>(fileVersion);

    d.name         = r.line();
    d.level        = static_cast<int>(r.num());
    d.xp           = static_cast<int>(r.num());
    d.xpToNext     = static_cast<int>(r.num());
    d.hp           = static_cast<int>(r.num());
    d.maxHp        = static_cast<int>(r.num());
    d.mana         = static_cast<int>(r.num());
    d.maxMana      = static_cast<int>(r.num());
    d.baseDamage   = static_cast<int>(r.num());
    d.ac           = static_cast<int>(r.num());
    d.dataKB       = r.num();
    d.str          = static_cast<int>(r.num());
    d.dex          = static_cast<int>(r.num());
    d.con          = static_cast<int>(r.num());
    d.intel        = static_cast<int>(r.num());
    d.background   = static_cast<int>(r.num());
    d.spec         = static_cast<int>(r.num());
    d.restCooldown = static_cast<int>(r.num());
    if (r.version >= 12) {
        d.pcFriedTicks = static_cast<int>(r.num());
    }
    if (r.version >= 13) {
        d.failedGodModeAttempts = static_cast<int>(r.num());
    }
    d.room         = r.line();

    size_t spellCount = r.count();
    for (size_t i = 0; i < spellCount && r.ok(); ++i) {
        d.spells.push_back(r.line());
    }

    size_t flagCount = r.count();
    for (size_t i = 0; i < flagCount && r.ok(); ++i) {
        d.flags.push_back(r.line());
    }

    size_t seenCount = r.count();
    for (size_t i = 0; i < seenCount && r.ok(); ++i) {
        d.seenMonsters.push_back(r.line());
    }

    size_t defeatedCount = r.count();
    for (size_t i = 0; i < defeatedCount && r.ok(); ++i) {
        d.defeatedMonsters.push_back(r.line());
    }

    if (r.version >= 11) {
        size_t triggerCount = r.count();
        for (size_t i = 0; i < triggerCount && r.ok(); ++i) {
            d.discoveredTriggers.push_back(r.line());
        }
    }

    if (r.version >= 12) {
        size_t recipeCount = r.count();
        for (size_t i = 0; i < recipeCount && r.ok(); ++i) {
            d.knownRecipes.push_back(r.line());
        }
    }

    size_t invCount = r.count();
    for (size_t i = 0; i < invCount && r.ok(); ++i) {
        d.inventory.push_back(readItem(r));
    }

    d.weaponIdx = static_cast<int>(r.num());
    for (int i = 0; i < kArmourSlots; ++i) {
        d.armourIdx[i] = static_cast<int>(r.num());
    }

    size_t doorCount = r.count();
    for (size_t i = 0; i < doorCount && r.ok(); ++i) {
        DoorSave ds;
        ds.id       = r.line();
        ds.isOpen   = (r.num() != 0);
        ds.isLocked = (r.num() != 0);
        d.doors.push_back(ds);
    }

    size_t roomCount = r.count();
    for (size_t i = 0; i < roomCount && r.ok(); ++i) {
        RoomSave rs;
        rs.id      = r.line();
        rs.visited = (r.num() != 0);

        rs.hasMonster = (r.num() != 0);
        if (rs.hasMonster) {
            rs.monsterName  = r.line();
            rs.monsterLevel = static_cast<int>(r.num());
            rs.monsterHp    = static_cast<int>(r.num());
        }

        size_t n = r.count();
        for (size_t k = 0; k < n && r.ok(); ++k) {
            rs.items.push_back(readItem(r));
        }

        n = r.count();
        for (size_t k = 0; k < n && r.ok(); ++k) {
            rs.hiddenKeys.push_back(r.line());
        }

        n = r.count();
        for (size_t k = 0; k < n && r.ok(); ++k) {
            NpcSave ns;
            ns.name       = r.line();
            ns.given      = r.line();
            ns.questState = static_cast<int>(r.num());

            size_t shopCount = r.count();
            for (size_t s = 0; s < shopCount && r.ok(); ++s) {
                ns.shop.push_back(readItem(r));
            }
            rs.npcs.push_back(ns);
        }

        d.rooms.push_back(rs);
    }

    if (r.line() != "END") return false;
    return r.ok();
}

int findItemIndex(const std::vector<std::shared_ptr<item>>& inventory,
                  const std::shared_ptr<item>& target) {
    if (!target) return -1;
    for (size_t i = 0; i < inventory.size(); ++i) {
        if (inventory[i] == target) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

Room* findRoom(const std::vector<std::unique_ptr<Room>>& allRooms, const std::string& id) {
    for (const auto& room : allRooms) {
        if (room->id == id) {
            return room.get();
        }
    }
    return nullptr;
}

// Hver dør har en unik id (satt i WorldBuilder). Begge sider av en dør deler samme Door-objekt.
std::map<std::string, Room::Door*> collectDoors(const std::vector<std::unique_ptr<Room>>& allRooms) {
    std::map<std::string, Room::Door*> doors;
    for (const auto& room : allRooms) {
        for (const auto& [dir, ex] : room->exits) {
            if (ex.door && !ex.door->id.empty()) {
                doors[ex.door->id] = ex.door.get();
            }
        }
    }
    return doors;
}

item makeItem(const ItemSave& s) {
    item it = getItem(s.name);

    // Gjenopprett unik variant for kaffekopp (eller andre gjenstander med tilpassede verdier)
    if (toLowerNorwegian(it.name) == "kaffekopp") {
        if (!s.emptyDescription.empty()) {
            it.description      = s.emptyDescription;
            it.emptyDescription = s.emptyDescription;
        }
        it.bonusHeal = s.bonusHeal;
        it.bonusMana = s.bonusMana;
        if (s.damageDiceSides > 0) it.damageDiceSides = s.damageDiceSides;
        if (s.value > 0)           it.value           = s.value;
        it.isExplosiveCup = s.isExplosiveCup;
    }

    if (!s.contents.empty()) {
        fillContainer(it, s.contents);
    }

    // Skytevåpen: gjenopprett gjenværende ammunisjon (ellers gir lasting av lagringsfilen gratis påfyll)
    if (it.isRanged && s.ammo >= 0) {
        it.ammo = std::min(s.ammo, std::max(it.maxAmmo, 0));
    }
    return it;
}

void writeItem(std::ostream& out, const item& it) {
    std::string safeDesc = it.emptyDescription.empty() ? it.description : it.emptyDescription;
    std::replace(safeDesc.begin(), safeDesc.end(), '\n', '|');

    const std::string saveKey = it.id.empty() ? it.name : it.id;

    out << saveKey << "\n"
        << it.contents << "\n"
        << safeDesc << "\n"
        << it.bonusHeal << "\n"
        << it.bonusMana << "\n"
        << it.damageDiceSides << "\n"
        << it.value << "\n"
        << (it.isExplosiveCup ? 1 : 0) << "\n"
        << it.ammo << "\n";
}

std::string givenFlags(const NPC& npc) {
    std::string s;
    for (const auto& node : npc.dialogueTree) {
        for (const auto& opt : node.options) {
            s += opt.itemGiven ? '1' : '0';
        }
    }
    return s;
}

void applyGivenFlags(NPC& npc, const std::string& flags) {
    size_t i = 0;
    for (auto& node : npc.dialogueTree) {
        for (auto& opt : node.options) {
            if (i < flags.size()) {
                opt.itemGiven = (flags[i] == '1');
            }
            ++i;
        }
    }
}

const NpcSave* findNpcSave(const RoomSave& rs, const NPC& npc) {
    for (const auto& n : rs.npcs) {
        if ((!npc.id.empty() && n.name == npc.id) || n.name == npc.name) {
            return &n;
        }
    }
    return nullptr;
}

// ===================== WRITE =====================

void writeSave(std::ostream& out,
               const player& p,
               const Room* currentRoom,
               const std::vector<std::unique_ptr<Room>>& allRooms,
               const std::vector<std::shared_ptr<item>>& inventory) {
    out << kSaveMagic << "\n" << kSaveVersion << "\n";

    out << p.name << "\n";
    out << p.playerLvl << "\n";
    out << p.playerXP << "\n";
    out << p.xpToNextLevel << "\n";
    out << p.playerHP << "\n";
    out << p.playerMaxHP << "\n";
    out << p.playerMana << "\n";
    out << p.playerMaxMana << "\n";
    out << p.playerBaseDamage << "\n";
    out << p.playerAC << "\n";
    out << p.dataBalanceKB << "\n";
    out << p.str << "\n";
    out << p.dex << "\n";
    out << p.con << "\n";
    out << p.intel << "\n";
    out << static_cast<int>(p.background) << "\n";
    out << static_cast<int>(p.spec) << "\n";
    out << p.restCooldown << "\n";
    out << p.pcFriedTicks << "\n";
    out << p.failedGodModeAttempts << "\n"; 
    out << currentRoom->id << "\n";


    out << p.knownSpells.size() << "\n";
    for (const auto& s : p.knownSpells) {
        out << s << "\n";
    }

    out << p.flags.size() << "\n";
    for (const auto& f : p.flags) {
        out << f << "\n";
    }

    out << p.seenMonsters.size() << "\n";
    for (const auto& m : p.seenMonsters) {
        out << m << "\n";
    }

    out << p.defeatedMonsters.size() << "\n";
    for (const auto& m : p.defeatedMonsters) {
        out << m << "\n";
    }

    out << p.discoveredTriggers.size() << "\n";
    for (const auto& t : p.discoveredTriggers) {
        out << t << "\n";
    }

    out << p.knownRecipes.size() << "\n";
    for (const auto& rec : p.knownRecipes) {
        out << rec << "\n";
    }


    out << inventory.size() << "\n";
    for (const auto& itemPtr : inventory) {
        writeItem(out, *itemPtr);
    }

    out << findItemIndex(inventory, p.equippedWeapon) << "\n";
    for (int slot = 1; slot <= kArmourSlots; ++slot) {
        auto it = p.equippedArmour.find(slot);
        out << (it != p.equippedArmour.end() ? findItemIndex(inventory, it->second) : -1) << "\n";
    }

    auto doors = collectDoors(allRooms);
    out << doors.size() << "\n";
    for (const auto& [id, door] : doors) {
        out << id << "\n"
            << (door->isOpen   ? 1 : 0) << "\n"
            << (door->isLocked ? 1 : 0) << "\n";
    }

    out << allRooms.size() << "\n";
    for (const auto& room : allRooms) {
        out << room->id << "\n";
        out << (room->visited ? 1 : 0) << "\n";

        if (room->occupant) {
            const std::string mobKey = room->occupant->id.empty() ? room->occupant->name : room->occupant->id;
            out << 1 << "\n"
                << mobKey << "\n"
                << room->occupant->level << "\n"
                << room->occupant->hp << "\n";
        } else {
            out << 0 << "\n";
        }

        out << room->items.size() << "\n";
        for (const auto& it : room->items) {
            writeItem(out, it);
        }

        out << room->hiddenItems.size() << "\n";
        for (const auto& [key, itemName] : room->hiddenItems) {
            out << key << "\n";
        }

        out << room->npcs.size() << "\n";
        for (const auto& npc : room->npcs) {
            const std::string npcKey = npc->id.empty() ? npc->name : npc->id;
            out << npcKey << "\n"
                << givenFlags(*npc) << "\n"
                << npc->questState << "\n";

            out << npc->shopInventory.size() << "\n";
            for (const auto& it : npc->shopInventory) {
                writeItem(out, it);
            }
        }
    }

    out << "END\n";
}

} // namespace

void saveGame(const player& p,
              const Room* currentRoom,
              const std::vector<std::unique_ptr<Room>>& allRooms,
              const std::vector<std::shared_ptr<item>>& inventory) {
    std::ostringstream oss;
    writeSave(oss, p, currentRoom, allRooms, inventory);
    const std::string serializedData = oss.str();

    steam::cloudWrite(kSaveFile, serializedData);

    const std::string tmpFile = std::string(kSaveFile) + ".tmp";
    {
        std::ofstream out(tmpFile, std::ios::binary);
        if (!out) {
            std::cout << "Feil: Kunne ikke opprette lagringsfil.\n";
            return;
        }
        out.write(serializedData.data(), static_cast<std::streamsize>(serializedData.size()));
        if (!out) {
            std::cout << "Feil: Klarte ikke å skrive hele lagringsfilen.\n";
            return;
        }
    }

    std::error_code ec;
    std::filesystem::rename(tmpFile, kSaveFile, ec);
    if (ec) {
        std::filesystem::remove(kSaveFile, ec);
        std::filesystem::rename(tmpFile, kSaveFile, ec);
    }
    if (ec) {
        std::cout << "Feil: Kunne ikke fullføre lagringen (" << ec.message() << ").\n";
        return;
    }

    std::cout << "Spillet og inventaret ditt ble lagret!\n";
}

bool loadGame(player& p,
              Room*& currentRoom,
              const std::vector<std::unique_ptr<Room>>& allRooms,
              std::vector<std::shared_ptr<item>>& inventory) {
    SaveData d;
    bool loaded = false;

    std::string cloudData;
    if (steam::cloudRead(kSaveFile, cloudData)) {
        std::istringstream iss(cloudData);
        loaded = readSave(iss, d);
    }

    if (!loaded) {
        std::ifstream in(kSaveFile);
        if (!in.is_open()) {
            std::cout << "Fant ingen lagringsfil.\n";
            return false;
        }
        if (!readSave(in, d)) {
            std::cout << "Lagringsfilen er skadet, eller lagret med en annen versjon av spillet.\n";
            return false;
        }
    }

    // ---- 2. KONTROLLER ----
    Room* savedRoom = findRoom(allRooms, d.room);
    if (!savedRoom) {
        std::cout << "Lagringsfilen peker på et rom som ikke finnes ('" << d.room << "').\n";
        return false;
    }

    // Spiller
    p.name             = d.name;
    p.playerLvl        = d.level;
    p.playerXP         = d.xp;
    p.xpToNextLevel    = xpNeededForLevel(d.level);
    p.playerHP         = d.hp;
    p.playerMaxHP      = d.maxHp;
    p.playerMana       = d.mana;
    p.playerMaxMana    = d.maxMana;
    p.playerBaseDamage = d.baseDamage;
    p.playerAC         = d.ac;
    p.dataBalanceKB    = d.dataKB;
    p.str              = d.str;
    p.dex              = d.dex;
    p.con              = d.con;
    p.intel            = d.intel;
    p.background       = static_cast<Background>(d.background);
    p.spec             = static_cast<Specialization>(d.spec);
    p.restCooldown          = d.restCooldown;
    p.pcFriedTicks          = std::max(0, d.pcFriedTicks);
    p.failedGodModeAttempts = std::max(0, d.failedGodModeAttempts);


    p.knownSpells.clear();
    for (const auto& s : d.spells) {
        if (findSpell(s)) {
            p.knownSpells.insert(s);
        }
    }

    p.flags.clear();
    for (const auto& f : d.flags) {
        p.flags.insert(f);
    }

    p.seenMonsters.clear();
    for (const auto& m : d.seenMonsters) {
        p.seenMonsters.insert(m);
    }

    p.defeatedMonsters.clear();
    for (const auto& m : d.defeatedMonsters) {
        p.defeatedMonsters.insert(m);
    }

    p.discoveredTriggers.clear();
    for (const auto& t : d.discoveredTriggers) {
        p.discoveredTriggers.insert(t);
    }

    p.knownRecipes.clear();
    for (const auto& rec : d.knownRecipes) {
        if (findRecipeByResult(rec)) {
            p.knownRecipes.insert(toLowerNorwegian(rec));
        }
    }


    // Midlertidig tilstand lagres ikke
    p.activeEffects.clear();
    p.sudoActive = false;
    p.lastRoom   = nullptr;

    // Inventar og utstyr
    inventory.clear();
    for (const auto& is : d.inventory) {
        inventory.push_back(std::make_shared<item>(makeItem(is)));
    }

    auto itemAt = [&inventory](int idx) -> std::shared_ptr<item> {
        if (idx >= 0 && static_cast<size_t>(idx) < inventory.size()) {
            return inventory[idx];
        }
        return nullptr;
    };

    p.equippedWeapon = itemAt(d.weaponIdx);
    p.equippedArmour.clear();
    for (int slot = 1; slot <= kArmourSlots; ++slot) {
        if (auto piece = itemAt(d.armourIdx[slot - 1])) {
            p.equippedArmour[slot] = piece;
        }
    }

    // Dører
    auto doors = collectDoors(allRooms);
    for (const auto& ds : d.doors) {
        auto it = doors.find(ds.id);
        if (it == doors.end()) continue;
        it->second->isOpen   = ds.isOpen;
        it->second->isLocked = ds.isLocked;
    }
    if (auto it = doors.find("copy"); it != doors.end() && !it->second->isLocked) {
        if (Room* eastCorr = findRoom(allRooms, "corridor_east")) {
            eastCorr->description =
                "Du kommer til et lite hjørne av korridoren. Døren til kopirommet mot NORD står nå ulåst, og "
                "det høres engasjert prat fra møterommet 'THE BIKESHED' mot SØR. Her ser du også en liten sittegruppe "
                "og en gammel kaffemaskin. Du kan gå tilbake mot VEST.";
        }
    }


    // Rom: monstre, gjenstander, skjulte ting, NPCer
    monsterManual manual;
    for (const auto& rs : d.rooms) {
        Room* room = findRoom(allRooms, rs.id);
        if (!room) continue;

        room->visited = rs.visited;

        if (!rs.hasMonster) {
            room->occupant = nullptr;
        } else {
            auto saved = manual.getMonsterBlueprint(rs.monsterLevel, rs.monsterName);
            if (saved) {
                saved->hp = std::clamp(rs.monsterHp, 1, saved->maxHp);
                room->occupant = std::move(saved);
            }
        }

        room->items.clear();
        for (const auto& is : rs.items) {
            room->items.push_back(makeItem(is));
        }

        for (auto it = room->hiddenItems.begin(); it != room->hiddenItems.end(); ) {
            bool stillHidden = std::find(rs.hiddenKeys.begin(), rs.hiddenKeys.end(), it->first)
                               != rs.hiddenKeys.end();
            it = stillHidden ? std::next(it) : room->hiddenItems.erase(it);
        }

        auto& npcs = room->npcs;
        npcs.erase(
            std::remove_if(npcs.begin(), npcs.end(),
                [&rs](const std::unique_ptr<NPC>& npc) {
                    return findNpcSave(rs, *npc) == nullptr;
                }),
            npcs.end()
        );

        for (auto& npc : npcs) {
            const NpcSave* ns = findNpcSave(rs, *npc);
            applyGivenFlags(*npc, ns->given);
            npc->questState = ns->questState;

            if (npc->isMerchant) {
                npc->shopInventory.clear();
                for (const auto& is : ns->shop) {
                    npc->shopInventory.push_back(makeItem(is));
                }
            }
        }
    }

    // Scenery som puzzles har endret må gjenskapes etter lasting
    for (const auto& room : allRooms) {
        applySolvedState(*room, p);
        if (room->visited && !room->occupant) {
            updateRoomAfterBossDefeat(room.get());
        }
    }

    savedRoom->visited = true;
    currentRoom = savedRoom;
    return true;

}