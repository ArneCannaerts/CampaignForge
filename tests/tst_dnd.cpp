// Vereiste 53: test-driven development (test plan or unit tests)
// Unit tests met Qt Test voor de regels van het spel, zonder vensters. Elke private slot is een test.
// Uitvoeren: in Qt Creator via Tools > Tests > Run All Tests, of met "ctest --test-dir build".

#include <QTemporaryDir>
#include <QTest>
#include <filesystem>
#include <memory>
#include <stdexcept>

#include "campaign/campaign.h"
#include "inventory/consumable.h"
#include "inventory/droptable.h"
#include "inventory/inventory.h"
#include "inventory/weapon.h"
#include "mechanics/dice/diceroll.h"
#include "mechanics/ruleset/dnd5eruleset.h"
#include "persistence/cforgestorage.h"
#include "world/map.h"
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
