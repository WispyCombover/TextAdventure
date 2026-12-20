#pragma once
#include <memory>
#include <vector>

struct player;
class Room;
struct item;

// Builds a fresh HudState snapshot (stats, inventory, active effects, and BFS floor minimap)
// and pushes it thread-safely to the raylib sidebar via term::updateHud().
void syncHud(const player& p,
             const Room* currentRoom,
             const std::vector<std::shared_ptr<item>>& inventory);
