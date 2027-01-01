#pragma once
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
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

    std::string requiresFlag = "";  //Vises kun dersom spilleren har dette flagget
    std::string forbidsFlag = "";   //Vises kun dersom spilleren IKKE har dette flagget

    std::vector<std::string> setsFlags = {};
    bool triggersRespec = false;
};

struct dialogueNode {
    std::string npcText;
    std::vector<dialogueOption> options;
};

struct NPC {
    std::string id;     // OK. Begynner å preppe med sikte på Steam
    std::string name;
    std::vector<std::string> aliases;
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
    bool isVoiceOnly = false;
};

// Genererer NPCer her, definerer dem i NPC.cpp
std::unique_ptr<NPC> createFirewallGuru();
std::unique_ptr<NPC> createHrRep();          //Medarbeidersamtale som fungerer som en respec?
std::unique_ptr<NPC> createSlitenSenior();
std::unique_ptr<NPC> createLockedInSecopsVoice();
std::unique_ptr<NPC> createFreedSecops();
std::unique_ptr<NPC> createOldWiseVeteran();
std::unique_ptr<NPC> createPraktikant();
std::unique_ptr<NPC> createMailroomClerk();
std::unique_ptr<NPC> createCanteenCoffeeGuy();
std::unique_ptr<NPC> createSynergyLeader();
std::unique_ptr<NPC> createNightGuard();
std::unique_ptr<NPC> createExhaustedSre();
std::unique_ptr<NPC> createStandupTrond();
std::unique_ptr<NPC> createShadowItAdmin();
std::unique_ptr<NPC> createHrAppraisalRep();
std::unique_ptr<NPC> createOdd();
std::unique_ptr<NPC> createDesperateController();
std::unique_ptr<NPC> createShakenController();
std::unique_ptr<NPC> createExecutiveAssistant();
std::unique_ptr<NPC> createBoardChairman();
std::unique_ptr<NPC> createMindfulnessInstructor();
std::unique_ptr<NPC> createPerFromOps();
std::unique_ptr<NPC> createAiEvangelist();
std::unique_ptr<NPC> createBikeshedDevelopers();

std::unique_ptr<NPC> createNpcById(const std::string& id);
