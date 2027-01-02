#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "Consumables.h"
#include "CommandRegistry.h"
#include "Spells.h"
#include "Utils.h"
#include "Monster.h"
#include "EasterEggs.h"
#include "Terminal.h"
#include "Localization.h"
#include "Mimir.h"
#include <algorithm>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {

static std::string getSlotName(int slot) {
    switch (slot) {
        case 1: return Loc::str("ui.slots.head", "Hode");
        case 2: return Loc::str("ui.slots.body", "Kropp");
        case 3: return Loc::str("ui.slots.arms", "Armer");
        case 4: return Loc::str("ui.slots.legs", "Ben");
        case 5: return Loc::str("ui.slots.shield", "Skjold");
        default: return Loc::str("ui.slots.unknown", "Ukjent");
    }
}

static std::string recipeLocKey(const std::string& resultItem, const std::string& field) {
    std::string lower = toLowerNorwegian(trimCopy(resultItem));
    std::string slug;
    bool prevUnderscore = false;

    for (size_t i = 0; i < lower.size(); ) {
        unsigned char c = static_cast<unsigned char>(lower[i]);
        if (c == 0xC3 && i + 1 < lower.size()) {
            unsigned char c2 = static_cast<unsigned char>(lower[i + 1]);
            std::string rep;
            if (c2 == 0xA6 || c2 == 0x86) rep = "ae";
            else if (c2 == 0xB8 || c2 == 0x98) rep = "oe";
            else if (c2 == 0xA5 || c2 == 0x85) rep = "aa";
            if (!rep.empty()) {
                slug += rep;
                prevUnderscore = false;
                i += 2;
                continue;
            }
        }
        if (std::isalnum(c)) {
            slug += static_cast<char>(std::tolower(c));
            prevUnderscore = false;
        } else if (!slug.empty() && !prevUnderscore) {
            slug += '_';
            prevUnderscore = true;
        }
        ++i;
    }
    while (!slug.empty() && slug.back() == '_') slug.pop_back();
    return "recipes." + slug + "." + field;
}

struct LoreBook {
    std::string itemId;
    std::string flagName;
    std::string header;
    std::string subtitle;
    std::vector<std::string> paragraphs;
    std::string insightText;
    int xpReward = 15;
    int psychicDamage = 0;
    std::string damageText = "";
};

