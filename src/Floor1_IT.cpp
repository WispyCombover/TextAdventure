#include "RoomBlueprint.h"
#include "NPC.h"

const std::vector<DoorBlueprint>& getFloor1Doors() {
    static const std::vector<DoorBlueprint> doors = {
        { .id = "spawn" },
        { .id = "duck" },
        { .id = "sala" },
        { .id = "supply",   .locked = true, .keyName = "1357" },
        { .id = "copy",     .locked = true, .keyName = "item_keycard_standard" },
        { .id = "bikeshed" },
        { .id = "restroom" },
        { .id = "hotfix" },
        { .id = "service" },
        { .id = "lift",     .locked = true, .keyName = "jira-404" },
        { .id = "stairs" }
    };
    return doors;
}

const std::vector<RoomBlueprint>& getFloor1Rooms() {
    static const std::vector<RoomBlueprint> rooms = {
        {
            .id = "spawn",
            .name = "Møterommet",
            .description = "Møterommet er som møterom flest. Du ser et bord med åtte stoler rundt. I taket henger en prosjektor, og på veggen henger et lerret.\n På bordet står det en tom og godt brukt kaffekopp som noen har glemt igjen, og det virker egentlig som om det alltid står igjen en tom og godt brukt kaffekopp i dette møterommet. I tillegg det en gammel bic-penn ved siden av.\n  I et hjørne står en gammel whiteboard-tavle med nesten uleselige skriblerier, og det kommer et svakt lys gjennom de frostede glassveggene på hver side av døren som leder ut.",
            .discoveryXP = 0,
            .startsVisited = true,
            .exits = {
                { "dør", "corridor", "spawn", "På døren har noen teipet fast et bilde av en flodhest og teksten: 'GOT MILK?'" }
            },
            .items = { "kaffekopp", "penn" },
            .scenery = {
                { {"prosjektor"}, "En gammel Epson-prosjektor med en kjølevifte som høres ut som et jetfly på tomgang. Lampen lyser svakt rødt." },
                { {"lerret"}, "Et nedtrekkbart lerret med en svak kaffeflekk nederst i hjørnet. Akkurat nå vises bare en tom, hvit flate." },
                { {"whiteboard", "tavle"}, "Tavlen er full av kaotiske piler, bokser merket 'MICROSERVICES?' og et utvisket forsøk på å tegne en katt." },
                { {"bord"}, "Et langt konferansebord i falsk eikefiner. Det er klissete på ett sted." }
            },
            .safeZone = true
        },
        {
            .id = "corridor",
            .name = "Korridoren",
            .description = "En lang, smal korridor med falmede tapeter og knirkende gulvplanker som en herlig kontrast mot glassvinduer inn mot møterommene. Det er dører inn til to andre møterom langs veggen: 'RUBBER DUCK SANCTUM' og 'SALA SEGFAULT'.\nKorridoren fortsetter mot VEST og mot ØST, og du kan også gå tilbake til møterommet du nettopp forlot (SPAWN).",
            .discoveryXP = 5,
            .exits = {
                { "kaffekoppens krypt", "spawn", "spawn", "Fra denne siden kan du se dørskiltet som viser navnet på møterommet samt romnummeret. Dette rommet heter 'Kaffekoppens Krypt' og har nummer: ", true },
                { "rubber duck sanctum", "rubber_duck_sanctum", "duck", "Fra denne siden kan du se dørskiltet med navnet på møterommet: 'Rubber Duck Sanctum' samt romnummeret. Dette rommet har nummer: ", true },
                { "sala segfault", "sala_segfault", "sala",
                  "Fra denne siden kan du se dørskiltet med navnet på møterommet: 'Sala Segfault' samt romnummeret. "
                  "Det glitrer urovekkende blått gjennom frostglasset, og fra innsiden høres en lav, statisk fresing "
                  "som får hårene på armene til å reise seg. Dette rommet har nummer: ", true },
                { "vest", "corridor_west", "", "Når du ser mot vest kan du se døren inn til møterommet 'RUBBER DUCK SANCTUM', forbi døren fortsetter korridoren net til hjørnet med døren inn til REKVISITA. Veien fortsetter nordover derfra og inn i kontorlandskapet." },
                { "øst", "corridor_east", "", "Mot øst kan du se korridoren lede forbi møterommet 'SALA SEGFAULT' og ned til kaffekroken der også kopirommet ligger." }
            },
            .scenery = {
                { {"kaffekoppens krypt"}, "Døren til møterommet 'Kaffekoppens krypt' ({ADDR}). Det frostede glasset skjuler rommet der det hele startet, og ved siden av dørkarmen henger en gulnet lapp med teksten: 'Vennligst rydd ut kopper etter møtet - vi har ikke garbage collection her'.", "", "spawn" },
                { {"rubber duck sanctum"}, "Døren inn til 'Rubber Duck Sanctum' (romnummer: {ADDR}). På dørhåndtaket henger en liten lapp hvor det står: 'Ikke forstyrr - dyp feilsøking pågår'. Du syns du hører noen hviske forklaringer om pekere og minnelekkasjer innenfra.", "", "rubber_duck_sanctum" },
                { {"sala segfault"}, "På skiltet står det 'Sala Segfault' ({ADDR}). Det ser ut som om noen har prøvd å sparke opp døren fra innsiden, og under romnummeret har noen skrevet 'core dumped' med sprittusj.", "", "sala_segfault" }
            }
        },
        {
            .id = "rubber_duck_sanctum",
            .name = "Rubber Duck Sanctum",
            .description = "Du river opp døren og avbryter et intenst enmannsmøte. Lyset er dempet, og midt på konferansebordet står en diger, gul gummiand på en liten fløyelspute, belyst av en skrivebordslampe. Ved bordenden sitter en tydelig utslitt utvikler med bustete hår og stirrende blikk, som stopper brått midt i en setning og ser forfjamset på deg. Du kan gå ut igjen gjennom DØR.",
            .discoveryXP = 5,
            .exits = {
                { "dør", "corridor", "duck", "Døren tilbake til den knirkende korridoren. På døren henger et midtsidebilde av en gummiand. Nederst på bildet ser du teksten 'Frøken Februar 2016'." }
            },
            //.items = { "liten gummiand" },
            .scenery = {
                { {"gummiand", "and"}, "En 30 centimeter høy, knall gul gummiand. Den har et dømmende, men tålmodig uttrykk i sine malte øyne, som om den allerede vet at feilen ligger på linje 42." },
                { {"utvikler"}, "En seniorutvikler i falmet hettegenser. Han holder et halvt oppspist knekkebrød med brunost i den ene hånden, og peker med den andre på en skjerm full av rød feilmeldingstekst. Han mumler irritert: '94 feilmeldinger, og alt skyldes ett manglende semikolon på linje 402... Og den som glemte å kjøre delete[] på den forrige arrayen burde miste commit-rettighetene sine!'" },
                { {"skjerm", "laptop"}, "Skjermen viser et terminalvindu med en endeløs strøm av stack traces. Nederst i konsollen blinker en rød advarsel: 'CRITICAL MEMORY LEAK: Missing delete[] in heap allocation.'" },
            },
            .npcFactories = { createSlitenSenior }
        },
        {
            .id = "sala_segfault",
            .name = "Sala Segfault",
            .description = "I det du åpner døren, møtes du av et kaotisk syn. Møterommet ser ut til å ha krasjet midt i en kvartalspresentasjon. Stoler ligger veltet, dokumenter flyr rundt som konfetti, og prosjektoren på veggen viser en blendende blåskjerm. Midt i rommet svever en glitrende, ustabil anomali av rå minnedata og løse pekere som freser illevarslende. Utgangen er tilbake gjennom DØR.",
            .discoveryXP = 10,
            .exits = {
                { "dør", "corridor", "sala", "Døren ut igjen til korridoren. Det frister veldig å lukke den godt bak seg!" }
            },
            .items = { "adgangskort" },
            .scenery = {
                { {"blåskjerm", "prosjektor", "vegg"}, "Prosjektoren lyser opp hele rommet med en knallblå feilmelding: 'FATAL ERROR: Unhandled meeting exception at address {ADDR}. System halted.'", "", "sala_segfault" },
                { {"dokumenter", "papirer"}, "Utskrifter av arkitekturdiagrammer som gir absolutt ingen mening. Noen har skrevet 'HVEM SKREV DETTE?!' med rød tusj over hele forsiden." },
                { {"stoler"}, "Kontorstoler som er veltet i panikk. Det ser ut som møtedeltakerne bokstavelig talt fordampet da krasjet inntraff." }
            },
            .fixedMonsterLevel = 2,
            .fixedMonsterName = "Rogue Pointer"
        },
        {
            .id = "corridor_west",
            .name = "Korridoren mot vest",
            .description = "Du har kommet til et hjørne som går videre mot NORD og inn i kontorlandskapet. Rett foran deg er der en dør in til REKVISITA. På veggen ved siden av døren ser du et kodepanel.",
            .discoveryXP = 5,
            .exits = {
                { "øst", "corridor", "", "Du ser tilbake mot møterommet der det hele startet. Det virker så lenge siden nå." },
                { "rekvisita", "supply_room", "supply" },
                { "nord", "open_office_one" }
            },
            .scenery = {
                { {"kodepanel"}, "Et slitt talltastatur fra 0 til 9. Tastene 1, 3, 5 og 7 ser merkbart mer slitte ut enn de andre." },
                { {"dør"}, "På døren henger et skilt som sier 'REKVISITA'." }
            },
            .fixedMonsterLevel = 1,
            .fixedMonsterName = "Merge Conflict Wizard"
        },
        {
            .id = "supply_room",
            .name = "Rekvisitarommet",
            .description = "Et trangt, vindusløst rom stappet til randen med pappesker fulle av utdaterte VGA-kabler, post-it-blokker i neonfarger og tonerkassetter til en skriver som ble kastet i 2016. Det lukter svakt av støv og uåpnet plast. Utgangen er tilbake gjennom DØR.",
            .discoveryXP = 10,
            .exits = {
                { "dør", "corridor_west", "supply" }
            },
            .items = { "kopipapir", "gaffateip" },
            .scenery = {
                { {"kabler"}, "En floke av PS/2-adaptere, SCART-kabler og mystiske strømforsyninger som ingen tør å kaste 'i tilfelle vi får bruk for dem'. Inniblant kablene ligger en uåpnet pakke med svarte kabelstrips.", "kabelstrips" },
                { {"post-it"}, "Tårn på tårn med gule og rosa lapper. Den ultimate formen for agil prosjektstyring. Med litt rensevæske kunne disse blitt skikkelig brannfarlige." },
                { {"gaffateip"}, "En rull med sølvgrå industriteip.", "gaffateip"},
                { {"stifter", "stifteboks", "hylle"}, "En åpen pappkartong full av små esker med 10 mm stålstifter til postmottakets stiftepistoler." }
            },
            .interactables = {
                {
                    .id = "supply_postit",
                    .nouns = { "post-it", "postit", "post-it-blokk", "lapper", "blokk" },
                    .solutions = {
                        {
                            .verbs = { "ta", "plukk", "hent", "grab", "finn" },                            
                            .successText = "Du strekker deg etter et av de vaklevorne tårnene og napper med deg en fersk blokk i skrikende neongult.",
                            .giveItem = "post-it-blokk",
                            .forbidsItem = "post-it-blokk"
                        }
                    },
                    .noSolutionText = "Du har allerede en post-it-blokk i sekken. HR har innført kvote etter 'The Great Sprint Board Incident' i 2019.",
                    .repeatable = true
                },
                {
                    .id = "supply_staples",
                    .nouns = { "stifter", "stifteboks", "eske" },
                    .solutions = {
                        {
                            .verbs = { "ta", "plukk", "hent", "grab", "finn" },
                            .successText = "Du grabber med deg en fersk eske med 10 mm stålstifter fra hylla.",
                            .giveItem = "eske med stifter",
                            .maxItemCount = 2
                        }
                    },
                    .noSolutionText = "Lommene dine er allerede fulle av stifte-esker (maks 2 stk).",
                    .repeatable = true
                }
            }
        },

        {
            .id = "open_office_one",
            .name = "Kontorlandskapet - gruppe 1",
            .description = "Et åpent kontorlandskap med rekker av hev-senk-pulter og flimrende lysrør i taket. Luften er tung av konsentrasjon og lavmælt tasting. De fleste pultene er forlatt i hui og hast, med halvfulle kaffekopper og ulåste skjermer. Du kan gå tilbake mot SØR, eller videre mot NORD. Her ser du også Brannmur-Guruen sitte og stirre inn i skjermene sine.",
            .discoveryXP = 5,
            .exits = {
                { "sør", "corridor_west" },
                { "nord", "open_office_two" }
            },
            .scenery = {
                { {"brannmur-guruen", "guru"}, "En småtrøtt seniorutvikler omringet av tre buede skjermer, kabler og tomme bokser med hvit Monster™. På den ene skjermen har han klistret en gul lapp: 'Første regel i feilsøking: Det er ikke DNS. Det kan ikke være DNS. Det var DNS.'" },
                { {"skjermer"}, "Ulåste skjermer fulle av halvferdig kode og en aktiv Teams-samtale der et rødt mikrofon-ikon pulserer. Noen har skrevet med store bokstaver i chatten: 'HALLO?! DU ER IKKE MUTET! VI HØRER ALT!'" },
                { {"pulter"}, "Rader med hev-senk-pulter i ulike høyder. På en av dem står en ensom kaktus og et krus med teksten 'World's Okayest Developer'." }
            },
            .npcFactories = { createFirewallGuru }
        },
        {
            .id = "open_office_two",
            .name = "Kontorlandskapet - gruppe 2",
            .description = "Du trår inn i den delen av kontorlandskapet der støyreduserende hodetelefoner er påbudt verneutstyr. Veggene er tapetsert med gamle sprint-tavler og falmede 'Keep Calm and git push --force'-plakater. En enslig vifte durer i hjørnet i et tappert, men forgjeves forsøk på å kjøle ned luften fra femten overarbeidede utvikler-laptoper. Du kan gå videre mot NORD, eller tilbake mot SØR.",
            .discoveryXP = 5,
            .exits = {
                { "sør", "open_office_one" },
                { "nord", "northern_corridor_one" }
            },
            .items = { "støydempende headsett" },
            .scenery = {
                { {"pult", "kaffekopp"}, "På den innerste pulten står en halvfull pappkopp ved siden av en stabel med uåpnede Jira-tickets.", "lunken kaffe fra i går" },
                { {"bokser"}, "Under pulten står en liten pyramide av tomme energidrikk-bokser. Én av dem kjennes mistenkelig tung ut!", "hvit monster" },
                { {"tavle", "sprint-tavle", "plakater"}, "På sprint-tavlen henger en slitt plakat med 'Overlevelsesguide for 09:00-standup': Punkt 1: Stå på ett bein så folk snakker fortere. Punkt 2: Hvis det drar ut over 15 minutter, si magiske ord som 'vi tar det offline'. Nederst har noen skriblet: 'Og ALDRI si at noe burde være en smal sak foran Jira-tavla!'" },
            },
            .randomMonsterLevel = 1
        },
        {
            .id = "northern_corridor_one",
            .name = "Den nordre korridoren - vest",
            .description = "Du står i den nordvestre enden av hovedkorridoren. Gulvbelegget er slitt etter utallige sprint-retrospektiver og hastige turer til kaffemaskinen. Mot VEST er det en dør merket med et piktogram av en kjønnsnøytral strekfigur med en laptop. Du kan gå sørover inn i kontorlandskapet, eller følge korridoren mot ØST.",
            .discoveryXP = 5,
            .exits = {
                { "sør", "open_office_two" },
                { "øst", "northern_corridor_mid" },
                { "dør", "restrooms_it", "restroom" }
            },
            .scenery = {
                { {"restrooms", "toalett", "toaletter"}, "Døren til IT-avdelingens toaletter. Under skiltet henger det en laminert lapp: 'Vennligst ikke flush ned uferdige branches her'." }
            },
            .randomMonsterLevel = 1
        },
        {
            .id = "restrooms_it",
            .name = "Unisex restrooms for IT-avdelingen",
            .description = "Overraskende rent, med dempet, behagelig belysning og en duft av billig håndsåpe og eksistensiell ro. På innsiden av den ene båsdøren har noen risset inn '/* TODO: Vask hender */' med en nøkkel. Dette er det eneste stedet i bygget hvor ingen spør deg om et kjapt estimat. Utgangen er tilbake gjennom DØR.",
            .discoveryXP = 5,
            .exits = {
                { "dør", "northern_corridor_one", "restroom" }
            },
            .scenery = {
                { {"vask", "skap"}, "Et lite speilskap over vasken. Inni ligger en uåpnet pakke med oransje ørepropper – trolig lagt igjen av noen som trengte en pause fra åpent landskap.", "ørepropper i skum" }
            },
            .safeZone = true,
            .liquidSource = "vann",
            .fillText = "Du fyller {item} med friskt vann fra springen."
        },
        {
            .id = "northern_corridor_mid",
            .name = "Den nordre korridoren - senter",
            .description = "Midtpunktet i den nordre korridoren. Langs veggen ligger to møterom: 'THE HOTFIX HOTEL' og '503: SERVICE UNAVAILABLE'. Rett mot SØR finner du heisdørene, mens korridoren strekker seg videre mot VEST og ØST.",
            .discoveryXP = 5,
            .exits = {
                { "sør", "elevator_f1", "lift" },
                { "hotfixhotel", "the_hotfix_hotel", "hotfix", "", true },
                { "serviceunavailable", "service_unavailable", "service", "", true },
                { "vest", "northern_corridor_one" },
                { "øst", "northern_corridor_two" }
            },
            .scenery = {
                { {"the hotfix hotel", "hotfix hotel"}, "Døren inn til møterommet 'The Hotfix Hotel' ({ADDR})", "", "the_hotfix_hotel" },
                { {"service unavailable"}, "Døren inn til møterommet '503: Service Unavailable' ({ADDR}). Dette møterommet virker å være permanent booket av Per fra drift.", "", "service_unavailable" },
                { {"elevator", "heis", "heisdører", "heisdør"}, "Heisen ser aldri ut til å være i riktig etasje når du trenger den. På heisdøren har noen hengt et ark hvor det står: 'UTE AV DRIFT – Går i uendelig løkke mellom 2. og 3. etasje. Ticket er opprettet (JIRA-404).'" }
            }
        },
        {
            .id = "the_hotfix_hotel",
            .name = "The Hotfix Hotel",
            .description = "Et kaotisk lite møterom som bærer preg av å ha blitt tatt i bruk på fem minutters varsel en fredag ettermiddag. Halvspiste energibarer ligger strødd rundt på bordet sammen med et hefte med laminerte ark som bærer tittelen 'Hendelsesrapport 2016', og på veggen henger en lapp hvor det står: 'Midlertidig løsning implementert i 2021 – ikke rør!'. Utgangen er tilbake gjennom DØR.",
            .discoveryXP = 5,
            .exits = {
                { "dør", "northern_corridor_mid", "hotfix" }
            },
            .items = { "hendelsesrapport 2016"},
            .scenery = {
                { {"lapp"}, "Bordet er dekket av kafferinger og krøllete post-it-lapper med kryptiske stikkord som 'rollback?', 'hvem godkjente PR?', og en rød advarsel: 'SI ALDRI \"bare en liten hotfix\" etter kl. 15:00 på en fredag!' Ved siden av ligger en utskrift av et monster-regex med én eneste kommentar: '// Ikke rør, dette virker'." },
                { {"bord", "energibar"}, "Blant krøllete post-it-lapper og tomme kaffekopper ligger det en halvspist energibar som noen glemte midt i en krise.", "halvspist energibar" },
                { {"stol"}, "Over stolryggen henger en slitt hettegenser som lukter svakt av svette og nattarbeid.", "utslitt eventhettegenser" }
            },
            .npcFactories = { createOldWiseVeteran }
        },
                {
            .id = "service_unavailable",
            .name = "503: Service Unavailable",
            .description = "Dette rommet var en gang et møterom, men nå er rommet stappfullt av gamle serverrack, blinkende switcher og tykke bunter med patchekabler som henger som lianer fra taket. Det durer øredøvende fra kjøleviftene, og en rød varsellampe blinker taktfast i hjørnet. Et skilt på veggen sier: 'Per fra drift er på ferie. Prøv igjen senere.' Utgangen er tilbake gjennom DØR.",
            .discoveryXP = 15,
            .exits = {
                { "dør", "northern_corridor_mid", "service" }
            },
            .items = { "gammel cat5-kabel" },
            .scenery = {
                { {"servere"}, "Tårn på tårn med blinkende dioder. En av serverne har en gul post-it-lapp klistret over strømknappen med teksten: 'HVIS DENNE SKRUS AV, SLUTTER LØNNSUTBETALINGENE Å VIRKE'. På skjermen ved siden av spinner en `while(true)`-løkke løpsk uten et eneste `break;` i koden." },
                { {"kabelkveil"}, "En floke av gamle nettverkskabler slengt i et hjørne. Den øverste ser ut til å ha akkurat passe lengde og snert." }
            },
            .interactables = {
                // 1. Kaos-ruten: Skru av strømmen (Utløser kamp med Rogue Pointer)
                {
                    .id = "payroll_server_shutdown_action",
                    .nouns = { "strømknapp", "knapp", "lapp", "server", "servere" },
                    .solutions = {
                        {
                            .verbs = { "skru av", "slå av", "trykk", "stopp", "avslutt", "kutt" },
                            .successText =
                                "Du løfter forsiktig på den gule post-it-lappen og trykker inn den blinkende strømknappen.\n"
                                "*KLIKK.* De øredøvende kjøleviftene spinner ned til total stillhet. "
                                "To sekunder senere uler en rød alarm i taket, og Mimir sukker tungt over callingen:\n"
                                "«[MIMIR]: 'Gratulerer. Lønnsutbetalingene for 4 200 ansatte er nå satt på pause. "
                                "Økonomiavdelingen i 5. etasje hyperventilerer.'»\n\n"
                                "Ut av det døende serverracket veller en knitrende sky av ubehandlede lønnslinjer!",
                            .setsFlags = { "payroll_server_shutdown", "payroll_server_touched",
                                           "solved:payroll_server_fix_loop", "solved:payroll_server_fix_loop_support" },
                        }
                    },
                    .alreadySolvedText = "Serveren er allerede skrudd av og står helt mørklagt i hjørnet.",
                    .rewardItems = { "løs side (kill -9)" },
                    .rewardXp = 25,
                    .sceneryAfter = {
                        { {"servere"}, "Serveren fra møterom 503 er helt mørklagt etter ditt lille eksperiment. Resten av racket durer videre som om ingenting har skjedd." }
                    },
                    .spawnMonsterName = "Rogue Pointer",
                    .spawnMonsterLevel = 2
                },

                // 2a. Support-bakgrunn: Fikser løkken automatisk uten terningkast
                {
                    .id = "payroll_server_fix_loop_support",
                    .nouns = { "løkke", "while", "skjerm", "tastatur", "kode", "server", "servere" },
                    .requiresFlag = "bg_support",
                    .solutions = {
                        {
                            .verbs = { "break", "fiks", "reparer", "kod", "skriv", "avbryt", "fix", "repair" },
                            .successText =
                                "Du kjenner dette racket bedre enn din egen bukselomme! Uten å nøle åpner du seriekonsollen, "
                                "dreper den hengende barneprosessen og legger inn et rent `break;` i oppstartsskriptet.\n"
                                "Viftene roer seg ned på sekundet, og en gulnet side løsner fra kjøleribben!",
                            .setsFlags = { "payroll_loop_fixed", "payroll_server_touched",
                                           "solved:payroll_server_shutdown_action", "solved:payroll_server_fix_loop" },
                        }
                    },
                    .alreadySolvedText = "Den løpske løkken er allerede stoppet med et velplassert `break;`, og serveren maler rolig i hvilemodus.",
                    .rewardItems = { "løs side (kill -9)" },
                    .rewardXp = 35,
                    .sceneryAfter = {
                        { {"servere"}, "Serveren fra møterom 503 maler rolig i hvilemodus etter at du fikset koden. Resten av racket durer videre som om ingenting har skjedd." }
                    }
                },

                // 2b. Presisjons-ruten (alle andre bakgrunner): Injisere break; med INT-sjekk
                {
                    .id = "payroll_server_fix_loop",
                    .nouns = { "løkke", "while", "skjerm", "tastatur", "kode", "server", "servere" },
                    .solutions = {
                        {
                            .verbs = { "break", "fiks", "reparer", "kod", "skriv", "avbryt", "fix", "repair" },
                            .stat = "int",
                            .dc = 12,
                            .startText = "Du lener deg over det støvete tastaturet foran skjermen og prøver å injisere et velplassert `break;` i den løpske løkken (INT-sjekk: {roll} vs {dc})...",
                            .successText =
                                "BEEP! CPU-bruken faller fra 100 % til 2 % på et blunk, uten at lønnsserveren mister strømmen! "
                                "Viftene roer seg ned til en behagelig summing, og en gulnet side løsner fra kjøleribben.",
                            .failText = "Du bommer på semikolonet og utløser en syntaksfeil. Viftene hyler enda høyere!",
                            .setsFlags = { "payroll_loop_fixed", "payroll_server_touched",
                                           "solved:payroll_server_shutdown_action", "solved:payroll_server_fix_loop_support" }
                        }
                    },
                    .alreadySolvedText = "Den løpske løkken er allerede stoppet med et velplassert `break;`, og serveren maler rolig i hvilemodus.",
                    .rewardItems = { "løs side (kill -9)" },
                    .rewardXp = 35,
                    .sceneryAfter = {
                        { {"servere"}, "Serveren fra møterom 503 maler rolig i hvilemodus etter at du fikset koden. Resten av racket durer videre som om ingenting har skjedd." }
                    }
                }
            }
        },
        {
            .id = "elevator_f1",
            .name = "Personheis",
            .description = "En trang stålheis som lukter svakt av våt ull og kald kaffe. Panelknappene er slitte, og displayet over døren viser bare et kryptisk 'NaN' i stedet for etasjenummer. Du kan gå ut igjen gjennom DØR.",
            .discoveryXP = 5,
            .exits = {
                { "dør", "northern_corridor_mid", "lift" }
            }
        },
        {
            .id = "northern_corridor_two",
            .name = "Den nordre korridoren - øst",
            .description = "Den østlige enden av den nordre korridoren. Her er det litt stillere, og gjennom et lite vindu ser du ut mot en grå bakgård. Korridoren går tilbake mot VEST, eller du kan bevege deg sørover inn mot resten av kontorlandskapet.",
            .discoveryXP = 5,
            .exits = {
                { "vest", "northern_corridor_mid" },
                { "sør", "open_office_three" }
            }
        },
        {
            .id = "open_office_three",
            .name = "Kontorlandskapet - gruppe 3",
            .description = "Her sitter frontend-gjengen. Pultene er mistenkelig ryddige, og belysningen er justert til en behagelig, estetisk korrekt fargetemperatur. På en tavle henger det utallige fargeprøver og en opphetet diskusjon om padding på 4px versus 6px. I et hjørne har noen bygget et alter til Steve Jobs. Korridoren ligger mot NORD, mens landskapet fortsetter mot SØR, og mot VEST kan du se døren inn til IT-support.",
            .discoveryXP = 5,
            .exits = {
                { "nord", "northern_corridor_two" },
                { "sør", "open_office_four" },
                { "vest", "it_support", "", "En grå dør uten skilt, ved siden av alteret til Steve Jobs. På døren har noen teipet fast et ark der det står skrevet med sprittusj: 'IT-SUPPORT (Stengt for uplanlagte PEBKAC-hendelser. Opprett en Jira-ticket og ta med sjokolade).'" },
            },
            .scenery = {
                { {"alter", "steve jobs"}, "En pidestall i børstet aluminium, belyst av én enkelt spot med eksakt 4000K fargetemperatur. Oppå ligger en svart pologenser, et halvt oppspist eple og en AirPods-eske uten ladestatus. Et messingskilt i San Francisco-font sier: 'Du holder den feil.'"},
                { {"skuff"}, "En minimalistisk hvit skuffeseksjon under en pult. Den står på gløtt.", "blålysbriller" },
                { {"pulter", "pult", "tastaturer"}, "Frontend-gjengens pulter er så ryddige at det nesten gjør vondt. Det finnes ikke en eneste synlig kabel i sikte - kun minimalistisk, trådløs \u001b[9msjelløs\u001b[0m eleganse. Hvert tastatur ligger perfekt på linje med skjermen. Unntatt ett. Under det stikker det frem hjørnet av en gul lapp.", "post-it med passord"},
                { {"tavle", "fargeprøver"}, "Ved siden av diskusjonen om 4px vs 6px padding henger et utkast til en GDPR-popup med 47 undermenyer. Med rød tusj har UX-designeren skrevet: 'Ingen kommer noen gang til å finne knappen for avvis alle!' Under henger en sikkerhetsplakat fra SecOps: 'Ser e-posten eller pizzaen for god ut til å være sann? Ikke klikk – rapporter phishing!'" }
            }
        },
        {
            .id = "open_office_four",
            .name = "Kontorlandskapet - gruppe 4",
            .description = "Det innerste hjørnet av kontorlandskapet, preget av tomme pizzabokser og mekaniske tastaturer med altfor høy klikkelyd. Luften vibrerer svakt av koffein og eksistensiell tvil rundt teknisk gjeld. Her finner du også ditt eget skrivebord. Du kan gå mot NORD til gruppe 3, eller mot SØR mot trappegangen.",
            .discoveryXP = 5,
            .exits = {
                { "nord", "open_office_three" },
                { "sør", "stairwell_f1", "stairs" }
            },
            .scenery = {
                { {"tastatur"}, "Et støvete, mekanisk tastatur som ligger slengt oppå en tom pizzaboks. Det er tungt nok til å brukes som slagvåpen.", "mekanisk tastatur" },
                { {"skrivebord", "pult", "arbeidsstasjon"}, "Et hev-senk-skrivebord som har vært låst i sittende høyde siden 2022, dekket av tomme kaffekopper, en gul post-it under skjermen og en låst skuff under bordplaten." },
                { {"post-it", "lapp", "gul lapp"}, "På den gule lappen under skjermen står det med slurvete skrift: 'Ny passordpolicy fra SecOps: brukernavnet ditt etterfulgt av 123! (Ikke la lappen henge fremme...)'" },
                { {"skuff", "elektronisk lås", "lås"}, "En solid skuff under bordplaten med en liten elektronisk lås. Den åpnes ved hjelp av din egen, personlige RFID-brikke ... som du vagt husker at du sist hadde i kantina." },
                { {"PC", "min PC", "datamaskin", "skjerm"}, "På skjermen lyser en innloggingsboks mot deg: 'BRUKER: LOKAL_ARBEIDSSTASJON // OPPGI PASSORD'. Skriv 'logg inn' for å taste inn passordet." },
                { {"bokhylle", "hylle", "stålhylle"}, "En liten, støvete stålhylle over arbeidsstasjonen din. Foreløpig er den helt tom, bortsett fra en enslig, uttørket kulepenn." }
            },
            .interactables = {
                // 1. Selvlært koder
                {
                    .id = "player_desk_drawer_selftaught",
                    .nouns = { "skuff", "skuffen", "skrivebordsskuff", "elektronisk lås", "lås", "rfid-brikke", "rfid", "brikke", "drawer", "desk drawer", "lock" },
                    .requiresFlag = "bg_selftaught",
                    .solutions = {
                        {
                            .verbs = { "åpne", "bruk", "skann", "lås opp", "pipe", "blip" },
                            .requiresItem = "rfid-brikke",
                            .consumesItem = false,
                            .successText = "BEEP! Det lille lyset på skuffen skifter fra rødt til grønt, og låsemekanismen klikker opp."
                        }
                    },
                    .noSolutionText = "Skuffen er låst med en elektronisk RFID-leser. Du trenger din personlige RFID-brikke for å åpne den.",
                    .alreadySolvedText = "Skrivebordsskuffen din står allerede ulåst og tom.",
                    .solvedText = "Du trekker ut skuffen. Mellom en haug med løse mikrokontrollere og gamle klistremerker ligger utstyret ditt.",
                    .rewardItems = { "hjemmeloddet makropad", "svart hull-brygg" },
                    .rewardText = "[FUNNET] Du fant en 'hjemmeloddet makropad' og et 'svart hull-brygg'!",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"skuff", "elektronisk lås", "lås"}, "Skrivebordsskuffen din står ulåst. Det grønne lyset på låsen lyser fornøyd." }
                    }
                },

                // 2. Drift og support
                {
                    .id = "player_desk_drawer_support",
                    .nouns = { "skuff", "elektronisk lås", "lås", "rfid-brikke" },
                    .requiresFlag = "bg_support",
                    .solutions = {
                        {
                            .verbs = { "åpne", "bruk", "skann", "lås opp", "pipe", "blip" },
                            .requiresItem = "rfid-brikke",
                            .consumesItem = false,
                            .successText = "BEEP! Det lille lyset på skuffen skifter fra rødt til grønt, og låsemekanismen klikker opp."
                        }
                    },
                    .noSolutionText = "Skuffen er låst med en elektronisk RFID-leser. Du trenger din personlige RFID-brikke for å åpne den.",
                    .alreadySolvedText = "Skrivebordsskuffen din står allerede ulåst og tom.",
                    .solvedText = "Du trekker ut den tunge skuffen. Oppi ligger beredskapsutstyret du gjemte unna før forrige vaktuke.",
                    .rewardItems = { "verneutstyr-belte med kabeltester", "deodorant og lighter" },
                    .rewardText = "[FUNNET] Du fant et 'verneutstyr-belte med kabeltester' og 'deodorant og lighter'!",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"skuff", "elektronisk lås", "lås"}, "Skrivebordsskuffen din står ulåst. Det grønne lyset på låsen lyser fornøyd." }
                    }
                },

                // 3. Informatikkstudent
                {
                    .id = "player_desk_drawer_student",
                    .nouns = { "skuff", "elektronisk lås", "lås", "rfid-brikke" },
                    .requiresFlag = "bg_student",
                    .solutions = {
                        {
                            .verbs = { "åpne", "bruk", "skann", "lås opp", "pipe", "blip" },
                            .requiresItem = "rfid-brikke",
                            .consumesItem = false,
                            .successText = "BEEP! Det lille lyset på skuffen skifter fra rødt til grønt, og låsemekanismen klikker opp."
                        }
                    },
                    .noSolutionText = "Skuffen er låst med en elektronisk RFID-leser. Du trenger din personlige RFID-brikke for å åpne den.",
                    .alreadySolvedText = "Skrivebordsskuffen din står allerede ulåst og tom.",
                    .solvedText = "Du trekker ut skuffen. Den er stappet full av pensumlitteratur og nødrasjoner fra eksamensperioden.",
                    .rewardItems = { "kompendium i algoritmer og datastrukturer", "ritalin-resept" },
                    .rewardText = "[FUNNET] Du fant et 'kompendium i algoritmer og datastrukturer' og en 'ritalin-resept'!",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"skuff", "elektronisk lås", "lås"}, "Skrivebordsskuffen din står ulåst. Det grønne lyset på låsen lyser fornøyd." }
                    }
                },

                // 4. Sjefens nevø
                {
                    .id = "player_desk_drawer_nepotism",
                    .nouns = { "skuff", "elektronisk lås", "lås", "rfid-brikke" },
                    .requiresFlag = "bg_nepotism",
                    .solutions = {
                        {
                            .verbs = { "åpne", "bruk", "skann", "lås opp", "pipe", "blip" },
                            .requiresItem = "rfid-brikke",
                            .consumesItem = false,
                            .successText = "BEEP! Låsen åpner seg med en eksklusiv, spesialdesignet velkomstlyd."
                        }
                    },
                    .noSolutionText = "Skuffen er låst med en elektronisk RFID-leser. Du trenger din personlige RFID-brikke for å åpne den.",
                    .alreadySolvedText = "Skrivebordsskuffen din står allerede ulåst og tom.",
                    .solvedText = "Du trekker ut skuffen. Oppi ligger en velkomstpakke signert direkte av styrelederen. Det lukter nybil og ufortjent selvtillit.",
                    .rewardItems = { "gullkantet firma-amex og patagonia-vest", "utbetalingsbilag" },
                    .rewardText = "[FUNNET] Du fant en 'gullkantet firma-amex og patagonia-vest' og et 'utbetalingsbilag'!",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"skuff", "elektronisk lås", "lås"}, "Skrivebordsskuffen din står ulåst. Det grønne lyset på låsen lyser fornøyd." }
                    }
                },

                // 5. Vibe-koder
                {
                    .id = "player_desk_drawer_vibecoder",
                    .nouns = { "skuff", "elektronisk lås", "lås", "rfid-brikke" },
                    .requiresFlag = "bg_vibecoder",
                    .solutions = {
                        {
                            .verbs = { "åpne", "bruk", "skann", "lås opp", "pipe", "blip" },
                            .requiresItem = "rfid-brikke",
                            .consumesItem = false,
                            .successText = "BEEP! Låsen klikker opp, selv om displayet på den av en eller annen grunn viser 'NaN'."
                        }
                    },
                    .noSolutionText = "Skuffen er låst med en elektronisk RFID-leser. Du trenger din personlige RFID-brikke for å åpne den.",
                    .alreadySolvedText = "Skrivebordsskuffen din står allerede ulåst og tom.",
                    .solvedText = "Du trekker ut skuffen. Inni ligger en pakke fra en tvilsom nettbutikk du bestilte klokken 03:40 i natt.",
                    .rewardItems = { "hallusinert prompt-rustning", "usb-minnepinne merket 'ikke rør'" },
                    .rewardText = "[FUNNET] Du fant en 'hallusinert prompt-rustning' og en 'usb-minnepinne merket 'ikke rør''!",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"skuff", "elektronisk lås", "lås"}, "Skrivebordsskuffen din står ulåst. Det grønne lyset på låsen lyser fornøyd." }
                    }
                },
                // 6. Fallback for debug / godmode uten bakgrunnsflagg
                {
                    .id = "player_desk_drawer_default",
                    .nouns = { "skuff", "skuffen", "skrivebordsskuff", "elektronisk lås", "lås", "rfid-brikke", "rfid", "brikke", "drawer", "desk drawer", "lock" },
                    .solutions = {
                        {
                            .verbs = { "åpne", "bruk", "skann", "lås opp", "pipe", "blip", "open", "use", "scan", "unlock" },
                            .requiresItem = "rfid-brikke",
                            .consumesItem = false,
                            .successText = "BEEP! Lyset på skuffen skifter fra rødt til grønt, og låsen klikker opp."
                        }
                    },
                    .noSolutionText = "Skuffen er låst med en elektronisk RFID-leser. Du trenger din personlige RFID-brikke for å åpne den.",
                    .alreadySolvedText = "Skrivebordsskuffen din står allerede ulåst og tom.",
                    .solvedText = "Du trekker ut skuffen. Oppi ligger et lite kriselager du hadde glemt.",
                    .rewardItems = { "svart hull-brygg", "boks med trykkluft" },
                    .rewardText = "[FUNNET] Du fant et 'svart hull-brygg' og en 'boks med trykkluft'!",
                    .rewardXp = 15,
                    .sceneryAfter = {
                        { {"skuff", "elektronisk lås", "lås"}, "Skrivebordsskuffen din står ulåst. Det grønne lyset på låsen lyser fornøyd." }
                    }
                }
            }
        },
        {
            .id = "it_support",
            .name = "IT-support",
            .description = "Et vindusløst bakrom som lukter av varm elektronikk, nerdesvette og oppgitthet. Over en forlatt skranke henger en pappskive: «ÅPNINGSTID: 10–11 (ikke fredag)». En køskjerm på veggen viser «Din plass i køen: 1337». Hyllene langs veggene er fulle av kabler, slitte mus og skjermer uten fot. I hjørnet står et grått ASSET-SKAP med kodelås, og på døren står det «ALLE HENVENDELSER MÅ REGISTRERES I JIRA». Døren tilbake til kontorlandskapet står mot ØST.",
            .discoveryXP = 10,
            .exits = {
                { "øst", "open_office_three", "", "Døren tilbake til kontorlandskapet." }
            },
            .scenery = {
                { {"køskjerm", "kø-skjerm", "kø", "skjerm"}, "Skjermen viser «Din plass i køen: 1337». Tallet har ikke endret seg på åtte år. Med liten skrift under står det: «Har du prøvd å skru den av og på?»" },
                { {"skranke", "pappskive", "skilt"}, "Åpningstiden er 10–11, ikke fredag. Noen har føyd til med tusj: «Unntatt dager det er behov for oss.»" },
                { {"hylle", "hyller", "kabler", "mus"}, "Kabler i alle farger, to USB-mus fra 2006 og et headset som fortsatt lukter stress. Alt er pent merket «DEFEKT». Ingenting er pent merket «OK»." },
                { {"skap", "asset-skap", "assetskap", "kodelås", "kodelas"}, "Et grått metallskap med kodelås og etiketten «ASSET-SKAP – IKKE BRUK SOM LAGRING». Det er brukt som lagring. Gjennom ventilasjonsspaltene skimter du kanten av noe tykt og innbundet. Kodelåsen er av typen «minimal innsats»." }
            },
            .interactables = {
                {
                    .id = "asset_cabinet",
                    .nouns = { "skap", "asset-skap", "assetskap", "kodelås", "kodelas", "kode" },
                    .commands = { "1337", "tast 1337", "kode 1337", "enter 1337", "code 1337" },
                    .solutions = {
                        // 1. RÅ MAKT (STR)
                        {
                            .verbs = { "bryt", "spark", "slå", "tving", "riv", "break", "kick", "force" },
                            .stat = "str",
                            .dc = 14,
                            .failDamage = 2,
                            .startText = "Du setter fingrene bak dørkanten på asset-skapet og drar alt du har (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KRAK! Skapdøren gir etter med en lyd som en døende NAS-disk.",
                            .failText = "Skapdøren rikker seg ikke. Fingrene dine gjør vondt (-2HP)."
                        },
                        // 2. PASSORDET FRA KØ-SKJERMEN (1337)
                        {
                            .verbs = { "1337" },
                            .successText = "Du taster inn 1337 på det slitte talltastaturet. Låsen klikker fornøyd og spretter opp. LEET indeed!"
                        },
                        // 3. GJETTING / HACKING (INT)
                        {
                            .verbs = { "hack", "gjett", "dirk", "åpne", "lås opp", "bruk", "open", "unlock", "guess" },
                            .stat = "int",
                            .dc = 13,
                            .startText = "Du studerer kodelåsen og tenker som en som aldri har byttet standardpassord (INT-sjekk: {roll} vs {dc})...",
                            .successText = "0000. Selvfølgelig.",
                            .failText = "Låsen blinker rødt og skriver 'ACCESS DENIED'. Det var den eneste koden du kunne tenke deg."
                        }
                    },
                    .alreadySolvedText = "Asset-skapet står åpent. Bortsett fra et diplom for «Årets IT-support 2011» er det tomt.",
                    .solvedText = "Døren glir opp. Mellom en uåpnet pakke batterier og et diplom for «Årets IT-support 2011» ligger en tykk, skinnbundet bok.",
                    .rewardItems = { "necronomicon manualis" },
                    .rewardText = "[FUNNET] Du tar med deg «necronomicon manualis».\n[MIMIR]: 'Nytt vedlegg oppdaget. Jeg har ikke leserettigheter. Jeg har aldri hatt det.'\nI margen på første side står det: «Start her.» Skriv 'bok' for å bla i formlene.",
                    .rewardXp = 40,
                    .sceneryAfter = {
                        { { "skap", "asset-skap", "assetskap", "kodelås", "kodelas" }, "Asset-skapet står åpent og tomt, bortsett fra et diplom for «Årets IT-support 2011»." }
                    },
                    .rewardsToInventory = true,
                    .teachesSpells = { "ls -la" }
                }
            }
        },
        {
            .id = "stairwell_f1",
            .name = "Trappegangen - 1. etasje",
            .description = "En betongtrapp med gjenklang og et ekkelt, kaldt trekk. På veggen henger en oversikt over byggets etasjer og en plakat som oppfordrer til å ta trappene for helsens skyld. Ingen tar trappene. Skriv 'trapp' eller 'etasje' for å velge hvor du vil gå.",
            .discoveryXP = 5,
            .exits = {
                { "nord", "open_office_four", "stairs" }
            },
            .scenery = {
                { {"oversikt", "skilt", "etasjer"},
                  "Etasjeoversikt:\n"
                  "  7. etasje: Styret/The Process/Mimir Core\n"
                  "  6. etasje: Ledelse\n"
                  "  5. etasje: Økonomi, Controlling & Juridisk\n"
                  "  4. etasje: HR og bedriftshelse\n"
                  "  3. etasje: Datasenter (Adgangskort nivå 5)\n"       
                  "  2. etasje: Kantina & Møterommene\n"
                  "  1. etasje: IT-avdelingen (Du er her)\n"
                  "  U1: Postmottaket\n"
                  "  U2: Papirarkivet\n"
                  "  U3: The Legacy Basement (Ståldør-nøkkel)" }
            }
        },
        {
            .id = "corridor_east",
            .name = "Korridoren mot øst",
            .description = "Du kommer til et lite hjørne av korridoren. Du kan høre banking fra døren til kopirommet, og lyden av engasjert prat fra møterommet mot SØR. Møterommet heter: 'THE BIKESHED'. Her ser du også en liten sittegruppe med noen stoler og et bord, og på et lite bord i hjørnet står en gammel kaffemaskin. \nDu kan gå tilbake mot VEST, eller gjennom en dør mot NORD som har et skilt med 'KOPIROM'. Ved siden av døren til kopirommet henger en kortleser.",
            .discoveryXP = 5,
            .exits = {
                { "vest", "corridor", "", "Du ser tilbake ned korridoren mot vest. Der ligger møterommet 'Kaffekoppens Krypt', og veien videre mot rekvisitalageret" },
                { "nord", "copy_room_one", "copy" },
                { "kopirom", "copy_room_one", "copy" },
                { "sør", "the_bikeshed", "bikeshed", "Denne døren leder inn til møterommet 'The Bikeshed' med romnummer {ADDR} Det pågår en høylydt diskusjon der inne." },
                { "the bikeshed", "the_bikeshed", "bikeshed", "Denne døren leder inn til møterommet 'The Bikeshed' med romnummer {ADDR} Det pågår en høylydt diskusjon der inne.", true }
            },
            .items = { "kaffekopp" },
            .scenery = {
                { {"kaffemaskin"}, "En industriell trakter som har sett bedre dager. Den putrer illevarslende, og kannen er full av beksvart væske." },
                { {"dør", "kopirom"}, "På døren henger et skilt der det står 'KOPIROM'. Ved siden av døren ser du en kortleser." },
                { {"møterom", "the bikeshed"}, "Gjennom glassveggen ser du tre utviklere som gestikulerer vilt rundt en whiteboard. De ser ut til å være i ferd med å bruke sin tredje time på en helt triviel detalj." },
                { {"sittegruppe"}, "Et par slitte lenestoler og en tre-seters sofa i kunstskinn, og et lavt loungebord fullt av kafferinger og smuler." },
                { {"sofa"}, "Mellom to sofaputer finner du en inntørket vestlandslefse.", "inntørket vestlandslefse" },
                { {"lenestoler"}, "To nedsunkne lenestoler i imitert skinn. Den ene har en mistenkelig fjær som stikker opp av setet." },
                { {"kortleser"}, "En hvit RFID-leser ved siden av kopirommet. Den lyser rødt og venter på et godkjent adgangskort." },
                { {"fjær"}, "Du pirker borti den løse stålfjæren under puten og kjenner noe metallisk som har kilt seg fast!", "løs stålfjær" }
            },
            .randomMonsterLevel = 1,
            .npcFactories = { createLockedInSecopsVoice },
            .liquidSource = "kaffe",
            .fillText = "BRRrrrzzzzt Du fyller {item} med beksvart, rykende varm kontorkaffe! Den lukter etsende, men også oppfriskende."
        },
        {
            .id = "copy_room_one",
            .name = "Kopirommet",
            .description = "En klaustrofobisk boks dominert av en gigantisk multifunksjonsskriver som blinker illevarslende med 'PC LOAD LETTER'. Hyllene langs veggen er fulle av A4-ark og makuleringsposer. Utgangen er tilbake mot SØR.",
            .discoveryXP = 10,
            .exits = {
                { "dør", "corridor_east", "copy", "Døren ut igjen til kaffekroken. På denne siden henger det en lapp der det står: 'Døren kan kun låses opp utenfra'." }
            },
            .scenery = {
                { {"skriver", "printer", "kopimaskin"}, "En gigant av en kontorprinter. Den lager en lav, truende brummelyd, og det sitter et fastkjørt ark dypt inne i innvollene dens." },
                { {"hyller", "a4-ark"}, "Stabler med kopipapir og en makuleringsmaskin som ser ut til å ha tygget i seg noe som definitivt ikke var papir." }
            },
            .npcFactories = { createFreedSecops },
            .interactables = {
                {
                    .id = "printer",
                    .nouns = { "printer", "skriver", "kopimaskin", "kopipapir" },
                    .commands = { "fiks", "reparer" },
                    .solutions = {
                        // 1- PErkussivt vedlikehold
                        {
                            .verbs = { "slå", "spark", "deng" },
                            .stat = "str", .dc = 14, .failDamage = 2,
                            .startText = "Du velger å benytte godt, gammeldags perkussivt vedlikehold og gir den gigantiske skriveren et velrettet slag i siden (STR-sjekk: {roll} vs {dc})...",
                            .successText = "KLONK! En fastkjørt papirsensor spretter tilbake på plass!",
                            .failText = "AU! Du slår deg på det harde plastdekselet (-2 HP). Skriveren piper hånlig: 'PC LOAD LETTER'."
                        },
                        // 2- Bytt papir
                        {
                            .requiresItem = "kopipapir", .consumesItem = true,
                            .successText = "\nDu river opp pakken med kopipapir og mater de 500 ferske A4-arkene inn i skuff 2.\nSkriveren klikker, klakker og godtar papiret motvillig!"
                        },
                        // 3- Servicemenyen
                        {
                            .stat = "int", .dc = 13,
                            .startText = "Du dykker ned i de kryptiske servicemenyene på det lille LCD-displayet for å tvinge den over på A4 (INT-sjekk: {roll} vs {dc})...",
                            .successText = "Du finner en skjult dip-switch i menyen og overstyrer regionkoden!",
                            .failText = "Menyen krasjer med 'ERR 0x4C4554544552'. Kanskje du burde hente ekte kopipapir fra Rekvisita, eller bruke litt rå makt?"
                        }
                    },
                    .alreadySolvedText = "Multifunksjonsskriveren maler fornøyd i standby-modus. 'PC LOAD LETTER'-feilen er borte.",
                    .solvedText = "Skriveren varmer opp trommelen og spytter ut ett enkelt, gulnet ark fra innvollene sine!",
                    .rewardItems = { "løs side (rubber duck debugging)" },
                    .rewardText = "[GÅTE LØST] En 'løs side (rubber duck debugging)' landet i utskuffen!",
                    .rewardXp = 30,
                    .sceneryAfter = {
                        { { "skriver", "printer", "kopimaskin" }, 
                        "Skriveren står rolig i hvilemodus etter at du fikset 'PC LOAD LETTER'-feilen. "
                        "På det lille displayet blinker nå en servicemelding: 'Tips ved kritiske skriver-anomalier: slett utskriftskøen.'" }
                    }

                }
            }
        },
        {
            .id = "the_bikeshed",
            .name = "The Bikeshed",
            .description = "Et lite møterom der en opphetet diskusjon pågår. På whiteboarden står det 'VALG AV FARGE PÅ LOGG-KNAPP' understreket tre ganger, omringet av komplekse arkitekturdiagrammer. Døren tilbake til korridoren er mot NORD.",
            .discoveryXP = 5,
            .exits = {
                { "dør", "corridor_east", "bikeshed", "Døren ut igjen til korridoren og kaffekroken." },
                { "nord", "corridor_east", "bikeshed", "Døren ut igjen til korridoren og kaffekroken." }
            },
            .scenery = {
                { {"whiteboard", "tavle"}, "Tavlen er dekket av en 14-stegs prosess for å avgjøre om knappen skal være #FF0000 eller #EE0000. Nederst står det 'Må avklares i styringsgruppen', og i hjørnet har en desperat utvikler skrevet med blyant: 'Nødutgang når møtet aldri tar slutt: Si \"Jeg må hoppe videre til et annet møte\" og gå.'" },
                { {"utviklere", "folk"}, "Tre dypt konsentrerte utviklere som knapt enser at du kommer inn. En av dem mumler noe om 'kontrast-ratio og psykologisk effekt av hex-koder'." }
            },
            .npcFactories = { createBikeshedDevelopers }
        }
    };
    return rooms;
}
