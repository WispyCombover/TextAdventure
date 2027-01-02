#include <iostream>
#include "EasterEggs.h"
#include "Utils.h"
#include "SteamIntegration.h"
#include "Localization.h"

// ==== EASTEREGGS =====
struct EasterEggDef {
    std::string id;
    std::string title;
    std::string hint;
    int xp;
};

const std::vector<EasterEggDef> kEasterEggs = {
    // ================= GENERELLE EASTER EGGS =================
    { "panikk",        "Don't Panic!",              "Hva gjør man når alt går galt på kontoret?", 10 },
    { "xyzzy",         "Colossal Cave-veteran",     "Et berømt magisk ord fra 1976.", 20 },
    { "42",            "Svaret på alt",             "Selv om ingen husker selve spørsmålet.", 15 },
    { "all_your_base", "Zero Wing (1991)",          "Hvem tilhører alle basene dine?", 15 },
    { "sudo",          "Uautorisert eskalering",    "Prøv å tvinge gjennom en kommando som admin.", 15 },
    { "rm_rf",         "Fredags-cowboy",            "Den farligste Linux-kommandoen som finnes.", 20 },
    { "vim",           "Fanget i Vim",              "Hvordan avslutter man egentlig denne editoren?", 15 },
    { "git_blame",     "Speil, speil på veggen",    "Finn ut hvem som skrev den ødelagte koden.", 15 },
    { "iddqd",         "Doom-nostalgi",             "En klassisk juksekode for udødelighet.", 20 },
    { "konami",        "30 ekstra liv",             "Opp, opp, ned, ned...", 20 },
    { "dans",          "Fredagsstemning",           "Slå ut håret ved kaffemaskinen.", 10 },
    { "grue",          "It is pitch black...",      "Pass deg for hva som lurer i mørket (1980).", 15 },
    { "monkey",        "Mighty Pirate™",            "Den ultimate avledningsmanøveren fra Monkey Island.", 15 },
    { "banang",        "Freelance Police",          "Et tilfeldig utbrudd fra en hyperaktiv kanin (1993).", 10 },
    { "sierra",        "Sierra-logikk",             "I gamle eventyrspill trengte man sjelden en grunn til å dø.", 15 },
    { "fork_bomb",     "Eksponentiell vekst",       "Tolv tegn som får enhver Linux-server til å knele.", 20 },
    { "bofh",          "Bastard Operator",          "Når brukerne klager, trenger drift en god forklaring.", 15 },
    { "emacs",         "Editor-krigen",             "Rivalen til editoren du ikke kommer deg ut av.", 15 },
    { "uptime",        "Eldre enn internett",       "Sjekk hvor lenge systemet har kjørt uten omstart.", 15 },
    { "sandwich",      "XKCD #149",               "Den klassiske kommandoen for å få servert mat.", 15 },
    { "hr",            "Anonymt varsel",            "Hvem ringer du når arbeidsmiljøet består av monstre?", 10 },
    { "timer",         "Fakturerbar helt",          "Ukas viktigste oppgave fredag ettermiddag.", 10 },
    { "gdpr",          "Personvernforordningen",    "Fire bokstaver som får enhver leder til å kaldsvette.", 15 },
    { "cake",          "Aperture Science",          "En søt løgn fra et testkammer i 2007.", 15 },
    { "skyrim",        "Vakt i Whiterun",           "Hvorfor en eventyrer endte opp på kontor.", 15 },
    { "solaire",       "Jolly Cooperation",         "En ridderlig hilsen til lyset i mørket.", 15 },
    { "kenobi",        "General Kenobi!",           "Den eneste riktige måten å entre et rom på.", 10 },
    { "chainsaw",      "LucasArts-klassiker",       "Et verktøy som alltid manglet drivstoff på 80-tallet.", 15 },
    { "larry",         "Passordet til Lefty's",     "Hvem sendte deg til bakdøren i 1987?", 15 },
    { "teapot",        "RFC 2324",                  "En veldig spesifikk HTTP-statuskode fra 1998.", 15 },
    { "force_push",    "Lever farlig",              "Hvordan man overskriver kollegaenes arbeid på ett sekund.", 20 },
    { "duck_debug",    "Rubber Duck Debugging",     "Forklar koden din til en gul gummiand i 1. etasje.", 15 },

    // ================= ROM-SPESIFIKKE EASTER EGGS =================
    { "steve_jobs",       "Courage™",                  "Hyllest ved et minimalistisk alter i Frontend-avdelingen.", 15 },
    { "it_crowd",         "Roy & Moss",                "Det eldste trikset i boka hos IT-support.", 15 },
    { "fish_micro",       "Krigserklæring i kantina",  "Det mest forbudte man kan varme opp til lunsj.", 15 },
    { "bikeshedding",     "Parkinsons lov",            "Delta i fargedebatten i The Bikeshed.", 15 },
    { "git_flush",        "git branch -D",             "Kvitt deg med gamle synder på IT-toalettet.", 15 },
    { "usb_killer_pc",    "Curiosity Fried the PC",    "Du ignorerte en tydelig advarsel på en ukjent minnepinne.", 25 },
    { "namaste_overload", "Namaste Overload",          "Overdriv hilsenen i Kulturfløyen (4. etasje).", 15 },
    { "putt_birdie",      "Hole in One (Q4)",          "Ta et slag på putting-matten på Hjørnekontoret (6. etasje).", 20 },
    { "drink_champagne",  "Alkoholfritt opprør",       "Sprett bonus-sjampanjen i Krisehåndteringsrommet (6. etasje).", 15 },
    { "coffee_zero",      "Kaffe-vakuum",              "Prøv å bestille en espresso i Glassatriet (7. etasje).", 20 },
    { "white_toyota",     "Eieren av den hvite Toyotaen", "Løs mysteriet fra 'SV: SV: SV:'-e-postene i kjellergarasjen (U1).", 25 }

};

