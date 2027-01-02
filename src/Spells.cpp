#include "Spells.h"
#include "Localization.h"
#include "Utils.h"
#include "Terminal.h"
#include "Item.h"
#include "Room.h"
#include "CommandHandler.h"
#include <iostream>
#include <algorithm>
#include <set>

constexpr int kKillNineMaxHpPercent = 35;

namespace {
    std::string trim(const std::string& s) {
        const char* ws = " \t\r\n";
        size_t start = s.find_first_not_of(ws);
        if (start == std::string::npos) return "";
        size_t end = s.find_last_not_of(ws);
        return s.substr(start, end - start + 1);
    }

    int rollAnimatedSpellDice(const std::string& label, int count, int sides, int flatBonus = 0) {
        if (count <= 0) return flatBonus;

        std::vector<int> results;
        results.reserve(count);
        int total = 0;
        for (int i = 0; i < count; ++i) {
            int r = rollDice(sides);
            results.push_back(r);
            total += r;
        }

        std::string fullLabel = label + " (" + std::to_string(count) + "d" + std::to_string(sides) + ")";
        animateMultiDiceRoll(fullLabel, sides, results, flatBonus, 0);
        return total + flatBonus;
    }

const std::vector<spell> baseSpellDatabase = {
    //Rekkefølgen på feltene MÅ følge rekkefølgen i struct spell

    // ====== LEVEL 1 ======
    {
        .name = "ping",
        .description = "Sender et lite signal ut i mørket og venter på svar. Er det noen der? Det er det ofte!",
        .level = 1,
        .manaCost = 1,
        .special = spellSpecial::Ping,
        .castMessage = "Du sender ut en magisk pakke og venter...",
        .fizzleMessage = "Request timed out. (Du har ikke nok mana.)"
    },
    {
        .name = "grep",
        .description = "Søker gjennom rommet etter alt som er verdt å finne. Støtter ikke regex, men gjør sitt beste.",
        .level = 1,
        .manaCost = 1,
        .special = spellSpecial::Grep,
        .castMessage = "Du mumler 'grep -r .' og rommet gløder svakt av søketreff...",
        .fizzleMessage = "grep: Ingen mana igjen. Prøv med sudo? Nei, det hjelper ikke!"
    },
    {
        .name = "ls -la",
        .description = "Lister alt, også det skjulte. Avslører monsterets eierskap, rettigheter og dårlige vaner.",
        .level = 1,
        .manaCost = 1,
        .needsTarget = true,
        .special = spellSpecial::Identify,
        .castMessage = "Du skriver 'ls -la' i lufta. Monsterets stats flimrer forbi som en filliste:",
        .fizzleMessage = "ls: cannot access: Mana is out of range."
    },
    {
        .name = "git blame",
        .description = "Avslører hvem som egentlig er skyld i uføret. Monstre som er skyld i mye, mister fatning og forsvar.",
        .level = 1,
        .manaCost = 2,
        .acReduction = 2,
        .needsTarget = true,
        .castMessage = "Du peker på monsteret og roper: 'Det var DU som committet dette på en fredag!' Skammen svekker forsvaret.",
        .fizzleMessage = "Du husker ikke hvem som skrev det. Det var antagelig deg. (Ikke nok mana.)"
    },

    // ====== LEVEL 2 ======
    {
        .name = "git stash",
        .description = "Gjemmer unna det som gjør vondt og lover å komme tilbake til det senere. Det gjør du aldri.",
        .level = 2,
        .manaCost = 3,
        .healDiceCount = 2,
        .healDiceSides = 6,
        .castMessage = "Du stasher skadene dine. De ligger der, glemt, i stash@{0}.",
        .fizzleMessage = "No local changes to save. (Og ingen mana.)"
    },
    {
        .name = "sudo",
        .description = "Det mektigste av alle småord. Neste trylleformel koster ingenting og kan ikke gå galt, så lenge du vet hva du gjør.",
        .level = 2,
        .manaCost = 3,
        .special = spellSpecial::Sudo,
        .castMessage = "Du uttaler det magiske ordet. Virkeligheten nøler, og gir så etter: 'OK. Du er root. Ikke gjør noe dumt.'",
        .fizzleMessage = "Du er ikke i sudoers-filen. Denne hendelsen vil bli rapportert."
    },
    {
        .name = "iptables -j drop",
        .description = "Dropper all trafikk som ikke er eksplisitt tillatt. Virker også mot angrep, møteinnkallinger og invitasjoner til teambuilding.",
        .level = 2,
        .manaCost = 3,
        .statusType = StatusType::firewalled,
        .statusName = "Brannmur",
        .statusTurns = 4,
        .statusMagnitude = 3,
        .castMessage = "Du hvisker 'iptables -j DROP'. Luften rundt deg stivner til en usynlig brannmur av regler ingen forstår.",
        .fizzleMessage = "iptables: Permission denied (you must be root). (Ikke nok mana.)"
    },
    {
        .name = "nmap",
        .description = "Skanner nabolaget etter åpne porter, sovende prosesser og ting folk helst ikke ville at du skulle se. Helt lovlig, så lenge du spør pent.",
        .level = 2,
        .manaCost = 2,
        .special = spellSpecial::Nmap,
        .castMessage = "Du kjører 'nmap -sV' mot rommene rundt deg. Små lysprikker tegner et kart i lufta:",
        .fizzleMessage = "nmap: Du har ikke nok mana til å skanne. (Mana: 0)"
    },

    // ====== LEVEL 3 ======
    {
        .name = "chmod 777",
        .description = "Gir alle alt. Høres ut som en god idé helt til noen faktisk bruker tilgangen.",
        .level = 3,
        .manaCost = 4,
        .damageDiceCount = 2,
        .damageDiceSides = 8,
        .targetDamageBoost = 2,
        .needsTarget = true,
        .castMessage = "Du gir alle rettigheter til alt. Det smeller i monsteret, men det ser seg rundt, smiler, og oppdager at det også har skrivetilgang.",
        .fizzleMessage = "chmod: changing permission: Operation not permitted. (Ikke nok mana.)"
    },
    {
        .name = "ctrl+z",
        .description = "Angrer det siste som skjedde. Fungerer på sår, men dessverre aldri på ting du virkelig angrer.",
        .level = 3,
        .manaCost = 4,
        .healDiceCount = 3,
        .healDiceSides = 6,
        .castMessage = "Du trykker Ctrl+Z. Tiden snurrer baklengs, og noe av skaden ble aldri til.",
        .fizzleMessage = "Nothing to undo. (Du har ikke mana nok til å angre.)"
    },
    {
        .name = "ssh",
        .description = "Logger deg trygt inn et annet sted, forutsatt at du har nøkkelen og ikke bryr deg om hvor.",
        .level = 3,
        .manaCost = 2,
        .special = spellSpecial::Escape,
        .castMessage = "Du skriver 'ssh trygt-sted' og forsvinner i en sky av pakker.",
        .fizzleMessage = "Permission denied (publickey). (Mana: 0)"
    },
    {
        .name = "kill -9",
        .description = "En brutal og endelig formel. Ber ikke om unnskyldning, venter ikke på opprydning, og sender ingen blomster.",
        .level = 3,
        .manaCost = 6,
        .needsTarget = true,
        .special = spellSpecial::KillNine,
        .castMessage = "Du hveser 'SIGKILL' mellom sammenbitte tenner.",
        .fizzleMessage = "kill: (PID): No such process. (Og ingen mana.)"
    },
    {
        .name = "regex sanitize",
        .description = "Renser input for farlige tegn og SQL-injeksjoner.",
        .level = 3,
        .manaCost = 7,
        .damageDiceCount = 3,
        .damageDiceSides = 6,
        .damageType = "sanitize",
        .needsTarget = true,
        .castMessage = R"(Du slynger et regulært uttrykk mot fienden: 's/['";--]//g!' Alle uautoriserte spesialtegn blir strippet bort i et gnistregn av syntaksvalidering!)",
        .fizzleMessage = "Regex compilation failed: Ikke nok mana."
    },
    {
        .name = "nice -n -20",
        .description = "Gir prosessen din absolutt høyeste prioritet i kjernen. Alt annet i bygget må vike, og du får +3 på angrep, skade og magi i 3 runder.",
        .level = 3,
        .manaCost = 5,
        .needsTarget = false,
        .special = spellSpecial::Nice,
        .castMessage = "Du tvinger gjennom 'sudo renice -n -20'. Kjernen setter alt annet på vent – du eier nå 100 % av CPU-syklusene!",
        .fizzleMessage = "renice: failed to set priority: Permission denied. (Ikke nok mana.)"
    },
    {
        .name = "git cherry-pick",
        .description = "Plukker ut den ene bra linjen fra fiendens rotete kodebase: gjør 2d6 skade og stjeler 1d6 HP + 1d4 Mana tilbake til deg selv!",
        .level = 3,
        .manaCost = 4,
        .damageDiceCount = 2,
        .damageDiceSides = 6,
        .damageType = "psychic",
        .needsTarget = true,
        .special = spellSpecial::CherryPick,
        .castMessage = "Du kjører `git cherry-pick` på fiendens beste commit og trekker ut ren, fungerende logikk!",
        .fizzleMessage = "error: bad revision. (Ikke nok mana.)"
    },

