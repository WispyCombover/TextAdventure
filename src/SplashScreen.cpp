#include "SplashScreen.h"
#include "Terminal.h"
#include "GameSettings.h"
#include "Localization.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <random>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#endif

namespace {

std::string padCenter(const std::string& ansiText, int visibleLen, int viewportChars = 108) {
    int pad = (viewportChars - visibleLen) / 2;
    if (pad < 0) pad = 0;
    return std::string(static_cast<size_t>(pad), ' ') + ansiText;
}

std::string leftMargin(int viewportChars = 108, int contentWidth = 74) {
    int pad = (viewportChars - contentWidth) / 2;
    if (pad < 0) pad = 0;
    return std::string(static_cast<size_t>(pad), ' ');
}

void setCursorVisible(bool visible) {
#ifndef USE_RAYLIB_GUI
    std::cout << (visible ? "\033[?25h" : "\033[?25l");
#else
    (void)visible;
#endif
}

void resetCursorTop() {
#ifdef USE_RAYLIB_GUI
    term::clear();
#else
    std::cout << "\033[H";
#endif
}

int pollKey() {
#ifdef USE_RAYLIB_GUI
    return static_cast<unsigned char>(term::pollKey());
#elif defined(_WIN32)
    if (!_kbhit()) return 0;
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        int arrow = _getch();
        if (arrow == 72) return 'W'; // Opp
        if (arrow == 80) return 'S'; // Ned
    }
    return ch;
#else
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    int oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

    int ch = getchar();

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);

    if (ch == EOF) return 0;
    if (ch == 27) {
        if (getchar() == '[') {
            int arrow = getchar();
            if (arrow == 'A') return 'W';
            if (arrow == 'B') return 'S';
        }
    }
    return ch;
#endif
}

struct SplashPalette {
    std::string primary;
    std::string highlight;
    std::string muted;
};

SplashPalette getSplashPalette(TerminalTheme theme) {
    switch (theme) {
        case TerminalTheme::CobolPhosphor:
            return { "\033[32m", "\033[92m", "\033[32m" };
        case TerminalTheme::BlueScreen:
            return { "\033[94m", "\033[97m", "\033[34m" };
        default:
            return { "\033[36m", "\033[33m", "\033[90m" };
    }
}

struct WizardGhost {
    bool active = false;
    int x = 0;
    int y = 0;
    int timer = 0;
    int maxDuration = 24;
    int cooldown = 8;

    // Safe margin spots (x, y) around the 108-wide splash screen.
    // Left spots have x < 20; Right spots have x >= 80.
    const std::vector<std::pair<int, int>> spawnSpots = {
        { 3,  2 },  // Top-left beside subtitle
        { 95, 2 },  // Top-right beside subtitle
        { 3,  12 }, // Mid-left above coffee cup
        { 95, 13 }, // Mid-right beside menu
        { 95, 17 }, // Bottom-right beside menu
        { 3,  18 }  // Bottom-left below coffee cup
    };

    void update(std::mt19937& rng) {
        if (!active) {
            if (--cooldown <= 0) {
                std::uniform_int_distribution<size_t> dist(0, spawnSpots.size() - 1);
                auto spot = spawnSpots[dist(rng)];
                x = spot.first;
                y = spot.second;
                timer = 0;
                active = true;
            }
        } else {
            if (++timer >= maxDuration) {
                active = false;
                std::uniform_int_distribution<int> cdDist(8, 22);
                cooldown = cdDist(rng);
            }
        }
    }

    int getVisibilityStage() const {
        if (!active) return 0;
        if (timer < 4 || timer >= maxDuration - 4) return 1;
        return 2;
    }

    // 4 lines tall, 8 chars wide (wizard only, no git conflict markers)
    std::vector<std::string> getSprite() const {
        bool facingLeft = (x >= 50);
        bool isBlinking = (timer == 9 || timer == 10 || timer == 16);

        std::string face;
        if (facingLeft) {
            face = isBlinking ? "( -_-) " : "(o_o ) ";
        } else {
            face = isBlinking ? "( -_-) " : "( o_o) ";
        }

        return {
            R"(   /\   )",
            R"(  /  \  )",
            " " + face,
            R"( /|__|\ )"
        };
    }
};

} // namespace

