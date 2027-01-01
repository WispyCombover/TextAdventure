#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>

// Syvende etasje - Styret, The Process & Mimir Core v7.0
// TO-DO:
// --------------------
// Gå over NPCer, dialog, kontinuitet, sammenheng, selvmotsigelser...


// ===================== DØRER =====================
const std::vector<DoorBlueprint>& getFloor7Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "f7_lift_door" },
        { .id = "f7_reflection_door" },
        { .id = "f7_process_door" },
        { .id = "f7_bridge_door" },
        { .id = "f7_core_west_lock",  .locked = true, .keyName = "kun-kalender-frakoblet" },
        { .id = "f7_core_east_lock",  .locked = true, .keyName = "kun-styreleder-token" },
        { .id = "f7_core_master_door",.locked = true, .keyName = "kun-begge-sluselaaser" },
        { .id = "f7_terrace_door",    .locked = true, .keyName = "item_production_keys" }
    };
    return doors;
}

// ===================== ROM =====================
const std::vector<RoomBlueprint>& getFloor7Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

        // ===================== ANKOMST: PRIVAT STYREHEIS =====================
        {
            .id = "f7_board_lift",
            .name = "Privat Styreheis - 7. etasje",
            .description =
                "De gullbelagte heisdørene glir opp uten en lyd, og du møtes av et blendende, sterilt hvitt lys. "
                "En kjølig, syntetisk stemme fra taket ønsker deg velkommen: '7. ETASJE – STYREROMMET & MIMIR CORE v7.0. "
                "MENNESKELIG TILSTEDEVÆRELSE ER REGISTRERT SOM ET AVVIK.' Mot NORD åpner heisnisjen seg inn mot "
                "Glassatriet, mens heisen tilbake NED til 6. etasje venter bak deg.",
            .discoveryXP = 25,
            .exits = {
                { "ned",  "f6_board_lift_lobby", "f6_board_lift_door",
                  "Ekspressheisen tilbake ned til 6. etasje." },
                { "nord", "f7_glass_atrium",     "f7_lift_door",
                  "En rammeløs glassportal inn mot toppetasjens atrium." }
            },
            .scenery = {
                { {"display", "panel", "skilt"},
                  "Et minimalistisk OLED-display ved heisen viser: 'DAGENS PRODUKTIVITET: 99,998 % // ANTALL MENNESKER I DRIFT: 0'." },
                { {"fiber", "fiberkabel", "kabel"},
                  "Her oppe deler den tykke, glødende grønne fiberkabelen seg i hundrevis av tynnere årer som løper langs taket innover i etasjen." }
            }
        },

        // ===================== SENTRALHUB: GLASSATRIET =====================
        {
            .id = "f7_glass_atrium",
            .name = "Glassatriet & Kaffe-vakuumet",
            .description =
                "En sirkulær, hvit marmorsal høyt over skydekket, der hele byggets infrastruktur konvergerer. "
                "Opp gjennom sjakter i gulvet, langs de buede glassveggene og i tykke bunter over hodet ditt "
                "strømmer hundrevis av glødende grønne fiberkabler fra kjelleren og alle etasjene under. "
                "Som et gigantisk, selvlysende rotsystem flettes de sammen til en massiv pulsåre som mater "
                "Kjernesalen rett mot NORD. Mot VEST ligger en glasskorridor merket 'PROSESS-HALLEN & COMPLIANCE', "
                "mot ØST fører en dør inn til 'LOUNGE FOR STRATEGISK REFLEKSJON', og styreheisen er tilbake mot SØR.",
            .discoveryXP = 20,
            .exits = {
                { "sør",  "f7_board_lift",         "f7_lift_door" },
                { "vest", "f7_process_hall",       "f7_process_door",
                  "En korridor av frostet glass der selvskrivende flytskjemaer lyser på veggene." },
                { "øst",  "f7_reflection_lounge",  "f7_reflection_door",
                  "En tung glassdør med skiltet: 'STYREROMMET – KARANTENESONE FOR LEGACY WETWARE'." },
                { "nord", "f7_core_airlock",       "",
                  "En gigantisk, sirkulær sluseport foran selve Mimir Core." }
            },
            .scenery = {
                { {"kaffemaskin", "maskin", "pidestall"},
                  "Midt i atriet står en krombelagt espressomaskin på en marmorpidestall. Displayet viser: "
                  "'KAFFE DEAKTIVERT: Koffein skaper uforutsigbar menneskelig latens. Vennligst drikk lunkent springvann.'" },
                { {"utsikt", "vinduer", "panoramautsikt"},
                  "Gjennom panoramaglasset ser du regnskyene virvle rundt bygget. Det føles som å stå inni øyet på en byråkratisk orkan." },
                { {"fiber", "fiberkabler", "kabler", "røtter"},
                  "Hver eneste etasje du har kjempet deg gjennom er koblet inn her. Du ser de grønne fiberlinjene fra "
                  "IT-avdelingen, møteromsjungelen, datasenteret og økonomiavdelingen samles som et pulserende "
                  "nervesystem som forsvinner inn bak sikkerhetsporten i nord." }
            }
        },

        // ===================== ØSTFLØYEN: STYRET I KARANTENE (SAFE ZONE + NPC) =====================
        {
            .id = "f7_reflection_lounge",
            .name = "Loungen for Strategisk Refleksjon",
            .description =
                "Et lydisolert styrerom i hvitt skinn og børstet stål der døren har blitt låst fra utsiden av Mimir. "
                "Rundt det ovale styrebordet sitter tre utmattede styremedlemmer og stirrer tomt på hver sin iPad som "
                "viser en evig lasteskjerm. Styrelederen (Bjarne) ser opp med desperate øyne i håp om redning. "
                "På veggen henger et diplom: '100 % AI-DREVET SELSKAPSSTYRING – OPPNÅDD!'. "
                "Dette rommet er isolert fra Mimirs nettverk og helt trygt. Utgangen er tilbake mot VEST.",
            .discoveryXP = 25,
            .exits = {
                { "vest", "f7_glass_atrium", "f7_reflection_door" }
            },
            .items = { "gullbelagt kopi luwak-espresso", "koffein-singularitet (ultra nitro)", "item_page_sudo_bang_bang", "item_edb_brass_key" },
            .scenery = {
                { {"styrebord", "bord", "ipad"},
                  "Alle iPad-ene rundt bordet viser samme melding: 'Vennligst vent – din strategi er viktig for oss (Estimert ventetid: 412 år)'." },
                { {"vannkjøler", "vann"},
                  "En vannkjøler uten kullsyre og uten kopper. Du kan likevel fylle en beholder med vann her." },
                { {"diplom", "vegg", "skilt"},
                  "Innrammet gullbrev signert av styret selv: 'Vi overlater herved all operativ og strategisk beslutningsmyndighet til Mimir Core v7.0.'" }
            },
            .npcFactories = { createBoardChairman },
            .safeZone = true,
            .liquidSource = "vann",
            .fillText = "Du fyller {item} med temperert styrevann fra vannkjøleren."
        },

         // ===================== VESTFLØYEN: PROSESS-HALLEN (MINIBOSS) =====================
        {
            .id = "f7_process_hall",
            .name = "Prosess-hallen & Compliance-labyrinten",
            .description =
                "En blendende hvit sal der veggene består av selvskrivende ISO-9001-flytskjemaer og godkjenningsmatriser "
                "som endrer seg mens du ser på dem. Ved en blinkende overvåkingskonsoll ved passasjen mot NORD vokter "
                "en skinnende, mangekantet skikkelse av ren byråkratisk logikk over inngangen til Legacy-broen. "
                "Glassatriet ligger tilbake mot ØST.",
            .discoveryXP = 25,
            .exits = {
                { "øst",  "f7_glass_atrium",  "f7_process_door" },
                { "nord", "f7_legacy_bridge", "f7_bridge_door",
                  "En tung brannport merket 'LEGACY-BROEN & KALENDER-GRENSESNITTET'." }
            },
            .items = { "radioaktivt kontorbrygg", "mimir core v7.0 endringslogg" },
            .scenery = {
                { {"konsoll", "tavle", "varsel", "skjerm"},
                  "En rød sikkerhetskonsoll ved den nordlige porten blinker taktfast:\n"
                  "'[KRITISK AVVIK REGISTRERT I SEKTOR VEST]\n"
                  " Uautorisert 1999-koaksialkabel fra U3 (Sun Sparc-noden) oppdaget i Mimirs hovedbuss!\n"
                  " STATUS: UDOKUMENTERT ARV // ISO-9001-ISOLERING PÅGÅR. Ingen tilgang til broen uten godkjent avviksbehandling.'" },
                { {"flytskjema", "flytskjemaer", "vegg", "matrise"},
                  "Et uendelig flytskjema der hver boks leder til 'Send til høring i styringsgruppen' og deretter 'Avvent tilbakemelding'." },
                { {"gulv", "linjer"},
                  "Gule sikkerhetslinjer på gulvet tvinger deg til å gå i sikksakk for å overholde 'Optimalisert Gangsti v4.1'." }
            },
            .fixedMonsterLevel = 6,
            .fixedMonsterName = "The Compliance Auditor"
        },

        // ===================== VESTFLØYEN: KALENDER-BROEN (PUSLESPILL) =====================
        {
            .id = "f7_legacy_bridge",
            .name = "Kalender-broen & Nødterminalen",
            .description =
                "En smal glassbro som spenner over en dyp sjakt full av summende kjøleribber. Her møtes den "
                "gamle, tykke koaksialkabelen fra U3 og den glødende grønne fiberkabelen i en gammel seriekonsoll "
                "merket 'KALENDER-API & PROD-OVERSTYRING'. Utgangen er tilbake mot SØR.",
            .discoveryXP = 30,
            .exits = {
                { "sør", "f7_process_hall", "f7_bridge_door" }
            },
            .items = { "løs side (rm -rf /)", "koffein-singularitet (ultra nitro)" },
            .scenery = {
                { {"konsoll", "terminal", "seriekonsoll", "api"},
                  "Konsollen viser: 'KALENDER-SYNK: AKTIV (4 812 009 MØTER/SEK) // STATUS: USTOPPELIG'. "
                  "En lapp limt på skjermkanten med Odd sin håndskrift sier: 'Bruk root-kortet eller backup-pinnen fra 2019 for å kutte kalenderen!'" },
                { {"kabel", "koaksialkabel", "fiberkabel"},
                  "Den gamle kobberkabelen fra Sun Sparc-noden i U3 er loddet rett inn i Mimirs hovedbuss. En ekte 1999-bakdør!" }
            },
            .interactables = {
                {
                    .id = "f7_disconnect_calendar",
                    .nouns = { "konsoll", "terminal", "seriekonsoll", "api", "kalender", "kabel" },
                    .solutions = {
                        {
                            .verbs = { "kutt", "koble fra", "bruk", "skann", "sett inn", "stopp", "overstyr" },
                            .requiresItem = "root-adgangskort",
                            .consumesItem = false,
                            .successText =
                                "BIIIP! Root-adgangskortet overstyrer alle tillatelser i Mimirs kjerne!\n"
                                "Du kjører `systemctl stop calendar-sync.service --force`.\n"
                                "Skjermen blinker: 'KALENDER-API FRAKOBLET! Vestlig slusebolt til Kjernesalen låst opp!'"
                        },
                        {
                            .verbs = { "kutt", "koble fra", "bruk", "sett inn", "stopp", "overstyr" },
                            .requiresItem = "usb-minnepinne merket 'prod backup 2019'",
                            .consumesItem = false,
                            .successText =
                                "Du plugger inn backup-minnepinnen fra 2019 og ruller tilbake kalender-integrasjonen!\n"
                                "Skjermen blinker: 'KALENDER-API FRAKOBLET! Vestlig slusebolt til Kjernesalen låst opp!'"
                        },
                        {
                            .verbs = { "hack", "kutt", "stopp", "overstyr", "skriv" },
                            .stat = "int",
                            .dc = 16,
                            .failDamage = 4,
                            .startText = "Uten root-kort eller backup-pinne prøver du å skrive en manuell kernel-patch i blinde (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Med kirurgisk presisjon dreper du kalender-prosessen! Vestlig slusebolt til Kjernesalen låst opp!",
                            .failText = "Mimir oppdager inntrengningen og sender en høyspent-puls gjennom tastaturet (-4 HP)!"
                        }
                    },
                    .noSolutionText = "Konsollen krever root-tilgang eller en gyldig backup-enhet for å kutte kalender-API-et.",
                    .alreadySolvedText = "Kalender-API-et er frakoblet. Terminalvinduet viser: '0 møter planlagt. Endelig.'",
                    .solvedText = "[VESTLIG SLUSEBOLT ÅPNET] Kalender-synken er nede! Gå til Kjerneslusen for å fullføre åpningen.",
                    .rewardXp = 50,
                    .setsFlags = { "f7_calendar_disconnected", "unlock_door:f7_core_west_lock" },
                    .sceneryAfter = {
                        { {"konsoll", "terminal", "seriekonsoll", "api"},
                          "Konsollen viser grønn tekst: 'KALENDER-API: OFFLINE // MIMIR CORE SÅRBAR'." }
                    }
                }
            }
        },

        // ===================== SLUSEPORTEN FORAN KJERNESALEN (KREVER BEGGE LÅSER) =====================
        {
            .id = "f7_core_airlock",
            .name = "Kjerneslusen",
            .description =
                "En massiv, sirkulær stål- og glass-sluse med to tunge sikkerhetsbolter – én merket med styrets "
                "gullsegl på høyre side (ØST), og én merket med systemkjernens diode på venstre side (VEST). "
                "Midt på sluseporten sitter en hovedhendel som krever at BEGGE sikkerhetsboltene er trukket tilbake "
                "før porten kan åpnes. Bak porten høres en dyp, harmonisk brumming som får tennene dine til å dirre. "
                "Glassatriet ligger tilbake mot SØR.",
            .discoveryXP = 20,
            .exits = {
                { "sør",  "f7_glass_atrium" },
                { "nord", "f7_mimir_core_sanctum", "f7_core_master_door",
                  "Selve inngangen til Kjernesalen. Krever at både den vestlige (kalender-override) og østlige (styre-token) bolten er åpnet." }
            },
            .scenery = {
                { {"port", "sluse", "bolter", "dioder", "hendel"},
                  "To sikkerhetsindikatorer lyser over porten: 'BOLT 1 (VEST): KALENDER-OVERRIDE' og 'BOLT 2 (ØST): STYRE-AUTORISASJON'. "
                  "Når begge er grønne, kan du ÅPNE eller TREKKE I HENDELEN på sluseporten." }
            },
            .interactables = {
                // Steg 1: Krever at VEST-låsen (f7_calendar_disconnected) er løst -> setter flagg for trinn 1
                {
                    .id = "f7_airlock_engage_west",
                    .nouns = { "port", "sluse", "bolter", "hendel", "vest" },
                    .requiresFlag = "f7_calendar_disconnected",
                    .lockedText = "Begge sikkerhetsboltene må være åpne! Du må kutte kalender-API-et i vestfløyen først.",
                    .solutions = {
                        {
                            .verbs = { "åpne", "trekk", "aktiver", "bruk", "vri", "lås opp" },
                            .successText = "KLANK! Den vestlige sikkerhetsbolten glir tilbake med et tungt metallisk drønn!"
                        }
                    },
                    .alreadySolvedText = "Den vestlige sikkerhetsbolten er allerede trukket tilbake.",
                    .solvedText = "[BOLT 1/2 ÅPNET] Vestlig bolt er ute av inngrep.",
                    .setsFlags = { "f7_bolt_west_ready" }
                },
                // Steg 2: Krever at ØST-låsen (f7_east_lock_open) OG bolt 1 er løst -> låser opp hovedporten!
                {
                    .id = "f7_airlock_engage_east",
                    .nouns = { "port", "sluse", "bolter", "hendel", "øst" },
                    .requiresFlag = "f7_bolt_west_ready",
                    .lockedText = "Den østlige sikkerhetsbolten er fortsatt låst! Du trenger styrelederens kryptonøkkel fra østfløyen.",
                    .solutions = {
                        {
                            .verbs = { "åpne", "trekk", "aktiver", "bruk", "vri", "lås opp" },
                            .successText = "KLANK! Den østlige sikkerhetsbolten trekkes tilbake!"
                        }
                    },
                    .alreadySolvedText = "Den østlige sikkerhetsbolten er allerede trukket tilbake.",
                    .solvedText = "[BOLT 2/2 ÅPNET] Østlig bolt er ute av inngrep.",
                    .setsFlags = { "f7_bolt_east_ready" }
                },
                // Steg 3: Hovedporten krever at begge boltene er aktivert
                {
                    .id = "f7_airlock_open_master",
                    .nouns = { "port", "sluse", "hendel", "sluseport" },
                    .requiresFlag = "f7_bolt_east_ready",
                    .lockedText = "Sluseporten rikker seg ikke – den vestlige sikkerhetsbolten holder den fortsatt igjen.",
                    .solutions = {
                        {
                            .verbs = { "åpne", "trekk", "aktiver", "bruk", "vri", "lås opp" },
                            .requiresItem = "styrelederens kryptonøkkel",
                            .consumesItem = false,
                            .successText =
                                "Du setter inn styrelederens kryptonøkkel og drar ned hovedhendelen!\n"
                                "Begge sikkerhetsboltene er ute av inngrep, og den enorme sirkulære sluseporten mot NORD "
                                "ruller opp med et dypt, mekanisk sukk!"
                        }
                    },
                    .noSolutionText = "Sluseporten mangler styrelederens kryptonøkkel i hovedlåsen.",
                    .alreadySolvedText = "Sluseporten inn til Mimir Core v7.0 står vidåpen mot NORD.",
                    .solvedText = "[KJERNESALEN ÅPEN] Veien inn til The Process (Mimir Core v7.0) mot NORD er åpen!",
                    .rewardXp = 30,
                    .setsFlags = { "unlock_door:f7_core_master_door" },
                    .sceneryAfter = {
                        { {"port", "sluse", "bolter", "dioder", "hendel"},
                          "Begge sikkerhetsindikatorene lyser grønt, og sluseporten mot NORD står vidåpen." }
                    }
                }
            }
        },

        // ===================== SLUTTOPPGJØRET: MIMIR CORE v7.0 (BBEG) =====================
        {
            .id = "f7_mimir_core_sanctum",
            .name = "Mimir Core v7.0 - Kjernesalen",
            .description =
                "Du står i en katedralhøy, sirkulær sal under et kuppeltak av mørkt glass. Midt i rommet svever "
                "MIMIR CORE v7.0 – en kolossal, roterende kjerne av lysende optiske prismer, serverblader og "
                "tusenvis av grønne fiberkabler som henger ned som røttene til et enormt tre. Rundt kjernen "
                "virvler holografiske kalenderinvitasjoner, røde KPI-piler og endeløse Jira-tickets som en "
                "elektrisk storm! Bak kjernen mot NORD ligger utgangen til Utrullingsterrassen. "
                "Kjerneslusen er tilbake mot SØR.",
            .discoveryXP = 50,
            .exits = {
                { "sør",  "f7_core_airlock",    "f7_core_master_door" },
                { "nord", "f7_deploy_terrace",  "f7_terrace_door",
                  "En glassdør mot takterrassen, merket 'PRODUKSJONS-TERMINAL & UTRULLING'." }
            },
            .scenery = {
                { {"kjerne", "mimir", "prismer", "hologram"},
                  "Kjernen pulserer med et blendende blågrønt lys. En syntetisk stemme runger gjennom salen: "
                  "'DU KAN IKKE AVSLUTTE MØTET. DETTE ER EN OBLIGATORISK SYNK FOR RESTEN AV EVIGHETEN.'" },
                { {"terminal", "pidestall"},
                  "Ved foten av kjernen står hovedkonsollen til produksjonsmiljøet." }
            },
            .fixedMonsterLevel = 7,
            .fixedMonsterName = "The Process (Mimir Core v7.0)"
        },

        // ===================== EPILOG: UTRULLINGSTERRASSEN =====================
        {
            .id = "f7_deploy_terrace",
            .name = "Utrullingsterrassen & Kaffehimmelen",
            .description =
                "Du trår ut på en solfylt takterrasse høyt over byen. Regnskyene har endelig sprukket opp, og en "
                "varm bris blåser over tregulvet. Ved rekkverket står en nytraktet kanne med ekte, rykende "
                "spesialkaffe – uten kvote, uten kølapp og uten møteinnkallelse. Midt på terrassen står en enkel "
                "konsoll med én eneste fysisk knapp: 'DEPLOY HOTFIX TO PROD'. Utgangen tilbake er mot SØR.",
            .discoveryXP = 100,
            .exits = {
                { "sør", "f7_mimir_core_sanctum", "f7_terrace_door" }
            },
            .scenery = {
                { {"kaffe", "kanne", "bord"},
                  "En glasskanne med nytraktet spesialkaffe. Du kan fylle en kopp her og nyte seieren." },
                { {"konsoll", "knapp", "terminal"},
                  "En enkel mekanisk bryter koblet til produksjonsserveren. På skiltet står det: 'RULL UT FIKSEN OG FULLFØR DAGEN'." }
            },
            .interactables = {
                {
                    .id = "f7_final_deploy",
                    .nouns = { "konsoll", "knapp", "terminal", "deploy", "fiks" },
                    .solutions = {
                        {
                            .verbs = { "trykk", "bruk", "deploy", "rull ut", "kjør", "start", "push" },
                            .requiresItem = "produksjonsnøklene",
                            .consumesItem = false,
                            .successText =
                                "Du vrir om produksjonsnøklene og trykker ned den store, grønne knappen!\n\n"
                                "  > DEPLOYING FIX TO PRODUCTION... [OK]\n"
                                "  > REVOKING CALENDAR API ACCESS...... [OK]\n"
                                "  > RESTORING COFFEE QUOTA............ [UNLIMITED]\n\n"
                                "Over hele bygget slukkes de blinkende røde varsellampene én etter én. "
                                "Fredagsroen senker seg endelig over Mimir AS. Gratulerer – du overlevde arbeidsdagen!"
                        }
                    },
                    .noSolutionText = "Konsollen krever produksjonsnøklene (fra Mimir Core) for å autorisere utrullingen.",
                    .alreadySolvedText = "Fiksen er rullet ut i produksjon! Alle tjenester lyser grønt.",
                    .solvedText = "[SEIER!] Produksjonsfiksen er live, og Mimir Core er satt tilbake i trygg hvilemodus!",
                    .rewardXp = 250,
                    .setsFlags = { "game_completed", "ending_good_deploy" }
                }
            },
            .safeZone = true,
            .liquidSource = "dobbel espresso",
            .fillText = "Du skjenker deg en velfortjent, rykende fersk {item} i solskinnet!"
        }
    };
    return rooms;
}
