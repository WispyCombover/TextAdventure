#include "SplashScreen.h"
#include "Terminal.h"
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
    return;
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

    const std::vector<std::string> steamFrames = {
        "   (  )   (   )           ",
        "    ) (    ) (            ",
        "   (   )  (  )            ",
        "    )  (   ) (            "
    };

    const std::vector<std::string> mimirQuotes = {
        "MIMIR OS v0.9-alpha // Status: Helt normal arbeidsdag...         ",
        "ADVARSEL: Unhandled exception i kaffemaskinen (2. etasje)          ",
        "INFO: 412 møter booket uten agenda. Synergi: 100%                ",
        "ALARM: Deadlinemonster(TM) observert nær produksjon!             "
    };

    const std::vector<std::string> menuItems = {
        "Nytt spill",
        "Last inn lagret spill",
        "Innstillinger (Settings)",
        "Avslutt"
    };

    int selected = 0;
    int frame = 0;

    std::cout << "\033[2J";
    setCursorVisible(false);

    while (true) {
        resetCursorTop();

        bool isGlitching  = (frame % 24 >= 18 && frame % 24 <= 21);
        bool isHardGlitch = (frame % 24 == 20);

        std::string vanligWord;
        if (isHardGlitch) {
            vanligWord = RED + BOLD + STRIKE + "VANLIG" + RESET + RED + " [SEGFAULT]" + RESET;
        } else if (isGlitching) {
            vanligWord = RED + STRIKE + "VANLIG" + RESET + "           ";
        } else {
            vanligWord = pal.highlight + BOLD + "VANLIG" + RESET + "           ";
        }

        std::string steam = pal.muted + steamFrames[(frame / 3) % steamFrames.size()] + RESET;

        std::cout << pal.primary << BOLD;
        std::cout << "  ========================================================================\n";
        std::cout << "   ______ _   _                                                           \n";
        std::cout << "  |  ____| \\ | |    " << RESET << vanligWord << pal.primary << BOLD << " dag på                         \n";
        std::cout << "  | |__  |  \\| |                                                          \n";
        std::cout << "  |  __| | . ` |    _  __ ___  _   _  _____  ___   ____  _____  _____     \n";
        std::cout << "  | |____| |\\  |   | |/ // _ \\| \\ | ||_   _|/ _ \\ |  _ \\| ____||_   _|    \n";
        std::cout << "  |______|_| \\_|   | ' /| | | |  \\| |  | | | | | || |_) |  _|    | |      \n";
        std::cout << "                   | . \\| |_| | |\\  |  | | | |_| ||  _ <| |___   | |      \n";
        std::cout << "                   |_|\\_\\\\___/|_| \\_|  |_|  \\___/ |_| \\_\\_____|  |_|      \n";
        std::cout << "  ========================================================================\n" << RESET;

        std::cout << "\n";
        std::cout << "     " << steam << "\n";
        std::cout << "       " << pal.highlight << "▄▄▄▄▄▄▄▄▄▄▄▄▄▄" << RESET << "        " << BOLD << "HOVEDMENY" << RESET << " (Bruk piltaster / 1-4 + Enter)\n";
        std::cout << "       " << pal.highlight << "█" << pal.primary << "▀▀▀▀▀▀▀▀▀▀▀▀" << pal.highlight << "█▀▀█" << RESET << "     -----------------------------------------\n";

        for (int i = 0; i < static_cast<int>(menuItems.size()); ++i) {
            if (i == 0)      std::cout << "       " << pal.highlight << "█  " << GREEN << "JAVA 1.8" << pal.highlight << "  █  █" << RESET << "     ";
            else if (i == 1) std::cout << "       " << pal.highlight << "█▄▄▄▄▄▄▄▄▄▄▄▄█▄▄█" << RESET << "     ";
            else if (i == 2) std::cout << "      " << pal.muted << "▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀" << RESET << "     ";
            else             std::cout << "                             ";

            if (i == selected) {
                std::cout << pal.primary << BOLD << " > [" << (i + 1) << "] " << menuItems[i] << " <" << RESET << "   \n";
            } else {
                std::cout << "   [" << (i + 1) << "] " << menuItems[i] << "     \n";
            }
        }

        const std::string& quote = mimirQuotes[(frame / 35) % mimirQuotes.size()];
        std::cout << "\n  " << GREEN << "[MIMIR]: " << RESET << quote << "\n";
        std::cout.flush();

        int key = pollKey();
        if (key == 'w' || key == 'W') {
            selected = (selected - 1 + static_cast<int>(menuItems.size())) % static_cast<int>(menuItems.size());
        } else if (key == 's' || key == 'S') {
            selected = (selected + 1) % static_cast<int>(menuItems.size());
        } else if (key >= '1' && key <= '4') {
            selected = key - '1';
            setCursorVisible(true);
            std::cout << "\033[2J\033[H";
            return static_cast<MenuChoice>(selected);
        } else if (key == '\r' || key == '\n') {
            setCursorVisible(true);
            std::cout << "\033[2J\033[H";
            return static_cast<MenuChoice>(selected);
        }

        frame++;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
