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
        std::cout << Loc::str("ui.inventory.empty", "Sekken din er tom.") << "\n";
        return CmdResult::Continue;
    }

    auto formatFilledTag = [](const item& it) -> std::string {
        if (!it.isFilled) return "";
        std::string c = toLowerNorwegian(trimCopy(it.contents));
        if (c == "dobbel espresso" || c == "double espresso") {
            return Loc::str("ui.hud.filled_espresso", " (espresso)");
        }
        if (c == "kaffe" || c == "coffee") {
            return Loc::str("ui.hud.filled_coffee", " (kaffe)");
        }
        if (c == "vann" || c == "water") {
            return Loc::str("ui.hud.filled_water", " (vann)");
        }
        return Loc::str("ui.hud.full_tag", " (full)");
    };

    struct InvEntry {
        int category = 5;
        std::string name;
        std::string filledTag;
        bool isEquipped = false;
        bool isUnread = false;
        int count = 1;
    };

    std::vector<InvEntry> grouped;
    for (const auto& it : c.inventory) {
        if (!it) continue;

        int cat = 5;
        std::string t = toLowerNorwegian(it->type);
        std::string id = getItemId(*it);

        if (t == "consumable" || t == "potion" || (it->isContainer && it->isFilled)) {
            cat = 0;
        } else if (t == "weapon" || t == "våpen") {
            cat = 1;
        } else if (t == "armour" || t == "armor" || t == "rustning" || t == "shield" || t == "skjold") {
            cat = 2;
        } else if (it->isQuestItem) {
            cat = 3;
        } else if (t == "spellpage" || t == "book" ||
                   id == "item_floppy_disk" || id == "item_usb_prod_backup_2019" ||
                   !it->teachesRecipe.empty()) {
            cat = 4;
        }

        bool equipped = isItemEquipped(c.p, it);
        bool unread   = isItemUnread(c.p, *it);
        std::string fTag = formatFilledTag(*it);

        bool merged = false;
        for (auto& g : grouped) {
            if (g.name == it->name && g.filledTag == fTag &&
                g.isEquipped == equipped && g.isUnread == unread && g.category == cat) {
                g.count++;
                merged = true;
                break;
            }
        }
        if (!merged) {
            grouped.push_back({ cat, it->name, std::move(fTag), equipped, unread, 1 });
        }
    }

    std::sort(grouped.begin(), grouped.end(), [](const InvEntry& a, const InvEntry& b) {
        if (a.category != b.category) return a.category < b.category;
        if (a.isEquipped != b.isEquipped) return a.isEquipped > b.isEquipped;
        if (a.isUnread != b.isUnread) return a.isUnread > b.isUnread;
        return toLowerNorwegian(a.name) < toLowerNorwegian(b.name);
    });

    const std::string catNames[6] = {
        Loc::str("ui.inventory.cat_consumables", "Forbruksvarer & Drikke"),
        Loc::str("ui.inventory.cat_weapons",     "Våpen & Kastevåpen"),
        Loc::str("ui.inventory.cat_armour",      "Rustning & Utstyr"),
        Loc::str("ui.inventory.cat_quest",       "Nøkler & Oppdragsgjenstander"),
        Loc::str("ui.inventory.cat_spells",      "Formelsider & Dokumenter"),
        Loc::str("ui.inventory.cat_misc",        "Skrot & Verktøy")
    };

    const std::string catColors[6] = {
        ui::GREEN, ui::RED, ui::CYAN, ui::YELLOW, ui::MAGENTA, ui::GRAY
    };

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << Loc::str("ui.inventory.header", "=== INNHOLD I RYGGSEKKEN ===")
              << ui::RESET << "\n";

    int currentCat = -1;
    for (const auto& entry : grouped) {
        if (entry.category != currentCat) {
            currentCat = entry.category;
            std::cout << "\n" << catColors[currentCat] << ui::BOLD
                      << "[" << catNames[currentCat] << "]" << ui::RESET << "\n";
        }

        std::cout << "  - " << entry.name << entry.filledTag;
        if (entry.count > 1) std::cout << " (x" << entry.count << ")";
        if (entry.isUnread) {
            std::string unreadTag = trimCopy(Loc::str("ui.hud.unread_tag", "[ULEST]"));
            std::cout << " " << ui::YELLOW << unreadTag << ui::RESET;
        }
        if (entry.isEquipped) {
            std::cout << " " << ui::GREEN << Loc::str("ui.combat.equipped_tag", "[Utstyrt]") << ui::RESET;
        }
        std::cout << "\n";
    }
    std::cout << "\n";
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

