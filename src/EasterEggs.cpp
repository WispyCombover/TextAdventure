// EasterEggs.cpp
#include <iostream>
#include "EasterEggs.h"
#include "Utils.h"

// ==== EASTEREGGS =====
struct EasterEggDef {
    std::string id;
    std::string title;
    std::string hint;
    int xp;
};

const std::vector<EasterEggDef> kEasterEggs = {
    { "panikk",        "Don't Panic!",              "Hva gjør man når alt går galt på kontoret?", 10 },
    { "xyzzy",         "Colossal Cave-veteran",     "Et berømt magisk ord fra 1976.", 20 },
    { "42",            "Svaret på alt",             "Selv om ingen husker selve spørsmålet.", 15 },
    { "all_your_base", "Zero Wing (1991)",          "Hvem tilhører alle basene dine?", 15 },
    { "sudo",          "Uautorisert eskalering",    "Prøv å tvinge gjennom en kommando som admin.", 15 },
    { "rm_rf",         "Fredags-cowboy",            "Den farligste Linux-kommandoen som finnes.", 20 },
    { "vim",           "Fanget i Vim",              "Hvordan avslutter man egentlig denne editoren?", 15 },
    { "git_blame",     "Speil, speil på veggen",    "Finn ut hvem som skrev den ødelagte koden.", 15 },
    { "iddqd",         "Doom-nostalgi",             "En klassisk juksekode for udødelighet.", 20 },
    { "konami",        "30 ekstra liv",             "Opp, opp, ned, ned...", 20 },
    { "dans",          "Fredagsstemning",           "Slå ut håret ved kaffemaskinen.", 10 }
};

void triggerEasterEgg(player& p, const std::string& id) {
    for (const auto& egg : kEasterEggs) {
        if (egg.id == id) {
            std::string flagKey = "egg_" + egg.id;
            if (p.flags.find(flagKey) == p.flags.end()) {
                p.flags.insert(flagKey);
                std::cout << "\n" << ui::MAGENTA << ui::BOLD
                        << "[EASTER EGG OPPDAGET: " << egg.title << "] "
                        << ui::YELLOW << "+" << egg.xp << " XP!" << ui::RESET << "\n";
                p.gainXp(egg.xp);
            }
            return;
        }
    }
}

void printEasterEggLog(const player& p) {
    ui::printSectionHeader("HEMMELIGHETER & EASTER EGGS");

    size_t foundCount = 0;
    for (const auto& egg : kEasterEggs) {
        if (p.flags.count("egg_" + egg.id)) {
            foundCount++;
        }
    }

    std::cout << ui::GRAY << "Oppdagede hemmeligheter: " << ui::YELLOW << foundCount
            << "/" << kEasterEggs.size() << ui::RESET << "\n\n";

    for (const auto& egg : kEasterEggs) {
        bool found = p.flags.count("egg_" + egg.id) > 0;
        if (found) {
            std::cout << "  " << ui::GREEN << "[X] " << ui::BOLD << egg.title << ui::RESET
                    << ui::YELLOW << " (+" << egg.xp << " XP)" << ui::RESET << "\n";
        } else {
            std::cout << "  " << ui::GRAY << "[ ] ???  (Hint: " << egg.hint << ")" << ui::RESET << "\n";
        }
    }
    std::cout << "\n";
}

const std::vector<EggCommand>& eggCommands() {
    static const std::vector<EggCommand> eggs = {
        { {"panikk", "panic"}, ArgsMode::None,
          "Du trosser omslaget på din trofaste kopi av The Hitchhiker's Guide to the Galaxy, og lar panikken velte over deg! "
          "De neste femten minuttene tilbringer du hulkende i nærmeste hjørne. "
          "Tårevåt og en smule snørrete bestemmer du deretter for å stramme deg opp, og for å gi det et nytt forsøk.", true, "panikk" },
        { {"xyzzy", "plurgh", "plugh"}, ArgsMode::None, "Ingenting skjer.", false, "xyzzy" },
        { {"42"}, ArgsMode::None, "The answer to life, the universe and everything. And also 'what is six by nine?'", false, "42" },
        { {"all your base", "all your base are belong to us"}, ArgsMode::None, "They set up us the bomb!", false, "all_your_base" },
        { {"sudo"}, ArgsMode::Optional,
          "[MIMIR]: 'Brukeren {name} er ikke i sudoers-filen. Denne hendelsen vil bli rapportert til HR og ledergruppen.'", true, "sudo" },
        { {"rm -rf /", "rm -rf *", "rm -rf"}, ArgsMode::None,
          "[MIMIR]: 'Tilgang nektet. Produksjonsmiljøet er skrivebeskyttet mot fredags-cowboyer.'", true, "rm_rf" },
        { {":q", ":q!", ":wq", "vim"}, ArgsMode::None,
          "Du sitter fast i Vim. Du kommer aldri ut herfra. (Bruk 'avslutt' hvis du faktisk vil lukke spillet.)", true, "vim" },
        { {"git blame"}, ArgsMode::None,
          "Du kjører git blame på hele kontorbygget. Alle feilene peker tilbake på deg selv fra forrige fredag kl. 15:59.", true, "git_blame" },
        { {"iddqd", "idkfa"}, ArgsMode::None,
          "God-mode aktivert! ...Neida. IT-budsjettet dekker dessverre ikke udødelighet i år.", true, "iddqd" },
        { {"opp opp ned ned venstre høyre venstre høyre b a", "up up down down left right left right b a"}, ArgsMode::None,
          "En retro 8-bits fanfare lyder svakt fra PC-høyttaleren! Dessverre har du fremdeles bare ett liv.", true, "konami" },
        { {"dans", "syng"}, ArgsMode::None,
          "Du tar en liten seiersdans midt på gulvet. En ensom takplate løsner og drysser litt støv over skuldrene dine.", true, "dans" },
    };
    return eggs;
}