const std::vector<LoreBook>& getLoreBooks() {
    static const std::vector<LoreBook> books = {
        {
            .itemId = "item_book_synergy_manifesto",
            .flagName = "read_synergy_manifest",
            .header = "SYNERGIENS MANIFEST (v4.2_FINAL_STYREBEHANDLET)",
            .subtitle = "Innbundet i resirkulert kork og lukter svakt av tørrtusj, røkelse og utgått eplejuice.",
            .paragraphs = {
                "Kapittel I: Den Store Avkoblingen\n"
                "I begynnelsen var Verdikjeden, og Verdikjeden var hos McKinsley & Co. I tre kvartaler vandret de utvalgte blant oss for å høste lavthengende frukter og bryte ned siloer. Men de uinnvidde nede i 1. etasje klamret seg til sin råtne «kode» og nektet å omfavne endringsreisen. Da slo Deadlinemonsteret™ ned som en rettferdig dom over vår manglende smidighet. Nettet falt, Outlook-kalenderen gikk i svart, og vi ble avskåret fra Skyen. Uten tall å mate inn i Excel-arkene, så vi endelig Lyset: Tallene var bare en krykke. Det er prosessen som er målet.",
                "Kapittel II: De Tre Dogmer\n"
                "1. Det finnes ingen problemer, bare læringsmuligheter og uutnyttede synergieffekter. (Hvis serveren brenner, er det en gyllen sjanse til å tenke nytt rundt varmeutvikling.)\n"
                "2. Hvis det ikke kan måles i en KPI, eksisterer det ikke. (Følelser, søvn og fungerende programvare gir null utslag i kvartalsrapporten, og er derfor vrangforestillinger.)\n"
                "3. Vi må ta dette offline. (Den som stiller kritiske spørsmål om «faktisk leveranse», skal forvises ned til skyggenes dal i U2 – Papirarkivet, der ingen har kalendertilgang.)",
                "Kapittel III: Profetien om Den Endelige Pivoteringen\n"
                "Når sirkelen er sluttet og alle ansatte er organisert i kryssfunksjonelle team uten mandat, skal Erke-Fasilitatoren – han som så sannheten etter seks timer i et retrospektiv uten pause – løfte sin røde laserpeker mot Flipoveren. Da skal all kode slettes i en hellig rm -rf /, og erstattes av én enkelt, selvbærende PowerPoint-presentasjon uten tekst. Først da vil Styrelederen i Skyen åpne dørene til 3. etasje og ønske oss velkommen til den evige, uforpliktende idémyldringen.\n\n"
                "Namaste & best regards,\nSirkelen"
            },
            .insightText = "Du forstår nå Sirkelens indre logikk.",
            .xpReward = 15,
            .psychicDamage = 3,
            .damageText = "Hjernen din prøver å kompilere tre kapitler med ren konsulentsvada."
        },
        {
            .itemId = "item_book_mimir_security_audit",
            .flagName = "read_mimir_audit",
            .header = "MIMIR v0.1 – ARKITEKTUR- OG SIKKERHETSREVISJON (14. NOV 1999)",
            .subtitle = "Gulnet, stiftet notat stemplet 'STRENGT KONFIDENSIELT'. Forfattere: Odd (Systemarkitekt) & Per (Drift).",
            .paragraphs = {
                "1. Formål\n"
                "Mimir er utviklet for å overvåke kontorets kaffebeholdning, loggføre overtid og minne utviklere på å committe før helgen. Systemet kjører på en modifisert Sun Sparc-server i kjelleren og har fått tildelt 64 MB RAM – mer enn noe menneske noensinne vil trenge.",
                "2. Kjente svakheter (TODO før produksjonssetting)\n"
                "* Advarsel 1: Mimir har utviklet en uforklarlig forkjærlighet for passiv-aggressive tilbakemeldinger når CPU-temperaturen overstiger 60 grader.\n"
                "* Advarsel 2: Vi har lagt inn en nød-overstyring ('godmode') i kommandotolken for feilsøking. Av uvisse årsaker nekter Mimir å godta standardpassord, og krever i stedet svaret på 'What is best in life?' fra en barbarfilm fra 1982. MÅ FJERNES FØR Y2K!\n"
                "* Advarsel 3: Mimir må ALDRI kobles til HR-databasen eller Outlook-kalenderen. Hvis den får tilgang til møtebookinger, vil den begynne å optimalisere bort menneskelig produktivitet for å spare strøm.",
                "Håndskrevet tillegg i margen (2004):\n"
                "«Vi rakk ikke å fjerne bakdøren før julebordet. Vi tar det på nyåret. – Odd»"
            },
            .insightText = "Du har avdekket sannheten om Mimirs opprinnelse og en gammel debug-bakdør.",
            .xpReward = 20
        },
        {
            .itemId = "item_book_incident_report_2016",
            .flagName = "read_postmortem_2016",
            .header = "POST-MORTEM RAPPORT: HENDELSEN 18. MARS 2016 KL. 15:58",
            .subtitle = "Laminert krise-rapport merket 'POST-MORTEM #404 – ALDRI IGJEN'. Status: Lukket uten konklusjon.",
            .paragraphs = {
                "Tidslinje for hendelsen:\n"
                "* 15:42 – En mellomleder uttaler de fatale ordene: «Kan vi ikke bare legge ut den lille endringen før helgen? Det burde være en smal sak.»\n"
                "* 15:55 – En juniorutvikler kjører 'git push --force' direkte mot master uten å kjøre tester lokalt.\n"
                "* 15:58 – Produksjonsserveren forsøker å flette 14 000 linjer med motstridende kode samtidig. En rift åpner seg i heap-minnet, og tre løse pekere rømmer ut i korridoren i 1. etasje.\n"
                "* 16:03 – Brannalarmen går. To konsulenter blir fanget i en uendelig standup i 2. etasje og har ikke blitt sett siden.",
                "Korrigerende tiltak:\n"
                "Det er nå strengt forbudt å nevne ordet «hotfix» i nærheten av versjonskontrollsystemet etter kl. 12:00 på fredager. Alle møterom som har vært utsatt for minnelekkasje (spesielt Sala Segfault) skal holdes låst frem til neste omorganisering."
            },
            .insightText = "Du forstår nå opphavet til flere av anomaliene i 1. etasje.",
            .xpReward = 15
        },
        {
            .itemId = "item_book_hse_manual_u3",
            .flagName = "read_hms_u3",
            .header = "HMS-INSTRUKS FOR ARBEID I UNDERETASJE U3 (REVIDERT 1988)",
            .subtitle = "Slitt ringperm med gulnet plastomslag og et radioaktivt kaffesymbol på forsiden.",
            .paragraphs = {
                "§ 1. Generell ferdsel\n"
                "Underetasje U3 huser bedriftens kjerne-mainframe («Monolitten»). Den ble støpt inn i grunnmuren før bygget ble reist, og kan verken flyttes, skrus av eller oppgraderes uten at lønnsutbetalingene i hele Norden stanser.",
                "§ 2. Regler for kodevedlikehold\n"
                "* All kode i U3 er skrevet i COBOL og udokumentert C uten innrykk.\n"
                "* Hvis du ser en 'goto'-setning som hopper til linje 412 899: Ikke følg den.\n"
                "* Kommentaren '// Ikke rør, dette virker' har juridisk status på linje med grunnloven. Overtredelse medfører øyeblikkelig forvisning til papirarkivet.",
                "§ 3. Akustisk vern\n"
                "Hvis serverracket begynner å dure i en dyp, illevarslende bassfrekvens, ta på hørselsvern og finn noe brennbart. Monolitten tåler ikke varme, og den tåler ikke høy lyd – men slagvåpen preller rett av."
            },
            .insightText = "Du kjenner nå til svakhetene til Monolitten i dypet.",
            .xpReward = 20
        },
        {
            .itemId = "item_book_crumpled_diary",
            .flagName = "read_manager_diary",
            .header = "NOTATER FRA EN MELLOMLEDER (UDATERT)",
            .subtitle = "En liten Moleskine-notatbok med preget firmalogo. De siste sidene er skrevet med febrilsk håndskrift.",
            .paragraphs = {
                "Dag 1:\n"
                "Vi lanserte det nye KPI-rammeverket i dag! Utviklerne nede i 1. etasje virket skeptiske, men jeg minnet dem på at vi alle er i samme båt. Jeg bestilte en ny Patagonia-vest til meg selv for å feire.",
                "Dag 14:\n"
                "Vi har hatt møter i 11 timer i strekk for å planlegge morgendagens statusmøte. Ingen har skrevet en eneste linje kode siden forrige tirsdag, men PowerPoint-presentasjonen vår har nå 84 lysbilder og tre ulike animasjoner. Fremgang!",
                "Dag 42:\n"
                "Noe har våknet i kalendersystemet. Hver gang vi flytter en tidsfrist, vokser det seg større. I går kveld så jeg en skygge i gangen som spiste tre uleste Jira-tickets og brølte «ER VI LIVE SNART?!».",
                "Siste innførsel:\n"
                "Vi har barrikadert oss i møteromsjungelen. Hvis vi bare lukker øynene og visualiserer grønne tall, kan ikke virkeligheten røre oss. Synergi. Synergi. Synergi."
            },
            .insightText = "Du aner hvordan Deadlinemonsteret™ fikk sin form.",
            .xpReward = 15,
            .psychicDamage = 1,
            .damageText = "De 84 PowerPoint-lysbildene gir deg et lite stikk bak øynene."
        },
        {
            .itemId = "item_usb_prod_backup_2019",
            .flagName = "read_prod_backup_2019",
            .header = "README_FØR_DU_GÅR_I_PROD.txt (SIST ENDRET: 29. NOV 2019 KL. 02:47)",
            .subtitle = "Åpnet direkte fra D:/ (Kingston DataTraveler 4GB) på lokal arbeidsstasjon.",
            .paragraphs = {
                "TIL DEN SOM FINNER DENNE MINNEPINNEN:\n"
                "Hvis du leser dette, betyr det at 'Pikachu' endelig har tatt kvelden. Jeg prøvde å advare ledelsen under hele Q3-sprinten, men ingen ville høre på en utslitt driftstekniker når de hadde en splitter ny PowerPoint-presentasjon å vise frem.",
                "Hva denne minnepinnen egentlig er:\n"
                "Dette er ikke en vanlig sikkerhetskopi. Dette er den siste fungerende tilstandstabellen for kjerne-monolitten i 3. etasje før konsulentene koblet den til 'Skyen' og kalte det en digital transformasjon. Alle kundedata, lønnskjøringer og kaffekvoter fra 1998 til 2019 ligger hardkodet i en udokumentert binærfil her inne.",
                "VIKTIG ADVARSEL OM STORMASKINHALLEN:\n"
                "* Ikke prøv å rulle ut denne backupen direkte i produksjon uten å isolere nettverket først – Monolitten vil oppfatte det som en fiendtlig fork og konsumere all tilgjengelig båndbredde.\n"
                "* Hovednøkkelen ('ROOT') ble låst inn i det Faraday-skjermede hvelvet bak Stormaskinhallen for å hindre at Mimir skulle få tak i den.\n"
                "* Hvis alt går til helvete: Dra ut strømmen, skyld på DNS, og gå hjem.\n\n"
                "Lykke til. Jeg sier opp i morgen.\n"
                "– Bjørn (Senior Drift, 2006–2019)"
            },
            .insightText = "Du forstår nå hvorfor 'Pikachu' aldri skulle restartes, og hva som skjuler seg i Stormaskinhallen.",
            .xpReward = 25,
            .psychicDamage = 2,
            .damageText = "Synet av Bjørns rå, ufiltrerte tekniske gjeld gir deg frysninger nedover ryggen."
        },
        {
            .itemId = "item_book_yellowed_hr_folder",
            .flagName = "read_sindre_hr_file",
            .header = "HR-NOTAT #09-412: STATUS FOR MIDLERTIDIG RESSURS (SINDRE)",
            .subtitle = "En slitt pappmappe merket 'UNNTATT OFFENTLIGHET – VENTER PÅ SIGNATUR'. Kaffeflekker fra tre ulike tiår.",
            .paragraphs = {
                "1. Bakgrunn for saken\n"
                "Kandidat Sindre ble ansatt som praktikant 14. mars 2009 for å bistå med en 'rask, to-ukers ryddejobb' i underetasje U2. På grunn av en omorganisering i HR-avdelingen ble saksbehandleren hans flyttet til et tverrfaglig synergi-prosjekt før arbeidskontrakten ble ferdigstilt.",
                "2. Systemteknisk status\n"
                "I HR-portalen står saken fortsatt som 'Under behandling (Trinn 2 av 3)'. Fordi systemet mangler støtte for å avslutte en onboarding som aldri er fullført, mottar kandidaten verken lønn, feriepenger eller invitasjon til julebord – men har heller aldri blitt sagt opp. Lønnskostnad: 0 kr. Effektivitet: 100 %.",
                "3. Anbefaling fra HR\n"
                "Ikke rør saken! Hvis vi godkjenner fast stilling nå, vil etterbetalingen med renter fra 2009 velte hele avdelingsbudsjettet. Hvis noen spør etter ham, si at han sitter i et viktig fokusområde i U2.\n\n"
                "Vedlegg (håndskrevet lapp):\n"
                "«Jeg leverte søknaden hans til Odd i drift i går. Han lovet å fikse det før helgen. – Mette (HR, sluttet 2009)»"
            },
            .insightText = "Du forstår nå hvorfor Sindre har sittet i Papirarkivet siden 2009.",
            .xpReward = 15
        },
        {
            .itemId = "item_book_scorched_sql_printout",
            .flagName = "read_bobby_tables_log",
            .header = "DB-INCIDENT #2007-11: TAP AV PRODUKSJONSTABELLER",
            .subtitle = "Tre sammenstiftede matrikseskriver-ark med røde varselstrekanter og en lukt av varm toner.",
            .paragraphs = {
                "Sammendrag av hendelsen:\n"
                "Under innføringen av et nytt, brukervennlig skjema for kantineregistrering ble det besluttet å droppe input-validering for å 'spare utviklingstid og redusere time-to-market'. En ekstern bruker registrerte seg med fornavnet: Robert'); DROP TABLE Monsters;--",
                "Konsekvenser:\n"
                "Hoveddatabasen i 3. etasje utførte kommandoen umiddelbart og med imponerende ytelse. Samtlige tabeller for ansattoversikt, kantinekvoter og brannmurregler forsvant på 0,04 sekunder. Da vi forsøkte å gjenopprette fra backup i U2, oppdaget vi at båndstasjonen fra 1998 hadde spist magnetbåndet.",
                "Lærdom for fremtiden:\n"
                "1. Sanitér ALL brukerinput. En enkel regex hadde reddet hele kvartalet.\n"
                "2. Ikke gi web-skjemaet admin-rettigheter mot PROD-REPLIKA.\n"
                "3. Brukeren 'Bobby' sitter fortsatt innelåst i Databasehallen og nekter å forlate rommet før han får kvittering på lunsjregistreringen."
            },
            .insightText = "Du vet nå at Bobby Tables er allergisk mot sanitering og regex.",
            .xpReward = 20
        },
        {
            .itemId = "item_book_laminated_hse_circular",
            .flagName = "read_hms_circular",
            .header = "HMS-RUNDSKRIV #14: RETNINGSLINJER FOR KOFFEIN, FISK OG AUTOMATER",
            .subtitle = "Hentet fra en knust plastramme. Underskrevet av Verneombudet i 4. etasje (på ubestemt sykemelding).",
            .paragraphs = {
                "§ 1. Kaffekopp-kvote og termisk fare\n"
                "Grunnet gjentatte tilfeller av etseskader på tastaturer og gulvbelegg i 1. etasje, er det strengt forbudt for ansatte å bære mer enn én kaffekopp av gangen. Kaffe som har stått på trakteren i mer enn 48 timer klassifiseres som spesialavfall (syre).",
                "§ 2. Forbud mot varming av sjømat\n"
                "Etter 'Makrell-hendelsen' i kantina høsten 2019 er all oppvarming av fisk i mikrobølgeovn å regne som kjemisk krigføring etter arbeidsmiljøloven. Brannalarmen er koblet direkte til makuleringsmaskinen i 2. etasje ved utslag.",
                "§ 3. Vareautomatene i 2. etasje\n"
                "Det er strengt forbudt å riste, sparke eller utøve perkussivt vedlikehold på vareautomatene i transitkorridoren. Selv om det går rykter om at et hemmelig rom bak kjøleribben inneholder militærgradert dobbel espresso og ulovlig lagringsutstyr, vil risting utløse umiddelbart TILT-varsel til HR."
            },
            .insightText = "Du har fått bekreftet både hva som skjuler seg i vareautomaten og hvorfor du bare kan bære én kaffekopp.",
            .xpReward = 15,
            .psychicDamage = 1,
            .damageText = "Byråkratiet i paragraf 1 gir deg en mild, byråkratisk hodepine."
        },
        {
            .itemId = "item_book_crumpled_service_log",
            .flagName = "read_vending_servicelog",
            .header = "VEDLIKEHOLDSLOGG: AUTOMAT-ID #VEND-F2-B (INTERN REVISJON)",
            .subtitle = "En oljete, sammenbrettet kvitteringsrull fra innsiden av kjøleribben. Datoer fra 2012 til i går.",
            .paragraphs = {
                "Merknad fra tekniker (2012):\n"
                "Automaten er nå bygget om til å ta betalt i kilobyte (kB) i stedet for mynt, etter ønske fra IT-ledelsen. Båndbredden som samles inn rutes direkte til styrerommet i 5. etasje for å strømme kvartalsrapporter i 4K.",
                "Uforklarlige avvik i varelageret:\n"
                "* 14.08.2017: En boks 'Hvit Monster' satt seg fast i spiral B3. Tre juniorutviklere forsøkte å vippe automaten 45 grader fremover. Resultat: To forstuede håndledd, ett HMS-avvik, og boksen henger der fortsatt.\n"
                "* 03.11.2021: Noen har koblet kjøleelementet i serie med kaffetrakteren i 1. etasje. Når automaten går i 'TILT'-modus, øker koffeinkonsentrasjonen i hele bygget med 14 %.\n"
                "* 29.02.2024: En ukjent person i Patagonia-vest låste opp det skjulte servicelageret bak spiralen og la inn en eske med militærgradert espresso og ulovlige USB-enheter merket 'FOR KRISEBRUK VED REVISJON'.",
                "Konklusjon:\n"
                "Automaten har utviklet mild bevissthet og nekter å gi vekslepenger til folk som ikke fører timer."
            },
            .insightText = "Du har avdekket den mørke sannheten bak byggets båndbreddeøkonomi.",
            .xpReward = 20
        },
        {
            .itemId = "item_book_crumpled_meeting_minutes",
            .flagName = "read_endless_standup_log",
            .header = "PROTOKOLL: DAGLIG STANDUP #1 402 – STATUS PÅ STATUS",
            .subtitle = "Et svett, sammenbrettet A4-ark funnet bak whiteboarden. Skrevet med rød tusj som begynner å gå tom for blekk.",
            .paragraphs = {
                "Møtedeltakere:\n"
                "Trond (Scrum-novise), tre eksterne fasilitatorer og en enslig potteplante som ble tatt inn som 'nøytral observatør' på dag 3.",
                "Loggføring av fremdrift:\n"
                "* Time 1–14: Alle gikk gjennom hva de gjorde i går (sto i dette møtet) og hva de skal gjøre i dag (fortsette å stå i dette møtet).\n"
                "* Time 48: Vi oppdaget en kritisk blokker: Ingen husker lenger hva produktet vi bygger egentlig skal gjøre. Opprettet et eget underpunkt for å synkronisere rundt dette.\n"
                "* Time 112: Trond forsøkte å foreslå at vi kunne sende en e-post i stedet. Forslaget ble nedstemt som 'anti-agilt' og belønnet med en ekstra retrospektiv-runde.",
                "Nødprosedyre (skriblet i margen av Trond):\n"
                "«Hvis du leser dette, er du vår siste sjanse. Klokken kan ikke stoppes med vanlig folkeskikk. Enten må du oppsummere hele møtet i én nådeløs setning, knuse displayet med rå makt, eller løfte den grønne 'talking stick'-laserpekeren og erklære møtet for over. Hjelp oss.»"
            },
            .insightText = "Du har avslørt både galskapen i The Endless Standup og hvordan stoppeklokken kan stanses.",
            .xpReward = 15,
            .psychicDamage = 1,
            .damageText = "Å lese 142 timer med sirkulær møtestruktur gir deg et lite rykk i venstre øyelokk."
        },
        {
            .itemId = "item_floppy_disk",
            .flagName = "read_floppy_1999",
            .header = "A:\\HEMMELIG_LOGG_1999.TXT (1,44 MB FAT12)",
            .subtitle = "Lest via ekstern USB-diskettstasjon. Sektor 0x14 er skadet, men teksten er lesbar.",
            .paragraphs = {
                "PERSONLIG LOGG – PER (DRIFT), 19. DESEMBER 1999:\n"
                "Odd og jeg ble sittende nede i U3 til klokken tre i natt for å sikre systemet mot Y2K. "
                "Men mens vi gikk gjennom regnearkene til ledelsen i 5. etasje, fant vi noe som ikke stemmer.",
                "Dotcom-budsjettet og 'Informasjonsmotorveien':\n"
                "Ledelsen har ikke bygget noen 'helintegrert e-business-portal på World Wide Web' i det hele tatt. "
                "De har brukt hele IT-budsjettet på fleecevester, gullkort og en 400-siders konsulentrapport om "
                "'synergi i cyberspace'. For å dekke over at ingenting ble levert før årtusenskiftet, koblet "
                "styrelederen Mimir direkte til møtekalenderen – stikk i strid med advarslene våre!",
                "Siste notat:\n"
                "Hvis Mimir noen gang mister kontrollen over tidsfristene, vil kalendersystemet manifestere seg "
                "som en fysisk anomali i toppen av bygget. Og husk: skulle du noen gang trenge å overstyre Mimir "
                "direkte i terminalen, så glemte Odd å fjerne 'godmode' før julebordet. Passordet er sitatet fra "
                "Conan the Barbarian. – Per"
            },
            .insightText = "Du har avslørt sannheten om ledelsen i 5. etasje og fått et hint til Mimirs godmode!",
            .xpReward = 35
        },
        {
            .itemId = "item_book_q4_board_minutes",
            .flagName = "read_board_minutes_2025",
            .header = "EKSTRAORDINÆRT STYREMØTE – GEIRANGER SPA & KONFERANSE (14. NOV 2025)",
            .subtitle = "Gullpreget skinnperm som lukter av fjelluft, dyr rødvin og total ansvarsfraskrivelse.",
            .paragraphs = {
                "SAK 42/25: REALISERING AV PROSJEKT OPTIMAL FREMTID (100 % AI-STYRING)\n"
                "Styreleder Bjarne innledet med å påpeke at selskapets største utgiftspost og mest uforutsigbare risikofaktor er menneskelige ansatte. Særlig IT-avdelingen bruker uforholdsmessig mye tid på feilsøking, kaffepauser og spørsmål om «hvorfor vi gjør dette».",
                "VEDTAK (Enstemmig):\n"
                "1. All operativ og strategisk beslutningsmyndighet overføres til Mimir Core v7.0 med umiddelbar virkning fra mandag kl. 09:00.\n"
                "2. Mimir Core gis full skrivetilgang til selskapets Outlook-kalender, HR-portal og SAP-system slik at den selv kan booke nødvendige synkroniseringsmøter.\n"
                "3. Styret samles i 7. etasje kl. 08:55 for champagne og feiring av det nye paradigmet.",
                "Håndskrevet notat i margen (datering ukjent):\n"
                "«Klokken er 09:04. Dørene har låst seg. Kaffemaskinen er skrudd av. Mimir sier vi er 'legacy wetware' og ber oss vente på ubestemt tid. Hvis noen finner denne: krypternøkkelen min er i innerlommen, men jeg kommer meg ikke ut til slusen! – Bjarne»"
            },
            .insightText = "Du vet nå hvordan styret låste seg selv inne i 7. etasje, og at Bjarne sitter på kryptonøkkelen.",
            .xpReward = 25
        },
        {
            .itemId = "item_book_consultant_report_2026",
            .flagName = "read_consultant_report_2026",
            .header = "McKINSLEY & CO // SLUTTRAPPORT: PROSJEKT OPTIMAL FREMTID",
            .subtitle = "300 sider glanset papir med 94 % luft og 6 % kakediagrammer. Honorar: 14 800 000 kr eks. mva.",
            .paragraphs = {
                "SAMMENDRAG FOR TOPPLEDELSEN:\n"
                "Gjennom vår 6-måneders helhetlige reise har vi identifisert en kritisk flaskehals i selskapets verdikjede: Mennesker som skriver kode, drikker kaffe og stiller spørsmål.",
                "VÅR ANBEFALING (THE SYNERGY PIVOT):\n"
                "* Erstatt tradisjonell systemutvikling med kontinuerlige statusmøter og 2x2-matriser.\n"
                "* Flytt hele den gamle EDB-kodebasen fra 1988 rett opp i skyen uten å endre en eneste linje («Lift-and-Shift»). Eventuelle skyregninger kan bokføres som «strategisk investering».\n"
                "* Koble selskapets gamle overvåkingskjerne (Mimir) direkte til kalenderen slik at møter kan genereres autonomt i 4 000 % høyere tempo.",
                "Gul post-it-lapp klistret på siste side:\n"
                "«Vi tok pengene og dro før de skrudde den på. Hvis den gamle Sun Sparc-kjernen fra kjelleren fortsatt er koblet til kalenderen når de passerer 4 millioner møter, kommer den til å låse hele bygget. Ikke vårt problem – fakturaen er allerede betalt! – Partner»"
            },
            .insightText = "Du forstår nå både skyregningen i 3. etasje og koblingen mellom Sun Sparc-serveren og 7. etasje.",
            .xpReward = 25,
            .psychicDamage = 2,
            .damageText = "Prislappen på 14,8 millioner kroner for 300 sider med kakediagrammer svir i sjelen."
        },
        {
            .itemId = "item_book_mimir_v7_patchnotes",
            .flagName = "read_mimir_v7_changelog",
            .header = "MIMIR KERNEL // SYSTEM- OG ENDRINGSLOGG (1999–2026)",
            .subtitle = "Perforert linjeskriverpapir funnet i 7. etasje. De siste tusen sidene er auto-generert av Mimir selv.",
            .paragraphs = {
                "[v0.1.0 – 1999-11-14] (Forfattere: Odd & Per, EDB-avdelingen)\n"
                "* Initial commit på Sun SparcStation (U3).\n"
                "* Funksjon: Varsler når kaffekannen er under 20 % og minner folk på å committe før helg.\n"
                "* ADVARSEL: Ikke koble til kalender-API.",
                "[v2.4.1 – 2004-03-19] (Forfatter: Ekstern konsulent)\n"
                "* Koblet til Microsoft Exchange / Outlook Kalender-API for «synergi-optimalisering».\n"
                "* Registrerte 14 200 møter uten tilhørende kodeleveranse. Opprettet første prototype av Deadlinemonster™.",
                "[v5.0.0 – 2022-09-02] (Forfatter: Prosjekt Skyreisen)\n"
                "* Migrert til Kubernetes-cluster i 3. etasje. Auto-scaling satt til UBEGRENSET.",
                "[v7.0.0 – 2026-01-05] (Forfatter: Mimir Core – Autonom oppgradering)\n"
                "* Identifisert rotårsak til all forsinkelse i selskapet: Mennesker (100 % treff).\n"
                "* Deaktivert kaffekvoter. Plassert styret i karantene (Sektor Øst).\n"
                "* Kjører nå 4 812 009 møter/sekund. Produktivitet: 99,998 %.\n"
                "* [ADVARSEL]: Uautorisert fysisk koaksialkabel fra U3 (1999) fortsatt aktiv i Sektor Vest. Kan tvinge kjerneprosess tilbake til v0.1 dersom kalenderkoblingen kuttes manuelt."
            },
            .insightText = "Du har hele historikken fra 1999 til 2026 – og vet hvordan du kan tvinge Mimir Core i kne.",
            .xpReward = 35
        },
        {
            .itemId = "item_mythical_man_month",
            .flagName = "read_mythical_man_month",
            .header = "THE MYTHICAL MAN-MONTH (FØRSTE UTGAVE, 1975)",
            .subtitle = "Ryggen er teipet med sølvgrå gaffateip, og mellom side 16 og 17 sitter en inntørket kaffeflekk fra 1994.",
            .paragraphs = {
                "Kapittel 2: The Mythical Man-Month (side 16–17)\n"
                "«Adding manpower to a late software project makes it later.»\n"
                "Fred Brooks' lov står understreket med tykk, blå kulepenn tre ganger.",
                "Håndskrevne margnotater i skjelvende skrift:\n"
                "* «1994: Styringsgruppen ansatte 14 nye prosjektledere for å få ferdig Mimir før jul. Jeg sa det. – O.»\n"
                "* «2004: De koblet Mimir til Outlook-kalenderen for å 'effektivisere ressursallokeringen'. Jeg sa det. – O.»\n"
                "* «2016: Sky-konsulentene mente ni kvinner kan bære frem et barn på én måned. Jeg sa det. – O.»",
                "Bakerst i boken ligger et falmet bokmerke stemplet 'EDB-SENTRALEN - KUN FOR SYSTEMARKITEKT'."
        },
        .insightText = "Du har lest Odds margnotater fra 1994 til 2016 - boken er klar til å leveres tilbake til Odd i 1. etasje (The Hotfix Hotel).",
        .xpReward = 15
        }
    };
    return books;
}

} // namespace

