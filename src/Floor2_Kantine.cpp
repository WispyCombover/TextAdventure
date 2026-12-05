#include "RoomBlueprint.h"
#include "NPC.h"
#include <random>
#include <algorithm>

// TO-DO:
// --------------------
// Innredning, items, monsters, flavour...

struct VendingProduct  {
    std::string displayName;
    std::string itemId;
    std::vector<std::string> aliases;
    long long costKB;
    std::string buyText;
};

void restockVendingMachines(Room* room) {
    if (!room || room->id != "midtre_korridor_f2") return;

    static const std::vector<VendingProduct> leftPool = {
        { "Rød Monster",         "rød monster",         {"rød monster", "rød"},       75,  "Venstre automat brummer, og en iskald boks Rød Monster dunker ned i luken." },
        { "Hvit Monster",        "hvit monster",        {"hvit monster", "hvit"},     50,  "En boks Hvit Monster ruller ut. Ren produktivitet på boks." },
        { "Mango Loco",          "mango loco",          {"mango loco", "mango"},      75,  "Tropisk duft av kunstig mango siver ut idet boksen faller ned." },
        { "Halvspist energibar", "halvspist energibar", {"energibar", "bar"},         30,  "Spiralen slipper ned en energibar der emballasjen allerede er åpnet i den ene enden." },
        { "Gammel smultring",    "gammel smultring",    {"smultring"},                5,   "Det sier *klunk* – ikke *dump* – når smultringen treffer bunnen." },
        { "Lunken iskaffe",      "iskaffe",             {"iskaffe", "kaffe"},         45,  "Boksen er verken kald eller varm, men inneholder teknisk sett koffein." }
    };

    static const std::vector<VendingProduct> rightPool = {
        { "Boks med trykkluft",  "boks med trykkluft",  {"trykkluft", "luft"},        120, "Høyre automat trekker båndbredde og leverer en fersk boks med komprimert luft." },
        { "Ørepropper i skum",   "ørepropper i skum",   {"ørepropper", "propper"},    40,  "En liten plastpose med knallgule ørepropper faller ned. Perfekt mot mellomledere." },
        { "Tilfeldig post-it",   "post-it",             {"post-it", "lapp"},          10,  "Automaten spytter ut en gul lapp. På den står det: 'Husk å logge timer'." },
        { "Kabelstrips (5-pk)",  "kabelstrips",         {"kabelstrips", "strips"},    60,  "En pakke svarte strips. Nyttig for å binde fast løse ender." },
        { "Antistatisk armbånd", "antistatisk armbånd", {"armbånd", "antistatisk"},   95,  "Et lyseblått armbånd med krokodilleklemme ruller ut i luken." }
    };

    // Eksklusive premier som kun kan fås ved å riste/slå automaten
    struct JackpotReward {
        std::string itemId;
        std::string dropText;
    };
    static const std::vector<JackpotReward> jackpotPool = {
        { "gullbelagt usb-kabel",   "En tung, gullbelagt USB-C-kabel med RGB-lys løsner fra øverste hylle og smeller ned i luken!" },
        { "dobbel espresso",        "En hermetisk boks med 'MILITÆRGRADERT DOBBEL ESPRESSO' ruller ut fra et hemmelig rom bak kjøleribben!" },
        { "usb-minnepinne merket 'ikke rør'", "Noe tungt løsner fra baksiden av spiralen: en minnepinne som avgir en svak, radioaktiv summing!" },
        { "boks med trykkluft",     "En ekstra stor boks med industriell trykkluft faller ned. Den har ikke engang strekkode!" }
    };

    static std::mt19937 rng(std::random_device{}());

    // 1. Trekk varer til automatene
    std::vector<VendingProduct> leftSel = leftPool;
    std::shuffle(leftSel.begin(), leftSel.end(), rng);
    leftSel.resize(3);

    std::vector<VendingProduct> rightSel = rightPool;
    std::shuffle(rightSel.begin(), rightSel.end(), rng);
    rightSel.resize(2);

    // 2. Trekk én tilfeldig jackpot-premie for risting
    std::uniform_int_distribution<size_t> jpDist(0, jackpotPool.size() - 1);
    const JackpotReward& chosenJackpot = jackpotPool[jpDist(rng)];

    // --- INTERACTABLE 1: Rist / slå på automaten ---
    Interactable shakeMachine;
    shakeMachine.id = "vending_shake";
    shakeMachine.repeatable = false; // Kan kun tømmes én gang (eller fjern flagget i arriveInRoom for 1x per besøk)
    shakeMachine.nouns = { "vending", "maskin", "automat", "automaten", "vending maskin" };
    shakeMachine.alreadySolvedText = "Automaten står nå skjevt og blinker 'TILT – HMS-VARSEL SENDT TIL HR'. Det er ingenting mer å riste løs her.";

    InteractSolution shakeSol;
    shakeSol.verbs = { "rist", "spark", "slå", "deng", "dytt", "velt", "bank" };
    shakeSol.stat = "str";
    shakeSol.dc = 15;
    shakeSol.failDamage = 3;
    shakeSol.startText = "Du tar et godt tak rundt den tunge stålautomaten og rister av all kraft (STR-sjekk: {roll} vs {dc})...";
    shakeSol.successText = "KLANK! Automaten tipper farlig langt fremover før den smeller tilbake på plass!\n" + chosenJackpot.dropText;
    shakeSol.failText = "Automaten rikker seg ikke en millimeter, men du vrir ryggen og slår kneet rett i myntinnkastet (-3 HP)!";
    shakeSol.giveItem = chosenJackpot.itemId;
    shakeMachine.solutions.push_back(shakeSol);

    // --- INTERACTABLE 2: Kjøp fra automaten ---
    Interactable buyMachine;
    buyMachine.id = "vending_machines";
    buyMachine.repeatable = true;
    buyMachine.nouns = { "vending", "maskin", "automat", "automaten", "vending maskin" };
    buyMachine.noSolutionText = "Automaten forstår ikke den kommandoen. Prøv 'se på automat' eller 'kjøp <nummer/vare>'.";

    std::string menuText = "To slitte automater står mot hverandre. Begge tar betalt i kB.\n\nVenstre automat (Energi & Snacks):\n";
    int index = 1;

    auto addProduct = [&](const VendingProduct& prod) {
        std::string num = std::to_string(index++);
        menuText += "  " + num + ". " + prod.displayName + " - " + std::to_string(prod.costKB) + " kB\n";

        InteractSolution sol;
        sol.verbs = { "kjøp " + num };
        for (const auto& alias : prod.aliases) {
            sol.verbs.push_back("kjøp " + alias);
            buyMachine.nouns.push_back(alias);
        }
        buyMachine.nouns.push_back(num);

        sol.costKB = prod.costKB;
        sol.giveItem = prod.itemId;
        sol.successText = prod.buyText;
        buyMachine.solutions.push_back(sol);
    };

    for (const auto& p : leftSel) addProduct(p);
    menuText += "\nHøyre automat (Kontor & Rekvisita):\n";
    for (const auto& p : rightSel) addProduct(p);
    menuText += "\nSkriv f.eks. 'kjøp 1' eller 'kjøp " + leftSel[0].aliases[0] + "'.";

    // Fallback hvis spilleren skriver 'kjøp automat' uten vare
    InteractSolution fallback;
    fallback.verbs = { "kjøp", "kjøpe", "bestill" };
    fallback.successText = "Automaten blinker rødt. Spesifiser hva du vil ha (f.eks. 'kjøp 1').";
    buyMachine.solutions.push_back(fallback);

    // Legg shakeMachine FØRST slik at 'rist automat' treffer før buyMachine avviser den med noSolutionText
    room->interactables = { shakeMachine, buyMachine };

    for (const auto& key : { "vending maskin", "vending", "maskin", "automat", "automaten" }) {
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
        { .id = "synergy_cult_door", .locked = true, .keyName = "synergi" } // Låses opp med passord/rykter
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
                  "  5. etasje: Ledelse\n"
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
                "Det står en VENDING MASKIN på hver side av korridoren"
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
                { {"oppslagstavle", "tavle"},
                  "En korktavle full av utdaterte HMS-plakater og en gul post-it med håndskrift: "
                  "'Har noen sett fruktskålene våre? Og hvorfor lukter det røkelse fra møteromskorridoren?'" },
                { {"vending maskin", "vending", "maskin", "automat", "automaten"},
                   "To slitte automater står mot hverandre. Den venstre summet svakt og tilbyr "
                   "energidrikker og snacks. Den høyre har en lapp: 'KUN KONTANT / BÅNDBREDDE'. "
                   "Begge tar betalt i kB." }      //kB sink. Må gjøres interaktiv.
            },
            .interactables = {
                {
                    .id = "vending_machines",
                    .nouns = { "vending", "maskin", "automat", "automaten", "vending maskin" },
                    .solutions = {
                        // Se på utvalget
                        {
                            .verbs = { "se", "undersøk", "les", "se på" },
                            .successText = 
                                "Venstre automat:\n"
                                "  1. Rød Monster          - 75 kB\n"
                                "  2. Hvit Monster         - 50 kB\n"
                                "  3. Mango Loco           - 75 kB\n"
                                "  4. Halvspist energibar  - 30 kB\n"
                                "  5. Gammel smultring     - 5 kB  (advarsel)\n\n"
                                "Høyre automat:\n"
                                "  6. Boks med trykkluft   - 120 kB\n"
                                "  7. Ørepropper i skum    - 40 kB\n"
                                "  8. Tilfeldig post-it    - 10 kB\n\n"
                                "Skriv f.eks. 'kjøp rød monster' eller 'kjøp 1'."
                        },
                        // 1. Rød Monster
                        {
                            .verbs = { "kjøp 1", "kjøp rød monster", "rød monster", "1" },
                            .successText = "Automaten brummer mekanisk, og en iskald boks Rød Monster dunker ned i luken.",
                            .costKB = 75,
                            .giveItem = "rød monster",
                        },
                        // 2. Hvit Monster
                        {
                            .verbs = { "kjøp 2", "kjøp hvit monster", "hvit monster", "2" },
                            .successText = "En boks Hvit Monster ruller ut. Den ser ut som ren produktivitet på boks.",
                            .costKB = 50,
                            .giveItem = "hvit monster"
                        },
                        // 3. Mango Loco
                        {
                            .verbs = { "kjøp 3", "kjøp mango loco", "mango loco", "3" },
                            .successText = "Tropisk duft av kunstig mango siver ut fra luken idet boksen faller ned.",
                            .costKB = 75,
                            .giveItem = "mango loco"                            
                        },
                        // 4. Halvspist energibar
                        {
                            .verbs = { "kjøp 4", "kjøp halvspist energibar", "energibar", "4" },
                            .successText = "Spiralen dreier sakte rundt og slipper ned en energibar der emballasjen allerede er åpnet i den ene enden.",
                            .costKB = 30,
                            .giveItem = "halvspist energibar"                            
                        },
                        // 5. Gammel smultring
                        {
                            .verbs = { "kjøp 5", "kjøp gammel smultring", "smultring", "5" },
                            .successText = "Det sier *klunk* – ikke *dump* – når smultringen treffer bunnen av luken.",
                            .costKB = 5,
                            .giveItem = "gammel smultring"                            
                        },
                        // 6. Boks med trykkluft
                        {
                            .verbs = { "kjøp 6", "kjøp boks med trykkluft", "trykkluft", "6" },
                            .successText = "Høyre automat trekker 120 kB og leverer en fersk boks med komprimert luft.",
                            .costKB = 120,
                            .giveItem = "boks med trykkluft"
                            
                        },
                        // 7. Ørepropper i skum
                        {
                            .verbs = { "kjøp 7", "kjøp ørepropper", "ørepropper i skum", "ørepropper", "7" },
                            .successText = "En liten plastpose med knallgule ørepropper faller ned. Perfekt mot mellomledere.",
                            .costKB = 40,
                            .giveItem = "ørepropper i skum"                           
                        },
                        // 8. Tilfeldig post-it
                        {
                            .verbs = { "kjøp 8", "kjøp tilfeldig post-it", "post-it", "8" },
                            .successText = "Automaten spytter ut en enkelt gul post-it-lapp. På den står det: 'Husk å logge timer'.",
                            .costKB = 10,
                            .giveItem = "post-it"
                        },
                        // Fallback hvis spilleren bare skriver 'kjøp automat' uten varenavn
                        {
                            .verbs = { "kjøp", "kjøpe", "bestill" },
                            .successText = "Automaten knurrer, blinker rødt, og krever at du spesifiserer hva du vil ha. Prøv 'kjøp rød monster' eller 'kjøp 1'."
                        }
                    },
                    .noSolutionText = "Automaten forstår ikke den kommandoen. Prøv 'se på automat' eller 'kjøp <vare>'."
                }
            }

        },

        // Møteromsjungelen – Øst
        {
            .id = "meeting_room_area_f2",
            .name = "Møteromsjungelen - Øst",
            .description =
                "Du trår inn i en labyrint av glassvegger, matte folieringer og uendelige "
                "rekker med møterom. Luften her inne er tung av resirkulert oksygen og "
                "passiv-aggressive Outlook-innkallinger. Mot NORD ligger 'SCOPE CREEP LOUNGE', "
                "og mot SØR ligger 'THE ENDLESS STANDUP'. Korridoren fortsetter videre mot "
                "VEST, eller tilbake til transitkorridoren mot ØST.",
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
                  "Dør merket 'The Endless Standup' ({ADDR}).", true }
            },
            //.items = { },
            .scenery = {
                { {"skjerm", "bookingskjerm", "panel", "ipad"},
                "En liten touchskjerm på veggen viser møteromsoversikten. Alle rom er booket "
                "til 2029 av 'Styringsgruppen' med tittelen 'Synk rundt synk'." },
                { {"glassvegg", "glassvegger", "foliering"},
                "Frostet glass med prikkemønster i øyehøyde. Gjennom glipene ser du tomme "
                "kontorstoler som står vendt mot hverandre som i en seanse." },
                { {"plante", "plastplante", "monstera"},
                "En støvete plastplante i en selvvannende potte. Noen har likevel helt "
                "kafferester oppi den." }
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
                "Seks tydelige lag med post-it-lapper i alle farger. De fleste sier bare 'TBD' eller 'avklares i styringsgruppen'." }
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
                    .rewardXp = 20,
                    .sceneryAfter = {
                        { {"whiteboard", "tavle", "tegning", "innloggingsknapp"},
                        "En (midlertidig) blank whiteboard. Den virker nesten truet av den plutselige mangelen på nye bokser." }
                    }
                },

                // 2. Infinite Conference Table / Requirements Stack
                {
                    .id = "requirements_stack",
                    .nouns = { "bord", "konferansebord", "stabel", "krav", "kravspesifikasjoner", "papirer" },
                    .solutions = {
                        {
                            .verbs = { "rot", "grav", "søk", "leter", "undersøk" },
                            .successText = "Du graver deg ned gjennom lag på lag med 'må-ha', 'burde-ha' og 'det hadde vært kult hvis'. Dypt under finner du noe som faktisk er ferdigstilt."
                        },
                        {
                            .verbs = { "løft", "bær", "ta med" },
                            .stat = "str",
                            .dc = 15,
                            .failDamage = 2,
                            .startText = "Du forsøker å løfte hele stabelen (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Med et heroisk stønn får du løftet de øverste 30 cm. Under dem ligger det noe nyttig.",
                            .failText = "Stabelen raser over deg. Du får papirkutt og en plutselig forståelse av hvorfor prosjektet aldri ble ferdig (-2 HP)."
                        },
                        {
                            .requiresItem = "hvitbok fra eu",
                            .successText = "Du slår den blytunge EU-utredningen hardt i bordet som lodd. Stabelen slutter endelig å vokse."
                        }
                    },
                    .alreadySolvedText = "Kravstabelen er brakt under en slags kontroll. Den tikker fortsatt svakt, men vokser ikke.",
                    .solvedText = "Fra bunnen av stabelen fisker du opp noe som faktisk ble signert av.",
                    .rewardItems = { "utbetalingsbilag" },
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"bord", "konferansebord", "stabel", "krav", "kravspesifikasjoner", "papirer"},
                        "Konferansebordet er fortsatt latterlig langt, men kravstabelen er i det minste stabilisert under en tung utredning." }
                    }
                },

                // 3. Post-it Walls
                {
                    .id = "postit_walls",
                    .nouns = { "vegg", "vegger", "post-it", "lapper", "post-its" },
                    .solutions = {
                        {
                            .verbs = { "riv", "ta", "plukk", "samle" },
                            .successText = "Du river løs en tykk bunke med de ytterste lappene. De fleste er blanke eller bare sier 'TBD', men noen få har faktisk innhold."
                        },
                        {
                            .verbs = { "les", "studer" },
                            .stat = "int",
                            .dc = 12,
                            .startText = "Du prøver å lese deg gjennom lagene (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Under det fjerde laget finner du en lapp som faktisk beskriver en ferdig funksjon. Den er datert for tre år siden.",
                            .failText = "Du mister tråden i 'synergi', 'paradigme' og 'lavthengende frukt'."
                        }
                    },
                    .alreadySolvedText = "Du har allerede hentet det som var verdt å ta fra veggene.",
                    .rewardItems = { "post-it-blokk" },
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"vegg", "vegger", "post-it", "lapper", "post-its"},
                        "Veggene er fortsatt dekket, men du har laget et lite hull inn til det opprinnelige malingslaget." }
                    }
                }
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
                "På benken ligger et knust eple og en lapp: 'De tok med seg resten av "
                "fruktkurven inn i møteromsavdelingen. Sa de trengte det til et rituale "
                "for lavthengende frukter.'" },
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
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"oppvaskmaskin", "steamer", "maskin"},
                        "Oppvaskmaskinen står åpen og er endelig ferdig med syklusen sin." }
                    }
                }
            }

        },

        {
            .id = "endless_standup",
            .name = "The Endless Standup",
            .description =
                "Et klaustrofobisk rom helt uten stoler. Midt på gulvet står et høybord "
                "med et digitalt stoppeklokke-display som teller oppover: '142:18:09'. "
                "Teppet rundt bordet har dype slitemerker etter folk som har stått og "
                "tråkket i dagevis. Utgangen er tilbake mot NORD.",
            .discoveryXP = 10,
            .exits = {
                { "nord", "meeting_room_area_f2", "endless_standup_door" },
                { "dør",  "meeting_room_area_f2", "endless_standup_door" }
            },
            .scenery = {
                { {"stoppeklokke", "display", "klokke"},
                "Klokken tikker ubønnhørlig videre: '142:18:09'. Under den henger en lapp: "
                "'Husk: Maks 15 minutter! Bare nevn hva du gjorde i går, hva du skal "
                "gjøre i dag, og eventuelle blokkere.'" },
                { {"høybord", "bord"},
                "Et ripete ståbord uten stoler. På bordplaten er det risset inn streker – "
                "som tellemerker i en fengselscelle." },
                { {"gulv", "teppe", "navnelapp"},
                "På gulvet ligger en mistet navnelapp: 'Hei, jeg heter Trond (Scrum-novise)'. "
                "Et svakt spor av kaffekapsler og knust kjeks leder ut i korridoren og "
                "videre mot vest." }
            },
            .interactables = {
                {
                    .id = "endless_standup_timer",
                    .nouns = { "stoppeklokke", "display", "klokke", "høybord", "bord" },
                    .solutions = {
                        {
                            .verbs = { "stopp", "avslutt", "trykk", "nullstill", "reset" },
                            .stat = "int",
                            .dc = 13,
                            .startText = "Du prøver å oppsummere hele møtet i én konsis setning (INT-sjekk: {roll} vs {dc})...",
                            .successText = "'Ingen blokkere, vi tar resten på Slack.' Du trykker på den røde knappen. Klokken stanser på '142:18:44' med et lettelsens sukk.",
                            .failText = "Du begynner å forklare en edge-case fra forrige sprint. Klokken tikker bare raskere."
                        },
                        {
                            .verbs = { "knus", "slå", "spark", "ødelgg" },
                            .stat = "str",
                            .dc = 14,
                            .failDamage = 2,
                            .startText = "Du løfter knyttneven mot det digitale displayet (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRASJ! Glasset sprekker, og tallene fryser. Møtet er offisielt over.",
                            .failText = "Displayet er laget av panserglass. Knokene dine får gjennomgå (-2 HP)."
                        }
                    },
                    .alreadySolvedText = "Stoppeklokken står stille. Stillheten i rommet føles nesten uvirkelig.",
                    .solvedText = "Under bordplaten løsner en liten magnetisk nøkkelbrikke eller post-it.",
                    .rewardItems = { "post-it-blokk" },
                    .rewardXp = 20,
                    .sceneryAfter = {
                        { {"stoppeklokke", "display", "klokke"},
                        "Displayet viser '00:00:00 – MØTE AVSLUTTET'. Endelig." }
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
                { "synergi",              "synergy_sanctum",      "synergy_cult_door",
                  "En anonym dør gjemt bak en plakat. Noen har risset inn et "
                  "uendelighetssymbol i dørkarmen." }
            },
            .scenery = {
                { {"plakat", "vegg"},
                  "En plakat som viser 'Riktig sittestilling ved kontorpulten'. Den henger "
                  "skjevt, og du hører lav, rytmisk messing fra baksiden av veggen: "
                  "'Lavthengende frukter... kjerneleveranser... paradigmeskifte...'" },
                { {"dør"},
                  "En tung, umerket dør innerst i hjørnet. Et lite skyvevindu i øyehøyde "
                  "er stengt fra innsiden. Du må trolig vite hva du skal si for å slippe inn." }
            }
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
                    .rewardXp = 20,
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
                },

                // 3. The sacred sticky notes (light, atmospheric)
                {
                    .id = "works_notes",
                    .nouns = { "lapp", "lapper", "teip", "post-it", "lappene" },
                    .solutions = {
                        {
                            .verbs = { "les", "studer", "ta" },
                            .successText = "Du samler de mest talende lappene. Én av dem har faktisk en nyttig observasjon skrevet på baksiden."
                        },
                        {
                            .verbs = { "riv", "fjern", "ta ned" },
                            .stat = "dex",
                            .dc = 11,
                            .startText = "Du prøver å fjerne lappene uten å ødelegge det lille som er igjen av skjermens verdighet (DEX-sjekk: {roll} vs {dc})...",
                            .successText = "Lappene kommer av i ett stykke. Bak den eldste sitter det en liten, nesten usynlig QR-kode tegnet med blyant.",
                            .failText = "Du river en lapp midt på. 'TESTET OK PÅ MIN MASKIN' blir til 'TESTET OK PÅ MIN MAS'."
                        }
                    },
                    .alreadySolvedText = "De viktigste lappene er allerede lest og/eller fjernet.",
                    .rewardItems = { "post-it" },
                    .rewardXp = 8,
                    .sceneryAfter = {
                        { {"lapp", "teip", "post-it"},
                        "De fleste lappene er borte. Bare den mest hellige gjenstår: 'FUNGERER I DEV'." }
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
            .scenery = {
                { {"bord", "dokumenter"},
                  "På bordet ligger et utkast til en sluttpakke og en bunke makulerte referater.",
                  "utbetalingsbilag" },
                { {"skumplater", "vegg"},
                  "Bak en løs skumplate i hjørnet har noen gjemt en revet side fra en "
                  "sikkerhetsmanual!",
                  "løs side (git push --force)" }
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
                    .rewardXp = 20,
                    .sceneryAfter = {
                        { {"makuleringsmaskin", "makulator", "hjørne"},
                        "Makuleringsmaskinen står stille og lukter svidd. Innmatingen er endelig tom." }
                    }
                },

                // 2. The Wall of Emails
                {
                    .id = "email_walls",
                    .nouns = { "eposter", "vegg", "vegger", "utskrifter", "mail", "sv" },
                    .solutions = {
                        {
                            .verbs = { "les", "studer", "gjennomgå" },
                            .stat = "int",
                            .dc = 12,
                            .startText = "Du prøver å finne mening i det store 'SV: SV: SV:'-havet (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Under det fjerde laget finner du den opprinnelige e-posten. Den var på tre setninger. Alt etterpå var unødvendig.",
                            .failText = "Du mister tråden et sted mellom svar nummer 47 og 48. Hodet ditt summer av andres privatliv."
                        },
                        {
                            .verbs = { "riv", "ta", "plukk", "samle" },
                            .successText = "Du river løs en tykk bunke med de ytterste lagene. De fleste er ren støy, men én utskrift skiller seg ut."
                        },
                        // Use the stamp to "approve" the chaos into silence
                        {
                            .requiresItem = "gummistempel",
                            .successText = "Du stempler 'GODKJENT' hardt på den eldste e-posten. For et kort øyeblikk virker det som om hele veggen aksepterer sin skjebne og slutter å vokse."
                        }
                    },
                    .alreadySolvedText = "Du har allerede hentet det som var verdt å redde fra e-posthelvetet.",
                    .solvedText = "Bak et lag med 'Vennligst fjern meg fra denne listen' sitter det noe som faktisk har verdi.",
                    .rewardItems = { "krøllete brosjyre" },  // or another fitting item / spell page
                    .rewardXp = 12,
                    .sceneryAfter = {
                        { {"eposter", "vegg", "vegger", "utskrifter"},
                        "Veggene er fortsatt dekket, men du har laget et lite hull inn til gipsen. Det føles som en seier." }
                    }
                },

                // 3. The Rubber Stamp (light / optional, mostly for flavour + resource)
                {
                    .id = "approval_stamp",
                    .nouns = { "stempel", "gummistempel" },
                    .solutions = {
                        {
                            .verbs = { "ta", "plukk", "bruk" },
                            .successText = "Du plukker opp det tunge gummistempelet. Det kjennes mer mektig enn en vanlig kontorrekvisita har lov til å være."
                        },
                        {
                            .verbs = { "stemple", "godkjenn" },
                            .successText = "Du stempler hardt på nærmeste e-post. 'GODKJENT'. Det endrer ingenting, men det føles riktig."
                        }
                    },
                    .alreadySolvedText = "Stempelet er allerede i din besittelse, eller det ligger der det alltid har ligget.",
                    .rewardItems = { "gummistempel" },
                    .rewardText = "[FUNNET] Du tar med deg gummistempelet. Nå kan du godkjenne ting.",
                    .rewardXp = 5,
                    .sceneryAfter = {
                        { {"stempel", "gummistempel"},
                        "Det er et tomt omriss i støvet der det mektige 'GODKJENT'-stempelet en gang lå." }
                    }
                }
            }
        },

        {
            .id = "synergy_sanctum",
            .name = "Synergi-sirkelens Indre Helligdom",
            .description =
                "Rommet er mørklagt, kun opplyst av det kalde blå lyset fra en prosjektor som viser en evig, roterende 3D-graf uten tall på aksene. Midt i rommet står fem skikkelser i identiske, mørkeblå fleecevester i ring rundt et alter bygget av tomme espresso-kapsler og en gullforgylt flipover."
                "Lederen snur seg sakte mot deg. Øynene hans er tomme, men smilet er blendende og innøvd."
                "'Velkommen til vår safe space,' sier han med en stemme som høres ut som en lydbok på 1.25x hastighet. 'Har du kommet for å onboardes i Sirkelen, eller bærer du på... blokkere?' "
                "Midt på alteret ligger en hellig bok."
                "Utgangen er tilbake gjennom DØR.",
            .discoveryXP = 25,
            .exits = {
                { "dør", "meeting_corridor_west", "synergy_cult_door" }
            },
            .items = { "synergiens manifest" },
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
                    .id = "synergy_door_puzzle",
                    .nouns = { "dør", "plakat", "synergi", "skyvevindu" },
                    .solutions = {
                        {
                            .verbs = { "synergi" },
                            .successText = "Du banker tre ganger på den skjulte døren bak plakaten og hvisker: 'Synergi.'\n"
                                            "Skyveluken glir opp. Et par entusiastiske øyne myser ut: 'Velkommen inn i varmen, partner!'\n"
                                            "Låsen klikker opp!"
                        },
                        {
                            .verbs = { "spark", "bryt", "slå", "tving" },
                            .stat = "str",
                            .dc = 15,
                            .failDamage = 2,
                            .startText = "Du tar sats og sparker til den skjulte døren bak plakaten (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRAK! Låsen gir etter og døren flyr opp med et brak!",
                            .failText = "Døren rikker seg ikke, og du får en flis av en ergonomi-plakat i foten (-2 HP)."
                        }
                    },
                    .alreadySolvedText = "Døren inn til Synergi-sirkelen står allerede ulåst.",
                    .solvedText = "Veien inn mot 'synergi' er nå åpen!",
                    .rewardXp = 15,
                    .setsFlags = { "synergy_door_unlocked" }
                }
            },
        }
    };
    return rooms;
}