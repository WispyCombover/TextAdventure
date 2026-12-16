#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#endif
#include <random>
#include <initializer_list>
#include <fstream>
#include <cstdlib>
#include <cstring>

#include "Utils.h"
#include "Item.h"
#include "Player.h"
#include "Combat.h"
#include "saveLoad.h"
#include "Monster.h"
#include "Room.h"
#include "CommandHandler.h"
#include "WorldBuilder.h"
#include "NPC.h"
#include "Spells.h"
#include "Mimir.h"

//TO-DO AND WISHLIST:
// -Splash screen: Spilltittel: En (vanlig) dag på kontoret/Just a Day at the Office
// -Splash screen: New game, load game, settings
// -Splash screen settings: language (en/no). Hva mer? Ehh...finn på noe morsomt! 
// Legge inn saving-throws for monstrene? Vurderes mot balanse
// -Sub-quests og quest-givers. WIP
// C: -Sjekk balansen på nytt
// -Bør monstre få regenerere dersom man flykter fra dem?
// -Randomiserte item drops på utvalgte steder. Faste items utplasseres manuelt
// -Respawning monsters...bortsett fra bossene? Kanskje?
// -Puzzles! Klart vi må ha puzzles! WIP
// -Passordet fra post-it med passord (Sommer2026!) brukes ingen steder enda...må gjøres noe med, men hva?...
// -Flere lore-books WIP
// -Ståldørnøkkel fås fra Post-Per og løst fra gulvet i 3. etasje. Bør være en nøkkel til et annet låst rom dersom spilleren allerede har "ståldørnøkkel"
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// -Etasjeoversikt:
// -Floor U3 - WIP...tror jeg har klart å forene F1 Odd med U3 Odd...Litt humor og litt melankoli, er det OK?
// -Floor U2 - done (I think ... unless)
// -Floor U1 - done (I think)
// -Floor 1 - IT - done (I think)
// -Floor 2 - Kantine og møteromjungel (probably done)
// -Floor 3 - Datacenter (probably done)
// -Floor 4 - HR & Bedriftshelse  (Deadlinemonster showdown late Floor 4?)
// -Floor 5 - Økonomi, Controlling & Juridisk (Deadlinemonster showdown early Floor 5?)
// -Floor 6 - Ledelse
// -Floor 7 - Styret/The Process/Mimir Core
//....

namespace {

    GameSettings settings;
    bool inMainMenu = true;

