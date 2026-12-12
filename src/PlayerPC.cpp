#include "PlayerPC.h"
#include "CommandHandlers.h"
#include "EasterEggs.h"
#include "Monster.h"
#include "Utils.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <iomanip>

struct JiraTicket {
    std::string key;
    std::string title;
    std::string description;
    std::string requiredFlag;            // Flagg på spilleren (f.eks. fra puzzles/lore)
    std::string requiredItem;            // Gjenstand i sekken
    std::string requiredDefeatedMonster; // Boss fra p.defeatedMonsters
    int xpReward;
    long long kbReward;
};

const std::vector<JiraTicket>& getJiraTickets() {
    static const std::vector<JiraTicket> tickets = {
        // --- 1. ETASJE ---
        {
            "JIRA-101",
            "Fiks 'PC LOAD LETTER' på kopirommet",
            "Multifunksjonsskriveren i 1. etasje nekter å skrive ut. Fyll på papir, fiks menyen eller gi den et velrettet slag.",
            "",
            "løs side (rubber duck debugging)",
            "",
            25,
            512
        },
        {
            "JIRA-108",
            "Rydd opp i minnelekkasjen i Sala Segfault",
            "En løs peker herjer fritt i møterommet Sala Segfault i 1. etasje. Isoler og avslutt anomalien.",
            "",
            "",
            "Rogue Pointer",
            30,
            750
        },

        // --- 2. ETASJE ---
        {
            "JIRA-201",
            "Avslutt 'The Endless Standup'",
            "Møtet i 2. etasje har pågått i over 140 timer uten pause. Stopp stoppeklokken før alle omkommer av kaffeunderskudd.",
            "endless_standup_timer", // Krever at Interactable setter flagg med sin id
            "",
            "",
            30,
            750
        },
        {
            "JIRA-215",
            "Oppløs Synergi-sirkelen i vestfløyen",
            "En kult av mellomledere har barrikadert seg i møteromsjungelen og planlegger en 'Endelig Pivotering'. Sett en stopper for Erke-Fasilitatoren.",
            "",
            "",
            "Erke-Fasilitatoren",
            45,
            1500
        },

        // --- U1 & U2 (KJELLEREN) ---
        {
            "JIRA-302",
            "Sjekk rekommandert leveranse i U1",
            "Det ligger en uavhentet rekommandert pakke merket 'HASTER: U3' på lasterampen i U1. Sikre forsendelsen.",
            "",
            "rekommandert pakke",
            "",
            30,
            1024
        },
        {
            "JIRA-314",
            "Hent ut 'The Mythical Man-Month' fra U2",
            "Arkivets hjerte vokter på en uvurderlig lærebok fra 1975. Hent den ut fra Papirarkivet.",
            "",
            "the mythical man-month",
            "",
            50,
            2048
        },

        // --- 3. ETASJE (DATASENTERET) ---
        {
            "JIRA-401",
            "Gjenopprett kjøling i Datasenteret",
            "CRAC-anlegget i vestfløyen i 3. etasje står stille og temperaturen er kritisk. Åpne hovedventilen.",
            "dc_cooling",
            "",
            "",
            35,
            1024
        },
        {
            "JIRA-402",
            "Start nødstrøm i Batterifløyen",
            "Når kjølingen er oppe, må dieselaggregatet i 3. etasje startes for å gi strøm til kjernesvitsjen.",
            "dc_power",
            "",
            "",
            35,
            1024
        },
        {
            "JIRA-403",
            "Koble opp kjernenettet i NOC",
            "Patch kjernesvitsjen i kontrollrommet (NOC) slik at forbindelsen til Stormaskinhallen gjenopprettes.",
            "dc_network",
            "",
            "",
            40,
            1500
        },
        {
            "JIRA-404",
            "Verifiser 'Pikachu' sin 2019-backup",
            "Finn den gamle produksjonsserveren på serverkirkegården i 3. etasje og les av sikkerhetskopien.",
            "read_prod_backup_2019",
            "",
            "",
            35,
            1024
        },
        {
            "JIRA-410",
            "Saniter databasehallen for SQL-injeksjoner",
            "Bobby Tables herjer i databasehallen i 3. etasje. Stopp ham før hele PROD-tabellen droppes.",
            "",
            "",
            "Bobby Tables (The Dropper of Databases)",
            55,
            2500
        },
        {
            "JIRA-500",
            "Tem 'The Legacy Monolith' i Stormaskinhallen",
            "Kjernesystemet fra 2004 har løpt løpsk i 3. etasje. Gå inn i Stormaskinhallen og få kontroll over Monolitten.",
            "",
            "",
            "The Legacy Monolith",
            100,
            4096
        }
    };
    return tickets;
}