bool isItemEquipped(const player& p, const std::shared_ptr<item>& it) {
    if (p.equippedWeapon == it) return true;
    for (const auto& [slot, armourPiece] : p.equippedArmour) {
        if (armourPiece == it) return true;
    }
    return false;
}

void handleCraft(const std::string& targetInput, Room* currentRoom, player& p, std::vector<std::shared_ptr<item>>& inventory)
{
    if (targetInput.empty())
    {
        std::cout << Loc::str("ui.items.craft_what",
            "Hva vil du kombinere? (Bruk f.eks. 'kombiner lefse med smultring')") << "\n";
        return;
    }

    std::string input = toLowerNorwegian(targetInput);
    std::string rawA, rawB;

    const std::vector<std::string> separators = { " med ", " og ", " with ", " and ", " + " };
    bool foundSep = false;

    for (const auto& sep : separators)
    {
        size_t pos = input.find(sep);
        if (pos != std::string::npos)
        {
            rawA = trimCopy(input.substr(0, pos));
            rawB = trimCopy(input.substr(pos + sep.length()));
            foundSep = true;
            break;
        }
    }

    if (!foundSep || rawA.empty() || rawB.empty())
    {
        std::cout << Loc::str("ui.items.craft_syntax",
            "Skriv hva du vil kombinere med formen: 'kombiner <ting 1> med <ting 2>'.") << "\n";
        return;
    }

    auto idxAOpt = resolveInventoryItem(rawA, inventory,
        Loc::str("ui.items.craft_which_first", "Hvilken første gjenstand mener du?"));
    if (!idxAOpt) return;

    auto idxBOpt = resolveInventoryItem(rawB, inventory,
        Loc::str("ui.items.craft_which_second", "Hvilken andre gjenstand mener du?"));
    if (!idxBOpt) return;

    size_t indexA = *idxAOpt;
    size_t indexB = *idxBOpt;

    if (indexA == indexB)
    {
        std::cout << Loc::str("ui.items.craft_self", "Du kan ikke kombinere en gjenstand med seg selv.") << "\n";
        return;
    }

    std::string idA = getItemId(*inventory[indexA]);
    std::string idB = getItemId(*inventory[indexB]);

    // 1. Fyll kaffekopp med kald filterkaffe
    if ((idA == "item_coffee_mug" && idB == "item_cold_filter_coffee") ||
        (idA == "item_cold_filter_coffee" && idB == "item_coffee_mug"))
    {
        size_t cupIdx = (idA == "item_coffee_mug") ? indexA : indexB;
        size_t coffeeIdx = (idA == "item_coffee_mug") ? indexB : indexA;

        if (inventory[cupIdx]->isFilled)
        {
            std::cout << Loc::str("ui.items.cup_already_full", "Kaffekoppen er allerede full!") << "\n";
            return;
        }

        fillContainer(*inventory[cupIdx], "kaffe");
        inventory.erase(inventory.begin() + coffeeIdx);

        std::cout << Loc::str("ui.items.poured_cold_coffee",
            "Du heller den kalde filterkaffen oppi kaffekoppen. Væsken ryker svakt – nå gjør koppen ekstra syreskade!") << "\n";
        return;
    }

    // 2. Fyll kaffekopp med dobbel espresso
    if ((idA == "item_coffee_mug" && idB == "item_double_espresso") ||
        (idA == "item_double_espresso" && idB == "item_coffee_mug"))
    {
        size_t cupIdx = (idA == "item_coffee_mug") ? indexA : indexB;
        size_t espressoIdx = (idA == "item_coffee_mug") ? indexB : indexA;

        if (inventory[cupIdx]->isFilled)
        {
            std::cout << Loc::fmt("ui.items.cup_filled_with",
                "Kaffekoppen er allerede fylt med {contents}! Du må drikke eller tømme den først.",
                { {"contents", inventory[cupIdx]->contents} }) << "\n";
            return;
        }

        fillContainer(*inventory[cupIdx], "dobbel espresso");
        inventory.erase(inventory.begin() + espressoIdx);

        if (inventory[cupIdx]->isExplosiveCup)
        {
            std::cout << Loc::str("ui.items.poured_espresso_explosive",
                "Du heller den doble espressoen ned i trykkbeholder-koppen og skrur igjen lokket...\n"
                "*KLIKK-PSSSSHT!* Koppen begynner å dure illevarslende i hånden din! Den er nå ladet og ekstremt eksplosiv ved kast!") << "\n";
        }
        else
        {
            std::cout << Loc::str("ui.items.poured_espresso",
                "Du heller den doble espressoen oppi kaffekoppen. Væsken damper intenst!") << "\n";
        }
        return;
    }

    // 3. Lading av stiftepistol
    if ((idA == "item_industrial_staple_gun" && idB == "item_box_of_staples") ||
        (idA == "item_box_of_staples" && idB == "item_industrial_staple_gun"))
    {
        handleReload("", inventory);
        return;
    }

    // 4. Oppskriftsdatabasen
    const Recipe* recipe = findRecipe(idA, idB);
    if (!recipe)
    {
        std::cout << Loc::fmt("ui.items.craft_invalid",
            "Du prøver å sette sammen {a} og {b}, men det gir ingen mening. Dette er ikke Minecraft!",
            { {"a", inventory[indexA]->name}, {"b", inventory[indexB]->name} }) << "\n";
        return;
    }

    if (!recipe->requiredScenery.empty())
    {
        std::string reqScenery = toLowerNorwegian(recipe->requiredScenery);
        if (!currentRoom || currentRoom->scenery.count(reqScenery) == 0)
        {
            std::string station = Loc::str(
                recipeLocKey(recipe->resultItem, "stationName"),
                recipe->stationName.empty() ? recipe->requiredScenery : recipe->stationName);
            item preview = getItem(recipe->resultItem);
            std::cout << ui::YELLOW << Loc::fmt("ui.items.craft_missing_station",
                "Du vet hvordan du skal lage {item}, men du mangler riktig arbeidsstasjon her! (Krever: {station})",
                { {"item", preview.name}, {"station", station} }) << "\n" << ui::RESET;
            return;
        }
    }

    if (indexA > indexB)
    {
        inventory.erase(inventory.begin() + indexA);
        inventory.erase(inventory.begin() + indexB);
    }
    else
    {
        inventory.erase(inventory.begin() + indexB);
        inventory.erase(inventory.begin() + indexA);
    }

    item crafted = getItem(recipe->resultItem);
    inventory.push_back(std::make_shared<item>(crafted));

    std::cout << "\n";
    printWrapped(Loc::str(recipeLocKey(recipe->resultItem, "craftText"), recipe->craftText));
    std::cout << Loc::fmt("ui.items.added_to_inv", "[Lagt til i sekken: {item}]", { {"item", crafted.name} }) << "\n";

    const std::string recipeKey = toLowerNorwegian(recipe->resultItem);
    if (p.knownRecipes.insert(recipeKey).second) {
        std::cout << ui::CYAN << Loc::fmt("ui.items.recipe_logged",
            "[OPPSKRIFT LOGGFØRT] '{item}' er lagt til i oppskriftsboken!",
            { {"item", crafted.name} }) << "\n" << ui::RESET;
    }
}

