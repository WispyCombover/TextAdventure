#include "Utils.h"
#include "Player.h"
#include "Room.h"
#include "GameSettings.h"
#include "Terminal.h"
#include "Localization.h"
#include "Item.h"
#include "Spells.h"
#include <random>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <optional>
#include <thread>
#include <chrono>
#include <unordered_map>

#ifdef _WIN32
#include <conio.h>
#endif

bool isItemUnread(const player& p, const item& it) {
    const std::string id = getItemId(it);

    // 1. Formelsider: ulest hvis formelen ikke er kjent ennå
    if (toLowerNorwegian(it.type) == "spellpage") {
        if (!it.teachesSpell.empty()) {
            if (const spell* sp = findSpell(it.teachesSpell)) {
                return !isSpellKnown(p, *sp);
            }
        }
        return true;
    }

    // 2. Lore-bøker, diskett og USB-backup: sjekk tilhørende leseflagg
    static const std::unordered_map<std::string, std::string> bookFlags = {
        { "item_book_synergy_manifesto",      "read_synergy_manifest" },
        { "item_book_mimir_security_audit",   "read_mimir_audit" },
        { "item_book_incident_report_2016",   "read_postmortem_2016" },
        { "item_book_hse_manual_u3",          "read_hms_u3" },
        { "item_book_crumpled_diary",         "read_manager_diary" },
        { "item_usb_prod_backup_2019",        "read_prod_backup_2019" },
        { "item_book_yellowed_hr_folder",     "read_sindre_hr_file" },
        { "item_book_scorched_sql_printout",  "read_bobby_tables_log" },
        { "item_book_laminated_hse_circular", "read_hms_circular" },
        { "item_book_crumpled_service_log",   "read_vending_servicelog" },
        { "item_book_crumpled_meeting_minutes","read_endless_standup_log" },
        { "item_floppy_disk",                 "read_floppy_1999" },
        { "item_book_q4_board_minutes",       "read_board_minutes_2025" },
        { "item_book_consultant_report_2026", "read_consultant_report_2026" },
        { "item_book_mimir_v7_patchnotes",    "read_mimir_v7_changelog" },
        { "item_mythical_man_month", "read_mythical_man_month" },
    };

    auto flagIt = bookFlags.find(id);
    if (flagIt != bookFlags.end()) {
        return !p.hasFlag(flagIt->second);
    }

    return false;
}

size_t editDistance(const std::string& a, const std::string& b) {
    const size_t n = a.size();
    const size_t m = b.size();
    std::vector<size_t> dp(m + 1);
    for (size_t j = 0; j <= m; ++j) dp[j] = j;

    for (size_t i = 1; i <= n; ++i) {
        size_t prev = dp[0];
        dp[0] = i;
        for (size_t j = 1; j <= m; ++j) {
            size_t temp = dp[j];
            size_t cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            dp[j] = std::min({ dp[j] + 1, dp[j - 1] + 1, prev + cost });
            prev = temp;
        }
    }
    return dp[m];
}

bool fuzzyMatches(const std::string& input, const std::string& candidate) {
    std::string a = toLowerNorwegian(trimCopy(input));
    std::string b = toLowerNorwegian(trimCopy(candidate));
    if (a.size() < 4 || b.empty()) return false;

    size_t maxAllowed = (a.size() >= 8) ? 2 : 1;
    if (editDistance(a, b) <= maxAllowed) return true;

    // Also check individual words in multi-word targets (e.g. "faciilitator" -> "facilitator")
    size_t start = 0;
    while (start < b.size()) {
        size_t space = b.find(' ', start);
        std::string word = (space == std::string::npos)
            ? b.substr(start)
            : b.substr(start, space - start);
        if (word.size() >= 4 && editDistance(a, word) <= maxAllowed) {
            return true;
        }
        if (space == std::string::npos) break;
        start = space + 1;
    }
    return false;
}

