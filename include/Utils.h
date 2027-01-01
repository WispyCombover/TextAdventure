#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <optional>
#include <vector>
#include <memory>
#include "GameSettings.h"

struct player;
struct Room;
struct item;

int rollDice(int sides);

void animateDiceRoll(
    const std::string& label, 
    int sides, 
    int finalRoll, 
    int modifier = 0, 
    int targetDC = 0
);

void animateMultiDiceRoll(
    const std::string& label,
    int sides,
    const std::vector<int>& finalRolls,
    int modifier = 0,
    int targetDC = 0
);

long long rollRange(long long min, long long max);

// ---------------------------------------------------------------------------
//  Tilfeldighet: ÉN felles generator for hele spillet (ligger i Utils.cpp).
//  rollDice / rollRange / rollIndex bruker alle den samme, og trekker i en fast rekkefølge.
//  Bruk rollIndex() når du skal velge fra en liste i stedet for rollDice(n) - 1.
// ---------------------------------------------------------------------------
std::size_t rollIndex(std::size_t count);        // 0..count-1 (gir 0 dersom count == 0)

namespace rng {
    void seed(std::uint32_t value);              // Fast seed: samme seed + samme input = samme spill (feilsøking, tester)
    std::uint32_t currentSeed();                 // Seeden som er i bruk (tilfeldig valgt hvis seed() ikke er kalt)
    void forceNextD20(int value);  //Forcer 1-20 - bruk 0 for å tømme
}

std::optional<long long> convertToKB(long long amount, const std::string& unit);

std::string formatDataCurrency(long long kb);

std::string wordWrap(const std::string& text, size_t width = 78, const std::string& indent = "");
void printWrapped(const std::string& text, size_t width = 78, const std::string& indent = "");

inline std::string trimCopy(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

inline std::string toLowerNorwegian(std::string text) {
    //Standard ASCII A-Z
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c + ('a' - 'A'));
        }
    }
    //Erstatter ÆØÅ med æøå
    const std::pair<std::string, std::string> norwegianChars[] = {
        {"Æ", "æ"},
        {"Ø", "ø"},
        {"Å", "å"}
    };

    for (const auto& [upper, lower] : norwegianChars) {
        size_t pos = 0;
        while ((pos = text.find(upper, pos)) != std::string::npos) {
            text.replace(pos, upper.length(), lower);
            pos += lower.length();
        }
    }
    return text;
}

size_t editDistance(const std::string& a, const std::string& b);
bool fuzzyMatches(const std::string& input, const std::string& candidate);

inline std::string toUpperNorwegian(std::string text) {
    //Standard ASCII A-Z
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c + ('a' - 'A'));
        }
    }
    //Erstatter æøå med ÆØÅ
    const std::pair<std::string, std::string> norwegianChars[] = {
        {"æ", "Æ"},
        {"ø", "Ø"},
        {"å", "Å"}
    };

    for (const auto& [lower, upper] : norwegianChars) {
        size_t pos = 0;
        while ((pos = text.find(lower, pos)) != std::string::npos) {
            text.replace(pos, lower.length(), upper);
            pos += upper.length();
        }
    }
    return text;
}

std::string colorizeBrackets(const std::string& text);
std::string makeSlug(const std::string& text);
std::string getItemId(const item& it);
bool hasItemWithId(const std::vector<std::shared_ptr<item>>& inv, const std::string& targetId);

bool isItemUnread(const player& p, const item& it);

bool promptInt(const std::string& promptText, int& outValue, const std::string& errorMsg = "Ugyldig valg. Skriv et tall.");

namespace ui {
    inline std::string RESET       = "\033[0m";
    inline std::string BOLD        = "\033[1m";
    inline std::string DIM         = "\033[2m";

    inline std::string CYAN        = "\033[36m";
    inline std::string YELLOW      = "\033[33m";
    inline std::string GREEN       = "\033[32m";
    inline std::string RED         = "\033[31m";
    inline std::string MAGENTA     = "\033[35m";
    inline std::string GRAY        = "\033[90m";

    void applyTheme(TerminalTheme theme);
    
    void printDivider(char ch = '-', size_t width = 78);
    void printSectionHeader(const std::string& title);
    void printPrompt(const player& p, const Room* room);
    void clearScreen();

    enum class GameOverChoice {
        Restart,
        Load,
        Quit
    };

    GameOverChoice showGameOverScreen(const std::string& causeOfDeath);
}