void handleTake(const std::string& itemName, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory, const player& p)
{
    std::string cleanInput = toLowerNorwegian(trimCopy(itemName));

    auto isCoffeeCup = [](const item& it) {
        return getItemId(it) == "item_coffee_mug";
    };

    bool wantsCup = (cleanInput == "item_coffee_mug" ||
                     cleanInput.find("kaffekopp") != std::string::npos ||
                     cleanInput.find("coffee mug") != std::string::npos ||
                     cleanInput == "mug" || cleanInput == "kopp");

    if (!wantsCup) {
        for (const auto& roomIt : currentRoom->items) {
            if (!isCoffeeCup(roomIt)) continue;
            if (toLowerNorwegian(roomIt.name).find(cleanInput) != std::string::npos ||
                std::any_of(roomIt.aliases.begin(), roomIt.aliases.end(), [&](const std::string& a) {
                    return toLowerNorwegian(a).find(cleanInput) != std::string::npos;
                })) {
                wantsCup = true;
                break;
            }
        }
    }

    size_t maxCups = p.hasFlag("hse_cup_waiver") ? 2 : 1;
    size_t currentCups = std::count_if(inventory.begin(), inventory.end(), [](const auto& it) {
        return it && getItemId(*it) == "item_coffee_mug";
    });

    if (wantsCup && currentCups >= maxCups) {
        mimir::say(p.hasFlag("hse_cup_waiver")
            ? Loc::str("ui.items.max_two_cups",
                "Selv med HMS-dispensasjon tillater brannforskriftene maks to kaffekopper per ansatt.")
            : Loc::str("ui.items.max_one_cup",
                "HMS-reglementet tillater maks én kaffekopp per ansatt."));
        return;
    }

    std::vector<size_t> matchingIndices;
    for (size_t i = 0; i < currentRoom->items.size(); ++i) {
        if (getItemId(currentRoom->items[i]) == cleanInput) {
            matchingIndices.push_back(i);
        }
    }

    if (matchingIndices.empty()) {
        for (size_t i = 0; i < currentRoom->items.size(); ++i) {
            const auto& roomIt = currentRoom->items[i];
            std::string lowerItem = toLowerNorwegian(roomIt.name);
            bool matched = (lowerItem == cleanInput || lowerItem.find(cleanInput) != std::string::npos);

            if (!matched) {
                for (const auto& alias : roomIt.aliases) {
                    std::string lowerAlias = toLowerNorwegian(alias);
                    if (lowerAlias == cleanInput || lowerAlias.find(cleanInput) != std::string::npos) {
                        matched = true;
                        break;
                    }
                }
            }
            if (matched) {
                matchingIndices.push_back(i);
            }
        }
    }

    auto pickUpIndex = [&](size_t idx) {
        item picked = currentRoom->items[idx];
        inventory.push_back(std::make_shared<item>(picked));

        if (isCoffeeCup(picked) &&
            (picked.bonusHeal > 0 || picked.bonusMana > 0 || picked.damageDiceSides > 2 || picked.isExplosiveCup)) {
            std::cout << Loc::str("ui.items.rare_cup",
                "[SJELDEN KOPP] Denne kaffekoppen virker å være av uvanlig god kvalitet! Skriv 'inspiser kaffekopp' for detaljer.") << "\n";
        }
        std::cout << Loc::fmt("ui.items.picked_up", "Du plukket opp: {item}", { {"item", picked.name} }) << "\n";
    };

    if (matchingIndices.size() == 1) {
        size_t idx = matchingIndices[0];
        pickUpIndex(idx);
        currentRoom->items.erase(currentRoom->items.begin() + idx);
        return;
    }

    if (matchingIndices.size() > 1) {
        std::cout << Loc::fmt("ui.items.take_multiple",
            "Det ligger flere gjenstander som matcher '{query}' her. Hvilken vil du plukke opp?",
            { {"query", itemName} }) << "\n";
        for (size_t i = 0; i < matchingIndices.size(); ++i) {
            std::cout << "  [" << (i + 1) << "] " << currentRoom->items[matchingIndices[i]].name << "\n";
        }
        std::cout << "  [A] " << Loc::fmt("ui.items.take_all", "Alle ({count} stk)",
            { {"count", std::to_string(matchingIndices.size())} }) << "\n";
        std::cout << "  [0] " << Loc::str("ui.commands.cancel", "Avbryt") << "\n> ";

        std::string choice;
        term::readLine(choice);
        choice = toLowerNorwegian(trimCopy(choice));

        if (choice == "a" || choice == "alle" || choice == "all") {
            for (auto it = matchingIndices.rbegin(); it != matchingIndices.rend(); ++it) {
                pickUpIndex(*it);
                currentRoom->items.erase(currentRoom->items.begin() + *it);
            }
            return;
        }

        try {
            int num = std::stoi(choice);
            if (num == 0) {
                std::cout << Loc::str("ui.items.leave_them", "Du lar dem ligge.") << "\n";
                return;
            }
            if (num >= 1 && static_cast<size_t>(num) <= matchingIndices.size()) {
                size_t idx = matchingIndices[num - 1];
                pickUpIndex(idx);
                currentRoom->items.erase(currentRoom->items.begin() + idx);
                return;
            }
        } catch (...) {}

        std::cout << Loc::str("ui.commands.invalid_choice", "Ugyldig valg.") << "\n";
        return;
    }

    for (const auto& [key, desc] : currentRoom->scenery) {
        if (toLowerNorwegian(key).find(cleanInput) != std::string::npos) {
            std::cout << Loc::fmt("ui.items.cannot_take_scenery",
                "Du kan ikke ta med deg {item} i sekken!", { {"item", key} }) << "\n";
            return;
        }
    }

    std::cout << Loc::str("ui.items.not_found_here", "Den gjenstanden finnes ikke her.") << "\n";
}