std::string makeSlug(const std::string& text) {
    std::string lower = toLowerNorwegian(trimCopy(text));
    std::string out;
    bool lastUnderscore = false;

    for (size_t i = 0; i < lower.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(lower[i]);
        // UTF-8 æ (C3 A6), ø (C3 B8), å (C3 A5)
        if (c == 0xC3 && i + 1 < lower.size()) {
            unsigned char next = static_cast<unsigned char>(lower[i + 1]);
            if (next == 0xA6) { out += "ae"; lastUnderscore = false; ++i; continue; }
            if (next == 0xB8) { out += "oe"; lastUnderscore = false; ++i; continue; }
            if (next == 0xA5) { out += "aa"; lastUnderscore = false; ++i; continue; }
        }
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            out += static_cast<char>(c);
            lastUnderscore = false;
        } else if (!lastUnderscore && !out.empty()) {
            out += '_';
            lastUnderscore = true;
        }
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    return out.empty() ? "unnamed" : out;
}

std::string getItemId(const item& it) {
    return !it.id.empty() ? toLowerNorwegian(it.id) : makeSlug(it.name);
}

bool hasItemWithId(const std::vector<std::shared_ptr<item>>& inv, const std::string& targetId) {
    const std::string clean = toLowerNorwegian(targetId);
    return std::any_of(inv.begin(), inv.end(), [&clean](const auto& it) {
        return it && getItemId(*it) == clean;
    });
}

std::string colorizeBrackets(const std::string& text) {
    std::string out = text;

    // 1. [MIMIR]: får alltid sin faste grønnfarge
    const std::string mimirTag = "[MIMIR]:";
    const std::string mimirColored = std::string(ui::GREEN) + mimirTag + ui::RESET;
    size_t pos = 0;
    while ((pos = out.find(mimirTag, pos)) != std::string::npos) {
        out.replace(pos, mimirTag.size(), mimirColored);
        pos += mimirColored.size();
    }

    // 2. Fargelegg kjente [BANNER]-prefikser i starten av strengen
    if (!out.empty() && out[0] == '[') {
        size_t closeBracket = out.find(']');
        if (closeBracket != std::string::npos && closeBracket > 1) {
            std::string tag = out.substr(0, closeBracket + 1);
            std::string upperTag = toLowerNorwegian(tag); // sammelign case-insensitive

            std::string color;
            if (upperTag.find("mimir") != std::string::npos) {
                // allerede håndtert over
            } else if (upperTag.find("feil") != std::string::npos ||
                       upperTag.find("error") != std::string::npos ||
                       upperTag.find("nektet") != std::string::npos ||
                       upperTag.find("denied") != std::string::npos ||
                       upperTag.find("alarm") != std::string::npos ||
                       upperTag.find("advarsel") != std::string::npos ||
                       upperTag.find("warning") != std::string::npos) {
                color = ui::RED;
            } else if (upperTag.find("funnet") != std::string::npos ||
                       upperTag.find("found") != std::string::npos ||
                       upperTag.find("løst") != std::string::npos ||
                       upperTag.find("solved") != std::string::npos ||
                       upperTag.find("åpnet") != std::string::npos ||
                       upperTag.find("unlocked") != std::string::npos ||
                       upperTag.find("skrudd av") != std::string::npos ||
                       upperTag.find("shut down") != std::string::npos ||
                       upperTag.find("håndtert") != std::string::npos ||
                       upperTag.find("handled") != std::string::npos ||
                       upperTag.find("avslørt") != std::string::npos ||
                       upperTag.find("revealed") != std::string::npos) {
                color = ui::GREEN;
            }

            if (!color.empty()) {
                std::string coloredTag = color + ui::BOLD + tag + ui::RESET;
                out.replace(0, tag.size(), coloredTag);
            }
        }
    }

    return out;
}

namespace {
    bool userPressedSkip() {
        #ifdef USE_RAYLIB_GUI
            return term::pollKey() != 0;
        #elif defined(_WIN32)
            if (_kbhit()) {
                _getch();
                return true;
            }
        #endif
            return false;
        }

