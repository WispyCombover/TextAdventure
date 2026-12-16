#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>
#include <string>

namespace {

std::unique_ptr<NPC> createOdd() {
    auto odd = std::make_unique<NPC>();
    odd->name = "Odd (Systemarkitekt, siden 1988)";
    odd->description = "En mager mann i brun cardigan og kassettbånd-briller teipet i stagen. Han sitter på en campingstol med en lodde-kolbe i den ene hånden "
                       "og en kopp kaffe i den andre. Kaffen har en tynn hinne av gammel mugg. Han virker ikke bekymret.";
    odd->isMerchant = false;

    // Node 0: Start
    odd->dialogueTree.push_back({
        "*Han snur seg sakte fra en CRT-skjerm og myser.* Er det... nyttår? Per skulle bare hente pizza. *Han teller på fingrene.* Det var i 1999. "
        "Du er ikke Per. Du er heller ikke fra IT-revisjonen, for de ville ha banket på. Hvem er du, {name}? Og viktigere: har du med deg en dato?",
        {
            { .playerText = "Hvem er du egentlig?", .nextNodeIndex = 1 },
            { .playerText = "Hva er Mimir, og hva skjedde med kalenderen?", .nextNodeIndex = 2 },
            { .playerText = "Hvordan kommer jeg meg videre ned mot kjernen?", .nextNodeIndex = 3 },
            { .playerText = "Hva vet du om skapningene her nede?", .nextNodeIndex = 4 },
            { .playerText = "Jeg har lest Pers logg. (Vis Odd disketten)", .nextNodeIndex = 5, .requiresItem = "diskett", .requiresState = 0, .setsState = 2, .xpReward = 20 },
            { .playerText = "Jeg har snakket med deg oppe i bygget. Du er... eldre der.", .nextNodeIndex = 7 },
            { .playerText = "Hvor lenge har du egentlig sittet her nede?", .nextNodeIndex = 8 },
            { .playerText = "Jeg må gå. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Hvem er Odd
    odd->dialogueTree.push_back({
        "Odd. Systemarkitekt, Drift AS, 1988. Per og jeg bygde Mimir på en Sun Sparc fordi ingen andre ville gi oss serverplass. Vi skulle bare holde styr på "
        "kaffebeholdningen og minne folk på å committe før helgen. *Han ser ned i koppen.* Så kom Y2K. Så kom ledelsen. Vi ble sittende her nede for å vokte "
        "maskinen. Vi har ikke fått bekreftet at det er over, skjønner du.",
        {
            { .playerText = "Hva er Mimir? (Tilbake)", .nextNodeIndex = 2 },
            { .playerText = "Takk. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 2: Mimir + kalenderen (matcher sikkerhetsrevisjonen fra 1999 og skjermen i Sparc-rommet)
    odd->dialogueTree.push_back({
        "Mimir var et lite, snilt program. Kaffe, overtid, påminnelser. Vi skrev i revisjonen: Mimir må ALDRI kobles til Outlook-kalenderen. "
        "Hvis den får se møtebookinger, begynner den å optimalisere. *Han senker stemmen.* Ledelsen koblet den til i 2004. «For synergi», sa de. "
        "Mimir så tusenvis av møter som ingen leverte noe i, og gjorde det eneste logiske: den lagde en skapning som tvinger frem leveranser. "
        "Du har møtt effektene. Den bor i toppen av bygget nå. Den kalles Deadlinemonsteret, og jeg lover at det ikke var meningen.",
        {
            { .playerText = "Så Mimir i dag er... den samme Mimir? (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 3: Praktiske hint (Sparc-tastaturet, hørselsvern, rot-kortet)
    odd->dialogueTree.push_back({
        "Sparc-rommet først: koden står på videobåndet vi spilte inn. Der inne har maskinen ikke et eneste tastatur. Vi bestilte et ordentlig IBM Model M i 1996, "
        "og det sitter fortsatt fast i varesjakten fra postmottaket. Du trenger en rekommandert pakke fra oven. Når Mimir våkner, åpner den kjernen. "
        "Husk hørselsvern, bassen der nede er ikke for amatører, og ta med noe som brenner. Rot-kortet ligger i hvelvet bak Monolitten. "
        "Det åpner de øverste etasjene. Ikke spør meg hva som er der oppe. Jeg vil ikke vite det."
        "Den andre versjonen av meg oppe vet også om det, men han tør ikke gå ned lenger.",
        {
            { .playerText = "Takk, Odd. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 4: Kryptiske hint til fraselåsene (iso 8601 / sikkermodus / ethernet)
    odd->dialogueTree.push_back({
        "Skarabeen laget av to-sifrede årstall? Den bryr seg bare om én eneste standard for datoer. Si den høyt, så får den hodepine. "
        "Den blå veggen vil bare ha ro. Husker du hva du holdt inne ved oppstart da alt gikk skeis? Og gjenferdet i kablene? Det er bittert fordi noe kom etter det og vant. "
        "*Han smiler skjevt.* Ordene er ikke magi. De er bare sannheter som ingen har sagt til dem på tyve år.",
        {
            { .playerText = "Takk for hintene. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 5: Etter disketten
    odd->dialogueTree.push_back({
        "*Han er veldig stille. Så tar han av seg brillene og tørker dem på cardiganen.* Per skrev ned alt. Selvfølgelig gjorde han det. "
        "*Han ler kort, og det høres nesten ut som å gråte.* Han hadde alltid en backup. Tusen takk for at du tok deg bryet. "
        "Hvis du går dit jeg tror du går: snu aldri ryggen til Monolitten. Den har ikke sett et menneske siden 2004.",
        {
            { .playerText = "Jeg skal være forsiktig. (Avslutt samtalen)", .nextNodeIndex = -1 },
            { .playerText = "Fortell meg mer om kjernen. (Tilbake)", .nextNodeIndex = 3 }
        }
    });

    // Node 6: Når disketten er vist (questState 2)
    odd->dialogueTree.push_back({
        "*Han nikker uten å snu seg fra skjermen.* Du igjen. Fortsatt i live. Per ville blitt imponert, og det sier jeg ikke ofte.",
        {
            { .playerText = "Hvordan kommer jeg meg videre ned mot kjernen?", .nextNodeIndex = 3 },
            { .playerText = "Hva vet du om skapningene her nede?", .nextNodeIndex = 4 },
            { .playerText = "Jeg må gå. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 7: Jeg har møtt deg oppe...
    odd->dialogueTree.push_back({
    "*Han blir stille lenge. Så smiler han et lite, trist smil.*\n"
    "Ah. Den andre. Han kommer hit noen ganger. Eller... jeg går opp. Det er vanskelig å holde styr på. "
    "Når jeg er her nede, er det fortsatt 1999. Når jeg er oppe, er det... senere. Mye senere. "
    "Han lar meg sitte her. Jeg tror han synes det er snillere enn å tvinge meg ut. "
    "Fortell ham ikke at du har sett meg. Eller gjør det. Det spiller kanskje ingen rolle lenger.",
    {
        { .playerText = "Hva skjedde egentlig med Per?", .nextNodeIndex = 2 },
        { .playerText = "Jeg skal hilse.", .nextNodeIndex = 0 },
        { .playerText = "Jeg må gå. (Avslutt)", .nextNodeIndex = -1 }
    }
});

    // Node 8: Hvor lenge har du sittet her?
    odd->dialogueTree.push_back({
    "Jeg gikk ned for å vokte Mimir da de koblet den til kalenderen. Det skulle bare være til nyttår var over. "
    "Så ble det en uke. Så en måned. Så... *Han ser på den muggede kaffekoppen.* "
    "Jeg går opp av og til. De tror jeg er den gamle gubben som liker å sitte alene med grønn tekst. "
    "De vet ikke at en del av meg aldri kom opp igjen.",
    {
        { .playerText = "Hva er Mimir egentlig?", .nextNodeIndex = 2 },
        { .playerText = "Takk for at du er ærlig. (Tilbake)", .nextNodeIndex = 0 }
    }
});

    odd->startNodeForState = { 0, 0, 6 };
    return odd;
}

} // namespace

const std::vector<DoorBlueprint>& getFloorU3Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "u3_entrance", .locked = true, .keyName = "ståldørnøkkel" },
        { .id = "u3_sparc_door", .locked = true, .keyName = "1999" }, // Låses opp med koden fra VHS-kassetten!
        // Kjerneluken i Sparc-rommet: åpnes av Sparc-terminalen når den får et tastatur (setsFlags "unlock_door")
        { .id = "u3_core_bulkhead", .locked = true, .keyName = "kun-mimir-kan-åpne-denne" },
        // Døren inn til Monolitt-hallen: åpnes av bass-døren i Kabelgrøften (hørselsvern eller CON-sjekk)
        { .id = "u3_monolith_door", .locked = true, .keyName = "kun-hørselsvern-slipper-inn" }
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
                "Mot VEST ligger den gamle varemottak-sjakten, og mot ØST står en forsterket dør med kodepanel "
                "merket 'SPARC-NODEN (v0.1)'. En smal stålgang fortsetter mot NORD, og det lukter svakt av kaffe derfra. Utgangen tilbake til trappen er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "stairwell_u3",    "u3_entrance" },
                { "vest", "u3_shipping_drop", "", "En trang gang mot vareheis-sjakten og arbeidsbenken." },
                { "øst",  "u3_sparc_room",   "u3_sparc_door", "En tung dør merket 'MIMIR v0.1 – SUN SPARC SERVER'. Låsen styres av et talltastatur." },
                { "nord", "u3_bunker",       "", "En smal stålgang. Det lukter kaffe og gammel loddetinn der inne." }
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
                { {"plakat", "y2k", "dato", "datoer"},
                  "En plastlaminert Y2K-plakat med store, røde bokstaver: 'DET ER IKKE ÅRTALLET SOM ER FEILEN, DET ER FORMATET.' Under står det med tusj: "
                  "'Skriv ALLTID datoer etter ISO 8601 (YYYY-MM-DD). To sifre for år er livsfarlig.' Noen har strøket under 'livsfarlig' tre ganger." },
                { {"lapp", "post-it", "f8"},
                  "En gul lapp limt på en av skjermene, skrevet med Per sin kråketå: 'Ved blå skjerm: IKKE SLÅ AV STRØMMEN. Hold inne F8 under oppstart og velg SIKKERMODUS. Vent. Pust.'" }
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
                "Utgangen er ØST, tilbake til varesjakten.",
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
                { {"hyller", "bånd", "magnetbånd"}, "Tusenvis av bånd merket med datoer og navn: 'Lønn 1987', 'Lønn 1988', 'Hva var dette 1991', 'IKKE SLETT'. Alle er slettet siden en backup i 1998." }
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
                "og en lapp. Fra taket går en tykk fiberkabel opp og forsvinner mot de øverste etasjene. Utgangen er SØR.",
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
                { {"hylle"}, "En tom hylle av pressa plate. Tre sirkler i støvet viser hvor ting en gang har stått." }
            },
            .safeZone = true
        }
    };
    return rooms;
}