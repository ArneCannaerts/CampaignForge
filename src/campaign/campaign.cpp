#include "campaign/campaign.h"
#include <stdexcept>
#include "mechanics/ruleset/dnd5eruleset.h"

Campaign::Campaign(QObject *parent)
    : QObject{parent},
    ruleset{std::make_unique<DnD5eRuleset>()}   // every campaign starts as standard 5e
{
}

//ruleset
const Ruleset& Campaign::GetRuleset() const
{
    return *ruleset;   // dereference: hand out the object, not the owning pointer
}

void Campaign::SetRuleset(std::unique_ptr<Ruleset> newRuleset)
{
    if (!newRuleset)
    {
        throw std::invalid_argument("A campaign must always have a ruleset");
    }
    ruleset = std::move(newRuleset);   // unique_ptr can't be copied, only moved
    emit RulesetChanged();
}