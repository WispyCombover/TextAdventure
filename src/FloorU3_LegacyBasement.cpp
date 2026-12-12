#include "RoomBlueprint.h"
#include "NPC.h"
#include <string>

// WIP
// Trenger minst 3-4 rom til (kanskje old tape library, y2k bunker, abandoned break room (with ancient coffee machine) etc)
// 2-3 more interactables / small puzzles giving flavour items and/or lore
// Sparc room trenger mer interactives
// Usikker på når spilleren bør kunne nå denne etasjen, nå er monsterpoolen level 3-5...
// Trenger trolig mer loot også...
// Hidden room(s)?
// u3_parcel_drop krever "rekommandert pakke" - det må være noe annet som spilleren finner et annet sted!
// Ingen NPCer? Eller?
// Dette er en start! Dette er absolutt ikke endelig! JEg er ikke fornøyd med alt her, men tenker det er et greit utgangspunkt!

const std::vector<DoorBlueprint>& getFloorU3Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "u3_entrance" },
        { .id = "u3_sparc_door", .locked = true, .keyName = "1999" } // Låses opp med koden fra VHS-kassetten!
    };
    return doors;
}

const std::vector<RoomBlueprint>& getFloorU3Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

        // ===================== TRAPPEOPPGANG =====================
        {
            .id = "stairwell_u3",
            .name = "Trappegangen - U3",
            .description =
                "Du står helt i bunnen av byggets trappesjakt, tre etasjer under bakkenivå. "
                "Betongveggene er fuktige, og et tykt, svart knippe med koaksialkabler langs taket "
                "vibrerer med en dyp, lavfrekvent summing. Foran deg står en massiv ståldør merket "
                "'U3 – THE LEGACY BASEMENT (KUN SYSTEMARKITEKTER)'. Skriv 'trapp' eller 'etasje' for å bytte etasje.",
            .discoveryXP = 10,
            .exits = {
                { "inn", "u3_garage_lab", "u3_entrance", "En tung ståldør med flasset grønn industrimaling." }
            },
            .scenery = {
                { {"skilt", "dør", "ståldør"},
                  "På døren henger et gulnet emaljeskilt fra 1988: 'ADGANG FORBUDT FOR ØKONOMER OG KONSULENTER. "
                  "Ved brann: Redde tape-backup først, ansatte etterpå.'" },
                { {"kabler", "koaksialkabler"},
                  "Tykke, stive RG-58 koaksialkabler med BNC-kontakter. De ser ut som om de har overlevd både "
                  "jappetiden og dotcom-boblen." }
            }
        },

        // ===================== HOVEDROM: 90-TALLS TESTLAB =====================
        {
            .id = "u3_garage_lab",
            .name = "The Legacy Basement - Testlaben",
            .description =
                "Du trår inn i bedriftens opprinnelige kjellerlab fra 90-tallet. Rommet er fylt med "
                "gulnede plastkabinetter, CRT-skjermer med innbrente skjermsparere og hyller med "
                "utdaterte manualer. I hjørnet står en rulletralle med en tykk CRT-TV og en innebygd VHS-spiller. "
                "Mot VEST ligger det gamle varemottak-sjakten, og mot ØST står en forsterket dør med kodepanel "
                "merket 'SPARC-NODEN (v0.1)'. Utgangen tilbake til trappen er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "stairwell_u3",    "u3_entrance" },
                { "vest", "u3_shipping_drop", "", "En trang gang mot vareheis-sjakten og arbeidsbenken." },
                { "øst",  "u3_sparc_room",   "u3_sparc_door", "En tung dør merket 'MIMIR v0.1 – SUN SPARC SERVER'. Låsen styres av et talltastatur." }
            },
            .scenery = {
                { {"tv", "crt", "vhs", "videospiller", "tralle"},
                  "En 28-tommers Bang & Olufsen CRT-TV på en grå metalltralle, koblet til en slitt Panasonic VHS-spiller. "
                  "Kassettluken står på gløtt og venter på en VHS-kassett." },
                { {"kodepanel"},
                  "Et mekanisk talltastatur fra 1999 ved døren mot øst. Tastene er fettete av gammel pizza." },
                { {"hyller", "manualer", "esker"},
                  "Stabler med esker merket 'Y2K-BEREDSKAP'. Mellom en bunke Windows NT 4.0-CD-er ligger en "
                  "ekstern beige diskettstasjon med USB-kabel!",
                  "usb-diskettstasjon" },
                { {"skjermer", "crt-skjermer"},
                  "Tre beige CRT-skjermer som fortsatt viser 'Flying Toasters' i grønn monokrom." }
            },
            .monsterChancePercent = 50,
            .monsterPool = { {3, "The COBOL Leviathan"}, {4, "The Undocumented Regex"} },
            .interactables = {
                // VHS-SPILLEREN (bruker vhs-kassett fra U2!)
                {
                    .id = "u3_vhs_player",
                    .nouns = { "tv", "crt", "vhs", "videospiller", "kassett", "spiller" },
                    .solutions = {
                        {
                            .verbs = { "spill", "se", "putt", "sett inn", "bruk", "start", "kjør" },
                            .requiresItem = "vhs-kassett",
                            .consumesItem = false,
                            .successText =
                                "Du skyver 'Opplæring i brannsikkerhet (1992)' inn i VHS-spilleren. *KLUNK-SVIRRR!*\n"
                                "Skjermen flimrer til liv med kornete analog snø før en mann med bart i 1992-dress forklarer "
                                "hvordan man bruker en halon-slukker.\n\n"
                                "Plutselig kutter bildet! Noen har tatt opp over resten av båndet i 1999:\n"
                                "«...er kameraet på, Per? Bra. Hør her: Hvis noen noen gang må inn i Sparc-rommet for å "
                                "sjekke Mimir v0.1, så har vi byttet koden på døren til årstallet vi la inn bakdøren: 1999. "
                                "Og ikke stol på det ledelsen sier om internett-satsingen – sjekk disketten i arkivet! – Odd»"
                        }
                    },
                    .noSolutionText = "VHS-spilleren brummer på tomgang, men du har ingen VHS-kassett å sette inn.",
                    .alreadySolvedText = "VHS-kassetten står ferdig spolt tilbake i spilleren. Koden til Sparc-rommet er 1999.",
                    .solvedText = "[HEMMELIGHET AVSLØRT] Du har fått dørkoden til Sparc-noden (1999)!",
                    .rewardXp = 30,
                    .setsFlags = { "watched_vhs_1992" },
                    .sceneryAfter = {
                        { {"tv", "crt", "vhs", "videospiller"},
                          "CRT-skjermen viser et frossent, kornete bilde av Odd og Per fra 1999. Spilleren står i standby." }
                    }
                }
            }
        },

        // ===================== VEST: VARESJAKTEN & ARBEIDSBENKEN =====================
        {
            .id = "u3_shipping_drop",
            .name = "Varesjakten & Loddebenken",
            .description =
                "Et trangt verksted innerst i kjelleren, der en rusten vareheis-sjakt ender i en polstret "
                "mottakskasse merket 'HASTER: U3'. Langs veggen står en tung arbeidsbenk dekket av "
                "loddebolt, krympestrømper og en eske med forsterkede tastaturer fra 1989. "
                "Utgangen er tilbake mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst", "u3_garage_lab" }
            },
            .scenery = {
                { {"sjakt", "vareheis", "kasse", "mottakskasse"},
                  "Endestasjonen for postmottakets varesjakt fra U1. En lapp på kassen sier: "
                  "'Legg rekommanderte forsendelser til drift her.'" },
                { {"loddebenk", "arbeidsbenk", "benk"},
                  "En slitt trebenk full av svimerker etter loddebolter. Under benken står en eske "
                  "med reserveutstyr fra 90-tallet." }
            },
            .monsterChancePercent = 45,
            .monsterPool = { {4, "The Zombie Cronjob"}, {5, "The Memory Leak Hydra"} },
            .interactables = {
                // Levering / åpning av "rekommandert pakke" fra U1
                {
                    .id = "u3_parcel_drop",
                    .nouns = { "sjakt", "vareheis", "kasse", "mottakskasse", "pakke", "rekommandert pakke" },
                    .solutions = {
                        {
                            .verbs = { "åpne", "pakk opp", "lever", "legg", "bruk", "sprett" },
                            .requiresItem = "rekommandert pakke",
                            .consumesItem = true,
                            .successText =
                                "Du spretter opp den armerte teipen på den rekommanderte pakken med en loddebolt.\n"
                                "Oppi ligger en bestilling fra 1996 som endelig har kommet frem: et splitter nytt, "
                                "skuddsikkert IBM Model M-tastatur i stål og en uåpnet boks med antistatisk spray!"
                        }
                    },
                    .noSolutionText = "Mottakskassen er tom. Det ser ut til at den venter på en rekommandert forsendelse fra U1.",
                    .alreadySolvedText = "Den tomme pappesken ligger pent brettet sammen ved siden av sjakten.",
                    .solvedText = "[LEVERANSE MOTTATT] Du utstyrer deg med ekte 90-talls tungmetall!",
                    .rewardItems = { "ibm model m tastatur" },
                    .rewardXp = 35,
                    .setsFlags = { "delivered_u3_parcel" }
                }
            }
        },

        // ===================== ØST: MIMIR v0.1 (SUN SPARC-ROMMET) =====================
        {
            .id = "u3_sparc_room",
            .name = "Kjeller-noden (Sun Sparc v0.1)",
            .description =
                "Et iskaldt, summende kammer med en eneste pidestall midt på gulvet. Oppå står en "
                "modifisert Sun SparcStation fra 1999 med 64 MB RAM og en blinkende grønn diode: "
                "'MIMIR KERNEL v0.1 – ORIGIN'. På skjermen ruller det en endeløs logg over alle "
                "gangene ledelsen har flyttet en tidsfrist siden årtusenskiftet. "
                "Utgangen er tilbake mot VEST.",
            .discoveryXP = 25,
            .exits = {
                { "vest", "u3_garage_lab", "u3_sparc_door" }
            },
            .items = { "løs side (kill -9)", "svart hull-brygg" },
            .scenery = {
                { {"sparc", "server", "sun", "maskin", "mimir"},
                  "Den originale Sun Sparc-serveren fra 1999. På kabinettet sitter en gulnet Dymo-etikett: "
                  "'IKKE KOBLE TIL KALENDEREN'. En tykk fiberkabel er likevel koblet rett inn i bakplata, "
                  "og leder oppover gjennom taket mot 5. etasje." },
                { {"skjerm", "logg"},
                  "Skjermen viser: 'FEIL: Kaffekvote under kritisk nivå. Oppretter Deadlinemonster(TM) v6.0 "
                  "for å tvinge frem leveranse i 5. etasje.' Alt henger sammen nå!" }
            },
            .safeZone = true
        }
    };
    return rooms;
}