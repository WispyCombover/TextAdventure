#include <iostream>
#include <algorithm>
#include <optional>
#include <random>
#include <numeric>
#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "CommandRegistry.h"
#include "Consumables.h"
#include "EasterEggs.h"
#include "Interactable.h"
#include "Mimir.h"
#include "Spells.h"
#include "Utils.h"
#include "saveLoad.h"
#include "Monster.h"
#include "RoomBlueprint.h"
#include "Terminal.h"
#include "Credits.h"

std::optional<size_t> resolveInventoryItem(
    const std::string& rawQuery,
    const std::vector<std::shared_ptr<item>>& inventory,
    const std::string& promptContext,
    bool silentIfMissing)
{
    std::string cleanInput = toLowerNorwegian(trimCopy(rawQuery));
    if (cleanInput.empty()) return std::nullopt;

    // 1. Exact ID match first (unambiguous for code/JSON/scripts)
    for (size_t i = 0; i < inventory.size(); ++i) {
        if (!inventory[i]->id.empty() && toLowerNorwegian(inventory[i]->id) == cleanInput) {
            return i;
        }
    }

    // 2. Exact Name or Alias match
    for (size_t i = 0; i < inventory.size(); ++i) {
        if (toLowerNorwegian(inventory[i]->name) == cleanInput) {
            return i;
        }
        for (const auto& alias : inventory[i]->aliases) {
            if (toLowerNorwegian(alias) == cleanInput) {
                return i;
            }
        }
    }

    // 3. Partial match on Name or Alias (deduplicated by name)
    std::vector<size_t> matchingIndices;
    std::vector<std::string> seenNames;

    for (size_t i = 0; i < inventory.size(); ++i) {
        std::string lowerItem = toLowerNorwegian(inventory[i]->name);
        bool matched = (lowerItem.find(cleanInput) != std::string::npos);

        if (!matched) {
            for (const auto& alias : inventory[i]->aliases) {
                if (toLowerNorwegian(alias).find(cleanInput) != std::string::npos) {
                    matched = true;
                    break;
                }
            }
        }

        if (matched && std::find(seenNames.begin(), seenNames.end(), lowerItem) == seenNames.end()) {
            seenNames.push_back(lowerItem);
            matchingIndices.push_back(i);
        }
    }

    if (matchingIndices.empty()) {
        if (!silentIfMissing) {
            std::cout << "Du har ingen '" << rawQuery << "' i sekken.\n";
        }
        return std::nullopt;
    }

    if (matchingIndices.size() == 1) {
        return matchingIndices[0];
    }

    std::cout << "Flere gjenstander matcher '" << rawQuery << "'. " << promptContext << "\n";
    for (size_t i = 0; i < matchingIndices.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << inventory[matchingIndices[i]]->name << "\n";
    }
    std::cout << "  [0] Avbryt\n> ";

    std::string choice;
    //std::getline(std::cin, choice);
    term::readLine(choice);
    choice = toLowerNorwegian(trimCopy(choice));

    try {
        int num = std::stoi(choice);
        if (num == 0) {
            std::cout << "Avbrutt.\n";
            return std::nullopt;
        }
        if (num >= 1 && static_cast<size_t>(num) <= matchingIndices.size()) {
            return matchingIndices[num - 1];
        }
    } catch (...) {}

    std::cout << "Ugyldig valg.\n";
    return std::nullopt;
}

namespace {

bool nameMatches(const std::string& lower, const std::string& name, ArgsMode mode) {
    if (lower == name) return true;
    if (mode == ArgsMode::None) return false;
    return lower.size() > name.size()
        && lower.compare(0, name.size(), name) == 0
        && lower[name.size()] == ' ';
}

const Command* findCommand(const std::string& lower, const Room* currentRoom, size_t& matchedLen) {
    const Command* best = nullptr;
    matchedLen = 0;
    for (const auto& cmd : commandTable()) {
        // Hopp over kommandoen hvis den krever et spesifikt rom og vi er i feil rom
        if (!cmd.requiredRoomId.empty() && (!currentRoom || currentRoom->id != cmd.requiredRoomId)) {
            continue;
        }
        for (const auto& name : cmd.names) {
            if (name.size() > matchedLen && nameMatches(lower, name, cmd.argsMode)) {
                best = &cmd;
                matchedLen = name.size();
            }
        }
    }
    return best;
}

} // namespace