        void printWithTypewriter(const std::string& text) {
            int delayMs = gSettings.getDelayMs();
            if (delayMs <= 0) {
                std::cout << text;
                return;
            }

            bool skipped = false;
            bool inAnsi = false;
            int visibleCharCount = 0;

            for (size_t i = 0; i < text.size(); ++i) {
                unsigned char c = static_cast<unsigned char>(text[i]);
                std::cout << text[i];

                if (c == '\033') {
                    inAnsi = true;
                    continue;
                }
                if (inAnsi) {
                    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
                        inAnsi = false;
                    }
                    continue;
                }

                // Ikke vent midt i et UTF-8-tegn (som æ, ø, å)
                bool isUtf8Continuation = (c & 0xC0) == 0x80;
                if (!skipped && !isUtf8Continuation && c != ' ' && c != '\n' && c != '\r') {
                    if (visibleCharCount % 3 == 0) {
                        term::playSound(term::SoundCue::TypeBlip);
                    }
                    visibleCharCount++;

                    std::cout.flush();
                    if (userPressedSkip()) {
                        skipped = true;
                    } else {
                        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
                    }
                }
            }
        }

    // Den ene og eneste tilfeldighetsgeneratoren i spillet.
    struct Engine {
        std::mt19937 gen;
        std::uint32_t seedValue = 0;
        int forcedD20 = 0;

        Engine() { reseed(std::random_device{}()); }
        void reseed(std::uint32_t s) { seedValue = s; gen.seed(s); forcedD20 = 0; }
    };

    Engine& engine() {
        static Engine e;
        return e;
    }

    int rollVisualDie(int sides) {
        static std::mt19937 visualRng(std::random_device{}());
        std::uniform_int_distribution<int> dist(1, std::max(1, sides));
        return dist(visualRng);
    }

    std::string formatDiceLine(
        const std::string& label,
        int sides,
        const std::vector<int>& rolls,
        int modifier,
        int targetDC,
        bool lockedIn)
    {
        std::ostringstream oss;
        oss << label << ": ";

        int sum = 0;
        for (size_t i = 0; i < rolls.size(); ++i) {
            int r = rolls[i];
            sum += r;

            std::string col = lockedIn ? ui::CYAN : ui::YELLOW;
            if (lockedIn && sides == 20 && rolls.size() == 1) {
                if (r == 20) col = ui::GREEN + ui::BOLD;
                else if (r == 1) col = ui::RED + ui::BOLD;
            }

            oss << col << "[" << (lockedIn ? "" : " ") << r << (lockedIn ? "" : " ") << "]" << ui::RESET;
            if (i + 1 < rolls.size()) oss << " ";
        }

        if (lockedIn) {
            int total = sum + modifier;
            if (rolls.size() > 1 || modifier != 0) {
                oss << " (";
                if (rolls.size() > 1) oss << sum;
                if (modifier != 0) {
                    if (rolls.size() > 1) oss << (modifier >= 0 ? " + " : " - ") << std::abs(modifier);
                    else oss << (modifier >= 0 ? "+" : "") << modifier;
                }
                oss << " = " << ui::BOLD << total << ui::RESET << ")";
            }
            if (targetDC > 0) {
                bool success = (total >= targetDC);
                oss << " " << Loc::str("ui.dice.vs_dc", "mot DC") << " " << targetDC << " -> "
                    << (success ? (ui::GREEN + Loc::str("ui.dice.hit", "TREFF / BESTÅTT"))
                                : (ui::RED + Loc::str("ui.dice.miss", "BOM / FEILET")))
                    << ui::RESET;
            }

        }

        oss << "\n";
        return oss.str();
    }
}

