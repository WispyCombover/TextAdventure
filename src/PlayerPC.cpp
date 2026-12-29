#include "PlayerPC.h"
#include "CommandHandlers.h"
#include "EasterEggs.h"
#include "Monster.h"
#include "Utils.h"
#include "Interactable.h"
#include "Terminal.h"
#include "Localization.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <iomanip>

#include <thread>
#include <chrono>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#endif

namespace {

    void waitForEnter(const std::string& prompt = "\nTrykk ENTER for å gå tilbake...") {
        term::print(prompt);
        std::string dummy;
        term::readLine(dummy);
    }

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
            {
                "JIRA-1337",
                "Ta over tronen i Offline Runner",
                "Per fra drift har hatt kontorrekorden (1337 poeng) i Offline Runner siden 2018. Slå rekorden hans på arbeidsstasjonen din.",
                "runner_beat_per",
                "",
                "",
                50,
                1337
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
            },
                        // --- 4. ETASJE (HR & BEDRIFTSHELSE) ---
            {
                "JIRA-601",
                "Fullfør den 'anonyme' trivselsundersøkelsen",
                "HR-avdelingen i 4. etasje krever at du svarer på pulsundersøkelsen før du får gå videre oppover.",
                "",
                "",
                "The Anonymous Pulse Survey",
                60,
                2500
            },
            {
                "JIRA-612",
                "Optimaliser drømmeteamet i Rekrutteringslaben",
                "Kalibrer HR-terminalen i 4. etasje med den perfekte personlighetsrekkefølgen.",
                "solved_personality_test",
                "",
                "",
                45,
                2000
            },

            // --- 5. ETASJE (ØKONOMI & JURIDISK) ---
            {
                "JIRA-701",
                "Håndter Q4-krisen i Kvartalsavslutnings-salen",
                "The Deadline Monster har låst nedtellingen på -00:00:01 i 5. etasje. Stopp leveransepanikken.",
                "",
                "",
                "The Deadline Monster",
                85,
                4000
            },
            {
                "JIRA-715",
                "Avslutt den sirkulære budsjettmodellen",
                "The Spreadsheet Lich har barrikadert seg i Controlling i 5. etasje med 412 ulagrede Excel-faner.",
                "",
                "",
                "The Spreadsheet Lich",
                75,
                3500
            },

            // --- 6. ETASJE (LEDELSE & STRATEGI) ---
            {
                "JIRA-801",
                "Tilkall den private styreheisen",
                "Kom deg inn på Hjørnekontoret i 6. etasje og aktiver nødoverstyringen til toppetasjen.",
                "f6_board_lift_unlocked",
                "",
                "",
                70,
                3500
            },

