#include "SplashScreen.h"
#include "Terminal.h"
#include "GameSettings.h"
#include "Localization.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#endif

namespace {

// Centers an ASCII line inside the ~108-char fullscreen CRT viewport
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

} // namespace

MenuChoice showSplashScreen(const GameSettings& settings) {
    const SplashPalette pal = getSplashPalette(settings.theme);
    const std::string RED    = "\033[31m";
    const std::string GREEN  = "\033[32m";
    const std::string BOLD   = "\033[1m";
    const std::string STRIKE = "\033[9m";
    const std::string RESET  = "\033[0m";

    const bool isEn = (settings.language == Language::English);

    // Every mug row is strictly 20 visible characters wide:
    // Cup body sits in columns 0..13 (width 14), handle sits in columns 14..17, 2 trailing spaces.
    // Steam is centered directly above columns 0..13!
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

    // Symmetrical 6-line block-art KONTORET logo (70 visible chars wide)
    const std::vector<std::string> kontoretLogo = {
        "██╗  ██╗ ██████╗ ███╗   ██╗████████╗ ██████╗ ██████╗ ███████╗████████╗",
        "██║ ██╔╝██╔═══██╗████╗  ██║╚══██╔══╝██╔═══██╗██╔══██╗██╔════╝╚══██╔══╝",
        "█████╔╝ ██║   ██║██╔██╗ ██║   ██║   ██║   ██║██████╔╝█████╗     ██║   ",
        "██╔═██╗ ██║   ██║██║╚██╗██║   ██║   ██║   ██║██╔══██╗██╔══╝     ██║   ",
        "██║  ██╗╚██████╔╝██║ ╚████║   ██║   ╚██████╔╝██║  ██║███████╗   ██║   ",
        "╚═╝  ╚═╝ ╚═════╝ ╚═╝  ╚═══╝   ╚═╝    ╚═════╝ ╚═╝  ╚═╝╚══════╝   ╚═╝   "
    };

    int selected = 0;
    int frame = 0;

    std::cout << "\033[2J";
    setCursorVisible(false);

    while (true) {
        resetCursorTop();

        const std::string margin = leftMargin(108, 74);
        const std::string divider(74, '=');

        bool isGlitching  = (frame % 24 >= 18 && frame % 24 <= 21);
        bool isHardGlitch = (frame % 24 == 20);

        // Top border
        std::cout << "\n" << margin << pal.primary << BOLD << divider << RESET << "\n\n";

        // Spaced subtitle with VANLIG -> [SEGFAULT] strikethrough glitch
        if (isEn) {
            if (isHardGlitch) {
                std::string styled = pal.primary + BOLD + "A   " + RESET
                                   + RED + BOLD + STRIKE + "R O U T I N E" + RESET
                                   + RED + BOLD + "  [ S E G F A U L T ]" + RESET;
                std::cout << padCenter(styled, 38) << "\n\n";
            } else if (isGlitching) {
                std::string styled = pal.primary + BOLD + "A   " + RESET
                                   + RED + STRIKE + "R O U T I N E" + RESET
                                   + pal.primary + BOLD + "   D A Y   A T   T H E" + RESET;
                std::cout << padCenter(styled, 39) << "\n\n";
            } else {
                std::string styled = pal.primary + BOLD + "A   " + RESET
                                   + pal.highlight + BOLD + "R O U T I N E" + RESET
                                   + pal.primary + BOLD + "   D A Y   A T   T H E" + RESET;
                std::cout << padCenter(styled, 39) << "\n\n";
            }
        } else {
            if (isHardGlitch) {
                std::string styled = pal.primary + BOLD + "E N   " + RESET
                                   + RED + BOLD + STRIKE + "V A N L I G" + RESET
                                   + RED + BOLD + "  [ S E G F A U L T ]" + RESET;
                std::cout << padCenter(styled, 38) << "\n\n";
            } else if (isGlitching) {
                std::string styled = pal.primary + BOLD + "E N   " + RESET
                                   + RED + STRIKE + "V A N L I G" + RESET
                                   + pal.primary + BOLD + "   D A G   P Å" + RESET;
                std::cout << padCenter(styled, 31) << "\n\n";
            } else {
                std::string styled = pal.primary + BOLD + "E N   " + RESET
                                   + pal.highlight + BOLD + "V A N L I G" + RESET
                                   + pal.primary + BOLD + "   D A G   P Å" + RESET;
                std::cout << padCenter(styled, 31) << "\n\n";
            }
        }

        // Main symmetrical KONTORET logo
        for (const auto& line : kontoretLogo) {
            std::cout << padCenter(pal.primary + BOLD + line + RESET, 70) << "\n";
        }

        std::string tagline = isEn
            ? "CORPORATE DUNGEON CRAWLER  //  MIMIR OS v0.9-alpha"
            : "ET TEKSTBASERT KONTOR-RPG  //  MIMIR OS v0.9-alpha";
        std::cout << "\n" << padCenter(pal.muted + tagline + RESET, static_cast<int>(tagline.size())) << "\n";
        std::cout << margin << pal.primary << BOLD << divider << RESET << "\n\n";

        // Steam animation + Menu header (each left column is strictly 20 visible chars)
        std::string steam = pal.muted + steamFrames[(frame / 3) % steamFrames.size()] + RESET;
        std::string menuHeader = isEn
            ? "MAIN MENU (Use Arrow Keys / 1-4 + Enter)"
            : "HOVEDMENY (Bruk piltaster / 1-4 + Enter)";

        // Row -1: Steam centered over cup + Menu header
        std::cout << margin << "    " << steam << "    " << BOLD << menuHeader << RESET << "\n";

        // Row 0: Cup rim (14 chars + 6 spaces = 20) + top separator
        std::cout << margin << "    " << pal.highlight << "╔════════════╗      " << RESET
                  << "    " << pal.muted << "------------------------------------------" << RESET << "\n";

        // Row 1: Coffee surface + handle top + Menu item 1
        std::cout << margin << "    " << pal.highlight << "║" << pal.primary << "▓▓▓▓▓▓▓▓▓▓▓▓" << pal.highlight << "╠══╗   " << RESET << "    ";
        if (selected == 0) std::cout << pal.primary << BOLD << " > [1] " << menuItems[0] << " <" << RESET << "\n";
        else               std::cout << "   [1] " << menuItems[0] << "\n";

        // Row 2: JAVA 1.8 label + handle middle + Menu item 2
        std::cout << margin << "    " << pal.highlight << "║  " << GREEN << "JAVA 1.8" << pal.highlight << "  ║  ║   " << RESET << "    ";
        if (selected == 1) std::cout << pal.primary << BOLD << " > [2] " << menuItems[1] << " <" << RESET << "\n";
        else               std::cout << "   [2] " << menuItems[1] << "\n";

        // Row 3: Cup lower wall + handle bottom + Menu item 3
        std::cout << margin << "    " << pal.highlight << "║            ╠══╝   " << RESET << "    ";
        if (selected == 2) std::cout << pal.primary << BOLD << " > [3] " << menuItems[2] << " <" << RESET << "\n";
        else               std::cout << "   [3] " << menuItems[2] << "\n";

        // Row 4: Cup base + Menu item 4
        std::cout << margin << "    " << pal.highlight << "╚════════════╝      " << RESET << "    ";
        if (selected == 3) std::cout << pal.primary << BOLD << " > [4] " << menuItems[3] << " <" << RESET << "\n";
        else               std::cout << "   [4] " << menuItems[3] << "\n";

        // Row 5: Saucer centered under cup + bottom separator
        std::cout << margin << "   " << pal.muted << "▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀     " << RESET
                  << "    " << pal.muted << "------------------------------------------" << RESET << "\n\n";

        // Rotating MIMIR status ticker
        const std::string& quote = mimirQuotes[(frame / 35) % mimirQuotes.size()];
        std::cout << margin << "  " << GREEN << "[MIMIR]: " << RESET << quote << "\n\n";

        // Subtle footer showing active theme & language
        std::string footer = (isEn ? "LANGUAGE: ENGLISH" : "SPRÅK: NORSK BOKMÅL")
                           + std::string("   |   ")
                           + (isEn ? "THEME: " : "TEMA: ") + settings.getThemeLabel();
        std::cout << padCenter(pal.muted + footer + RESET, static_cast<int>(footer.size())) << "\n";

        std::cout.flush();

        // Poll input across 5 x 20ms slices (~100ms per frame) for snappy menu response
        for (int step = 0; step < 5; ++step) {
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
