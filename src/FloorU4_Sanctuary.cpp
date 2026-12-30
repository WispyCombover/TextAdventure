#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>

// ===================== DØRER =====================
const std::vector<DoorBlueprint>& getFloorU4Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "u4_entrance" },
        { .id = "u4_vault_door", .locked = true, .keyName = "kun-hullkort-kompilator" }
    };
    return doors;
}

// ===================== ROM =====================
const std::vector<RoomBlueprint>& getFloorU4Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

        // ===================== 1. TRAPPEGANGEN - U4 =====================
        {
            .id = "stairwell_u4",
            .name = "Trappegangen - U4 (Den glemte bunnen)",
            .description =
                "Trappen slutter her i et lavloftet betongkammer som ikke står oppført på noen branninstruks. "
                "Foran deg står en tung, naglebeslått ståldør merket med et gulnet emaljeskilt: 'U4 – STENGT'. "
                "Over døren henger en halvveis revet plakat fra 1988 med en pikselert datamaskin og falmede blå striper. "
                "Luften lukter svakt av varm elektronikk, loddetinn og... oregano? Skriv 'trapp' eller 'etasje' for å gå oppover.",
            .discoveryXP = 30,
            .exits = {
                { "opp", "u3_bunker", "",
                  "Den smale ståltrappen tilbake opp til Y2K-bunkeren i U3." },
                { "inn", "u4_edb_reception", "u4_entrance",
                  "En naglebeslått ståldør merket 'U4 – EDB-SENTRALEN (1988)'. Døren står på gløtt etter at Mimir slapp taket." }
            },
            .scenery = {
                { {"plakat", "vegg", "bilde"},
                  "En halvt nedrevet reklameplakat fra 1988: 'FREMTIDENS KONTOR ER PAPIRLØST! (Med våre nye 20 MB Winchester-platelager)'. "
                  "Under den oppbrettede fliken skimter du 'U4 – STENGT'." },
                { {"dør", "ståldør", "lås"},
                  "En solid ståldør med messingskilt: 'EDB-AVDELINGEN – KUN AUTORISERTE OPERATØRER. Ingen adgang for HR eller eksterne rådgivere.'" }
            }
        },

        // ===================== 2. EDB-SENTRALEN 1988 (HUB) =====================
        {
            .id = "u4_edb_reception",
            .name = "EDB-sentralen (Anno 1988)",
            .description =
                "Du trår inn i en perfekt bevart tidskapsel fra 1988. Veggene er kledd i trepanel og beige akustikkplater, "
                "og langs gulvet står rekker med grønne og ravfargede CRT-terminaler som lyser med et varmt, beroligende skjær. "
                "Ikke en eneste Jira-ticket, Slack-ping eller kalenderinvitasjon finnes her nede. "
                "Mot VEST leder en glassdør inn til Hullkort- & Telex-salen, mot ØST høres knitringen fra et radioapparat "
                "i EDB-pauserommet, og mot NORD vokter en tung arkivdør inngangen til Gullarkivet. Utgangen er mot SØR.",
            .discoveryXP = 25,
            .exits = {
                { "sør",  "stairwell_u4",      "u4_entrance" },
                { "vest", "u4_punchcard_hall", "",
                  "En svingdør merket 'HULLKORTLESER, LINJESKRIVERE & TELEX'." },
                { "øst",  "u4_breakroom_1988", "",
                  "En åpen dør der lyden av P1 fra 80-tallet og duften av nytraktet kaffe siver ut." },
                { "nord", "u4_amber_vault",    "u4_vault_door",
                  "En tung brannsikker dør merket 'KILDEKODE-HVELVET (1988)'. Låsen styres av hullkortleseren i vestfløyen." }
            },
            .scenery = {
                { {"terminaler", "crt", "skjermer"},
                  "Beige Tandberg- og Norsk Data-terminaler med skarpe, ravfargede bokstaver. På hovedskjermen står det: "
                  "'SYSTEM STATUS: 100 % OPTIMAL // ANTALL MØTER SIDEN 1999: 0 // SKYKOSTNAD: 0,00 KR'." },
                { {"trepanel", "vegg", "diplom"},
                  "På veggen henger et innrammet diplom fra 1988: 'Norges mest driftssikre EDB-avdeling. Vi trenger ikke internett – vi har telex!'" }
            }
        },

        // ===================== 3. HULLKORT- & TELEX-SALEN (PUSLESPILL) =====================
        {
            .id = "u4_punchcard_hall",
            .name = "Hullkort- & Telex-salen",
            .description =
                "En sal dominert av en ruvende IBM-hullkortleser, to brummende linjeskrivere med sammenhengende "
                "matematikkpapir og en telex-maskin som tikker rolig i hjørnet. På arbeidsbordet ligger en bunke "
                "blanke hullkort og en mekanisk hullkort-stanser. Utgangen tilbake til EDB-sentralen er mot ØST.",
            .discoveryXP = 25,
            .exits = {
                { "øst", "u4_edb_reception" }
            },
            .items = { "hullet programkort (1988)" },
            .scenery = {
                { {"hullkortleser", "leser", "maskin", "ibm"},
                  "En tung, beige hullkortleser med en stor grønn 'LOAD DECK'-knapp. Et skilt på fronten sier: "
                  "'Mat inn et gyldig program-hullkort for å verifisere operatør-tilgang til Kildekode-hvelvet.'" },
                { {"telex", "linjeskriver", "papir"},
                  "Telex-maskinen skriver ut en strimmel med kontinuerlig statusrapport: 'PING TIL ODD (U3): OK // PING TIL RESTEN AV VERDEN: FRAKOBLET (OG TAKK FOR DET)'." }
            },
            .interactables = {
                {
                    .id = "u4_punchcard_compiler",
                    .nouns = { "hullkortleser", "leser", "maskin", "ibm", "hullkort", "kort" },
                    .solutions = {
                        {
                            .verbs = { "mat", "putt", "sett inn", "bruk", "kjør", "les", "stans" },
                            .requiresItem = "hullet programkort (1988)",
                            .consumesItem = false,
                            .successText =
                                "*KLAKK-SVISJ-KLAKK!* Hullkortleseren sluker det stansede kortet i rasende fart!\n"
                                "Linjeskriveren våkner til liv og hamrer ut en kvittering:\n"
                                "  > COBOL-SYNTAKS ...... GODKJENT\n"
                                "  > ANTALL RAMMEVERK ... 0\n"
                                "  > HVELVDØR (NORD) .... LÅST OPP!\n"
                                "Et tungt mekanisk *KLUNK!* høres fra døren til Kildekode-hvelvet ute i sentralen!"
                        },
                        {
                            .verbs = { "mat", "putt", "sett inn", "bruk", "kjør" },
                            .requiresItem = "hullkort",
                            .consumesItem = false,
                            .successText =
                                "Du mater inn det gamle hullkortet fra U2. Maskinen piper høflig: "
                                "'GYLDIG FORMAT, MEN FEIL SEKTOR. Bruk det stansede 1988-programkortet på bordet her!'"
                        }
                    },
                    .noSolutionText = "Hullkortleseren står klar med åpen matespalte. Plukk opp og mat inn et gyldig hullkort!",
                    .alreadySolvedText = "Hullkortleseren lyser grønt: 'PROGRAM VERIFISERT – HVELV ÅPENT'.",
                    .solvedText = "[HVELV LÅST OPP] Døren til Kildekode-hvelvet mot NORD i EDB-sentralen står nå åpen!",
                    .rewardXp = 40,
                    .setsFlags = { "u4_vault_unlocked", "unlock_door:u4_vault_door" },
                    .sceneryAfter = {
                        { {"hullkortleser", "leser", "maskin", "ibm"},
                          "Hullkortleseren lyser jevnt grønt. Programkortet er ferdig lest." }
                    }
                }
            }
        },

        // ===================== 4. EDB-PAUSEROMMET (PER FRA DRIFT + SAFE ZONE) =====================
        {
            .id = "u4_breakroom_1988",
            .name = "EDB-pauserommet (1988)",
            .description =
                "Et lunt, brunt og oransje pauserom med stripete velursofa, askebegre i ravfarget glass og en "
                "kaffetrakter som putrer fornøyd på benken. På bordet ligger en eske fra 'Peppes Pizza (1999)' "
                "ved siden av en rykende varm, nybakt hjemmelaget pizza. I sofaen sitter en avslappet mann i "
                "ullgenser og fløyelsbukse med en kaffekopp i hånden og smiler bredt. Utgangen er mot VEST.",
            .discoveryXP = 30,
            .exits = {
                { "vest", "u4_edb_reception" }
            },
            .scenery = {
                { {"kaffetrakter", "kaffe", "kanne"},
                  "En klassisk Moccamaster fra 1987. Ingen kvote, ingen kortleser, ingen kølapp – bare ekte, sterk kaffe." },
                { {"pizza", "pizzaeske", "eske", "bord"},
                  "Ved siden av den gamle 1999-esken står en rykende fersk pizza stekt i pauserommets egen hybelkomfyr. "
                  "Den ser 100 % ekte ut – null phishing." },
                { {"radio", "kassettspiller"},
                  "En Tandberg Sølvsuper som spiller lav, knitrende synthpop fra 1988." }
            },
            .npcFactories = { createPerFromOps },
            .safeZone = true,
            .liquidSource = "kaffe",
            .fillText = "Du skjenker deg en rykende varm kopp ekte 1988-kaffe fra Pers Moccamaster!"
        },
                // ===================== 5. KILDEKODE-HVELVET (BELØNNING + SEQUEL HOOK) =====================
        {
            .id = "u4_amber_vault",
            .name = "Kildekode-hvelvet & Den Eksterne Linjen",
            .description =
                "Et kjølig, brannsikkert arkivhvelv innerst i U4. Langs veggene står magnetbånd og ringpermer med "
                "den originale, håndkommenterte kildekoden til hele selskapet fra 1988. Midt på gulvet står en "
                "ravfarget terminal ved siden av en tykk, pansret sjøkabel som forsvinner rett inn i grunnfjellet "
                "mot vest. Utgangen tilbake til EDB-sentralen er mot SØR.",
            .discoveryXP = 50,
            .exits = {
                { "sør", "u4_edb_reception", "u4_vault_door" }
            },
            .items = { "gullbelagt 1988 edb-hovedkort", "koffein-singularitet (ultra nitro)" },
            .scenery = {
                { {"sjøkabel", "kabel", "fjell", "vegg"},
                  "En tykk, armert fiber- og kobberkabel merket: 'EKSTERN LINJE – DESTINASJON: DATASENTER IRLAND / STYRETS OFFSHORE-NODER'. "
                  "Den summer svakt. Det virker som om Mimir bare var én lokal node i et mye større nettverk..." },
                { {"kildekode", "permer", "magnetbånd"},
                  "Håndskrevne permer fra 1988: 'Lønn, Lager & Kaffestyring – Total størrelse: 412 KB. Kjører uten feil i 38 år.'" }
            },
            .safeZone = true
        }
    };
    return rooms;
}
