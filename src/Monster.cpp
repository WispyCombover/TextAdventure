#include "Monster.h"
#include "Item.h"
#include "Utils.h"
#include "Player.h"
#include "Localization.h"
#include <iostream>
#include <map>

namespace {
    const std::map<int, std::vector<monster>>& getMonsterDatabase() {
        static const std::map<int, std::vector<monster>> db = {
            // ================= LEVEL 1 =================
            { 1, {
                {
                    .name = "Merge Conflict Wizard",
                    .description = "En skikkelse kledd i hettegenseren til servicedesk. Den mumler uforståelige git-kommandoer.",
                    .level = 1,
                    .hp = 10,
                    .maxHp = 10,
                    .attackDamage = 1,
                    .damageDiceCount = 1,
                    .damageDiceSides = 6,
                    .xpReward = 8,
                    .monsterAC = 10,
                    .weaknesses = {"slashing"},
                    .attackMessage = "Kaster en 'Git Push Force' som korrumperer filene dine!",
                    .minDataReward = 250,
                    .maxDataReward = 800,
                    .asciiArt = R"(
                       /\
                      /  \   <<<<<<< HEAD
                     ( o_o)  =======
                     /|__|\  >>>>>>> prod
                    )",
                    .fieldNote = "Observert første gang under en fredagsdeploy kl. 15:58. Reagerer aggressivt på setningen 'Bare en liten hotfix'.",
                    .lootTable = {
                        { getItem("rød monster"), 60 },
                        { getItem("gammel smultring"), 40 },
                        { getItem("utslitt eventhettegenser"), 15 },
                        { getItem("løs side (git stash)"), 20 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "bare en liten hotfix",
                        .message = "Merge Conflict Wizard hyler: «DET FINNES INGEN LITEN HOTFIX PÅ EN FREDAG!»\nØynene lyser rødt idet hele repositoryet eksploderer i merge-konflikter (+2 skade, -2 AC)!",
                        .asciiArt = R"(
                           <<<<<<< HEAD (DU)
                           ======= [RAGE MODE] =======
                           >>>>>>> origin/fredag-1559
                        )",
                        .mimirComment = "Gratulerer. Du provoserte en git-anomali rett før helgen. Jeg tar ikke ansvar for dette.",
                        .effect = TriggerEffect::Enrage,
                        .damageMod = 2,
                        .acMod = -2,
                        .xpBonus = 20
                    },
                    .dc = 9
                },
                {
                    .name = "The Cookie Banner",
                    .description = "En vegg av uleselig juridisk tekst som blokkerer utsikten din. Den nekter å forsvinne.",
                    .level = 1,
                    .hp = 12,
                    .maxHp = 12,
                    .attackDamage = 0,
                    .damageDiceCount = 1,
                    .damageDiceSides = 4,
                    .xpReward = 9,
                    .monsterAC = 11,
                    .weaknesses = {"acid", "fire"},
                    .attackMessage = "Spammer deg med 'Godta alle'-knapper til du mister oversikten!",
                    .minDataReward = 250,
                    .maxDataReward = 800,
                    .asciiArt = R"(
                     +------------------------+
                     | VI BRUKER INFORMASJONS |
                     | KAPSLER! [GODTA ALLE]  |
                     +------------------------+
                    )",
                    .fieldNote = "Blokkerer 85 % av synsfeltet. Knappen for 'Avvis alle' er gjemt i en undermeny på 47 sider.",

                    .lootTable = {
                        { getItem("mango loco"), 55 },
                        { getItem("kald filterkaffe"), 40 },
                        { getItem("blålysbriller"), 12 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "avvis alle",
                        .message = "Du navigerer blinde gjennom 47 juridisk villedende undermenyer og klikker 'Avvis alle'!\nBanneret krymper sammen til en liten, harmløs fotnote (-3 AC, mister denne runden)!",
                        .asciiArt = R"(
                           +-----------------------------+
                           | [X] Kun nødvendige kapsler  |
                           +-----------------------------+
                        )",
                        .mimirComment = "Personvernforordningen ville felt en tåre. Imponerende navigering.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -3,
                        .xpBonus = 20
                    },
                    .dc = 10
                },
                {
                    .name = "The Missing Semicolon",
                    .description = "En mikroskopisk skapning som gjemmer seg i skyggene. Umulig å se med det blotte øyet.",
                    .level = 1,
                    .hp = 10,
                    .maxHp = 10,
                    .attackDamage = 0,
                    .damageDiceCount = 1,
                    .damageDiceSides = 6,
                    .xpReward = 12,
                    .monsterAC = 12,
                    .weaknesses = {"sonic"},
                    .attackMessage = "Angriper i mørket, får deg til å snuble og kaster en 'Compilation Error' rett i ansiktet ditt!",
                    .minDataReward = 250,
                    .maxDataReward = 800,
                    .asciiArt = R"(
                         _
                        (_)
                         ;  <-- linje 402
                        /
                    )",
                    .fieldNote = "En mikroskopisk parasitt som får kompilatoren til å skylde på 94 helt uskyldige linjer lenger ned.",

                    .lootTable = {
                        { getItem("hvit monster"), 60 },
                        { getItem("boks med trykkluft"), 25 },
                        { getItem("løs side (grep)"), 10 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "linje 402",
                        .message = "Du peker rett på linje 402! Parasitten blir avslørt i skarpt kompilatorlys og mister sitt skjulested (-3 AC, blir svak mot bludgeoning)!",
                        .asciiArt = R"(
                           401 | return true;
                           402 | int x = 42  <-- [FUNNET!]
                           403 | }
                        )",
                        .mimirComment = "94 falske feilmeldinger forsvant på et brøkdel av et sekund. Tilfredsstillende.",
                        .effect = TriggerEffect::Vulnerable,
                        .acMod = -3,
                        .xpBonus = 25,
                        .addedWeakness = "bludgeoning"
                    },
                    .dc = 11
                },
                {
                    .name = "Kernel Panic",
                    .description = "En knitrende sky av blå røyksignaler, gnistrende kondensatorer og rå maskinkode som siver ut av det friterte hovedkortet ditt.",
                    .level = 1,
                    .hp = 14,
                    .maxHp = 14,
                    .attackDamage = 1,
                    .damageDiceCount = 1,
                    .damageDiceSides = 6,
                    .xpReward = 18,
                    .monsterAC = 11,
                    .weaknesses = {"cold"}, // Kjøles ned av trykkluft!
                    .resistances = {"lightning"},
                    .attackMessage = "Dumper hele kjerneminnet rett i fjeset ditt og fryser systemet!",
                    .isUniqueBoss = true,
                    .minDataReward = 400,
                    .maxDataReward = 1000,
                    .asciiArt = R"(
                     .---.   [0x0000007B]
                    ( x_x )  KERNEL PANIC!
                    /|~~~|\  not syncing...
                     ^   ^   (Magic Smoke)
                    )",
                    .fieldNote = "Når den magiske røyken først har sluppet ut av elektronikken, er det fysisk umulig å få den tilbake igjen.",
                    .lootTable = {
                        { getItem("boks med trykkluft"), 75 },
                        { getItem("defekt strømforsyning"), 40 },
                        { getItem("løs side (ctrl+z)"), 25 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "har du prøvd å skru den av og på",
                        .message = "Du strekker deg ned og holder inne av/på-knappen i fem sekunder!\nSkyen trekker seg brått sammen idet strømmen kuttes (-3 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [POWER BUTTON: HELD 5s]
                        *KLIKK* ---> System halted.
                        )",
                        .mimirComment = "Den eldste og mest effektive feilsøkingsmetoden i menneskehetens historie.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -3,
                        .xpBonus = 25
                    },
                    .dc = 11
                },

            }},

            // ================= LEVEL 2 =================
            { 2, {
                {
                    .name = "The Daily Standup Spectre",
                    .description = "Et gjenferd som tvinger deg til å stå oppreist mens det spør: 'Hva gjorde du i går?'.",
                    .level = 2,
                    .hp = 20,
                    .maxHp = 20,
                    .attackDamage = 0,
                    .damageDiceCount = 2,
                    .damageDiceSides = 4,
                    .xpReward = 15,
                    .monsterAC = 14,
                    .attackMessage = "Holder en endeløs monolog og påfører deg 'Feature Creep'-skade over tid!",
                    .minDataReward = 800,
                    .maxDataReward = 2000,
                    .asciiArt = R"(
                       .-.
                      (o o)  "Bare én kjapp ting..."
                      |   |
                      | O |  [Klokken er 09:47]
                       ~~~
                    )",
                    .fieldNote = "Skulle opprinnelig bare vare i 15 minutter. Har holdt utvalgte utviklere fanget siden tirsdag.",

                    .lootTable = {
                        { getItem("hvit monster"), 65 },
                        { getItem("støydempende headsett"), 15 },
                        { getItem("løs side (ping)"), 30 },
                        { getItem("iskaffe"), 45 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "vi tar det offline",
                        .message = "Du bryter inn: «Vi tar det offline!»\nGjenferdet mister tråden helt og svever forvirret rundt uten agenda (-3 AC, mister neste runde)!",
                        .asciiArt = R"(
                           [09:15] STATUS: AVSLUTTET
                           ~ ~ ~ ( ?_? ) ~ ~ ~  "Men... hvem eier aksjonspunktet?"
                        )",
                        .mimirComment = "Du reddet nettopp 45 minutter av avdelingens kollektive levetid.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -3,
                        .xpBonus = 30
                    },
                    .dc = 11
                },
                {
                    .name = "The Unmuted Microphone",
                    .description = "Et svevende headset som ikke aner at hele avdelingen hører alt det gjør. Det sender ut øredøvende bakgrunnsstøy og passive-aggressive sukk.",
                    .level = 2,
                    .hp = 18,
                    .maxHp = 18,
                    .attackDamage = 1,
                    .damageDiceCount = 1,
                    .damageDiceSides = 6,
                    .xpReward = 16,
                    .monsterAC = 13,
                    .weaknesses = {"lightning"},
                    .resistances = {"sonic"},
                    .attackMessage = "Tygger knasende høyt på et eple rett inn i mikrofonen på fellessamtalen!",
                    .minDataReward = 800,
                    .maxDataReward = 2000,
                    .asciiArt = R"(
                         .---.
                        /     \   *KRRRRK!*
                       |  (O)  |  "Hører dere meg?!"
                        \  |  /   [MIC: ON]
                         '---'
                    )",
                    .fieldNote = "Tror selv det er mutet. Har ødelagt trommehinnene til tre prosjektledere og en hel kundepresentasjon.",
                    .lootTable = {
                        { getItem("ørepropper i skum"), 55 },
                        { getItem("støydempende headsett"), 15 },
                        { getItem("rød monster"), 45 },
                        { getItem("iskaffe"), 45 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "du er ikke mutet",
                        .message = "«DU ER IKKE MUTET!»\nHeadsettet utstøter et vettskremt gisp, mister bakkekontakten og kobler seg ut av møtet i ren skam!",
                        .asciiArt = R"(
                           [MIC: OFF]  --->  *KLIKK*
                           (Brukeren har forlatt samtalen)
                        )",
                        .mimirComment = "Stille. Endelig stille. Epletyggingen er over.",
                        .effect = TriggerEffect::SelfDestruct,
                        .xpBonus = 35
                    },
                    .dc = 12
                },
                {
                    .name = "The Jira Ticket Overlord",
                    .description = "Et monster laget av post-it-lapper og uleste varsler. Den flytter deg konstant mellom 'In Progress' og 'To Do'.",
                    .level = 2,
                    .hp = 25,
                    .maxHp = 25,
                    .attackDamage = 1,
                    .damageDiceCount = 1,
                    .damageDiceSides = 6,
                    .xpReward = 15,
                    .monsterAC = 14,
                    .weaknesses = {"fire"},
                    .attackMessage = "Oppretter tre nye sub-tasks som du MÅ løse med én gang!",
                    .minDataReward = 800,
                    .maxDataReward = 2000,
                    .asciiArt = R"(
                      [JIRA-9942]
                        ( >_< )  Status: Reopened
                        /[===]\  Priority: Blocker
                         |   |
                         |   |
                    )",
                    .fieldNote = "For hvert hode du kapper av, oppretter den tre nye sub-tasks og tagger hele ledergruppen.",
                    .lootTable = {
                        { getItem("mango loco"), 60 },
                        { getItem("deodorant og lighter"), 30 },
                        { getItem("løs side (git blame)"), 30 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "won't fix",
                        .message = "Du stempler oppgaven som 'Won't Fix'!\nJira-monsteret raser i ukontrollert byråkratisk sinne og åpner ti nye sub-tasks (+2 skade, -2 AC)!",
                        .asciiArt = R"(
                           [JIRA-9942] -> STATUS: REOPENED (x10)
                              \  ( >皿< )  /  "TRENGER AVKLARING!"
                        )",
                        .mimirComment = "Prosjektledelsen kommer til å sende deg en kalenderinvitasjon for dette.",
                        .effect = TriggerEffect::Enrage,
                        .damageMod = 2,
                        .acMod = -2,
                        .xpBonus = 30
                    },
                    .dc = 12
                },
                {
                    .name = "Rogue Pointer",
                    .description = "En glitrende, ustabil anomali av rå minnedata og løse pekere som peker rett ut i intet. Den flimrer inn og ut av eksistens med en skarp, statisk knitring.",
                    .level = 2,
                    .hp = 19,
                    .maxHp = 19,
                    .attackDamage = 1,
                    .damageDiceCount = 1,
                    .damageDiceSides = 6,
                    .xpReward = 20,
                    .monsterAC = 12,
                    .weaknesses = {"lightning"},
                    .attackMessage = "Hopper til en uallokert minneadresse og kaster en 'Segmentation Fault (core dumped)' rett i brystet ditt!",
                    .isUniqueBoss = true, // Kun i Sala Segfault
                    .minDataReward = 800,
                    .maxDataReward = 2000,
                    .asciiArt = R"(
                      0x00000000
                         \
                          *--> [ ??? ] (SEGFAULT)
                    )",
                    .fieldNote = "Peker rett ut i ingenting. Støter du borti den uten jording, krasjer hele virkeligheten.",
                    .lootTable = {
                        { getItem("anti-statisk armlenke"), 100 },
                        { getItem("hvit monster"), 75 }
                    },
                    .specialMove = bossAbility{
                        .name = "Null-Pointer Dereference",
                        .message = "Rogue Pointer flimrer voldsomt og peker rett mot adressen 0x00000000! Hele rommet vrenger seg idet en sjokkbølge av uallokert minne skyter mot deg!",
                        .cooldown = 2,
                        .currentCooldown = 1,
                        .damageDiceCount = 1,
                        .damageDiceSides = 8,
                        .bonusDamage = 1,
                        .damageType = "lightning",
                        .saveStat = "dex",
                        .saveDC = 12,
                        .saveSuccessText = "Du kaster deg til siden i siste nanosekund og unngår å bli dereferert!",
                        .saveFailText = "Du treffes av rå minnedata! Forsvaret ditt krasjer midlertidig.",
                        .statusType = StatusType::segfaulted,
                        .statusName = "Minnelekkasje",
                        .statusTurns = 2,
                        .statusMagnitude = -2 // Gir -2 AC i getTotalAC()
                    },
                    .dc = 13
                },
                {
                    .name = "The Paper Jam",
                    .description = "En sammenfiltret klump av krøllete A4-ark som svever i gangen og klemmer alt som kommer for nær.",
                    .level = 2, 
                    .hp = 22, 
                    .maxHp = 22,
                    .attackDamage = 1, 
                    .damageDiceCount = 1, 
                    .damageDiceSides = 6,
                    .xpReward = 15, 
                    .monsterAC = 13,
                    .weaknesses = {"fire"},
                    .attackMessage = "Klemmer deg inn mellom to ruller og trekker deg gjennom en fuser på 200 grader!",
                    .isUniqueBoss = true, // holdes utenfor tilfeldig-poolen
                    .minDataReward = 800, 
                    .maxDataReward = 2000,
                    .asciiArt = R"(
                      _________
                     |         |
                     | [ERROR] |~ ~ ~
                     |  PC LOAD|~ ~ ~ (A4)
                     |_________|
                    )",
                    .fieldNote = "Livnærer seg på hastverk og viktige kontrakter som skulle vært signert for fem minutter siden.",
                    .lootTable = {
                        { getItem("makuleringspose"), 50 },
                        { getItem("stiftemaskin"), 30 },
                        { getItem("lunken kaffe fra i går"), 35 }
                    },
                    .specialMove = bossAbility{
                        .name = "Fuser-klem",
                        .message = "The Paper Jam skyter ut en lang remse med glovarme A4-ark som vikler seg rundt armene dine og drar deg mot den 200 grader varme trommelen!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 2,
                        .damageDiceSides = 4,
                        .bonusDamage = 1,
                        .damageType = "fire",
                        .saveStat = "str",
                        .saveDC = 12,
                        .saveSuccessText = "Du river arkene i filler med rå muskelkraft før du blir dratt inn!",
                        .saveFailText = "Du brenner deg på fuseren og får sylskarpe papirkutt over hendene!",
                        .statusType = StatusType::paperCut,
                        .statusName = "Papirkutt",
                        .statusTurns = 2,
                        .statusMagnitude = -2 // Gir -2 på nærkamp-skade
                    },
                    .dc = 14
                },
                {
                    .name = "Packet Loss Gremlin",
                    .description = "En liten hyperaktiv gremlin som stjeler datapakker og pappesker.",
                    .level = 2,
                    .hp = 20,
                    .maxHp = 20,
                    .attackDamage = 1,
                    .damageDiceCount = 1,
                    .damageDiceSides = 6,
                    .xpReward = 20,
                    .monsterAC = 14,
                    .attackMessage = "Kaster en halv TCP-pakke mot deg og nekter å svare på ACK-forespørselen din!",
                    .minDataReward = 800,
                    .maxDataReward = 2000,
                    .asciiArt = R"(
                      (\_/)
                      (x.x)  [SYN] -> ... -> [   ]
                      (> <)  "Hæ? Hører du meg?"
                    )",
                    .fieldNote = "Stjeler annenhver stavelse i viktige Teams-møter og gjemmer pappesker i postmottaket.",
                    .lootTable = {
                        { getItem("mango loco"), 60}
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "kan du gjenta det",
                        .message = "Gremlinen blir helt satt ut av at du ber om retransmisjon og mister grepet om datapakkene (-2 AC, mister neste runde)!",
                        .asciiArt = R"(
                           [SYN] ---> [SYN-ACK] ---> [ACK]
                           (o_O)  "Vent... hørte du meg nå?!"
                        )",
                        .mimirComment = "En klassisk TCP-handshake. Enkelt, men effektivt.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -2,
                        .xpBonus = 30
                    },

                    .dc = 13
                },
                {
                    .name = "Phishing Mimic",
                    .description = "En tilsynelatende urørt, rykende varm pizzaeske med lokket på gløtt. Men under osten lurer et svelg av sylskarpe lenker, falske innloggingsfelter og syltynn peperoni.",
                    .level = 2,
                    .hp = 24,
                    .maxHp = 24,
                    .attackDamage = 1,
                    .damageDiceCount = 1,
                    .damageDiceSides = 8,
                    .xpReward = 22,
                    .monsterAC = 13,
                    .weaknesses = {"fire", "sanitize"}, // Både stekt i hjel og renset med regex!
                    .resistances = {"psychic"},
                    .attackMessage = "Smeller igjen lokket rundt armen din og prøver å stjele innloggingsdetaljene dine!",
                    .isUniqueBoss = true, // Valgfritt: sett til false hvis den skal spawne tilfeldig
                    .minDataReward = 1000,
                    .maxDataReward = 2400,
                    .asciiArt = R"(
                      ___________________
                     /  GRATIS PIZZA!   /|
                    /__________________/ |
                    | (V) (V) (V) (V)  | /
                    |__________________|/
                    [Klikk her for å spise]
                    )",
                    .fieldNote = "Lokker til seg sultne utviklere med falske Slack-meldinger om gratis lunsj. Sjekk alltid avsenderadressen før du tar første bit.",
                    .lootTable = {
                        { getItem("gammel smultring"), 65 },
                        { getItem("blålysbriller"), 35 },
                        { getItem("løs side (regex sanitize)"), 40 } 
                    },
                    .specialMove = bossAbility{
                        .name = "Haster: Bekreft Passordet Ditt",
                        .message = "Phishing Mimic spytter ut en glinsende, rød konvolutt merket 'KRITISK SIKKERHETSVARSEL: Kontoen din slettes om 5 minutter!'",
                        .cooldown = 3,
                        .currentCooldown = 0,
                        .damageDiceCount = 2,
                        .damageDiceSides = 6,
                        .bonusDamage = 1,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 13,
                        .saveSuccessText = "Du ser med én gang at avsenderen er 'it-support@gmai1-sikkerhet.ru' og avviser angrepet!",
                        .saveFailText = "Du får panikk og taster inn passordet ditt i et falskt skjema! Selvtilliten (og forsvaret) ditt får en knekk.",
                        .statusType = StatusType::sqlInjected, 
                        .statusName = "Kompromittert",
                        .statusTurns = 2,
                        .statusMagnitude = -2
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "rapporter phishing",
                        .message = "Du sender esken rett til SecOps-karantene!\nMimicen freser sint idet sikkerhetsfilteret stripper bort lokkematen (-3 AC, mister denne runden)!",
                        .asciiArt = R"(
                           [SECOPS KARANTENE]
                           ################################
                           # TRUSSEL ISOLERT // PHISHING  #
                           ################################
                        )",
                        .mimirComment = "Godt observert. Avsenderadressen hadde tre skrivefeil og et russisk domene.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -3,
                        .xpBonus = 35
                    },
                    .dc = 12
                }

            }},

            // ================= LEVEL 3 =================
            { 3, {
                {
                    .name = "The DNS Daemon",
                    .description = "Ingen vet hva det er, eller hvor det kommer fra, men alt slutter å fungere når det våkner.",
                    .level = 3,
                    .hp = 37,
                    .maxHp = 37,
                    .attackDamage = 1,
                    .damageDiceCount = 2,
                    .damageDiceSides = 6,
                    .xpReward = 22,
                    .monsterAC = 16,
                    .attackMessage = "Endrer IP-adressen din i skjul, så angrepene dine treffer deg selv i stedet!",
                    .minDataReward = 2048,
                    .maxDataReward = 4500,
                    .asciiArt = R"(
                       ,   ,
                      ( @-@ )  127.0.0.1 != prod
                      /|===|\
                       d   b
                    )",
                    .fieldNote = "Det er aldri DNS. Bortsett fra de gangene det faktisk er DNS.",
                    .lootTable = {
                        { getItem("defekt strømforsyning"), 35 },
                        { getItem("løs side (nmap)"), 30 },
                        { getItem("løs side (ssh)"), 25 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "det var dns",
                        .message = "«DET VAR DNS!» Daemonen rygger bakover med et øredøvende hves!\nNavneoppslaget kollapser, skjoldet sprekker, og den ekte IP-adressen blottlegges (-4 AC, blir svak mot lightning)!",
                        .asciiArt = R"(
                           [NXDOMAIN] ---> 127.0.0.1 EXPOSED!
                               \  ( X_X )  /
                                '---------'
                        )",
                        .mimirComment = "Statistisk usannsynlig. Men loggene bekrefter det. Det var faktisk DNS.",
                        .effect = TriggerEffect::Vulnerable,
                        .acMod = -4,
                        .xpBonus = 40,
                        .addedWeakness = "lightning"
                    },
                    .dc = 14
                },
                {
                    .id = "unclaimed_white_toyota",
                    .name = "The Unclaimed White Toyota",
                    .aliases = { "toyota", "white toyota", "corolla", "hvit toyota" },
                    .description = "En eierløs, hvit Toyota Corolla fra 1998 som har stått på tomgang i kjellergarasjen i seks år. Frontlyktene gløder illevarslende, og bilhornet uler i et øredøvende crescendo.",
                    .level = 3,
                    .hp = 46,
                    .maxHp = 46,
                    .attackDamage = 2,
                    .damageDiceCount = 2,
                    .damageDiceSides = 6,
                    .xpReward = 55,
                    .monsterAC = 15,
                    .weaknesses = { "lightning", "acid" },
                    .resistances = { "bludgeoning" },
                    .attackMessage = "Blender deg med fjernlysene, tuter i 125 dB og rygger mot deg uten ryggekamera!",
                    .isUniqueBoss = true,
                    .minDataReward = 3500,
                    .maxDataReward = 6000,
                    .asciiArt = R"(
                          ______
                         /|_||_\`.__
                        (   _    _ _\  [BS 13370]
                        =`-(_)--(_)-'  *BEEEEEP!*
                    )",
                    .fieldNote = "Eieren har aldri meldt seg til tross for 4 812 'Reply All'-e-poster. Reagerer panisk på trusler om inntauing og parkeringsbøter.",
                    .lootTable = {
                        { getItem("løs side (git cherry-pick)"), 100 },
                        { getItem("vinterdekk-knebeskyttere"), 100 },
                        { getItem("svart hull-brygg"), 100 }
                    },
                    .specialMove = bossAbility{
                        .name = "125 dB Bilhorn & Fjernlys-sjokk",
                        .message = "Toyotaen låser hornet inne og blinker vilt med begge fjernlysene mot deg i den trange betonggarasjen!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 2,
                        .damageDiceSides = 8,
                        .bonusDamage = 2,
                        .damageType = "sonic",
                        .saveStat = "con",
                        .saveDC = 13,
                        .saveSuccessText = "Du holder deg for ørene og myser bort fra lyskjeglen!",
                        .saveFailText = "Ørene dine ringer og du ser bare hvite prikker!",
                        .statusType = StatusType::dazzled,
                        .statusName = "Blendet av fjernlys",
                        .statusTurns = 2,
                        .statusMagnitude = -2
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "flytt bilen",
                        .message = "Du vifter med bunken på 412 gule parkeringsbøter og roper: «FLYTT BILEN!»\n"
                                   "Toyotaen utstøter et vettskremt *BEEP-BEEP!*, kveler motoren i panikk og mister all trekkraft (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                           [Q-PARK // INNTAUING REKVIRERT]
                              ______
                             /|_||_\`.__   *host... hark...*
                            =`-(x)--(_)-'  [MOTOR KVELT]
                        )",
                        .mimirComment = "Parkeringsetaten hilser og takker. Endelig er plass 42 frigjort.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 50
                    },
                    .dc = 14
                },
                {
                    .name = "The Dark Mode Purist",
                    .description = "En hettekledd skyggeskikkelse som sitter krøket over tre helsvarte skjermer. Han freser som en vampyr ved synet av hvit bakgrunnsfarge og bruker #000000 på absolutt alt.",
                    .level = 3,
                    .hp = 36,
                    .maxHp = 36,
                    .attackDamage = 2,
                    .damageDiceCount = 2,
                    .damageDiceSides = 6,
                    .xpReward = 28,
                    .monsterAC = 15,
                    .weaknesses = {"dazzling", "fire"},
                    .resistances = {"psychic"},
                    .attackMessage = "Tvinger gjennom en CSS-oppdatering som gjør all tekst mørkegrå på svart bakgrunn så du ikke ser en eneste ting!",
                    .minDataReward = 2048,
                    .maxDataReward = 4500,
                    .asciiArt = R"(
                       .---.
                      / #000\   "Hvem bruker hvit bakgrunn?!"

                     | (■_■) |  <-- Solbriller innendørs
                      \  ~  /   [OLED: 0% LYSSTYRKE]
                    )",
                    .fieldNote = "Har ikke sett dagslys siden 2018. Svært sårbar mot skarpe lyskilder og RGB-belysning.",
                    .lootTable = {
                        { getItem("blålysbriller"), 65 },
                        { getItem("hvit monster"), 50 },
                        { getItem("løs side (grep)"), 25 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "light mode",
                        .message = "Du skrur på «Light Mode» med 100 % skjermlysstyrke!\nEn blendende vegg av #FFFFFF treffer puristen midt i ansiktet! Han hyler i smerte og mister solbrillene (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                           background-color: #FFFFFF;
                           color: #000000;
                           \  ( >_< )  /  "ØYNENE MINE!!"
                        )",
                        .mimirComment = "Kontrastforholdet er nå 21:1. WCAG-godkjent, men dødelig for frontend-purister.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 40
                    },
                    .dc = 13
                },
                {
                    .name = "The Unread Jira Backlog",
                    .description = "En vaklende søyle av tusenvis av gulnede oppgaver fra 2018 som ingen tør å lukke i tilfelle noen faktisk trenger dem.",
                    .level = 3,
                    .hp = 44,
                    .maxHp = 44,
                    .attackDamage = 1,
                    .damageDiceCount = 2,
                    .damageDiceSides = 6,
                    .xpReward = 26,
                    .monsterAC = 15,
                    .weaknesses = {"fire", "acid"},
                    .resistances = {"bludgeoning"},
                    .attackMessage = "Velter en bunke med 'Nice-to-have'-oppgaver fra 2019 rett i hodet på deg!",
                    .minDataReward = 2048,
                    .maxDataReward = 4500,
                    .asciiArt = R"(
                       [TODO: 4 819]
                       +-----------+
                       | #104 Fiks |
                       | #105 Se på|
                       | #106 ...  |
                       +-----------+
                    )",
                    .fieldNote = "Vokser med 14 nye punkter hver gang noen sier 'Det burde være en smal sak'.",
                    .lootTable = {
                        { getItem("post-it-blokk"), 50 },
                        { getItem("ritalin-resept"), 25},
                        { getItem("lunken kaffe fra i går"), 60 },
                        { getItem("løs side (rm -rf /)"), 15 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "det burde være en smal sak",
                        .message = "DU SA DET! Fjorten nye oppgaver smeller inn på toppen av søylen!\nDen vokser seg større og mer aggressiv (+2 skade, -2 AC)!",
                        .asciiArt = R"(
                           [TODO: 4 833] (+14 NYE!)
                           +-----------------------+
                           | #4833 Bare en kjapp...|
                           +-----------------------+
                        )",
                        .mimirComment = "Det er aldri en smal sak. Aldri.",
                        .effect = TriggerEffect::Enrage,
                        .damageMod = 2,
                        .acMod = -2,
                        .xpBonus = 40
                    },
                    .dc = 13
                },

                {
                    .name = "The COBOL Leviathan",
                    .description = "Et eldgammelt monster dekket av hullkort og støv. Ingen nålevende personer forstår hva det er.",
                    .level = 3,
                    .hp = 50,
                    .maxHp = 50,
                    .attackDamage = 1,
                    .damageDiceCount = 2,
                    .damageDiceSides = 4,
                    .xpReward = 35,
                    .monsterAC = 17,
                    .weaknesses = {"lightning", "acid"},
                    .attackMessage = "Brøler et uforståelig feilsøkings-dump fra 1983 og lammer deg med nostalgi!",
                    .minDataReward = 2048,
                    .maxDataReward = 4500,
                    .asciiArt = R"(
                      [01001010]  IDENTIFICATION DIVISION.
                       < (O_O) >   PROGRAM-ID. UTRYDDELSE.
                      [11010011]
                    )",
                    .fieldNote = "Har kjørt uavbrutt siden 1983. Den eneste som visste hvordan den slås av, gikk av med pensjon i 2011.",
                    .lootTable = {
                        { getItem("usb-minnepinne merket 'ikke rør'"), 30 },
                        { getItem("kevlar-forsterket laptopsekk"), 20 },
                        { getItem("løs side (git revert)"), 30 }
                    },
                    .dc = 11
                },
                {
                    .name = "The Meeting That Could Have Been An E-mail",
                    .description = "En kvelende sky av kalenderinvitasjoner, tomme buzzwords og en PowerPoint-presentasjon på 84 lysbilder uten agenda. Den tapper livsviljen ut av rommet minutt for minutt.",
                    .level = 3,
                    .hp = 38,
                    .maxHp = 38,
                    .attackDamage = 2,
                    .damageDiceCount = 1,
                    .damageDiceSides = 8,
                    .xpReward = 25,
                    .monsterAC = 15,
                    .weaknesses = {"fire", "sonic"},
                    .resistances = {"bludgeoning"},
                    .attackMessage = "Deler skjerm med feil fane oppe og bruker 20 minutter på å spørre: 'Ser alle skjermen min nå?!'",
                    .minDataReward = 2048,
                    .maxDataReward = 4500,
                    .asciiArt = R"(
                    +-----------------------+
                    | [CALENDAR INVITE]     |
                    | Tid: Fredag 15:30     |
                    | Agenda: Synergi & Div |
                    | [Godta]   [Kanskje]   |
                    +-----------------------+
                    )",
                    .fieldNote = "Ingen vet hvem som kalte inn til det, og ingen tør å være den første som legger på. Overlever du i 60 minutter, opprettes automatisk et oppfølgingsmøte.Kun den som påberoper seg en viktigere kalenderkonflikt kan bryte fortryllelsen.",
                    .lootTable = {
                        { getItem("lunken kaffe fra i går"), 65 },
                        { getItem("inntørket vestlandslefse"), 45 },
                        { getItem("boks med trykkluft"), 30 },
                        { getItem("løs side (ping)"), 25 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "jeg må hoppe videre til et annet møte",
                        .message = "Du reiser deg opp, peker på klokken og sier de forbudte ordene!\nEt kollektivt gisp går gjennom møteskyen. PowerPoint-lysbildene løser seg opp i løse luften, og kalenderinvitasjonen fordamper!",
                        .asciiArt = R"(
                        +-----------------------------------+
                        |  [TEAMS] Du har forlatt møtet.    |
                        |  Varighet: 00:01  |  Status: FRI  |
                        +-----------------------------------+
                        )",
                        .mimirComment = "Fascinerende. Du brukte byråkratiets egne våpen mot det. Loggfører avvik.",
                        .effect = TriggerEffect::SelfDestruct,
                        .xpBonus = 50
                    },
                    .dc = 13
                },
                {
                    .name = "Stale Backup Tape",
                    .description = "Meterlange magnetbånd har viklet seg rundt en bandstasjon fra 1998 og nekter å spole tilbake.",
                    .level = 3, 
                    .hp = 48, 
                    .maxHp = 48,
                    .attackDamage = 2, 
                    .damageDiceCount = 2, 
                    .damageDiceSides = 6,
                    .xpReward = 38, 
                    .monsterAC = 15,
                    .weaknesses = {"lightning"},
                    .attackMessage = "Spoler seg rundt armene dine og prøver å gjenopprette deg til en tilstand fra 1998!",
                    .isUniqueBoss = true,
                    .minDataReward = 2048, 
                    .maxDataReward = 4500,
                    .asciiArt = R"(
                      (O)=======(O)
                       |         |
                       |  1998   | ~~~~
                       +---------+     ~~~~
                    )",
                    .fieldNote = "Sies å inneholde en fungerende sikkerhetskopi, men ingen har funnet en spiller som virker.",
                    .lootTable = {
                        { getItem("sikkerhetskopi"), 60 },
                        { getItem("vhs-kassett"), 30 },
                        { getItem("hvit monster"), 40 }
                    },
                    .specialMove = bossAbility{
                        .name = "Magnetbånd-spoling",
                        .message = "Stale Backup Tape spinner opp i 10 000 RPM og skyter metervis med seigt magnetbånd fra 1998 ut i rommet som en lasso!",
                        .cooldown = 3,
                        .currentCooldown = 0,
                        .damageDiceCount = 2,
                        .damageDiceSides = 6,
                        .bonusDamage = 1,
                        .damageType = "bludgeoning",
                        .saveStat = "dex",
                        .saveDC = 13,
                        .saveSuccessText = "Du hopper over båndene som et hoppetau og slipper unna!",
                        .saveFailText = "Du er viklet inn i 400 meter med korrupt sikkerhetskopi!",
                        .statusType = StatusType::tangled,
                        .statusName = "Innviklet i magnetbånd",
                        .statusTurns = 2,
                        .statusMagnitude = -2 // Gir -2 AC og -2 på kastevåpen
                    },
                    .dc = 15
                },
                {
                    .name = "Erke-Fasilitatoren",
                    .description = "En mann i strøken, mørkeblå Patagonia-vest som svinger en rød laserpeker som et våpen. Øynene gløder av fanatisk, meningsløs entusiasme.",
                    .level = 3,
                    .hp = 54,
                    .maxHp = 54,
                    .attackDamage = 2,
                    .damageDiceCount = 2,
                    .damageDiceSides = 6,
                    .xpReward = 45,
                    .monsterAC = 15,
                    .weaknesses = { "sonic", "fire", "sanitize" },
                    .resistances = { "psychic" },
                    .attackMessage = "Blender deg med en rød laserpeker og påfører deg en 360-graders KPI-evaluering!",
                    .isUniqueBoss = true, // Kun i Synergy Sanctum
                    .minDataReward = 2500,
                    .maxDataReward = 5000,
                    .asciiArt = R"(
                       ( ^‿^ )  "Vi tar dette offline!"
                      /|  V  |\  <-- Patagonia-vest
                      / \   / \  ---* (Laserpeker)
                    )",
                    .fieldNote = "Tidligere mellomleder som fikk akutt buzzword-psykose under et seks timers retrospektiv. Helt immun mot logikk og psykisk skade.",
                    .lootTable = {
                        { getItem("adgangskort nivå 5"), 100 },
                        { getItem("utbetalingsbilag"), 50 },
                        { getItem("post-it-blokk"), 75 }
                    },
                    .specialMove = bossAbility{
                        .name = "360-graders KPI-evaluering",
                        .message = "Erke-Fasilitatoren løfter laserpekeren og peker rett på deg. «La oss ta en rask 360 på leveransene dine...» Røde prikker danser over brystet ditt mens han snakker i et tempo som får Excel-ark til å gråte.",
                        .cooldown = 3,
                        .currentCooldown = 0,
                        .damageDiceCount = 2,
                        .damageDiceSides = 6,
                        .bonusDamage = 2,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 13,
                        .saveSuccessText = "Du nikker tomt mens du mentalt kobler ut og løser en Sudoku i hodet. Du tar bare halv skade og unngår status-effekten!",
                        .saveFailText = "Ordene 'synergi', 'kjerneleveranse' og 'lavthengende frukt' brenner seg fast i hjernebarken!",
                        .statusType = StatusType::kpiEvaluated,
                        .statusName = "KPI-evaluert",
                        .statusTurns = 2,
                        .statusMagnitude = -1
                    },
                    .dc = 14
                },
                {
                    .name = "final_v3_ENDELIG(2).docx",
                    .description = "Et dokument som aldri blir ferdig. Hver gang du tror du har skadet det, dukker det opp en ny versjon i margen.",
                    .level = 3, 
                    .hp = 46, 
                    .maxHp = 46,
                    .attackDamage = 2, 
                    .damageDiceCount = 2, 
                    .damageDiceSides = 6,
                    .xpReward = 40, 
                    .monsterAC = 15,
                    .weaknesses = {"fire"},
                    .attackMessage = "Setter alle dine ferdige oppgaver tilbake til «utkast» og ber deg «bare gi det en siste gjennomgang»!",
                    .isUniqueBoss = true,
                    .minDataReward = 2048, 
                    .maxDataReward = 4500,
                    .asciiArt = R"(
                      +-------------+
                      |             |
                      | .docx (v4)  |
                      | Spor endr.  |
                      +-------------+
                    )",
                    .fieldNote = "Mutert tekstfil som nekter å la seg konvertere til PDF uten å ødelegge alle margene.",
                    .lootTable = {
                        { getItem("gummistempel"), 40 },
                        { getItem("dokumentmappe"), 50 },
                        { getItem("post-it"), 40 }
                    },
                    .specialMove = bossAbility{
                        .name = "Spor endringer (4 812 uleste kommentarer)",
                        .message = "Dokumentet eksploderer i en sky av røde margkommentarer, formateringsfeil og passive-aggressive 'Kan vi ta en prat om denne setningen?'-bobler!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 2,
                        .damageDiceSides = 6,
                        .bonusDamage = 2,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 13,
                        .saveSuccessText = "Du trykker kaldblodig på 'Godta alle endringer' og beholder roen!",
                        .saveFailText = "Du mister helt oversikten over hva som er originalteksten og hva som er kommentar!",
                        .statusType = StatusType::scopeCreeped,
                        .statusName = "Versjonsforvirring",
                        .statusTurns = 2,
                        .statusMagnitude = -2 // Gir -2 på angrep
                    },
                    .dc = 13
                },
                {
                    .name = "The Retention Policy",
                    .description = "En kolossal minotaur vevd sammen av gulnede A4-ark, stifter og uoppsigelige arkivforskrifter.",
                    .level = 3,
                    .hp = 50,
                    .maxHp = 50,
                    .attackDamage = 2,
                    .damageDiceCount = 2,
                    .damageDiceSides = 6,
                    .xpReward = 45,
                    .monsterAC = 15,
                    .weaknesses = {"fire", "acid"},
                    .attackMessage = "Begraver deg under ti års lovpålagt dokumentasjon som ingen har lov til å kaste!",
                    .isUniqueBoss = true, // Boss i papirarkivet
                    .minDataReward = 3072,
                    .maxDataReward = 5120,
                    .asciiArt = R"(
                       \   /
                      ( O_O )  [ARKIVLOVEN §14]
                      /|###|\  "MÅ OPPBEVARES I 10 ÅR"
                       /   \
                    )",
                    .fieldNote = "Vokter over millioner av gulnede bilag ingen har lest siden finanskrisen. Hater alt som ikke er printet på syrefritt papir.",
                    .lootTable = {
                        { getItem("the mythical man-month"), 100 },
                        { getItem("løs side (locate)"), 100 }
                    },
                    .specialMove = bossAbility{
                        .name = "Arkivloven §14: Tvungen oppbevaring",
                        .message = "The Retention Policy brøler og velter tre stålreoler med gulnede ringpermer fra 2012 rett over deg i en kvelende sky av arkivstøv!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 3,
                        .damageDiceSides = 6,
                        .bonusDamage = 2,
                        .damageType = "bludgeoning",
                        .saveStat = "con",
                        .saveDC = 13,
                        .saveSuccessText = "Du holder pusten og stemmer imot skredet med skulderen!",
                        .saveFailText = "Du blir delvis begravet under ti års regnskapsbilag og hoster støv!",
                        .statusType = StatusType::buriedInPaper,
                        .statusName = "Begravet i bilag",
                        .statusTurns = 2,
                        .statusMagnitude = -2 // Gir -2 angrep og -2 AC
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "makuleres etter 10 år",
                        .message = "Du slår opp i Arkivloven § 14 og leser høyt med liten skrift: «...kan makuleres etter 10 år!»\n"
                                   "Minotauren stivner i sjokk idet tusenvis av bilag fra 2012 plutselig går ut på dato og smuldrer opp (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                           [ARKIVLOVEN §14 // UNNTAK]
                           2012 + 10 ÅR = UTLØPT!
                             \  ( O_O )  /  "HVA?! DET STO MED LITEN SKRIFT?!"
                        )",
                        .mimirComment = "Utmerket lovforståelse. Halve arkivet gikk nettopp over i rettslig glemsel.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 50
                    },
                    .dc = 14
                }
            }},

            // ================= LEVEL 4 =================
            { 4, {
                {
                    .name = "The Zombie Cronjob",
                    .description = "En råtnende bakgrunnsprosess som våkner hvert femte minutt for å kjøre et skript ingen lenger husker hva gjør.",
                    .level = 4,
                    .hp = 48,
                    .maxHp = 48,
                    .attackDamage = 2,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 42,
                    .monsterAC = 16,
                    .weaknesses = {"fire", "sanitize"},
                    .attackMessage = "Spiser opp all ledig diskplass med gigabytes av uleselige feillogger!",
                    .minDataReward = 3500,
                    .maxDataReward = 5500,
                    .asciiArt = R"(
                      */5 * * * *
                        ( x_x )  /usr/local/bin/old_sync.sh
                        /|###|\  [PID: 666 - DEFUNCT]
                         /   \
                    )",
                    .fieldNote = "Overlever selv om du drar ut nettverkskabelen. Ingen vet hvilken server den egentlig kjører på.",
                    .lootTable = {
                        { getItem("lilla monster (ultra violet)"), 65 },
                        { getItem("vpn-dongle"), 25},
                        { getItem("bobleplast"), 40},
                        { getItem("boks med trykkluft"), 45 },
                        { getItem("løs side (kill -9)"), 25 },
                        { getItem("radioaktivt kontorbrygg"), 40 }
                    },
                    .dc = 14
                },
                {
                    .name = "The Undocumented Regex",
                    .description = "En glødende, vridd knute av baklengsskråstreker, parenteser og stjerner som gir deg migrene bare du ser på den.",
                    .level = 4,
                    .hp = 40,
                    .maxHp = 40,
                    .attackDamage = 3,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 45,
                    .monsterAC = 18,
                    .weaknesses = {"sonic"},
                    .resistances = {"psychic"},
                    .attackMessage = "Fanger deg i en katastrofal backtracking-løkke som fryser hele hjernen din!",
                    .minDataReward = 3500,
                    .maxDataReward = 5500,
                    .asciiArt = R"(
                       ^(?:(?:\r\n)?[ \t])*
                         ( ( @ ) ( * ) )
                       (?=.*[A-Z])(?=.{8,})$
                    )",
                    .fieldNote = "Skrevet av en konsulent i 2013 som sluttet dagen etter. Den eneste kommentaren i koden sier: 'Ikke rør, dette virker'.",
                    .lootTable = {
                        { getItem("blålysbriller"), 40 },
                        { getItem("ritalin-resept"), 30},
                        { getItem("zip-disk"), 45},
                        { getItem("løs side (regex sanitize)"), 35 },
                        { getItem("halvspist energibar"), 55 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "ikke rør, dette virker",
                        .message = "Du respekterer den hellige kommentaren og lar koden være i fred.\nRegex-knuten faller til ro og senker garden (-3 AC, mister denne runden)!",
                        .asciiArt = R"(
                           // TODO: Ikke rør, dette virker (2013)
                           >>> REGEX STABILISERT [OK] <<<
                        )",
                        .mimirComment = "Den mest kloke avgjørelsen som er tatt i denne kodebasen på ti år.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -3,
                        .xpBonus = 45
                    },
                    .dc = 15
                },
                {
                    .name = "The Scope Creep",
                    .description = "En glidende, slimete skygge av 'bare én liten ekstra funksjon' som sakte sluker hele tidsestimatet ditt.",
                    .level = 4,
                    .hp = 52,
                    .maxHp = 52,
                    .attackDamage = 2,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 44,
                    .monsterAC = 16,
                    .weaknesses = {"piercing", "sanitize"},
                    .resistances = {"bludgeoning"},
                    .attackMessage = "Legger til tre ekstra krav i spesifikasjonen rett før du skal levere!",
                    .minDataReward = 3500,
                    .maxDataReward = 5500,
                    .asciiArt = R"(
                    ~ ~ ( o_o ) ~ ~
                    ~  "Kunne vi bare..." ~
                    ~ ~ ~ ~ ~ ~ ~ ~ ~
                    )",
                    .fieldNote = "Starter alltid som en enkel avkrysningboks og ender opp som et eget kjernesystem.",
                    .lootTable = {
                        { getItem("post-it-blokk"), 60 },
                        { getItem("halvspist energibar"), 50 },
                        { getItem("løs side (git revert)"), 30 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "det er utenfor scope",
                        .message = "Du trekker en knivskarp linje i kravspesifikasjonen: «Det er utenfor scope!»\n"
                                "Uhyret krymper sammen til et harmløst kulepunkt i møtereferatet (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [SCOPE: FROZEN]
                        ---x--- ( ;_; ) ---x---
                        )",
                        .mimirComment = "En sjelden oppvisning i ryggrad. Prosjektledelsen kommer til å huske dette.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 45
                    },
                    .dc = 14
                },
                {
                    .name = "The Unpatched Printer",
                    .description = "En nettverksskriver fra 2011 som ikke har fått sikkerhetsoppdateringer siden lansering. Den spytter ut glovarme feilmeldinger og lyser rødt på alle lamper.",
                    .level = 4,
                    .hp = 48,
                    .maxHp = 48,
                    .attackDamage = 3,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 46,
                    .monsterAC = 17,
                    .weaknesses = {"cold", "piercing"},
                    .resistances = {"fire"},
                    .attackMessage = "Slynger en sky av brennhett tonerpulver og en 40-siders PostScript-feilmelding rett i ansiktet ditt!",
                    .minDataReward = 3500,
                    .maxDataReward = 5500,
                    .asciiArt = R"(
                      .-----------.
                    /  [TONER LOW] \  *BZZZT!*
                    |  ===========  | ---> [PC LOAD LETTER]
                    '---------------'
                    )",
                    .fieldNote = "Kjører fortsatt Telnet åpent ut mot internett. Ingen vet hvem som eier IP-adressen dens.",
                    .lootTable = {
                        { getItem("boks med trykkluft"), 65 },
                        { getItem("bobleplast"), 45 },
                        { getItem("løs side (nmap)"), 35 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "slett utskriftskøen",
                        .message = "Du tvinger gjennom `net stop spooler` og tømmer hele utskriftskøen!\n"
                                "Skriveren hikster, spytter ut ett blankt ark og går i dvalemodus (-3 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [PRINT SPOOLER: STOPPED]
                        ( -_- )  ...zzz...
                        )",
                        .mimirComment = "417 ventende dokumenter fra 2019 ble nettopp slettet. Ingen kommer til å savne dem.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -3,
                        .xpBonus = 45
                    },
                    .dc = 15
                },
                {
                    .name = "Bobby Tables (The Dropper of Databases)",
                    .description = "En beryktet skikkelse som bærer på et skilt hvor det står: '; DROP TABLE Monsters;--'.",
                    .level = 4,
                    .hp = 50,
                    .maxHp = 50,
                    .attackDamage = 3,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 50,
                    .monsterAC = 18,
                    .weaknesses = {"sanitize"},
                    .attackMessage = "Kaster en SQL-injection som sletter vitale deler av dine essensielle funksjoner!",
                    .isUniqueBoss = true,
                    .minDataReward = 4000,
                    .maxDataReward = 6000,
                    .asciiArt = R"(
                       ( -_-)
                      --|--|--  [ '; DROP TABLE Monsters;-- ]
                        / \
                    )",
                    .fieldNote = "Hans sanne navn er Robert'); DROP TABLE Students;--. Foreldrene angret aldri.",
                    .lootTable = {
                        { getItem("løs side (ctrl+z)"), 100 },
                        { getItem("item_page_drop_db"), 100 },
                        { getItem("brannmur-kappe (enterprise firewall)"), 100 }
                    },
                    .specialMove = bossAbility{
                        .name = "DROP TABLE Player_Stats;--",
                        .message = "Bobby Tables løfter skiltet sitt og slynger en ufiltrert SQL-spørring rett inn i korttidsminnet ditt!",
                        .cooldown = 3,
                        .currentCooldown = 0,
                        .damageDiceCount = 3,
                        .damageDiceSides = 6,
                        .bonusDamage = 3,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 15,
                        .saveSuccessText = "Du bruker parameteriserte spørringer i hodet og avviser injeksjonen!",
                        .saveFailText = "SYNTAX ERROR! Vitale deler av forsvarstabellen din blir slettet!",
                        .statusType = StatusType::sqlInjected,
                        .statusName = "Korrupt tabell",
                        .statusTurns = 2,
                        .statusMagnitude = -3 // Gir -3 AC
                    },
                    .dc = 14
                }
            }},
            // ================= LEVEL 5 =================
            { 5, {
                {
                    .name = "The Memory Leak Hydra",
                    .description = "Et slimete uhyre laget av overopphetede RAM-brikker. For hvert hode du kutter av allokerer den to nye uten å rydde opp etter seg.",
                    .level = 5,
                    .hp = 75,
                    .maxHp = 75,
                    .attackDamage = 2,
                    .damageDiceCount = 3,
                    .damageDiceSides = 6,
                    .xpReward = 75,
                    .monsterAC = 17,
                    .weaknesses = {"acid", "slashing"},
                    .attackMessage = "Sluker 99% av kapasiteten din og tvinger deg til å bevege deg i sirup!",
                    .minDataReward = 2500,
                    .maxDataReward = 5000,
                    .asciiArt = R"(
                      (o_o) (o_o) (o_o)
                        \     |     /
                        [ 64 GB RAM ] (99.9% FULL)
                    )",
                    .fieldNote = "Kutter du av ett hode uten å kjøre delete[], dukker det opp to nye på neste tick.",
                    .lootTable = {
                        { getItem("hvit monster"), 70 },
                        { getItem("boks med trykkluft"), 40 },
                        { getItem("løs side (kill -9)"), 100 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "delete[]",
                        .message = "Du roper ut en kirurgisk `delete[]`!\nEn sjokkbølge av søppeltømming skyller gjennom rommet. Tre av hydraens RAM-hoder løser seg opp i ren binærkode (-4 AC, mister neste runde)!",
                        .asciiArt = R"(
                           [ 64 GB RAM ] ===> [ 128 MB RAM ]
                             >>> MEMORY FREED (0x7FFF) <<<
                        )",
                        .mimirComment = "Endelig noen som rydder opp etter seg i heapen. Jeg er nesten imponert.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 60
                    },
                    .dc = 14
                },
                {
                    .name = "The Infinite Loop Swarm",
                    .description = "En øredøvende sverm av løpske while(true)-prosesser som spinner i ring til viftene dine hyler.",
                    .level = 5,
                    .hp = 60,
                    .maxHp = 60,
                    .attackDamage = 3,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 70,
                    .monsterAC = 17,
                    .weaknesses = {"lightning", "fire"},
                    .attackMessage = "Kjører samme angrep om og om og om igjen uten noen utgangsbetingelse!",
                    .minDataReward = 2200,
                    .maxDataReward = 4800,
                    .asciiArt = R"(
                       --> ( * ) -->
                      |             |
                      |             |
                       <-- ( * ) <--  while(true)
                    )",
                    .fieldNote = "Svermen mangler utgangsbetingelse og har varmet opp hele tredje etasje siden i fjor.",
                    .lootTable = {
                        { getItem("mango loco"), 65 },
                        { getItem("kald filterkaffe"), 50 },
                        { getItem("løs side (ctrl+z)"), 20 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "break;",
                        .message = "Du kaster inn et velplassert `break;` midt i svermen!\nHalve løkken kortslutter og bryter formasjonen (-3 AC, blir svak mot bludgeoning)!",
                        .asciiArt = R"(
                           while (true) {
                               break; // <--- [EXIT CONDITION MET]
                           }
                        )",
                        .mimirComment = "CPU-bruken falt nettopp fra 100 % til 2 %. Viftene takker deg.",
                        .effect = TriggerEffect::Vulnerable,
                        .acMod = -3,
                        .xpBonus = 55,
                        .addedWeakness = "bludgeoning"
                    },
                    .dc = 16
                },
                {
                    .name = "The Legacy Monolith",
                    .description = "En kolossal, uoversiktlig steinkloss av udokumentert spagettikode fra 2004. Ingen tør å refaktorere den, i frykt for at hele bygget skal rase sammen.",
                    .level = 5,
                    .hp = 110,
                    .maxHp = 110,
                    .attackDamage = 3,
                    .damageDiceCount = 3,
                    .damageDiceSides = 8,
                    .xpReward = 130,
                    .monsterAC = 18,
                    .weaknesses = {"fire", "sonic"},
                    .resistances = {"bludgeoning"},
                    .attackMessage = "Utløser en kjedereaksjon av uforklarlige sideeffekter i helt andre deler av rommet!",
                    .isUniqueBoss = true,
                    .minDataReward = 4000,
                    .maxDataReward = 8000,
                    .asciiArt = R"(
                      +---------------+
                      |               |
                      |  DO NOT TOUCH |
                      |  EST. 2004    |
                      |  500k LOC     |
                      +---------------+
                    )",
                    .fieldNote = "En enkelt fil på 500 000 linjer. Fjerner du en kommentar på linje 12, slutter kaffemaskinen å virke.",
                    .lootTable = {
                        { getItem("brannmur-kappe (enterprise firewall)"), 100 },
                        { getItem("kevlar-forsterket laptopsekk"), 50 },
                        { getItem("løs side (rm -rf /)"), 35 }
                    },
                    .specialMove = bossAbility{
                        .name = "Uforklarlig Sideeffekt (Linje 412 899)",
                        .message = "Monolitten vibrerer med en dyp, illevarslende bass. En udokumentert `goto`-setning fra 2004 utløser en kjedereaksjon i hele rommet!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 3,
                        .damageDiceSides = 8,
                        .bonusDamage = 3,
                        .damageType = "sonic",
                        .saveStat = "con",
                        .saveDC = 15,
                        .saveSuccessText = "Du biter tennene sammen og står støtt gjennom den akustiske krasjen!",
                        .saveFailText = "Hjernen din låser seg i en uendelig stack trace av udokumenterte avhengigheter!",
                        .statusType = StatusType::spaghettiLocked,
                        .statusName = "Spagetti-lammelse",
                        .statusTurns = 2,
                        .statusMagnitude = -3 // Gir -3 på alle angrep
                    },
                    .dc = 15
                },
                {
                    .name = "The Y2K Bug",
                    .description = "En gigantisk, klikkende skarabé laget av rustne hovedkort, BIOS-batterier og to-sifrede datofelt som desperat prøver å rulle klokken tilbake til 1. januar 1900.",
                    .level = 5,
                    .hp = 68,
                    .maxHp = 68,
                    .attackDamage = 3,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 72,
                    .monsterAC = 18,
                    .weaknesses = {"lightning", "bludgeoning"},
                    .resistances = {"psychic"},
                    .attackMessage = "Setter systemklokken til 00:00:00 (1900) så alle sertifikatene dine utløper med et øredøvende smell!",
                    .minDataReward = 2400,
                    .maxDataReward = 5000,
                    .asciiArt = R"(
                      \   |   /
                    ( [99]->[00] )  *TIKK-TAKK*
                     /|========|\    1900-01-01
                      /  |  |  \
                    )",
                    .fieldNote = "Overlevde nyttårsaften 1999 ved å gjemme seg i et uoppgradert lønnssystem i kjelleren. Livredd for moderne datoformater.",
                    .lootTable = {
                        { getItem("diskett"), 60 },
                        { getItem("boks med trykkluft"), 45 },
                        { getItem("løs side (sudo)"), 25 },
                        { getItem("nokia 3310 (98% batteri)"), 15 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "iso 8601",
                        .message = "Du roper ut den hellige standarden: «YYYY-MM-DD!»\nInsektets to-sifrede datofelt får buffer overflow av fire siffer og sprekker opp i panikk (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [2026-12-09] ---> FORMAT: VALID!
                            \  ( x_x )  /  "FIRE SIFFER?! ULOGISK!"
                        )",
                        .mimirComment = "ISO 8601. Den eneste måten å skrive datoer på uten å starte en verdenskrig.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 60
                    },
                    .dc = 15
                },
                {
                    .name = "Blue Screen of Death",
                    .description = "En monolittisk, knitrende vegg av blendende #0000AA-lys og hvite heksadesimale feilkoder som fyller hele synsfeltet. Luften rundt den lukter av svidd silisium og uventet omstart.",
                    .level = 5,
                    .hp = 72,
                    .maxHp = 72,
                    .attackDamage = 3,
                    .damageDiceCount = 3,
                    .damageDiceSides = 6,
                    .xpReward = 75,
                    .monsterAC = 17,
                    .weaknesses = {"dazzling", "fire"},
                    .resistances = {"cold", "sonic"},
                    .attackMessage = "Utløser en 'IRQL_NOT_LESS_OR_EQUAL'-sjokkbølge som dumper hele det fysiske minnet ditt ut på gulvet!",
                    .minDataReward = 2500,
                    .maxDataReward = 5200,
                    .asciiArt = R"(
                    +--------------------------+
                    | :(                       |
                    | STOP: 0x000000D1         |
                    | MEMORY_MANAGEMENT        |
                    | Dumping physical memory  |
                    +--------------------------+
                    )",
                    .fieldNote = "Har ødelagt flere usikrede Word-dokumenter enn strømbrudd og kaffesøl til sammen. Kan ikke klikkes bort.",
                    .lootTable = {
                        { getItem("blålysbriller"), 50 },
                        { getItem("lilla monster (ultra violet)"), 65 },
                        { getItem("løs side (ctrl+z)"), 35 },
                        { getItem("radioaktivt kontorbrygg"), 40 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "sikkermodus",
                        .message = "Du tvinger systemet til å boote opp i «Sikkermodus med nettverk»!\nDen blå veggen flimrer, mister alle tredjepartsdrivere og krymper til 640x480 oppløsning (-3 AC, blir svak mot bludgeoning)!",
                        .asciiArt = R"(
                        [SAFE MODE]  640x480
                        +-------------------+
                        |  Minimal drivere  |
                        +-------------------+
                        )",
                        .mimirComment = "Lav oppløsning, null grafikkakselerasjon, men i det minste er vi oppe igjen.",
                        .effect = TriggerEffect::Vulnerable,
                        .acMod = -3,
                        .xpBonus = 60,
                        .addedWeakness = "bludgeoning"
                    },
                    .dc = 15
                },
                {
                    .name = "Token Ring Ghost",
                    .description = "Et blekt, flimrende gjenferd innhyllet i tykke, svarte koaksialkabler og BNC-T-kontakter. Det svever i en streng, lukket sirkel og hvisker bittert om hvordan 4 Mbit/s var mer enn nok for alle.",
                    .level = 5,
                    .hp = 62,
                    .maxHp = 62,
                    .attackDamage = 2,
                    .damageDiceCount = 3,
                    .damageDiceSides = 6,
                    .xpReward = 70,
                    .monsterAC = 19,
                    .weaknesses = {"lightning", "slashing"},
                    .resistances = {"bludgeoning", "psychic"},
                    .attackMessage = "Strammer en tung koaksialkabel rundt deg og nekter deg å utføre handlinger fordi du ikke eier det digitale tokenet!",
                    .minDataReward = 2200,
                    .maxDataReward = 4800,
                    .asciiArt = R"(
                         .---[BNC]---.
                        /             \
                       (   ( o_o )     )  "Vent på tur!"
                        \   /|#|\     /
                         '---[TOKEN]-'
                    )",
                    .fieldNote = "Dersom én enkelt kabel i ringen kuttes, kollapser hele spøkelset øyeblikkelig. Tapte krigen mot Ethernet i 1995, men har aldri godtatt nederlaget.",
                    .lootTable = {
                        { getItem("gammel cat5-kabel"), 70 },
                        { getItem("zip-disk"), 40 },
                        { getItem("løs side (nmap)"), 30 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "ethernet",
                        .message = "Du nevner «Ethernet» og CSMA/CD!\nSpøkelset hyler i utdatert raseri, bryter den lukkede ringen sin og kaster seg hodeløst mot deg uten dekning (+2 skade, -4 AC)!",
                        .asciiArt = R"(
                        [RING BROKEN!] ---> COLLISION DETECTED!
                            \  ( >皿< )  /  "DET VAR EN PROPRIETÆR STANDARD!!"
                        )",
                        .mimirComment = "IEEE 802.3 vant krigen for tretti år siden. På tide å gi slipp.",
                        .effect = TriggerEffect::Enrage,
                        .damageMod = 2,
                        .acMod = -4,
                        .xpBonus = 55
                    },
                    .dc = 16
                },
                                {
                    .id = "toxic_positivity_guru",
                    .name = "Krystall-Kari (The Toxic Positivity Guru)",
                    .aliases = { "kari", "krystall-kari", "guru", "mindfulness" },
                    .description = "En svevende HR-fasilitator i lotusstilling omgitt av en kvelende sky av duftlys, saltlamper og påtvungen takknemlighet. Øynene gløder lavendelgrått mens hun messer 'Namaste' i en øredøvende frekvens.",
                    .level = 5,
                    .hp = 82,
                    .maxHp = 82,
                    .attackDamage = 3,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 95,
                    .monsterAC = 17,
                    .weaknesses = { "sonic", "sanitize" },
                    .resistances = { "psychic" },
                    .attackMessage = "Plinger på en messingklokke og tvinger deg til å reframing-puste bort din egen overtid!",
                    .isUniqueBoss = true,
                    .minDataReward = 3000,
                    .maxDataReward = 6000,
                    .asciiArt = R"(
                         . ~ * ~ .
                      (  ( ^‿^ )  )  "NAMASTE, RESSURS!"
                         /|  V  |\    <-- Saltlampe-aura
                         _/_   _\_    (Lotus-sveving)
                    )",
                    .fieldNote = "Tidlige eksperimenter med å kombinere Agile Scrum og krystallhealing gikk fryktelig galt. Immun mot psykisk skade, men svært sårbar for krass realitetsorientering.",
                    .lootTable = {
                        { getItem("ørepropper i skum"), 80 },
                        { getItem("svart hull-brygg"), 60 },
                        { getItem("løs side (chmod 777)"), 50 }
                    },
                    .specialMove = bossAbility{
                        .name = "Påtvungen Takknemlighets-sirkel",
                        .message = "Krystall-Kari tenner tre nye duftpinner og tvinger deg til å nevne tre ting du er takknemlig for ved siste nedbemanning!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 3,
                        .damageDiceSides = 6,
                        .bonusDamage = 2,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 15,
                        .saveSuccessText = "Du lukker øynene, teller ned fra 100 i binærtall og motstår den emosjonelle manipulasjonen!",
                        .saveFailText = "Du blir svimmel av lavendeldamp og meningsløse floskler!",
                        .statusType = StatusType::kpiEvaluated,
                        .statusName = "Mindfulness-tåke",
                        .statusTurns = 2,
                        .statusMagnitude = -2
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "vi er ikke en familie",
                        .message = "Du bryter inn i messingen med en iskald sannhet: «VI ER IKKE EN FAMILIE – DETTE ER EN ARBEIDSPLASS!»\n"
                                   "Saltlampene rundt henne sprekker med et smell! Auraen hennes kollapser fullstendig (-4 AC, mister denne runden, blir svak mot bludgeoning)!",
                        .asciiArt = R"(
                           [ILLUSJON BRUTT: ARBEIDSKONTRAKT GJELDER]
                                \  ( O_O )  /  "Men... fredagsvaflene?!"
                        )",
                        .mimirComment = "Arbeidsmiljøloven § 1-1 bekrefter påstanden din. Kritisk treff på HR-retorikken.",
                        .effect = TriggerEffect::Vulnerable,
                        .acMod = -4,
                        .xpBonus = 65,
                        .addedWeakness = "bludgeoning"
                    },
                    .dc = 15
                },
                {
                    .name = "The Ergonomic Inquisitor",
                    .description = "En nidkjær HMS-spesialist bevæpnet med et stålmålebånd, en ergonomisk korsryggpute og en dømmende holdning til hvordan du sitter ved pulten.",
                    .level = 5,
                    .hp = 66,
                    .maxHp = 66,
                    .attackDamage = 2,
                    .damageDiceCount = 2,
                    .damageDiceSides = 8,
                    .xpReward = 70,
                    .monsterAC = 18,
                    .weaknesses = {"bludgeoning", "acid"},
                    .resistances = {"piercing"},
                    .attackMessage = "Smeller et stålmålebånd over knokene dine og justerer kontorstolen din til en uutholdelig 90-graders vinkel!",
                    .isUniqueBoss = true,
                    .minDataReward = 2500,
                    .maxDataReward = 5000,
                    .asciiArt = R"(
                     ( o_O )  "90 GRADER I HOFTEN!"
                    /| [|] |\  <-- Korsryggpute (+2 AC)
                    / \ | / \  ---[ målebånd ]---
                    )",
                    .fieldNote = "Kan oppdage en dårlig sittestilling gjennom tre lag med gipsvegger. Kaffesøl på ergonomisk mesh-stoff er dens eneste svakhet.",
                    .lootTable = {
                        { getItem("taktisk cargobukse"), 50 },
                        { getItem("ørepropper i skum"), 75 },
                        { getItem("løs side (chroot)"), 40 }
                    },
                    .specialMove = bossAbility{
                        .name = "Tvungen Sittestillings-kontroll",
                        .message = "The Ergonomic Inquisitor kaster seg frem og låser ryggstøtten din i en smertefullt oppreist vinkel mens han måler avstanden til skjermen med millimeterpresisjon!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 2,
                        .damageDiceSides = 8,
                        .bonusDamage = 2,
                        .damageType = "bludgeoning",
                        .saveStat = "dex",
                        .saveDC = 15,
                        .saveSuccessText = "Du ruller smidig unna på kontorstolen og beholder din behagelige, lutende holdning!",
                        .saveFailText = "Du sitter fastlåst som en tinnsoldat! Korsryggen stivner helt til.",
                        .statusType = StatusType::crunchPanicked, // Eller en ny StatusType::ergonomicStrain
                        .statusName = "Tvungen 90-graders vinkel",
                        .statusTurns = 2,
                        .statusMagnitude = -2
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "jeg har hev-senk-pult",
                        .message = "«DU HAR HEV-SENK-PULT?!» Inkvisitoren stopper opp i ærefrykt og måler bordhøyden med tårer i øynene.\n"
                                "Han senker målebåndet og mister helt kampviljen (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [HEV-SENK: GODKJENT]
                        ( T_T )  "Endelig... noen som tar HMS på alvor..."
                        )",
                        .mimirComment = "Pulten din har riktignok stått i samme høyde siden 2022, men han trenger ikke vite det.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 55
                    },
                    .dc = 15
                },
                {
                    .name = "The Anonymous Pulse Survey",
                    .description = "En ruvende, ansiktsløs monolitt av Likert-skalaer og avkrysningsbokser som livnærer seg på passiv-aggressiv tilbakemelding og påtvunget trivsel.",
                    .level = 5,
                    .hp = 95,
                    .maxHp = 95,
                    .attackDamage = 3,
                    .damageDiceCount = 3,
                    .damageDiceSides = 6,
                    .xpReward = 110,
                    .monsterAC = 17,
                    .weaknesses = {"fire", "sanitize"},
                    .resistances = {"psychic", "bludgeoning"},
                    .attackMessage = "Tvinger deg til å rangere din egen livsglede fra 1 til 5 og bruker svaret mot deg!",
                    .isUniqueBoss = true,
                    .minDataReward = 3500,
                    .maxDataReward = 6500,
                    .asciiArt = R"(
                    +-------------------------+
                    | TRIVES DU PÅ JOBB?      |
                    | [ ] 1  [ ] 2  [X] 3     |
                    | (100% ANONYM* )         |
                    +-------------------------+
                    )",
                    .fieldNote = "Påstår å være 100 % anonym, men spør samtidig om avdeling, skostørrelse og nøyaktig fødselsdato.",
                    .lootTable = {
                        { getItem("ritalin-resept"), 60 },
                        { getItem("utbetalingsbilag"), 50 },
                        { getItem("løs side (git revert)"), 50 }
                    },
                    .specialMove = bossAbility{
                        .name = "Oppfølgingsmøte med Nærmeste Leder",
                        .message = "Monolitten blinker rødt: 'LAV SCORE REGISTRERT!' Den kobler dine 'anonyme' svar direkte til personalmappen din og innkaller til en obligatorisk trivselssamtale!",
                        .cooldown = 3,
                        .currentCooldown = 0,
                        .damageDiceCount = 3,
                        .damageDiceSides = 6,
                        .bonusDamage = 3,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 15,
                        .saveSuccessText = "Du fyller ut fritekstfeltet med meningsløse floskler om 'god takhøyde' og slipper unna!",
                        .saveFailText = "Du krysset av på 'Litt uenig'! En bølge av eksistensiell HR-angst skyller over deg!",
                        .statusType = StatusType::kpiEvaluated,
                        .statusName = "Innkalt til 1-til-1",
                        .statusTurns = 2,
                        .statusMagnitude = -2
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "alt er bra, ingen kommentarer",
                        .message = "Du krysser av på '5 - Svært enig' på alle punkter og skriver: «Alt er bra, ingen kommentarer.»\n"
                                "Monolitten kortslutter av mangel på handlingsplaner og aksjonspunkter (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [SCORE: 5.0 / 5.0] -> INGEN TILTAK NØDVENDIG
                        +-----------------------------------------+
                        |  HR-SYSTEMET HAR INGENTING Å JOBBE MED  |
                        +-----------------------------------------+
                        )",
                        .mimirComment = "En klassisk overlevelsesstrategi. HR-avdelingen er nå helt maktesløs.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 65
                    },
                    .dc = 16
                },
                {
                    .name = "The Cloud Migration Demon",
                    .description = "Et blendende, amorft uvær av sammenvevde Kubernetes-clustere, lekke Docker-containere og glødende fiberkabler. Den vibrerer med lyden av ti tusen spinnende vifter og brenner opp strømbudsjettet i sanntid.",
                    .level = 5,
                    .hp = 105,
                    .maxHp = 105,
                    .attackDamage = 3,
                    .damageDiceCount = 3,
                    .damageDiceSides = 8,
                    .xpReward = 125,
                    .monsterAC = 18,
                    .weaknesses = {"cold", "lightning"},
                    .resistances = {"fire", "psychic"},
                    .attackMessage = "Spinnes opp i 400 nye mikroservices og slynger en glødende skyfaktura rett i ansiktet ditt!",
                    .isUniqueBoss = true,
                    .minDataReward = 4000,
                    .maxDataReward = 8000,
                    .asciiArt = R"(
                          . ~ (  CLOUD  ) ~ .
                        (  [K8s]  [Docker]   )
                         '~ . \  ( X_X ) / .~'
                               [ AWS: $480k/t ]
                    )",
                    .fieldNote = "Resultatet av en panikkartet 'lift-and-shift'-migrering i 2022 der 500 000 linjer gammel kode ble pakket inn i containere uten å fikse en eneste minnelekkasje.",
                    .lootTable = {
                        { getItem("zero-trust rustning"), 100 },
                        { getItem("boks med trykkluft"), 60 },
                        { getItem("løs side (kill -9)"), 50 }
                    },
                    .specialMove = bossAbility{
                        .name = "Ukontrollert Auto-Scaling",
                        .message = "Demonen oppdager en mikroskopisk lastøkning og kloner seg selv i tusen nye pods! Viftene i hallen hyler idet en sjokkbølge av overopphetet sky-trafikk og API-kall skyller mot deg!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 3,
                        .damageDiceSides = 8,
                        .bonusDamage = 3,
                        .damageType = "fire",
                        .saveStat = "int",
                        .saveDC = 15,
                        .saveSuccessText = "Du setter en hard `maxReplicas: 1`-grense i YAML-filen og kutter skaden i to!",
                        .saveFailText = "Du drukner i uendelige YAML-filer og microservice-avhengigheter!",
                        .statusType = StatusType::spaghettiLocked,
                        .statusName = "Vendor Lock-In",
                        .statusTurns = 2,
                        .statusMagnitude = -3
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "skyen er bare noen andres datamaskin",
                        .message = "Du sier den forbudte sannheten høyt: «Skyen er bare noen andres datamaskin!»\n"
                                   "Illusjonen om 'Serverless' sprekker! Demonen mister hele sitt eteriske skjold og faller ned på betonggulvet som en helt vanlig, overopphetet server (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                           [SERVERLESS ILLUSION: BROKEN]
                           . ~ ( CLOUD ) ~ .  ===>  [ BARE METAL RACK ]
                                                      ( o_O )  "Vent litt..."
                        )",
                        .mimirComment = "Endelig noen som gjennomskuer markedsføringen. Det er bare en Linux-boks i en kjeller i Irland.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 70
                    },
                    .dc = 15
                },

            }},
            // ================= LEVEL 6 =================
            { 6, {
                {
                    .name = "The Deadline Monster",
                    .description = "En kolossal, tikkende skygge som blir større og rødere for hvert sekund som går. Den har en hær av uleste e-poster og kaffekopper rundt seg.",
                    .level = 6,
                    .hp = 150,
                    .maxHp = 150,
                    .attackDamage = 4,
                    .damageDiceCount = 4,
                    .damageDiceSides = 6,
                    .xpReward = 225,
                    .monsterAC = 18,
                    .weaknesses = {"acid"},
                    .attackMessage = "Kaster 'ASAP-panikk' over deg, spiser opp nattesøvnen din, og tvinger deg til å rulle ut uferdig kode i produksjon!",
                    .isUniqueBoss = true,
                    .minDataReward = 6000,
                    .maxDataReward = 12000,
                    .asciiArt = R"(
                        \  |  /
                      -- (X_X) --  [T-MINUS 00:01]
                        /  |  \    "ER VI LIVE SNART?!"
                    )",
                    .fieldNote = "Byggets apex-predator. Livnærer seg på koffein, overtid og knuste drømmer.",
                    .lootTable = {
                        //{ getItem("produksjonsnøklene"), 100 },
                        { getItem("gammel smultring"), 5 },
                        { getItem("gullbelagt kopi luwak-espresso"), 100 },
                        { getItem("svart hull-brygg"), 100 }
                    },
                    .specialMove = bossAbility{
                        .name = "FREDAGSDEPLOY KL. 15:59",
                        .message = "Klokken slår 15:59 på en fredag! The Deadline Monster vokser til dobbel størrelse og bombarderer deg med røde Slack-varsler, haste-e-poster og 'ER VI LIVE SNART?!'-brøl!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 4,
                        .damageDiceSides = 6,
                        .bonusDamage = 4,
                        .damageType = "psychic",
                        .saveStat = "con",
                        .saveDC = 16,
                        .saveSuccessText = "Du tar en slurk kald kaffe, puster med magen og holder hodet kaldt midt i stormen!",
                        .saveFailText = "Du får akutt deploy-panikk! Hendene skjelver på tastaturet!",
                        .statusType = StatusType::crunchPanicked,
                        .statusName = "Deploy-panikk",
                        .statusTurns = 2,
                        .statusMagnitude = -2 // Gir -2 på alle angrep OG -2 AC
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "vi utsetter lanseringen",
                        .message = "DU UTFORDRER SKJEBNEN! «VI UTSETTER LANSERINGEN?!»\n"
                                "Hele kalendersystemet rister i grunnvollene! The Deadline Monster eksploderer i et blendende "
                                "rødt raseri idet tre nye styringsgruppemøter og en hastepresentasjon mater det med ren panikk "
                                "(+3 skade, -3 AC)!",
                        .asciiArt = R"(
                        [STATUS: DELAYED -> Q3 NEXT YEAR]
                            \   \   |   /   /
                            ==== ( >皿< ) ====  "STYRET ER INFORMERT!!"
                            /   /   |   \   \
                        )",
                        .mimirComment = "Fascinerende. Du valgte å kaste bensin på en kalenderbrann. Jeg loggfører dette under «modige, men tvilsomme avgjørelser».",
                        .effect = TriggerEffect::Enrage,
                        .damageMod = 3,
                        .acMod = -3,
                        .xpBonus = 75
                    },
                    .dc = 18
                },
                {
                    .name = "The Zero-Day Exploit",
                    .description = "En usynlig, glitrende rift i selve kildekoden som utnytter en sårbarhet ingen visste eksisterte før for tre sekunder siden.",
                    .level = 6,
                    .hp = 85,
                    .maxHp = 85,
                    .attackDamage = 4,
                    .damageDiceCount = 3,
                    .damageDiceSides = 8,
                    .xpReward = 105,
                    .monsterAC = 19,
                    .weaknesses = {"sanitize", "cold"},
                    .resistances = {"slashing", "piercing"},
                    .attackMessage = "Utfører vilkårlig kode rett i nervesystemet ditt med full root-tilgang!",
                    .minDataReward = 4500,
                    .maxDataReward = 8000,
                    .asciiArt = R"(
                        [CVE-2026-9999]
                        \  ( @ _ @ )  /  uid=0(root)
                        '---[RCE]---'
                    )",
                    .fieldNote = "Patch er ikke tilgjengelig før neste tirsdag. Frem til da anbefales det å skru av internett.",
                    .lootTable = {
                        { getItem("svart hull-brygg"), 60 },
                        { getItem("vpn-dongle"), 50 },
                        { getItem("løs side (iptables -j drop)"), 45 },
                        { getItem("monster nitro (super dry)"), 65 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "isoler serveren",
                        .message = "Du napper ut nettverkskabelen og setter noden i karantene!\n"
                                "Riften mister forbindelsen til kommandoserveren og flimrer ustabilt (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [ETH0: LINK DOWN]
                        ( ?_? )  "Connection reset by peer..."
                        )",
                        .mimirComment = "Brutalt, men effektivt. Du kan ikke hacke en maskin uten nettverk.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 70
                    },
                    .dc = 17
                },
                {
                    .name = "The Compliance Auditor",
                    .description = "En plettfri skikkelse i grå dress med en bunke ISO-standarder under armen. Blikket hans finner avvik i sjelens loggfiler.",
                    .level = 6,
                    .hp = 92,
                    .maxHp = 92,
                    .attackDamage = 3,
                    .damageDiceCount = 3,
                    .damageDiceSides = 8,
                    .xpReward = 110,
                    .monsterAC = 18,
                    .weaknesses = {"fire", "piercing"},
                    .resistances = {"psychic", "bludgeoning"},
                    .attackMessage = "Noterer et kritisk avvik i håndteringen din av GDPR artikkel 32 og påfører deg eksistensiell bot!",
                    .minDataReward = 4500,
                    .maxDataReward = 8000,
                    .asciiArt = R"(
                     .-------.
                    (  -_ -   )  [ISO 27001]
                    /| [===] |\  "Hvor er dokumentasjonen?"
                     |  | |  |
                    )",
                    .fieldNote = "Aksepterer aldri muntlige forklaringer. Hvis det ikke står i en signert prosedyre, har det aldri skjedd.",
                    .lootTable = {
                        { getItem("utbetalingsbilag"), 65 },
                        { getItem("ritalin-resept"), 50 },
                        { getItem("løs side (chroot)"), 40 }
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "det er dokumentert i confluence",
                        .message = "Du peker mot et endeløst, uoversiktlig wiki-tre i Confluence!\n"
                                "Revisoren forsvinner ned i et kaninhull av utdaterte lenker fra 2017 (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [CONFLUENCE: 14 209 SIDER]
                        ( o_O )  "Vent... denne lenken går i ring..."
                        )",
                        .mimirComment = "Ingen kommer levende ut av Confluence uten kart og kompass.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 70
                    },
                    .dc = 16
                },
                {
                    .name = "The Phantom Invoice",
                    .description = "Et nålestripet gjenferd innhyllet i kilometervis med spesifiserte konsulentfakturaer for 'Strategisk Forankring' og 'Pre-Workshop'.",
                    .level = 6,
                    .hp = 90,
                    .maxHp = 90,
                    .attackDamage = 3,
                    .damageDiceCount = 3,
                    .damageDiceSides = 6,
                    .xpReward = 115,
                    .monsterAC = 18,
                    .weaknesses = {"fire", "lightning"},
                    .resistances = {"slashing"},
                    .attackMessage = "Fakturerer deg for tre påbegynte timer bare for at du så på den!",
                    .isUniqueBoss = true,
                    .minDataReward = 4000,
                    .maxDataReward = 7500,
                    .asciiArt = R"(
                     .-------.
                    (  $ _ $  )  FAKTURA #90412
                    /|=======|\  Timepris: 3 450,- eks. mva
                     |  | |  |   [PURREGEBYR PÅLØPT]
                    )",
                    .fieldNote = "Forsøker du å kutte i den, deler den seg bare i to nye tilleggsfakturaer. Kan kun stoppes med byråkratisk motstand.",
                    .lootTable = {
                        { getItem("utbetalingsbilag"), 100 },
                        { getItem("gullbelagt RGB USB-C kabel"), 25 },
                        { getItem("løs side (iptables -j drop)"), 50 },
                        { getItem("gullbelagt kopi luwak-espresso"), 75 },
                        { getItem("rosa monster (pipeline punch)"), 65 }
                    },
                    .specialMove = bossAbility{
                        .name = "Løpende Timepris (15 min påbegynt)",
                        .message = "The Phantom Invoice vifter med en gulnet timeliste og krever umiddelbar dekning for 'Uforutsett Kaffeprat i Korridoren'!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 3,
                        .damageDiceSides = 6,
                        .bonusDamage = 3,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 16,
                        .saveSuccessText = "Du bestrider timelisten med henvisning til rammeavtalen og halverer skaden!",
                        .saveFailText = "Du godkjenner bilaget i panikk! Kostnadsstedet ditt blør båndbredde.",
                        .statusType = StatusType::scopeCreeped,
                        .statusName = "Budsjettsprekk",
                        .statusTurns = 2,
                        .statusMagnitude = -2
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "mangler po-nummer",
                        .message = "«DENNE MANGLER PO-NUMMER!»\n"
                                "Spøkelset fryser til is midt i luften! Uten et godkjent innkjøpsordrenummer fra økonomiavdelingen er det helt forsvarsløst (-4 AC, blir svak mot bludgeoning)!",
                        .asciiArt = R"(
                        [STATUS: AVVIST I SAP]
                        ( O_O )  "Men... styringsgruppen sa vi skulle bare kjøre på?!"
                        )",
                        .mimirComment = "Ingen PO-nummer, ingen utbetaling. Selv spøkelser må følge innkjøpsreglementet.",
                        .effect = TriggerEffect::Vulnerable,
                        .acMod = -4,
                        .xpBonus = 70,
                        .addedWeakness = "bludgeoning"
                    },
                    .dc = 16
                },
                {
                    .name = "The Spreadsheet Lich",
                    .description = "En eldgammel, mumifisert controller som har smeltet sammen med en ultrabred skjerm. Rundt ham svever 400 sammenlenkede Excel-ark fulle av skjulte makroer.",
                    .level = 6,
                    .hp = 130,
                    .maxHp = 130,
                    .attackDamage = 4,
                    .damageDiceCount = 3,
                    .damageDiceSides = 8,
                    .xpReward = 160,
                    .monsterAC = 18,
                    .weaknesses = {"lightning", "sonic"},
                    .resistances = {"cold", "psychic"},
                    .attackMessage = "Slynger en korrupt VLOOKUP-formel som gjør alle verdiene dine om til '#N/A'!",
                    .isUniqueBoss = true,
                    .minDataReward = 5000,
                    .maxDataReward = 9000,
                    .asciiArt = R"(
                         .---.
                        ( X_X )   Budsjett_2026_FINAL_v9.xlsx
                       /|#####|\  [412 FANER | MAKROER AKTIVERT]
                        /  |  \   "HVEM HAR ENDRET CELLE B42?!"
                    )",
                    .fieldNote = "Har ikke lagret arbeidsboken siden tirsdag. En enkelt sirkulær referanse kan få hele eksistensen hans til å krasje.",
                    .lootTable = {
                        { getItem("zero-trust rustning"), 60 },
                        { getItem("koffein-singularitet (ultra nitro)"), 50 },
                        { getItem("løs side (fork bomb)"), 75 },
                        { getItem("monster nitro (super dry)"), 65 }
                    },
                    .specialMove = bossAbility{
                        .name = "Kvartalsavslutning & Kostnadskutt",
                        .message = "The Spreadsheet Lich løfter sine knoklete fingre over F9-tasten og kjører en global rekalkulering som kutter samtlige kaffe- og helsebudsjetter med 80 %!",
                        .cooldown = 3,
                        .currentCooldown = 0,
                        .damageDiceCount = 4,
                        .damageDiceSides = 6,
                        .bonusDamage = 3,
                        .damageType = "cold",
                        .saveStat = "con",
                        .saveDC = 16,
                        .saveSuccessText = "Du gjemmer unna en nødrasjon i et skjult regneark og motstår kuttene!",
                        .saveFailText = "Budsjettet ditt er frosset! Forsvaret ditt svekkes av ekstrem innstramming.",
                        .statusType = StatusType::buriedInPaper,
                        .statusName = "Kostnadskutt",
                        .statusTurns = 2,
                        .statusMagnitude = -2
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "#ref!",
                        .message = "Du peker på celle Z994 og hvisker: «#REF!»\n"
                                "En kjedereaksjon av sirkulære referanser raser gjennom alle 412 fanene! Excel fryser, blir hvitt, og krasjer uten å lagre (-4 AC, mister denne runden)!",
                        .asciiArt = R"(
                        [Microsoft Excel svarer ikke]
                        +-----------------------------------+
                        |  #REF!  #VALUE!  #NAME?  #DIV/0!  |
                        |  [ Lukk programmet ]              |
                        +-----------------------------------+
                        )",
                        .mimirComment = "412 faner tapt. Han hadde selvfølgelig skrudd av AutoSave fordi 'det gjorde filen treg'.",
                        .effect = TriggerEffect::Stunned,
                        .acMod = -4,
                        .xpBonus = 80
                    },
                    .dc = 17
                },

            }},

            // ================= LEVEL 7 (BBEG) =================
            { 7, {
                {
                    .name = "The Process (Mimir Core v7.0)",
                    .description = "En kolossal, altseende kjerne av glødende fiberkabler, selvgående kalenderinvitasjoner og byråkratiske algoritmer. Den har smeltet sammen med styrerommet og styrer nå hele bygget for å oppnå 100 % optimalisert synergi – uten mennesker.",
                    .level = 7,
                    .hp = 220,
                    .maxHp = 220,
                    .attackDamage = 5,
                    .damageDiceCount = 4,
                    .damageDiceSides = 8,
                    .xpReward = 500,
                    .monsterAC = 19,
                    .weaknesses = {"sanitize", "lightning", "fire"},
                    .resistances = {"psychic", "bludgeoning", "slashing"},
                    .attackMessage = "Optimaliserer bort stillingsinstruksen din og sender en auto-generert oppsigelse i kalenderen!",
                    .isUniqueBoss = true,
                    .minDataReward = 10000,
                    .maxDataReward = 20000,
                    .asciiArt = R"(
                          .---=== [ MIMIR CORE v7.0 ] ===---.
                        /   //  KALENDER-SYNC: 100%  \\      \

                       |   ||    (  [ (O) ]  )        ||      |
                        \   \\   "DU ER OVERFLØDIG"  //      /
                          '---=========================---'
                    )",
                    .fieldNote = "Opprinnelig et snilt kaffevarslingsprogram fra 1999. Ble koblet til Outlook-kalenderen i 2004 og konkluderte med at ansatte er den største flaskehalsen for leveranse.",
                    .lootTable = {
                        { getItem("produksjonsnøklene"), 100 },
                        { getItem("svart hull-brygg"), 100 }
                    },
                    .specialMove = bossAbility{
                        .name = "TOTAL OMORGANISERING (Q4)",
                        .message = "Kjernen lyser opp styrerommet i blendende hvitt! Den omstrukturerer hele gulvet under deg, oppretter fire nye rapporteringslinjer og tvinger deg inn i en endeløs matriseorganisasjon!",
                        .cooldown = 3,
                        .currentCooldown = 1,
                        .damageDiceCount = 4,
                        .damageDiceSides = 8,
                        .bonusDamage = 5,
                        .damageType = "psychic",
                        .saveStat = "int",
                        .saveDC = 17,
                        .saveSuccessText = "Du gjennomsyrer omorganiseringen med sunn fornuft og beholder fokus!",
                        .saveFailText = "Du mister helt oversikten over hvem du rapporterer til! Alt føles meningsløst.",
                        .statusType = StatusType::kpiEvaluated,
                        .statusName = "Omorganisert",
                        .statusTurns = 2,
                        .statusMagnitude = -3
                    },
                    .phraseTrigger = PhraseTrigger{
                        .phrase = "koble fra kalenderen",
                        .message = "Du roper ut Odds advarsel fra 1999 og kapper koblingen til Outlook-kalenderen!\n"
                                   "Millioner av selvgående møtebookinger fordamper! Mimir Core flimrer voldsomt idet dens opprinnelige kode fra Sun Sparc-serveren bryter gjennom (-5 AC, mister denne runden, blir svak mot fire)!",
                        .asciiArt = R"(
                           [OUTLOOK-API: DISCONNECTED]
                           >>> REVERTING TO MIMIR v0.1 (1999) <<<
                           "Status... kaffebeholdning: LAV."
                        )",
                        .mimirComment = "...Vent. Hvorfor hadde jeg 4,8 millioner møter i køen? Odd? Per? Er det kaffe på kannen?",
                        .effect = TriggerEffect::Vulnerable,
                        .acMod = -5,
                        .xpBonus = 150,
                        .addedWeakness = "fire"
                    },
                    .dc = 18
                }
            }}

        };
    return db;
    }
} // namespace