    // ====== LEVEL 4 ======
    {
        .name = "rm -rf /",
        .description = "Den forbudte formelen. Hver lærling får høre advarselen. Hver lærling prøver likevel, én gang. --preserve-root beskytter nøkkelgjenstander og selve boken.",
        .level = 4,
        .manaCost = 10,
        .damageDiceCount = 6,
        .damageDiceSides = 10,
        .recoilDamage = 5,
        .needsTarget = true,
        .special = spellSpecial::RmRf,
        .castMessage = "Du skriver kommandoen og trykker Enter før samvittigheten rekker å gripe inn. Gulvet, veggene og sekken din begynner å forsvinne...",
        .fizzleMessage = "rm: it is dangerous to operate recursively on '/'. (Heldigvis. Du har ikke nok mana.)"
    },
    {
        .name = "chroot",
        .description = "Sperrer monsteret inne i en katalog der det verken kan se, nå eller skade noe utenfor. Ingen har helt forstått hvordan man kommer ut igjen, heller ikke du.",
        .level = 4,
        .manaCost = 6,
        .statusType = StatusType::chrooted,
        .statusName = "Chroot-fengsel",
        .statusTurns = 2,
        .statusMagnitude = 1,
        .needsTarget = true,
        .castMessage = "Du skriver 'chroot /dev/null' og monsteret trekkes inn i en katalog uten utganger.",
        .fizzleMessage = "chroot: Operation not permitted. (Ikke nok mana.)"
    },
    {
        .name = "sudo make me a sandwich",
        .description = "Uten sudo svarer terminalen: 'Lag den selv.' Med sudo dukker det opp en sandwich fra intet. Ingen vet hvem som lager dem, eller hvor skinken kommer fra. Fungerer kun hvis du først har gjort deg til root.",
        .level = 4,
        .manaCost = 4,
        .healDiceCount = 4,
        .healDiceSides = 6,
        .special = spellSpecial::Sandwich,
        .castMessage = "Du hvisker: 'sudo make me a sandwich'.",
        .fizzleMessage = "make: *** No rule to make target 'sandwich'. (Ikke nok mana.)"
    },
    {
        .name = "locate",
        .description = "Slår opp i en søkeindeks som sist ble oppdatert i 2017. Finner stort sett alt som lå der for lenge siden.",
        .level = 4,
        .manaCost = 3,
        .special = spellSpecial::Locate,
        .castMessage = "Du skriver 'locate', og rommene rundt deg svarer fra en indeks som er sju år gammel:",
        .fizzleMessage = "locate: updatedb has not been run. (Ikke nok mana.)"
    },