namespace {

std::string localizedEggTitle(const EasterEggDef& egg) {
    return Loc::str("easter_eggs.defs." + egg.id + ".title", egg.title);
}

std::string localizedEggHint(const EasterEggDef& egg) {
    return Loc::str("easter_eggs.defs." + egg.id + ".hint", egg.hint);
}

std::vector<EggCommand> buildLocalizedEggCommands() {
    std::vector<EggCommand> eggs = {
        // ================= GENERELLE KOMMANDOER =================
        { {"panikk", "panic"}, ArgsMode::None,
          "Du trosser omslaget på din trofaste kopi av The Hitchhiker's Guide to the Galaxy, og lar panikken velte over deg! "
          "De neste femten minuttene tilbringer du hulkende i nærmeste hjørne. "
          "Tårevåt og en smule snørrete bestemmer du deretter for å stramme deg opp, og for å gi det et nytt forsøk.", true, "panikk" },
        { {"xyzzy", "plurgh", "plugh"}, ArgsMode::None, "Ingenting skjer.", false, "xyzzy" },
        { {"42"}, ArgsMode::None, "The answer to life, the universe and everything. And also 'what is six by nine?'", false, "42" },
        { {"all your base", "all your base are belong to us"}, ArgsMode::None, "They set up us the bomb!", false, "all_your_base" },
        { {"sudo"}, ArgsMode::Optional,
          "[MIMIR]: 'Brukeren {name} er ikke i sudoers-filen. Denne hendelsen vil bli rapportert til HR og ledergruppen.'", true, "sudo" },
        { {"rm -rf /", "rm -rf *", "rm -rf"}, ArgsMode::None,
          "[MIMIR]: 'Tilgang nektet. Produksjonsmiljøet er skrivebeskyttet mot fredags-cowboyer.'", true, "rm_rf" },
        { {":q", ":q!", ":wq", "vim"}, ArgsMode::None,
          "Du sitter fast i Vim. Du kommer aldri ut herfra. (Bruk 'avslutt' hvis du faktisk vil lukke spillet.)", true, "vim" },
        { {"git blame"}, ArgsMode::None,
          "Du kjører git blame på hele kontorbygget. Alle feilene peker tilbake på deg selv fra forrige fredag kl. 15:59.", true, "git_blame" },
        { {"iddqd", "idkfa"}, ArgsMode::None,
          "God-mode aktivert! ...Neida. IT-budsjettet dekker dessverre ikke udødelighet i år.", true, "iddqd" },
        { {"opp opp ned ned venstre høyre venstre høyre b a", "up up down down left right left right b a"}, ArgsMode::None,
          "En retro 8-bits fanfare lyder svakt fra PC-høyttaleren! Dessverre har du fremdeles bare ett liv.", true, "konami" },
        { {"dans", "syng", "dance", "sing"}, ArgsMode::None,
          "Du tar en liten seiersdans midt på gulvet. En ensom takplate løsner og drysser litt støv over skuldrene dine.", true, "dans" },
        { {"grue", "tenn lykt", "light lamp", "light lantern"}, ArgsMode::None,
          "Det er bekmørkt her. Du står i akutt fare for å bli spist av en Grue. Heldigvis husker du at du befinner deg i et kontorbygg med flimrende lysrør, så du er trygg. Foreløpig.", false, "grue" },
        { {"se bak deg", "look behind you", "trehodet ape", "three-headed monkey"}, ArgsMode::None,
          "Se bak deg, en trehodet ape! ... Ingen bet på. Alle her er for opptatt med å stirre inn i Slack.", false, "monkey" },
        { {"banang"}, ArgsMode::None,
          "Du roper 'BANANG!' ut i det åpne kontorlandskapet. En utvikler tre rader borte løfter blikket, nikker anerkjennende, og tar på seg hodetelefonene igjen.", false, "banang" },
        { {"dø", "die", "hopp ut vinduet", "jump out window"}, ArgsMode::None,
          "Du snubler i en løs nettverkskabel og dør umiddelbart. En tekstboks dukker opp: 'Takk for at du spilte! Husket du å lagre for fem minutter siden?' ... Neida, du bare forstuet stoltheten.", false, "sierra" },
        { {":(){ :|:& };:", "fork bomb"}, ArgsMode::None,
          "[MIMIR]: 'Kritisk prosessfeil: 14 820 991 instanser av Mimir er nå startet. Alle spør deg samtidig om du har husket å føre timer.'", true, "fork_bomb" },
        { {"bofh", "excuse", "unnskyldning"}, ArgsMode::None,
          "[MIMIR - BOFH-modus]: 'Feilen skyldes kosmisk stråling kombinert med solflekker og brukerens manglende evne til å lese feilmeldingen.'", true, "bofh" },
        { {"emacs"}, ArgsMode::None,
          "Et glimrende operativsystem! Synd den mangler en skikkelig teksteditor.", false, "emacs" },
        { {"uptime", "finger"}, ArgsMode::None,
          "System oppe i 9 842 dager, 14 timer og 22 minutter. Siste omstart: Y2K-forberedelsene i desember 1999. Ikke rør støpselet.", false, "uptime" },
        { {"sudo make me a sandwich", "lag en brødskive", "make me a sandwich"}, ArgsMode::None,
          "[MIMIR]: 'Okay.' ... Dessverre har jeg verken armer eller tilgang til kantina, så du får nøye deg med en virtuell smultring.", true, "sandwich" },
        { {"hr", "ring hr", "varsle", "call hr", "report"}, ArgsMode::None,
          "Du ringer HR. En automatisk telefonsvarer svarer: 'Takk for din henvendelse. Ditt anonyme varsel er loggført under ditt fulle navn og sendt til nærmeste leder for oppfølging.'", false, "hr" },
        { {"før timer", "timeføring", "timer", "log hours", "timesheet"}, ArgsMode::None,
          "Du logger 7,5 timer på prosjektkoden 'INTERNAL_CHAOS_CLEANUP'. Økonomiavdelingen avviser den umiddelbart fordi den mangler kostnadssted.", false, "timer" },
        { {"gdpr"}, ArgsMode::None,
          "Du hvisker 'GDPR' ut i rommet. En makuleringsmaskin i etasjen over starter automatisk av ren refleks.", false, "gdpr" },
        { {"the cake is a lie", "kake", "cake"}, ArgsMode::None,
          "[MIMIR]: 'Når testperioden i produksjon er over, vil det bli servert kake og bedriftshelsetjeneste.' Du vet innerst inne at det ikke finnes noen kake i kantina.", true, "cake" },
        { {"arrow to the knee", "pil i kneet"}, ArgsMode::None,
          "Jeg var en gang en lovende fullstack-utvikler som deg, helt til jeg fikk en udokumentert legacy-API i kneet.", false, "skyrim" },
        { {"praise the sun", "solaire"}, ArgsMode::None,
          "Du strekker armene mot taket i en heroisk V-form under de flimrende lysrørene. Hvis bare koden kunne vært så strålende inkandiserende!", false, "solaire" },
        { {"hello there"}, ArgsMode::None,
          "En mekanisk stemme fra ventilasjonsanlegget svarer umiddelbart: 'General {name}! You are a bold one!'", true, "kenobi" },
        { {"motorsag", "chainsaw", "bensin", "gasoline"}, ArgsMode::None,
          "Du sjekker sekken etter motorsagen fra Maniac Mansion, men husker at du fremdeles ikke har funnet bensin til den. Kanskje den ligger på Mars?", false, "chainsaw" },
        { {"ken sent me"}, ArgsMode::None,
          "En luke i veggen glir opp, et par mistenksomme øyne ser på deg og sier: 'Ken jobber ikke her lenger, han gikk til et konsulenthus.'", false, "larry" },
        { {"teapot", "tekanne", "418"}, ArgsMode::None,
          "[MIMIR]: 'HTTP 418: I'm a teapot. Nekter å trakte kaffe.'", true, "teapot" },
        { {"git push --force", "git push -f"}, ArgsMode::None,
          "[MIMIR]: 'Du force-pushet rett til main kl. 15:59 på en fredag. 14 commits fra kollegaene dine er borte, og CI-pipelinen står i lys lue. Jeg har allerede bestilt flybilletter til deg.'",
          true, "force_push" },

        // ================= ROM-SPESIFIKKE KOMMANDOER =================
        { {"forklar", "snakk med and", "debug", "explain", "talk to duck", "rubber duck"}, ArgsMode::None,
          "Du setter deg ned og forklarer hele kodelogikken din steg for steg til den gigantiske gummianda. Halvveis gjennom setningen innser du at du glemte å returnere verdien i if-blokken. Anda blunker ikke engang.",
          false, "duck_debug", "rubber_duck_sanctum" },

        { {"hold", "iphone", "one more thing"}, ArgsMode::None,
          "Du plukker opp det halvt oppspiste eplet fra pidestallen. En usynlig høyttaler hvisker: 'And one more thing... vi har fjernet hodetelefonutgangen fra kontorstolen din.'",
          false, "steve_jobs", "open_office_three" },

        { {"skru av og på", "reboot", "restart", "turn it off and on", "turn off and on"}, ArgsMode::None,
          "Du trykker på strømknappen til køskjermen, venter ti sekunder og skrur den på igjen. Tallet endrer seg fra '1337' til '1338'. Fremskritt!",
          false, "it_crowd", "it_support" },

        { {"varm fisk", "makrell", "fisk", "heat fish", "microwave fish", "fish"}, ArgsMode::None,
          "Du åpner Whirlpool-mikrobølgeovnen og later som du setter inn en boks med makrell i tomat på full styrke i 4 minutter. Brannalarmen uler advarende i to sekunder før den gir seg.",
          false, "fish_micro", "canteen_main" },

        { {"#ff0000", "#ee0000", "rød", "#f50000", "red"}, ArgsMode::None,
          "Du bryter inn i diskusjonen og foreslår '#F50000' som et kompromiss. Alle tre utviklerne stopper opp, stirrer på deg i ærefrykt, og starter en ny 4-timers workshop rundt forslaget ditt.",
          false, "bikeshedding", "the_bikeshed" },

        { {"flush", "trekk ned"}, ArgsMode::None,
          "Du trekker ned. Rørene gurgler tilfreds, og en uferdig feature-branch fra 2022 forsvinner endelig ut i det store intet.",
          false, "git_flush", "restrooms_it" },

        { {"namaste"}, ArgsMode::None,
          "Du folder hendene, lukker øynene og messer 'NAMASTE!' med slik indre kraft at tre saltlamper begynner å vibrere i resonans. Krystall-Kari nikker i dyp, respektfull stillhet.",
          false, "namaste_overload", "hr_secret_wing" },

        { {"putt", "golf", "slå ball", "hit ball"}, ArgsMode::None,
          "Du griper gullputteren, sikter nøye over kunstgresset og sender golfballen rett i koppen merket 'Q4 Bonus'! Et usynlig publikum klapper høflig fra høyttalerne i taket.",
          false, "putt_birdie", "f6_ceo_office" },

        { {"sjampanje", "champagne", "skål", "sprett", "toast", "pop cork"}, ArgsMode::None,
          "POP! Korken fyker rett i det lydisolerte taket! Du tar en slurk av den alkoholfrie eplemosten merket 'Q4 Bonuskickoff – AVLYST'. Den smaker syrlig av knuste drømmer og eplekonsentrat.",
          false, "drink_champagne", "f6_crisis_room" },

        { {"bestill kaffe", "espresso", "trakt kaffe", "order coffee", "brew coffee", "make coffee"}, ArgsMode::None,
          "Du trykker febrilsk på den krombelagte espressomaskinen. Skjermen blinker kjølig: 'FEIL 451: Koffein utilgjengelig av strategiske årsaker. Vennligst optimaliser din egen døgnrytme.'",
          false, "coffee_zero", "f7_glass_atrium" }
    };

    for (auto& cmd : eggs) {
        cmd.text = Loc::str("easter_eggs.commands." + std::string(cmd.eggId), cmd.text);
    }

    return eggs;
}

} // namespace