void handleJiraApp(player& p, const std::vector<std::shared_ptr<item>>& inventory) {
    while (true) {
        std::cout << "\n" << ui::CYAN << ui::BOLD << "=== JIRA BOARD // SPRINT 42 (DIN KØ) ===" << ui::RESET << "\n";
        std::cout << ui::GRAY << "Velg en ticket for å se detaljer eller markere som DONE.\n\n" << ui::RESET;

        const auto& tickets = getJiraTickets();
        for (size_t i = 0; i < tickets.size(); ++i) {
            const auto& t = tickets[i];
            bool closed = p.hasFlag("closed_" + t.key);

            std::cout << "  [" << (i + 1) << "] "
                      << (closed ? ui::GREEN : ui::YELLOW)
                      << (closed ? "[DONE]        " : "[IN PROGRESS] ")
                      << ui::BOLD << t.key << ui::RESET << " - " << t.title << "\n";
        }
        std::cout << "  [0] Tilbake\n> ";

        std::string input;
        if (!std::getline(std::cin, input)) return;
        input = trimCopy(input);
        if (input == "0" || toLowerNorwegian(input) == "tilbake") return;

        try {
            size_t idx = std::stoul(input);
            if (idx >= 1 && idx <= tickets.size()) {
                const auto& t = tickets[idx - 1];
                std::cout << "\n" << ui::YELLOW << ui::BOLD << t.key << ": " << t.title << ui::RESET << "\n";
                printWrapped(t.description);

                if (p.hasFlag("closed_" + t.key)) {
                    std::cout << ui::GREEN << "\nStatus: Allerede lukket og godkjent av produkteier!\n" << ui::RESET;
                } else {
                    bool flagOk = t.requiredFlag.empty() || p.hasFlag(t.requiredFlag);
                    bool itemOk = t.requiredItem.empty() || std::any_of(inventory.begin(), inventory.end(), [&](const auto& it) {
                        return toLowerNorwegian(it->name) == toLowerNorwegian(t.requiredItem);
                    });
                    bool monsterOk = t.requiredDefeatedMonster.empty() || p.defeatedMonsters.count(t.requiredDefeatedMonster) > 0;

                    if (flagOk && itemOk && monsterOk) {
                        std::cout << "\n" << ui::GREEN << "[KLAR FOR LEVERING] Du har oppfylt akseptansekriteriene!\n"
                                  << "Vil du flytte ticketen til DONE nå? (j/n): > " << ui::RESET;
                        std::string confirm;
                        std::getline(std::cin, confirm);
                        if (toLowerNorwegian(trimCopy(confirm)) == "j" || toLowerNorwegian(trimCopy(confirm)) == "ja") {
                            p.setFlag("closed_" + t.key);
                            p.dataBalanceKB += t.kbReward;
                            std::cout << ui::GREEN << "\n*DING!* " << t.key << " er flyttet til DONE! "
                                      << "(+" << t.xpReward << " XP, +" << formatDataCurrency(t.kbReward) << ")\n" << ui::RESET;
                            p.gainXp(t.xpReward);
                        }
                    } else {
                        std::cout << "\n" << ui::RED << "[BLOKKERT] Akseptansekriteriene er ikke oppfylt ennå.\n" << ui::RESET;
                    }
                }
                std::cout << "\nTrykk ENTER...";
                std::getline(std::cin, input);
            }
        } catch (...) {
            std::cout << ui::RED << "Ugyldig valg.\n" << ui::RESET;
        }
    }
}


