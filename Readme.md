
# CampaignForge

CampaignForge is a C++/Qt application for creating and managing tabletop RPG campaigns. It is designed as a general-purpose campaign builder, with D&D 5e serving as the initial/default ruleset. The long-term goal is to support custom rulesets without tying the core campaign and character data to one system.

## Current progress

The project is currently focused on building the core data model before expanding the user interface and gameplay systems.

### Core structure
- Character hierarchy: `Character`, `PlayerCharacter`, `NPC` and `Enemy`
- Campaign structure: `Campaign` and `Player`
- World structure: `Map`, `Location`, `POI`, `Biome`, `Forest`, `Mountains`, `City` and `Castle`
- Character stats stored through `CharacterStat` and `CharacterStats`
- The standard D&D 5e classes and races
- Dice rolling using the C++ `<random>` library, plus `DiceRoll` for dice expressions such as `2d6+1`

### Ruleset system

Game rules live in a ruleset instead of in the characters and items themselves:
- `Ruleset` is an abstract interface: stat modifiers and valid stat ranges, XP thresholds, maximum level, proficiency bonus, health per level, armor class and initiative
- `DnD5eRuleset` implements the standard D&D 5e rules and is the default for every campaign
- Each `Campaign` owns its active ruleset and can switch it
- Characters ask the ruleset for rule results, so `Character` contains no D&D-specific numbers

### Character progression

- Level and XP change only through `GainXP` and `LevelUp`; XP thresholds and health gained per level come from the active ruleset
- Stats are set and changed through the ruleset, which rejects values outside its range
- Current and maximum health, damage, healing and alive-state checks that respect health limits

### Inventory and items

- `Item` is an abstract base class: each item type reports its own type, and an item's ID is set once through its constructor
- `Inventory` owns its items by `ItemID` through `std::unique_ptr`, with read-only access on a `const` inventory and `TakeItem` to move an item out without copying
- `Weapon`, `Armor`, `Consumable`, `Material` and `Equipment` as specialized item classes
- Every item setter rejects invalid values, such as negative weight or damage
- Shared inventory enums, plus damage and character-stat enums where needed

More advanced behaviour, such as applying consumable effects, resolving damage and managing equipped slots on a character, will be developed in later systems.

### Next development focus: Character and world hierarchies

The next milestone gives every subclass its own purpose:
- `PlayerCharacter`, `NPC` and `Enemy` get their own data, such as backstory, attitude and challenge rating
- New characters start with valid health from the active ruleset
- `Biome` stops inheriting from `POI`: a biome is a region that points of interest lie in
- `Forest`, `Mountains`, `City`, `Castle` and a new `Dungeon` get their own data

See [ROADMAP.md](ROADMAP.md) for the planned milestones and requirements.

## Class diagram

The UML class diagram of the entire planned project, including classes that do not exist yet (such as `Loadout`, `Effect`, `Encounter` and `Dungeon`). It shows the target design, not only the current code; names and signatures that already exist match the code.

The diagram is split into one panel per area of the design. A class that belongs to another panel appears there as an empty box, so relationships between panels stay visible. Click the image to open it at full size.

[![CampaignForge planned class diagram](docs/planned_classes.png)](docs/planned_classes.png)

- Source: [docs/planned_classes.puml](docs/planned_classes.puml) (PlantUML)
- The notation (abstract classes, pure virtual functions, visibility, composition, aggregation and dependency) is explained in the legend panel.

To regenerate the PNG after changing the `.puml`, run this from the project root (needs Node.js 18+ and Windows PowerShell):

```text
node docs/tools/render_diagram.js
```

The script sends each panel to the PlantUML server at plantuml.com, checks it for syntax errors (reporting the line in `planned_classes.puml`), and stitches the panels together with [docs/tools/stitch.ps1](docs/tools/stitch.ps1). Each `' ====` section header in the `.puml` becomes part of a panel; a new section has to be added to the panel list at the top of [docs/tools/render_diagram.js](docs/tools/render_diagram.js).

## Technical stack

- **Language:** C++
- **Application framework:** Qt 6 (Core and Widgets)
- **Build system:** CMake
- **Random number generation:** C++ standard library `<random>`
- **Class diagram:** PlantUML

## Project structure

The source code is grouped by domain:

```text
docs/               # UML class diagram (PlantUML source and rendered PNG)
└── tools/          # Script that renders the diagram to PNG
src/
├── campaign/       # Campaign and player data
├── character/      # Characters and character stats
├── inventory/      # Inventory, items and item types
├── mechanics/      # Game mechanics: dice and rulesets
└── world/          # Maps, locations and points of interest
```

## Design goals

- Keep campaign, world and character data separate from ruleset-specific calculations: characters ask the active `Ruleset` instead of containing D&D numbers.
- Every class protects its own data: members are private, setters validate their input, and values such as level and XP only change through operations that keep the object consistent.
- Make ownership explicit: a value member or `std::unique_ptr` owns, a raw pointer or reference only observes.
- Use composition where an object owns another domain object, such as a character owning its stats and inventory, or a campaign owning its ruleset.
- Use polymorphism for specialized items stored together in an inventory, and for rulesets that can be swapped per campaign.
- Add a subclass only when it has its own data or behaviour.
- Keep the core model extensible so additional rulesets and campaign types can be added later.

## Building

Open the project in Qt Creator with the root `CMakeLists.txt`, configure it with a Qt 6.5+ kit, and build the `dnd` target.

## Project status

CampaignForge is under active development. The current priority is the underlying class structure and game-data model. The D&D 5e ruleset and character progression are in place; a complete campaign-building workflow, combat and custom rulesets are not yet available.
