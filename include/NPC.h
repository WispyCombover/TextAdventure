#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Item.h"
#include "Player.h"

struct dialogueOption {
    std::string playerText;         //Dialogalternativ for spiller
    int nextNodeIndex;              //Neste node på dialogtreet
    bool opensShop = false;         //Sett til true for åpne butikkmenyen
    std::string giveItemName = "";  //Navn på item som skal gis
    bool itemGiven = false;         //Man skal kun få belønningen én gang!

    std::string requiresItem = "";  //Vises kun dersom man har gjenstanden
    std::string takesItem = "";     //Fjernes når den blir gitt til NPC
    int requiresState = -1;         // -1 = alltid synlig, ellers må npc.questState == verdien
    int setsState = -1;             // -1 = ingen endring
    int xpReward = 0;
    std::string spawnMonsterName = "";
    int spawnMonsterLevel = 0;
    bool removesNpc = false;

    bool requiresVest = false;
    bool forbidsVest = false;
};

struct dialogueNode {
    std::string npcText;
    std::vector<dialogueOption> options;
};

struct NPC {
    std::string name;
    std::string description;
    
    //Dialogtre
    std::vector<dialogueNode> dialogueTree;
    int currentNodeIndex = 0;
    
    //Merchant egenskaper
    bool isMerchant = false;
    std::vector<item> shopInventory;

    int questState = 0;                 //0 = ikke startet, 1 = pågår, 2 = fullført
    std::vector<int> startNodeForState = {0}; //hvilken node samtale åpner i, per queststate
    std::string vestReaction = "";
};

// Genererer NPCer her, definerer dem i NPC.cpp
std::unique_ptr<NPC> createFirewallGuru(const player& p);
std::unique_ptr<NPC> createHRRep(const player& p);          //Medarbeidersamtale som fungerer som en respec?
std::unique_ptr<NPC> createSlitenSenior(const player& p);
std::unique_ptr<NPC> createLockedInSecopsVoice(const player& p);
std::unique_ptr<NPC> createFreedSecops(const player& p);
std::unique_ptr<NPC> createOldWiseVeteran(const player& p);
std::unique_ptr<NPC> createPraktikant(const player& p);
std::unique_ptr<NPC> createMailroomClerk(const player& p);
std::unique_ptr<NPC> createCanteenCoffeeGuy(const player& p);
std::unique_ptr<NPC> createSynergyLeader(const player& p);
std::unique_ptr<NPC> createNightGuard(const player& p);
std::unique_ptr<NPC> createExhaustedSre(const player& p);
std::unique_ptr<NPC> createStandupTrond(const player& p);