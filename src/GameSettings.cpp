#include "GameSettings.h"
GameSettings gSettings;
#include <iostream>
#include <vector>
#include <utility>
#include <fstream>
#include <thread>
#include <chrono>
#include "Localization.h"
#include "Terminal.h"

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace {

int waitKey() {
#ifdef USE_RAYLIB_GUI
    while (true) {
        char k = term::pollKey();
        if (k != 0) return static_cast<unsigned char>(k);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
#elif defined(_WIN32)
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

struct SettingsPalette {
    std::string primary;
    std::string highlight;
    std::string muted;
};

SettingsPalette getSettingsPalette(TerminalTheme theme) {
    switch (theme) {
        case TerminalTheme::CobolPhosphor:
            return { "\033[32m", "\033[92m", "\033[32m" };
        case TerminalTheme::BlueScreen:
            return { "\033[94m", "\033[97m", "\033[34m" };
        default:
            return { "\033[36m", "\033[33m", "\033[90m" };
    }
}

} // namespace

std::string GameSettings::getLanguageLabel() const {
    return (language == Language::Norwegian) ? "Norsk (Bokmål)" : "English (WIP)";
}

std::string GameSettings::getThemeLabel() const {
    switch (theme) {
        case TerminalTheme::DefaultAnsi:   return "Standard Kontor-ANSI";
        case TerminalTheme::CobolPhosphor: return "1983 COBOL-fosfor (Grønn)";
        case TerminalTheme::BlueScreen:    return "Sala Segfault (BSOD-blå)";
    }
    return "Standard";
}

std::string GameSettings::getSpeedLabel() const {
    switch (textSpeed) {
        case TextSpeed::Instant:  return "Umiddelbar (0 ms)";
        case TextSpeed::Normal:   return "Normal (15 ms)";
        case TextSpeed::Modem56k: return "56k Modem (45 ms)";
    }
    return "Normal";
}

std::string GameSettings::getMoodLabel() const {
    switch (mimirMood) {
        case MimirMood::Standard:     return "Passiv-aggressiv (Standard)";
        case MimirMood::Friday1555:   return "Fredag kl. 15:55 (Apatisk)";
        case MimirMood::SynergyCoach: return "Synergi-konsulent (KPI-modus)";
    }
    return "Standard";
}

int GameSettings::getDelayMs() const {
    switch (textSpeed) {
        case TextSpeed::Instant:  return 0;
        case TextSpeed::Normal:   return 15;
        case TextSpeed::Modem56k: return 45;
    }
    return 15;
}

void showSettingsMenu(GameSettings& settings) {
    const std::string GREEN = "\033[32m";
    const std::string RED   = "\033[31m";
    const std::string BOLD  = "\033[1m";
    const std::string RESET = "\033[0m";

    const int optionCount = 10;
    int selected = 0;
    std::string mimirComment = "Konfigurasjonsfilen '/etc/mimir/user.conf' er åpnet. Ikke ødelegg noe.";

#ifndef USE_RAYLIB_GUI
    std::cout << "\033[2J\033[?25l";
#endif

    while (true) {
        SettingsPalette pal = getSettingsPalette(settings.theme);
#ifdef USE_RAYLIB_GUI
        term::clear();
        //term::setHoverRect(68.0f + 16.0f, 108.0f + (6 + selected) * 25.0f - 2.0f, 700.0f, 24.0f, true);
#else
        std::cout << "\033[H";
#endif

        std::cout << pal.primary << BOLD;
        std::cout << "  ========================================================================\n";
        std::cout << "     MIMIR OS // SYSTEMINNSTILLINGER & ARBEIDSMILJØ-PREFERANSER           \n";
        std::cout << "  ========================================================================\n\n" << RESET;

        std::cout << pal.muted << "  Naviger: [↑/↓] eller [W/S]   |   Endre verdi: [←/→], [A/D] eller [Enter]\n\n" << RESET;

        std::vector<std::pair<std::string, std::string>> rows = {
            { "Språk (Language)",          "< " + settings.getLanguageLabel() + " >" },
            { "Terminal-tema",             "< " + settings.getThemeLabel() + " >" },
            { "Teksthastighet",            "< " + settings.getSpeedLabel() + " >" },
            { "Mimir-personlighet",        "< " + settings.getMoodLabel() + " >" },
            { "Autolagring ved rombytte",  settings.autosaveOnRoomChange ? "< PÅ >" : "< AV >" },
            { "Terninganimasjon", settings.animateDiceRolls ? "< PÅ >" : "< AV >" },
            { "Lydeffekter (CRT-synth)", settings.soundEffects ? "< PÅ >" : "< AV >" },
            { "Skrivemaskintikking (Tekst)", settings.typewriterSound ? "< PÅ >" : "< AV >" },
            { "Tillat deploy på fredager", settings.allowFridayDeploy ? (RED + "< JA (ADVARSEL!) >" + RESET) : "< NEI (Anbefalt) >" },
            { "Lagre og gå tilbake",       "" }
        };

        for (int i = 0; i < optionCount; ++i) {
            bool isSel = (i == selected);
            if (isSel) {
                std::cout << pal.primary << BOLD << "  > ";
            } else {
                std::cout << "    ";
            }

            std::string label = rows[i].first;
            while (label.size() < 30) label += ' ';

            std::cout << label << RESET;
            if (!rows[i].second.empty()) {
                std::cout << (isSel ? pal.highlight + BOLD : "") << rows[i].second << RESET;
            }
            std::cout << "               \n";
        }

        std::cout << "\n  ------------------------------------------------------------------------\n";
        std::cout << "  " << GREEN << "[MIMIR]: " << RESET << "'" << mimirComment << "'                    \n";
        std::cout << "  ------------------------------------------------------------------------\n";
        std::cout.flush();

        int key = 0;
        while (key == 0) {
        #ifdef USE_RAYLIB_GUI
                    term::MouseEvent mouse = term::pollMouse();
                    const float charW = 9.8f;
                    const float lineH = 25.0f;
                    const float baseX = 68.0f + 2.0f * charW - 6.0f;
                    const float baseY = 108.0f;
                    const float boxW  = 72.0f * charW + 12.0f;


                    bool isHovering = false;
                    if (mouse.x >= baseX && mouse.x <= baseX + boxW) {
                        for (int i = 0; i < optionCount; ++i) {
                            float rowTop = baseY + (6 + i) * lineH;
                            if (mouse.y >= rowTop && mouse.y < rowTop + lineH) {
                                isHovering = true;
                                term::setHoverRect(baseX, rowTop - 1.0f, boxW, lineH, true);
                                if (selected != i) {
                                    selected = i;
                                    key = -1;
                                }
                                if (mouse.leftClicked) {
                                    key = '\n';
                                } else if (mouse.rightClicked) {
                                    key = 'a';
                                }
                                break;
                            }
                        }
                    }
                    if (!isHovering) {
                        term::setHoverRect(0, 0, 0, 0, false);
                    }
                    if (key != 0) break;
                    char k = term::pollKey();
                    if (k != 0) {
                        key = static_cast<unsigned char>(k);
                        break;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(16));
        #else
                    key = waitKey();
        #endif
        }

        if (key == 'w' || key == 'W') {
            selected = (selected - 1 + optionCount) % optionCount;
        }
        else if (key == 's' || key == 'S') {
            selected = (selected + 1) % optionCount;
        }
        else if (key == 27) { // ESC
            break;
        }
        else if (key == 'a' || key == 'A' || key == 'd' || key == 'D' || key == '\r' || key == '\n') {
            int dir = (key == 'a' || key == 'A') ? -1 : 1;

            switch (selected) {
                case 0:
                    settings.language = (settings.language == Language::Norwegian)
                        ? Language::English : Language::Norwegian;
                    Loc::setLanguage(settings.language);
                    mimirComment = (settings.language == Language::English)
                        ? "Engelsk lokalisering ligger fortsatt i Jira-backloggen, men jeg skal prøve."
                        : "Norsk bokmål gjenopprettet. HR er fornøyd.";
                    break;

                case 1: {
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

                case 2: {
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

                case 3: {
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

                case 4:
                    settings.autosaveOnRoomChange = !settings.autosaveOnRoomChange;
                    mimirComment = settings.autosaveOnRoomChange
                        ? "Sikkerhetskopiering aktivert. Endelig noen som tar backup i dette bygget."
                        : "Autolagring avslått. Du lever farlig, akkurat som utviklerne i 2016.";
                    break;

                case 5:
                    settings.animateDiceRolls = !settings.animateDiceRolls;
                    mimirComment = settings.animateDiceRolls
                        ? "Fysisk terningrulling simulert. Øker spenningen med 14,2 %."
                        : "Terninganimasjon deaktivert. Effektivitet foran dramatikk.";
                    break;

                case 6:
                    settings.soundEffects = !settings.soundEffects;
                    if (settings.soundEffects) {
                        term::playSound(term::SoundCue::CritSuccess);
                        mimirComment = "PC-speaker-synthesizer aktivert. Kollegaene dine i åpent landskap elsker deg.";
                    } else {
                        mimirComment = "Lydløs modus. Perfekt for å spille i et Teams-møte.";
                    }
                    break;

                case 7:
                    settings.typewriterSound = !settings.typewriterSound;
                    if (settings.typewriterSound) {
                        term::playSound(term::SoundCue::TypeBlip);
                        mimirComment = "Teleprinter-klikking aktivert. Høres ut som 1984 i kjelleren.";
                    } else {
                        mimirComment = "Stille tekstutskrift valgt. Ingen unødvendige forstyrrelser.";
                    }
                    break;

                case 8:
                    mimirComment = "ERROR 403: SecOps har låst denne bryteren! Ingen deployer på en fredag.";
                    settings.allowFridayDeploy = false;
                    break;

                case 9:
                    term::setHoverRect(0, 0, 0, 0, false);
                    std::cout << "\033[?25h\033[2J\033[H";
                    saveSettings(settings);
                    return;

            }
        }
    }

    term::setHoverRect(0, 0, 0, 0, false);
    std::cout << "\033[?25h\033[2J\033[H";
}

void saveSettings(const GameSettings& settings) {
    std::ofstream out("settings.cfg");
    if (!out) return;
    out << static_cast<int>(settings.language) << "\n"
        << static_cast<int>(settings.theme) << "\n"
        << static_cast<int>(settings.textSpeed) << "\n"
        << static_cast<int>(settings.mimirMood) << "\n"
        << (settings.autosaveOnRoomChange ? 1 : 0) << "\n"
        << (settings.animateDiceRolls ? 1 : 0) << "\n"
        << (settings.soundEffects ? 1 : 0) << "\n"
        << (settings.typewriterSound ? 1 : 0) << "\n";
}

void loadSettings(GameSettings& settings) {
    std::ifstream in("settings.cfg");
    if (!in) return;
    int lang = 0, theme = 0, speed = 1, mood = 0, autosave = 1, animDice = 1, sfx = 1, typeSfx = 1;
    if (in >> lang >> theme >> speed >> mood >> autosave) {
        settings.language = static_cast<Language>(lang);
        settings.theme = static_cast<TerminalTheme>(theme);
        settings.textSpeed = static_cast<TextSpeed>(speed);
        settings.mimirMood = static_cast<MimirMood>(mood);
        settings.autosaveOnRoomChange = (autosave != 0);
        if (in >> animDice) settings.animateDiceRolls = (animDice != 0);
        if (in >> sfx)      settings.soundEffects = (sfx != 0);
        if (in >> typeSfx)  settings.typewriterSound = (typeSfx != 0);
    }
}

