#pragma once
// Mimir som gjennomgangskarakter.
//
// Alt Mimir sier går gjennom ÉN kanal (mimir::say), og reaksjoner på spillhendelser
// er data i en tabell (Mimir.cpp). Ny replikk = én ny linje i tabellen.
//
//   mimir::react(Event, player, room)   - hendelsesstyrte replikker (første besøk, nivå opp, ...)
//   mimir::tick(player, room, moved)    - kalles én gang per spillerkommando; styrer idle / lav HP
//   mimir::hint(player, room, inventory)- betalt, kontekstavhengig hint ("mimir" / "hint")
//
// "Én gang"-replikker huskes som flagg i player::flags ("mimir:<nøkkel>"), og følger dermed lagringsfilen.
#include <memory>
#include <string>
#include <vector>
#include "Item.h"
#include "Player.h"
#include "GameSettings.h"

class Room;

namespace mimir {

enum class Event {
    FirstVisit,         // Første gang et rom besøkes (kun romspesifikke replikker)
    LevelUp,
    LowHp,
    Idle,               // Mange kommandoer i samme rom uten å flytte seg
    UnknownCommand,
    Rest,
    Save,
    Load,
    Death
};

// Felles format: [MIMIR]: 'tekst'. glitchPercent > 0 gjør noen bokstaver om til støy.
void say(const std::string& text, int glitchPercent = 0);

// Returnerer true dersom Mimir faktisk sa noe (han kan velge å tie, se throttling i Mimir.cpp).
bool react(Event ev, player& p, const Room* room = nullptr);

void tick(player& p, const Room* room, bool roomChanged);

void hint(player& p, const Room* room, const std::vector<std::shared_ptr<item>>& inventory);

inline constexpr long long kHintCostKB = 64;

} // namespace mimir
