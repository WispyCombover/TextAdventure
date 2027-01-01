#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>

// Sjette etasje - Ledelse, Visjon & Strategi
// TO-DO:
// --------------------
// Gå over NPCer, dialog, kontinuitet, sammenheng, selvmotsigelser...


// ===================== DØRER =====================
const std::vector<DoorBlueprint>& getFloor6Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "f6_main_door" },
        { .id = "f6_restroom_door" },
        { .id = "f6_consultant_door" },
        { .id = "f6_vision_door" },
        { .id = "f6_kpi_door" },
        { .id = "f6_ceo_door",        .locked = true, .keyName = "kun-ceo-kode" },
        { .id = "f6_crisis_door" },
        { .id = "f6_board_lift_door", .locked = true, .keyName = "kun-styreheis-klarering" }
    };
    return doors;
}

// ===================== ROM =====================
const std::vector<RoomBlueprint>& getFloor6Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

        // ===================== TRAPPEGANG =====================
        {
            .id = "stairwell_f6",
            .name = "Direktørtrappen - 6. etasje",
            .description =
                "Trappen munner ut i en eksklusiv repos kledd i mørk valnøtt og børstet messing. "
                "På en dobbel dør mot NORD henger et gullbelagt skilt: '6. ETASJE – TOPPLEDELSE, VISJON & STRATEGI'. "
                "Den tykke, glødende grønne fiberkabelen fra etasjene under løper langs taklisten og forsvinner inn "
                "under dørstokken. Skriv 'trapp' eller 'etasje' for å gå nedover.",
            .discoveryXP = 20,
            .exits = {
                { "nord", "f6_exec_lounge", "f6_main_door",
                  "Dobbel valnøttdør med messinghåndtak. Det dufter svakt av dyr espresso og ubegrunnet selvtillit." }
            },
            .scenery = {
                { {"oversikt", "skilt", "etasjer"},
                  "Etasjeoversikt:\n"
                  "  7. etasje: Styret / The Process / Mimir Core (Kun privat styreheis)\n"
                  "  6. etasje: Ledelse, Visjon & Strategi (Du er her)\n"
                  "  5. etasje: Økonomi, Controlling & Juridisk\n" },
                { {"fiber", "fiberkabel", "kabel"},
                  "Den grønnlige fiberkabelen pulserer raskere her oppe, som om hele etasjen er koblet på respirator." }
            }
        },

        // ===================== FORVÆRELSET & EKSEKUTIV-LOUNGE =====================
        {
            .id = "f6_exec_lounge",
            .name = "Eksekutiv-loungen & Forværelset",
            .description =
                "Et overdådig venterom med panoramavinduer ut mot regnværet, dype skinnlenestoler og en gullbelagt "
                "espressomaskin på en marmordisk. Mot VEST ligger et privat toalett, og mot NORD åpner rommet seg "
                "inn mot det lange Strategi-galleriet. Utgangen tilbake til direktørtrappen er mot SØR.",
            .discoveryXP = 20,
            .exits = {
                { "sør",  "stairwell_f6",         "f6_main_door" },
                { "vest", "f6_exec_restroom",     "f6_restroom_door",
                  "Diskré dør i mørkt tre merket 'PRIVAT FASILITET – KUN LEDERGRUPPEN'." },
                { "nord", "f6_strategy_gallery",  "",
                  "En høy buegang inn til Strategi-galleriet." }
            },
            .scenery = {
                { {"espressomaskin", "kaffemaskin", "maskin", "disk"},
                  "En gullbelagt italiensk espressomaskin som brygger på kopi luwak-bønner importert på 'strategisk studietur'. "
                  "Du kan fylle en kopp eller flaske med dobbel espresso her." },
                { {"vinduer", "panoramavinduer", "utsikt"},
                  "Utenfor pisker regnet mot glasset, men inne i loungen står en sollampe på full styrke med skiltet 'EVIG SOMMER PÅ TOPPEN'." },
                { {"lenestoler", "stoler", "bord"},
                  "På det lave glassbordet ligger et magasin med tittelen 'Årets Leder 2025' – forsiden viser et bilde av en tom Patagonia-vest." }
            },
            .npcFactories = { createExecutiveAssistant },
            .liquidSource = "dobbel espresso",
            .fillText = "Den gullbelagte maskinen maler lydløst og fyller {item} med eksekutiv dobbel espresso!"
        },

        // ===================== PRIVAT TOALETT (SAFE ZONE) =====================
        {
            .id = "f6_exec_restroom",
            .name = "Gullkran-spa & Privat Toalett",
            .description =
                "Et baderom mer påkostet enn hele IT-avdelingen til sammen. Vasken har sensorstyrte gullkraner, "
                "håndklærne er monogrammerte, og et duftlys på benken sprer 'Duft av Aksjonærverdi'. "
                "Her oppe tør ingen mellomledere å banke på. Utgangen er tilbake mot ØST.",
            .discoveryXP = 15,
            .exits = {
                { "øst", "f6_exec_lounge", "f6_restroom_door" }
            },
            .items = { "koffein-singularitet (ultra nitro)" },
            .scenery = {
                { {"kran", "gullkran", "vask"},
                  "En vask i svart marmor med gullkraner. Du kan fylle vann her hvis du vil." },
                { {"duftlys", "lys", "benk"},
                  "Et duftlys fra et eksklusivt konsulenthus. Etiketten lover '+15 % EBITDA ved kontinuerlig brenning'." }
            },
            .safeZone = true,
            .liquidSource = "vann",
            .fillText = "Du fyller {item} med filtrert, ionisert styrevann fra gullkranen."
        },

        // ===================== STRATEGI-GALLERIET (HUB) =====================
        {
            .id = "f6_strategy_gallery",
            .name = "Strategi-galleriet",
            .description =
                "En bred, galleriaktig korridor med spotbelysning rettet mot gigantiske, abstrakte malerier. "
                "Den glødende grønne fiberkabelen løper synlig i en glasskanal midt i taket hele veien mot NORD, "
                "der Styreheis-vestibylen ligger. Mot VEST leder en glassdør inn til Konsulent-buret, og mot ØST "
                "ligger KPI-observatoriet. Eksekutiv-loungen er tilbake mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "f6_exec_lounge" },
                { "vest", "f6_consultant_bullpen", "f6_consultant_door",
                  "Frostet glassdør merket 'EKSTERNE RÅDGIVERE & DIGITAL TRANSFORMASJON'." },
                { "øst",  "f6_kpi_observatory",    "f6_kpi_door",
                  "Dobbel glassdør merket 'KPI-OBSERVATORIET & MÅLSTYRING'." },
                { "nord", "f6_board_lift_lobby",   "",
                  "Galleriet munner ut i en sirkulær vestibyle foran den private styreheisen." }
            },
            .scenery = {
                { {"malerier", "maleri", "kunst", "bilde"},
                  "Et tre meter bredt hvitt lerret med en ørliten blå prikk i hjørnet. Messingskiltet under sier: "
                  "'Tittel: Synergi i Q4. Innkjøpspris: 1 250 000 kr (tatt fra driften sin serverbudsjettpost)'." },
                { {"fiber", "fiberkabel", "kanal", "tak"},
                  "Fiberkabelen ligger beskyttet bak panserglass i taket, som et hellig relikvie som leder rett inn i heissjakten i nord." }
            }
        },

        // ===================== VESTFLØYEN: KONSULENT-BURET (RANDOM ENCOUNTERS) =====================
        {
            .id = "f6_consultant_bullpen",
            .name = "Konsulent-buret",
            .description =
                "Et glassbur fylt med hvite tavler dekket av 2x2-matriser, Gartner-kvadranter og uåpnede blokker med "
                "fakturabilag. Luften lukter av dyr parfyme og kopipapir. Mot NORD leder en skyvedør inn til "
                "Visjons-verkstedet, mens Strategi-galleriet ligger tilbake mot ØST."
                "Ved en av tavlene står en hyperenergisk AI-evangelist og tegner trekanter i luften.",
            .discoveryXP = 15,
            .exits = {
                { "øst",  "f6_strategy_gallery", "f6_consultant_door" },
                { "nord", "f6_vision_room",      "f6_vision_door",
                  "Skyvedør merket 'VISJONS-VERKSTEDET – KUN FOR PARTNERE'." }
            },
            .items = { "utbetalingsbilag", "sluttrapport: prosjekt optimal fremtid", "monster nitro (super dry)" },
            .scenery = {
                { {"tavler", "matrise", "2x2"},
                  "En 2x2-matrise der alle fire feltene er merket 'Mer Konsulenttimer'. Nederst står det: "
                  "'Hvis noen spør hva vi egentlig leverer, snu på flisa og kall det en helhetlig reise'." },
                { {"pult", "notat", "faktura"},
                  "Et håndskrevet notat på en gullkantet blokk: 'Koden til CEO-kontoret er det samme som vårt nye "
                  "synergimål i prosent: 4200. Ikke si det til IT.'" }
            },
            .npcFactories = { createAiEvangelist },
            .monsterChancePercent = 65,
            .monsterPool = {
                {6, "The Zero-Day Exploit"},
                {6, "The Compliance Auditor"},
                {6, "The Phantom Invoice"}
            },
            .interactables {
                {
                    .id = "bg_vibecoder_ai_deck",
                    .nouns = { "tavler", "matrise", "2x2", "whiteboard", "boards", "matrix" },
                    .requiresFlag = "bg_vibecoder",
                    .solutions = {
                        {
                            .verbs = { "prompt", "generer", "skriv", "tegn", "vibe", "generate", "write", "draw" },
                            .successText =
                                "Du skriver tre buzzwords ('Agentic', 'Blockchain', 'Synergy') på whiteboarden og "
                                "lar språkmodellen på mobilen hallusinere resten av 2x2-matrisen.\n"
                                "Konsulent-algoritmen i rommet blir så imponert at den spytter ut en premieboks!"
                        }
                    },
                    .alreadySolvedText = "2x2-matrisen din henger allerede øverst på hedersplassen i Konsulent-buret.",
                    .solvedText = "[VIBE-BONUS] Du fikk en 'monster nitro (super dry)' og +35 XP!",
                    .rewardItems = { "monster nitro (super dry)" },
                    .rewardXp = 35
                }
            }
        },

        // ===================== VESTFLØYEN: VISJONS-VERKSTEDET (MINIBOSS) =====================
        {
            .id = "f6_vision_room",
            .name = "Visjons-verkstedet & PowerPoint-alteret",
            .description =
                "Et mørklagt auditorium der en gigantisk 8K-projektor lyser opp veggen med lysbilde 412 av 900: "
                "'LEVERAGING AI BLOCKCHAIN SYNERGY IN THE CLOUD'. Rundt et sirkulært glasstablå sitter tomme "
                "designer-stoler, og ved talerstolen svever en uhyggelig skikkelse dekket av endeløse PowerPoint-utskrifter. "
                "Utgangen er tilbake mot SØR.",
            .discoveryXP = 25,
            .exits = {
                { "sør", "f6_consultant_bullpen", "f6_vision_door" }
            },
            .items = { "løs side (git push --force)", "overklokket monster-brygg" },
            .scenery = {
                { {"projektor", "lysbilde", "vegg", "skjerm"},
                  "Lysbilde 412 viser en pil som peker på en sirkel som peker på en trekant. "
                  "I foredragsnotatene nederst står det: 'Husk: Ikke la noen stille konkrete spørsmål om hva produktet faktisk gjør!'" },
                { {"talerstol", "bord", "utskrifter"},
                  "På talerstolen ligger et utkast til årets generalforsamling: 'FASE 3: FJERN MENNESKELIG INNHOLD FRA STYREROMMET. Mimir Core v7.0 tar over all beslutningsmyndighet fra kl. 09:00. MERK: Siste overstyringsknapp for styreheisen er flyttet til CEO-pulten i østfløyen.'" }
            },
            .fixedMonsterLevel = 6,
            .fixedMonsterName = "The Compliance Auditor"
        },

        // ===================== ØSTFLØYEN: KPI-OBSERVATORIET (RANDOM ENCOUNTERS) =====================
        {
            .id = "f6_kpi_observatory",
            .name = "KPI-observatoriet",
            .description =
                "Et sirkulært rom der veggene er dekket av blinkende dashbord og kurver som alle peker bratt oppover. "
                "Ser du nærmere etter, har noen snudd Y-aksen opp-ned og malt alle røde tall grønne. "
                "Mot NORD leder en tung panserdør med kodelås inn til Hjørnekontoret, mens Strategi-galleriet er tilbake mot VEST.",
            .discoveryXP = 15,
            .exits = {
                { "vest", "f6_strategy_gallery", "f6_kpi_door" },
                { "nord", "f6_ceo_office",       "f6_ceo_door",
                  "En massiv mahognidør med digitalt kodepanel merket 'CEO – HJØRNEKONTORET'." }
            },
            .scenery = {
                { {"dashbord", "kurver", "skjermer", "kpi"},
                  "Hovedskjermen viser: 'ANTALL MØTER PER ANSATTE: +480 % // FAKTISK KODE PRODUSERT: -98 % // KONKLUSJON: GRØNN STATUS!'." },
                { {"kodepanel", "dør", "lås", "panel"},
                  "Kodepanelet til CEO-kontoret ber om en 4-sifret kode. På skjermen står det: 'Oppgi årets synergimål i prosent (4 siffer)'." }
            },
            .monsterChancePercent = 65,
            .monsterPool = {
                {6, "The Zero-Day Exploit"},
                {6, "The Compliance Auditor"},
                {6, "The Spreadsheet Lich"}
            },
            .interactables = {
                {
                    .id = "f6_ceo_door_keypad",
                    .nouns = { "kodepanel", "dør", "lås", "panel", "kode" },
                    .commands = { "4200", "tast 4200", "kode 4200" },
                    .solutions = {
                        {
                            .verbs = { "4200" },
                            .successText =
                                "Du taster inn 4200 på panelet. Displayet blinker grønt: 'SYNERGIMÅL BEKREFTET – VELKOMMEN SJEF!' "
                                "Den tunge mahognidøren mot NORD klikker opp."
                        }
                    },
                    .noSolutionText = "Kodepanelet krever en 4-sifret tallkode. Kanskje konsulentene i vestfløyen har skrevet ned synergimålet?",
                    .alreadySolvedText = "Kodepanelet lyser grønt, og døren til Hjørnekontoret mot NORD står åpen.",
                    .solvedText = "[DØR LÅST OPP] Veien inn til Hjørnekontoret mot NORD er åpen!",
                    .rewardXp = 25,
                    .setsFlags = { "f6_ceo_door_unlocked", "unlock_door:f6_ceo_door" },
                    .sceneryAfter = {
                        { {"kodepanel", "dør", "lås", "panel"},
                          "Kodepanelet til CEO-kontoret lyser grønt: 'TILGANG INNVILGET'." }
                    }
                }
            }
        },

        // ===================== ØSTFLØYEN: HJØRNEKONTORET (CEO-SUITEN) =====================
        {
            .id = "f6_ceo_office",
            .name = "Hjørnekontoret - CEO-suiten",
            .description =
                "Et enormt hjørnekontor med glassvegger på to sider, en grønn putting-matte for golf og et skrivebord "
                "av herdet glass helt uten datamaskin. Bak skrivebordet står en skreddersydd utstillingsdukke ikledd "
                "en mørkeblå Patagonia-vest med et messingskilt: 'CEO v2.4 – AUTOMATISERT AV MIMIR CORE'. "
                "Utgangen er tilbake mot SØR.",
            .discoveryXP = 25,
            .exits = {
                { "sør", "f6_kpi_observatory", "f6_ceo_door" }
            },
            .items = { "svart hull-brygg", "styrets gullklubbe" },
            .scenery = {
                { {"skrivebord", "bord", "glassbord"},
                  "På det blankpolerte glassbordet ligger en golfball, en gullpenn og en nødkonsoll for Styreheisen. "
                  "En lapp under glassplata sier: 'Styremedlemmene gikk inn i 7. etasje for å feire 100 % automatisering. "
                  "Mimir låste døren fra innsiden fem sekunder senere. Bruk konsollen på pulten for å tilkalle heisen.'" },
                { {"dukke", "utstillingsdukke", "vest", "patagonia"},
                  "Utstillingsdukken har en innebygd høyttaler i brystlommen. Når du trykker på den, sier den med "
                  "entusiastisk stemme: 'Vi står overfor spennende tider og må snu alle steiner... BZZZT... REKALIBRERER: Menneskelig ledelse er avviklet. Styremedlemmene er plassert i karantene i 7. etasje. Ikke kom opp.'" },
                { {"golf", "putting-matte", "matte"},
                  "En kunstgressmatte med en automatisk ballretur. Koppen er merket 'Q4 Bonus'." }
            },
            .interactables = {
                {
                    .id = "f6_ceo_lift_override",
                    .nouns = { "konsoll", "nødkonsoll", "knapp", "skrivebord", "bord", "heis" },
                    .solutions = {
                        {
                            .verbs = { "trykk", "bruk", "aktiver", "start", "tilkall", "overstyr" },
                            .successText =
                                "Du trykker på den røde overstyringsknappen under CEO-pulten.\n"
                                "Et fjernt, tungt *KLUNK!* runger fra Styreheis-vestibylen ute i galleriet idet sikkerhetslåsen "
                                "til 7. etasje slipper taket!"
                        }
                    },
                    .alreadySolvedText = "Nødkonsollen lyser grønt: 'STYREHEIS FRIGJORT – 7. ETASJE TILGJENGELIG'.",
                    .solvedText = "[STYREHEIS LÅST OPP] Privatheisen til 7. etasje i vestibylen er nå klar!",
                    .rewardXp = 40,
                    .setsFlags = { "f6_board_lift_unlocked", "unlock_door:f6_board_lift_door" },
                    .sceneryAfter = {
                        { {"skrivebord", "bord", "glassbord"},
                          "Nødkonsollen på CEO-pulten lyser grønt og bekrefter at styreheisen står klar i vestibylen." }
                    }
                }
            }
        },

        // ===================== NORD: STYREHEIS-VESTIBYLEN =====================
        {
            .id = "f6_board_lift_lobby",
            .name = "Styreheis-vestibylen",
            .description =
                "En sirkulær marmorsalong helt i nordenden av etasjen. Midt i veggen står de gullbelagte dørene til "
                "den private ekspressheisen opp til 7. etasje. Den tykke, grønne fiberkabelen snor seg rundt "
                "heissjakten og forsvinner rett opp gjennom taket. Mot ØST ligger et lite krise-rom. "
                "Strategi-galleriet ligger tilbake mot SØR.",
            .discoveryXP = 20,
            .exits = {
                { "sør", "f6_strategy_gallery" },
                { "øst", "f6_crisis_room", "f6_crisis_door",
                  "Lydisolert dør merket 'KRISEHÅNDTERING & PR-BEREDSKAP'." },
                { "opp", "f7_board_lift", "f6_board_lift_door",
                   "Gullbelagt heisdør merket '7. ETASJE – STYREROMMET / MIMIR CORE'." }
            },
            .scenery = {
                { {"heis", "heisdør", "styreheis", "dør"},
                  "En privat ekspressheis uten etasjeknapper – den går kun til 7. etasje. Et display over døren viser "
                  "om overstyringen fra CEO-kontoret er aktivert." },
                { {"fiber", "fiberkabel", "kabel"},
                  "Kabelen pulserer så kraftig her at det dirrer i marmorgulvet under skoene dine." }
            }
        },

        // ===================== KRISEHÅNDTERING & PR-ROMMET (SAFE ZONE) =====================
        {
            .id = "f6_crisis_room",
            .name = "Krisehåndtering & Champagne-kjøleren",
            .description =
                "Et lydtett bakrom med en kjøler full av alkoholfri sjampanje til 'vellykkede omorganiseringer', "
                "en makuleringsmaskin og en bunke forhåndsskrevne pressemeldinger. Dette er siste trygge havn før "
                "toppetasjen. Utgangen er tilbake mot VEST.",
            .discoveryXP = 15,
            .exits = {
                { "vest", "f6_board_lift_lobby", "f6_crisis_door" }
            },
            .items = { "radioaktivt kontorbrygg", "gullbelagt kopi luwak-espresso", "monster nitro (super dry)" },
            .scenery = {
                { {"pressemeldinger", "papirer", "bord"},
                  "En bunke ferdigtrykte ark: 'VI TAR FULLT ANSVAR (UTEN KONSEKVENSER): Vi beklager eventuelle ulemper "
                  "for våre brukere mens vi optimaliserer vår kjerneleveranse.'" },
                { {"kjøler", "champagne", "flasker"},
                  "Flasker med musserende eplemost merket 'Q4 Bonuskickoff – AVLYST'." }
            },
            .safeZone = true
        }
    };
    return rooms;
}