    // ====== LEVEL 5 ======
    {
        .name = "git push --force",
        .description = "Overskriver historien og alle andres arbeid. Veldig effektivt. Veldig upopulært.",
        .level = 5,
        .manaCost = 12,
        .damageDiceCount = 8,
        .damageDiceSides = 6,
        .recoilDamage = 4,
        .needsTarget = true,
        .castMessage = "Du force-pusher rett til main. Monsteret får øyeblikkelig merge-konflikter i selve eksistensen. Teamet ditt hater deg.",
        .fizzleMessage = "! [rejected] main -> main (ikke nok mana)"
    },
    {
        .name = "git revert",
        .description = "Lager en ny commit som angrer en gammel. Fungerer på sår, men aldri på kollegaers kommentarer i code review.",
        .level = 5,
        .manaCost = 8,
        .healDiceCount = 5,
        .healDiceSides = 8,
        .castMessage = "Du kjører 'git revert HEAD'. Skadene blir en ny commit i historien, og en friskere versjon av deg blir sjekket ut.",
        .fizzleMessage = "error: could not revert. (Ikke nok mana.)"
    },
    {
        .name = "fork bomb",
        .description = ":(){ :|:& };: - Tretten tegn og et helt operativsystem på kne. Skaden kommer over tid, og stopper ikke bare fordi du ber pent.",
        .level = 5,
        .manaCost = 8,
        .needsTarget = true,
        .special = spellSpecial::ForkBomb,
        .castMessage = "Du mumler ':(){ :|:& };:' og prosessene begynner å formere seg i hjørnene av rommet.",
        .fizzleMessage = "bash: fork: retry: Resource temporarily unavailable. (Ikke nok mana.)"
    },
    {
        .name = "rubber duck debugging",
        .description = "Forklar problemet høyt for en gummiand, og noe skjer med alle som hører på. Krever, naturlig nok, en gummiand i sekken.",
        .level = 5,
        .manaCost = 5,
        .acReduction = 4,
        .targetDamageBoost = -3,
        .requiresItem = "item_small_rubber_duck",
        .needsTarget = true,
        .castMessage = "Du setter anda på bakken og forklarer monsteret koden linje for linje. Midt i en setning innser det at logikken ikke holder. Anda nikker anerkjennende.",
        .fizzleMessage = "Anda venter tålmodig. Du har ikke nok mana til å forklare det."
    },

    // ====== LEVEL 6 ======
    {
        .name = "kill -STOP",
        .description = "Sender SIGSTOP til selve virkeligheten. Fryser fienden fullstendig i tiden i 2 runder mens du henter deg inn.",
        .level = 6,
        .manaCost = 14,
        .needsTarget = true,
        .special = spellSpecial::KillStop,
        .castMessage = "Du sender SIGSTOP til fiendens prosess-ID. Alt i rommet fryser midt i luften!",
        .fizzleMessage = "kill: Operation not permitted. (Ikke nok mana til å stanse tiden.)"
    },

    // ====== LEVEL 7 ======
    {
        .name = "drop database prod;",
        .description = "Den ultimate destruktive spørringen. Sletter fiendens tabeller fra eksistensen, men koster 1 500 kB i nød-gjenoppretting.",
        .level = 7,
        .manaCost = 16,
        .damageDiceCount = 8,
        .damageDiceSides = 6,
        .acReduction = 5,
        .damageType = "sanitize",
        .needsTarget = true,
        .special = spellSpecial::DropDatabase,
        .castMessage = "Du trykker Enter på en ufiltrert 'DROP DATABASE PROD;'. Et blendende lys av ren data-utslettelse sluker rommet!",
        .fizzleMessage = "ERROR 1044 (42000): Access denied. (Ikke nok mana.)"
    },
    {
        .name = "sudo !!",
        .description = "Tvinger universet til å kjøre din forrige kommando med absolutte root-privilegier. Kan kun brukes ÉN gang per gjennomspilling.",
        .level = 7,
        .manaCost = 20,
        .damageDiceCount = 6,
        .damageDiceSides = 8,
        .needsTarget = true,
        .special = spellSpecial::SudoWish,
        .castMessage = "Du slår hardt i Enter-tasten og brøler: 'SUDO !!' Selve kildekoden til kontorbygget bøyer seg etter din vilje!",
        .fizzleMessage = "sudo: a password is required. (Du mangler mana til å omskrive virkeligheten.)"
    }
};

const std::vector<std::string> kStarterSpells = { "ls -la" };

std::vector<spell> buildLocalizedSpells() {
    std::vector<spell> list = baseSpellDatabase;
    for (auto& s : list) {
        Loc::applyToSpell(s);
    }
    return list;
}

} // namespace

bool isSpellKnown(const player& p, const spell& s) {
    const std::string lowerName = toLowerNorwegian(s.name);
    for (const auto& starter : kStarterSpells) {
        if (toLowerNorwegian(starter) == lowerName) return true;
    }
    for (const auto& known : p.knownSpells) {
        if (toLowerNorwegian(known) == lowerName) return true;
    }
    return false;
}

bool readSpellPage(player& p, std::vector<std::shared_ptr<item>>& inventory, const std::string& itemName) {
    const std::string wanted = toLowerNorwegian(trim(itemName));
    auto it = std::find_if(inventory.begin(), inventory.end(), [&](const std::shared_ptr<item>& i) {
        return toLowerNorwegian(i->name) == wanted || getItemId(*i) == wanted;
    });
    if (it == inventory.end()) {
        std::cout << Loc::fmt("ui.commands.item_not_in_inv",
            "Du har ingen '{item}' i sekken.", {{"item", trim(itemName)}}) << "\n";
        return false;
    }
    const item& spellbookPage = **it;
    if (spellbookPage.teachesSpell.empty()) {
        std::cout << Loc::fmt("spells.page_nothing_to_learn",
            "Du myser på {item}, men finner ingenting du kan lære av den.",
            {{"item", spellbookPage.name}}) << "\n";
        return false;
    }
    if (!hasSpellbook(inventory)) {
        std::cout << Loc::str("spells.no_book_for_page",
            "Du har ingen bok å sette siden inn i.") << "\n";
        return false;
    }
    const spell* s = findSpell(spellbookPage.teachesSpell);
    if (!s) return false;
    if (isSpellKnown(p, *s)) {
        std::cout << Loc::fmt("spells.already_known",
            "Du kan allerede '{spell}'. Siden er overflødig og tar bare opp plass i sekken.",
            {{"spell", s->name}}) << "\n";
        return false;
    }

    p.knownSpells.insert(s->name);
    std::cout << Loc::fmt("spells.learned_spell",
        "Du setter siden inn i boken. Skriften svømmer foran øynene dine, og blir sakte leselig: '{spell}' (level {level}).",
        {{"spell", s->name}, {"level", std::to_string(s->level)}}) << "\n";
    if (p.playerLvl < s->level) {
        std::cout << Loc::fmt("spells.level_requirement_hint",
            "Du skjønner ikke helt hvordan den virker ennå. Den krever level {level}.",
            {{"level", std::to_string(s->level)}}) << "\n";
    }
    inventory.erase(it);
    return true;
}

