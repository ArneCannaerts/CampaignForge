#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <QObject>
#include <memory>
#include <vector>

#include "world/map.h"
#include "campaign/player.h"
#include "mechanics/ruleset/ruleset.h"

class Quest;

class Campaign : public QObject
{
    Q_OBJECT
public:
    explicit Campaign(QObject *parent = nullptr);
    ~Campaign();   // defined in the cpp so Quest can stay forward declared here

    //ruleset
    const Ruleset& GetRuleset() const;
    void SetRuleset(std::unique_ptr<Ruleset> newRuleset);

    //quests (the campaign owns every quest, others only hold a reference)
    Quest& AddQuest(std::unique_ptr<Quest> q);
    const std::vector<std::unique_ptr<Quest>>& GetQuests() const;

private:
    Map map;
    QList<Player*> players;
    std::string name;
    std::string description;
    // Vereiste 6: useful and correct object composition (explain why)
    // Object composition (owns): de Campaign is eigenaar van zijn actieve ruleset via unique_ptr.
    // Er is altijd precies een eigenaar en de ruleset wordt automatisch verwijderd met de
    // Campaign.
    std::unique_ptr<Ruleset> ruleset;
    std::vector<std::unique_ptr<Quest>> quests;

signals:

    //ruleset
    void RulesetChanged();

};

#endif // CAMPAIGN_H