void animateMultiDiceRoll(
    const std::string& label,
    int sides,
    const std::vector<int>& finalRolls,
    int modifier,
    int targetDC)
{
    if (finalRolls.empty()) return;

    auto triggerLockInFeedback = [&]() {
        if (sides == 20 && finalRolls.size() == 1) {
            if (finalRolls[0] == 20) {
                term::playSound(term::SoundCue::CritSuccess);
                term::triggerShake(10.0f, 0.30f);
                term::triggerFlash(term::FlashColor::CritGold, 0.30f);
            } else if (finalRolls[0] == 1) {
                term::playSound(term::SoundCue::CritFail);
                term::triggerShake(7.0f, 0.25f);
                term::triggerFlash(term::FlashColor::DamageRed, 0.25f);
            }
        }
    };

    if (!gSettings.animateDiceRolls) {
        std::cout << formatDiceLine(label, sides, finalRolls, modifier, targetDC, true);
        triggerLockInFeedback();
        return;
    }

    const int frames = 10;
    std::vector<int> fakeRolls(finalRolls.size(), 1);
    bool printedFirstFrame = false;

    for (int f = 0; f < frames; ++f) {
        if (userPressedSkip()) break;

        for (size_t i = 0; i < fakeRolls.size(); ++i) {
            fakeRolls[i] = rollVisualDie(sides);
        }

        term::playSound(term::SoundCue::DiceTick);

        std::string frameText = formatDiceLine(label, sides, fakeRolls, modifier, targetDC, false);
        if (!printedFirstFrame) {
            std::cout << frameText << std::flush;
            printedFirstFrame = true;
        } else {
            term::overwriteTail(1, frameText);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(30 + f * 12));
    }

    triggerLockInFeedback();

    std::string finalLine = formatDiceLine(label, sides, finalRolls, modifier, targetDC, true);
    if (!printedFirstFrame) {
        std::cout << finalLine << std::flush;
    } else {
        term::overwriteTail(1, finalLine);
    }
}

void animateDiceRoll(const std::string& label, int sides, int finalRoll, int modifier, int targetDC) {
    animateMultiDiceRoll(label, sides, { finalRoll }, modifier, targetDC);
}

namespace rng {
    void seed(std::uint32_t value) { engine().reseed(value); }
    std::uint32_t currentSeed()    { return engine().seedValue; }
    void forceNextD20(int value)   { engine().forcedD20 = value; }
}

long long rollRange(long long min, long long max) {
    if (min > max) {
        std::swap(min, max);
    }
    std::uniform_int_distribution<long long> dist(min, max);
    return dist(engine().gen);
}

std::size_t rollIndex(std::size_t count) {
    if (count == 0) return 0;
    return static_cast<std::size_t>(rollRange(0, static_cast<long long>(count) - 1));
}

std::optional<long long> convertToKB(long long amount, const std::string& unit) {
    std::string u = toLowerNorwegian(trimCopy(unit));
    if (u.empty() || u == "kb" || u == "kilobyte" || u == "kilobytes") return amount;
    if (u == "mb" || u == "megabyte" || u == "megabytes") return amount * 1024LL;
    if (u == "gb" || u == "gigabyte" || u == "gigabytes") return amount * 1024LL * 1024LL;
    if (u == "tb" || u == "terabyte" || u == "terabytes") return amount * 1024LL * 1024LL * 1024LL;
    return std::nullopt;
}


std::string formatDataCurrency(long long kb) {
    auto formatUnit = [](long long value, long long divisor, const char* unit) {
        if (value % divisor == 0) {
            return std::to_string(value / divisor) + " " + unit;
        }
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2)
            << (static_cast<double>(value) / static_cast<double>(divisor))
            << " " << unit;
        return oss.str();
    };

    const long long MB = 1024LL;
    const long long GB = MB * 1024LL;
    const long long TB = GB * 1024LL;

    if (kb >= TB) {
        return formatUnit(kb, TB, "TB");
    } else if (kb >= GB) {
        return formatUnit(kb, GB, "GB");
    } else if (kb >= MB) {
        return formatUnit(kb, MB, "MB");
    }
    return std::to_string(kb) + " kB";
}

int rollDice(int sides) {
    if (sides <= 0) return 0;
    if (sides == 20 && engine().forcedD20 > 0) {
        int val = engine().forcedD20;
        engine().forcedD20 = 0; // One-shot override
        return val;
    }
    return static_cast<int>(rollRange(1, sides));
}

namespace {
    //Teller synlige UTF-8 tegn
    size_t utf8Length(const std::string& s) {
        size_t len = 0;
        for (unsigned char c : s) {
            if ((c & 0xC0) != 0x80) {
                ++len;
            }
        }
        return len;
    }
}

