
# CampaignForge Roadmap

This roadmap tracks the development of CampaignForge. The project is being built incrementally: establish the core data model first, then design the full class structure, introduce ruleset-driven behaviour, tighten the class hierarchies and ownership, and finally connect these systems to combat and the campaign editor UI.

## 1. Core project structure

- [x] Establish the Qt/CMake project
- [x] Organize source files by domain
- [x] Create the initial character classes
- [x] Create the campaign and player classes
- [x] Create the world model (maps, locations and POIs)
- [x] Add character stats using an enum-indexed stat container
- [x] Add a dice utility using `<random>`

## 2. Inventory and item system

- [x] Create the `Item` base class
- [x] Create the `Inventory` class
- [x] Store polymorphic items by `ItemID`
- [x] Add the `Weapon` class
- [x] Add the `Armor` class
- [x] Add the `Consumable` class
- [x] Add the `Material` class
- [x] Add the `Equipment` class
- [x] Organize shared inventory enums
- [ ] Add automated tests for inventory ownership, insertion, lookup and removal

## 3. Class design

- [x] Draw a UML class diagram of the entire planned project, including classes that do not exist yet (`Ruleset`, `Loadout`, `Effect`, `DiceRoll`, `Encounter`, `Dungeon`, `Area`).
- [x] Mark abstract classes and pure virtual functions.
- [x] Show visibility (`-` private, `#` protected, `+` public) on attributes and operations.
- [x] Distinguish inheritance, composition (owns), aggregation (refers to) and dependency (uses), with multiplicities.
- [x] Include the shared enums.
- [ ] Keep the diagram up to date whenever the design changes.

## 4. Ruleset system

### Requirements

Core classes must be able to ask for rule results (modifiers, XP thresholds, armor class) without knowing which ruleset is active or how it calculates them.

- [x] Define an abstract `Ruleset` interface.
- [x] Implement D&D 5e as the default ruleset (`DnD5eRuleset`).
- [x] Move the stat modifier calculation out of `CharacterStat` into the ruleset.
- [x] Add XP thresholds, maximum level and level-up rewards to the ruleset.
- [x] Add armor class and initiative calculations to the ruleset.
- [x] Allow a campaign to own and switch its active ruleset.
- [x] Add a `DiceRoll` value class (count, die, bonus; e.g. `2d6+1`) built on `Dice`.
- [ ] Investigate a data-driven `CustomRuleset` without changing the core campaign data model.

## 5. Character progression and data validation

### Requirements

The progression foundation must let a character retain their progression state without embedding D&D-specific progression rules directly into the `Character` class. Every class protects its own data so it can never be in an invalid state.

#### Character data

- [x] Store a character's name.
- [x] Store the current character level.
- [x] Store accumulated experience points (XP).
- [x] Define safe default values for level and XP.
- [x] Prevent invalid values, such as a level below the minimum or negative XP.
- [x] Use the standard D&D 5e classes and races.
- [x] Let level and XP change only through `GainXP` and `LevelUp` (no `SetLevel`/`SetXP`).

#### Health

- [x] Store current health and maximum health.
- [x] Provide getters and setters for current and maximum health.
- [x] Add a damage method that reduces current health.
- [x] Add a healing method that restores health without exceeding maximum health.
- [x] Prevent health from dropping below zero or exceeding maximum health.
- [x] Provide an alive-state check.

#### Stats and modifiers

- [x] Keep the six ability scores in the existing `CharacterStat` class.
- [x] Provide a way to request a stat modifier.
- [x] Request modifiers through the active ruleset instead of `CharacterStat`.
- [x] Validate stat values (range given by the ruleset).

#### Experience and level-ups

- [x] Add experience to a character.
- [x] Provide a way to check whether the character qualifies for a level-up.
- [x] Add a level-up operation.
- [x] Keep XP thresholds and level-up rewards configurable by the active ruleset.
- [x] Avoid hardcoding the D&D 5e XP table into `Character`.

#### Items and inventory