            // --- 7. ETASJE (MIMIR CORE) ---
            {
                "JIRA-999",
                "Gjenopprett fredagsroen (Deploy Hotfix to Prod)",
                "Koble fra Mimirs kalender-API, beseire Mimir Core v7.0 og rull ut fiksen fra Utrullingsterrassen.",
                "game_completed",
                "",
                "",
                150,
                8192
            }

        };
        return tickets;
    }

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
            {
                "mail_controlling_audit",
                "Controlling & Økonomi <controlling@bedriften.no>",
                "AVVIK: Uautorisert timeføring på kostnadssted",
                "Hei,\n\n"
                "Vårt automatiske SAP-filter har fanget opp at du forsøkte å føre overtid uten godkjent "
                "prosjektkode, eller at du overskred 100 % faktureringsgrad.\n\n"
                "Vi minner om at kun godkjente prosjektkoder (f.eks. PRJ-1337 eller internt forankrede koder) "
                "gir utbetaling i båndbredde.\n\n"
                "Mvh,\nØkonomiavdelingen",
                "time_audit_warning"
            },
                        {
                "mail_hr_sindre_alert",
                "Bente <people@bedriften.no>",
                "HASTER: Uautorisert endring i personalmappe #4092",
                "Hei,\n\n"
                "Vi registrerer at en praktikantsøknad fra 2009 plutselig er flyttet ut av 'Under behandling'. "
                "Vennligst møt opp i 4. etasje for en umiddelbar 1-til-1-samtale om budskap og takhøyde.\n\n"
                "Varm hilsen,\nPeople & Culture",
                "sindre_hired"
            },
            {
                "mail_mimir_top_floor",
                "MIMIR CORE v7.0 <root@mimir.local>",
                "VARSEL: STYREHEIS FRIGJORT (SEKTOR 6)",
                "AVVIK REGISTRERT: En menneskelig bruker har overstyrt heislåsen fra CEO-suiten.\n"
                "Vennligst avbryt oppstigningen til 7. etasje. Ditt nærvær er ikke nødvendig for "
                "videre verdiskaping.\n\n"
                "// Mimir Core v7.0",
                "f6_board_lift_unlocked"
            }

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
                  << "|  [1] E-post (" << unreadCount << " uleste)   [2] Lore & Arkiv    [3] Trofeer & Stats     |\n"
                  << "|  [4] Jira-board          [5] USB-port        [6] Timeføring          |\n"
                  << "|  [7] Offline-spill       [0] Logg ut                                 |\n"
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
            if (!term::readLine(input)) return;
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
                    waitForEnter();
                }
            } catch (...) {
                std::cout << ui::RED << "Ugyldig valg.\n" << ui::RESET;
            }
        }
    }

    void handleLoreArchive(player& p, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory) {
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
            { "diskett",                                  "A:\\HEMMELIG_LOGG_1999.TXT (Diskett)",     "read_floppy_1999" },
            { "styreprotokoll (konfidensiell)",           "Styreprotokoll: Geiranger (2025)",         "read_board_minutes_2025" },
            { "sluttrapport: prosjekt optimal fremtid",   "McKinsley: Prosjekt Optimal Fremtid",     "read_consultant_report_2026" },
            { "mimir core v7.0 endringslogg",             "Mimir Kernel Endringslogg (1999–2026)",    "read_mimir_v7_changelog" }

        };
        while (true) {
            std::cout << "\n" << ui::CYAN << ui::BOLD
                      << "=== DIGITALT LORE-ARKIV & BOKHYLLE ==="
                      << ui::RESET << "\n";
            std::cout << ui::GRAY
                      << "Dokumenter du har lest eller arkivert på pulten kan leses her uten å ta plass i sekken.\n\n"
                      << ui::RESET;
            std::vector<const ArchiveEntry*> unlocked;
            bool archiveChanged = false;
            for (const auto& entry : entries) {
                auto invIt = std::find_if(inventory.begin(), inventory.end(),
                [&](const auto& it) {
                    return toLowerNorwegian(it->name) == entry.key;
                });
                if (invIt != inventory.end()) {
                    if ((*invIt)->type == "book") {
                        p.setFlag(entry.flagRequired);
                        std::cout << ui::GREEN
                                  << "[ARKIVERT] Du la '" << (*invIt)->name << "' i bokhylla ved PC-en.\n"
                                  << ui::RESET;
                        inventory.erase(invIt);
                        archiveChanged = true;
                    }
                    else if ((*invIt)->type == "lore" && p.hasFlag(entry.flagRequired)) {
                        std::cout << ui::GREEN
                                  << "[KOPIERT] Innholdet fra '" << (*invIt)->name
                                  << "' er lagret lokalt. Du legger den fra deg på skrivebordet.\n"
                                  << ui::RESET;
                        inventory.erase(invIt);
                        archiveChanged = true;
                    }
                }
                if (p.hasFlag(entry.flagRequired)) {
                    unlocked.push_back(&entry);
                }
            }
            if (archiveChanged && currentRoom) {
                applySolvedState(*currentRoom, p);
            }
            if (currentRoom && !unlocked.empty()) {
                std::string shelfDesc = "Stålhyllen over arbeidsstasjonen din begynner å fylles opp! Blant støvet og den uttørkede kulepennen står nå "
                                    + std::to_string(unlocked.size()) + " arkiverte dokumenter og oppslagsverk:\n";
                for (const auto* entry : unlocked) {
                    shelfDesc += "  * " + entry->label + "\n";
                }
                for (const auto& alias : { "bokhylle", "hylle", "stålhylle" }) {
                    currentRoom->scenery[alias] = shelfDesc;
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
            if (!term::readLine(input)) return;
            input = trimCopy(input);
            if (input == "0" || toLowerNorwegian(input) == "tilbake") {
                return;
            }
            try {
                size_t idx = std::stoul(input);
                if (idx >= 1 && idx <= unlocked.size()) {
                    std::cout << "\n";
                    readLoreBook(unlocked[idx - 1]->key, p);
                    waitForEnter();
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
        waitForEnter();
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
                    std::cout << "            " << ui::CYAN << name << ui::RESET << "\n";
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
        waitForEnter("Trykk ENTER for å gå tilbake...");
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
            waitForEnter();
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
        if (!term::readLine(choice)) return false;
        choice = trimCopy(choice);
        if (choice == "1" && itBackup != inventory.end()) {
            std::cout << "\nBIIP-BOOP! Åpner 'README_FØR_DU_GÅR_I_PROD.txt'...\n\n";
            readLoreBook(backupUsb, p);
            waitForEnter();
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
                waitForEnter("\nDrive A: is not ready. Sett inn en 3.5\" diskett først! Trykk ENTER...");
                return false;
            }
            std::cout << "\nKRRRR-TIKK-TIKK-TIKK! Diskettstasjonen leser sektorer fra 1999...\n\n";
            readLoreBook(floppyDisk, p);
            waitForEnter();
            return false;
        }
        return false;
    }

    // --- Plattformuavhengig tastatur-input uten ENTER ---
    char getNonBlockingKey() {
#ifdef USE_RAYLIB_GUI
        return term::pollKey();
#elif defined(_WIN32)
        if (_kbhit()) {
            return static_cast<char>(_getch());
        }
        return 0;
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
        if (ch != EOF) return static_cast<char>(ch);
        return 0;
#endif
    }

    struct RunnerEntity {
        int x;
        int y;          // 0 = bakken, 1-3 = i lufta
        char symbol;    // 'J' = Jira-bug (fiende), 'C' = Kaffekopp (pickup)
        bool isEnemy;
    };

    void printRunnerScoreboard(const player& p, int currentScore, int personalBest) {
        struct ScoreEntry {
            std::string name;
            int score;
            std::string comment;
            bool isPlayer;
        };
        int bestToDisplay = std::max(currentScore, personalBest);
        // Faste rekorder fra diverse kolleger i bygget
        std::vector<ScoreEntry> board = {
            { "Per (Drift)",           1337, "Mens han egentlig skulle patche PROD", false },
            { "Brannmur-Guruen",        950, "Spilt med én hånd og hvit Monster",    false },
            { "Trond (Scrum)",          620, "Under 'The Endless Standup'",          false },
            { "Sindre (U2)",            410, "Funnet på en diskett fra 1999",        false },
            { "Erke-Fasilitatoren",     180, "Avbrutt av obligatorisk synergi-møte", false },
            { p.name,         bestToDisplay, "Din personlige rekord",                true  }
        };
        // Sorter fra høyest til lavest poengsum (spilleren vinner ved poenglikhet)
        std::sort(board.begin(), board.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
            if (a.score != b.score) return a.score > b.score;
            return a.isPlayer && !b.isPlayer;
        });
        std::cout << "\n" << ui::CYAN << ui::BOLD
                  << "=== LOKAL HIGH-SCORE (KONTORET) ==="
                  << ui::RESET << "\n";
        for (size_t i = 0; i < board.size(); ++i) {
            const auto& entry = board[i];
            std::string color = entry.isPlayer ? (std::string(ui::GREEN) + ui::BOLD) : "";
            std::string reset = entry.isPlayer ? ui::RESET : "";
            std::cout << "  " << color
                      << "#" << (i + 1) << "  "
                      << std::left << std::setw(22) << entry.name
                      << std::right << std::setw(5) << entry.score << " p  "
                      << reset << ui::GRAY << "(" << entry.comment << ")"
                      << (entry.isPlayer ? std::string(ui::YELLOW) + " <-- DEG" : "")
                      << ui::RESET << "\n";
        }
    }

    void playDeadlineRunner(player& p) {
        const int WIDTH = 56;
        const int HEIGHT = 7;
        const int PLAYER_X = 6;
        // Fysikk-variabler (bruker float for jevn hoppebue)
        float playerY = 0.0f;
        float velY = 0.0f;
        const float GRAVITY = -0.35f;
        const float JUMP_FORCE = 1.25f;
        int score = 0;
        int highScore = 0;
        // Hent tidligere rekord fra player-flagg hvis den finnes
        for (const auto& f : p.flags) {
            if (f.rfind("runner_hi_", 0) == 0) {
                try { highScore = std::max(highScore, std::stoi(f.substr(10))); } catch (...) {}
            }
        }
        std::vector<RunnerEntity> entities;
        int spawnCooldown = 10;
        bool gameOver = false;
        while (getNonBlockingKey() != 0) {} // Tøm eventuelle gamle tastetrykk
        term::clear();
        term::setQuickActions({ "SPACE", "Q" });
        bool firstFrame = true;
        #ifndef USE_RAYLIB_GUI
                std::cout << "\033[?25l"; // Skjul markør kun i ekte konsoll
        #endif

        while (!gameOver) {
            // 1. INPUT
            char key = getNonBlockingKey();
            if (key == 'q' || key == 'Q' || key == 27) {
                break;
            }
            if ((key == ' ' || key == 'w' || key == 'W') && playerY <= 0.01f) {
                velY = JUMP_FORCE;
            }
            // 2. SPILLERFYSIKK
            playerY += velY;
            if (playerY > 0.0f) {
                velY += GRAVITY;
            } else {
                playerY = 0.0f;
                velY = 0.0f;
            }
            int py = static_cast<int>(playerY + 0.5f);
            // 3. PROSEDYRISK GENERERING
            if (--spawnCooldown <= 0) {
                if (rollRange(1, 100) <= 65) {
                    // Spawn fiende ('B' = Bug) på bakken
                    entities.push_back({ WIDTH - 2, 0, 'B', true });
                } else {
                    // Spawn pickup ('C' = Coffee) på bakken eller i hoppehøyde
                    int spawnY = static_cast<int>(rollRange(0, 2));
                    entities.push_back({ WIDTH - 2, spawnY, 'C', false });
                }
                // Øk tempoet gradvis jo høyere poengsum
                int minGap = std::max(8, 16 - (score / 150));
                spawnCooldown = static_cast<int>(rollRange(minGap, minGap + 8));
            }
            // 4. OPPDATER ENTITETER & KOLLISJONER
            for (size_t i = 0; i < entities.size(); ) {
                entities[i].x--;
                // Sjekk kollisjon med spilleren
                if (entities[i].x == PLAYER_X && entities[i].y == py) {
                    if (!entities[i].isEnemy) {
                        // Plukket opp kaffekopp!
                        score += 50;
                        entities.erase(entities.begin() + i);
                        continue;
                    } else {
                        // Traff en fiende: Hopper vi PÅ den (på vei ned), eller kræsjer vi?
                        if (velY < 0.0f) {
                            score += 100;
                            velY = JUMP_FORCE * 0.8f; // Liten sprett!
                            entities.erase(entities.begin() + i);
                            continue;
                        } else {
                            gameOver = true;
                        }
                    }
                }
                if (entities[i].x < 0) {
                    entities.erase(entities.begin() + i);
                } else {
                    ++i;
                }
            }
            score += 1; // Poeng for overlevelse
            // 5. TEGN FRAME
            std::string frame;
#ifndef USE_RAYLIB_GUI
            frame += "\033[H";
#endif
            frame += ui::CYAN + std::string(ui::BOLD) + "=== MIMIR OFFLINE RUNNER v1.0 (NO INTERNET) ===\n" + ui::RESET;
            frame += "Poeng: " + std::string(ui::YELLOW) + std::to_string(score) + ui::RESET +
                     "   Rekord: " + std::to_string(std::max(score, highScore)) +
                     ui::GRAY + "   [SPACE/W] Hopp  [Q] Avslutt\n\n" + ui::RESET;

            for (int row = HEIGHT - 1; row >= 0; --row) {
                std::string line(WIDTH, ' ');
                for (const auto& e : entities) {
                    if (e.y == row && e.x >= 0 && e.x < WIDTH) {
                        line[e.x] = e.symbol;
                    }
                }
                if (row == py) {
                    line[PLAYER_X] = '@';
                }

                frame += " |";
                for (char c : line) {
                    if (c == '@') frame += std::string(ui::GREEN) + ui::BOLD + "@" + ui::RESET;
                    else if (c == 'B') frame += std::string(ui::RED) + "B" + ui::RESET;
                    else if (c == 'C') frame += std::string(ui::YELLOW) + "C" + ui::RESET;
                    else frame += c;
                }
                frame += "|\n";
            }
            frame += " +" + std::string(WIDTH, '=') + "+\n";
            frame += std::string(ui::GRAY) + "  @ = Deg   " + ui::RED + "B = Bug (Hopp på!)   " + ui::YELLOW + "C = Kaffe (+50p)" + ui::RESET;

            if (firstFrame) {
                term::print(frame);
                firstFrame = false;
            } else {
                // 12 linjer over den nåværende linjen (totalt 13 linjer i frame uten avsluttende \n)
                term::overwriteTail(12, frame);
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(55));
        }
        #ifndef USE_RAYLIB_GUI
                std::cout << "\033[?25h";
        #endif
        // 6. SCOREBOARD & LAGRING AV REKORD
        std::cout << "\n" << ui::RED << ui::BOLD << "=== SEGMENTATION FAULT // GAME OVER ===" << ui::RESET << "\n";
        std::cout << "  Din poengsum denne runden: " << ui::YELLOW << score << " poeng" << ui::RESET << "\n";
        if (score > highScore) {
            std::cout << ui::GREEN << "  NY PERSONLIG REKORD!\n" << ui::RESET;
            for (auto it = p.flags.begin(); it != p.flags.end(); ) {
                if (it->rfind("runner_hi_", 0) == 0) it = p.flags.erase(it);
                else ++it;
            }
            highScore = score;
            p.setFlag("runner_hi_" + std::to_string(highScore));
        }
        // Vis hele kontorets toppliste
        printRunnerScoreboard(p, score, highScore);
        // Flagg som kan brukes til Jira-tickets eller kommentarer fra Mimir!
        if (highScore >= 500)  p.setFlag("runner_500_pts");
        if (highScore > 1337)  p.setFlag("runner_beat_per"); // Slo Per fra drift!
        // Liten båndbredde-bonus for innsatsen
        long long bwEarned = score / 10;
        if (bwEarned > 0) {
            p.dataBalanceKB += bwEarned;
            std::cout << ui::GRAY << "  (Du minet " << formatDataCurrency(bwEarned) << " båndbredde mens du spilte!)\n" << ui::RESET;
        }
        // Tøm eventuelle ekstra tastetrykk i bufferen
        while (getNonBlockingKey() != 0) {}
        term::setQuickActions(Loc::currentLanguage() == Language::English
        ? std::vector<std::string>{ "look", "inv", "stats", "help" }
        : std::vector<std::string>{ "se", "sekk", "status", "hjelp" });
        waitForEnter("\nTrykk ENTER for å gå tilbake til skrivebordet...");
    }

    void handleTimeTrackingApp(player& p) {
        while (true) {
            int closedTickets = 0;
            for (const auto& t : getJiraTickets()) {
                if (p.hasFlag("closed_" + t.key)) closedTickets++;
            }
            // Beregn hvor mange nye "timer" (milestones) spilleren har opptjent siden forrige føring
            int totalMilestones = static_cast<int>(p.defeatedMonsters.size()) + (closedTickets * 2);
            int claimedMilestones = 0;
            for (const auto& f : p.flags) {
                if (f.rfind("time_claimed_", 0) == 0) {
                    try { claimedMilestones = std::max(claimedMilestones, std::stoi(f.substr(13))); } catch (...) {}
                }
            }
            int unbilledUnits = std::max(0, totalMilestones - claimedMilestones);
            std::cout << "\n" << ui::CYAN << ui::BOLD
                      << "=== VISMA / SAP TIMEFØRING v9.1 ==="
                      << ui::RESET << "\n";
            std::cout << "  Ansatt:              " << p.name << "\n";
            std::cout << "  Saldo:               " << formatDataCurrency(p.dataBalanceKB) << "\n";
            std::cout << "  Ufakturerte enheter: " << ui::YELLOW << unbilledUnits << " timer" << ui::RESET
                      << ui::GRAY << " (Beseirede anomalier + lukkede Jira-tickets)\n\n" << ui::RESET;
            std::cout << "  [1] Før fakturerbare timer (Kode: PRJ-1337 - Kritisk Feilretting)\n";
            std::cout << "  [2] Før interntid / kaffepause (Kode: INT-000 - Uproduktiv Tid)\n";
            std::cout << "  [3] Skriv inn manuell prosjektkode\n";
            std::cout << "  [0] Tilbake til skrivebord\n> ";
            std::string input;
            if (!term::readLine(input)) return;
            input = trimCopy(input);
            if (input == "0" || toLowerNorwegian(input) == "tilbake") return;
            if (input == "1") {
                if (unbilledUnits <= 0) {
                    std::cout << ui::RED << "\n[SAP-FEIL] Du har ingen nye utførte oppgaver å føre timer på! "
                              << "Beseire flere anomalier eller lukk Jira-tickets først.\n" << ui::RESET;
                } else {
                    long long payout = static_cast<long long>(unbilledUnits) * 250;
                    p.dataBalanceKB += payout;
                    // Oppdater lagret teller i flags
                    for (auto it = p.flags.begin(); it != p.flags.end(); ) {
                        if (it->rfind("time_claimed_", 0) == 0) it = p.flags.erase(it);
                        else ++it;
                    }
                    p.setFlag("time_claimed_" + std::to_string(totalMilestones));
                    std::cout << ui::GREEN << "\n[GODKJENT] Du førte " << unbilledUnits
                              << " timer på PRJ-1337! Utbetalt: +" << formatDataCurrency(payout) << ".\n" << ui::RESET;
                    p.gainXp(unbilledUnits * 5);
                }
                waitForEnter("\nTrykk ENTER...");
            }
            else if (input == "2") {
                std::cout << ui::YELLOW << "\n[ADVARSEL] Interntid gir 0 kB i utbetaling, og Controlling har sendt deg en e-post.\n" << ui::RESET;
                p.setFlag("time_audit_warning");
                waitForEnter("\nTrykk ENTER...");
            }
            else if (input == "3") {
                std::cout << "\nSkriv inn prosjektkode (f.eks. PRJ-XXX): > ";
                std::string code;
                if (!term::readLine(code)) return;
                code = toUpperNorwegian(trimCopy(code));
                if (code == "PRJ-404") {
                    if (p.hasFlag("claimed_prj_404")) {
                        std::cout << ui::GRAY << "\n[SAP] Budsjettet på PRJ-404 er allerede tømt.\n" << ui::RESET;
                    } else {
                        p.setFlag("claimed_prj_404");
                        p.dataBalanceKB += 1500;
                        std::cout << ui::GREEN << "\n[JACKPOT] Skjult restbudsjett fra 2018 funnet på PRJ-404! "
                                  << "Du får overført +1 500 kB og +25 XP!\n" << ui::RESET;
                        p.gainXp(25);
                    }
                } else {
                    p.setFlag("time_audit_warning");
                    std::cout << ui::RED << "\n[AVVIST] Prosjektkode '" << code
                              << "' finnes ikke i SAP. Avvik er rapportert til Controlling.\n" << ui::RESET;
                }
                waitForEnter("\nTrykk ENTER...");
            }
        }
    }
} // namespace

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
        if (!term::readLine(input)) return;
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
                        term::readLine(confirm);
                        if (toLowerNorwegian(trimCopy(confirm)) == "j" || toLowerNorwegian(trimCopy(confirm)) == "ja") {
                            p.setFlag("closed_" + t.key);
                            p.dataBalanceKB += t.kbReward;
                            std::cout << ui::GREEN << "\nDING! " << t.key << " er flyttet til DONE! "
                                      << "(+" << t.xpReward << " XP, +" << formatDataCurrency(t.kbReward) << ")\n" << ui::RESET;
                            p.gainXp(t.xpReward);
                        }
                    } else {
                        std::cout << "\n" << ui::RED << "[BLOKKERT] Akseptansekriteriene er ikke oppfylt ennå.\n" << ui::RESET;
                    }
                }
                waitForEnter("\nTrykk ENTER...");
            }
        } catch (...) {
            std::cout << ui::RED << "Ugyldig valg.\n" << ui::RESET;
        }
    }
}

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
        if (!term::readLine(raw)) return;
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
            handleLoreArchive(p, currentRoom, inventory);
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
        else if (cmd == "6" || cmd == "timer" || cmd == "timeføring") {
            handleTimeTrackingApp(p);
        }
        else if (cmd == "7" || cmd == "spill" || cmd == "dino" || cmd == "runner") {
            playDeadlineRunner(p);
        }
        // --- Skjulte DOS-kommandoer ---
        else if (cmd == "dir" || cmd == "dir /w" || cmd == "dir /p" || cmd == "ls" || cmd == "ls -la") {
            handleLocalDisk(p);
        }
        else if (cmd == "ver") {
            std::cout << "\nMIMIR-OS [Version 4.2.1999]\n(c) Copyright 1999-2026 Odd & Per Drift AS.\n";
            waitForEnter("\nTrykk ENTER...");
        }
        else if (cmd == "whoami") {
            std::cout << "\nBEDRIFTEN\\" << toLowerNorwegian(p.name) << " (Rettigheter: Ikke i sudoers)\n";
            waitForEnter("\nTrykk ENTER...");
        }
        else if (cmd == "ipconfig" || cmd == "ifconfig") {
            std::cout << "\nEthernet adapter Lokal tilkobling:\n"
                      << "   IPv4 Address. . . . . . . . . . . : 127.0.0.1\n"
                      << "   Default Gateway . . . . . . . . . : [UTILGJENGELIG - DNS-FEIL]\n";
            waitForEnter("\nTrykk ENTER...");
        }
        else if (cmd == "format c:" || cmd == "del ." || cmd == "rd /s /q c:\\") {
            std::cout << ui::RED << "\n[MIMIR]: 'Godt forsøk, " << p.name << ". HR er varslet.'\n" << ui::RESET;
            waitForEnter("\nTrykk ENTER...");
        }
        else if (cmd == "cd.." || cmd == "cd .." || cmd == "cd \\") {
            std::cout << "\nTilgang nektet. Du er låst fast i din egen brukermappe.\n";
            waitForEnter("\nTrykk ENTER...");
        }
        else if (cmd == "hjelp" || cmd == "help" || cmd == "?") {
            std::cout << "Tilgjengelige kommandoer: 1/mail, 2/lore, 3/trofeer, 4/jira, 5/usb, 6/timer, 7/spill, 0/logg ut\n";
            waitForEnter("Trykk ENTER...");
        }
        else {
            std::cout << "'" << raw << "' gjenkjennes ikke som en intern eller ekstern kommando. ";
            waitForEnter("Trykk ENTER...");
        }
    }
}
