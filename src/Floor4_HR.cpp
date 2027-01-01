#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>

// TO-DO:
// --------------------
// Gå over NPCer, dialog, kontinuitet, sammenheng, selvmotsigelser...
// Få inn side-quests her også. Flere NPCer? Medarbeiderunsersøkelse på PC-en kanskje?
// Side quest idéer: -> HR-parallell til Synergi-kulten i 2. etasje?

// ===================== DØRER =====================
const std::vector<DoorBlueprint>& getFloor4Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "hr_main_door",               .locked = true, .keyName = "item_root_keycard" },
        { .id = "shadow_it_door",             .locked = true, .keyName = "kun-skyggen-vet" },
        { .id = "hms_clinic_door" },
        { .id = "hr_meeting_rooms_wing_door" },
        { .id = "hr_secret_wing_door",        .locked = true, .keyName = "kun-passordterminal" },
        { .id = "hr_appraisal_door" },
        { .id = "hr_meeting_402_door" },
        { .id = "hr_meeting_403_door" },
        { .id = "hr_conflict_door" },
        { .id = "hr_talent_door" },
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
                "utvikler i hettegenser med en skål nudler. En av skjermene viser innholdet i en 'README.md'-fil. Utgangen er tilbake mot ØST.",
            .discoveryXP = 25,
            .exits = {
                { "øst", "hr_reception", "shadow_it_door" }
            },
            .items = { "løs side (iptables -j drop)", "lilla monster (ultra violet)" },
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
                  " 3. Trenger du å endre stats/skills? Ta medarbeidersamtalen på møterom 401 i vest!'" },
                { {"notat", "profil", "hr-sjef"},
                  "Et lite klistremerke på skjermkanten: 'ADVARSEL: HR-direktøren er knall RØD på fargetesten. Unngå øyekontakt. Praktikantene er så kuet at de alle har blitt GRØNNE.'" },
                { {"readme", "logg", "skjerm"}, "På den ene skjermen ruller en README.md-fil skrevet av Skygge-Admin: 'De la ned EDB-avdelingen i 2003 og tok fra oss root-tilgangen i 2018. Så vi bygde vår egen EDB-sentral her inne bak moppebøttene. Vi kjører fortsatt backup på magnetbånd og script fra 1994 – og til forskjell fra HR-portalen har vi hatt 100 % oppetid.'"}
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
                  "En ergonomisk ståmatte i minneskum. Den føles farlig behagelig å stå på." },
                { {"journal", "mappe", "statistikk"},
                  "En oppslått rapport på pulten: 'Utbrenthetsstatistikk Q3: Mellomledere scorer konsekvent 100 % GUL (Yellow) på personlighetstesten – ekstremt snakkesalige, null gjennomføringsevne.'" }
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
                "landskap. Det står en glassmonter midt i korridoren der det ligger et gammel vedtak printet og montert på noe som ser ut som en marmorplate plassert på en rød fløyelspute. Venterommet ligger tilbake mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "sør",  "hr_reception" },
                { "nord", "hr_open_office",        "hr_office_door",
                  "Dobbel glassdør med folierte ord i kursiv: 'Vi spiller hverandre gode'." },
                { "vest", "hr_meeting_rooms_wing", "hr_meeting_rooms_wing_door",
                  "Glassdør merket 'MØTEROMSFLØYEN: MØTEROM 401–404'." },
                { "øst",  "hr_secret_wing",        "hr_secret_wing_door",
                  "En diskré, lydisolert dør merket 'KULTURUTVIKLING & INTERNE PROSESSER'. Til høyre for døren henger en liten passordterminal." }
            },
            .scenery = {
                { {"skilt", "veiviser", "dør"},
                  "Skiltet mot vest peker inn mot møteromsfløyen (rom 401–404). Skiltet mot øst har en post-it-lapp: "
                  "'Husk pusteteknikk før du går inn i kulturfløyen'." },
                { {"terminal", "passordterminal", "skjerm", "tastatur"},
                  "En liten berøringsterminal montert på veggen til høyre for den østlige døren. På skjermen står det: "
                  "'ADGANGSKONTROLL – KULTURFLØYEN. TAST INN PASSORD:'." },
                { {"vegg", "kunst", "bilde"},
                  "Et abstrakt maleri i pastellfarger. Under står det: 'Kjøpt inn for 45 000 kr fra trivselsbudsjettet i stedet for julebord'." },
                { {"glassmonter", "monter", "historie"}, "Et gullinnrammet styrevedtak fra 2003: 'VEDTAK OM MODERNISERING: Den utdaterte betegnelsen EDB-avdelingen legges ned med umiddelbar virkning og erstattes av IT-støtte. Samtidig omdøpes Personalavdelingen til Human Resources (og senere People & Culture). Budsjettet for nye servere overføres til teambuilding og verdiprosesser.' Prosjekt Optimal Fremtid – full automatisering av selskapsledelsen innen Q4."}
            },
            .monsterChancePercent = 35,
            .monsterPool = {
                {3, "final_v3_ENDELIG(2).docx"},
                {3, "Stale Backup Tape"},
                {3, "The Dark Mode Purist"}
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

        // ===================== MØTEROMSFLØYEN - SEKSJON 1 (ØST) =====================
        {
            .id = "hr_meeting_rooms_wing",
            .name = "Møteromsfløyen - Dialogsonen (Øst)",
            .description =
                "En rolig sidegang med dempet belysning, lyddempende spilevegger og en ubetjent kaffestasjon med koffeinfri "
                "urte-espresso. Mot NORD ligger 'MØTEROM 401: 1-TIL-1 & TAKHØYDE', og mot SØR ligger "
                "'MØTEROM 402: EXIT-INTERVJU & OFFBOARDING'. Videre mot VEST fortsetter fløyen inn mot en indre seksjon "
                "med flere møterom. Hovedkorridoren ligger tilbake mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst",  "hr_corridor",               "hr_meeting_rooms_wing_door" },
                { "vest", "hr_meeting_rooms_wing_west", "",
                  "Korridoren fortsetter videre vestover forbi flere lydisolerte samtalerom." },
                { "nord", "hr_appraisal_room",         "hr_appraisal_door",
                  "Lydisolert dør merket 'MØTEROM 401: 1-TIL-1 & TAKHØYDE'. Lampen over døren lyser grønt." },
                { "sør",  "hr_meeting_room_402",       "hr_meeting_402_door",
                  "Lydisolert dør merket 'MØTEROM 402: EXIT-INTERVJU & OFFBOARDING'." }
            },
            .scenery = {
                { {"lampe", "opptatt", "skilt"},
                  "Over møterom 401 henger et messingskilt: 'Medarbeidersamtaler & Kompetanse-rekalibrering. Alt som sies her, logges i personalmappen din.' "
                  "Over møterom 402 henger en gul lapp: 'Ledig – ta med egen pappeske'." },
                { {"kaffestasjon", "kaffe", "maskin"},
                  "En espressomaskin der alle knappene er teipet over unntatt 'Koffeinfri Kamille-Lungo'." }
            },
            .liquidSource = "kaffe",
            .fillText = "Maskinen suser motvillig og fyller {item} med en overraskende sterk koffeinfri urte-espresso (med hemmelig koffein-override fra Shadow-IT)."
        },

        // ===================== MØTEROMSFLØYEN - SEKSJON 2 (VEST) =====================
        {
            .id = "hr_meeting_rooms_wing_west",
            .name = "Møteromsfløyen - Prosessonen (Vest)",
            .description =
                "Den indre delen av møteromsfløyen, der teppet er enda tykkere og støydempingen nesten total. "
                "Mot NORD ligger 'MØTEROM 403: VERDIWORKSHOP & SYNERGI', og mot SØR ligger "
                "'MØTEROM 404: KONFLIKTHÅNDTERING & SYKEFRAVÆR'. Utgangen tilbake mot den østre delen av fløyen er mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst",  "hr_meeting_rooms_wing" },
                { "nord", "hr_meeting_room_403", "hr_meeting_403_door",
                  "Lydisolert dør merket 'MØTEROM 403: VERDIWORKSHOP & SYNERGI'." },
                { "sør",  "hr_conflict_room",    "hr_conflict_door",
                  "Lydisolert dør merket 'MØTEROM 404: KONFLIKTHÅNDTERING & SYKEFRAVÆR'." }
            },
            .scenery = {
                { {"tavle", "bookingskjerm", "skjerm"},
                  "En liten digital møteromsoversikt på veggen: '403: Opptatt (Evig idémyldring) // 404: Midlertidig stengt pga. dårlig stemning'." },
                { {"stol", "sittegruppe", "sofa"},
                  "En ukomfortabel designbenk uten ryggstøtte, plassert her for å 'fremme korte og effektive pauser'." }
            },
            .monsterChancePercent = 45,
            .monsterPool = {
                {3, "final_v3_ENDELIG(2).docx"},
                {3, "Stale Backup Tape"},
                {3, "The Dark Mode Purist"}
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

                // ===================== MØTEROM 402: EXIT-INTERVJU & OFFBOARDING =====================
        {
            .id = "hr_meeting_room_402",
            .name = "Møterom 402: Exit-intervju & Offboarding",
            .description =
                "Et nakent, kjølig rom med kun ett stålgrått bord og to plaststoler. På bordet ligger en pappeske "
                "for personlige eiendeler, en saks for å klippe adgangskort og en makuleringsmaskin som durer "
                "forventningsfullt i hjørnet. Ved siden av saksen ligger en gammel sluttattest. Utgangen tilbake til møteromsfløyen er mot NORD.",
            .discoveryXP = 15,
            .exits = {
                { "nord", "hr_meeting_rooms_wing", "hr_meeting_402_door" }
            },
            .scenery = {
                { {"makuleringsmaskin", "makulator", "hjørne"},
                  "En industrimakulator merket 'TILBAKEMELDINGER FRA SLUTTSAMTALER'. Det sitter en bunt halvt "
                  "oppkuttede ark fast i matingen, og kurven under er full av papirstrimler." },
                { {"pappeske", "eske", "bord", "saks"},
                  "På pappesken står det trykt: 'Takk for innsatsen! Husk å levere tilbake kaffekoppen før du går.' "
                  "Oppi esken ligger et overklippet adgangskort og en avskjedslapp fra en tidligere utvikler." },
                { {"avskjedslapp", "lapp", "kort"},
                  "På avskjedslappen står det med sint kulepenn: 'Jeg slutter! Og til den som overtar pulten min: "
                  "Hvis HR prøver å dra deg inn i Kulturfløyen i øst, ikke tro på krystalltullet deres – si høyt at "
                  "\"vi er ikke en familie\"!'" },
                { {"sluttattest", "attest", "mappe"}, "En uhentet sluttattest som ligger ved siden av saksen: 'Attest for Bjørn (EDB-operatør 1985–2013). Bjørn slutter etter eget ønske etter å ha nektet å delta på et tredagers seminar i Agile Mindfulness. Han etterlater seg en gul post-it-lapp på rack 42 i 3. etasje. Ingen vet hva serveren gjør, og vi tør ikke spørre ham nå.'"}
            },
            .interactables = {
                {
                    .id = "hr_402_offboarding_shredder",
                    .nouns = { "makuleringsmaskin", "makulator", "strimler", "ark", "pappeske", "eske" },
                    .solutions = {
                        {
                            .verbs = { "teip", "lim", "fiks", "sett sammen", "bruk", "reparer" },
                            .requiresItem = "gaffateip",
                            .consumesItem = false,
                            .successText =
                                "Du drar ut en remse sølvgrå gaffateip og pusler sammen de viktigste strimlene fra makulatoren!\n"
                                "På det rekonstruerte arket står det:\n"
                                "'IT-VARSEL: HR har endret passordet til Kulturfløyen i øst til Sommer2026! (med utropstegn).'\n"
                                "Under papirstrimlene i kurven finner du også en uåpnet energidrikk!"
                        },
                        {
                            .verbs = { "rot", "søk", "let", "les", "undersøk", "plukk", "fisk" },
                            .stat = "dex",
                            .dc = 13,
                            .startText = "Du fisker forsiktig ut de lengste papirstrimlene fra makulatorvalsen uten å kutte deg (DEX-sjekk: {roll} vs {dc})...",
                            .successText =
                                "Du klarer å tyde teksten på de halvt oppkuttede strimlene:\n"
                                "'NYTT PASSORD KULTURFLØYEN (ØST): Sommer2026!'\n"
                                "I bunnen av kurven ligger også en gjenglemt energidrikk!",
                            .failText = "Strimlene glipper mellom fingrene dine og faller ned i papirstøvet. Kanskje litt gaffateip hadde gjort det lettere å sette dem sammen?"
                        }
                    },
                    .noSolutionText = "Makulatoren er full av oppkuttede tilbakemeldinger. Prøv å ROTE i strimlene eller TEIPE dem sammen.",
                    .alreadySolvedText = "Du har allerede rekonstruert notatet fra makulatoren (Passord: Sommer2026!).",
                    .solvedText = "[SPOR FUNNET] Du avslørte passordet 'Sommer2026!' til Kulturfløyen og fant en hvit Monster!",
                    .rewardItems = { "hvit monster" },
                    .rewardXp = 25,
                    .setsFlags = { "found_kultur_password" },
                    .sceneryAfter = {
                        { {"makuleringsmaskin", "makulator", "hjørne"},
                          "Makulatoren står rolig. De sammenklistrede strimlene ligger på bordet med teksten 'Sommer2026!'." }
                    }
                }
            }
        },

                // ===================== MØTEROM 403: VERDIWORKSHOP (NORD I SEKSJON 2) =====================
        {
            .id = "hr_meeting_room_403",
            .name = "Møterom 403: Verdiworkshop & Synergi",
            .description =
                "Veggene i dette møterommet er fullstendig dekket av flipover-ark, fargerike tusjer og post-it-lapper "
                "med ord som 'DISRUPTION', 'EMPOWERMENT' og 'LAVTHENGENDE FRUKT'. Midt på bordet står en bolle med "
                "inntørkede twist-biter og et timeglass som har rent ut for lenge siden. Utgangen tilbake til "
                "møteromsfløyen er mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør", "hr_meeting_rooms_wing_west", "hr_meeting_403_door" }
            },
            .items = { "lilla monster (ultra violet)" },
            .scenery = {
                { {"flipover", "ark", "vegg", "lapper"},
                  "En tegning av et isfjell der toppen er merket 'Lønn' og bunnen er merket 'Emosjonelt eierskap til kjerneleveransen'. "
                  "Under står det en ufullstendig sirkel: 'DISRUPTION -> EMPOWERMENT -> ???'." },
                { {"tusjer", "bord", "twist"},
                  "En samling whiteboard-tusjer uten kork. Alle er uttørket unntatt en knallrosa. "
                  "Ved siden av twist-bollen ligger en fargekode-oversikt for ledergruppen." },
                { {"oversikt", "fargekode", "ledergruppen"},
                  "Et internt HR-notat: 'Kalibreringsnøkkel for Drømmeteamet: 1. IT-utvikler (Blå), 2. Mellomleder (Gul), "
                  "3. HR-direktør (Rød), 4. Praktikant (Grønn).'" }
            },
            .interactables = {
                {
                    .id = "hr_403_value_workshop",
                    .nouns = { "flipover", "ark", "sirkel", "tusjer", "tusj", "workshop" },
                    .solutions = {
                        {
                            .verbs = { "bruk", "skriv", "fullfør", "tegn", "synergi", "workshop" },
                            .requiresItem = "synergiens manifest",
                            .consumesItem = false,
                            .successText =
                                "Du slår opp i 'Synergiens Manifest' fra 2. etasje og fyller inn det manglende leddet med knallrosa tusj:\n"
                                "'DISRUPTION -> EMPOWERMENT -> LAVTHENGENDE FRUKT!'\n"
                                "Flipover-stativet gir fra seg et mekanisk *KLIKK!* og slipper ned en skjult konvolutt som var teipet på baksiden!"
                        },
                        {
                            .verbs = { "skriv", "fullfør", "tegn", "analyser", "studer", "les" },
                            .stat = "int",
                            .dc = 14,
                            .startText = "Du prøver å tenke som en ekstern endringskonsulent for å fullføre verdidiagrammet (INT-sjekk: {roll} vs {dc})...",
                            .successText =
                                "Du griper den rosa tusjen og skriver 'LAVTHENGENDE FRUKT' i den tomme sirkelen!\n"
                                "En skjult konvolutt teipet bak flipover-platen løsner og faller på gulvet!",
                            .failText = "Hjernen din nekter å sette sammen flere meningsløse fremmedord uten et oppslagsverk (som Synergiens Manifest)."
                        }
                    },
                    .noSolutionText = "Verdidiagrammet på flipoveren mangler siste ledd. Prøv å SKRIVE eller FULLFØRE det med tusjen.",
                    .alreadySolvedText = "Verdidiagrammet på flipoveren er fullført i skrikende knallrosa. Konvolutten bak er allerede hentet.",
                    .solvedText = "[VERDIWORKSHOP FULLFØRT] Du fant en 'løs side (grep)' og en dobbel espresso!",
                    .rewardItems = { "løs side (grep)", "dobbel espresso" },
                    .rewardXp = 30,
                    .setsFlags = { "completed_hr_workshop" },
                    .sceneryAfter = {
                        { {"flipover", "ark", "vegg", "lapper"},
                          "Flipoveren viser den fullførte synergi-sirkelen i knallrosa tusj." }
                    }
                }
            }
        },

        // ===================== MØTEROM 404: KONFLIKTHÅNDTERING (SØR I SEKSJON 2) =====================
        {
            .id = "hr_conflict_room",
            .name = "Møterom 404: Konflikthåndtering & Sykefravær",
            .description =
                "Et klaustrofobisk møterom der persiennene er trukket helt ned. På bordet ligger to uåpnede pakker med "
                "«Dialogduk-kort», et krøllete utkast til en sluttavtale og en halvfull eske med nikotintyggis. "
                "På veggen blinker en dedikert SAP-LØNNSTERMINAL illevarslende rødt, og i hjørnet står et låst arkivskap "
                "merket 'SENSITIVE PERSONALSAGER – 5. & 6. ETASJE'. Utgangen tilbake til møteromsfløyen er mot NORD.",
            .discoveryXP = 15,
            .exits = {
                { "nord", "hr_meeting_rooms_wing_west", "hr_conflict_door" }
            },
            .items = { "utbetalingsbilag" },
            .scenery = {
                { {"bord", "sluttavtale", "papirer", "kort"},
                  "På bordet ligger et uferdig referat fra et møte mellom HR og Økonomi: "
                  "'Status: Deadlinemonsteret nekter å ta ut ferie. Styret i 7. etasje svarer ikke på Teams. "
                  "Lås arkivet med koden fra årets sykefraværsprosent (0402) inntil videre.'" },
                { {"skap", "arkivskap", "lås"},
                  "Et grått arkivskap med en 4-sifret kodelås. På toppen ligger det en bunke manualer." },
                { {"sap", "lønnsterminal", "terminal", "skjerm"},
                  "En terminal koblet rett til økonomisystemet i 5. etasje. Skjermen blinker rødt:\n"
                  "'KRITISK AVVIK: Ansatt #4092 (Sindre) har 17 års uutbetalt overtid og feriepenger i kø (48 500 kB).\n"
                  " STATUS: VENTER PÅ HR-BEHANDLING. Skriv GODKJENN eller AVVIS.'" }
            },
            .interactables = {
                // Arkivskap
                {
                    .id = "hr_conflict_cabinet",
                    .nouns = { "skap", "arkivskap", "lås", "kode" },
                    .commands = { "0402", "tast 0402", "kode 0402" },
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
                },
                                // SAP-LØNNSTERMINALEN (Sindre-saken)
                {
                    .id = "sap_payroll_terminal",
                    .nouns = { "sap", "lønnsterminal", "terminal", "skjerm", "sindre" },
                    .requiresFlag = "sindre_hired",
                    .lockedText = "SAP-terminalen viser: 'INGEN AKTIVE ANSATTSAKER I KØ.' (Du må løse Sindres ansettelsessak i U2/HR først).",
                    .solutions = {
                        // VALG 1A: Godkjenn med gummistempel
                        {
                            .verbs = { "godkjenn", "stemple", "utbetal", "ja" },
                            .requiresItem = "gummistempel",
                            .consumesItem = false,
                            .successText =
                                "KLONK! Du smeller 'GODKJENT'-stempelet hardt mot skjermen og trykker Enter!\n"
                                "SAP-systemet godtar den byråkratiske autoriteten umiddelbart. 17 års overtid overføres til Sindre, "
                                "og systemet overfører automatisk 10 % finnerlønn til din interne konto!",
                            .costKB = -4850,
                            .setsFlags = { "sindre_paid" }
                        },
                        // VALG 1B: Godkjenn med INT-sjekk
                        {
                            .verbs = { "godkjenn", "utbetal", "ja" },
                            .stat = "int",
                            .dc = 14,
                            .startText = "Du navigerer deg gjennom 19 kryptiske SAP-transaksjonskoder for å tvinge gjennom utbetalingen (INT-sjekk: {roll} vs {dc})...",
                            .successText =
                                "Transaction PA30: OK! Utbetalingen til Ansatt #4092 går gjennom!\n"
                                "Du hører et svakt, kvalt skrik fra Bente ute i landskapet idet budsjettvarselet går av.",
                            .failText = "SAP svarer med 'ERR: MGL_KOSTNADSSTED_77B'. Kanskje et fysisk gummistempel hadde gitt mer autoritet?",
                            .costKB = -4850,
                            .setsFlags = { "sindre_paid" }
                        },

                        // VALG 2: Avvis / Makuler for å skåne budsjettet
                        {
                            .verbs = { "avvis", "makuler", "slett", "nei" },
                            .successText =
                                "Du krysser kaldblodig av for 'AVVIST – FORELDET KRAV' og sletter 17 års overtid med ett tastetrykk.\n"
                                "Terminalen skriver ut et offisielt utbetalingsbilag for 'Innspart personalkostnad', og på skjermen dukker det opp "
                                "en takkemelding fra Økonomiavdelingen i 5. etasje:\n"
                                "'Takk for lojaliteten. Husk: Revisorene i 5. etasje avskyr manglende PO-nummer og sirkulære Excel-feil (#REF!).'",
                            .giveItem = "utbetalingsbilag",
                            .setsFlags = { "sindre_rejected" }
                        }
                    },
                    .noSolutionText = "Skjermen blinker: 'VENTER PÅ SAKSBEHANDLING. Skriv GODKJENN eller AVVIS.'",
                    .alreadySolvedText = "Saken for Ansatt #4092 (Sindre) er ferdig behandlet og arkivert.",
                    .solvedText = "[SAKSBEHANDLING FULLFØRT] SAP-terminalen logger ut.",
                    .rewardXp = 35,
                    .setsFlags = { "sindre_case_closed" },
                    .sceneryAfter = {
                        { {"sap", "lønnsterminal", "terminal", "skjerm"},
                          "SAP-skjermen er mørk og viser bare: '0 ventende avvik i kø.'" }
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
                "yogasmatter rundt et alter av post-it-lapper. Mot SØR fører en glassdør inn til Rekruttering & "
                "Talent-optimalisering. Utgangen tilbake til hovedkorridoren er mot VEST.",
            .discoveryXP = 20,
            .exits = {
                { "vest", "hr_corridor",   "hr_secret_wing_door" },
                { "sør",  "hr_talent_lab", "hr_talent_door",
                  "En frostet glassdør merket 'REKRUTTERING & TALENT-OPTIMALISERING'." }
            },
            .scenery = {
                { {"post-it", "lapper", "alter"},
                  "Tusenvis av gule og rosa post-it-lapper stablet i en pyramide. På toppen står det: 'VI ER EN FAMILIE'." },
                { {"sertifikater", "vegg", "diplom"},
                  "Et diplom signert av HR-direktøren: 'Sertifisert Verdibærer – Nivå 3'." },
                { {"yogamatter", "matter", "saltlamper"},
                  "Resirkulerte yogamatter lagt ut i en perfekt sirkel. En lapp ved døren sier: 'Husk å ta av skoene og legge igjen kritisk tenkning i gangen. Namaste.'" }
            },
            .npcFactories = { createMindfulnessInstructor }
        },


        // ===================== REKRUTTERING & TALENT-LAB =====================
        {
            .id = "hr_talent_lab",
            .name = "Rekruttering & Talent-optimalisering",
            .description =
                "Et sterilt testrom med enveisspeil på den ene veggen og fire ergonomiske stoler i primærfargene "
                "rød, gul, grønn og blå. Midt på gulvet står en blankpolert 'Team-Dynamikk Kalibrator' med fire "
                "fargede knapper og et lite display som lyser: 'OPPGI OPTIMAL PROFIL-REKKEFØLGE (4 BOKSTAVER: R/G/B/Y)'. "
                "Utgangen er tilbake mot NORD.",
            .discoveryXP = 15,
            .exits = {
                { "nord", "hr_secret_wing", "hr_talent_door" }
            },
            .scenery = {
                { {"terminal", "kalibrator", "display", "knapper"},
                  "En HR-terminal for personlighetstesting. På skjermen står det:\n"
                  "'Kalibrer drømmeteamet ved å taste inn fargekoden (f.eks. RGBY) i rekkefølgen:\n"
                  " 1. Systemutvikler (IT)\n"
                  " 2. Mellomleder\n"
                  " 3. HR-direktør\n"
                  " 4. Utslitt praktikant (Rest-kategori)'\n"
                  "Hint til fargene ligger spredt rundt i 4. etasje." },
                { {"speil", "enveisspeil"},
                  "Du speiler deg i det mørke glasset. Bak deg sitter ingen, men et rødt opptakslys blinker i hjørnet." }
            },
            .interactables = {
                {
                    .id = "hr_personality_calibrator",
                    .nouns = { "terminal", "kalibrator", "display", "knapper", "kode" },
                    .commands = { "byrg", "bgrg", "tast byrg", "tast bgrg" },
                    .solutions = {
                        {
                            // B (Blå = IT), Y (Gul = Mellomleder), R (Rød = HR-sjef), G (Grønn = Resten)
                            .verbs = { "byrg", "bgrg" }, // Godtar både engelsk Y (Yellow) og norsk G (Gul)
                            .successText =
                                "*PLIIING!* Skjermen lyser opp i harmonisk pastell: 'TEAM-DYNAMIKK: 100 % OPTIMALISERT!'\n"
                                "En luke under terminalen spretter opp og skyver ut et beslaglagt ark fra IT-avdelingen!"
                        },
                        {
                            .verbs = { "hack", "omgå", "overstyr" },
                            .stat = "int",
                            .dc = 15,
                            .startText = "Du ignorerer pseudovitenskapen og prøver å kortslutte personlighetstesten manuelt (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Du tvinger gjennom `return true;` i test-skriptet! Luken spretter opp.",
                            .failText = "Skjermen blinker rødt: 'DU ER EN TYPISK VANSKELIG BLÅ PERSONLIGHET. AVVIST.'"
                        }
                    },
                    .noSolutionText = "Tast inn den 4-bokstavs fargekoden (f.eks. 'byrg') basert på profilene til IT, Mellomleder, HR-sjef og Praktikant.",
                    .alreadySolvedText = "Kalibratoren viser 'TEAM-DYNAMIKK: OPTIMALISERT'. Luken under er tom.",
                    .solvedText = "[PUSLESPILL LØST] Du tok med deg 'løs side (chmod 777)'!",
                    .rewardItems = { "løs side (chmod 777)" },
                    .rewardXp = 30,
                    .setsFlags = { "solved_personality_test" },
                    .sceneryAfter = {
                        { {"terminal", "kalibrator", "display"},
                          "Kalibratoren står i hvilemodus med teksten: 'Alle er unike (men helst på samme måte)'." }
                    }
                }
            }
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
                { "nord", "stairwell_f5",    "hr_executive_gate",
                  "En forsterket sikkerhetsport mot trappegangen til 5. etasje. Krever godkjent HR-klarering." }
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
