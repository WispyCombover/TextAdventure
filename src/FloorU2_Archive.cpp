#include "RoomBlueprint.h"
#include "NPC.h"
#include <string>
#include <utility>
#include <vector>

namespace {

const std::vector<std::string> kCorrectPath = {
    "tmp", "old", "bak", "final", "final2", "final_endelig"
};

const std::vector<std::vector<std::string>> kDisplayOrders = {
    { "final", "bak", "final_endelig", "tmp", "old", "final2" },           // Gate   (step 0 → tmp)
    { "final2", "tmp", "old", "final_endelig", "bak", "final" },           // Room 1 (step 1 → old)
    { "old", "final_endelig", "final", "final2", "tmp", "bak" },           // Room 2 (step 2 → bak)
    { "bak", "final2", "tmp", "final", "old", "final_endelig" },           // Room 3 (step 3 → final)
    { "final_endelig", "old", "final", "bak", "final2", "tmp" },           // Room 4 (step 4 → final2)
    { "tmp", "final", "old", "final2", "bak", "final_endelig" }            // Room 5 (step 5 → final_endelig)
};

std::string formatSignList(const std::vector<std::string>& order)
{
    std::string res;
    for (size_t i = 0; i < order.size(); ++i) {
        std::string upper = order[i];
        for (char& c : upper)
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

        res += upper;
        if (i + 2 < order.size())
            res += ", ";
        else if (i + 2 == order.size())
            res += " og ";
    }
    return res;
}

const char* kExitTemplates[] = {
    "Gangene fortsetter i seks retninger. Noen har skrevet navnene med sprittusj på hyllekanten: ",
    "Det er de samme seks gangene her også, merket ",
    "Etikettene på reolene er flekkete, men leselige: ",
    "Du kjenner systemet igjen nå, selv om skiltene henger i ny rekkefølge: ",
    "Seks trange passasjer åpner seg foran deg, merket "
};

struct JunctionScenery {
    std::vector<std::string> aliases;
    std::string text;
    std::string hidden;   // empty = no hidden item
};

struct JunctionDef {
    std::string name;
    std::string description;
    std::vector<JunctionScenery> scenery;
    std::vector<std::string> items;
    int monsterChance = 0;
    std::vector<std::pair<int, std::string>> monsterPool;
};

const std::vector<JunctionDef>& junctions()
{
    static const std::vector<JunctionDef> defs = {
        {
            .name = "Papirarkivet - Skannerhjørnet",
            .description =
                "Gangen åpner seg mot et hjørne der noen har satt opp en flatbedskanner fra tidlig 2000-tall. "
                "Den står på og viser det samme dokumentet i en evig loop. Rundt den ligger bunker med ferdig "
                "skannede mapper, alle merket 'SKAL MAKULERES ETTER SKANNING'. Ingen har makulert noe.",
            .scenery = {
                {
                    {"skanner", "flatbedskanner"},
                    "En Epson-skanner fra 2003. Skjermen viser «Side 1 av 4000. Estimert tid: 11 år.» "
                    "Under skannerlokket finner du en diskett som noen har glemt der.",
                    "diskett"   //Diskett bør vel også kunne leses, dersom man finner en USB-3.5" diskettstasjon? Legacy basement? Hva skal denne inneholde?
                },
                {
                    {"bunker", "mapper"},
                    "Du blar i en av bunkene. Nederst finner du en dokumentmappe merket 'final_v2_NY_ENDELIG'. "
                    "På innsiden står det med rød tusj: 'Først kladden (TMP), så det gamle (OLD), så backupen (BAK) "
                    "– før noe som helst blir FINAL!'",
                    "dokumentmappe"
                }
            },
            .items = { "arkivperm" }
        },
        {
            .name = "Papirarkivet - Hullkortrekkene",
            .description =
                "Her er hyllene lave og dype, fulle av hullkort med gummistrikk rundt hver bunke. "
                "Et tykt støvlag ligger over alt som en dyne, og det rasler et sted bak deg. Det er sikkert bare trekk.",
            .scenery = {
                {
                    {"hullkort", "bunke"},
                    "Hullkort sortert etter en metode som sist ble forstått i 1987. På det øverste står det «IKKE STOKK». "
                    "Noen har stokket. Du finner ett kort som har falt ned på gulvet.",
                    "hullkort"
                },
                {
                    {"hylle", "reol"},
                    "Under en bunke finner du en rusten stiftemaskin. Den ser ut til å ha holdt sammen hele hylla.",
                    "stiftemaskin"
                }
            },
            .monsterChance = 50,
            .monsterPool = {
                {2, "The Paper Jam"},
                {2, "The Jira Ticket Overlord"}
            }
        },
        {
            .name = "Papirarkivet - Ansattarkivet",
            .description =
                "Personalmapper står i pene rader, sortert etter etternavn, så fornavn, så hvilken etasje de jobbet i, "
                "og til slutt hvem som likte hvem. Her ligger stillheten tett. Noen har tydeligvis tatt en lang "
                "lunsjpause her for veldig lenge siden.",
            .scenery = {
                {
                    {"personalmapper", "mapper"},
                    "Du blar litt. De fleste inneholder en arbeidskontrakt og en lapp: «Se vedlegg». Vedlegget mangler. "
                    "Bak en av mappene sitter et utløpt ansattkort fast.",
                    "ansattkort"
                },
                {
                    {"organisasjonskart", "vegg"},
                    "Et stort, kaffeflekket organisasjonskart. I toppen står det «DIREKTØR». Under står det «DIREKTØR». "
                    "Så «DIREKTØR». Det henger løst, så du tar det ned.",
                    "organisasjonskart"
                }
            },
            .items = { "telefonkatalog" }
        },
        {
            .name = "Papirarkivet - Bånd og kassetter",
            .description =
                "Hyllene her er fylt av bånd, kassetter og VHS-er med navn som 'Q3-rapport (kopi)', 'Julebord 1994' "
                "og 'IKKE SPILL AV'. Det summer svakt fra en båndstasjon i hjørnet som står på, selv om kabelen ikke "
                "er koblet til noe.",
            .scenery = {
                {
                    {"vhs", "kassetter"},
                    "Blant stablene ligger en VHS merket 'Opplæring i brannsikkerhet (1992)'. "
                    "Du føler deg plutselig mistenkelig skyldig i noe.",
                    "vhs-kassett"       //Bør denne kunne spilles ved hjelp av noe utstyr fra Legacy Basement?
                },
                {
                    {"båndstasjon"},
                    "Båndstasjonen spinner på tomgang uten strøm. Innvendig sitter det en båndkassett merket "
                    "'BACKUP (IKKE SLETT)'. Datoen er 2009.",
                    "sikkerhetskopi"
                }
            },
            .monsterChance = 50,
            .monsterPool = {
                {3, "Stale Backup Tape"},
                {3, "final_v3_ENDELIG(2).docx"}
            }
        },
        {
            .name = "Papirarkivet - Makuleringsrommet",
            .description =
                "Rommet lukter av papirstøv og noe som minner om brent kaffe. Midt på gulvet står en industriell "
                "makuleringsmaskin med tusenvis av remser strødd utover. Lenger inn kjenner du et svakt trekk, "
                "og du hører noe stort puste.",
            .scenery = {
                {
                    {"makuleringsmaskin", "makulator"},
                    "Maskinen er full til randen. En ferdig pakket pose med remser står ved siden av, klar til å bli glemt.",
                    "makuleringspose"
                },
                {
                    {"stempel", "skrivebord"},
                    "På et skrivebord står en rekke gummistempler: «MOTTATT», «AVSLÅTT», «UNDER BEHANDLING». "
                    "Du tar «GODKJENT».",
                    "gummistempel"
                },
                {
                    {"lapp", "vegg"},
                    "En gul lapp på veggen: «Aldri kall noe FINAL hvis du fortsatt har FINAL2 og FINAL_ENDELIG igjen.» "
                    "Du tar den med deg.",
                    "post-it"
                }
            },
            .monsterChance = 40,
            .monsterPool = {
                {3, "final_v3_ENDELIG(2).docx"},
                {3, "Stale Backup Tape"}
            }
        }
    };
    return defs;
}

void addAisles(RoomBlueprint& r, size_t stepIndex, const std::string& nextId)
{
    const std::string& correctDir = kCorrectPath[stepIndex];
    for (const auto& dir : kDisplayOrders[stepIndex]) {
        const std::string target = (dir == correctDir) ? nextId : std::string("archive_lost");
        r.exits.push_back({
            dir,
            target,
            "",
            "En smal gang mellom to reoler. Etiketten er håndskrevet og delvis utvisket."
        });
    }
}

} // namespace

