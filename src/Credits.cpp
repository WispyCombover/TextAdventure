#include "Credits.h"
#include "Terminal.h"
#include "Utils.h"
#include "Localization.h"
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <algorithm>

namespace {

constexpr int VIEWPORT_WIDTH = 108;
constexpr int BOX_WIDTH = 72;

// Teller synlige UTF-8-tegn (unngår at æ, ø, å skyver på høyre kant av rammen)
int visibleLength(const std::string& s) {
    int count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

std::string padCenter(const std::string& text, int width) {
    int visLen = visibleLength(text);
    if (visLen >= width) {
        return text;
    }
    int left = (width - visLen) / 2;
    int right = width - visLen - left;
    return std::string(left, ' ') + text + std::string(right, ' ');
}

std::string leftMargin() {
    int pad = (VIEWPORT_WIDTH - (BOX_WIDTH + 2)) / 2;
    return std::string(pad > 0 ? pad : 0, ' ');
}

void resetCursorTop() {
#ifdef USE_RAYLIB_GUI
    term::clear();
#else
    std::cout << "\033[H";
#endif
}

void setCursorVisible(bool visible) {
#ifndef USE_RAYLIB_GUI
    std::cout << (visible ? "\033[?25h" : "\033[?25l");
#else
    (void)visible;
#endif
}

// Tegner jakt-animasjonen med flere monstre nederst på skjermen
void renderChaseScene(int frame, int width) {
    const std::string margin = leftMargin();
    const int framesPerScene = 75;
    int sceneIndex = (frame / framesPerScene) % 4;
    int progress = frame % framesPerScene;

    // Scene 0 og 2 går mot høyre, Scene 1 og 3 går mot venstre
    bool movingLeft = (sceneIndex == 1 || sceneIndex == 3);

    int span = width + 28;
    int leadX = movingLeft
        ? width - ((progress * span) / framesPerScene) + 6
        : ((progress * span) / framesPerScene) - 18;

    int chaserX = movingLeft ? leadX + 20 : leadX - 20;

    // Veksle steg/munn hvert 3. bilde
    bool step = ((frame / 3) % 2 == 0);

    std::vector<std::string> leadSprite(3);
    std::vector<std::string> chaserSprite(3);
    std::string statusLabel;
    std::string sceneColor = ui::YELLOW;

     bool en = (Loc::currentLanguage() == Language::English);

    switch (sceneIndex) {
        case 0: // Merge Conflict Wizard jager spilleren ->
            statusLabel = en
                ? "<<<<<<< HEAD (MERGE CONFLICT IN PROD!)"
                : "<<<<<<< HEAD (MERGE-KONFLIKT I PROD!)";
            sceneColor = ui::YELLOW;
            chaserSprite = {
                "  /^\\  ",
                " (o_o) ",
                step ? " /| |\\ " : "  | |  "
            };
            leadSprite = {
                "   o/  ",
                "  /|   ",
                step ? "  / \\  " : "   |   "
            };
            break;

        case 1: // <- Spilleren jager Merge Conflict Wizard med IBM Model M!
            statusLabel = "[git push --force-with-lease]";
            sceneColor = ui::GREEN;
            leadSprite = {
                "  /^\\  ",
                " (O_O) ",
                step ? " /| |\\ " : "  | |  "
            };
            chaserSprite = {
                " \\o [M]",
                "  |\\   ",
                step ? " / \\   " : "  |    "
            };
            break;

       case 2: // Phishing Mimic (pizzaboks) jager spilleren ->
            statusLabel = en
                ? "[FREE PIZZA IN THE CANTEEN! (CLICK HERE)]"
                : "[GRATIS PIZZA I KANTINA! (KLIKK HER)]";
            sceneColor = ui::MAGENTA;
            chaserSprite = {
                " ._____. ",
                step ? "/(V)(V)\\" : "|======|",
                step ? "\\______/" : "|______|"
            };
            leadSprite = {
                "  \\o/  ",
                "   |   ",
                step ? "  / \\  " : "   |   "
            };
            break;

       case 3: // <- The Deadline Monster jager spilleren!
            statusLabel = en
                ? "[T-MINUS 00:01 - ARE WE LIVE YET?!]"
                : "[T-MINUS 00:01 - ER VI LIVE SNART?!]";
            sceneColor = ui::RED;
            chaserSprite = {
                " \\ | / ",
                step ? "-(X_X)-" : "=(X_X)=",
                " / | \\ "
            };
            leadSprite = {
                "  \\o   ",
                "  /|   ",
                step ? " / \\   " : "  |    "
            };
            break;
    }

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

    blit(chaserSprite, chaserX);
    blit(leadSprite, leadX);

    std::cout << margin << ui::GRAY << padCenter(statusLabel, width + 2) << ui::RESET << "\n";
    for (int r = 0; r < 3; ++r) {
        std::cout << margin << " " << sceneColor << canvas[r] << ui::RESET << " \n";
    }
    std::cout << margin << ui::CYAN << " " << std::string(width, '=') << " " << ui::RESET << "\n";
}

} // namespace

void playEndCredits(const player& p) {
    const std::string margin = leftMargin();
    const int viewportHeight = 14;
    const int framesPerLine = 10;

    bool en = (Loc::currentLanguage() == Language::English);

        std::vector<std::string> credits = en ? std::vector<std::string>{
            "", "", "",
            "==========================================",
            "THE OFFICE // MIMIR OS v0.9-alpha",
            "==========================================",
            "",
            "YOU SURVIVED THE WORKDAY!",
            "",
            "--- DESIGN, CODE & WORLD BUILDING ---",
            "Yann Maximillian Brachel",
            "",
            "--- SPECIAL THANKS TO ---",
            "Every developer who ever lost a semicolon",
            "Per from Ops (still on vacation)",
            "Odd in the Y2K bunker",
            "The rubber duck on line 42",
            "",
            "--- HUGE THANKS TO THE PLAYTESTERS ---",
            "--- WHO WERE WILLING TO TEST ---",
            "--- A TEXT ADVENTURE IN 2026 ---",
            "",
            "--- NO ANIMALS WERE HARMED ---",
            "(Though 4,812,009 meetings were canceled",
            "and one coffee machine went into shock)",
            "",
            "--- YOUR FINAL STATS ---",
            "Employee: " + p.name,
            "Role: " + p.getSpecializationName() + " (Lvl " + std::to_string(p.playerLvl) + ")",
            "Remaining HP: " + std::to_string(p.playerHP) + "/" + std::to_string(p.playerMaxHP),
            "", "",
            "Thanks for playing!",
            "",
            "*** HAVE A GREAT WEEKEND ***"
        } : std::vector<std::string>{
        "",
        "",
        "",
        "==========================================",
        "KONTORET // MIMIR OS v0.9-alpha",
        "==========================================",
        "",
        "DU OVERLEVDE ARBEIDSDAGEN!",
        "",
        "--- DESIGN, KODE & VERDENSBYGGING ---",
        "Yann Maximillian Brachel",
        "",
        "--- SPESIELL TAKK TIL ---",
        "Alle utviklere som har mistet et semikolon",
        "Per fra drift (fortsatt på ferie)",
        "Odd i Y2K-bunkeren",
        "Gummianden på linje 42",
        "",
        "",
        "--- STOR TAKK TIL SPILLTESTERNE ---",
        "--- SOM VAR VILLIGE TIL Å TESTE ---",
        "--- ET TEKSTEVENTYR I 2026 ---",
        "",
        "",
        "--- INGEN DYR BLE SKADD ---",
        "(Men 4 812 009 møter ble avlyst",
        "og en kaffemaskin fikk sjokk)",
        "",
        "--- DIN SLUTTSTATISTIKK ---",
        "Ansatt: " + p.name,
        "Stilling: " + p.getSpecializationName() + " (Lvl " + std::to_string(p.playerLvl) + ")",
        "Gjenstående HP: " + std::to_string(p.playerHP) + "/" + std::to_string(p.playerMaxHP),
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

    term::setQuickActions({});
    std::cout << "\033[2J";
    setCursorVisible(false);

    int totalFrames = static_cast<int>(credits.size()) * framesPerLine;

    for (int frame = 0; frame < totalFrames; ++frame) {
        resetCursorTop();

        std::cout << "\n";
        std::cout << margin << ui::CYAN << "+" << std::string(BOX_WIDTH, '-') << "+\n" << ui::RESET;

        int scrollOffset = frame / framesPerLine;
        for (int row = 0; row < viewportHeight; ++row) {
            int lineIdx = scrollOffset + row;
            std::string text = (lineIdx < static_cast<int>(credits.size())) ? credits[lineIdx] : "";

            std::string color = ui::RESET;
            if (text.find("---") != std::string::npos || text.find("===") != std::string::npos) {
                color = ui::YELLOW;
            } else if (text.find("OVERLEVDE") != std::string::npos || text.find("SURVIVED") != std::string::npos || text.find("GOD HELG") != std::string::npos || text.find("WEEKEND") != std::string::npos) {
                color = ui::GREEN;
            }

            std::cout << margin << ui::CYAN << "|" << color << padCenter(text, BOX_WIDTH) << ui::CYAN << "|\n" << ui::RESET;
        }

        std::cout << margin << ui::CYAN << "+" << std::string(BOX_WIDTH, '-') << "+\n\n" << ui::RESET;

        renderChaseScene(frame, BOX_WIDTH);

        std::string skipHint = en
            ? "(Press ENTER or ESC to skip)"
            : "(Trykk ENTER eller ESC for å hoppe over)";
        std::cout << "\n" << margin << ui::GRAY << padCenter(skipHint, BOX_WIDTH) << ui::RESET << "\n";

        int key = static_cast<unsigned char>(term::pollKey());
        if (key == '\r' || key == '\n' || key == 27) {
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(75));
    }

        setCursorVisible(true);
    term::clear();

    // Post-credits teaser-scene (U4)
    std::string teaserCaption = en
        ? "SUB-BASEMENT U4 // ACCESS DENIED... FOR NOW."
        : "UNDERETASJE U4 // ADGANG NEKTET... ENN SÅ LENGE.";
    std::string continuePrompt = en
        ? "[Press ENTER to return to the main menu]"
        : "[Trykk ENTER for å gå tilbake til hovedmenyen]";

    term::showImageSplash("assets/u4_teaser.png", teaserCaption, continuePrompt);
}
