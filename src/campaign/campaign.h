#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <QObject>
#include <memory>

#include "world/map.h"
#include "campaign/player.h"
#include "mechanics/ruleset/ruleset.h"


class Campaign : public QObject
{
    Q_OBJECT
public:
    explicit Campaign(QObject *parent = nullptr);

    //ruleset
    const Ruleset& GetRuleset() const;
    void SetRuleset(std::unique_ptr<Ruleset> newRuleset);

private:
    Map map;
    QList<Player*> players;
    std::string name;
    std::string description;
    std::unique_ptr<Ruleset> ruleset;

signals:

    //ruleset
    void RulesetChanged();

};

#endif // CAMPAIGN_H
