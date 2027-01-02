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

std::string getSlotName(int slot) {
    switch (slot) {
        case SlotHead:          return Loc::str("ui.player.slot_head", "Hode");
        case SlotBody:          return Loc::str("ui.player.slot_body", "Kropp");
        case SlotArms:          return Loc::str("ui.player.slot_arms", "Armer");
        case SlotLegs:          return Loc::str("ui.player.slot_legs", "Ben");
        case SlotOffHandShield: return Loc::str("ui.player.slot_shield", "Skjold");
        default:                return Loc::str("ui.player.slot_unknown", "Ukjent");
    }
}

} // namespace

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
    if (hasFlag("perk_ergonomic_stance")) {
        total += 2;
    }
    total += acFromEffects();
    return total;
}

bool player::wearsPatagoniaVest() const {
    auto it = equippedArmour.find(SlotBody);
    if (it != equippedArmour.end() && it->second != nullptr) {
        return getItemId(*it->second) == "item_gold_amex_patagonia_vest";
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
        { StatusType::dazzled,         { .attack = 2, .throwAttack = 2 } },
    };
    auto it = table.find(type);
    return it == table.end() ? nullptr : &it->second;
}

std::string describeEffect(const StatusEffect& e) {
    const StatusProfile* prof = statusProfile(e.type);
    if (!prof) return Loc::str("ui.player.effect_none", "ingen direkte effekt");

    auto scaled = [&e](int coef) { return (e.magnitude * coef) / 2; };
    std::string out;
    auto add = [&out](int value, const std::string& label) {
        if (value == 0) return;
        if (!out.empty()) out += ", ";
        out += (value > 0 ? "+" : "") + std::to_string(value) + " " + label;
    };
    add(scaled(prof->attack),       Loc::str("ui.player.stat_attack", "angrep"));
    add(scaled(prof->throwAttack),  Loc::str("ui.player.stat_throw", "kastangrep"));
    add(scaled(prof->damage),       Loc::str("ui.player.stat_damage", "skade"));
    add(scaled(prof->spell),        Loc::str("ui.player.stat_spell", "magi"));
    add(scaled(prof->ac),           Loc::str("ui.player.stat_ac", "AC"));
    add(-scaled(prof->damageTaken), Loc::str("ui.player.stat_damage_taken", "skade du tar"));
    return out.empty() ? Loc::str("ui.player.effect_negligible", "ingen merkbar effekt") : out;
}

int xpNeededForLevel(int currentLvl) {
    switch (currentLvl) {
        case 1: return 100;
        case 2: return 180;
        case 3: return 280;
        case 4: return 400;
        default: return 520 + (currentLvl - 5) * 140;
    }
}

