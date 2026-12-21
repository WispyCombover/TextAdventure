#include "RoomBlueprint.h"
#include "NPC.h"

const std::vector<RoomBlueprint>& getFloorU2Rooms() {
    static const std::vector<RoomBlueprint> rooms = {
        {
            .id = "stairwell_u2",
            .name = "Trappegangen - U2",
            .description =
                "Du befinner deg to etasjer under bakken. Betongveggene er kalde, og luften lukter tørt av gammelt "
                "papir og støv. En tung ståldør med skiltet 'PAPIRARKIVET' leder INN til arkivet. "
                "Skriv 'trapp' eller 'etasje' for å gå til en annen etasje.",
            .discoveryXP = 5,
            .exits = {
                { "inn", "archive_gate", "", "Døren inn til Papirarkivet." }
            },
            .scenery = {
                { {"skilt", "ståldør"}, "På ståldøren henger et falmet skilt: 'PAPIRARKIVET – Ingen adgang uten skriftlig rekvisisjon'." }
            }
        },
        {
            .id = "archive_gate",
            .name = "Papirarkivet - inngangen",
            .description =
                "Du står i et lavloftet betongrom rett innenfor trappegangen. Foran deg strekker et arkiv seg inn i "
                "mørket: rekke på rekke av grå stålhyller, fylt med mapper ingen har åpnet siden forrige revisjon. "
                "På veggen henger et skilt: 'ARKIVET – kun for autorisert personell. Alle henvendelser må leveres "
                "skriftlig i tre eksemplarer.' Bak en liten pult ved inngangen sitter det en ung mann. "
                "Seks ganger fører videre: FINAL, BAK, FINAL_ENDELIG, TMP, OLD og FINAL2. "
                "Døren UT leder tilbake til trappegangen.",
            .discoveryXP = 10,
            .exits = {
                { "final", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "bak", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final_endelig", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "tmp", "archive_1", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "old", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final2", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "ut", "stairwell_u2", "", "Døren tilbake til trappegangen i U2." }
            },
            .scenery = {
                { {"skilt", "vegg"}, "Under reglene om tre eksemplarer har noen risset inn med nøkkel: 'Alt starter som et midlertidig utkast (TMP).'" }
            },
            .npcFactories = { createPraktikant }
        },
        {
            .id = "archive_lost",
            .name = "Papirarkivet - Blindvei i §14-fløyen",
            .description =
                "Du har gått i ring i det som føles som en halv arbeidsdag blant endeløse hyller med umerkede "
                "ringpermer. På gulvet ligger en bunke gamle dokumenter. Lufta er tett av papirstøv, og du hører "
                "noe rasle aggressivt mellom reolene før du endelig skimter lyset fra inngangspartiet mot UT.",
            .discoveryXP = 2,
            .exits = {
                { "ut", "archive_gate", "", "En trang passasje som leder deg tilbake til inngangen av arkivet." }
            },
            .scenery = {
                { {"ringpermer", "hyller"}, "Hyllene er fulle av permer merket 'Diverse 1997–2003'. Ingenting her er til noen hjelp." },
                { {"dokumenter", "bunke", "gamle dokumenter"}, "Blant stabelen av de gamle dokumentene finner du noen gulnede sammenstiftede notater merket 'STRENGT KONFIDENSIELT (1999)'.", "mimir sikkerhetsrevisjon" }
            },
            .monsterChancePercent = 60,
            .monsterPool = {
                {2, "The Paper Jam"},
                {3, "Stale Backup Tape"},
                {3, "final_v3_ENDELIG(2).docx"}
            }
        },
        {
            .id = "archive_1",
            .name = "Papirarkivet - Skannerhjørnet",
            .description =
                "Gangen åpner seg mot et hjørne der noen har satt opp en flatbedskanner fra tidlig 2000-tall. "
                "Den står på og viser det samme dokumentet i en evig loop. Rundt den ligger bunker med ferdig "
                "skannede mapper, alle merket 'SKAL MAKULERES ETTER SKANNING'. Ingen har makulert noe. "
                "Gangene fortsetter i seks retninger. Noen har skrevet navnene med sprittusj på hyllekanten: FINAL2, TMP, OLD, FINAL_ENDELIG, BAK og FINAL.",
            .discoveryXP = 3,
            .exits = {
                { "final2", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "tmp", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "old", "archive_2", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final_endelig", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "bak", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." }
            },
            .items = { "arkivperm" },
            .scenery = {
                { {"skanner", "flatbedskanner"},
                  "En Epson-skanner fra 2003. Skjermen viser «Side 1 av 4000. Estimert tid: 11 år.» "
                  "Under skannerlokket finner du en diskett som noen har glemt der.",
                  "diskett" },
                { {"bunker", "mapper"},
                  "Du blar i en av bunkene. Nederst finner du en dokumentmappe merket 'final_v2_NY_ENDELIG'. "
                  "På innsiden står det med rød tusj: 'Først kladden (TMP), så det gamle (OLD), så backupen (BAK) "
                  "– før noe som helst blir FINAL!'",
                  "dokumentmappe" }
            }
        },
        {
            .id = "archive_2",
            .name = "Papirarkivet - Hullkortrekkene",
            .description =
                "Her er hyllene lave og dype, fulle av hullkort med gummistrikk rundt hver bunke. "
                "Et tykt støvlag ligger over alt som en dyne, og det rasler et sted bak deg. Det er sikkert bare trekk. "
                "Det er de samme seks gangene her også, merket OLD, FINAL_ENDELIG, FINAL, FINAL2, TMP og BAK.",
            .discoveryXP = 3,
            .exits = {
                { "old", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final_endelig", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final2", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "tmp", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "bak", "archive_3", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." }
            },
            .scenery = {
                { {"hullkort", "bunke"},
                  "Hullkort sortert etter en metode som sist ble forstått i 1987. På det øverste står det «IKKE STOKK». "
                  "Noen har stokket. Du finner ett kort som har falt ned på gulvet.",
                  "hullkort" },
                { {"hylle", "reol"},
                  "Under en bunke finner du en rusten stiftemaskin. Den ser ut til å ha holdt sammen hele hylla.",
                  "stiftemaskin" }
            },
            .monsterChancePercent = 50,
            .monsterPool = {
                {2, "The Paper Jam"},
                {2, "The Jira Ticket Overlord"}
            }
        },
        {
            .id = "archive_3",
            .name = "Papirarkivet - Ansattarkivet",
            .description =
                "Personalmapper står i pene rader, sortert etter etternavn, så fornavn, så hvilken etasje de jobbet i, "
                "og til slutt hvem som likte hvem. Her ligger stillheten tett. Noen har tydeligvis tatt en lang "
                "lunsjpause her for veldig lenge siden. "
                "Etikettene på reolene er flekkete, men leselige: BAK, FINAL2, TMP, FINAL, OLD og FINAL_ENDELIG.",
            .discoveryXP = 3,
            .exits = {
                { "bak", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final2", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "tmp", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final", "archive_4", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "old", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final_endelig", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." }
            },
            .items = { "telefonkatalog" },
            .scenery = {
                { {"personalmapper", "mapper"},
                  "Du blar litt. De fleste inneholder en arbeidskontrakt og en lapp: «Se vedlegg». Vedlegget mangler. "
                  "Bak en av mappene sitter et utløpt ansattkort fast.",
                  "ansattkort" },
                { {"organisasjonskart", "vegg"},
                  "Et stort, kaffeflekket organisasjonskart. I toppen står det «DIREKTØR». Under står det «DIREKTØR». "
                  "Så «DIREKTØR». Det henger løst, så du tar det ned.",
                  "organisasjonskart" }
            }
        },
        {
            .id = "archive_4",
            .name = "Papirarkivet - Bånd og kassetter",
            .description =
                "Hyllene her er fylt av bånd, kassetter og VHS-er med navn som 'Q3-rapport (kopi)', 'Julebord 1994' "
                "og 'IKKE SPILL AV'. Det summer svakt fra en båndstasjon i hjørnet som står på, selv om kabelen ikke "
                "er koblet til noe. "
                "Du kjenner systemet igjen nå, selv om skiltene henger i ny rekkefølge: FINAL_ENDELIG, OLD, FINAL, BAK, FINAL2 og TMP.",
            .discoveryXP = 3,
            .exits = {
                { "final_endelig", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "old", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "bak", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final2", "archive_5", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "tmp", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." }
            },
            .scenery = {
                { {"vhs", "kassetter"},
                  "Blant stablene ligger en VHS merket 'Opplæring i brannsikkerhet (1992)'. "
                  "Du føler deg plutselig mistenkelig skyldig i noe.",
                  "vhs-kassett" },
                { {"båndstasjon"},
                  "Båndstasjonen spinner på tomgang uten strøm. Innvendig sitter det en båndkassett merket "
                  "'BACKUP (IKKE SLETT)'. Datoen er 2009.",
                  "sikkerhetskopi" }
            },
            .monsterChancePercent = 50,
            .monsterPool = {
                {3, "Stale Backup Tape"},
                {3, "final_v3_ENDELIG(2).docx"}
            }
        },
        {
            .id = "archive_5",
            .name = "Papirarkivet - Makuleringsrommet",
            .description =
                "Rommet lukter av papirstøv og noe som minner om brent kaffe. Midt på gulvet står en industriell "
                "makuleringsmaskin med tusenvis av remser strødd utover. Lenger inn kjenner du et svakt trekk, "
                "og du hører noe stort puste. "
                "Seks trange passasjer åpner seg foran deg, merket TMP, FINAL, OLD, FINAL2, BAK og FINAL_ENDELIG.",
            .discoveryXP = 3,
            .exits = {
                { "tmp", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "old", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final2", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "bak", "archive_lost", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." },
                { "final_endelig", "archive_heart", "", "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket." }
            },
            .scenery = {
                { {"makuleringsmaskin", "makulator"},
                  "Maskinen er full til randen. En ferdig pakket pose med remser står ved siden av, klar til å bli glemt.",
                  "makuleringspose" },
                { {"stempel", "skrivebord"},
                  "På et skrivebord står en rekke gummistempler: «MOTTATT», «AVSLÅTT», «UNDER BEHANDLING». "
                  "Du tar «GODKJENT».",
                  "gummistempel" },
                { {"lapp", "vegg"},
                  "En gul lapp på veggen: «Aldri kall noe FINAL hvis du fortsatt har FINAL2 og FINAL_ENDELIG igjen.» "
                  "Du tar den med deg.",
                  "post-it" }
            },
            .monsterChancePercent = 40,
            .monsterPool = {
                {3, "final_v3_ENDELIG(2).docx"},
                {3, "Stale Backup Tape"}
            }
        },
        {
            .id = "archive_heart",
            .name = "Papirarkivet - hjertet",
            .description =
                "Gangene åpner seg til en stor sirkulær hall der tusenvis av ark flyter i luften som støv i sollys. "
                "I midten står en tom reol der det tydeligvis har stått én enkelt bok. Bak reolen skimter du en tung "
                "branndør merket 'SNARVEI – TRAPPEOPPGANG', mens gangen UT leder tilbake mot inngangen.",
            .discoveryXP = 15,
            .exits = {
                { "ut", "archive_gate", "", "Gangen leder tilbake til arkivets inngang." },
                { "snarvei", "stairwell_u2", "", "En tung branndør med enveislås som leder deg rett ut i trappegangen i U2 uten å måtte gå gjennom labyrinten igjen." }
            },
            .scenery = {
                { {"reol", "hylle"},
                  "En tom hylle midt i rommet. Et merke i støvet viser at en bok på størrelse med The Mythical Man-Month "
                  "har stått her. Bak hylla har noe falt ned: en zip-disk merket 'Click of Death'.",
                  "zip-disk" },
                { {"arkivskuff", "skuff"},
                  "En liten, halvåpen metallskuff ved foten av reolen. Inni ligger en gulnet utskrift som ser ut til å "
                  "være revet ut av en gammel manual!",
                  "løs side (sudo make me a sandwich)" }
            },
            .fixedMonsterLevel = 4,
            .fixedMonsterName = "The Retention Policy"
        }
    };
    return rooms;
}