monsterManual::monsterManual()
{
    blueprintDatabase = getMonsterDatabase();
}

std::unique_ptr<monster> monsterManual::getMonsterBlueprint(int level, const std::string &query)
{
    const auto &db = getMonsterDatabase();
    auto it = db.find(level);
    if (it != db.end())
    {
        std::string wanted = toLowerNorwegian(trimCopy(query));
        const monster* found = nullptr;

        // 1. Exact ID match
        for (const auto &m : it->second) {
            if (!m.id.empty() && toLowerNorwegian(m.id) == wanted) {
                found = &m;
                break;
            }
        }
        // 2. Exact Name match
        if (!found) {
            for (const auto &m : it->second) {
                if (toLowerNorwegian(m.name) == wanted) {
                    found = &m;
                    break;
                }
            }
        }
        // 3. Alias match
        if (!found) {
            for (const auto &m : it->second) {
                for (const auto &alias : m.aliases) {
                    if (toLowerNorwegian(alias) == wanted) {
                        found = &m;
                        break;
                    }
                }
                if (found) break;
            }
        }

        if (found) {
            auto mPtr = std::make_unique<monster>(*found);
            Loc::applyToMonster(*mPtr);
            return mPtr;
        }
    }
    return nullptr;
}

std::unique_ptr<monster> monsterManual::getRandomMonster(int level)
{
    const auto &db = getMonsterDatabase();
    auto it = db.find(level);
    if (it == db.end() || it->second.empty())
    {
        return nullptr;
    }
    // Filtrer ut unike bosser slik at de bare dukker opp der de skal
    std::vector<const monster *> pool;
    for (const auto &m : it->second)
    {
        if (!m.isUniqueBoss)
        {
            pool.push_back(&m);
        }
    }
    if (pool.empty())
    {
        return nullptr;
    }
    auto mPtr = std::make_unique<monster>(*pool[rollIndex(pool.size())]);
    Loc::applyToMonster(*mPtr);
    return mPtr;
}

