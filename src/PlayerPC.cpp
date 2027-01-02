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
#include <set>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#endif

namespace {

void waitForEnter(const std::string& fallbackPrompt = "\nTrykk ENTER for å gå tilbake...") {
    term::print(Loc::str("ui.pc.press_enter", fallbackPrompt));
    std::string dummy;
    term::readLine(dummy);
}

bool isMonsterDefeated(const player& p, const std::string& monsterKeyOrName) {
    if (monsterKeyOrName.empty()) return true;
    if (p.defeatedMonsters.count(monsterKeyOrName) > 0) return true;

    std::string targetSlug = makeSlug(monsterKeyOrName);
    for (const auto& def : p.defeatedMonsters) {
        if (makeSlug(def) == targetSlug || toLowerNorwegian(def) == toLowerNorwegian(monsterKeyOrName)) {
            return true;
        }
    }
    if (const auto* mObj = Loc::raw("monsters." + targetSlug + ".name")) {
        if (mObj->is_string() && p.defeatedMonsters.count(mObj->get<std::string>()) > 0) {
            return true;
        }
    }
    return false;
}

struct JiraTicket {
    std::string key;
    std::string title;
    std::string description;
    std::string requiredFlag;
    std::string requiredItemId;
    std::string requiredDefeatedMonster;
    int xpReward;
    long long kbReward;
};

const std::vector<JiraTicket>& getJiraTickets() {
    static const std::vector<JiraTicket> tickets = {
        { "JIRA-101", "Fiks 'PC LOAD LETTER' på kopirommet",
          "Multifunksjonsskriveren i 1. etasje nekter å skrive ut. Fyll på papir, fiks menyen eller gi den et velrettet slag.",
          "", "solved::printer", "", 25, 512 },
        { "JIRA-108", "Rydd opp i minnelekkasjen i Sala Segfault",
          "En løs peker herjer fritt i møterommet Sala Segfault i 1. etasje. Isoler og avslutt anomalien.",
          "", "", "Rogue Pointer", 30, 750 },
        { "JIRA-1337", "Ta over tronen i Offline Runner",
          "Per fra drift har hatt kontorrekorden (1337 poeng) i Offline Runner siden 2018. Slå rekorden hans på arbeidsstasjonen din.",
          "runner_beat_per", "", "", 50, 1337 },
        { "JIRA-201", "Avslutt 'The Endless Standup'",
          "Møtet i 2. etasje har pågått i over 140 timer uten pause. Stopp stoppeklokken før alle omkommer av kaffeunderskudd.",
          "solved:endless_standup_timer", "", "", 30, 750 },
        { "JIRA-215", "Oppløs Synergi-sirkelen i vestfløyen",
          "En kult av mellomledere har barrikadert seg i møteromsjungelen og planlegger en 'Endelig Pivotering'. Sett en stopper for Erke-Fasilitatoren.",
          "", "", "Erke-Fasilitatoren", 45, 1500 },
        { "JIRA-302", "Sjekk rekommandert leveranse i U1",
          "Det ligger en uavhentet rekommandert pakke merket 'HASTER: U3' på lasterampen i U1. Sikre forsendelsen.",
          "", "item_steel_door_key", "", 30, 1024 },
        { "JIRA-314", "Hent ut 'The Mythical Man-Month' fra U2",
          "Arkivets hjerte vokter på en uvurderlig lærebok fra 1975. Hent den ut fra Papirarkivet.",
          "", "", "The Retention Policy", 50, 2048 },
        { "JIRA-401", "Gjenopprett kjøling i Datasenteret",
          "CRAC-anlegget i vestfløyen i 3. etasje står stille og temperaturen er kritisk. Åpne hovedventilen.",
          "dc_cooling", "", "", 35, 1024 },
        { "JIRA-402", "Start nødstrøm i Batterifløyen",
          "Når kjølingen er oppe, må dieselaggregatet i 3. etasje startes for å gi strøm til kjernesvitsjen.",
          "dc_power", "", "", 35, 1024 },
        { "JIRA-403", "Koble opp kjernenettet i NOC",
          "Patch kjernesvitsjen i kontrollrommet (NOC) slik at forbindelsen til Stormaskinhallen gjenopprettes.",
          "dc_network", "", "", 40, 1500 },
        { "JIRA-404", "Verifiser 'Pikachu' sin 2019-backup",
          "Finn den gamle produksjonsserveren på serverkirkegården i 3. etasje og les av sikkerhetskopien.",
          "read_prod_backup_2019", "", "", 35, 1024 },
        { "JIRA-410", "Saniter databasehallen for SQL-injeksjoner",
          "Bobby Tables herjer i databasehallen i 3. etasje. Stopp ham før hele PROD-tabellen droppes.",
          "", "", "Bobby Tables (The Dropper of Databases)", 55, 2500 },
        { "JIRA-500", "Tem 'The Legacy Monolith' i Stormaskinhallen",
          "Kjernesystemet fra 2004 har løpt løpsk i 3. etasje. Gå inn i Stormaskinhallen og få kontroll over Monolitten.",
          "", "", "The Legacy Monolith", 100, 4096 },
        { "JIRA-601", "Fullfør den 'anonyme' trivselsundersøkelsen",
          "HR-avdelingen i 4. etasje krever at du svarer på pulsundersøkelsen før du får gå videre oppover.",
          "", "", "The Anonymous Pulse Survey", 60, 2500 },
        { "JIRA-612", "Optimaliser drømmeteamet i Rekrutteringslaben",
          "Kalibrer HR-terminalen i 4. etasje med den perfekte personlighetsrekkefølgen.",
          "solved_personality_test", "", "", 45, 2000 },
        { "JIRA-701", "Håndter Q4-krisen i Kvartalsavslutnings-salen",
          "The Deadline Monster har låst nedtellingen på -00:00:01 i 5. etasje. Stopp leveransepanikken.",
          "", "", "The Deadline Monster", 85, 4000 },
        { "JIRA-715", "Avslutt den sirkulære budsjettmodellen",
          "The Spreadsheet Lich har barrikadert seg i Controlling i 5. etasje med 412 ulagrede Excel-faner.",
          "", "", "The Spreadsheet Lich", 75, 3500 },
        { "JIRA-801", "Tilkall den private styreheisen",
          "Kom deg inn på Hjørnekontoret i 6. etasje og aktiver nødoverstyringen til toppetasjen.",
          "f6_board_lift_unlocked", "", "", 70, 3500 },
        { "JIRA-999", "Gjenopprett fredagsroen (Deploy Hotfix to Prod)",
          "Koble fra Mimirs kalender-API, beseire Mimir Core v7.0 og rull ut fiksen fra Utrullingsterrassen.",
          "game_completed", "", "", 150, 8192 }
    };
    return tickets;
}

struct Email {
    std::string id;
    std::string sender;
    std::string subject;
    std::string body;
    std::string requiredFlag;
};

const std::vector<Email>& getEmails() {
    static const std::vector<Email> emails = {
        { "mail_welcome", "SecOps <secops@bedriften.no>",
          "VIKTIG: Passordhygiene og gule lapper",
          "Hei!\n\nVi minner om at det er STRENGT FORBUDT å skrive passordet sitt på en gul post-it-lapp "
          "og klistre den under skjermen. Vi fant 14 slike under forrige runde i 1. etasje.\n\n"
          "Husk også: Ikke plugg ukjente USB-minnepinner inn i arbeidsstasjonen din!\n\nMvh,\nIT-Sikkerhet", "" },
        { "mail_hr_synergy", "Erke-Fasilitatoren <synergi@bedriften.no>",
          "Invitasjon: Obligatorisk Workshop i Endringsvilje",
          "Kjære ressurs!\n\nVi opplever litt friksjon rundt den pågående nettverksstansen, men ser på dette som en "
          "gyllen læringsmulighet! Møt opp i 2. etasje for en 6-timers idémyldring uten kaffe.\n\nNamaste & best regards,\nSirkelen", "" },
        { "mail_mimic_incident", "Kantinekomiteen <kantine@bedriften.no>",
          "SV: SV: Hvem ødela pizzaesken i kantina?",
          "Vi vil bare minne om at pizzaesker som står ubevoktet i kantina tilhører bedriftens "
          "offisielle sikkerhetstest-program. Slutt å slå dem med mekaniske tastaturer.\n\nMvh,\nDriftsavdelingen", "read_manager_diary" },
        { "mail_pikachu_alert", "Mimir Overvåkning <mimir@localhost>",
          "[KRITISK] Backup-enhet koblet til lokal stasjon",
          "ADVARSEL: Det er oppdaget en uautorisert sikkerhetskopi fra 2019 på din arbeidsstasjon.\n"
          "All tilgang til Stormaskinhallen i 3. etasje er underlagt streng overvåkning.\nIkke prøv å leke helt.", "read_prod_backup_2019" },
        { "mail_secops_unlocked", "SecOps <secops@bedriften.no>",
          "AVVIK #8841: Ulåst arbeidsstasjon i 1. etasje",
          "Hei,\n\nVåre sensorer registrerte at du forlot pulten din uten å låse skjermen (Win+L).\n"
          "I henhold til sikkerhetspolicy §4.2 er dette et alvorlig brudd på informasjonssikkerheten.\n\n"
          "Som straff har vi senket kaffekvoten din med 12 % og tildelt deg et obligatorisk e-læringskurs i personvern.\n\nMvh,\nSecOps", "left_pc_unlocked" },
        { "mail_controlling_audit", "Controlling & Økonomi <controlling@bedriften.no>",
          "AVVIK: Uautorisert timeføring på kostnadssted",
          "Hei,\n\nVårt automatiske SAP-filter har fanget opp at du forsøkte å føre overtid uten godkjent "
          "prosjektkode, eller at du overskred 100 % faktureringsgrad.\n\n"
          "Vi minner om at kun godkjente prosjektkoder (f.eks. PRJ-1337 eller internt forankrede koder) "
          "gir utbetaling i båndbredde.\n\nMvh,\nØkonomiavdelingen", "time_audit_warning" },
        { "mail_hr_sindre_alert", "Bente <people@bedriften.no>",
          "HASTER: Uautorisert endring i personalmappe #4092",
          "Hei,\n\nVi registrerer at en praktikantsøknad fra 2009 plutselig er flyttet ut av 'Under behandling'. "
          "Vennligst møt opp i 4. etasje for en umiddelbar 1-til-1-samtale om budskap og takhøyde.\n\nVarm hilsen,\nPeople & Culture", "sindre_hired" },
        { "mail_mimir_top_floor", "MIMIR CORE v7.0 <root@mimir.local>",
          "VARSEL: STYREHEIS FRIGJORT (SEKTOR 6)",
          "AVVIK REGISTRERT: En menneskelig bruker har overstyrt heislåsen fra CEO-suiten.\n"
          "Vennligst avbryt oppstigningen til 7. etasje. Ditt nærvær er ikke nødvendig for "
          "videre verdiskaping.\n\n// Mimir Core v7.0", "f6_board_lift_unlocked" },
        { "mail_payroll_shutdown", "Økonomi & Lønn <lonn@bedriften.no>",
          "KRITISK AVVIK: Lønnskjøringen i Norden har stoppet (Rom 503)",
          "Hei alle sammen!\n\nNoen har fysisk skrudd av serveren i møterom 503 til tross for den gule post-it-lappen. "
          "Samtlige lønnsutbetalinger er frosset på ubestemt tid!\n\n"
          "Hvis serveren ikke kommer på igjen før fredag, vil månedens lønn bli utbetalt i kudos-kort og "
          "resten av fruktkurven fra 2. etasje.\n\nMvh,\nTorstein (Controlling, 5. etasje)", "payroll_server_shutdown" },
        { "mail_payroll_optimized", "Mimir Overvåkning <mimir@localhost>",
          "VARSEL: Løpsk prosess avsluttet i møterom 503",
          "SYSTEMLOGG: En ukjent bruker har injisert en gyldig utgangsbetingelse (`break;`) i lønnsserverens "
          "bakgrunnsprosess. Strømforbruket i 1. etasje har falt med 43 %, og lønnskjøringen går nå tre ganger raskere.\n\n"
          "// Mimir Kernel", "payroll_loop_fixed" },
        { "mail_hr_vending_tilt", "Bente <people@bedriften.no>",
          "HMS-VARSEL #402: Ureglementert risting av vareautomat (2. etasje)",
          "Hei,\n\nVåre integrerte gyrosensorer i automat #VEND-F2-B har rapportert et TILT-utslag knyttet til ditt "
          "adgangskort.\n\nVi minner om HMS-rundskriv #14 § 3: Perkussivt vedlikehold på automater kan føre til "
          "koffeinlekkasje og er å regne som brudd på trivselsreglementet. Avviket er loggført.\n\nVennlig hilsen,\nPeople & Culture",
          "vending_tilt_triggered" },
    };
    return emails;
}

void printTerminalHeader(const player& p, int unreadCount) {
    ui::clearScreen();
    std::string userUpper = toUpperNorwegian(p.name);

    auto padRow = [](const std::string& content) {
        const size_t innerWidth = 70;
        if (content.size() >= innerWidth) return "|" + content.substr(0, innerWidth) + "|";
        return "|" + content + std::string(innerWidth - content.size(), ' ') + "|";
    };

    std::string titleLeft = "  MIMIR-OS v4.2 // WORKSTATION: " + userUpper + "-PC";
    std::string titleRight = "[ONLINE]   ";
    int titleGap = std::max(1, 70 - static_cast<int>(titleLeft.size() + titleRight.size()));
    std::string titleRow = "|" + titleLeft + std::string(titleGap, ' ') + titleRight + "|";

    auto padCol = [](const std::string& label, size_t width) {
        if (label.size() >= width) return label + " ";
        return label + std::string(width - label.size(), ' ');
    };

    std::string c1_1 = "[1] " + Loc::fmt("ui.pc.menu_mail", "E-post ({count} uleste)", { {"count", std::to_string(unreadCount)} });
    std::string c1_2 = "[2] " + Loc::str("ui.pc.menu_lore", "Lore & Arkiv");
    std::string c1_3 = "[3] " + Loc::str("ui.pc.menu_trophies", "Trofeer & Stats");

    std::string c2_1 = "[4] " + Loc::str("ui.pc.menu_jira", "Jira-board");
    std::string c2_2 = "[5] " + Loc::str("ui.pc.menu_usb", "USB-port");
    std::string c2_3 = "[6] " + Loc::str("ui.pc.menu_time", "Timeføring");

    std::string c3_1 = "[7] " + Loc::str("ui.pc.menu_game", "Offline-spill");
    std::string c3_2 = "[0] " + Loc::str("ui.pc.menu_logout", "Logg ut");

    std::string row1 = "  " + padCol(c1_1, 24) + padCol(c1_2, 21) + c1_3;
    std::string row2 = "  " + padCol(c2_1, 24) + padCol(c2_2, 21) + c2_3;
    std::string row3 = "  " + padCol(c3_1, 24) + c3_2;

        std::string row4;
    if (p.hasFlag("left_pc_unlocked") && !p.hasFlag("secops_training_completed")) {
        row4 = "  [8] " + Loc::str("ui.pc.menu_training", "SecOps E-læring [OBLIGATORISK AVVIK]");
    }

    std::cout << ui::CYAN << ui::BOLD
              << "+----------------------------------------------------------------------+\n"
              << titleRow << "\n"
              << "+----------------------------------------------------------------------+\n"
              << padRow(row1) << "\n"
              << padRow(row2) << "\n"
              << padRow(row3) << "\n"
              << padRow(row4) << "\n"
              << "+----------------------------------------------------------------------+\n"
              << ui::RESET << "\n";
}

void handleSecopsTrainingApp(player& p) {
    struct QuizQuestion {
        std::string keyPrefix;
        std::string question;
        std::vector<std::string> options;
        int correctOption; // 1-indeksert
        std::string wrongFeedback;
    };

    static const std::vector<QuizQuestion> quiz = {
        {
            "q1",
            "Spørsmål 1/3: Du skal bare bort til kaffemaskinen i 30 sekunder. Hva gjør du med PC-en?",
            {
                "Lar den stå åpen slik at kollegaer kan se hvor hardt jeg jobber.",
                "Trykker Win+L (låser skjermen) før jeg reiser meg fra stolen.",
                "Legger en gul post-it-lapp over skjermen med teksten 'IKKE SE'."
            },
            2,
            "FEIL! En kollega rakk allerede å sende en e-post fra din konto om at du spanderer kake på hele etasjen."
        },
        {
            "q2",
            "Spørsmål 2/3: Hva er bedriftens godkjente metode for passordhåndtering?",
            {
                "Skrive passordet på en post-it under skjermen med brukernavn + 123!",
                "Bruke samme passord overalt, men bytte ut '!' med '?' hvert skuddår.",
                "Bruke godkjent passordbank og aldri dele passord med verken kollegaer eller Mimir."
            },
            3,
            "FEIL! SecOps-sensorene registrerte at pulsen din steg da du leste alternativ 1."
        },
        {
            "q3",
            "Spørsmål 3/3: Du finner en umerket USB-minnepinne merket 'IKKE RØR' under en pult. Hva gjør du?",
            {
                "Plugger den rett inn i arbeidsstasjonen for å se om det er feriebilder der.",
                "Leverer den til IT-sikkerhet uten å koble den til bedriftens nettverk.",
                "Gir den til praktikanten i arkivet og ber ham åpne den."
            },
            2,
            "FEIL! Det er sånn vi får Kernel Panic i kontorlandskapet!"
        }
    };

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << Loc::str("ui.pc.training.header", "=== SECOPS E-LÆRING: INFORMASJONSSIKKERHET I PRAKSIS ===")
              << ui::RESET << "\n";
    printWrapped(Loc::str("ui.pc.training.intro",
        "Velkommen til det obligatoriske kurset du ble meldt på etter å ha forlatt "
        "arbeidsstasjonen din ulåst. Du må ha 3 av 3 riktige for å oppheve kaffekvote-sanksjonen."));
    std::cout << "\n";

    for (size_t i = 0; i < quiz.size(); ++i) {
        const auto& q = quiz[i];
        std::string qText = Loc::str("ui.pc.training." + q.keyPrefix + ".question", q.question);
        std::cout << ui::YELLOW << ui::BOLD << qText << ui::RESET << "\n";

        for (size_t opt = 0; opt < q.options.size(); ++opt) {
            std::string optKey = "ui.pc.training." + q.keyPrefix + ".opt" + std::to_string(opt + 1);
            std::cout << "  [" << (opt + 1) << "] " << Loc::str(optKey, q.options[opt]) << "\n";
        }
        std::cout << "  [0] " << Loc::str("ui.pc.training.abort_opt", "Avbryt kurset (og beholde avviket)") << "\n> ";

        std::string ans;
        if (!term::readLine(ans)) return;
        ans = trimCopy(ans);
        if (ans == "0") return;

        int chosen = 0;
        try { chosen = std::stoi(ans); } catch (...) { chosen = -1; }

        if (chosen != q.correctOption) {
            std::string wrongMsg = Loc::str("ui.pc.training." + q.keyPrefix + ".wrong", q.wrongFeedback);
            std::cout << ui::RED << "\n[STRYK] " << wrongMsg << "\n"
                      << Loc::str("ui.pc.training.restart_msg", "Kurset må startes på nytt fra begynnelsen.")
                      << "\n" << ui::RESET;
            waitForEnter();
            return;
        }
        std::cout << ui::GREEN
                  << Loc::str("ui.pc.training.correct_msg", "Riktig! SecOps nikker anerkjennende gjennom webkameraet.")
                  << "\n\n" << ui::RESET;
    }

    p.setFlag("secops_training_completed");
    p.flags.erase("left_pc_unlocked");

    std::string buffName = Loc::str("ui.pc.training.buff_name", "SecOps-sertifisert");
    p.activeEffects.push_back({
        StatusType::firewalled,
        buffName,
        10,
        2
    });

    std::cout << ui::GREEN << ui::BOLD
              << Loc::str("ui.pc.training.passed_header", "[KURS BESTÅTT!] Ditt e-læringsbevis er loggført hos SecOps.")
              << "\n" << ui::RESET
              << Loc::str("ui.pc.training.passed_desc",
                  "Kaffekvoten din er gjenopprettet, du får +25 XP og statusen [SecOps-sertifisert] (+2 AC i 10 runder)!")
              << "\n";
    p.gainXp(25);
    waitForEnter();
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
                  << Loc::fmt("ui.pc.mail.header", "=== INNBOKS ({name}@bedriften.no) ===", { {"name", p.name} })
                  << ui::RESET << "\n";
        for (size_t i = 0; i < visible.size(); ++i) {
            bool isRead = p.hasFlag("read_" + visible[i]->id);
            std::string subj = Loc::str("pc_emails." + visible[i]->id + ".subject", visible[i]->subject);
            std::string tag = isRead
                ? Loc::str("ui.pc.mail.tag_read", "[LEST]  ")
                : Loc::str("ui.pc.mail.tag_unread", "[ULEST] ");
            std::cout << "  [" << (i + 1) << "] "
                      << (isRead ? ui::GRAY : ui::YELLOW + std::string(ui::BOLD))
                      << tag << subj << ui::RESET << "\n";
        }
        std::cout << "   [0] " << Loc::str("ui.pc.back_desktop", "Tilbake til skrivebord") << "\n> ";
        std::string input;
        if (!term::readLine(input)) return;
        input = trimCopy(input);
        std::string lower = toLowerNorwegian(input);
        if (input == "0" || lower == "tilbake" || lower == "back") return;
        try {
            size_t idx = std::stoul(input);
            if (idx >= 1 && idx <= visible.size()) {
                const Email* chosen = visible[idx - 1];
                p.setFlag("read_" + chosen->id);
                std::string sender = Loc::str("pc_emails." + chosen->id + ".sender", chosen->sender);
                std::string subj   = Loc::str("pc_emails." + chosen->id + ".subject", chosen->subject);
                std::string body   = Loc::str("pc_emails." + chosen->id + ".body", chosen->body);
                std::cout << "\n"
                          << ui::CYAN << Loc::str("ui.pc.mail.from", "Fra:  ") << ui::RESET << sender << "\n"
                          << ui::CYAN << Loc::str("ui.pc.mail.subj", "Emne: ") << ui::RESET << subj << "\n";
                ui::printDivider('-', 70);
                printWrapped(body);
                ui::printDivider('-', 70);
                waitForEnter();
            }
        } catch (...) {
            std::cout << ui::RED << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << "\n" << ui::RESET;
        }
    }
}

