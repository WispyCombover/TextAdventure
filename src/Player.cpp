#include "Player.h"
#include "Utils.h"
#include "Mimir.h"
#include "Terminal.h"
#include "Localization.h"
#include <iostream>
#include <cmath>
#include <iterator>
#include <limits>

namespace {

void restoreDefaultQuickActions() {
    if (Loc::currentLanguage() == Language::English) {
        term::setQuickActions({ "look", "inv", "stats", "help" });
    } else {
        term::setQuickActions({ "se", "sekk", "status", "hjelp" });
    }
}

} // namespace

static std::string getSlotName(int slot) {
    switch (slot) {
        case SlotHead: return "Hode";
        case SlotBody: return "Kropp";
        case SlotArms: return "Armer";
        case SlotLegs: return "Ben";
        case SlotOffHandShield: return "Skjold";
        default:       return "Ukjent";
    }
}

int player::getTotalAC() const {
    if (godMode) return 100;
    int total = playerAC + getModifier(dex);
    for (const auto& [slot, armourPiece] : equippedArmour) {
        if (armourPiece != nullptr) {
            total += armourPiece->acBonus;
        }
    }
    if (spec == Specialization::Frontend) {
        total += 1;
    }
    total += acFromEffects();
    return total;
}

bool player::wearsPatagoniaVest() const {
    auto it = equippedArmour.find(SlotBody);
    if (it != equippedArmour.end() && it->second != nullptr) {
        return toLowerNorwegian(it->second->name) == "gullkantet firma-amex og patagonia-vest";
    }
    return false;
}

const StatusProfile* statusProfile(StatusType type) {
    static const std::map<StatusType, StatusProfile> table = {
        { StatusType::caffeineRush,    { .attack = 2, .damage = 2 } },
        { StatusType::focused,         { .spell = 2 } },
        { StatusType::sugarCrash,      { .attack = 2 } },
        { StatusType::firewalled,      { .ac = 2 } },
        { StatusType::kpiEvaluated,    { .attack = 4, .ac = 2 } },
        { StatusType::segfaulted,      { .ac = 2 } },
        { StatusType::paperCut,        { .damage = 1 } },
        { StatusType::tangled,         { .throwAttack = 2, .ac = 2 } },
        { StatusType::scopeCreeped,    { .spell = 2 } },
        { StatusType::buriedInPaper,   { .attack = 2, .ac = 2 } },
        { StatusType::sqlInjected,     { .ac = 2, .damageTaken = 2 } },
        { StatusType::spaghettiLocked, { .attack = 2 } },
        { StatusType::crunchPanicked,  { .attack = 2, .spell = 2, .ac = 2 } },
    };
    auto it = table.find(type);
    return it == table.end() ? nullptr : &it->second;
}

std::string describeEffect(const StatusEffect& e) {
    const StatusProfile* prof = statusProfile(e.type);
    if (!prof) return "ingen direkte effekt";

    auto scaled = [&e](int coef) { return (e.magnitude * coef) / 2; };
    std::string out;
    auto add = [&out](int value, const char* label) {
        if (value == 0) return;
        if (!out.empty()) out += ", ";
        out += (value > 0 ? "+" : "") + std::to_string(value) + " " + label;
    };
    add(scaled(prof->attack),      "angrep");
    add(scaled(prof->throwAttack), "kastangrep");
    add(scaled(prof->damage),      "skade");
    add(scaled(prof->spell),       "magi");
    add(scaled(prof->ac),          "AC");
    add(-scaled(prof->damageTaken), "skade du tar");
    return out.empty() ? "ingen merkbar effekt" : out;
}

int xpNeededForLevel(int currentLvl) {
    switch (currentLvl) {
        case 1: return 40;
        case 2: return 70;
        case 3: return 100;
        case 4: return 130;
        default: return 160 + (currentLvl - 5) * 35;
    }
}