CmdResult cmdNotes(CommandContext& c) {
    struct ClueEntry {
        std::string flag;
        std::string locKey;
        std::string fallbackText;
    };

    static const std::vector<ClueEntry> kClues = {
        { "read_mimir_audit",            "ui.notes.mimir_audit",
          "Mimir-revisjon (1999): Debug-bakdøren ('godmode') krever sitatet fra Conan the Barbarian ('What is best in life?')." },
        { "read_postmortem_2016",        "ui.notes.postmortem_2016",
          "Post-Mortem #404: Løse pekere rømte inn i Sala Segfault under en fredagsdeploy kl. 15:58." },
        { "found_room_404",              "ui.notes.room_404",
          "Møteromsjungelen (2. etg): En uallokert dørkarm merket '404' er avdekket mellom møterommene." },
        { "synergy_door_unlocked",       "ui.notes.synergy_door",
          "Møteromsjungelen Vest (2. etg): Passordet 'synergi' åpner den skjulte døren bak ergonomi-plakaten." },
        { "know_white_toyota",           "ui.notes.white_toyota",
          "Reply All Apocalypse (2. etg): En eierløs hvit Toyota Corolla (1998) står på Plass 42 bak europallene i varemottaket (U1)." },
        { "read_endless_standup_log",    "ui.notes.endless_standup",
          "The Endless Standup (2. etg): Stoppeklokken kan stanses ved å oppsummere møtet, knuse skjermen eller bruke 'talking stick'." },
        { "read_hms_circular",           "ui.notes.hms_circular",
          "HMS-rundskriv #14: Maks 1 kaffekopp per ansatt (med mindre du får dispensasjon fra Bente i 4. etasje)." },
        { "read_bobby_tables_log",       "ui.notes.bobby_tables",
          "DB-Incident #2007-11: Bobby Tables i 3. etasje er ekstremt sårbar mot input-sanitering og regex." },
        { "read_hms_u3",                 "ui.notes.hms_u3",
          "HMS-instruks U3: Monolitten i dypet tåler verken varme eller høy lyd, men slagvåpen preller av." },
        { "read_floppy_1999",            "ui.notes.floppy_1999",
          "Pers diskett (1999): Ledelsen koblet Mimir til kalenderen mot utviklernes advarsler." },
        { "read_prod_backup_2019",       "ui.notes.prod_backup",
          "Bjørns USB-backup (2019): Hovednøkkelen ('ROOT') er låst inn i det Faraday-skjermede hvelvet bak Stormaskinhallen." },
        { "read_board_minutes_2025",     "ui.notes.board_minutes",
          "Styreprotokoll (2025): Styreleder Bjarne sitter på kryptonøkkelen i 7. etasje, men er låst inne i Sektor Øst." },
        { "read_mimir_v7_changelog",     "ui.notes.mimir_v7",
          "Mimir Kernel-logg: En fysisk koaksialkabel fra U3 i Sektor Vest (7. etg) kan tvinge Mimir Core tilbake til v0.1 hvis kalenderen kobles fra." }
    };

    ui::printSectionHeader(Loc::str("ui.notes.header", "FELTNOTATER & LEDETRÅDER"));
    printWrapped(Loc::str("ui.notes.intro",
        "Automatiske stikkord fra ledetråder og dokumenter du har undersøkt underveis:"));
    std::cout << "\n";

    int foundCount = 0;
    for (const auto& clue : kClues) {
        if (c.p.hasFlag(clue.flag)) {
            foundCount++;
            std::cout << "  " << ui::CYAN << "*" << ui::RESET << " "
                      << wordWrap(Loc::str(clue.locKey, clue.fallbackText), 74, "    ").substr(4)
                      << "\n\n";
        }
    }

    if (foundCount == 0) {
        std::cout << ui::GRAY << Loc::str("ui.notes.empty",
            "Du har ikke notert noen ledetråder ennå. Undersøk omgivelser, e-poster og dokumenter underveis!")
            << "\n\n" << ui::RESET;
    }

    return CmdResult::Continue;
}
