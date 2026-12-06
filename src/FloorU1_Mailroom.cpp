#include "RoomBlueprint.h"
#include "NPC.h"

const std::vector<DoorBlueprint>& getFloorU1Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "u1_main" },
        { .id = "u1_cage", .locked = true, .keyName = "7331" }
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
                { {"esker", "fraktseddel", "reoler"}, "Du blar gjennom en bunt med krøllete fraktsedler som henger på en clipboard. På en rød lapp merket 'VERDIBUR' står koden: 7331." }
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
            .items = { "ritalin-resept", "løs side (chmod 777)", "hms-manual u3" },
            .scenery = {
                { {"pappeske", "eske"}, "En uåpnet eske fra Komplett Bedrift. Oppi ligger en pent brukt anti-statisk armlenke!", "anti-statisk armlenke" }
            }
        },
        {
            .id = "loading_bay",
            .name = "Varemottaket & Lasterampen",
            .description = "Et kaldt betongrom med en stor, lukket kjøreport ut mot bakgården. Langs veggene står europaller stablet i høyden, en rusten pallejekk og ruller med bobleplast. I hjørnet mellom to paller knurrer noe illevarslende over en åpnet pappeske. Ekspedisjonen ligger tilbake mot VEST.",
            .discoveryXP = 10,
            .exits = {
                { "vest", "mailroom_hub" }
            },
            .items = { "rekommandert pakke" },
            .scenery = {
                { {"pallejekk"}, "En gul pallejekk med ett flatt hjul. Den ser ut som et effektivt, men svært upraktisk nærkampvåpen." },
                { {"bobleplast"}, "En halvfull rull med bobleplast. Det kribler i fingrene etter å smelle et par bobler. Tykk nok til å fore en jakke eller hettegenser med!" }
            },
            .fixedMonsterLevel = 3,
            .fixedMonsterName = "Packet Loss Gremlin"
        }
    };
    return rooms;
}