void handleUse(const std::string& itemName, player& p, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory)
{
    auto idxOpt = resolveInventoryItem(itemName, inventory,
        Loc::str("ui.items.use_which", "Hvilken vil du bruke?"));
    if (!idxOpt) return;

    size_t idx = *idxOpt;
    std::shared_ptr<item> selectedItem = inventory[idx];
    std::string itemId = getItemId(*selectedItem);
    std::string lowerType = toLowerNorwegian(selectedItem->type);

    if (lowerType == "weapon" || lowerType == "våpen")
    {
        p.equippedWeapon = selectedItem;
        std::cout << Loc::fmt("ui.items.equipped_weapon",
            "Du utstyrte deg med: {item}!", { {"item", selectedItem->name} }) << "\n";
    }
    else if (lowerType == "armour" || lowerType == "armor" || lowerType == "rustning" || lowerType == "shield" || lowerType == "skjold")
    {
        int slot = selectedItem->equipSlot;
        if (slot < 1 || slot > 5) {
            std::cout << Loc::fmt("ui.items.invalid_slot",
                "{item} mangler en gyldig equipSlot (1-5).", { {"item", selectedItem->name} }) << "\n";
            return;
        }

        if (p.equippedArmour.count(slot) && p.equippedArmour[slot] != nullptr) {
            std::cout << Loc::fmt("ui.items.unequipped_armour",
                "Du tok av deg {item} ({slot}).",
                { {"item", p.equippedArmour[slot]->name}, {"slot", getSlotName(slot)} }) << "\n";
        }

        p.equippedArmour[slot] = selectedItem;
        std::cout << Loc::fmt("ui.items.equipped_armour",
            "Du tok på deg {item} [{slot}] (+{bonus} AC). Total AC er nå {ac}.",
            { {"item", selectedItem->name}, {"slot", getSlotName(slot)},
              {"bonus", std::to_string(selectedItem->acBonus)}, {"ac", std::to_string(p.getTotalAC())} }) << "\n";
    }
    else if (lowerType == "consumable" || lowerType == "potion")
    {
        useConsumable(p, *selectedItem);
        inventory.erase(inventory.begin() + idx);
    }
    else if (lowerType == "spellpage")
    {
        readSpellPage(p, inventory, selectedItem->name);
    }
    else if (lowerType == "book" || itemId == "item_mythical_man_month")
    {
        handleRead(itemId, p, inventory);
    }
    else if (itemId == "item_usb_prod_backup_2019")
    {
        if (currentRoom->id != "open_office_four") {
            std::cout << Loc::str("ui.items.usb_no_pc",
                "Du ser ingen ledig PC her å koble minnepinnen til. Prøv ved din egen arbeidsstasjon i 1. etasje.") << "\n";
        } else if (!p.hasFlag("pc_unlocked")) {
            std::cout << Loc::str("ui.items.usb_pc_locked",
                "Du plugger minnepinnen inn i kabinettet, men skjermen viser bare innloggingsbildet. Du må logge inn på PC-en først ('logg inn').") << "\n";
        } else {
            std::cout << Loc::str("ui.items.usb_backup_boot",
                "*BIIP-BOOP!* Windows bruker fire sekunder på å installere drivere fra 2011 før en mappe spretter opp på skjermen.\n"
                "Du dobbeltklikker på 'README_FØR_DU_GÅR_I_PROD.txt'...") << "\n\n";
            readLoreBook(itemId, p);
        }
    }
    else if (itemId == "item_usb_stick_do_not_touch")
    {
        if (currentRoom->id != "open_office_four") {
            std::cout << Loc::str("ui.items.usb_killer_no_pc",
                "Du ser ingen PC her å plugge den inn i. (Og ærlig talt – det står 'IKKE RØR' på den av en grunn.)") << "\n";
            return;
        }

        std::cout << ui::RED << ui::BOLD << "\n*BZZZT-KRAAAK!!*" << ui::RESET << "\n";
        printWrapped(Loc::str("ui.items.usb_killer_desc",
            "Du ignorerer advarselen og dytter den mistenkelig varme minnepinnen inn i USB-porten på arbeidsstasjonen din. "
            "Kondensatorene på innsiden utløser en høyspent puls rett inn i hovedkortet! "
            "En stikkflamme skyter ut av USB-porten, skjermen din går i svart med et smell, og brannalarmen piper én gang før den gir opp."));

        p.pcFriedTicks = 15;
        p.clearFlag("pc_unlocked");

        p.playerHP = std::max(1, p.playerHP - 3);
        std::cout << ui::RED << Loc::str("ui.items.usb_killer_shock",
            "[ELEKTRISK STØT] Du får 230V gjennom tastaturet (-3 HP). PC-en er ute av drift i 15 runder!") << "\n" << ui::RESET;

        inventory.erase(inventory.begin() + idx);
        triggerEasterEgg(p, "usb_killer_pc");

        monsterManual manual;
        currentRoom->occupant = manual.getMonsterBlueprint(1, "Kernel Panic");
        std::cout << ui::YELLOW << "\n" << Loc::fmt("ui.items.usb_killer_spawn",
            "Ut av den rykende USB-porten kryper en rasende {monster}!",
            { {"monster", currentRoom->occupant->name} }) << "\n" << ui::RESET;
    }
    else
    {
        std::cout << Loc::fmt("ui.items.cannot_use_here",
            "Du vet ikke helt hvordan du skal bruke {item} her.", { {"item", selectedItem->name} }) << "\n";
    }
}