void handleLoreArchive(player& p, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory) {
    struct ArchiveEntry {
        std::string itemId;
        std::string fallbackLabel;
        std::string flagRequired;
    };
    static const std::vector<ArchiveEntry> entries = {
        { "item_book_synergy_manifesto",   "Synergiens Manifest (v4.2)",            "read_synergy_manifest" },
        { "item_book_mimir_security_audit",     "Mimir Sikkerhetsrevisjon (1999)",       "read_mimir_audit" },
        { "item_book_incident_report_2016",     "Post-Mortem Rapport #404 (2016)",     "read_postmortem_2016" },
        { "item_book_hse_manual_u3",            "HMS-instruks for U3 (1988)",            "read_hms_u3" },
        { "item_book_crumpled_diary",           "Notater fra en mellomleder",            "read_manager_diary" },
        { "item_usb_prod_backup_2019",     "README_FØR_DU_GÅR_I_PROD.txt (2019)",   "read_prod_backup_2019" },
        { "item_book_yellowed_hr_folder",  "HR-notat #09-412: Sindre (2009)",       "read_sindre_hr_file" },
        { "item_book_scorched_sql_printout",    "DB-Incident #2007-11 (Bobby Tables)",   "read_bobby_tables_log" },
        { "item_book_laminated_hse_circular",   "HMS-rundskriv #14: Kaffe og automater", "read_hms_circular" },
        { "item_book_crumpled_service_log",     "Vedlikeholdslogg: Vareautomat #2",      "read_vending_servicelog" },
        { "item_book_crumpled_meeting_minutes", "Protokoll: Daglig Standup #1 402",      "read_endless_standup_log" },
        { "item_floppy_disk",              "A:\\HEMMELIG_LOGG_1999.TXT (Diskett)",  "read_floppy_1999" },
        { "item_book_q4_board_minutes",            "Styreprotokoll: Geiranger (2025)",      "read_board_minutes_2025" },
        { "item_book_consultant_report_2026",     "McKinsley: Prosjekt Optimal Fremtid",  "read_consultant_report_2026" },
        { "item_book_mimir_v7_patchnotes",       "Mimir Kernel Endringslogg (1999–2026)", "read_mimir_v7_changelog" }
    };

    while (true) {
        std::cout << "\n" << ui::CYAN << ui::BOLD
                  << Loc::str("ui.pc.lore.header", "=== DIGITALT LORE-ARKIV & BOKHYLLE ===")
                  << ui::RESET << "\n";
        std::cout << ui::GRAY
                  << Loc::str("ui.pc.lore.subtitle",
                      "Dokumenter du har lest eller arkivert på pulten kan leses her uten å ta plass i sekken.")
                  << "\n\n" << ui::RESET;

        std::vector<const ArchiveEntry*> unlocked;
        bool archiveChanged = false;

        for (const auto& entry : entries) {
            auto invIt = std::find_if(inventory.begin(), inventory.end(), [&](const auto& it) {
                return it && getItemId(*it) == entry.itemId;
            });

            if (invIt != inventory.end()) {
                if ((*invIt)->type == "book") {
                    p.setFlag(entry.flagRequired);
                    std::cout << ui::GREEN
                              << Loc::fmt("ui.pc.lore.archived_book",
                                  "[ARKIVERT] Du la '{item}' i bokhylla ved PC-en.",
                                  { {"item", (*invIt)->name} })
                              << "\n" << ui::RESET;
                    inventory.erase(invIt);
                    archiveChanged = true;
                }
                else if ((*invIt)->type == "lore" && p.hasFlag(entry.flagRequired)) {
                    std::cout << ui::GREEN
                              << Loc::fmt("ui.pc.lore.copied_lore",
                                  "[KOPIERT] Innholdet fra '{item}' er lagret lokalt. Du legger den fra deg på skrivebordet.",
                                  { {"item", (*invIt)->name} })
                              << "\n" << ui::RESET;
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
            std::string shelfDesc = Loc::fmt("ui.pc.lore.shelf_header",
                "Stålhyllen over arbeidsstasjonen din begynner å fylles opp! Blant støvet og den uttørkede kulepennen står nå {count} arkiverte dokumenter og oppslagsverk:\n",
                { {"count", std::to_string(unlocked.size())} });
            for (const auto* entry : unlocked) {
                std::string label = Loc::str("lore_books." + entry->flagRequired + ".header", entry->fallbackLabel);
                shelfDesc += "  * " + label + "\n";
            }
            for (const auto& alias : { "bokhylle", "hylle", "stålhylle", "bookshelf", "shelf", "steel shelf" }) {
                if (currentRoom->scenery.count(alias)) {
                    currentRoom->scenery[alias] = shelfDesc;
                }
            }
        }

        if (unlocked.empty()) {
            std::cout << ui::GRAY
                      << Loc::str("ui.pc.lore.empty",
                          "  (Arkivet er tomt. Finn bøker og dokumenter i bygget for å lagre dem her.)")
                      << "\n" << ui::RESET;
        } else {
            for (size_t i = 0; i < unlocked.size(); ++i) {
                std::string label = Loc::str("lore_books." + unlocked[i]->flagRequired + ".header", unlocked[i]->fallbackLabel);
                std::cout << "  [" << (i + 1) << "] " << label << "\n";
            }
        }
        std::cout << "  [0] " << Loc::str("ui.pc.back", "Tilbake") << "\n> ";

        std::string input;
        if (!term::readLine(input)) return;
        input = trimCopy(input);
        std::string lower = toLowerNorwegian(input);
        if (input == "0" || lower == "tilbake" || lower == "back") return;

        try {
            size_t idx = std::stoul(input);
            if (idx >= 1 && idx <= unlocked.size()) {
                std::cout << "\n";
                readLoreBook(unlocked[idx - 1]->itemId, p);
                waitForEnter();
            }
        } catch (...) {
            std::cout << ui::RED << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << "\n" << ui::RESET;
        }
    }
}

void handleTrophiesAndStats(const player& p) {
    auto resolveMonsterLabel = [](const std::string& raw) -> std::string {
        std::string slug = makeSlug(raw);
        if (const auto* n = Loc::raw("monsters." + slug + ".name")) {
            if (n->is_string() && !n->get<std::string>().empty()) {
                return n->get<std::string>();
            }
        }
        return raw;
    };

    std::set<std::string> uniqueSeen;
    for (const auto& m : p.seenMonsters) uniqueSeen.insert(resolveMonsterLabel(m));

    std::set<std::string> uniqueDefeated;
    for (const auto& m : p.defeatedMonsters) uniqueDefeated.insert(resolveMonsterLabel(m));

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << Loc::str("ui.pc.stats.header", "=== KARRIEREOVERSIKT & TROFEER ===")
              << ui::RESET << "\n";
    std::cout << "  " << Loc::fmt("ui.pc.stats.employee", "Ansatt:          {name} (Nivå {lvl})",
        { {"name", p.name}, {"lvl", std::to_string(p.playerLvl)} }) << "\n";
    std::cout << "  " << Loc::fmt("ui.pc.stats.bandwidth", "Båndbredde:      {bw}",
        { {"bw", formatDataCurrency(p.dataBalanceKB)} }) << "\n";
    std::cout << "  " << Loc::fmt("ui.pc.stats.anomalies", "Anomalier sett:  {seen} (Beseiret: {defeated})",
        { {"seen", std::to_string(uniqueSeen.size())}, {"defeated", std::to_string(uniqueDefeated.size())} }) << "\n";
    std::cout << "  " << Loc::fmt("ui.pc.stats.spells", "Kjente formler:  {count}",
        { {"count", std::to_string(p.knownSpells.size())} }) << "\n";
    long long eggCount = std::count_if(p.flags.begin(), p.flags.end(), [](const std::string& f) {
        return f.rfind("egg_", 0) == 0;
    });
    std::cout << "  " << Loc::fmt("ui.pc.stats.eggs", "Easter Eggs:     {count} oppdaget",
        { {"count", std::to_string(eggCount)} }) << "\n\n";

    std::cout << ui::YELLOW << Loc::str("ui.pc.stats.shelf_title", "[Troféhylle på skrivebordet]") << "\n" << ui::RESET;
    if (uniqueDefeated.empty()) {
        std::cout << ui::GRAY
                  << Loc::str("ui.pc.stats.no_trophies", "  Ingen trofeer ennå. Beseire unike bosser for å samle minner!")
                  << "\n" << ui::RESET;
    } else {
        for (const auto& name : uniqueDefeated) {
            std::cout << "  * " << Loc::fmt("ui.pc.stats.plaque", "Minneplakett: {name}", { {"name", name} }) << "\n";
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
                std::cout << "  " << std::setw(12) << sz << "   " << name << ui::GRAY << "  [JIRA: Unprocessed]" << ui::RESET << "\n";
            }
        }
    }
    std::cout << "\n     " << fileCount << " File(s)    " << totalBytes << " bytes\n"
              << "     " << dirCount << " Dir(s)     640 KB free (Should be enough for anybody)\n\n";
    waitForEnter();
}

bool handleUsbPort(player& p, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory) {
    const std::string backupUsbId   = "item_usb_prod_backup_2019";
    const std::string killerUsbId   = "item_usb_stick_do_not_touch";
    const std::string floppyDriveId = "item_usb_floppy_drive";
    const std::string floppyDiskId  = "item_floppy_disk";

    auto findById = [&](const std::string& targetId) {
        return std::find_if(inventory.begin(), inventory.end(), [&](const auto& it) {
            return it && getItemId(*it) == targetId;
        });
    };

    auto itBackup = findById(backupUsbId);
    auto itKiller = findById(killerUsbId);
    auto itDrive  = findById(floppyDriveId);
    auto itDisk   = findById(floppyDiskId);

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << Loc::str("ui.pc.usb.header", "=== USB-PORT (FRONT) ===")
              << ui::RESET << "\n";

    if (itBackup == inventory.end() && itKiller == inventory.end() && itDrive == inventory.end()) {
        std::cout << ui::GRAY
                  << Loc::str("ui.pc.usb.none", "Du har ingen USB-minnepinner i sekken å koble til.")
                  << "\n" << ui::RESET;
        waitForEnter();
        return false;
    }

    if (itBackup != inventory.end()) {
        std::cout << "  [1] " << Loc::fmt("ui.pc.usb.plug_in", "Plugg inn: {item}", { {"item", (*itBackup)->name} }) << "\n";
    }
    if (itKiller != inventory.end()) {
        std::cout << "  [2] " << Loc::fmt("ui.pc.usb.plug_in", "Plugg inn: {item}", { {"item", (*itKiller)->name} }) << "\n";
    }
    if (itDrive != inventory.end()) {
        std::string diskStatus = (itDisk != inventory.end())
            ? Loc::fmt("ui.pc.usb.read_disk", " - Les '{item}'", { {"item", (*itDisk)->name} })
            : Loc::str("ui.pc.usb.no_disk", " - [Ingen diskett i sekken]");
        std::cout << "  [3] " << Loc::str("ui.pc.usb.drive_a", "Stasjon A:\\ (USB-diskettstasjon)") << diskStatus << "\n";
    }
    std::cout << "  [0] " << Loc::str("ui.commands.cancel", "Avbryt") << "\n> ";

    std::string choice;
    if (!term::readLine(choice)) return false;
    choice = trimCopy(choice);

    if (choice == "1" && itBackup != inventory.end()) {
        std::cout << "\n" << Loc::str("ui.pc.usb.opening_backup",
            "BIIP-BOOP! Åpner 'README_FØR_DU_GÅR_I_PROD.txt'...") << "\n\n";
        readLoreBook(backupUsbId, p);
        waitForEnter();
        return false;
    }
    if (choice == "2" && itKiller != inventory.end()) {
        std::cout << ui::RED << ui::BOLD << "\n*BZZZT-KRAAAK!!*" << ui::RESET << "\n";
        printWrapped(Loc::str("ui.pc.usb.killer_desc",
            "Du ignorerer advarselen og dytter den mistenkelig varme minnepinnen inn i USB-porten! "
            "Kondensatorene utløser en høyspent puls rett inn i hovedkortet. Skjermen din går i svart med et smell!"));
        p.pcFriedTicks = 15;
        p.flags.erase("pc_unlocked");
        p.playerHP = std::max(1, p.playerHP - 3);
        std::cout << ui::RED
                  << Loc::str("ui.pc.usb.killer_shock",
                      "[ELEKTRISK STØT] Du tar 3 skade (-3 HP). PC-en er ute av drift i 15 runder!")
                  << "\n" << ui::RESET;
        inventory.erase(itKiller);
        triggerEasterEgg(p, "usb_killer_pc");
        monsterManual manual;
        currentRoom->occupant = manual.getMonsterBlueprint(1, "Kernel Panic");
        std::cout << ui::YELLOW << "\n"
                  << Loc::fmt("ui.pc.usb.killer_spawn",
                      "Ut av den rykende USB-porten siver en knitrende {monster}!",
                      { {"monster", currentRoom->occupant->name} })
                  << "\n" << ui::RESET;
        return true;
    }
    if (choice == "3" && itDrive != inventory.end()) {
        if (itDisk == inventory.end()) {
            waitForEnter(Loc::str("ui.pc.usb.drive_not_ready",
                "\nDrive A: is not ready. Sett inn en 3.5\" diskett først! Trykk ENTER..."));
            return false;
        }
        std::cout << "\n" << Loc::str("ui.pc.usb.reading_floppy",
            "KRRRR-TIKK-TIKK-TIKK! Diskettstasjonen leser sektorer fra 1999...") << "\n\n";
        readLoreBook(floppyDiskId, p);
        waitForEnter();
        return false;
    }
    return false;
}

char getNonBlockingKey() {
#ifdef USE_RAYLIB_GUI
    return term::pollKey();
#elif defined(_WIN32)
    if (_kbhit()) return static_cast<char>(_getch());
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
    int y;
    int width;      // 1 for bugs/coffee/spikes, 3..6 for platforms
    char symbol;    // 'B' = Bug, 'C' = Coffee, '#' = Firewall Spike, '=' = Platform
    bool isEnemy;
    bool isPlatform;
    bool isHazard;
};

void printRunnerScoreboard(const player& p, int currentScore, int personalBest) {
    struct ScoreEntry {
        std::string name;
        int score;
        std::string comment;
        bool isPlayer;
    };
    int bestToDisplay = std::max(currentScore, personalBest);
    std::vector<ScoreEntry> board = {
        { "Per (Ops)",         1337, Loc::str("ui.pc.runner.c_per", "Mens han egentlig skulle patche PROD"), false },
        { "Firewall Guru",      950, Loc::str("ui.pc.runner.c_guru", "Spilt med én hånd og hvit Monster"), false },
        { "Trond (Scrum)",      620, Loc::str("ui.pc.runner.c_trond", "Under 'The Endless Standup'"), false },
        { "Sindre (U2)",        410, Loc::str("ui.pc.runner.c_sindre", "Funnet på en diskett fra 1999"), false },
        { "Arch-Facilitator",   180, Loc::str("ui.pc.runner.c_arch", "Avbrutt av obligatorisk synergi-møte"), false },
        { p.name,     bestToDisplay, Loc::str("ui.pc.runner.c_you", "Din personlige rekord"), true }
    };
    std::sort(board.begin(), board.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.isPlayer && !b.isPlayer;
    });
    std::cout << "\n" << ui::CYAN << ui::BOLD
              << Loc::str("ui.pc.runner.scoreboard", "=== LOKAL HIGH-SCORE (KONTORET) ===")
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
                  << (entry.isPlayer ? std::string(ui::YELLOW) + Loc::str("ui.pc.runner.you_tag", " <-- DEG") : "")
                  << ui::RESET << "\n";
    }
}

