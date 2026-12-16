#pragma once
// Handlere for spillerkommandoer. Delt etter område:
//   Cmd_World.cpp   - bevegelse, se/undersøk, dører, kodepanel, romvisning
//   Cmd_Items.cpp   - ta, bruk, fyll, kombiner
//   Cmd_Social.cpp  - snakk, butikk
//   Cmd_System.cpp  - sekk, hvil, cast, login, hjelp, lagre/last
//   EasterEggs.cpp  - hemmeligheter
#include <memory>
#include <string>
#include <vector>
#include <optional>
#include "Item.h"
#include "NPC.h"
#include "Player.h"
#include "Room.h"

std::optional<size_t> resolveInventoryItem(
    const std::string& rawQuery,
    const std::vector<std::shared_ptr<item>>& inventory,
    const std::string& promptContext = "Hvilken vil du velge?",
    bool silentIfMissing = false);

using ItemList = std::vector<std::shared_ptr<item>>;
using RoomList = std::vector<std::unique_ptr<Room>>;

// Fjerner et ledende ord ("på", "med", "lås opp") fra s. Returnerer true dersom det fantes.
inline bool stripPrefix(std::string& s, const std::string& prefix) {
    if (s != prefix && s.rfind(prefix + " ", 0) != 0) return false;
    size_t first = s.find_first_not_of(' ', prefix.size());
    s.erase(0, first == std::string::npos ? s.size() : first);
    return true;
}

// --- Cmd_World.cpp ---
void arriveInRoom(player& p, Room*& currentRoom, Room* destination, const ItemList& inventory);
void handleMove(const std::string& direction, player& p, Room*& currentRoom, const ItemList& inventory);
bool handleStairwell(player& p, Room*& currentRoom, const RoomList& allRooms, const ItemList& inventory, const std::string& lowerInput);
void handleLook(const std::string& targetName, Room* currentRoom, const ItemList& inventory, const player& p);
void handleExamine(const std::string& targetName, Room* currentRoom, ItemList& inventory, const player& p);
void handleOpen(const std::string& targetName, Room* currentRoom);
void handleUnlock(const std::string& targetName, Room* currentRoom, const ItemList& inventory);
void handleCode(const std::string& codeInput, Room* currentRoom);

// --- Cmd_Items.cpp ---
bool isItemEquipped(const player& p, const std::shared_ptr<item>& it);
void handleTake(const std::string& itemName, Room* currentRoom, ItemList& inventory);
void handleUse(const std::string& itemName, player& p, Room* currentRoom, ItemList& inventory);
void handleFill(const std::string& targetName, Room* currentRoom, ItemList& inventory);
void handleCraft(const std::string& targetInput, Room* currentRoom, player& p, ItemList& inventory);
void listRecipes(const player& p);
void handleRead(const std::string& itemName, player& p, ItemList& inventory);   // bøker, lore og formelsider
bool handleReload(const std::string& targetName, std::vector<std::shared_ptr<item>>& inventory);
bool readLoreBook(const std::string& bookKey, player& p);

// --- Cmd_Social.cpp ---
void handleTalk(const std::string& targetName, Room* currentRoom, player& p, ItemList& inventory);