- [x] Set the item ID once through the constructor and remove `SetID` (an ID is the inventory's map key and must not change after insertion).
- [x] Remove `SetType`; the item type follows from the item's class.
- [x] Add a `const` overload of `Inventory::GetItem` that returns `const Item*`.
- [x] Add `Inventory::TakeItem` to move an item out of an inventory without copying.
- [x] Validate item properties: no negative weight, value, damage, range, uses, duration or required hands.
- [x] Validate `Inventory::SetMaxWeight`.
- [x] Remove the duplicate equip API (`SetEquipped` next to `Equip`/`Unequip`) from `Equipment`.

#### Completion criteria

- [x] A character can be created with valid default progression values.
- [x] Damage, healing and death-state behaviour work and respect health limits.
- [x] XP can be added and level-up eligibility can be checked.
- [x] The progression code does not require the core `Character` class to know D&D-specific rules.
- [x] No setter accepts a value that breaks the object's rules.
- [x] The project builds successfully after the progression changes.

## 6. Character and world hierarchies

- [x] Give a new character valid starting health from the active ruleset (it currently starts at 0 HP, so `IsAlive()` is false).
- [x] Give `PlayerCharacter` its own data (backstory, inspiration).
- [x] Give `NPC` its own data (role, `Attitude`: friendly, neutral, hostile).
- [x] Give `Enemy` its own data (challenge rating, XP reward, damage immunities).
- [x] Stop `Biome` from inheriting `POI`: a biome is a region that POIs lie in, not a point of interest.
- [x] Make `Biome` its own base class with an `Area` (replaces `Location`; rename `coordinate` to `Coordinate`).
- [x] Give `Forest` and `Mountains` their own values (travel cost, encounter chance).
- [x] Add `Dungeon` next to `City` and `Castle`, and give each POI type its own data (residents, ruler, enemies).
- [x] Remove any subclass that ends up with no distinct data or behaviour.

## 7. Item, character and world behaviour

- [x] Give items a shared summary (`GetSummary()`) that each item type extends with its own details.
- [x] Let weapons, armor and equipment report that they can be equipped.
- [x] Replace `UseItem()` with `Use(Character& target, const Ruleset& rules)`.
- [x] Add an `Effect` hierarchy (`HealEffect`, `DamageEffect`, `StatModifierEffect`) that applies itself to a character.
- [x] Let characters describe themselves and decide who they are hostile to (player characters vs enemies, NPCs by attitude).
- [x] Add `TakeDamage(const DamageInstance&)` with enemy-specific immunities.
- [x] Let biomes report travel cost and encounter chance, and POIs a description and whether it is safe to rest.
- [x] Avoid `ItemType` switches and `dynamic_cast` where a virtual function can do the job.

## 8. Ownership and character equipment management

#### Ownership

- [x] Replace the raw owning pointers in `Map` (`QList<POI*>`) with `std::unique_ptr`, and let the map own its biomes too.
- [x] Replace the raw owning pointers in `Campaign` (`QList<Player*>`) with `std::unique_ptr`.
- [x] Let the campaign own a roster of all characters; `Player` refers to its player character instead of containing one by value.
- [x] Let a `Consumable` own its effects and a `Weapon` own its damage `DiceRoll`.

#### Equipment slots

- [x] Add a character-side `Loadout` for equipment slot management.
- [x] Keep armor slots separate from general equipment slots.
- [x] Allow armor and equipment to be worn simultaneously when their slot systems do not conflict (for example, a chestplate and a backpack).
- [x] Ensure equipped-item references point to items owned by the character's inventory rather than storing duplicate item objects.
- [x] Move the equipped state from `Equipment` to the `Loadout`.
- [x] Prevent two items from occupying the same slot within the same slot system.
- [x] Respect armor requirements and two-handed weapons.
- [x] Handle unequipping and removing an equipped item from the inventory safely.

## 9. Shared base classes

- [x] Keep shared data and validation in `Item` and `Character`; do not duplicate it in subclasses.
- [x] Keep data members `private`; use `protected` only for helpers subclasses really need.
- [x] Decide which classes need to be a `QObject`: anything that can affect the UI (`Campaign`, `Character`, `Map`) stays one and emits signals for it (e.g. `HealthChanged`); every other class is a plain class.

## 10. Abstract base classes

- [x] Make `Ruleset` a pure interface.
- [x] Make `Item` abstract (`GetType()` pure virtual).
- [x] Make `Character` abstract (`GetSummary()` and `IsHostileTo()` pure virtual).
- [x] Make `Effect` abstract (`Apply()` and `Describe()` pure virtual).
- [x] Make `Biome` abstract (`TravelCostMultiplier()` and `EncounterChance()` pure virtual).
- [x] Make `POI` abstract (`Describe()` and `IsSafeToRest()` pure virtual).

## 11. Virtual functions

- [x] Give `Item::GetSummary()`, `IsEquippable()` and `Use()` a sensible default that subclasses override.
- [x] Give `Character::TakeDamage()` a default (armor resistance from the loadout) that `Enemy` extends.
- [x] Give `Ruleset::RollInitiative()` a default (d20 + DEX modifier) that rulesets may override.
- [x] Give every class deleted through a base pointer a virtual destructor (`Item`, `Effect`, `Ruleset`, `Biome`, `POI`).
- [x] Mark every override with `override`.
- [x] Never call virtual functions from constructors or destructors.

## 12. Code quality review

- [x] Check the code against the UML diagram and update whichever is out of date.
- [x] Check every class follows the rule of 0 (prefer `unique_ptr` and the defaults) or the rule of 5.
- [x] Check const-correctness of all getters.
- [x] Take strings by `const std::string&` or move them in setters.
- [x] Rename confusing types (`CharacterStats` enum vs `CharacterStat` class).
- [x] Make sure no pointer to an equipped or removed item can dangle.

## 13. Combat system

- [x] Define the basic attack flow.
- [x] Add an `Encounter` that refers to the participating characters without owning them.
- [x] Connect weapons to dice-based damage.
- [x] Apply damage types, armor resistances and enemy immunities.
- [x] Add armor and defensive calculations through the active ruleset.
- [x] Add initiative and turn order.
- [x] Add saving throws and other combat checks.
- [x] Add class abilities and spells with an action, a bonus action and a limited number of uses until the next rest.
- [x] Add advantage and disadvantage, conditions, surprise and death saves.

## 14. Campaign editor and persistence

- [x] Build the main campaign-management workflow.
- [x] Connect the world model to the UI.
- [x] Add character and NPC management screens.
- [x] Add inventory and equipment views.
- [x] Add campaign save/load functionality.
- [x] Decide on a persistent data format and versioning strategy. (.cforge JSON file, no version number for now)
- [x] Add a guided editor for standard and custom campaigns, with templates that can be edited again.
- [x] Let players join a campaign with a new or imported character.
- [x] Add drops with a percentage chance to enemies and places.
- [x] Add a play screen (places, searching, resting, talking) that saves after every action.
- [x] Add a fight screen on top of `Encounter`, with XP, level-ups and loot.
- [ ] Let the damage, armor and effects of an item be edited after it is added (name, icon, description, weight and value can be edited).
- [x] Let the creator draw biomes on a parchment map and put places on it, and show that map to the players.
- [x] Close biomes along the edge of the map, fill empty space, and generate random biomes.
- [x] Give the program an inn theme.
- [x] Add icons for items, characters and places, and let the creator upload their own.
- [x] Pick an item category first when adding an item.
- [x] Add groups of enemies with an amount per enemy.
- [x] Let places lie inside other places (an inn in a village, a chamber in ruins).
- [x] Add a prologue with text and a video.
- [x] Give every place its own map, with the buildings, rooms and enemies inside it.
- [x] Put enemies and groups on the map itself.
- [x] Let the creator upload their own map, for the world and for the inside of a place.
- [x] Generate characters from the names of the players.
- [x] Let templates and saved campaigns be deleted.
- [x] Show the characters: drawn portraits, a party that is always on screen, and fights as a scene with visible dice.
- [x] Let the creator set the start location, in a place or in the wild.
- [x] Let the players travel over the map, with events and ambushes on the way.
- [x] Add skill checks for searching, sneaking, scaring off and asking for help.
- [x] Give places a description and NPCs a greeting.
- [x] Show every message, choice and form inside the game window, without flashing windows.
- [x] Give the pages the look of a D&D book: stat blocks for enemies and NPCs, and a real character sheet.
- [x] Make the world live: time of day, weather, travellers, people who react to what the players did.
- [x] Play in rounds for a group: talk about it, a game leader who decides, and a turn for every player.
- [x] Let the group split up, with everybody in their own place.
- [x] Read out what happens on a big page in the middle of the screen.
- [x] Give the world main roads (safe, with toll), dirt paths and wilderness, drawn by the creator, and let the players choose their route.
- [x] Hide places until the players explore, accept a quest or find a map, with hints and question marks on the map.
- [x] Describe every place when the players enter it, also when the creator wrote nothing.
- [x] Give the group gold: from quests, fights and discoveries, for the toll.
- [ ] Test the whole workflow on Windows.

## 15. Later features

- [x] Quest and objective management (main quest, side quests; defeat someone, obtain an item, search a place, return to the giver)
- [x] Dialogue (greeting, quests, rumours, asking for help)
- [ ] Let the creator write their own dialogue options
- [x] Travel and random encounters (using the travel cost and encounter chance of the biomes)
- [ ] Let the creator write their own travel events
- [ ] Spend and earn gold in shops (now it is only for the toll)
- [x] Spell and ability systems (a simple version, 3 per class)
- [ ] Crafting recipes and material requirements
- [ ] Campaign sharing and export
- [ ] Additional rulesets and customization tools

---

## Development principles

- Prefer small, focused feature branches created from `Development`.
- Keep restructuring commits separate from functionality changes.
- Keep core data separate from ruleset-specific behaviour.
- Add specialized subclasses only when they need distinct data or behaviour.
- Make ownership explicit: a value member or `unique_ptr` owns, a raw pointer or reference only observes.
- Update this roadmap and the UML diagram as milestones are completed or priorities change.
