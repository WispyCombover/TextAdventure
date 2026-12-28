#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>

// WIP
// Dette føles litt for tynt...og litt for enkelt. 
// Nå gjenstår 5, 6 og 7. Disse siste fjerde etasjene må være like innholdsrike som alle andre.
// Sjekk linearitet.
// Få inn side-quests her også. Flere NPCer? Medarbeiderunsersøkelse på PC-en kanskje?
// Side quest idéer: -> HR-parallell til Synergi-kulten i 2. etasje?
//                   -> 
// Det føles litt tynt...

// ===================== DØRER =====================
const std::vector<DoorBlueprint>& getFloor4Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "hr_main_door",               .locked = true, .keyName = "root-adgangskort" },
        { .id = "shadow_it_door",             .locked = true, .keyName = "kun-skyggen-vet" },
        { .id = "hms_clinic_door" },
        { .id = "hr_meeting_rooms_wing_door" },
        { .id = "hr_secret_wing_door",        .locked = true, .keyName = "kun-passordterminal" },
        { .id = "hr_appraisal_door" },
        { .id = "hr_conflict_door" },
        { .id = "hr_office_door" },
        { .id = "hr_executive_gate",          .locked = true, .keyName = "kun-hr-godkjent" }
    };
    return doors;
}

// ===================== ROM =====================
const std::vector<RoomBlueprint>& getFloor4Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

        // ===================== TRAPPEGANG =====================
        {
            .id = "stairwell_f4",
            .name = "Trappegangen - 4. etasje",
            .description =
                "Den kalde betongen i trappegangen bråstopper her og glir over i vegg-til-vegg-teppe i dempet lavendelgrått. "
                "Luften lukter av duftpinner, urtete og påtvungen psykologisk trygghet. Fra skjulte høyttalere i taket "
                "siver det ut panfløytemusikk på lavt volum. En frostet glassdør med kortleser mot NORD er merket "
                "'4. ETASJE – PEOPLE, CULTURE & BEDRIFTSHELSE'. Skriv 'trapp' eller 'etasje' for å bytte etasje.",
            .discoveryXP = 10,
            .exits = {
                { "nord", "hr_reception", "hr_main_door",
                  "En tung, frostet glassdør med kortleser. Gjennom glasset skimter du pastellfargede sittesekker." }
            },
            .scenery = {
                { {"oversikt", "skilt", "etasjer"},
                  "Etasjeoversikt:\n"
                  "  4. etasje: HR og bedriftshelse (Du er her)\n" //Trappen til 5, 6, og 7 er i en annen del av bygget!
                  "  3. etasje: Datasenter\n"
                  "  2. etasje: Kantina & Møterommene\n"
                  "  1. etasje: IT-avdelingen\n"
                  "  U1: Postmottaket\n"
                  "  U2: Papirarkivet\n"
                  "  U3: The Legacy Basement" },
                { {"kortleser", "leser", "rfid"},
                  "En minimalistisk hvit kortleser. Den krever høyeste klarering (root-adgangskort) etter at HR låste ned etasjen for 'intern kulturbygging'." },
                { {"duftpinner", "lukt"},
                  "En glassflaske med trepinner og etiketten 'Duft av Takhøyde & Endringsvilje'." }
            }
        },

        // ===================== VENTEROMMET (HUB) =====================
        {
            .id = "hr_reception",
            .name = "HR - Trivselssonen & Venterommet",
            .description =
                "Et blendende lyst venterom innredet med pastellfargede balansestoler, motivasjonsplakater og en vannkjøler "
                "som bobler med et passiv-aggressivt sukk. På disken står en kølappmaskin med blinkende rødt display. "
                "Mot NORD leder en glassdør inn til HR-korridoren, og mot ØST ligger døren til "
                "Bedriftshelsetjenesten. I det vestre hjørnet står en mistenkelig stor plastplante foran et umerket veggfelt. "
                "Utgangen til trappegangen er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "stairwell_f4",     "hr_main_door" },
                { "nord", "hr_corridor",      "",
                  "En glassdør med frostet folie inn mot HR-avdelingens korridor og fløyer." },
                { "øst",  "hms_clinic",       "hms_clinic_door",
                  "Hvit dør merket 'BEDRIFTSHELSETJENESTEN & ERGONOMILAB'." },
                { .direction = "vest",
                  .targetRoomId = "shadow_it_closet",
                  .doorId = "shadow_it_door",
                  .inspectText = "En smal, anonym dør bak plastplanten. En tynn Cat6-kabel smyger seg under dørstokken.",
                  .hidden = true }
            },
            .scenery = {
                { {"vannkjøler", "vann", "kjøler"},
                  "En designervannkjøler med sitronskiver som har ligget i beholderen siden forrige kvartalsmøte. Du kan fylle en flaske eller kopp her." },
                { {"kølapp", "kølappmaskin", "display", "maskin"},
                  "Displayet viser: 'BETJENER NÅ: 004 // DITT NUMMER: 999'. Det ligger ingen papirrull i maskinen." },
                { {"plante", "plastplante", "monstera", "hjørne"},
                  "En støvete plast-monstera på hjul. Når du ser nøye etter, stikker det ut en svart nettverkskabel fra potten og rett inn under en skjult dør i veggen bak den!" },
                { {"frukt", "fruktkurv", "eple", "epler"},
                  "Bedriftens ukentlige 'gratis fruktkurv'-ordning. Den inneholder tre inntørkede klementiner og ett skrukkete eple.",
                  "inntørket eple" },
                { {"plakater", "plakat", "vegg"},
                  "En innrammet plakat med bilde av en fjelltopp: 'ENDRING ER DEN ENESTE KONSTANTEN (bortsett fra lønnsnivået vårt)'." }
            },
            .interactables = {
                {
                    .id = "hr_plant_secret",
                    .nouns = { "plante", "plastplante", "monstera", "hjørne", "kabel" },
                    .solutions = {
                        {
                            .verbs = { "flytt", "skyv", "dra", "dytt", "undersøk", "se", "sjekk" },
                            .successText = "Du tar tak i den tunge plastplanten og ruller den til side. Bak bladverket åpenbarer det seg en ulåst, grå dør mot VEST med en håndskrevet lapp: 'BØTTEKOTT – IKKJE RØR SERVEREN'."
                        }
                    },
                    .alreadySolvedText = "Plastplanten står skjøvet til side, og den hemmelige døren mot VEST er tilgjengelig.",
                    .solvedText = "[HEMMELIG DØR OPPDAGET] Du kan nå gå mot VEST inn i bøttekottet!",
                    .rewardXp = 20,
                    .setsFlags = { "found_shadow_it", "unlock_door:shadow_it_door" },
                    .sceneryAfter = {
                        { {"plante", "plastplante", "monstera"},
                          "Plastplanten står parkert midt på gulvet. Bak den leder en smal dør mot VEST." }
                    }
                }
            },
            .liquidSource = "vann",
            .fillText = "Du fyller {item} med lunkent vann med en svak bismak av sitron og HR-policy."
        },

        // ===================== SHADOW-IT (BØTTEKOTTET) =====================
        {
            .id = "shadow_it_closet",
            .name = "Bøttekottet (Shadow-IT)",
            .description =
                "Et trangt bøttekott der moppene og vaskebøttene har måttet vike for å gi plass til en hjemmesnekret "
                "serverklynge av sammenkoblede Raspberry Pi-er, en gammel Cisco-svitsj og tre skjermer som lyser i mørket. "
                "Viften suser behagelig, og luften lukter av klorin og nytraktet kaffe. I en campingstol sitter en blek "
                "utvikler i hettegenser med en skål nudler. Utgangen er tilbake mot ØST.",
            .discoveryXP = 25,
            .exits = {
                { "øst", "hr_reception", "shadow_it_door" }
            },
            .items = { "løs side (iptables -j drop)" },
            .scenery = {
                { {"klynge", "raspberry", "servere", "svitsj"},
                  "Tolv Raspberry Pi-er teipet fast på en kryssfinerplate med gaffateip. En liten OLED-skjerm viser: "
                  "'UPTIME: 1 402 DAGER // HR-OVERÅKNING: BLOKKERT'." },
                { {"bøtte", "mopp", "vaskebøtte"},
                  "En gul vaskebøtte som nå brukes til passiv vannkjøling av en overklokket ruter." },
                { {"whiteboard", "tavle", "lapp"},
                  "På innsiden av døren henger en krøllete jukselapp for 4. etasje:\n"
                  "'1. Hvis HMS-galningen tar deg: si \"jeg har hev-senk-pult\".\n"
                  " 2. Hvis trivselsundersøkelsen angriper: kryss av 5 og si \"alt er bra, ingen kommentarer\".\n"
                  " 3. Trenger du å endre stats/skills? Ta medarbeidersamtalen i møteromsfløyen mot vest!'" }
            },
            .npcFactories = { createShadowItAdmin },
            .safeZone = true
        },

        // ===================== BEDRIFTSHELSETJENESTEN =====================
        {
            .id = "hms_clinic",
            .name = "Bedriftshelsetjenesten & Ergonomilab",
            .description =
                "Et sterilt, hvitt rom som lukter av antibac og gummi. Langs veggene står utstillingsmodeller av "
                "ergonomiske kneputer, splitter tastaturer og korsryggstøtter. På veggen henger en anatomisk plakat "
                "med et gigantisk rødt kryss over en utvikler som sitter som en reke foran laptopen. "
                "Utgangen er tilbake mot VEST.",
            .discoveryXP = 15,
            .exits = {
                { "vest", "hr_reception", "hms_clinic_door" }
            },
            .scenery = {
                { {"plakat", "anatomi", "vegg"},
                  "Plakaten viser ryggraden til en gjennomsnittlig systemutvikler etter ti år med hjemmekontor. Den ser ut som et spørsmålstegn." },
                { {"skap", "arkivskap", "medisinskap"},
                  "Et hvitt metallskap merket 'HMS-DISPENSASJONER & NØDRASJONER'. Døren står på gløtt.",
                  "ritalin-resept" },
                { {"knepute", "utstyr", "matte"},
                  "En ergonomisk ståmatte i minneskum. Den føles farlig behagelig å stå på." }
            },
            .fixedMonsterLevel = 5,
            .fixedMonsterName = "The Ergonomic Inquisitor"
        },

        // ===================== HR-KORRIDOREN (HOVEDAKSE) =====================
        {
            .id = "hr_corridor",
            .name = "HR-korridoren - Kulturaksen",
            .description =
                "En dempet korridor med lydisolerte glassvegger og potteplanter i resirkulert filt. "
                "Mot VEST leder en glassdør inn til Møteromsfløyen, mens en tung dør mot ØST vokter inngangen til "
                "Kultur- & Administrasjonsfløyen. Rett til høyre for den østlige døren er det montert en liten "
                "passordterminal på veggen. Rett frem mot NORD åpner korridoren seg mot HR-avdelingens åpne "
                "landskap. Venterommet ligger tilbake mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "sør",  "hr_reception" },
                { "nord", "hr_open_office",        "hr_office_door",
                  "Dobbel glassdør med folierte ord i kursiv: 'Vi spiller hverandre gode'." },
                { "vest", "hr_meeting_rooms_wing", "hr_meeting_rooms_wing_door",
                  "Glassdør merket 'MØTEROMSFLØYEN: 1-TIL-1, TAKHØYDE & KONFLIKTHÅNDTERING'." },
                { "øst",  "hr_secret_wing",        "hr_secret_wing_door",
                  "En diskré, lydisolert dør merket 'KULTURUTVIKLING & INTERNE PROSESSER'. Til høyre for døren henger en liten passordterminal." }
            },
            .scenery = {
                { {"skilt", "veiviser", "dør"},
                  "Skiltet mot vest peker inn mot samtalerommene (401 og 402). Skiltet mot øst har en post-it-lapp: "
                  "'Husk pusteteknikk før du går inn i kulturfløyen'." },
                { {"terminal", "passordterminal", "skjerm", "tastatur"},
                  "En liten berøringsterminal montert på veggen til høyre for den østlige døren. På skjermen står det: "
                  "'ADGANGSKONTROLL – KULTURFLØYEN. TAST INN PASSORD:'." },
                { {"vegg", "kunst", "bilde"},
                  "Et abstrakt maleri i pastellfarger. Under står det: 'Kjøpt inn for 45 000 kr fra trivselsbudsjettet i stedet for julebord'." }
            },
            .interactables = {
                {
                    .id = "hr_secret_wing_terminal",
                    .nouns = { "terminal", "passordterminal", "passord", "skjerm", "dør" },
                    .solutions = {
                        {
                            .verbs = { "Sommer2026!", "sommer2026!" },
                            .successText = "Du taster inn 'Sommer2026!' på terminalen. Skjermen blinker grønt: 'PASSORD GODKJENT – VELKOMMEN TIL KULTURFLØYEN!' Låsen i døren mot ØST klikker opp."
                        }
                    },
                    .noSolutionText = "Terminalen til høyre for døren ber om et passord. Kanskje noen i bygget har skrevet ned årets sesongpassord?",
                    .alreadySolvedText = "Passordterminalen lyser grønt med teksten 'ULÅST'. Døren mot ØST står åpen.",
                    .solvedText = "[DØR LÅST OPP] Du kan nå gå mot ØST inn i Kulturfløyen!",
                    .rewardXp = 20,
                    .setsFlags = { "unlocked_hr_secret_wing", "unlock_door:hr_secret_wing_door" },
                    .sceneryAfter = {
                        { {"terminal", "passordterminal", "skjerm", "tastatur"},
                          "Passordterminalen til høyre for den østlige døren lyser grønt: 'TILGANG INNVILGET'." }
                    }
                }
            }
        },

        // ===================== MØTEROMSFLØYEN (VEST-FLØY HUB) =====================
        {
            .id = "hr_meeting_rooms_wing",
            .name = "Møteromsfløyen - Dialogsonen",
            .description =
                "En rolig sidegang med dempet belysning, lyddempende spilevegger og en ubetjent kaffestasjon med koffeinfri "
                "urte-espresso. Mot NORD ligger møterommet '1-TIL-1 & TAKHØYDE', og mot SØR ligger "
                "'KONFLIKTHÅNDTERING & SYKEFRAVÆR'. Hovedkorridoren ligger tilbake mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst",  "hr_corridor",       "hr_meeting_rooms_wing_door" },
                { "nord", "hr_appraisal_room", "hr_appraisal_door",
                  "Lydisolert dør merket 'MØTEROM 401: 1-TIL-1 & TAKHØYDE'. Lampen over døren lyser grønt." },
                { "sør",  "hr_conflict_room",  "hr_conflict_door",
                  "Lydisolert dør merket 'MØTEROM 402: KONFLIKTHÅNDTERING & SYKEFRAVÆR'." }
            },
            .scenery = {
                { {"lampe", "opptatt", "skilt"},
                  "Over møterom 401 henger et messingskilt: 'Medarbeidersamtaler & Kompetanse-rekalibrering. Alt som sies her, logges i personalmappen din.' "
                  "Over møterom 402 henger en gul lapp: 'Midlertidig stengt pga. dårlig stemning'." },
                { {"kaffestasjon", "kaffe", "maskin"},
                  "En espressomaskin der alle knappene er teipet over unntatt 'Koffeinfri Kamille-Lungo'." }
            }
        },

        // ===================== MØTEROM 401: MEDARBEIDERSAMTALE (RESPEC) =====================
        {
            .id = "hr_appraisal_room",
            .name = "Møterom 401: 1-til-1 & Takhøyde",
            .description =
                "Et lite, lydisolert samtalerom uten klokke på veggen. To lave lenestoler står vinklet mot hverandre i en "
                "nøye oppmålt 'ikke-konfronterende 45-graders vinkel' rundt et lite bord med en boks Kleenex, et glass vann "
                "og en bunke fargekodede personlighetstester. I den ene stolen sitter en HR-rådgiver med en iPad klar til å "
                "rekalibrere din kompetanseprofil. Utgangen tilbake til møteromsfløyen er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør", "hr_meeting_rooms_wing", "hr_appraisal_door" }
            },
            .scenery = {
                { {"kleenex", "servietter", "bord"},
                  "En eske med ekstra myke lommetørklær. Den ser ut til å ha blitt byttet ut flere ganger i uken." },
                { {"test", "personlighetstest", "skjema", "farger"},
                  "En laminert oversikt over fire personlighetstyper (Rød, Gul, Grønn, Blå). Under står det med blyant: "
                  "'IT-avdelingen nekter å svare og krysser bare av på #0000FF'." },
                { {"whiteboard", "tavle"},
                  "På den lille tavlen står en tegning av en trapp som går i ring, merket 'DIN KARRIERESTIGE HOS OSS'." }
            },
            .npcFactories = { createHrAppraisalRep },
            .safeZone = true
        },

        // ===================== MØTEROM 402: KONFLIKTHÅNDTERING =====================
        {
            .id = "hr_conflict_room",
            .name = "Møterom 402: Konflikthåndtering & Sykefravær",
            .description =
                "Et klaustrofobisk møterom der persiennene er trukket helt ned. På bordet ligger to uåpnede pakker med "
                "«Dialogduk-kort», et krøllete utkast til en sluttavtale og en halvfull eske med nikotintyggis. "
                "I hjørnet står et låst arkivskap merket 'SENSITIVE PERSONALSAGER – 5. & 6. ETASJE'. "
                "Utgangen tilbake til møteromsfløyen er mot NORD.",
            .discoveryXP = 15,
            .exits = {
                { "nord", "hr_meeting_rooms_wing", "hr_conflict_door" }
            },
            .items = { "utbetalingsbilag" },
            .scenery = {
                { {"bord", "sluttavtale", "papirer", "kort"},
                  "På bordet ligger et uferdig referat fra et møte mellom HR og Økonomi: "
                  "'Status: Deadlinemonsteret nekter å ta ut ferie. Styret i 7. etasje svarer ikke på Teams. "
                  "Lås arkivet med koden fra årets sykefraværsprosent (0402) inntil videre.'" },
                { {"skap", "arkivskap", "lås"},
                  "Et grått arkivskap med en 4-sifret kodelås. På toppen ligger det en bunke manualer." }
            },
            .interactables = {
                {
                    .id = "hr_conflict_cabinet",
                    .nouns = { "skap", "arkivskap", "lås", "kode" },
                    .solutions = {
                        {
                            .verbs = { "0402" },
                            .successText = "Du taster inn 0402. Låsen klikker opp! Inni ligger et beslaglagt dokument fra en uautorisert IT-ansatt."
                        },
                        {
                            .verbs = { "bryt", "spark", "slå", "tving" },
                            .stat = "str",
                            .dc = 15,
                            .failDamage = 2,
                            .startText = "Du prøver å bende opp arkivskapet med ren frustrasjon (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRASJ! Skapdøren gir etter med et metallisk hyl.",
                            .failText = "Skapet rikker seg ikke, og du slår knokene rett i kodelåsen (-2 HP)."
                        }
                    },
                    .noSolutionText = "Skapet er låst med en 4-sifret kode. Kanskje møtereferatet på bordet nevner et tall?",
                    .alreadySolvedText = "Arkivskapet står åpent og tomt.",
                    .solvedText = "Du fisker ut en beslaglagt sikkerhetsmanual og en nødrasjon fra hyllen!",
                    .rewardItems = { "løs side (sudo)", "svart hull-brygg" },
                    .rewardXp = 25,
                    .sceneryAfter = {
                        { {"skap", "arkivskap"},
                          "Arkivskapet står ulåst med døren på gløtt." }
                    }
                }
            }
        },

        // ===================== ØST-FLØYEN (NY FLØY FOR SIDE-QUESTS / INNHOLD) =====================
        {
            .id = "hr_secret_wing",
            .name = "Kulturfløyen - Senter for Psykologisk Trygghet",
            .description =
                "En overraskende stor fløy opplyst av levende lys og saltlamper. Langs veggene henger innrammede "
                "sertifikater i 'Agile Mindfulness' og 'Kreativ Nedbemanning'. Midt i rommet står en sirkel av "
                "yogasmatter rundt et alter av post-it-lapper. Utgangen tilbake til hovedkorridoren er mot VEST.",
            .discoveryXP = 20,
            .exits = {
                { "vest", "hr_corridor", "hr_secret_wing_door" }
            },
            .scenery = {
                { {"post-it", "lapper", "alter"},
                  "Tusenvis av gule og rosa post-it-lapper stablet i en pyramide. På toppen står det: 'VI ER EN FAMILIE'." },
                { {"sertifikater", "vegg", "diplom"},
                  "Et diplom signert av HR-direktøren: 'Sertifisert Verdibærer – Nivå 3'." }
            }
            // TODO: Legg til NPCer, flere rom eller side-quest (f.eks. HR-parallell til Synergi-kulten) her!
        },

        // ===================== ÅPENT HR-LANDSKAP & BOSS =====================
        {
            .id = "hr_open_office",
            .name = "HR-avdelingen - Åpent Kulturlandskap",
            .description =
                "Et åpent kontorlandskap uten en eneste synlig ledning eller kaffeflekk. Pultene er arrangert i en "
                "harmonisk sirkel rundt en ruvende, ansiktsløs terminal som summer lavt og viser teksten: "
                "'OBLIGATORISK PULSUNDERSØKELSE PÅGÅR'. Ved den innerste pulten sitter en plettfri HR-rådgiver med "
                "et blendende smil. Mot NORD vokter en tung glassport trappen videre opp til 5. etasje. "
                "Utgangen til korridoren er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "hr_corridor",     "hr_office_door" },
                //{ "nord", "stairwell_f5",    "hr_executive_gate",
                //  "En forsterket sikkerhetsport mot trappegangen til 5. etasje. Krever godkjent HR-klarering." }
            },
            .scenery = {
                { {"terminal", "monolitt", "undersøkelse", "pulsundersøkelse", "skjerm"},
                  "Den ruvende trivsels-monolitten lyser mot deg: 'HVORDAN TRIVES DU PÅ JOBB I DAG? (100 % ANONYM*)'. "
                  "Under står det med mikroskopisk skrift: '*Svar logges med ansatt-ID, IP-adresse og puls.' "
                  "Du kan prøve å FYLLE UT eller SVARE på undersøkelsen for å få passerseddel." },
                { {"port", "sikkerhetsport", "glassport"},
                  "Sikkerhetsporten mot 5. etasje. Et rødt display sier: 'AVVENTER FULLFØRT MEDARBEIDERSAMTALE OG PULSUNDERSØKELSE'." },
                { {"plakat", "tavle", "verdier"},
                  "En plakat med bedriftens kjerneverdier: '1. Åpenhet. 2. Takhøyde. 3. Ingen uautoriserte spørsmål om overtid.'" }
            },
            .npcFactories = { createHrRep },
            .interactables = {
                {
                    .id = "hr_pulse_survey_terminal",
                    .nouns = { "terminal", "monolitt", "undersøkelse", "pulsundersøkelse", "skjerm" },
                    .commands = { "svar", "fyll ut", "trykk", "bruk" },
                    .solutions = {
                        {
                            .verbs = { "svar", "fyll ut", "trykk", "bruk", "start" },
                            .successText =
                                "Du trykker på skjermen for å fullføre den 'anonyme' trivselsundersøkelsen.\n"
                                "Skjermen blinker rødt: 'ADVARSEL! AVVIKENDE SITTING OG LAV ENTUSIASME REGISTRERT!' "
                                "Terminal-monolitten river seg løs fra gulvet og reiser seg over deg!"
                        }
                    },
                    .alreadySolvedText = "Trivsels-monolitten ligger i tusen knas på det lavendelgrå teppet. Undersøkelsen er avsluttet.",
                    .sceneryAfter = {
                        { {"terminal", "monolitt", "undersøkelse", "skjerm"},
                          "Rester av en knust trivselsterminal. Skjermen blinker svakt: 'Takk for din ærlige tilbakemelding'." }
                    },
                    .spawnMonsterName = "The Anonymous Pulse Survey",
                    .spawnMonsterLevel = 5
                }
            }
        }
    };
    return rooms;
}
