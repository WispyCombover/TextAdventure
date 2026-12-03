#include "NPC.h"
#include "Item.h"
#include "Utils.h"

// ====== POST-PER ======

std::unique_ptr<NPC> createMailroomClerk(const player& p) {
    auto per = std::make_unique<NPC>();
    per->name = "Post-Per";
    per->isMerchant = false;
    per->questState = 0;
    per->startNodeForState = { 0, 3, 5 };

    per->dialogueTree = {
        // Node 0: Første møte (questState = 0)
        {
            .npcText = "Stempel, signatur, gjenpart... Åh, hei! Ikke tråkk på den bunken med uavhentede hentelapper! "
                       "Har du sett noe til en stor, rekommandert pakke fra Varemottaket? En eller annen digital gremlin "
                       "stakk av med den rett foran nesa mi, og den inneholder nøkkelen ned til U3!",
            .options = {
                { .playerText = "Hva slags pakke er det snakk om?", .nextNodeIndex = 1 },
                { .playerText = "Jeg kan hente den for deg. Hvor så du den sist?", .nextNodeIndex = 2, .setsState = 1 },
                { .playerText = "Jeg fant denne pakken ute på lasterampen! (gi ham rekommandert pakke)",
                  .nextNodeIndex = 4, .giveItemName = "ståldørnøkkel",
                  .requiresItem = "rekommandert pakke", .takesItem = "rekommandert pakke",
                  .setsState = 2, .xpReward = 30 },
                { .playerText = "Jeg har ikke tid til postsortering akkurat nå.", .nextNodeIndex = -1 }
            }
        },
        // Node 1: Forklaring om U3 og pakken
        {
            .npcText = "Den er adressert til driftsgjengen nede i U3 – The Legacy Basement. Det ligger en tung "
                       "ståldørnøkkel oppi der. Uten den kommer ingen seg ned til hovedserveren under bygget, "
                       "og nå tør jeg ikke å gå ut på lasterampen selv!",
            .options = {
                { .playerText = "Greit, jeg tar en tur ut på varemottaket og ordner opp.", .nextNodeIndex = 2, .setsState = 1 },
                { .playerText = "Høres ut som et HMS-avvik. Lykke til med det.", .nextNodeIndex = -1 }
            }
        },
        // Node 2: Oppdrag startet
        {
            .npcText = "Tusen takk! Gå østover ut til Varemottaket og Lasterampen. Pass deg for udyret som "
                       "helt sikkert sitter og ruger på esken mellom europallene!",
            .options = {
                { .playerText = "Jeg er på saken.", .nextNodeIndex = -1 }
            }
        },
        // Node 3: Oppdrag pågår (questState = 1)
        {
            .npcText = "Har du funnet den rekommanderte pakken på lasterampen ennå? Den er merket 'HASTER: U3'!",
            .options = {
                { .playerText = "Ja, her er den! (gi ham rekommandert pakke)",
                  .nextNodeIndex = 4, .giveItemName = "ståldørnøkkel",
                  .requiresItem = "rekommandert pakke", .takesItem = "rekommandert pakke",
                  .setsState = 2, .xpReward = 30 },
                { .playerText = "Ikke ennå, jeg skal ut og lete nå.", .nextNodeIndex = -1 }
            }
        },
        // Node 4: Leverer pakken
        {
            .npcText = "Endelig! *KLASK!* Sånn, der var den stemplet og kvittert ut i tre eksemplarer. "
                       "Som takk kan du ta selve ståldørnøkkelen som lå oppi – driftsgjengen nede i U3 "
                       "har visst ikke vært oppe til lunsj siden 2019 uansett.",
            .options = {
                { .playerText = "Takk! Da tar jeg turen nedover.", .nextNodeIndex = -1 }
            }
        },
        // Node 5: Oppdrag fullført (questState = 2)
        {
            .npcText = "Alt er under kontroll her i postmottaket nå! Husk å bruke ståldørnøkkelen hvis du skal "
                       "helt ned til U3 – The Legacy Basement i trappegangen.",
            .options = {
                { .playerText = "Den er grei. Vi snakkes!", .nextNodeIndex = -1 }
            }
        }
    };

    return per;
}



