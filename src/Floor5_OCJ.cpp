#include "RoomBlueprint.h"
#include "NPC.h"
#include <memory>

// Femte etasje - Utvidet med mellomrom, random encounters og side-quest
// TO-DO:
// --------------------
// Gå over NPCer, dialog, kontinuitet, sammenheng, selvmotsigelser...


// ===================== DØRER =====================
const std::vector<DoorBlueprint>& getFloor5Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "f5_main_door" },
        { .id = "f5_accounting_door" },
        { .id = "f5_controlling_door" },
        { .id = "f5_expense_door" },
        { .id = "f5_contract_door" },
        { .id = "f5_legal_door" },
        { .id = "f5_vault_door",         .locked = true, .keyName = "2026" },
        { .id = "f5_exec_stairs_door",   .locked = true, .keyName = "kun-signert-fullmakt" },
        { .id = "f5_deadline_hall_door" }
    };
    return doors;
}

// ===================== ROM =====================
const std::vector<RoomBlueprint>& getFloor5Rooms() {
    static const std::vector<RoomBlueprint> rooms = {

        // ===================== TRAPPEGANG =====================
        {
            .id = "stairwell_f5",
            .name = "Trappegangen - 5. etasje",
            .description =
                "Trappen ender her i en massiv eikedør med messingskilt: '5. ETASJE – ØKONOMI, CONTROLLING & JURIDISK'. "
                "Gulvet er dekket av mørkegrønn marmorimitasjon, og luften lukter av dyr kaffe, ferskt blekk og "
                "passiv-aggressiv budsjettdisiplin. Fra den andre siden av døren høres en jevn, mekanisk ticking "
                "og et lavt, sint brøl som får lysrørene til å flimre. Døren INN står på gløtt. "
                "Skriv 'trapp' eller 'etasje' for å gå nedover.",
            .discoveryXP = 15,
            .exits = {
                { "inn", "f5_antechamber", "f5_main_door",
                  "Dobbel eikedør med messingskilt. Noe stort rører seg bak den." }
            },
            .scenery = {
                { {"oversikt", "skilt", "etasjer"},
                  "Etasjeoversikt:\n"
                  "  7. etasje: Styret / The Process / Mimir Core (Kun intern heis)\n"
                  "  6. etasje: Ledelse (Krever signert fullmakt fra Juridisk)\n"
                  "  5. etasje: Økonomi, Controlling & Juridisk (Du er her)\n"},
                { {"messingskilt", "dør"},
                  "Under avdelingsnavnet har noen gravert inn: 'Tid er penger, og du er allerede på overtid'." }
            }
        },

        // ===================== ANTECHAMBER (BUFFER) =====================
        {
            .id = "f5_antechamber",
            .name = "Kvartalsavslutnings-foajeen",
            .description =
                "Du kommer ut i en lav, dempet foaje med mørkegrønn marmor og en tung eikedør mot NORD. "
                "Gjennom den smale glassstripen i døren skimter du den gigantiske nedtellingsklokken og noe enormt som beveger seg. "
                "Luften er tett av papirstøv og en nesten fysisk følelse av forsinkelse. "
                "Til VEST står en umerket dør på gløtt. En blek kvinne i krøllete bluse lener seg tungt mot veggen og prøver å få pusten under kontroll.",
            .discoveryXP = 15,
            .exits = {
                { "sør",  "stairwell_f5",         "f5_main_door" },
                { "nord", "f5_deadline_hall",     "f5_deadline_hall_door",
                  "Den tunge eikedøren. Gjennom glasset ser du den røde klokken og fiberkabelen. Noe stort rører seg der inne." },
                { "vest", "f5_controller_closet", "",
                  "En smal, umerket dør. Det lukter kaffe og panikk der inne." }
            },
            .scenery = {
                { {"dør", "eikedør", "glass"},
                  "Gjennom den smale glassstripen ser du den røde nedtellingsklokken låst på -00:00:01 og den tykke grønne fiberkabelen som går rett inn i ryggen på noe enormt." },
                { {"gulv", "marmor"},
                  "Mørkegrønn marmor med fine hvite årer. Noen har sølt kaffe i form av et fotavtrykk som peker mot døren i nord." },
                { {"benk", "sofa", "sittegruppe"},
                  "En hard, designet sittegruppe i grått stoff. Den er ment for å se imøtekommende ut. Den er det ikke." }
            },
            .npcFactories = { createShakenController },
            .safeZone = false
        },

        // ===================== TRYGT SIDE-ROM =====================
        {
            .id = "f5_controller_closet",
            .name = "Controlling – Nødskap / Pause-rom",
            .description =
                "Et lite, vindusløst skap som en gang var ment for ringpermer. Nå står det en skjev kontorstol, en halvfull termos og en haug med utskrevne budsjettlinjer på gulvet. "
                "Døren kan lukkes og låses innenfra. Her inne er det stille nok til at du hører ditt eget hjerte. "
                "Utgangen er tilbake mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst", "f5_antechamber" }
            },
            .items = { "utbetalingsbilag" },
            .scenery = {
                { {"termos", "kaffe"},
                  "En termos merket 'Kostnadssted 404 – IKKE RØR'. Innholdet er kaldt, men teknisk sett kaffe." },
                { {"papirer", "budsjett", "utskrifter"},
                  "Utskrifter merket 'Q4 Forecast – DO NOT SHOW TO MANAGEMENT'. Tallene er røde overalt. "
                  "Én side er merket med rød tusj: 'Hvis Deadlinemonsteret ser denne, er vi ferdige.'" },
                { {"stol", "kontorstol"},
                  "En skjev, justerbar kontorstol. Ryggstøtten er knekt i den nøyaktige vinkelen en controller sitter i etter 14 timer." }
            },
            .safeZone = true,
            .liquidSource = "kaffe",
            .fillText = "Du heller den siste resten av kald controller-kaffe i {item}."
        },

        // ===================== TIDLIG SHOWDOWN: KVARTALSAVSLUTNINGS-SALEN =====================
        {
            .id = "f5_deadline_hall",
            .name = "Kvartalsavslutnings-salen",
            .description =
                "Du trår inn i en stor, halvsirkelformet sal dominert av en gigantisk digital nedtellingsklokke på bakveggen "
                "som blinker rødt: 'Q4 LEVERANSE: T-MINUS 00:00:01 – FORSINKET'. Gulvet er strødd med krøllete timelister, "
                "tomme energidrikkbokser og knuste kaffekopper. Midt i salen ruver THE DEADLINE MONSTER over et alter av "
                "uleste e-poster! Fra taket henger en tykk, glødende grønn fiberkabel som går rett inn i ryggen på uhyret "
                "og forsvinner oppover mot 6. etasje. Mot VEST ligger Regnskapslandskapet og Controlling-fløyen, "
                "mot ØST ligger Kontraktsgalleriet og Juridisk avdeling, og mot NORD vokter en gitterport trappen opp til 6. etasje.",
            .discoveryXP = 25,
            .exits = {
                { "sør",  "f5_antechamber",        "f5_deadline_hall_door",
                  "Tilbake til foajeen. Døren føles plutselig veldig tynn." },
                { "vest", "f5_accounting_bullpen", "f5_accounting_door",
                  "Glassdør merket 'REGNSKAP, BILAG & CONTROLLING'." },
                { "øst",  "f5_contract_corridor",  "f5_contract_door",
                  "Tung mahognidør merket 'KONTRAKTSGALLERIET & JURIDISK AVDELING'." },
                { "nord", "f5_exec_stairwell",     "f5_exec_stairs_door",
                  "En forsterket sikkerhetsport merket 'ADGANG TIL 6. ETASJE (LEDELSE) – KREVER SIGNERT FULLMAKT FRA JURIDISK'." }
            },
            .scenery = {
                { {"fiberkabel", "kabel", "tak", "fiber"},
                  "Den samme tykke, grønnlige fiberkabelen du så i kjernehvelvet i U3! Den løper fra kjelleren, "
                  "rett gjennom gulvet her, og videre opp gjennom taket mot 6. og 7. etasje. Deadlinemonsteret var bare "
                  "et symptom – den virkelige hjernen bak kaoset sitter helt på toppen!" },
                { {"klokke", "nedtelling", "display"},
                  "Nedtellingsklokken har låst seg på '-00:00:01' og piper hvert sekund. Under står det med rød skrift: "
                  "'PRODUKSJONSNØKLENE ER DEAKTIVERT AV MIMIR CORE v7.0 (7. ETASJE). MANUELL OVERSTYRING KREVES I STYREROMMET.'" },
                { {"alter", "eposter", "timelister"},
                  "Hauger med utskrifter merket 'HASTER!', 'ASAP!' og 'KAN VI TA EN KJAPP SYNK FØR HELGEN?'. "
                  "Noen av dem er halvveis oppspist." },
                { {"gulv", "kaffekopper", "bokser"},
                  "Knuste porselenskopper og tomme Monster-bokser. Det ser ut som om flere folk prøvde å kjempe eller flykte." }
            },
            .fixedMonsterLevel = 6,
            .fixedMonsterName = "The Deadline Monster"
        },

        // ===================== MELLOMROM VEST: REGNSKAPSLANDSKAPET (RANDOM ENCOUNTERS) =====================
        {
            .id = "f5_accounting_bullpen",
            .name = "Regnskapslandskapet - Bilagsbunkeren",
            .description =
                "Et endeløst rutenett av grå kontoravlukker fylt til randen med gulnede bilag, knitrende matriseprintere "
                "og krøllete avstemmingslister. Lysrørene i taket flimrer i takt med tallknuser-serverne, og det lukter "
                "svidd toner og kald filterkaffe. Mot VEST leder en glassdør videre inn til selve Controlling-avdelingen, "
                "mot SØR står en dør merket 'REISEREGNING & REPRESENTASJON', og Kvartalsavslutnings-salen ligger mot ØST.",
            .discoveryXP = 15,
            .exits = {
                { "øst",  "f5_deadline_hall",    "f5_accounting_door" },
                { "vest", "f5_controlling_wing", "f5_controlling_door",
                  "Dobbel glassdør merket 'CONTROLLING & BUDSJETTSTYRING – ADGANG KUN MED GODKJENT KOSTNADSSTED'." },
                { "sør",  "f5_expense_lounge",   "f5_expense_door",
                  "Halvåpen dør merket 'REISEREGNING, DIETT & REPRESENTASJON'." }
            },
            .items = { "halvspist energibar", "rosa monster (pipeline punch)" },
            .scenery = {
                { {"printer", "matriseprinter", "utskrift"},
                  "En gammel matriseskriver som spytter ut endeløse remser med teksten: 'AVVIK I DEBET/KREDIT: 0,01 KR – AVBRYT ALT ARBEID'." },
                { {"avlukke", "pult", "kvittering"},
                  "På en av pultene ligger en krøllete lapp: 'Sjefen har barrikadert seg bak Excel-skjermene i vest. "
                  "Han er helt besatt av celle Z994 – én eneste #REF!-feil og hele korthuset raser sammen.'" }
            },
            .monsterChancePercent = 65,
            .monsterPool = {
                {5, "The Memory Leak Hydra"},
                {5, "The Infinite Loop Swarm"},
                {6, "The Zero-Day Exploit"},
                {6, "The Compliance Auditor"}
            },
            .interactables = {
                {
                    .id = "f5_payroll_printer_shutdown",
                    .nouns = { "printer", "matriseprinter", "utskrift", "remse" },
                    .requiresFlag = "payroll_server_shutdown",
                    .solutions = {
                        {
                            .verbs = { "les", "se", "undersøk", "sjekk" },
                            .successText =
                                "Du drar frem den ferske papirremse fra matriseprinteren. Med store blokkbokstaver står det:\n"
                                "'*** KRITISK FEIL: LØNNSSERVER 503 ER OFFLINE! LØNNSUTBETALINGER Q4: 0,00 KR ***\n"
                                "MERKNAD FRA CONTROLLING: Budsjettet går endelig i balanse. Ikke skru den på igjen.'"
                        }
                    },
                    .alreadySolvedText = "Matriseprinteren spytter fortsatt ut remser med 'LØNNSUTBETALINGER Q4: 0,00 KR (Server 503 offline)'.",
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"printer", "matriseprinter", "utskrift"},
                          "Matriseskriveren spytter ut endeløse remser med teksten: 'LØNNSUTBETALINGER Q4: 0,00 KR (Server 503 offline) – BUDSJETT I BALANSE'." }
                    }
                },
                {
                    .id = "f5_payroll_printer_fixed",
                    .nouns = { "printer", "matriseprinter", "utskrift", "remse" },
                    .requiresFlag = "payroll_loop_fixed",
                    .solutions = {
                        {
                            .verbs = { "les", "se", "undersøk", "sjekk" },
                            .successText =
                                "Du tar en titt på utskriften fra matriseprinteren:\n"
                                "'STATUS SERVER 503: OPTIMALISERT (while-løkke avsluttet med break;).\n"
                                "Strømkostnad redusert med 43 %. Lønnskjøring fullført på rekordtid.'"
                        }
                    },
                    .alreadySolvedText = "Matriseprinteren skriver rolig ut grønne statusrapporter etter at du fikset løkken i 503.",
                    .rewardXp = 10,
                    .sceneryAfter = {
                        { {"printer", "matriseprinter", "utskrift"},
                          "Matriseskriveren spytter ut ryddige lister merket: 'SERVER 503: OPTIMALISERT – STRØMBUDSJETT INNENFOR RAMMEN'." }
                    }
                }
            },
        },

        // ===================== SIDE-ROM VEST: REISEREGNING & REPRESENTASJON =====================
        {
            .id = "f5_expense_lounge",
            .name = "Reiseregning & Representasjons-salongen",
            .description =
                "Et merkelig luksuriøst bakrom gjemt bak regnskapsavlukkene. Langs veggen står esker med uåpnede "
                "taxfree-varer merket 'KUNDEMØTE (INTERNT)', en ødelagt kvitteringsskanner og en bunke gullkantede "
                "firmakort som er klippet i to. Utgangen er tilbake mot NORD.",
            .discoveryXP = 15,
            .exits = {
                { "nord", "f5_accounting_bullpen", "f5_expense_door" }
            },
            .items = { "dobbel espresso", "gaffateip", "rosa monster (pipeline punch)" },
            .scenery = {
                { {"skanner", "kvitteringsskanner", "maskin"},
                  "En kvitteringsskanner med rød feilmelding: 'PAPIRSTOPP: Taxfree-kvittering fra Gardermoen kl. 04:15 godtas ikke som faglitteratur'." },
                { {"esker", "taxfree", "flasker"},
                  "Tomme gaveesker og uåpnede poser med overpriset flyplass-sjokolade merket 'Strategisk relasjonsbygging'." },
                { {"safe", "skrin", "kasse"},
                  "Et lite metallskrin merket 'NØDKASSE FOR REPRESENTASJON'. Lokket sitter fast i gammel kaffe." }
            },
            .interactables = {
                {
                    .id = "f5_expense_petty_cash",
                    .nouns = { "safe", "skrin", "kasse", "lokk" },
                    .solutions = {
                        {
                            .verbs = { "bryt", "åpne", "tving", "dirk", "slå" },
                            .stat = "str",
                            .dc = 13,
                            .startText = "Du bender løs det sammenklistrede lokket på nødkassen (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KLIKK! Lokket spretter opp! Inni ligger et ubenyttet utbetalingsbilag og en boks overklokket energidrikk.",
                            .failText = "Lokket sitter bom fast i størknet konjakk og kaffe. Prøv igjen med litt mer kraft!"
                        }
                    },
                    .alreadySolvedText = "Nødkassen står åpen og tom.",
                    .solvedText = "[NØDKASSE ÅPNET] Du fant et utbetalingsbilag og en overklokket Monster-brygg!",
                    .rewardItems = { "utbetalingsbilag", "overklokket monster-brygg" },
                    .rewardXp = 20,
                    .sceneryAfter = {
                        { {"safe", "skrin", "kasse"},
                          "Et tomt metallskrin med kaffeflekker inni." }
                    }
                },
                {
                    .id = "bg_nepotism_taxfree_refund",
                    .nouns = { "skanner", "kvitteringsskanner", "maskin", "esker", "taxfree", "scanner" },
                    .requiresFlag = "bg_nepotism",
                    .solutions = {
                        {
                            .verbs = { "skann", "bruk", "refunder", "godkjenn", "scan", "use", "claim" },
                            .successText =
                                "Du drar firmakortet gjennom kvitteringsskanneren og velger kategorien "
                                "'Strategisk Styreforankring (Uten bilag)'.\n"
                                "*BIIIP!* Systemet gjenkjenner etternavnet ditt og overfører umiddelbart +2 500 kB til kontoen din!",
                            .costKB = -2500
                        }
                    },
                    .alreadySolvedText = "Kvitteringsskanneren viser: 'Månedlig VIP-kvote allerede utbetalt.'",
                    .solvedText = "[VIP-REFUSJON] Du fikk +2 500 kB i skattefri representasjon!",
                    .rewardXp = 25
                }
            }
        },

        // ===================== VESTFLØYEN: CONTROLLING & EXCEL (BOSS) =====================
        {
            .id = "f5_controlling_wing",
            .name = "Controlling & Budsjettstyring",
            .description =
                "Et kjølig kontorlandskap der veggene er tapetsert med lameller av utskrevne Excel-ark i skriftstørrelse 4. "
                "Luften lukter av tørr tusj, blekk og ekstrem innstramming. Midt i rommet sitter en mumifisert controller "
                "smeltet sammen med tre ultrabrede skjermer fulle av blinkende VLOOKUP-feil. Mot NORD leder en dør inn til "
                "Revisjonsarkivet, mens Regnskapslandskapet ligger tilbake mot ØST.",
            .discoveryXP = 15,
            .exits = {
                { "øst",  "f5_accounting_bullpen", "f5_controlling_door" },
                { "nord", "f5_audit_room",         "",
                  "En glassdør merket 'INTERNREVISJON & KOSTNADSKONTROLL'." }
            },
            .scenery = {
                { {"excel", "ark", "vegg", "budsjett"},
                  "En utskrift av 'MasterBudsjett_2026_FINAL_v9_IKKE_RØR.xlsx'. I celle B42 står det: "
                  "'Kaffebudsjett IT-avdelingen: 0,00 kr. Konsulentbudsjett Ledelsen: 14 800 000,00 kr'." },
                { {"skjermer", "skjerm", "makro"},
                  "Skjermene flimrer med tusenvis av sirkulære referanser. En gul lapp på skjermkanten sier: "
                  "'Husk å lagre før du rører celle Z994 – en eneste #REF!-feil får hele arbeidsboken til å krasje!'." },
                { {"pult", "tastatur", "mus"},
                  "Tastaturet er dekket av et tynt lag støv og kaffegrut. Enter-tasten er slitt helt ned." },
                { {"post-it", "lapper"},
                  "En rad med gule lapper: 'IKKE RØR MAKROENE', 'Backup tatt 2019', 'Hvor ble det av Q3?'." }
            },
            .fixedMonsterLevel = 6,
            .fixedMonsterName = "The Spreadsheet Lich",
            .interactables = {
                {
                    .id = "f5_excel_note",
                    .nouns = { "lapp", "post-it", "gul lapp", "z994" },
                    .solutions = {
                        {
                            .verbs = { "les", "se", "undersøk" },
                            .successText =
                                "Du leser lappen en gang til. Under den primære advarselen står det med bleknet tusj:\n"
                                "'Hvis Lich-en noen gang våkner: si #REF! høyt. Den har aldri skrudd på AutoSave.'"
                        }
                    },
                    .alreadySolvedText = "Lappen er allerede lest. Du husker advarselen om #REF!.",
                    .rewardXp = 10
                }
            }
        },

        // ===================== INTERNREVISJON & KOSTNADSKONTROLL (SAFE ZONE + KAFFEMASKIN) =====================
        {
            .id = "f5_audit_room",
            .name = "Internrevisjon & Kostnadskontroll",
            .description =
                "Et vindusløst rom med en lang rad arkivskap i børstet stål og en kaffemaskin med myntinnkast som krever "
                "500 kB per kopp. Bak en festning av ringpermer og grønne øyeskygger sitter en utslitt seniorcontroller "
                "og nistirrer på en kalkulator med papirrull. Utgangen er tilbake mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør", "f5_controlling_wing" }
            },
            .scenery = {
                { {"kaffemaskin", "maskin", "myntinnkast", "kortleser"},
                  "En kaffemaskin utstyrt med kortleser for båndbredde-kvote. Et skilt sier: "
                  "'Kun for ansatte med godkjent kostnadssted – 500 kB per kopp. Skriv KJØP KAFFE eller BRUK MASKIN.'" },
                { {"ringpermer", "mur", "permer"},
                  "Hundrevis av permer merket 'Avviste reiseregninger 2018–2026'. Noen av permene er så tunge at de har bøyd hyllene." },
                { {"kalkulator", "papirrull", "pult"},
                  "En tung bordkalkulator som spytter ut metervis med strimler der alle tallene ender i rødt minus." },
                { {"øyenskygger", "briller"},
                  "Et par grønne regnskapsfører-øyenskygger ligger på pulten. De er fortsatt varme." }
            },
            .npcFactories = { createDesperateController },
            .interactables = {
                {
                    .id = "f5_audit_coffee_machine",
                    .nouns = { "kaffemaskin", "maskin", "kaffe", "myntinnkast", "kortleser" },
                    .solutions = {
                        {
                            .verbs = { "kjøp", "bruk", "brygg", "betal", "tap", "trykk" },
                            .successText =
                                "*BIIIP!* Kortleseren godkjenner båndbredde-overføringen på 500 kB.\n"
                                "Maskinen kvitterer med et trøtt sukk og brygger en rykende varm dobbel espresso!",
                            .costKB = 500,
                            .giveItem = "dobbel espresso"
                        }
                    },
                    .noSolutionText = "Kaffemaskinen krever 500 kB i båndbredde. Prøv å KJØPE eller BRUKE kaffemaskinen.",
                    .rewardXp = 5,
                    .repeatable = true
                }
            },
            .safeZone = true
        },

        // ===================== MELLOMROM ØST: KONTRAKTSGALLERIET (RANDOM ENCOUNTERS) =====================
        {
            .id = "f5_contract_corridor",
            .name = "Kontraktsgalleriet & Fine-Print-gangen",
            .description =
                "En lang, dyster korridor med mørke trepaneler og glassmontre fylt med gulnede rammeavtaler, "
                "ansvarsfraskrivelser og uendelige vedlegg i 3-punkts skrift. Skyggene mellom søylene beveger seg "
                "med lyden av raslende papir. Mot ØST leder en tung dør inn til Juridisk Avdeling, mens "
                "Kvartalsavslutnings-salen ligger tilbake mot VEST.",
            .discoveryXP = 15,
            .exits = {
                { "vest", "f5_deadline_hall", "f5_contract_door" },
                { "øst",  "f5_legal_wing",    "f5_legal_door",
                  "Dobbel mahognidør merket 'JURIDISK AVDELING & COMPLIANCE – KUN ETTER AVTALE'." }
            },
            .items = { "hvitbok fra eu" },
            .scenery = {
                { {"montre", "rammeavtaler", "kontrakter"},
                  "En innrammet konsulentavtale der § 14.3 sier: 'Leverandøren fakturerer også for tiden det tar å lese denne setningen'." },
                { {"lapp", "oppslagstavle", "tavle"},
                  "En gul lapp på oppslagstavlen: 'PÅMINNELSE FRA ØKONOMI: Samtlige fakturaer hos Juridisk mangler PO-nummer. "
                  "Si \"mangler po-nummer\" høyt hvis fakturaspøkelset prøver å kreve inn penger!'" }
            },
            .monsterChancePercent = 65,
            .monsterPool = {
                {5, "Token Ring Ghost"},
                {5, "The Y2K Bug"},
                {6, "The Zero-Day Exploit"},
                {6, "The Compliance Auditor"}
            }
        },

        // ===================== ØSTFLØYEN: JURIDISK & COMPLIANCE (BOSS + HVELVDØR) =====================
        {
            .id = "f5_legal_wing",
            .name = "Juridisk Avdeling & Compliance",
            .description =
                "Et tungt, mørkt rom med bokhyller fra gulv til tak fulle av Norges Lover, EU-direktiver og støvete "
                "taushetserklæringer. Midt på gulvet svever et nålestripet gjenferd innhyllet i kilometervis med "
                "konsulentfakturaer. Mot NORD ligger Arkivhvelvet for signerte fullmakter bak en tung hvelvdør med "
                "kombinasjonslås, mens Kontraktsgalleriet er tilbake mot VEST.",
            .discoveryXP = 15,
            .exits = {
                { "vest", "f5_contract_corridor", "f5_legal_door" },
                { "nord", "f5_legal_vault",       "f5_vault_door",
                  "En tung hvelvdør med kombinasjonslås merket 'SIGNERTE FULLMAKTER & STYREVEDTAK'." }
            },
            .scenery = {
                { {"hyller", "bøker", "lover"},
                  "Tusenvis av lovsamlinger. Mellom 'Lov om arbeidsmiljø' og 'GDPR for dummies' ligger det en løs side!",
                  "løs side (iptables -j drop)" },
                { {"hvelvdør", "lås", "kombinasjonslås", "hvelv"},
                  "Døren inn til fullmaktshvelvet. Over den 4-sifrede kombinasjonslåsen står det inngravert: "
                  "'Koden er inneværende budsjettår (4 siffer)'." },
                { {"fakturaer", "papir", "gulv"},
                  "Kilometervis med spesifiserte konsulentfakturaer for 'Strategisk Forankring', 'Pre-Workshop' og 'Synergikartlegging'. "
                  "De fleste mangler PO-nummer." },
                { {"pult", "stempel", "blekk"},
                  "En gammel stempelpute med nesten tørket blått blekk. Noen har skrevet 'GODKJENT' så mange ganger at puten er ødelagt." }
            },
            .fixedMonsterLevel = 6,
            .fixedMonsterName = "The Phantom Invoice",
            .interactables = {
                {
                    .id = "f5_vault_door_lock",
                    .nouns = { "hvelvdør", "hvelv", "lås", "kombinasjonslås", "kode", "dør" },
                    .commands = { "2026", "tast 2026", "kode 2026" },
                    .solutions = {
                        {
                            .verbs = { "2026" },
                            .successText =
                                "Du vrir kombinasjonshjulet til 2-0-2-6. Et tungt, mekanisk *KLUNK!* runger gjennom rommet "
                                "idet boltene i hvelvdøren trekker seg tilbake!"
                        }
                    },
                    .noSolutionText = "Hvelvdøren er låst med en 4-sifret kode. Inskripsjonen sier: 'Inneværende budsjettår (4 siffer)'.",
                    .alreadySolvedText = "Kombinasjonslåsen er allerede åpnet, og hvelvdøren mot NORD står ulåst.",
                    .solvedText = "[HVELV LÅST OPP] Du kan nå gå mot NORD inn i Fullmaktshvelvet!",
                    .rewardXp = 20,
                    .setsFlags = { "f5_vault_unlocked", "unlock_door:f5_vault_door" },
                    .sceneryAfter = {
                        { {"hvelvdør", "lås", "kombinasjonslås", "hvelv"},
                          "Den massive hvelvdøren mot NORD står ulåst på gløtt." }
                    }
                },
                {
                    .id = "f5_invoice_pile",
                    .nouns = { "fakturaer", "papir", "bunke", "faktura" },
                    .solutions = {
                        {
                            .verbs = { "les", "undersøk", "bla", "søk" },
                            .successText =
                                "Du blar gjennom haugen. Nesten alle fakturaene mangler PO-nummer. "
                                "Én av dem har en håndskrevet lapp limt på: 'Uten PO-nummer dør vi i SAP. – Torstein'."
                        }
                    },
                    .alreadySolvedText = "Du har allerede sett det: nesten ingen av fakturaene har gyldig PO-nummer.",
                    .rewardXp = 10
                }
            }
        },

        {
            .id = "f5_legal_vault",
            .name = "Fullmaktshvelvet",
            .description =
                "Et kjølig, brannsikkert hvelv med en enkel mahognipult midt på gulvet. Oppå pulten ligger en "
                "forhåndssignert 'Fullmakt til Ekstraordinær Styrebehandling', klar til å stemples. "
                "Utgangen er tilbake mot SØR.",
            .discoveryXP = 20,
            .exits = {
                { "sør", "f5_legal_wing", "f5_vault_door" }
            },
            .items = { "termisk kaffegrut-bombe", "løs side (git revert)", "styreprotokoll (konfidensiell)" },
            .scenery = {
                { {"pult", "fullmakt", "dokument", "stempelpute"},
                  "Et offisielt dokument på tykt kremfarget papir: 'FULLMAKT – GIR INNEHAVEREN ADGANG TIL 6. ETASJE (LEDELSE)'. "
                  "Nederst mangler det bare et offisielt 'GODKJENT'-stempel for å være juridisk bindende!" },
                { {"hyller", "mapper"},
                  "Noen få mapper merket 'Styrevedtak 2019–2025'. De fleste er tomme." }
            },
            .interactables = {
                {
                    .id = "f5_sign_mandate",
                    .nouns = { "fullmakt", "dokument", "pult", "stempelpute" },
                    .solutions = {
                        {
                            .verbs = { "stemple", "godkjenn", "signere", "bruk" },
                            .requiresItem = "gummistempel",
                            .consumesItem = false,
                            .successText =
                                "KLONK! Du smeller 'GODKJENT'-stempelet midt på fullmakten! Blekket glitrer i gull.\n"
                                "Sikkerhetsporten til trappen opp til 6. etasje i Kvartalsavslutnings-salen låser seg opp!"
                        },
                        {
                            .verbs = { "forfalsk", "skriv", "signere", "hack" },
                            .stat = "int",
                            .dc = 15,
                            .startText = "Du finner en fyllepenn og prøver å etterligne styrelederens signatur med juridisk presisjon (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Signaturen ser så overbevisende ut at selv en revisor ville godkjent den! Sikkerhetsporten til 6. etasje låser seg opp.",
                            .failText = "Pennestrøket sklir ut i en blekkflekk. Kanskje et ekte gummistempel hadde gjort susen?"
                        }
                    },
                    .noSolutionText = "Fullmakten mangler godkjenningsstempel. Prøv å STEMPLE eller SIGNERE den.",
                    .alreadySolvedText = "Den ferdigstemplede fullmakten ligger på pulten. Veien til 6. etasje er åpen.",
                    .solvedText = "[ADGANG INNVILGET] Porten mot 6. etasje i Kvartalsavslutnings-salen står nå åpen!",
                    .rewardXp = 40,
                    .setsFlags = { "f5_mandate_signed", "unlock_door:f5_exec_stairs_door" }
                }
            },
            .safeZone = true
        },

        // ===================== TRAPP VIDERE TIL 6. ETASJE =====================
        {
            .id = "f5_exec_stairwell",
            .name = "Direktørtrappen - 5. etasje",
            .description =
                "En bred, teppebelagt vindeltrapp med rekkverk i messing og malerier av tidligere styreledere på veggene. "
                "Her oppe er det helt stille – ingen viftesus, ingen tastaturklikking, bare en lav, elektronisk "
                "puls fra den tykke fiberkabelen som løper langs taklisten oppover. Du kan gå OPP til 6. etasje "
                "(Ledelse) eller tilbake mot SØR.",
            .discoveryXP = 15,
            .exits = {
                { "sør", "f5_deadline_hall", "f5_exec_stairs_door" },
                { "opp", "stairwell_f6", "", "Trappen fører videre opp til 6. etasje (Ledelse)." }
            },
            .scenery = {
                { {"malerier", "portretter", "vegg"},
                  "Oljemalerier av menn i dress med identiske, tomme smil. Under det nyeste portrettet står det: "
                  "'2024–?: Automatisert av Mimir Core'." },
                { {"fiber", "kabel", "taklist"},
                  "Den samme grønnlige fiberkabelen som går gjennom hele bygget. Her oppe pulserer den svakt, som en vene." }
            }
        }
    };
    return rooms;
}
