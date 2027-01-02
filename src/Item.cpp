#include "Item.h"
#include "Utils.h"
#include "Localization.h"
#include <iostream>

namespace {

    struct CoffeeCupVariant {
        int weight;
        std::string description;
        int bonusHeal = 0;
        int bonusMana = 0;
        int extraDamageDiceSides = 0;       //Valgfri ekstra skade ved kast
        int valueOverride = 0;              //Valgfri høyere salgsverdi i kB
        bool isExplosiveCup = false;
    };

    void applyRandomCoffeeCupVariant(item& cup) {
        static const std::vector<CoffeeCupVariant> variants = {
            // --- VANLIGE (75 % sjanse totalt) ---
            { 15, "En mye brukt kaffekopp som noen har glemt igjen. Innsiden er misfarget av gammel kaffe. På utsiden står teksten 'There are 10 types of people in the world. Those who can read binary, and those who cannot.'" },
            { 14, "En hvit porselenskopp med et lite skår i kanten. På siden står det med falmet skrift: 'World's Okayest Developer'." },
            { 13, "En reklamekopp fra en IT-konferanse i 2017. Den har en permanent brun ring i bunnen som har overlevd hundre runder i oppvaskmaskinen." },
            { 12, "En svart kopp med teksten 'I turn coffee into spaghetti code'. Hanken føles mistenkelig løs." },
            { 11, "En velbrukt kopp med en tegning av en gummiand og teksten 'Talk to the duck'. Det lukter svakt av gammel filterkaffe." },
            { 10, "En slitt krus-klassiker med teksten '/* TODO: Fyll på mer koffein */'. Den har sett flere sene kvelder enn de fleste seniorutviklerne." },

            // --- UVANLIGE (19 % sjanse totalt) ---
            { 7,  "En ekstra stor porselenskopp merket 'SENIOR DEVELOPER – DO NOT INTERRUPT'. Den holder på varmen overraskende godt. (+2 HP ved kaffe)", 2, 0, 3, 750 },
            { 6,  "En kopp med et utvisket diagram av en binærtre-struktur. Hver slurk føles som en liten kodegjennomgang. (+2 Mana ved kaffe)", 0, 2, 3, 750 },
            { 6,  "En tykkvegget kantinekopp fra 90-tallet. Den er så tung at den gjør ekstra vondt å kaste på fiender. (1d4 bludgeoning)", 0, 0, 4, 900 },

            // --- SJELDNE / ULTRASJELDNE (7 % sjanse totalt) ---
            { 3,  "En matt svart termokopp med graveringen 'ROOT ACCESS'. Kaffen i denne føles som ren systemadministrasjon. (+4 HP, +2 Mana ved kaffe)", 4, 2, 6, 1500 },
            { 2,  "En mystisk kopp som skifter farge når den blir varm og avslører en hemmelig regex-formel. (+5 Mana ved kaffe)", 0, 5, 6, 2000 },
            { 1,  "LEGENDARISK: 'Den Gyldne Kaffekoppen fra 1999'. Den har aldri blitt vasket, og det sies at den inneholder ur-koffeinet som kompilerte den første kjernen. (+6 HP, +4 Mana ved kaffe)", 6, 4, 8, 5000 },
            { 1,  "MYTISK: En blytung, varmebestandig keramikkopp merket med et radioaktivt kaffesymbol og teksten 'TRYKKBEHOLDER – KUN FOR GODKJENT DRIFTSPERSONELL'. Den vibrerer svakt når den kommer i nærheten av konsentrert koffein.", 0, 0, 8, 10000, true }
        };

        int totalWeight = 0;
        for (const auto& v : variants) {
            totalWeight += v.weight;
        }

        int roll = rollRange(1, totalWeight);
        int cumulative = 0;

        for (size_t i = 0; i < variants.size(); ++i) {
            const auto& v = variants[i];
            cumulative += v.weight;
            if (roll <= cumulative) {
                std::string locDesc = Loc::str("ui.coffee_variants.v" + std::to_string(i), v.description);
                cup.description = locDesc;
                cup.emptyDescription = locDesc;
                cup.bonusHeal = v.bonusHeal;
                cup.bonusMana = v.bonusMana;
                cup.isExplosiveCup = v.isExplosiveCup;
                if (v.extraDamageDiceSides > 0) {
                    cup.damageDiceSides = v.extraDamageDiceSides;
                }
                if (v.valueOverride > 0) {
                    cup.value = v.valueOverride;
                }
                return;
            }
        }
    }

        const std::vector<Recipe> recipeDatabase = {
        // ====== FELTARBEID & MACGYVER ======
        {
            .ingredient1 = "løs stålfjær",
            .ingredient2 = "gammel cat5-kabel",
            .resultItem = "piskende patchkabel mk.ii",
            .craftText = "Du tvinner stålfjæren rundt nettverkskabelen for ekstra piskesnert. Det knitrer av statisk elektrisitet!",
            .category = "Feltarbeid & MacGyver",
            .hint = "Gi en gammel nettverkskabel litt ekstra sprett fra en slitt lenestol."
        },
        {
            .ingredient1 = "inntørket vestlandslefse",
            .ingredient2 = "gammel smultring",
            .resultItem = "kastbar kanel-murstein",
            .craftText = "Du presser den steinharde lefsen og den fossilerte smultringen sammen. Resultatet har samme egenvekt som en murstein.",
            .category = "Feltarbeid & MacGyver",
            .hint = "To utgåtte bakevarer som sammen oppnår kritisk masse."
        },
        {
            .ingredient1 = "gaffateip",
            .ingredient2 = "hvitbok fra eu",
            .resultItem = "laminert gdpr-skjold",
            .craftText = "Du surrer tre lag med sølvgrå gaffateip rundt den blytunge lovsamlingen og lager et håndtak på baksiden. Byråkratiet beskytter deg!",
            .category = "Feltarbeid & MacGyver",
            .hint = "Forsterk tungt europeisk byråkrati med sølvgrå industriteip."
        },
        {
            .ingredient1 = "knekt kosteskaft",
            .ingredient2 = "liten gummiand",
            .resultItem = "debug-septeret",
            .craftText = "Du kiler gummianden fast på toppen av skaftet. Den stirrer dømmende utover rommet – klar til å slå feil ut av koden!",
            .category = "Feltarbeid & MacGyver",
            .hint = "Gi sjefsarkitektens lille slektning en verdig stav å sitte på."
        },
        {
            .ingredient1 = "bobleplast",
            .ingredient2 = "utslitt eventhettegenser",
            .resultItem = "bobleplast-forsterket hettegenser",
            .craftText = "Du teiper lag på lag med bobleplast på innsiden av hettegenseren. Du ser ut som en Michelin-mann, men det demper slagene overraskende godt!",
            .category = "Feltarbeid & MacGyver",
            .hint = "Polstre en slitt konferansegenser med emballasje."
        },
        {
            .ingredient1 = "støydempende headsett",
            .ingredient2 = "ørepropper i skum",
            .resultItem = "lydtett hodevern mk.ii",
            .craftText = "Du stapper skumproppene dypt inn i ørene og klemmer det støydempende headsettet utenpå. Du hører ikke engang dine egne tanker lenger.",
            .category = "Feltarbeid & MacGyver",
            .hint = "Dobbel akustisk isolasjon mot scrum-masters."
        },
        {
            .ingredient1 = "bobleplast",
            .ingredient2 = "arkivperm",
            .resultItem = "smeltet vaffel-skjold",
            .craftText = "Du legger bobleplast og en tung arkivperm i det glovarme industrivaffeljernet og presser lokket ned. *SSSSSS!* Resultatet er et rutete, skuddsikkert skjold av smeltet polymer!",
            .category = "Feltarbeid & MacGyver",
            .requiredScenery = "vaffeljern",
            .stationName = "Industrivaffeljernet (Kantinekjøkkenet)",
            .hint = "Smelt sammen plast og papp i et varmt kjøkkenapparat i 2. etasje."
        },

        // ====== KOFFEIN & KJEMI ======
        {
            .ingredient1 = "rød monster",
            .ingredient2 = "hvit monster",
            .resultItem = "overklokket monster-brygg",
            .craftText = "Du heller den røde og den hvite Monsteren sammen i én boks. Blandingen bruser illevarslende som en overbelastet kjøleribbe.",
            .category = "Koffein & Kjemi",
            .hint = "Bland to ulike varianter av utviklernes favorittdrivstoff."
        },
        {
            .ingredient1 = "isopropanol-rens",
            .ingredient2 = "post-it-blokk",
            .resultItem = "molotov-dokumentasjon",
            .craftText = "Du dynker de neongule post-it-lappene i rensevæske og stapper dem ned i flasken. Endelig gjør dokumentasjonen nytte for seg!",
            .category = "Koffein & Kjemi",
            .hint = "Gjør agil prosjektstyring brennbar."
        },
        {
            .ingredient1 = "kaffegrut fra bunnen",
            .ingredient2 = "dobbel espresso",
            .resultItem = "svart hull-brygg",
            .craftText = "Du rører den tjæreaktige gruten ut i espressoen. Væsken er så tett at den bøyer lyset i rommet!",
            .category = "Koffein & Kjemi",
            .hint = "Konsentrer koffeinet til densiteten overstiger en nøytronstjerne."
        },
        {
            .ingredient1 = "kaffegrut fra bunnen",
            .ingredient2 = "boks med trykkluft",
            .resultItem = "termisk kaffegrut-bombe",
            .craftText = "Du teiper en beholder med tjæreaktig kaffegrut fast til en opp-ned-vendt boks med trykkluft. Klar til å fryse og etse alt innen rekkevidde!",
            .category = "Koffein & Kjemi",
            .hint = "Kombiner etsende kaffegrut med komprimert kulde."
        },
        {
            .ingredient1 = "grønn monster",
            .ingredient2 = "iskaffe",
            .resultItem = "radioaktivt kontorbrygg",
            .craftText = "Du kjører en boks Grønn Monster og lunken iskaffe gjennom steamdysen på kaffemaskinen. Væsken skummer neongrønt og lukter overtid.",
            .category = "Koffein & Kjemi",
            .requiredScenery = "kaffemaskin",
            .stationName = "Kaffemaskinen",
            .hint = "Damp sammen energidrikk og melkekaffe ved en kaffemaskin."
        },
        {
            .ingredient1 = "lilla monster (ultra violet)",
            .ingredient2 = "monster nitro (super dry)",
            .resultItem = "koffein-singularitet (ultra nitro)",
            .craftText = "Du heller den lilla Ultra Violet-boksen sammen med nitrogenladet Monster Nitro. Blandingen gnistrer lilla og neongrønt som en mini-reaktor!",
            .category = "Koffein & Kjemi",
            .hint = "Kombiner den lilla mana-Monsteren med nitrogengass for maksimal hjernekraft."
        },


        // ====== HJEMMELODDET ELEKTRONIKK ======
        {
            .ingredient1 = "defekt strømforsyning",
            .ingredient2 = "usb-minnepinne merket 'ikke rør'",
            .resultItem = "overklokket usb-killer",
            .craftText = "Du lodder ledningene fra strømforsyningen rett inn på USB-pinnen med ren viljestyrke. Den lukter svidd ozon!",
            .category = "Hjemmeloddet Elektronikk",
            .hint = "Gi en farlig minnepinne altfor mye strøm."
        },
        {
            .ingredient1 = "piskende patchkabel mk.ii",
            .ingredient2 = "blålysbriller",
            .resultItem = "gullbelagt rgb usb-c kabel",
            .craftText = "Du kombinerer stålfjær-pisken med optikken fra blålysbrillene til en flettet gamer-kabel i 24-karats gull. Den har null praktisk funksjon for dataoverføring, men den lyser i 16,8 millioner blendende farger og gir +30 % FPS (Fysisk Piskeskade)!",
            .category = "Hjemmeloddet Elektronikk",
            .hint = "Oppgrader pisken din med optikk for ekte gamer-belysning."
        },
        {
            .ingredient1 = "mekanisk tastatur",
            .ingredient2 = "gullbelagt rgb usb-c kabel",
            .resultItem = "selvlysende tastatur-flail",
            .craftText = "Du fester det blytunge mekaniske tastaturet i enden av den gullbelagte RGB-kabelen. Det lyser i regnbuens farger og svinger som en middelaldersk stridskølle!",
            .category = "Hjemmeloddet Elektronikk",
            .hint = "Fest et tungt tastatur til en solid gamer-kabel."
        },
        {
            .ingredient1 = "anti-statisk armlenke",
            .ingredient2 = "kabelstrips",
            .resultItem = "loddet faraday-armbånd",
            .craftText = "Ved hjelp av verktøyet ved skrivebordet og en håndfull kabelstrips bygger du om armlenken til et komplett Faraday-bur rundt underarmen.",
            .category = "Hjemmeloddet Elektronikk",
            .requiredScenery = "skrivebord",
            .stationName = "Din arbeidsstasjon (skrivebord)",
            .hint = "Forsterk jordingsarmbåndet med strips ved din egen arbeidsstasjon."
        }
    };