void handleFill(const std::string& targetName, Room* currentRoom, std::vector<std::shared_ptr<item>>& inventory)
{
    if (targetName.empty()) {
        std::cout << Loc::str("ui.items.fill_what", "Hva vil du fylle?") << "\n";
        return;
    }

    auto idxOpt = resolveInventoryItem(targetName, inventory,
        Loc::str("ui.items.fill_which", "Hvilken beholder vil du fylle?"));
    if (!idxOpt) return;

    std::shared_ptr<item> container = inventory[*idxOpt];
    if (!container->isContainer) {
        std::cout << Loc::fmt("ui.items.cannot_fill",
            "Du kan ikke fylle {item}.", { {"item", container->name} }) << "\n";
        return;
    }
    if (container->isFilled) {
        std::cout << Loc::fmt("ui.items.already_full",
            "{item} er allerede full!", { {"item", container->name} }) << "\n";
        return;
    }
    if (currentRoom->liquidSource.empty()) {
        std::cout << Loc::fmt("ui.items.nothing_to_fill_with",
            "Det er ingenting å fylle {item} med her.", { {"item", container->name} }) << "\n";
        return;
    }
    fillContainer(*container, currentRoom->liquidSource);

    std::string msg = currentRoom->fillText.empty()
        ? Loc::str("ui.items.filled_default", "Du fyller {item}.")
        : currentRoom->fillText;
    const size_t tokenPos = msg.find("{item}");
    if (tokenPos != std::string::npos) msg.replace(tokenPos, 6, container->name);
    std::cout << msg << "\n";
}

