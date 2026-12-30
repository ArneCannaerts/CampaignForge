// Vereiste 53: test-driven development (test plan or unit tests)
// Unit tests met Qt Test voor de regels van het spel, zonder vensters. Elke private slot is een test.
// Uitvoeren: in Qt Creator via Tools > Tests > Run All Tests, of met "ctest --test-dir build".

#include <QTemporaryDir>
#include <QTest>
#include <filesystem>
#include <memory>
#include <stdexcept>

#include "world/dungeon.h"
#include "world/forest.h"
#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "content/defaultoptions.h"
#include "content/shops.h"
#include "world/shop.h"
#include "character/npc.h"
#include "inventory/consumable.h"
#include "inventory/droptable.h"
#include "inventory/inventory.h"
#include "inventory/weapon.h"
#include "mechanics/ruleset/customruleset.h"
#include "mechanics/dice/diceroll.h"
#include "mechanics/ruleset/dnd5eruleset.h"
#include "persistence/transfer.h"
#include <private/qzipreader_p.h>
#include "persistence/cforgestorage.h"
#include "world/city.h"
#include "world/map.h"
#include "world/puzzle.h"
#include "world/route.h"

using namespace cforge;

class TestDnd : public QObject
{
    Q_OBJECT

private slots:
    void diceRollHasTheRightRange()
    {
        const DiceRoll roll{2, DiceTypes::D6, 3};
        QCOMPARE(roll.ToString(), std::string("2d6+3"));
        QCOMPARE(roll.Min(), 5);
        QCOMPARE(roll.Max(), 15);
        for (int i = 0; i < 200; i++)
        {
            const int result = roll.Roll();
            QVERIFY(result >= 5 && result <= 15);
        }
        QCOMPARE((2 * roll).ToString(), std::string("4d6+3"));   // a critical hit
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, DiceRoll(0, DiceTypes::D6));
    }

    void dropChanceIsBetweenOneAndHundred()
    {
        DropTable drops;
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, drops.Add(1, 0));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, drops.Add(1, 101));
        drops.Add(1, 100);
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, drops.Add(1, 50));   // only once
        QCOMPARE(drops.Roll().size(), 1u);
    }

    void copiedInventoryHasItsOwnItems()
    {
        Inventory original;
        original.SetMaxWeight(10);
        auto sword = std::make_unique<Weapon>(1);
        sword->SetName("Sword");
        sword->SetWeight(3);
        QVERIFY(original.AddItem(std::move(sword)));

        Inventory copy{original};
        QVERIFY(copy.GetItem(1) != nullptr);
        QVERIFY(copy.GetItem(1) != original.GetItem(1));
        copy.RemoveItem(1);
        QVERIFY(original.GetItem(1) != nullptr);
    }

    void inventoryAddsUpTheWeight()
    {
        Inventory inventory;
        QCOMPARE(inventory.CalcWeight(), 0.0f);
        auto anvil = std::make_unique<Weapon>(1);
        anvil->SetName("Anvil");
        anvil->SetWeight(50);
        QVERIFY(inventory.AddItem(std::move(anvil)));
        QCOMPARE(inventory.CalcWeight(), 50.0f);
        auto second = std::make_unique<Weapon>(1);
        QVERIFY(!inventory.AddItem(std::move(second)));   // the ID is already in use
    }

    void mainRoadIsSafeAndCostsToll()
    {
        Map map;
        auto routes = FindRoutes(map, {0, 0}, {300, 0});
        QCOMPARE(routes.size(), 1u);
        QVERIFY(routes[0].best == Way::WILDERNESS);
        QCOMPARE(routes[0].toll, 0);

        map.AddRoad({Way::MAIN_ROAD, {{0, 0}, {100, 0}, {200, 0}, {300, 0}}});
        routes = FindRoutes(map, {0, 0}, {300, 0});
        QCOMPARE(routes.size(), 2u);   // the road and straight through the wild
        QCOMPARE(routes[0].danger, 0.0);
        QCOMPARE(routes[0].toll, 3);
        QVERIFY(routes[0].hours < routes[1].hours);
        QVERIFY(routes[1].danger > 0);
    }

    void puzzleKnowsTheRightAnswer()
    {
        Puzzle riddle(PuzzleKind::RIDDLE);
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, riddle.Check());   // nobody could solve it
        riddle.SetStory("What has a bed but never sleeps?");
        riddle.SetAnswers({"river"});
        riddle.Check();
        QVERIFY(riddle.IsRight({" The River "}));
        QVERIFY(!riddle.IsRight({"lake"}));

        Puzzle order(PuzzleKind::ORDER);
        order.SetStory("Ring the bells.");
        order.SetPieces({"Low", "High"});
        order.SetAnswers({"High", "Low", "High"});
        order.Check();
        QVERIFY(order.IsRight({"High", "Low", "High"}));
        QVERIFY(!order.IsRight({"Low", "High", "High"}));
        order.SetAnswers({"Middle"});   // not one of the pieces
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, order.Check());
    }

    void questWaitsForTheOnesBeforeIt()
    {
        Quest first("First");
        Quest second("Second");
        second.SetAfter({&first});
        QVERIFY(!second.IsAvailable());
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, first.SetAfter({&second}));   // they would wait forever
        first.SetStatus(QuestStatus::COMPLETED);
        QVERIFY(second.IsAvailable());
    }

    void savedStoryLoadsAgain()
    {
        Campaign campaign;
        campaign.SetName("Story");
        campaign.SetRuleset(std::make_unique<DnD5eRuleset>());
        Quest& first = campaign.AddQuest(std::make_unique<Quest>("First", "Text"));
        Quest& second = campaign.AddQuest(std::make_unique<Quest>("Second", "Text"));
        second.SetAfter({&first});
        second.SetStartsByItself(true);
        second.SetEnding("The end.");
        POI& town = campaign.GetMap().AddPoi(std::make_unique<City>("Town", Coordinate{10, 10}, nullptr, 100));
        POI& village = campaign.GetMap().AddPoi(std::make_unique<City>("Village", Coordinate{50, 50}, nullptr, 10));
        Puzzle puzzle(PuzzleKind::LIGHTS);
        puzzle.SetStory("Dark lanterns.");
        puzzle.SetSize(4);
        town.SetPuzzle(puzzle);
        village.HideUntilPuzzle(town);
        NPC& guide = campaign.CreateNPC(CharacterRace::HUMAN, CharacterClass::ROGUE);
        guide.SetName("Guide");
        guide.SetTopics({{"Where is the village?", "Over there.", &village}});
        QVERIFY_THROWS_EXCEPTION(std::logic_error, campaign.RemovePlace(village));   // the guide knows it
        QVERIFY_THROWS_EXCEPTION(std::logic_error, campaign.RemoveQuest(first));

        const QTemporaryDir folder;
        const std::filesystem::path file = folder.filePath("story.cforge").toStdWString();
        const CForgeStorage storage;
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);

        const Quest& next = *loaded->GetQuests().at(1);
        QCOMPARE(next.GetAfter().size(), 1u);
        QCOMPARE(next.GetAfter().front(), loaded->GetQuests().front().get());
        QVERIFY(next.StartsByItself());
        QCOMPARE(next.GetEnding(), std::string("The end."));
        const auto& places = loaded->GetMap().GetPois();
        QVERIFY(places.at(0)->GetPuzzle().has_value());
        QCOMPARE(places.at(0)->GetPuzzle()->GetSize(), 4);
        QCOMPARE(places.at(1)->GetRevealPlace(), places.at(0).get());
        const NPC& npc = dynamic_cast<const NPC&>(*loaded->GetCharacters().front());
        QCOMPARE(npc.GetTopics().size(), 1u);
        QCOMPARE(npc.GetTopics().front().place, places.at(1).get());
    }

    void ownQuestionsAndTravelEventsLoadAgain()
    {
        Campaign campaign;
        campaign.SetName("Own");
        campaign.SetRuleset(std::make_unique<DnD5eRuleset>());
        NPC& guard = campaign.CreateNPC(CharacterRace::HUMAN, CharacterClass::FIGHTER);
        guard.SetName("Guard");
        guard.SetTopics({{"Let us pass?", "Go on.", nullptr, Skill::PERSUASION, 14, "No."}, {"Who are you?", "A guard."}});
        TravelEvent bridge{"Bridge", "It creaks.", Skill::ATHLETICS, 13, "Across.", TravelResult::INSPIRATION,
                           "Splash.", TravelResult::HURT, BiomeKind::SWAMP};
        campaign.SetTravelEvents({bridge});
        bridge.story = "";
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, campaign.SetTravelEvents({bridge}));

        const QTemporaryDir folder;
        const std::filesystem::path file = folder.filePath("own.cforge").toStdWString();
        const CForgeStorage storage;
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);

        const NPC& npc = dynamic_cast<const NPC&>(*loaded->GetCharacters().front());
        QVERIFY(npc.GetTopics().at(0).skill == Skill::PERSUASION);
        QCOMPARE(npc.GetTopics().at(0).needed, 14);
        QCOMPARE(npc.GetTopics().at(0).failure, std::string("No."));
        QVERIFY(!npc.GetTopics().at(1).skill.has_value());
        QCOMPARE(loaded->GetTravelEvents().size(), 1u);
        const TravelEvent& event = loaded->GetTravelEvents().front();
        QCOMPARE(event.title, std::string("Bridge"));
        QCOMPARE(event.needed, 13);
        QVERIFY(event.failure == TravelResult::HURT);
        QVERIFY(event.land == BiomeKind::SWAMP);
    }

    void shopsAreSavedWithTheirWares()
    {
        Campaign campaign;
        campaign.SetName("Shops");
        campaign.SetRuleset(std::make_unique<DnD5eRuleset>());
        const ItemID torch = campaign.AddItem(CreateDefaultItem("Torch", campaign.NextItemID())).GetID();
        QCOMPARE(BuyPrice(*campaign.GetItem(torch)), 1);    // proposed price, never free
        QCOMPARE(SellPrice(*campaign.GetItem(torch)), 0);
        POI& town = campaign.GetMap().AddPoi(std::make_unique<City>("Town", Coordinate{10, 10}, nullptr, 100));
        Shop& stall = static_cast<Shop&>(campaign.GetMap().AddPoi(std::make_unique<Shop>("Stall", Coordinate{5, 5}, nullptr)));
        stall.SetParent(&town);
        stall.SetWares({{torch, 7}});
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, stall.SetWares({{torch, -1}}));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, stall.SetWares({{torch, 1}, {torch, 2}}));
        QVERIFY_THROWS_EXCEPTION(std::logic_error, campaign.RemoveItem(torch));   // the shop sells it

        const QTemporaryDir folder;
        const std::filesystem::path file = folder.filePath("shops.cforge").toStdWString();
        const CForgeStorage storage;
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);
        const auto& places = loaded->GetMap().GetPois();
        QVERIFY(places.at(1)->GetKind() == POIKind::SHOP);
        QCOMPARE(places.at(1)->GetParent(), places.at(0).get());
        const Shop& shop = static_cast<const Shop&>(*places.at(1));
        QCOMPARE(shop.GetWares().size(), 1u);
        QCOMPARE(shop.GetWares().front().item, torch);
        QCOMPARE(shop.GetWares().front().price, 7);
    }

    void recipesAreSaved()
    {
        Campaign campaign;
        campaign.SetName("Crafting");
        campaign.SetRuleset(std::make_unique<DnD5eRuleset>());
        const ItemID wood = campaign.AddItem(CreateDefaultItem("Wood", campaign.NextItemID())).GetID();
        const ItemID bow = campaign.AddItem(CreateDefaultItem("Shortbow", campaign.NextItemID())).GetID();
        campaign.SetRecipes({{bow, {{wood, 3}}}});
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, campaign.SetRecipes({{bow, {}}}));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, campaign.SetRecipes({{bow, {{wood, 0}}}}));
        QVERIFY_THROWS_EXCEPTION(std::logic_error, campaign.RemoveItem(wood));   // a recipe needs it

        const QTemporaryDir folder;
        const std::filesystem::path file = folder.filePath("craft.cforge").toStdWString();
        const CForgeStorage storage;
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);
        QCOMPARE(loaded->GetRecipes().size(), 1u);
        QCOMPARE(loaded->GetRecipes().front().result, bow);
        QCOMPARE(loaded->GetRecipes().front().ingredients.front().item, wood);
        QCOMPARE(loaded->GetRecipes().front().ingredients.front().amount, 3);
    }

    void exportedZipKeepsItsPictures()
    {
        const QTemporaryDir folder;
        const QDir root(folder.path());
        for (const char* name : {"mine/uploads", "mine/maps", "saves/characters", "theirs/uploads", "got", "temp"})
            root.mkpath(name);
        const auto write = [&folder](const QString& name, const QByteArray& bytes)
        {
            QFile file(folder.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(bytes);
        };
        write("mine/uploads/face.png", "picture");
        write("mine/maps/dc-hearth.jpg", "comes with the game");
        write("saves/characters/hero.cfchar", R"({"icon": "uploads/face.png", "mapImage": "maps/dc-hearth.jpg"})");
        const QString zip = folder.filePath("sent.zip");
        ExportFile(folder.filePath("saves/characters/hero.cfchar"), zip, folder.filePath("mine"));

        // the same folders as the project, without what the game already has
        QStringList entries;
        for (const QZipReader::FileInfo& entry : QZipReader(zip).fileInfoList())
            entries.append(entry.filePath);
        entries.sort();
        QCOMPARE(entries, QStringList({"assets/uploads/face.png", "saves/characters/hero.cfchar"}));
        QCOMPARE(QFileInfo(ReadExport(zip, folder.filePath("temp"))).fileName(), QString("hero.cfchar"));

        // on the other computer there is already another face.png, and a file with the same name
        write("theirs/uploads/face.png", "somebody else");
        write("got/hero.cfchar", "{}");
        const QString result = ImportFile(zip, folder.filePath("got"), folder.filePath("theirs"), false);
        QCOMPARE(QFileInfo(result).fileName(), QString("hero (2).cfchar"));
        QFile imported(result);
        QVERIFY(imported.open(QIODevice::ReadOnly));
        QVERIFY(imported.readAll().contains("uploads/face (2).png"));
        QFile picture(folder.filePath("theirs/uploads/face (2).png"));
        QVERIFY(picture.open(QIODevice::ReadOnly));
        QCOMPARE(picture.readAll(), QByteArray("picture"));
    }

    void statRulesAreSaved()
    {
        Campaign campaign;
        campaign.SetName("Stats");
        campaign.SetRuleset(std::make_unique<DnD5eRuleset>());
        campaign.SetStatPoints(35);
        campaign.SetPointsPerLevel(2);
        PlayerCharacter& c = campaign.CreatePlayerCharacter(CharacterRace::HUMAN, CharacterClass::FIGHTER);
        c.SetName("Bram");
        c.SetHasStats(false);
        c.SetStatPoints(4);

        const QTemporaryDir folder;
        const CForgeStorage storage;
        const std::filesystem::path file = folder.filePath("stats.cforge").toStdWString();
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);
        QCOMPARE(loaded->GetStatPoints(), 35);
        QCOMPARE(loaded->GetPointsPerLevel(), 2);

        const std::filesystem::path single = folder.filePath("bram.cfchar").toStdWString();
        QVERIFY(storage.SaveCharacter(c, single));
        const auto again = storage.LoadCharacter(single, campaign.GetRuleset());
        QVERIFY(!again->HasStats());
        QCOMPARE(again->GetStatPoints(), 4);
    }

    void customRulesAreSavedAndUsed()
    {
        CustomRules rules;
        rules.name = "House rules";
        rules.averageStat = 8;
        rules.levelXp = {0, 10, 20};
        rules.criticalFrom = 18;
        rules.hitDie[CharacterClass::FIGHTER] = 20;
        Campaign campaign;
        campaign.SetName("Rules");
        campaign.SetRuleset(std::make_unique<CustomRuleset>(rules));

        const QTemporaryDir folder;
        const CForgeStorage storage;
        const std::filesystem::path file = folder.filePath("rules.cforge").toStdWString();
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);
        const Ruleset& r = loaded->GetRuleset();
        QCOMPARE(r.GetName(), std::string("House rules"));
        QCOMPARE(r.MaxLevel(), 3);
        QCOMPARE(r.StatModifier(12), 2);
        QCOMPARE(r.StatModifier(7), -1);
        QVERIFY(r.IsCriticalHit(18));
        QVERIFY(r.AttackHits(18, 0, 99));
        PlayerCharacter& c = loaded->CreatePlayerCharacter(CharacterRace::HUMAN, CharacterClass::FIGHTER);
        QCOMPARE(r.MaxHealth(c), 21);

        rules.levelXp = {0, 10, 10};
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, CustomRuleset{rules});
    }

    void ownAbilitiesAndPlacesAreSaved()
    {
        CustomRules rules;
        Ability nova;
        nova.name = "Frost Nova";
        nova.kind = AbilityKind::SAVE;
        nova.target = AbilityTarget::ALL_ENEMIES;
        rules.abilities[CharacterClass::WIZARD] = {nova};
        Ability bolt = nova;
        bolt.name = "Fire Bolt";   // replaces the standard one
        rules.abilities[CharacterClass::WIZARD].push_back(bolt);
        rules.removedAbilities[CharacterClass::FIGHTER] = {ClassAbilities(CharacterClass::FIGHTER, 1).front().name};
        Campaign campaign;
        campaign.SetName("Own things");
        campaign.SetRuleset(std::make_unique<CustomRuleset>(rules));
        auto land = std::make_unique<Forest>("Ash", Area({0, 10}, {10, 0}));
        land->SetOwnKind("Ashen waste", 3.0f, 0.5f);
        Biome& biome = campaign.GetMap().AddBiome(std::move(land));
        auto tower = std::make_unique<Dungeon>("Spire", Coordinate{5, 5}, &biome);
        tower->SetOwnKind("Wizard tower", false);
        campaign.GetMap().AddPoi(std::move(tower));

        const QTemporaryDir folder;
        const CForgeStorage storage;
        const std::filesystem::path file = folder.filePath("own.cforge").toStdWString();
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);

        const std::vector<Ability> abilities = loaded->GetRuleset().Abilities(CharacterClass::WIZARD, 1);
        QCOMPARE(abilities.size(), ClassAbilities(CharacterClass::WIZARD, 1).size() + 1);
        QVERIFY(abilities.front().kind == AbilityKind::SAVE);   // Fire Bolt was replaced
        QCOMPARE(loaded->GetRuleset().Abilities(CharacterClass::FIGHTER, 1).size(),
                 ClassAbilities(CharacterClass::FIGHTER, 1).size() - 1);
        const Biome& ash = *loaded->GetMap().GetBiomes().front();
        QCOMPARE(ash.KindName(), std::string("Ashen waste"));
        QCOMPARE(ash.TravelCost(), 3.0f);
        QCOMPARE(ash.Danger(), 0.5f);
        const POI& spire = *loaded->GetMap().GetPois().front();
        QCOMPARE(spire.GetOwnKindName(), std::string("Wizard tower"));
        QVERIFY(!spire.CanRestHere());
    }

    void savedCampaignLoadsAgain()
    {
        Campaign campaign;
        campaign.SetName("Test campaign");
        campaign.SetRuleset(std::make_unique<DnD5eRuleset>());
        campaign.AddGold(12);
        auto potion = std::make_unique<Consumable>(campaign.NextItemID());
        potion->SetName("Potion");
        campaign.AddItem(std::move(potion));
        campaign.GetMap().AddRoad({Way::DIRT_PATH, {{0, 0}, {50, 50}}});

        const QTemporaryDir folder;
        const std::filesystem::path file = folder.filePath("test.cforge").toStdWString();
        const CForgeStorage storage;
        QVERIFY(storage.Save(campaign, file));
        const std::unique_ptr<Campaign> loaded = storage.Load(file);

        QCOMPARE(loaded->GetName(), std::string("Test campaign"));
        QCOMPARE(loaded->GetGold(), campaign.GetGold());
        QCOMPARE(loaded->GetItems().size(), 1u);
        QCOMPARE(loaded->GetMap().GetRoads().size(), 1u);
    }
};

QTEST_GUILESS_MAIN(TestDnd)
#include "tst_dnd.moc"
