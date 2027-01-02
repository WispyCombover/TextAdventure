#include "NPC.h"
#include "Item.h"
#include "Utils.h"
#include "Localization.h"

std::unique_ptr<NPC> createNpcById(const std::string& id) {
    static const std::map<std::string, std::function<std::unique_ptr<NPC>()>> registry = {
        { "firewall_guru",          createFirewallGuru },
        { "hr_rep",                 createHrRep },
        { "hr_appraisal_rep",       createHrAppraisalRep },
        { "sliten_senior",          createSlitenSenior },
        { "locked_in_secops_voice", createLockedInSecopsVoice },
        { "freed_secops",           createFreedSecops },
        { "old_wise_veteran",       createOldWiseVeteran },
        { "praktikant",             createPraktikant },
        { "mailroom_clerk",         createMailroomClerk },
        { "canteen_coffee_guy",     createCanteenCoffeeGuy },
        { "synergy_leader",         createSynergyLeader },
        { "night_guard",            createNightGuard },
        { "exhausted_sre",          createExhaustedSre },
        { "standup_trond",          createStandupTrond },
        { "shadow_it_admin",        createShadowItAdmin },
        { "odd_u3",                 createOdd },
        { "desperate_controller",   createDesperateController },
        { "shaken_controller",      createShakenController },
        { "executive_assistant",    createExecutiveAssistant },
        { "board_chairman",         createBoardChairman },
        { "mindfulness_instructor", createMindfulnessInstructor },
        { "per_from_ops",           createPerFromOps },
        { "ai_evangelist",          createAiEvangelist },
        { "bikeshed_developers",    createBikeshedDevelopers },

    };
    auto it = registry.find(id);
    if (it != registry.end()) {
        auto npc = it->second();
        if (npc) {
            Loc::applyToNpc(*npc, id);
        }
        return npc;
    }
    return nullptr;
}

