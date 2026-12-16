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

enum class MenuChoice {
    NewGame,
    LoadGame,
    Settings,
    Quit
};

namespace {

// Skjul/vis markøren for å unngå flimring under animasjon
void setCursorVisible(bool visible) {
    std::cout << (visible ? "\033[?25h" : "\033[?25l");
}

// Flytt markør til toppen uten å tømme hele skjermen (hindrer blinking!)
void resetCursorTop() {
    std::cout << "\033[H";
}

// Non-blocking tastelesing
int pollKey() {
#ifdef _WIN32
    if (!_kbhit()) return 0;
    int ch = _getch();
    if (ch == 0 || ch == 224) { // Piltaster på Windows
        int arrow = _getch();
        if (arrow == 72) return 'W'; // Pil opp
        if (arrow == 80) return 'S'; // Pil ned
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
    if (ch == 27) { // Escape-sekvens for piltaster
        if (getchar() == '[') {
            int arrow = getchar();
            if (arrow == 'A') return 'W';
            if (arrow == 'B') return 'S';
        }
    }
    return ch;
#endif
}

} // namespace

MenuChoice showSplashScreen() {
    const std::string CYAN   = "\033[36m";
    const std::string YELLOW = "\033[33m";
    const std::string RED    = "\033[31m";
    const std::string GREEN  = "\033[32m";
    const std::string GRAY   = "\033[90m";
    const std::string BOLD   = "\033[1m";
    const std::string STRIKE = "\033[9m";
    const std::string RESET  = "\033[0m";

    const std::vector<std::string> steamFrames = {
        "        (  )   (   )      ",
        "         ) (    ) (       ",
        "        (   )  (  )       ",
        "         )  (   ) (       "
    };

    const std::vector<std::string> mimirQuotes = {
        "MIMIR OS v0.9-alpha // Status: Helt normal arbeidsdag...",
        "ADVARSEL: Ubehandlet unntak i kaffemaskinen (2. etasje)   ",
        "INFO: 412 møter booket uten agenda. Synergi: 100%         ",
        "ALARM: Deadlinemonster(TM) observert nær produksjon!      "
    };

    const std::vector<std::string> menuItems = {
        "Nytt spill",
        "Last inn lagret spill",
        "Innstillinger (Settings)",
        "Avslutt"
    };

    int selected = 0;
    int frame = 0;

    std::cout << "\033[2J"; // Tøm skjerm én gang ved oppstart
    setCursorVisible(false);

    while (true) {
        resetCursorTop();

        // Animer "VANLIG" med overstryking og fargeglitch
        bool isGlitching = (frame % 24 >= 18 && frame % 24 <= 21);
        bool isHardGlitch = (frame % 24 == 20);

        std::string vanligWord;
        if (isHardGlitch) {
            vanligWord = RED + BOLD + STRIKE + "VANLIG" + RESET + RED + " [SEGFAULT]" + RESET;
        } else if (isGlitching) {
            vanligWord = RED + STRIKE + "VANLIG" + RESET + "           ";
        } else {
            vanligWord = YELLOW + BOLD + "VANLIG" + RESET + "           ";
        }

        // Pixelart-inspirert kaffekopp med Unicode-blokker + ASCII-tittel
        std::string steam = GRAY + steamFrames[(frame / 3) % steamFrames.size()] + RESET;

        std::cout << CYAN << BOLD;
        std::cout << "  ========================================================================\n";
        std::cout << "   ______ _   _                                                           \n";
        std::cout << "  |  ____| \\ | |    " << RESET << "En " << vanligWord << CYAN << BOLD << " dag på                         \n";
        std::cout << "  | |__  |  \\| |                                                          \n";
        std::cout << "  |  __| | . ` |    _  __ ___  _   _  _____  ___   ____  _____  _____     \n";
        std::cout << "  | |____| |\\  |   | |/ // _ \\| \\ | ||_   _|/ _ \\ |  _ \\| ____||_   _|    \n";
        std::cout << "  |______|_| \\_|   | ' /| | | |  \\| |  | | | | | || |_) |  _|    | |      \n";
        std::cout << "                   | . \\| |_| | |\\  |  | | | |_| ||  _ <| |___   | |      \n";
        std::cout << "                   |_|\\_\\\\___/|_| \\_|  |_|  \\___/ |_| \\_\\_____|  |_|      \n";
        std::cout << "  ========================================================================\n" << RESET;

        // Kaffekopp i blokk-pikselstil + meny side om side
        std::cout << "\n";
        std::cout << "     " << steam << "\n";
        std::cout << "       " << YELLOW << "▄▄▄▄▄▄▄▄▄▄▄▄▄▄" << RESET << "        " << BOLD << "HOVEDMENY" << RESET << " (Bruk piltaster / 1-4 + Enter)\n";
        std::cout << "       " << YELLOW << "█" << CYAN << "▀▀▀▀▀▀▀▀▀▀▀▀" << YELLOW << "█▀▀█" << RESET << "     -----------------------------------------\n";

        for (int i = 0; i < static_cast<int>(menuItems.size()); ++i) {
            // Tegn koppen på linje 0, 1 og 2
            if (i == 0)      std::cout << "       " << YELLOW << "█  " << GREEN << "JAVA 1.8" << YELLOW << "  █  █" << RESET << "     ";
            else if (i == 1) std::cout << "       " << YELLOW << "█▄▄▄▄▄▄▄▄▄▄▄▄█▄▄█" << RESET << "     ";
            else if (i == 2) std::cout << "      " << GRAY << "▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀" << RESET << "    ";
            else             std::cout << "                            ";

            if (i == selected) {
                std::cout << CYAN << BOLD << " > [" << (i + 1) << "] " << menuItems[i] << " <" << RESET << "   \n";
            } else {
                std::cout << "   [" << (i + 1) << "] " << menuItems[i] << "     \n";
            }
        }

        // Rullerende Mimir-status nederst
        const std::string& quote = mimirQuotes[(frame / 35) % mimirQuotes.size()];
        std::cout << "\n  " << GREEN << "[MIMIR]: " << RESET << quote << "\n";
        std::cout.flush();

        // Håndter tastetrykk
        int key = pollKey();
        if (key == 'w' || key == 'W') {
            selected = (selected - 1 + static_cast<int>(menuItems.size())) % static_cast<int>(menuItems.size());
        } else if (key == 's' || key == 'S') {
            selected = (selected + 1) % static_cast<int>(menuItems.size());
        } else if (key >= '1' && key <= '4') {
            selected = key - '1';
            setCursorVisible(true);
            return static_cast<MenuChoice>(selected);
        } else if (key == '\r' || key == '\n') {
            setCursorVisible(true);
            return static_cast<MenuChoice>(selected);
        }

        frame++;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
