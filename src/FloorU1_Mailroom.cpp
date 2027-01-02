#include "RoomBlueprint.h"
#include "NPC.h"

const std::vector<DoorBlueprint>& getFloorU1Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "u1_main" },
        { .id = "u1_cage", .locked = true, .keyName = "7331" },
        { .id = "u1_depot_door" },
        { .id = "u1_garage_door", .locked = true, .keyName = "Toyota" }
    };
    return doors;
}

const std::vector<RoomBlueprint>& getFloorU1Rooms() {
    static const std::vector<RoomBlueprint> rooms = {
        {
            .id = "stairwell_u1",
            .name = "Trappegangen - U1",
            .description = "Du er én etasje under bakken. Veggene er kledd i gulmalte betongblokker med svarte gummimerker etter pallejekker. En dobbel svingdør merket 'POST- OG VAREMOTTAK' leder INN. Skriv 'trapp' eller 'etasje' for å bytte etasje.",
            .discoveryXP = 5,
            .exits = {
                { "inn", "mailroom_hub", "u1_main", "En slitt svingdør med glassrute forsterket med ståltråd." }
            },
            .scenery = {
                { {"skilt", "dør"}, "På døren henger et skilt: 'POSTMOTTAKET – Uavhentede pakker makuleres etter 14 dager (eller når vi trenger plassen).'" }
            }
        },
        {
            .id = "mailroom_hub",
            .name = "Postmottaket - Ekspedisjon",
            .description = "Et travelt, men merkelig folketomt mottaksrom dominert av en lang ekspedisjonsskranke, en frankeringsmaskin fra 90-tallet og en haug med gule hentelapper. Mot VEST strekker det seg høye pakkereoler, og mot ØST åpner rommet seg mot varemottaket. Døren tilbake til trappegangen er mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "sør", "stairwell_u1", "u1_main" },
                { "vest", "parcel_shelves" },
                { "øst", "loading_bay" }
            },
            .items = { "eske med stifter" },
            .scenery = {
                { {"frankeringsmaskin", "maskin"}, "En tung, grå klump av en maskin som lukter svakt av stempelsverte og overarbeid." },
                { {"hentelapper", "skranke"}, "En bunke med gule lapper. På den øverste står det: 'Forsøk på levering: 03:14. Ingen til stede på kontoret.' Bak skranken henger en tung, industriell stiftepistol på en krok.", "industriell stiftepistol" }
            },
            .npcFactories = { createMailroomClerk }
        },
                {
            .id = "parcel_shelves",
            .name = "Pakkereolene",
            .description = "Lange rader med metallhyller stappet fulle av pappesker i alle størrelser, teipruller og konvolutter merket 'KONFIDENSIELT'. Mot NORD ser du et solid gitterbur med et elektronisk kodepanel på døren. Ekspedisjonen ligger tilbake mot ØST.",
            .discoveryXP = 5,
            .exits = {
                { "øst", "mailroom_hub" },
                { "nord", "locked_cage", "u1_cage", "Et kraftig nettingbur for verdiforsendelser. Låsen styres av et kodepanel på veggen." }
            },
            .scenery = {
                { {"kodepanel"}, "Et digitalt kodepanel ved siden av gitterdøren. Displayet ber om en 4-sifret sikkerhetskode." },
                { {"esker", "fraktseddel", "reoler"}, "Du blar gjennom en bunt med krøllete fraktsedler som henger på en clipboard. På en rød lapp merket 'VERDIBUR' står koden: 7331. Under clipboarden ligger en uåpnet eske fra 'Jura Service Norge'.", "kalkfilter #404" }
            },
            .monsterChancePercent = 60,
            .monsterPool = { {2, "Packet Loss Gremlin"}, {2, "The Cookie Banner"} }
        },

        {
            .id = "locked_cage",
            .name = "Sikkerhetsburet",
            .description = "Inne i det trange nettingburet ligger de mest verdifulle forsendelsene til bedriften – mesteparten bestilt av IT-avdelingen på firmakortet og glemt under en omorganisering. Utgangen er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør", "parcel_shelves", "u1_cage" }
            },
            .items = { "ritalin-resept", "løs side (chmod 777)", "hms-manual u3", "nokia 3310 (98% batteri)" },
            .scenery = {
                { {"pappeske", "eske"}, "En uåpnet eske fra Komplett Bedrift. Oppi ligger en pent brukt anti-statisk armlenke!", "anti-statisk armlenke" }
            }
        },
        {
            .id = "loading_bay",
            .name = "Varemottaket & Lasterampen",
            .description = "Et kaldt betongrom med en stor, lukket kjøreport ut mot bakgården. Langs veggene står europaller stablet i høyden, en rusten pallejekk og ruller med bobleplast. Mot NORD fører en tung skyvedør med gul-svarte varselstriper inn til et mørkt lagerrom. Ekspedisjonen ligger tilbake mot VEST.",
            .discoveryXP = 10,
            .exits = {
                { "vest", "mailroom_hub" },
                { "nord", "u1_coffee_depot", "u1_depot_door", "En tung skyvedør i stål merket 'KARANTENELAGER – TILBAKEHOLDT AV HR & INN-KJØP'." },
                { "øst", "u1_basement_garage", "u1_garage_door", "En tung ståldør bak europallene merket 'P-KJELLER // KUN FOR FEILPARKERING'." }
            },
            .items = { "rekommandert pakke" },
            .scenery = {
                { {"kjøreport", "port", "bakgård", "garasje", "europaller"},
                  "En tung rulleport ut mot bakgården. Bak en stabel med skjeve europaller øst i rommet skimter du en tung ståldør på gløtt mot garasjeanlegget." },
                { {"pallejekk"}, "En gul pallejekk med ett flatt hjul. Den ser ut som et effektivt, men svært upraktisk nærkampvåpen." },
                { {"bobleplast"}, "En halvfull rull med bobleplast. Det kribler i fingrene etter å smelle et par bobler. Tykk nok til å fore en jakke eller hettegenser med!", "bobleplast" },
                { {"skyvedør", "dør", "varselstriper"}, "På døren mot nord henger et laminert vedtak: 'Alt importgods som bryter med kaffekvoten i HMS-rundskriv #14 oppbevares her til neste budsjettår.'" }
            },
            .fixedMonsterLevel = 3,
            .fixedMonsterName = "Packet Loss Gremlin",
            .interactables = {
                {
                    .id = "u1_garage_passage",
                    .nouns = { "kjøreport", "port", "garasje", "bakgård", "europaller", "passasje" },
                    .requiresFlag = "know_white_toyota",
                    .lockedText = "En rulleport ut mot bakgården. Du har egentlig ingen grunn til å gå ut i garasjen nå.",
                    .solutions = {
                        {
                            .verbs = { "undersøk", "inspiser", "flytt", "skyv", "åpne", "sjekk", "se" },
                            .successText = "Du husker de tusenvis av 'SV: SV: SV:'-e-postene fra 2. etasje og skyver til side europallene langs østveggen!\n"
                                           "Bak dem åpenbarer det seg en åpen ståldør merket 'P-KJELLER // KUN FOR FEILPARKERING'!"
                        }
                    },
                    .alreadySolvedText = "Passasjen bak europallene mot ØST inn til kjellergarasjen står allerede åpen.",
                    .solvedText = "[HEMMELIG ROM OPPDAGET] Du kan nå gå ØST inn i kjellergarasjen!",
                    .setsFlags = { "unlock_door:u1_garage_door" }
                }
            }
        },
        {
            .id = "u1_coffee_depot",
            .name = "Karantenelageret & Tørrvaredepotet",
            .description = "Et mørkt, støvete lagerrom uten vinduer, der luftfuktigheten lukter av papp, mugg og knuste drømmer fra innkjøpsavdelingen. Høye pallereoler ruver i halvmørket, fulle av feilbestilte ergonomi-puter og konfiskerte varer. Innerst i rommet står en europall pakket inn i tre lag svart krympeplast, voktet av en vaklende søyle med gamle innkjøpsordre. Utgangen er tilbake mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør", "loading_bay", "u1_depot_door", "Skyvedøren tilbake ut til lasterampen." }
            },
            .scenery = {
                { {"pall", "europall", "krympeplast", "varer"},
                  "En tung europall surret inn i tykk, svart industriplast og ståltråd. Gjennom en rift skimter du en sølvfarget vakuumpose merket 'KAFFEKLUBBENS NØDRASJON – 100% ARABICA (MØRKBRENT)'. Du må skjære, rive eller brenne opp plasten for å få den ut." },
                { {"reoler", "pallereoler", "esker"},
                  "Hyller fulle av feilbestillinger: 400 venstrehendte datamus, en kasse med 'Y2K-sikre' musematter og et skilt hvor det står 'Kaffekvote 2019: OVERSKREDET'." }
            },
            .fixedMonsterLevel = 3,
            .fixedMonsterName = "The Unread Jira Backlog",
            .interactables = {
                {
                    .id = "u1_coffee_pallet",
                    .nouns = { "pall", "europall", "krympeplast", "plast", "kaffe", "kaffebønner" },
                    .solutions = {
                        {
                            .verbs = { "riv", "bryt", "slit", "tving", "åpne" },
                            .stat = "str",
                            .dc = 13,
                            .failDamage = 2,
                            .startText = "Du tar tak i den tykke krympeplasten med bare hendene og drar til (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRRRRK! Plasten gir etter med et smell, og du river opp en åpning inn til pallen!",
                            .failText = "Ståltråden rundt pallen skjærer deg i håndflaten (-2 HP). Den plasten er tykkere enn budsjettrapporten."
                        },
                        {
                            .verbs = { "brenn", "tenn", "smelt", "bruk" },
                            .requiresItem = "deodorant og lighter",
                            .consumesItem = false,
                            .successText = "Du fyrer opp en kontrollert stikkflamme med deodoranten og lighteren! Krympeplasten krøller seg sammen og smelter bort på sekunder."
                        },
                        {
                            .verbs = { "skjær", "kutt", "stikk", "åpne", "bruk" },
                            .stat = "dex",
                            .dc = 11,
                            .startText = "Du bruker nøklene dine til å lirke og sage deg gjennom den stramme plasten (DEX-sjekk: {roll} vs {dc})...",
                            .successText = "Med tålmodig pirking får du laget en flenge stor nok til å dra ut innholdet!"
                        }
                    },
                    .noSolutionText = "Pallen er surret inn i armert krympeplast. Du må rive den opp med rå makt eller smelte den bort.",
                    .alreadySolvedText = "Den opprevne europallen står halvtom igjen i mørket.",
                    .solvedText = "Inne blant pallens innerste esker drar du frem en tung, vakuumpakket pose med mørkbrente kaffebønner!",
                    .rewardItems = { "vakuumpakket spesialbønne-pose" },
                    .rewardText = "[FUNNET] Du sikret deg 'vakuumpakket spesialbønne-pose'!",
                    .rewardXp = 25,
                    .sceneryAfter = {
                        { {"pall", "europall", "krympeplast", "varer"},
                          "Europallen er revet opp, og den hemmelige kaffeleveransen er hentet ut." }
                    }
                }
            }
        },
        {
            .id = "u1_basement_garage",
            .name = "Kjellergarasjen - Plass 42",
            .description = "Et kaldt, ekko-fylt garasjeavlukke under lasterampen, opplyst av ett eneste flimrende lysrør. Parkert på tvers over to plasser merket 'RESERVERT: STYRELEDEREN' står en hvit Toyota Corolla fra 1998 med nødblinken på, rustne hjulbuer og et fjell av 412 gule parkeringsbøter under vindusviskeren. Utgangen tilbake til varemottaket er mot VEST.",
            .discoveryXP = 25,
            .exits = {
                { "vest", "loading_bay" }
            },
            .scenery = {
                { {"toyota", "bil", "corolla", "hvit toyota"},
                  "En legendarisk hvit Toyota Corolla (1998) med skiltet 'BS 13370'. Under vindusviskeren blafrer 412 gule bøter fra Q-Park, og i baksetet ligger en halvspist pølse i lompe fra 2019." },
                { {"bøter", "parkeringsbøter", "skilt"},
                  "På den øverste boten står det med rød blokkskrift: 'ULOVLIG PARKERING PÅ STYRELEDERENS PLASS. FLYTT BILEN UMIDDELBART!'" }
            },
            .fixedMonsterLevel = 3,
            .fixedMonsterName = "The Unclaimed White Toyota"
        },
    };
    return rooms;
}