void player::chooseBackground() {
    term::setQuickActions({ "1", "2", "3" });

    std::cout << "\n  " << ui::CYAN << "[1] SELVLÆRT KODER" << ui::RESET
              << "      " << ui::YELLOW << "INT 14 | DEX 12 | CON 10 | STR 8" << ui::RESET << "\n"
              << "      Kjapp i hodet, skarp på tastaturet.\n\n"
              << "  " << ui::CYAN << "[2] DRIFT OG SUPPORT" << ui::RESET
              << "    " << ui::YELLOW << "STR 14 | CON 12 | DEX 10 | INT 8" << ui::RESET << "\n"
              << "      Vant til tunge servere og sinte brukere.\n\n"
              << "  " << ui::CYAN << "[3] INFORMATIKKSTUDENT" << ui::RESET
              << "  " << ui::YELLOW << "CON 12 | INT 12 | DEX 10 | STR 10" << ui::RESET << "\n"
              << "      Herdet av lange netter på lesesalen.\n\n";

    int invalidTries = 0;

    while (true) {
        std::cout << "\nVelg bakgrunn (1-3): > ";
        std::string choice;

        if (!term::readLine(choice)) {
            std::cin.clear();
            background = Background::VibeCoder;
            str = 8; dex = 11; con = 9; intel = 8;
            std::cout << "\n[MIMIR]: 'Input-strøm avbrutt. HR antar du ba en KI fylle ut skjemaet. Profil satt: Vibe-koder.'\n";
            break;
        }

        if (choice == "1") {
            background = Background::SelfTaught;
            intel = 14; dex = 12; con = 10; str = 8;
            std::cout << "\n[MIMIR]: 'Profil satt: Selvlært koder.'\n";
            break;
        } else if (choice == "2") {
            background = Background::Support;
            str = 14; con = 12; dex = 10; intel = 8;
            std::cout << "\n[MIMIR]: 'Profil satt: Drift og support.'\n";
            break;
        } else if (choice == "3") {
            background = Background::Student;
            con = 12; intel = 12; dex = 10; str = 10;
            std::cout << "\n[MIMIR]: 'Profil satt: Informatikkstudent.'\n";
            break;
        }

        invalidTries++;
        if (invalidTries >= 3) {
            background = Background::NepotismHire;
            str = 9; dex = 9; con = 10; intel = 8;
            std::cout << "\n[MIMIR]: 'Tre ugyldige forsøk. Du må være nevøen til styrelederen. Profil satt: Sjefens nevø.'\n";
            break;
        }

        std::cout << "\n[MIMIR]: 'Ugyldig valg. Tast 1, 2 eller 3.'\n";
    }

    playerMaxHP += getModifier(con) * 2;
    playerHP = playerMaxHP;
    playerMaxMana += getModifier(intel) * 2;
    playerMana = playerMaxMana;

    switch (background) {
        case Background::SelfTaught:   setFlag("bg_selftaught"); break;
        case Background::Support:      setFlag("bg_support");    break;
        case Background::Student:      setFlag("bg_student");    break;
        case Background::NepotismHire: setFlag("bg_nepotism");   break;
        case Background::VibeCoder:    setFlag("bg_vibecoder");  break;
        default: break;
    }

    term::setQuickActions({ "" });
    std::cout << "\nTrykk ENTER for å starte sesjonen...";
    std::string dummy;
    term::readLine(dummy);
    restoreDefaultQuickActions();
}

