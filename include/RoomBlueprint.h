#pragma once
#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <utility>
#include "Room.h"
#include "Player.h"
#include "NPC.h"
#include "Interactable.h"

struct ExitBlueprint {
    std::string direction;              //nord, sør, sala segfault
    std::string targetRoomId;           //ID of destination room
    std::string doorId = "";            //Shared door ID (empty = no door)
    std::string inspectText = "";       //Optional. Flavourtext
    bool appendTargetAddress = false;   //Automatically sets memory address
    bool hidden = false;
    std::string id;
    std::vector<std::string> commands;
};

struct DoorBlueprint {
    std::string id; 
    bool locked = false;
    std::string keyName = "";
};

struct SceneryBlueprint {
    std::vector<std::string> aliases;   // Whiteboard, tavle -> mapper begge til samme text
    std::string description;
    std::string hiddenItem = "";
    std::string addressTargetId = "";   // Valgfri rom-ID hjelper for minneadresser
    std::string id;         // OK. Begynner å preppe med sikte på Steam
};

struct RoomBlueprint {
    std::string id;         // OK. Begynner å preppe med sikte på Steam
    std::string name;
    std::string description;
    int discoveryXP = 5;
    bool startsVisited = false;

    std::vector<ExitBlueprint> exits;
    std::vector<std::string> items;
    std::vector<SceneryBlueprint> scenery;

    //Encounters og NPCer
    int randomMonsterLevel = 0;         // 0 = ingen monstre
    int fixedMonsterLevel = 0;
    std::string fixedMonsterName = "";
    std::vector<std::function<std::unique_ptr<NPC>()>> npcFactories;
    std::vector<std::string> npcIds;

    int monsterChancePercent = 100;
    std::vector<std::pair<int, std::string>> monsterPool;

    // NB: Nye felt legges bakerst, siden designated initializers må følge rekkefølgen her
    std::vector<Interactable> interactables;
    bool safeZone = false;
    std::string liquidSource = "";      //"kaffe" / "vann"
    std::string fillText = "";          //{item} byttes ut med gjenstandens navn
};

void restockVendingMachines(Room* room);

const std::vector<DoorBlueprint>& getFloor7Doors();
const std::vector<RoomBlueprint>& getFloor7Rooms();
const std::vector<DoorBlueprint>& getFloor6Doors();
const std::vector<RoomBlueprint>& getFloor6Rooms();
const std::vector<DoorBlueprint>& getFloor5Doors();
const std::vector<RoomBlueprint>& getFloor5Rooms();
const std::vector<DoorBlueprint>& getFloor4Doors();
const std::vector<RoomBlueprint>& getFloor4Rooms();
const std::vector<DoorBlueprint>& getFloor3Doors();
const std::vector<RoomBlueprint>& getFloor3Rooms();
const std::vector<DoorBlueprint>& getFloor2Doors();
const std::vector<RoomBlueprint>& getFloor2Rooms();
const std::vector<DoorBlueprint>& getFloor1Doors();
const std::vector<RoomBlueprint>& getFloor1Rooms();
const std::vector<DoorBlueprint>& getFloorU1Doors();
const std::vector<RoomBlueprint>& getFloorU1Rooms();
//const std::vector<DoorBlueprint>& getFloorU2Doors();
const std::vector<RoomBlueprint>& getFloorU2Rooms();
const std::vector<DoorBlueprint>& getFloorU3Doors();
const std::vector<RoomBlueprint>& getFloorU3Rooms();
const std::vector<DoorBlueprint>& getFloorU4Doors();
const std::vector<RoomBlueprint>& getFloorU4Rooms();