void playDeadlineRunner(player& p) {
    const int WIDTH = 56;
    const int HEIGHT = 8;
    const int PLAYER_X = 6;
    float playerY = 0.0f;
    float velY = 0.0f;
    const float GRAVITY = -0.35f;
    const float JUMP_FORCE = 1.25f;
    int score = 0;
    int highScore = 0;

    for (const auto& f : p.flags) {
        if (f.rfind("runner_hi_", 0) == 0) {
            try { highScore = std::max(highScore, std::stoi(f.substr(10))); } catch (...) {}
        }
    }

        std::vector<RunnerEntity> entities;
    int spawnCooldown = 10;
    int platformCooldown = 14;
    int jumpsRemaining = 2;
    bool gameOver = false;
    while (getNonBlockingKey() != 0) {}
    term::clear();
    term::setQuickActions({ "SPACE", "Q" });
    bool firstFrame = true;
#ifndef USE_RAYLIB_GUI
    std::cout << "\033[?25l";
#endif

    auto getSupportHeight = [&](int x, float prevY, float nextY) -> float {
        float support = 0.0f;
        for (const auto& e : entities) {
            if (!e.isPlatform) continue;
            if (x >= e.x && x < e.x + e.width) {
                float platTop = static_cast<float>(e.y);
                if (prevY >= platTop - 0.1f && nextY <= platTop + 0.15f) {
                    support = std::max(support, platTop);
                }
            }
        }
        return support;
    };

    while (!gameOver) {
        char key = getNonBlockingKey();
        if (key == 'q' || key == 'Q' || key == 27) break;

        // Check if currently standing on ground or a platform
        bool grounded = (playerY <= 0.01f);
        if (!grounded) {
            for (const auto& e : entities) {
                if (e.isPlatform && PLAYER_X >= e.x && PLAYER_X < e.x + e.width &&
                    std::abs(playerY - static_cast<float>(e.y)) <= 0.15f) {
                    grounded = true;
                    break;
                }
            }
        }
        if (grounded) {
            jumpsRemaining = 2;
        }

        if ((key == ' ' || key == 'w' || key == 'W') && jumpsRemaining > 0) {
            velY = (jumpsRemaining == 2) ? JUMP_FORCE : (JUMP_FORCE * 0.85f);
            jumpsRemaining--;
        }

        float prevY = playerY;
        playerY += velY;
        if (velY <= 0.0f) {
            float floorY = getSupportHeight(PLAYER_X, prevY, playerY);
            if (playerY <= floorY) {
                playerY = floorY;
                velY = 0.0f;
                jumpsRemaining = 2;
            } else {
                velY += GRAVITY;
            }
        } else {
            velY += GRAVITY;
        }
        if (playerY > static_cast<float>(HEIGHT - 1)) {
            playerY = static_cast<float>(HEIGHT - 1);
            if (velY > 0.0f) velY = 0.0f;
        }
        int py = static_cast<int>(playerY + 0.5f);

        // Procedural platforms (y = 2 lower tier, y = 4 upper tier)
        if (--platformCooldown <= 0) {
            int platLen = static_cast<int>(rollRange(5, 8));
            int platY = (rollRange(1, 100) <= 60) ? 2 : 4;
            entities.push_back({ WIDTH - 1, platY, platLen, '=', false, true, false });
            if (rollRange(1, 100) <= 60) {
                entities.push_back({ WIDTH - 1 + (platLen / 2), platY + 1, 1, 'C', false, false, false });
            }
            platformCooldown = static_cast<int>(rollRange(13, 22));
        }

        // Ground enemies, firewall obstacles, and pickups
        if (--spawnCooldown <= 0) {
            int roll = rollRange(1, 100);
            if (roll <= 42) {
                entities.push_back({ WIDTH - 2, 0, 1, 'B', true, false, false });
            } else if (roll <= 72) {
                entities.push_back({ WIDTH - 2, 0, 1, '#', false, false, true });
            } else {
                int spawnY = static_cast<int>(rollRange(0, 1));
                entities.push_back({ WIDTH - 2, spawnY, 1, 'C', false, false, false });
            }
            int minGap = std::max(10, 18 - (score / 150));
            spawnCooldown = static_cast<int>(rollRange(minGap, minGap + 8));
        }

        for (size_t i = 0; i < entities.size(); ) {
            entities[i].x--;
            if (!entities[i].isPlatform && entities[i].x == PLAYER_X && entities[i].y == py) {
                if (entities[i].isHazard) {
                    gameOver = true;
                } else if (!entities[i].isEnemy) {
                    score += 50;
                    entities.erase(entities.begin() + i);
                    continue;
                } else if (velY < 0.0f) {
                    score += 100;
                    velY = JUMP_FORCE * 0.8f;
                    jumpsRemaining = 1;
                    entities.erase(entities.begin() + i);
                    continue;
                } else {
                    gameOver = true;
                }
            }
            if (entities[i].x + entities[i].width <= 0) entities.erase(entities.begin() + i);
            else ++i;
        }
        score += 1;

        std::string frame;
#ifndef USE_RAYLIB_GUI
        frame += "\033[H";
#endif
        frame += ui::CYAN + std::string(ui::BOLD) + "=== MIMIR OFFLINE RUNNER v2.0 (NO INTERNET) ===\n" + ui::RESET;
        frame += Loc::fmt("ui.pc.runner.hud", "Poeng: {score}   Rekord: {best}   [SPACE/W] Hopp  [Q] Avslutt",
            { {"score", std::string(ui::YELLOW) + std::to_string(score) + ui::RESET},
              {"best", std::to_string(std::max(score, highScore))} }) + "\n\n";

        for (int row = HEIGHT - 1; row >= 0; --row) {
            std::string line(WIDTH, ' ');
            for (const auto& e : entities) {
                if (e.y != row) continue;
                for (int dx = 0; dx < e.width; ++dx) {
                    int gx = e.x + dx;
                    if (gx >= 0 && gx < WIDTH) line[gx] = e.symbol;
                }
            }
            if (row == py) line[PLAYER_X] = '@';

            frame += " |";
            for (char c : line) {
                if (c == '@') frame += std::string(ui::GREEN) + ui::BOLD + "@" + ui::RESET;
                else if (c == 'B') frame += std::string(ui::RED) + "B" + ui::RESET;
                else if (c == '#') frame += std::string(ui::MAGENTA) + ui::BOLD + "#" + ui::RESET;
                else if (c == '=') frame += std::string(ui::CYAN) + "=" + ui::RESET;
                else if (c == 'C') frame += std::string(ui::YELLOW) + "C" + ui::RESET;
                else frame += c;
            }
            frame += "|\n";
        }
        frame += " +" + std::string(WIDTH, '=') + "+\n";
        frame += std::string(ui::GRAY) + Loc::str("ui.pc.runner.legend",
            "  @ = Deg   B = Bug (Hopp på!)   # = Brannmur (Hopp over!)   = = Plattform   C = Kaffe (+50p)") + ui::RESET;

        if (firstFrame) {
            term::print(frame);
            firstFrame = false;
        } else {
            term::overwriteTail(13, frame);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(55));
    }
#ifndef USE_RAYLIB_GUI
    std::cout << "\033[?25h";
#endif

    std::cout << "\n" << ui::RED << ui::BOLD << "=== SEGMENTATION FAULT // GAME OVER ===" << ui::RESET << "\n";
    std::cout << "  " << Loc::fmt("ui.pc.runner.round_score", "Din poengsum denne runden: {score} poeng",
        { {"score", std::string(ui::YELLOW) + std::to_string(score) + ui::RESET} }) << "\n";
    if (score > highScore) {
        std::cout << ui::GREEN << "  " << Loc::str("ui.pc.runner.new_record", "NY PERSONLIG REKORD!") << "\n" << ui::RESET;
        for (auto it = p.flags.begin(); it != p.flags.end(); ) {
            if (it->rfind("runner_hi_", 0) == 0) it = p.flags.erase(it);
            else ++it;
        }
        highScore = score;
        p.setFlag("runner_hi_" + std::to_string(highScore));
    }

    printRunnerScoreboard(p, score, highScore);
    if (highScore >= 500)  p.setFlag("runner_500_pts");
    if (highScore > 1337)  p.setFlag("runner_beat_per");

    long long bwEarned = score / 10;
    if (bwEarned > 0) {
        p.dataBalanceKB += bwEarned;
        std::cout << ui::GRAY << "  " << Loc::fmt("ui.pc.runner.mined_bw",
            "(Du minet {bw} båndbredde mens du spilte!)",
            { {"bw", formatDataCurrency(bwEarned)} }) << "\n" << ui::RESET;
    }
    while (getNonBlockingKey() != 0) {}
    term::setQuickActions(Loc::currentLanguage() == Language::English
        ? std::vector<std::string>{ "look", "inv", "stats", "help" }
        : std::vector<std::string>{ "se", "sekk", "status", "hjelp" });
    waitForEnter(Loc::str("ui.pc.runner.back_desktop", "\nTrykk ENTER for å gå tilbake til skrivebordet..."));
}

