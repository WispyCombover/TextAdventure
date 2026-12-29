#include "Credits.h"
#include "Utils.h"
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <algorithm>

namespace {

// Hjelpefunksjon for å tegne en linje med fast bredde inni rammen
std::string padCenter(const std::string& text, int width) {
    if (static_cast<int>(text.size()) >= width) {
        return text.substr(0, width);
    }
    int left = (width - static_cast<int>(text.size())) / 2;
    int right = width - static_cast<int>(text.size()) - left;
    return std::string(left, ' ') + text + std::string(right, ' ');
}

// Tegner selve jakt-animasjonen nederst på skjermen
void renderChaseScene(int frame, int width) {
    // Syklus på 160 frames: 0-79 = Wizard jager Spiller, 80-159 = Spiller jager Wizard
    int cycle = frame % 160;
    bool playerChasing = (cycle >= 80);
    int progress = cycle % 80;

    // Beregn X-posisjon (fra -15 til width + 15)
    int span = width + 25;
    int leadX = playerChasing
        ? width - ((progress * span) / 80) + 5   // Beveger seg mot venstre
        : ((progress * span) / 80) - 15;         // Beveger seg mot høyre

    int chaserX = playerChasing ? leadX + 18 : leadX - 18;

    // Enkel løpe-animasjon som veksler hvert 3. bilde
    bool step = ((frame / 3) % 2 == 0);

    std::vector<std::string> playerSprite;
    std::vector<std::string> wizardSprite;

    if (!playerChasing) {
        // Spiller løper mot høyre (panikk)
        playerSprite = {
            "   o/  ",
            "  /|   ",
            step ? "  / \\  " : "   |   "
        };
        // Merge Conflict Wizard jager mot høyre
        wizardSprite = {
            "  /^\\  ",
            " (o_o) ",
            step ? " /| |\\ " : "  | |  "
        };
    } else {
        // Merge Conflict Wizard flykter mot venstre
        wizardSprite = {
            "  /^\\  ",
            " (O_O) ",
            step ? " /| |\\ " : "  | |  "
        };
        // Spiller jager mot venstre med våpen hevet!
        playerSprite = {
            " \\o [M]",
            "  |\\   ",
            step ? " / \\   " : "  |    "
        };
    }

    // Bygg 3 linjer for scenen
    std::vector<std::string> canvas(3, std::string(width, ' '));

    auto blit = [&](const std::vector<std::string>& sprite, int startX) {
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < static_cast<int>(sprite[row].size()); ++col) {
                int x = startX + col;
                if (x >= 0 && x < width) {
                    canvas[row][x] = sprite[row][col];
                }
            }
        }
    };

    if (!playerChasing) {
        blit(wizardSprite, chaserX);
        blit(playerSprite, leadX);
    } else {
        blit(wizardSprite, leadX);
        blit(playerSprite, chaserX);
    }

    // Skriv ut scenen med farger og gulv
    std::string statusLabel = playerChasing
        ? "  [git push --force-with-lease]  "
        : "  <<<<<<< HEAD (LØP FOR LIVET!)  ";

    std::cout << ui::GRAY << padCenter(statusLabel, width + 2) << ui::RESET << "\n";
    for (int r = 0; r < 3; ++r) {
        std::cout << " " << (playerChasing ? ui::GREEN : ui::YELLOW) << canvas[r] << ui::RESET << " \n";
    }
    std::cout << ui::CYAN << " " << std::string(width, '=') << " " << ui::RESET << "\n";
}

} // namespace

void playEndCredits(const player& p) {
    const int width = 72;
    const int viewportHeight = 14;

    // Bygg rulleteksten (tilpass med ekte navn og roller!)
    std::vector<std::string> credits = {
        "",
        "",
        "",
        "==========================================",
        "MIMIR AS: THE DEPLOYMENT",
        "==========================================",
        "",
        "DU OVERLEVDE ARBEIDSDAGEN!",
        "",
        "--- DESIGN, KODE & VERDENSBYGGING ---",
        "[Ditt Navn / Studio]",
        "",
        "--- SPESIELL TAKK TIL ---",
        "Alle utviklere som har mistet et semikolon",
        "Per fra drift (fortsatt på ferie)",
        "Odd i Y2K-bunkeren",
        "Gummianden pa linje 42",
        "",
        "--- INGEN DYR BLE SKADD ---",
        "(Men 4 812 009 moter ble avlyst",
        "og en kaffemaskin fikk sjokk)",
        "",
        "--- DIN SLUTTSTATISTIKK ---",
        "Ansatt: " + p.name,
        "Stilling: " + p.getSpecializationName() + " (Lvl " + std::to_string(p.playerLvl) + ")",
        "Gjenstaende HP: " + std::to_string(p.playerHP) + "/" + std::to_string(p.playerMaxHP),
        "",
        "",
        "Takk for at du spilte!",
        "",
        "*** GOD HELG ***"
    };

    // Legg til tomme linjer i bunnen slik at teksten ruller helt ut
    for (int i = 0; i < viewportHeight; ++i) {
        credits.push_back("");
    }

    // Skjul markøren og tøm skjermen én gang
    std::cout << "\033[?25l\033[2J";

    int totalFrames = static_cast<int>(credits.size()) * 4; // 4 frames per tekstlinje

    for (int frame = 0; frame < totalFrames; ++frame) {
        // Flytt markør til øverste venstre hjørne (unngår flimring!)
        std::cout << "\033[H";

        // Toppramme for rulletekst
        std::cout << ui::CYAN << "+" << std::string(width, '-') << "+\n" << ui::RESET;

        int scrollOffset = frame / 4;
        for (int row = 0; row < viewportHeight; ++row) {
            int lineIdx = scrollOffset + row;
            std::string text = (lineIdx < static_cast<int>(credits.size())) ? credits[lineIdx] : "";

            // Uthev overskrifter med farge
            std::string color = ui::RESET;
            if (text.find("---") != std::string::npos || text.find("===") != std::string::npos) {
                color = ui::YELLOW;
            } else if (text.find("OVERLEVDE") != std::string::npos || text.find("GOD HELG") != std::string::npos) {
                color = ui::GREEN;
            }

            std::cout << ui::CYAN << "|" << color << padCenter(text, width) << ui::CYAN << "|\n" << ui::RESET;
        }

        std::cout << ui::CYAN << "+" << std::string(width, '-') << "+\n\n" << ui::RESET;

        // Tegn jakt-animasjonen under rulleteksten
        renderChaseScene(frame, width);

        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(75));
    }

    // Vis markøren igjen
    std::cout << "\033[?25h\n";
}
