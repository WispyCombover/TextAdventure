// Cmd_System.cpp

#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "CommandRegistry.h"
#include "Mimir.h"
#include "Spells.h"
#include "Utils.h"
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
    castResult r = castSpell(c.p, c.argsLower, nullptr, c.currentRoom, c.inventory);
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

    std::string enteredPass = c.args;
    if (enteredPass.empty()) {
        std::cout << ui::CYAN << "[MIMIR-OS LOGIN // Bruker: " << p.name << "]" << ui::RESET << "\n";
        std::cout << "Passord: > ";
        if (!std::getline(std::cin, enteredPass)) return CmdResult::Continue;
        enteredPass = trimCopy(enteredPass);
    }

    const std::string expectedPass = toLowerNorwegian(p.name) + "123!";
    if (toLowerNorwegian(enteredPass) != expectedPass) {
        std::cout << ui::RED << "[ACCESS DENIED] Feil passord! " << ui::GRAY
                  << "(Hint: Kanskje du skrev det ned på en lapp ved skjermen? Stikk i strid med anmodningene fra OpSec...)"
                  << ui::RESET << "\n";
        return CmdResult::Continue;
    }

    std::cout << "\n" << ui::GREEN << "[ACCESS GRANTED] Velkommen tilbake, " << p.name << "!" << ui::RESET << "\n";
    p.setFlag("pc_unlocked");

    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path home = std::getenv("USERPROFILE") ? std::getenv("USERPROFILE") : (std::getenv("HOME") ? std::getenv("HOME") : ".");
    fs::path docs = home / "Documents";

    if (fs::exists(docs, ec) && fs::is_directory(docs, ec)) {
        std::cout << "\n" << ui::CYAN << "[TERMINAL - LOKAL DISK C:/Users/" << p.name << "/Documents]" << ui::RESET << "\n";
        int count = 0;
        for (const auto& entry : fs::directory_iterator(docs, ec)) {
            if (count++ >= 5) break;
            std::cout << "  - " << entry.path().filename().string()
                      << ui::RED << "  [STATUS: Ubehandlet Jira-ticket]" << ui::RESET << "\n";
        }
        if (count == 0) std::cout << "  Mappen er helt tom. Imponerende ryddig!\n";
    } else {
        std::cout << "\n" << ui::CYAN << "[TERMINAL - LOKAL DISK]" << ui::RESET << "\n";
        std::cout << "  Ingen lokale filer funnet. Alt ligger trygt i skyen (sannsynligvis).\n";
    }
    std::cout << "\n";
    return CmdResult::Continue;
}

CmdResult cmdHelp(CommandContext&) {
    static const char* const kCategories[] = {
        "Bevegelse & Utforskning", "Gjenstander & Utstyr", "Sosialt & Magi", "Karakter & System"
    };

    ui::printSectionHeader("HJELP & KOMMANDOER");
    printWrapped("Et humoristisk teksteventyr bygget på klassisk fantasy og lette D&D-regler. "
                 "Utforsk bygget, løs gåter og overlev arbeidsdagen med tekstkommandoer.");
    std::cout << "\n";

    for (const char* category : kCategories) {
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
