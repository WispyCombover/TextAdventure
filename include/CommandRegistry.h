#pragma once
// Delte typer for kommandosystemet. Tabellen (commandTable) ligger i CommandHandler.cpp.
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Item.h"
#include "Player.h"
#include "Room.h"
#include "Utils.h"

enum class ArgsMode {
    None,       // Matcher kun når hele input er kommandonavnet ("status")
    Optional,   // Kommandonavn, evt. etterfulgt av argumenter ("se", "se skap")
    Required    // Som Optional, men skriver missingArgsMsg dersom argumenter mangler
};

enum class CmdResult { Continue, Quit };

struct CommandContext {
    player& p;
    Room*& currentRoom;
    const std::vector<std::unique_ptr<Room>>& allRooms;
    std::vector<std::shared_ptr<item>>& inventory;
    std::string lower;      // Hele input, små bokstaver
    std::string args;       // Alt etter kommandonavnet (original casing, trimmet)
    std::string argsLower;  // Samme, små bokstaver
};

struct Command {
    std::vector<std::string> names;     // Flere ord er lov ("lås opp", "ta på"). Lengste treff vinner.
    ArgsMode argsMode;
    const char* missingArgsMsg;         // Brukes når argsMode == Required
    std::function<CmdResult(CommandContext&)> run;
    const char* category;               // nullptr = skjult (easter eggs). Styrer hjelp-skjermen.
    const char* usage;                  // Vises i hjelp, f.eks. "gå <retning>"
    const char* help;
    std::string requiredRoomId = "";
};

const std::vector<Command>& commandTable();

// Handlere for systemkommandoer (Cmd_System.cpp)
CmdResult cmdQuit(CommandContext& c);
CmdResult cmdInventory(CommandContext& c);
CmdResult cmdLoad(CommandContext& c);
CmdResult cmdCast(CommandContext& c);
CmdResult cmdRest(CommandContext& c);
CmdResult cmdLogin(CommandContext& c);
CmdResult cmdHelp(CommandContext& c);
CmdResult cmdMimir(CommandContext& c);
CmdResult cmdNotes(CommandContext& c);