MenuChoice showSplashScreen(const GameSettings& settings) {
    const SplashPalette pal = getSplashPalette(settings.theme);
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string MAGENTA = "\033[35m";
    const std::string BOLD    = "\033[1m";
    const std::string STRIKE  = "\033[9m";
    const std::string RESET   = "\033[0m";

    const bool isEn = (settings.language == Language::English);

    const std::vector<std::string> steamFrames = {
        "  (  )  (  )        ",
        "   ) (   ) (        ",
        "  (   ) (  )        ",
        "   )  (  ) (        "
    };

    const std::vector<std::string> mimirQuotesNo = {
        "MIMIR OS v0.9-alpha // Status: Helt normal arbeidsdag...",
        "ADVARSEL: Unhandled exception i kaffemaskinen (2. etasje)",
        "INFO: 412 møter booket uten agenda. Synergi: 100%",
        "ALARM: Deadlinemonster(TM) observert nær produksjon!"
    };

    const std::vector<std::string> mimirQuotesEn = {
        "MIMIR OS v0.9-alpha // Status: Completely routine workday...",
        "WARNING: Unhandled exception in the coffee machine (2nd Floor)",
        "INFO: 412 meetings booked with no agenda. Synergy: 100%",
        "ALERT: Deadline Monster(TM) spotted near production!"
    };

    const auto& mimirQuotes = isEn ? mimirQuotesEn : mimirQuotesNo;

    const std::vector<std::string> menuItemsNo = {
        "Nytt spill",
        "Last inn lagret spill",
        "Innstillinger (Settings)",
        "Avslutt"
    };

    const std::vector<std::string> menuItemsEn = {
        "New Game",
        "Load Saved Game",
        "Settings",
        "Quit"
    };

    const auto& menuItems = isEn ? menuItemsEn : menuItemsNo;

    const std::vector<std::string> officeLogo = {
        " ██████╗ ███████╗███████╗██╗ ██████╗███████╗",
        "██╔═══██╗██╔════╝██╔════╝██║██╔════╝██╔════╝",
        "██║   ██║█████╗  █████╗  ██║██║     █████╗  ",
        "██║   ██║██╔══╝  ██╔══╝  ██║██║     ██╔══╝  ",
        "╚██████╔╝██║     ██║     ██║╚██████╗███████╗",
        " ╚═════╝ ╚═╝     ╚═╝     ╚═╝ ╚═════╝╚══════╝"
    };

    const std::vector<std::string> kontoretLogo = {
        "██╗  ██╗ ██████╗ ███╗   ██╗████████╗ ██████╗ ██████╗ ███████╗████████╗",
        "██║ ██╔╝██╔═══██╗████╗  ██║╚══██╔══╝██╔═══██╗██╔══██╗██╔════╝╚══██╔══╝",
        "█████╔╝ ██║   ██║██╔██╗ ██║   ██║   ██║   ██║██████╔╝█████╗     ██║   ",
        "██╔═██╗ ██║   ██║██║╚██╗██║   ██║   ██║   ██║██╔══██╗██╔══╝     ██║   ",
        "██║  ██╗╚██████╔╝██║ ╚████║   ██║   ╚██████╔╝██║  ██║███████╗   ██║   ",
        "╚═╝  ╚═╝ ╚═════╝ ╚═╝  ╚═══╝   ╚═╝    ╚═════╝ ╚═╝  ╚═╝╚══════╝   ╚═╝   "
    };

    const auto& activeLogo = isEn ? officeLogo : kontoretLogo;
    const int logoWidth = isEn ? 44 : 70;

    std::mt19937 rng(std::random_device{}());
    WizardGhost wizard;

    int selected = 0;
    int frame = 0;

    std::cout << "\033[2J";
    setCursorVisible(false);

    while (true) {
        resetCursorTop();

        wizard.update(rng);
        int wizStage = wizard.getVisibilityStage();
        std::vector<std::string> wizSprite = (wizStage > 0) ? wizard.getSprite() : std::vector<std::string>{};

        int rowIdx = 0;

        auto printRow = [&](std::string line, int visibleLen) {
            int currentRow = rowIdx++;
            int endCol = visibleLen;

            if (wizStage > 0 && currentRow >= wizard.y && currentRow < wizard.y + static_cast<int>(wizSprite.size())) {
                std::string art = wizSprite[currentRow - wizard.y];
                int artLen = static_cast<int>(art.size());

                if (wizStage == 1) {
                    for (size_t i = 0; i < art.size(); ++i) {
                        if (art[i] != ' ' && (i + frame) % 2 == 0) {
                            art[i] = (i % 3 == 0) ? ':' : '.';
                        }
                    }
                }

                std::string wizColor = (wizStage == 1) ? pal.muted : MAGENTA;
                std::string coloredArt = wizColor + art + RESET;

                if (wizard.x < 20) {
                    size_t needed = static_cast<size_t>(wizard.x) + art.size();
                    if (line.empty()) {
                        line.assign(needed, ' ');
                        endCol = static_cast<int>(needed);
                    }
                    if (line.size() >= needed && line.substr(0, needed) == std::string(needed, ' ')) {
                        line.replace(wizard.x, art.size(), coloredArt);
                    }
                } else {
                    int spacesNeeded = wizard.x - visibleLen;
                    if (spacesNeeded >= 1) {
                        line += std::string(static_cast<size_t>(spacesNeeded), ' ') + coloredArt;
                        endCol = wizard.x + artLen;
                    }
                }
            }

            // Pad with spaces up to column 106 instead of \033[K (Raylib terminal renderer doesn't support \033[K)
            int trailingSpaces = 106 - endCol;
            if (trailingSpaces > 0) {
                line += std::string(static_cast<size_t>(trailingSpaces), ' ');
            }
            std::cout << line << "\n";
        };

        const std::string margin = leftMargin(108, 74);
        const int marginLen = static_cast<int>(margin.size());
        const std::string divider(74, '=');

        bool isGlitching  = (frame % 24 >= 18 && frame % 24 <= 21);
        bool isHardGlitch = (frame % 24 == 20);

        // Row 0: Blank
        printRow("", 0);
        // Row 1: Top border
        printRow(margin + pal.primary + BOLD + divider + RESET, marginLen + 74);
        // Row 2: Blank
        printRow("", 0);

        // Row 3: Subtitle
        if (isEn) {
            if (isHardGlitch) {
                std::string styled = pal.primary + BOLD + "A   " + RESET
                                   + RED + BOLD + STRIKE + "R O U T I N E" + RESET
                                   + RED + BOLD + "  [ S E G F A U L T ]" + RESET;
                printRow(padCenter(styled, 38), (108 - 38) / 2 + 38);
            } else if (isGlitching) {
                std::string styled = pal.primary + BOLD + "A   " + RESET
                                   + RED + STRIKE + "R O U T I N E" + RESET
                                   + pal.primary + BOLD + "   D A Y   A T   T H E" + RESET;
                printRow(padCenter(styled, 39), (108 - 39) / 2 + 39);
            } else {
                std::string styled = pal.primary + BOLD + "A   " + RESET
                                   + pal.highlight + BOLD + "R O U T I N E" + RESET
                                   + pal.primary + BOLD + "   D A Y   A T   T H E" + RESET;
                printRow(padCenter(styled, 39), (108 - 39) / 2 + 39);
            }
        } else {
            if (isHardGlitch) {
                std::string styled = pal.primary + BOLD + "E N   " + RESET
                                   + RED + BOLD + STRIKE + "V A N L I G" + RESET
                                   + RED + BOLD + "  [ S E G F A U L T ]" + RESET;
                printRow(padCenter(styled, 38), (108 - 38) / 2 + 38);
            } else if (isGlitching) {
                std::string styled = pal.primary + BOLD + "E N   " + RESET
                                   + RED + STRIKE + "V A N L I G" + RESET
                                   + pal.primary + BOLD + "   D A G   P Å" + RESET;
                printRow(padCenter(styled, 31), (108 - 31) / 2 + 31);
            } else {
                std::string styled = pal.primary + BOLD + "E N   " + RESET
                                   + pal.highlight + BOLD + "V A N L I G" + RESET
                                   + pal.primary + BOLD + "   D A G   P Å" + RESET;
                printRow(padCenter(styled, 31), (108 - 31) / 2 + 31);
            }
        }

        // Row 4: Blank
        printRow("", 0);

        // Rows 5-10: ASCII Logo
        for (const auto& line : activeLogo) {
            int startPad = (108 - logoWidth) / 2;
            printRow(padCenter(pal.primary + BOLD + line + RESET, logoWidth), startPad + logoWidth);
        }

        // Row 11: Blank
        printRow("", 0);

        // Row 12: Tagline
        std::string tagline = isEn
            ? "CORPORATE DUNGEON CRAWLER  //  MIMIR OS v0.9-alpha"
            : "ET TEKSTBASERT KONTOR-RPG  //  MIMIR OS v0.9-alpha";
        int tagLen = static_cast<int>(tagline.size());
        printRow(padCenter(pal.muted + tagline + RESET, tagLen), (108 - tagLen) / 2 + tagLen);

        // Row 13: Bottom border
        printRow(margin + pal.primary + BOLD + divider + RESET, marginLen + 74);
        // Row 14: Blank
        printRow("", 0);

        std::string steam = pal.muted + steamFrames[(frame / 3) % steamFrames.size()] + RESET;
        std::string menuHeader = isEn
            ? "MAIN MENU (Use Arrow Keys / 1-4 + Enter)"
            : "HOVEDMENY (Bruk piltaster / 1-4 + Enter)";

        // Row 15: Steam + Menu header
        printRow(margin + "    " + steam + "    " + BOLD + menuHeader + RESET,
                 marginLen + 4 + 20 + 4 + static_cast<int>(menuHeader.size()));

        // Row 16: Cup rim + top separator
        printRow(margin + "    " + pal.highlight + "╔════════════╗      " + RESET
                 + "    " + pal.muted + "------------------------------------------" + RESET,
                 marginLen + 4 + 20 + 4 + 42);

        // Rows 17-20: Coffee Cup + Menu Items 1-4
        const std::vector<std::string> cupRows = {
            pal.highlight + "║" + pal.primary + "▓▓▓▓▓▓▓▓▓▓▓▓" + pal.highlight + "╠══╗   " + RESET,
            pal.highlight + "║  " + GREEN + "JAVA 1.8" + pal.highlight + "  ║  ║   " + RESET,
            pal.highlight + "║            ╠══╝   " + RESET,
            pal.highlight + "╚════════════╝      " + RESET
        };

        for (int i = 0; i < 4; ++i) {
            std::string itemText;
            int itemVisibleLen = 0;
            if (selected == i) {
                itemText = pal.primary + BOLD + " > [" + std::to_string(i + 1) + "] " + menuItems[i] + " <" + RESET;
                itemVisibleLen = 9 + static_cast<int>(menuItems[i].size());
            } else {
                itemText = "   [" + std::to_string(i + 1) + "] " + menuItems[i];
                itemVisibleLen = 7 + static_cast<int>(menuItems[i].size());
            }
            printRow(margin + "    " + cupRows[i] + "    " + itemText,
                     marginLen + 4 + 20 + 4 + itemVisibleLen);
        }

        // Row 21: Cup saucer + bottom separator
        printRow(margin + "   " + pal.muted + "▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀     " + RESET
                 + "    " + pal.muted + "------------------------------------------" + RESET,
                 marginLen + 3 + 21 + 4 + 42);

        // Row 22: Blank
        printRow("", 0);

        // Row 23: Mimir quote
        const std::string& quote = mimirQuotes[(frame / 35) % mimirQuotes.size()];
        printRow(margin + "  " + GREEN + "[MIMIR]: " + RESET + quote,
                 marginLen + 2 + 9 + static_cast<int>(quote.size()));

        // Row 24: Blank
        printRow("", 0);

        // Row 25: Footer
        std::string footer = (isEn ? "LANGUAGE: ENGLISH" : "SPRÅK: NORSK BOKMÅL")
                           + std::string("   |   ")
                           + (isEn ? "THEME: " : "TEMA: ") + settings.getThemeLabel();
        int footerLen = static_cast<int>(footer.size());
        printRow(padCenter(pal.muted + footer + RESET, footerLen), (108 - footerLen) / 2 + footerLen);

        std::cout.flush();

        for (int step = 0; step < 5; ++step) {
            #ifdef USE_RAYLIB_GUI
                        term::MouseEvent mouse = term::pollMouse();
                        const float charW = 9.8f;
                        const float lineH = 25.0f;
                        const float baseX = 68.0f;
                        const float baseY = 108.0f;

                        // 17 (margin) + 4 + 20 + 4 = 45 chars start; 42 chars wide (45 + 42 = 87)
                        float menuMinX = baseX + 45.0f * charW - 6.0f;
                        float menuMaxX = baseX + 76.0f * charW + 6.0f;

                        bool isHovering = false;
                        if (mouse.x >= menuMinX && mouse.x <= menuMaxX) {
                            for (int i = 0; i < 4; ++i) {
                                float rowTop = baseY + (17 + i) * lineH;
                                if (mouse.y >= rowTop && mouse.y < rowTop + lineH) {
                                    selected = i;
                                    isHovering = true;
                                    term::setHoverRect(menuMinX, rowTop - 1.0f, menuMaxX - menuMinX, lineH, true);
                                    if (mouse.leftClicked) {
                                        term::setHoverRect(0, 0, 0, 0, false);
                                        setCursorVisible(true);
                                        term::clear();
                                        return static_cast<MenuChoice>(selected);
                                    }
                                    break;
                                }
                            }
                        }
                        if (!isHovering) {
                            term::setHoverRect(0, 0, 0, 0, false);
                        }
            #endif


            int key = pollKey();
            if (key != 0) {
                if (key == 'w' || key == 'W') {
                    selected = (selected - 1 + static_cast<int>(menuItems.size())) % static_cast<int>(menuItems.size());
                    break;
                } else if (key == 's' || key == 'S') {
                    selected = (selected + 1) % static_cast<int>(menuItems.size());
                    break;
                } else if (key >= '1' && key <= '4') {
                    selected = key - '1';
                    setCursorVisible(true);
                    term::clear();
                    return static_cast<MenuChoice>(selected);
                } else if (key == '\r' || key == '\n') {
                    setCursorVisible(true);
                    term::clear();
                    return static_cast<MenuChoice>(selected);
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }

        frame++;
    }
}
