#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "Consumables.h"
#include "Spells.h"
#include "Utils.h"
#include <algorithm>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {

static std::string getSlotName(int slot) {
    switch (slot) {
        case 1: return "Hode";
        case 2: return "Kropp";
        case 3: return "Armer";
        case 4: return "Ben";
        case 5: return "Skjold";
        default: return "Ukjent";
    }
}

struct LoreBook {
    std::string itemName;
    std::string header;
    std::string subtitle;
    std::vector<std::string> paragraphs;
    std::string flagName;
    std::string insightText;
    int xpReward = 15;
    int psychicDamage = 0;
    std::string damageText = "";
};

const std::vector<LoreBook>& getLoreBooks() {
    static const std::vector<LoreBook> books = {
        // 1. SYNERGIENS MANIFEST
        {
            .itemName = "synergiens manifest",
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
            .flagName = "read_synergy_manifest",
            .insightText = "Du forstår nå Sirkelens indre logikk.",
            .xpReward = 15,
            .psychicDamage = 3,
            .damageText = "Hjernen din prøver å kompilere tre kapitler med ren konsulentsvada."
        },

        // 2. MIMIR SIKKERHETSREVISJON (1999)
        {
            .itemName = "mimir sikkerhetsrevisjon",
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
            .flagName = "read_mimir_audit",
            .insightText = "Du har avdekket sannheten om Mimirs opprinnelse og en gammel debug-bakdør.",
            .xpReward = 20
        },

        // 3. HENDELSESRAPPORT 2016
        {
            .itemName = "hendelsesrapport 2016",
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
            .flagName = "read_postmortem_2016",
            .insightText = "Du forstår nå opphavet til flere av anomaliene i 1. etasje.",
            .xpReward = 15
        },

        // 4. HMS-MANUAL U3
        {
            .itemName = "hms-manual u3",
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
            .flagName = "read_hms_u3",
            .insightText = "Du kjenner nå til svakhetene til Monolitten i dypet.",
            .xpReward = 20
        },

        // 5. KRØLLETE DAGBOK
        {
            .itemName = "krøllete dagbok",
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
            .flagName = "read_manager_diary",
            .insightText = "Du aner hvordan Deadlinemonsteret™ fikk sin form.",
            .xpReward = 15,
            .psychicDamage = 1,
            .damageText = "De 84 PowerPoint-lysbildene gir deg et lite stikk bak øynene."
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

void handleCraft(const std::string &targetInput, std::vector<std::shared_ptr<item>> &inventory)
{
