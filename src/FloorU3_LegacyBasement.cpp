#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>
#include <string>

namespace {



} // namespace

const std::vector<DoorBlueprint>& getFloorU3Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "u3_entrance", .locked = true, .keyName = "item_steel_door_key" },
        { .id = "u3_sparc_door", .locked = true, .keyName = "1999" }, // Låses opp med koden fra VHS-kassetten!
        // Kjerneluken i Sparc-rommet: åpnes av Sparc-terminalen når den får et tastatur (setsFlags "unlock_door")
        { .id = "u3_core_bulkhead", .locked = true, .keyName = "kun-mimir-kan-åpne-denne" },
        // Døren inn til Monolitt-hallen: åpnes av bass-døren i Kabelgrøften (hørselsvern eller CON-sjekk)
        { .id = "u3_monolith_door", .locked = true, .keyName = "kun-hørselsvern-slipper-inn" },
        { .id = "u4_hatch_door",    .locked = true, .keyName = "kun-etter-rulletekst" }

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
                  "På døren henger et gulnet emaljeskilt fra 1988: 'U3 – EDB-SENTRALEN (ELEKTRONISK DATABEHANDLING). "
                  "ADGANG FORBUDT FOR ØKONOMER OG KONSULENTER. " 
                  "Ved brann: Redde magnetbåndene først, EDB-operatører etterpå.'" },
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
                "På betongveggen mellom et gammelt serverrack og arbeidsbordet henger en stor, gulnet reklameplakat "
                "fra 1988 teipet fast med gaffateip – det øverste hjørnet har krøllet seg ned og avslører et "
                "metallskilt merket 'U4' på en naglebeslått ståldør bak papiret. "
                "Mot VEST ligger den gamle varemottak-sjakten, og mot ØST står en forsterket dør med kodepanel "
                "merket 'SPARC-NODEN (v0.1)'. En smal stålgang fortsetter mot NORD, og utgangen tilbake til trappen er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "stairwell_u3",    "u3_entrance" },
                { "vest", "u3_shipping_drop", "", "En trang gang mot vareheis-sjakten og arbeidsbenken." },
                { "øst",  "u3_sparc_room",   "u3_sparc_door", "En tung dør merket 'MIMIR v0.1 – SUN SPARC SERVER'. Låsen styres av et talltastatur." },
                { "nord", "u3_bunker",       "", "En smal stålgang. Det lukter kaffe og gammel loddetinn der inne." },
                { .direction = "u4",
                  .targetRoomId = "stairwell_u4",
                  .doorId = "u4_hatch_door",
                  .inspectText = "En tung, naglebeslått grønn ståldør merket 'U4' på betongveggen bak 1988-plakaten.",
                  .hidden = true }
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
                  "Tre beige CRT-skjermer som fortsatt viser 'Flying Toasters' i grønn monokrom." },
                { {"plakat", "1988", "u4", "ståldør", "dør", "vegg"},
                  "En stor, gulnet reklameplakat med en pikselert datamaskin og blå striper, festet til betongveggen med "
                  "gaffateip. Det øverste venstre hjørnet har løsnet og brettet seg ned, og bak papiret skimter du en "
                  "naglebeslått grønn ståldør med et lite metallskilt: 'U4'." },
                { {"y2k", "dato", "datoer"},
                  "En plastlaminert Y2K-plakat med store, røde bokstaver: 'DET ER IKKE ÅRTALLET SOM ER FEILEN, DET ER FORMATET.' Under står det med tusj: "
                  "'Skriv ALLTID datoer etter ISO 8601 (YYYY-MM-DD). To sifre for år er livsfarlig.' Noen har strøket under 'livsfarlig' tre ganger." },
                { {"lapp", "post-it", "f8"},
                  "En gul lapp limt på en av skjermene, skrevet med Per sine kråketær: 'Ved blå skjerm: IKKE SLÅ AV STRØMMEN. Hold inne F8 under oppstart og velg SIKKERMODUS. Vent. Pust.'" },
                { {"vaktjournal", "protokoll"},
                  "En linjert, skinnbundet driftsjournal merket 'EDB-AVDELINGEN – VAKTPROTOKOLL 1989–1995'. På første side står det med sirlig fyllepenn: '14.11.1989: Mimir v0.1 satt i drift på Sun Sparc. Huskeregler for EDB-operatører: 1. Aldri mat hullkort inn i makulatoren. 2. Kaffekannen på pauserommet er koblet til seriekonsollen – går den tom, sender Mimir feilmelding til telexen.'"}
            },
            .monsterChancePercent = 50,
            .monsterPool = { {3, "The COBOL Leviathan"}, {4, "The Undocumented Regex"} },
            .interactables = {
                // 1. VHS-SPILLEREN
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
                },
                // 2. U4-DØREN BAK PLAKATEN (låses opp etter rulleteksten / game_completed)
                {
                    .id = "u3_poster_u4_door",
                    .nouns = { "plakat", "1988", "u4", "ståldør", "dør", "teip", "gaffateip" },
                    .requiresFlag = "game_completed",
                    .lockedText = "Du drar litt i hjørnet på den gamle 1988-plakaten. Bak papiret sitter en naglebeslått ståldør merket 'U4', men den er magnetisk forseglet fra innsiden så lenge Mimir Core styrer bygget.",
                    .solutions = {
                        {
                            .verbs = { "riv", "dra", "fjern", "flytt", "åpne", "undersøk", "sjekk", "bruk" },
                            .successText =
                                "Med Mimir Core satt i hvilemodus har den magnetiske låsen sluppet taket!\n"
                                "Du river bort den gulnede 1988-plakaten og drar opp den tunge, naglebeslåtte ståldøren merket 'U4'. "
                                "Bak døren leder en smal, skjult betongtrapp enda dypere ned i grunnmuren!"
                        }
                    },
                    .alreadySolvedText = "1988-plakaten er revet til side, og den naglebeslåtte U4-døren i betongveggen står åpen.",
                    .solvedText = "[HEMMELIG ETASJE OPPDAGET] Du kan nå gå inn ved å skrive 'u4'!",
                    .rewardXp = 50,
                    .setsFlags = { "u4_discovered", "unlock_door:u4_hatch_door" },
                    .sceneryAfter = {
                        { {"plakat", "1988", "u4", "ståldør", "dør", "vegg"},
                          "Den gamle 1988-plakaten henger revet til side, og den grønne, naglebeslåtte U4-døren står åpen inn til trappen." }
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
                "Utgangen er tilbake mot ØST, og en lav stålport fører VEST inn i et båndbibliotek.",
            .discoveryXP = 10,
            .exits = {
                { "øst",  "u3_garage_lab" },
                { "vest", "u3_tape_library", "", "En lav stålport som ryster svakt av en robotarm på innsiden." }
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
                "En rund kjerneluke i gulvet fører NED mot kjernen. Utgangen er tilbake mot VEST.",
            .discoveryXP = 25,
            .exits = {
                { "vest", "u3_garage_lab", "u3_sparc_door" },
                { "ned",  "u3_core_corridor", "u3_core_bulkhead", "En rund, tung kjerneluke i gulvet merket 'KJERNE - KUN VIA MIMIR'. En grønn diode ved siden av den er slukket." }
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
            .interactables = {
                {
                    .id = "u3_sparc_terminal",
                    .nouns = { "sparc", "terminal", "konsoll", "tastaturport", "tastatur", "mimir", "maskin", "server" },
                    .commands = {},
                    .requiresFlag = "",
                    .solutions = {
                        {
                            .verbs = { "koble", "plugg", "kople", "skriv", "logg", "bruk", "start", "sett" },
                            .requiresItem = "ibm model m tastatur",
                            .consumesItem = false,
                            .stat = "int",
                            .dc = 12,
                            .failDamage = 2,
                            .startText = "Du setter DIN-pluggen på det 2,5 kilo tunge Model M-tastaturet inn i konsollporten. Skjermen våkner med et klikk, og du taster «root» med buckling-spring-lyd som pistolskudd (INT-sjekk: {roll} vs {dc})...",
                            .successText =
                                "MIMIR KERNEL v0.1 (1999) - LOGIN: root\n"
                                "AUTENTISERT. Du er ikke Odd. Du er ikke Per. Men du har et IBM Model M, og ingen har brukt et siden 1999.\n\n"
                                "  > KALENDER-API ......... TILKOBLET (2004, IKKE MIN FEIL)\n"
                                "  > MØTER REGISTRERT ..... 4 812 009 (LEVERANSER: 0)\n"
                                "  > DEADLINEMONSTER(TM) .. v6.0 OPPRETTET. STATUS: AKTIV (5. ETASJE)\n"
                                "  > ROT-KORT ............. LAGRET I KJERNEHVELVET (BAK MONOLITTEN)\n\n"
                                "«Jeg er ikke sint,» ruller det over skjermen. «Jeg er bare optimalisert.» Så åpnes kjerneluken i gulvet med et dypt, mekanisk gisp.",
                            .failText = "Solaris svarer 'Permission denied (publickey, sneezing)'. En gammel strømforsyning gir deg et lite støt i fingrene (-2 HP). Prøv igjen."
                        },
                        {
                            .verbs = { "koble", "plugg", "kople", "skriv", "logg", "bruk", "start", "sett" },
                            .requiresItem = "mekanisk tastatur",
                            .consumesItem = false,
                            .stat = "int",
                            .dc = 14,
                            .failDamage = 2,
                            .startText = "Du kobler det mekaniske tastaturet til konsollporten med en DIN-adapter du ikke visste du hadde. Det er ikke et Model M, men Solaris er ikke kresen (INT-sjekk: {roll} vs {dc})...",
                            .successText =
                                "MIMIR KERNEL v0.1 (1999) - LOGIN: root\n"
                                "AUTENTISERT. Ikke et Model M, men det går an. Kalender-API: tilkoblet 2004. Deadlinemonster(TM) v6.0: aktiv. Rot-kort: lagret i kjernehvelvet bak Monolitten.\n"
                                "Kjerneluken i gulvet åpnes med et dypt, mekanisk gisp.",
                            .failText = "Terminalen svarer 'Illegal instruction. Core dumped.' Det høres ut som en øm sorg (-2 HP). Prøv igjen."
                        }
                    },
                    .noSolutionText = "Konsollen har bare en seriell DIN-port, og skjermen viser: 'NO KEYBOARD DETECTED. PRESS F1 TO CONTINUE.' Du trykker F1. Ingenting skjer. Du trenger et tastatur å KOBLE til.",
                    .alreadySolvedText = "Sparc-terminalen er innlogget som root. Skjermen blinker en eneste linje: 'Jeg er ikke sint. Jeg er bare optimalisert.'",
                    .solvedText = "[MIMIR v0.1 ER ONLINE] Det du ser er Mimirs kjerne slik den var før noen koblet den til en kalender.",
                    .rewardXp = 40,
                    .setsFlags = { "u3_sparc_online", "unlock_door:u3_core_bulkhead" },
                    .sceneryAfter = {
                        { {"skjerm", "logg"}, "Skjermen viser en ren root-prompt: '#'. Under den ruller loggen sakte videre. Mimir v0.1 ser ut til å vente på at noen skal si noe." },
                        { {"sparc", "server", "sun", "maskin", "mimir"}, "Sparc-serveren dunker jevnt. En grønn diode lyser nå ved siden av kjerneluken i gulvet." }
                    }
                }
            },
            .safeZone = true
        },

// ===================== NORD: Y2K-BUNKEREN (safe zone, Odd) =====================
        {
            .id = "u3_bunker",
            .name = "Y2K-bunkeren",
            .description =
                "Et lite, lavt rom med to feltsenger, et sammenleggbart kortbord og en kaffetrakter som har gått uavbrutt siden nyttårsaften 1999. På veggen henger en hjemmelaget nedtelling, "
                "og i et hjørne står en campingstol med en mann i cardigan som sitter helt stille foran en CRT-skjerm. Det lukter loddetinn, gammel pizza og stolthet. "
                "Utgangen er SØR, tilbake til testlaben.",
            .discoveryXP = 15,
            .exits = {
                { "sør", "u3_garage_lab" }
            },
            .scenery = {
                { {"nedtelling", "tavle", "whiteboard", "vegg"},
                  "En whiteboard-tavle: 'DAGER TIL 01.01.2000:' og under det en rekke overstrykede tall som ender i et enkelt, trassig '0'. Noen har skrevet '(fortsatt)' ved siden av." },
                { {"senger", "feltsenger", "seng"}, "To brune feltsenger fra Forsvarets overskuddslager. Den ene er tydelig brukt av en voksen mann i 25 år. Den andre er pent oppredd og har aldri blitt rørt." },
                { {"kaffetrakter", "trakter", "kaffe"}, "En fornærmet, sotete kaffetrakter. Kannen er full av noe som en gang var kaffe. Du kan fylle en kopp her, hvis du er modig." },
                { {"pizza", "pizzaeske", "eske"}, "En pizzaeske fra '99. Innholdet har gått over til noe som minner om stein. På lokket står det med tusj: 'PER: tilbake straks.'" }
            },
            .npcFactories = { createOdd },
            .safeZone = true,
            .liquidSource = "kaffe",
            .fillText = "Du fyller {item} fra Odds evigvarende kaffetrakter. Den smaker av loddetinn, tid og en liten, ukuelig optimisme."
        },

        // ===================== VEST: BÅNDBIBLIOTEKET (robot-puzzle) =====================
        {
            .id = "u3_tape_library",
            .name = "Båndbiblioteket",
            .description =
                "Et trangt, kjølig rom med hyller av DAT-, DLT- og ni-spors magnetbånd fra gulv til tak. En robotarm på skinner glir sakte langs hyllene, plukker et bånd fra A-1, "
                "setter det tilbake, og begynner på nytt. På en liten skjerm over døren står det: 'JOBB 1987-03: PLUKK BÅND 4411... FEIL... PRØVER IGJEN (FORSØK 12 884 301)'. "
                "En gammel loggbok ligger og samler støv. Utgangen er ØST, tilbake til varesjakten.",
            .discoveryXP = 15,
            .exits = {
                { "øst", "u3_shipping_drop" }
            },
            .scenery = {
                { {"robot", "robotarm", "arm", "skinner"},
                  "En kraftig industrirobot på skinner. Den plukker bånd 4411 fra hylle A-1, rister på hodet (hvis en robot kunne), og setter det tilbake. Hver 11. sekund. I 38 år. "
                  "På siden sitter en gul NØDSTOPP-knapp. Du kan prøve å STOPPE armen, men tidspunktet må være perfekt." },
                { {"nødstopp", "knapp"}, "En stor, gul nødstopp-knapp. Armen passerer den hvert 11. sekund. Hvis du kan time det, kan du trykke den akkurat idet armen er på vei mot hyllen." },
                { {"skjerm"}, "'JOBB 1987-03: PLUKK BÅND 4411... FEIL: BÅND IKKE FUNNET... PRØVER IGJEN.' Bånd 4411 har vært i kassa på høyre side av hyllen siden 1991. Roboten vet det ikke." },
                { {"hyller", "bånd", "magnetbånd"}, "Tusenvis av bånd merket med datoer og navn: 'Lønn 1987', 'Lønn 1988', 'Hva var dette 1991', 'IKKE SLETT'. Alle er slettet siden en backup i 1998." },
                { {"loggbok", "utskrift", "bånd 4411"}, "En gulnet linjeskriver-utskrift tapet fast på båndroboten: 'DRIFTSMELDING FRA EDB-SJEFEN (02.04.1987): Bånd 4411 inneholder kildekoden til lønnssystemet i COBOL og er låst inn i brannsafen etter at en konsulent prøvde å konvertere det til Lotus 1-2-3. Ikke la båndroboten kjøre uten tilsyn i helgen – den gir seg aldri.'"}
            },
            .monsterChancePercent = 55,
            .monsterPool = { {5, "The Y2K Bug"}, {5, "Token Ring Ghost"} },
            .interactables = {
                {
                    .id = "u3_tape_robot",
                    .nouns = { "robot", "robotarm", "arm", "nødstopp", "knapp" },
                    .commands = {},
                    .requiresFlag = "",
                    .solutions = {
                        {
                            .verbs = { "stopp", "stans", "trykk", "grip", "fang", "nødstopp", "hindre" },
                            .requiresItem = "",
                            .consumesItem = false,
                            .stat = "dex",
                            .dc = 12,
                            .failDamage = 3,
                            .startText = "Du teller sekundene med armen. Ni... ti... Du kaster deg mot nødstopp-knappen idet roboten svinger mot hyllen (DEX-sjekk: {roll} vs {dc})...",
                            .successText = "KLAKK! Armen fryser midt i bevegelsen med et bånd i klypen, og skjermen over døren blinker: 'FEIL LØST. FOR FØRSTE GANG SIDEN 1987.' Roboten slipper båndet forsiktig i hendene dine, nesten takknemlig.",
                            .failText = "Du trykker et sekund for sent. Armen svinger forbi og knuffer deg i skulderen med en kraft som minner om et middels trafikkuhell (-3 HP). Den fortsetter uanfektet. Prøv igjen."
                        }
                    },
                    .noSolutionText = "Roboten fortsetter sin evige syklus. Du må gjøre noe med den, for eksempel STOPPE den med nødstoppen.",
                    .alreadySolvedText = "Roboten står stille med armen hevet. Skjermen viser: 'FEIL LØST.' Rommet føles merkelig stille uten den rytmiske klakkingen.",
                    .solvedText = "[ROBOT STANSET] Bånd 4411 er i hånden din. Etiketten sier: 'Lønn 1991 (forkortet versjon)'. Noen har skrevet «ls -la» på baksiden.",
                    .rewardItems = { "løs side (ls -la)" },
                    .rewardText = "Mellom to bånd i kassa ved siden av hyllen har det falt ut en løs side fra en gammel manual: ls -la.",
                    .rewardXp = 25,
                    .setsFlags = { "u3_tape_robot_stopped" },
                    .sceneryAfter = {
                        { {"robot", "robotarm", "arm", "skinner"}, "Roboten står stille med bånd 4411 hevet over hyllen, som en dirigent som venter på at orkesteret skal puste ut." },
                        { {"skjerm"}, "'FEIL LØST.' Det er alt skjermen sier nå. Det virker nesten tilfreds." }
                    }
                }
            }
        },

        // ===================== NED: KABELGRØFTEN (bass-dør) =====================
        {
            .id = "u3_core_corridor",
            .name = "Kabelgrøften",
            .description =
                "En lav, trang grøft under Sparc-rommet, støpt rett inn i grunnmuren. Tykke, sorte koaksialkabler løper langs veggene i bunter som slanger, og alle vibrerer med en dyp, "
                "illevarslende bassfrekvens du kjenner i brystkassen. NORD ender grøften i en massiv stålport merket 'KJERNEN - AKUSTISK VERN PÅBUDT'. Kjerneluken OPP leder tilbake til Sparc-rommet.",
            .discoveryXP = 15,
            .exits = {
                { "opp",  "u3_sparc_room",    "u3_core_bulkhead" },
                { "nord", "u3_monolith_hall", "u3_monolith_door", "En massiv stålport som dirrer av en dyp, rytmisk bass. Bak den puster noe stort." }
            },
            .scenery = {
                { {"kabler", "koaks", "koaksialkabler", "bnc", "ring"},
                  "Tykke RG-58-kabler med BNC-T-kontakter. På et gulnet skilt har noen skrevet: 'TOKEN RING - EN LUKKET SIRKEL. IKKE KOBLE TIL ETHERNET. DET FØRER TIL KONFLIKT (CSMA/CD).' "
                  "Noen har tegnet en liten, trist sirkel under." },
                { {"port", "stålport", "dør", "kjernedør", "bass"},
                  "En to meter bred stålport. Overalt på den sitter det gule HMS-skilt: 'AKUSTISK VERN PÅBUDT', 'IKKE FØLG GOTO TIL LINJE 412 899', 'GÅ INN PÅ EGET ANSVAR'. "
                  "Bassen får tennene dine til å vibrere. Du kunne ÅPNE den hvis du hadde noe som dempet lyden. Eller hvis du er tøff nok til å TVINGE den." },
                { {"skilt", "hms"}, "HMS-skilt fra 1988 i gjentatte lag: 'AKUSTISK VERN PÅBUDT'. Under det nyeste er det et eldre: 'VARMT ARBEID FORBUDT'. Under det: 'IKKE SPØR'." }
            },
            .monsterChancePercent = 65,
            .monsterPool = { {5, "Token Ring Ghost"}, {5, "The Y2K Bug"}, {5, "Blue Screen of Death"} },
            .interactables = {
                {
                    .id = "u3_bass_door",
                    .nouns = { "port", "stålport", "dør", "kjernedør", "kjernen" },
                    .commands = {},
                    .requiresFlag = "",
                    .solutions = {
                        {
                            .verbs = { "åpne", "lås opp", "tving", "bruk", "ta på", "gå inn" },
                            .requiresItem = "støydempende headsett",
                            .consumesItem = false,
                            .stat = "",
                            .dc = 0,
                            .failDamage = 0,
                            .startText = "Du setter på støydemperne og trykker på ANC. Bassen forvitrer til en fjern, mild susing. Du tar tak i det store hjulet midt på porten og drar.",
                            .successText = "Porten glir opp på en olje som ikke har sett vedlikehold siden Berlinmurens fall, og bassen skyller inn som en bølge. Heldigvis ser du ikke hva som venter. Ennå."
                        },
                        {
                            .verbs = { "åpne", "lås opp", "tving", "bruk", "gå inn" },
                            .requiresItem = "",
                            .consumesItem = false,
                            .stat = "con",
                            .dc = 15,
                            .failDamage = 4,
                            .startText = "Du biter tennene sammen, legger skulderen mot den dirrende porten og skyver, mens bassen banker i hodeskallen din (CON-sjekk: {roll} vs {dc})...",
                            .successText = "Porten gir etter med et rop som ikke er ditt. Du står der med ringing i ørene og en uvirkelig følelse av å ha brutt en HMS-instruks. Men den er åpen.",
                            .failText = "Bassen treffer deg som en flytende vegg. Ørene dine piper, og synet fylles av hvite prikker (-4 HP). Kanskje noe ville dempet lyden?"
                        }
                    },
                    .noSolutionText = "Porten dirrer uten å gi seg. Du kunne ÅPNE den, men bassen er for sterk uten noe som demper lyden. Eller du kan prøve å TVINGE den.",
                    .alreadySolvedText = "Porten står åpen. Bassen sildrer ut i grøften som et dypt, stille åndedrag.",
                    .solvedText = "[KJERNEPORTEN ÅPEN] Noe enormt snur seg sakte inne i mørket.",
                    .rewardXp = 20,
                    .setsFlags = { "u3_bass_door_open", "unlock_door:u3_monolith_door" }
                }
            }
        },

        // ===================== FINALEN: MONOLITT-HALLEN =====================
        {
            .id = "u3_monolith_hall",
            .name = "Monolitt-hallen",
            .description =
                "Du står i bunnen av hele bygget. Her nede er veggene ikke vegger, men ett eneste, uendelig stykke grått. Midt i hallen reiser Monolitten seg: en kolossal, uregelmessig kloss av sammenvevde "
                "kabinetter, kjøleribber og kabler som vokser ut av selve grunnmuren, dekket av tusen lag med støv og kommentarløs kode. Den puster. Bassen kommer herfra. "
                "Porten SØR fører tilbake til kabelgrøften. Bak monolitten, NORD, skimter du en smal dør.",
            .discoveryXP = 40,
            .exits = {
                { "sør",  "u3_core_corridor", "u3_monolith_door" },
                { "nord", "u3_root_vault",    "", "En smal, tykk dør bak monolitten, merket 'ROOT - KUN VED NØD'." }
            },
            .scenery = {
                { {"monolitt", "monolitten", "kloss", "kabinett", "kabinetter"},
                  "Kjerne-mainframen. Den ble støpt inn i grunnmuren før bygget ble reist, og kan verken flyttes, skrus av eller oppgraderes uten at lønnsutbetalingene i hele Norden stanser. "
                  "Den har ikke sett et menneske siden 2004. Den er nok litt sur." },
                { {"goto", "linje", "kode"}, "Skrevet i store, brennende bokstaver over hele flaten: 'GOTO 412 899'. Du hører HMS-manualen hviske: Ikke følg den." },
                { {"grunnmur", "vegg", "vegger"}, "Betong, kabler og enorme boltehoder. Monolitten har vokst inn i bygget som et tre inn i et gjerde." }
            },
            .fixedMonsterLevel = 5,
            .fixedMonsterName = "The Legacy Monolith"
        },


        {
            .id = "u3_root_vault",
            .name = "Kjernehvelvet",
            .description =
                "Et lite, stille hvelv med bølgeblikkvegger og en eneste hylle. Her nede er det kjølig og så rolig at du kan høre ditt eget hjerteslag. På hylla ligger noen få ting som noen la igjen for lenge siden, "
                "og en lapp. Fra taket går en tykk fiberkabel opp og forsvinner mot de øverste etasjene. En gammel ringperm merket 'rapport' ligger og støver ned. Utgangen er SØR.",
            .discoveryXP = 30,
            .exits = {
                { "sør", "u3_monolith_hall" }
            },
            .items = { "root-adgangskort", "svart hull-brygg" },
            .scenery = {
                { {"lapp", "notat", "post-it"},
                  "En gul lapp i kjent håndskrift: «Hvis du leser dette, har noen endelig gjort det Per og jeg aldri turte. Ta kortet. Ikke koble Mimir til kalenderen igjen. "
                  "Og hils Per hvis du finner ham. Han skulle bare hente pizza. - Odd»" },
                { {"fiber", "fiberkabel", "kabel"}, "En grønnlig fiberkabel, tykk som en arm, som går opp gjennom taket. Den fører rett til toppen av bygget, til skapningen Mimir tvang frem. Den pulser svakt, som en nerve." },
                { {"hylle"}, "En tom hylle av pressa plate. Tre sirkler i støvet viser hvor ting en gang har stått." },
                { {"revisjonsrapport", "perm", "rapport"}, "En støvete ringperm merket 'SIKKERHETSREVISJON AV EDB-SYSTEMER – DESEMBER 1999'. Under punkt 4.2 står det med rød kulepenn: 'ADVARSEL FRA ODD & PER: Mimir v0.1 er et lukket system. Hvis noen i den nye IT-avdelingen kobler kjernen til Microsoft Exchange eller Outlook-kalenderen for å «effektivisere møtebooking», vil systemet tolke menneskelig møtevirksomhet som en uendelig løkke. Ikke gjør det.'"}
            },
            .safeZone = true
        }
    };
    return rooms;
}