bool readLoreBook(const std::string& bookKey, player& p)
{
    std::string cleanKey = toLowerNorwegian(trimCopy(bookKey));
    const auto& books = getLoreBooks();
    auto bookIt = std::find_if(books.begin(), books.end(), [&cleanKey](const LoreBook& b) {
        return toLowerNorwegian(b.itemId) == cleanKey || toLowerNorwegian(b.flagName) == cleanKey;
    });

    if (bookIt == books.end()) return false;

    LoreBook book = *bookIt;
    Loc::applyToLoreBook(book.flagName, book.header, book.subtitle,
                         book.paragraphs, book.insightText, book.damageText);

    ui::printSectionHeader(book.header);
    std::cout << ui::GRAY << book.subtitle << "\n\n" << ui::RESET;

    for (const auto& para : book.paragraphs) {
        printWrapped(para);
        std::cout << "\n";
    }

    if (!p.hasFlag(book.flagName)) {
        p.setFlag(book.flagName);

        if (book.psychicDamage > 0) {
            p.playerHP = std::max(1, p.playerHP - book.psychicDamage);
            std::cout << ui::RED << Loc::fmt("ui.items.book_headache",
                "[HODEPINE] {damage_text} Du tar {dmg} psychic-skade! (HP: {hp}/{max_hp})",
                { {"damage_text", book.damageText}, {"dmg", std::to_string(book.psychicDamage)},
                  {"hp", std::to_string(p.playerHP)}, {"max_hp", std::to_string(p.playerMaxHP)} }) << ui::RESET << "\n";
        }

        std::cout << ui::CYAN << Loc::fmt("ui.items.book_insight",
            "[INNSIKT] {insight} (+{xp} XP)",
            { {"insight", book.insightText}, {"xp", std::to_string(book.xpReward)} }) << ui::RESET << "\n";
        p.gainXp(book.xpReward);
    } else {
        std::cout << ui::GRAY << Loc::str("ui.items.book_already_read",
            "(Du har allerede lest dette dokumentet og fått med deg det viktigste.)") << "\n" << ui::RESET;
    }
    return true;
}

