# CampaignForge

CampaignForge is a C++/Qt desktop application for creating and playing tabletop RPG campaigns with a group. You build a campaign in the editor, and then play it together on one computer. The program uses the rules of D&D 5e; other rulesets can be added through the `Ruleset` class.

## What you can do

- **Create a campaign:** draw lands and roads on a map, and add places, people, monsters, quests, puzzles and treasure. You can use your own pictures as maps. A standard campaign uses ready-made options; in a custom campaign you also make your own items and enemies.
- **Play a campaign:** every player creates or imports a character. The group plays in rounds: a game leader decides where everybody goes, and then every player gets a turn.
- **Travel and explore:** choose between main roads, dirt paths and the wilderness, and discover hidden places. Some places only appear on the map when you explore, finish a quest, solve a puzzle or talk to the right person.
- **Solve puzzles:** riddles, symbol locks, things in the right order, lights and cut-up pictures.
- **Fight:** turn-based combat with dice, class abilities, conditions and death saves.
- **Save and continue:** a campaign is saved after every action.
- **Share:** export a character, campaign or playthrough and import it on another computer, see [Exporting and importing](#exporting-and-importing).

## Included campaigns

| Campaign | Players | What to expect |
|---|---|---|
| *The Bell of Mirefield* | 2 to 4 | A short adventure for one evening |
| *The Drowned Crown* | 2 to 6 | A long story in six chapters, with 91 places on the world map, cities and dungeons with their own maps, 33 quests and 29 puzzles |

*The Drowned Crown* is mostly a showcase but fully playable if you don't want to create your own just yet: it is there to show what is possible with the campaign builder. Open it with **Edit campaign** to see how everything in it is set up.

Eight ready-made characters are waiting under **Import character**, so you can start right away. Enemies get more or less health depending on the number of players.

## Exporting and importing

**Export** makes a `.zip` of one character, campaign or playthrough, with the pictures and videos you added to it. Files that come with the game are not included.

| What | Export and import it under | Folder in the zip |
|---|---|---|
| Character | **My characters** (you can also import one when adding a player) | `saves/characters` |
| Campaign | **Start new campaign** or **Edit campaign** | `saves/templates` |
| Playthrough | **Continue campaign** | `saves/campaigns` |

- **Export:** click **Export** next to it and choose where to save the zip.
- **Import:** click **Import** on the same screen and choose the zip. Nothing you already have is replaced: a file with the same name gets a number.
- **Without the import button:** unzip into the project folder (the one that contains `saves/` and `assets/`). Unlike **Import**, unzipping can overwrite files with the same name.

## Installing the program

You don't need Qt to play. Download `CampaignForge-Setup.exe` from the [releases page](https://github.com/arnecannaerts/campaignforge/releases) and run it on Windows (64-bit). To build the program yourself, see [Building the project](#building-the-project).

## Requirements

Every link goes to the comment in the code that explains how the requirement is applied. Requirements 1 and 20 are explained in this readme.

| Nr. | Requirement | Where |
|---|---|---|
| 1 | UML diagram of the entire planned project | [Class diagram](#class-diagram), [docs/planned_classes.puml](docs/planned_classes.puml) |
| 2 | useful and correct abstraction (explain why) | [character.cpp:33](src/character/character.cpp#L33), [ruleset.h:17](src/mechanics/ruleset/ruleset.h#L17) |
| 3 | useful and correct encapsulation (explain why) | [character.cpp:229](src/character/character.cpp#L229), [character.h:139](src/character/character.h#L139), [loadout.h:47](src/character/loadout.h#L47), [item.cpp:66](src/inventory/item.cpp#L66), [item.h:107](src/inventory/item.h#L107) |
| 4 | useful and correct inheritance (explain why) | [weapon.h:33](src/inventory/weapon.h#L33), [dnd5eruleset.h:12](src/mechanics/ruleset/dnd5eruleset.h#L12), [cforgestorage.h:12](src/persistence/cforgestorage.h#L12), [city.h:9](src/world/city.h#L9), [enemyspot.h:9](src/world/enemyspot.h#L9), [forest.h:9](src/world/forest.h#L9), [interior.h:33](src/world/interior.h#L33) |
| 5 | useful and correct polymorphism (explain why) | [campaign.cpp:103](src/campaign/campaign.cpp#L103), [character.cpp:370](src/character/character.cpp#L370), [loadout.h:30](src/character/loadout.h#L30), [inventory.h:41](src/inventory/inventory.h#L41) |
| 6 | useful and correct object composition (explain why) | [campaign.h:181](src/campaign/campaign.h#L181), [character.h:145](src/character/character.h#L145), [encounter.h:24](src/combat/encounter.h#L24), [inventory.h:45](src/inventory/inventory.h#L45), [biome.h:88](src/world/biome.h#L88) |
| 7 | useful and correct base class | [character.h:33](src/character/character.h#L33), [item.h:47](src/inventory/item.h#L47) |
| 8 | useful and correct abstract base class | [item.h:87](src/inventory/item.h#L87), [ruleset.h:21](src/mechanics/ruleset/ruleset.h#L21), [campaignstorage.h:13](src/persistence/campaignstorage.h#L13), [biome.h:12](src/world/biome.h#L12), [poi.h:21](src/world/poi.h#L21) |
| 9 | useful and correct virtual function | [character.h:118](src/character/character.h#L118), [consumable.h:42](src/inventory/consumable.h#L42), [item.h:61](src/inventory/item.h#L61), [ruleset.cpp:22](src/mechanics/ruleset/ruleset.cpp#L22), [ruleset.h:63](src/mechanics/ruleset/ruleset.h#L63), [ruleset.h:71](src/mechanics/ruleset/ruleset.h#L71), [forest.h:20](src/world/forest.h#L20) |
| 10 | no mistake in object-oriented programming | [inventory.cpp:78](src/inventory/inventory.cpp#L78), [item.h:55](src/inventory/item.h#L55), [ruleset.h:30](src/mechanics/ruleset/ruleset.h#L30), [campaignstorage.h:20](src/persistence/campaignstorage.h#L20), [biome.h:78](src/world/biome.h#L78) |
| 11 | clean main (i.e. nothing in the main that should be in a class) | [main.cpp:10](src/main.cpp#L10) |
| 12 | no globals, but statics if needed | [panel.cpp:20](src/ui/panel.cpp#L20) |
| 13 | correct protections (for header files) | [item.h:1](src/inventory/item.h#L1) |
| 15 | separate header files | [diceroll.h:12](src/mechanics/dice/diceroll.h#L12) |
| 20 | working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC) | [Building the project](#building-the-project) |
| 21 | at least 2 default constructors | [inventory.cpp:9](src/inventory/inventory.cpp#L9), [map.cpp:10](src/world/map.cpp#L10) |
| 22 | at least 2 parameterized constructors | [item.cpp:8](src/inventory/item.cpp#L8), [diceroll.cpp:7](src/mechanics/dice/diceroll.cpp#L7) |
| 23 | at least 2 copy constructors | [consumable.h:19](src/inventory/consumable.h#L19), [inventory.h:17](src/inventory/inventory.h#L17) |
| 24 | at least 2 destructors | [mainwindow.cpp:117](mainwindow.cpp#L117), [panel.cpp:34](src/ui/panel.cpp#L34) |
| 25 | member initialization in constructors (the stuff behind a colon) | [diceroll.cpp:10](src/mechanics/dice/diceroll.cpp#L10) |
| 26 | constructor forwarding | [quest.h:61](src/campaign/quest.h#L61) |
| 27 | useful proven (dynamic) polymorphism | [consumable.cpp:76](src/inventory/consumable.cpp#L76) |
| 28 | useful usage of "this" (if the code does not work without it) | [character.cpp:169](src/character/character.cpp#L169) |
| 29 | useful member function | [inventory.cpp:28](src/inventory/inventory.cpp#L28) |
| 30 | default values in function definition | [diceroll.h:18](src/mechanics/dice/diceroll.h#L18) |
| 31 | useful member variabel | [inventory.h:48](src/inventory/inventory.h#L48) |
| 32 | useful getters and setters for member variables | [campaign.h:50](src/campaign/campaign.h#L50) |
| 33 | correct usage of inline function | [uihelpers.h:20](src/ui/uihelpers.h#L20) |
| 34 | useful template function or class | [uihelpers.h:87](src/ui/uihelpers.h#L87) |
| 35 | useful friend function or class | [diceroll.h:33](src/mechanics/dice/diceroll.h#L33) |
| 36 | everything in one or more self-made useful namespace(s) | [main.cpp:7](src/main.cpp#L7) |
| 37 | 2 useful unsigned chars or other better usage of memory efficient type | [droptable.h:14](src/inventory/droptable.h#L14), [equipment.h:42](src/inventory/equipment.h#L42), [dice.h:7](src/mechanics/dice/dice.h#L7) |
| 38 | at least 4 useful const references for variables | [encounter.cpp:258](src/combat/encounter.cpp#L258), [encounter.cpp:312](src/combat/encounter.cpp#L312), [cforgestorage.cpp:118](src/persistence/cforgestorage.cpp#L118), [cforgestorage.cpp:390](src/persistence/cforgestorage.cpp#L390) |
| 39 | at least 4 useful const references for functions | [campaign.h:53](src/campaign/campaign.h#L53), [campaign.h:57](src/campaign/campaign.h#L57), [inventory.h:20](src/inventory/inventory.h#L20), [cforgestorage.h:19](src/persistence/cforgestorage.h#L19) |
| 40 | 2 useful and correct smart pointers | [campaign.h:185](src/campaign/campaign.h#L185), [inventory.h:51](src/inventory/inventory.h#L51) |
| 41 | dynamic memory allocation (new) | [mainwindow.cpp:52](mainwindow.cpp#L52) |
| 42 | dynamic memory removing (delete or kill children) | [mainwindow.cpp:122](mainwindow.cpp#L122) |
| 43 | 2 useful (modern) call-by-references | [consumable.cpp:68](src/inventory/consumable.cpp#L68), [route.cpp:21](src/world/route.cpp#L21) |
| 44 | useful string class usage (c++ functionality) | [diceroll.cpp:59](src/mechanics/dice/diceroll.cpp#L59) |
| 45 | useful container class | [inventory.h:54](src/inventory/inventory.h#L54) |
| 46 | useful usage of nullptr | [campaign.cpp:270](src/campaign/campaign.cpp#L270) |
| 47 | useful usage of (modern) file-I/O | [cforgestorage.cpp:824](src/persistence/cforgestorage.cpp#L824) |
| 48 | useful exception handling | [cforgestorage.cpp:1635](src/persistence/cforgestorage.cpp#L1635) |
| 49 | useful usage of a lambda function | [loadout.cpp:105](src/character/loadout.cpp#L105) |
| 51 | useful Qt class (self made) | [panel.h:13](src/ui/panel.h#L13) |
| 52 | useful usage of signals/slots | [mainwindow.cpp:102](mainwindow.cpp#L102) |
| 53 | test-driven development (test plan or unit tests) | [tst_dnd.cpp:1](tests/tst_dnd.cpp#L1) |
| 54 | solve bug ticket (with pull request or commit message issue link and issue branch) | [issue #1](https://github.com/ArneCannaerts/CampaignForge/issues/1) |
| 55 | report a bug ticket on another project | [AudioVisual issue #6](https://github.com/DriesWillekens/AudioVisual/issues/6) |
| 56 | meaningful usage of a GUI (not just a screen that shows some text and a textfield) | [mapview.h:32](src/ui/mapview.h#L32) |
| 58 | useful (non trivial) usage of an external library (not Qt) | [cforgestorage.cpp:48](src/persistence/cforgestorage.cpp#L48) |
| 60 | a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above) | [mapview.h:35](src/ui/mapview.h#L35) |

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
3. Finish the installation. You don't need any extra Qt modules: the project uses Qt Core and Qt Widgets, plus Qt's private zip classes (`GuiPrivate`) for exporting.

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

## Making the installer

The installer is made with [Inno Setup 6](https://jrsoftware.org/isinfo.php). Run these commands in the Qt terminal, in the project folder:

```text
cmake -S . -B build/release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build build/release
cmake --install build/release --prefix build/dist
```

Then open `installer/campaignforge.iss` in Inno Setup and choose **Build > Compile**. The result is `build/installer/CampaignForge-Setup.exe`. Every campaign in `saves/templates` goes into the installer.

## Running the tests

The unit tests check the game rules (dice, drop chances, inventory, routes, puzzles, quests and saving) with Qt Test. They are in `tests/tst_dnd.cpp`.

* **Qt Creator:** build the project, then choose **Tools > Tests > Run All Tests**.
* **Command line:** after building, run `ctest --test-dir build --output-on-failure` in the same Qt terminal.

## Class diagram

**Vereiste 1: UML diagram of the entire planned project**
Het diagram van het volledige project staat in [docs/planned_classes.puml](docs/planned_classes.puml).

The UML class diagram shows the whole project: the campaign and saving, characters, items, rules, combat, the world, the screens and the widgets. Classes marked `<<planned>>` are not built yet.

The diagram is split into one panel per area of the design. A class that belongs to another panel appears there as an empty box, so relationships between panels stay visible. Click the image to open it at full size.

[![CampaignForge class diagram](docs/planned_classes.png)](docs/planned_classes.png)

- Source: [docs/planned_classes.puml](docs/planned_classes.puml) (PlantUML)
- The notation (abstract classes, pure virtual functions, visibility, composition, aggregation and dependency) is explained in the legend panel.

To regenerate the PNG after changing the `.puml`, run this from the project root (needs Node.js 18+ and Windows PowerShell):

```text
node docs/tools/render_diagram.js
```

The script sends each panel to the PlantUML server at plantuml.com, checks it for syntax errors (reporting the line in `planned_classes.puml`), and stitches the panels together with [docs/tools/stitch.ps1](docs/tools/stitch.ps1). Each `' ====` section header in the `.puml` becomes part of a panel; a new section has to be added to the panel list at the top of [docs/tools/render_diagram.js](docs/tools/render_diagram.js).

## Technical stack

- **Language:** C++
- **Application framework:** Qt 6 (Core and Widgets, and Qt's private zip classes for exporting)
- **Build system:** CMake
- **Random number generation:** C++ standard library `<random>`
- **Save files:** JSON (`.cforge`), with nlohmann/json
- **Class diagram:** PlantUML

## Project structure

The source code is grouped by domain:

```text
assets/             # Images, icons, maps and fonts
docs/               # UML class diagram (PlantUML source and rendered PNG)
installer/          # Inno Setup script for the Windows installer
saves/              # Templates, saved campaigns and characters
tests/              # Unit tests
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
└── world/          # Map, lands, places, roads, puzzles and time
```

## Credits

The icons come from [game-icons.net](https://game-icons.net) (CC BY 3.0). The licenses are next to the files, in `assets/icons` and `assets/fonts`.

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