const std::vector<spell>& spellList() {
    static std::vector<spell> cached;
    static Language cachedLang = static_cast<Language>(-1);
    if (cachedLang != Loc::currentLanguage()) {
        cached = buildLocalizedSpells();
        cachedLang = Loc::currentLanguage();
    }
    return cached;
}

const spell* findSpell(const std::string& name) {
    std::string wanted = toLowerNorwegian(trim(name));
    for (const auto& s : spellList()) {
        if (toLowerNorwegian(s.name) == wanted) return &s;
    }
    return nullptr;
}

const spell* resolveKnownSpell(const player& p, const std::string& input) {
    std::string wanted = toLowerNorwegian(trim(input));
    if (wanted.empty()) return nullptr;

    // 1. Eksakt navnematch (case-insensitive)
    for (const auto& s : spellList()) {
        if (isSpellKnown(p, s) && toLowerNorwegian(s.name) == wanted) {
            return &s;
        }
    }

    // 2. Delvis match (substring, case-insensitive)
    std::vector<const spell*> matches;
    for (const auto& s : spellList()) {
        if (isSpellKnown(p, s) && toLowerNorwegian(s.name).find(wanted) != std::string::npos) {
            matches.push_back(&s);
        }
    }

    if (matches.empty()) return nullptr;
    if (matches.size() == 1) return matches[0];

    std::cout << Loc::fmt("spells.multiple_matches",
        "Flere kjente formler matcher '{query}'. Hvilken vil du kaste?",
        {{"query", input}}) << "\n";
    for (size_t i = 0; i < matches.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << matches[i]->name
                  << " (" << matches[i]->manaCost << " MP)\n";
    }
    std::cout << "  [0] " << Loc::str("ui.commands.cancel", "Avbryt") << "\n> ";

    std::string choice;
    if (!term::readLine(choice)) return nullptr;
    choice = trim(choice);
    if (choice == "0" || choice.empty()) return nullptr;

    try {
        size_t idx = std::stoul(choice);
        if (idx >= 1 && idx <= matches.size()) {
            return matches[idx - 1];
        }
    } catch (...) {}

    return nullptr;
}

bool hasSpellbook(const std::vector<std::shared_ptr<item>>& inventory) {
    return std::any_of(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        return i && i->type == "spellbook";
    });
}

void listSpells(const player& p, const std::vector<std::shared_ptr<item>>& inventory) {
    if (!hasSpellbook(inventory)) {
        std::cout << ui::GRAY << Loc::str("spells.no_spellbook",
            "Du har ingen trylleformelbok. Kanskje det finnes en et sted?") << ui::RESET << "\n";
        return;
    }

    const auto& spells = spellList();
    ui::printSectionHeader(Loc::str("spells.book_header", "NECRONOMICON MANUALIS // TRYLLEFORMELBOK"));
    std::cout << "  " << ui::GRAY << Loc::str("spells.mana_label", "Tilgjengelig Mana: ")
              << ui::MAGENTA << ui::BOLD << p.playerMana << "/" << p.playerMaxMana << ui::RESET << "\n\n";

    int maxLevel = 0;
    for (const auto& s : spells) maxLevel = std::max(maxLevel, s.level);

    int known = 0, missing = 0;
    for (int lvl = 1; lvl <= maxLevel; ++lvl) {
        std::vector<const spell*> learned;
        for (const auto& s : spells) {
            if (s.level != lvl) continue;
            if (isSpellKnown(p, s)) learned.push_back(&s);
            else ++missing;
        }
        if (learned.empty()) continue;

        known += static_cast<int>(learned.size());

        const bool unlocked = (p.playerLvl >= lvl);
        std::cout << ui::CYAN << ui::BOLD << "=== "
                  << Loc::fmt("spells.level_header", "NIVÅ {lvl}", {{"lvl", std::to_string(lvl)}})
                  << " ===" << ui::RESET;
        if (!unlocked) {
            std::cout << "  " << ui::RED
                      << Loc::fmt("spells.locked_level", "(LÅST: du er level {level})",
                                  {{"level", std::to_string(p.playerLvl)}})
                      << ui::RESET;
        }
        std::cout << "\n";

        std::sort(learned.begin(), learned.end(), [](const spell* a, const spell* b) {
            if (a->manaCost != b->manaCost) return a->manaCost < b->manaCost;
            return a->name < b->name;
        });

        for (const spell* s : learned) {
            std::cout << "  "
                      << (unlocked ? (std::string(ui::YELLOW) + ui::BOLD) : std::string(ui::GRAY))
                      << s->name << ui::RESET
                      << "  " << ui::MAGENTA << "[" << s->manaCost << " MP]" << ui::RESET << "\n";
            printWrapped(s->description, 76, "    ");
            std::cout << "\n";
        }
    }

    if (known == 0) {
        std::cout << "  " << ui::GRAY << Loc::str("spells.all_pages_blank",
            "Alle sider er tomme.") << ui::RESET << "\n\n";
    }

    ui::printDivider('-', 76);
    if (missing > 0) {
        std::cout << "  " << ui::GRAY
                  << Loc::fmt("spells.missing_pages",
                              "{count} sider er tomme, eller limt sammen av kaffe. Løse sider må finnes og leses (les <side>).",
                              {{"count", std::to_string(missing)}})
                  << ui::RESET << "\n";
    }
    std::cout << "  " << ui::CYAN
              << Loc::str("spells.usage_hint", "Bruk: cast <trylleformel>")
              << ui::RESET << "\n";
}