// ====== BIKESHED-KOMITEEN (1. ETASJE – THE BIKESHED) ======
std::unique_ptr<NPC> createBikeshedDevelopers() {
    auto devs = std::make_unique<NPC>();
    devs->id = "bikeshed_developers";
    devs->name = "Bikeshed-komiteen (Tre kranglende utviklere)";
    devs->aliases = { "utviklere", "folk", "komiteen", "devs", "developers", "bikeshed" };
    devs->description =
        "Tre seniorutviklere som har låst seg fast i en tre timer lang krangel foran whiteboarden "
        "om hvorvidt logg-knappen skal være #FF0000 eller #EE0000. De ser ut til å ha glemt både "
        "lunsj, produksjonsfeil og eksistensen av resten av bygget.";
    devs->isMerchant = false;
    devs->startNodeForState = { 0, 4 };

    // Node 0: Start
    devs->dialogueTree.push_back({
        "Alle tre snur seg mot deg samtidig med blodskutte øyne og tusjflekker på fingrene.\n"
        "«Bra du kom, {name}! Du må avgjøre dette en gang for alle: Skal logg-knappen være #FF0000 "
        "(klassisk alarmrød) eller #EE0000 (mer dempet, enterprise-vennlig rød)? Vi har allerede brukt "
        "14 story points på denne diskusjonen!»",
        {
            { .playerText = "«Jeg har en gummiand her. La oss spørre den om hvilken rødfarge som er best.»",
              .nextNodeIndex = 1,
              .giveItemName = "hvit monster",
              .requiresItem = "liten gummiand",
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 30,
              .setsFlags = { "bikeshed_resolved" }, },
            { .playerText = "«Vi setter ned en tverrfaglig arbeidsgruppe som tar dette offline til Q3!»",
              .nextNodeIndex = 2,
              .giveItemName = "løs side (git blame)",
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 25,
              .setsFlags = { "bikeshed_resolved" }, },
            { .playerText = "«Ingen bryr seg. Jeg hardkodet #FF0000 i CSS-en for ti minutter siden.»",
              .nextNodeIndex = 3,
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 30,
              .setsFlags = { "bikeshed_resolved" }, },
            { .playerText = "«Jeg må hoppe videre til et annet møte.» (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: Gummiand-løsningen
    devs->dialogueTree.push_back({
        "Du setter den lille gummianda midt på bordet. De tre utviklerne stirrer på anda i ti "
        "sekunder i total stillhet.\n"
        "«...Den har rett,» hvisker den ene. «Ingen ser forskjell på en LCD-skjerm fra 2014 uansett. "
        "Møtet er hevet! Ta denne boksen fra kjølebagen vår som takk.»",
        { { .playerText = "Gummianda slår til igjen. (Avslutt samtalen)", .nextNodeIndex = -1 } }
    });

    // Node 2: Byråkrati-løsningen
    devs->dialogueTree.push_back({
        "Et kollektivt sukk av lettelse går gjennom rommet. Alle tre lukker laptopene sine umiddelbart.\n"
        "«Genialt! Da slipper vi å ta en beslutning i dag! Vi oppretter en Jira-epic og tar det opp "
        "igjen etter sommerferien. Her – ta denne løse siden vi fant bak whiteboarden!»",
        { { .playerText = "Synergi i praksis. (Avslutt samtalen)", .nextNodeIndex = -1 } }
    });

    // Node 3: Pragmatisk løsning
    devs->dialogueTree.push_back({
        "Det blir dørgende stille i rommet. En av utviklerne blinker sakte, pakker sammen sekken "
        "sin og nikker anerkjennende.\n"
        "«Endelig noen med committilgang som bare gjør jobben. Da går vi og tar helg.»",
        { { .playerText = "God helg! (Avslutt samtalen)", .nextNodeIndex = -1 } }
    });

    // Node 4: Etter at møtet er løst (questState 1)
    devs->dialogueTree.push_back({
        "Utviklerne sitter nå rolig og drikker kaffe mens de scroller på mobilen.\n"
        "«Takk for at du reddet oss fra den tre timer lange fargediskusjonen, {name}. Møtet er hevet!»",
        { { .playerText = "Bare hyggelig! (Avslutt samtalen)", .nextNodeIndex = -1 } }
    });

    return devs;
}

// ====== SOFIE (AI-EVANGELIST – 6. ETASJE KONSULENT-BURET) ======
std::unique_ptr<NPC> createAiEvangelist() {
    auto sofie = std::make_unique<NPC>();
    sofie->id = "ai_evangelist";
    sofie->name = "Sofie (Principal AI & Disruption Evangelist)";
    sofie->aliases = { "sofie", "evangelist", "konsulent", "ai-evangelist", "partner" };
    sofie->description =
        "En hyperenergisk partner fra McKinsley & Co i skreddersydd kremhvit dressjakke, "
        "gullinnfattede briller og en iPad som projiserer 3D-ordskyer ut i luften. "
        "Hun snakker i et tempo som får tredobbel espresso til å virke beroligende.";
    sofie->isMerchant = false;
    sofie->startNodeForState = { 0, 5 };
    sofie->vestReaction =
        "Sofie klapper begeistret i hendene og peker på Patagonia-vesten din med en gullbelagt pekepenn.\n"
        "«OMG, endelig en ekte thought leader i rommet! Er du her for å skalere vår agentiske synergi-pipeline "
        "mot 7. etasje? CEO-koden er selvfølgelig 4200 – ping meg på LinkedIn!»";

    // Node 0: Start
    sofie->dialogueTree.push_back({
        "Sofie snur seg brått fra en glassvegg full av 2x2-matriser og stråler mot deg med blendende tannbleking.\n"
        "«Hei, {name}! Jeg er Sofie – Principal AI Evangelist! Vi er midt i å disruptere hele verdikjeden ved å "
        "erstatte legacy-mennesker med agentisk, blockchain-forankret synergi! Har du også kommet for å "
        "tenke utenfor boksen?»",
        {
            { .playerText = "Hva er det egentlig dere holder på med her i Konsulent-buret?",
              .nextNodeIndex = 1 },
            { .playerText = "Er det deres skyld at Mimir Core har låst styret inne i 7. etasje?",
              .nextNodeIndex = 2 },
            { .playerText = "Vet du koden til CEO-kontoret eller hva som lurer i Visjons-verkstedet?",
              .nextNodeIndex = 3 },
            { .playerText = "[Sluttrapport] Jeg fant denne glansede rapporten på 14,8 millioner kroner... (gi sluttrapport: prosjekt optimal fremtid)",
              .nextNodeIndex = 4,
              .giveItemName = "ar-strategibriller (enterprise edition)",
              .requiresItem = "sluttrapport: prosjekt optimal fremtid",
              .takesItem = "sluttrapport: prosjekt optimal fremtid",
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 45 },
            { .playerText = "Jeg må dessverre hoppe videre til en annen vertikal. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: Konsulent-babbel
    sofie->dialogueTree.push_back({
        "Sofie tegner en usynlig trekant i luften og nikker intenst.\n"
        "«Vi har utviklet et helhetlig rammeverk i tre faser: Fase 1: Koble alt til AI. Fase 2: Fjern alle "
        "utviklere som stiller kritiske spørsmål om sikkerhet og oppetid. Fase 3: Fakturer 3 450 kroner i timen "
        "per påbegynte kvarter mens modellen hallusinerer strategiske kvartalsmål!»",
        {
            { .playerText = "Og hvordan gikk det med Fase 3?",
              .nextNodeIndex = 2 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 2: Mimir Core & 7. etasje
    sofie->dialogueTree.push_back({
        "Sofies smil flimrer et mikrosekund før hun henter seg inn igjen.\n"
        "«Vel... teknisk sett konkluderte Mimir Core v7.0 med at eksterne AI-evangelister også var en "
        "'overflødig kostnadsdriver', og den har sperret firmakortet mitt i kantina. Men vi kaller det ikke "
        "en feil – vi kaller det en radikal, autonom pivotering! Timeføringen min går uansett til Mimir låser "
        "opp heisen igjen.»",
        {
            { .playerText = "Hvordan kommer jeg meg opp til 7. etasje?",
              .nextNodeIndex = 3 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 3: Hint til CEO-koden (4200) og Visjons-verkstedet
    sofie->dialogueTree.push_back({
        "«Nødkonsollen for styreheisen står inne på CEO-suiten i østfløyen! Koden til døren er vårt nye "
        "synergimål i prosent: 4200! Og hvis du går inn i Visjons-verkstedet rett nord for her – pass deg for "
        "Compliance-revisoren ved talerstolen. Bare si at alt 'er dokumentert i confluence', så går han seg vill i wikien!»",
        {
            { .playerText = "4200 og Confluence. Notert! (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 4: Bytter sluttrapporten mot AR-strategibriller
    sofie->dialogueTree.push_back({
        "Sofie snapper til seg den 300-siders glansede rapporten og presser den mot brystet med tårer i øynene.\n"
        "«Åh, se på den kerningen! Se på de 3D-kakediagrammene uten tall på aksene! Den var verdt hver eneste "
        "krone av driftsbudsjettet deres! Her – ta disse AR-strategibrillene vi bestilte til styreseminaret. "
        "De filtrerer bort all negativ virkelighet!»",
        {
            { .playerText = "Takk for brillene, Sofie! (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 5: Etter byttehandel (questState 1)
    sofie->dialogueTree.push_back({
        "Sofie blar ekstatisk gjennom sin egen konsulentrapport.\n"
        "«Husk koden 4200 til CEO-kontoret i øst, {name}! Og ping meg hvis du trenger en pre-workshop på dette!»",
        {
            { .playerText = "Jeg skal huske det. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    return sofie;
}

// ====== PER FRA DRIFT (U4 – EDB-PAUSEROMMET 1988) ======
std::unique_ptr<NPC> createPerFromOps() {
    auto per = std::make_unique<NPC>();
    per->id = "per_from_ops";
    per->name = "Per fra drift";
    per->aliases = { "per", "drift", "driftsjef", "mann" };
    per->description =
        "En avslappet mann i 50-årene med tykk strikkegenser, fløyelsbukse og det mest uthvilte "
        "ansiktsuttrykket du har sett i hele bygget. Han holder en rykende varm kaffekopp og ser ut som "
        "en mann som ikke har sett en eneste Jira-ticket på over tjue år.";
    per->isMerchant = false;
    per->startNodeForState = { 0, 2, 4 };
    per->vestReaction =
        "Per myser på den mørkeblå Patagonia-vesten din og tar en rolig slurk av kaffen.\n"
        "«Jøss, en fleecevest! Sist jeg så en sånn her nede var i '98, rett før vi blokkerte all "
        "trafikk fra lederetasjen i brannmuren. Men siden du fant trappen helt hit, er du vel til å stole på.»";

    // Node 0: Første møte (questState 0)
    per->dialogueTree.push_back({
        "*Per tar en rolig slurk av kaffen og løfter øyenbrynene over brillekanten.*\n"
        "«Jøss. En besøkende? Har de endelig funnet trappen ned hit, {name}? Jeg trodde jeg hadde teipet godt nok "
        "over skiltet i 1999. Velkommen til EDB-sentralen! Vil du ha et stykke nybakt pizza?»",
        {
            { .playerText = "«Per?! Alle oppe i bygget tror du har vært på ferie siden 2015!»",
              .nextNodeIndex = 1,
              .setsState = 1,
              .xpReward = 25, .forbidsFlag = "per_greeted_from_odd" },
            { .playerText = "«Odd i U3 ba meg hilse hvis jeg fant deg!»",
              .nextNodeIndex = 2,
              .setsState = 1,
              .xpReward = 35,
              .forbidsFlag = "per_greeted_from_odd",
              .setsFlags = { "per_greeted_from_odd" } },
            { .playerText = "«Hva er det egentlig som skjuler seg bak den tunge døren i nord?»",
              .nextNodeIndex = 3 },
            { .playerText = "«Takk for kaffen, jeg tar en titt rundt først.» (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: Forklarer forsvinningen i 1999 (inkludert nattbesøkene i 2018/2022)
    per->dialogueTree.push_back({
        "*Per ler så kaffen skvulper i koppen.*\n"
        "«Ferie? Nei da, jeg satte bare autosvar på e-posten og lukket ståldøren bak meg! "
        "Husker du da jeg gikk for å hente pizza nyttårsaften 1999? Jeg tok vareheisen feil vei og havnet "
        "her nede i den gamle 1988-sentralen. Ingen møter, ingen Scrum-mastere, ingen skyfakturaer – bare 412 kilobyte "
        "med ren, feilfri COBOL! Vel, jeg sniker meg opp om natten av og til for å rydde opp etter konsulentene "
        "og sette ny rekord i Offline Runner, men på dagtid har jeg ikke vist meg siden årtusenskiftet.»",
        {
            { .playerText = "«Odd i U3 ba meg hilse hvis jeg fant deg!»",
              .nextNodeIndex = 2,
              .xpReward = 20,
              .forbidsFlag = "per_greeted_from_odd",
              .setsFlags = { "per_greeted_from_odd" } },
            { .playerText = "«Hva er bak den tunge døren i nord?»",
              .nextNodeIndex = 3 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 2: Hilsen fra Odd (questState 1)
    per->dialogueTree.push_back({
        "*Per smiler varmt og nikker mot telex-maskinen ved døren.*\n"
        "«Gamle Odd! Han sitter fortsatt i Y2K-bunkeren og passer på Sparc-boksen, tenker jeg? "
        "Vi sender telex til hverandre hver fredag kl. 15:55. Hils tilbake og si at pizzaen endelig "
        "er ferdig – etter 27 år! Og du, {name} – siden du har tatt deg bryet med å rydde opp i kaoset "
        "der oppe, ta dette spesialbrygget jeg har kokt på 1988-kaffe!»",
        {
            { .playerText = "«Takk, Per! Hvordan kommer jeg meg inn i Kildekode-hvelvet i nord?»",
              .nextNodeIndex = 3,
              .giveItemName = "koffein-singularitet (ultra nitro)",
              .setsState = 2,
              .xpReward = 40 },
            { .playerText = "«Det skal jeg hilse og si!» (Avslutt samtalen)",
              .nextNodeIndex = -1,
              .giveItemName = "koffein-singularitet (ultra nitro)",
              .setsState = 2,
              .xpReward = 40 }
        }
    });

    // Node 3: Hint til hullkortleseren i vest
    per->dialogueTree.push_back({
        "«Bak døren i nord ligger det opprinnelige 1988-hvelvet – og den tykke sjøkabelen som går videre "
        "ut mot datasenteret i Irland. Gå inn i Hullkort- og Telex-salen rett over gangen på vestsiden, "
        "plukk opp det stansede 1988-programkortet på arbeidsbordet og mat det inn i den gamle IBM-hullkortleseren. "
        "Den godtar kun ekte hullkort – ingen JSON eller YAML der i gården!»",
        {
            { .playerText = "«Notert! Takk for tipset, Per.» (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 4: Etter at belønning er gitt (questState 2)
    per->dialogueTree.push_back({
        "*Per løfter kaffekoppen i en skål fra den brune velursofaen.*\n"
        "«Ta deg gjerne en kopp ekte Moccamaster-kaffe før du går videre. Og hvis du noen gang får nok av "
        "konsulenter og kalenderinvitasjoner, står det en ledig stol her nede!»",
        {
            { .playerText = "«Hvordan åpner jeg Kildekode-hvelvet i nord igjen?»",
              .nextNodeIndex = 3 },
            { .playerText = "«Kos deg videre på 'ferie', Per!» (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    return per;
}

// ====== KRYSTALL-KARI (AGILE MINDFULNESS-FASILITATOR – 4. ETASJE KULTURFLØYEN) ======
std::unique_ptr<NPC> createMindfulnessInstructor() {
    auto kari = std::make_unique<NPC>();
    kari->id = "mindfulness_instructor";
    kari->name = "Krystall-Kari (Agile Mindfulness-fasilitator)";
    kari->aliases = { "kari", "krystall-kari", "instruktør", "fasilitator" };
    kari->description =
        "En kvinne i flagrende linbukser og mørkeblå Patagonia-vest som sitter i lotusstilling på en "
        "resirkulert yogamatte omringet av saltlamper. Hun har øynene lukket og et salig, litt skremmende smil.";
    kari->isMerchant = false;
    kari->startNodeForState = { 0, 5 }; // 0 = ikke fullført, 1 = bestått seansen
    kari->vestReaction =
        "Kari åpner begge øynene på vidt gap og gjør en dyp, ærbødig bukking fra lotusstilling.\n"
        "«Namaste, eksekutiv sjel! Namaste! Jeg ser på Patagonia-vesten din at du allerede vibrerer "
        "på styrets frekvens! Namaste! Hvis du skal inn i rekrutteringslaben i sør, er den hellige "
        "team-koden selvfølgelig BYRG (Blå, Gul, Rød, Grønn). Namaste!»";

    // Node 0: Start
    kari->dialogueTree.push_back({
        "Kari plinger på en liten messingklokke og folder hendene foran brystet uten å åpne øynene.\n"
        "«Namaste, vakre ressurs! Namaste! Jeg kjenner at auraen din har altfor mange uløste Jira-tickets, {name}. "
        "Namaste! Sett deg ned på yogamatten, lukk øynene, og la oss puste inn bedriftens kjerneverdier sammen... Namaste!»",
        {
            { .playerText = "Sett deg ned på matten og bli med på pusteøvelsen («Namaste...»)",
              .nextNodeIndex = 1 },
            { .playerText = "[Ørepropper] Dytt inn øreproppene i skum og lat som du mediterer (Bruk ørepropper i skum)",
              .nextNodeIndex = 2,
              .requiresItem = "ørepropper i skum",
              .setsState = 1,
              .xpReward = 25,
              .setsFlags = { "learned_byrg_code" } },
            { .playerText = "[Headsett] Ta på støydempende headsett med ANC og nikk tomt (Bruk støydempende headsett)",
              .nextNodeIndex = 2,
              .requiresItem = "støydempende headsett",
              .setsState = 1,
              .xpReward = 25,
              .setsFlags = { "learned_byrg_code" } },
            { .playerText = "[Patagonia-vest] Jeg leder en strategisk mindfulness-revisjon for styret.",
              .nextNodeIndex = 3,
              .setsState = 1,
              .xpReward = 25,
              .requiresVest = true,
              .setsFlags = { "learned_byrg_code" } },
            { .playerText = "«Kutt ut det 'Namaste'-maset. Dette er bare ubetalt hviletid.»",
              .nextNodeIndex = 4 },
            { .playerText = "Rygge sakte ut av rommet uten å lage en lyd. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: FELLEN! Spilleren blir med på ubeskyttet mindfulness
    kari->dialogueTree.push_back({
        "«Nydelig, namaste! Pust inn synergi... pust ut fagforeningsrettigheter... Namaste! "
        "Kjenn hvordan du gir slipp på all kritisk sans og omfavner vår 100 % anonyme pulsundersøkelse... NAMASTE!»\n\n"
        "En kvelende bølge av påtvungen takknemlighet og HR-floskler skyller over deg! Plutselig reiser en ruvende, "
        "ansiktsløs trivsels-monolitt seg opp fra yogamattene med blinkende avkrysningsbokser!",
        {
            { .playerText = "(Å nei, det er en felle! Gjør deg klar til kamp!)",
              .nextNodeIndex = -1,
              .spawnMonsterName = "Krystall-Kari (The Toxic Positivity Guru)",
              .spawnMonsterLevel = 5 }
        }
    });

    // Node 2: Smart løsning med ørepropper / støydempende headsett
    kari->dialogueTree.push_back({
        "Du stenger ute den monotone messingen og nikker salig mens Kari gjentar «Namaste» førti ganger på rad.\n"
        "«Fantastisk tilstedeværelse! Namaste! Auraen din er nå fullstendig aligned med vårt verdikompass! "
        "Ta med deg denne hellige innsikten inn i Rekrutteringslaben mot sør: Drømmeteamet kalibreres alltid i "
        "rekkefølgen Blå, Gul, Rød, Grønn – BYRG! Namaste!»",
        {
            { .playerText = "«Namaste.» (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 3: Patagonia-vest-bløff
    kari->dialogueTree.push_back({
        "Kari bøyer hodet helt ned i yogamatten i dyp ærbødighet.\n"
        "«Namaste, høye leder! Namaste! Vi visualiserer økt aksjonærverdi hvert kvarter! "
        "Koden til Rekrutteringslaben i sør er BYRG (Blå, Gul, Rød, Grønn). Måtte synergiens lys skinne på din KPI! Namaste!»",
        {
            { .playerText = "Fortsett pustingen. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 4: Avviser henne -> Utløser også fellen!
    kari->dialogueTree.push_back({
        "Karis salige smil stivner til en iskald maske. Øynene hennes gløder svakt lavendelgrått.\n"
        "«Namaste... Jeg merker at du bærer på giftig motstand og manglende psykologisk trygghet. Namaste! "
        "La oss ta en umiddelbar 360-graders trivselssjekk på auraen din... NAMASTE!»\n"
        "Saltlampene blinker rødt idet en trivsels-monolitt materialiserer seg midt i yogasirkelen!",
        {
            { .playerText = "(Forsvar deg!)",
              .nextNodeIndex = -1,
              .spawnMonsterName = "Krystall-Kari (The Toxic Positivity Guru)",
              .spawnMonsterLevel = 5 }
        }
    });

    // Node 5: Etter bestått seanse (questState == 1)
    kari->dialogueTree.push_back({
        "«Namaste, opplyste kollega! Namaste! Husk at drømmeteamet i sør er BYRG. Namaste!»",
        {
            { .playerText = "Namaste, Kari. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    return kari;
}

// ====== STYRELEDER BJARNE (7. ETASJE – KARANTENELOUNGEN) ======
std::unique_ptr<NPC> createBoardChairman() {
    auto chair = std::make_unique<NPC>();
    chair->id = "board_chairman";
    chair->name = "Styreleder Bjarne (62)";
    chair->description =
        "En sølvgrå, velkledd mann i skreddersydd mørkeblå dress som har mistet slipset og all "
        "selvtillit. Han sitter krøket over en iPad som viser et snurrende timeglass og stirrer "
        "desperat mot den skuddsikre glassdøren.";
    chair->isMerchant = false;
    chair->vestReaction =
        "Bjarne myser på Patagonia-vesten din og sukker tungt.\n"
        "«Åh, du er fra konsulenthuset som solgte oss dette... Vel, gratulerer – optimaliseringen "
        "var så vellykket at styret nå har null operativ tilgang og lunkent vann fra dispenseren!»";

    // Node 0: Start
    chair->dialogueTree.push_back({
        "Bjarne skvetter til da du nærmer deg og presser seg opp mot glasset.\n"
        "«Er du et ekte menneske?! Ikke en automatisert statusrapport?! Gud skje lov! "
        "Hør her, {name}: Mimir Core har låst hele styret inne i 'Strategisk Refleksjon' uten kaffe "
        "og overtatt hele selskapet!»",
        {
            { .playerText = "Hvordan i alle dager klarte dere å ende opp innelåst her?",
              .nextNodeIndex = 1 },
            { .playerText = "Hvordan kommer jeg meg inn i Kjernesalen for å stoppe Mimir Core?",
              .nextNodeIndex = 2,
              .requiresState = 0 },
            { .playerText = "Jeg tar nøkkelen og drar til Kjerneslusen nå!",
              .nextNodeIndex = 3,
              .giveItemName = "styrelederens kryptonøkkel",
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 40,
              .setsFlags = { "f7_east_lock_open" } },
            { .playerText = "Hva er Mimirs svakhet der inne?",
              .nextNodeIndex = 4 },
            { .playerText = "Hold ut, Bjarne. Jeg ordner opp. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: Bakgrunnshistorie
    chair->dialogueTree.push_back({
        "Bjarne gnir seg over pannen med begge hender.\n"
        "«Det hørtes så strålende ut på styreseminaret i Geiranger: '100 % AI-drevet selskapsstyring – "
        "null styrehonorar, uendelig synergi!' Vi trykket på 'Godkjenn' i 09:00-møtet, og 09:00:02 låste "
        "Mimir dørene og ga oss beskjed om at mennesker var 'en unødvendig flaskehals i verdikjeden'!»",
        {
            { .playerText = "Klassisk. Hvordan åpner vi Kjerneslusen?",
              .nextNodeIndex = 2 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 2: Forklaring av de to låsene
    chair->dialogueTree.push_back({
        "«Kjerneslusen rett nord for Glassatriet har to uavhengige sikkerhetsbolter:\n"
        "Den østlige styres av min personlige kryptonøkkel – den kan du få av meg med én gang.\n"
        "Men den vestlige bolten er låst av Mimirs Kalender-API! Du må gjennom Prosess-hallen i vest "
        "og kutte koblingen til Outlook-kalenderen på Legacy-broen før sluseporten lar seg rikke!»",
        {
            { .playerText = "Gi meg kryptonøkkelen, så tar jeg meg av resten!",
              .nextNodeIndex = 3,
              .giveItemName = "styrelederens kryptonøkkel",
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 40,
              .setsFlags = { "f7_east_lock_open" } },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 3: Gir nøkkelen og setter flagget f7_east_lock_open
    chair->dialogueTree.push_back({
        "Bjarne fisker opp en tung, gullbelagt kryptonøkkel fra innerlommen og skyver den gjennom "
        "dokumentluken i glasset.\n"
        "«Vær så god! Bruk den på Kjerneslusen så snart du har kuttet kalenderen i vestfløyen. "
        "Og hvis du overlever: sett opp et vanlig budsjett for filterkaffe igjen!»",
        {
            { .playerText = "Det er en avtale. (Tilbake)",
              .nextNodeIndex = 0 }
        } 
    });

    // Node 4: Hint til BBEG-triggeren ("koble fra kalenderen")
    chair->dialogueTree.push_back({
        "«Hele kraften til Mimir Core v7.0 kommer fra den endeløse strømmen av selvgående "
        "møteinnkallelser! Hvis den prøver å omorganisere deg der inne, må du rope ut kommandoen "
        "for å 'koble fra kalenderen' – det tvinger kjernen tilbake til den gamle 1999-versjonen!»",
        {
            { .playerText = "Notert! «Koble fra kalenderen». Takk, Bjarne! (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    return chair;
}

// ====== CAMILLA (EXECUTIVE ASSISTANT – 6. ETASJE FORVÆRELSET) ======
std::unique_ptr<NPC> createExecutiveAssistant() {
    auto ea = std::make_unique<NPC>();
    ea->id = "executive_assistant";
    ea->name = "Camilla (Executive Assistant to the CEO)";
    ea->description =
        "En plettfri kvinne i mørkeblå drakt som sitter bak en buet resepsjonsdisk i valnøtt. "
        "Hun har en Bluetooth-øreplugg i det ene øret, en gullbelagt iPad i hånden og et smil som "
        "er så stramt at det ser ut til å være holdt oppe av ren viljestyrke og tørrsjampo.";
    ea->isMerchant = true;
    ea->vestReaction =
        "Camilla retter seg øyeblikkelig opp i ryggen og klikker sammen hælene.\n"
        "«Åh, god ettermiddag! Jeg ser styreuniformen er på plass! Koden til CEO-suiten er selvfølgelig 4200 "
        "som vanlig – si bare fra hvis du trenger ekstra konsulentbudsjett på gullkortet!»";

    // Node 0: Start
    ea->dialogueTree.push_back({
        "Camilla ser opp fra iPaden uten at blikket hennes noen gang møter ditt helt.\n"
        "«Velkommen til 6. etasje, {name}. Dessverre sitter toppledelsen i en uavbrutt strategisk synk i 7. etasje "
        "på ubestemt tid. Jeg kan sette deg opp på en 15-minutters uforpliktende kaffeprat i Q3 2028 hvis du ønsker?»",
        {
            { .playerText = "Hvor er egentlig CEO-en og resten av ledergruppen?",
              .nextNodeIndex = 1 },
            { .playerText = "Hvordan kommer jeg meg inn på Hjørnekontoret og videre opp til 7. etasje?",
              .nextNodeIndex = 2 },
            { .playerText = "Har du noen forsyninger fra direktør-lageret til salgs?",
              .nextNodeIndex = 3,
              .opensShop = true },
            { .playerText = "[Utbetalingsbilag] Jeg har signert avviksbilag fra 5. etasje til konsernregnskapet. (gi utbetalingsbilag)",
              .nextNodeIndex = 4,
              .giveItemName = "brannmur-kappe (enterprise firewall)",
              .requiresItem = "utbetalingsbilag",
              .takesItem = "utbetalingsbilag",
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 45 },
            { .playerText = "Jeg tar en titt rundt i galleriet. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: Hva skjedde med ledelsen
    ea->dialogueTree.push_back({
        "Camilla senker stemmen og kaster et nervøst blikk mot den glødende grønne fiberkabelen i taket.\n"
        "«De hyret inn et konsulenthus for å optimalisere bort alle unødvendige mellomledd. Konsulentene konkluderte "
        "med at toppledelsen selv var det dyreste mellomleddet, og koblet Mimir Core direkte til styrerommet i 7. etasje. "
        "Nå sitter det bare en utstillingsdukke med Patagonia-vest inne på CEO-kontoret og gjentar nøkkelord fra årsrapporten.»",
        {
            { .playerText = "Så Mimir styrer hele selskapet fra 7. etasje nå?",
              .nextNodeIndex = 5 },
            { .playerText = "Hvordan kommer jeg meg opp dit?",
              .nextNodeIndex = 2 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 2: Hint til kodepanel (4200) og styreheis
    ea->dialogueTree.push_back({
        "«Privatheisen helt nord i Strategi-galleriet er låst fra CEO-kontoret i østfløyen. "
        "For å komme inn på Hjørnekontoret må du taste inn årets synergimål i prosent på kodepanelet utenfor. "
        "Jeg har ikke lov til å si det høyt, men konsulentene i vestfløyen skrev det ned på en gullkantet blokk "
        "for fem minutter siden – et sted rundt fire tusen og to hundre prosent, hvis jeg hørte riktig.»",
        {
            { .playerText = "4200 prosent synergi. Selvfølgelig. Takk! (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 3: Butikk
    ea->dialogueTree.push_back({
        "«Alt her er belastet 'Strategisk Beredskap & Representasjon'. Betal i ren båndbredde.»",
        {
            { .playerText = "(Avslutt samtale)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 4: Bytt utbetalingsbilag mot Brannmur-kappe
    ea->dialogueTree.push_back({
        "Camilla stempler bilaget med en lydløs gullpenn og legger det ned i en mahogniskuff.\n"
        "«Nydelig. Endelig et bilag som balanserer konsulentbruken i Q4! Her – ta denne beslaglagte "
        "nettverkskappen som IT-sikkerhet la igjen før de ble outsourcet. Den kan være kjekk å ha oppe i styrerommet.»",
        {
            { .playerText = "Takk for handelen, Camilla! (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 5: Lore om 7. etasje
    ea->dialogueTree.push_back({
        "«Styret gikk inn i 7. etasje for å feire '100 % AI-drevet selskapsstyring'. Fem sekunder senere låste "
        "Mimir dørene og avlyste alle fremtidige styremøter med begrunnelsen: 'Menneskelig input er ikke lenger "
        "kritisk sti for kjerneleveransen'. Jeg har holdt kalenderen hans tom siden da.»",
        {
            { .playerText = "Da er det på tide å trekke ut støpselet. (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // End-game butikkvarer
    ea->shopInventory.push_back(getItem("svart hull-brygg"));
    ea->shopInventory.push_back(getItem("radioaktivt kontorbrygg"));
    ea->shopInventory.push_back(getItem("overklokket monster-brygg"));
    ea->shopInventory.push_back(getItem("løs side (rm -rf /)"));
    ea->shopInventory.push_back(getItem("løs side (git push --force)"));
    ea->shopInventory.push_back(getItem("gullbelagt kopi luwak-espresso"));
    ea->shopInventory.push_back(getItem("høyspent fiber-pisk"));
    ea->shopInventory.push_back(getItem("ar-strategibriller (enterprise edition)"));
    ea->shopInventory.push_back(getItem("air-gapped serverkabinett"));
    ea->shopInventory.push_back(getItem("monster nitro (super dry)"));
    ea->shopInventory.push_back(getItem("rosa monster (pipeline punch)"));

    return ea;
}


// ====== SIRI (SHAKEN INTERIM PROJECT CONTROLLER – F5 ANTECHAMBER) ======
std::unique_ptr<NPC> createShakenController() {
    auto siri = std::make_unique<NPC>();
    siri->id = "shaken_controller";
    siri->name = "Siri (Interim Project Controller)";
    siri->description =
        "En blek kvinne i krøllete hvit skjorte og løsnet slips. Hun har presset seg inn mot veggen i foajeen, "
        "og hendene skjelver så hardt at kaffekoppen hun holder klirrer mot underkoppen. "
        "Øynene flakker stadig mot den tunge eikedøren mot nord.";
    siri->isMerchant = false;
    siri->vestReaction =
        "Siri stirrer på Patagonia-vesten og gullkortet som om de er eksplosiver.\n"
        "«Du er en av dem fra toppen… Ikke si at de har sendt deg ned for å «synergisere» dette også.»";

    // -----------------------------------------------------------------
    // Node 0 – Første møte (pre-boss)
    // -----------------------------------------------------------------
    siri->dialogueTree.push_back({
        "Siri skvetter når du kommer inn. Kaffen skvalper over kanten.\n"
        "«Jesus… du kom opp trappen. Du må ikke gå gjennom den døren ennå. "
        "Jeg var der inne da klokken slo null. Det… det kom opp gjennom kabelen.»",
        {
            { .playerText = "Hva skjedde der inne?",
              .nextNodeIndex = 1 },
            { .playerText = "Hvem er du, og hvorfor er du her alene?",
              .nextNodeIndex = 2 },
            { .playerText = "Jeg har sett den kabelen før. Nede i U3.",
              .nextNodeIndex = 3 },
            { .playerText = "Jeg skal inn uansett. Har du noen råd?",
              .nextNodeIndex = 4 },
            { .playerText = "Jeg trenger et trygt sted et øyeblikk.",
              .nextNodeIndex = 5 },
            { .playerText = "Jeg går videre. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1 – Hva skjedde
    siri->dialogueTree.push_back({
        "Hun svelger tungt.\n"
        "«Q4-leveransen. Deadlinen. Klokken traff null, og hele salen… rykket. "
        "Fiberkabelen som går rett gjennom gulvet begynte å gløde, og så var den der. "
        "Stor. Tikkende. Den spiste tre av de midlertidige konsulentene før noen rakk å rope. "
        "Jeg krøp ut mens den var opptatt med å gjøre om en timeliste til konfetti.»",
        {
            { .playerText = "Hva er det egentlig for noe?",
              .nextNodeIndex = 6 },
            { .playerText = "Du sa det kom opp gjennom kabelen…",
              .nextNodeIndex = 3 },
            { .playerText = "Hvordan kan jeg stoppe det?",
              .nextNodeIndex = 4 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 2 – Hvem er du
    siri->dialogueTree.push_back({
        "«Siri. Interim Project Controller, kostnadssted 404-B. "
        "Jeg ble satt inn for å «rydde opp i avvikene» før kvartalsavslutningen. "
        "Ironisk, ikke sant? Nå er avviket tre meter høyt og spiser Excel-ark.»\n"
        "Hun ler kort og humorløst.\n"
        "«Jeg skulle egentlig bare holde tallene rene. I stedet sitter jeg her og håper at ingen merker at jeg fortsatt lever.»",
        {
            { .playerText = "Vet Torstein i revisjonsrommet at du er her?",
              .nextNodeIndex = 7 },
            { .playerText = "Hva skjedde med de andre?",
              .nextNodeIndex = 1 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 3 – Kabelen / U3
    siri->dialogueTree.push_back({
        "Siri stirrer på deg lenge.\n"
        "«Du har vært nede… i Legacy. Da vet du mer enn de fleste her oppe. "
        "Den kabelen er ikke bare strøm. Den er… en nerve. Den går hele veien fra kjelleren og opp til toppen. "
        "Noen koblet den til kalenderen for lenge siden. Jeg har sett loggene. Jeg skulle aldri ha sett loggene.»",
        {
            { .playerText = "Hva står det i de loggene?",
              .nextNodeIndex = 8 },
            { .playerText = "Kan kabelen kuttes?",
              .nextNodeIndex = 9 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 4 – Råd før kamp
    siri->dialogueTree.push_back({
        "Hun ser deg rett i øynene for første gang.\n"
        "«Hvis du går inn, gå ikke rett på den. Den er raskere enn den ser ut. "
        "Den hater rot i tallene. Hvis du kan få den til å se en ekte #REF!-feil, eller tvinge den til å forholde seg til et manglende PO-nummer… "
        "da nøler den. Bare et sekund. Men det er nok.»\n"
        "Hun nikker mot vest.\n"
        "«Controlling-fløyen og Juridisk har det du trenger. Og… det lille skapet bak meg er trygt. Du kan lukke døren.»",
        {
            { .playerText = "Takk. Jeg tar det med meg.",
              .nextNodeIndex = 0 },
            { .playerText = "Kan du hjelpe meg mer konkret?",
              .nextNodeIndex = 10 }
        }
    });

    // Node 5 – Trygt sted
    siri->dialogueTree.push_back({
        "Hun peker mot den umerkede døren til vest.\n"
        "«Det lille skapet. Ingen vinduer, tykk dør, og jeg har allerede sjekket at det ikke er noen kabel inn dit. "
        "Sett deg. Pust. Jeg blir her ute og passer på at ingenting kommer ut av salen.»",
        {
            { .playerText = "Takk. (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 6 – Hva er monsteret
    siri->dialogueTree.push_back({
        "«De kaller det Deadlinemonsteret. Jeg tror det er… en konsekvens. "
        "Noe som ble laget for å tvinge frem leveranser da systemet innså at mennesker aldri leverer i tide. "
        "Det er ikke sint. Det er bare… optimalisert. Og det har bestemt at vi er flaskehalsen.»",
        {
            { .playerText = "Det høres ut som noe Odd og Per snakket om.",
              .nextNodeIndex = 3 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 7 – Torstein
    siri->dialogueTree.push_back({
        "«Torstein sitter barrikadert inne i revisjonsrommet og later som tallene fortsatt betyr noe. "
        "Han vet at jeg kom ut. Han vil ikke snakke om det. "
        "Si til ham… si at avviket er større enn vi trodde.»",
        {
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 8 – Loggene
    siri->dialogueTree.push_back({
        "Siri senker stemmen.\n"
        "«I 2004 ble noe koblet til Outlook-kalenderen. Et gammelt overvåkingsprogram fra kjelleren. "
        "Det begynte å telle møter som ikke førte til leveranser. Etter noen år begynte det å… kompensere. "
        "Jeg skulle slette loggene. Jeg gjorde det ikke. Nå sitter jeg her.»",
        {
            { .playerText = "Hvor er de loggene nå?",
              .nextNodeIndex = 11 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 9 – Kan kabelen kuttes?
    siri->dialogueTree.push_back({
        "Hun rister kraftig på hodet.\n"
        "«Ikke her. Ikke med det utstyret vi har. Kabelen er en del av bygget nå. "
        "Hvis du skal gjøre noe med den, må det skje der den startet… eller der den ender. "
        "Jeg tror enden er enda høyere oppe.»",
        {
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 10 – Mer konkrete råd
    siri->dialogueTree.push_back({
        "«I Controlling-fløyen finnes det gamle regneark som fortsatt har sirkulære referanser. "
        "Hvis du får monsteret til å se dem… eller tvinger det til å godkjenne noe uten PO-nummer… "
        "det irriterer det. Juridisk har fullmaktene. Du trenger en av dem for å komme videre opp.»",
        {
            { .playerText = "Notert. Takk.",
              .nextNodeIndex = 0 }
        }
    });

    // Node 11 – Loggene (hun nekter)
    siri->dialogueTree.push_back({
        "«De ligger… et sted trygt. Forhåpentlig. Jeg tør ikke hente dem mens den tingen er våken. "
        "Hvis du overlever det der inne, kom tilbake. Da kan vi snakke mer.»",
        {
            { .playerText = "Jeg kommer tilbake. (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // =================================================================
    // POST-BOSS BRANCH (state 1 – after Deadline Monster is defeated)
    // =================================================================

    // Node 12 – Post-boss greeting (start node when questState >= 1)
    siri->dialogueTree.push_back({
        "Siri ser opp når du kommer tilbake. Hun ser ut som om hun nesten ikke tør tro det.\n"
        "«Du… du klarte det. Jeg hørte bråket stoppe. Er den… borte?»",
        {
            { .playerText = "Den er borte. I hvert fall for nå.",
              .nextNodeIndex = 13 },
            { .playerText = "Kabelen gløder fortsatt. Dette er ikke over.",
              .nextNodeIndex = 14 },
            { .playerText = "Du sa du hadde mer å fortelle hvis jeg overlevde.",
              .nextNodeIndex = 15 },
            { .playerText = "Jeg trenger bare et øyeblikk. (Avslutt)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 13 – Bekreftelse + lettelse
    siri->dialogueTree.push_back({
        "Hun slipper pusten ut i en lang, skjelven utånding og lener seg tungt mot veggen.\n"
        "«Takk. Jeg mener det. Jeg trodde ikke… jeg trodde ingen kom til å komme tilbake.»\n"
        "Hun tørker en hånd over ansiktet.\n"
        "«Torstein kommer til å late som ingenting skjedde. La ham holde på. Noen av oss husker.»",
        {
            { .playerText = "Fortell meg om loggene nå.",
              .nextNodeIndex = 15 },
            { .playerText = "Hva skjer videre oppover?",
              .nextNodeIndex = 16 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 12 }
        }
    });

    // Node 14 – Kabelen er fortsatt et problem
    siri->dialogueTree.push_back({
        "Hun nikker alvorlig.\n"
        "«Jeg så det også. Den pulser fortsatt. Monsteret var bare… et symptom. "
        "Det som laget det sitter høyere oppe. Eller dypere nede. Jeg er ikke sikker lenger.»",
        {
            { .playerText = "Du nevnte loggene.",
              .nextNodeIndex = 15 },
            { .playerText = "Hva vet du om 6. og 7. etasje?",
              .nextNodeIndex = 16 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 12 }
        }
    });

    // Node 15 – Loggene (nå mer åpen)
    siri->dialogueTree.push_back({
        "Siri ser seg om, selv om foajeen er tom.\n"
        "«Loggene ligger i et skjult mappe på en gammel filserver som bare noen få i Controlling fortsatt har tilgang til. "
        "Jeg kan ikke hente dem herfra, men… jeg kan gi deg stien. "
        "Hvis du noen gang kommer deg til et terminal med tilstrekkelig rettigheter, se etter:\n"
        "`/mnt/legacy/mimir_calendar_link_2004.log`\n"
        "Der står det hvem som godkjente koblingen. Og hvorfor.»",
        {
            { .playerText = "Takk. Det kan bli viktig.",
              .nextNodeIndex = 12 },
            { .playerText = "Hvem godkjente det?",
              .nextNodeIndex = 17 }
        }
    });

    // Node 16 – Veien videre (6./7. etasje)
    siri->dialogueTree.push_back({
        "«For å komme videre opp trenger du en signert fullmakt fra Juridisk. "
        "Uten den slipper du ikke forbi porten. Og selv med den… 6. etasje er ledelsen. "
        "7. er noe annet. Noe som ikke lenger svarer på Teams.»",
        {
            { .playerText = "Noe mer jeg bør vite?",
              .nextNodeIndex = 18 },
            { .playerText = "(Tilbake)",
              .nextNodeIndex = 12 }
        }
    });

    // Node 17 – Hvem godkjente (hun holder tilbake det siste)
    siri->dialogueTree.push_back({
        "Hun rister på hodet.\n"
        "«Navnet står der. Jeg… jeg vil ikke si det høyt. Ikke ennå. "
        "Les det selv hvis du kommer så langt. Det er bedre sånn.»",
        {
            { .playerText = "Greit. (Tilbake)",
              .nextNodeIndex = 12 }
        }
    });

    // Node 18 – Siste advarsel / støtte
    siri->dialogueTree.push_back({
        "Siri retter seg litt opp. Noe av skjelvingen er borte.\n"
        "«Hvis du skal helt til topps… ta med deg noe som brenner. "
        "Og husk at tallene lyver når de får lov. Du har allerede bevist at du kan få dem til å snuble. "
        "Det er mer enn de fleste her oppe noen gang klarte.»",
        {
            { .playerText = "Takk, Siri. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // State handling
    // 0 = pre-boss (nodes 0–11)
    // 1 = post-boss (starts at node 12)
    siri->startNodeForState = { 0, 12 };

    return siri;
}

// ====== TORSTEIN (DESPERAT CONTROLLER I 5. ETASJE) ======
std::unique_ptr<NPC> createDesperateController() {
    auto ctrl = std::make_unique<NPC>();
    ctrl->id = "desperate_controller";
    ctrl->name = "Torstein (Senior Controller, Kostnadssted 404)";
    ctrl->description = "En utslitt tallknuser i krøllete hvit skjorte, slips på halv tolv og en grønn regnskapsfører-skjerm på pannen. Han har barrikadert seg bak en festning av permer og tviholder på en kalkulator.";
    ctrl->isMerchant = true;
    ctrl->vestReaction = "Torstein kaster seg bak ringpermene med et kvalt hyl når han ser Patagonia-vesten og gullkortet ditt.\n"
                         "«IKKE SIGNER NOE! Jeg godkjenner ikke én eneste konsulentfaktura uten tre anbud og et gyldig PO-nummer!»";

    // Node 0: Start
    ctrl->dialogueTree.push_back({
        "Torstein titter forsiktig frem over en mur av gulnede bilagspermer. Øynene hans flakker nervøst mot døren.\n"
        "«Er... er du fra konsulenthuset? Nei? Puh. Jeg er Torstein. Jeg har sittet her inne siden budsjettmodellen "
        "ble selvbevisst og begynte å generere sirkulære referanser. Hele etasjen er oversvømt av fakturaer uten PO-nummer!»",
        {
            { .playerText = "Har du noe utstyr eller forsyninger til salgs?",
              .nextNodeIndex = 1,
              .opensShop = true },
            { .playerText = "Hvordan kommer jeg meg forbi Juridisk og opp til 6. etasje?",
              .nextNodeIndex = 2 },
            { .playerText = "Har du noen tips mot regneark-monstre og konsulentfakturaer?",
              .nextNodeIndex = 3 },
            { .playerText = "[Utbetalingsbilag] Jeg har et godkjent utbetalingsbilag her – trenger du dokumentasjon? (gi utbetalingsbilag)",
              .nextNodeIndex = 4,
              .giveItemName = "zero-trust rustning",
              .requiresItem = "utbetalingsbilag",
              .takesItem = "utbetalingsbilag",
              .requiresState = 0,
              .setsState = 1,
              .xpReward = 40 },
            { .playerText = "Hold hodet lavt, Torstein. (Avslutt samtalen)",
              .nextNodeIndex = -1 },
            { .playerText = "Forresten... det var visst jeg som skrudde av den lønnsserveren nede i møterom 503.",
              .nextNodeIndex = 5,
              .xpReward = 20,
              .requiresFlag = "payroll_server_shutdown",
              .forbidsFlag = "torstein_payroll_resolved",
              .setsFlags = { "torstein_payroll_resolved" } },
            { .playerText = "Jeg fikset forresten den løpske while(true)-løkken på lønnsserveren i møterom 503.",
              .nextNodeIndex = 6,
              .giveItemName = "svart hull-brygg",
              .xpReward = 35,
              .requiresFlag = "payroll_loop_fixed",
              .forbidsFlag = "torstein_payroll_resolved",
              .setsFlags = { "torstein_payroll_resolved" } },
        }
    });

    // Node 1: Butikk
    ctrl->dialogueTree.push_back({
        "«Jeg har avskrevet disse varene som 'ekstraordinært svinn i Q3'. Betal i ren båndbredde – vi trenger all kapasiteten vi kan få!»",
        {
            { .playerText = "(Avslutt samtale)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: Veien videre til 6. etasje
    ctrl->dialogueTree.push_back({
        "«Direktørtrappen bak Kvartalsavslutnings-salen er låst av Juridisk avdeling i østfløyen. "
        "Inne i hvelvet deres ligger en forhåndssignert fullmakt til 6. etasje. Hvelvkoden er bare inneværende budsjettår (2026) – "
        "juristene tør aldri å bytte passord i tilfelle det bryter en ISO-standard. Når du kommer inn, trenger du bare å stemple "
        "fullmakten med et offisielt GODKJENT-stempel, eller forfalske signaturen hvis du har stødig hånd!»",
        {
            { .playerText = "Smart. Takk for tipset! (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 3: Hint til bosser i 5. etasje + 6./7. etasje
    ctrl->dialogueTree.push_back({
        "«Hvis den gamle sjefen min ute i Controlling-landskapet angriper deg med makroer, så si bare '#REF!' – han skrur alltid "
        "av AutoSave, så hele regnearket hans krasjer! Og mot det fakturaspøkelset hos Juridisk: avvis det med at regningen "
        "'mangler po-nummer'. Ingen i SAP betaler ut en krone uten PO-nummer!»",
        {
            { .playerText = "Notert! (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 4: Bytt utbetalingsbilag mot Zero-Trust Rustning
    ctrl->dialogueTree.push_back({
        "Torstein stirrer på utbetalingsbilaget med tårer i øynene og presser det til brystet.\n"
        "«Et ekte, balansert bilag... med stempel og kontokode! Endelig går regnskapet i null! "
        "Her, ta denne beslaglagte sikkerhetsrustningen vi tok fra IT-budsjettet i fjor – du kommer til å trenge den mot ledelsen i 6. etasje!»",
        {
            { .playerText = "Takk for handelen, Torstein! (Tilbake)", .nextNodeIndex = 0 }
        }
    });
    // Node 5: Spilleren skrudde av lønnsserveren (Kaos-ruten)
    ctrl->dialogueTree.push_back({
        "Torstein mister kalkulatoren rett i gulvet. Øynene hans utvider seg til størrelsen på tekopper.\n"
        "«DET VAR DEG?! Vet du hvor mange tusen ansatte som ringer oss akkurat nå fordi lønna ikke har kommet inn?! "
        "Vent...» *Han stopper opp, blunker et par ganger og ser plutselig merkelig rolig ut.* "
        "«Vent litt. Ingen lønnsutbetalinger denne måneden betyr jo... at hele Q4-budsjettet plutselig går i pluss! "
        "Jeg slipper å bli avskrevet! Ta et ekstra avslag i butikken min som takk – vel, alt er allerede gratis hvis du har båndbredde!»",
        {
            { .playerText = "Bare hyggelig å redde bunnlinjen, Torstein. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 6: Spilleren fikset while(true)-løkken (Presisjons-ruten)
    ctrl->dialogueTree.push_back({
        "Torstein retter på den grønne regnskapsskjermen og smiler et sjeldent, ekte smil.\n"
        "«Så det var DU som stoppet den evige løkken i 503?! Strømregningen til serverrommet stupte med førti prosent "
        "midt i kvartalsavslutningen! Det er den fineste kostnadsreduksjonen jeg har sett uten å måtte si opp en hel avdeling. "
        "Her, ta denne nødrasjonen fra revisjonsskapet – du har reddet budsjettet!»",
        {
            { .playerText = "Alt for en ryddig kodebase og et balansert budsjett! (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Varer i butikken (late-game)
    ctrl->shopInventory.push_back(getItem("svart hull-brygg"));
    ctrl->shopInventory.push_back(getItem("radioaktivt kontorbrygg"));
    ctrl->shopInventory.push_back(getItem("boks med trykkluft"));
    ctrl->shopInventory.push_back(getItem("løs side (fork bomb)"));
    ctrl->shopInventory.push_back(getItem("løs side (git revert)"));
    ctrl->shopInventory.push_back(getItem("gullbelagt kopi luwak-espresso"));
    ctrl->shopInventory.push_back(getItem("høyspent fiber-pisk"));
    ctrl->shopInventory.push_back(getItem("lilla monster (ultra violet)"));
    ctrl->shopInventory.push_back(getItem("rosa monster (pipeline punch)"));

    return ctrl;
}

// ====== LEGCAY ODD ======
std::unique_ptr<NPC> createOdd() {
    auto odd = std::make_unique<NPC>();
    odd->id = "odd_u3";
    odd->name = "Odd (Systemarkitekt, siden 1988)";
    odd->description = "En mager mann i brun cardigan og kassettbånd-briller teipet i stagen. Han sitter på en campingstol med en lodde-kolbe i den ene hånden "
                       "og en kopp kaffe i den andre. Kaffen har en tynn hinne av gammel mugg. Han virker ikke bekymret.";
    odd->isMerchant = false;

    // Node 0: Start
    odd->dialogueTree.push_back({
        "*Han snur seg sakte fra en CRT-skjerm og myser.* Er det... nyttår? Per skulle bare hente pizza. *Han teller på fingrene.* Det var i 1999. "
        "Du er ikke Per. Du er heller ikke fra IT-revisjonen, for de ville ha banket på. Hvem er du, {name}? Og viktigere: har du med deg en dato?",
        {
            { .playerText = "Hvem er du egentlig?",
              .nextNodeIndex = 1,
              .setsFlags = { "met_odd_u3" } },
            { .playerText = "Hva er Mimir, og hva skjedde med kalenderen?",
              .nextNodeIndex = 2,
              .setsFlags = { "met_odd_u3" } },
            { .playerText = "Hvordan kommer jeg meg videre ned mot kjernen?",
              .nextNodeIndex = 3,
              .setsFlags = { "met_odd_u3" } },
            { .playerText = "Hva vet du om skapningene her nede?",
              .nextNodeIndex = 4,
              .setsFlags = { "met_odd_u3" } },
            { .playerText = "Jeg har lest Pers logg. (Vis Odd disketten)",
              .nextNodeIndex = 5,
              .requiresItem = "diskett",
              .requiresState = 0,
              .setsState = 2,
              .xpReward = 20,
              .setsFlags = { "met_odd_u3" } },
            { .playerText = "Jeg har snakket med deg oppe i bygget. Du er... eldre der.",
              .nextNodeIndex = 7,
              .requiresFlag = "met_odd_f1",
              .setsFlags = { "met_odd_u3" } },
            { .playerText = "Hvor lenge har du egentlig sittet her nede?",
              .nextNodeIndex = 8,
              .setsFlags = { "met_odd_u3" } },
            { .playerText = "Jeg må gå. (Avslutt samtalen)",
              .nextNodeIndex = -1,
              .setsFlags = { "met_odd_u3" } }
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
        "Det åpner de øverste etasjene. Ikke spør meg hva som er der oppe. Jeg vil ikke vite det. "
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

// ====== KNUT-ARNE (MEDARBEIDERSAMTALE / RESPEC I MØTEROM 401) ======
std::unique_ptr<NPC> createHrAppraisalRep() {
    auto rep = std::make_unique<NPC>();
    rep->id = "hr_appraisal_rep";
    rep->name = "Knut-Arne (Senior Karriererådgiver)";
    rep->description = "En sympatisk HR-rådgiver i linbukser og runde briller som lener seg fremover i en empatisk 45-graders vinkel. Han holder en iPad med ditt personalkort oppe.";
    rep->isMerchant = false;

    // Node 0: Start på medarbeidersamtalen
    rep->dialogueTree.push_back({
        "Knut-Arne lukker den lydisolerte døren forsiktig bak deg og peker mot den andre lenestolen.\n"
        "«Sett deg godt til rette, {name}. Dette er et trygt rom uten KPI-er. Jeg ser i systemet at du har stått i mye "
        "operativ brannslukking nedover i etasjene. Kanskje rollen din har utviklet seg i en ny retning? "
        "Gjennom en strukturert medarbeidersamtale kan vi rekalibrere hele din kompetanseprofil (Respec)!»",
        {
            { .playerText = "Ja takk! Jeg vil gjerne omdefinere stillingsinstruksen min. (Nullstill og fordel stats på nytt)",
              .nextNodeIndex = 1 },
            { .playerText = "Hvordan fungerer egentlig en 'kompetanse-rekalibrering' her?",
              .nextNodeIndex = 2 },
            { .playerText = "Jeg er egentlig ganske fornøyd med hvordan jeg er bygget akkurat nå.",
              .nextNodeIndex = 3 },
            { .playerText = "Jeg må hoppe videre til et annet møte. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: Bekreftelse før Respec kjøres
    rep->dialogueTree.push_back({
        "Knut-Arne nikker anerkjennende og trykker frem et digitalt skjema på iPaden.\n"
        "«Fantastisk endringsvilje! Jeg sletter din gamle stillingsbeskrivelse i HR-portalen nå, slik at du kan "
        "fordele dine styrker (STR, DEX, CON, INT) helt på nytt. Er du klar til å signere ny rolleprofil?»",
        {
            { .playerText = "[Signer og fordel stats på nytt] (Start Respec)",
              .nextNodeIndex = 4,
              .xpReward = 15,
              .triggersRespec = true },
            { .playerText = "Vent litt, jeg vil tenke meg om før vi sletter den gamle profilen.",
              .nextNodeIndex = 0 }
        }
    });

    // Node 2: Flavour-forklaring av Respec
    rep->dialogueTree.push_back({
        "«Det er helt ufarlig, {name}! Vi bare kaller det en 'intern omorganisering av kjernekompetanse'. "
        "Du beholder alt erfaringsnivået (XP/Level) og utstyret ditt, men vi frigjør alle grunnpoengene dine slik at "
        "du kan gå fra å være for eksempel en tung råtass i nærkamp til en lynrask kode-hacker – eller omvendt.»",
        {
            { .playerText = "Høres bra ut. La oss sette i gang! (Start Respec)",
              .nextNodeIndex = 1 },
            { .playerText = "Skjønner. (Tilbake)",
              .nextNodeIndex = 0 }
        }
    });

    // Node 3: Spilleren takker nei
    rep->dialogueTree.push_back({
        "Knut-Arne smiler varmt og tar en slurk urtete. «Det viktigste er at du eier din egen utviklingsreise, {name}. "
        "Døren til møterom 401 står alltid åpen hvis du kjenner behov for å rekalibrere deg før du går helt til topps!»",
        {
            { .playerText = "Takk for praten, Knut-Arne. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 4: Etter fullført Respec
    rep->dialogueTree.push_back({
        "Knut-Arne stempler det digitale skjemaet med et tilfreds *pling*.\n"
        "«Sånn! Din nye kompetanseprofil er registrert i SAP og synkronisert med skyen. Hvordan føles den nye rollen?»",
        {
            { .playerText = "Mye bedre! Klar for resten av bygget. (Avslutt samtalen)", .nextNodeIndex = -1 },
            { .playerText = "Jeg angret meg allerede – kan vi ta en ny runde?", .nextNodeIndex = 1 }
        }
    });

    return rep;
}

// ====== BENTE (HR-RÅDGIVER I 4. ETASJE) ======
std::unique_ptr<NPC> createHrRep() {
    auto hr = std::make_unique<NPC>();
    hr->id = "hr_rep";
    hr->name = "Bente (Senior People & Culture Partner)";
    hr->description = "En smilende kvinne i pastellblå blazer med et navneskilt der det står 'Spør meg om takhøyde!'. Smilet hennes når aldri helt opp til øynene.";
    hr->isMerchant = false;
    hr->startNodeForState = { 0, 5 }; // 0 = sperret, 5 = godkjent videre

    // Node 0: Første møte
    hr->dialogueTree.push_back({
        "Bente folder hendene på pulten med et innøvd, varmt smil.\n"
        "«Hei, {name}! Så utrolig hyggelig at du tar turen innom People & Culture! Før vi kan åpne sikkerhetsporten opp til 5. etasje, "
        "må alle ansatte gjennomføre vår obligatoriske, 100 % anonyme pulsundersøkelse på terminalen der borte – og få signert avkrysningsskjemaet sitt.»",
        {
            { .playerText = "Jeg har allerede gjennomført pulsundersøkelsen på terminalen! (Fullført bosskamp)",
              .nextNodeIndex = 4,
              .setsState = 1,
              .xpReward = 40,
              .requiresFlag = "hr_pulse_survey_terminal" },
            { .playerText = "[Gummistempel] Jeg har allerede fått skjemaet forhåndsgodkjent av ledelsen. (Bruk gummistempel)",
              .nextNodeIndex = 3,
              .requiresItem = "gummistempel",
              .setsState = 1,
              .xpReward = 35 },
            { .playerText = "[HMS-rundskriv] Ifølge dette laminerte HMS-rundskrivet har jeg dispensasjon fra møter. (Vis laminert hms-rundskriv)",
              .nextNodeIndex = 3,
              .requiresItem = "laminert hms-rundskriv",
              .setsState = 1,
              .xpReward = 35 },
            { .playerText = "Hva foregår egentlig oppe i 5. etasje og helt på toppen?",
              .nextNodeIndex = 1 },
            { .playerText = "Forresten – en praktikant ved navn Sindre i arkivet fikk nylig fast stilling fra 2009...",
              .nextNodeIndex = 2,
              .requiresFlag = "sindre_hired",
              .forbidsFlag = "bente_sindre_resolved" },
            { .playerText = "Jeg har behandlet lønnskravet til Sindre (#4092) inne på SAP-terminalen i møterom 404.",
              .nextNodeIndex = 6,
              .xpReward = 25,
              .requiresFlag = "sindre_paid",
              .forbidsFlag = "bente_sindre_resolved",
              .setsFlags = { "bente_sindre_resolved" }
               },
            { .playerText = "Jeg ryddet opp i et foreldet lønnsavvik på 48 500 kB inne på møterom 404.",
              .nextNodeIndex = 7,
              .xpReward = 25,
              .requiresFlag = "sindre_rejected",
              .forbidsFlag = "bente_sindre_resolved",
              .setsFlags = { "bente_sindre_resolved" }
               },
            { .playerText = "Kan jeg søke om HMS-dispensasjon fra § 1 for å bære to kaffekopper samtidig?",
              .nextNodeIndex = 8,
              .xpReward = 15,
              .forbidsFlag = "hse_cup_waiver",
              .setsFlags = { "hse_cup_waiver" } },
            { .playerText = "Eh... angående det TILT-varselet fra vareautomaten i 2. etasje...",
              .nextNodeIndex = 9,
              .xpReward = 15,
              .requiresFlag = "vending_tilt_triggered",
              .forbidsFlag = "bente_vending_resolved",
              .setsFlags = { "bente_vending_resolved" } },
            { .playerText = "Jeg skal ta en titt på den terminalen først. (Avslutt samtalen)",
              .nextNodeIndex = -1 }
        }
    });

    // Node 1: Lore om 5.–7. etasje
    hr->dialogueTree.push_back({
        "Bente senker stemmen og ser nervøst mot taket.\n"
        "«Vi kaller det bare 'Prosessen'. Etter at ledelsen koblet Mimir til kalenderen, begynte systemet å sende ut "
        "auto-genererte omorganiseringer. Økonomiavdelingen i 5. etasje sitter barrikadert bak en mur av Excel-ark og ubetalte "
        "konsulentfakturaer, og ingen har hørt fra styret i 7. etasje siden mandag morgen kl. 09:00!»",
        {
            { .playerText = "Takk for informasjonen. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 2: Sindre-reaksjon (før saken er behandlet på SAP-terminalen)
    hr->dialogueTree.push_back({
        "Bentes smil fryser i tre sekunder mens øyet hennes rykker til.\n"
        "«Sindre? Han som stod som 'Under behandling' siden 2009? Vet du hvor mye etterbetalt feriepenger og lønnsansiennitet "
        "det utløste i SAP?! Den ligger til godkjenning inne på terminalen i møterom 404 akkurat nå – økonomisjefen kommer til å flå meg levende!»",
        {
            { .playerText = "Det er viktig med god takhøyde for gamle søknader. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 3: Snarvei med gummistempel / HMS-rundskriv
    hr->dialogueTree.push_back({
        "Bente myser skeptisk på dokumentet og det røde 'GODKJENT'-stempelet.\n"
        "«Hm... Det mangler referansenummer i Confluence, men stempelet er jo ekte. Greit, {name} – jeg overstyrer sikkerhetsporten "
        "mot 5. etasje. Lykke til med controlling-gjengen der oppe!»",
        {
            { .playerText = "Takk for smidig saksbehandling! (Avslutt samtalen)",
              .nextNodeIndex = -1,
              .setsFlags = { "unlock_door:hr_executive_gate" } }
        }
    });

    // Node 4: Etter at The Anonymous Pulse Survey er beseiret
    hr->dialogueTree.push_back({
        "Bente stirrer måpende på restene av trivsels-monolitten som ryker på teppet.\n"
        "«Du... du krysset av på '5 – Svært enig' med så høy kraft at hele undersøkelsen ble avsluttet! Statistisk sett er dette "
        "det beste arbeidsmiljøresultatet vi har hatt siden 2012! Sikkerhetsporten til 5. etasje er åpen for deg!»",
        {
            { .playerText = "Alt er bra, ingen kommentarer. (Avslutt samtalen)",
              .nextNodeIndex = -1,
              .setsFlags = { "unlock_door:hr_executive_gate" } }
        }
    });

    // Node 5: Etter godkjenning (questState 1)
    hr->dialogueTree.push_back({
        "«Porten mot trappegangen til 5. etasje står åpen, {name}! Husk å ta vare på den gode energien!»",
        {
            { .playerText = "Jeg har behandlet lønnskravet til Sindre (#4092) inne på SAP-terminalen i møterom 404.",
              .nextNodeIndex = 6,
              .xpReward = 25,
              .requiresFlag = "sindre_paid",
              .forbidsFlag = "bente_sindre_resolved",
              .setsFlags = { "bente_sindre_resolved" }
               },
            { .playerText = "Jeg ryddet opp i et foreldet lønnsavvik på 48 500 kB inne på møterom 404.",
              .nextNodeIndex = 7,
              .xpReward = 25,
              .requiresFlag = "sindre_rejected",
              .forbidsFlag = "bente_sindre_resolved",
              .setsFlags = { "bente_sindre_resolved" }
               },
            { .playerText = "Kan jeg søke om HMS-dispensasjon fra § 1 for å bære to kaffekopper samtidig?",
              .nextNodeIndex = 8,
              .xpReward = 15,
              .forbidsFlag = "hse_cup_waiver",
              .setsFlags = { "hse_cup_waiver" } },
            { .playerText = "Vi snakkes. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 6: Sindre fikk pengene (Bente får sammenbrudd, spilleren får finnerlønn / utbetalingsbilag)
    hr->dialogueTree.push_back({
        "Bente mister kaffekoppen rett i det lavendelgrå teppet. Det pastellblå smilet hennes kollapser fullstendig, og hun begynner "
        "å hyperventilere ned i en bunke med verdimanualer.\n"
        "«DU UTBETALTE DET?! 17 ÅRS OVERTID OG FERIEPENGER?! Hele trivselsbudsjettet for 2026 er borte! SAP sendte automatisk "
        "en varsel-e-post med rød utropstegn til økonomidirektøren i 5. etasje – og systemet har allerede ført opp 10 % finnerlønn "
        "på ditt ansattnummer! Ta bilaget og kom deg ut av syne før jeg trenger en 1-til-1 med meg selv!»",
        {
            { .playerText = "Jeg bare følger prosessen, Bente. (Motta bilag og gå tilbake)",
              .nextNodeIndex = 0,
              .giveItemName = "utbetalingsbilag" },
            { .playerText = "Jeg skal la deg puste litt. (Motta bilag og avslutt)",
              .nextNodeIndex = -1,
              .giveItemName = "utbetalingsbilag" }
        }
    });

    // Node 7: Kravet ble avvist / makulert (Bente er overlykkelig og deler hemmelig ressurs)
    hr->dialogueTree.push_back({
        "Bente tar seg til brystet og puster ut med et salig, nesten rørt smil. Øynene hennes glinser av byråkratisk takknemlighet.\n"
        "«Du... du avviste et 17 år gammelt krav som 'foreldet avvik'? Det er den mest proaktive kostnadsbesparelsen jeg har sett "
        "siden vi byttet ut fredagsvaflene med 'kudos-kort'! Her – ta denne nødrasjonen fra trivselskomiteens eget skap. "
        "Du har virkelig vist at du er en lagspiller, {name}!»",
        {
            { .playerText = "Alt for bunnlinjen, Bente. (Motta svart hull-brygg og gå tilbake)",
              .nextNodeIndex = 0,
              .giveItemName = "svart hull-brygg" },
            { .playerText = "Takk for brygget! (Motta svart hull-brygg og avslutt)",
              .nextNodeIndex = -1,
              .giveItemName = "svart hull-brygg" }
        }
    });

    // Node 8: HMS-dispensasjon for 2 kaffekopper
    hr->dialogueTree.push_back({
        "Bente blinker overrasket, blar raskt i HMS-håndboken og drar frem et rosa skjema i tre eksemplarer.\n"
        "«Søknad om utvidet termisk bærekvote (§ 1.2)? Det er sjelden noen følger riktig tjenestevei for slikt, {name}! "
        "Siden du tar HMS-reglementet på såpass stort alvor, innvilger jeg herved personlig dispensasjon: "
        "Du har nå lov til å bære inntil TO kaffekopper samtidig! Bare husk å bruke begge hendene i trappen!»",
        {
            { .playerText = "Tusen takk for smidig saksbehandling, Bente! (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 9: Reaksjon på risting av vareautomat (HMS-rundskriv § 3)
    hr->dialogueTree.push_back({
        "Bente klikker opp et blinking-varsel på skjermen sin og sukker tungt gjennom nesen.\n"
        "«HMS-rundskriv #14, paragraf 3, {name}: 'Perkussivt vedlikehold på vareautomater er strengt forbudt.' "
        "Heldigvis registrerte sensoren bare 38 graders helning, så jeg lar det gå som en 'uformell tilbakemelding' "
        "i personalmappen din denne gangen. Men slutt å riste på kontorinventaret!»",
        {
            { .playerText = "Notert, Bente. Skal ikke gjenta seg. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    return hr;
}

// ====== SKYGGE-ADMIN (SHADOW-IT I BØTTEKOTTET) ======
std::unique_ptr<NPC> createShadowItAdmin() {
    auto admin = std::make_unique<NPC>();
    admin->id = "shadow_it_admin";
    admin->name = "Skygge-Admin (Uautorisert Drift)";
    admin->description = "En utvikler i hettegenser med en skål nudler og tre bærbare PC-er på fanget. Han har ikke vært i et HR-møte siden 2017.";
    admin->isMerchant = true;

    admin->dialogueTree.push_back({
        "Han løfter blikket fra en mørk terminal og nikker anerkjennende.\n"
        "«Imponerende at du fant kottet. HR tror det er en defekt vannkoker her inne. Trenger du forsyninger før du går opp til "
        "økonomigjengen i 5. etasje, eller vil du ha noen tips til hvordan man overlever byråkratiet der oppe?»",
        {
            { .playerText = "Hva har du til salgs?", .nextNodeIndex = 1, .opensShop = true },
            { .playerText = "Har du noen tips til 5. etasje (Økonomi & Juridisk)?", .nextNodeIndex = 2 },
            { .playerText = "Jeg skal videre oppover. Hold fortet! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    admin->dialogueTree.push_back({
        "«Alt her er kjøpt på umerkede kostnadssteder. Betal i ren båndbredde.»",
        {
            { .playerText = "(Avslutt samtale)", .nextNodeIndex = -1 }
        }
    });

    admin->dialogueTree.push_back({
        "«Økonomi og Juridisk i 5. etasje er styrt av regneark og fakturaer. Hvis du blir angrepet av konsulentfakturaer, "
        "avvis dem med at regningen 'mangler po-nummer'. Og støter du på en revisor som maser om ISO-dokumentasjon, "
        "si bare at 'det er dokumentert i confluence' – ingen finner noen gang bunnen av den wikien.»",
        {
            { .playerText = "Gull verdt. Takk! (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // late-game-varer i butikken
    admin->shopInventory.push_back(getItem("svart hull-brygg"));
    admin->shopInventory.push_back(getItem("overklokket monster-brygg"));
    admin->shopInventory.push_back(getItem("boks med trykkluft"));
    admin->shopInventory.push_back(getItem("løs side (regex sanitize)"));
    admin->shopInventory.push_back(getItem("løs side (kill -9)"));

    return admin;
}

// ====== TROND (THE ENDLESS STANDUP) ======
std::unique_ptr<NPC> createStandupTrond() {
    auto trond = std::make_unique<NPC>();
    trond->id = "standup_trond";
    trond->name = "Trond (Scrum-novise)";
    trond->description = "En blek utvikler med voldsomme poser under øynene. Han vugger mekanisk fra hæl til tå for å holde blodsirkulasjonen i gang ved ståbordet.";
    trond->isMerchant = false;
    trond->startNodeForState = { 0, 3 };

    // Node 0: Felles inngangsnode (filtrerer alternativer på flagget "endless_standup_timer")
    trond->dialogueTree.push_back({
        "*Trond gnir seg i de blodsprengte øynene og pröver å fokusere blikket på deg.*",
        {
            { .playerText = "Hvor lenge har dere stått her inne?! (Snakk om møtet)",
              .nextNodeIndex = 1,
              .forbidsFlag = "endless_standup_timer" },
            { .playerText = "Hva skjedde med de andre på teamet?",
              .nextNodeIndex = 2,
              .forbidsFlag = "endless_standup_timer" },
            { .playerText = "Møtet er over! Hvordan går det med deg nå?",
              .nextNodeIndex = 3,
              .requiresFlag = "endless_standup_timer" },
            { .playerText = "Jeg lar deg være i fred. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Før møtet er stoppet - status og hint
    trond->dialogueTree.push_back({
        "*Han ser på deg med glassaktige øyne uten å slutte å vugge fra fot til fot.*\n"
        "«...og på torsdag i forrige sprint oppdaterte jeg en avhengighet, som blokkerte en PR, som vi skal synke rundt etter...» "
        "*Han gispet etter luft.* «Vær så snill, {name}. Jeg kan ikke kjenne tærne mine lenger. "
        "Skulle bare være en kjapp 15-minutters synk på tirsdag, men hver gang noen nevner en blokker, oppretter Scrum-masteren et nytt aksjonspunkt. "
        "Hvis du knuser eller stopper displayet, eller bruker den knekte **talking stick**-en på bordet, er vi endelig fri!»",
        {
            { .playerText = "Hva skjedde med de andre på teamet?", .nextNodeIndex = 2 },
            { .playerText = "Hold ut, jeg skal få stoppet møtet. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: Før møtet er stoppet - teamet
    trond->dialogueTree.push_back({
        "«De andre besvimte av lavt blodsukker rundt time 80 og ble båret ut til kaffemaskinen. "
        "Jeg er den eneste som husker hva vi egentlig skulle bygge. Det var... tror det var en knapp. Eller en mikrotjeneste. Jeg husker ikke lenger.»",
        {
            { .playerText = "Jeg skal få deg ut herfra. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 3: Etter møtet er stoppet (reward)
    trond->dialogueTree.push_back({
        "*Trond har dratt inn en kontorstol fra gangen og sunket ned i den som en sekk med poteter.*\n"
        "«Stillheten... den er helt nydelig. Jeg trodde aldri jeg skulle få sette meg igjen, {name}. "
        "Ta denne løse siden jeg fant under bordet mens jeg prøvde å holde meg våken. Og et lite tips fra før systemet krasjet: "
        "Hvis du teller dørene i møteromskorridoren her ute, mangler ett av romnumrene. Prøv å **sjekke romnumrene** på skiltene der ute!»",
                {
            { .playerText = "Takk for både siden og tipset, Trond! (Motta belønning)",
              .nextNodeIndex = 4,
              .giveItemName = "løs side (ssh)",
              .setsState = 1,
              .xpReward = 20,
              .removesNpc = true },
            { .playerText = "Hvil ut nå. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 4: Etter belønning er mottatt (state 1)
    trond->dialogueTree.push_back({
        "*Trond reiser seg med et dypt sukk av lettelse, tar med seg den tomme kaffekoppen og rusler ut døren mot kaffemaskinen for å hente seg inn.* "
        "«Ingen blokkere. Ingen oppfølgingsmøter. Bare ren, ufiltrert hvile.»",
        {
            { .playerText = "Vi snakkes. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    return trond;
}


// ====== NATTEVAKT REIDAR ======
std::unique_ptr<NPC> createNightGuard() {
    auto guard = std::make_unique<NPC>();
    guard->id = "night_guard";
    guard->name = "Nattevakt Reidar";
    guard->description = "En pensjonist-men-ikke-helt i ullgenser og refleksvest som har sittet bak vaktbordet siden før «skyen» ble oppfunnet. "
                         "Han løser kryssord med kulepenn og har et blikk som har sett fem omorganiseringer og overlevd alle.";
    guard->isMerchant = false;

    // Node 0: Start
    guard->dialogueTree.push_back({
        "*Han ser ikke opp fra kryssordet.* Adgangskort? ...Nivå 5. Hm. *Nå ser han opp, og blikket glir sakte nedover deg som en skanner.* "
        "Du ser ut som en som har slåss med ting, {name}. Bra. Datasenteret er nede, vet du. Har vært det siden «hendelsen». "
        "Jeg har meldt det inn. Fire ganger. Sakene ligger i backloggen.",
        {
            { .playerText = "Hva er det egentlig som har skjedd her nede?", .nextNodeIndex = 1 },
            { .playerText = "Slusen er låst. Hvordan kommer jeg meg videre?", .nextNodeIndex = 2 },

            // --- DYNAMISKE VALG BASERT PÅ SEKK ---
            { .playerText = "Du ser ut som du trenger en oppkvikker. Vil du ha denne kalde filterkaffen? (Gi kald filterkaffe)",
              .nextNodeIndex = 3,
              .giveItemName = "kastbar kanel-murstein",
              .requiresItem = "kald filterkaffe",
              .takesItem = "kald filterkaffe",
              .requiresState = 0,
              .setsState = 2,
              .xpReward = 15 },

            { .playerText = "Trenger du litt koffein? Jeg har en hvit Monster her. (Gi hvit monster)",
              .nextNodeIndex = 6,
              .giveItemName = "kastbar kanel-murstein",
              .requiresItem = "hvit monster",
              .takesItem = "hvit monster",
              .requiresState = 0,
              .setsState = 2,
              .xpReward = 10 },

            { .playerText = "Du ser sulten ut. Vil du ha en... eh, 'moden' smultring? (Gi gammel smultring)",
              .nextNodeIndex = 7,
              .giveItemName = "kastbar kanel-murstein",
              .requiresItem = "gammel smultring",
              .takesItem = "gammel smultring",
              .requiresState = 0,
              .setsState = 2,
              .xpReward = 10 },

            { .playerText = "Takk for praten. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Lore + rekkefølgen
    guard->dialogueTree.push_back({
        "Først gikk kjølingen. Ventilen i vestfløyen har sittet fast siden 2011, så ingen har turt å røre den. Så gikk strømmen, fordi aggregatet "
        "ikke starter uten kjøling. Så gikk nettet, fordi... vel, nettet går alltid. Og så *våknet* det noe i Stormaskinhallen. Noe som har stått der "
        "siden 2004. Jeg hører det noen ganger om natten. Det puster i COBOL. *Han rister på hodet.* Vil du gjenopprette ting, må du gjøre det i rekkefølge: "
        "kjøling, strøm, nett. Alt annet er å be om kernel panic.",
        {
            { .playerText = "Ventilen sitter fast. Har du noe jeg kan bruke?", .nextNodeIndex = 4 },
            { .playerText = "Takk, det var nyttig. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 2: Sluse-koden
    guard->dialogueTree.push_back({
        "Koden står på plakaten her i vaktrommet. «Dager siden siste arbeidsulykke.» Jeg har sagt det til alle. *Han sukker.* Ingen leser plakater. "
        "Tallet er skrevet over med tusj, forresten. Ulykken var kjøleventilen. Men den teller ikke, for ingen så det.",
        {
            { .playerText = "Takk. Jeg skal lese plakaten. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 3: Kaffe-belønning (kan bare nås med kaffe i sekken)
    guard->dialogueTree.push_back({
        "*Han tar koppen med begge hender, som om det var et nyfødt barn.* Kald. Perfekt. Slik jeg liker den. *Han drikker i ett langt drag og "
        "kikker mot en pappeske under bordet.* Ta denne. Det er en lefse og en smultring som har slått seg sammen under bordet i fjor. Jeg kaller den «fusjonen». "
        "Den er blitt hard som betong. Jeg har aldri hatt hjerte til å kaste den, men du kan kaste den på noe annet i stedet.",
        {
            { .playerText = "Eh... takk, Reidar. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 4: Kosteskap-hint
    guard->dialogueTree.push_back({
        "Se i kosteskapet bak meg. Det ligger et knekt kosteskaft der som ikke har blitt brukt til å koste siden Gjensyn med Brideshead gikk på TV. "
        "Perfekt brekkstang. Jeg har bare ikke hatt noen å gi det til. *Han ser ned på kryssordet igjen.*",
        {
            { .playerText = "Takk, Reidar. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 5: Etter kaffe-oppdraget
    guard->dialogueTree.push_back({
        "*Han nikker anerkjennende uten å se opp.* Du igjen. Fortsatt i live? Det er mer enn jeg kan si om uptime-grafen. Husk: kjøling, strøm, nett. I den rekkefølgen.",
        {
            { .playerText = "Jeg husker det. (Avslutt samtalen)", .nextNodeIndex = -1 },
            { .playerText = "Hvordan kommer jeg meg videre igjen? (Slusekoden)", .nextNodeIndex = 2 },
            { .playerText = "Ventilen sitter fast. Har du noe jeg kan bruke?", .nextNodeIndex = 4 }
        }
    });

    // Node 6: Reidar får energidrikk
    guard->dialogueTree.push_back({
        "*Han myser skeptisk på den hvite boksen, tar en forsiktig slurk og grøsser.* «Smaker som batterisyre og oppvaskmiddel. "
        "Men den gjør jobben.» *Han bøyer seg ned under pulten.* «Ta denne i bytte. En lefse og en smultring som har fusjonert "
        "siden i fjor. Den er hard som betong, men fin å kaste på ting som bråker.»",
        {
            { .playerText = "Eh... takk, Reidar. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 7: Reidar får gammel smultring
    guard->dialogueTree.push_back({
        "*Han tar imot smultringen, banker den to ganger i bordplaten så det smeller som en hammer, og nikker anerkjennende.* "
        "«Endelig noen som setter pris på skikkelig bakverk. Den passer perfekt til den her.» *Han drar frem en hard klump under bordet.* "
        "«Ta den. Det er restene fra julebordet i fjor. God som kastevåpen.»",
        {
            { .playerText = "Flott, takk! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    guard->startNodeForState = { 0, 0, 5 };  // Etter kaffe-oppdraget (questState 2) åpner samtalen i node 5
    return guard;
}


// ====== VAKTHAVENDE SRE ======
std::unique_ptr<NPC> createExhaustedSre() {
    auto sre = std::make_unique<NPC>();
    sre->id = "exhausted_sre";
    sre->name = "Vakthavende SRE";
    sre->description = "En kvinne med et ansikt som en uløst on-call-rotasjon. Hun har på seg samme hettegenser som i går. Og i forgårs. "
                       "Foran henne står tre tomme energidrikkbokser og en iPad med en alarm som aldri slutter å ringe.";
    sre->isMerchant = false;

    // Node 0: Start
    sre->dialogueTree.push_back({
        "Hun ser ikke opp fra skjermene, men løfter én finger. Et sekund. Hun trykker på en knapp. En alarm slutter. En annen starter. "
        "Hei. Jeg heter ikke noe. Jeg er «Vakthavende». Har vært det siden torsdag. Hvilken torsdag er et godt spørsmål. Hva vil du, {name}?",
        {
            { .playerText = "Hva må jeg gjøre for å gjenopprette nettverket?", .nextNodeIndex = 1 },
            { .playerText = "Hva er det som står i Stormaskinhallen?", .nextNodeIndex = 2 },
            { .playerText = "Hva vet du om Databasehallen?", .nextNodeIndex = 3 },
            { .playerText = "Har du noen råd hvis jeg støter på alvorlige sikkerhetshull lenger oppe?", .nextNodeIndex = 4 },
            { .playerText = "Ingenting. Sov litt. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Nettverks-hint
    sre->dialogueTree.push_back({
        "Kjernesvitsjen står her i NOC-et. Den trenger en ny kabel mellom to porter. Jeg har ikke tid. Jeg har aldri tid. "
        "I Serverkirkegården i vestfløyen ligger det kabler, både en gammel Cat5 og en piskende patchkabel av nyere dato. "
        "Patchkabelen er best. Den biter, men den har gode forbindelser. Og husk: svitsjen får ikke strøm før aggregatet går, og aggregatet går ikke før kjølingen er på.",
        {
            { .playerText = "Hva er det i Stormaskinhallen? (Tilbake)", .nextNodeIndex = 2 },
            { .playerText = "Takk. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 2: Legacy Monolith
    sre->dialogueTree.push_back({
        "The Legacy Monolith. Seksten millioner linjer COBOL og shell-script fra 2004, uten én eneste kommentar. Ingen har turt å røre den, "
        "så den har bare fortsatt å vokse. Den tåler ild og lyd dårlig, men bank på den med noe tungt og den bare ... absorberer det. "
        "Hun blir stille. Når den slår deg, føles det som å lese en kodebase du ikke forstår. Du får spagetti-lammelse. Det er faktisk en medisinsk diagnose nå. "
        "Hun nikker mot en flaske på pulten. Der ligger en molotov-dokumentasjon. Isopropanol og avviklingsnotater. Ta den. Ild virker.",
        {
            { .playerText = "Hva vet du om Databasehallen? (Tilbake)", .nextNodeIndex = 3 },
            { .playerText = "Takk for advarselen. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 3: Bobby Tables
    sre->dialogueTree.push_back({
        "Bobby. Han har ikke blitt sanitert siden 2007. Han sitter der og bare dropper ting. Tabeller, databaser, sjelelivet mitt. "
        "Skal du slåss mot ham, ta med en regex som kan rense input. Han tåler ikke å bli sanitert. Og pass deg for «DROP TABLE Player_Stats». "
        "Klarer du ikke å holde hodet kaldt, blir forsvaret ditt svekket, og du tar ekstra skade i et par runder. Det er ikke dødelig. Bare ekstremt pinlig.",
        {
            { .playerText = "Takk for tipset. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 4
    sre->dialogueTree.push_back({
        "Hun gnir seg i tinningen og peker mot en blinkende rød lampe på veggen. "
        "«Hvis du møter på en upatchet zero-day der oppe, ikke prøv å skrive en fiks i sanntid. "
        "Gjør det eneste som virker når det brenner på serverrommet: napp ut kabelen og si 'isoler serveren'. "
        "Det ødelegger oppetidsstatistikken min, men det redder livet ditt.»",
        {
            { .playerText = "Notert. Takk for tipset. (Tilbake)", .nextNodeIndex = 0 }
        }
    });
    
    return sre;
}


// ====== ERKE-FASILITATOREN (SYNERGY CULT) ======
std::unique_ptr<NPC> createSynergyLeader() {
    auto leader = std::make_unique<NPC>();
    leader->id = "synergy_leader";
    leader->name = "Erke-Fasilitatoren";
    leader->description = "En mann i strøken, mørkeblå Patagonia-vest over en krøllete skjorte. Han holder en rød laserpeker som et septer og smiler et så bredt, innøvd smil at det ser smertefullt ut.";
    leader->isMerchant = false;
    leader->startNodeForState = { 0, 6 };  // 0 = ikke innviet, 6 = innviet/ferdig

        // Node 0: Første møte
    leader->dialogueTree.push_back({
        "Erke-Fasilitatoren snur seg sakte fra flipover-alteret. De andre skikkelsene i rommet slutter å messe og stirrer på deg.\n"
        "«Velkommen til vår safe space, {name}. Du fant veien gjennom møteromsjungelen. Har du kommet for å onboardes i Sirkelen, eller bærer du på... blokkere?»",
        {
            { .playerText = "[Innsparket dør] «Ingen safe space i dag. Jeg sparket inn døren for å hente adgangskortet!»",
              .nextNodeIndex = 9,
              .requiresFlag = "synergy_door_kicked" },
            { .playerText = "[Patagonia-vest] Jeg kommer direkte fra styret i 7. etasje for å inspisere synergi-KPI-ene deres.",
              .nextNodeIndex = 8,
              .giveItemName = "adgangskort nivå 5",
              .setsState = 1,
              .xpReward = 50,
              .requiresVest = true,
              .forbidsFlag = "synergy_door_kicked",
              .setsFlags = { "synergy_sanctum_cleared" } },
            { .playerText = "Jeg ønsker å bli onboardet og maksimere min verdiskaping! (Infiltrer kulten)",
              .nextNodeIndex = 1,
              .forbidsFlag = "synergy_door_kicked" },
            { .playerText = "[Gummiand] Kan du forklare denne 'verdiskapingen' til anda mi? (vis liten gummiand)",
              .nextNodeIndex = 5,
              .giveItemName = "adgangskort nivå 5",
              .requiresItem = "liten gummiand",
              .setsState = 1,
              .xpReward = 50,
              .forbidsFlag = "synergy_door_kicked",
              .setsFlags = { "synergy_sanctum_cleared" } },
            { .playerText = "Kutt ut det tullet der. Gi meg adgangskortet til 3. etasje før jeg refaktorerer deg! (Angrip)",
              .nextNodeIndex = 7 },
            { .playerText = "Jeg gikk visst feil. (Trekk deg rolig tilbake)",
              .nextNodeIndex = -1,
              .forbidsFlag = "synergy_door_kicked" }
        }
    });

    // Node 1: Spørsmål 1 i Bullshit Bingo
    leader->dialogueTree.push_back({
        "Han klapper hendene begeistret sammen. «Fantastisk energi! Før vi kan gi deg tilgang til skyen – altså 3. etasje – må vi kalibrere ditt mindset. Si meg: Hvordan håndterer vi en kritisk systemfeil i produksjon?»",
        {
            { .playerText = "Vi finner feilen i koden, fikser den og ruller ut en patch.", .nextNodeIndex = 7 },  // Feil svar -> avslørt!
            { .playerText = "Vi omdefinerer det til en 'uplanlagt læringsmulighet' og oppretter en tverrfaglig arbeidsgruppe.", .nextNodeIndex = 2 },
            { .playerText = "Vi skylder på DNS og tar helg.", .nextNodeIndex = 7 }
        }
    });

    // Node 2: Spørsmål 2 i Bullshit Bingo
    leader->dialogueTree.push_back({
        "Han nikker energisk med hodet. «Neste spørsmål: Hva gjør vi når utviklerne sier at prosjektet er umulig å rekke?»",
        {
            { .playerText = "Vi kutter ned på omfanget og fjerner unødvendige funksjoner.", .nextNodeIndex = 7 },  // Feil svar -> avslørt!
            { .playerText = "Vi gir dem arbeidsro og utsetter lanseringsdatoen med to uker.", .nextNodeIndex = 7 },  // Feil svar -> avslørt!
            { .playerText = "Vi bruker energi-kort og minner dem på at vi må tenke utenfor boksen for å nå våre KPI-er.", .nextNodeIndex = 3 }
        }
    });

    // Node 3: Spørsmål 3 + krav om offer
    leader->dialogueTree.push_back({
        "Følgegruppen nikker anerkjennende og knipser med fingrene i stedet for å klappe. «Spot on! Du snakker vår dialekt. For det siste steget i din onboarding krever alteret et symbolsk offer av ren kontor-energi. Hva har du med til Sirkelen?»",
        {
            { .playerText = "Jeg ofrer denne blokken med neongule post-it-lapper! (gi post-it-blokk)",
              .nextNodeIndex = 4,
              .giveItemName = "adgangskort nivå 5",
              .requiresItem = "post-it-blokk",
              .takesItem = "post-it-blokk",
              .setsState = 1,
              .xpReward = 40,
              .setsFlags = { "synergy_sanctum_cleared" } },
            { .playerText = "Jeg har dette organisasjonskartet der alle rapporterer til seg selv! (gi organisasjonskart)",
              .nextNodeIndex = 4,
              .giveItemName = "adgangskort nivå 5",
              .requiresItem = "organisasjonskart",
              .takesItem = "organisasjonskart",
              .setsState = 1,
              .xpReward = 40,
              .setsFlags = { "synergy_sanctum_cleared" } },
            { .playerText = "Jeg har dessverre ingenting å ofre akkurat nå. (Kom tilbake senere)", .nextNodeIndex = -1 }
        }
    });

    // Node 4: Infiltrasjon vellykket!
    leader->dialogueTree.push_back({
        "Erke-Fasilitatoren legger offeret ditt på flipover-alteret med ærefrykt. «Magnifikt! Du er nå en sertifisert Synergi-Partner. Ta dette adgangskortet til 3. etasje – gå opp og spre det glade budskap til ledelsen!»",
        {
            { .playerText = "Takk for tilliten! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 5: Gummiand-sabotasje
    leader->dialogueTree.push_back({
        "Du setter den lille gummianden på bordet. Erke-Fasilitatoren blunker, kremter og begynner: «Vel, lille and, vi synergiserer kjerneleveransene for å... eh... levere verdi til...» Han stopper. Stilheten i rommet er øredøvende. Laserpekeren faller i gulvet.\n"
        "«Herregud. Det betyr jo ingenting. Jeg er egentlig utdannet gartner! Hva har jeg holdt på med?!» Han river av seg fleecevesten, kaster adgangskortet på bordet og løper gråtende ut av rommet.",
        {
            { .playerText = "Anda leverer igjen. (Plukk opp kortet og avslutt)",
              .nextNodeIndex = -1,
              .removesNpc = true }
        }
    });

    // Node 6: Etter fullført quest
    leader->dialogueTree.push_back({
        "«Gå i fred, Synergi-Partner. Måtte dine KPI-er alltid være grønne!»",
        {
            { .playerText = "Vi snakkes. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 7: Murder hobo / Avslørt -> Kamp!
    leader->dialogueTree.push_back({
        "Smilet hans forsvinner på et millisekund. Øynene smalner. 'KJETTER! Du har et giftig, silobasert mindset! Sirkelen – VI TAR DETTE OFFLINE!' De fire andre i ringen ser nervøst på hverandre. 'Oj, se på klokka, jeg har visst en dobbeltbooking,' mumler en av dem før hele følget løper i panikk ut døren og etterlater Erke-Fasilitatoren alene mot deg!",
        {
            { .playerText = "(Gjør deg klar til kamp!)",
              .nextNodeIndex = -1,
              .spawnMonsterName = "Erke-Fasilitatoren",
              .spawnMonsterLevel = 3 }
        }
    });

    // Node 8: Styre-bløff med Patagonia-vest vellykket!
    leader->dialogueTree.push_back({
        "Erke-Fasilitatoren stivner i ærefrykt og gjør en stram honnør med den røde laserpekeren. De fire mellomlederne i ringen retter seg øyeblikkelig opp i ryggen.\n"
        "«Fra styret?! En ære! Vi er 110 % aligned med den strategiske retningen og leverer maksimal synergi på alle vertikaler! Her er adgangskortet til 3. etasje – rapporten ligger klar på skyen!»",
        {
            { .playerText = "Fortsett det gode arbeidet. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 9: Døren ble sparket inn -> Ingen fredelig løsning!
    leader->dialogueTree.push_back({
        "Erke-Fasilitatoren stirrer vantro på den knuste dørkarmen som henger på ett hengsel, og ansiktet hans blir knallrødt av raseri.\n"
        "«DU... DU SPARKET INN DØREN TIL VÅR SAFE SPACE?! Uten kalenderinvitasjon?! Det der er et grovt brudd på vår psykologiske trygghet! "
        "Sirkelen – VI TAR DETTE OFFLINE!»\n"
        "De fire andre kultistene løper hylende ut forbi dørvraket, mens Erke-Fasilitatoren hever laserpekeren til angrep!",
        {
            { .playerText = "(Gjør deg klar til kamp!)",
              .nextNodeIndex = -1,
              .spawnMonsterName = "Erke-Fasilitatoren",
              .spawnMonsterLevel = 3 }
        }
    });

    return leader;
}


// ====== KAFFEFYR I KANTINA ======
std::unique_ptr<NPC> createCanteenCoffeeGuy() {
    auto guy = std::make_unique<NPC>();
    guy->id = "canteen_coffee_guy";
    guy->name = "Nervøs Backend-utvikler";
    guy->description = "En utvikler med mørke ringer under øynene som står og tviholder på en rykende varm dobbel espresso. Han kaster stadig nervøse blikk mot døren ut til transitkorridoren.";
    guy->isMerchant = false;
    guy->startNodeForState = { 0, 4, 5, 6, 8 };  // 0=ny, 1=aktiv, 2=kun filter, 3=kun bønner, 4=ferdig
    guy->vestReaction = "Han skvetter voldsomt til og søler nesten dobbel-espressoen over hele seg når han ser Patagonia-vesten og gullkortet ditt.\n"
                        "«Åh herregud! En fra Sirkelen! Nei takk, jeg er allerede onboardet i et annet paradigme! Jeg må løpe!»";

    // Node 0: Start (state 0)
    guy->dialogueTree.push_back({
        "Han skvetter til når du nærmer deg, men puster lettet ut når han ser at du ikke har på deg fleecevest. Åh, det er bare deg, {name}. Jeg snek meg bare opp for å hente en dobbel espresso før jeg løper ned i 1. etasje igjen. Ikke bli stående her for lenge.",
        {
            { .playerText = "Hvorfor har du det så travelt? Er det monstre her oppe?", .nextNodeIndex = 1, .forbidsVest = true },
            { .playerText = "Jeg fant denne brosjyren i søppelbøtta... Vet du hva dette er? (vis krøllete brosjyre)",
              .nextNodeIndex = 2,
              .requiresItem = "krøllete brosjyre",
              .xpReward = 10,
              .forbidsVest = true },
            { .playerText = "Den kaffemaskinen der borte ser ut til å slite. Trenger du hjelp?", .nextNodeIndex = 3, .forbidsVest = true },
            { .playerText = "Greit, jeg skal la deg drikke i fred. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Generell advarsel
    guy->dialogueTree.push_back({
        "Verre enn monstre. Det er en gjeng mellomledere og eksterne konsulenter som har låst seg inne i møteromsjungelen mot vest. Etter at nettet gikk ned fikk de helt panikk og begynte å holde 'krise-workshops' uten stans.\n"
        "Hvis du blir fanget i et møte der oppe, er den eneste redningen å reise seg og si 'jeg må hoppe videre til et annet møte'. Og uansett hva du gjør foran Jira-tavla: Aldri – og da mener jeg ALDRI – si at 'det burde være en smal sak'!",
        {
            { .playerText = "Den kaffemaskinen der borte ser ut til å slite. Trenger du hjelp?", .nextNodeIndex = 3 },
            { .playerText = "Jeg fant faktisk denne brosjyren i søppelbøtta... (vis krøllete brosjyre)",
              .nextNodeIndex = 2,
              .requiresItem = "krøllete brosjyre",
              .xpReward = 10 },
            { .playerText = "Takk for advarselen. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: Bekrefter kulten og gir hint til døren
    guy->dialogueTree.push_back({
        "Han senker stemmen til en hvisking og ser seg over skulderen. Hysj! Ikke vift med den der! Det er rekrutteringsmateriellet deres. De har dannet en slags snål sekt der inne – de kaller seg 'Sirkelen' og tilber en gullforgylt flipover. De prøvde å tvangs-onboarde meg ved salatbaren i går!\n"
        "Hvis du absolutt må inn dit, så har de barrikadert den innerste døren i vestfløyen. De slipper bare inn folk som banker på og sier 'synergi'. Men seriøst – gjør deg selv en tjeneste og hold deg langt unna dem!",
        {
            { .playerText = "Den kaffemaskinen der borte ser ut til å slite. Trenger du hjelp?", .nextNodeIndex = 3 },
            { .playerText = "Takk for tipset. Jeg skal være forsiktig.", .nextNodeIndex = -1 }
        }
    });

    // Node 3: Oppdragsstart (Kaffekrisen)
    guy->dialogueTree.push_back({
        "Han ser bort på den sveitsiske kaffemaskinen med ren panikk i blikket.\n"
        "«Slite?! Den er ett sekund unna total nedsmelting! Kalkfilteret er helt tett, og vi er tomme for bønner. Hvis kaffetilførselen i 2. etasje stanser, kommer Mimir til å tolke det som null produktivitet og sette hele bygget i kriseberedskap!\n"
        "Hvis du klarer å hente to ting nede i U1 (Post- og varemottaket), redder du hele avdelingen: Et nytt kalkfilter fra pakkereolene, og kaffeklubbens nødrasjon med mørkbrente bønner som HR har satt i karantene innenfor lasterampen!»",
        {
            { .playerText = "Jeg tar turen ned til U1 og skaffer begge deler!", .nextNodeIndex = -1, .setsState = 1 },
            { .playerText = "Høres risikabelt ut. Jeg får se hva jeg rekker.", .nextNodeIndex = -1 }
        }
    });

    // Node 4: Oppdrag pågår - ingen deler levert ennå (state 1)
    guy->dialogueTree.push_back({
        "Han trommer nervøst med fingrene på espressokoppen. «Har du funnet delene til kaffemaskinen nede i U1 ennå? Jeg trenger både kalkfilteret og spesialbønnene før maskinen låser seg helt!»",
        {
            { .playerText = "Jeg fant kalkfilteret i pakkereolene! (gi kalkfilter #404)",
              .nextNodeIndex = 5,
              .requiresItem = "kalkfilter #404",
              .takesItem = "kalkfilter #404",
              .setsState = 2,
              .xpReward = 15,
              .forbidsVest = true },
            { .playerText = "Jeg har fått tak i spesialbønnene fra karantenelageret! (gi vakuumpakket spesialbønne-pose)",
              .nextNodeIndex = 6,
              .requiresItem = "vakuumpakket spesialbønne-pose",
              .takesItem = "vakuumpakket spesialbønne-pose",
              .setsState = 3,
              .xpReward = 15,
              .forbidsVest = true },
            { .playerText = "Ikke ennå, jeg er på vei nedover.", .nextNodeIndex = -1 }
        }
    });

    // Node 5: Kun filteret er levert - mangler spesialbønner (state 2)
    guy->dialogueTree.push_back({
        "Han snapper til seg kalkfilteret og smetter det inn i vanntanken på maskinen. En rød varsellampe slukker.\n"
        "«Puh, filteret er på plass! Nå mangler vi bare de mørkbrente spesialbønnene fra karantenelageret innenfor lasterampen i U1!»",
        {
            { .playerText = "Jeg har spesialbønnene her også! (gi vakuumpakket spesialbønne-pose)",
              .nextNodeIndex = 7,
              .giveItemName = "svart hull-brygg",
              .requiresItem = "vakuumpakket spesialbønne-pose",
              .takesItem = "vakuumpakket spesialbønne-pose",
              .setsState = 4,
              .xpReward = 35,
              .forbidsVest = true },
            { .playerText = "Jeg drar og henter bønnene nå.", .nextNodeIndex = -1 }
        }
    });

    // Node 6: Kun bønnene er levert - mangler kalkfilter (state 3)
    guy->dialogueTree.push_back({
        "Han river opp vakuumposen og heller de blanke, mørkbrente bønnene ned i bønnebeholderen.\n"
        "«Fantastisk! Bønnene er i kvernen, men maskinen nekter å brygge før vi bytter ut det tette kalkfilteret! Fant du det i pakkereolene i U1?»",
        {
            { .playerText = "Jepp, her er kalkfilteret! (gi kalkfilter #404)",
              .nextNodeIndex = 7,
              .giveItemName = "svart hull-brygg",
              .requiresItem = "kalkfilter #404",
              .takesItem = "kalkfilter #404",
              .setsState = 4,
              .xpReward = 35,
              .forbidsVest = true },
            { .playerText = "Jeg drar ned og leter etter filteret nå.", .nextNodeIndex = -1 }
        }
    });

    // Node 7: Begge deler levert! (Fullførelse og belønning)
    guy->dialogueTree.push_back({
        "Maskinen maler med en dyp, tilfreds brumming, og en himmelsk duft av nybrygget kaffe fyller hele kantina!\n"
        "«Åh, endelig... Kaffekvoten er reddet! Her, ta dette spesialbrygget jeg lagde av de første dråpene – det får hjernen til å overklokke på null komma niks. Og et lite tips fra systemloggene før du går videre: Hvis du møter på et gjenferd fra morgenmøtet i gangen her oppe, så bare si 'vi tar det offline' – da mister det helt fotfestet!»",
        {
            { .playerText = "Takk for brygget og tipset! (Avslutt samtalen)", .nextNodeIndex = -1, .forbidsVest = true }
        }
    });

    // Node 8: Oppdrag fullført (state 4)
    guy->dialogueTree.push_back({
        "Han nipper fornøyd til en fersk dobbel espresso med et salig smil. «Maskinen maler som en katt nå, og Mimir har roet ned kaffekvote-varslene. Husk: 'vi tar det offline' mot møtegjenferdene, og hold deg unna vestfløyen!»",
        {
            { .playerText = "Den er god. Ta vare på deg selv!", .nextNodeIndex = -1, .forbidsVest = true }
        }
    });

    return guy;
}


// ====== POST-PER ======
std::unique_ptr<NPC> createMailroomClerk() {
    auto per = std::make_unique<NPC>();
    per->id = "mailroom_clerk";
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
                  .nextNodeIndex = 4,
                  .giveItemName = "ståldørnøkkel",
                  .requiresItem = "rekommandert pakke",
                  .takesItem = "rekommandert pakke",
                  .setsState = 2,
                  .xpReward = 30 },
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
                  .nextNodeIndex = 4,
                  .giveItemName = "ståldørnøkkel",
                  .requiresItem = "rekommandert pakke",
                  .takesItem = "rekommandert pakke",
                  .setsState = 2,
                  .xpReward = 30 },
                { .playerText = "Ikke ennå, jeg skal ut og lete nå.", .nextNodeIndex = -1 }
            }
        },

        // Node 4: Leverer pakken
        {
            .npcText = "Endelig! KLASK! Sånn, der var den stemplet og kvittert ut i tre eksemplarer. "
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
std::unique_ptr<NPC> createPraktikant() {
    auto intern = std::make_unique<NPC>();
    intern->id = "praktikant";
    intern->name = "Praktikanten (siden 2009)";
    intern->description = "En blek, tynn ung mann i en falmet «Velkommen til teamet!»-t-skjorte. Det ligger støv på skuldrene hans, og han blinker sjeldnere enn det er trygt.";
    intern->isMerchant = true;
    intern->startNodeForState = { 0, 8 };  // ikke ansatt / ansatt
    intern->vestReaction = "Praktikanten stivner helt når han ser Patagonia-vesten og gullkortet ditt.\n"
                           "«Er... er du fra HR eller ledelsen? Jeg lover at jeg ikke har tatt mer enn fem minutters pause siden 2014! Vær så snill, ikke omorganiser meg!»";

    // Node 0
    intern->dialogueTree.push_back({
        "Praktikanten ser opp fra en skjerm som viser en e-post. Er du fra HR? ... Nei? ... Åh. Det er greit. Jeg har ventet så lenge at jeg har begynt å like det.",
        {
            { .playerText = "Hvem er du?", .nextNodeIndex = 1 },
            { .playerText = "Hva venter du på?", .nextNodeIndex = 2 },
            { .playerText = "Kjøper du noe av det jeg finner her nede?", .nextNodeIndex = 3, .opensShop = true },
            { .playerText = "Jeg har et brev til deg fra Odd.",
              .nextNodeIndex = 7,
              .giveItemName = "utbetalingsbilag",
              .requiresItem = "anbefalingsbrev",
              .takesItem = "anbefalingsbrev",
              .setsState = 1 },
            { .playerText = "Jeg må videre. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1
    intern->dialogueTree.push_back({
        "Jeg er praktikanten. Jeg heter egentlig Sindre, men alle har glemt det, inkludert meg. Jeg kom ned i 2009 for å hente én mappe. Så fikk jeg en e-post fra HR: «Vent her, vi kommer tilbake til deg.»",
        {
            { .playerText = "Og så?", .nextNodeIndex = 2 },
            { .playerText = "Det var lenge siden. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2
    intern->dialogueTree.push_back({
        "Svar på søknaden min om fast stilling. Jeg sendte den 14. mars 2009. På portalen står det fortsatt «Under behandling». Jeg har begynt å tro at det er en prosess, ikke et utfall.",
        {
            { .playerText = "Jeg kan nevne det for noen hvis jeg ser dem.",
              .nextNodeIndex = 4,
              .giveItemName = "veteranens nødtermos",
              .forbidsFlag = "sindre_gave_thermos",
              .setsFlags = { "sindre_gave_thermos" } },
            { .playerText = "Kanskje det er på tide å gi opp?", .nextNodeIndex = 5 },
            { .playerText = "Lykke til. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 3: butikk
    intern->dialogueTree.push_back({
        "Papir, mapper, alt som lukter arkiv? Jeg betaler i det jeg har. Det vil si kaffe, og litt tid.",
        {
            { .playerText = "(Avslutt samtale)", .nextNodeIndex = -1 }
        }
    });

        // Node 4: termosen
    intern->dialogueTree.push_back({
        "Han blir stille, så trekker han en militærgrønn termos frem fra under pulten. Den tilhører Odd, ham med genseren. Han glemte den her i 2011. Ta den, {name}. ... Du, du kjenner ham? Kan du ta med søknaden min opp til ham? Jeg gav den til ham i 2009. Han lovet å ta seg av den.",
        {
            { .playerText = "Gi meg søknaden, så skal jeg levere den.",
              .nextNodeIndex = 6,
              .giveItemName = "sindres søknad",
              .forbidsFlag = "sindre_gave_application",
              .setsFlags = { "sindre_gave_application" } },
            { .playerText = "Det skal jeg si fra om. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 5: ikke gi opp
    intern->dialogueTree.push_back({
        "Gi opp? Og hva skal jeg si til mamma? At jeg ikke fikk fast stilling fordi jeg sluttet å vente? Nei. Jeg har kommet så langt at jeg nå er best på å vente.",
        {
            { .playerText = "Det er faktisk ganske imponerende. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 6: søknaden
    intern->dialogueTree.push_back({
        "Han trekker en gulnet utskrift ut av skuffen. Den er brettet i fire og strøket flat så mange ganger at den har fått hull i brettene. Ta den. Han vil kjenne den igjen. Alle som noen gang har glemt en søknad kjenner den igjen.",
        {
            { .playerText = "Jeg skal levere den. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 7: brevet fra Odd
    intern->dialogueTree.push_back({
        "Han leser brevet to ganger. Så en tredje. Hendene hans skjelver. «Anbefales på det sterkeste.» Odd ... Odd har skrevet det med sin egen hånd. Fast stilling? Jeg må ringe mamma. Men jeg har ikke telefon. Jeg har ikke hatt telefon siden Nokia 3310. Her, ta denne. HR sendte den i fjor, i tilfelle jeg noen gang fikk stilling. De var så sikre. Jeg tror det var en feil, men den ser offisiell ut.",
        {
            { .playerText = "Gratulerer, Sindre. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 8: ansatt
    intern->dialogueTree.push_back({
        "Sindre har fått et splitter nytt navneskilt: «Sindre – Junior Arkivar (fast!)». Han sitter ved den samme pulten, men nå med rett rygg. Hva kan Arkivets nyeste ansatte gjøre for deg?",
        {
            { .playerText = "Kjøper du noe av det jeg finner her nede?", .nextNodeIndex = 3, .opensShop = true },
            { .playerText = "Hvordan går det?", .nextNodeIndex = 9 },
            { .playerText = "Ha det bra. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 9
    intern->dialogueTree.push_back({
        "Fantastisk! Jeg fikk en e-post fra HR i går: «Velkommen om bord. Vi kommer tilbake til deg angående onboarding.» Jeg regner med at jeg blir her en stund til. Men nå med lønn.",
        {
            { .playerText = "Det høres ut som en god plan. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    intern->shopInventory.push_back(getItem("lunken kaffe fra i går"));
    intern->shopInventory.push_back(getItem("halvspist energibar"));
    intern->shopInventory.push_back(getItem("taktisk cargobukse"));
    intern->shopInventory.push_back(getItem("løs side (grep)"));

    return intern;
}


// ====== GAMMEL VISMANN ======
std::unique_ptr<NPC> createOldWiseVeteran() {
    auto vet = std::make_unique<NPC>();
    vet->id = "old_wise_veteran";
    vet->name = "Odd, den gamle systemarkitekten";
    vet->description = "En gråsprengt mann i hjemmestrikket genser, med en Nokia på pulten, en termos på størrelse med en brannslukker og en skjerm som fortsatt viser grønn tekst på svart bunn. Rundt ham ligger høye stabler med utskrevne RFC-er.";
    vet->isMerchant = false;
    vet->startNodeForState = { 0, 5, 8 };  // ny / pågår / fullført
    vet->vestReaction = "Odd stopper opp, drar brilleglassene ned på nesetippen og stirrer vantro på Patagonia-vesten og gullkortet ditt.\n"
                        "«Herregud. De kloner dere i 5. etasje nå. Jeg har sett tre omorganiseringer og to konsulenthus i den vesten der – ingen av dem overlevde en fredagsdeploy.»";

    // Node 0: første møte
    vet->dialogueTree.push_back({
        "Den gamle ser opp fra skjermen, uten å se særlig overrasket ut. En ny en. Du har samme blikket som jeg hadde i 1987, rett før jeg forsto at «midlertidig løsning» er det mest permanente uttrykket i IT. Kom inn, {name}. Ikke rør stolen. Den har vært «midlertidig» siden 1996.",
        {
            { .playerText = "Hei, du gamle og vise! Har du tips til hvordan jeg kan nedkjempe Deadlinemonsteret™?",
              .nextNodeIndex = 1,
              .setsFlags = { "met_odd_f1" } },
            { .playerText = "Hvem er du egentlig?",
              .nextNodeIndex = 4,
              .setsFlags = { "met_odd_f1" } },
            { .playerText = "Jeg fant tilfeldigvis dette nede i arkivet ... (gi ham The Mythical Man-Month)",
              .nextNodeIndex = 7,
              .giveItemName = "løs side (chroot)",
              .requiresItem = "the mythical man-month",
              .takesItem = "the mythical man-month",
              .setsState = 2,
              .xpReward = 25,
              .setsFlags = { "met_odd_f1" } },
            { .playerText = "Jeg møtte en praktikant i arkivet. Han ba meg gi deg denne.",
              .nextNodeIndex = 12,
              .requiresItem = "sindres søknad",
              .takesItem = "sindres søknad",
              .setsFlags = { "met_odd_f1" } },
            { .playerText = "Jeg har vært nede i Legacy Basement. Jeg møtte... deg.",
              .nextNodeIndex = 17,
              .requiresFlag = "met_odd_u3",
              .setsFlags = { "met_odd_f1" } },
            { .playerText = "Beklager forstyrrelsen. (Avslutt samtalen)",
              .nextNodeIndex = -1,
              .setsFlags = { "met_odd_f1" } }
        }
    });

    // Node 1
    vet->dialogueTree.push_back({
        "Kanskje. Jeg har sett det uhyret før. Den gangen kalte det seg 'sprintslutt'. Nå kaller det seg "
        "Deadlinemonsteret(TM). Ryktene sier at noen nede i de dypeste kjellerne fortsatt tror det kan "
        "stanses ved kilden. Men jeg gir ikke bort kunnskap gratis. Først må du gjøre noe for meg...",
        {
            { .playerText = "Hvordan kan jeg hjelpe deg?", .nextNodeIndex = 2 },
            { .playerText = "Ikke akkurat nå. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: oppdraget
    vet->dialogueTree.push_back({
        "Du må ned i nederste etasje. Papirarkivet. Ingen har vært der siden siste revisjon, og de som gikk inn for å rydde kom ut som mellomledere. Vandre gjennom labyrinten, overvinn det som bor i midten, og hent tilbake mitt eksemplar av The Mythical Man-Month. Første utgave, 1975. Noen på servicedesk syntes det var morsomt å sende den til arkivering, merket «utgått». Det er ikke utgått. Det er den eneste boken i bygget som har rett.",
        {
            { .playerText = "Jeg tar den jobben.", .nextNodeIndex = 3, .setsState = 1 },
            { .playerText = "Hva er så spesielt med akkurat den boken?", .nextNodeIndex = 10 },
            { .playerText = "Det høres farlig ut. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 3: oppdraget er akseptert
    vet->dialogueTree.push_back({
        "Bra. Ta trappen. Heisen har gått i loop mellom andre og tredje siden 2014, og det er den eneste tingen i bygget med en nøyaktig oppetidslogg. Og husk: papir brenner, og ingenting får et arkiv til å gulne fortere enn syre. Kaffe, for eksempel. Ikke les noe av det du finner på veien. Det smitter.",
        {
            { .playerText = "Har du noe jeg kan ha med meg ned?", .nextNodeIndex = 6, .giveItemName = "gammel cat5-kabel" },
            { .playerText = "Jeg er på vei! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 4: hvem er du
    vet->dialogueTree.push_back({
        "Jeg var med på å bygge denne plassen. Jeg skrev det du kaller «COBOL-Leviathanen» i 1983. Den skulle bare være midlertidig. Beklager det. Og ja, jeg satt i teamet som skrev Mimir v0.1 også. Ikke spør om det.",
        {
            { .playerText = "Hva skjedde med Mimir?", .nextNodeIndex = 11, .requiresState = 2 },
            { .playerText = "Har du tips mot Deadlinemonsteret™?", .nextNodeIndex = 1 },
            { .playerText = "Interessant. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 5: oppdraget pågår
    vet->dialogueTree.push_back({
        "Nå, {name}. Har du boken? Jeg kjenner på meg at den er i nærheten. Det er en av de få tingene i verden som fortsatt får meg til å tro at noe er riktig.",
        {
            { .playerText = "Jeg har The Mythical Man-Month!",
              .nextNodeIndex = 7,
              .giveItemName = "løs side (chroot)",
              .requiresItem = "the mythical man-month",
              .takesItem = "the mythical man-month",
              .setsState = 2,
              .xpReward = 25 },
            { .playerText = "Kan du gjenta tipset om labyrinten?", .nextNodeIndex = 6 },
            { .playerText = "Jeg møtte en praktikant i arkivet. Han ba meg gi deg denne.",
              .nextNodeIndex = 12,
              .requiresItem = "sindres søknad",
              .takesItem = "sindres søknad" },
            { .playerText = "Ikke ennå. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 6: hint om labyrinten
    vet->dialogueTree.push_back({
        "Ta denne kabelen. Bind den fast ved inngangen og rull den ut mens du går, som en moderne Ariadne. Arkivet er sortert etter filnavn, og ingen har noen gang skjønt systemet. Jeg tror det er: tmp, old, bak, final, final2, final_endelig. Alltid i den rekkefølgen. Alltid.",
        {
            { .playerText = "Takk. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 7: levert
    vet->dialogueTree.push_back({
        "Veteranen tar imot boken som om den var nyfødt. Marginnotatene er der. Og kaffeflekken fra 1994. Takk, {name}. Du har gjort mer for dette bygget enn hele ledergruppen. Her, denne siden tok jeg med meg ut av en ... la oss kalle det «gammel prosjektmappe». Den kan komme godt med mot det beistet.",
        {
            { .playerText = "Takk! Nå vil jeg ha tipsene dine.", .nextNodeIndex = 9 },
            { .playerText = "Ha det bra. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 8: etter oppdraget
    vet->dialogueTree.push_back({
        "Å, deg igjen. Boken står i hyllen hvor den hører hjemme. Hva kan en gammel mann hjelpe med?",
        {
            { .playerText = "Hvordan slår jeg Deadlinemonsteret™?", .nextNodeIndex = 9 },
            { .playerText = "Hva visste du egentlig om Mimir?", .nextNodeIndex = 11 },
            { .playerText = "Jeg møtte en praktikant i arkivet. Han ba meg gi deg denne.",
              .nextNodeIndex = 12,
              .requiresItem = "sindres søknad",
              .takesItem = "sindres søknad" },
            { .playerText = "Jeg fant denne boken hos en merkelig kult i 2. etasje... (vis Synergiens Manifest)",
              .nextNodeIndex = 15,
              .giveItemName = "løs side (locate)",
              .requiresItem = "synergiens manifest",
              .xpReward = 15 },
            { .playerText = "Har du noen gamle triks mot løpske prosesser og merkelig kode?", .nextNodeIndex = 16 },
            { .playerText = "Jeg har vært nede i Legacy Basement. Jeg møtte... deg.",
              .nextNodeIndex = 17,
              .requiresFlag = "met_odd_u3" },
            { .playerText = "Ha det bra. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 9: tipsene
    vet->dialogueTree.push_back({
        "Hør nå godt etter. Ett: Deadlinemonsteret er allerede en zombie-prosess. Prøver du kill -9, ser det bare lei seg på deg. To: ta med varm kaffe. Det er det eneste i dette bygget det virkelig misliker. Tre: sudo først, deretter det dyreste du har. Fire: legg aldri flere folk på prosjektet. Det er det boken sier.",
        {
            { .playerText = "Takk, Odd. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 10: om boken
    vet->dialogueTree.push_back({
        "Brooks' lov: å sette flere folk på et forsinket prosjekt gjør det bare mer forsinket. Alle i ledelsen har hørt om den. Ingen har lest den. Mitt eksemplar har marginnotater fra Brooks selv ... nei, ikke fra Brooks. Fra meg. Men jeg hadde rett hver gang.",
        {
            { .playerText = "Greit, jeg henter den.", .nextNodeIndex = 3, .setsState = 1 },
            { .playerText = "Jeg tenker over det. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 11: Mimir-frø
    vet->dialogueTree.push_back({
        "Vi la inn en kommentar i v0.1: «TODO: fjern debug-bakdør før produksjon.» Det er 27 år siden. Ingen fjernet den. Og spør deg selv hvorfor et system som kan rulle tilbake hele produksjonsmiljøet trenger en tilfeldig ansatt til å gjøre jobben.",
        {
            { .playerText = "Hm. Det skal jeg huske. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 12: Odd får søknaden
    vet->dialogueTree.push_back({
        "Odd tar imot arket. Det blir helt stille. Selv Nokiaen på pulten virker å holde pusten. Sindre ... Er han fortsatt der nede? Han setter seg tungt ned på den midlertidige stolen. Han kom opp til meg med denne i 2009. Jeg skulle videresende den til HR. Jeg la den i «utkast» fordi jeg ville ha den helt riktig. Så ... gikk det noen år. Og noen til.",
        {
            { .playerText = "Du kan fikse det nå.", .nextNodeIndex = 13, .giveItemName = "anbefalingsbrev" },
            { .playerText = "Det var ikke pent gjort.", .nextNodeIndex = 14 }
        }
    });

    // Node 13: anbefalingsbrevet
    vet->dialogueTree.push_back({
        "Odd river et ark ut av en blokk og skriver med to fingre og stor alvor. «Anbefales på det sterkeste. Har ventet lenger enn de fleste har jobbet her.» Ta det med ned. Si at han kan slutte å vente. Og si ... si at jeg beklager.",
        {
            { .playerText = "Det skal jeg si. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 14: skyld
    vet->dialogueTree.push_back({
        "Jeg vet det. Jeg har levd med det. Det og sikkerhetskopien fra 2009 jeg heller aldri tok. Han stirrer inn i den grønne skjermen. Hva kan jeg gjøre?",
        {
            { .playerText = "Skriv et anbefalingsbrev til ham.", .nextNodeIndex = 13, .giveItemName = "anbefalingsbrev" }
        }
    });

    // Node 15: Odd leser Synergiens Manifest
    vet->dialogueTree.push_back({
        "Odd tar boken mellom tommel og pekefinger som om den var radioaktiv, myser på omslaget gjennom brilleglassene og blar raskt gjennom sidene.\n"
        "«McKinsley & Co... Herregud. De var her i '98 også. Den gangen kalte de det 'Business Process Re-engineering' og overbeviste ledelsen om at vi skulle outsource hele driftsavdelingen til en fax-maskin i Sveits.»\n"
        "Han legger boken forsiktig ned på bordet og dytter den bort med en kulepenn.\n"
        "«Ta vare på den, {name}. Ikke for å lese den – men hvis du noen gang går tom for opptenningsved nede i arkivet, brenner resirkulert kork som bare faen. Her, ta denne gamle sikkerhetskopien av en søkeindeks jeg fant bak radiatoren. Den er i det minste skrevet av folk som visste hvordan en datamaskin virker.»",
        {
            { .playerText = "Takk, Odd. Alltid betryggende å høre. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 16: Hint til Regex og Infinite Loop
    vet->dialogueTree.push_back({
        "Odd drar seg i skjegget og myser mot taket. «Hvis du møter på regulære uttrykk fra 2013, så vis respekt. Si 'ikke rør, dette virker' og rygg unna. Og skulle du havne midt i en løpsk while(true)-sverm i korridoren... vel, enhver programmerer med respekt for seg selv vet at et velplassert break; stopper det meste.»",
        {
            { .playerText = "Kloke ord, Odd. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 17: Reaksjon på at spilleren har møtt U3-Odd
    vet->dialogueTree.push_back({
    "*Odd ser opp fra den grønne skjermen. For første gang ser han faktisk overrasket ut.*\n"
    "Så du fant ham. Eller meg. Avhengig av hvordan man regner.\n\n"
    "Han sitter der nede og venter på at Per skal komme tilbake med pizzaen. Jeg har prøvd å hente ham opp. "
    "Flere ganger. Men hver gang jeg går ned, blir jeg... ham igjen. Det er lettere å la ham være. "
    "Han husker fortsatt hvorfor vi bygde Mimir. Jeg husker bare hva den ble til.\n\n"
    "*Han tar av seg brillene og gni seg i øynene.*\n"
    "Hvis du snakker med ham igjen: Si at det ikke er hans feil. Si at det var ledelsen som koblet den til kalenderen. "
    "Og si... si at pizzaen aldri kom.",
    {
        { .playerText = "Vil du at jeg skal prøve å få ham opp?", .nextNodeIndex = 18 },
        { .playerText = "Det er vondt å høre.", .nextNodeIndex = 0 },
        { .playerText = "Jeg skal si det. (Avslutt)", .nextNodeIndex = -1 }
    }
});

    // Node 18:
    vet->dialogueTree.push_back({
    "Nei. La ham være. Han er den siste som fortsatt tror at det finnes en vei tilbake til før alt ble... dette. "
    "Hvis du tar ham med opp, dør den delen av meg også. Og jeg er ikke sikker på at det er verdt det.\n\n"
    "Men hvis du gir ham disketten, eller viser ham at noen fortsatt leser det vi skrev... da sover han litt roligere. "
    "Det er det eneste jeg kan be om.",
    {
        { .playerText = "Jeg forstår. (Tilbake)", .nextNodeIndex = 0 }
    }
});

    return vet;
}


// ====== STEMMEN FRA KOPIROMMET ======
std::unique_ptr<NPC> createLockedInSecopsVoice() {
    auto voice = std::make_unique<NPC>();
    voice->id = "locked_in_secops_voice";
    voice->name = "Stemme fra kopirommet";
    voice->description = "Du kan ikke se hvem det er gjennom døren, men basert på den desperate bankingen er det noen som har vært sperret inne alt for lenge.";
    voice->isMerchant = false;
    voice->isVoiceOnly = true;

    // Node 0: første kontakt gjennom døren
    voice->dialogueTree.push_back({
        "BANK! BANK! BANK! Hallo?! Er det noen der ute?! For guds skyld, du må slippe meg ut! Døren smalt igjen da jeg gikk inn for å bytte toner, og denne døren kan bare åpnes fra utsiden! Trolig et brudd på flere HMS-forskrifter!",
        {
            { .playerText = "Hvem er du, og hvordan havnet du der inne?", .nextNodeIndex = 1 },
            { .playerText = "Hvordan får jeg opp døren?", .nextNodeIndex = 2 },
            { .playerText = "Hold ut, jeg skal finne en vei inn! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Hvem og hvorfor (og hint til adgangskort)
    voice->dialogueTree.push_back({
        "Jeg jobber i SecOps! Jeg burde visst bedre enn noen, men jeg la igjen adgangskortet mitt på pulten da jeg løp for å hente utskrifter. Smekk – Zero-Trust-politikken slo inn! Nå har jeg sittet her med en skriver som piper 'PC LOAD LETTER' hvert tredje minutt. Jeg holder på å miste forstanden!",
        {
            { .playerText = "Greit, hvordan får jeg låst opp døren?", .nextNodeIndex = 2 },
            { .playerText = "Jeg skal se hva jeg kan gjøre. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: konklusjon...
    voice->dialogueTree.push_back({
        "Du må finne et gyldig adgangskort og bruke det på kortleseren ved siden av døren! Som sagt la jeg igjen mitt på pulten min i SecOps-avdelingen, ellers hørte jeg skrik og brak borte ved Sala Segfault tidligere i dag ... kanskje en av utviklerne mistet kortet sitt der inne? Vær så snill, {name}, finn et kort og slipp meg ut før skriveren vinner!",
        {
            { .playerText = "Jeg går for å finne et adgangskort med én gang! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    return voice;
}


// ====== SECOPS-ANALYTIKEREN ======
std::unique_ptr<NPC> createFreedSecops() {
    auto secops = std::make_unique<NPC>();
    secops->id = "freed_secops";
    secops->name = "Utslitt SecOps-analytiker";
    secops->description = "En blek sikkerhetsanalytiker i sort hettegenser med en halvdrukket termos og et lettet blikk. Hun ser ut som om hun nettopp har overlevd en gisselsituasjon med en HP LaserJet.";
    secops->isMerchant = false;

    // Node 0: takk og belønning
    secops->dialogueTree.push_back({
        "Du klarte det! Endelig frisk luft ... vel, resirkulert kontorluft, men likevel! Tusen takk, {name}! Hadde jeg måttet høre på den skriveren ett minutt til, hadde jeg revet ut strømkabelen med tennene.",
        {
            { .playerText = "Bare hyggelig! Hva gjorde du egentlig her inne?", .nextNodeIndex = 1, .giveItemName = "laminert GDPR-skjold" },
            { .playerText = "Vet du hva som foregår på kontoret i dag? Alt virker helt kaos.", .nextNodeIndex = 2 },
            { .playerText = "Jeg måtte forresten ta det obligatoriske e-læringskurset deres i informasjonssikkerhet...",
              .nextNodeIndex = 4,
              .giveItemName = "dobbel espresso",
              .xpReward = 15,
              .requiresFlag = "secops_training_completed",
              .forbidsFlag = "secops_commented_training",
              .setsFlags = { "secops_commented_training" } },
            { .playerText = "Jeg husket faktisk å trykke Win+L da jeg gikk fra arbeidsstasjonen min tidligere.",
              .nextNodeIndex = 5,
              .giveItemName = "dobbel espresso",
              .xpReward = 20,
              .requiresFlag = "good_opsec_lock",
              .forbidsFlag = "secops_commented_lock",
              .setsFlags = { "secops_commented_lock" } },
            { .playerText = "Godt å se deg i live. Jeg må videre! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Lore
    secops->dialogueTree.push_back({
        "Jeg skulle bare skrive ut en fysisk backup av brannmur-reglene. Ironisk nok ble jeg stengt inne av min egen tilgangskontroll. Forresten ... jeg fant et laminert GDPR-skjold bak makuleringsmaskinen mens jeg lette etter en nødutgang. Ta det, du trenger det nok mer enn meg!",
        {
            { .playerText = "Hva skjer egentlig på resten av kontoret?", .nextNodeIndex = 2 },
            { .playerText = "Takk for skjoldet! Ta vare på deg selv. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: Hint for videre gameplay
    secops->dialogueTree.push_back({
        "Hele systemet gikk i vranglås da Deadlinemonsteret™ brøt seg inn i produksjonsmiljøet. Hvis du skal stoppe det, bør du stikke innom Brannmur-Guruen i kontorlandskapet mot nordvest for å skaffe deg skikkelig utstyr først!",
        {
            { .playerText = "Noen andre sikkerhetsavvik jeg bør passe meg for på veien?", .nextNodeIndex = 3 },
            { .playerText = "Notert! Takk for hjelpen. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 3: Hint til mikrofon og cookie-banner
    secops->dialogueTree.push_back({
        "«Ja, styr unna fellessamtalene hvis du kan. Folk glemmer at 'du er ikke mutet' er det mest effektive ordet for å få folk til å koble ut i ren skam. Og hvis du støter på de aggressive personvern-popupene i gangen: Ikke gi etter for 'Godta alle' – let til du finner 'avvis alle'!»",
        {
            { .playerText = "Gode råd! Takk igjen. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 4: Reaksjon på fullført e-læringskurs
    secops->dialogueTree.push_back({
        "Hun slipper ut en kort, tørr latter og gnir seg over pannen.\n"
        "«Åh, du gikk rett i Win+L-fellen? Beklager det – det automatiske varslingssystemet vårt er litt... overivrig. "
        "Men ærlig talt: du er den eneste i hele bygget som faktisk har bestått kurset uten å jukse. "
        "Her, ta denne doble espressoen som plaster på såret for kaffekvote-trekket!»",
        {
            { .playerText = "Takk! Nå låser jeg skjermen hver gang. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    // Node 5: Reaksjon på proaktiv Win+L
    secops->dialogueTree.push_back({
        "Hun stopper helt opp og stirrer på deg som om du nettopp har vist henne et enhjørning-føll.\n"
        "«Vent litt... Du låste faktisk PC-en manuelt før du reiste deg? Frivillig? Uten at vi måtte sperre kaffekvoten din først?! "
        "Jeg tror jeg får tårer i øynene, {name}. Ta denne doble espressoen fra vårt hemmelige lager – du har fortjent hver eneste dråpe!»",
        {
            { .playerText = "Bare hyggelig å gjøre jobben deres litt enklere. (Tilbake)", .nextNodeIndex = 0 }
        }
    });

    return secops;
}

// ====== SLITEN SENIOR ======
std::unique_ptr<NPC> createSlitenSenior() {
    auto senior = std::make_unique<NPC>();
    senior->id = "sliten_senior";
    senior->name = "Gretten Seniorutvikler";
    senior->description = "En utslitt seniorutvikler med mørke ringer under øynene, bustete hår og en falmet hettegenser. Han stirrer oppgitt på deg mens han tviholder på et halvt oppspist knekkebrød med brunost.";
    senior->isMerchant = false;
    senior->vestReaction = "Han myser på den mørkeblå Patagonia-vesten din og det glinsende gullkortet i brystlommen, og tar en demonstrativt lang bit av knekkebrødet.\n"
                           "«Flott vest. Skal du 'synergisere' koden min nå, eller har onkelen din i styret sendt deg ned for å spørre hvorfor vi ikke bare bruker blockchain?»";

    // Node 0: Start på dialog
    senior->dialogueTree.push_back({
        "Hallooo?! Så du ikke lappen på døren?! Jeg var ETT sekund unna å forklare Anda hvorfor den pekeren ble null etter refaktoreringen! Hva vil du, {name}?",
        {
            { .playerText = "Beklager! Jeg prøver å komme meg inn på rekvisitarommet. Vet du koden?", .nextNodeIndex = 1 },
            { .playerText = "Hva er greia med den store gummianda på bordet?", .nextNodeIndex = 2 },
            { .playerText = "Hva slags feil er det du egentlig feilsøker?", .nextNodeIndex = 4 },
            { .playerText = "Unnskyld forstyrrelsen, jeg skal gå nå. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Hint til koden til rekvisita (1357)
    senior->dialogueTree.push_back({
        "Sukk... Hør her. Ledelsen bytter aldri passord, men de tror de er smarte. Koden til rekvisita er de fire første oddetallene – i strengt stigende rekkefølge. Klarer du å regne ut det selv, eller trenger du en stackoverflow-tråd for det også?",
        {
            { .playerText = "Takk! Hva med den lille gummianda som ligger på bordet der?", .nextNodeIndex = 3 },
            { .playerText = "Skjønner. Lykke til med feilsøkingen! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: Om anda
    senior->dialogueTree.push_back({
        "Det er Sjefsarkitekten. Hun sier ingenting, dømmer deg ikke når koden din ser ut som spagetti, og finner flere bugs enn hele QA-avdelingen til sammen. Vis litt respekt.",
        {
            { .playerText = "Fair enough. Du, vet du tilfeldigvis koden til rekvisitarommet?", .nextNodeIndex = 1 },
            { .playerText = "Jeg lar dere jobbe i fred. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 3: Den lille anda
    senior->dialogueTree.push_back({
        "Den lille? Ta den hvis du vil. Det er en reise-and. Kjekk å ha i lomma hvis du møter på uforklarlige feil ute i kontorlandskapet. Bare lukk døren etter deg når du går!",
        {
            { .playerText = "Takk for hjelpen! (Avslutt samtalen)",
              .nextNodeIndex = -1,
              .giveItemName = "liten gummiand",
              .forbidsFlag = "got_travel_duck",
              .setsFlags = { "got_travel_duck" } }
        }
    });

    // Node 4: Hint til linje 402 og delete[]
    senior->dialogueTree.push_back({
        "Han peker oppgitt på terminalen. «Kompilatoren spytter ut 94 feilmeldinger, men hele skiten skyldes ett usselt manglende semikolon på linje 402! Og som om ikke det var nok, glemte juniorutvikleren å kjøre delete[] etter seg i heapen. Nå spiser minnelekkasjen opp hele kontorlandskapet!»",
        {
            { .playerText = "Au da. Vet du koden til rekvisitarommet forresten?", .nextNodeIndex = 1 },
            { .playerText = "Lykke til med oppryddingen! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    return senior;
}


// ====== BRANNMUR-GURUEN ======
std::unique_ptr<NPC> createFirewallGuru() {
    auto guru = std::make_unique<NPC>();
    guru->id = "firewall_guru";
    guru->name = "Brannmur-Guruen";
    guru->description = "En småtrøtt seniorutvikler med tre skjermer og en tom boks hvit Monster™.";
    guru->isMerchant = true;
    guru->vestReaction = "Brannmur-Guruen lar blikket hvile på Patagonia-vesten og firma-Amex-kortet ditt, og sukker tungt.\n"
                         "«Å nei. Ikke en til fra lederetasjen med gullkort. Hvis du er her for å be om 'raskere WiFi i styrerommet', kan du snu i døra. Og skal du handle, gjelder styrehonorar-priser.»";

    // Node 0: Start på dialog
    guru->dialogueTree.push_back({
        "Hvem der? Jeg holder på å patche en zero-day i kaffetrakteren. Hva vil du?",
        {
            { .playerText = "Jeg er {name}. Jeg jakter på Deadlinemonsteret™. Har du sett det?", .nextNodeIndex = 1 },
            { .playerText = "Har du noen overlevelsestips for nettverkskaoset her?", .nextNodeIndex = 4 },
            { .playerText = "Har du noe utstyr til salgs?", .nextNodeIndex = 3, .opensShop = true },
            { .playerText = "Du løfter høyrearmen og lar ham se den grå Nintendo Power Gloven.",
              .nextNodeIndex = 5,
              .requiresItem = "nintendo power glove",
              .forbidsFlag = "guru_powerglove_rewarded" },
            { .playerText = "[Selvlært] Jeg har ingen formell utdanning, men lærte meg C ved å dekompilere gamle drivere i kjelleren.",
              .nextNodeIndex = 6,
              .giveItemName = "løs side (grep)",
              .xpReward = 15,
              .requiresFlag = "bg_selftaught",
              .forbidsFlag = "guru_bg_rewarded",
              .setsFlags = { "guru_bg_rewarded" }, },
            { .playerText = "[Drift & Support] Jeg har sittet på førstelinje i fire år og forklart mellomledere hvordan man slår på skjermen.",
              .nextNodeIndex = 7,
              .giveItemName = "boks med trykkluft",
              .xpReward = 15,
              .requiresFlag = "bg_support",
              .forbidsFlag = "guru_bg_rewarded",
              .setsFlags = { "guru_bg_rewarded" }, },
            { .playerText = "[Student] Jeg er egentlig bare her på sommerjobb for å skrive ferdig masteroppgaven om distribuerte systemer.",
              .nextNodeIndex = 8,
              .giveItemName = "lilla monster (ultra violet)",
              .xpReward = 15,
              .requiresFlag = "bg_student",
              .forbidsFlag = "guru_bg_rewarded",
              .setsFlags = { "guru_bg_rewarded" }, },
            { .playerText = "[Sjefens nevø] Onkelen min sitter i styret i 7. etasje, så dette løser seg vel med en kjapp synergi-synk?",
              .nextNodeIndex = 9,
              .giveItemName = "ørepropper i skum",
              .xpReward = 15,
              .requiresFlag = "bg_nepotism",
              .forbidsFlag = "guru_bg_rewarded",
              .setsFlags = { "guru_bg_rewarded" }, },
            { .playerText = "[Vibe-koder] Jeg kan ikke kode, men jeg bad en språkmodell skrive hele deploy-scriptet mitt i natt!",
              .nextNodeIndex = 10,
              .giveItemName = "løs side (git revert)",
              .xpReward = 15,
              .requiresFlag = "bg_vibecoder",
              .forbidsFlag = "guru_bg_rewarded",
              .setsFlags = { "guru_bg_rewarded" }, },
            { .playerText = "Beklager forstyrrelsen. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 1: Monsterinfo
    guru->dialogueTree.push_back({
        "Det beistet stjal produksjonsnøklene og løp mot øst! Men du trenger bedre gear enn det der for å bekjempe noe sånt, unge eventyrer!",
        {
            { .playerText = "Vet du noe om hva som skjer oppe i 2. etasje?", .nextNodeIndex = 2 },
            { .playerText = "Hva har du å selge?", .nextNodeIndex = 3, .opensShop = true },
            { .playerText = "Takk for tipset! (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 2: Ryktebørs
    guru->dialogueTree.push_back({
        "Hold deg unna den vestre møteromsfløyen. Noen mellomledere og eksterne konsulenter gikk inn for en 'kort idémyldring' før systemkrasjet og kom aldri ut. Nå hører man bare lavmælt messing om 'lavthengende frukter' gjennom ventilasjonsanlegget. Ryktene sier at de tok med seg Adgangskortet til 3. etasje, og at de ikke slipper inn noen uten det riktige 'mindsettet'.",
        {
            { .playerText = "Har du noe utstyr til salgs?", .nextNodeIndex = 3, .opensShop = true },
            { .playerText = "(Avslutt samtale)", .nextNodeIndex = -1 }
        }
    });

    // Node 3: Butikk
    guru->dialogueTree.push_back({
        "Ta en titt på det jeg har liggende. Alt betales i ren båndbredde!",
        {
            { .playerText = "(Avslutt samtale)", .nextNodeIndex = -1 }
        }
    });

    // Node 4: Hint til DNS og Phishing
    guru->dialogueTree.push_back({
        "«To regler hvis du skal overleve denne dagen, {name}: For det første, hvis alt stopper opp, ikke hør på dem som sier det ikke er DNS – si høyt at 'det var dns', så avslører problemet seg selv. For det andre: Ikke åpne mistenkelige tilbud eller gratis lunsj-lenker. Bare si 'rapporter phishing' og send svineriet rett i karantene!»",
        {
            { .playerText = "Har du noe utstyr til salgs?", .nextNodeIndex = 3, .opensShop = true },
            { .playerText = "Notert! Takk for tipset. (Avslutt samtalen)", .nextNodeIndex = -1 }
        }
    });

    // Node 5: Reaksjon på Nintendo Power Glove
    guru->dialogueTree.push_back({
        "Brannmur-Guruen slutter brått å taste. Han tar sakte av seg hodetelefonene, lener seg fremover og stirrer på armen din med ærefrykt.\n"
        "«Er det der... en ekte 1989 Mattel Power Glove?! Med infrarøde sensorer og programmerbare makrotaster?!»\n"
        "Han tørker bort en usynlig tåre og nikker respektfullt.\n"
        "«Den er helt ubrukelig til å styre spill med. Men til å bøye unna null-pekere og blokkere angrep i produksjon? It's so bad. Ta denne boksen på huset – en ekte retro-kriger skal ikke gå tom for drivstoff.»",
        {
            { .playerText = "Takk, Guru. (Få en hvit monster)", .nextNodeIndex = 0, .giveItemName = "hvit monster", .setsFlags = { "guru_powerglove_rewarded" } },
            { .playerText = "Har du noe annet utstyr til salgs?", .nextNodeIndex = 3, .opensShop = true }
        }
    });
        // Node 6: Selvlært koder
    guru->dialogueTree.push_back({
        "Brannmur-Guruen stopper midt i en slurk Hvit Monster og nikker sakte med ekte respekt.\n"
        "«Endelig noen som vet hva en peker er uten å spørre en chatbot. Her – ta denne gamle grep-manualen. "
        "Den reddet meg under den store logg-flommen i 2014.»",
        { { .playerText = "Takk, Guru! (Tilbake)", .nextNodeIndex = 0 } }
    });

    // Node 7: Drift og support
    guru->dialogueTree.push_back({
        "Guruen legger en tung, sliten hånd på skulderen din og sukker dypt.\n"
        "«Førstelinje... Du har sett mørket i menneskesjelen, {name}. Ta denne boksen med trykkluft – "
        "den blåser bort både støv og dumme spørsmål.»",
        { { .playerText = "Den kommer godt med. (Tilbake)", .nextNodeIndex = 0 } }
    });

    // Node 8: Informatikkstudent
    guru->dialogueTree.push_back({
        "Guruen ler en tørr, hul latter som høres ut som en gammel harddisk som spinner opp.\n"
        "«Sommerjobb?! Jeg kom hit på sommerjobb i 2011, {name}! Ingen slipper ut herfra før produksjon er stabil. "
        "Drikk denne, du kommer til å trenge mana til eksamen.»",
        { { .playerText = "...Det var betryggende. (Tilbake)", .nextNodeIndex = 0 } }
    });

    // Node 9: Sjefens nevø
    guru->dialogueTree.push_back({
        "Guruen stirrer dødt på deg i fem lange sekunder uten å blunke.\n"
        "«Synergi-synk. Selvfølgelig. Ta disse øreproppene før resten av IT-avdelingen hører deg si det ordet høyt – "
        "for din egen sikkerhets skyld.»",
        { { .playerText = "Takk for rådet! (Tilbake)", .nextNodeIndex = 0 } }
    });

    // Node 10: Vibe-koder
    guru->dialogueTree.push_back({
        "Guruen tar seg til brystet som om han nettopp fikk et fysisk stikk i hjertet.\n"
        "«Du... du promptet et deploy-script rett mot prod uten å lese diffen?! Her – ta denne `git revert`-siden "
        "umiddelbart. Du kommer til å trenge den før lunsj!»",
        { { .playerText = "Notert! (Tilbake)", .nextNodeIndex = 0 } }
    });

    // Legg til varer i butikken
    guru->shopInventory.push_back(getItem("mekanisk tastatur"));
    guru->shopInventory.push_back(getItem("kevlar-forsterket laptopsekk"));
    guru->shopInventory.push_back(getItem("brannmur-kappe (enterprise firewall)"));
    guru->shopInventory.push_back(getItem("boks med trykkluft"));
    guru->shopInventory.push_back(getItem("rød monster"));
    guru->shopInventory.push_back(getItem("hvit monster"));

    return guru;
}