// KOMMANDOTABELL
const std::vector<Command>& commandTable() {
    using Ctx = CommandContext;
    const auto done = CmdResult::Continue;
    constexpr const char* kMove = "Bevegelse & Utforskning";
    constexpr const char* kItems = "Gjenstander & Utstyr";
    constexpr const char* kSocial = "Sosialt & Magi";
    constexpr const char* kSystem = "Karakter & System";

    static const std::vector<Command> table = [done, kMove, kItems, kSocial, kSystem] {
        std::vector<Command> t = {
            // ---------- Bevegelse & Utforskning ----------
            { {"gå", "go"}, ArgsMode::Required, "Hvor vil du gå?",
              [done](Ctx& c) { handleMove(c.args, c.p, c.currentRoom, c.inventory); return done; },
              kMove, "gå <retning>", "Beveg deg (f.eks. 'gå nord', 'gå øst')." },
            { {"se", "look"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) {
                  if (c.args.empty()) printRoomDescription(c.currentRoom);
                  else handleLook(c.args, c.currentRoom, c.inventory, c.p);
                  return done; },
              kMove, "se [mål]", "Se deg rundt i rommet, eller se nærmere på noe." },
            { {"undersøk", "inspiser", "examine", "inspect"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) { handleExamine(c.args, c.currentRoom, c.inventory, c.p); return done; },
              kMove, "undersøk <ting>", "Sjekk gjenstander og omgivelser nøye for ledetråder eller loot." },
            { {"åpne", "open"}, ArgsMode::Required, "Hva vil du åpne?",
              [done](Ctx& c) { handleOpen(c.args, c.currentRoom, c.p); return done; },
              kMove, "åpne <dør>", "Åpne en dør." },
                        { {"lås opp", "unlock"}, ArgsMode::Required, "Hva vil du låse opp?",
              [done](Ctx& c) {
                  handleUnlock(c.argsLower, c.currentRoom, c.inventory);
                  if (c.currentRoom && c.currentRoom->id == "corridor_east") {
                      auto exIt = c.currentRoom->exits.find("nord");
                      if (exIt != c.currentRoom->exits.end() && exIt->second.door && !exIt->second.door->isLocked) {
                          c.currentRoom->description =
                              "Du kommer til et lite hjørne av korridoren. Døren til kopirommet mot NORD står nå ulåst, og "
                              "det høres engasjert prat fra møterommet 'THE BIKESHED' mot SØR. Her ser du også en liten sittegruppe "
                              "og en gammel kaffemaskin. Du kan gå tilbake mot VEST.";
                          c.currentRoom->scenery["dør"] = "Døren til kopirommet står nå ulåst.";
                      }
                  }
                  return done; },
              kMove, "lås opp <dør>", "Lås opp en dør (f.eks. 'lås opp nord')." },
            { {"tast", "kode"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) {
                  // Uten kodepanel i rommet kan "kode ..." sikte på et puzzle (f.eks. asset-skapet)
                  if (c.currentRoom->scenery.count("kodepanel") == 0 &&
                      tryInteract(c.p, *c.currentRoom, c.inventory, c.lower, InteractMode::Any)) return done;
                  handleCode(c.args, c.currentRoom);
                  return done; },
              kMove, "tast <kode>", "Tast inn en kode på et kodepanel." },
            { {"trapp", "trappen", "etasje", "etasjer"}, ArgsMode::None, nullptr,
              [done](Ctx&) { std::cout << "Du må stå i en trappegang for å bytte etasje.\n"; return done; },
              kMove, "trapp", "Velg etasje når du står i en trappegang." },
            { {"kjøp", "buy", "bestill"}, ArgsMode::Optional, nullptr,
              [done](Ctx&) { std::cout << "Det er ingenting å kjøpe her.\n"; return done; },
              kItems, "kjøp <vare>", "Kjøp noe fra en automat." },


            // ---------- Gjenstander & Utstyr ----------
            { {"ta på"}, ArgsMode::Required, "Hva vil du ta på deg?",
              [done](Ctx& c) { handleUse(c.argsLower, c.p, c.currentRoom, c.inventory); return done; },
              nullptr, "", "" },
            { {"ta", "take"}, ArgsMode::Required, "Hva vil du ta?",
              [done](Ctx& c) { handleTake(c.args, c.currentRoom, c.inventory); return done; },
              kItems, "ta <ting>", "Plukk opp en gjenstand fra rommet." },
            { {"utstyr", "status", "stats", "gear", "profil"}, ArgsMode::None, nullptr,
              [done](Ctx& c) { c.p.printStats(); return done; },
              kSystem, "status / stats", "Vis HP, mana, attributes, nivå og utstyrt gear." },
            { {"bruk", "use", "utstyr", "equip", "plugg", "koble"}, ArgsMode::Required, "Hva vil du bruke?",
              [done](Ctx& c) {
                  std::string target = c.args;
                  handleUse(target, c.p, c.currentRoom, c.inventory);
                  return done;
              },
              kItems, "bruk / utstyr <ting>", "Ta på rustning, utstyr våpen eller bruk en gjenstand." },
            { {"fyll", "fill"}, ArgsMode::Required, "Hva vil du fylle?",
              [done](Ctx& c) { handleFill(c.args, c.currentRoom, c.inventory); return done; },
              kItems, "fyll <beholder>", "Fyll en beholder (f.eks. 'fyll kaffekopp')." },
            { {"drikk", "drink"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) { drinkItem(c.p, c.inventory, c.args); return done; },
              kItems, "drikk [ting]", "Drikk innholdet i en beholder." },
            { {"kombiner", "craft", "lag", "mekk"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) { handleCraft(c.args, c.currentRoom, c.p, c.inventory); return done; },
              kItems, "kombiner <a> med <b>", "Sett sammen to gjenstander til noe nytt." },
            { {"inventar", "sekk", "i"}, ArgsMode::None, nullptr, cmdInventory,
              kItems, "sekk (eller 'i')", "Vis hva du bærer på." },
            // CommandHandler.cpp - i commandTable()
            // CommandHandler.cpp
            { {"lad", "reload"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) { handleReload(c.args, c.inventory); return done; },
              kItems, "lad [våpen]", "Lad et våpen som bruker ammunisjon (f.eks. 'lad stiftepistol')." },

            // ---------- Sosialt & Magi ----------
            { {"snakk", "talk", "prat"}, ArgsMode::Required, "Hvem vil du snakke med?",
              [done](Ctx& c) { handleTalk(c.args, c.currentRoom, c.p, c.inventory); return done; },
              kSocial, "snakk <person>", "Start en samtale eller handel med noen i rommet." },
            { {"bok", "spellbook", "trylleformler", "spells"}, ArgsMode::None, nullptr,
              [done](Ctx& c) { listSpells(c.p, c.inventory); return done; },
              kSocial, "bok / spells", "Åpne trylleformelboken og se kjente formler." },
            { {"les", "read"}, ArgsMode::Required, "Hva vil du lese?",
              [done](Ctx& c) { handleRead(c.args, c.p, c.inventory); return done; },
              kSocial, "les <ting>", "Les en bok, et dokument eller en løs formelside." },
            { {"cast"}, ArgsMode::Optional, nullptr, cmdCast,
              kSocial, "cast <formel>", "Kast en trylleformel (krever spellbook og mana)." },
            { {"logbook", "loggbok", "bestiary", "monstre"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) { printBestiary(c.p); return done; },
              kSocial, "loggbok", "Se monstrene du har møtt." },
            { {"logg inn", "sjekk pc", "bruk pc"}, ArgsMode::Optional, nullptr, cmdLogin,
              nullptr, "", "" },
            { {"oppskrifter", "recipes", "kokebok", "crafting"}, ArgsMode::None, nullptr,
              [done](Ctx& c) { listRecipes(c.p); return done; },
              kItems, "oppskrifter", "Se oppdagede og uoppdagede crafting-oppskrifter." },

            // ---------- Karakter & System ----------
            { {"saldo", "lommebok", "wallet"}, ArgsMode::None, nullptr,
              [done](Ctx& c) { std::cout << "Tilgjengelig båndbredde: " << formatDataCurrency(c.p.dataBalanceKB) << "\n"; return done; },
              kSystem, "saldo", "Sjekk tilgjengelig båndbredde (kB/MB/GB)." },
            { {"hvil", "rest", "pause"}, ArgsMode::None, nullptr, cmdRest,
              kSystem, "hvil / pause", "Ta en pause for å gjenvinne litt HP og mana." },
            { {"lagre", "save"}, ArgsMode::None, nullptr,
              [done](Ctx& c) {
                  saveGame(c.p, c.currentRoom, c.allRooms, c.inventory);
                  mimir::react(mimir::Event::Save, c.p, c.currentRoom);
                  return done; },
              kSystem, "lagre", "Lagre spillet." },
            { {"last", "load"}, ArgsMode::None, nullptr, cmdLoad,
              kSystem, "last", "Last inn lagret spill." },
            { {"mimir", "hint", "hjelp meg"}, ArgsMode::Optional, nullptr, cmdMimir,
              kSystem, "hint / mimir", "Spør Mimir om et hint (koster 64 kB båndbredde)." },
            { {"hjelp", "help", "?"}, ArgsMode::None, nullptr, cmdHelp,
              kSystem, "hjelp", "Vis denne oversikten." },
            { {"avslutt", "quit"}, ArgsMode::None, nullptr, cmdQuit,
              kSystem, "avslutt", "Avslutt spillet." },

            // ---------- Skjulte ----------
            { {"eggs", "eastereggs", "hemmeligheter", "egg"}, ArgsMode::None, nullptr,
              [done](Ctx& c) { printEasterEggLog(c.p); return done; },
              nullptr, "", "" },

            // ---------- Godmode ----------
            { {"godmode"}, ArgsMode::None, nullptr,
              [done](Ctx& c) {
                  if (c.p.godMode) {
                      c.p.godMode = false;
                      std::cout << ui::YELLOW << "[DEBUG] GOD-MODE DEAKTIVERT." << ui::RESET << "\n";
                      return done;
                  }

                  std::string playerLower = toLowerNorwegian(trimCopy(c.p.name));

                  if (playerLower != "yann") {
                      struct NerdRiddle {
                          std::string question;
                          std::vector<std::string> validAnswers; // Skrives ferdig renset (små bokstaver, uten tegnsetting)
                      };

                      if (c.p.failedGodModeAttempts > 0) {
                          std::cout << ui::GREEN << "[MIMIR]: Tilbake igjen allerede? Du har feilet " 
                                    << c.p.failedGodModeAttempts << " gang(er) før. Dette blir gøy.\n" << ui::RESET;
                      }

                      static const std::vector<NerdRiddle> riddles = {
                          {
                              "What is best in life?",
                              { "to crush your enemies see them driven before you and hear the lamentations of their women" }
                          },
                          {
                              "I kultfilmen 'The Adventures of Buckaroo Banzai' står det en vannmelon i en skrustikke på laben.\nHva er det eneste svaret på hvorfor den er der?",
                              { "ill tell you later", "i will tell you later" }
                          },
                          {
                              "Hvilket statusnummer returnerer en kaffekanne når du ber den brygge kaffe over HTCPCP (RFC 2324)?",
                              { "418", "418 im a teapot", "418 i am a teapot" }
                          },
                          {
                              "Hva er det virkelige navnet på D&D-guden Vecna før han ble en lich, stavet baklengs?",
                              { "ecnav" }
                          },
                          {
                              "I Doom (1993): Hva er det fulle navnet til den berømte 'demonen' som egentlig bare er John Romeros avkappede hode på en påle?",
                              { "icon of sin", "the icon of sin" }
                          },
                          {
                              "Hvilket magisk heksadesimalt tall (8 tegn, uten 0x) brukes til å identifisere en kompilert Java .class-fil?",
                              { "cafebabe" }
                          },
                          {
                              "I 'The Elder Scrolls III: Morrowind': Hva heter den beryktede rullen du finner på en fallende trollmann rett utenfor Seyda Neen?",
                              { "scroll of icarian flight", "icarian flight" }
                          },
                          {
                              "Hva står forkortelsen BOFH for i Simon Travaglias klassiske IT-historier fra 90-tallet?",
                              { "bastard operator from hell" }
                          },
                          {
                              "I Quake III Arena-kildekoden finnes en berømt kommentar ved 'Fast Inverse Square Root' (0x5f3759df). Hva er de tre siste ordene i kommentaren?",
                              { "what the fuck", "wtf" }
                          },
                          {
                              "Hva heter verdensromskipet i kultserien 'Red Dwarf' som Dave Lister er strandet på?",
                              { "red dwarf" }
                          },
                          {
                              "Hvilken feilmelding (to ord) dukker opp i klassiske Unix-systemer når en kjørende prosess mister sin foreldreprosess og blir adoptert av init, men fortsatt ligger i prosesstabellen?",
                              { "zombie process", "defunct process" }
                          },
                          {
                              "I tekstspillet 'Zork I': Hva er det magiske ordet du må si i stuen for å åpne den hemmelige passasjen (eller teleportere i Colossal Cave Adventure)?",
                              { "xyzzy" }
                          },
                          {
                              "I 'Dune' (bøkene): Hva heter det hemmelige kampspråket som Atreides-familien bruker?",
                              { "battle language", "chakobsa" }
                          },
                          {
                              "Hvilket filsystem ble utviklet av Hans Reiser, men ble beryktet etter at skaperen ble dømt for drap?",
                              { "reiserfs", "reiser4" }
                          }
                      };

                      std::vector<size_t> indices(riddles.size());
                      std::iota(indices.begin(), indices.end(), 0);
                      static std::mt19937 rng(std::random_device{}());
                      std::shuffle(indices.begin(), indices.end(), rng);

                      bool isTrond = (playerLower == "trond" || playerLower == "judas");
                      size_t requiredQuestions = isTrond ? 2 : 1;

                      if (isTrond) {
                          std::cout << ui::GREEN << "[MIMIR]: Åh nei du, " << c.p.name << "! Ikke fullt så enkelt denne gangen gitt!\n"
                                    << "Siden du er en beryktet erkenerd, må du gjennom en to-trinns prøve!\n" << ui::RESET;
                      } else {
                          std::cout << ui::GREEN << "[MIMIR]: Jasså, du prøver å jukse deg til krefter som ikke er dine?\n"
                                    << "Du må først vise deg verdig, for med stor makt kommer stort ansvar!\n" << ui::RESET;
                      }

                      for (size_t q = 0; q < requiredQuestions; ++q) {
                          const auto& riddle = riddles[indices[q]];
                          std::string userAnswer;

                          if (requiredQuestions > 1) {
                              std::cout << ui::GREEN << "\n[PRØVE " << (q + 1) << "/" << requiredQuestions << "]: "
                                        << riddle.question << "\n" << ui::RESET << "> ";
                          } else {
                              std::cout << ui::GREEN << riddle.question << "\n" << ui::RESET << "> ";
                          }

                          //std::getline(std::cin, userAnswer);
                          term::readLine(userAnswer);

                          std::string cleaned = toLowerNorwegian(trimCopy(userAnswer));
                          cleaned.erase(std::remove_if(cleaned.begin(), cleaned.end(), [](char ch) {
                              return ch == ',' || ch == '.' || ch == '!' || ch == '\'' || ch == '?';
                          }), cleaned.end());

                          bool isCorrect = std::find(riddle.validAnswers.begin(), riddle.validAnswers.end(), cleaned) != riddle.validAnswers.end();

                          if (!isCorrect) {
                              c.p.failedGodModeAttempts++;
                              std::cout << ui::GREEN << "[MIMIR]: Feil! Du er åpenbart ikke verdig! (Hendelsen er loggført på rullebladet ditt.)" << ui::RESET << "\n";
                              return done;
                          }
                      }

                      std::cout << ui::GREEN << "\n[MIMIR]: Jeg bøyer meg i støvet. Du har bestått prøven.\n" << ui::RESET;
                  }

                  c.p.godMode = true;
                  c.p.str = 20;
                  c.p.dex = 20;
                  c.p.con = 20;
                  c.p.intel = 20;
                  c.p.playerMaxHP = std::max(c.p.playerMaxHP, 100);
                  c.p.playerHP = c.p.playerMaxHP;
                  c.p.playerMaxMana = std::max(c.p.playerMaxMana, 100);
                  c.p.playerMana = c.p.playerMaxMana;

                  std::cout << ui::YELLOW << "[DEBUG] GOD-MODE AKTIVERT (Alle stats = 20, AC 100, full HP/Mana)." << ui::RESET << "\n";
                  mimir::say("Gratulerer. Du har nå 20 i samtlige egenskaper og uendelig selvtillit – akkurat som en nyutdannet IT-konsulent med eget enkeltpersonforetak. Jeg loggfører dette som 'kreativ bruk av administratorrettigheter'.");
                  return done;
              },
              nullptr, "", "" },
            { {"tp", "teleport"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) {
                if (!c.p.godMode) {
                    std::cout << "[MIMIR]: 'Ingen tilgang. Aktiver godmode først.'\n";
                    return done;
                }
                if (c.argsLower.empty()) {
                    std::cout << "Tilgjengelige rom:\n";
                    for (size_t i = 0; i < c.allRooms.size(); ++i) {
                        std::cout << "  [" << i << "] " << c.allRooms[i]->name << "\n";
                    }
                    return done;
                }
                for (size_t i = 0; i < c.allRooms.size(); ++i) {
                    if (std::to_string(i) == c.argsLower ||
                        toLowerNorwegian(c.allRooms[i]->name).find(c.argsLower) != std::string::npos) {
                            c.currentRoom = c.allRooms[i].get();
                            restockVendingMachines(c.currentRoom);
                            printRoomDescription(c.currentRoom, "[DEBUG] Teleporterte til " + c.currentRoom->name);
                            return done;
                        }
                }
                std::cout << "[DEBUG] Fant ingen rom som matcher '" << c.args << "'.\n";
                return done;
              },
              nullptr, "", "" },
            { {"giveitem", "gi"}, ArgsMode::Optional, nullptr,
              [done](Ctx& c) {
                  if (!c.p.godMode) {
                      mimir::say("Ingen tilgang. Aktiver godmode først.");
                      return done;
                  }

                  const auto& allItems = itemList();

                  // Uten argumenter eller med "list": vis alle tilgjengelige gjenstander
                  if (c.argsLower.empty() || c.argsLower == "list" || c.argsLower == "liste") {
                      std::cout << ui::CYAN << "Tilgjengelige gjenstander (" << allItems.size() << " stk):\n" << ui::RESET;
                      for (const auto& it : allItems) {
                          std::cout << "  - " << it.name << ui::GRAY << " [" << it.type << "]" << ui::RESET << "\n";
                      }
                      std::cout << ui::GRAY << "\nBruk: 'giveitem <navn>' eller 'giveitem all'\n" << ui::RESET;
                      return done;
                  }

                  // Gi absolutt alt i databasen
                  if (c.argsLower == "all" || c.argsLower == "alle") {
                      for (const auto& it : allItems) {
                          c.inventory.push_back(std::make_shared<item>(getItem(it.name)));
                      }
                      std::cout << ui::YELLOW << "[DEBUG] La til alle " << allItems.size() << " gjenstander i sekken!" << ui::RESET << "\n";
                      mimir::say("Du stappet hele varebeholdningen ned i én ryggsekk. Ergonomisk sett er dette et mareritt.");
                      return done;
                  }

                  // 1. Sjekk eksakt treff først
                  for (const auto& it : allItems) {
                      if (toLowerNorwegian(it.name) == c.argsLower) {
                          item spawned = getItem(it.name);
                          c.inventory.push_back(std::make_shared<item>(spawned));
                          std::cout << ui::YELLOW << "[DEBUG] La til '" << spawned.name << "' i sekken." << ui::RESET << "\n";
                          return done;
                      }
                  }

                  // 2. Fallback til delvis treff (f.eks. "giveitem flail" eller "giveitem 3310")
                  for (const auto& it : allItems) {
                      if (toLowerNorwegian(it.name).find(c.argsLower) != std::string::npos) {
                          item spawned = getItem(it.name);
                          c.inventory.push_back(std::make_shared<item>(spawned));
                          std::cout << ui::YELLOW << "[DEBUG] La til '" << spawned.name << "' i sekken." << ui::RESET << "\n";
                          return done;
                      }
                  }

                  std::cout << ui::RED << "[DEBUG] Fant ingen gjenstand som matcher '" << c.args << "'. Skriv 'giveitem list' for oversikt." << ui::RESET << "\n";
                  return done;
              },
              nullptr, "", "" },
            { {"forcecrit"}, ArgsMode::None, nullptr,
            [done](Ctx& c) {
                if (!c.p.godMode) {
                    mimir::say("Ingen tilgang. Aktiver godmode først.");
                    return done;
                }
                rng::forceNextD20(20);
                std::cout << ui::YELLOW << "[DEBUG] Neste D20-kast blir en garantert 20!" << ui::RESET << "\n";
                return done;
            },
            nullptr, "", "" },
            { {"forcefumble"}, ArgsMode::None, nullptr,
            [done](Ctx& c) {
                if (!c.p.godMode) {
                    mimir::say("Ingen tilgang. Aktiver godmode først.");
                    return done;
                }
                rng::forceNextD20(1);
                std::cout << ui::YELLOW << "[DEBUG] Neste D20-kast blir en garantert 1!" << ui::RESET << "\n";
                return done;
            },
            nullptr, "", "" },
            { {"testfx"}, ArgsMode::Optional, nullptr,
            [done](Ctx& c) {
                if (c.argsLower == "fumble" || c.argsLower == "hit") {
                    term::playSound(term::SoundCue::HeavyHit);
                    term::triggerShake(11.0f, 0.30f);
                    term::triggerFlash(term::FlashColor::DamageRed, 0.30f);
                } else {
                    term::playSound(term::SoundCue::CritSuccess);
                    term::triggerShake(10.0f, 0.30f);
                    term::triggerFlash(term::FlashColor::CritGold, 0.30f);
                }
                return done;
            },
            nullptr, "", "" },
            { {"testfx glitch"}, ArgsMode::Optional, nullptr,
            [done](Ctx& c) {
                term::triggerGlitch(0.8f, 1.8f);
                return done;
            },
            nullptr, "", "" },
            { {"testcredits", "credits"}, ArgsMode::None, nullptr,
            [done](Ctx& c) {
                playEndCredits(c.p);
                return done;
            },
            nullptr, "", "" },

            // ---------- GODMODE END ----------

        };

        for (const auto& egg : eggCommands()) {
            t.push_back({ egg.triggers, egg.mode, nullptr,
                [&egg, done](Ctx& c) {
                    std::string text = egg.text;
                    const size_t pos = text.find("{name}");
                    if (pos != std::string::npos) text.replace(pos, 6, c.p.name);
                    if (egg.wrapped) printWrapped(text);
                    else std::cout << text << "\n";
                    triggerEasterEgg(c.p, egg.eggId);
                    return done; },
                nullptr, "", "", egg.requiredRoomId }); // <-- Sendes inn her
        }
        return t;
    }();
    return table;
}