    // ITEMS ITEMS ITEMS ITEMS ITEMS ITEMS ITEMS ITEMS ITEMS ITEMS ITEMS

    const std::vector<item> itemDatabase = {
        // ====== VÅPEN ======
        {
            .id = "item_coffee_mug",
            .name = "kaffekopp",
            .description = "En mye brukt kaffekopp som noen har glemt igjen. Innsiden er misfarget av gammel kaffe. På utsiden står teksten 'There are 10 types of people in the world. Those who can read binary, and those who cannot.'",
            .value = 200,
            .currency = "kB",
            .type = "weapon",
            .damageDiceSides = 2,
            .damageDiceCount = 1,
            .damageType = "Bludgeoning",
            .extraDiceSides = 4,
            .extraDiceCount = 1,
            .extraDamageType = "acid",
            .isFilled = false,
            .throwable = true,
            .isContainer = true,
            .throwFilledText = "PLASK! Koppen var full av glovarm kontorkaffe!",
            .throwEmptyText = "Koppen var tom og treffer med et tørt 'KLONK'!",
            .throwAcReduction = 2,
            .throwAcReductionText = "Gulvet blir såpeglatt av kaffesølet!",
            .destroyOnThrow = true,
            .hazardName = "caltrops",
            .hazardDiceCount = 1,
            .hazardDiceSides = 4,
            .hazardDamageType = "piercing",
            .hazardCharges = 3,
            .breakChancePercent = 80,
            .spawnsHazardOnThrow = true,
        },
        {
            .id = "item_pen",
            .name = "penn",
            .description = "En vanlig BIC-penn som har tørket inn. Improvisert stikkvåpen (1d4 skade).",
            .value = 1,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 4,
            .damageDiceCount = 1,
            .damageType = "Piercing",
            .throwable = false
        },
        {
            .id = "item_mech_keyboard",
            .name = "mekanisk tastatur",
            .description = "Et blytungt tastatur med Cherry MX Blue-brytere. Skaden er både fysisk og psykisk.",
            .value = 3,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,
            .damageDiceCount = 1,
            .damageType = "Bludgeoning",
            .extraDiceSides = 4,
            .extraDiceCount = 1,
            .extraDamageType = "sonic"
        },
        {
            .id = "item_old_cat5_cable",
            .name = "gammel cat5-kabel",
            .description = "En 5 meter lang nettverkskabel med knekt klips. Gjør 1d6 slashing-skade og gir +2 mot utdaterte rutere. Weapon (whip).",
            .value = 2,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,
            .damageDiceCount = 1,
            .damageType = "Slashing",
            .extraDiceSides = 0,
            .extraDiceCount = 0,
            .extraDamageType = ""
        },
        {
            .id = "item_whipping_patch_cable_mk2",
            .name = "piskende patchkabel mk.ii",
            .description = "En gammel Cat5-kabel viklet rundt en stålfjær for ekstra snert. Gir en ubehagelig statisk utladning ved treff.",
            .value = 10,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 8,
            .damageDiceCount = 1,
            .damageType = "Slashing",
            .extraDiceSides = 4,
            .extraDiceCount = 1,
            .extraDamageType = "lightning"
        },
        {
            .id = "item_gold_rgb_usbc_cable",
            .name = "gullbelagt rgb usb-c kabel",
            .description = "En 24-karats gullbelagt USB-C-kabel med 240W strømgjennomstrømning og 16,8 millioner adresserbare RGB-dioder. Hvert piskeslag sender ut en blendende regnbueeksplosjon som svir netthinnen og gir +30 % FPS (Fysisk Piskeskade). Weapon (whip).",
            .value = 18,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 10,
            .damageDiceCount = 1,
            .damageType = "Slashing",
            .extraDiceSides = 6,
            .extraDiceCount = 1,          
            //.extraDamageType = "Lightning"
            .extraDamageType = "Dazzling" //Her er jeg i tvil. Jeg lurer på om jeg heller vil ha "lightning" som extraDamage, og "dazzling" som påført status...
        },
        {
            .id = "item_throwable_cinnamon_brick",
            .name = "kastbar kanel-murstein",
            .description = "En inntørket vestlandslefse og en forsteinet smultring presset sammen til ett kompakt prosjektil. Utgått på dato i begge endene.",
            .value = 2,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,           // 2d6 virker ... OP
            .damageDiceCount = 2,
            .damageType = "Bludgeoning",
            .throwable = true
        },
        {
            .id = "item_defective_psu",
            .name = "defekt strømforsyning",
            .description = "En blytung PSU fra en stasjonær PC fra 2012. Kondensatorene buler illevarslende. Perfekt som kastevåpen eller til å tappe strøm fra.",
            .value = 3,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,
            .damageDiceCount = 1,
            .damageType = "Bludgeoning",    //Jeg ser for meg at denne kan brukes som en morgenstjerne dersom man holder den etter kabelbunten
            .throwable = true
        },
        {
            .id = "item_usb_stick_do_not_touch",
            .name = "usb-minnepinne merket 'ikke rør'",
            .description = "En slitt 4GB minnepinne funnet teipet fast under en server. Ingen vet hva som er på den, men den blir varm når du holder den.",
            .value = 10,
            .currency = "MB",
            .type = "crafting",
            .isQuestItem = false
        },
        {
            .id = "item_overclocked_usb_killer",
            .name = "overklokket usb-killer",
            .description = "Et livsfarlig, engangs cyber-våpen.",
            .type = "weapon",
            .damageDiceSides = 4,
            .damageDiceCount = 1,
            .damageType = "Bludgeoning",
            .extraDiceSides = 12,
            .extraDiceCount = 2,
            .extraDamageType = "Lightning",
            .throwable = true,
            .throwHitText = "BZZZT! USB-pinnen treffer og utløser en kraftig kortslutning!",
            .destroyOnThrow = true
        },
        {
            .id = "item_deodorant_and_lighter",
            .name = "deodorant og lighter",
            .description = "En halvfull boks Axe Dark Temptation og en reklame-lighter fra et IT-seminar. Improvisert flammekaster som garantert bryter HMS-reglementet.",
            .value = 8,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,
            .damageDiceCount = 2,
            .damageType = "Fire",       //Setter fyr på ting i 1d/4? runder for 1d6/1d4? dmg hver runde? FORGOT ABOUT THIS ONE!
            .throwable = false,
            .dotName = "Burning",
            .dotTurns = 3,
            .dotDiceCount = 1,
            .dotDiceSides = 4,
            .dotDamageType = "fire"
        },
        {
            .id = "item_compressed_air_can",
            .name = "boks med trykkluft",
            .description = "Til å blåse støv ut av tastaturer. Iskald om du snur den opp-ned.",
            .value = 1,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 4,
            .damageDiceCount = 1,
            .damageType = "Cold",
            .throwable = true,
            .throwHitText = "PSSSSJH! En sky av iskald gass dekker sensorene til fienden!",
            .throwAcReduction = 3,
            .throwAcReductionText = "Fienden er midlertidig blendet av frosttåke!",
            .destroyOnThrow = true
        },
        {
            .id = "item_molotov_documentation",
            .name = "molotov-dokumentasjon",
            .description = "En brennende flaske isopropanol med en hale av gule post-it-lapper. Gjør 2d6 brannskade og sprer kaos.",
            .value = 4,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,
            .damageDiceCount = 2,
            .damageType = "Fire",       
            .throwable = true,
            .throwHitText = "KNUS! Flasken eksploderer i et flammehav av brennende arkitektur-notater!",
            .throwAcReduction = 2,
            .throwAcReductionText = "Fienden er opptatt med å slukke flammene på seg selv!",
            .destroyOnThrow = true,
            .dotName = "Burning",
            .dotTurns = 3,
            .dotDiceCount = 1,
            .dotDiceSides = 6,
            .dotDamageType = "fire"
        },
        {
            .id = "item_debug_scepter",
            .name = "debug-septeret",
            .description = "Et improvisert septer kronet med en dømmende gummiand. Gjør 1d8 bludgeoning + 1d4 psychic-skade.",
            .value = 6,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 8,
            .damageDiceCount = 1,
            .damageType = "Bludgeoning",
            .extraDiceSides = 4,
            .extraDiceCount = 1,
            .extraDamageType = "Psychic"
        },
        {
            .id = "item_industrial_staple_gun",
            .name = "industriell stiftepistol",
            .description = "En tung, fjærbelastet stiftepistol fra postmottaket med sikkerhetssperren teipet fast. Skyter 10 mm stålstifter med skremmende presisjon (1d8 Piercing).",
            .value = 4,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 8,
            .damageDiceCount = 1,
            .damageType = "Piercing",
            .isRanged = true,
            .ammo = 8,
            .maxAmmo = 20,
            .dotName = "Bleed",
            .dotTurns = 2,
            .dotDiceCount = 1,
            .dotDiceSides = 4,
            .dotDamageType = "piercing"
        },
        {
            .id = "item_ibm_model_m",
            .name = "ibm model m tastatur",
            .description = "Et 2,5 kilo tungt tastatur i stål fra 1989 med buckling-spring-brytere. Hvert tastetrykk høres ut som et pistolskudd og knuser både bugs og kranier (2d6 Bludgeoning + 1d4 Sonic).",
            .value = 18,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,
            .damageDiceCount = 2,
            .damageType = "Bludgeoning",
            .extraDiceSides = 4,
            .extraDiceCount = 1,
            .extraDamageType = "Sonic"
        },
        {
            .id = "item_nokia_3310",
            .name = "Nokia 3310 (98% batteri)",
            .description = "En uknuselig murstein av en mobiltelefon med Snake II installert. Den har ligget og samlet støv siden 2001 og har fortsatt nesten fullt batteri.",
            .value = 15,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 10,
            .damageDiceCount = 1,
            .damageType = "Bludgeoning",
        },
        {
            .id = "item_thermal_coffee_grounds_bomb",
            .name = "termisk kaffegrut-bombe",
            .description = "En improvisert trykkgranat av iskald drivgass og tjæreaktig kaffegrut. Gjør 2d6 Cold + 1d6 Acid ved kast.",
            .value = 3,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 6,
            .damageDiceCount = 2,
            .damageType = "Cold",
            .extraDiceSides = 6,
            .extraDiceCount = 1,
            .extraDamageType = "Acid",
            .throwable = true,
            .throwHitText = "KABOOM! En sky av frossen kaffegrut eksploderer over fienden!",
            .throwAcReduction = 3,
            .throwAcReductionText = "Fiendens sensorer er dekket av frossen kaffesørpe!",
            .destroyOnThrow = true
        },
        {
            .id = "item_glowing_keyboard_flail",
            .name = "selvlysende tastatur-flail",
            .description = "Et mekanisk tastatur svingt i enden av en 240W RGB-kabel. Knuser kranier i 16,8 millioner farger (2d8 Bludgeoning + 1d6 Lightning).",
            .value = 22,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 8,
            .damageDiceCount = 2,
            .damageType = "Bludgeoning",
            .extraDiceSides = 6,
            .extraDiceCount = 1,
            .extraDamageType = "Lightning"
        },
        {
            .id = "item_fiber_optic_whip",
            .name = "høyspent fiber-pisk",
            .description = "En avkappet stamkabel fra Mimirs hovedbuss med blottlagte optiske kjerner og 48V PoE-strøm i enden. Gjør 2d8 Slashing + 2d6 Lightning-skade.",
            .value = 35,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 8,
            .damageDiceCount = 2,
            .damageType = "Slashing",
            .extraDiceSides = 6,
            .extraDiceCount = 2,
            .extraDamageType = "Lightning"
        },
        {
            .id = "item_golden_gavel_of_synergy",
            .name = "styrets gullklubbe",
            .description = "En massiv ordførerklubbe i forgylt messing med inskripsjonen 'ENSTEMMIG VEDTATT'. Hvert slag runger som et kvartalsresultat (2d10 Bludgeoning + 1d8 Sonic).",
            .value = 40,
            .currency = "MB",
            .type = "weapon",
            .damageDiceSides = 10,
            .damageDiceCount = 2,
            .damageType = "Bludgeoning",
            .extraDiceSides = 8,
            .extraDiceCount = 1,
            .extraDamageType = "Sonic"
        },


        // ====== CONSUMABLES ======
        {
            .id = "item_red_monster",
            .name = "rød monster",
            .description = "En lunken boks med sukker og koffein. Gir deg ny giv.",
            .value = 75,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::healHp,
            .effectDiceSides = 8,
            .effectDiceCount = 1,
            .effectFlatBonus = 2,
            .consumeText = "Du spretter den lunkne boksen. Den smaker som flytende sukkerspinn blandet med overtid, og gir deg akkurat nok viljestyrke til å overleve ett sprintmøte til."
        },
        {
            .id = "item_black_hole_brew",
            .name = "svart hull-brygg",
            .description = "En tjæretykk espresso-reduksjon som får øynene dine til å vibrere. Gjenoppretter 3d6 + 4 Mana og gir [Hyperfokus].",
            .value = 3,
            .currency = "MB",
            .type = "consumable",
            .effect = itemEffect::focusBoost,
            .effectDiceSides = 6,
            .effectDiceCount = 3,
            .effectFlatBonus = 4,
            .consumeText = "Du tygger deg gjennom det svarteste brygget du noen gang har smakt. Tiden står stille og hele koden åpenbarer seg!"
        },
        {
            .id = "item_green_monster",
            .name = "grønn monster",
            .description = "Originalen. Lyser svakt radioaktivt i mørket. Gjenoppretter 2d4 +2 HP.",
            .value = 40,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::healHp,
            .effectDiceSides = 4,
            .effectDiceCount = 2,
            .effectFlatBonus = 2,
            .consumeText = "Du spretter boksen. *PSST!* Den syntetiske smaken av batterisyre og eple sender nytt liv gjennom årene dine."
        },
        {
            .id = "item_white_monster",
            .name = "hvit monster",
            .description = "Monster Ultra. Sukkerfri og utviklernes foretrukne drivstoff. Gjenoppretter 2d6 Mana.",
            .value = 50,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::restoreMana,
            .effectDiceSides = 6,
            .effectDiceCount = 2,
            .effectFlatBonus = 0,
            .consumeText = "Du tar en slurk iskald hvit Monster. Hjernetåken letter og kodestrukturen blir krystallklar!"
        },
        {
            .id = "item_mango_loco",
            .name = "mango loco",
            .description = "En tropisk eksplosjon av sukker og koffein. Gir deg både HP (1d6) og en midlertidig koffein-buff!",
            .value = 75,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::caffeineRush,
            .effectDiceSides = 6,
            .effectDiceCount = 1,
            .effectFlatBonus = 2,
            .consumeText = "Du styrter en Mango Loco. Pulsen skyter i været, øynene dirrer og du føler deg ustoppelig!"
        },
        {
            .id = "item_stale_donut",
            .name = "gammel smultring",
            .description = "Lå igjen etter fredagskosen for to uker siden. Glasur med tvilsom farge.",
            .value = 5,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::sugarCrash,
            .effectDiceSides = 4,
            .effectDiceCount = 1,
            .effectFlatBonus = 0,
            .consumeText = "Du tar en bit. Den knaser på feil steder. Magen din angrer umiddelbart."
        },
        {
            .id = "item_dried_vestlandslefse",  //Dette oversetter ikke direkte til engelsk. Må ha en variant som fungerer.
            .name = "inntørket vestlandslefse",
            .description = "Umulig å anslå hvor lenge denne har ligget her. Du kan ikke huske sist det ble servert vestlandslefser til kaffekosen.",
            .value = 8,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::sugarCrash, //Hmm, må kanskje heller ha en "poisoned" effect. 1d4 dmg over 3 runder eller noe slikt - det føles ikke riktig at denne skal gi en buff
            .effectDiceSides = 4,
            .effectDiceCount = 1,
            .effectFlatBonus = 0,
            .consumeText = "Du tar en bit. Den er tørrere enn en 400-siders RFC-spesifikasjon, og kanelstøvet støver ut av munnen din som en gammel servervifte. Magen gjør opprør."
        },
        {
            .id = "item_cold_filter_coffee",
            .name = "kald filterkaffe",
            .description = "Har stått på kannen siden lunsj i går. Gir 1d4 HP, men tvinger deg til å ta en 'constitution save' mot halsbrann.",
            .value = 5,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::healHp,
            .effectDiceSides = 4,
            .effectDiceCount = 1,
            .effectFlatBonus = 0,
            .consumeText = "Du tar en slurk av den bekmørke, lunkne væsken. Det svir nedover spiserøret som flytende kompilatorfeil, men du våkner i det minste til."
        },
        {
            .id = "item_overclocked_monster_brew",
            .name = "overklokket monster-brygg",
            .description = "En tvilsom blanding av rød og hvit Monster. Væsken vibrerer svakt og hjertet ditt slår allerede i 144 Hz bare av å se på den.",
            .value = 150,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::caffeineRush,
            .effectDiceSides = 8,
            .effectDiceCount = 2,
            .effectFlatBonus = 2,
            .consumeText = "Du styrter det overklokkede brygget. Tiden ser ut til å gå i sakte film mens pulsen treffer taket!"
        },
        {
            .id = "item_yesterdays_lukewarm_coffee",
            .name = "lunken kaffe fra i går",
            .description = "En halvfull pappkopp som har stått på en pult siden forrige sprint. Smaker som flytende anger, men gir 1d4 Mana.",
            .value = 10,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::restoreMana,
            .effectDiceSides = 4,
            .effectDiceCount = 1,
            .effectFlatBonus = 1,
            .consumeText = "Du tvinger i deg den kalde gruten. Den smaker brent gummi, men hjernen våkner motvillig til liv."
        },
        {
            .id = "item_half_eaten_energy_bar",
            .name = "halvspist energibar",
            .description = "Smak av sjokolade og eksistensiell overtid. Gjenoppretter 1d6 + 1 HP.",
            .value = 25,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::healHp,
            .effectDiceSides = 6,
            .effectDiceCount = 1,
            .effectFlatBonus = 1,
            .consumeText = "Den er seig som viskelær, men gir deg akkurat nok kalorier til å fortsette."
        },
        {
            .id = "item_veterans_emergency_thermos",
            .name = "veteranens nødtermos",
            .description = "En militærgrønn termos fra 1994 med en bulk på siden og et klistremerke: «FEIL = FUNKSJON». Gjenoppretter 3d4 + 4 Mana.",
            .value = 2, 
            .currency = "MB", 
            .type = "consumable",
            .effect = itemEffect::restoreMana,
            .effectDiceSides = 4, 
            .effectDiceCount = 3, 
            .effectFlatBonus = 4,
            .consumeText = "Du skrur av lokket. Dampen smaker av 1994, brent bønne og ren sta. Hodet klarner som om noen har tatt en full backup av hjernen din."
        },
        {
            .id = "item_ritalin_prescription",
            .name = "Ritalin-resept",
            .description = "En krøllete blå resept utskrevet av en overarbeidet bedriftslege. Gir sylskarpt fokus.",
            .value = 1200,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::focusBoost,
            .effectDiceSides = 4,
            .effectDiceCount = 1,
            .effectFlatBonus = 2,
            .consumeText = "Du løser inn resepten i nærmeste medisinautomat. Verden rundt deg går i sakte film mens kodelinjene lyser opp i hodet!"
        },
        {
            .id = "item_vpn_dongle",
            .name = "VPN-dongle",
            .description = "En kryptert USB-nøkkel som ruter trafikk gjennom tre kontinenter. Gjør deg vanskeligere å treffe.",
            .value = 1500,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::firewallBoost,
            .consumeText = "Du plugger inn VPN-donglen. IP-adressen din hopper mellom Sveits, Island og Panama!"
        },
        {
            .id = "item_double_espresso",
            .name = "Dobbel espresso",
            .description = "Konsentrert rakettdrivstoff fra IT-avdelingens hemmelige kaffemaskin.",     //Hmm, hvor er denne "hemmelige kaffemaskinen"? IT-support kanskje?
            .value = 900,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::caffeineRush,
            .effectDiceSides = 6,
            .effectDiceCount = 1,
            .effectFlatBonus = 4,
            .consumeText = "Du styrter espressoen på én slurk. Pulsen skyter opp i 180!"
        },
        {
            .id = "item_iced_coffee",
            .name = "iskaffe",
            .description = "En boks Tine Iskaffe Caffè Latte som har stått i vareautomaten siden forrige kvartal. Verken kald eller varm, men inneholder teknisk sett koffein (+1d4 + 1 Mana).",
            .value = 45,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::restoreMana,
            .effectDiceSides = 4,
            .effectDiceCount = 1,
            .effectFlatBonus = 1,
            .consumeText = "Du styrter den lunkne iskaffen. Den smaker søtt, melkeaktig og svakt av anger, men hjernen våkner til."
        },
        {
            .id = "item_radioactive_office_brew",
            .name = "radioaktivt kontorbrygg",
            .description = "En skummende, neongrønn blanding av Grønn Monster og iskaffe. Gjenoppretter 2d8 + 2 HP og gir [Koffeinsjokk].",
            .value = 180,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::caffeineRush,
            .effectDiceSides = 8,
            .effectDiceCount = 2,
            .effectFlatBonus = 2,
            .consumeText = "Du styrter det neongrønne brygget. Det smaker som smeltet kretskort og karamell, og sender pulsen rett i taket!"
        },
        {
            .id = "item_executive_golden_espresso",
            .name = "gullbelagt kopi luwak-espresso",
            .description = "Brygget på verdens dyreste kaffebønner importert på styrets representasjonsbudsjett. Gjenoppretter 4d8 + 6 HP og fjerner all eksistensiell tretthet.",
            .value = 4,
            .currency = "MB",
            .type = "consumable",
            .effect = itemEffect::healHp,
            .effectDiceSides = 8,
            .effectDiceCount = 4,
            .effectFlatBonus = 6,
            .consumeText = "Du styrter den fløyelsmyke, gullskimrende espressoen. Du føler deg plutselig verdt 4,5 millioner i årslønn og 12 måneders etterlønn!"
        },
                {
            .id = "item_ultra_violet_monster",
            .name = "lilla monster (ultra violet)",
            .description = "En matt lilla boks med mystisk, syntetisk druesmak. Den gløder svakt som en arkaisk manakrystall og gjenoppretter 3d6 + 3 Mana.",
            .value = 120,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::restoreMana,
            .effectDiceSides = 6,
            .effectDiceCount = 3,
            .effectFlatBonus = 3,
            .consumeText = "Du styrter den lilla boksen. Det smaker kunstig drue, ozon og ren binær magi – manabanken din fylles opp!"
        },
        {
            .id = "item_pipeline_punch",
            .name = "rosa monster (pipeline punch)",
            .description = "En tropisk, knallrosa boks med pasjonsfrukt og guava. Utviklernes hemmelige våpen når CI/CD-pipelinen står i brann. Gjenoppretter 3d6 + 2 Mana og gir [Hyperfokus].",
            .value = 160,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::focusBoost,
            .effectDiceSides = 6,
            .effectDiceCount = 3,
            .effectFlatBonus = 2,
            .consumeText = "Du spretter den rosa boksen. Smaken av pasjonsfrukt og koffein får hele kodebasen til å kompilere i hodet ditt!"
        },
        {
            .id = "item_monster_nitro",
            .name = "monster nitro (super dry)",
            .description = "Lad opp med lystgass (N2O) og neongrønn sitrus. Teksturen er kremet som en milkshake og gir et øyeblikkelig arkaisk sjokk (+4d6 + 4 Mana).",
            .value = 250,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::restoreMana,
            .effectDiceSides = 6,
            .effectDiceCount = 4,
            .effectFlatBonus = 4,
            .consumeText = "PSSSSJH! Nitrogengassen bruser på tungen som statisk elektrisitet. Hjernen din kjører nå på 5.2 GHz!"
        },
        {
            .id = "item_arcane_caffeine_singularity",
            .name = "koffein-singularitet (ultra nitro)",
            .description = "En ulovlig blanding av Lilla Monster og Monster Nitro. Boksen er iskald på utsiden og glovarm inni. Gjenoppretter 5d6 + 6 Mana og gir [Hyperfokus].",
            .value = 500,
            .currency = "kB",
            .type = "consumable",
            .effect = itemEffect::focusBoost,
            .effectDiceSides = 6,
            .effectDiceCount = 5,
            .effectFlatBonus = 6,
            .consumeText = "Du drikker singulariteten. Du ser gjennom matrisen, hører farger og forstår plutselig hvordan Kubernetes-nettverket fungerer!"
        },

        // ====== ARMOUR / SHIELDS ======
        // Light armour
        {
            .id = "item_worn_event_hoodie",
            .name = "Utslitt eventhettegenser",     // +1AC
            .description = "En falmet hettegenser fra et hackathon i 2019. Demper de verste slagene og skjuler deg for prosjektledere.",
            .value = 1,
            .currency = "MB",
            .type = "armour",
            .acBonus = 1,
            .equipSlot = 2          // 1 = head, 2 = body, 3 = arms, 4 = legs, 5 = Off hand shield
        },
        {
            .id = "item_noise_cancelling_headset",
            .name = "Støydempende headsett",        // +1AC
            .description = "Sony WH-1000XM5 med aktiv støykansellering. Du hører ikke angrepene, så de gjør beviselig mindre vondt.",
            .value = 1500,
            .currency = "kB",
            .type = "armour",
            .acBonus = 1,
            .equipSlot = 1
        },
        {
            .id = "item_blue_light_glasses",
            .name = "Blålysbriller",                // +2AC
            .description = "Beskytter øynene mot skarpe skjermer og passiv-aggressive Slack-meldinger.",
            .value = 750,
            .currency = "kB",
            .type = "armour",
            .acBonus = 2,
            .equipSlot = 1
        },
        {
            .id = "item_foam_earplugs",
            .name = "Ørepropper i skum",            // +1AC
            .description = "Oransje engangspropper. Demper lyden av både scrum-masters og kolleger som tygger eple.",
            .value = 300,
            .currency = "kB",
            .type = "armour",
            .acBonus = 1,
            .equipSlot = 1
        },
        {
            .id = "item_tactical_cargo_pants",
            .name = "taktisk cargobukse",
            .description = "En grå turbukse med åtte lommer fulle av kvitteringer, adaptere og gamle kaffekort. Gir +1 AC og uforklarlig selvtillit under driftstans.",
            .value = 2,
            .currency = "MB",
            .type = "armour",
            .acBonus = 1,
            .equipSlot = 4
        },

        //Medium armour
        {
            .id = "item_antistatic_wrist_strap",
            .name = "Anti-statisk armlenke",        // +2AC
            .description = "Koblet til jord. Jorder elektriske støt og dårlige vibber fra serverrommet.",
            .value = 4,
            .currency = "MB",
            .type = "armour",
            .acBonus = 2,
            .equipSlot = 3
        },
        {
            .id = "item_snow_tire_greaves",
            .name = "vinterdekk-knebeskyttere",
            .aliases = { "knebeskyttere", "vinterdekk", "snow tire greaves" },
            .description = "To utslitte Nokian Hakkapeliitta piggdekk fra bagasjerommet på en 1998 Corolla, stroppet fast rundt leggene med gaffateip. Stopper både slag og dårlige unnskyldninger (+2 AC).",
            .value = 5,
            .currency = "MB",
            .type = "armour",
            .acBonus = 2,
            .equipSlot = 4
        },
        {
            .id = "item_kevlar_laptop_backpack",
            .name = "Kevlar-forsterket laptopsekk", // +2AC
            .description = "Den klassisk sekken alle konsulenter bærer på ryggen. Stopper det meste som kommer bakfra.",
            .value = 6,
            .currency = "MB",
            .type = "armour",
            .acBonus = 2,
            .equipSlot = 2
        },
        {
            .id = "item_laminated_gdpr_shield",
            .name = "Laminert GDPR-skjold",         // +2AC - off hand shield
            .description = "Et tungt, innbundet eksemplar av personvernforordningen. Får enhver angriper til å nøle av ren byråkratisk frykt.",
            .value = 5,
            .currency = "MB",
            .type = "shield",
            .acBonus = 2,
            .equipSlot = 5
        },
        {
            .id = "item_hand_soldered_macropad",
            .name = "hjemmeloddet makropad",
            .description = "En 3D-printet, håndloddet makropad med bare tre taster: Ctrl, C og V. Den er teipet fast til en ergonomisk håndleddsstøtte i minneskum som tar av for overraskende mange slag.",
            .value = 3,
            .currency = "MB",
            .type = "armour",
            .acBonus = 2,
            .equipSlot = 3
        },
        {
            .id = "item_ppe_belt_cable_tester",
            .name = "verneutstyr-belte med kabeltester",
            .description = "En slitt arbeidsbukse med kneputer i skumgummi og et tungt verktøybelte fullt av RJ45-plugger, kroneverktøy og et Fluke-multimeter som tåler å bli mistet fra tre meters høyde.",
            .value = 4,
            .currency = "MB",
            .type = "armour",
            .acBonus = 2,
            .equipSlot = 4
        },
        {
            .id = "item_algorithms_compendium",
            .name = "kompendium i algoritmer og datastrukturer",
            .description = "En 900-siders murstein av en lærebok fra tredje semester, full av gule overstrykninger og tørkede nudler mellom sidene. Den er tykk nok til å stoppe en middels stor server-rack.",
            .value = 3,
            .currency = "MB",
            .type = "shield",
            .acBonus = 2,
            .equipSlot = 5
        },
        {
            .id = "item_hallucinated_prompt_armor",
            .name = "hallusinert prompt-rustning",
            .description = "En merkelig, iriserende hettegenser du bestilte etter å ha bedt en språkmodell 'generere optimal utviklerbekledning'. Sømmene går i ulogiske retninger og den har seks ermer som er sydd sammen til en slags skuddsikker vest. Den burde ikke fungere, men den gjør det.",
            .value = 6,
            .currency = "MB",
            .type = "armour",
            .acBonus = 3,       //Mulig dette er for høyt...
            .equipSlot = 2
        },
        {
            .id = "item_bubblewrap_hoodie",
            .name = "bobleplast-forsterket hettegenser",
            .description = "Din trofaste eventhettegenser foret med tre lag bobleplast. Gir +3 AC og lager en tilfredsstillende *POP*-lyd hver gang du blir truffet.",
            .value = 8,
            .currency = "MB",
            .type = "armour",
            .acBonus = 3,
            .equipSlot = 2
        },
        {
            .id = "item_nintendo_power_glove",
            .name = "nintendo power glove",
            .description = "En legendarisk, grå plasthanske fra 1989 med stive knapper på underarmen og infrarøde sensorer som aldri helt fungerte. Den er så bad at den bøyer både slag og dårlig kode rundt håndleddet ditt. (+3 AC)",
            .value = 7,
            .currency = "MB",
            .type = "armour",
            .acBonus = 3,
            .equipSlot = 3
        },
        {
            .id = "item_soundproof_headgear_mk2",
            .name = "lydtett hodevern mk.ii",
            .description = "Ørepropper i skum kombinert med aktiv støykansellering. Du er fullstendig immun mot møteinnkallinger (+3 AC).",
            .value = 4,
            .currency = "MB",
            .type = "armour",
            .acBonus = 3,
            .equipSlot = 1
        },
        {
            .id = "item_soldered_faraday_bracelet",
            .name = "loddet faraday-armbånd",
            .description = "Et hjemmesnekret Faraday-bur rundt underarmen som jorder både høyspent og dårlige vibber (+3 AC).",
            .value = 6,
            .currency = "MB",
            .type = "armour",
            .acBonus = 3,
            .equipSlot = 3
        },
        {
            .id = "item_melted_waffle_shield",
            .name = "smeltet vaffel-skjold",
            .description = "En arkivperm og bobleplast smeltet sammen i et industrivaffeljern. Rutemønsteret gir overraskende god strukturell styrke (+3 AC).",
            .value = 5,
            .currency = "MB",
            .type = "shield",
            .acBonus = 3,
            .equipSlot = 5
        },

        // Heavy armour
        {
            .id = "item_gold_amex_patagonia_vest",
            .name = "gullkantet firma-amex og patagonia-vest",  //KUN FOR NEPOTISMHIRE
            .description = "En eksklusiv, spesialsydd Patagonia-vest med brodert styrelogo og et gullkantet firmakort i brystlommen. Den gir deg +4 AC fordi ingen i bygget tør å skade deg av frykt for å bli omorganisert bort – men bare synet av den får samtlige utviklere til å hate deg intenst.",
            .value = 15,
            .currency = "MB",
            .type = "armour",
            .acBonus = 4,
            .equipSlot = 2
        },
        {
            .id = "item_enterprise_firewall_cloak",
            .name = "Brannmur-kappe (Enterprise Firewall)", // +4AC
            .description = "En tung kappe vevd av optiske fiberkabler og strenge tilgangslister. Blokkerer 99.9% av uautoriserte treff.",
            .value = 12,
            .currency = "MB",
            .type = "armour",
            .acBonus = 4,
            .equipSlot = 2
        },
        {
            .id = "item_zero_trust_armor",
            .name = "Zero-Trust Rustning",                  // +5AC
            .description = "En heldekkende drakt som krever tofaktor autentisering for hvert eneste sverdslag som prøver å trenge gjennom.",
            .value = 25,
            .currency = "MB",
            .type = "armour",
            .acBonus = 5,
            .equipSlot = 2
        },
        {
            .id = "item_air_gapped_server_rack",
            .name = "Air-Gapped Serverkabinett",            // +6AC
            .description = "Du har bokstavelig talt tredd et 19-tommers stål-rack over overkroppen. Tungt som bly, men fullstendig immun mot nettverksangrep.",
            .value = 45,
            .currency = "MB",
            .type = "armour",
            .acBonus = 6,
            .equipSlot = 2
        },
        {
            .id = "item_apple_vision_pro_enterprise",
            .name = "ar-strategibriller (enterprise edition)",
            .description = "Et svindyrt AR-headsett innkjøpt til ledergruppen for å visualisere 3D-kakediagrammer. Det filtrerer bort all negativ virkelighet og gir +4 AC.",
            .value = 30,
            .currency = "MB",
            .type = "armour",
            .acBonus = 4,
            .equipSlot = 1
        },
        {
            .id = "item_golden_edb_motherboard_1988",
            .name = "gullbelagt 1988 edb-hovedkort",
            .aliases = { "edb-hovedkort", "hovedkort", "1988 hovedkort", "golden motherboard" },
            .description = "Et massivt, gullbelagt kretskort fra Norsk Data (1988), loddet for hånd med ekte gullbaner og keramiske brikker. Det avgir en beroligende 50 Hz-summing som nøytraliserer all modernitet og byråkratisk støy (+6 AC).",
            .value = 50,
            .currency = "MB",
            .type = "shield",
            .acBonus = 6,
            .equipSlot = 5,
            .isQuestItem = false
        },


        // ====== TRINKETS ======
        {
            .id = "item_small_rubber_duck",
            .name = "liten gummiand",
            .description = "En lommeutgave av den klassiske gule gummianden. Den piper svakt og dømmende når du klemmer på den, men hjelper deg å tenke klart når koden nekter å kompilere.",
            .value = 500,
            .currency = "kB",
            .type = "trinket",
            .isQuestItem = false
        },
        {
            .id = "item_talking_stick",
            .name = "talking stick",
            .description = "En knust, grønn laserpeker i børstet aluminium med en falmet dymo-etikett: 'TALKING STICK – KUN ÉN PERSON SNAKKER OM GANGEN'. Batteriene har lekket for lenge siden, men den gir innehaveren ubestridt autoritet til å avslutte enhver standup.",
            .value = 150,
            .currency = "kB",
            .type = "trinket",
            .isQuestItem = false
        },
        {
            .id = "item_starving_tamagotchi_1997",
            .name = "Tamagotchi fra 1997 (Utsultet)",
            .description = "En gjennomsiktig lilla nøkkelring som fortsatt piper svakt etter 29 år. Den er så full av digitalt sinne og omsorgssvikt at den avgir en øredøvende høyfrekvent lyd.",
            .value = 2,
            .currency = "MB",
            .type = "trinket",
            .isQuestItem = false
        },


        // ====== MISC ======
        {
            .id = "item_copy_paper",
            .name = "kopipapir",            //Til 'PC LOAD LETTER' puzzle: reward = new spell for spellbook
            .description = "En uåpnet pakke med 500 ark A4-papir (80g). Den hellige gral for enhver kontorskriver som roper 'PC LOAD LETTER'.",
            .value = 500,
            .currency = "kB",
            .type = "misc",
            .isQuestItem = false            //Denne er missable
        },
        {
            .id = "item_box_of_staples",
            .name = "eske med stifter",
            .description = "En gul pappeske med 10 mm galvaniserte stifter fra rekvisitalageret. Kombiner med stiftepistolen for å lade (+10 stifter).",
            .value = 100,
            .currency = "kB",
            .type = "misc"
        },

        // ====== BOOKS & LORE ======
        // Bør jeg sette disse til .isQuestItem = true? De fyller jo opp inventaret, og de ER ikke quest-items. Kanskje det bør være mulig
        // å sette dem i en bokhylle på skrivebordet? Som en slags collectible-display? Kanskje til og med litt ascii-art?
        // THIS HAS BEEN FIXED.
        {
            .id = "item_book_synergy_manifesto",
            .name = "synergiens manifest",
            .description = "SYNERGIENS MANIFEST (v4.2_FINAL_STYREBEHANDLET). Innbundet i resirkulert kork, lukter svakt av tørrtusj, røkelse og utgått eplejuice. Skriv 'les synergiens manifest' for å fordype deg i teksten.",
            .value = 500,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_mimir_security_audit",
            .name = "mimir sikkerhetsrevisjon",
            .description = "Et gulnet, stiftet notat stemplet 'STRENGT KONFIDENSIELT – INTERNT BRUK (1999)'. Kaffeflekkene har nesten spist opp hjørnene. Skriv 'les mimir sikkerhetsrevisjon' for å lese.",
            .value = 800,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_incident_report_2016",
            .name = "hendelsesrapport 2016",
            .description = "En laminert krise-rapport merket 'POST-MORTEM #404 – ALDRI IGJEN'. Papiret lukter svakt av svidd strømforsyning. Skriv 'les hendelsesrapport 2016' for å lese.",
            .value = 600,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_hse_manual_u3",
            .name = "hms-manual u3",
            .description = "En slitt ringperm med gulnet plastomslag og et radioaktivt kaffesymbol på forsiden. Skriv 'les hms-manual u3' for å lese.",
            .value = 500,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_crumpled_diary",
            .name = "krøllete dagbok",
            .description = "En liten Moleskine-notatbok med preget firmalogo. De siste sidene er skrevet med stadig mer febrilsk håndskrift. Skriv 'les krøllete dagbok' for å lese.",
            .value = 700,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_usb_prod_backup_2019",
            .name = "usb-minnepinne merket 'prod backup 2019'",
            .description = "En slitt, grå Kingston-minnepinne med en gulnet teipbit rundt der det står 'IKKE RØR – PROD BACKUP 2019' med falmet sprittusj. Den lukter svakt av varmt støv og dårlig samvittighet. Kanskje den kan leses på din egen PC i 1. etasje?",
            .value = 0,
            .currency = "kB",
            .type = "lore",
            .isQuestItem = false
        },
        {
            .id = "item_book_yellowed_hr_folder",
            .name = "gulnet personalmappe",
            .description = "En slitt pappmappe stemplet 'UNNTATT OFFENTLIGHET – VENTER PÅ SIGNATUR'. På forsiden står navnet 'Sindre' og datoen 14. mars 2009. Skriv 'les gulnet personalmappe' for å lese.",
            .value = 500,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_scorched_sql_printout",
            .name = "svidd sql-utskrift",
            .description = "Tre sammenstiftede matrikseskriver-ark med røde varselstrekanter og en lukt av varm toner. Skriv 'les svidd sql-utskrift' for å lese.",
            .value = 750,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_laminated_hse_circular",
            .name = "laminert hms-rundskriv",
            .description = "Et offisielt HMS-rundskriv i tykk plast som omhandler kaffekvoter, mikrobølgeovner og vareautomater. Skriv 'les laminert hms-rundskriv' for å lese.",
            .value = 400,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_crumpled_service_log",
            .name = "krøllete servicelogg",
            .description = "En lang, oljete kvitteringsrull fylt med tekniske notater fra innsiden av vareautomaten i 2. etasje. Skriv 'les krøllete servicelogg' for å lese.",
            .value = 900,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_crumpled_meeting_minutes",
            .name = "krøllete møtereferat",
            .description = "Et svett, sammenbrettet møtereferat fra The Endless Standup, skrevet med stadig mer desperat rød tusj. Skriv 'les krøllete møtereferat' for å lese.",
            .value = 450,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
                {
            .id = "item_book_q4_board_minutes",
            .name = "styreprotokoll (konfidensiell)",
            .description = "En gullpreget skinnperm merket 'EKSTRAORDINÆRT STYREMØTE – GEIRANGER 2025'. Den lukter av fjelluft, dyrt rødvin og total ansvarsfraskrivelse. Skriv 'les styreprotokoll' for å lese.",
            .value = 1200,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_consultant_report_2026",
            .name = "sluttrapport: prosjekt optimal fremtid",
            .description = "En 300-siders glanset konsulentrapport fra McKinsley & Co med 94 % luft og 6 % kakediagrammer. Prislapp på baksiden: 14 800 000 kr. Skriv 'les sluttrapport' for å lese.",
            .value = 1500,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },
        {
            .id = "item_book_mimir_v7_patchnotes",
            .name = "mimir core v7.0 endringslogg",
            .description = "En utskrift på perforert linjeskriverpapir funnet i toppetasjen. De første linjene er skrevet av mennesker i 1999, men de siste tusen sidene er auto-generert av Mimir selv. Skriv 'les mimir core v7.0 endringslogg' for å lese.",
            .value = 2000,
            .currency = "kB",
            .type = "book",
            .isQuestItem = false
        },




        // ====== CRAFTING ITEMS ======

        {
            .id = "item_loose_steel_spring",
            .name = "løs stålfjær",
            .description = "En stram stålfjær du pirket løs fra en slitt lenestol. Den har overraskende mye spenn i seg ... perfekt for kreative ingeniørprosjekter.",
            .value = 1,
            .currency = "MB",
            .type = "crafting",
            .isQuestItem = false
        },
        {
            .id = "item_duct_tape",
            .name = "gaffateip",
            .description = "Sølvgrå industriteip. Kan fikse alt fra serverrack til ødelagte ekteskap.",
            .value = 300,
            .currency = "kB",
            .type = "crafting"
        },
        {
            .id = "item_eu_whitepaper",
            .name = "hvitbok fra eu",
            .description = "En 600-siders murstein av en utredning om personvern og dataportabilitet.",
            .value = 200,
            .currency = "kB",
            .type = "crafting"
        },
        {
            .id = "item_isopropanol_cleaner",
            .name = "isopropanol-rens",
            .description = "99,9 % ren alkohol til rensing av skrivehoder og kjølepasta. Svært brannfarlig.",
            .value = 400,
            .currency = "kB",
            .type = "crafting"
        },
        {
            .id = "item_post_it_pad",
            .name = "post-it-blokk",
            .description = "En tykk blokk med knallgule lapper. Absorberer væske overraskende godt.",
            .value = 50,
            .currency = "kB",
            .type = "crafting"
        },
        {
            .id = "item_bottom_coffee_grounds",
            .name = "kaffegrut fra bunnen",
            .description = "Svart, oljete slam skrapt ut av filterholderen. Inneholder mer koffein enn lovlig.",
            .value = 50,
            .currency = "kB",
            .type = "crafting"
        },
        {
            .id = "item_broken_broomstick",
            .name = "knekt kosteskaft",
            .description = "Halvdelen av en gammel gulvkost fra varemottaket. Solid treverk.",
            .value = 100,
            .currency = "kB",
            .type = "crafting"
        },
        {
            .id = "item_bubble_wrap",
            .name = "bobleplast",
            .description = "En stor rull med store luftbobler. Fristende å smelle, men enda bedre som polstring.",
            .value = 250,
            .currency = "kB",
            .type = "crafting"
        },
        {
            .id = "item_zip_ties",
            .name = "kabelstrips",
            .description = "En pakke med 5 svarte, kraftige kabelstrips i nylon. Perfekt for å temme kabelspagetti eller binde fast løse ender.",
            .value = 60,
            .currency = "kB",
            .type = "crafting",
            .isQuestItem = false
        },


        // ====== QUEST / MAGIC ======
        {
            .id = "item_necronomicon_manualis",
            .name = "necronomicon manualis",
            .description = "En tykk, skinnbundet bok med knekt rygg og kaffeflekker på hvert eneste oppslag. På forsiden står det innprentet med falmet gullskrift: «UNIX Programmer’s Manual, Bell Labs, 1971». Sidene er fylt med små, tette bokstaver og merkelige symboler, og margene er full av håndskrevne notater fra utviklere som for lengst har sluttet i firmaet. Boken åpner seg alltid på siden du ikke trenger. Det sies at ingen noensinne har lest den ferdig, og at de som påstår det lyver.",
            .value = 0,
            .currency = "kB",
            .type = "spellbook",
            .isQuestItem = true
        },
        {
            .id = "item_keycard_standard",
            .name = "adgangskort",
            .description = "Et hvitt plastkort med et falmet bilde av en utvikler som så mye gladere ut på ansettelsesdagen.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        {
            .id = "item_production_keys",
            .name = "produksjonsnøklene",
            .description = "Et tungt knippe med krypterte USB-nøkler og et laminert kort merket 'ROOT ACCESS - PROD'. Med disse kan du endelig rulle ut fiksen og redde dagen.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        {
            .id = "item_password_post_it",
            .name = "post-it med passord",
            .description = "En gul lapp funnet under et tastatur. Det står 'Sommer2026!' med kulepenn.",
            .value = 0,
            .currency = "kB",
            .type = "password",
            .isQuestItem = true
        },
        {
            .id = "item_mythical_man_month",
            .name = "the mythical man-month",
            .description = "Første utgave, 1975. Ryggen er teipet med gaffateip, og margene er fulle av håndskrevne notater i blå kulepenn, hvert av dem avsluttet med «Jeg sa det.» Mellom side 16 og 17 ligger en kaffeflekk fra 1994.",
            .value = 0,
            .currency = "kB",
            .type = "quest",
            .isQuestItem = true
        },
        {
            .id = "item_sindres_application",
            .name = "sindres søknad",
            .description = "En gulnet utskrift av en søknad om fast stilling, datert 14. mars 2009. Øverst står det «HASTER!» i rød tusj. Nederst, med en annen penn: «Under behandling.»",
            .value = 0, 
            .currency = "kB", 
            .type = "quest", 
            .isQuestItem = true
        },
        {
            .id = "item_recommendation_letter",
            .name = "anbefalingsbrev",
            .description = "Et ark revet ut av en blokk, skrevet med to fingre og stor alvor: «Anbefales på det sterkeste. Har ventet lenger enn de fleste har jobbet her. – O.»",
            .value = 0, 
            .currency = "kB", 
            .type = "quest", 
            .isQuestItem = true
        },
        {
            .id = "item_payout_voucher",
            .name = "utbetalingsbilag",
            .description = "Et offisielt utseende bilag for en signeringsbonus. Stempelet er ekte. Signaturen er det ikke, men ingen har sjekket det på lenge.",
            .value = 3, 
            .currency = "MB", 
            .type = "junk"
        },
        {
            .id = "item_registered_package",
            .name = "Rekommandert pakke",
            .description = "En tung pappeske forseglet med armert teip og merket 'HASTER: U3 - THE LEGACY BASEMENT'.",
            .value = 0,
            .currency = "kB",
            .type = "quest",
            .isQuestItem = true
        },
        {
            .id = "item_steel_door_key",
            .name = "Ståldørnøkkel",
            .description = "En massiv, kald nøkkel i børstet stål med en gul lapp merket 'U3 - HOVEDSERVER'. Låser opp adgangen til The Legacy Basement i trappegangen.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        {
            .id = "item_crumpled_brochure",
            .name = "krøllete brosjyre",
            .description = "En glanset brosjyre reddet opp fra søppelbøtta i kantina. På forsiden står det med store bokstaver: 'ER DU KLAR FOR DEN ENDELIGE PIVOTERINGEN?'. Inni står det en uforståelig tekst om å 'frigjøre menneskelig kapital fra kode-tyranniet', og nederst er det skrevet med kulepenn: 'Møt oss i vestfløyen. Bank på og si kodeordet for samarbeid på tvers.'",
            .value = 0,
            .currency = "kB",
            .type = "quest",
            .isQuestItem = true
        },
        {
            .id = "item_keycard_level_5",
            .name = "adgangskort nivå 5",
            .description = "Et eksklusivt, gullkantet adgangskort merket 'LEDELSEN & HR – 3. ETASJE'. Det lukter svakt av dyr parfyme og bonusordninger.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        {
            .id = "item_rfid_tag",
            .name = "rfid-brikke",
            .description = "En liten, blå plastbrikke med firmalogo og en ripe på baksiden. Det er din egen nøkkelbrikke til den elektroniske låsen på skrivebordsskuffen din i 1. etasje.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        {
            .id = "item_usb_floppy_drive",
            .name = "usb-diskettstasjon",
            .description = "En beige, ekstern 3.5-tommers diskettstasjon med USB-kabel. Et arkeologisk funn fra overgangen mellom to årtusener. Kan kobles til PC-en din i 1. etasje for å lese disketter.",
            .value = 500,
            .currency = "kB",
            .type = "quest",
            .isQuestItem = true
        },
        {
            .id = "item_limescale_filter_404",
            .name = "kalkfilter #404",
            .description = "Et sylindrisk vannfilter fra Jura Service Norge. Etiketten sier: 'Fjerner 99 % kalk, tungmetaller og passiv-aggressive feilmeldinger.'",
            .value = 0,
            .currency = "kB",
            .type = "quest",
            .isQuestItem = true
        },
        {
            .id = "item_vacuum_sealed_specialty_beans",
            .name = "vakuumpakket spesialbønne-pose",
            .description = "En tung, sølvfarget pose med mørkbrente importbønner, stemplet 'TILBAKEHOLDT AV HR – KAFFEKVOTE OVERSKREDET'. Det dufter himmelsk gjennom ventilen.",
            .value = 0,
            .currency = "kB",
            .type = "quest",
            .isQuestItem = true
        },
        {
            .id = "item_root_keycard",
            .name = "root-adgangskort",
            .description = "Et matt svart adgangskort med en rød LED som bare blinker når det er for sent. På baksiden står det gravert: «root@localhost – ikke mist denne». Det lukter av serverrom og dårlig samvittighet.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        {
            .id = "item_board_chairman_crypto_key",
            .name = "styrelederens kryptonøkkel",
            .description = "En tung, gullbelagt fysisk sikkerhetsnøkkel med styrets våpenskjold og et blinkende LED-lys. Den fungerer som den østlige halvdelen av nøkkelsystemet inn til Kjernesalen.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        // ====== U4 (1988 EDB-SENTRALEN) ======
        {
            .id = "item_edb_brass_key",
            .name = "messingnøkkel merket 'u4'",
            .aliases = { "messingnøkkel", "u4-nøkkel", "u4 nøkkel", "nøkkel u4", "edb brass key" },
            .description = "En tung, irret messingnøkkel med et stanset messingmerke: 'U4 – EDB-SENTRALEN (1988)'. Den kjennes varm å ta på.",
            .value = 0,
            .currency = "kB",
            .type = "key",
            .isQuestItem = true
        },
        {
            .id = "item_punched_card_1988",
            .name = "hullet programkort (1988)",
            .aliases = { "programkort", "hullkort 1988", "stanset hullkort", "punched card" },
            .description = "Et stivt, kremfarget 80-kolonners IBM-hullkort med presist stansede rektangulære hull. Øverst står det trykt: 'MIMIR OPERATOR AUTH // 1988-EDB'.",
            .value = 50,
            .currency = "kB",
            .type = "quest",
            .isQuestItem = true
        },


        // ====== SPELLBOOK PAGES ======

        {
            .id = "item_page_grep",
            .name = "løs side (grep)",
            .description = "Et utrevet ark fra en gammel manual, fullt av margnotater i tre forskjellige håndskrifter.",
            .value = 256,
            .currency = "kB",
            .type = "spellpage",
            .teachesSpell = "grep"
        },
        {
            .id = "item_page_git_cherry_pick",
            .name = "løs side (git cherry-pick)",
            .description = "En side med en tegning av en kirsebærplukker som kirurgisk løfter én enkelt frisk commit ut av en råtten branch. Perfekt for å stjele fiendens styrke.",
            .value = 5,
            .currency = "MB",
            .type = "spellpage",
            .teachesSpell = "git cherry-pick"
        },
        {
            .id = "item_page_drop_db",
            .name = "løs side (drop database prod;)",
            .description = "Et forkullet ark med rød varselramme. Midt på siden står det med fete typer: 'DROP DATABASE PROD;' – uten WHERE-klausul og uten backup. Papiret lukter svidd silisium og 1 500 kB i AWS-gebyrer.",
            .value = 15,
            .currency = "MB",
            .type = "spellpage",
            .teachesSpell = "drop database prod;"
        },
        {
            .id = "item_page_sudo_bang_bang",
            .name = "løs side (sudo !!)",
            .description = "En gullkantet side fra kjerne-manualen fra 1971, signert av selveste root. De to utropstegnene vibrerer av ren, ufiltrert systemautoritet. Kan kun påkalles én gang før kjernen låser kvoten.",
            .value = 25,
            .currency = "MB",
            .type = "spellpage",
            .teachesSpell = "sudo !!"
        },
        {
            .id = "item_page_ping",
            .name = "løs side (ping)",
            .description = "Et ark med to små datamaskiner som vinker til hverandre over en stiplet linje. Noen har skrevet «svarer ikke?» i margen og strøket det ut tre ganger.",
            .value = 256, 
            .currency = "kB", 
            .type = "spellpage", 
            .teachesSpell = "ping"
        },
        {
            .id = "item_page_ls_la",
            .name = "løs side (ls -la)",
            .description = "En filliste skrevet ut på papir, så lang at den har rullet seg sammen av seg selv. Nederst står det: «Ingenting er skjult for den som spør pent.»",
            .value = 256, 
            .currency = "kB", 
            .type = "spellpage", 
            .teachesSpell = "ls -la"
        },
        {
            .id = "item_page_git_blame",
            .name = "løs side (git blame)",
            .description = "En commit-logg på papir, med ett enkelt navn understreket i rød tusj. I margen har noen tegnet en pil og skrevet: «DET VAR DEG.»",
            .value = 512, 
            .currency = "kB", 
            .type = "spellpage", 
            .teachesSpell = "git blame"
        },
        {
            .id = "item_page_git_stash",
            .name = "løs side (git stash)",
            .description = "Et ark merket «Midlertidig. Ryddes opp i senere.» Papiret har tydeligvis ligget i en skuff siden 2019, og ingen har ryddet opp i noe som helst.",
            .value = 1, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "git stash"
        },
        {
            .id = "item_page_sudo",
            .name = "løs side (sudo)",
            .description = "En gul lapp med én setning: «Du er ikke i sudoers-filen. Dette vil bli rapportert.» Under står det, med blyant: «Ikke hvis du sier det riktig.»",
            .value = 2, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "sudo"
        },
        {
            .id = "item_page_ssh",
            .name = "løs side (ssh)",
            .description = "Et ark med en liten nøkkel tegnet i margen og en liste over servere ingen har tilgang til lenger. Nederst står det: «Når du ikke vet hvor du skal, er alle steder trygge steder.»",
            .value = 2, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "ssh"
        },
        {
            .id = "item_page_chmod_777",
            .name = "løs side (chmod 777)",
            .description = "En side fra en gammel sikkerhetsmanual, med ordet ADVARSEL understreket fire ganger. Under står tallet 777, og noen har tegnet et smilefjes ved siden av.",
            .value = 3, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "chmod 777"
        },
        {
            .id = "item_page_ctrl_z",
            .name = "løs side (ctrl+z)",
            .description = "Et rotete utkast der alt er strøket over, og så strøket under igjen. I margen står det, med stadig større skrift: «Angre. Angre! ANGRE!»",
            .value = 3, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "ctrl+z"
        },
        {
            .id = "item_page_kill_9",
            .name = "løs side (kill -9)",
            .description = "Et ark med ett eneste ord, SIGKILL, skrevet med så hard hånd at pennen har revet hull i papiret. Det lukter svakt av svidd prosess.",
            .value = 4, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "kill -9"
        },
        {
            .id = "item_page_rm_rf",
            .name = "løs side (rm -rf /)",
            .description = "Et ark stemplet ALDRI KJØR DENNE i rødt. Tre generasjoner sysadmins har brettet hjørnet på siden likevel. Sekken din føles litt lettere bare av å holde den.",
            .value = 8, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "rm -rf /"
        },
        {
            .id = "item_page_git_push_force",
            .name = "løs side (git push --force)",
            .description = "En kaffeflekket side revet ut av en retrospektiv-rapport. «Aldri deploy på en fredag» står det, og under: «Gjort det. Fredag. Aldri igjen.»",
            .value = 16, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "git push --force"
        },
        { 
            .id = "item_page_iptables_drop",
            .name = "løs side (iptables -j drop)",
            .description = "Et ark med en murvegg tegnet i margen og én regel: «Alt som ikke er tillatt, er forbudt.» Noen har føyd til: «Inkludert deg.»",
            .value = 1, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "iptables -j drop" 
        },
        { 
            .id = "item_page_nmap",
            .name = "løs side (nmap)",
            .description = "En skriveroppgave full av IP-adresser, med to av dem sirklet inn og «hvorfor svarer DEN?» skrevet ved siden av.",
            .value = 1, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "nmap" 
        },
        { 
            .id = "item_page_chroot",
            .name = "løs side (chroot)",
            .description = "Et ark brettet til en liten boks. Det står «IKKE ÅPNE» på innsiden av lokket. Utenpå står det ingenting.",
            .value = 6, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "chroot" 
        },
        { 
            .id = "item_page_sudo_sandwich",
            .name = "løs side (sudo make me a sandwich)",
            .description = "En tegneserierute revet ut av en bok. Den ene personen sier: «Lag en sandwich.» Den andre: «Lag den selv.» Så: «sudo.» Så: «Okay.»",
            .value = 4, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "sudo make me a sandwich" 
        },
        { 
            .id = "item_page_locate",
            .name = "løs side (locate)",
            .description = "En utskrift av en søkeindeks. Nederst: «Sist oppdatert: for lenge siden.» Den lukter støv og gammel toner.",
            .value = 4, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "locate" 
        },
        { 
            .id = "item_page_git_revert",
            .name = "løs side (git revert)",
            .description = "En side fra en retrospektiv, der noen har skrevet «Vi skulle ha reverta på mandag» med stadig større bokstaver.",
            .value = 12, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "git revert" 
        },
        { 
            .id = "item_page_fork_bomb",
            .name = "løs side (fork bomb)",
            .description = "Et ark med bare tretten tegn skrevet midt på. Papiret har blitt litt varmt, og det vokser stadig flere identiske ark ut av stabelen.",
            .value = 12, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "fork bomb" 
        },
        { 
            .id = "item_page_rubber_duck",
            .name = "løs side (rubber duck debugging)",
            .description = "En side med en tegning av en gummiand og teksten: «Den dømmer deg ikke. Den finner bare feilen mens du snakker.»",
            .value = 10, 
            .currency = "MB", 
            .type = "spellpage", 
            .teachesSpell = "rubber duck debugging" 
        },
        {
            .id = "item_page_regex_sanitize",
            .name = "løs side (regex sanitize)",
            .description = "Et krøllete ark dekket av kryptiske tegn som ^[a-zA-Z0-9_]+$. I margen står det med rød tusj: 'ALDRI stol på input fra brukeren – spesielt ikke hvis han heter Bobby.'",
            .value = 6,
            .currency = "MB",
            .type = "spellpage",
            .teachesSpell = "regex sanitize"
        },
        {
            .id = "item_page_nice_20",
            .name = "løs side (nice -n -20)",
            .description = "En gulnet man-page som har ligget sammenkrøllet bak spiralen i vareautomaten siden 1998. I margen har en utslitt sysadmin skrevet: «Når CPU-en er full og kalenderen koker, er det bare én prosess som får slippe foran i køen.»",
            .value = 10,
            .currency = "MB",
            .type = "spellpage",
            .teachesSpell = "nice -n -20"
        },
        {
            .id = "item_page_kill_Stop",
            .name = "løs side (kill -STOP)",
            .description = "Et krøllete ark med bare én kommando skrevet midt på siden: kill -STOP. I margen har noen tilføyd med rød tusj: «Pauser prosessene. Pauser ikke panikken.» Papiret er litt varmt å ta i.",
            .value = 9,
            .currency = "MB",
            .type = "spellpage",
            .teachesSpell = "kill -STOP"
        },


        // ====== ARKIV-SKROT ======
        { 
            .id = "item_punch_card",
            .name = "hullkort",     //Kunne vært kult å gjøre noe med dette også. En hullkortleser et sted...
            .description = "Et hullkort med et mønster som sikkert betyr noe. Alle som kunne lese det er pensjonert, flyttet til hytta, eller begge deler.",
            .value = 40, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_document_folder",
            .name = "dokumentmappe", 
            .description = "En forvitret mappe merket «final_v2_NY_ENDELIG». Inni ligger ett ark med teksten «Se vedlegg».",
            .value = 30, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_floppy_disk",
            .name = "diskett", 
            .description = "Rommer 1,44 MB. Etiketten sier «PRIVAT – IKKE SLETT». Du er ganske sikker på at den ikke har vært lesbar siden Clinton.",
            .value = 300, 
            .currency = "kB", 
            .type = "lore" 
        },
        { 
            .id = "item_zip_disk",
            .name = "zip-disk", 
            .description = "En 100 MB zip-disk merket «Click of Death». Å sette den i en maskin er en beslutning du bare angrer på én gang.",
            .value = 1, 
            .currency = "MB", 
            .type = "junk" 
        },
        { 
            .id = "item_stapler",
            .name = "stiftemaskin", 
            .description = "En rusten stiftemaskin i tung stål. Den har holdt sammen flere prosjekter enn noen prosjektleder.",
            .value = 25, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_employee_badge_1999",
            .name = "ansattkort", 
            .description = "Et utløpt ansattkort fra 1999. Bildet viser en smilende mann med bart. Navnet er overstrøket, og noen har skrevet «IKKE LENGER ANSATT (LYKKE TIL)».",
            .value = 80, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_archive_binder",
            .name = "arkivperm", 
            .description = "En tung perm merket «KUN FOR INTERNT BRUK». Den lander med et dunk som kan høres i tre etasjer. Perfekt til kasting.",
            .value = 120, 
            .currency = "kB", 
            .type = "junk",
            .damageDiceSides = 6, 
            .damageDiceCount = 1, 
            .damageType = "bludgeoning",
            .throwable = true,
            .throwHitText = "Permen treffer med et dumpt «THUD», og en liten sky av støv og utdaterte rutiner stiger opp." 
        },
        { 
            .id = "item_phone_book_1988",
            .name = "telefonkatalog", 
            .description = "Oslo, 1988. Tung, støvete og full av folk som ikke bor der lenger. Egner seg bedre som slagvåpen enn som oppslagsverk.",
            .value = 250, 
            .currency = "kB", 
            .type = "junk",
            .damageDiceSides = 8, 
            .damageDiceCount = 1, 
            .damageType = "bludgeoning",
            .throwable = true,
            .throwHitText = "Katalogen treffer med et dunk som slår luften ut av alle som noen gang har ønsket seg et telefonnummer." 
        },
        { 
            .id = "item_shredder_bag",
            .name = "makuleringspose", 
            .description = "En klar plastpose full av remser. Med tid og tålmodighet kunne du nesten satt sammen igjen hva som sto der. Det har du ikke.",
            .value = 20, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_vhs_cassette",
            .name = "vhs-kassett", 
            .description = "Merket «Opplæring i brannsikkerhet (1992)». Du føler deg plutselig mistenkelig skyldig i noe.",
            .value = 200, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_backup_tape_2009",
            .name = "sikkerhetskopi", 
            .description = "En båndkassett merket «BACKUP (IKKE SLETT)». Datoen er 2009. Ingen vet hva som ligger på den, og ingen tør å spørre.",
            .value = 500, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_rubber_stamp_approved",
            .name = "gummistempel", 
            .description = "Et gummistempel med teksten «GODKJENT». Trolig det mektigste våpenet i enhver byråkratisk organisasjon.",
            .value = 400, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_org_chart",
            .name = "organisasjonskart", 
            .description = "Et kaffeflekket organisasjonskart der alle rapporterer til seg selv. Øverst står det «DIREKTØR». Under står det «DIREKTØR». Så «DIREKTØR».",
            .value = 150, 
            .currency = "kB", 
            .type = "junk" 
        },
        { 
            .id = "item_post_it_note",
            .name = "post-it", 
            .description = "En gul lapp med teksten «Husk backup!». Skrevet i 2006. Ingen husket.",
            .value = 10, 
            .currency = "kB", 
            .type = "junk" 
        }
    };
}  // namespace

const std::vector<item>& itemList() {
    return itemDatabase;
}

const item* findItemTemplate(const std::string& query) {
    std::string key = toLowerNorwegian(trimCopy(query));
    const auto& list = itemList();

    // 1. ID match
    for (const auto& it : list) {
        if (!it.id.empty() && toLowerNorwegian(it.id) == key) return &it;
    }
    // 2. Name match
    for (const auto& it : list) {
        if (toLowerNorwegian(it.name) == key) return &it;
    }
    // 3. Alias match
    for (const auto& it : list) {
        for (const auto& alias : it.aliases) {
            if (toLowerNorwegian(alias) == key) return &it;
        }
    }
    return nullptr;
}

bool itemExists(const std::string& query) {
    return findItemTemplate(query) != nullptr;
}

item getItem(const std::string& query) {
    if (const item* found = findItemTemplate(query)) {
        item copy = *found;
        Loc::applyToItem(copy);
        if (copy.id == "item_coffee_mug" || toLowerNorwegian(copy.name) == "kaffekopp") {
            applyRandomCoffeeCupVariant(copy);
        }
        return copy;
    }

    std::cerr << "[DEBUG] Advarsel: Fant ikke item '" << query << "' i itemDatabase!\n";
    return item{
        .id = "undefined",
        .name = "undefined (" + query + ")",
        .description = "En merkelig glitch i virkeligheten. Noen har stavet et item-navn feil i koden.",
        .value = 0,
        .currency = "kB",
        .type = "junk"
    };
}

void inspectItem(const item& it) {
    std::string titleColor = ui::CYAN;
    std::string rarityLabel;

    const bool isCoffeeMug = (it.id == "item_coffee_mug" || toLowerNorwegian(it.name) == "kaffekopp");

    if (isCoffeeMug) {
        if (it.isExplosiveCup || it.value >= 10000) {
            titleColor = ui::RED;
            rarityLabel = Loc::str("ui.inspect.rarity_mythic", " [MYTISK]");
        } else if (it.value >= 5000) {
            titleColor = ui::YELLOW;
            rarityLabel = Loc::str("ui.inspect.rarity_legendary", " [LEGENDARISK]");
        } else if (it.value >= 1500) {
            titleColor = ui::MAGENTA;
            rarityLabel = Loc::str("ui.inspect.rarity_rare", " [SJELDEN]");
        } else if (it.value > 500) {
            titleColor = ui::GREEN;
            rarityLabel = Loc::str("ui.inspect.rarity_uncommon", " [UVANLIG]");
        } else {
            titleColor = ui::GRAY;
            rarityLabel = Loc::str("ui.inspect.rarity_common", " [VANLIG]");
        }
    }

    std::cout << "\n" << titleColor << ui::BOLD << "=== " << toUpperNorwegian(it.name) << rarityLabel << " ===" << ui::RESET << "\n";
    std::cout << it.description << "\n";

    if (it.type == "consumable") {
        std::cout << "\n" << Loc::str("ui.inspect.nutrition_header", "[Næringsinnhold & Bivirkninger]") << "\n";

        std::string formula = std::to_string(it.effectDiceCount) + "d" + std::to_string(it.effectDiceSides);
        if (it.effectFlatBonus > 0) {
            formula += " + " + std::to_string(it.effectFlatBonus);
        }

        switch (it.effect) {
            case itemEffect::healHp:
                std::cout << "  * " << Loc::fmt("ui.inspect.heal_hp", "Helse-boost:    +{formula} HP", {{"formula", formula}}) << "\n";
                std::cout << "  * " << Loc::str("ui.inspect.heal_caffeine", "Koffein:        160mg (Godkjent av arbeidsmiljøloven)") << "\n";
                break;

            case itemEffect::restoreMana:
                std::cout << "  * " << Loc::fmt("ui.inspect.mana_boost", "Fokus-boost:    +{formula} Mana", {{"formula", formula}}) << "\n";
                std::cout << "  * " << Loc::str("ui.inspect.mana_sugar", "Sukker:         0 g (Ren utvikler-magi)") << "\n";
                break;

            case itemEffect::caffeineRush:
                std::cout << "  * " << Loc::fmt("ui.inspect.caffeine_rush", "Energi-sjokk:   +{formula} HP + [Koffeinsjokk] (3 runder)", {{"formula", formula}}) << "\n";
                std::cout << "  * " << Loc::str("ui.inspect.caffeine_warn", "Advarsel:       Kan føre til ukontrollert refaktorering av produksjonskode.") << "\n";
                break;

            case itemEffect::sugarCrash:
                std::cout << "  * " << Loc::fmt("ui.inspect.sugar_crash", "Risiko:         -{formula} HP (Matforgiftning)", {{"formula", formula}}) << "\n";
                std::cout << "  * " << Loc::str("ui.inspect.sugar_exp", "Utløpsdato:     Uleselig (trolig fra forrige kvartal)") << "\n";
                break;

            case itemEffect::focusBoost:
                std::cout << "  * " << Loc::fmt("ui.inspect.focus_boost", "Fokus-boost:    +{formula} Mana + [Hyperfokus] (+2 på magi i 3 runder)", {{"formula", formula}}) << "\n";
                std::cout << "  * " << Loc::str("ui.inspect.focus_side", "Bivirkning:     Tunnel-syn og plutselig trang til å refaktorere hele kodebasen.") << "\n";
                break;

            case itemEffect::firewallBoost:
                std::cout << "  * " << Loc::str("ui.inspect.firewall_sec", "Sikkerhet:      Aktiverer [Brannmur-skjold] (+2 AC i 3 runder)") << "\n";
                std::cout << "  * " << Loc::str("ui.inspect.firewall_enc", "Kryptering:     256-bit AES (Godkjent av SecOps)") << "\n";
                break;

            default:
                std::cout << "  * " << Loc::str("ui.inspect.unknown_effect", "Effekt:         Ukjent kjemisk sammensetning") << "\n";
                break;
        }
    }
    else if (it.type == "weapon") {
        std::cout << "\n" << Loc::str("ui.inspect.specs_header", "[Spesifikasjoner]") << "\n";
        std::cout << "  * " << Loc::fmt("ui.inspect.damage", "Skade:         {count}d{sides} ({type})",
            {{"count", std::to_string(it.damageDiceCount)}, {"sides", std::to_string(it.damageDiceSides)}, {"type", it.damageType}}) << "\n";

        if (it.extraDiceCount > 0) {
            std::cout << "  * " << Loc::fmt("ui.inspect.bonus_damage", "Bonusskade:    {count}d{sides} ({type})",
                {{"count", std::to_string(it.extraDiceCount)}, {"sides", std::to_string(it.extraDiceSides)}, {"type", it.extraDamageType}});
            if (isCoffeeMug && !it.isFilled) {
                std::cout << Loc::str("ui.inspect.requires_hot_coffee", " [Krever varm kaffe]");
            }
            std::cout << "\n";
        }
        if (it.throwable) {
            std::cout << "  * " << Loc::str("ui.inspect.throwable", "Egenskap:     Kastbar (engangs i kamp)") << "\n";
        }
        if (it.maxAmmo > 0) {
            std::cout << "  * " << Loc::fmt("ui.inspect.ammo", "Ammunisjon:    {ammo}/{max} skudd (bruk 'lad' for å fylle på)",
                {{"ammo", std::to_string(it.ammo)}, {"max", std::to_string(it.maxAmmo)}}) << "\n";
        }
        if (isCoffeeMug) {
            std::string filledText = Loc::fmt("ui.inspect.cup_filled_with", "Fylt med {contents}", {{"contents", it.contents}});
            std::string emptyText  = Loc::str("ui.inspect.cup_empty", "Tom");
            std::cout << "\n" << ui::CYAN << Loc::str("ui.inspect.cup_header", "[Kopp-egenskaper]") << ui::RESET << "\n";
            std::cout << "  * " << Loc::str("ui.inspect.cup_status", "Status:        ")
                      << (it.isFilled ? (std::string(ui::YELLOW) + filledText + ui::RESET)
                                      : (std::string(ui::GRAY) + emptyText + ui::RESET))
                      << "\n";
            std::cout << "  * " << Loc::str("ui.inspect.cup_base", "Base-effekt:   7 HP + CON-bonus (når fylt med kaffe)") << "\n";
            if (it.bonusHeal > 0) {
                std::cout << "  * " << Loc::str("ui.inspect.cup_bonus_label", "Kopp-bonus:    ")
                          << ui::GREEN << Loc::fmt("ui.inspect.cup_bonus_hp", "+{hp} HP ekstra ved kaffe", {{"hp", std::to_string(it.bonusHeal)}}) << ui::RESET << "\n";
            }
            if (it.bonusMana > 0) {
                std::cout << "  * " << Loc::str("ui.inspect.cup_bonus_label", "Kopp-bonus:    ")
                          << ui::MAGENTA << Loc::fmt("ui.inspect.cup_bonus_mana", "+{mana} Mana ved kaffe", {{"mana", std::to_string(it.bonusMana)}}) << ui::RESET << "\n";
            }
            if (it.isExplosiveCup) {
                std::cout << "  * " << Loc::str("ui.inspect.cup_special_label", "Spesial:       ")
                          << ui::RED << ui::BOLD << Loc::str("ui.inspect.cup_explosive",
                              "Trykkbeholder! Ekstremt eksplosiv dersom den fylles med dobbel espresso.") << ui::RESET << "\n";
            }
        }
    }

    else if (it.type == "armour" || it.type == "shield") {
        std::cout << "\n" << Loc::str("ui.inspect.specs_header", "[Spesifikasjoner]") << "\n";
        std::cout << "  * " << Loc::fmt("ui.inspect.ac_bonus", "Rustningsbonus: +{ac} AC",
            {{"ac", std::to_string(it.acBonus)}}) << "\n";
        std::string slotKey = "ui.slots.unknown";
        switch (it.equipSlot) {
            case 1: slotKey = "ui.slots.head"; break;
            case 2: slotKey = "ui.slots.body"; break;
            case 3: slotKey = "ui.slots.arms"; break;
            case 4: slotKey = "ui.slots.legs"; break;
            case 5: slotKey = "ui.slots.shield"; break;
        }
        std::cout << "  * " << Loc::fmt("ui.inspect.equip_slot", "Plassering:     {slot}",
            {{"slot", Loc::str(slotKey, "Ukjent")}}) << "\n";
    }

    if (it.isQuestItem) {
        std::cout << "\n  * " << Loc::str("ui.inspect.quest_status", "Status:    Viktig gjenstand (kan ikke kastes/selges)") << "\n";
    } else if (it.value > 0) {
        if (it.type != "consumable" && it.type != "weapon" && it.type != "armour" && it.type != "shield") {
            std::cout << "\n";
        }
        std::cout << "  * " << Loc::fmt("ui.inspect.market_value", "Markedsverdi:  {val} {curr}",
            {{"val", std::to_string(it.value)}, {"curr", it.currency}}) << "\n";
    }
    std::cout << "=========================\n";
}

namespace {
std::string canonicalItemKey(const std::string& query) {
    if (const item* tmpl = findItemTemplate(query)) {
        return toLowerNorwegian(tmpl->id.empty() ? tmpl->name : tmpl->id);
    }
    return toLowerNorwegian(trimCopy(query));
}
} // namespace

const Recipe* findRecipe(const std::string& itemA, const std::string& itemB) {
    std::string a = canonicalItemKey(itemA);
    std::string b = canonicalItemKey(itemB);

    for (const auto& r : recipeDatabase) {
        std::string r1 = canonicalItemKey(r.ingredient1);
        std::string r2 = canonicalItemKey(r.ingredient2);

        if ((a == r1 && b == r2) || (a == r2 && b == r1)) {
            return &r;
        }
    }
    return nullptr;
}

const std::vector<Recipe>& recipeList() {
    return recipeDatabase;
}

const Recipe* findRecipeByResult(const std::string& resultName) {
    std::string wanted = canonicalItemKey(resultName);
    for (const auto& r : recipeDatabase) {
        if (canonicalItemKey(r.resultItem) == wanted) {
            return &r;
        }
    }
    return nullptr;
}

bool fillContainer(item& it, const std::string& liquid) {
    if (!it.isContainer) return false;
    if (it.emptyDescription.empty()) {
        it.emptyDescription = it.description;
    }

    const std::string lowLiq = toLowerNorwegian(trimCopy(liquid));

    if (lowLiq == "dobbel espresso" || lowLiq == "double espresso") {
        it.isFilled = true;
        it.contents = Loc::str("ui.fill.contents_espresso", "dobbel espresso");

        if (it.isExplosiveCup) {
            it.description = it.emptyDescription + "\n" + Loc::str("ui.fill.explosive_desc",
                "[ADVARSEL] Den er breddfull av overtrykksatt dobbel espresso! Væsken koker uten varme og utgjør en akutt eksplosjonsfare (1d2 bludgeoning + 3d8 Fire/Force-skade ved kast).");
            it.extraDiceCount = 3;
            it.extraDiceSides = 8;
            it.extraDamageType = "Force";
            it.throwFilledText = Loc::str("ui.fill.explosive_throw",
                "KABOOM!! Den trykksatte doble espressoen detonerer i en sky av glovarm kaffedamp og porselenssplinter!");
            it.throwAcReduction = 3;
            it.throwAcReductionText = Loc::str("ui.fill.explosive_ac",
                "Fienden er fullstendig desorientert og dekket av kokende kaffegrut!");
            it.destroyOnThrow = true;
            it.breakChancePercent = 100;
            it.dotName = "Burning";
            it.dotTurns = 2;
            it.dotDiceCount = 1;
            it.dotDiceSides = 6;
            it.dotDamageType = "fire";
        } else {
            it.description = it.emptyDescription + "\n" + Loc::fmt("ui.fill.espresso_desc",
                "Den er fylt med kruttsterk dobbel espresso! (1d{sides} bludgeoning + 1d6 acid).",
                {{"sides", std::to_string(it.damageDiceSides)}});
            it.extraDiceCount = 1;
            it.extraDiceSides = 6;
            it.extraDamageType = "Acid";
            it.throwFilledText = Loc::str("ui.fill.espresso_throw",
                "SPLÆSJ! Glovarm dobbel espresso treffer rett i fjeset!");
        }
        return true;
    }

    if (lowLiq == "kaffe" || lowLiq == "coffee") {
        it.isFilled = true;
        it.contents = Loc::str("ui.fill.contents_coffee", "kaffe");
        it.description = it.emptyDescription + "\n" + Loc::fmt("ui.fill.coffee_desc",
            "Den er fylt med lett svidd, glovarm, beksvart og etsende trakterkaffe! (1d{sides} bludgeoning + 1d4 acid).",
            {{"sides", std::to_string(it.damageDiceSides)}});
        it.extraDiceSides = 4;
        it.extraDiceCount = 1;
        it.extraDamageType = "Acid";
        it.throwFilledText = Loc::str("ui.fill.coffee_throw",
            "PLASK! Koppen var full av glovarm kontorkaffe!");
        it.throwAcReduction = 2;
        it.throwAcReductionText = Loc::str("ui.fill.coffee_ac",
            "Gulvet blir såpeglatt av kaffesølet!");
        return true;
    }

    if (lowLiq == "vann" || lowLiq == "water") {
        it.isFilled = true;
        it.contents = Loc::str("ui.fill.contents_water", "vann");
        it.description = it.emptyDescription + "\n" + Loc::str("ui.fill.water_desc",
            "Den er fylt med lunkent springvann.");
        it.extraDiceSides = 0;
        it.extraDiceCount = 0;
        it.extraDamageType = "";
        return true;
    }

    return false;
}

void emptyContainer(item& it) {
    const item base = getItem(it.id.empty() ? it.name : it.id);

    it.isFilled = false;
    it.contents = base.contents;
    it.description = it.emptyDescription.empty() ? base.description : it.emptyDescription;
    it.extraDiceSides = base.extraDiceSides;
    it.extraDiceCount = base.extraDiceCount;
    it.extraDamageType = base.extraDamageType;
    it.throwFilledText = base.throwFilledText;
    it.throwAcReduction = base.throwAcReduction;
    it.throwAcReductionText = base.throwAcReductionText;
    it.destroyOnThrow = base.destroyOnThrow;
    it.breakChancePercent = base.breakChancePercent;
    it.dotName = base.dotName;
    it.dotTurns = base.dotTurns;
    it.dotDiceCount = base.dotDiceCount;
    it.dotDiceSides = base.dotDiceSides;
    it.dotDamageType = base.dotDamageType;
}