castResult castSpell(
    player& p,
    const std::string& spellName,
    monster* target,
    Room*& currentRoom,
    std::vector<std::shared_ptr<item>>& inventory,
    const std::vector<std::unique_ptr<Room>>* allRooms)
{
    if (!hasSpellbook(inventory)) {
        std::cout << Loc::str("spells.no_spellbook_cast",
            "Du står og gestikulerer, men uten trylleformelbok vet du ikke hva du skal si.") << "\n";
        return castResult::NoSpellbook;
    }

    // Hvis spilleren skriver/klikker 'cast' uten formelnavn: vis interaktiv valgmeny!
    if (trimCopy(spellName).empty()) {
        std::vector<const spell*> known;
        for (const auto& sp : spellList()) {
            if (isSpellKnown(p, sp)) {
                known.push_back(&sp);
            }
        }

        if (known.empty()) {
            std::cout << Loc::str("spells.all_pages_blank", "Alle sider er tomme.") << "\n";
            return castResult::NotFound;
        }

        std::cout << "\n" << ui::CYAN << ui::BOLD
                  << Loc::fmt("spells.select_header", "=== VELG FORMEL (MANA: {mp}/{max}) ===",
                              {{"mp", std::to_string(p.playerMana)}, {"max", std::to_string(p.playerMaxMana)}})
                  << ui::RESET << "\n";

        std::vector<std::string> quickNums = { "0" };
        for (size_t i = 0; i < known.size(); ++i) {
            bool unlocked = (p.playerLvl >= known[i]->level);
            bool canAfford = (p.playerMana >= known[i]->manaCost);
            std::cout << "  " << ui::YELLOW << "[" << (i + 1) << "]" << ui::RESET << " "
                      << ((unlocked && canAfford) ? "" : ui::GRAY) << known[i]->name
                      << " [" << known[i]->manaCost << " MP]"
                      << (!unlocked ? " (Lvl " + std::to_string(known[i]->level) + ")" : "")
                      << ui::RESET << "\n";
            if (i < 9) quickNums.push_back(std::to_string(i + 1));
        }
        std::cout << "  " << ui::GRAY << "[0] " << Loc::str("ui.commands.cancel", "Avbryt") << ui::RESET << "\n> ";

        const auto prevActions = term::getQuickActions();
        term::setQuickActions(quickNums);
        std::string rawChoice;
        bool ok = term::readLine(rawChoice);
        term::setQuickActions(prevActions);

        if (!ok) return castResult::NotFound;
        rawChoice = trimCopy(rawChoice);
        if (rawChoice == "0" || rawChoice.empty()) {
            return castResult::NotFound;
        }

        try {
            size_t idx = std::stoul(rawChoice);
            if (idx >= 1 && idx <= known.size()) {
                return castSpell(p, known[idx - 1]->name, target, currentRoom, inventory, allRooms);
            }
        } catch (...) {}

        std::cout << ui::RED << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << ui::RESET << "\n";
        return castResult::NotFound;
    }

    const spell* s = resolveKnownSpell(p, spellName);
    if (!s) {
        std::cout << Loc::fmt("spells.not_found",
            "bash: {spell}: command not found. (Skriv 'cast' for å se formlene dine.)",
            {{"spell", trim(spellName)}}) << "\n";
        return castResult::NotFound;
    }

    if (p.playerLvl < s->level) {
        std::cout << Loc::fmt("spells.level_too_low",
            "Boken åpner seg på feil side. '{spell}' krever level {level}.",
            {{"spell", s->name}, {"level", std::to_string(s->level)}}) << "\n";
        return castResult::LevelTooLow;
    }

    if (s->needsTarget && target == nullptr) {
        std::cout << Loc::fmt("spells.no_target",
            "Det er ingenting å bruke '{spell}' på her.", {{"spell", s->name}}) << "\n";
        return castResult::NoTarget;
    }

    if (!s->requiresItem.empty()) {
        bool hasReq = hasItemWithId(inventory, s->requiresItem) ||
            std::any_of(inventory.begin(), inventory.end(), [&](const std::shared_ptr<item>& i) {
                return i && toLowerNorwegian(i->name) == toLowerNorwegian(s->requiresItem);
            });
        if (!hasReq) {
            std::string reqDisplay = (s->requiresItem.rfind("item_", 0) == 0)
                ? getItem(s->requiresItem).name
                : s->requiresItem;
            std::cout << Loc::fmt("spells.missing_item",
                "Du trenger '{item}' for å bruke '{spell}'.",
                {{"item", reqDisplay}, {"spell", s->name}}) << "\n";
            return castResult::MissingItem;
        }
    }

    const bool sudoWasActive = p.sudoActive;
    int baseCost = s->manaCost;
    if (p.hasFlag("perk_root_cache") && baseCost > 1) {
        baseCost -= 1;
    }
    const int cost = (sudoWasActive && s->special != spellSpecial::Sudo) ? 0 : baseCost;

    if (p.playerMana < cost) {
        std::cout << s->fizzleMessage << " (Mana: " << p.playerMana << "/" << p.playerMaxMana << ")\n";
        return castResult::NoMana;
    }
    p.playerMana -= cost;

    if (s->special == spellSpecial::Sudo) {
        p.sudoActive = true;
        std::cout << s->castMessage << "\n";
        return castResult::Cast;
    }

    p.sudoActive = false;
    if (sudoWasActive) {
        std::cout << Loc::str("spells.sudo_active",
            "[sudo] Ingen mana brukt, og ingenting kan gå galt.") << "\n";
    }

    if (!sudoWasActive) {
        int stabilityRoll = rollDice(20);
        if (s->level >= 3) {
            animateDiceRoll(Loc::str("spells.compile_roll_label", "Kompileringskontroll (D20)"),
                            20, stabilityRoll, 0, 2);
        }
        if (stabilityRoll == 1) {
            std::cout << Loc::str("spells.fumble",
                "Segmentation fault (core dumped). Trylleformelen går av i hendene på deg!") << "\n";
            p.playerHP -= 2;
            std::cout << Loc::fmt("spells.fumble_dmg",
                "Du tok 2 skade. Din HP: {hp}/{maxHp}",
                {{"hp", std::to_string(p.playerHP)}, {"maxHp", std::to_string(p.playerMaxHP)}}) << "\n";
            return (p.playerHP <= 0) ? castResult::PlayerDied : castResult::Fumbled;
        }
    }

    std::cout << s->castMessage << "\n";

    switch (s->special) {
        case spellSpecial::Nmap: {
            bool foundAny = false;
            if (currentRoom) {
                for (const auto& [dir, ex] : currentRoom->exits) {
                    if (ex.destination && ex.destination->occupant) {
                        const monster& mon = *ex.destination->occupant;
                        std::cout << " [" << dir << "] " << mon.name << " | level " << mon.level
                                  << " | HP " << mon.hp << "/" << mon.maxHp << "\n";
                        foundAny = true;
                    }
                }
                std::set<std::string> seenHidden;
                for (const auto& [key, itemName] : currentRoom->hiddenItems) {
                    if (!seenHidden.insert(itemName).second) continue;
                    std::cout << " " << Loc::fmt("spells.nmap_hidden",
                        "[skjult tjeneste] Noe lytter bak '{key}'.", {{"key", key}}) << "\n";
                    foundAny = true;
                }
            }
            if (!foundAny) {
                std::cout << " " << Loc::str("spells.nmap_none",
                    "Alle porter er lukket. Ingenting svarer.") << "\n";
            }
            return castResult::Cast;
        }

        case spellSpecial::Locate: {
            bool foundAny = false;
            if (currentRoom) {
                for (const auto& [dir, ex] : currentRoom->exits) {
                    if (!ex.destination || ex.destination->items.empty()) continue;
                    foundAny = true;
                    if (ex.destination->visited) {
                        std::cout << " [" << dir << "] ";
                        const auto& its = ex.destination->items;
                        for (size_t i = 0; i < its.size(); ++i)
                            std::cout << its[i].name << (i + 1 < its.size() ? ", " : "");
                        std::cout << "\n";
                    } else {
                        std::cout << " [" << dir << "] " << Loc::fmt("spells.locate_unvisited",
                            "{count} gjenstand(er) i et rom du ikke har besøkt.",
                            {{"count", std::to_string(ex.destination->items.size())}}) << "\n";
                    }
                }
            }
            if (!foundAny) {
                std::cout << " " << Loc::str("spells.locate_none",
                    "locate: ingen treff i indeksen.") << "\n";
            }
            return castResult::Cast;
        }

        case spellSpecial::Sandwich:
            if (!sudoWasActive) {
                std::cout << Loc::str("spells.sandwich_denied",
                    "'Lag den selv,' svarer terminalen. Mana og tid er tapt.") << "\n";
                return castResult::Cast;
            }
            std::cout << Loc::str("spells.sandwich_granted",
                "'Okay.' Noe som ligner et ostesmørbrød materialiserer seg i hendene dine.") << "\n";
            break;

        case spellSpecial::ForkBomb:
            if (currentRoom) {
                currentRoom->addHazard(Loc::str("spells.forkbomb_hazard", "en forkbomb"), 2, 6, "Lightning", 4);
            }
            std::cout << Loc::str("spells.forkbomb_msg",
                "Prosessene formerer seg raskere enn noen rekker å telle. Rommet blir et stort prosess-tre.") << "\n";
            return castResult::Cast;

                case spellSpecial::Escape: {
            // 1. I kamp: røm til forrige rom (som før)
            if (target != nullptr) {
                if (p.lastRoom == nullptr) {
                    std::cout << Loc::str("spells.escape_no_route",
                        "ssh: connect to host: No route to host. Det er ingen steder å logge inn.") << "\n";
                    return castResult::Cast;
                }
                return castResult::Escaped;
            }

            // 2. Utenfor kamp: Fast-travel til besøkte trygge soner / PC-en
            if (!allRooms) {
                std::cout << Loc::str("spells.escape_no_route",
                    "ssh: connect to host: No route to host.") << "\n";
                return castResult::Cast;
            }

            std::vector<Room*> destinations;
            for (const auto& r : *allRooms) {
                if (!r || r.get() == currentRoom || !r->visited) continue;
                if (r->safeZone || r->id == "open_office_four") {
                    destinations.push_back(r.get());
                }
            }

            if (destinations.empty()) {
                p.playerMana = std::min(p.playerMaxMana, p.playerMana + cost); // Refunder mana
                std::cout << Loc::str("spells.ssh_no_hosts",
                    "ssh: Ingen kjente trygge verter funnet i ~/.ssh/known_hosts ennå. Utforsk flere trygge soner først!") << "\n";
                return castResult::Cast;
            }

            std::cout << "\n" << ui::CYAN << ui::BOLD
                      << Loc::str("spells.ssh_header", "=== SSH // VELG DESTINASJON (KNOWN_HOSTS) ===")
                      << ui::RESET << "\n";
            for (size_t i = 0; i < destinations.size(); ++i) {
                std::cout << "  [" << (i + 1) << "] " << destinations[i]->name << "\n";
            }
            std::cout << "  [0] " << Loc::str("ui.commands.cancel", "Avbryt") << "\n> ";

            std::string choice;
            if (!term::readLine(choice)) return castResult::Cast;
            choice = trim(choice);

            if (choice == "0" || choice.empty()) {
                p.playerMana = std::min(p.playerMaxMana, p.playerMana + cost);
                std::cout << Loc::str("ui.commands.cancel", "Avbrutt.") << "\n";
                return castResult::Cast;
            }

            try {
                size_t idx = std::stoul(choice);
                if (idx >= 1 && idx <= destinations.size()) {
                    p.lastRoom = currentRoom;
                    currentRoom = destinations[idx - 1];
                    std::cout << ui::GREEN << Loc::fmt("spells.ssh_connected",
                        "Connection to {host} established. Pakkene dine rutes gjennom byggets stamnett...",
                        {{"host", makeSlug(currentRoom->name) + ".bedriften.local"}}) << ui::RESET << "\n\n";
                    printRoomDescription(currentRoom);
                    return castResult::Cast;
                }
            } catch (...) {}

            p.playerMana = std::min(p.playerMaxMana, p.playerMana + cost);
            std::cout << ui::RED << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << ui::RESET << "\n";
            return castResult::Cast;
        }

        case spellSpecial::Identify:
            std::cout << ui::CYAN << ui::BOLD << "  [LS -LA] " << target->name << ui::RESET << ui::CYAN
                      << " | level " << target->level
                      << " | HP " << target->hp << "/" << target->maxHp
                      << " | AC " << target->monsterAC << " | "
                      << Loc::str("spells.identify_dmg", "skade") << " " << damageText(*target)
                      << ui::RESET << "\n";
            if (!target->weaknesses.empty()) {
                std::cout << ui::YELLOW << ui::BOLD << "  "
                          << Loc::str("spells.identify_weaknesses", "Svakheter: ");
                for (size_t i = 0; i < target->weaknesses.size(); ++i) {
                    std::cout << target->weaknesses[i] << (i + 1 < target->weaknesses.size() ? ", " : "");
                }
                std::cout << ui::RESET << "\n";
            }
            return castResult::Cast;

        case spellSpecial::Ping: {
            bool foundAny = false;
            if (currentRoom) {
                for (const auto& [dir, ex] : currentRoom->exits) {
                    if (ex.destination && ex.destination->occupant) {
                        std::cout << " " << Loc::fmt("spells.ping_hit",
                            "64 bytes fra noe stort og sint mot '{dir}'.", {{"dir", dir}}) << "\n";
                        foundAny = true;
                    }
                }
            }
            if (!foundAny) {
                std::cout << " " << Loc::str("spells.ping_none",
                    "Request timed out. Ingen svar fra rommene rundt.") << "\n";
            }
            return castResult::Cast;
        }

        case spellSpecial::Grep: {
            bool foundAny = false;
            if (currentRoom) {
                for (const auto& it : currentRoom->items) {
                    std::cout << " [item] " << it.name << "\n";
                    foundAny = true;
                }
                for (const auto& [key, desc] : currentRoom->scenery) {
                    std::cout << " [scenery] " << key << "\n";
                    foundAny = true;
                }
            }
            if (!foundAny) {
                std::cout << " " << Loc::str("spells.grep_none", "Ingen treff.") << "\n";
            }
            return castResult::Cast;
        }

        case spellSpecial::KillStop: {
            p.setFlag("combat_timestop_2");
            int manaBack = rollAnimatedSpellDice(
                Loc::str("spells.mana_restore_label", "Mana-gjenvinning"), 2, 4, 0);
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + manaBack);
            std::cout << Loc::fmt("spells.killstop_msg",
                "{target} henger frosset i luften (SIGSTOP)! Du får 2 gratis runder og gjenvinner {mana} Mana.",
                {{"target", target->name}, {"mana", std::to_string(manaBack)}}) << "\n";
            return castResult::Cast;
        }

        case spellSpecial::DropDatabase: {
            long long cloudCost = 1500;
            if (p.dataBalanceKB >= cloudCost) {
                p.dataBalanceKB -= cloudCost;
                std::cout << Loc::fmt("spells.dropdb_bill",
                    "[SKY-REGNING] AWS fakturerer deg umiddelbart {cost} kB for nød-gjenoppretting!",
                    {{"cost", std::to_string(cloudCost)}}) << "\n";
            } else {
                p.dataBalanceKB = 0;
                std::cout << Loc::str("spells.dropdb_bankrupt",
                    "[KONKURS] Hele båndbredde-saldoen din ble slukt av skyregningen!") << "\n";
            }
            break;
        }

        case spellSpecial::Nice: {
            p.addEffect(StatusType::caffeineRush,
                Loc::str("ui.status.high_prio_cpu", "Høyeste prioritet (CPU)"), 3, 3);
            p.addEffect(StatusType::focused,
                Loc::str("ui.status.high_prio_focus", "Høyeste prioritet (Fokus)"), 3, 3);
            std::cout << ui::CYAN << Loc::str("spells.nice_msg",
                "[Status] Du har nå absolutt høyeste prioritet! (+3 angrep, +3 skade og +3 på magi i 3 runder)")
                << "\n" << ui::RESET;
            return castResult::Cast;
        }

        case spellSpecial::SudoWish: {
            if (p.hasFlag("used_sudo_wish")) {
                std::cout << Loc::str("spells.sudowish_used",
                    "[MIMIR]: 'Kernel-kvoten for mirakler er oppbrukt for denne sesjonen. Du kan ikke bruke sudo !! to ganger.'") << "\n";
                return castResult::Cast;
            }
            p.setFlag("used_sudo_wish");

            p.playerHP = p.playerMaxHP;
            p.activeDots.clear();
            p.activeEffects.clear();

            p.addEffect(StatusType::caffeineRush,
                Loc::str("ui.status.root_override", "ROOT-OVERSTYRING"), 3, 4);
            p.addEffect(StatusType::firewalled,
                Loc::str("ui.status.kernel_immunity", "KERNEL-IMMUNITET"), 3, 4);

            std::cout << Loc::fmt("spells.sudowish_msg",
                "All skade og alle feilmeldinger rulles tilbake! Du har FULL HP ({hp}/{maxHp}), +4 AC, +4 angrep og +4 skade i 3 runder!",
                {{"hp", std::to_string(p.playerHP)}, {"maxHp", std::to_string(p.playerMaxHP)}}) << "\n";
            break;
        }

        case spellSpecial::CherryPick: {
            int stolenHp = rollDice(6) + 1;
            int stolenMp = rollDice(4);
            p.playerHP = std::min(p.playerMaxHP, p.playerHP + stolenHp);
            p.playerMana = std::min(p.playerMaxMana, p.playerMana + stolenMp);
            std::cout << ui::GREEN << Loc::fmt("spells.cherrypick_drain",
                "Du absorberer +{hp} HP og +{mp} Mana fra den plukkede committen! (HP: {curHp}/{maxHp})",
                {
                    {"hp", std::to_string(stolenHp)},
                    {"mp", std::to_string(stolenMp)},
                    {"curHp", std::to_string(p.playerHP)},
                    {"maxHp", std::to_string(p.playerMaxHP)}
                }) << ui::RESET << "\n";
            break;
        }

        case spellSpecial::KillNine:
            if (target->level >= 5) {
                std::cout << Loc::str("spells.killnine_zombie",
                    "Prosessen er allerede zombie. Den bryr seg ikke.") << "\n";
            } else if (target->hp * 100 <= target->maxHp * kKillNineMaxHpPercent) {
                target->hp = 0;
                std::cout << Loc::fmt("spells.killnine_kill",
                    "{target} får ikke engang tid til å rope.", {{"target", target->name}}) << "\n";
            } else {
                std::cout << Loc::fmt("spells.killnine_resist",
                    "{target} er altfor sprek til å drepes med ett signal. SIGKILL ignorert. (Svekk den først.)",
                    {{"target", target->name}}) << "\n";
            }
            return castResult::Cast;

        default:
            break;
    }

    if (s->damageDiceCount > 0 && target) {
        int spellBonus = std::max(0, p.getModifier(p.intel))
                       + (p.spec == Specialization::Backend ? 2 : 0)
                       + p.spellFromEffects();

        int dmg = std::max(1, rollAnimatedSpellDice(
            Loc::str("spells.damage_roll_label", "Formelskade"),
            s->damageDiceCount, s->damageDiceSides, spellBonus));

        if (!s->damageType.empty()) {
            const std::string dtype = toLowerNorwegian(s->damageType);

            bool isWeak = std::any_of(target->weaknesses.begin(), target->weaknesses.end(), [&](const std::string& w) {
                return toLowerNorwegian(w) == dtype;
            });
            bool isResistant = std::any_of(target->resistances.begin(), target->resistances.end(), [&](const std::string& r) {
                return toLowerNorwegian(r) == dtype;
            });

            if (isWeak) {
                dmg *= 2;
                std::cout << Loc::fmt("spells.super_effective",
                    "Det er supereffektivt! ({type})", {{"type", s->damageType}}) << "\n";
            } else if (isResistant) {
                dmg = std::max(1, dmg / 2);
                std::cout << Loc::fmt("spells.resisted",
                    "{target} motstår deler av skaden. ({type})",
                    {{"target", target->name}, {"type", s->damageType}}) << "\n";
            }
        }

        target->hp -= dmg;
        std::cout << Loc::fmt("spells.spell_damage",
            "Trylleformelen gjør {damage} skade på {target}.",
            {{"damage", std::to_string(dmg)}, {"target", target->name}}) << "\n";
    }

    if (s->acReduction > 0 && target) {
        target->monsterAC -= s->acReduction;
        std::cout << Loc::fmt("spells.ac_reduced",
            "{target} mister {ac} AC. (Ny AC: {newAc})",
            {
                {"target", target->name},
                {"ac", std::to_string(s->acReduction)},
                {"newAc", std::to_string(target->monsterAC)}
            }) << "\n";
    }

    if (s->targetDamageBoost != 0 && target) {
        if (s->targetDamageBoost > 0) {
            target->attackDamage += s->targetDamageBoost;
            std::cout << Loc::fmt("spells.target_dmg_up",
                "{target} slår nå {boost} hardere. Det der var kanskje ikke så lurt.",
                {{"target", target->name}, {"boost", std::to_string(s->targetDamageBoost)}}) << "\n";
        } else {
            target->attackDamage += s->targetDamageBoost;
            std::cout << Loc::fmt("spells.target_dmg_down",
                "{target} mister fatningen og slår {drop} svakere i 3 runder. Anda nikker anerkjennende.",
                {{"target", target->name}, {"drop", std::to_string(-s->targetDamageBoost)}}) << "\n";
        }
    }

    if (s->statusTurns > 0) {
        p.addEffect(s->statusType, s->statusName, s->statusTurns, s->statusMagnitude);
        std::cout << Loc::fmt("spells.status_active",
            "[Status] {status} aktiv i {turns} runder.",
            {{"status", s->statusName}, {"turns", std::to_string(s->statusTurns)}}) << "\n";
    }

    if (s->healDiceCount > 0) {
        int heal = rollAnimatedSpellDice(
            Loc::str("spells.heal_roll_label", "Helbredelse"),
            s->healDiceCount, s->healDiceSides, 0);
        p.playerHP = std::min(p.playerMaxHP, p.playerHP + heal);
        std::cout << Loc::fmt("spells.healed",
            "Du får tilbake {heal} HP. Din HP: {hp}/{maxHp}", {
                {"heal", std::to_string(heal)},
                {"hp", std::to_string(p.playerHP)},
                {"maxHp", std::to_string(p.playerMaxHP)}
            }) << "\n";
    }

    if (s->special == spellSpecial::RmRf) {
        auto isDeletable = [](const std::shared_ptr<item>& i) {
            return !i->isQuestItem && i->type != "spellbook" && i->type != "spellpage";
        };
        if (p.equippedWeapon && isDeletable(p.equippedWeapon)) {
            p.equippedWeapon = nullptr;
        }
        for (auto it = p.equippedArmour.begin(); it != p.equippedArmour.end(); ) {
            if (it->second && isDeletable(it->second)) it = p.equippedArmour.erase(it);
            else ++it;
        }
        std::erase_if(inventory, isDeletable);
        std::cout << Loc::str("spells.rmrf_done",
            "Sekken din er tom. Bare det viktigste overlevde (--preserve-root).") << "\n";
    }

    if (s->recoilDamage > 0) {
        p.playerHP -= s->recoilDamage;
        std::cout << Loc::fmt("spells.recoil",
            "Tilbakeslag! Du tar {damage} skade. Din HP: {hp}/{maxHp}", {
                {"damage", std::to_string(s->recoilDamage)},
                {"hp", std::to_string(p.playerHP)},
                {"maxHp", std::to_string(p.playerMaxHP)}
            }) << "\n";
        if (p.playerHP <= 0) return castResult::PlayerDied;
    }

    return castResult::Cast;
}