// ============================================================================
//  Inngangspunkt
// ============================================================================
static bool dispatchCommand(
    const std::string& input,
    player& p,
    Room*& currentRoom,
    const std::vector<std::unique_ptr<Room>>& allRooms,
    std::vector<std::shared_ptr<item>>& inventory)
{
    const std::string raw = trimCopy(input);
    if (raw.empty()) return true;

    if (p.restCooldown > 0) p.restCooldown--;
    if (p.pcFriedTicks > 0) p.pcFriedTicks--;
    const std::string lower = toLowerNorwegian(raw);

    // 1: Puzzle med eksplisitte verb ("slå skriver", "kode 1337") går foran innebygde kommandoer.
    if (tryInteract(p, *currentRoom, inventory, lower, InteractMode::ExplicitVerbsOnly)) return true;

    // 2: Trappegang ("trapp", "gå opp") må gå foran "gå"
    if (handleStairwell(p, currentRoom, allRooms, inventory, lower)) return true;

    // 3: Innebygde kommandoer
    size_t matchedLen = 0;
    if (const Command* cmd = findCommand(lower, currentRoom, matchedLen)) {
        CommandContext ctx{ p, currentRoom, allRooms, inventory, lower, "", "" };
        if (matchedLen < raw.size()) {
            ctx.args = trimCopy(raw.substr(matchedLen));    // toLowerNorwegian bevarer bytelengde
            ctx.argsLower = toLowerNorwegian(ctx.args);
        }
        if (cmd->argsMode == ArgsMode::Required && ctx.args.empty()) {
            std::cout << cmd->missingArgsMsg << "\n";
            return true;
        }
        return cmd->run(ctx) == CmdResult::Continue;
    }

    // 4: Puzzle uten eksplisitte verb ("fiks", ting med tom verbs-liste)
    if (tryInteract(p, *currentRoom, inventory, lower, InteractMode::Any)) return true;

    std::cout << "Ukjent kommando. Skriv 'hjelp' for en oversikt over tilgjengelige kommandoer.\n";
    mimir::react(mimir::Event::UnknownCommand, p, currentRoom);
    return true;
}

bool processCommand(
    const std::string& input,
    player& p,
    Room*& currentRoom,
    const std::vector<std::unique_ptr<Room>>& allRooms,
    std::vector<std::shared_ptr<item>>& inventory)
{
    if (trimCopy(input).empty()) return true;

    const Room* before = currentRoom;
    const bool keepPlaying = dispatchCommand(input, p, currentRoom, allRooms, inventory);
    if (keepPlaying) mimir::tick(p, currentRoom, currentRoom != before);   // Idle / lav HP
    return keepPlaying;
}

