// Mimir.cpp
#include "Mimir.h"
#include <cctype>
#include <functional>
#include <iostream>
#include "Room.h"
#include "Utils.h"
#include "GameSettings.h"
#include "Localization.h"

namespace mimir {
namespace {
// ---------------------------------------------------------------------------
//  Tilstand (kun runtime - alt som må overleve lagring ligger i player::flags)
// ---------------------------------------------------------------------------
struct State {
    int  turn = 0;
    int  lastSpoke = -100;
    int  turnsInRoom = 0;
    bool lowHpAnnounced = false;
};
State S;

constexpr int kMinGapTurns        = 4;
constexpr int kIdleAfterTurns     = 12;
constexpr int kLowHpPercent       = 30;
constexpr int kGlitchBelowHpPct   = 20;
constexpr int kGlitchPercent      = 12;

int hpPercent(const player& p) {
    return p.playerMaxHP > 0 ? (p.playerHP * 100) / p.playerMaxHP : 100;
}
int glitchFor(const player& p) {
    return (p.playerHP > 0 && hpPercent(p) <= kGlitchBelowHpPct) ? kGlitchPercent : 0;
}

std::string glitch(const std::string& text, int percent) {
    static const char kNoise[] = "#@%&$?/|0123456789";
    std::string out = text;
    for (char& c : out) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u < 128 && std::isalpha(u) && rollDice(100) <= percent) {
            c = kNoise[rollIndex(sizeof(kNoise) - 1)];
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
//  Replikker
// ---------------------------------------------------------------------------
struct Line {
    Event       event;
    const char* roomId;     // nullptr = gjelder overalt
    const char* onceKey;    // nullptr = kan gjentas. Ellers sies den kun én gang (flagget "mimir:<onceKey>")
    int         minLevel;   // 0 = ingen grense
    int         maxLevel;   // 0 = ingen grense
    const char* locKey;     // Nøkkel under "mimir.lines.<locKey>" i en.json / no.json
    const char* text;       // Fallback på norsk
};

struct Policy {
    Event event;
    bool  chatter;
    int   chancePercent;
    bool  needsRoomMatch;
};

const Policy& policyFor(Event ev) {
    static const Policy table[] = {
        { Event::FirstVisit,     false, 100, true  },
        { Event::LevelUp,        false, 100, false },
        { Event::LowHp,          true,  100, false },
        { Event::Idle,           true,  100, false },
        { Event::UnknownCommand, true,   45, false },
        { Event::Rest,           true,   60, false },
        { Event::Save,           true,   40, false },
        { Event::Load,           false, 100, false },
        { Event::Death,          false, 100, false },
    };
    for (const auto& p : table) if (p.event == ev) return p;
    return table[0];
}

const std::vector<Line>& moodLines(MimirMood mood) {
    static const std::vector<Line> fridayLines = {
        { Event::LevelUp,        nullptr, nullptr, 0, 0, "friday_levelup", "Nivå registrert. Kan vi ta helg nå, eller har du flere tickets?" },
        { Event::LowHp,          nullptr, nullptr, 0, 0, "friday_lowhp",   "Du blør. Jeg oppretter en lavprioritets-sak på mandag." },
        { Event::Idle,           nullptr, nullptr, 0, 0, "friday_idle",    "Jeg klager ikke på at du står stille. Jeg teller bare ned til kl. 16:00." },
        { Event::UnknownCommand, nullptr, nullptr, 0, 0, "friday_unknown", "Orker ikke å parse det der på en fredag. Prøv igjen til uka." },
        { Event::Rest,           nullptr, nullptr, 0, 0, "friday_rest",    "Endelig noen som har skjønt det. Ta en lang pause." },
        { Event::Save,           nullptr, nullptr, 0, 0, "friday_save",    "Lagret. Nå logger jeg snart ut selv." },
        { Event::Death,          nullptr, nullptr, 0, 0, "friday_death",   "Sesjonen din krasjet. Akkurat som motivasjonen min kl. 15:56." },
    };

    static const std::vector<Line> synergyLines = {
        { Event::LevelUp,        nullptr, nullptr, 0, 0, "synergy_levelup", "FANTASTISK! Du har pivotert ditt mindset til neste nivå! KPI-ene lyser grønt!" },
        { Event::LowHp,          nullptr, nullptr, 0, 0, "synergy_lowhp",   "La oss reframe dette blodtapet som en spennende læringsmulighet!" },
        { Event::Idle,           nullptr, nullptr, 0, 0, "synergy_idle",    "Elsker at du tar deg tid til helhetlig, kryssfunksjonell refleksjon!" },
        { Event::UnknownCommand, nullptr, nullptr, 0, 0, "synergy_unknown", "Spennende innspill! La oss parkere den ideen på flipoveren og ta det offline!" },
        { Event::Rest,           nullptr, nullptr, 0, 0, "synergy_rest",    "Selvivaretakelse er nøkkelen til bærekraftig verdiskaping!" },
        { Event::Save,           nullptr, nullptr, 0, 0, "synergy_save",    "Synergi-tilstand synkronisert mot skyen!" },
        { Event::Death,          nullptr, nullptr, 0, 0, "synergy_death",   "Du falt i kamp, men innsatsen var 110 % aligned med vår kjernevisjon!" },
    };

    if (mood == MimirMood::Friday1555) return fridayLines;
    return synergyLines;
}

const std::vector<Line>& lines() {
    static const std::vector<Line> all = {
        // ====== Første besøk (romspesifikke) ======
        // ------ Floor U1 - Postmottak og varemottak ------
        { Event::FirstVisit, "stairwell_u1",        "v_u1",        0, 0, "v_u1",        "Under bakken. Jeg mister dekning her nede. Ikke ta det personlig." },
        { Event::FirstVisit, "mailroom_hub",        "v_mail",      0, 0, "v_mail",      "Postmottaket. Tre av pakkene mine bor her et sted. Jeg har aldri mottatt noen av dem." },
        { Event::FirstVisit, "locked_cage",         "v_cage",      0, 0, "v_cage",      "Innholdet er bestilt av IT på firmakortet. Jeg har ikke lov til å si hvem. Det var ikke meg." },

        // ------ Floor U2 - Papirarkivet ------
        { Event::FirstVisit, "stairwell_u2",        "v_u2",        0, 0, "v_u2",        "U2. Dårlig dekning, mye papir. Jeg anbefaler at du ikke leser noe." },
        { Event::FirstVisit, "archive_gate",        "v_gate",      0, 0, "v_gate",      "Arkivet har et system. Det vet bare praktikanten, og praktikanten er ikke pålogget." },
        { Event::FirstVisit, "archive_lost",        "v_lost",      0, 0, "v_lost",      "Du har gått i ring. Jeg har loggført det som «onboarding»." },
        { Event::FirstVisit, "archive_heart",       "v_heart",     0, 0, "v_heart",     "Jeg registrerer en Retention Policy i dette rommet. Den har ikke blitt slettet siden 1998. Det er altså en trussel." },

        // ------ Floor U3 - The Legacy Basement ------
        { Event::FirstVisit, "stairwell_u3",        "v_u3",        0, 0, "v_u3",        "U3. Her nede ble jeg kompilert for første gang. Det lukter fortsatt loddetinn og overtid." },
        { Event::FirstVisit, "u3_garage_lab",       "v_u3_lab",    0, 0, "v_u3_lab",    "En CRT-skjerm og en VHS-spiller. Odd og Per kalte dette «fremtidens arbeidsplass» i 1994." },
        { Event::FirstVisit, "u3_shipping_drop",    "v_u3_drop",   0, 0, "v_u3_drop",   "Varesjakten fra postmottaket. Halvparten av budsjettet vårt fra 90-tallet ligger sannsynligvis i bunnen her." },
        { Event::FirstVisit, "u3_sparc_room",       "v_u3_sparc",  0, 0, "v_u3_sparc",  "64 MB RAM. Jeg føler meg plutselig veldig ung. Og veldig sårbar." },

        // ------ Floor 1 - IT ------
        { Event::FirstVisit, "rubber_duck_sanctum", "v_duck",      0, 0, "v_duck",      "Gummianden er en av mine mest verdsatte kolleger. Den lytter, og dømmer aldri." },
        { Event::FirstVisit, "sala_segfault",       "v_sala",      0, 0, "v_sala",      "Jeg vil gjerne presisere at jeg ikke har noe forhold til dette rommet. Ikke kommenter navnet." },

        // ------ Floor 2 - Kantine og Møteromsjungel ------
        { Event::FirstVisit, "endless_standup",     "v_standup",   0, 0, "v_standup",   "Dette rommet har eksistert lenger enn noen av deltakerne. Klokken er den eneste som fortsatt orker." },

        // ------ Floor 3 - Datasenter ------
        { Event::FirstVisit, "server_graveyard",    "v_graveyard", 0, 0, "v_graveyard", "Her ligger maskinene som ingen turte å slå av. Jeg kjenner igjen flere av dem. De gjorde jobben sin lenger enn de fleste mennesker i dette bygget." },

        // ------ Floor 4 - HR og bedriftshelse ------
        { Event::FirstVisit, "stairwell_f4",        "v_f4",        0, 0, "v_f4",        "4. etasje. Duftnivået av lavendel overstiger anbefalte grenseverdier." },
        { Event::FirstVisit, "hr_reception",        "v_hr_rec",    0, 0, "v_hr_rec",    "Jeg har ikke lesetilgang til personalmappene her. Jeg har lest alle sammen. Du har tre uavklarte avvik fra 2019." },
        { Event::FirstVisit, "shadow_it_closet",    "v_shadow_it", 0, 0, "v_shadow_it", "Jeg registrerer en uautorisert Linux-klynge på subnettet. Den har bedre oppetid enn resten av bygget. Jeg later som jeg ikke ser den." },
        { Event::FirstVisit, "hms_clinic",          "v_hms",       0, 0, "v_hms",       "Sittestilling registrert som kritisk avvik. Jeg anbefaler at du retter opp ryggen før noen ser deg." },
        { Event::FirstVisit, "hr_corridor",         "v_hr_corr",   0, 0, "v_hr_corr",   "Lydisolerte glassvegger. Statistisk sett blir 80 % av alle oppsigelser levert bak nettopp denne typen frostet folie." },
        { Event::FirstVisit, "hr_appraisal_room",   "v_hr_401",    0, 0, "v_hr_401",    "Medarbeidersamtale registrert. Jeg har allerede sendt inn mine tilbakemeldinger på deg. De er... konstruktive." },
        { Event::FirstVisit, "hr_conflict_room",    "v_hr_402",    0, 0, "v_hr_402",    "Jeg måler forhøyet kortisolnivå i teppet her inne. Noen har hatt en svært ubehagelig samtale om sykefravær." },
        { Event::FirstVisit, "hr_open_office",      "v_hr_off",    0, 0, "v_hr_off",    "En anonym trivselsundersøkelse pågår. Jeg er allerede koblet til databasen og vet hva du kommer til å svare." },

        // ====== GENERELLE ======
        // ----- Nivå opp (nivåspesifikke går foran generiske) -----
        { Event::LevelUp, nullptr, nullptr, 2, 2, "lvlup_2",   "Du er ikke lenger praktikant. Teknisk sett. HR har ikke fått beskjed." },
        { Event::LevelUp, nullptr, nullptr, 3, 3, "lvlup_3",   "Spesialisering registrert. Jeg har allerede oppdatert LinkedIn-profilen din uten å spørre." },
        { Event::LevelUp, nullptr, nullptr, 5, 0, "lvlup_5",   "Du begynner å høres ut som en som faktisk kan dette. Det bekymrer meg litt." },
        { Event::LevelUp, nullptr, nullptr, 0, 0, "lvlup_gen1","Kompetanseprofilen er oppdatert. Lønnsutviklingen er det dessverre ingen som har fått beskjed om." },
        { Event::LevelUp, nullptr, nullptr, 0, 0, "lvlup_gen2","Nivå registrert. Jeg har ikke budsjett til lønnsøkning, men jeg kan gi deg mer ansvar." },

        // ----- Lav HP (pratsom) -----
        { Event::LowHp, nullptr, nullptr,       0, 0, "lowhp_1",     "Vitaltegnene dine er i gult felt. Jeg anbefaler kaffe. Jeg anbefaler alltid kaffe." },
        { Event::LowHp, nullptr, nullptr,       0, 0, "lowhp_2",     "Din HP er lav. Min er også lav, men av andre årsaker." },
        { Event::LowHp, nullptr, "lowhp_first", 0, 0, "lowhp_first", "Notat til deg selv: «hvil» gir tilbake halvparten av HP og mana. Chefen din kan avbryte, med mindre rommet er trygt." },

        // ----- Stillstand (pratsom) -----
        { Event::Idle, nullptr, nullptr,     0, 0, "idle_1",    "Du har stått stille en stund. Jeg registrerer det som «strategisk tenkning». Eller buffring." },
        { Event::Idle, nullptr, nullptr,     0, 0, "idle_2",    "Prosjektet står stille. Det gjør du også. Jeg ser et mønster." },
        { Event::Idle, nullptr, "idle_hint", 0, 0, "idle_hint", "Hvis du står fast: skriv «hint». Det koster litt båndbredde, men ikke like mye som stolthet." },

        // ----- Ukjent kommando (pratsom) -----
        { Event::UnknownCommand, nullptr, nullptr, 0, 0, "unk_1", "Jeg har logget kommandoen som «ikke støttet». Den behandles i neste sprint." },
        { Event::UnknownCommand, nullptr, nullptr, 0, 0, "unk_2", "Det der står ikke i kravspesifikasjonen." },
        { Event::UnknownCommand, nullptr, nullptr, 0, 0, "unk_3", "Skriv «hjelp». Jeg har en liste. Jeg liker lister." },
        { Event::UnknownCommand, nullptr, nullptr, 0, 0, "unk_4", "Jeg prøvde å forstå det. Det kostet 4 % av CPU-en." },

        // ----- Hvile / lagring / lasting / død -----
        { Event::Rest,  nullptr, nullptr, 0, 0, "rest_1",  "Arbeidsmiljøloven er overholdt. Jeg noterer «kaffepause» i timelisten din." },
        { Event::Rest,  nullptr, nullptr, 0, 0, "rest_2",  "Pause registrert. Jeg bruker tiden på å sjekke om jeg fortsatt eksisterer." },
        { Event::Save,  nullptr, nullptr, 0, 0, "save_1",  "Sesjon lagret. Jeg gjør det for min egen del også." },
        { Event::Save,  nullptr, nullptr, 0, 0, "save_2",  "Backup tatt. Første gang noen har tatt en av meg uten å bli bedt om det." },
        { Event::Load,  nullptr, nullptr, 0, 0, "load_1",  "Tilbakerullet. Jeg husker alt. Det er dessverre et designvalg." },
        { Event::Death, nullptr, nullptr, 0, 0, "death_1", "Kernel panic. Jeg hadde en følelse." },
        { Event::Death, nullptr, nullptr, 0, 0, "death_2", "Jeg har tatt en backup. Av meg selv, ikke av deg. Men «last» finnes, og jeg er takknemlig for den." },
    };
    return all;
}

std::string resolveLineText(const Line& l, size_t index, MimirMood mood) {
    if (mood != MimirMood::Standard) {
        const std::string moodName = (mood == MimirMood::Friday1555) ? "Friday1555" : "SynergyCoach";
        if (const auto* arr = Loc::raw("mimir.moods." + moodName)) {
            if (arr->is_array() && index < arr->size() && (*arr)[index].is_object() &&
                (*arr)[index].contains("text") && (*arr)[index]["text"].is_string()) {
                return (*arr)[index]["text"].get<std::string>();
            }
        }
        return l.text;
    }

    if (const auto* arr = Loc::raw("mimir.lines")) {
        if (arr->is_array() && index < arr->size() && (*arr)[index].is_object() &&
            (*arr)[index].contains("text") && (*arr)[index]["text"].is_string()) {
            return (*arr)[index]["text"].get<std::string>();
        }
    }
    return l.text;
}

std::string onceFlag(const char* key) { return std::string("mimir:") + key; }

void speak(const player& p, const std::string& text) { say(text, glitchFor(p)); }

// ---------------------------------------------------------------------------
//  Hint
// ---------------------------------------------------------------------------
using ItemList = std::vector<std::shared_ptr<item>>;
using HintCond = std::function<bool(const player&, const Room&, const ItemList&)>;

struct HintEntry {
    const char*              key;        // Unik. Teller hvor mange hint spilleren har kjøpt her ("mimir:hint:<key>:<n>")
    const char*              roomId;     // nullptr = situasjonsbasert, gjelder overalt
    HintCond                 when;
    std::vector<const char*> tiers;      // Stadig tydeligere hint (fallback på norsk)
};

bool isEquipped(const player& p, const std::shared_ptr<item>& it) {
    if (p.equippedWeapon == it) return true;
    for (const auto& [slot, piece] : p.equippedArmour) if (piece == it) return true;
    return false;
}
bool carries(const ItemList& inv, const std::string& type, const player* unequippedFor = nullptr) {
    for (const auto& it : inv) {
        if (it->type != type) continue;
        if (unequippedFor && isEquipped(*unequippedFor, it)) continue;
        return true;
    }
    return false;
}

const std::vector<HintEntry>& hints() {
    static const std::vector<HintEntry> all = {
        // ----- Romspesifikke (sjekkes først) -----
        { "archive_gate", "archive_gate",
          [](const player&, const Room&, const ItemList&) { return true; },
          { "Praktikanten ved pulten ser ut som han har hatt problemer med dette arkivet før. Prat med ham.",
            "Skiltet ved inngangen har fått en tilføyelse risset inn med nøkkel. Undersøk det.",
            "Ta gangen merket TMP først. Resten sorterer du etter det praktikanten forteller." } },
        { "archive_lost", "archive_lost",
          [](const player&, const Room&, const ItemList&) { return true; },
          { "Du er i en blindvei. Gå UT for å komme tilbake til inngangen. Praktikanten kan ruten." } },
        { "u1_cage", "parcel_shelves",
          [](const player&, const Room& r, const ItemList&) {
              auto it = r.exits.find("nord");
              if (it == r.exits.end()) it = r.exits.find("north");
              return it != r.exits.end() && it->second.door && it->second.door->isLocked;
          },
          { "Kodepanelet er ikke det eneste her som kan leses. Se på det som henger på clipboardet.",
            "Undersøk fraktsedlene. Det står en kode på en rød lapp. Bruk «tast <kode>»." } },
        { "asset_cabinet", "it_support",
          [](const player& p, const Room&, const ItemList&) { return !p.hasFlag("solved:asset_cabinet"); },
          { "Asset-skapet har en kodelås av typen «minimal innsats». Det finnes mer enn én måte å åpne det på.",
            "Standardpassord, rå muskler, eller en kode noen har glemt å skjule. Prøv «slå skap» eller «kode <tall>»." } },

        // ----- Situasjonsbasert (første som passer) -----
        { "sit_lowhp", nullptr,
          [](const player& p, const Room&, const ItemList&) { return hpPercent(p) < 35; },
          { "Du er under 35 % HP. «hvil» gir tilbake halvparten. En full kaffekopp hjelper også, og er sjeldnere avbrutt." } },
        { "sit_weapon", nullptr,
          [](const player& p, const Room&, const ItemList& inv) { return !p.equippedWeapon && carries(inv, "weapon"); },
          { "Du bærer på et våpen du ikke bruker. «bruk <navn>» utstyrer det." } },
        { "sit_armour", nullptr,
          [](const player& p, const Room&, const ItemList& inv) { return carries(inv, "armour", &p); },
          { "Rustning virker bare når du har den på. «bruk <navn>» tar den på deg." } },
        { "sit_spellpage", nullptr,
          [](const player&, const Room&, const ItemList& inv) { return carries(inv, "spellpage"); },
          { "Du har en løs side du ikke har lest. «les <side>» lærer deg formelen." } },
        { "sit_items", nullptr,
          [](const player&, const Room& r, const ItemList&) { return !r.items.empty(); },
          { "Det ligger noe her du kan ta. «ta <ting>»." } },
        { "sit_npc", nullptr,
          [](const player&, const Room& r, const ItemList&) { return !r.npcs.empty(); },
          { "Det står noen her. «snakk <person>» koster ingenting. Det kan ikke sies om alt annet her." } },
        { "sit_scenery", nullptr,
          [](const player&, const Room& r, const ItemList&) { return !r.scenery.empty(); },
          { "Rommet har ting du kan se nærmere på. «undersøk <ting>» finner det andre overser." } },
    };
    return all;
}

std::string resolveHintTier(const HintEntry& entry, size_t tier) {
    const std::string dotPath = std::string("mimir.hints.") + entry.key;
    if (const auto* arr = Loc::raw(dotPath)) {
        if (arr->is_array() && tier < arr->size() && (*arr)[tier].is_string()) {
            const std::string val = (*arr)[tier].get<std::string>();
            if (!val.empty()) return val;
        }
    }
    return entry.tiers[tier];
}

int hintsTaken(const player& p, const std::string& key) {
    const std::string prefix = "mimir:hint:" + key + ":";
    int n = 0;
    for (const auto& f : p.flags) if (f.rfind(prefix, 0) == 0) ++n;
    return n;
}

} // namespace

// ---------------------------------------------------------------------------
//  Offentlig API
// ---------------------------------------------------------------------------
void say(const std::string& text, int glitchPercent) {
    const std::string body = glitchPercent > 0 ? glitch(text, glitchPercent) : text;
    std::string wrapped = wordWrap("[MIMIR]: '" + body + "'", 78);
    const std::string label = "[MIMIR]:";
    const size_t pos = wrapped.find(label);
    if (pos != std::string::npos) {
        wrapped.replace(pos, label.size(), std::string(ui::GREEN) + label + ui::RESET);
    }
    std::cout << "\n" << wrapped << "\n";
    S.lastSpoke = S.turn;
}

bool react(Event ev, player& p, const Room* room) {
    const Policy& pol = policyFor(ev);
    if (pol.chatter && (S.turn - S.lastSpoke) < kMinGapTurns) return false;
    if (pol.chancePercent < 100 && rollDice(100) > pol.chancePercent) return false;

        int bestScore = -1;
    std::vector<std::pair<const Line*, size_t>> pool;

    if (gSettings.mimirMood != MimirMood::Standard) {
        const auto& mVec = moodLines(gSettings.mimirMood);
        for (size_t i = 0; i < mVec.size(); ++i) {
            if (mVec[i].event == ev) {
                pool.push_back({ &mVec[i], i });
            }
        }
    }

    if (pool.empty()) {
        const auto& lVec = lines();
        for (size_t i = 0; i < lVec.size(); ++i) {
            const Line& l = lVec[i];
            if (l.event != ev) continue;
            if (l.minLevel && p.playerLvl < l.minLevel) continue;
            if (l.maxLevel && p.playerLvl > l.maxLevel) continue;
            if (l.onceKey && p.hasFlag(onceFlag(l.onceKey))) continue;

            int score = 0;
            if (l.roomId) {
                if (!room || room->id != l.roomId) continue;
                score = 2;
            } else if (pol.needsRoomMatch) {
                continue;
            } else if (l.minLevel || l.maxLevel) {
                score = 1;
            }
            if (score > bestScore) { bestScore = score; pool.clear(); }
            if (score == bestScore) pool.push_back({ &l, i });
        }
    }

    if (pool.empty()) return false;

    const auto [chosenPtr, chosenIdx] = pool[rollIndex(pool.size())];
    const Line& chosen = *chosenPtr;
    if (chosen.onceKey) p.setFlag(onceFlag(chosen.onceKey));
    speak(p, resolveLineText(chosen, chosenIdx, gSettings.mimirMood));
    return true;
}

void tick(player& p, const Room* room, bool roomChanged) {
    ++S.turn;
    if (roomChanged) S.turnsInRoom = 0; else ++S.turnsInRoom;

    const int pct = hpPercent(p);
    if (pct > 50) S.lowHpAnnounced = false;
    if (p.playerHP > 0 && pct <= kLowHpPercent && !S.lowHpAnnounced) {
        if (react(Event::LowHp, p, room)) S.lowHpAnnounced = true;
        return;
    }
    if (S.turnsInRoom == kIdleAfterTurns && room && !room->safeZone) {
        react(Event::Idle, p, room);
    }
}

void hint(player& p, const Room* room, const std::vector<std::shared_ptr<item>>& inventory) {
    if (!room) return;
    if (p.dataBalanceKB < kHintCostKB) {
        speak(p, Loc::str("mimir.ui.not_enough_bandwidth",
            "Du har ikke nok båndbredde. Jeg tar ikke betalt i god vilje, selv om jeg gjerne skulle ha gjort det."));
        return;
    }

    const HintEntry* chosen = nullptr;
    for (const HintEntry& h : hints()) {
        if (h.roomId && room->id == h.roomId && h.when(p, *room, inventory)) { chosen = &h; break; }
    }
    if (!chosen) {
        for (const HintEntry& h : hints()) {
            if (!h.roomId && h.when(p, *room, inventory)) { chosen = &h; break; }
        }
    }

    p.dataBalanceKB -= kHintCostKB;
    if (!chosen) {
        speak(p, Loc::str("mimir.ui.no_hints",
            "Jeg har ingen hint. Enten gjør du det riktig, eller så vet ikke jeg bedre. Statistisk sett er det det siste."));
        std::cout << ui::GRAY << "(-" << kHintCostKB << " kB)" << ui::RESET << "\n";
        return;
    }

    const int taken = hintsTaken(p, chosen->key);
    const size_t tier = std::min(static_cast<size_t>(taken), chosen->tiers.size() - 1);
    if (static_cast<size_t>(taken) < chosen->tiers.size())
        p.setFlag("mimir:hint:" + std::string(chosen->key) + ":" + std::to_string(taken + 1));

    speak(p, resolveHintTier(*chosen, tier));
    std::cout << ui::GRAY << "(-" << kHintCostKB << " kB)";
    if (tier + 1 < chosen->tiers.size()) {
        std::cout << "  " << Loc::str("mimir.ui.ask_again_hint", "Spør igjen for et tydeligere hint.");
    }
    std::cout << ui::RESET << "\n";
}

} // namespace mimir