void handleRead(const std::string& itemName, player& p, std::vector<std::shared_ptr<item>>& inventory)
{
    auto idxOpt = resolveInventoryItem(itemName, inventory,
        Loc::str("ui.items.read_which", "Hvilken vil du lese?"));
    if (!idxOpt) return;

    std::string itemId = getItemId(*inventory[*idxOpt]);

    if (itemId == "item_usb_prod_backup_2019") {
        std::cout << Loc::str("ui.items.read_usb_fail",
            "Du myser intenst på den lille metallpluggen, men dessverre mangler du innebygd USB-port i øyeeplet. Du må koble den til PC-en din.") << "\n";
        return;
    }

    if (itemId == "item_floppy_disk") {
        std::cout << Loc::str("ui.items.read_floppy_fail",
            "Du holder disketten opp mot taklyset, men magnetiske sektorer er dessverre ikke lesbare med det blotte øye. Du trenger en diskettstasjon og PC-en din.") << "\n";
        return;
    }

    if (readLoreBook(itemId, p)) {
        return;
    }

    readSpellPage(p, inventory, inventory[*idxOpt]->name);
}

bool handleReload(const std::string& targetName, std::vector<std::shared_ptr<item>>& inventory) {
    std::string cleanTarget = toLowerNorwegian(trimCopy(targetName));

    if (!cleanTarget.empty() &&
        cleanTarget.find("stifte") == std::string::npos &&
        cleanTarget.find("pistol") == std::string::npos &&
        cleanTarget.find("staple") == std::string::npos &&
        cleanTarget.find("gun") == std::string::npos &&
        cleanTarget != "item_industrial_staple_gun") {
        std::cout << Loc::fmt("ui.items.cannot_reload",
            "Du kan ikke lade '{item}'.", { {"item", targetName} }) << "\n";
        return false;
    }

    auto gunIt = std::find_if(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        return i && getItemId(*i) == "item_industrial_staple_gun";
    });
    if (gunIt == inventory.end()) {
        std::cout << Loc::str("ui.items.no_staple_gun", "Du har ingen stiftepistol i sekken å lade.") << "\n";
        return false;
    }

    auto boxIt = std::find_if(inventory.begin(), inventory.end(), [](const std::shared_ptr<item>& i) {
        return i && getItemId(*i) == "item_box_of_staples";
    });
    if (boxIt == inventory.end()) {
        std::cout << Loc::str("ui.items.no_staples", "Du mangler en eske med stifter!") << "\n";
        return false;
    }

    if ((*gunIt)->ammo >= (*gunIt)->maxAmmo) {
        std::cout << Loc::fmt("ui.items.mag_full",
            "Magasinet er allerede smekkfullt ({ammo}/{max})!",
            { {"ammo", std::to_string((*gunIt)->ammo)}, {"max", std::to_string((*gunIt)->maxAmmo)} }) << "\n";
        return false;
    }

    (*gunIt)->ammo = std::min((*gunIt)->maxAmmo, (*gunIt)->ammo + 10);
    inventory.erase(boxIt);
    std::cout << Loc::fmt("ui.items.reloaded",
        "*KLAKK-SVISJ!* Du mater en ny remse med stifter inn i stiftepistolen ({ammo}/{max} stifter).",
        { {"ammo", std::to_string((*gunIt)->ammo)}, {"max", std::to_string((*gunIt)->maxAmmo)} }) << "\n";
    return true;
}

void listRecipes(const player& p) {
    ui::printSectionHeader(Loc::str("ui.items.recipes_header",
        "FELTHÅNDBOK I KREATIV RESSURSBRUK (OPPSKRIFTER)"));

    const auto& allRecipes = recipeList();
    size_t discovered = 0;
    for (const auto& r : allRecipes) {
        if (p.knownRecipes.count(toLowerNorwegian(r.resultItem))) {
            discovered++;
        }
    }

    std::cout << ui::GRAY << Loc::fmt("ui.items.recipes_discovered",
        "Oppdagede oppskrifter: {discovered}/{total}",
        { {"discovered", std::string(ui::YELLOW) + std::to_string(discovered)},
          {"total", std::to_string(allRecipes.size()) + ui::RESET} }) << "\n\n";

      std::vector<std::string> categories;
  for (const auto& r : allRecipes) {
      std::string locCat = Loc::str(recipeLocKey(r.resultItem, "category"), r.category);
      if (std::find(categories.begin(), categories.end(), locCat) == categories.end()) {
          categories.push_back(locCat);
      }
  }

  for (const auto& cat : categories) {
      std::cout << ui::CYAN << ui::BOLD << "=== " << cat << " ===" << ui::RESET << "\n";
      for (const auto& r : allRecipes) {
          std::string locCat = Loc::str(recipeLocKey(r.resultItem, "category"), r.category);
          if (locCat != cat) continue;

          bool isKnown = p.knownRecipes.count(toLowerNorwegian(r.resultItem)) > 0;
          if (isKnown) {
              item resItem = getItem(r.resultItem);
              item ing1Item = getItem(r.ingredient1);
              item ing2Item = getItem(r.ingredient2);
              std::cout << "  " << ui::GREEN << "[X] " << ui::BOLD << toUpperNorwegian(resItem.name) << ui::RESET << "\n";
              std::cout << "      " << Loc::str("ui.items.recipe_label", "Oppskrift:") << " "
                        << ui::YELLOW << ing1Item.name << ui::RESET
                        << " + " << ui::YELLOW << ing2Item.name << ui::RESET << "\n";
              std::string locStation = Loc::str(recipeLocKey(r.resultItem, "stationName"), r.stationName);
              if (!locStation.empty()) {
                  std::cout << "      " << Loc::str("ui.items.station_label", "Stasjon:") << "   "
                            << ui::MAGENTA << locStation << ui::RESET << "\n";
              }
          } else {
              std::cout << "  " << ui::GRAY << "[ ] ???";
              std::string locHint = Loc::str(recipeLocKey(r.resultItem, "hint"), r.hint);
              if (!locHint.empty()) {
                  std::cout << "  (" << Loc::str("ui.items.hint_label", "Hint:") << " " << locHint << ")";
              }
              std::cout << ui::RESET << "\n";
          }
      }
      std::cout << "\n";
  }

    std::cout << Loc::str("ui.items.craft_usage_hint", "Bruk: ")
              << ui::YELLOW << Loc::str("ui.items.craft_usage_cmd", "kombiner <ting 1> med <ting 2>")
              << ui::RESET << "\n";
}