void triggerEasterEgg(player& p, const std::string& id) {
    for (const auto& egg : kEasterEggs) {
        if (egg.id == id) {
            std::string flagKey = "egg_" + egg.id;
            if (p.flags.find(flagKey) == p.flags.end()) {
                steam::unlockAchievement(egg.id);
                p.flags.insert(flagKey);
                std::cout << "\n" << ui::MAGENTA << ui::BOLD
                          << Loc::fmt("easter_eggs.ui.discovered_banner",
                              "[EASTER EGG OPPDAGET: {title}] ",
                              {{"title", localizedEggTitle(egg)}})
                          << ui::YELLOW << "+" << egg.xp << " XP!" << ui::RESET << "\n";
                p.gainXp(egg.xp);
            }
            return;
        }
    }
}

void printEasterEggLog(const player& p) {
    ui::printSectionHeader(Loc::str("easter_eggs.ui.header", "HEMMELIGHETER & EASTER EGGS"));

    auto isRoomSpecific = [](const std::string& id) {
        if (id == "usb_killer_pc") return true;
        for (const auto& cmd : eggCommands()) {
            if (cmd.eggId == id && !cmd.requiredRoomId.empty()) {
                return true;
            }
        }
        return false;
    };

    std::vector<const EasterEggDef*> generalEggs;
    std::vector<const EasterEggDef*> localEggs;
    size_t foundCount = 0;

    for (const auto& egg : kEasterEggs) {
        if (p.flags.count("egg_" + egg.id)) {
            foundCount++;
        }
        if (isRoomSpecific(egg.id)) {
            localEggs.push_back(&egg);
        } else {
            generalEggs.push_back(&egg);
        }
    }

    std::cout << ui::GRAY << Loc::fmt("easter_eggs.ui.total_found",
        "Totalt oppdaget: {found}/{total}",
        {{"found", std::to_string(foundCount)}, {"total", std::to_string(kEasterEggs.size())}})
        << ui::RESET << "\n\n";

    auto printSection = [&](const std::string& header, const std::vector<const EasterEggDef*>& list) {
        size_t sectionFound = 0;
        for (const auto* egg : list) {
            if (p.flags.count("egg_" + egg->id)) sectionFound++;
        }

        std::cout << ui::CYAN << ui::BOLD << "=== " << header << " ("
                  << sectionFound << "/" << list.size() << ") ===" << ui::RESET << "\n";

        for (const auto* egg : list) {
            bool found = p.flags.count("egg_" + egg->id) > 0;
            if (found) {
                std::cout << "  " << ui::GREEN << "[X] " << ui::BOLD << localizedEggTitle(*egg) << ui::RESET
                          << ui::YELLOW << " (+" << egg->xp << " XP)" << ui::RESET << "\n";
            } else {
                std::cout << "  " << ui::GRAY << Loc::fmt("easter_eggs.ui.locked_entry",
                    "[ ] ???  (Hint: {hint})",
                    {{"hint", localizedEggHint(*egg)}}) << ui::RESET << "\n";
            }
        }
        std::cout << "\n";
    };

    printSection(Loc::str("easter_eggs.ui.general_section", "GENERELLE HEMMELIGHETER"), generalEggs);
    printSection(Loc::str("easter_eggs.ui.local_section", "STEDBUNDNE HEMMELIGHETER"), localEggs);
}

const std::vector<EggCommand>& eggCommands() {
    static std::vector<EggCommand> cached;
    static Language cachedLang = static_cast<Language>(-1);
    if (cachedLang != Loc::currentLanguage()) {
        cached = buildLocalizedEggCommands();
        cachedLang = Loc::currentLanguage();
    }
    return cached;
}