std::string wordWrap(const std::string& text, size_t width, const std::string& indent) {
    if (width == 0) return text;

    std::istringstream paragraphs(text);
    std::string paragraph;
    std::string result;
    bool firstParagraph = true;
    bool prevWasEmpty = false;
    size_t prevLen = 0;

    while (std::getline(paragraphs, paragraph)) {
        if (!firstParagraph) {
            result += "\n";
            // Legg til ekstra luft mellom teksttunge avsnitt, uten å lage doble blanklinjer
            if (!paragraph.empty() && !prevWasEmpty && (prevLen > 120 || utf8Length(paragraph) > 120)) {
                result += "\n";
            }
        }
        firstParagraph = false;

        if (paragraph.empty()) {
            prevWasEmpty = true;
            prevLen = 0;
            continue;
        }

        prevWasEmpty = false;
        prevLen = utf8Length(paragraph);

        std::istringstream words(paragraph);
        std::string word;
        std::string currentLine = indent;
        size_t currentLen = utf8Length(indent);
        bool firstWordOnLine = true;

        while (words >> word) {
            size_t wordLen = utf8Length(word);

            if (firstWordOnLine) {
                currentLine += word;
                currentLen += wordLen;
                firstWordOnLine = false;
            } else if (currentLen + 1 + wordLen <= width) {
                currentLine += " " + word;
                currentLen += 1 + wordLen;
            } else {
                result += currentLine + "\n";
                currentLine = indent + word;
                currentLen = utf8Length(indent) + wordLen;
            }
        }
        result += currentLine;
    }

    if (!text.empty() && text.back() == '\n') {
        result += "\n";
    }
    return result;
}

void printWrapped(const std::string& text, size_t width, const std::string& indent) {
    printWithTypewriter(wordWrap(text, width, indent));
    if (text.empty() || text.back() != '\n') {
        std::cout << "\n";
    }
}


bool promptInt(const std::string& promptText, int minVal, int maxVal, int& outValue) {
    const std::vector<std::string> prevActions = term::getQuickActions();

    std::vector<std::string> numActions;
    const int btnCount = std::min(maxVal, 9);
    for (int i = minVal; i <= btnCount; ++i) {
        numActions.push_back(std::to_string(i));
    }
    if (!numActions.empty()) {
        term::setQuickActions(numActions);
    }

    auto restoreActions = [&prevActions]() {
        term::setQuickActions(prevActions);
    };

    while (true) {
        std::cout << promptText;
        std::string line;
        if (!term::readLine(line)) {
            restoreActions();
            return false;
        }
        line = trimCopy(line);
        try {
            size_t idx = 0;
            int val = std::stoi(line, &idx);
            if (idx == line.size() && val >= minVal && val <= maxVal) {
                outValue = val;
                restoreActions();
                return true;
            }
        } catch (...) {}

                std::cout << Loc::fmt("ui.commands.invalid_range",
            "Ugyldig valg. Skriv et tall mellom {min} og {max}.",
            {{"min", std::to_string(minVal)}, {"max", std::to_string(maxVal)}}) << "\n";
    }
}

bool promptInt(const std::string& prompt, int& outValue, const std::string& errorMsg) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!term::readLine(line)) {
            return false;
        }
        line = trimCopy(line);
        try {
            size_t idx = 0;
            int val = std::stoi(line, &idx);
            if (idx == line.size()) {
                outValue = val;
                return true;
            }
        } catch (...) {}

        if (!errorMsg.empty()) {
            std::cout << errorMsg << "\n";
        }
    }
}

namespace ui {
        void applyTheme(TerminalTheme theme) {
        RESET = "\033[0m";
        BOLD  = "\033[1m";
        DIM   = "\033[2m";

        switch (theme) {
            case TerminalTheme::CobolPhosphor:
                CYAN    = "\033[92m";
                GREEN   = "\033[32m";
                YELLOW  = "\033[92m";
                MAGENTA = "\033[32m";
                GRAY    = "\033[32m";
                RED     = "\033[91m";
                break;

            case TerminalTheme::BlueScreen:
                CYAN    = "\033[97m";
                GREEN   = "\033[96m";
                YELLOW  = "\033[97m";
                MAGENTA = "\033[94m";
                GRAY    = "\033[94m";
                RED     = "\033[93m";
                break;

            case TerminalTheme::DefaultAnsi:
            default:
                CYAN    = "\033[36m";
                GREEN   = "\033[32m";
                YELLOW  = "\033[33m";
                RED     = "\033[31m";
                MAGENTA = "\033[35m";
                GRAY    = "\033[90m";
                break;
        }
    }

