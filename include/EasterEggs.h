#pragma once
#include <string>
#include <vector>
#include "CommandRegistry.h"
#include "Player.h"

struct EggCommand {
    std::vector<std::string> triggers;
    ArgsMode mode;
    std::string text;       // "{name}" byttes ut med spillerens navn
    bool wrapped;           // true = printWrapped, false = vanlig cout
    const char* eggId;
    std::string requiredRoomId = "";    //For spesifikke egg til spesifikke rom
};

const std::vector<EggCommand>& eggCommands();
void triggerEasterEgg(player& p, const std::string& id);
void printEasterEggLog(const player& p);