// ====== PRAKTIKANTEN ======

std::unique_ptr<NPC> createPraktikant(const player& p) {
    auto intern = std::make_unique<NPC>();
    intern->name = "Praktikanten (siden 2009)";
    intern->description = "En blek, tynn ung mann i en falmet «Velkommen til teamet!»-t-skjorte. Det ligger støv på skuldrene hans, og han blinker sjeldnere enn det er trygt.";
    intern->isMerchant = true;
    intern->startNodeForState = {0, 8};   // ikke ansatt / ansatt

    std::string playerName = p.name.empty() ? "du" : p.name;

    // Node 0
    intern->dialogueTree.push_back(dialogueNode{
        "*Praktikanten ser opp fra en skjerm som viser en e-post.* Er du fra HR? ... Nei? ... Åh. Det er greit. Jeg har ventet så lenge at jeg har begynt å like det.",
        {
            {.playerText = "Hvem er du?", .nextNodeIndex = 1},
            {.playerText = "Hva venter du på?", .nextNodeIndex = 2},
            {.playerText = "Kjøper du noe av det jeg finner her nede?", .nextNodeIndex = 3, .opensShop = true},
            {.playerText = "Jeg har et brev til deg fra Odd.", .nextNodeIndex = 7,
             .giveItemName = "utbetalingsbilag",
             .requiresItem = "anbefalingsbrev", .takesItem = "anbefalingsbrev", .setsState = 1},
            {.playerText = "Jeg må videre. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 1
    intern->dialogueTree.push_back(dialogueNode{
        "Jeg er praktikanten. Jeg heter egentlig Sindre, men alle har glemt det, inkludert meg. Jeg kom ned i 2009 for å hente én mappe. Så fikk jeg en e-post fra HR: «Vent her, vi kommer tilbake til deg.»",
        {
            {.playerText = "Og så?", .nextNodeIndex = 2},
            {.playerText = "Det var lenge siden. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 2
    intern->dialogueTree.push_back(dialogueNode{
        "Svar på søknaden min om fast stilling. Jeg sendte den 14. mars 2009. På portalen står det fortsatt «Under behandling». Jeg har begynt å tro at det er en prosess, ikke et utfall.",
        {
            {.playerText = "Jeg kan nevne det for noen hvis jeg ser dem.", .nextNodeIndex = 4, .giveItemName = "veteranens nødtermos"},
            {.playerText = "Kanskje det er på tide å gi opp?", .nextNodeIndex = 5},
            {.playerText = "Lykke til. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 3: butikk
    intern->dialogueTree.push_back(dialogueNode{
        "Papir, mapper, alt som lukter arkiv? Jeg betaler i det jeg har. Det vil si kaffe, og litt tid.",
        {{.playerText = "(Avslutt samtale)", .nextNodeIndex = -1}}
    });

    // Node 4: termosen
    intern->dialogueTree.push_back(dialogueNode{
        "*Han blir stille, så trekker han en militærgrønn termos frem fra under pulten.* Den tilhører Odd, ham med genseren. Han glemte den her i 2011. Ta den, " + playerName + ". ... Du, du kjenner ham? Kan du ta med søknaden min opp til ham? Jeg gav den til ham i 2009. Han lovet å ta seg av den.",
        {
            {.playerText = "Gi meg søknaden, så skal jeg levere den.", .nextNodeIndex = 6, .giveItemName = "sindres søknad"},
            {.playerText = "Det skal jeg si fra om. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 5: ikke gi opp
    intern->dialogueTree.push_back(dialogueNode{
        "Gi opp? Og hva skal jeg si til mamma? At jeg ikke fikk fast stilling fordi jeg sluttet å vente? Nei. Jeg har kommet så langt at jeg nå er best på å vente.",
        {{.playerText = "Det er faktisk ganske imponerende. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    // Node 6: søknaden
    intern->dialogueTree.push_back(dialogueNode{
        "*Han trekker en gulnet utskrift ut av skuffen. Den er brettet i fire og strøket flat så mange ganger at den har fått hull i brettene.* Ta den. Han vil kjenne den igjen. Alle som noen gang har glemt en søknad kjenner den igjen.",
        {{.playerText = "Jeg skal levere den. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    // Node 7: brevet fra Odd
    intern->dialogueTree.push_back(dialogueNode{
        "*Han leser brevet to ganger. Så en tredje. Hendene hans skjelver.* «Anbefales på det sterkeste.» Odd ... Odd har skrevet det med sin egen hånd. Fast stilling? Jeg må ringe mamma. Men jeg har ikke telefon. Jeg har ikke hatt telefon siden Nokia 3310. Her, ta denne. HR sendte den i fjor, i tilfelle jeg noen gang fikk stilling. De var så sikre. Jeg tror det var en feil, men den ser offisiell ut.",
        {{.playerText = "Gratulerer, Sindre. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    // Node 8: ansatt
    intern->dialogueTree.push_back(dialogueNode{
        "*Sindre har fått et splitter nytt navneskilt: «Sindre – Junior Arkivar (fast!)». Han sitter ved den samme pulten, men nå med rett rygg.* Hva kan Arkivets nyeste ansatte gjøre for deg?",
        {
            {.playerText = "Kjøper du noe av det jeg finner her nede?", .nextNodeIndex = 3, .opensShop = true},
            {.playerText = "Hvordan går det?", .nextNodeIndex = 9},
            {.playerText = "Ha det bra. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 9
    intern->dialogueTree.push_back(dialogueNode{
        "Fantastisk! Jeg fikk en e-post fra HR i går: «Velkommen om bord. Vi kommer tilbake til deg angående onboarding.» Jeg regner med at jeg blir her en stund til. Men nå med lønn.",
        {{.playerText = "Det høres ut som en god plan. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    intern->shopInventory.push_back(getItem("lunken kaffe fra i går"));
    intern->shopInventory.push_back(getItem("halvspist energibar"));
    intern->shopInventory.push_back(getItem("taktisk cargobukse"));
    intern->shopInventory.push_back(getItem("løs side (grep)"));


    return intern;
}

// ====== GAMMEL VISMANN =======

std::unique_ptr<NPC> createOldWiseVeteran(const player& p) {
    auto vet = std::make_unique<NPC>();
    vet->name = "Odd, den gamle systemarkitekten";
    vet->description = "En gråsprengt mann i hjemmestrikket genser, med en Nokia på pulten, en termos på størrelse med en brannslukker og en skjerm som fortsatt viser grønn tekst på svart bunn. Rundt ham ligger høye stabler med utskrevne RFC-er.";
    vet->isMerchant = false;
    vet->startNodeForState = {0, 5, 8};   // ny / pågår / fullført

    std::string playerName = p.name.empty() ? "junior" : p.name;

    // Node 0: første møte
    vet->dialogueTree.push_back(dialogueNode{
        "*Den gamle ser opp fra skjermen, uten å se særlig overrasket ut.* En ny en. Du har samme blikket som jeg hadde i 1987, rett før jeg forsto at «midlertidig løsning» er det mest permanente uttrykket i IT. Kom inn, " + playerName + ". Ikke rør stolen. Den har vært «midlertidig» siden 1996.",
        {
            {.playerText = "Hei, du gamle og vise! Har du tips til hvordan jeg kan nedkjempe Deadlinemonsteret™?", .nextNodeIndex = 1},
            {.playerText = "Hvem er du egentlig?", .nextNodeIndex = 4},
            {.playerText = "Jeg fant tilfeldigvis dette nede i arkivet ... (gi ham The Mythical Man-Month)", .nextNodeIndex = 7,
            .giveItemName = "løs side (chroot)",
            .requiresItem = "the mythical man-month", .takesItem = "the mythical man-month", .setsState = 2, .xpReward = 25},
            {.playerText = "Jeg møtte en praktikant i arkivet. Han ba meg gi deg denne.", .nextNodeIndex = 12,
             .requiresItem = "sindres søknad", .takesItem = "sindres søknad"},
            {.playerText = "Beklager forstyrrelsen. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 1
    vet->dialogueTree.push_back(dialogueNode{
        "Kanskje. Jeg har sett det beistet før. Den gang kalte det seg «sprintslutt». Men jeg gir ikke bort kunnskap gratis. Du må først gjøre noe for meg ...",
        {
            {.playerText = "Hvordan kan jeg hjelpe deg?", .nextNodeIndex = 2},
            {.playerText = "Ikke akkurat nå. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 2: oppdraget
    vet->dialogueTree.push_back(dialogueNode{
        "Du må ned i nederste etasje. Papirarkivet. Ingen har vært der siden siste revisjon, og de som gikk inn for å rydde kom ut som mellomledere. Vandre gjennom labyrinten, overvinn det som bor i midten, og hent tilbake mitt eksemplar av The Mythical Man-Month. Første utgave, 1975. Noen på servicedesk syntes det var morsomt å sende den til arkivering, merket «utgått». Det er ikke utgått. Det er den eneste boken i bygget som har rett.",
        {
            {.playerText = "Jeg tar den jobben.", .nextNodeIndex = 3, .setsState = 1},
            {.playerText = "Hva er så spesielt med akkurat den boken?", .nextNodeIndex = 10},
            {.playerText = "Det høres farlig ut. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 3: oppdraget er akseptert
    vet->dialogueTree.push_back(dialogueNode{
        "Bra. Ta trappen. Heisen har vært ute av drift siden 2014, og det er den eneste tingen i bygget med en nøyaktig oppetidslogg. Og husk: papir brenner, og ingenting får et arkiv til å gulne fortere enn syre. Kaffe, for eksempel. Ikke les noe av det du finner på veien. Det smitter.",
        {
            {.playerText = "Har du noe jeg kan ha med meg ned?", .nextNodeIndex = 6, .giveItemName = "gammel cat5-kabel"},
            {.playerText = "Jeg er på vei! (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 4: hvem er du
    vet->dialogueTree.push_back(dialogueNode{
        "Jeg var med på å bygge denne plassen. Jeg skrev det du kaller «COBOL-Leviathanen» i 1983. Den skulle bare være midlertidig. Beklager det. Og ja, jeg satt i teamet som skrev Mimir v0.1 også. Ikke spør om det.",
        {
            {.playerText = "Hva skjedde med Mimir?", .nextNodeIndex = 11, .requiresState = 2},
            {.playerText = "Har du tips mot Deadlinemonsteret™?", .nextNodeIndex = 1},
            {.playerText = "Interessant. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 5: oppdraget pågår
    vet->dialogueTree.push_back(dialogueNode{
        "Nå, " + playerName + ". Har du boken? Jeg kjenner på meg at den er i nærheten. Det er en av de få tingene i verden som fortsatt får meg til å tro at noe er riktig.",
        {
            {.playerText = "Jeg har The Mythical Man-Month!", .nextNodeIndex = 7,
             .giveItemName = "løs side (chroot)",
             .requiresItem = "the mythical man-month", .takesItem = "the mythical man-month", .setsState = 2, .xpReward = 25},
            {.playerText = "Kan du gjenta tipset om labyrinten?", .nextNodeIndex = 6},
            {.playerText = "Jeg møtte en praktikant i arkivet. Han ba meg gi deg denne.", .nextNodeIndex = 12,
             .requiresItem = "sindres søknad", .takesItem = "sindres søknad"},
            {.playerText = "Ikke ennå. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 6: hint om labyrinten
    vet->dialogueTree.push_back(dialogueNode{
        "Ta denne kabelen. Bind den fast ved inngangen og rull den ut mens du går, som en moderne Ariadne. Arkivet er sortert etter filnavn, og ingen har noen gang skjønt systemet. Jeg tror det er: tmp, old, bak, final, final2, final_endelig. Alltid i den rekkefølgen. Alltid.",
        {{.playerText = "Takk. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    // Node 7: levert
    vet->dialogueTree.push_back(dialogueNode{
        "*Veteranen tar imot boken som om den var nyfødt.* Marginnotatene er der. Og kaffeflekken fra 1994. Takk, " + playerName + ". Du har gjort mer for dette bygget enn hele ledergruppen. Her, denne siden tok jeg med meg ut av en ... la oss kalle det «gammel prosjektmappe». Den kan komme godt med mot det beistet.",
        {
            {.playerText = "Takk! Nå vil jeg ha tipsene dine.", .nextNodeIndex = 9},
            {.playerText = "Ha det bra. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 8: etter oppdraget
    vet->dialogueTree.push_back(dialogueNode{
        "Å, deg igjen. Boken står i hyllen hvor den hører hjemme. Hva kan en gammel mann hjelpe med?",
        {
            {.playerText = "Hvordan slår jeg Deadlinemonsteret™?", .nextNodeIndex = 9},
            {.playerText = "Hva visste du egentlig om Mimir?", .nextNodeIndex = 11},
            {.playerText = "Jeg møtte en praktikant i arkivet. Han ba meg gi deg denne.", .nextNodeIndex = 12,
             .requiresItem = "sindres søknad", .takesItem = "sindres søknad"},
            {.playerText = "Ha det bra. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 9: tipsene
    vet->dialogueTree.push_back(dialogueNode{
        "Hør nå godt etter. Ett: Deadlinemonsteret er allerede en zombie-prosess. Prøver du kill -9, ser det bare lei seg på deg. To: ta med varm kaffe. Det er det eneste i dette bygget det virkelig misliker. Tre: sudo først, deretter det dyreste du har. Fire: legg aldri flere folk på prosjektet. Det er det boken sier.",
        {{.playerText = "Takk, Odd. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    // Node 10: om boken
    vet->dialogueTree.push_back(dialogueNode{
        "Brooks' lov: å sette flere folk på et forsinket prosjekt gjør det bare mer forsinket. Alle i ledelsen har hørt om den. Ingen har lest den. Mitt eksemplar har marginnotater fra Brooks selv ... nei, ikke fra Brooks. Fra meg. Men jeg hadde rett hver gang.",
        {
            {.playerText = "Greit, jeg henter den.", .nextNodeIndex = 3, .setsState = 1},
            {.playerText = "Jeg tenker over det. (Avslutt samtalen)", .nextNodeIndex = -1}
        }
    });

    // Node 11: Mimir-frø
    vet->dialogueTree.push_back(dialogueNode{
        "Vi la inn en kommentar i v0.1: «TODO: fjern debug-bakdør før produksjon.» Det er 27 år siden. Ingen fjernet den. Og spør deg selv hvorfor et system som kan rulle tilbake hele produksjonsmiljøet trenger en tilfeldig ansatt til å gjøre jobben.",
        {{.playerText = "Hm. Det skal jeg huske. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    // Node 12: Odd får søknaden
    vet->dialogueTree.push_back(dialogueNode{
        "*Odd tar imot arket. Det blir helt stille. Selv Nokiaen på pulten virker å holde pusten.* Sindre ... Er han fortsatt der nede? *Han setter seg tungt ned på den midlertidige stolen.* Han kom opp til meg med denne i 2009. Jeg skulle videresende den til HR. Jeg la den i «utkast» fordi jeg ville ha den helt riktig. Så ... gikk det noen år. Og noen til.",
        {
            {.playerText = "Du kan fikse det nå.", .nextNodeIndex = 13, .giveItemName = "anbefalingsbrev"},
            {.playerText = "Det var ikke pent gjort.", .nextNodeIndex = 14}
        }
    });

    // Node 13: anbefalingsbrevet
    vet->dialogueTree.push_back(dialogueNode{
        "*Odd river et ark ut av en blokk og skriver med to fingre og stor alvor.* «Anbefales på det sterkeste. Har ventet lenger enn de fleste har jobbet her.» Ta det med ned. Si at han kan slutte å vente. Og si ... si at jeg beklager.",
        {{.playerText = "Det skal jeg si. (Avslutt samtalen)", .nextNodeIndex = -1}}
    });

    // Node 14: skyld
    vet->dialogueTree.push_back(dialogueNode{
        "Jeg vet det. Jeg har levd med det. Det og sikkerhetskopien fra 2009 jeg heller aldri tok. *Han stirrer inn i den grønne skjermen.* Hva kan jeg gjøre?",
        {{.playerText = "Skriv et anbefalingsbrev til ham.", .nextNodeIndex = 13, .giveItemName = "anbefalingsbrev"}}
    });

    return vet;
}

// ====== STEMMEN FRA KOPIROMMET ======

std::unique_ptr<NPC> createLockedInSecopsVoice(const player& p) {
    auto voice = std::make_unique<NPC>();
    voice->name = "Stemme fra kopirommet";
    voice->description = "Du kan ikke se hvem det er gjennom døren, men basert på den desperate bankinen er det noen som har vært sperret inne alt for lenge.";
    voice->isMerchant = false;

    std::string playerName = p.name.empty() ? "Du der ute" : p.name;

    //Node 0: første kontakt gjennom døren
    voice->dialogueTree.push_back({
        "*BANK! BANK! BANK!* Hallo?! Er det noen der ute?! For guds skyld, du må slippe meg ut! Døren smalt igjen da jeg gikk inn for å bytte toner, og denne døren kan bare åpnes fra utsiden! Trolig et brudd på flere HMS-forskrifter!",
        {
            {"Hvem er du, og hvordan havnet du der inne?", 1, false},
            {"Hvordan får jeg opp døren?", 2, false},
            {"Hold ut, jeg skal finne en vei inn! (Avslutt samtalen)", -1, false}
        }
    });

    //Node 1: Hvem og hvorfor (og hint til adgangskort)
    voice->dialogueTree.push_back({
        "Jeg jobber i SecOps! Jeg burde visst bedre enn noen, men jeg la igjen adgangskortet mitt på pulten da jeg løp for å hente utskrifter. Smekk – Zero-Trust-politikken slo inn! Nå har jeg sittet her med en skriver som piper 'PC LOAD LETTER' hvert tredje minutt. Jeg holder på å miste forstanden!",
        {
            {"Greit, hvordan får jeg låst opp døren?", 2, false},
            {"Jeg skal se hva jeg kan gjøre. (Avslutt samtalen)", -1, false}
        }
    });

    //Node 2: konklusjon...
    voice->dialogueTree.push_back({
        "Du må finne et gyldig adgangskort og bruke det på kortleseren ved siden av døren! Som sagt la jeg igjen mitt på pulten min i SecOps-avdelingen, ellers hørte jeg skrik og brak borte ved Sala Segfault tidligere i dag ... kanskje en av utviklerne mistet kortet sitt der inne? Vær så snill, " + playerName + ", finn et kort og slipp meg ut før skriveren vinner!",
        {
            {"Jeg går for å finne et adgangskort med én gang! (Avslutt samtalen)", -1, false}
        }
    });

    return voice;
}

// ====== SECOPS-ANALYTIKEREN ======

std::unique_ptr<NPC> createFreedSecops(const player& p) {
    auto secops = std::make_unique<NPC>();
    secops->name = "Utslitt SecOps-analytiker";
    secops->description = "En blek sikkerhetsanalytiker i sort hettegenser med en halvdrukket termos og et lettet blikk. Hun ser ut som om hun nettopp har overlevd en gisselsituasjon med en HP LaserJet.";
    secops->isMerchant = false;

    std::string playerName = p.name.empty() ? "helt" : p.name;

    //Node 0: takk og belønning
    secops->dialogueTree.push_back({
        "Du klarte det! Endelig frisk luft ... vel, resirkulert kontorluft, men likevel! Tusen takk, " + playerName + "! Hadde jeg måttet høre på den skriveren ett minutt til, hadde jeg revet ut strømkabelen med tennene.",
        {
            {"Bare hyggelig! Hva gjorde du egentlig her inne?", 1, false, "laminert GDPR-skjold"},
            {"Vet du hva som foregår på kontoret i dag? Alt virker helt kaos.", 2, false},
            {"Godt å se deg i live. Jeg må videre! (Avslutt samtalen)", -1, false}
        }
    });

    //Node 1: Lore
    secops->dialogueTree.push_back({
        "Jeg skulle bare skrive ut en fysisk backup av brannmur-reglene. Ironisk nok ble jeg stengt inne av min egen tilgangskontroll. Forresten ... jeg fant et laminert GDPR-skjold bak makuleringsmaskinen mens jeg lette etter en nødutgang. Ta det, du trenger det nok mer enn meg!",
        {
            {"Hva skjer egentlig på resten av kontoret?", 2, false},
            {"Takk for skjoldet! Ta vare på deg selv. (Avslutt samtalen)", -1, false}
        }
    });

    //Node 2: Hint for videre gameplay
    secops->dialogueTree.push_back({
        "Hele systemet gikk i vranglås da Deadlinemonsteret™ brøt seg inn i produksjonsmiljøet. Hvis du skal stoppe det, bør du stikke innom Brannmur-Guruen i kontorlandskapet mot nordvest for å skaffe deg skikkelig utstyr først!",
        {
            {"Notert! Takk for hjelpen. (Avslutt samtalen)", -1, false}
        }
    });

    return secops;
}

// ====== SLITEN SENIOR ======

std::unique_ptr<NPC> createSlitenSenior(const player& p) {
    auto senior = std::make_unique<NPC>();
    senior->name = "Gretten Seniorutvikler";
    senior->description ="En utslitt seniorutvikler med mørke ringer under øynene, bustete hår og en falmet hettegenser. Han stirrer oppgitt på deg mens han tviholder på et halvt oppspist knekkebrød med brunost.";
    senior->isMerchant = false;

    std::string playerName = p.name.empty() ? "junior" : p.name;

    // Node 0: Start på diaolg
    senior->dialogueTree.push_back({
        "Hallooo?! Så du ikke lappen på døren?! Jeg var ETT sekund unna å forklare Anda hvorfor den pekeren ble null etter refaktoreringen! Hva vil du, " + playerName + "?",
        {
            {"Beklager! Jeg prøver å komme meg inn på rekvisitarommet. Vet du koden?", 1, false},
            {"Hva er greia med den store gummianda på bordet?", 2, false},
            {"Unnskyld forstyrrelsen, jeg skal gå nå. (Avslutt samtalen)", -1, false}
        }
    });

    // Node 1: Hint til koden til rekvisita (1357)
    senior->dialogueTree.push_back({
        "*Sukk*... Hør her. Ledelsen bytter aldri passord, men de tror de er smarte. Koden til rekvisita er de fire første oddetallene – i strengt stigende rekkefølge. Klarer du å regne ut det selv, eller trenger du en stackoverflow-tråd for det også?",
        {
            {"Takk! Hva med den lille gummianda som ligger på bordet der?", 3, false},
            {"Skjønner. Lykke til med feilsøkingen! (Avslutt samtalen)", -1, false}
        }
    });

    // Node 2: Om anda
    senior->dialogueTree.push_back({
        "Det er Sjefsarkitekten. Hun sier ingenting, dømmer deg ikke når koden din ser ut som spagetti, og finner flere bugs enn hele QA-avdelingen til sammen. Vis litt respekt.",
        {
            {"Fair enough. Du, vet du tilfeldigvis koden til rekvisitarommet?", 1, false},
            {"Jeg lar dere jobbe i fred. (Avslutt samtalen)", -1, false}
        }
    });

    // Node 3: Den lille anda
    senior->dialogueTree.push_back({
        "Den lille? Ta den hvis du vil. Det er en reise-and. Kjekk å ha i lomma hvis du møter på uforklarlige feil ute i kontorlandskapet. Bare lukk døren etter deg når du går!",
        {
            {"Takk for hjelpen! (Avslutt samtalen)", -1, false}
        }
    });

    return senior;    
}

// ====== BRANNMUR-GURUEN ======

std::unique_ptr<NPC> createFirewallGuru(const player& p) {
    auto guru = std::make_unique<NPC>();
    guru->name = "Brannmur-Guruen";
    guru->description = "En småtrøtt seniorutvikler med tre skjermer og en tom boks hvit Monster™.";
    guru->isMerchant = true;

    std::string playerName = p.name.empty() ? "Utvikler" : p.name;

    // Node 0: Start på dialog
    guru->dialogueTree.push_back({
        "Hvem der? Jeg holder på å patche en zero-day i kaffetrakteren. Hva vil du?",
        {
            {"Jeg er " + playerName + ". Jeg jakter på Deadlinemonsteret™. Har du sett det?", 1, false},
            {"Har du noe utstyr til salgs?", 3, true},
            {"Beklager forstyrrelsen. (Avslutt samtalen)", -1, false}
        }
    });

    // Node 1: Montserinfo
    guru->dialogueTree.push_back({
        "Det beistet stjal produksjonsnøklene og løp mot øst! Men du trenger bedre gear enn det der for å bekjempe noe sånt, unge eventyrer!",
        {
            {"Vet du noe om hva som skjer oppe i 2. etasje?", 2, false},
            {"Hva har du å selge?", 3, true},
            {"Takk for tipset! (Avslutt samtalen)", -1, false}
        }
    });

    // Node 2: Ryktebørs
    guru->dialogueTree.push_back({
        "Hold deg unna den vestre møteromsfløyen. Noen mellomledere og eksterne konsulenter gikk inn for en 'kort idémyldring' før systemkrasjet og kom aldri ut. Ryktene sier at de tok med seg **Adgangskort nivå 5** til 3. etasje, og at de ikke slipper inn noen uten det riktige 'mindsettet'.",
        {
            {"Har du noe utstyr til salgs?", 3, true},
            {"(Avslutt samtale)", -1, false}
        }
    });

    // Node 3: Butikk
    guru->dialogueTree.push_back({
        "Ta en titt på det jeg har liggende. Alt betales i ren båndbredde!",
        {
            {"(Avslutt samtale)", -1, false}
        }
    });

    //Legg til varer i butikken her
    guru->shopInventory.push_back(getItem("mekanisk tastatur"));
    guru->shopInventory.push_back(getItem("kevlar-forsterket laptopsekk"));
    guru->shopInventory.push_back(getItem("brannmur-kappe (enterprise firewall)"));
    guru->shopInventory.push_back(getItem("boks med trykkluft"));
    guru->shopInventory.push_back(getItem("rød monster"));
    guru->shopInventory.push_back(getItem("hvit monster"));

    return guru;
}