namespace {

struct Email {
    std::string id;
    std::string sender;
    std::string subject;
    std::string body;
    std::string requiredFlag;   // Tom = alltid synlig
};

const std::vector<Email>& getEmails() {
    static const std::vector<Email> emails = {
        {
            "mail_welcome",
            "SecOps <secops@bedriften.no>",
            "VIKTIG: Passordhygiene og gule lapper",
            "Hei!\n\n"
            "Vi minner om at det er STRENGT FORBUDT å skrive passordet sitt på en gul post-it-lapp "
            "og klistre den under skjermen. Vi fant 14 slike under forrige runde i 1. etasje.\n\n"
            "Husk også: Ikke plugg ukjente USB-minnepinner inn i arbeidsstasjonen din!\n\n"
            "Mvh,\nIT-Sikkerhet",
            ""
        },
        {
            "mail_hr_synergy",
            "Erke-Fasilitatoren <synergi@bedriften.no>",
            "Invitasjon: Obligatorisk Workshop i Endringsvilje",
            "Kjære ressurs!\n\n"
            "Vi opplever litt friksjon rundt den pågående nettverksstansen, men ser på dette som en "
            "gyllen læringsmulighet! Møt opp i 2. etasje for en 6-timers idémyldring uten kaffe.\n\n"
            "Namaste & best regards,\nSirkelen",
            ""
        },
        {
            "mail_mimic_incident",
            "Kantinekomiteen <kantine@bedriften.no>",
            "SV: SV: Hvem ødela pizzaesken i kantina?",
            "Vi vil bare minne om at pizzaesker som står ubevoktet i kantina tilhører bedriftens "
            "offisielle sikkerhetstest-program. Slutt å slå dem med mekaniske tastaturer.\n\n"
            "Mvh,\nDriftsavdelingen",
            "read_manager_diary"
        },
        {
            "mail_pikachu_alert",
            "Mimir Overvåkning <mimir@localhost>",
            "[KRITISK] Backup-enhet koblet til lokal stasjon",
            "ADVARSEL: Det er oppdaget en uautorisert sikkerhetskopi fra 2019 på din arbeidsstasjon.\n"
            "All tilgang til Stormaskinhallen i 3. etasje er underlagt streng overvåkning.\n"
            "Ikke prøv å leke helt.",
            "read_prod_backup_2019"
        },
        {
            "mail_secops_unlocked",
            "SecOps <secops@bedriften.no>",
            "AVVIK #8841: Ulåst arbeidsstasjon i 1. etasje",
            "Hei,\n\n" 
            "Våre sensorer registrerte at du forlot pulten din uten å låse skjermen (Win+L).\n"
            "I henhold til sikkerhetspolicy §4.2 er dette et alvorlig brudd på informasjonssikkerheten.\n\n"
            "Som straff har vi senket kaffekvoten din med 12 % og tildelt deg et obligatorisk e-læringskurs i personvern.\n\n"
            "Mvh,\nSecOps",
            "left_pc_unlocked"
        },
    };
    return emails;
}

void printTerminalHeader(const player& p, int unreadCount) {
    ui::clearScreen();
    std::string userUpper = toUpperNorwegian(p.name);

    std::cout << ui::CYAN << ui::BOLD
              << "+----------------------------------------------------------------------+\n"
              << "|  MIMIR-OS v4.2 // ARBEIDSSTASJON: " << userUpper << "-PC"
              << std::string(std::max(1, 35 - static_cast<int>(userUpper.size())), ' ')
              << "[ONLINE]   |\n"
              << "+----------------------------------------------------------------------+\n"
              << "|  [1] E-post (" << unreadCount << " uleste)   [2] Lore & Arkiv    [3] Trofeer & Stats  |\n"
              << "|  [4] Jira-board     [5] USB-port          [0] Logg ut            |\n"
              << "+----------------------------------------------------------------------+\n"
              << ui::RESET << "\n";
}

void handleMailApp(player& p) {
    while (true) {
        std::vector<const Email*> visible;
        for (const auto& mail : getEmails()) {
            if (mail.requiredFlag.empty() || p.hasFlag(mail.requiredFlag)) {
                visible.push_back(&mail);
            }
        }

        std::cout << "\n" << ui::CYAN << ui::BOLD
                  << "=== INNBOKS (" << p.name << "@bedriften.no) ==="
                  << ui::RESET << "\n";

        for (size_t i = 0; i < visible.size(); ++i) {
            bool isRead = p.hasFlag("read_" + visible[i]->id);
            std::cout << "  [" << (i + 1) << "] "
                      << (isRead ? ui::GRAY : ui::YELLOW + std::string(ui::BOLD))
                      << (isRead ? "[LEST]  " : "[ULEST] ")
                      << visible[i]->subject
                      << ui::RESET << "\n";
        }
        std::cout << "   [0] Tilbake til skrivebord\n> ";

        std::string input;
        if (!std::getline(std::cin, input)) return;
        input = trimCopy(input);

        if (input == "0" || toLowerNorwegian(input) == "tilbake") {
            return;
        }

        try {
            size_t idx = std::stoul(input);
            if (idx >= 1 && idx <= visible.size()) {
                const Email* chosen = visible[idx - 1];
                p.setFlag("read_" + chosen->id);

                std::cout << "\n"
                          << ui::CYAN << "Fra:  " << ui::RESET << chosen->sender << "\n"
                          << ui::CYAN << "Emne: " << ui::RESET << chosen->subject << "\n";
                ui::printDivider('-', 70);
                printWrapped(chosen->body);
                ui::printDivider('-', 70);
                std::cout << "\nTrykk ENTER for å gå tilbake...";
                std::getline(std::cin, input);
            }
        } catch (...) {
            std::cout << ui::RED << "Ugyldig valg.\n" << ui::RESET;
        }
    }
}

void handleLoreArchive(player& p, std::vector<std::shared_ptr<item>>& inventory) {
    struct ArchiveEntry {
        std::string key;
        std::string label;
        std::string flagRequired;
    };

    static const std::vector<ArchiveEntry> entries = {
        { "synergiens manifest",                      "Synergiens Manifest (v4.2)",               "read_synergy_manifest" },
        { "mimir sikkerhetsrevisjon",                 "Mimir Sikkerhetsrevisjon (1999)",          "read_mimir_audit" },
        { "hendelsesrapport 2016",                    "Post-Mortem Rapport #404 (2016)",        "read_postmortem_2016" },
        { "hms-manual u3",                            "HMS-instruks for U3 (1988)",               "read_hms_u3" },
        { "krøllete dagbok",                          "Notater fra en mellomleder",               "read_manager_diary" },
        { "usb-minnepinne merket 'prod backup 2019'", "README_FØR_DU_GÅR_I_PROD.txt (2019)",      "read_prod_backup_2019" },
        { "gulnet personalmappe",                     "HR-notat #09-412: Sindre (2009)",          "read_sindre_hr_file" },
        { "svidd sql-utskrift",                       "DB-Incident #2007-11 (Bobby Tables)",      "read_bobby_tables_log" },
        { "laminert hms-rundskriv",                   "HMS-rundskriv #14: Kaffe og automater",    "read_hms_circular" },
        { "krøllete servicelogg",                     "Vedlikeholdslogg: Vareautomat #2",         "read_vending_servicelog" },
        { "krøllete møtereferat",                     "Protokoll: Daglig Standup #1 402",         "read_endless_standup_log" },
        { "diskett",                                  "A:\\HEMMELIG_LOGG_1999.TXT (Diskett)",      "read_floppy_1999" }
    };


    while (true) {
        std::cout << "\n" << ui::CYAN << ui::BOLD
                  << "=== DIGITALT LORE-ARKIV & BOKHYLLE ==="
                  << ui::RESET << "\n";
        std::cout << ui::GRAY
                  << "Dokumenter du har lest eller arkivert på pulten kan leses her uten å ta plass i sekken.\n\n"
                  << ui::RESET;

        std::vector<const ArchiveEntry*> unlocked;

        for (const auto& entry : entries) {
            auto invIt = std::find_if(inventory.begin(), inventory.end(),
                [&](const auto& it) {
                    return toLowerNorwegian(it->name) == entry.key;
                });

            if (invIt != inventory.end() && (*invIt)->type == "book") {
                p.setFlag(entry.flagRequired);
                std::cout << ui::GREEN
                          << "[ARKIVERT] Du la '" << (*invIt)->name << "' i hylla ved PC-en.\n"
                          << ui::RESET;
                inventory.erase(invIt);
            }

            if (p.hasFlag(entry.flagRequired)) {
                unlocked.push_back(&entry);
            }
        }

        if (unlocked.empty()) {
            std::cout << ui::GRAY
                      << "  (Arkivet er tomt. Finn bøker og dokumenter i bygget for å lagre dem her.)\n"
                      << ui::RESET;
        } else {
            for (size_t i = 0; i < unlocked.size(); ++i) {
                std::cout << "  [" << (i + 1) << "] " << unlocked[i]->label << "\n";
            }
        }
        std::cout << "  [0] Tilbake\n> ";

        std::string input;
        if (!std::getline(std::cin, input)) return;
        input = trimCopy(input);

        if (input == "0" || toLowerNorwegian(input) == "tilbake") {
            return;
        }

        try {
            size_t idx = std::stoul(input);
            if (idx >= 1 && idx <= unlocked.size()) {
                std::cout << "\n";
                readLoreBook(unlocked[idx - 1]->key, p);
                std::cout << "\nTrykk ENTER for å gå tilbake...";
                std::getline(std::cin, input);
            }
        } catch (...) {
            std::cout << ui::RED << "Ugyldig valg.\n" << ui::RESET;
        }
    }
}

void handleTrophiesAndStats(const player& p) {
    std::cout << "\n" << ui::CYAN << ui::BOLD
              << "=== KARRIEREOVERSIKT & TROFEER ==="
              << ui::RESET << "\n";

    std::cout << "  Ansatt:          " << p.name << " (Nivå " << p.playerLvl << ")\n";
    std::cout << "  Båndbredde:      " << formatDataCurrency(p.dataBalanceKB) << "\n";
    std::cout << "  Anomalier sett:  " << p.seenMonsters.size()
              << " (Beseiret: " << p.defeatedMonsters.size() << ")\n";
    std::cout << "  Kjente formler:  " << p.knownSpells.size() << "\n";
    std::cout << "  Easter Eggs:     "
              << std::count_if(p.flags.begin(), p.flags.end(),
                    [](const std::string& f) {
                        return f.rfind("egg_", 0) == 0;
                    })
              << " oppdaget\n\n";

    std::cout << ui::YELLOW << "[Troféhylle på skrivebordet]\n" << ui::RESET;

    if (p.defeatedMonsters.empty()) {
        std::cout << ui::GRAY
                  << "  Ingen trofeer ennå. Beseire unike bosser for å samle minner!\n"
                  << ui::RESET;
    } else {
        for (const auto& m : p.defeatedMonsters) {
            std::cout << "  * Minneplakett: " << m << "\n";
        }
    }

    std::cout << "\nTrykk ENTER for å gå tilbake...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

void handleLocalDisk(const player& p) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path home = std::getenv("USERPROFILE") ? std::getenv("USERPROFILE") : (std::getenv("HOME") ? std::getenv("HOME") : ".");
    fs::path docs = home / "Documents";

    std::cout << "\n Volume in drive C is MIMIR_OS\n"
              << " Volume Serial Number is 1337-404B\n\n"
              << " Directory of C:\\Users\\" << p.name << "\\Documents\n\n";

    int fileCount = 0;
    int dirCount = 0;
    uintmax_t totalBytes = 0;

    if (fs::exists(docs, ec) && fs::is_directory(docs, ec)) {
        for (const auto& entry : fs::directory_iterator(docs, ec)) {
            std::string name = entry.path().filename().string();
            if (entry.is_directory(ec)) {
                dirCount++;
                std::cout << "  <DIR>          " << ui::CYAN << name << ui::RESET << "\n";
            } else if (entry.is_regular_file(ec)) {
                fileCount++;
                uintmax_t sz = entry.file_size(ec);
                totalBytes += sz;
                std::cout << "  " << std::setw(12) << sz << "   " << name << ui::GRAY << "  [JIRA: Ubehandlet]" << ui::RESET << "\n";
            }
        }
    }

    std::cout << "\n     " << fileCount << " File(s)    " << totalBytes << " bytes\n"
              << "     " << dirCount << " Dir(s)     640 KB free (Should be enough for anybody)\n\n";

    std::cout << "Trykk ENTER for å gå tilbake...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

// Returnerer true dersom terminalen må avsluttes (f.eks. ved USB-killer!)
bool handleUsbPort(player& p, Room* currentRoom,
                   std::vector<std::shared_ptr<item>>& inventory) {
    const std::string backupUsb = "usb-minnepinne merket 'prod backup 2019'";
    const std::string killerUsb = "usb-minnepinne merket 'ikke rør'";
    const std::string floppyDrive = "usb-diskettstasjon";
    const std::string floppyDisk = "diskett";

    auto findItem = [&](const std::string& name) {
        return std::find_if(inventory.begin(), inventory.end(),
            [&](const auto& it) {
                return toLowerNorwegian(it->name) == name;
            });
    };

    auto itBackup = findItem(backupUsb);
    auto itKiller = findItem(killerUsb);
    auto itDrive = findItem(floppyDrive);
    auto itDisk = findItem(floppyDisk);

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << "=== USB-PORT (FRONT) ==="
              << ui::RESET << "\n";

    if (itBackup == inventory.end() && itKiller == inventory.end() && itDrive == inventory.end()) {
        std::cout << ui::GRAY
                  << "Du har ingen USB-minnepinner i sekken å koble til.\n"
                  << ui::RESET;
        std::cout << "\nTrykk ENTER for å gå tilbake...";
        std::string dummy;
        std::getline(std::cin, dummy);
        return false;
    }

    if (itBackup != inventory.end()) {
        std::cout << "  [1] Plugg inn: " << (*itBackup)->name << "\n";
    }
    if (itKiller != inventory.end()) {
        std::cout << "  [2] Plugg inn: " << (*itKiller)->name << "\n";
    }
    if (itDrive != inventory.end()) {
        std::cout << "  [3] Stasjon A:\\ (USB-diskettstasjon)"
              << (itDisk != inventory.end() ? " - Les 'diskett'" : " - [Ingen diskett i sekken]") << "\n";
    }
    std::cout << "  [0] Avbryt\n> ";

    std::string choice;
    if (!std::getline(std::cin, choice)) return false;
    choice = trimCopy(choice);

    if (choice == "1" && itBackup != inventory.end()) {
        std::cout << "\nBIIP-BOOP! Åpner 'README_FØR_DU_GÅR_I_PROD.txt'...\n\n";
        readLoreBook(backupUsb, p);
        std::cout << "\nTrykk ENTER for å gå tilbake...";
        std::getline(std::cin, choice);
        return false;
    }

    if (choice == "2" && itKiller != inventory.end()) {
        std::cout << ui::RED << ui::BOLD << "\nBZZZT-KRAAAK!!" << ui::RESET << "\n";
        printWrapped(
            "Du ignorerer advarselen og dytter den mistenkelig varme minnepinnen inn i USB-porten! "
            "Kondensatorene utløser en høyspent puls rett inn i hovedkortet. Skjermen din går i svart med et smell!");

        p.pcFriedTicks = 15;
        p.flags.erase("pc_unlocked");
        p.playerHP = std::max(1, p.playerHP - 3);

        std::cout << ui::RED
                  << "[ELEKTRISK STØT] Du tar 3 skade (-3 HP). PC-en er ute av drift i 15 runder!\n"
                  << ui::RESET;

        inventory.erase(itKiller);
        triggerEasterEgg(p, "usb_killer_pc");

        monsterManual manual;
        currentRoom->occupant = manual.getMonsterBlueprint(1, "Kernel Panic");

        std::cout << ui::YELLOW
                  << "\nUt av den rykende USB-porten siver en knitrende "
                  << currentRoom->occupant->name << "!\n"
                  << ui::RESET;

        return true; // Kast spilleren ut av terminalen og rett i kamp!
    }

    if (choice == "3" && itDrive != inventory.end()) {
        if (itDisk == inventory.end()) {
            std::cout << "\nDrive A: is not ready. Sett inn en 3.5\" diskett først! Trykk ENTER...";
            std::getline(std::cin, choice);
            return false;
        }
        std::cout << "\n*KRRRR-TIKK-TIKK-TIKK!* Diskettstasjonen leser sektorer fra 1999...\n\n";
        readLoreBook(floppyDisk, p);
        std::cout << "\nTrykk ENTER for å gå tilbake...";
        std::getline(std::cin, choice);
        return false;
    }

    return false;
}

} // namespace

void handleJiraApp(player& p, const std::vector<std::shared_ptr<item>>& inventory);

void openPlayerTerminal(player& p, Room* currentRoom,
                        std::vector<std::shared_ptr<item>>& inventory) {
    while (true) {
        int unreadCount = 0;
        for (const auto& mail : getEmails()) {
            if ((mail.requiredFlag.empty() || p.hasFlag(mail.requiredFlag)) &&
                !p.hasFlag("read_" + mail.id)) {
                ++unreadCount;
            }
        }

        printTerminalHeader(p, unreadCount);

        std::cout << ui::GREEN << "C:\\Users\\" << p.name << "> " << ui::RESET;

        std::string raw;
        if (!std::getline(std::cin, raw)) return;

        std::string cmd = toLowerNorwegian(trimCopy(raw));

       if (cmd == "0" || cmd == "exit" || cmd == "quit" || cmd == "logg ut" || cmd == "avslutt") {
            p.setFlag("left_pc_unlocked");
            std::cout << "Du reiser deg og går fra arbeidsstasjonen – uten å trykke Win+L.\n";
            return;
        }
        else if (cmd == "1" || cmd == "mail" || cmd == "epost" || cmd == "innboks") {
            handleMailApp(p);
        }
        else if (cmd == "2" || cmd == "lore" || cmd == "arkiv" || cmd == "bøker") {
            handleLoreArchive(p, inventory);
        }
        else if (cmd == "3" || cmd == "trofeer" || cmd == "stats" || cmd == "status") {
            handleTrophiesAndStats(p);
        }
        else if (cmd == "4" || cmd == "jira" || cmd == "tickets") {
            handleJiraApp(p, inventory);
        }
        else if (cmd == "5" || cmd == "usb" || cmd == "minnepinne") {
            if (handleUsbPort(p, currentRoom, inventory)) return;
        }
        // --- Skjulte DOS-kommandoer ---
        else if (cmd == "dir" || cmd == "dir /w" || cmd == "dir /p" || cmd == "ls" || cmd == "ls -la") {
            handleLocalDisk(p);
        }
        else if (cmd == "ver") {
            std::cout << "\nMIMIR-OS [Version 4.2.1999]\n(c) Copyright 1999-2026 Odd & Per Drift AS.\n\nTrykk ENTER...";
            std::getline(std::cin, raw);
        }
        else if (cmd == "whoami") {
            std::cout << "\nBEDRIFTEN\\" << toLowerNorwegian(p.name) << " (Rettigheter: Ikke i sudoers)\n\nTrykk ENTER...";
            std::getline(std::cin, raw);
        }
        else if (cmd == "ipconfig" || cmd == "ifconfig") {
            std::cout << "\nEthernet adapter Lokal tilkobling:\n"
                    << "   IPv4 Address. . . . . . . . . . . : 127.0.0.1\n"
                    << "   Default Gateway . . . . . . . . . : [UTILGJENGELIG - DNS-FEIL]\n\nTrykk ENTER...";
            std::getline(std::cin, raw);
        }
        else if (cmd == "format c:" || cmd == "del *.*" || cmd == "rd /s /q c:\\") {
            std::cout << ui::RED << "\n[MIMIR]: 'Godt forsøk, " << p.name << ". HR er varslet.'\n\n" << ui::RESET << "Trykk ENTER...";
            std::getline(std::cin, raw);
        }
        else if (cmd == "cd.." || cmd == "cd .." || cmd == "cd \\") {
            std::cout << "\nTilgang nektet. Du er låst fast i din egen brukermappe.\n\nTrykk ENTER...";
            std::getline(std::cin, raw);
        }
        else if (cmd == "hjelp" || cmd == "help" || cmd == "?") {
            std::cout << "Tilgjengelige kommandoer: 1/mail, 2/lore, 3/trofeer, 4/jira, 5/usb, 0/logg ut\n";
            std::cout << "Trykk ENTER...";
            std::getline(std::cin, raw);
        }
        else {
            std::cout << "'" << raw << "' gjenkjennes ikke som en intern eller ekstern kommando. Trykk ENTER...";
            std::getline(std::cin, raw);
        }
    }
}

