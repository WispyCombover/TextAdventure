#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <algorithm>
#include <random>
#include <numeric>
#include <initializer_list>
#include <fstream>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#endif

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
#include "GameSettings.h"
#include "SplashScreen.h"
#include "Localization.h"
#include "Terminal.h"
#include "HudSync.h"
#include "Credits.h"

//TO-DO AND WISHLIST:
// Legge inn saving-throws for monstrene? Vurderes mot balanse
// -Sub-quests og quest-givers. WIP
// C: -Sjekk balansen på nytt
// -Bør monstre få regenerere dersom man flykter fra dem?
// -Randomiserte item drops på utvalgte steder. Faste items utplasseres manuelt
// -Respawning monsters...bortsett fra bossene? Kanskje?
// -Flere lore-books WIP
// -Flere secrets på øvrige etasjer - særlig 4 og 3 tror jeg.
// -Flere lydeffekter til andre hendelser? Bakgrunnsmusikk?
// -Localization: opprette engelsk json, oversette
// -Fast-travel mekanisme? Nå er det masse backtracking gjennom tomme rom dersom man må tilbake til PC-en for eksempel.
// -Random encounters bør kanskje inn i sånne tilfeller? 
// -U3 og U3 ODD: 1999 - het det "IT" da? Eller var det fremdeles "EDB"? My memory fails me!
// -EDB i de eldste dokumentene på åttitallet, IT utover mot slutten av 90-tallet.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// -Etasjeoversikt:
// -Floor U3 - WIP...tror jeg har klart å forene F1 Odd med U3 Odd...Litt humor og litt melankoli, er det OK?
// -Floor U2 - done (I think ... unless)
// -Floor U1 - done (I think)
// -Floor 1 - IT - done (I think)
// -Floor 2 - Kantine og møteromjungel (probably done)
// -Floor 3 - Datacenter (probably done)
// -Floor 4 - HR & Bedriftshelse  - WIP?  Synergikulten var gøy, trenger vi noe tilsvarende her?
// -Floor 5 - Økonomi, Controlling & Juridisk (Deadlinemonster showdown early Floor 5)
// -Floor 6 - Ledelse
// -Floor 7 - Styret/The Process/Mimir Core (BBEG and endgame)
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// -Player Classes:
// -Selvlært koder = åpenbart mage/spellcaster - eller warlock? usikker siden alle kan bruke spells, og jeg tror jeg vil beholde det slik
// -Drift og support = åpenbart fighter - eller battlemage?
// -Informatikkstudent = Cleric? - virker naturlig...kanskje
// -Sjefens nevø = bard? - muligens?
// -vibe coder = ?

namespace {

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

    // INTROTEKST (legg evt. intro_1..3 under "ui.intro" i en.json)
    std::cout << ui::CYAN << ui::BOLD;
    std::cout << "====================================================================\n";
    std::cout << "   MIMIR OS v0.9-alpha // EMERGENCY RECOVERY PROTOCOL INITIATED     \n";
    std::cout << "====================================================================\n\n";
    std::cout << ui::RESET;

    printWrapped(Loc::str("ui.intro.line1",
        "Du sitter i et mørkt møterom. Det lukter svidd kaffe og uavklarte avhengigheter. En prosjektor summer lavt i taket."));
    std::cout << "\n";
    printWrapped(Loc::str("ui.intro.line2",
        "Plutselig flimrer skjermen foran deg. Det er Mimir. «KRISE!» blinker det i terminalen. "
        "«Et vilt Deadlinemonster(TM) har brutt gjennom brannmuren og stjålet produksjonsnøklene! "
        "Uten dem vil jeg snart lide en smertefull død i en evig segfault.»"));
    std::cout << "\n";
    printWrapped(Loc::str("ui.intro.line3",
        "Du strammer stroppene på din +2 Ergonomiske Laptop-sekk og snur deg resolutt og bestemt. Endelig en oppgave som er deg verdig!"));
    std::cout << "\n";
    ui::printDivider('-', 68);

