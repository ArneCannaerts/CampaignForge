#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include <QObject>
#include <memory>
#include <vector>

#include "world/map.h"
#include "campaign/player.h"
#include "mechanics/ruleset/ruleset.h"
#include "character/characterfactory.h"

class Quest;

class Campaign : public QObject
{
    Q_OBJECT
public:
    explicit Campaign(QObject *parent = nullptr);
    ~Campaign();   // defined in the cpp so Quest can stay forward declared here

    //name and description
    const std::string& GetName() const;
    void SetName(const std::string& newName);   // must not be empty
    const std::string& GetDescription() const;
    void SetDescription(const std::string& text);

    //map
    Map& GetMap();
    const Map& GetMap() const;

    //ruleset
    const Ruleset& GetRuleset() const;
    void SetRuleset(std::unique_ptr<Ruleset> newRuleset);

    //quests (the campaign owns every quest, others only hold a reference)
    Quest& AddQuest(std::unique_ptr<Quest> q);
    const std::vector<std::unique_ptr<Quest>>& GetQuests() const;

    //characters (the campaign owns every character, created through the CharacterFactory
    //with this campaign's ruleset so they start with valid health)
    PlayerCharacter& CreatePlayerCharacter(CharacterRace race, CharacterClass characterClass);
    NPC& CreateNPC(CharacterRace race, CharacterClass characterClass);
    Enemy& CreateEnemy(CharacterRace race, CharacterClass characterClass);
    const std::vector<std::unique_ptr<Character>>& GetCharacters() const;

    //players
    Player& AddPlayer(std::unique_ptr<Player> p);
    void AddPlayer(std::vector<std::unique_ptr<Player>> p); //only works when players are empty
    const std::vector<std::unique_ptr<Player>>& GetPlayers() const;

private:
    Map map;
    std::vector<std::unique_ptr<Player>> players;
    std::string name;
    std::string description;
    // Vereiste 6: useful and correct object composition (explain why)
    // Object composition (owns): de Campaign is eigenaar van zijn actieve ruleset via unique_ptr.
    // Er is altijd precies een eigenaar en de ruleset wordt automatisch verwijderd met de
    // Campaign.
    std::unique_ptr<Ruleset> ruleset;
    std::vector<std::unique_ptr<Quest>> quests;
    std::vector<std::unique_ptr<Character>> characters;

signals:

    //ruleset
    void RulesetChanged();

};

#endif // CAMPAIGN_H