void handleTimeTrackingApp(player& p) {
    while (true) {
        int closedTickets = 0;
        for (const auto& t : getJiraTickets()) {
            if (p.hasFlag("closed_" + t.key)) closedTickets++;
        }
        int totalMilestones = static_cast<int>(p.defeatedMonsters.size()) + (closedTickets * 2);
        int claimedMilestones = 0;
        for (const auto& f : p.flags) {
            if (f.rfind("time_claimed_", 0) == 0) {
                try { claimedMilestones = std::max(claimedMilestones, std::stoi(f.substr(13))); } catch (...) {}
            }
        }
        int unbilledUnits = std::max(0, totalMilestones - claimedMilestones);

        std::cout << "\n" << ui::CYAN << ui::BOLD
                  << Loc::str("ui.pc.time.header", "=== VISMA / SAP TIMEFØRING v9.1 ===")
                  << ui::RESET << "\n";
        std::cout << "  " << Loc::fmt("ui.pc.time.employee", "Ansatt:              {name}", { {"name", p.name} }) << "\n";
        std::cout << "  " << Loc::fmt("ui.pc.time.balance", "Saldo:               {bw}", { {"bw", formatDataCurrency(p.dataBalanceKB)} }) << "\n";
        std::cout << "  " << Loc::fmt("ui.pc.time.unbilled", "Ufakturerte enheter: {units} timer",
            { {"units", std::string(ui::YELLOW) + std::to_string(unbilledUnits) + ui::RESET} })
                  << ui::GRAY << Loc::str("ui.pc.time.unbilled_hint", " (Beseirede anomalier + lukkede Jira-tickets)")
                  << "\n\n" << ui::RESET;

        std::cout << "  [1] " << Loc::str("ui.pc.time.opt1", "Før fakturerbare timer (Kode: PRJ-1337 - Kritisk Feilretting)") << "\n";
        std::cout << "  [2] " << Loc::str("ui.pc.time.opt2", "Før interntid / kaffepause (Kode: INT-000 - Uproduktiv Tid)") << "\n";
        std::cout << "  [3] " << Loc::str("ui.pc.time.opt3", "Skriv inn manuell prosjektkode") << "\n";
        std::cout << "  [0] " << Loc::str("ui.pc.back_desktop", "Tilbake til skrivebord") << "\n> ";

        std::string input;
        if (!term::readLine(input)) return;
        input = trimCopy(input);
        std::string lower = toLowerNorwegian(input);
        if (input == "0" || lower == "tilbake" || lower == "back") return;

        if (input == "1") {
            if (p.hasFlag("left_pc_unlocked") && !p.hasFlag("secops_training_completed")) {
                std::cout << ui::RED << "\n" << Loc::str("ui.pc.time.secops_blocked",
                    "[SAP-FEIL] Utbetaling sperret av SecOps! Fullfør obligatorisk e-læringskurs [8] på skrivebordet først.")
                          << "\n" << ui::RESET;
                waitForEnter();
                continue;
            }
            if (unbilledUnits <= 0) {
                std::cout << ui::RED << "\n" << Loc::str("ui.pc.time.no_units",
                    "[SAP-FEIL] Du har ingen nye utførte oppgaver å føre timer på! Beseire flere anomalier eller lukk Jira-tickets først.")
                          << "\n" << ui::RESET;
            } else {
                long long payout = static_cast<long long>(unbilledUnits) * 250;
                p.dataBalanceKB += payout;
                for (auto it = p.flags.begin(); it != p.flags.end(); ) {
                    if (it->rfind("time_claimed_", 0) == 0) it = p.flags.erase(it);
                    else ++it;
                }
                p.setFlag("time_claimed_" + std::to_string(totalMilestones));
                std::cout << ui::GREEN << "\n" << Loc::fmt("ui.pc.time.approved",
                    "[GODKJENT] Du førte {units} timer på PRJ-1337! Utbetalt: +{payout}.",
                    { {"units", std::to_string(unbilledUnits)}, {"payout", formatDataCurrency(payout)} })
                          << "\n" << ui::RESET;
                p.gainXp(unbilledUnits * 5);
            }
            waitForEnter();
        }
        else if (input == "2") {
            std::cout << ui::YELLOW << "\n" << Loc::str("ui.pc.time.internal_warn",
                "[ADVARSEL] Interntid gir 0 kB i utbetaling, og Controlling har sendt deg en e-post.")
                      << "\n" << ui::RESET;
            p.setFlag("time_audit_warning");
            waitForEnter();
        }
        else if (input == "3") {
            std::cout << "\n" << Loc::str("ui.pc.time.code_prompt", "Skriv inn prosjektkode (f.eks. PRJ-XXX): > ");
            std::string code;
            if (!term::readLine(code)) return;
            code = toUpperNorwegian(trimCopy(code));
            if (code == "PRJ-404") {
                if (p.hasFlag("claimed_prj_404")) {
                    std::cout << ui::GRAY << "\n" << Loc::str("ui.pc.time.prj404_empty",
                        "[SAP] Budsjettet på PRJ-404 er allerede tømt.") << "\n" << ui::RESET;
                } else {
                    p.setFlag("claimed_prj_404");
                    p.dataBalanceKB += 1500;
                    std::cout << ui::GREEN << "\n" << Loc::str("ui.pc.time.prj404_jackpot",
                        "[JACKPOT] Skjult restbudsjett fra 2018 funnet på PRJ-404! Du får overført +1 500 kB og +25 XP!")
                              << "\n" << ui::RESET;
                    p.gainXp(25);
                }
            } else {
                p.setFlag("time_audit_warning");
                std::cout << ui::RED << "\n" << Loc::fmt("ui.pc.time.code_rejected",
                    "[AVVIST] Prosjektkode '{code}' finnes ikke i SAP. Avvik er rapportert til Controlling.",
                    { {"code", code} }) << "\n" << ui::RESET;
            }
            waitForEnter();
        }
    }
}

} // namespace

void handleJiraApp(player& p, const std::vector<std::shared_ptr<item>>& inventory) {
    while (true) {
        std::cout << "\n" << ui::CYAN << ui::BOLD
                  << Loc::str("ui.pc.jira.header", "=== JIRA BOARD // SPRINT 42 (DIN KØ) ===")
                  << ui::RESET << "\n";
        std::cout << ui::GRAY
                  << Loc::str("ui.pc.jira.subtitle", "Velg en ticket for å se detaljer eller markere som DONE.")
                  << "\n\n" << ui::RESET;

        const auto& tickets = getJiraTickets();
        for (size_t i = 0; i < tickets.size(); ++i) {
            const auto& t = tickets[i];
            bool closed = p.hasFlag("closed_" + t.key);
            std::string title = Loc::str("jira_tickets." + t.key + ".title", t.title);
            std::cout << "  [" << (i + 1) << "] "
                      << (closed ? ui::GREEN : ui::YELLOW)
                      << (closed ? "[DONE]        " : "[IN PROGRESS] ")
                      << ui::BOLD << t.key << ui::RESET << " - " << title << "\n";
        }
        std::cout << "  [0] " << Loc::str("ui.pc.back", "Tilbake") << "\n> ";

        std::string input;
        if (!term::readLine(input)) return;
        input = trimCopy(input);
        std::string lower = toLowerNorwegian(input);
        if (input == "0" || lower == "tilbake" || lower == "back") return;

        try {
            size_t idx = std::stoul(input);
            if (idx >= 1 && idx <= tickets.size()) {
                const auto& t = tickets[idx - 1];
                std::string title = Loc::str("jira_tickets." + t.key + ".title", t.title);
                std::string desc  = Loc::str("jira_tickets." + t.key + ".description", t.description);

                std::cout << "\n" << ui::YELLOW << ui::BOLD << t.key << ": " << title << ui::RESET << "\n";
                printWrapped(desc);

                if (p.hasFlag("closed_" + t.key)) {
                    std::cout << ui::GREEN << "\n" << Loc::str("ui.pc.jira.already_closed",
                        "Status: Allerede lukket og godkjent av produkteier!") << "\n" << ui::RESET;
                } else {
                    bool flagOk = t.requiredFlag.empty() || p.hasFlag(t.requiredFlag);
                    bool itemOk = t.requiredItemId.empty() || hasItemWithId(inventory, t.requiredItemId);
                    bool monsterOk = isMonsterDefeated(p, t.requiredDefeatedMonster);

                    if (flagOk && itemOk && monsterOk) {
                        std::cout << "\n" << ui::GREEN << Loc::str("ui.pc.jira.ready_prompt",
                            "[KLAR FOR LEVERING] Du har oppfylt akseptansekriteriene!\nVil du flytte ticketen til DONE nå? (j/n): > ")
                                  << ui::RESET;
                        std::string confirm;
                        term::readLine(confirm);
                        std::string ans = toLowerNorwegian(trimCopy(confirm));
                        if (ans == "j" || ans == "ja" || ans == "y" || ans == "yes") {
                            p.setFlag("closed_" + t.key);
                            p.dataBalanceKB += t.kbReward;
                            std::cout << ui::GREEN << "\n" << Loc::fmt("ui.pc.jira.closed_msg",
                                "DING! {key} er flyttet til DONE! (+{xp} XP, +{bw})",
                                { {"key", t.key}, {"xp", std::to_string(t.xpReward)}, {"bw", formatDataCurrency(t.kbReward)} })
                                      << "\n" << ui::RESET;
                            p.gainXp(t.xpReward);
                        }
                    } else {
                        std::cout << "\n" << ui::RED << Loc::str("ui.pc.jira.blocked",
                            "[BLOKKERT] Akseptansekriteriene er ikke oppfylt ennå.") << "\n" << ui::RESET;
                    }
                }
                waitForEnter();
            }
        } catch (...) {
            std::cout << ui::RED << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << "\n" << ui::RESET;
        }
    }
}

void openPlayerTerminal(player& p, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory) {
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

        if (cmd == "0" || cmd == "exit" || cmd == "quit" || cmd == "logg ut" || cmd == "logout" || cmd == "avslutt") {
            p.setFlag("left_pc_unlocked");
            std::cout << Loc::str("ui.pc.logged_out",
                "Du reiser deg og går fra arbeidsstasjonen – uten å trykke Win+L.") << "\n";
            return;
        }
        if (cmd == "win+l" || cmd == "win + l" || cmd == "lås" || cmd == "lås skjerm" || cmd == "lock" || cmd == "lock screen") {
            p.flags.erase("pc_unlocked");
            std::cout << ui::GREEN << "\n" << Loc::str("ui.pc.locked_properly",
                "*KLIKK!* Du trykker Win+L og låser arbeidsstasjonen før du reiser deg fra stolen.")
                      << "\n" << ui::RESET;

            if (!p.hasFlag("good_opsec_lock")) {
                p.setFlag("good_opsec_lock");
                std::cout << ui::CYAN << Loc::str("ui.pc.secops_kudos",
                    "[SECOPS]: 'Eksemplarisk sikkerhetshygiene! Endelig en ansatt som har lest personalhåndboken.'")
                          << "\n" << ui::RESET;
                p.gainXp(15);
            }
            return;
        }
        else if (cmd == "1" || cmd == "mail" || cmd == "epost" || cmd == "innboks" || cmd == "inbox") {
            handleMailApp(p);
        }
        else if (cmd == "2" || cmd == "lore" || cmd == "arkiv" || cmd == "archive" || cmd == "bøker" || cmd == "books") {
            handleLoreArchive(p, currentRoom, inventory);
        }
        else if (cmd == "3" || cmd == "trofeer" || cmd == "trophies" || cmd == "stats" || cmd == "status") {
            handleTrophiesAndStats(p);
        }
        else if (cmd == "4" || cmd == "jira" || cmd == "tickets") {
            handleJiraApp(p, inventory);
        }
        else if (cmd == "5" || cmd == "usb" || cmd == "minnepinne") {
            if (handleUsbPort(p, currentRoom, inventory)) return;
        }
        else if (cmd == "6" || cmd == "timer" || cmd == "timeføring" || cmd == "time" || cmd == "timesheet") {
            handleTimeTrackingApp(p);
        }
        else if (cmd == "7" || cmd == "spill" || cmd == "game" || cmd == "dino" || cmd == "runner") {
            playDeadlineRunner(p);
        }
        else if (cmd == "8" || cmd == "kurs" || cmd == "elæring" || cmd == "secops" || cmd == "training" || cmd == "course") {
            if (p.hasFlag("left_pc_unlocked") && !p.hasFlag("secops_training_completed")) {
                handleSecopsTrainingApp(p);
            } else {
                std::cout << "\n" << Loc::str("ui.pc.training.none_pending",
                    "Du har ingen utestående e-læringskurs hos SecOps akkurat nå.") << "\n";
                waitForEnter();
            }
        }
        else if (cmd == "dir" || cmd == "dir /w" || cmd == "dir /p" || cmd == "ls" || cmd == "ls -la") {
            handleLocalDisk(p);
        }
        else if (cmd == "ver") {
            std::cout << "\nMIMIR-OS [Version 4.2.1999]\n(c) Copyright 1999-2026 Odd & Per Drift AS.\n";
            waitForEnter();
        }
        else if (cmd == "whoami") {
            std::cout << "\nBEDRIFTEN\\" << toLowerNorwegian(p.name) << " (Rettigheter: Ikke i sudoers)\n";
            waitForEnter();
        }
        else if (cmd == "ipconfig" || cmd == "ifconfig") {
            std::cout << "\nEthernet adapter Local Area Connection:\n"
                      << "   IPv4 Address. . . . . . . . . . . : 127.0.0.1\n"
                      << "   Default Gateway . . . . . . . . . : [UNAVAILABLE - DNS ERROR]\n";
            waitForEnter();
        }
        else if (cmd == "format c:" || cmd == "del ." || cmd == "rd /s /q c:\\") {
            std::cout << ui::RED << "\n" << Loc::fmt("ui.pc.format_blocked",
                "[MIMIR]: 'Godt forsøk, {name}. HR er varslet.'", { {"name", p.name} }) << "\n" << ui::RESET;
            waitForEnter();
        }
        else if (cmd == "cd.." || cmd == "cd .." || cmd == "cd \\") {
            std::cout << "\n" << Loc::str("ui.pc.access_denied",
                "Tilgang nektet. Du er låst fast i din egen brukermappe.") << "\n";
            waitForEnter();
        }
        else if (cmd == "hjelp" || cmd == "help" || cmd == "?") {
            std::cout << Loc::str("ui.pc.help_line",
                "Tilgjengelige kommandoer: 1/mail, 2/lore, 3/trofeer, 4/jira, 5/usb, 6/timer, 7/spill, 0/logg ut (Tips: SecOps anbefaler win+l)") << "\n";
            waitForEnter();
        }

        else {
            std::cout << Loc::fmt("ui.pc.unknown_cmd",
                "'{cmd}' gjenkjennes ikke som en intern eller ekstern kommando. ", { {"cmd", raw} });
            waitForEnter();
        }
    }
}