void player::chooseSpecialization() {
#ifndef USE_RAYLIB_GUI
    if (std::cin.rdbuf()->in_avail() > 0) {
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
#endif

    int oldConMod = getModifier(con);
    int oldIntMod = getModifier(intel);

    term::setQuickActions({ "1", "2", "3" });

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << "====================================================================\n"
              << "   DU HAR NÅDD LEVEL 3! TID FOR Å VELGE FAGRETNING\n"
              << "====================================================================\n"
              << ui::RESET << "\n";

    std::cout << "  " << ui::CYAN << "[1] BACKEND-UTVIKLER" << ui::RESET
              << "    " << ui::YELLOW << "+2 INT | +1 CON" << ui::RESET << "\n"
              << "      Spells gjør +2 ekstra skade.\n\n"
              << "  " << ui::CYAN << "[2] FRONTEND-UTVIKLER" << ui::RESET
              << "   " << ui::YELLOW << "+2 DEX | +1 INT" << ui::RESET << "\n"
              << "      +1 ekstra AC og +2 på kastevåpen.\n\n"
              << "  " << ui::CYAN << "[3] SYSADMIN / DEVOPS" << ui::RESET
              << "   " << ui::YELLOW << "+2 STR | +1 CON" << ui::RESET << "\n"
              << "      +2 ekstra skade i nærkamp.\n\n";

    int invalidTries = 0;

    while (true) {
        std::cout << "\nVelg spesialisering (1-3): > ";
        std::string choice;

        if (!term::readLine(choice)) {
            std::cin.clear();
            spec = Specialization::PRConsultant;
            dex += 1;
            intel = std::max(1, intel - 1);
            std::cout << "\n[MIMIR]: 'Input-strøm brutt. Du er tvangsoverført til PR- og kommunikasjonsavdelingen (+1 DEX, -1 INT). Lykke til med pressemeldingen.'\n";
            break;
        }

        if (choice == "1") {
            spec = Specialization::Backend;
            intel += 2; con += 1;
            std::cout << "\n[MIMIR]: 'Tilgang oppgradert: Backend-utvikler!'\n";
            break;
        } else if (choice == "2") {
            spec = Specialization::Frontend;
            dex += 2; intel += 1;
            std::cout << "\n[MIMIR]: 'Tilgang oppgradert: Frontend-utvikler!'\n";
            break;
        } else if (choice == "3") {
            spec = Specialization::Sysadmin;
            str += 2; con += 1;
            std::cout << "\n[MIMIR]: 'Tilgang oppgradert: Sysadmin / DevOps!'\n";
            break;
        }

        invalidTries++;
        if (invalidTries >= 3) {
            spec = Specialization::AgileCoach;
            con += 1;
            std::cout << "\n[MIMIR]: 'Beslutningsvegring registrert etter 3 forsøk. HR har utnevnt deg til Sertifisert Agile Coach (+1 CON, null teknisk innflytelse)!'\n";
            break;
        }
        std::cout << "\n[MIMIR]: 'Ugyldig valg. Tast 1, 2 eller 3.'\n";
    }

    int conDiff = getModifier(con) - oldConMod;
    if (conDiff != 0) {
        int hpBonus = conDiff * 2;
        playerMaxHP += hpBonus;
        playerHP = std::max(1, playerHP + hpBonus);
    }

    int intDiff = getModifier(intel) - oldIntMod;
    if (intDiff != 0) {
        int manaBonus = intDiff * 2;
        playerMaxMana += manaBonus;
        playerMana = std::max(0, playerMana + manaBonus);
    }

    term::setQuickActions({ "" });
    std::cout << "\nTrykk ENTER for å fortsette...";
    std::string dummy;
    term::readLine(dummy);
    restoreDefaultQuickActions();
}

void player::gainXp(int amount) {
    playerXP += amount;
    std::cout << "\n[XP] Du fikk " << amount << " XP!\n";

    bool leveledUp = false;

    while (playerXP >= xpToNextLevel) {
        playerXP -= xpToNextLevel;
        applyLevelUp();
        leveledUp = true;

        std::cout << "\n🎉 LEVEL UP! Du er nå på level " << playerLvl << "!\n";
        std::cout << "HP økte til " << playerMaxHP << ", og din base damage er nå " << playerBaseDamage << ".\n";
    }
    if (playerLvl >= 3 && spec == Specialization::None) {
        chooseSpecialization();
    }
    if (leveledUp) {
        mimir::react(mimir::Event::LevelUp, *this);
    }
}

void player::applyLevelUp() {
    playerLvl++;
    xpToNextLevel = xpNeededForLevel(playerLvl);

    playerMaxHP += rollDice(10) + 1 + getModifier(con);
    playerHP = playerMaxHP;
    playerBaseDamage += 1;
    playerAC += 1;

    playerMaxMana += 3 + getModifier(intel);
    playerMana = playerMaxMana;
}

void player::rest(bool isSafeZone) {
    if (!isSafeZone && restCooldown > 0) {
        std::cout << "[MIMIR]: 'Arbeidsmiljøloven tillater ikke ny kaffepause ennå. Vent "
                  << restCooldown << " trekk til (eller finn en trygg hvilesone).'\n";
        return;
    }

    int hpGain = (playerMaxHP / 2) + std::max(0, getModifier(con));
    int manaGain = (playerMaxMana / 2) + std::max(0, getModifier(intel));

    int oldHp = playerHP;
    int oldMana = playerMana;

    playerHP = std::min(playerMaxHP, playerHP + hpGain);
    playerMana = std::min(playerMaxMana, playerMana + manaGain);

    for (auto it = activeEffects.begin(); it != activeEffects.end(); ) {
        if (it->type == StatusType::sugarCrash) {
            it = activeEffects.erase(it);
            std::cout << "[Status] Hvilen kurerte ditt [Sukkerkrasj]!\n";
        } else {
            ++it;
        }
    }

    std::cout << "\nDu lener deg tilbake og tar en velfortjent pust i bakken...\n";
    std::cout << "Du gjenvinner " << (playerHP - oldHp) << " HP (" << playerHP << "/" << playerMaxHP << ") "
              << "og " << (playerMana - oldMana) << " Mana (" << playerMana << "/" << playerMaxMana << ").\n";

    if (!isSafeZone) {
        restCooldown = 4;
    }
}

std::string player::getBackgroundName() const {
    switch (background) {
        case Background::SelfTaught:   return "Selvlært koder";
        case Background::Support:      return "Drift og support";
        case Background::Student:      return "Informatikkstudent";
        case Background::NepotismHire: return "Sjefens nevø";
        case Background::VibeCoder:    return "Vibe-koder";
        default:                       return "Ingen";
    }
}

std::string player::getSpecializationName() const {
    switch (spec) {
        case Specialization::Backend:      return "Backend-utvikler";
        case Specialization::Frontend:     return "Frontend-utvikler";
        case Specialization::Sysadmin:     return "Sysadmin / DevOps";
        case Specialization::AgileCoach:   return "Agile Coach (HR-straff)";
        case Specialization::PRConsultant: return "PR-rådgiver (Tvangsoverført)";
        default:                           return "Ingen (Låses opp på lvl 3)";
    }
}

void player::printStats() const {
    auto formatMod = [](int mod) {
        return (mod >= 0 ? "+" : "") + std::to_string(mod);
    };

    std::cout << "\n=== " << name << " (Level " << playerLvl << ") ===\n";
    std::cout << "Bakgrunn:       " << getBackgroundName() << "\n";
    std::cout << "Spesialisering: " << getSpecializationName() << "\n";
    std::cout << "HP: " << playerHP << "/" << playerMaxHP
              << " | Mana: " << playerMana << "/" << playerMaxMana
              << " | XP: " << playerXP << "/" << xpToNextLevel
              << " | Total AC: " << getTotalAC() << "\n";
    std::cout << "------------------------------------------\n";
    std::cout << "STR: " << str   << " (" << formatMod(getModifier(str))   << ")  |  "
              << "DEX: " << dex   << " (" << formatMod(getModifier(dex))   << ")\n";
    std::cout << "CON: " << con   << " (" << formatMod(getModifier(con))   << ")  |  "
              << "INT: " << intel << " (" << formatMod(getModifier(intel)) << ")\n";
    std::cout << "------------------------------------------\n";
    std::cout << "Våpen: " << (equippedWeapon ? equippedWeapon->name : "Ingen (knyttnever)") << "\n";

    for (int slot = 1; slot <= 5; ++slot) {
        std::cout << getSlotName(slot) << ": ";
        auto it = equippedArmour.find(slot);
        if (it != equippedArmour.end() && it->second != nullptr) {
            std::cout << it->second->name << " (+" << it->second->acBonus << " AC)\n";
        } else {
            std::cout << "Tom\n";
        }
    }

    if (!activeEffects.empty()) {
        std::cout << "Aktive effekter: ";
        for (const auto& eff : activeEffects) {
            std::cout << "[" << eff.name << " (" << eff.turnsRemaining << " runder)] ";
        }
        std::cout << "\n";
    }

    if (failedGodModeAttempts > 0) {
        std::cout << ui::RED << "HR-anmerkning: " << failedGodModeAttempts
                  << " mislykkede forsøk på uautorisert godmode-tilgang" << ui::RESET << "\n";
    }
    if (godMode) {
        std::cout << ui::YELLOW << "Status: [GOD-MODE AKTIV]" << ui::RESET << "\n";
    }

    std::cout << "==========================================\n";
}

void player::respec() {
    int oldConMod = getModifier(con);
    int oldIntMod = getModifier(intel);

    for (const auto& oldFlag : { "bg_selftaught", "bg_support", "bg_student", "bg_nepotism", "bg_vibecoder" }) {
        flags.erase(oldFlag);
    }

    background = Background::None;
    spec = Specialization::None;

    std::cout << "\n====================================================================\n";
    std::cout << "   HR-PORTALEN: REKALIBRERING AV STILLINGSINSTRUKS (RESPEC)\n";
    std::cout << "====================================================================\n";

    chooseBackground();

    playerMaxHP   -= getModifier(con) * 2;
    playerMaxMana -= getModifier(intel) * 2;

    if (playerLvl >= 3) {
        chooseSpecialization();
    }

    int totalConDiff = getModifier(con) - oldConMod;
    int totalIntDiff = getModifier(intel) - oldIntMod;
    int multiplier = 2 + std::max(0, playerLvl - 1);

    playerMaxHP   += totalConDiff * multiplier;
    playerMaxMana += totalIntDiff * multiplier;

    playerMaxHP   = std::max(10, playerMaxHP);
    playerMaxMana = std::max(0, playerMaxMana);
    playerHP      = playerMaxHP;
    playerMana    = playerMaxMana;

    std::cout << ui::GREEN << "\n[HR-SYSTEM]: Kompetanseprofil oppdatert! "
              << "HP og Mana er fullt gjenopprettet (" << playerHP << "/" << playerMaxHP << " HP, "
              << playerMana << "/" << playerMaxMana << " Mana)." << ui::RESET << "\n";
}
