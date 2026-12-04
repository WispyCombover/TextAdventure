#include "RoomBlueprint.h"
#include "NPC.h"

// TO-DO:
// --------------------
// Innredning, items, monsters, flavour...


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
                  "'Har noen sett fruktskålene våre? Og hvorfor lukter det røkelse fra møteromskorridoren?'" }
            }
        },

        {
            .id = "elevator_f2",
            .name = "Personheis - 2. etasje",
            .description =
                "Heisen har stoppet med et rykk i 2. etasje. Knappepanelet gnistrer svakt, "
                "og en lapp over nødalarmen sier: 'Ikke trykk – den ringer bare til en "
                "ubetjent telefonsvarer i India.' Utgangen er tilbake mot SØR.",
            .discoveryXP = 5,
            .exits = {
                { "sør", "midtre_korridor_f2", "elevator_f2_door" },
                { "dør", "midtre_korridor_f2", "elevator_f2_door" }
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
            .npcFactories = { createCanteenCoffeeGuy }, // <-- Ny NPC!
            .safeZone = true,
            .liquidSource = "dobbel espresso",
            .fillText = "Maskinen kverner høyrøstet og fyller {item} med en rykende fersk dobbel espresso!"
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
                  "kaffegrut fra bunnen" }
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
            }
        },

        {
            .id = "scope_creep_lounge",
            .name = "Scope Creep Lounge",
            .description =
                "Dette rommet virker fysisk mye større på innsiden enn utenfra. "
                "Konferansebordet strekker seg så langt innover i rommet at enden "
                "forsvinner i en lett tåke. Veggene er dekket av seks lag med post-it-lapper "
                "oppå hverandre. Utgangen er tilbake mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "sør", "meeting_room_area_f2", "scope_creep_door" },
                { "dør", "meeting_room_area_f2", "scope_creep_door" }
            },
            .items = { "post-it-blokk" },
            .scenery = {
                { {"whiteboard", "tavle"},
                  "Den opprinnelige tegningen av en enkel innloggingsknapp er strøket over "
                  "med rød tusj. Over står det skrevet med sirlig skrift: "
                  "'KODE ER BARE TEKNISK GJELD. KUN VISJONER BESTÅR. – Sirkelen'." },
                { {"bord", "konferansebord"},
                  "Under en stabel med urealistiske kravspesifikasjoner finner du en tung EU-utredning.",
                  "hvitbok fra eu" }
            },
            .randomMonsterLevel = 2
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
                { {"stoppeklokke", "display"},
                  "Klokken tikker ubønnhørlig videre. Under den henger en lapp: "
                  "'Husk: Maks 15 minutter! Bare nevn hva du gjorde i går, hva du skal "
                  "gjøre i dag, og eventuelle blokkere.'" },
                { {"gulv", "teppe"},
                  "På gulvet ligger en mistet navnelapp: 'Hei, jeg heter Trond (Scrum-novise)'. "
                  "Et svakt spor av kaffekapsler og knust kjeks leder ut i korridoren og "
                  "videre mot vest." }
            }
        },

        // Møteromsjungelen – Vest
        {
            .id = "meeting_corridor_west",
            .name = "Møteromsjungelen - Vest",
            .description =
                "Den innerste delen av møteromskorridoren. Kun to av taklampene fungere. Det lukter svakt "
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
                "knekt eller bøyd i sinne. Utgangen er tilbake mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "sør", "meeting_corridor_west", "works_machine_door" },
                { "dør", "meeting_corridor_west", "works_machine_door" }
            },
            .items = { "boks med trykkluft" },
            .scenery = {
                { {"skjerm", "tv"},
                  "Skjermen viser 'NO SIGNAL' i høy oppløsning. På rammen er det teipet en "
                  "lapp: 'Virker KUN på Trond sin MacBook hvis du holder pusten og kobler "
                  "til i port 2.'" },
                { {"adaptere", "bord"},
                  "En gravplass for dongler. Under bordet ligger en gammel strømforsyning "
                  "som noen ga opp å koble til.",
                  "defekt strømforsyning" }
            },
            .randomMonsterLevel = 2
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
                "En makuleringsmaskin i hjørnet ryker svakt. Utgangen er tilbake mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst", "meeting_corridor_west", "reply_all_door" },
                { "dør", "meeting_corridor_west", "reply_all_door" }
            },
            .scenery = {
                { {"eposter", "vegg"},
                  "Utskriftene inneholder hundrevis av variasjoner av: "
                  "'Vennligst fjern meg fra denne listen!' og 'SLUTT Å SVARE ALLE!'." },
                { {"makuleringsmaskin", "hjørne"},
                  "Maskinen har kilt seg fullstendig. Ved siden av den ligger et tungt gummistempel.",
                  "gummistempel" }
            },
            .randomMonsterLevel = 2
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