const std::vector<RoomBlueprint>& getFloorU2Rooms()
{
    static const std::vector<RoomBlueprint> rooms = [] {
        std::vector<RoomBlueprint> v;

        // Trappegangen i U2
        {
            RoomBlueprint stairs;
            stairs.id = "stairwell_u2";
            stairs.name = "Trappegangen - U2";
            stairs.description =
                "Du befinner deg to etasjer under bakken. Betongveggene er kalde, og luften lukter tørt av gammelt "
                "papir og støv. En tung ståldør med skiltet 'PAPIRARKIVET' leder INN til arkivet. "
                "Skriv 'trapp' eller 'etasje' for å gå til en annen etasje.";
            stairs.discoveryXP = 5;
            stairs.exits.push_back({ "inn", "archive_gate", "", "Døren inn til Papirarkivet." });
            stairs.scenery.push_back({
                {"skilt", "ståldør"},
                "På ståldøren henger et falmet skilt: 'PAPIRARKIVET – Ingen adgang uten skriftlig rekvisisjon'."
            });
            v.push_back(std::move(stairs));
        }

        // Inngangen = steg 0 (riktig utgang: "tmp")
        {
            RoomBlueprint gate;
            gate.id = "archive_gate";
            gate.name = "Papirarkivet - inngangen";
            gate.description =
                "Du står i et lavloftet betongrom rett innenfor trappegangen. Foran deg strekker et arkiv seg inn i "
                "mørket: rekke på rekke av grå stålhyller, fylt med mapper ingen har åpnet siden forrige revisjon. "
                "På veggen henger et skilt: 'ARKIVET – kun for autorisert personell. Alle henvendelser må leveres "
                "skriftlig i tre eksemplarer.' Bak en liten pult ved inngangen sitter det en ung mann. "
                "Seks ganger fører videre: " + formatSignList(kDisplayOrders[0]) + ". "
                "Døren UT leder tilbake til trappegangen.";
            gate.discoveryXP = 10;
            addAisles(gate, 0, "archive_1");
            gate.exits.push_back({ "ut", "stairwell_u2", "", "Døren tilbake til trappegangen i U2." });
            gate.scenery.push_back({
                {"skilt", "vegg"},
                "Under reglene om tre eksemplarer har noen risset inn med nøkkel: 'Alt starter som et midlertidig utkast (TMP).'"
            });
            gate.npcFactories = { createPraktikant };
            v.push_back(std::move(gate));
        }

        // Strafferom når man går feil i labyrinten
        {
            RoomBlueprint lost;
            lost.id = "archive_lost";
            lost.name = "Papirarkivet - Blindvei i §14-fløyen";
            lost.description =
                "Du har gått i ring i det som føles som en halv arbeidsdag blant endeløse hyller med umerkede "
                "ringpermer. På gulvet ligger en bunke gamle dokumenter. Lufta er tett av papirstøv, og du hører"
                "noe rasle aggressivt mellom reolene før du endelig skimter lyset fra inngangspartiet mot UT.";
            lost.discoveryXP = 2;
            lost.monsterChancePercent = 60;
            lost.monsterPool = {
                {2, "The Paper Jam"},
                {3, "Stale Backup Tape"},
                {3, "final_v3_ENDELIG(2).docx"}
            };
            lost.exits.push_back({
                "ut",
                "archive_gate",
                "",
                "En trang passasje som leder deg tilbake til inngangen av arkivet."
            });
            lost.scenery.push_back({
                {"ringpermer", "hyller"},
                "Hyllene er fulle av permer merket 'Diverse 1997–2003'. Ingenting her er til noen hjelp.",
            });
            lost.scenery.push_back({
                {"dokumenter", "bunke", "gamle dokumenter"}, "Blant stabelen av de gamle dokumentene finner du noen gulnede sammenstiftede notater merket 'STRENGT KONFIDENSIELT (1999)'.", "mimir sikkerhetsrevisjon"
            });
            v.push_back(std::move(lost));
            
        }

        // Gang 1–5
        const auto& defs = junctions();
        for (size_t k = 1; k <= defs.size(); ++k) {
            const JunctionDef& def = defs[k - 1];
            RoomBlueprint r;
            r.id = "archive_" + std::to_string(k);
            r.name = def.name;
            r.description = def.description + " " + kExitTemplates[k - 1] + formatSignList(kDisplayOrders[k]) + ".";
            r.discoveryXP = 3;
            r.items = def.items;

            for (const auto& s : def.scenery)
                r.scenery.push_back({ s.aliases, s.text, s.hidden });

            r.monsterChancePercent = def.monsterChance;
            r.monsterPool = def.monsterPool;

            const std::string next = (k < defs.size())
                ? "archive_" + std::to_string(k + 1)
                : std::string("archive_heart");

            addAisles(r, k, next);
            v.push_back(std::move(r));
        }

        // Arkivets sentrum (bossfight + snarvei + ekstra loot)
        {
            RoomBlueprint heart;
            heart.id = "archive_heart";
            heart.name = "Papirarkivet - hjertet";
            heart.description =
                "Gangene åpner seg til en stor sirkulær hall der tusenvis av ark flyter i luften som støv i sollys. "
                "I midten står en tom reol der det tydeligvis har stått én enkelt bok. Bak reolen skimter du en tung "
                "branndør merket 'SNARVEI – TRAPPEOPPGANG', mens gangen UT leder tilbake mot inngangen.";
            heart.discoveryXP = 15;
            heart.fixedMonsterLevel = 4;
            heart.fixedMonsterName = "The Retention Policy";
            heart.exits.push_back({ "ut", "archive_gate", "", "Gangen leder tilbake til arkivets inngang." });
            heart.exits.push_back({
                "snarvei",
                "stairwell_u2",
                "",
                "En tung branndør med enveislås som leder deg rett ut i trappegangen i U2 uten å måtte gå gjennom labyrinten igjen."
            });
            heart.scenery.push_back({
                {"reol", "hylle"},
                "En tom hylle midt i rommet. Et merke i støvet viser at en bok på størrelse med The Mythical Man-Month "
                "har stått her. Bak hylla har noe falt ned: en zip-disk merket 'Click of Death'.",
                "zip-disk"
            });
            heart.scenery.push_back({
                {"arkivskuff", "skuff"},
                "En liten, halvåpen metallskuff ved foten av reolen. Inni ligger en gulnet utskrift som ser ut til å "
                "være revet ut av en gammel manual!",
                "løs side (sudo make me a sandwich)"
            });
            v.push_back(std::move(heart));
        }

        return v;
    }();

    return rooms;
}