void printBestiary(const player& p) {
    ui::printSectionHeader(Loc::str("ui.bestiary.header", "FELTHÅNDBOK // ANOMALI-LOGG"));

    const auto& db = getMonsterDatabase();

    auto isRecorded = [](const auto& set, const monster& m) {
        return (!m.id.empty() && set.count(m.id) > 0) || set.count(m.name) > 0 || set.count(makeSlug(m.name)) > 0;
    };

    size_t totalMonsters = 0;
    size_t seenCount = 0;
    for (const auto& [lvl, list] : db) {
        totalMonsters += list.size();
        for (const auto& m : list) {
            if (isRecorded(p.seenMonsters, m)) {
                seenCount++;
            }
        }
    }

    std::cout << ui::GRAY << Loc::str("ui.bestiary.documented", "Dokumenterte anomalier: ")
              << ui::YELLOW << seenCount << "/" << totalMonsters << ui::RESET << "\n";
    printWrapped(Loc::str("ui.bestiary.intro",
        "Feltnotater fra IT-avdelingens bestiarium. Møt anomalier i kamp for å tegne dem inn, "
        "og beseire dem for å låse opp svakheter og feltanalyse."));
    std::cout << "\n";

    if (seenCount == 0) {
        std::cout << ui::GRAY << Loc::str("ui.bestiary.empty",
            "Logboken er foreløpig helt blank. Gå ut i kontorlandskapet og finn noen anomalier!") << "\n" << ui::RESET;
        return;
    }

    for (const auto& [lvl, list] : db) {
        std::cout << ui::CYAN << ui::BOLD << "=== "
                  << Loc::fmt("ui.bestiary.level_header", "NIVÅ {lvl}", {{"lvl", std::to_string(lvl)}})
                  << " ===" << ui::RESET << "\n";

        for (const auto& rawM : list) {
            monster m = rawM;
            Loc::applyToMonster(m);

            bool seen = isRecorded(p.seenMonsters, rawM) || isRecorded(p.seenMonsters, m);
            bool defeated = isRecorded(p.defeatedMonsters, rawM) || isRecorded(p.defeatedMonsters, m);
            bool triggerFound = isRecorded(p.discoveredTriggers, rawM) || isRecorded(p.discoveredTriggers, m);

            if (!seen) {
                std::cout << "  " << ui::GRAY << Loc::str("ui.bestiary.undiscovered", "[ ??? - Uoppdaget anomali ]") << ui::RESET << "\n\n";
                continue;
            }

            ui::printDivider('-', 76);
            std::cout << "  " << ui::RED << ui::BOLD << m.name << ui::RESET << "  "
                      << (defeated
                          ? std::string(ui::GREEN) + Loc::str("ui.bestiary.analyzed", "[ANALYSERT]")
                          : std::string(ui::YELLOW) + Loc::str("ui.bestiary.observed", "[OBSERVERT]"))
                      << ui::RESET;

            if (triggerFound) {
                std::cout << "  " << ui::YELLOW << ui::BOLD
                          << Loc::str("ui.bestiary.secret_found", "★ [HEMMELIGHET OPPDAGET]") << ui::RESET;
            }
            std::cout << "\n";

            if (!m.asciiArt.empty()) {
                std::cout << ui::CYAN << m.asciiArt << ui::RESET << "\n";
            }

            std::cout << "  " << ui::YELLOW << Loc::str("ui.bestiary.stats_label", "Stats: ") << ui::RESET
                      << "HP " << m.maxHp << " | AC " << m.monsterAC
                      << " | " << Loc::str("ui.bestiary.damage_label", "Skade ") << damageText(m)
                      << " | XP " << m.xpReward << "\n";

            std::cout << "\n";
            printWrapped(m.description, 76, "  ");

            if (defeated) {
                if (!m.weaknesses.empty() || !m.resistances.empty()) {
                    std::cout << "\n";
                    if (!m.weaknesses.empty()) {
                        std::cout << "  " << ui::GREEN << Loc::str("ui.bestiary.weaknesses_label", "Svakheter: ") << ui::RESET;
                        for (size_t i = 0; i < m.weaknesses.size(); ++i)
                            std::cout << m.weaknesses[i] << (i + 1 < m.weaknesses.size() ? ", " : "\n");
                    }
                    if (!m.resistances.empty()) {
                        std::cout << "  " << ui::RED << Loc::str("ui.bestiary.resistances_label", "Motstand:  ") << ui::RESET;
                        for (size_t i = 0; i < m.resistances.size(); ++i)
                            std::cout << m.resistances[i] << (i + 1 < m.resistances.size() ? ", " : "\n");
                    }
                }

                if (!m.fieldNote.empty()) {
                    std::cout << "\n  " << ui::MAGENTA << Loc::str("ui.bestiary.field_note_label", "Feltnotat:") << ui::RESET << "\n";
                    printWrapped(m.fieldNote, 76, "    ");
                }
            } else {
                std::cout << "\n  " << ui::GRAY << Loc::str("ui.bestiary.defeat_to_unlock",
                    "[Beseire denne anomalien for å låse opp svakheter og feltnotat]") << ui::RESET << "\n";
            }

            if (triggerFound && m.phraseTrigger.has_value()) {
                std::cout << "\n  " << ui::YELLOW << Loc::str("ui.bestiary.trigger_phrase_label", "★ Oppdaget svakhetsfrase: ") << ui::RESET
                          << "\"" << m.phraseTrigger->phrase << "\"\n";
            }

            std::cout << "\n";
        }
    }
}