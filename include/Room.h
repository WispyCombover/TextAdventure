#pragma once
#include <string>
#include <map>
#include <vector>
#include <memory>
#include <initializer_list>
#include "Item.h"
#include "Monster.h"
#include "NPC.h"
#include "Interactable.h"

class Room {
public:
    struct Door {
        std::string id;
        bool isOpen = false;
        bool isLocked = false;
        std::string keyName = "";
    };

    struct Exit {
        Room* destination = nullptr;
        std::shared_ptr<Door> door;
        std::string description = "";
        bool hidden = false;
    };

    struct Hazard {
        std::string name;
        int damageDiceCount = 1;
        int damageDiceSides = 4;
        std::string damageType = "Piercing";
        int charges = 3;
    };
    
    std::string id;             //Stabil id fra RoomBlueprint. Brukes av lagring og logikk i stedet for visningsnavnet
    std::string name;
    std::string description;
    std::map<std::string, Exit> exits;  //Peker til tilstøtende rom
    std::vector<item> items;
    std::vector<Hazard> hazards;
    std::unique_ptr<monster> occupant;  //nullptr for rom der det ikke er monstre
    std::vector<std::unique_ptr<NPC>> npcs;
    std::map<std::string, std::string> scenery;
    std::map<std::string, std::string> hiddenItems;  //key = scenery-navn (feks 'sofa'), value = item-navn (feks "inntørket vestlandslefse")
    int discoveryXP = 5;        //Standard XP for å oppdage et rom
    bool visited = false;       //Settes til true ved første besøk
    bool safeZone = false;      //Trygg hvilesone (ingen avbrytelser, ingen cooldown)
    std::string liquidSource = "";  //"kaffe", "vann" eller tom. Kan fylle beholdere her
    std::string fillText = "";      //Melding ved fylling. {item} byttes ut med gjenstandens navn
    std::vector<Interactable> interactables;

    Room(std::string n, std::string d);

    void addExit(const std::string& direction, Room* neighbor);
    void addExit(std::initializer_list<std::string> directions, Room* neighbor);
    void addHazard(const std::string& hazardName, int diceCount, int diceSides, const std::string& dmgType, int charges);
    void updateRoomAfterBossDefeat(Room* room);
};