// Cmd_Items.cpp

#include "CommandHandler.h"
#include "CommandHandlers.h"
#include "Consumables.h"
#include "Spells.h"
#include "Utils.h"
#include <algorithm>
#include <iostream>
#include <iterator>
#include <string>

namespace {

static std::string getSlotName(int slot) {
    switch (slot) {
        case 1: return "Hode";
        case 2: return "Kropp";
        case 3: return "Armer";
        case 4: return "Ben";
        case 5: return "Skjold";
        default: return "Ukjent";
    }
}

} // namespace

bool isItemEquipped(const player& p, const std::shared_ptr<item>& it) {
    if (p.equippedWeapon == it) return true;
    for (const auto& [slot, armourPiece] : p.equippedArmour) {
        if (armourPiece == it) return true;
    }
    return false;
}

void handleCraft(const std::string &targetInput, std::vector<std::shared_ptr<item>> &inventory)
{
    if (targetInput.empty())
    {
        std::cout << "Hva vil du kombinere? (Bruk f.eks. 'kombiner inntørket vestlandslefse med gammel smultring')\n";
        return;
    }

    std::string input = toLowerNorwegian(targetInput);
    std::string itemA, itemB;

    //Legg inn støtte for skilleord som 'med', 'og' og '+'
    const std::vector<std::string> separators = {" med ", " og ", " + "};
    bool foundSep = false;

    for (const auto &sep : separators)
    {
        size_t pos = input.find(sep);
        if (pos != std::string::npos)
        {
            itemA = input.substr(0, pos);
            itemB = input.substr(pos + sep.length());
            foundSep = true;
            break;
        }
    }

    //Trim mellomrom
    auto trim = [](std::string &s) {
        size_t start = s.find_first_not_of(" \t");
        size_t end = s.find_last_not_of(" \t");
        s = (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
    };
    trim(itemA);
    trim(itemB);

    if (!foundSep || itemA.empty() || itemB.empty ())
    {
        std::cout << "Skriv hva du vil kombinere med formen: 'kombiner <ting 1> med <ting 2>'.\n";
        return;
    }

    //Hent begge gjenstandene fra inventory
    auto itA = std::find_if(inventory.begin(), inventory.end(), [&itemA](const std::shared_ptr<item> &i) {
        return toLowerNorwegian(i->name) == itemA;
    });
    auto itB = std::find_if(inventory.begin(), inventory.end(), [&itemB](const std::shared_ptr<item> &i) {
        return toLowerNorwegian(i->name) == itemB;
    });

    if (itA == inventory.end())
    {
        std::cout << "Du har ikke '" << itemA << "' i sekken.\n";
        return;
    }
    if (itB == inventory.end())
    {
        std::cout << "Du har ikke '" << itemB << "' i sekken.\n";
        return;
    }
    if (itA == itB)
    {
        std::cout << "Du kan ikke kombinere en gjenstand med seg selv.\n";
        return;
    }

    //Special - fyll kaffekoppen med kald filterkaffe
    if ((itemA == "kaffekopp" && itemB == "kald filterkaffe") || (itemA == "kald filterkaffe" && itemB == "kaffekopp"))
    {
        auto cupIt = (itemA == "kaffekopp") ? itA : itB;
        auto coffeeIt = (itemA == "kald filterkaffe") ? itA : itB;
        if ((*cupIt)->isFilled)
        {
            std::cout << "Kaffekoppen er allerede full!\n";
            return;
        }

        fillContainer(**cupIt, "kaffe");
        inventory.erase(coffeeIt);

        std::cout << "Du heller den kalde filterkaffen oppi kaffekoppen. Væsken ryker svakt – nå gjør koppen ekstra syreskade!\n";
        return;
    }
            // Special - fyll kaffekoppen med dobbel espresso
    if ((itemA == "kaffekopp" && itemB == "dobbel espresso") || (itemA == "dobbel espresso" && itemB == "kaffekopp"))
    {
        auto cupIt = (itemA == "kaffekopp") ? itA : itB;
        auto espressoIt = (itemA == "dobbel espresso") ? itA : itB;

        if ((*cupIt)->isFilled)
        {
            std::cout << "Kaffekoppen er allerede fylt med " << (*cupIt)->contents << "! Du må drikke eller tømme den først.\n";
            return;
        }

        fillContainer(**cupIt, "dobbel espresso");
        inventory.erase(espressoIt);

        if ((*cupIt)->isExplosiveCup)
        {
            std::cout << "Du heller den doble espressoen ned i trykkbeholder-koppen og skrur igjen lokket...\n";
            std::cout << "*KLIKK-PSSSSHT!* Koppen begynner å dure illevarslende i hånden din! Den er nå ladet og ekstremt eksplosiv ved kast!\n";
        }
        else
        {
            std::cout << "Du heller den doble espressoen oppi kaffekoppen. Væsken damper intenst!\n";
        }
        return;
    }



    //Sjekk i oppskriftsdatabasen (recipeDatabase)
    const Recipe *recipe = findRecipe((*itA)->name, (*itB)->name);
    if (!recipe)
    {
        std::cout << "Du prøver å sette sammen " << (*itA)->name << " og " << (*itB)->name << ", men det gir ingen mening. Dette er ikke Minecraft!\n";
        return;
    }

    //Fjerner ingrediensene når de er brukt
    size_t indexA = std::distance(inventory.begin(), itA);
    size_t indexB = std::distance(inventory.begin(), itB);

    if (indexA > indexB)
    {
        inventory.erase(inventory.begin() + indexA);
        inventory.erase(inventory.begin() + indexB);
    }
    else
    {
        inventory.erase(inventory.begin() + indexB);
        inventory.erase(inventory.begin() + indexA);
    }

    //Legg til det ferdige resultatet
    item crafted = getItem(recipe->resultItem);
    inventory.push_back(std::make_shared<item>(crafted));

    //std::cout << "\n" << recipe->craftText << "\n";
    std::cout << "\n"; printWrapped(recipe->craftText);
    std::cout << "[Legt til i sekken: " << crafted.name << "]\n";
}

void handleTake(const std::string &itemName, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory)
{
    std::string cleanInput = toLowerNorwegian(itemName);
    auto it = std::find_if(currentRoom->items.begin(), currentRoom->items.end(), [&cleanInput](const item &i)
                           { return toLowerNorwegian(i.name) == cleanInput; });
    if (it != currentRoom->items.end())
    {
        inventory.push_back(std::make_shared<item>(*it));
        if (toLowerNorwegian(it->name) == "kaffekopp" &&
            (it->bonusHeal > 0 || it->bonusMana > 0 || it->damageDiceSides > 2 || it->isExplosiveCup)) {
            std::cout << "[SJELDEN KOPP] Denne kaffekoppen virker å være av uvanlig god kvalitet! Skriv 'inspiser kaffekopp' for detaljer.\n";
        }

        
        std::cout << "Du plukket opp: " << it->name << "\n";
        currentRoom->items.erase(it);
        return;
    }
    for (const auto &[key, desc] : currentRoom->scenery)
    {
        if (key.find(cleanInput) != std::string::npos)
        {
            std::cout << "Du kan ikke ta med deg " << key << " i sekken!\n";
            return;
        }
    }
    std::cout << "Den gjenstanden finnes ikke her.\n";
}

void handleUse(const std::string &itemName, player &p, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory)
{
    std::string cleanInput = toLowerNorwegian(itemName);
    auto it = std::find_if(inventory.begin(), inventory.end(), [&cleanInput](const std::shared_ptr<item> &i)
                           { return toLowerNorwegian(i->name) == cleanInput; });
    if (it == inventory.end())
    {
        std::cout << "Du har ingen '" << itemName << "' i sekken.\n";
        return;
    }
    std::shared_ptr<item>selectedItem = *it;
    std::string lowerName = toLowerNorwegian(selectedItem->name);
    std::string lowerType = toLowerNorwegian(selectedItem->type);
    if (lowerType == "weapon" || lowerType == "våpen")
    {
        p.equippedWeapon = selectedItem;
        std::cout << "Du utstyrte deg med: " << selectedItem->name << "!\n";
    }
    else if (lowerType == "armour" || lowerType == "armor" || lowerType == "rustning" || lowerType == "shield" || lowerType == "skjold")
    {
        int slot = selectedItem->equipSlot;
        if (slot < 1 || slot > 5) {
            std::cout << selectedItem->name << " mangler en gyldig equipSlot (1-5).\n";
            return;
        }

        //Hvis det allerede er noe i denne sloten, bytt ut
        if (p.equippedArmour.count(slot) && p.equippedArmour[slot] != nullptr) {
            std::cout << "Du tok av deg " << p.equippedArmour[slot]->name << " (" << getSlotName(slot) << ").\n";
        }

        p.equippedArmour[slot] = selectedItem;
        std::cout << "Du tok på deg " << selectedItem->name << " [" << getSlotName(slot) << "] (+" << selectedItem->acBonus << " AC). Total AC er nå " << p.getTotalAC() << ".\n";
    }
    else if (lowerType == "consumable" || lowerType == "potion")
    {
        useConsumable(p, *selectedItem);
        inventory.erase(it);
    }
    else if (lowerType == "spellpage") {
        readSpellPage(p, inventory, selectedItem->name);
    }
    else
    {
        std::cout << "Du vet ikke helt hvordan du skal bruke " << selectedItem->name << " her.\n";
    }
}

void handleFill(const std::string &targetName, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory)
{
    if (targetName.empty())
    {
        std::cout << "Hva vil du fylle?\n";
        return;
    }
    std::string cleanTarget = toLowerNorwegian(targetName);
    auto it = std::find_if(inventory.begin(), inventory.end(), [&cleanTarget](const std::shared_ptr<item> &i)
                           { return toLowerNorwegian(i->name) == cleanTarget; });
    if (it == inventory.end())
    {
        std::cout << "Du har ingen '" << targetName << "' i sekken.\n";
        return;
    }
    std::shared_ptr<item>container = *it;
    if (!container->isContainer)
    {
        std::cout << "Du kan ikke fylle " << container->name << ".\n";
        return;
    }
    if (container->isFilled)
    {
        std::cout << container->name << " er allerede full!\n";
        return;
    }
    if (currentRoom->liquidSource.empty())
    {
        std::cout << "Det er ingenting å fylle " << container->name << " med her.\n";
        return;
    }
    fillContainer(*container, currentRoom->liquidSource);

    std::string msg = currentRoom->fillText.empty() ? "Du fyller {item}." : currentRoom->fillText;
    const size_t tokenPos = msg.find("{item}");
    if (tokenPos != std::string::npos) msg.replace(tokenPos, 6, container->name);
    std::cout << msg << "\n";
}