void player::chooseBackground() {
    term::setQuickActions({ "1", "2", "3" });

    std::cout << "\n  " << ui::CYAN << Loc::str("ui.player.bg1_title", "[1] SELVLÆRT KODER") << ui::RESET
              << "      " << ui::YELLOW << "INT 14 | DEX 12 | CON 10 | STR 8" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.bg1_desc", "Kjapp i hodet, skarp på tastaturet.") << "\n\n"
              << "  " << ui::CYAN << Loc::str("ui.player.bg2_title", "[2] DRIFT OG SUPPORT") << ui::RESET
              << "    " << ui::YELLOW << "STR 14 | CON 12 | DEX 10 | INT 8" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.bg2_desc", "Vant til tunge servere og sinte brukere.") << "\n\n"
              << "  " << ui::CYAN << Loc::str("ui.player.bg3_title", "[3] INFORMATIKKSTUDENT") << ui::RESET
              << "  " << ui::YELLOW << "CON 12 | INT 12 | DEX 10 | STR 10" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.bg3_desc", "Herdet av lange netter på lesesalen.") << "\n\n";

    int invalidTries = 0;

    while (true) {
        std::cout << "\n" << Loc::str("ui.player.choose_bg_prompt", "Velg bakgrunn (1-3): > ");
        std::string choice;

        if (!term::readLine(choice)) {
            std::cin.clear();
            background = Background::VibeCoder;
            str = 8; dex = 11; con = 9; intel = 8;
            std::cout << "\n" << Loc::str("ui.player.bg_vibecoder_msg",
                "[MIMIR]: 'Input-strøm avbrutt. HR antar du ba en KI fylle ut skjemaet. Profil satt: Vibe-koder.'") << "\n";
            break;
        }

        choice = trimCopy(choice);

        if (choice == "1") {
            background = Background::SelfTaught;
            intel = 14; dex = 12; con = 10; str = 8;
            std::cout << "\n" << Loc::str("ui.player.bg_selftaught_msg",
                "[MIMIR]: 'Profil satt: Selvlært koder.'") << "\n";
            break;
        } else if (choice == "2") {
            background = Background::Support;
            str = 14; con = 12; dex = 10; intel = 8;
            std::cout << "\n" << Loc::str("ui.player.bg_support_msg",
                "[MIMIR]: 'Profil satt: Drift og support.'") << "\n";
            break;
        } else if (choice == "3") {
            background = Background::Student;
            con = 12; intel = 12; dex = 10; str = 10;
            std::cout << "\n" << Loc::str("ui.player.bg_student_msg",
                "[MIMIR]: 'Profil satt: Informatikkstudent.'") << "\n";
            break;
        }

        invalidTries++;
        if (invalidTries >= 3) {
            background = Background::NepotismHire;
            str = 9; dex = 9; con = 10; intel = 8;
            std::cout << "\n" << Loc::str("ui.player.bg_nepotism_msg",
                "[MIMIR]: 'Tre ugyldige forsøk. Du må være nevøen til styrelederen. Profil satt: Sjefens nevø.'") << "\n";
            break;
        }

        std::cout << "\n" << Loc::str("ui.player.invalid_1_3",
            "[MIMIR]: 'Ugyldig valg. Tast 1, 2 eller 3.'") << "\n";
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
    std::cout << "\n" << Loc::str("ui.player.press_enter_start", "Trykk ENTER for å starte sesjonen...");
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
              << "   " << Loc::str("ui.player.spec_header", "DU HAR NÅDD LEVEL 3! TID FOR Å VELGE FAGRETNING") << "\n"
              << "====================================================================\n"
              << ui::RESET << "\n";

    std::cout << "  " << ui::CYAN << Loc::str("ui.player.spec1_title", "[1] BACKEND-UTVIKLER") << ui::RESET
              << "    " << ui::YELLOW << "+2 INT | +1 CON" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.spec1_desc", "Spells gjør +2 ekstra skade.") << "\n\n"
              << "  " << ui::CYAN << Loc::str("ui.player.spec2_title", "[2] FRONTEND-UTVIKLER") << ui::RESET
              << "   " << ui::YELLOW << "+2 DEX | +1 INT" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.spec2_desc", "+1 ekstra AC og +2 på kastevåpen.") << "\n\n"
              << "  " << ui::CYAN << Loc::str("ui.player.spec3_title", "[3] SYSADMIN / DEVOPS") << ui::RESET
              << "   " << ui::YELLOW << "+2 STR | +1 CON" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.spec3_desc", "+2 ekstra skade i nærkamp.") << "\n\n";

    int invalidTries = 0;

    while (true) {
        std::cout << "\n" << Loc::str("ui.player.choose_spec_prompt", "Velg spesialisering (1-3): > ");
        std::string choice;

        if (!term::readLine(choice)) {
            std::cin.clear();
            spec = Specialization::PRConsultant;
            dex += 1;
            intel = std::max(1, intel - 1);
            std::cout << "\n" << Loc::str("ui.player.spec_pr_msg",
                "[MIMIR]: 'Input-strøm brutt. Du er tvangsoverført til PR- og kommunikasjonsavdelingen (+1 DEX, -1 INT). Lykke til med pressemeldingen.'") << "\n";
            break;
        }

        choice = trimCopy(choice);

        if (choice == "1") {
            spec = Specialization::Backend;
            intel += 2; con += 1;
            std::cout << "\n" << Loc::str("ui.player.spec_backend_msg",
                "[MIMIR]: 'Tilgang oppgradert: Backend-utvikler!'") << "\n";
            break;
        } else if (choice == "2") {
            spec = Specialization::Frontend;
            dex += 2; intel += 1;
            std::cout << "\n" << Loc::str("ui.player.spec_frontend_msg",
                "[MIMIR]: 'Tilgang oppgradert: Frontend-utvikler!'") << "\n";
            break;
        } else if (choice == "3") {
            spec = Specialization::Sysadmin;
            str += 2; con += 1;
            std::cout << "\n" << Loc::str("ui.player.spec_sysadmin_msg",
                "[MIMIR]: 'Tilgang oppgradert: Sysadmin / DevOps!'") << "\n";
            break;
        }

        invalidTries++;
        if (invalidTries >= 3) {
            spec = Specialization::AgileCoach;
            con += 1;
            std::cout << "\n" << Loc::str("ui.player.spec_agile_msg",
                "[MIMIR]: 'Beslutningsvegring registrert etter 3 forsøk. HR har utnevnt deg til Sertifisert Agile Coach (+1 CON, null teknisk innflytelse)!'") << "\n";
            break;
        }
        std::cout << "\n" << Loc::str("ui.player.invalid_1_3",
            "[MIMIR]: 'Ugyldig valg. Tast 1, 2 eller 3.'") << "\n";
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
    std::cout << "\n" << Loc::str("ui.player.press_enter_continue", "Trykk ENTER for å fortsette...");
    std::string dummy;
    term::readLine(dummy);
    restoreDefaultQuickActions();
}

void player::chooseSeniorPerk() {
#ifndef USE_RAYLIB_GUI
    if (std::cin.rdbuf()->in_avail() > 0) {
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
#endif

    term::setQuickActions({ "1", "2", "3" });

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << "====================================================================\n"
              << "   " << Loc::str("ui.player.perk_header", "DU HAR NÅDD LEVEL 6! VELG EN SENIOR-PERK") << "\n"
              << "====================================================================\n"
              << ui::RESET << "\n";

    std::cout << "  " << ui::CYAN << Loc::str("ui.player.perk1_title", "[1] DOUBLE COMMIT") << ui::RESET
              << "        " << ui::YELLOW << "+1 angrep | +2 våpenskade" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.perk1_desc", "Du pusher alltid to ganger for sikkerhets skyld.") << "\n\n"
              << "  " << ui::CYAN << Loc::str("ui.player.perk2_title", "[2] ROOT CACHE") << ui::RESET
              << "           " << ui::YELLOW << "+15 Maks Mana | -1 MP på alle formler" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.perk2_desc", "Du har lagret hele man-siden i hurtigminnet.") << "\n\n"
              << "  " << ui::CYAN << Loc::str("ui.player.perk3_title", "[3] ERGONOMISK STILLING") << ui::RESET
              << "  " << ui::YELLOW << "+2 AC | +10 Maks HP" << ui::RESET << "\n"
              << "      " << Loc::str("ui.player.perk3_desc", "Du har endelig stilt inn korsryggstøtten på kontorstolen.") << "\n\n";

    int invalidTries = 0;

    while (true) {
        std::cout << "\n" << Loc::str("ui.player.choose_perk_prompt", "Velg Senior-perk (1-3): > ");
        std::string choice;

        if (!term::readLine(choice)) {
            std::cin.clear();
            setFlag("perk_caffeine_overload");
            playerMaxHP += 8;
            playerHP = std::min(playerMaxHP, playerHP + 8);
            playerMaxMana += 8;
            playerMana = std::min(playerMaxMana, playerMana + 8);
            std::cout << "\n" << Loc::str("ui.player.perk_caffeine_msg",
                "[MIMIR]: 'Input-strøm brutt under vurdering. Systemet antar du sovnet på F5-tasten og injiserer nødkoffein (+8 Maks HP, +8 Maks Mana).'") << "\n";
            break;
        }

        choice = trimCopy(choice);

        if (choice == "1") {
            setFlag("perk_double_commit");
            std::cout << "\n" << Loc::str("ui.player.perk_double_msg",
                "[MIMIR]: 'Senior-perk aktivert: Double Commit (+1 angrep, +2 våpenskade)!'") << "\n";
            break;
        } else if (choice == "2") {
            setFlag("perk_root_cache");
            playerMaxMana += 15;
            playerMana = std::min(playerMaxMana, playerMana + 15);
            std::cout << "\n" << Loc::str("ui.player.perk_cache_msg",
                "[MIMIR]: 'Senior-perk aktivert: Root Cache (+15 Maks Mana, -1 MP på formler)!'") << "\n";
            break;
        } else if (choice == "3") {
            setFlag("perk_ergonomic_stance");
            playerMaxHP += 10;
            playerHP = std::min(playerMaxHP, playerHP + 10);
            std::cout << "\n" << Loc::str("ui.player.perk_ergo_msg",
                "[MIMIR]: 'Senior-perk aktivert: Ergonomisk Stilling (+2 AC, +10 Maks HP)!'") << "\n";
            break;
        }

        invalidTries++;
        if (invalidTries >= 3) {
            setFlag("perk_middle_manager");
            dataBalanceKB += 500;
            std::cout << "\n" << Loc::str("ui.player.perk_manager_msg",
                "[MIMIR]: 'Tre ugyldige forsøk på seniornivå. HR konkluderer med at du er klar for personalansvar: Mellomleder-syndromet (+500 kB bonus, -1 våpenskade)!'") << "\n";
            break;
        }

        std::cout << "\n" << Loc::str("ui.player.invalid_1_3",
            "[MIMIR]: 'Ugyldig valg. Tast 1, 2 eller 3.'") << "\n";
    }

    term::setQuickActions({ "" });
    std::cout << "\n" << Loc::str("ui.player.press_enter_continue", "Trykk ENTER for å fortsette...");
    std::string dummy;
    term::readLine(dummy);
    restoreDefaultQuickActions();
}

void player::gainXp(int amount) {
    playerXP += amount;
    std::cout << "\n" << ui::MAGENTA << ui::BOLD << Loc::fmt("ui.player.gained_xp", "[XP] Du fikk {xp} XP!",
    { {"xp", std::to_string(amount)} }) << ui::RESET << "\n";

    bool leveledUp = false;

    while (playerXP >= xpToNextLevel) {
        playerXP -= xpToNextLevel;
        applyLevelUp();
        leveledUp = true;

        std::cout << "\n" << ui::GREEN << ui::BOLD << Loc::fmt("ui.player.level_up",
            "LEVEL UP! Du er nå på level {lvl}!",
            { {"lvl", std::to_string(playerLvl)} }) << ui::RESET << "\n";
        std::cout << Loc::fmt("ui.player.level_up_stats",
            "HP økte til {hp}, og din base damage er nå {dmg}.",
            { {"hp", std::to_string(playerMaxHP)}, {"dmg", std::to_string(playerBaseDamage)} }) << "\n";
    }
    if (playerLvl >= 3 && spec == Specialization::None) {
        chooseSpecialization();
    }
    if (playerLvl >= 6 && !hasChosenSeniorPerk()) {
        chooseSeniorPerk();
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
    //playerAC += 1;

    playerMaxMana += 3 + getModifier(intel);
    playerMana = playerMaxMana;
}

void player::rest(bool isSafeZone) {
    if (!isSafeZone && restCooldown > 0) {
        mimir::say(Loc::fmt("ui.player.rest_cooldown",
            "Arbeidsmiljøloven tillater ikke ny kaffepause ennå. Vent {turns} trekk til (eller finn en trygg hvilesone).",
            { {"turns", std::to_string(restCooldown)} }));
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
            std::cout << Loc::str("ui.player.cured_sugar_crash",
                "[Status] Hvilen kurerte ditt [Sukkerkrasj]!") << "\n";
        } else {
            ++it;
        }
    }

    std::cout << "\n" << Loc::str("ui.player.rest_intro",
        "Du lener deg tilbake og tar en velfortjent pust i bakken...") << "\n";
    std::cout << Loc::fmt("ui.player.rest_recovered",
        "Du gjenvinner {hp_gain} HP ({hp}/{max_hp}) og {mp_gain} Mana ({mp}/{max_mp}).",
        { {"hp_gain", std::to_string(playerHP - oldHp)},
          {"hp", std::to_string(playerHP)},
          {"max_hp", std::to_string(playerMaxHP)},
          {"mp_gain", std::to_string(playerMana - oldMana)},
          {"mp", std::to_string(playerMana)},
          {"max_mp", std::to_string(playerMaxMana)} }) << "\n";

    if (!isSafeZone) {
        restCooldown = 4;
    }
}

std::string player::getBackgroundName() const {
    switch (background) {
        case Background::SelfTaught:   return Loc::str("ui.player.bg_name_selftaught", "Selvlært koder");
        case Background::Support:      return Loc::str("ui.player.bg_name_support", "Drift og support");
        case Background::Student:      return Loc::str("ui.player.bg_name_student", "Informatikkstudent");
        case Background::NepotismHire: return Loc::str("ui.player.bg_name_nepotism", "Sjefens nevø");
        case Background::VibeCoder:    return Loc::str("ui.player.bg_name_vibecoder", "Vibe-koder");
        default:                       return Loc::str("ui.player.bg_name_none", "Ingen");
    }
}

std::string player::getSpecializationName() const {
    switch (spec) {
        case Specialization::Backend:      return Loc::str("ui.player.spec_name_backend", "Backend-utvikler");
        case Specialization::Frontend:     return Loc::str("ui.player.spec_name_frontend", "Frontend-utvikler");
        case Specialization::Sysadmin:     return Loc::str("ui.player.spec_name_sysadmin", "Sysadmin / DevOps");
        case Specialization::AgileCoach:   return Loc::str("ui.player.spec_name_agile", "Agile Coach (HR-straff)");
        case Specialization::PRConsultant: return Loc::str("ui.player.spec_name_pr", "PR-rådgiver (Tvangsoverført)");
        default:                           return Loc::str("ui.player.spec_name_none", "Ingen (Låses opp på lvl 3)");
    }
}

void player::printStats() const {
    auto formatModColored = [](int mod) {
        std::string col = (mod > 0) ? ui::GREEN : (mod < 0 ? ui::RED : ui::GRAY);
        std::string sign = (mod >= 0) ? "+" : "";
        return col + sign + std::to_string(mod) + ui::RESET;
    };

    std::cout << "\n" << ui::CYAN << ui::BOLD
              << "=== " << name << " (Level " << playerLvl << ") ==="
              << ui::RESET << "\n";
    std::cout << ui::GRAY << Loc::str("ui.player.stats_bg", "Bakgrunn:       ") << ui::RESET
              << ui::YELLOW << getBackgroundName() << ui::RESET << "\n";
    std::cout << ui::GRAY << Loc::str("ui.player.stats_spec", "Spesialisering: ") << ui::RESET
              << ui::YELLOW << getSpecializationName() << ui::RESET << "\n";
    std::string perkName = Loc::str("ui.player.perk_none", "Ingen (Låses opp på lvl 6)");
        if (hasFlag("perk_double_commit"))         perkName = Loc::str("ui.player.perk_name_double", "Double Commit (+1 angrep, +2 skade)");
        else if (hasFlag("perk_root_cache"))       perkName = Loc::str("ui.player.perk_name_cache", "Root Cache (+15 Mana, -1 MP kostnad)");
        else if (hasFlag("perk_ergonomic_stance")) perkName = Loc::str("ui.player.perk_name_ergo", "Ergonomisk Stilling (+2 AC, +10 HP)");
        else if (hasFlag("perk_middle_manager"))   perkName = Loc::str("ui.player.perk_name_manager", "Mellomleder-syndromet (-1 skade)");
        else if (hasFlag("perk_caffeine_overload"))perkName = Loc::str("ui.player.perk_name_caffeine", "Koffein-overdose (+8 HP/Mana)");

        std::cout << ui::GRAY << Loc::str("ui.player.stats_perk", "Senior-perk:    ") << ui::RESET
                << ui::YELLOW << perkName << ui::RESET << "\n";


    std::cout << ui::GREEN << "HP: " << playerHP << "/" << playerMaxHP << ui::RESET
              << " | " << ui::CYAN << "Mana: " << playerMana << "/" << playerMaxMana << ui::RESET
              << " | " << ui::MAGENTA << "XP: " << playerXP << "/" << xpToNextLevel << ui::RESET
              << " | " << ui::YELLOW << ui::BOLD << "Total AC: " << getTotalAC() << ui::RESET << "\n";

    std::cout << ui::GRAY << "------------------------------------------" << ui::RESET << "\n";
    std::cout << ui::BOLD << "STR: " << ui::RESET << str   << " (" << formatModColored(getModifier(str))   << ")  |  "
              << ui::BOLD << "DEX: " << ui::RESET << dex   << " (" << formatModColored(getModifier(dex))   << ")\n";
    std::cout << ui::BOLD << "CON: " << ui::RESET << con   << " (" << formatModColored(getModifier(con))   << ")  |  "
              << ui::BOLD << "INT: " << ui::RESET << intel << " (" << formatModColored(getModifier(intel)) << ")\n";
    std::cout << ui::GRAY << "------------------------------------------" << ui::RESET << "\n";

    std::cout << ui::GRAY << Loc::str("ui.player.stats_weapon", "Våpen: ") << ui::RESET;
    if (equippedWeapon) {
        std::cout << ui::RED << equippedWeapon->name << ui::RESET << "\n";
    } else {
        std::cout << ui::GRAY << Loc::str("ui.player.stats_fists", "Ingen (knyttnever)") << ui::RESET << "\n";
    }

    for (int slot = 1; slot <= 5; ++slot) {
        std::cout << ui::GRAY << getSlotName(slot) << ": " << ui::RESET;
        auto it = equippedArmour.find(slot);
        if (it != equippedArmour.end() && it->second != nullptr) {
            std::cout << ui::CYAN << it->second->name << ui::RESET
                      << ui::GREEN << " (+" << it->second->acBonus << " AC)" << ui::RESET << "\n";
        } else {
            std::cout << ui::GRAY << Loc::str("ui.player.stats_empty_slot", "Tom") << ui::RESET << "\n";
        }
    }

    if (!activeEffects.empty()) {
        std::cout << ui::GRAY << Loc::str("ui.player.stats_effects", "Aktive effekter: ") << ui::RESET;
        for (const auto& eff : activeEffects) {
            std::string unit = (eff.turnsRemaining == 1)
                ? Loc::str("ui.player.stats_turn", "runde")
                : Loc::str("ui.player.stats_turns", "runder");
            std::cout << ui::YELLOW << "[" << eff.name << " (" << eff.turnsRemaining << " "
                      << unit << ")] " << ui::RESET;
        }
        std::cout << "\n";
    }

    if (failedGodModeAttempts > 0) {
        std::cout << ui::RED << Loc::fmt("ui.player.stats_hr_note",
            "HR-anmerkning: {count} mislykkede forsøk på uautorisert godmode-tilgang",
            { {"count", std::to_string(failedGodModeAttempts)} }) << ui::RESET << "\n";
    }
    if (godMode) {
        std::cout << ui::YELLOW << Loc::str("ui.player.stats_godmode", "Status: [GOD-MODE AKTIV]") << ui::RESET << "\n";
    }

    std::cout << ui::CYAN << "==========================================" << ui::RESET << "\n";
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
    std::cout << "   " << Loc::str("ui.player.respec_header", "HR-PORTALEN: REKALIBRERING AV STILLINGSINSTRUKS (RESPEC)") << "\n";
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

    std::cout << ui::GREEN << "\n" << Loc::fmt("ui.player.respec_done",
        "[HR-SYSTEM]: Kompetanseprofil oppdatert! HP og Mana er fullt gjenopprettet ({hp}/{max_hp} HP, {mp}/{max_mp} Mana).",
        { {"hp", std::to_string(playerHP)},
          {"max_hp", std::to_string(playerMaxHP)},
          {"mp", std::to_string(playerMana)},
          {"max_mp", std::to_string(playerMaxMana)} }) << ui::RESET << "\n";
}
