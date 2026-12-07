#pragma once
#include <memory>
#include <vector>
#include "Item.h"
#include "Player.h"
#include "Room.h"

void openPlayerTerminal(player& p, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory);