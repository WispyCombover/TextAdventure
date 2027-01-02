#include "RoomBlueprint.h"
#include "NPC.h"
#include "Item.h"
#include "Localization.h"
#include "Utils.h"
#include <random>
#include <algorithm>

// TO-DO:
// --------------------
// Gå over NPCer, dialog, kontinuitet, sammenheng, selvmotsigelser...

struct VendingProduct {
    std::string locKey;
    std::string itemId;
    std::vector<std::string> extraAliases;
    long long costKB;
    std::string defaultBuyText;
};

void restockVendingMachines(Room* room) {
    if (!room || room->id != "midtre_korridor_f2") return;

    static const std::vector<VendingProduct> leftPool = {
        { "red_monster",   "rød monster",         {"rød", "red", "red monster"},             75,  "Venstre automat brummer, og en iskald boks Rød Monster dunker ned i luken." },
        { "white_monster", "hvit monster",        {"hvit", "white", "white monster"},        50,  "En boks Hvit Monster ruller ut. Ren produktivitet på boks." },
        { "mango_loco",    "mango loco",          {"mango"},                                 75,  "Tropisk duft av kunstig mango siver ut idet boksen faller ned." },
        { "energy_bar",    "halvspist energibar", {"energibar", "bar", "energy bar"},        30,  "Spiralen slipper ned en energibar der emballasjen allerede er åpnet i den ene enden." },
        { "old_donut",     "gammel smultring",    {"smultring", "donut"},                    5,   "Det sier *klunk* – ikke *dump* – når smultringen treffer bunnen." },
        { "iced_coffee",   "iskaffe",             {"iskaffe", "kaffe", "iced coffee"},       45,  "Boksen er verken kald eller varm, men inneholder teknisk sett koffein." }
    };

    static const std::vector<VendingProduct> rightPool = {
        { "compressed_air", "boks med trykkluft",  {"trykkluft", "luft", "compressed air", "air"}, 120, "Høyre automat trekker båndbredde og leverer en fersk boks med komprimert luft." },
        { "earplugs",       "ørepropper i skum",   {"ørepropper", "propper", "earplugs"},          40,  "En liten plastpose med knallgule ørepropper faller ned. Perfekt mot mellomledere." },
        { "random_postit",  "post-it",             {"post-it", "lapp", "sticky note"},             10,  "Automaten spytter ut en gul lapp. På den står det: 'Husk å logge timer'." },
        { "zip_ties",       "kabelstrips",         {"kabelstrips", "strips", "zip ties"},          60,  "En pakke svarte strips. Nyttig for å binde fast løse ender." },
        { "antistatic",     "antistatisk armbånd", {"armbånd", "antistatisk", "wrist strap"},      95,  "Et lyseblått armbånd med krokodilleklemme ruller ut i luken." }
    };

    struct JackpotReward {
        std::string locKey;
        std::string itemId;
        std::string defaultDropText;
    };
    static const std::vector<JackpotReward> jackpotPool = {
        { "power_glove", "nintendo power glove",        "Noe tungt og grått fra 1989 dunker ned i luken: en ekte Nintendo Power Glove! It's so bad." },
        { "rgb_cable",   "gullbelagt rgb usb-c kabel",  "En flettet kabel faller ut av luken og lyser opp hele korridoren i 16,8 millioner blendende RGB-farger! Den summer svakt av 240W uhemmet gamer-kraft." },
        { "nice_page",   "løs side (nice -n -20)",      "Et gulnet, krøllete ark som har sittet kilt fast bak en pose potetgull siden 1998 daler ned i luken!" },
        { "service_log", "krøllete servicelogg",        "En oljete kvitteringsrull ruller ut av myntreturen med et fornøyd *pling*!" }
    };

    static std::mt19937 rng(std::random_device{}());

    std::vector<VendingProduct> leftSel = leftPool;
    std::shuffle(leftSel.begin(), leftSel.end(), rng);
    leftSel.resize(3);

    std::vector<VendingProduct> rightSel = rightPool;
    std::shuffle(rightSel.begin(), rightSel.end(), rng);
    rightSel.resize(2);

    std::uniform_int_distribution<size_t> jpDist(0, jackpotPool.size() - 1);
    const JackpotReward& chosenJackpot = jackpotPool[jpDist(rng)];

    const std::vector<std::string> machineNouns = {
        "vending", "maskin", "automat", "automaten", "vending maskin", "vending machine", "machine"
    };

    // --- INTERACTABLE 1: Rist / slå på automaten ---
    Interactable shakeMachine;
    shakeMachine.id = "vending_shake";
    shakeMachine.repeatable = false;
    shakeMachine.nouns = machineNouns;
    shakeMachine.alreadySolvedText = Loc::str("ui.vending.shake_already_solved",
        "Automaten står nå skjevt og blinker 'TILT – HMS-VARSEL SENDT TIL HR'. Det er ingenting mer å riste løs her.");
    shakeMachine.setsFlags = { "vending_tilt_triggered" };

    InteractSolution shakeSol;
    shakeSol.verbs = { "rist", "spark", "slå", "deng", "dytt", "velt", "bank", "shake", "kick", "hit", "bash", "push" };
    shakeSol.stat = "str";
    shakeSol.dc = 15;
    shakeSol.failDamage = 3;
    shakeSol.startText = Loc::str("ui.vending.shake_start",
        "Du tar et godt tak rundt den tunge stålautomaten og rister av all kraft (STR-sjekk: {roll} vs {dc})...");
    std::string dropText = Loc::str("ui.vending.jackpot." + chosenJackpot.locKey, chosenJackpot.defaultDropText);
    shakeSol.successText = Loc::str("ui.vending.shake_success_prefix",
        "KLANK! Automaten tipper farlig langt fremover før den smeller tilbake på plass!") + "\n" + dropText;
    shakeSol.failText = Loc::str("ui.vending.shake_fail",
        "Automaten rikker seg ikke en millimeter, men du vrir ryggen og slår kneet rett i myntinnkastet (-3 HP)!");
    shakeSol.giveItem = chosenJackpot.itemId;
    shakeMachine.solutions.push_back(shakeSol);

    // --- INTERACTABLE 2: Kjøp fra automaten ---
    Interactable buyMachine;
    buyMachine.id = "vending_machines";
    buyMachine.repeatable = true;
    buyMachine.nouns = machineNouns;
    buyMachine.noSolutionText = Loc::str("ui.vending.no_solution",
        "Automaten forstår ikke den kommandoen. Prøv 'se på automat' eller 'kjøp <nummer/vare>'.");

    std::string menuText = Loc::str("ui.vending.menu_intro",
        "To slitte automater står mot hverandre. Begge tar betalt i kB.") + "\n\n" +
        Loc::str("ui.vending.left_header", "Venstre automat (Energi & Snacks):") + "\n";
    int index = 1;
    std::string firstExampleAlias;

    auto addProduct = [&](const VendingProduct& prod) {
        std::string num = std::to_string(index++);
        item resolved = getItem(prod.itemId);
        menuText += "  " + num + ". " + resolved.name + " - " + std::to_string(prod.costKB) + " kB\n";

        InteractSolution sol;
        sol.verbs = { "kjøp " + num, "buy " + num };
        buyMachine.nouns.push_back(num);

        std::vector<std::string> allTerms = prod.extraAliases;
        allTerms.push_back(toLowerNorwegian(resolved.name));
        for (const auto& a : resolved.aliases) {
            allTerms.push_back(toLowerNorwegian(a));
        }

        if (firstExampleAlias.empty()) firstExampleAlias = toLowerNorwegian(resolved.name);
        for (const auto& term : allTerms) {
            if (term.empty()) continue;
            sol.verbs.push_back("kjøp " + term);
            sol.verbs.push_back("buy " + term);
            buyMachine.nouns.push_back(term);
        }

        sol.costKB = prod.costKB;
        sol.giveItem = prod.itemId;
        sol.successText = Loc::str("ui.vending.buy." + prod.locKey, prod.defaultBuyText);
        buyMachine.solutions.push_back(sol);
    };

    for (const auto& p : leftSel) addProduct(p);
    menuText += "\n" + Loc::str("ui.vending.right_header", "Høyre automat (Kontor & Rekvisita):") + "\n";
    for (const auto& p : rightSel) addProduct(p);
    menuText += "\n" + Loc::fmt("ui.vending.menu_footer",
        "Skriv f.eks. 'kjøp 1' eller 'kjøp {example}'.",
        {{"example", firstExampleAlias.empty() ? "1" : firstExampleAlias}});

    InteractSolution fallback;
    fallback.verbs = { "kjøp", "kjøpe", "bestill", "buy", "purchase", "order" };
    fallback.successText = Loc::str("ui.vending.specify_item",
        "Automaten blinker rødt. Spesifiser hva du vil ha (f.eks. 'kjøp 1').");
    buyMachine.solutions.push_back(fallback);

    room->interactables = { shakeMachine, buyMachine };

    for (const auto& key : machineNouns) {
        room->scenery[key] = menuText;
    }
}




const std::vector<DoorBlueprint>& getFloor2Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "stairwell_f2_door" },
        { .id = "meeting_area_f2_door" },
        { .id = "canteen_main_door" },
        { .id = "elevator_f2_door" },
        { .id = "kitchen_door" },
        { .id = "scope_creep_door" },
        { .id = "endless_standup_door" },
        { .id = "works_machine_door" },
        { .id = "nda_bunker_door" },
        { .id = "reply_all_door" },
        { .id = "synergy_cult_door", .locked = true, .keyName = "synergi" },
        { .id = "room_404_door", .locked = true, .keyName = "404" }

    };
    return doors;
}

const std::vector<RoomBlueprint>& getFloor2Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

        // Trappegang og transit
        {
            .id = "stairwell_f2",
            .name = "Trappegangen - 2. etasje",
            .description =
                "Luften i trappegangen skifter karakter her. Den kalde betonglukten fra IT-avdelingen "
                "er byttet ut med en tung eim av stekt vaffel, brent kaffe og stresset småprat. "
                "En bred glassdør mot NORD leder inn til transitkorridoren i 2. etasje. "
                "Skriv 'trapp' eller 'etasje' for å bytte etasje.",
            .discoveryXP = 5,
            .exits = {
                { "nord", "midtre_korridor_f2", "stairwell_f2_door",
                  "En bred glassdør med fettete fingermerker inn til fellesområdet." }
            },
            .scenery = {
                { {"oversikt", "skilt", "etasjer"},
                  "Etasjeoversikt:\n"
                  "  7. etasje: Styret/The Process/Mimir Core\n"
                  "  6. etasje: Ledelse\n"
                  "  5. etasje: Økonomi, Controlling & Juridisk\n"
                  "  4. etasje: HR og bedriftshelse\n"
                  "  3. etasje: Datasenter (Adgangskort nivå 5)\n"       //Denne er jeg usikker på. Føles prematurt.
                  "  2. etasje: Kantina & Møterommene (Du er her)\n"
                  "  1. etasje: IT-avdelingen\n"
                  "  U1: Postmottaket\n"
                  "  U2: Papirarkivet\n"
                  "  U3: The Legacy Basement (Ståldør-nøkkel)" }
            }
        },

        {
            .id = "midtre_korridor_f2",
            .name = "Transitkorridor - 2. etasje",
            .description =
                "Et lyst knutepunkt med slitt nålefilt på gulvet og summende lysrør. "
                "Det står en VENDING MASKIN på hver side av korridoren. "
                "Mot ØST lokker lukten av mat fra kantina, mens en tung branndør mot VEST "
                "er merket 'MØTEROMSSENTER'. Rett mot NORD ligger heisen, og trappegangen "
                "er tilbake mot SØR.",
            .discoveryXP = 5,
            .exits = {
                { "sør",  "stairwell_f2",         "stairwell_f2_door",
                  "Døren tilbake til hovedtrappen." },
                { "vest", "meeting_room_area_f2", "meeting_area_f2_door",
                  "På døren henger et skilt: 'MØTEROMSJUNGELEN – Husk å booke i Outlook "
                  "(og glem å avbestille når møtet avlyses).'" },
                { "øst",  "canteen_main",         "canteen_main_door",
                  "Dobbel glassdør inn til kantina. Du kan høre klirring av bestikk "
                  "og lavmælt kantineprat." },
                { "nord", "elevator_f2",          "elevator_f2_door",
                  "Heisdørene i børstet stål. Displayet over døren flimrer mellom '2' og 'NaN'." }
            },
            .scenery = {
                { {"oppslagstavle", "tavle", "oppslag", "lapper"},
                   "En korktavle full av utdaterte HMS-plakater, gule lapper og en halvrevet utskrift. "
                   "Noen av lappene ser nyere ut enn andre." },
                { {"vending maskin", "vending", "maskin", "automat", "automaten"},
                   "To slitte automater står mot hverandre. Den venstre summet svakt og tilbyr "
                   "energidrikker og snacks. Den høyre har en lapp: 'KUN KONTANT / BÅNDBREDDE'. "
                   "Begge tar betalt i kB." }      //kB sink. Må gjøres interaktiv.
            },
            .interactables = {
                {
                    .id = "notice_board_f2",
                    .nouns = { "oppslagstavle", "tavle", "oppslag", "lapper", "plakat" },
                    .solutions = {
                        {
                            .verbs = { "les", "studer", "ta", "riv", "fjern" },
                            .successText = "Du blar gjennom lagene av utdaterte lapper ('Husk å tømme kaffegruten', 'Savnet: Blå Tupperware') og finner et laminert HMS-rundskriv som henger på skeive."
                        }
                    },
                    .alreadySolvedText = "Tavlen er ganske ribbet nå. Bare en falmet plakat om riktig sittestilling henger igjen.",
                    .rewardItems = { "laminert hms-rundskriv" },
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"oppslagstavle", "tavle", "oppslag", "lapper"},
                        "En korktavle med færre lapper enn før. HMS-plakaten henger fortsatt skjevt." }
                    }
                },

            }
        },

        {
            .id = "elevator_f2",
            .name = "Personheis - 2. etasje",
            .description =
                "Heisen har stoppet med et rykk i 2. etasje. Knappepanelet gnistrer svakt – "
                "kun knappen for '3' lyser. En lapp over nødalarmen sier: "
                "'Ikke trykk – den ringer bare til en ubetjent telefonsvarer i India.' "
                "Du kan gå ut igjen mot SØR, eller kjøre OPP til 3. etasje.",
            .discoveryXP = 5,
            .exits = {
                { "sør", "midtre_korridor_f2", "elevator_f2_door" },
                { "dør", "midtre_korridor_f2", "elevator_f2_door" },
                { "opp", "elevator_f3",        "", "Knappen for 3. etasje blinker grønt." }
            },
            .scenery = {
                { {"nødalarm", "alarm", "knapp"},
                  "En gul alarmknapp bak et sprukket plastdeksel. Lappen over den ser nyutskrevet ut." }
            }
        },



        // Møteromsjungelen – Øst
        {
            .id = "meeting_room_area_f2",
            .name = "Møteromsjungelen - Øst",
            .description =
                "Du trår inn i en labyrint av glassvegger, matte folieringer og uendelige "
                "rekker med møterom. Dørskiltene langs veggen viser ikke vanlige romnumre, "
                "men blinkende heksadesimale minneadresser. Mot NORD ligger 'SCOPE CREEP LOUNGE', "
                "og mot SØR ligger 'THE ENDLESS STANDUP'. Mellom dørene er det et merkelig "
                "tomrom på veggen med et korrupt skilt. Korridoren fortsetter videre mot VEST, "
                "eller tilbake til transitkorridoren mot ØST.",
            .discoveryXP = 5,
            .exits = {
                { "øst",                 "midtre_korridor_f2",   "meeting_area_f2_door",
                  "Tilbake til transitkorridoren." },
                { "vest",                "meeting_corridor_west", "",
                  "Korridoren fortsetter dypere inn i møteromsjungelen, der lysrørene "
                  "flimrer illevarslende." },
                { "nord",                "scope_creep_lounge",   "scope_creep_door",
                  "Dør merket 'Scope Creep Lounge' ({ADDR}).", true },
                { "scope creep lounge",  "scope_creep_lounge",   "scope_creep_door",
                  "Dør merket 'Scope Creep Lounge' ({ADDR}).", true },
                { "sør",                 "endless_standup",      "endless_standup_door",
                  "Dør merket 'The Endless Standup' ({ADDR}).", true },
                { "the endless standup", "endless_standup",      "endless_standup_door",
                  "Dør merket 'The Endless Standup' ({ADDR}).", true },
                { .direction = "404",
                  .targetRoomId = "room_404",
                  .doorId = "room_404_door",
                  .inspectText = "En flimrende, uferdig dørkarm merket '0x00000404 (DANGLING POINTER)'.",
                  .hidden = true }
            },
            .scenery = {
                { {"skjerm", "bookingskjerm", "panel", "ipad"},
                  "En liten touchskjerm på veggen viser møteromsoversikten listet etter minneadresser. "
                  "Alle allokerte rom er booket til 2029 av 'Styringsgruppen' med tittelen 'Synk rundt synk'. "
                  "Én oppføring blinker rødt: '0x00000404 – UNALLOCATED / NOT FOUND'." },
                { {"romnummer", "romnumre", "romnumrene", "skilt", "minneadresse", "minneadresser", "404", "vegg", "tomrom"},
                  "De vanlige dørskiltene viser gyldige minneadresser i heapen, men midt mellom dem henger et "
                  "skjevt, gnistrende skilt over et tomt veggfelt på nøyaktig én dørbredde: "
                  "'0x00000404 (FREED / DANGLING POINTER)'. Gipsen bak skiltet flimrer svakt som statisk støy." },
                { {"glassvegg", "glassvegger", "foliering"},
                  "Frostet glass med prikkemønster i øyehøyde. Gjennom glipene ser du tomme "
                  "kontorstoler som står vendt mot hverandre som i en seanse." },
                { {"plante", "plastplante", "monstera"},
                  "En støvete plastplante i en selvvannende potte. Noen har likevel helt "
                  "kafferester oppi den." }
            },
            .randomMonsterLevel = 2,
            .interactables = {
                {
                    .id = "find_room_404",
                    .nouns = { "romnummer", "romnumre", "romnumrene", "skilt", "minneadresse", "minneadresser", "404", "vegg", "veggfelt", "tomrom" },
                    .solutions = {
                        {
                            .verbs = { "sjekk", "tell", "søk", "let", "bank", "trykk", "ta", "finn", "les", "studer" },
                            .successText = "Du studerer det gnistrende '0x00000404'-skiltet og banker hardt på det tomme veggfeltet under det.\n"
                                           "*BZZZT!* Gipsveggen løser seg opp i grønne rutenett-linjer, og en flimrende dørkarm "
                                           "merket '404: ROOM NOT FOUND' materialiserer seg midt på veggen!"
                        }
                    },
                    .alreadySolvedText = "Den flimrende dørkarmen til rom '404' står allerede åpen på veggen mellom møterommene.",
                    .solvedText = "Du kan nå gå inn ved å skrive '404'!",
                    .rewardXp = 20,
                    .setsFlags = { "found_room_404", "unlock_door:room_404_door" },
                    .sceneryAfter = {
                        { {"romnummer", "romnumre", "romnumrene", "skilt", "minneadresse", "minneadresser", "404", "vegg", "tomrom"},
                          "Under '0x00000404'-skiltet står nå den halvferdige inngangen til rom '404' og flimrer svakt." }
                    }
                }
            }
        },

        {
            .id = "scope_creep_lounge",
            .name = "Scope Creep Lounge",
            .description =
                "Dette rommet virker fysisk mye større på innsiden enn utenfra. "
                "Konferansebordet strekker seg så langt innover i rommet at enden "
                "forsvinner i en lett tåke. Veggene er dekket av seks lag med post-it-lapper "
                "oppå hverandre. En whiteboard på langveggen er full av strøkne diagrammer og nye bokser. "
                "Utgangen er tilbake mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "sør", "meeting_room_area_f2", "scope_creep_door" },
                { "dør", "meeting_room_area_f2", "scope_creep_door" }
            },
            .items = { "post-it-blokk" },
            .scenery = {
                { {"whiteboard", "tavle", "tegning", "innloggingsknapp"},
                "Den opprinnelige tegningen av en enkel innloggingsknapp er strøket over "
                "med rød tusj. Over står det skrevet med sirlig skrift: "
                "'KODE ER BARE TEKNISK GJELD. KUN VISJONER BESTÅR. – Sirkelen'. "
                "Nye bokser merket 'FASE 2' og 'NICE-TO-HAVE' ser ut til å ha dukket opp av seg selv." },
                { {"bord", "konferansebord", "stabel", "krav", "kravspesifikasjoner", "papirer"},
                "Under en stadig voksende stabel med urealistiske kravspesifikasjoner skimter du kanten av noe tungt og offisielt.",
                "hvitbok fra eu" },
                { {"vegg", "vegger", "post-it", "lapper", "post-its"},
                "Seks tydelige lag med post-it-lapper i alle farger. De fleste sier bare 'TBD' eller 'avklares i styringsgruppen'. "
                "Innerst i hjørnet henger en ensom, gulnet lapp med en rød strek under: "
                "'Eneste kur mot ukontrollert vekst: Si tydelig at det er utenfor scope – og hold pusten.'" }
            },
            .randomMonsterLevel = 2,
            .interactables = {
                // 1. Expanding Whiteboard
                {
                    .id = "scope_whiteboard",
                    .nouns = { "whiteboard", "tavle", "tegning", "innloggingsknapp" },
                    .solutions = {
                        {
                            .verbs = { "visk", "slett", "rens", "vask", "stryk" },
                            .stat = "str",
                            .dc = 13,
                            .failDamage = 1,
                            .startText = "Du griper en tusj og prøver å visk ut det verste av visjonene (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Du får visket bort det meste. Under det nederste laget dukker det plutselig opp tre nye bokser merket 'FASE 2', 'FASE 3' og 'NICE-TO-HAVE'.",
                            .failText = "Tusjen kneler og sprekker. Du får rød tusj over fingrene (-1 HP)."
                        },
                        {
                            .verbs = { "analyser", "forstå", "les", "studer" },
                            .stat = "int",
                            .dc = 14,
                            .startText = "Du prøver å følge logikken i diagrammet (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Du skjønner det: det finnes ingen utgangsbetingelse. Det eneste fornuftige er å ta med seg beviset.",
                            .failText = "Hjernen din begynner å legge til egne bokser. Du mister tråden."
                        },
                        {
                            .verbs = { "dekk", "klistre", "dekk over" },
                            .requiresItem = "post-it-blokk",
                            .consumesItem = true,
                            .successText = "Du tapetserer hele tavlen med friske post-its til diagrammet forsvinner. For første gang på lenge ser noen i dette bygget en blank flate."
                        }
                    },
                    .alreadySolvedText = "Tavlen er enten blank, eller den har gitt opp å utvide seg for denne gangen.",
                    .solvedText = "Noe løsner bak det nederste laget med tusj.",
                    .rewardItems = { "løs side (git stash)" },
                    .rewardText = "[FUNNET] En løs side falt ut da du taklet scope-creepet.",
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"whiteboard", "tavle", "tegning", "innloggingsknapp"},
                        "En (midlertidig) blank whiteboard. Den virker nesten truet av den plutselige mangelen på nye bokser." }
                    }
                },
            }
        },

        // Kantina
        {
            .id = "canteen_main",
            .name = "Kantina - Spisesonen",
            .description = "Et stort, lyst lokale med langbord i bjørkefiner og akustikkplater i taket som gjør et tappert forsøk på å dempe støyen. Buffeten står halvtom etter lunsjrushet, og en enslig mikrobølgeovn står i hjørnet med ubestemmelige sprutmerker på innsiden. Mot ØST ligger inngangen til kjøkkenet, mens transitkorridoren er tilbake mot VEST.",
            .discoveryXP = 10,
            .exits = {
                { "vest", "midtre_korridor_f2", "canteen_main_door", "Døren tilbake til transitkorridoren." },
                { "øst",  "canteen_kitchen",    "kitchen_door",      "En svingdør i rustfritt stål med et lite koøye. På døren henger et skilt: 'KUN FOR KJØKKENPERSONELL (og folk som skal hente mer kaffe)'." }
            },
            .scenery = {
                { {"langbord", "bord", "matboks"}, 
                  "Langbord i bjørkefiner med tørre brødsmuler og kafferinger. Under det innerste bordet står en gjenglemt Tupperware-boks med svette gulostskiver – og rett ved siden av ligger din egen RFID-brikke som du må ha mistet ut av lommen under lunsjen!", 
                  "rfid-brikke" },
                { {"buffet", "varmdisk"}, 
                  "Rester etter dagens varmmat. Under varmelampen står en ensom aluminiumsform som synger på siste verset, ved siden av en gammel smultring.", 
                  "gammel smultring" },
                { {"mikrobølgeovn", "mikro"}, 
                  "En slitt Whirlpool-mikro. Noen har varmet fisk her i 2019, og lukten har aldri helt forlatt bygget." },
                { {"kaffemaskin", "espressomaskin"}, 
                  "En skinnende sveitsisk kaffemaskin med touchskjerm. Den ber om 'Rengjør dryppskål', men leverer varene likevel." },
                { {"søppelbøtte", "søppel"}, 
                  "Øverst i papirsøppelet stikker det opp en glanset, krøllete brosjyre med et bilde av en smilende mann i dress som peker på en tom whiteboard.", 
                  "krøllete brosjyre" }
            },
            .npcFactories = { createCanteenCoffeeGuy },
            .interactables = {
                {
                    .id = "phishing_pizza",
                    .nouns = { "pizza", "pizzaeske", "gratis pizza", "eske" },
                    .commands = { "åpne", "spis", "ta" },
                    .solutions = {
                        {
                            .verbs = { "åpne", "spis", "ta" },
                            .successText = "Du løfter på lokket for å sikre deg et stykke...\n"
                                        "KLAPP! Esken smeller igjen rundt håndleddet ditt med sylskarpe papptenner! "
                                        "Det er ikke pepperoni – det er en Phishing Mimic!"
                        }
                    },
                    .alreadySolvedText = "Det ligger bare strimlet papp og en lunken tomatsaus-flekk igjen på bordet.",
                    .sceneryAfter = {
                        { { "pizza", "pizzaeske", "gratis pizza" }, "Rester av en ødelagt pizzaeske som lukter svidd kretskort." }
                    },
                    .spawnMonsterName = "Phishing Mimic",
                    .spawnMonsterLevel = 2,
                },
                {
                    .id = "canteen_coffee_machine",
                    .nouns = { "kaffemaskin", "espressomaskin", "maskin", "kaffe" },
                    .solutions = {
                        {
                            .verbs = { "bruk", "lag", "bryg", "trykk", "start" },
                            .successText = "Maskinen knurrer, lyser grønt i tre sekunder, og leverer en rykende kopp. "
                                        "Displayet viser «Rengjør dryppskål» både før og etter.",
                            .giveItem = "dobbel espresso",
                        },
                        {
                            .verbs = { "rens", "vask", "tøm", "drypp" },
                            .stat = "dex",
                            .dc = 11,
                            .failDamage = 1,
                            .startText = "Du prøver å tømme og rense dryppskålen uten å søle (DEX-sjekk: {roll} vs {dc})...",
                            .successText = "Du får tømt den uten katastrofe. Maskinen piper takknemlig og tilbyr en «bonus-shot».",
                            .failText = "Du velter dryppskålen. Brunt vann og gamle kafferester spruter over benken (-1 HP i skam).",
                            .giveItem = "dobbel espresso"   // erstatter .rewardItems
                        },
                        {
                            .verbs = { "sparke", "slå", "deng" },
                            .stat = "str",
                            .dc = 12,
                            .failDamage = 1,
                            .startText = "Du gir maskinen et oppmuntrende dunk (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Et solid slag i siden får den til å hoste fram en ekstra kopp. Klassisk IT-vedlikehold.",
                            .failText = "Maskinen knurrer fornærmet og rød. Du får en sprut med damp på hånden (-1 HP)."
                        }
                    },
                    .alreadySolvedText = "Maskinen har fått sin daglige dose oppmerksomhet. Displayet viser fortsatt «Rengjør dryppskål».",
                    .sceneryAfter = {
                        { {"kaffemaskin", "espressomaskin", "maskin"},
                        "Den sveitsiske kaffemaskinen ser litt mer fornøyd ut. Dryppskålen er i alle fall tømt." }
                    },
                    .repeatable = true
                }
            },
            .safeZone = true,   //safeZone etter at Phishing Mimic er beseiret
            .liquidSource = "dobbel espresso",
            .fillText = "Maskinen kverner høylydt og fyller {item} med en rykende fersk dobbel espresso!"
        },

        {
            .id = "canteen_kitchen",
            .name = "Kantinekjøkkenet",
            .description =
                "Et industrielt storkjøkken i rustfritt stål. Det lukter svidd vaffelrøre "
                "og industriell oppvaskmiddel. De ansatte ser ut til å ha forlatt postene "
                "sine i hui og hast. Utgangen er tilbake mot VEST.",
            .discoveryXP = 5,
            .exits = {
                { "vest", "canteen_main", "kitchen_door" },
                { "dør",  "canteen_main", "kitchen_door" }
            },
            .items = { "isopropanol-rens" },
            .scenery = {
                { {"benk", "kjøkkenbenk"},
                "På benken ligger et knust eple, en lunken boks iskaffe og en lapp: 'De tok med seg resten av "
                "fruktkurven inn i møteromsavdelingen. Sa de trengte det til et rituale "
                "for lavthengende frukter.'",
                "iskaffe" },
                { {"kaffekvern", "kvern"},
                "En svær kaffekvern. I oppsamleren ligger det et tykt lag med tjæreaktig kaffegrut.",
                "kaffegrut fra bunnen" },
                { {"vaffeljern", "jern"},
                "Et dobbelt industrivaffeljern som står på maks varme. Det ryker svakt av noe som "
                "en gang var vaffelrøre, men som nå minner mest om aktivt kull." },
                { {"oppvaskmaskin", "steamer", "maskin"},
                "En svær hetteoppvaskmaskin i rustfritt stål. Den durer illevarslende, og "
                "kontrollampen blinker 'FEILKODE E-404: SKYLLARM BLOKKERT'." }
            },
            .interactables = {
                {
                    .id = "kitchen_dishwasher",
                    .nouns = { "oppvaskmaskin", "steamer", "maskin" },
                    .solutions = {
                        {
                            .verbs = { "åpne", "løft", "rykk", "tving" },
                            .stat = "str",
                            .dc = 13,
                            .failDamage = 2,
                            .startText = "Du tar tak i hetten og drar til (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KLABANG! Hetten flyr opp i en sky av lunken damp. Inni kurven ligger det noe som overlevde 85 graders vask.",
                            .failText = "Hetten sitter bom fast, og en stråle med glovarmt såpevann treffer deg på armen (-2 HP)."
                        },
                        {
                            .verbs = { "fiks", "reparer", "rens", "trykk", "reset" },
                            .stat = "int",
                            .dc = 12,
                            .startText = "Du sjekker kontrollpanelet og prøver å nulstille feilkoden (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Du holder inne 'Start' og 'Tøm' i fem sekunder. Maskinen gir fra seg et tilfreds pip og låser opp lokket.",
                            .failText = "Displayet viser nå 'FEILKODE E-405: UGYLDIG KNAPPETRYKK'. Det hjalp ikke."
                        }
                    },
                    .alreadySolvedText = "Oppvaskmaskinen står åpen og damper svakt. Kurven er tom.",
                    .solvedText = "Du fisker opp en gullforgylt kaffekopp fra bestikkurven!",
                    .rewardItems = { "kaffekopp" },
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"oppvaskmaskin", "steamer", "maskin"},
                        "Oppvaskmaskinen står åpen og er endelig ferdig med syklusen sin." }
                    }
                },
                {
                    .id = "bg_student_waffle_scavenge",
                    .nouns = { "vaffeljern", "jern", "vaffel", "vaffelrøre", "waffle", "waffle iron" },
                    .requiresFlag = "bg_student",
                    .solutions = {
                        {
                            .verbs = { "stek", "lag", "skrap", "spis", "ta", "hent", "bake", "cook", "take" },
                            .successText =
                                "Med årelang erfaring fra studentkantina på Blindern/Gløshaugen skraper du sammen "
                                "restene av vaffelrøren og brygger et konsentrert nødbrygg på restkaffen ved siden av.\n"
                                "Gratis kalorier og koffein slår aldri feil!"
                        }
                    },
                    .alreadySolvedText = "Vaffeljernet er skrapt helt rent for studenternæring.",
                    .solvedText = "[STUDENTBONUS] Du sikret deg et 'radioaktivt kontorbrygg'!",
                    .rewardItems = { "radioaktivt kontorbrygg" },
                    .rewardXp = 20
                },
            }

        },
                {
            .id = "room_404",
            .name = "404: Room Not Found",
            .description =
                "Du står i et rom som ble frigjort med `free()` under en omorganisering i 2018, "
                "men som noen glemte å sette til `nullptr`. Veggene mangler teksturer og består av "
                "lilla og svarte sjakkruter med flytende 'DANGLING POINTER'-etiketter. Midt i rommet "
                "svever en halvrendret kontorstol en halvmeter over gulvet, og luften lukter svakt av "
                "ubrukt søppelminne. En flimrende utgang leder tilbake til korridoren (UT / SØR).",
            .discoveryXP = 25,
            .exits = {
                { "sør", "meeting_room_area_f2", "room_404_door" },
                { "ut",  "meeting_room_area_f2", "room_404_door" },
                { "dør", "meeting_room_area_f2", "room_404_door" }
            },
            .items = { "løs side (kill -STOP)" },
            .scenery = {
                { {"stol", "kontorstol", "møbler"},
                  "En grå wireframe-stol som svever i løse luften. På setet blinker en rød kommentar: "
                  "'// TODO: Kjør delete[] før produksjon (2018)'." },
                { {"vegg", "vegger", "tekstur", "rutenett", "sjakkruter"},
                  "Veggene består av lilla og svarte sjakkruter med fragmenter av gamle minnedumper. "
                  "Et sted i bakgrunnen hører du lyden av en e-post som aldri kom frem." },
                { {"eske", "pappeske", "kasse", "gjenstander"},
                  "I hjørnet ligger en støvete pappeske merket 'UNREFERENCED HEAP MEMORY & SLETTEDE PROSJEKTER'. "
                  "Oppi ligger en glinsende kaffekopp og en krøllete lapp med en prosjektkode!",
                  "kaffekopp" },
                { {"lapp", "prosjektkode", "kode"},
                  "På lappen står det med falmet blekk: 'Prosjektkode for skjult vedlikehold: PRJ-404. "
                  "Bruk den i timeføringen for å hente ut uavhentet båndbredde-budsjett.'" }
            },
            .safeZone = true
        },

        {
            .id = "endless_standup",
            .name = "The Endless Standup",
            .description =
                "Et klaustrofobisk rom helt uten stoler. Midt på gulvet står et høybord "
                "med et digitalt stoppeklokke-display som teller oppover: '142:18:09'. "
                "Teppet rundt bordet har dype slitemerker etter folk som har stått og "
                "tråkket i dagevis. Ved bordet står en utslitt utvikler og vugger fra fot til fot. "
                "Utgangen er tilbake mot NORD.",
            .discoveryXP = 10,
            .exits = {
                { "nord", "meeting_room_area_f2", "endless_standup_door" },
                { "dør",  "meeting_room_area_f2", "endless_standup_door" }
            },
            .scenery = {
                { {"stoppeklokke", "display", "klokke", "timer"},
                  "Klokken tikker ubønnhørlig videre: '142:18:09'. Under den henger en lapp: "
                  "'Husk: Maks 15 minutter! Bare nevn hva du gjorde i går, hva du skal "
                  "gjøre i dag, og eventuelle blokkere.'" },
                { {"høybord", "bord"},
                  "Et ripete ståbord uten stoler. På bordplaten er det risset inn streker – "
                  "som tellemerker i en fengselscelle. Midt på bordet ligger en knust laserpeker.",
                  "talking stick" },
                { {"talking stick", "laserpeker", "peker", "stick"},
                  "En knust grønn laserpeker merket 'TALKING STICK – KUN ÉN PERSON SNAKKER OM GANGEN'. "
                  "Batteriene er for lengst døde, men den har tydeligvis sett mye bruk." },
                { {"agenda", "tavle", "whiteboard", "post-it"},
                  "En liten whiteboard på veggen er dekket av en evig agenda. De tre øverste punktene "
                  "er krysset ut med tusj, men det dukker stadig opp nye under: 'Synkronisering av "
                  "synkronisering', 'Status på status', 'Blokkere for å fjerne blokkere'." }
            },
            .fixedMonsterLevel = 2,
            .fixedMonsterName = "The Daily Standup Spectre",
            .npcFactories = { createStandupTrond },
            .interactables = {
                {
                    .id = "endless_standup_timer",
                    .nouns = { "stoppeklokke", "display", "klokke", "timer", "høybord", "bord" },
                    .solutions = {
                                                {
                            .verbs = { "stopp", "avslutt", "nullstill", "reset", "oppsummer", "konkluder" },
                            .stat = "int",
                            .dc = 13,
                            .failDamage = 2,
                            .startText = "Du prøver å oppsummere hele møtet i én konsis setning (INT-sjekk: {roll} vs {dc})...",
                            .successText = "'Ingen blokkere. Vi tar resten på Slack.' Du trykker på den røde knappen. "
                                        "Klokken stanser på '142:18:44' med et nesten menneskelig sukk.",
                            .failText = "Du begynner å forklare en edge-case fra forrige sprint. "
                                        "Klokken tikker raskere, knærne dine stivner til (-2 HP), og en kjent, "
                                        "byråkratisk tilstedeværelse materialiserer seg bak deg!",
                            .failSpawnMonsterName = "The Jira Ticket Overlord",
                            .failSpawnMonsterLevel = 3,
                            .setsFlags = { "endless_standup_timer" }
                        },
                        {
                            .verbs = { "knus", "slå", "spark", "ødelegg", "deng" },
                            .stat = "str",
                            .dc = 14,
                            .failDamage = 2,
                            .startText = "Du løfter knyttneven mot det digitale displayet (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRASJ! Glasset sprekker, tallene fryser, og et lite stykke plast "
                                           "med 'MØTE AVSLUTTET' blinker én gang før det dør. Møtet er offisielt over.",
                            .failText = "Displayet er laget av panserglass. Knokene dine får gjennomgå (-2 HP). "
                                        "Klokken tikker videre.",
                            .failSpawnMonsterName = "The Jira Ticket Overlord",
                            .failSpawnMonsterLevel = 3,
                            .setsFlags = { "endless_standup_timer" }
                        },
                        {
                            .verbs = { "bruk", "pek", "vis" },
                            .requiresItem = "talking stick",
                            .successText = "Du holder den knuste laserpekeren høyt og sier høyt og tydelig: "
                                           "'Jeg har talking stick. Møtet er over.' "
                                           "Klokken stanser. Det føles mer riktig enn det burde.",
                            .setsFlags = { "endless_standup_timer" }
                        }
                    },
                    .alreadySolvedText = "Stoppeklokken står stille. Stillheten i rommet føles nesten hellig.",
                    .solvedText = "Displayet logger sluttidspunktet i Jira (JIRA-201 klar for levering!), og en ferdigskrevet post-it løsner under bordplaten.",
                    .rewardItems = { "post-it-blokk" },
                    .rewardXp = 20,
                    .sceneryAfter = {
                        { {"stoppeklokke", "display", "klokke", "timer"},
                          "Displayet viser '00:00:00 – MØTE AVSLUTTET'. Endelig." },
                        { {"høybord", "bord"},
                          "Et ripete ståbord. Klokken er død. Noen har endelig vunnet." }
                    }
                },
                {
                    .id = "endless_agenda",
                    .nouns = { "agenda", "tavle", "whiteboard", "post-it", "punkter" },
                    .solutions = {
                        {
                            .verbs = { "visk", "slett", "stryk", "rens", "kryss" },
                            .stat = "str",
                            .dc = 11,
                            .startText = "Du tar en tusj og prøver å stryke ut de uendelige punktene (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Du får visket bort tre lag med 'status på status'. Under det nederste laget "
                                           "ligger en lapp som noen har gjemt: 'Hvis dette møtet aldri tar slutt, er det fordi "
                                           "ingen tør å si at det er over.'",
                            .failText = "Tusjen er uttørket. Du lager bare grå streker. Agendaen vinner denne runden."
                        },
                        {
                            .verbs = { "les", "studer", "analyser" },
                            .stat = "int",
                            .dc = 12,
                            .startText = "Du prøver å finne et mønster i den uendelige agendaen (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Du ser det: punktene er rekursive. Hvert punkt genererer to nye. "
                                           "Den eneste måten å vinne er å slutte å legge til punkter.",
                            .failText = "Du begynner å formulere et nytt punkt i hodet. Du kjenner det: du er i ferd med å bli en del av møtet."
                        }
                    },
                    .alreadySolvedText = "Agendaen er enten blank eller har gitt opp å utvide seg for denne gangen.",
                    .solvedText = "Et sammenkrøllet møtereferat løsner fra undersiden av tavlen.",
                    .rewardItems = { "krøllete møtereferat" },
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"agenda", "tavle", "whiteboard", "post-it"},
                          "En (midlertidig) blank agenda. Den virker nesten truet av stillheten." }
                    }
                }
            }
        },


        // Møteromsjungelen – Vest
        {
            .id = "meeting_corridor_west",
            .name = "Møteromsjungelen - Vest",
            .description =
                "Den innerste delen av møteromskorridoren. Kun to av taklampene fungerer. Det lukter svakt "
                "av røkelse, dyr kaffe og desperat PowerPoint-produksjon. Mot NORD ligger "
                "'WORKS ON MY MACHINE', mot SØR ligger den lydisolerte døren til "
                "'THE NDA BUNKER', og mot VEST ligger 'REPLY ALL APOCALYPSE'. "
                "Innerst i kroken henger en stor plakat om ergonomi over en dør uten skilt.",
            .discoveryXP = 5,
            .exits = {
                { "øst",                  "meeting_room_area_f2", "",
                  "Tilbake mot den østlige delen av møteromsjungelen." },
                { "nord",                 "works_on_my_machine",  "works_machine_door",
                  "Dør merket 'Works On My Machine' ({ADDR}).", true },
                { "works on my machine",  "works_on_my_machine",  "works_machine_door",
                  "Dør merket 'Works On My Machine' ({ADDR}).", true },
                { "sør",                  "nda_bunker",           "nda_bunker_door",
                  "Tung, lydtett dør merket 'The NDA Bunker' ({ADDR}).", true },
                { "the nda bunker",       "nda_bunker",           "nda_bunker_door",
                  "Tung, lydtett dør merket 'The NDA Bunker' ({ADDR}).", true },
                { "vest",                 "reply_all",            "reply_all_door",
                  "Dør merket 'Reply All Apocalypse' ({ADDR}).", true },
                { "reply all apocalypse", "reply_all",            "reply_all_door",
                  "Dør merket 'Reply All Apocalypse' ({ADDR}).", true },
                { .direction = "synergi",
                  .targetRoomId = "synergy_sanctum",
                  .doorId = "synergy_cult_door",
                  .inspectText = "En anonym dør gjemt bak en plakat. Noen har risset inn et uendelighetssymbol i dørkarmen.",
                  .appendTargetAddress = true,
                  .hidden = true }
            },
            .scenery = {
                { {"plakat", "vegg"},
                  "En plakat som viser 'Riktig sittestilling ved kontorpulten'. Den henger "
                  "skjevt, og du hører lav, rytmisk messing fra baksiden av veggen: "
                  "'Lavthengende frukter... kjerneleveranser... paradigmeskifte...'" },
                { {"dør"},
                  "En tung, umerket dør innerst i hjørnet. Et lite skyvevindu i øyehøyde "
                  "er stengt fra innsiden. Du må trolig vite hva du skal si for å slippe inn." }
            },
            .randomMonsterLevel = 2,
            .interactables = {
                {
                    .id = "synergy_door_puzzle",
                    .nouns = { "dør", "door", "plakat", "poster", "skyvevindu", "hatch" },
                    .commands = { "synergi", "synergy", "si synergi", "hvisk synergi", "say synergy", "whisper synergy" },
                    .solutions = {
                        {
                            .verbs = { "synergi", "synergy", "si", "say", "hvisk", "whisper" },
                            .successText = "Du banker tre ganger på den skjulte døren bak plakaten og hvisker: 'Synergi.'\n"
                                            "Skyveluken glir opp. Et par entusiastiske øyne myser ut: 'Velkommen inn i varmen, partner!'\n"
                                            "Låsen klikker opp!"
                        },
                        {
                            .verbs = { "spark", "bryt", "slå", "tving", "kick", "break", "smash", "force" },
                            .stat = "str",
                            .dc = 15,
                            .failDamage = 2,
                            .startText = "Du tar sats og sparker til den skjulte døren bak plakaten (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRAK! Låsen gir etter og døren flyr opp med et brak!",
                            .failText = "Døren rikker seg ikke, og du får en flis av en ergonomi-plakat i foten (-2 HP).",
                            .setsFlags = { "synergy_door_kicked" }
                        }
                    },
                    .noSolutionText = "Du banker på den anonyme døren. Et lite skyvevindu glir opp, og en ivrig stemme hvisker: 'Kodeordet for å komme inn i varmen?' (Skriv f.eks. 'say synergy' eller 'synergy').",
                    .alreadySolvedText = "Døren inn til Synergi-sirkelen står allerede ulåst.",
                    .solvedText = "Veien inn mot 'synergi' er nå åpen!",
                    .rewardXp = 15,
                    .setsFlags = { "synergy_door_unlocked", "unlock_door:synergy_cult_door", "unhide_exit:meeting_corridor_west:synergi" }
                }
            },
        },

        {
            .id = "works_on_my_machine",
            .name = "Works On My Machine",
            .description =
                "Et møterom dominert av en gigantisk 85-tommers skjerm og en floke av ti "
                "ulike HDMI- og USB-C-adaptere på bordet. Alle sammen ser ut til å være "
                "knekt eller bøyd i sinne. En enlig grønn LED blinker et eller annet sted "
                "under kabelkaoset. Utgangen er tilbake mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "sør", "meeting_corridor_west", "works_machine_door" },
                { "dør", "meeting_corridor_west", "works_machine_door" }
            },
            .items = { "boks med trykkluft" },
            .scenery = {
                { {"skjerm", "tv", "monitor", "display"},
                "Skjermen viser 'NO SIGNAL' i krystallklar 4K. På rammen er det teipet en "
                "lapp: 'Virker KUN på Trond sin MacBook hvis du holder pusten, står på ett ben "
                "og kobler til i port 2. Port 1 er for cursed.'" },
                { {"adaptere", "dongler", "kabler", "bord"},
                "En gravplass for dongler. HDMI-til-USB-C, USB-C-til-HDMI, Mini-DisplayPort "
                "til alt, og minst én adapter som bare har '??? → ???' skrevet med tusj. "
                "Under bordet ligger en gammel strømforsyning som noen ga opp å koble til.",
                "defekt strømforsyning" },
                { {"lapp", "teip", "post-it"},
                "Flere lapper rundt skjermen: 'TESTET OK PÅ MIN MASKIN', 'FUNGERER I DEV', "
                "'PRODUKSJON ER ET ANNET MILJØ – IKKE RØR'." }
            },
            .randomMonsterLevel = 2,
            .interactables = {
                // 1. The cursed display / signal puzzle
                {
                    .id = "no_signal_screen",
                    .nouns = { "skjerm", "tv", "monitor", "display", "signal" },
                    .solutions = {
                        // Brute force / STR – hit it (classic IT)
                        {
                            .verbs = { "slå", "deng", "spark", "bank" },
                            .stat = "str",
                            .dc = 12,
                            .failDamage = 1,
                            .startText = "Du tyr til klassisk perkussivt vedlikehold (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Et solid slag i siden av skjermen får det grønne lyset til å stabilisere seg et øyeblikk. Noe klikker bak panelet.",
                            .failText = "Du treffer bare hard plast. Hånden din synes ikke det var en god idé (-1 HP)."
                        },
                        // INT – read the notes and reason
                        {
                            .verbs = { "les", "studer", "analyser", "forstå" },
                            .stat = "int",
                            .dc = 13,
                            .startText = "Du leser lappene og prøver å forstå det hellige ritualet (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Du skjønner det: det handler ikke om porten. Det handler om å late som miljøet er det samme. Du later som.",
                            .failText = "Jo mer du leser, jo mindre gir det mening. 'Works on my machine' er ikke en feilmelding – det er en livsstil."
                        },
                        // Item: trykkluft to clean the ports
                        {
                            .verbs = { "blås", "rens", "spray" },
                            .requiresItem = "boks med trykkluft",
                            .consumesItem = false,  // can keep the can
                            .successText = "PSSSSJH! Du blåser støv og gamle håp ut av samtlige porter. Skjermen flimrer og viser faktisk bilde i tre sekunder før den gir opp igjen – men noe løsnet."
                        }
                    },
                    .alreadySolvedText = "Skjermen har gitt opp å late som den noen gang kommer til å vise noe nyttig.",
                    .solvedText = "Bak en løs panelplate finner du noe som tydeligvis har ligget der siden siste 'det virker hos meg'-krise.",
                    .rewardItems = { "løs side (nmap)" },
                    .rewardText = "[FUNNET] En løs side fra en gammel nettverksmanual lå gjemt bak skjermen.",
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"skjerm", "tv", "monitor", "display"},
                        "Skjermen viser fortsatt 'NO SIGNAL', men nå med en svak følelse av resignasjon. Port 2 blinker svakt grønt." }
                    }
                },

                // 2. The dongle graveyard
                {
                    .id = "dongle_graveyard",
                    .nouns = { "adaptere", "dongler", "kabler", "bord", "floke" },
                    .solutions = {
                        // Search / untangle
                        {
                            .verbs = { "rot", "søk", "leter", "untangle", "rydd" },
                            .successText = "Du graver deg gjennom haugen av døde adaptere. De fleste er døde, men ett eksemplar virker mer ... resolutt enn de andre."
                        },
                        // STR – yank the whole mess
                        {
                            .verbs = { "riv", "dra", "løft", "rykk" },
                            .stat = "str",
                            .dc = 14,
                            .failDamage = 2,
                            .startText = "Du tar et godt tak i kabelbunten og rykker til (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Med et skjærende lyd suser hele floken løs. Noe tungt treffer gulvet under bordet.",
                            .failText = "En skarp HDMI-kontakt treffer deg i håndbakken. Du blir påminnet om hvorfor man ikke skal rive i kabler (-2 HP)."
                        },
                        // Use the defekt strømforsyning as a "known working" power source (flavour)
                        {
                            .requiresItem = "defekt strømforsyning",
                            .successText = "Du kobler den defekte strømforsyningen til den minst medtatte adapteren 'for å teste'. Det lukter ozon, men ett av lysene blir grønt."
                        }
                    },
                    .alreadySolvedText = "Kabelgravstedet er rottet gjennom. Det som var verdt å ta, er tatt.",
                    .solvedText = "Fra bunnen av dongle-haugen fisker du opp noe som faktisk kan brukes.",
                    .rewardItems = { "usb-minnepinne merket 'ikke rør'" },
                    .rewardText = "[FUNNET] En usb-minnepinne merket 'IKKE RØR' lå begravd under adapterne. Den er varm.",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"adaptere", "dongler", "kabler", "bord"},
                        "En litt mindre kaotisk gravplass for dongler. Noen har i det minste forsøkt å sortere dem etter grad av forbannelse." }
                    }
                }
            }
        },

        {
            .id = "nda_bunker",
            .name = "The NDA Bunker",
            .description =
                "Et vindusløst rom med tykke, lydabsorberende skumplater på alle vegger. "
                "Over døren blinker et rødt skilt: 'STRENGT KONFIDENSIELT – OPPTAK PÅGÅR'. "
                "Her inne er det så stille at du kan høre din egen puls. Utgangen er "
                "tilbake mot NORD.",
            .discoveryXP = 10,
            .exits = {
                { "nord", "meeting_corridor_west", "nda_bunker_door" },
                { "dør",  "meeting_corridor_west", "nda_bunker_door" }
            },
            .items = { "krøllete dagbok" },
            .scenery = {
                { {"bord", "dokumenter"},
                  "På bordet ligger et utkast til en sluttpakke og en bunke makulerte referater.",
                  "utbetalingsbilag" },
                { {"skumplater", "vegg"},
                  "Bak en løs skumplate i hjørnet har noen gjemt en revet side fra en "
                  "sikkerhetsmanual!",
                  "løs side (git push --force)" },
                { {"håndbok", "perm", "revisjon", "iso"},
                  "En tynn, slitt manual med tittelen 'Hvordan overleve en ISO-revisjon uten å faktisk ha gjort jobben'. "
                  "Kapittel 1 består av én eneste setning: 'Når revisoren spør etter bevis, se ham dypt i øynene og si: "
                  "det er dokumentert i confluence. Ingen har noen gang funnet bunnen av den wikien.'" }
            },
            .safeZone = true
        },

        {
            .id = "reply_all",
            .name = "Reply All Apocalypse",
            .description =
                "Veggene i dette rommet er fullstendig tapetsert med tusenvis av utskrevne "
                "e-poster. Alle sammen har samme emnefelt: "
                "'SV: SV: SV: Hvem eier den hvite Toyotaen i kjelleren?'. "
                "En makuleringsmaskin i hjørnet ryker svakt og har tydeligvis tygget i seg "
                "mer enn den kan svelge. Luften smaker av toner og oppgitthet. "
                "Utgangen er tilbake mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst", "meeting_corridor_west", "reply_all_door" },
                { "dør", "meeting_corridor_west", "reply_all_door" }
            },
            .scenery = {
                { {"eposter", "vegg", "vegger", "utskrifter", "mail"},
                "Hundrevis av lag med utskrifter. De eldste er gulnet. De nyeste er fortsatt "
                "varme. Gjengangerne er: 'Vennligst fjern meg fra denne listen!', "
                "'SLUTT Å SVARE ALLE!', og den uunngåelige 'Jeg sletter denne e-posten uten å lese'." },
                { {"makuleringsmaskin", "makulator", "hjørne"},
                "En industriell makuleringsmaskin som for lengst har gitt opp. Innmatingen er "
                "proppfull av krøllete A4-ark, og det lukter svidd papir og resignasjon. "
                "Ved siden av den ligger et tungt gummistempel.",
                "gummistempel" },
                { {"stempel", "gummistempel"},
                "Et solid gummistempel med teksten 'GODKJENT'. Det føles mer mektig enn det har noe rett til." }
            },
            .randomMonsterLevel = 2,
            .interactables = {
                // 1. The Shredder (signature interactable)
                {
                    .id = "reply_shredder",
                    .nouns = { "makuleringsmaskin", "makulator", "shredder" },
                    .solutions = {
                        // Brute force – force-feed or kick
                        {
                            .verbs = { "spark", "slå", "deng", "tving" },
                            .stat = "str",
                            .dc = 14,
                            .failDamage = 2,
                            .startText = "Du bestemmer deg for å vise makuleringsmaskinen hvem som bestemmer (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Et velrettet spark får hele innmaten til å hoste opp en halvfordøyd klump med papir. Noe glinser inni den.",
                            .failText = "Maskinen hoster hardt tilbake og spytter ut en skarp papirkant mot hånden din (-2 HP)."
                        },
                        // Careful clearing (DEX / INT)
                        {
                            .verbs = { "rens", "tøm", "fiks", "reparer", "rydd" },
                            .stat = "dex",
                            .dc = 13,
                            .startText = "Du forsøker å grave ut papirproppen uten å miste fingre (DEX-sjekk: {roll} vs {dc})...",
                            .successText = "Med kirurgisk presisjon får du ut den verste proppen. Maskinen hoster, blinker grønt i tre sekunder, og dør igjen – men ikke før den spytter ut noe den hadde gjemt.",
                            .failText = "Du får papirkutt på tre fingre og en dypere forståelse av hvorfor man ikke stikker hendene inn i maskiner."
                        },
                        // Feed it the right thing (the stamp or a big stack)
                        {
                            .verbs = { "mat", "gi", "putt", "før" },
                            .requiresItem = "gummistempel",
                            .consumesItem = false,
                            .successText = "Du presser gummistempelet mot en bunt e-poster og mater dem inn. Maskinen godtar offeret, tygger høylytt, og hoster opp noe den tydeligvis har voktet på."
                        }
                    },
                    .alreadySolvedText = "Makuleringsmaskinen har avgitt det den hadde av verdi. Nå er den bare en dyr papirvekt.",
                    .solvedText = "Fra innmaten av maskinen fisker du ut noe som har overlevd hundrevis av 'SV: SV: SV:'.",
                    .rewardItems = { "løs side (git blame)" },
                    .rewardText = "[FUNNET] En løs side med tittelen 'git blame' lå sammenkrøllet inne i makuleringsmaskinen.",
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"makuleringsmaskin", "makulator", "hjørne"},
                        "Makuleringsmaskinen står stille og lukter svidd. Innmatingen er endelig tom." }
                    }
                },
                {
                    .id = "reply_all_emails_clue",
                    .nouns = { "eposter", "vegg", "vegger", "utskrifter", "mail", "emails", "wall", "walls", "printouts" },
                    .solutions = {
                        {
                            .verbs = { "les", "undersøk", "studer", "inspiser", "sjekk", "se", "read", "examine", "inspect", "check", "look" },
                            .successText = "Du myser på de tusenvis av utskriftene. Aller nederst i bunken ligger den aller første e-posten fra vaktmesteren:\n"
                                           "'OBS: En eierløs, hvit Toyota Corolla (1998) står feilparkert på Plass 42 bak europallene i varemottaket (U1). Kan eieren vennligst flytte den?'"
                        }
                    },
                    .alreadySolvedText = "Du har allerede merket deg ledetråden: den hvite Toyotaen står gjemt bak europallene i varemottaket i U1.",
                    .solvedText = "[LEdetråd NOTERT] Du vet nå hvor i U1 kjellergarasjen ligger!",
                    .rewardXp = 10,
                    .setsFlags = { "know_white_toyota" }
                }
            }
        },

        {
            .id = "synergy_sanctum",
            .name = "Synergi-sirkelens Indre Helligdom",
            .description =
                "Rommet er mørklagt, kun opplyst av det kalde blå lyset fra en prosjektor som viser en evig, roterende 3D-graf uten tall på aksene. Midt i rommet står fem skikkelser i identiske, mørkeblå fleecevester i ring rundt et alter bygget av tomme espresso-kapsler og en gullforgylt flipover. "
                "Lederen snur seg sakte mot deg. Øynene hans er tomme, men smilet er blendende og innøvd. "
                "'Velkommen til vår safe space,' sier han med en stemme som høres ut som en lydbok på 1.25x hastighet. 'Har du kommet for å onboardes i Sirkelen, eller bærer du på... blokkere?' "
                "Midt på alteret ligger en hellig bok. "
                "Utgangen er tilbake gjennom DØR.",
            .discoveryXP = 25,
            .exits = {
                { "dør", "meeting_corridor_west", "synergy_cult_door" }
            },
            .scenery = {
                { {"alter", "flipover"},
                  "På flipoveren står det tegnet en sirkel med pil inn i seg selv: "
                  "'SYNERGI -> PIVOT -> KPI -> SYNERGI'. Ved foten av alteret ligger en "
                  "bunke med friske, gulnede man-pages som kulten bruker som offergaver." },
                { {"graf", "prosjektor"},
                  "En søylegraf der alle søylene peker rett til værs. X-aksen er merket "
                  "'Synergi' og Y-aksen er merket 'Mer Synergi'." },
                { {"bok", "hellig bok", "manifest", "synergiens manifest"},
                  "En tung perm innbundet i resirkulert kork som hviler på en liten pute av sammenkrøllede post-it-lapper midt på alteret. "
                  "På forsiden er det preget inn i falskt bladgull: 'SYNERGIENS MANIFEST (v4.2_FINAL_STYREBEHANDLET)'. "
                  "Sidene buler av limte PowerPoint-utskrifter, og den avgir en svak duft av tørrtusj, røkelse og utgått eplejuice." },
                { {"skikkelser", "kultister", "medlemmer", "fleecevester"},
                  "Fire blyge mellomledere i identiske mørkeblå Patagonia-vester. De står med lukkede øyne og vugger svakt frem og tilbake mens de hvisker: 'Lavthengende frukter... kjerneleveranser... paradigmeskifte...'" }
            },
            .npcFactories = { createSynergyLeader },
            .interactables = {
                    {
                        .id = "synergy_manifest_altar",
                        .nouns = { "bok", "hellig bok", "manifest", "synergiens manifest", "alter", "book", "manifesto", "altar" },
                        .requiresFlag = "synergy_sanctum_cleared",
                        .lockedText = "Erke-Fasilitatoren smekker deg over fingrene med den røde laserpekeren! 'HALT! Kun sertifiserte Synergi-Partnere får røre Manifestet!' (Snakk med ham først, eller prøv å 'steal manifesto'!).",
                        .solutions = {
                            {
                                .verbs = { "ta", "plukk", "hent", "stjel", "take", "grab", "pick", "steal" },
                                .successText = "Med Erke-Fasilitatoren ute av bildet løfter du forsiktig 'Synergiens Manifest' fra puten på alteret."
                            }
                        },
                        .alreadySolvedText = "Puten midt på espresso-alteret er nå tom.",
                        .solvedText = "[FUNNET] Du sikret deg 'Synergiens Manifest'!",
                        .rewardItems = { "synergiens manifest" },
                        .rewardXp = 15
                    },
                    {
                        .id = "synergy_manifest_steal",
                        .nouns = { "bok", "hellig bok", "manifest", "synergiens manifest", "alter", "book", "manifesto", "altar" },
                        .solutions = {
                            {
                                .verbs = { "stjel", "napp", "list", "steal", "snatch" },
                                .stat = "dex",
                                .dc = 14,
                                .startText = "Du prøver å nappe til deg den hellige boken mens Erke-Fasilitatoren er opptatt med 3D-grafen (DEX-sjekk: {roll} vs {dc})...",
                                .successText = "Lynraskt bytter du ut boken med en bunke post-it-lapper uten at noen i Sirkelen merker det!",
                                .failText = "Erke-Fasilitatoren snapper deg på fersken! 'KJETTER! Han prøver å stjele kjerneleveransen vår! VI TAR DETTE OFFLINE!'",
                                .failSpawnMonsterName = "Erke-Fasilitatoren",
                                .failSpawnMonsterLevel = 3
                            }
                        },
                        .alreadySolvedText = "Puten midt på espresso-alteret er nå tom.",
                        .solvedText = "[FUNNET] Du sikret deg 'Synergiens Manifest'!",
                        .rewardItems = { "synergiens manifest" },
                        .rewardXp = 15,
                        .setsFlags = { "solved:synergy_manifest_altar" }
                    }
                }
        }
    };
    return rooms;
}