    void printDivider(char ch, size_t width) {
        std::cout << GRAY << std::string(width, ch) << RESET << "\n";
    }

    void printSectionHeader(const std::string& title) {
        std::cout << "\n";
        printDivider('=');
        std::cout << BOLD << CYAN << " " << title << RESET << "\n";
        printDivider('=');
    }

    void printPrompt(const player& p, const Room* room) {
        std::cout << "\n";
        printDivider('-');
        std::cout << GRAY << "[" << CYAN << (room ? room->name : Loc::str("ui.slots.unknown", "Ukjent")) << GRAY << "] "
                  << GREEN << "HP: " << p.playerHP << "/" << p.playerMaxHP << GRAY << " | "
                  << MAGENTA << "MP: " << p.playerMana << "/" << p.playerMaxMana << GRAY << " | "
                  << YELLOW << "BW: " << formatDataCurrency(p.dataBalanceKB) << RESET << "\n";
        std::cout << BOLD << "\n" << Loc::str("ui.prompt.action", "Hva vil du gjøre? > ") << RESET;
    }

    void clearScreen() {
        // \033[2J clears the visible screen, 
        // \033[3J clears the scrollback buffer, 
        // \033[H moves cursor to top-left
    std::cout << "\033[2J\033[3J\033[H" << std::flush;
    }

        GameOverChoice showGameOverScreen(const std::string& causeOfDeath) {
        const std::vector<std::string> prevActions = term::getQuickActions();
        term::setQuickActions({ "1", "2", "3" });
        auto restoreActions = [&prevActions]() { term::setQuickActions(prevActions); };

        std::cout << "\n";
        std::cout << RED << BOLD;
        std::cout << "==============================================================================\n";
        std::cout << "  SYSTEM CRASH  //  KERNEL PANIC  //  GAME OVER\n";
        std::cout << "==============================================================================\n";
        std::cout << RESET << "\n";

        printWrapped(causeOfDeath);
        std::cout << "\n";
        printDivider('-');

        std::cout << "  " << YELLOW << "1." << RESET << " " << Loc::str("ui.gameover.load", "Last inn lagret sesjon") << "\n";
        std::cout << "  " << YELLOW << "2." << RESET << " " << Loc::str("ui.gameover.restart", "Start ny arbeidsdag (fra begynnelsen)") << "\n";
        std::cout << "  " << YELLOW << "3." << RESET << " " << Loc::str("ui.gameover.quit", "Avslutt spillet") << "\n\n";

        while (true) {
            std::cout << BOLD << Loc::str("ui.gameover.prompt", "Ditt valg (1-3): > ") << RESET;
            std::string input;
            if (!term::readLine(input)) {
                restoreActions();
                return GameOverChoice::Quit;
            }

            size_t start = input.find_first_not_of(" \t\r\n");
            size_t end = input.find_last_not_of(" \t\r\n");
            std::string clean = (start == std::string::npos) ? "" : toLowerNorwegian(input.substr(start, end - start + 1));

            if (clean == "1" || clean == "last" || clean == "load") {
                restoreActions();
                return GameOverChoice::Load;
            }
            if (clean == "2" || clean == "start" || clean == "ny" || clean == "restart") {
                restoreActions();
                return GameOverChoice::Restart;
            }
            if (clean == "3" || clean == "avslutt" || clean == "quit") {
                restoreActions();
                return GameOverChoice::Quit;
            }

                        std::cout << RED << Loc::str("ui.player.invalid_1_3", "Ugyldig valg. Tast 1, 2 eller 3.") << RESET << "\n";
        }
    }

}

