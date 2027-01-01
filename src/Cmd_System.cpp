#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "CommandRegistry.h"
#include "Terminal.h"
#include "Localization.h"
#include "Mimir.h"
#include "Spells.h"
#include "Utils.h"
#include "PlayerPC.h"
#include "saveLoad.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <string>

CmdResult cmdQuit(CommandContext&) {
    std::cout << "Takk for spillet!\n";
    return CmdResult::Quit;
}

CmdResult cmdInventory(CommandContext& c) {
    if (c.inventory.empty()) {
        std::cout << "Sekken din er tom.\n";
        return CmdResult::Continue;
    }
    std::cout << "I sekken har du:\n";
    for (const auto& it : c.inventory) {
        std::cout << "- " << it->name << (it->isFilled ? " (full)" : "");
        if (isItemEquipped(c.p, it)) std::cout << " [Utstyrt]";
        std::cout << "\n";
    }
    return CmdResult::Continue;
}

CmdResult cmdLoad(CommandContext& c) {
    if (loadGame(c.p, c.currentRoom, c.allRooms, c.inventory)) {
        printRoomDescription(c.currentRoom, "[SYSTEM] Lagret sesjon ble lastet inn.");
        mimir::react(mimir::Event::Load, c.p, c.currentRoom);
    }
    return CmdResult::Continue;
}

CmdResult cmdCast(CommandContext& c) {
    if (c.argsLower.empty()) {
        listSpells(c.p, c.inventory);
        return CmdResult::Continue;
    }
    castResult r = castSpell(c.p, c.args, nullptr, c.currentRoom, c.inventory, &c.allRooms);
    if (r == castResult::Escaped) {
        c.currentRoom = c.p.lastRoom;
        printRoomDescription(c.currentRoom);
    } else if (r == castResult::PlayerDied) {
        c.p.playerHP = 0;
        return CmdResult::Quit;
    }
    return CmdResult::Continue;
}

CmdResult cmdRest(CommandContext& c) {
    if (c.currentRoom->occupant != nullptr && c.currentRoom->occupant->hp > 0) {
        std::cout << "Du kan ikke ta pause mens " << c.currentRoom->occupant->name << " stirrer på deg!\n";
        return CmdResult::Continue;
    }
    const bool isSafeZone = c.currentRoom->safeZone;
    if (!isSafeZone && rollDice(100) <= 35) {
        std::cout << "\n[AVBRUTT!] Du rekker akkurat å lukke øynene før en kollega stikker hodet inn: 'Har du to minutter til et kjapt spørsmål?'\n";
        std::cout << "Pausen ble ødelagt, og du fikk bare hentet deg inn halvveis!\n";
        c.p.playerHP = std::min(c.p.playerMaxHP, c.p.playerHP + 4);
        c.p.restCooldown = 5;
    } else {
        c.p.rest(isSafeZone);
        mimir::react(mimir::Event::Rest, c.p, c.currentRoom);
    }
    return CmdResult::Continue;
}

CmdResult cmdLogin(CommandContext& c) {
    player& p = c.p;
    if (c.currentRoom->id != "open_office_four") {
        std::cout << "Du ser ingen PC å logge inn på her.\n";
        return CmdResult::Continue;
    }

    if (p.pcFriedTicks > 0) {
        std::cout << ui::RED << "[SYSTEM OFFLINE] PC-en din lukter fortsatt svidd ozon og skjermen er kullsvart. "
                  << "Strømforsyningen trenger ca. " << p.pcFriedTicks << " runder til på å kjøle seg ned." << ui::RESET << "\n";
        return CmdResult::Continue;
    }

    // Hvis spilleren allerede har låst opp PC-en tidligere, gå rett inn i terminalen
    if (p.hasFlag("pc_unlocked")) {
        mimir::say("Arbeidsstasjonen din står fremdeles ulåst. Hvem som helst kunne ha sendt en e-post til hele avdelingen om gratis vafler. Jeg har loggført avviket hos SecOps.");
    } else {
        std::string enteredPass = c.args;
        if (enteredPass.empty()) {
            std::cout << ui::CYAN << "[MIMIR-OS LOGIN // Bruker: " << p.name << "]" << ui::RESET << "\n";
            std::cout << "Passord: > ";
            //if (!std::getline(std::cin, enteredPass)) return CmdResult::Continue;
            if (!term::readLine(enteredPass)) return CmdResult::Continue;
            enteredPass = trimCopy(enteredPass);
        }

        const std::string expectedPass = toLowerNorwegian(p.name) + "123!";
        if (toLowerNorwegian(enteredPass) != expectedPass) {
            std::cout << ui::RED << "[ACCESS DENIED] Feil passord! " << ui::GRAY
                      << "(Hint: Kanskje du skrev det ned på en lapp ved skjermen? Stikk i strid med anmodningene fra OpSec...)"
                      << ui::RESET << "\n";
            return CmdResult::Continue;
        }

        p.setFlag("pc_unlocked");
    }

    openPlayerTerminal(p, c.currentRoom, c.inventory);
    return CmdResult::Continue;
}

CmdResult cmdHelp(CommandContext&) {
    const std::string categories[] = {
        Loc::str("ui.commands.categories.move",   "Bevegelse & Utforskning"),
        Loc::str("ui.commands.categories.items",  "Gjenstander & Utstyr"),
        Loc::str("ui.commands.categories.social", "Sosialt & Magi"),
        Loc::str("ui.commands.categories.system", "Karakter & System")
    };

    ui::printSectionHeader(Loc::str("ui.commands.help_header", "HJELP & KOMMANDOER"));
    printWrapped(Loc::str("ui.commands.help_intro",
        "Et humoristisk teksteventyr bygget på klassisk fantasy og lette D&D-regler. "
        "Utforsk bygget, løs gåter og overlev arbeidsdagen med tekstkommandoer."));
    std::cout << "\n";

    for (const auto& category : categories) {
        std::cout << ui::CYAN << ui::BOLD << category << ":" << ui::RESET << "\n";
        for (const auto& cmd : commandTable()) {
            if (cmd.category && std::string(cmd.category) == category) {
                std::cout << "  " << ui::YELLOW << cmd.usage << ui::RESET << " - " << cmd.help << "\n";
            }
        }
        std::cout << "\n";
    }
    return CmdResult::Continue;
}

CmdResult cmdMimir(CommandContext& c) {
    mimir::hint(c.p, c.currentRoom, c.inventory);
    return CmdResult::Continue;
}
