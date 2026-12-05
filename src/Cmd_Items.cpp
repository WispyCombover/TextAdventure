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
    std::cout << "[Lagt til i sekken: " << crafted.name << "]\n";
}

void handleTake(const std::string &itemName, Room *currentRoom, std::vector<std::shared_ptr<item>> &inventory)
{
    std::string cleanInput = toLowerNorwegian(itemName);

    // 1. Sjekk kaffekopp-begrensning først
    if (cleanInput.find("kaffekopp") != std::string::npos) {
        bool hasCup = std::any_of(inventory.begin(), inventory.end(), [](const auto& it) {
            return toLowerNorwegian(it->name).find("kaffekopp") != std::string::npos;
        });
        if (hasCup) {
            std::cout << "[MIMIR]: 'HMS-reglementet tillater maks én kaffekopp per ansatt.'\n";
            return;
        }
    }

    // 2. Finn alle gjenstander i rommet som matcher (eksakt eller delvis, f.eks. "side" -> "Løs side: ...")
    std::vector<size_t> matchingIndices;
    for (size_t i = 0; i < currentRoom->items.size(); ++i) {
        std::string lowerItem = toLowerNorwegian(currentRoom->items[i].name);
        if (lowerItem == cleanInput || lowerItem.find(cleanInput) != std::string::npos) {
            matchingIndices.push_back(i);
        }
    }

    // Hjelpefunksjon for å plukke opp én gjenstand via indeks
    auto pickUpIndex = [&](size_t idx) {
        item picked = currentRoom->items[idx];
        inventory.push_back(std::make_shared<item>(picked));

        if (toLowerNorwegian(picked.name) == "kaffekopp" &&
            (picked.bonusHeal > 0 || picked.bonusMana > 0 || picked.damageDiceSides > 2 || picked.isExplosiveCup)) {
            std::cout << "[SJELDEN KOPP] Denne kaffekoppen virker å være av uvanlig god kvalitet! Skriv 'inspiser kaffekopp' for detaljer.\n";
        }
        std::cout << "Du plukket opp: " << picked.name << "\n";
    };

    // 3. Ett treff -> plukk opp direkte
    if (matchingIndices.size() == 1) {
        size_t idx = matchingIndices[0];
        pickUpIndex(idx);
        currentRoom->items.erase(currentRoom->items.begin() + idx);
        return;
    }

    // 4. Flere treff -> vis valgmeny
    if (matchingIndices.size() > 1) {
        std::cout << "Det ligger flere gjenstander som matcher '" << itemName << "' her. Hvilken vil du plukke opp?\n";
        for (size_t i = 0; i < matchingIndices.size(); ++i) {
            std::cout << "  [" << (i + 1) << "] " << currentRoom->items[matchingIndices[i]].name << "\n";
        }
        std::cout << "  [A] Alle (" << matchingIndices.size() << " stk)\n";
        std::cout << "  [0] Avbryt\n> ";

        std::string choice;
        std::getline(std::cin, choice);
        choice = toLowerNorwegian(choice);

        if (choice == "a" || choice == "alle") {
            // Plukk opp og slett bakfra slik at indeksene ikke forskyves
            for (auto it = matchingIndices.rbegin(); it != matchingIndices.rend(); ++it) {
                pickUpIndex(*it);
                currentRoom->items.erase(currentRoom->items.begin() + *it);
            }
            return;
        }

        try {
            int num = std::stoi(choice);
            if (num == 0) {
                std::cout << "Du lar dem ligge.\n";
                return;
            }
            if (num >= 1 && static_cast<size_t>(num) <= matchingIndices.size()) {
                size_t idx = matchingIndices[num - 1];
                pickUpIndex(idx);
                currentRoom->items.erase(currentRoom->items.begin() + idx);
                return;
            }
        } catch (...) {
            // Faller gjennom til ugyldig valg
        }

        std::cout << "Ugyldig valg.\n";
        return;
    }

    // 5. Sjekk scenery hvis ingen gjenstander matchet
    for (const auto &[key, desc] : currentRoom->scenery) {
        if (key.find(cleanInput) != std::string::npos) {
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
    else if (lowerType == "book") { handleRead(selectedItem->name, p, inventory); }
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

void handleRead(const std::string& itemName, player& p, std::vector<std::shared_ptr<item>>& inventory)
{
    std::string cleanInput = toLowerNorwegian(itemName);
    auto it = std::find_if(inventory.begin(), inventory.end(), [&cleanInput](const std::shared_ptr<item>& i) {
        return toLowerNorwegian(i->name) == cleanInput;
    });

    if (it == inventory.end()) {
        std::cout << "Du har ingen '" << itemName << "' i sekken.\n";
        return;
    }

    // Håndter vanlig lore-bok
    if (toLowerNorwegian((*it)->name) == "synergiens manifest") {
        ui::printSectionHeader("SYNERGIENS MANIFEST (v4.2_FINAL_STYREBEHANDLET)");
        std::cout << ui::GRAY << "Innbundet i resirkulert kork og lukter svakt av tørrtusj, røkelse og utgått eplejuice.\n\n" << ui::RESET;

        printWrapped("Kapittel I: Den Store Avkoblingen\n"
                     "I begynnelsen var Verdikjeden, og Verdikjeden var hos McKinsley & Co. I tre kvartaler vandret de utvalgte blant oss for å høste lavthengende frukter og bryte ned siloer. Men de uinnvidde nede i 1. etasje klamret seg til sin råtne «kode» og nektet å omfavne endringsreisen. Da slo Deadlinemonsteret™ ned som en rettferdig dom over vår manglende smidighet. Nettet falt, Outlook-kalenderen gikk i svart, og vi ble avskåret fra Skyen. Uten tall å mate inn i Excel-arkene, så vi endelig Lyset: Tallene var bare en krykke. Det er prosessen som er målet.");
        std::cout << "\n";
        printWrapped("Kapittel II: De Tre Dogmer\n"
                     "1. Det finnes ingen problemer, bare læringsmuligheter og uutnyttede synergieffekter. (Hvis serveren brenner, er det en gyllen sjanse til å tenke nytt rundt varmeutvikling.)\n"
                     "2. Hvis det ikke kan måles i en KPI, eksisterer det ikke. (Følelser, søvn og fungerende programvare gir null utslag i kvartalsrapporten, og er derfor vrangforestillinger.)\n"
                     "3. Vi må ta dette offline. (Den som stiller kritiske spørsmål om «faktisk leveranse», skal forvises ned til skyggenes dal i U2 – Papirarkivet, der ingen har kalendertilgang.)");
        std::cout << "\n";
        printWrapped("Kapittel III: Profetien om Den Endelige Pivoteringen\n"
                     "Når sirkelen er sluttet og alle ansatte er organisert i kryssfunksjonelle team uten mandat, skal Erke-Fasilitatoren – han som så sannheten etter seks timer i et retrospektiv uten pause – løfte sin røde laserpeker mot Flipoveren. Da skal all kode slettes i en hellig rm -rf /, og erstattes av én enkelt, selvbærende PowerPoint-presentasjon uten tekst. Først da vil Styrelederen i Skyen åpne dørene til 3. etasje og ønske oss velkommen til den evige, uforpliktende idémyldringen.\n\n"
                     "Namaste & best regards,\nSirkelen");
        std::cout << "\n";

        if (!p.hasFlag("read_synergy_manifest")) {
            p.setFlag("read_synergy_manifest");
            p.playerHP = std::max(1, p.playerHP - 3);
            std::cout << ui::RED << "[HODEPINE] Hjernen din prøver å kompilere tre kapitler med ren konsulentsvada. Du tar 3 psychic-skade! (HP: "
                      << p.playerHP << "/" << p.playerMaxHP << ")" << ui::RESET << "\n";
            std::cout << ui::CYAN << "[INNSIKT] Du forstår nå Sirkelens indre logikk. (+15 XP)" << ui::RESET << "\n";
            p.gainXp(15);
        } else {
            std::cout << ui::GRAY << "(Du har allerede lest manifestet, og hjernen din nekter å utsette seg for det én gang til.)\n" << ui::RESET;
        }
        return;
    }

    // Ellers: sjekk om det er en trylleformel-side
    readSpellPage(p, inventory, itemName);
}