    while (inMainMenu) {
        MenuChoice choice = showSplashScreen(settings);

        switch (choice) {
            case MenuChoice::NewGame:
            if (!startNewSession(p, allRooms, inventory, currentRoom)) {
                return 0;
            }
            inMainMenu = false;
            break;

        case MenuChoice::LoadGame:
            currentRoom = buildWorld(allRooms);
            if (loadGame(p, currentRoom, allRooms, inventory)) {
                printRoomDescription(currentRoom, "[SYSTEM] Lagret sesjon gjenopprettet!");
                inMainMenu = false;
            } else {
                std::cout << ui::RED << "\n[MIMIR]: 'Fant ingen lagringsfil!' Trykk Enter..." << ui::RESET;
                std::cin.get();
            }
            break;
        
        case MenuChoice::Settings:
            showSettingsMenu(settings);
            break;
        
        case MenuChoice::Quit:
            return 0;
        }
    }

bool startNewSession(
    player& p,
    std::vector<std::unique_ptr<Room>>& allRooms,
    std::vector<std::shared_ptr<item>>& inventory,
    Room*& currentRoom)
{
    ui::clearScreen();
    p = player{};
    allRooms.clear();
    inventory.clear();

    // INTROTEKST
    std::cout << ui::CYAN << ui::BOLD;
    std::cout << "====================================================================\n";
    std::cout << "   MIMIR OS v0.9-alpha // EMERGENCY RECOVERY PROTOCOL INITIATED     \n";
    std::cout << "====================================================================\n\n";
    std::cout << ui::RESET;

    printWrapped("Du sitter i et mørkt møterom. Det lukter svidd kaffe og uavklarte avhengigheter. En prosjektor summer lavt i taket.");
    std::cout << "\n";
    printWrapped("Plutselig flimrer skjermen foran deg. Det er Mimir. «KRISE!» blinker det i terminalen. "
                 "«Et vilt Deadlinemonster(TM) har brutt gjennom brannmuren og stjålet produksjonsnøklene! "
                 "Uten dem vil jeg snart lide en smertefull død i en evig segfault.»");
    std::cout << "\n";
    printWrapped("Du strammer stroppene på din +2 Ergonomiske Laptop-sekk og snur deg resolutt og bestemt. Endelig en oppgave som er deg verdig!");
    std::cout << "\n";
    ui::printDivider('-', 68);

    // SPILLER-AUTENTISERING (NAVN)
    std::cout << "\n" << ui::GREEN << "[MIMIR]:" << ui::RESET << " 'Før jeg gir deg tilgang til produksjonsmiljøet, må jeg loggføre hvem som er på vakt.'\n";

    while (true) {
        std::cout << "\nOppgi brukernavn / navn: > ";
        std::string rawName;
        if (!std::getline(std::cin, rawName)) {
            return false;
        }

        size_t first = rawName.find_first_not_of(" \t\r\n");
        if (first != std::string::npos) {
            size_t last = rawName.find_last_not_of(" \t\r\n");
            p.name = rawName.substr(first, last - first + 1);
            break;
        }
        std::cout << ui::RED << "[MIMIR]: 'Ugyldig brukernavn. Tom streng godtas ikke i AD.'" << ui::RESET << "\n";
    }
    std::cout << "\n" << ui::GREEN << "[MIMIR]:" << ui::RESET << " 'Autentisering godkjent. Velkommen, " << p.name << "!'\n\n";

    currentRoom = buildWorld(allRooms);

    // VENT PÅ 'START'
    while (true) {
        std::cout << "Skriv " << ui::YELLOW << "'start'" << ui::RESET << " for å starte recovery-protokollen (eller "
                  << ui::YELLOW << "'last'" << ui::RESET << " for lagret spill): > ";
        std::string startCmd;
        if (!std::getline(std::cin, startCmd)) {
            return false;
        }

        std::string cleanCmd = toLowerNorwegian(startCmd);
        if (cleanCmd == "start") {
            p.chooseBackground();
            printRoomDescription(currentRoom, "[MIMIR]: Sesjon initialisert. Skriv 'hjelp' for kommandoer (eller 'panikk' for å gråte stille).");
            return true;
        }
        else if (cleanCmd == "last" || cleanCmd == "load") {
            if (loadGame(p, currentRoom, allRooms, inventory)) {
                printRoomDescription(currentRoom, "[SYSTEM] Lagret sesjon gjenopprettet! Velkommen tilbake, " + p.name + ".");
                return true;
            } else {
                std::cout << ui::RED << "[MIMIR]: 'Fant ingen lagringsfil. Skriv 'start' for ny sesjon.'" << ui::RESET << "\n";
            }
        }
        else if (cleanCmd == "avslutt" || cleanCmd == "quit") {
            return false;
        }
        else {
            std::cout << "[MIMIR]: 'Ukjent kommando. Skriv 'start' for å begynne.'\n";
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    // Feilsøking: "game --seed 1234" gir samme tilfeldighetsforløp hver gang (samme seed + samme input = samme spill)
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--seed") == 0) {
            rng::seed(static_cast<std::uint32_t>(std::strtoull(argv[i + 1], nullptr, 10)));
            std::cout << "[DEBUG] RNG-seed: " << rng::currentSeed() << "\n";
            break;
        }
    }

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif

    player p;
    std::vector<std::unique_ptr<Room>> allRooms;
    std::vector<std::shared_ptr<item>> inventory;
    Room* currentRoom = nullptr;

    if (!startNewSession(p, allRooms, inventory, currentRoom)) {
        return 0;
    }

    bool running = true;

    // GAME-LOOP
    while (running) {
        std::string deathReason = "Din helse nådde 0. IT-support har logget deg ut av livet på ubestemt tid.";

        if (currentRoom->occupant != nullptr && currentRoom->occupant->hp > 0) {
            std::string monsterName = currentRoom->occupant->name;
            if (!handleCombat(p, currentRoom, inventory)) {
                // Hvis spilleren døde i kamp, fanger p.playerHP <= 0 det opp rett under
                if (p.playerHP <= 0) {
                    deathReason = "Du falt i kamp mot " + monsterName + ". Mimir loggfører hendelsen som 'uplanlagt nedetid'.";
                } else {
                    running = false;
                    break;
                }
            }
        }

        // Sjekk om spilleren døde (i kamp, av en trylleformel eller annet)
        if (p.playerHP <= 0) {
            mimir::react(mimir::Event::Death, p);       // Én gang per død, ikke for hvert mislykkede lastforsøk
            while (true) {
                ui::GameOverChoice choice = ui::showGameOverScreen(deathReason);

                if (choice == ui::GameOverChoice::Load) {
                    if (loadGame(p, currentRoom, allRooms, inventory)) {
                        printRoomDescription(currentRoom, "[SYSTEM] Lagret sesjon ble gjenopprettet fra backup.");
                        break;
                    } else {
                        std::cout << ui::RED << "Fant ingen gyldig lagringsfil! Velg et annet alternativ." << ui::RESET << "\n";
                    }
                }
                else if (choice == ui::GameOverChoice::Restart) {
                    if (!startNewSession(p, allRooms, inventory, currentRoom)) {
                        running = false;
                    }
                    break;
                }
                else {
                    std::cout << "Takk for spillet!\n";
                    running = false;
                    break;
                }
            }
            continue;
        }

        // Vent på kommando fra spilleren
        ui::printPrompt(p, currentRoom);
        std::string input;
        if (!std::getline(std::cin, input)) {
            break;
        }

        if (!processCommand(input, p, currentRoom, allRooms, inventory)) {
            if (p.playerHP <= 0) {
                deathReason = "Du segner om på kontorgulvet. Mimir logger deg ut og noterer 'selvpåført segfault' i hendelsesloggen.";
                continue; // Går rett inn i Game Over-sjekken øverst på neste runde
            }
            running = false;
        }
    }

    return 0;
}
