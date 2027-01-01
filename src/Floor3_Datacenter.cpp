#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>

// TO-DO:
// --------------------
// Gå over NPCer, dialog, kontinuitet, sammenheng, selvmotsigelser...


//  DØRER
const std::vector<DoorBlueprint>& getFloor3Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "elevator_f3_door", .locked = true, .keyName = "item_keycard_level_5" },
        { .id = "dc_sluice_door",   .locked = true, .keyName = "4812" },
        { .id = "mainframe_door",   .locked = true, .keyName = "kun-root-kan-åpne-denne" }
    };
    return doors;
}

//  ROM
const std::vector<RoomBlueprint>& getFloor3Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

                // ===================== INNGANGER =====================
        {
            .id = "elevator_f3",
            .name = "Personheis - 3. etasje",
            .description =
                "Heisdørene åpner seg med et skurrende *pling*, og en iskald, knusktørr luft som lukter av ozon og støv slår mot deg. "
                "Foran deg er en sikkerhetsdør med kortleser inn mot vaktrommet i VEST, hvor et monotont, enormt sus høres som havet. "
                "Du kan skanne kortet og gå ut mot VEST, eller kjøre NED til 2. etasje.",
            .discoveryXP = 5,
            .exits = {
                { "vest", "dc_lobby",    "elevator_f3_door", "En forsterket sikkerhetsdør med RFID-leser." },
                { "ned",  "elevator_f2", "",                 "Knappen for 2. etasje lyser svakt." }
            },
            .scenery = {
                { {"kortleser", "leser", "rfid"}, "Kortleseren på denne siden lyser rødt og venter på klarering. Det er jo ikke vanskelig å komme seg ut av et datasenter. Det er innover det blir tungt." },
                { {"knapper", "panel"}, "Heispanelet har bare to knapper som fungerer: '3' og '2'. Resten er teipet over med en lapp: 'IKKE I DRIFT (JIRA-4271)'." }
            }
        },
        {
            .id = "stairwell_f3",
            .name = "Trappegangen - 3. etasje",
            .description =
                "Kald betong, stålrekkverk og en brannslukker som ser eldre ut enn bygget. En tung, brannsikker dør merket 'DATASENTER - KUN AUTORISERT PERSONELL' "
                "med en RFID-leser på veggen leder INN. Det er iskaldt her, og et jevnt, dypt sus siver ut under døren. Skriv 'trapp' eller 'etasje' for å bytte etasje.",
            .discoveryXP = 5,
            .exits = {
                { "inn", "dc_lobby", "elevator_f3_door", "En tung brannsikker dør med RFID-kortleser." }
            },
            .scenery = {
                { {"oversikt", "skilt", "etasjer"},
                  "Etasjeoversikt:\n"
                  "  7. etasje: Styret/The Process/Mimir Core\n"
                  "  6. etasje: Ledelse\n"
                  "  5. etasje: Økonomi, Controlling & Juridisk\n"
                  "  4. etasje: HR og bedriftshelse\n"
                  "  3. etasje: Datasenter (Du er her)\n"
                  "  2. etasje: Kantina & Møterommene\n"
                  "  1. etasje: IT-avdelingen\n"
                  "  U1: Postmottaket\n"
                  "  U2: Papirarkivet\n"
                  "  U3: The Legacy Basement" },
                { {"kortleser", "leser", "rfid"}, "En standard RFID-kortleser. Den krever adgangskort med nivå 5-klarering." },
                { {"brannslukker"}, "Siste kontroll: 2009. Skiltet sier 'PRØV Å IKKE BRUKE VANN PÅ DATAUTSTYR'. Brannslukkeren inneholder visst skum." }
            }
        },

        // ===================== VAKTROM OG SLUSE =====================
        {
            .id = "dc_lobby",
            .name = "Datasenteret - Vaktrommet",
            .description =
                "Et trangt, varmt rom (det eneste i hele etasjen) med et vaktbord, en rykende kaffetrakter og en vegg av overvåkingsskjermer som alle viser den samme tomme gangen. "
                "Bak vaktbordet sitter en eldre mann og løser kryssord. På veggen bak ham henger et falmet, gammelt bilde. Heisen er mot ØST og trappegangen mot VEST. Slusen inn til selve datasenteret ligger mot NORD.",
            .discoveryXP = 10,
            .exits = {
                { "øst",  "elevator_f3",  "", "Heisen som brakte deg hit." },
                { "vest", "stairwell_f3", "", "Døren til trappegangen." },
                { "nord", "dc_mantrap",   "", "En trang, hvit korridor som ender i en sluse." }
            },
            .scenery = {
                { {"plakat", "skilt", "arbeidsulykke", "sikkerhetsplakat"},
                  "SIKKERHET FØRST! DAGER SIDEN SISTE ARBEIDSULYKKE: 4812. Tallet er skrevet over med tusj. Under står det med blyant: "
                  "«Ulykken var kjøleventilen. Men den teller ikke, for ingen så det.»" },
                { {"kosteskap", "skap", "kost"},
                  "Et smalt kosteskap bak vaktbordet. Det lukter såpe og oppgitthet. Bak en bøtte og tre tørre moppehoder ligger det et knekt kosteskaft som ser ut som et brukbart redskap.",
                  "knekt kosteskaft" },
                { {"kaffetrakter", "trakter"}, "En evigvarende kaffetrakter som aldri har vært tom og aldri har vært ren. Du kan fylle en kopp her." },
                { {"skjermer", "overvåking", "kameraer"}, "Åtte skjermer som viser nøyaktig samme tomme gang fra åtte forskjellige vinkler. Ingen har sett på dem på tretten år." },
                { {"kryssord"}, "Et kryssord fra Dagbladet. Han har skrevet «SEGFAULT» på 'Ting som skjer når man ikke har kontroll' (sju bokstaver) og er stolt av det." },
                { {"bilde", "innrammet bilde", "vegg"}, "Et falmet polaroidbilde på veggen over kaffetrakteren. Det viser tre menn i hvite frakker foran en stormaskin på størrelse med en garasje. Under står det: 'EDB-avdelingen feirer 10 MB harddisk-oppgradering, høsten 1986. Vi trodde aldri vi skulle klare å fylle den.'"}
            },
            .npcFactories = { createNightGuard },
            .safeZone = true,
            .liquidSource = "kaffe",
            .fillText = "Du fyller {item} fra vaktmesterens evigvarende kaffetrakter. Den smaker av gulvvask og lojalitet."
        },
        {
            .id = "dc_mantrap",
            .name = "Datasenteret - Slusen",
            .description =
                "Et smalt, hvitmalt kammer med to dører og et kodepanel på veggen. Et lys i taket skifter mellom rødt og grønt uten tilsynelatende logikk. "
                "En stemme fra en høyttaler sier: «Kun én person om gangen. Ikke tailgate. Vi ser deg.» Ingen ser deg, men det er betryggende. "
                "SØR er tilbake til vaktrommet. Den innerste døren NORD fører inn til selve datasenteret.",
            .discoveryXP = 5,
            .exits = {
                { "sør",  "dc_lobby" },
                { "nord", "dc_hall", "dc_sluice_door", "En tung stålsluse med kodelås. Bak den hører du det enorme suset." }
            },
            .scenery = {
                { {"kodepanel"}, "Et digitalt kodepanel ved den innerste døren. Displayet ber om en 4-sifret sikkerhetskode. Under står det med lysende bokstaver: 'IKKE GJETT. Vi merker alt.'" },
                { {"høyttaler", "stemme"}, "Stemmen gjentar seg selv hvert 40. sekund. Du mistenker at det er en opptaker, og at den som spilte inn stemmen forlot selskapet i 2015." },
                { {"lys", "taklys"}, "Lyset veksler mellom rødt og grønt. Du bruker et par minutter på å finne mønsteret. Det finnes ikke noe mønster." }
            }
        },

        // ===================== HOVEDGANGEN (HUB) =====================
        {
            .id = "dc_hall",
            .name = "Datasenteret - Hovedgangen",
            .description =
                "Et endeløst, hvitt rom med forhøyet gulv og rekke på rekke av sorte serverskap som blinker i grønt og gult. Luften er iskald og knusktørr, "
                "og statisk elektrisitet knitrer i håret ditt. Det enorme suset kommer fra alle kanter samtidig. Gangen deler seg: VEST mot kjølegangen, "
                "ØST mot batteri- og strømfløyen, NORD mot kontrollrommet (NOC). SØR er slusen tilbake.",
            .discoveryXP = 10,
            .exits = {
                { "sør",  "dc_mantrap",    "dc_sluice_door" },
                { "vest", "crac_corridor", "", "En iskald gang med tykke, isolerte rør i taket." },
                { "øst",  "ups_corridor",  "", "En gang som lukter av batterisyre og overhengt ansvar." },
                { "nord", "noc",           "", "Et mørkt rom hvor skjermene lyser som et akvarium." }
            },
            .scenery = {
                { {"serverskap", "rack", "skap", "servere"},
                  "Tusenvis av LED-er blinker i nesten-tilfeldige mønstre. På rack 42 sitter det en gul lapp: «IKKE RØR. Vet ikke hva som kjører her. - Bjørn, 2013.» Bjørn jobber ikke her lenger." },
                { {"gulv", "gulvplate", "gulvplater"}, "Det forhøyede gulvet er bygget av løse plater. Under én av dem hører du noe som klirrer. Du lar den ligge. Du har sett nok filmer." },
                { {"vifter", "sus"}, "Det er tusenvis av vifter, og det er ikke mulig å skille dem. Etter en stund slutter du å høre det, og så begynner du å høre ting som ikke er der." }
            },
            .monsterChancePercent = 30,
            .monsterPool = { {4, "The Zombie Cronjob"}, {4, "The Undocumented Regex"} }
        },

        // ===================== VEST: KJØLING =====================
        {
            .id = "crac_corridor",
            .name = "Kjølegangen",
            .description =
                "Tykke, isolerte rør henger i taket og drypper kondens på det glatte gulvet. Kulden biter i fingrene. Fra VEST hører du et trett, ujevnt hvesende lyd, "
                "som en astmatiker på stigningen. NORD går en smal tjenestegang til en samling avviklede servere. ØST er tilbake til hovedgangen.",
            .discoveryXP = 5,
            .exits = {
                { "øst",   "dc_hall" },
                { "vest",  "cooling_plant" },
                { "nord",  "server_graveyard", "", "En smal tjenestegang full av støv og utdaterte etiketter." }
            },
            .scenery = {
                { {"rør", "rørene", "kondens"}, "Rørene er pakket inn i isolasjon som noen har teipet sammen med gaffateip. Kondensen drypper i rytmen til en jevn, deprimert metronom." },
                { {"gulv"}, "Gulvet er glatt. Du holder deg i veggen. Det går greit. For nå." }
            },
            .monsterChancePercent = 50,
            .monsterPool = { {4, "The Zombie Cronjob"}, {4, "The Undocumented Regex"} }
        },
        {
            .id = "cooling_plant",
            .name = "Kjøleanlegget",
            .description =
                "Tre enorme CRAC-enheter står på rekke og rad, og alle er stille. Over dem henger et rustent ventilhjul på størrelse med en bilratt, "
                "koblet til hovedledningen for kjølevæske. På hjulet henger det en lapp som sier 'IKKE RØR - STÅR FAST SIDEN 2011'. "
                "Det er varmere her enn i resten av etasjen, og temperaturen stiger synlig på en digital måler. ØST er tilbake til kjølegangen.",
            .discoveryXP = 10,
            .exits = {
                { "øst", "crac_corridor" }
            },
            .scenery = {
                { {"ventil", "ventilen", "hjul", "ventilhjul"},
                  "Et rustent ventilhjul, tykt som en overarm. Det har sittet fast i over tolv år. Du ser hvor mange som har prøvd: det er riper og håndavtrykk av forskjellige størrelser. "
                  "Med en solid brekkstang og skikkelig dreiemoment kunne du kanskje fått det til å gi seg. Prøv å BRYTE eller VRI det løs." },
                { {"lapp", "skilt"}, "«IKKE RØR - STÅR FAST SIDEN 2011». Under står det mindre: «Hvis du leser dette, er det sannsynligvis din feil.»" },
                { {"måler", "temperatur"}, "En digital temperaturmåler som viser 41 grader og stiger. Under står det i rødt: 'KRITISK'. Ingen har kritisert det på årevis." },
                { {"crac", "kjøleenhet", "kjøleenhetene", "enhetene"}, "Tre CRAC-enheter (Computer Room Air Conditioner), store som kjøleskap og tause som graver. De venter på at noen skal åpne ventilen." }
            },
            .interactables = {
                {
                    .id = "crac_valve",
                    .nouns = { "ventil", "ventilen", "ventilhjul", "hjul", "kjølevæske" },
                    .commands = {},
                    .requiresFlag = "",
                    .solutions = {
                        {
                            .verbs = { "bryt", "vri", "løsne", "åpne", "press", "tving" },
                            .requiresItem = "knekt kosteskaft",
                            .consumesItem = false,
                            .stat = "str",
                            .dc = 11,
                            .failDamage = 2,
                            .startText = "Du stikker det knekte kosteskaftet gjennom ventilhjulet som brekkstang, setter foten mot en rørbøyle og legger hele vekten din bakover (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRAAAAK! Hjulet gir seg med et skrik som minner om en reboot av hele bygget. Kjølevæsken suser inn i systemet, og tre CRAC-enheter starter samtidig.",
                            .failText = "Kosteskaftet glipper og slår tilbake. Hjulet rører seg ikke. Du får en skarp smerte i skulderen (-2 HP). Ventilen har vunnet denne runden."
                        },
                        {
                            .verbs = { "bryt", "vri", "løsne", "åpne", "press", "tving" },
                            .requiresItem = "",
                            .consumesItem = false,
                            .stat = "str",
                            .dc = 15,
                            .failDamage = 4,
                            .startText = "Du griper rundt det iskalde, rustne ventilhjulet med bare never og drar alt du har (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Mot alle odds og anatomi gir hjulet seg. Du vil få vondt i tre dager, men kjølevæsken suser inn i systemet, og CRAC-enhetene starter.",
                            .failText = "Hendene glipper. Rusten river opp håndflatene dine (-4 HP). Kanskje du burde finne noe å bruke som brekkstang?"
                        }
                    },
                    .noSolutionText = "Ventilen sitter helt fast. Du må gjøre noe med den. Prøv å BRYTE eller VRI den løs.",
                    .alreadySolvedText = "Kjølevæsken sirkulerer, og alle tre CRAC-enhetene brummer fornøyd. Måleren viser 18 grader.",
                    .solvedText = "[KJØLING GJENOPPRETTET] Temperaturmåleren faller fra 41 til 18 grader. Et sted i bygget klikker et relé. Mimir loggfører: 'En eller annen har endelig gjort noe riktig.'",
                    .rewardItems = { "boks med trykkluft" },
                    .rewardText = "En boks med trykkluft faller ut av en servicelomme på nærmeste CRAC-enhet.",
                    .rewardXp = 25,
                    .setsFlags = { "dc_cooling" },
                    .sceneryAfter = {
                        { {"måler", "temperatur"}, "Måleren viser 18 grader og et lite, grønt smilefjes. Noen har limt det på. Ingen vet hvem." },
                        { {"ventil", "ventilen", "hjul", "ventilhjul"}, "Ventilhjulet står åpent. Lappen 'IKKE RØR' ligger på gulvet, og du kjenner en irrasjonell trang til å sette den tilbake." }
                    }
                }
            }
        },
        {
            .id = "server_graveyard",
            .name = "Serverkirkegården",
            .description =
                "Hundrevis av avviklede servere står stablet som gravstøtter i rette rader, hver med en håndskrevet etikett: Zeus, Hera, Pikachu, srv-final2, srv-final2-NYE. "
                "Støv ligger tykt, og mellom rackene bugner det av løse kabler og forlatte ambisjoner. Det eneste som lyser er en gammel UPS som fortsatt piper hvert tiende minutt. "
                "SØR er tilbake til kjølegangen.",
            .discoveryXP = 10,
            .exits = {
                { "sør", "crac_corridor" }
            },
            .items = { "kabelstrips" },
            .scenery = {
                { {"kabelbunt", "kabelbuntene"},
                  "En enorm, sammenfiltret bunt kabler som ser ut som hodet til Medusa. I midten stikker det ut en blank, nesten ny patchkabel som beveger seg svakt av seg selv. Den biter, men den er i god stand.",
                  "piskende patchkabel mk.ii" },
                { {"kabelrull", "rull", "cat5"},
                  "En halvbrukt rull med gammel Cat5-kabel. Fargen har blitt gul av alder, men kobberet er intakt.",
                  "gammel cat5-kabel" },
                { {"gravstøtter", "rekker", "septer"},
                  "Bak en av rekkene med avviklede servere står det et improvisert septer kronet med en dømmende gummiand. Det ser ut som om noen har lagt det igjen etter en meget lang natt.",
                  "debug-septeret" },
                { {"ups", "pip"}, "En gammel UPS som fortsatt piper hvert tiende minutt for å fortelle deg at batteriet er dårlig. Det har den gjort siden 2016. Den har ikke noe batteri." },
                { {"server", "servere", "pikachu", "rack", "maskin", "led"},
                  "En støvete 2U-server midt i haugen. Et svakt oransje LED-lys blinker fortsatt på fronten. "
                  "Etiketten er håndskrevet: «PIKACHU – PROD – IKKE RESTART». "
                  "Under den sitter en eldre lapp: «Kjører batch-jobben fra 2017. Ikke rør.»" },
                { {"kabler", "floke", "medusa"},
                  "En medusa av gamle CAT5-kabler, strømkabler og en ensom fiber som ingen husker hvor går. "
                  "Noen har forsøkt å rydde, men gitt opp halvveis." },
                { {"hyller", "reoler", "graveyard"},
                  "Rader med utrangerte servere, noen uten sider, noen med håndskrevne dødsannonser. "
                  "Det lukter ozon, støv og resignasjon." },
                { {"postmortem", "rapport", "skjerm"}, "En gulnet utskrift med tittelen 'POST-MORTEM: PROSJEKT SKYREISEN (2022)'. Teksten lyder: 'I stedet for å skrive om den gamle EDB-kodebasen fra 1988, valgte styringsgruppen å pakke hele Linux-bildet inn i én gigantisk Docker-container og laste den opp i skyen. Resultat: Samme feil som i 1988, men nå koster hvert feilslag 480 000 kroner i timen i sky-trafikk.'"}
            },
            .monsterChancePercent = 70,
            .monsterPool = { {3, "The COBOL Leviathan"}, {4, "The Zombie Cronjob"} },
            .interactables = {
                {
                    .id = "cursed_server_pikachu",
                    .nouns = { "server", "pikachu", "rack", "maskin", "boks", "led" },
                    .solutions = {
                        {
                            .verbs = { "undersøk", "se", "les", "studer", "analyser" },
                            .stat = "int",
                            .dc = 13,
                            .startText = "Du leser etikettene og prøver å forstå hva denne boksen egentlig gjorde (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Etiketten sier «PIKACHU – PROD – IKKE RESTART». Under den sitter en eldre lapp med bleknet tusj: "
                                        "«Kjører fortsatt batch-jobben fra 2017. Hvis den dør, dør fakturering.» "
                                        "Du finner en løs side som har ligget klemt mellom harddiskene.",
                            .failText = "Jo mer du leser, jo mindre gir det mening. Det er bare lag på lag med «midlertidige» løsninger."
                        },
                        {
                            .verbs = { "start", "restart", "slå på", "strøm", "knus", "spark" },
                            .stat = "str",
                            .dc = 14,
                            .failDamage = 3,
                            .startText = "Du finner strømbryteren på baksiden og trykker den inn med bestemthet (STR-sjekk: {roll} vs {dc})...",
                            .successText = "Viftene hyler til live i tre sekunder. Et rødt LED-lys blinker «KERNEL PANIC», "
                                        "så dør den igjen. Noe løsnet inne i chassiset da den riste.",
                            .failText = "Du får et solid støt gjennom chassiset (-3 HP). Maskinen er tydeligvis fortsatt koblet til noe den ikke burde være koblet til.",
                            .failSpawnMonsterName = "The Zombie Cronjob",
                            .failSpawnMonsterLevel = 4
                        },
                        {
                            .verbs = { "rens", "blås", "spray" },
                            .requiresItem = "boks med trykkluft",
                            .consumesItem = false,
                            .successText = "PSSSSJH! Et tykt lag med støv og gamle håp fyker ut av ventilene. "
                                           "Under det finner du en minnepinne som noen har teipet fast på innsiden av døren."
                        },
                        {
                            .verbs = { "rens", "vask" },
                            .requiresItem = "isopropanol-rens",
                            .consumesItem = true,
                            .successText = "Du tørker forsiktig av kontaktene. Et lite grønt lys blinker én gang – "
                                           "som om maskinen sier takk – før den dør igjen for godt. Noe løsnet."
                        }
                    },
                    .alreadySolvedText = "Pikachu er stille. LED-en er slukket. Den har endelig fått lov til å dø.",
                    .solvedText = "Fra innsiden av den gamle produksjonsmaskinen fisker du opp noe som har ligget der siden siste «det virker hos meg»-krise.",
                    .rewardItems = { "usb-minnepinne merket 'prod backup 2019'" },  
                    .rewardText = "[FUNNET] En usb-minnepinne merket «IKKE RØR – PROD BACKUP 2019» lå teipet fast inni Pikachu.",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"server", "pikachu", "rack", "maskin"},
                        "En mørk, støvete 2U-server merket «PIKACHU». LED-en er slukket. "
                        "Noen har skrevet med tusj på siden: «RIP – den holdt ut lenger enn de fleste av oss»." }
                    }
                },
                {
                    .id = "bg_selftaught_unix_daemon",
                    .nouns = { "server", "servere", "pikachu", "unix", "daemon", "terminal" },
                    .requiresFlag = "bg_selftaught",
                    .solutions = {
                        {
                            .verbs = { "kompiler", "gcc", "compile", "patch", "kod", "debug" },
                            .successText =
                                "Du finner en gammel GCC 2.95-kompilator på den støvete 2U-serveren og skriver om "
                                "minnehåndteringen fra bunnen av uten et eneste rammeverk.\n"
                                "Serveren gir fra seg et fornøyd *plipp* og frigjør 512 kB ubenyttet båndbredde!"
                        }
                    },
                    .alreadySolvedText = "Unix-daemonen på Pikachu-serveren er allerede ferdigoptimalisert av deg.",
                    .solvedText = "[SELVLÆRT BONUS] Du optimaliserte C-koden (+512 kB og +25 XP)!",
                    .rewardItems = { "overklokket usb-killer" },
                    .rewardXp = 25
                }
            }
        },

        // ===================== ØST: STRØM =====================
        {
            .id = "ups_corridor",
            .name = "Batterifløyen",
            .description =
                "Rekke på rekke av UPS-skap, hvert på størrelse med et kjøleskap og hver merket 'IKKE NØDSTRØM - SJEKK FØR BRUK'. Luften lukter av batterisyre, "
                "overbelastning og et svakt hint av gammelt popcorn. Gangen fortsetter ØST mot dieselaggregatet. VEST er tilbake til hovedgangen.",
            .discoveryXP = 5,
            .exits = {
                { "vest", "dc_hall" },
                { "øst",  "generator_room", "", "En bred stålport merket 'AGGREGAT - NØDSTRØM'." }
            },
            .items = { "overklokket monster-brygg" },
            .scenery = {
                { {"ups", "skap", "batterier"}, "UPS-skapene summer av oppsparte kilowatt. Et skilt på det nærmeste sier: 'Gir deg 4 minutter ved strømbrudd. Nok til å lagre. Ikke nok til å forstå hva som skjedde.'" },
                { {"popcorn", "lukt", "mikroovn"}, "Du leter etter kilden til popcornlukten og finner en enslig mikroovn på et av skapene. Noen har satt den på ti minutter og gått hjem." }
            },
            .monsterChancePercent = 55,
            .monsterPool = { {5, "The Infinite Loop Swarm"}, {4, "The Zombie Cronjob"} }
        },
        {
            .id = "generator_room",
            .name = "Dieselaggregatet",
            .description =
                "Et gigantisk dieselaggregat dominerer rommet som en sovende drage av stål og slitte slanger. På siden henger en tykk startsnor, og over den en sikkerhetslås med et lite display. "
                "Et skilt på veggen sier 'TESTES MÅNEDLIG. SIST TESTET: 2014.' Det lukter diesel og dårlig samvittighet. VEST er tilbake til batterifløyen.",
            .discoveryXP = 10,
            .exits = {
                { "vest", "ups_corridor" }
            },
            .scenery = {
                { {"aggregat", "dieselaggregat", "generator", "motor"},
                  "Et gigantisk aggregat fra tidlig 90-tall som fortsatt er bedre vedlikeholdt enn det meste her. Sikkerhetslåsen viser 'OPPSTART KREVER AKTIV KJØLING. Sjekk CRAC-anlegget i vestfløyen.' "
                  "Når kjølingen er på, kan du prøve å STARTE det (trekk i startsnoren) eller OMGÅ sikkerhetslåsen via servicegrensesnittet." },
                { {"startsnor", "snor"}, "En tykk, oljete startsnor, laget for armene til noen som har tatt seg tid til å spise ordentlig. Håndtaket er blankt av hundre forgjengere." },
                { {"verktøykasse", "kasse", "verktøy"}, "En gammel stålkasse full av rustne skrunøkler og en løs, tykk side som noen har lagt oppå. Den ser ut til å handle om noe i retning av å sprenge ting.", "løs side (fork bomb)" },
                { {"dieselkanne", "kanne", "diesel", "tank"}, "En rød dieselkanne som lekker litt. Noen har surret en bunke gamle avviklingsnotater rundt halsen på en glassflaske ved siden av. Det ser ut som en improvisert molotov. Noen har tenkt langt frem.", "molotov-dokumentasjon" },
                { {"skilt"}, "«TESTES MÅNEDLIG. SIST TESTET: 2014.» Under står det: «Hvis du leser dette fordi strømmen gikk: Beklager.»" }
            },
            .monsterChancePercent = 45,
            .monsterPool = { {5, "The Memory Leak Hydra"} },
            .interactables = {
                {
                    .id = "diesel_start",
                    .nouns = { "aggregat", "dieselaggregat", "generator", "startsnor", "snor", "motor", "sikkerhetslås" },
                    .commands = {},
                    .requiresFlag = "dc_cooling",
                    .lockedText = "Sikkerhetslåsen blokkerer oppstart: 'OPPSTART KREVER AKTIV KJØLING.' Du må få i gang kjøleanlegget i vestfløyen først.",
                    .solutions = {
                        {
                            .verbs = { "start", "trekk", "dra", "rykk" },
                            .requiresItem = "",
                            .consumesItem = false,
                            .stat = "dex",
                            .dc = 13,
                            .failDamage = 3,
                            .startText = "Du setter beina vidt, tar et fast tak i startsnoren og rykker alt du har (DEX-sjekk: {roll} vs {dc})...",
                            .successText = "Aggregatet hoster, harker og dundrer i gang med et brøl som får hele rommet til å vibrere. Nødstrømmen er på.",
                            .failText = "Snoren slår tilbake som en pisk og treffer deg over fingrene (-3 HP). Aggregatet hoster og dør."
                        },
                        {
                            .verbs = { "omgå", "hack", "hacke", "overstyr", "nødstart" },
                            .requiresItem = "",
                            .consumesItem = false,
                            .stat = "int",
                            .dc = 13,
                            .failDamage = 2,
                            .startText = "Du kobler deg til servicegrensesnittet med fingrene og omgår sikkerhetslåsen manuelt, linje for linje (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Displayet blinker 'OVERRIDE OK' og aggregatet starter av seg selv, nesten høflig. Nødstrømmen er på.",
                            .failText = "Du skriver feil kommando. Displayet svarer 'NEI', og et av relèene gir deg et elektrisk støt (-2 HP)."
                        }
                    },
                    .noSolutionText = "Aggregatet står stille. Du kan prøve å STARTE det (trekk i startsnoren) eller OMGÅ sikkerhetslåsen.",
                    .alreadySolvedText = "Aggregatet går jevnt og trutt. Det er nesten behagelig å stå her, hvis du ser bort fra at du kan miste hørselen.",
                    .solvedText = "[STRØM GJENOPPRETTET] Lysene i taket flimrer og stabiliserer seg. I NOC hører du en skjerm slå seg på. Mimir noterer: 'Hjertet slår igjen.'",
                    .rewardItems = { "overklokket usb-killer" },
                    .rewardText = "Bak aggregatet har noe falt ned i vibrasjonen: en overklokket USB-killer. Du velger å ikke spørre hvorfor den ligger her.",
                    .rewardXp = 25,
                    .setsFlags = { "dc_power" },
                    .sceneryAfter = {
                        { {"aggregat", "dieselaggregat", "generator", "motor"}, "Aggregatet dunker jevnt og trutt. Sikkerhetslåsen viser 'OPPSTART: OK'. Det er første gang siden 2014 den har sagt det." }
                    }
                }
            }
        },

        // ===================== NORD: NOC =====================
        {
            .id = "noc",
            .name = "Kontrollrommet (NOC)",
            .description =
                "Et mørkt, halvsirkelformet rom med en vegg av overvåkingsskjermer som alle er grønne, bortsett fra én. Den blinker rødt og viser teksten 'CLOUD CLUSTER: AUTO-SCALING LØPSK'. "
                "Midt i rommet står en kjernesvitsj med et rot av løse patchkabler, og til siden sitter en utslitt kvinne med en iPad. Den tunge stålporten NORD er merket 'SKYMIGRERINGSHALLEN'. "
                "ØST er Databasehallen. SØR er tilbake til hovedgangen.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "dc_hall" },
                { "øst",  "db_hall",        "", "En åpen dør hvor det lukter av gammelt SQL og gjeld." },
                { "nord", "mainframe_hall", "mainframe_door", "En tung stålport merket 'SKYMIGRERINGSHALLEN - KUN AUTORISERT DRIFT'. Noe stort puster på innsiden." }
            },
            .items = { "molotov-dokumentasjon" },
            .scenery = {
                { {"skjermer", "dashbord", "overvåking", "statuspanel"},
                  "En vegg av dashbord som alle er grønne. Alle unntatt ett. Statuspanelet viser tre linjer: KJØLING, STRØM, NETT. Rekkefølgen er viktig: "
                  "nett får ikke strøm før aggregatet går, og aggregatet går ikke før kjølingen er på." },
                { {"svitsj", "kjernesvitsj", "patchpanel", "kabler"},
                  "En kjernesvitsj på størrelse med et kjøleskap, med hundre porter og ett hull der en kabel har falt ut. Bak svitsjen ligger et kabelrot som ingen har turt å nøste opp. "
                  "Svitsjen får strøm når aggregatet går. Du trenger en kabel til å KOBLE mellom to porter." },
                { {"pult", "bord", "flaske"}, "Pulten er dekket av tomme energidrikkbokser og en brennbar flaske med gule post-it-lapper surret rundt halsen. Hun påstår at det bare er 'tørket rens'." },
                { {"ipad", "alarm"}, "En iPad hvor en alarm har gått uavbrutt siden torsdag. Hun trykker på kvitter-knappen annenhver halvminutt, og det virker nesten som en meditasjonsøvelse." }
            },
            .npcFactories = { createExhaustedSre },
            .interactables = {
                {
                    .id = "noc_switch",
                    .nouns = { "svitsj", "kjernesvitsj", "patchpanel", "kabel", "kabler" },
                    .commands = {},
                    .requiresFlag = "dc_power",
                    .lockedText = "Kjernesvitsjen er helt død. Det hjelper lite å koble kabler før nødstrømmen (dieselaggregatet i østfløyen) er i gang.",
                    .solutions = {
                        {
                            .verbs = { "koble", "patch", "plugg", "kople", "sett" },
                            .requiresItem = "piskende patchkabel mk.ii",
                            .consumesItem = false,
                            .stat = "int",
                            .dc = 11,
                            .failDamage = 2,
                            .startText = "Du setter den piskende patchkabelen mellom to porter. Den vrir seg i hånden din som en levende ting, men finner veien selv (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Kabelen klikker på plass med et lite, tilfreds *klikk*, og et stort, grønt lys tennes i svitsjen. Nettet er tilbake.",
                            .failText = "Kabelen biter deg i tommelen (-2 HP). Du mister koblingen og må begynne på nytt."
                        },
                        {
                            .verbs = { "koble", "patch", "plugg", "kople", "sett" },
                            .requiresItem = "gammel cat5-kabel",
                            .consumesItem = true,
                            .stat = "int",
                            .dc = 13,
                            .failDamage = 2,
                            .startText = "Du sjekker portene to ganger, kutter Cat5-kabelen til passe lengde og kobler den manuelt (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Etter litt fikling lyser ett enkelt grønt lys opp. Cat5-kabelen gir opp ånden og smelter sammen med svitsjen. Nettet er tilbake.",
                            .failText = "Du krysser to ledninger, og en liten, trist røyksky stiger fra svitsjen (-2 HP). Kabelen er fortsatt hel. Prøv igjen."
                        }
                    },
                    .noSolutionText = "Svitsjen mangler en kabel. Det er et lite, åpent hull i en av portene. Du trenger noe å KOBLE med. SRE-en ved siden av mumler noe om Serverkirkegården.",
                    .alreadySolvedText = "Svitsjen lyser grønt. Hundre små lys blinker i takt med noe som ligner pust.",
                    .solvedText = "[NETT GJENOPPRETTET] Alle skjermene i NOC går grønne, unntatt den ene. Den blir rød, så svart. Så åpner den tunge stålporten mot NORD seg sakte med et dypt, mekanisk gisp. Noe stort har våknet.",
                    .rewardItems = { "zero-trust rustning" },
                    .rewardText = "SRE-en ser opp for første gang på flere dager. «Zero Trust,» sier hun matt, og skyver en rustning over gulvet mot deg. «Stol ikke på noen. Heller ikke den.»",
                    .rewardXp = 30,
                    .setsFlags = { "dc_network", "unlock_door:mainframe_door" },
                    .sceneryAfter = {
                        { {"skjermer", "dashbord", "overvåking", "statuspanel"}, "Alle linjene er grønne: KJØLING, STRØM, NETT. Alle unntatt MAINFRAME, som nå viser 'UTENFOR KONTROLL (KUN ROOT)'. Den tunge porten mot nord står åpen." },
                        { {"svitsj", "kjernesvitsj", "patchpanel", "kabler"}, "Svitsjen lyser jevnt grønt. Det er nesten beroligende å se på, hvis du ignorerer lyden fra rommet bak porten." }
                    }
                }
            }
        },

        // ===================== VALGFRI BOSS: BOBBY TABLES =====================
        {
            .id = "db_hall",
            .name = "Databasehallen",
            .description =
                "Rekke på rekke av skap merket PROD, PROD-REPLIKA, PROD-REPLIKA-2 og TEST (som også er prod). Gulvet er dekket av utskrifter fra gamle spørringer, "
                "og på veggen har noen malt «SELECT * FROM livet WHERE ansvar = 0» i store, svarte bokstaver. Luften lukter av gammelt SQL og tapt data. VEST er tilbake til NOC.",
            .discoveryXP = 15,
            .exits = {
                { "vest", "noc" }
            },
            .items = { "løs side (iptables -j drop)", "grønn monster", "løs side (drop database prod;)" },
            .scenery = {
                { {"skap", "prod", "databaser"}, "Hvert skap er merket med et navn som en gang var forskjellig fra de andre: PROD, PROD-REPLIKA, PROD-REPLIKA-2, TEST, TEST-ENDELIG, FRAMTIDENS-PROD. Alle peker på den samme databasen. På prod-skapet henger en gammel perm merket 'endringslogg'." },
                { {"utskrifter", "gulv", "papir"}, "Utskrifter av SQL-spørringer med røde streker over. Én av dem er signert 'Bobby'. Under navnet står det: 'Jeg trodde input var rent.'" },
                { {"vegg", "maling", "graffiti"}, "«SELECT * FROM livet WHERE ansvar = 0». Under står det med mindre bokstaver: «0 rows returned.»" },
                { {"endringslogg", "logg", "perm"}, "En slitt mappe merket 'DB-MIGRERING 2007: FRA FLATFIL TIL SQL'. På siste side har noen skriblet i panikk: 'Vi migrerte hele personalregisteret fra EDB-arkivet i natt! Dessverre glemte konsulentene å validere tekstfeltene, og den nye praktikanten har visst et spesialtegn i etternavnet sitt. Alt går sikkert fint.'"}
            },
            .fixedMonsterLevel = 4,
            .fixedMonsterName = "Bobby Tables (The Dropper of Databases)"
        },

        // ===================== FINALEN: STORMASKINHALLEN =====================
                // ===================== FINALEN: SKY-MIGRERINGSHALLEN =====================
        {
            .id = "mainframe_hall",
            .name = "Skymigreringshallen",
            .description =
                "En katedralhøy hall hvor taket forsvinner i et blendende, kunstig hvitt lys. "
                "I midten svever et kolossalt, ustabilt uvær av sammenvevde Kubernetes-clustere, "
                "lekke Docker-containere og glødende fiberkabler som suger til seg all strømmen fra aggregatet. "
                "Veggene er dekket av arkitekturdiagrammer fra konsulenter som for lengst har fakturert ferdig. "
                "Porten SØR fører tilbake til NOC. En smal, forsterket dør NORD leder videre.",
            .discoveryXP = 25,
            .exits = {
                { "sør",  "noc",        "mainframe_door" },
                { "nord", "root_vault", "", "En smal, tykk dør bak sky-uværet, merket 'DRIFTSHVELV - KUN FOR DE SOM RYDDER OPP'." }
            },
            .scenery = {
                { {"sky", "cluster", "kubernetes", "docker", "uvær"},
                  "En mislykket 'lift-and-shift'-migrering fra 2022. Noen tok hele den gamle, råtne kodebasen "
                  "og pakket den inn i 4 000 mikroservices som nå krangler om minnet i en evig auto-scaling-løkke." },
                { {"diagrammer", "vegg", "etiketter"},
                  "Store, glansede arkitekturtegninger med piler mot en sky merket 'SERVERLESS (BILLIG OG ENKELT!)'. "
                  "Under har Per fra drift skrevet med rød tusj: 'Løpende skyregning: 480 000 kr/timen. Ingen tør å skru av.'" }
            },
            .fixedMonsterLevel = 5,
            .fixedMonsterName = "The Cloud Migration Demon"
        },

        {
            .id = "root_vault",
            .name = "Driftshvelvet",
            .description =
                "Et lite, kjølig rom bak serverhallen, isolert med kobbernett i veggene for å holde "
                "både trådløse signaler og selgere fra sky-leverandører ute. Midt på gulvet står en sikret "
                "stålkasse på gløtt, og en tung, gulnet konvolutt ligger oppå en stabel med ubetalte skyfakturaer. "
                "SØR er tilbake til Skymigreringshallen.",
            .discoveryXP = 25,
            .exits = {
                { "sør", "mainframe_hall" }
            },
            .items = { "air-gapped serverkabinett", "ståldørnøkkel", "løs side (sudo)", "svart hull-brygg" },
            .scenery = {
                { {"kasse", "stålkasse", "hvelv"},
                  "Hvelvet var tydeligvis åpent før du kom. Konsulentene tok med seg PowerPoint-lisensene sine og lot det faktiske driftsutstyret ligge." },
                { {"kobbernett", "vegg", "vegger"},
                  "Et tett kobbernett i veggene, et Faraday-bur. Ingen signaler kommer inn eller ut. For første gang på lenge er mobilen din stille." },
                { {"fakturaer", "konvolutt", "lapp"},
                  "Oppå en bunke astronomiske fakturaer fra 'CloudCorp' ligger en lapp fra Per: "
                  "'Skyen er bare noen andres datamaskin. Hvis du vil stoppe galskapen og få tak i root-kortet til de øverste etasjene, "
                  "må du helt ned i U3 (The Legacy Basement). Jeg la igjen ståldørnøkkelen her. - Per'" }
            },
            .safeZone = true
        }
    };
    return rooms;
}
