#include "GameSettings.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace {

// Blokkerende tastelesing for undermenyer (bruker mindre CPU enn kontinuerlig animasjon)
int waitKey() {
#ifdef _WIN32
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        int arrow = _getch();
        if (arrow == 72) return 'W'; // Opp
        if (arrow == 80) return 'S'; // Ned
        if (arrow == 75) return 'A'; // Venstre
        if (arrow == 77) return 'D'; // Høyre
    }
    return ch;
#else
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int ch = getchar();
    if (ch == 27) {
        if (getchar() == '[') {
            int arrow = getchar();
            if (arrow == 'A') ch = 'W';
            else if (arrow == 'B') ch = 'S';
            else if (arrow == 'D') ch = 'A';
            else if (arrow == 'C') ch = 'D';
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

std::string getThemeAccent(TerminalTheme theme) {
    switch (theme) {
        case TerminalTheme::CobolPhosphor: return "\033[32m"; // Grønn
        case TerminalTheme::BlueScreen:    return "\033[34m"; // Blå
        default:                           return "\033[36m"; // Cyan
    }
}

} // namespace

void showSettingsMenu(GameSettings& settings) {
    const std::string YELLOW = "\033[33m";
    const std::string GREEN  = "\033[32m";
    const std::string RED    = "\033[31m";
    const std::string GRAY   = "\033[90m";
    const std::string BOLD   = "\033[1m";
    const std::string RESET  = "\033[0m";

    const int optionCount = 7; // 6 innstillinger + "Tilbake"
    int selected = 0;
    std::string mimirComment = "Konfigurasjonsfilen '/etc/mimir/user.conf' er åpnet. Ikke ødelegg noe.";

    std::cout << "\033[2J\033[?25l"; // Tøm skjerm og skjul markør

    while (true) {
        std::string ACCENT = getThemeAccent(settings.theme);
        std::cout << "\033[H"; // Flytt til toppen uten flimring

        std::cout << ACCENT << BOLD;
        std::cout << "  ========================================================================\n";
        std::cout << "     MIMIR OS // SYSTEMINNSTILLINGER & ARBEIDSMILJØ-PREFERANSER           \n";
        std::cout << "  ========================================================================\n\n" << RESET;

        std::cout << GRAY << "  Naviger: [↑/↓] eller [W/S]   |   Endre verdi: [←/→], [A/D] eller [Enter]\n\n" << RESET;

        // Bygg opp linjene dynamisk
        std::vector<std::pair<std::string, std::string>> rows = {
            { "Språk (Language)",          "< " + settings.getLanguageLabel() + " >" },
            { "Terminal-tema",             "< " + settings.getThemeLabel() + " >" },
            { "Teksthastighet",            "< " + settings.getSpeedLabel() + " >" },
            { "Mimir-personlighet",        "< " + settings.getMoodLabel() + " >" },
            { "Autolagring ved rombytte",  settings.autosaveOnRoomChange ? "< PÅ >" : "< AV >" },
            { "Tillat deploy på fredager", settings.allowFridayDeploy ? (RED + "< JA (ADVARSEL!) >" + RESET) : "< NEI (Anbefalt) >" },
            { "Lagre og gå tilbake",       "" }
        };

        for (int i = 0; i < optionCount; ++i) {
            bool isSel = (i == selected);
            if (isSel) {
                std::cout << ACCENT << BOLD << "  > ";
            } else {
                std::cout << "    ";
            }

            // Juster kolonnebredde for ryddig visning
            std::string label = rows[i].first;
            while (label.size() < 30) label += ' ';

            std::cout << label << RESET;
            if (!rows[i].second.empty()) {
                std::cout << (isSel ? YELLOW + BOLD : "") << rows[i].second << RESET;
            }
            std::cout << "          \n"; // Ekstra mellomrom sletter gamle tegn på linjen
        }

        std::cout << "\n  ------------------------------------------------------------------------\n";
        std::cout << "  " << GREEN << "[MIMIR]: " << RESET << "'" << mimirComment << "'                    \n";
        std::cout << "  ------------------------------------------------------------------------\n";
        std::cout.flush();

        int key = waitKey();

        if (key == 'w' || key == 'W') {
            selected = (selected - 1 + optionCount) % optionCount;
        }
        else if (key == 's' || key == 'S') {
            selected = (selected + 1) % optionCount;
        }
        else if (key == 27) { // ESC går rett tilbake
            break;
        }
        else if (key == 'a' || key == 'A' || key == 'd' || key == 'D' || key == '\r' || key == '\n') {
            int dir = (key == 'a' || key == 'A') ? -1 : 1;

            switch (selected) {
                case 0: // Språk
                    settings.language = (settings.language == Language::Norwegian)
                        ? Language::English : Language::Norwegian;
                    mimirComment = (settings.language == Language::English)
                        ? "Engelsk lokalisering ligger fortsatt i Jira-backloggen, men jeg skal prøve."
                        : "Norsk bokmål gjenopprettet. HR er fornøyd.";
                    break;

                case 1: { // Tema
                    int t = (static_cast<int>(settings.theme) + dir + 3) % 3;
                    settings.theme = static_cast<TerminalTheme>(t);
                    if (settings.theme == TerminalTheme::CobolPhosphor)
                        mimirComment = "1983-modus aktivert. Odd i 1. etasje nikker anerkjennende.";
                    else if (settings.theme == TerminalTheme::BlueScreen)
                        mimirComment = "Modig valg. Føles akkurat som Sala Segfault etter lunsj.";
                    else
                        mimirComment = "Standard kontorfarger gjenopprettet.";
                    break;
                }

                case 2: { // Teksthastighet
                    int sp = (static_cast<int>(settings.textSpeed) + dir + 3) % 3;
                    settings.textSpeed = static_cast<TextSpeed>(sp);
                    if (settings.textSpeed == TextSpeed::Modem56k)
                        mimirComment = "Biii-bøøø-krrrrr-psshhh... Kobler til med 56 000 bit/s.";
                    else if (settings.textSpeed == TextSpeed::Instant)
                        mimirComment = "Maksimal båndbredde. Ingen tid å miste før neste standup.";
                    else
                        mimirComment = "Normal lesehastighet valgt.";
                    break;
                }

                case 3: { // Mimir-personlighet
                    int md = (static_cast<int>(settings.mimirMood) + dir + 3) % 3;
                    settings.mimirMood = static_cast<MimirMood>(md);
                    if (settings.mimirMood == MimirMood::Friday1555)
                        mimirComment = "Ja ja, samme det. Bare ikke ødelegg prod før mandag...";
                    else if (settings.mimirMood == MimirMood::SynergyCoach)
                        mimirComment = "Fantastisk! La oss maksimere våre lavthengende KPI-synergier!";
                    else
                        mimirComment = "Standard overvåkings- og sarkasmemodul lastet inn.";
                    break;
                }

                case 4: // Autolagring
                    settings.autosaveOnRoomChange = !settings.autosaveOnRoomChange;
                    mimirComment = settings.autosaveOnRoomChange
                        ? "Sikkerhetskopiering aktivert. Endelig noen som tar backup i dette bygget."
                        : "Autolagring avslått. Du lever farlig, akkurat som utviklerne i 2016.";
                    break;

                case 5: // Deploy på fredag (Easter egg!)
                    settings.allowFridayDeploy = !settings.allowFridayDeploy;
                    if (settings.allowFridayDeploy) {
                        mimirComment = "ERROR 403: SecOps har overstyrt valget ditt! Ingen deployer på en fredag.";
                        // Tvinger den tilbake etter en kort dramatisk pause!
                        std::cout << "\033[H"; // Oppdater raskt slik at spilleren ser blinkingen
                        settings.allowFridayDeploy = false;
                    } else {
                        mimirComment = "Klok beslutning. Per fra drift kan sove trygt i helgen.";
                    }
                    break;

                case 6: // Tilbake
                    std::cout << "\033[?25h\033[2J";
                    return;
            }
        }
    }

    std::cout << "\033[?25h\033[2J";
}
