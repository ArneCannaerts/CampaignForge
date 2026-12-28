# CampaignForge

CampaignForge is a C++/Qt desktop application for creating and playing tabletop RPG campaigns with a group. You build a campaign in the editor, and then play it together on one computer. The program uses the rules of D&D 5e; other rulesets can be added through the `Ruleset` class.

## What you can do

- **Create a campaign:** draw lands and roads on a map, and add places, people, monsters, quests and treasure. A standard campaign uses ready-made options; in a custom campaign you also make your own items and enemies.
- **Play a campaign:** every player creates or imports a character. The group plays in rounds: a game leader decides where everybody goes, and then every player gets a turn.
- **Travel and explore:** choose between main roads, dirt paths and the wilderness, and discover hidden places.
- **Fight:** turn-based combat with dice, class abilities, conditions and death saves.
- **Save and continue:** a campaign is saved after every action.

The campaign *The Bell of Mirefield* is included, so you can play right away.

## Building the project

**Vereiste 20: working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC)**
De stappen hieronder gaan uit van een PC waarop nog niets staat: Git en Qt installeren, het project clonen en bouwen met Qt Creator of met CMake in de terminal.

These steps start from a Windows 10 or 11 PC without any development tools.

### 1. Install Git

Download [Git for Windows](https://git-scm.com/download/win) and install it with the default options.

### 2. Install Qt

1. Download the [Qt Online Installer](https://www.qt.io/download-qt-installer) for open source use. It asks for a free Qt account.
2. Choose a custom installation and select:
   - under **Qt**: version **6.5 or newer**, with **MinGW 64-bit**
   - under **Build Tools** (or **Developer and Designer Tools**): **MinGW 64-bit**, **CMake** and **Ninja**
   - **Qt Creator**
3. Finish the installation. You don't need any extra Qt modules: the project only uses Qt Core and Qt Widgets.

The other library, [nlohmann/json](https://github.com/nlohmann/json), is already in `third_party/`.

### 3. Get the code

```text
git clone https://github.com/arnecannaerts/campaignforge.git
```

### 4. Build and run with Qt Creator

1. Choose **File > Open File or Project** and open `CMakeLists.txt` in the project folder.
2. Select the kit **Desktop Qt 6.x MinGW 64-bit** and click **Configure Project**.
3. Click the green **Run** button (Ctrl+R). Qt Creator builds the target `dnd` and starts it. The first build takes a few minutes.

### Building without Qt Creator

Open the terminal that Qt installs in the start menu (**Qt 6.x (MinGW 64-bit)**), so the compiler and the Qt libraries can be found. Go to the project folder and run the commands below. Change the version in the path to the one you installed. If the terminal can't find `cmake`, add `C:\Qt\Tools\CMake_64\bin` to the PATH.

```text
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build build
build\dnd.exe
```

### If something goes wrong

| Problem | Solution |
|---|---|
| CMake can't find Qt6 | Select a kit with Qt 6.5 or newer, or check the path after `-DCMAKE_PREFIX_PATH` |
| The program starts with a message about a missing `Qt6...dll` | Start it from Qt Creator or from the Qt terminal |
| A new source file or icon isn't found | Run CMake again: **Build > Run CMake** |
| Strange errors after pulling a new version | Delete the `build` folder and configure the project again |

Don't move or delete the project folder after building: the program reads and writes its campaigns in `saves/` inside that folder.

## Running the tests

The unit tests check the game rules (dice, drop chances, inventory, routes and saving) with Qt Test. They are in `tests/tst_dnd.cpp`.

* **Qt Creator:** build the project, then choose **Tools > Tests > Run All Tests**.
* **Command line:** after building, run `ctest --test-dir build --output-on-failure` in the same Qt terminal.

## Class diagram

**Vereiste 1: UML diagram of the entire planned project**
Het diagram van het geplande project staat in [docs/planned_classes.puml](docs/planned_classes.puml).

The UML class diagram shows the core of the project: characters, items, rules, combat, the world and the campaign. It was made as the design for these classes, so the newest classes and the screens are not in it yet.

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
- **Save files:** JSON (`.cforge`), with nlohmann/json
- **Class diagram:** PlantUML

## Project structure

The source code is grouped by domain:

```text
assets/             # Images, icons and fonts
docs/               # UML class diagram (PlantUML source and rendered PNG)
saves/              # Templates, saved campaigns and characters
third_party/        # nlohmann/json
src/
├── campaign/       # Campaign, players and quests
├── character/      # Characters, stats and enemy groups
├── combat/         # Fights, damage and abilities
├── content/        # Ready-made items, enemies, events and texts
├── effect/         # What potions and other consumables do
├── inventory/      # Inventory, items and drops
├── mechanics/      # Dice, skill checks and rulesets
├── persistence/    # Saving and loading
├── ui/             # The screens
└── world/          # Map, lands, places, roads and time
```

## Design goals

- Keep campaign, world and character data separate from ruleset-specific calculations: characters ask the active `Ruleset` instead of containing D&D numbers.
- Every class protects its own data: members are private, setters validate their input, and values such as level and XP only change through operations that keep the object consistent.
- Make ownership explicit: a value member or `std::unique_ptr` owns, a raw pointer or reference only observes.
- Use composition where an object owns another domain object, such as a character owning its stats and inventory, or a campaign owning its ruleset.
- Use polymorphism for specialized items stored together in an inventory, and for rulesets that can be swapped per campaign.
- Add a subclass only when it has its own data or behaviour.
- Keep the core model extensible so additional rulesets and campaign types can be added later.

## Project status

The editor, the game and saving all work. See [ROADMAP.md](ROADMAP.md) for what is finished and what is planned.