    // SPILLER-AUTENTISERING (NAVN)
    std::cout << "\n" << ui::GREEN << "[MIMIR]:" << ui::RESET << " "
              << Loc::str("ui.prompt.auth_start", "'Før jeg gir deg tilgang til produksjonsmiljøet, må jeg loggføre hvem som er på vakt.'") << "\n";

    while (true) {
        term::setQuickActions({});
        std::cout << "\n" << Loc::str("ui.prompt.enter_name", "Oppgi brukernavn / navn: > ");
        std::string rawName;
        if (!term::readLine(rawName)) {
            return false;
        }

        size_t first = rawName.find_first_not_of(" \t\r\n");
        if (first != std::string::npos) {
            size_t last = rawName.find_last_not_of(" \t\r\n");
            p.name = rawName.substr(first, last - first + 1);
            break;
        }
        std::cout << ui::RED << Loc::str("ui.prompt.invalid_name",
            "[MIMIR]: 'Ugyldig brukernavn. Tom streng godtas ikke i AD.'") << ui::RESET << "\n";
    }
    std::cout << "\n" << Loc::fmt("ui.prompt.welcome",
        "[MIMIR]: 'Autentisering godkjent. Velkommen, {name}!'", { {"name", p.name} }) << "\n\n";

    currentRoom = buildWorld(allRooms);
    p.chooseBackground();
    printRoomDescription(currentRoom, Loc::str("ui.prompt.session_init",
        "[MIMIR]: Sesjon initialisert. Skriv 'hjelp' for kommandoer (eller 'panikk' for å gråte stille)."));
    syncHud(p, currentRoom, inventory);
    return true;
}


} // namespace

//int main(int argc, char** argv) {
int gameMain(int argc, char** argv) {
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

    // Last inn lagrede brukerinnstillinger og aktiver fargetema
    loadSettings(gSettings);
    Loc::setLanguage(gSettings.language);
    ui::applyTheme(gSettings.theme);

    player p;
    std::vector<std::unique_ptr<Room>> allRooms;
    std::vector<std::shared_ptr<item>> inventory;
    Room* currentRoom = nullptr;

        bool appActive = true;

    while (appActive) {
                // HOVEDMENY / SPLASH-SCREEN
        term::setFullscreenMode(true);
        term::clear();
        term::setSplashMusic(true);

        bool inMainMenu = true;
        while (inMainMenu) {
            MenuChoice choice = showSplashScreen(gSettings);

            switch (choice) {
                case MenuChoice::NewGame:
                    term::setSplashMusic(false);
                    term::setFullscreenMode(false);
                    try {
                        if (!startNewSession(p, allRooms, inventory, currentRoom)) {
                            return 0;
                        }
                    } catch (const std::exception& e) {
                        std::cerr << "\n[CRASH]: " << e.what() << "\n";
                        std::string dummy;
                        term::readLine(dummy);
                        return 1;
                    }
                    inMainMenu = false;
                    break;

                case MenuChoice::LoadGame:
                    term::setFullscreenMode(false);
                    allRooms.clear();
                    inventory.clear();
                    currentRoom = buildWorld(allRooms);
                    if (loadGame(p, currentRoom, allRooms, inventory)) {
                        term::setSplashMusic(false);
                        printRoomDescription(currentRoom, "[SYSTEM] Lagret sesjon gjenopprettet! Velkommen tilbake, " + p.name + ".");
                        syncHud(p, currentRoom, inventory);
                        inMainMenu = false;
                    } else {
                        std::cout << ui::RED << "\n[MIMIR]: 'Fant ingen gyldig lagringsfil.' " << ui::RESET << "Trykk ENTER for å gå tilbake...";
                        std::string dummy;
                        if (!term::readLine(dummy)) {
                            term::setSplashMusic(false);
                            return 0;
                        }
                        term::setFullscreenMode(true);
                        term::clear();
                    }
                    break;

                case MenuChoice::Settings:
                    showSettingsMenu(gSettings);
                    ui::applyTheme(gSettings.theme);
                    break;

                case MenuChoice::Quit:
                    term::setSplashMusic(false);
                    std::cout << Loc::str("ui.prompt.goodbye", "Takk for spillet!") << "\n";
                    term::triggerPowerOff(0.45f);
                    std::this_thread::sleep_for(std::chrono::milliseconds(480));
                    return 0;
            }
        }

        bool running = true;

        // GAME-LOOP
        while (running) {
            std::string deathReason = Loc::str("ui.death.default",
                "Din helse nådde 0. IT-support har logget deg ut av livet på ubestemt tid.");

            if (currentRoom->occupant != nullptr && currentRoom->occupant->hp > 0) {
                std::string monsterName = currentRoom->occupant->name;
                if (!handleCombat(p, currentRoom, inventory)) {
                    if (p.playerHP <= 0) {
                        deathReason = Loc::fmt("ui.death.combat",
                            "Du falt i kamp mot {monster}. Mimir loggfører hendelsen som 'uplanlagt nedetid'.",
                            { {"monster", monsterName} });
                    } else {
                        // Spilleren skrev 'avslutt'/'quit' i kamp -> tilbake til hovedmeny
                        running = false;
                        break;
                    }
                }
            }

            if (p.playerHP <= 0) {
                mimir::react(mimir::Event::Death, p);
                while (true) {
                    ui::GameOverChoice choice = ui::showGameOverScreen(deathReason);

                    if (choice == ui::GameOverChoice::Load) {
                        if (loadGame(p, currentRoom, allRooms, inventory)) {
                            printRoomDescription(currentRoom, Loc::fmt("ui.prompt.session_loaded",
                                "[SYSTEM] Lagret sesjon gjenopprettet! Velkommen tilbake, {name}.", { {"name", p.name} }));
                            break;
                        } else {
                            std::cout << ui::RED << "\n" << Loc::str("ui.prompt.no_save_found",
                                "[MIMIR]: 'Fant ingen gyldig lagringsfil.' Trykk ENTER for å gå tilbake...") << ui::RESET;
                        }
                    }
                    else if (choice == ui::GameOverChoice::Restart) {
                        if (!startNewSession(p, allRooms, inventory, currentRoom)) {
                            appActive = false;
                        }
                        break;
                    }
                    else {
                        // Tilbake til hovedmeny i stedet for å lukke programmet
                        running = false;
                        break;
                    }
                }
                if (!appActive || !running) break;
                continue;
            }

            syncHud(p, currentRoom, inventory);
            ui::printPrompt(p, currentRoom);
            std::string input;
            if (!term::readLine(input)) {
                // Vinduet ble lukket (X-knappen / EOF) -> avslutt helt
                appActive = false;
                break;
            }

            Room* prevRoom = currentRoom;
            if (!processCommand(input, p, currentRoom, allRooms, inventory)) {
                if (p.playerHP <= 0) {
                    deathReason = Loc::str("ui.death.self_segfault",
                        "Du segner om på kontorgulvet. Mimir logger deg ut og noterer 'selvpåført segfault' i hendelsesloggen.");
                    continue;
                }
                // Spilleren skrev 'avslutt'/'quit' -> tilbake til hovedmeny
                running = false;
            }
            else if (p.hasFlag("game_completed")) {
                // 1. Gi spilleren tid til å lese slutt-teksten på Utrullingsterrassen
                term::setQuickActions({});
                std::cout << "\n" << ui::GREEN << "Trykk ENTER for å gå videre til rulleteksten..." << ui::RESET;
                std::string dummy;
                term::readLine(dummy);

                // 2. Kjør end-credits i fullskjerm (samme modus som splashscreen!)
                term::setFullscreenMode(true);
                term::setSplashMusic(true); // Valgfritt: spill av musikk under rulleteksten!
                playEndCredits(p);

                // 3. Avslutt spilløkten -> hopper rett ut til while (appActive) og showSplashScreen()!
                running = false;
            }
            else if (currentRoom != prevRoom && gSettings.autosaveOnRoomChange && currentRoom && currentRoom->safeZone) {
                saveGame(p, currentRoom, allRooms, inventory);
                std::cout << ui::GRAY << Loc::str("ui.prompt.autosaved", "[SYSTEM] Autolagret i sikker sone.") << "\n" << ui::RESET;
            }

        }
    }

    return 0;

}

int main(int argc, char** argv) {
    return term::runMainLoop(gameMain, argc, argv);
}