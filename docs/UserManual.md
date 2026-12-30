# CampaignForge user manual

CampaignForge is a program for building and playing tabletop role-playing campaigns with a group of friends. One person builds a campaign in the editor. Then the whole group plays it together on one computer, in rounds, with the rules of D&D 5e.

This manual has three parts:

1. [Getting the program](#1-getting-the-program): install it or build it yourself.
2. [Building a campaign](#2-building-a-campaign): everything in the editor.
3. [Playing a campaign](#3-playing-a-campaign): starting a game, rounds, travelling, fights, puzzles and quests.
4. [Sharing campaigns and characters](#4-sharing-campaigns-and-characters): importing and exporting.
5. [Making a campaign with an AI](#5-making-a-campaign-with-an-ai): instructions for an AI assistant.

---

## 1. Getting the program

### Option 1: the installer (easiest)

1. Download `CampaignForge-Setup.exe` from the [releases page](https://github.com/arnecannaerts/campaignforge/releases).
2. Run it on Windows (64-bit). You don't need administrator rights. By default it installs in your *Programs* folder for your own user.
3. Tick **Create a desktop shortcut** if you want one, and finish the setup. The program can start right away.

You don't need Qt or any other tool. The installer includes the campaigns *The Bell of Mirefield* and *The Drowned Crown*, the maps and the eight ready-made characters.

To make the installer yourself, see [Making the installer](../Readme.md#making-the-installer) in the Readme.

### Option 2: build it with Qt Creator

1. Install [Git](https://git-scm.com/download/win) and the [Qt Online Installer](https://www.qt.io/download-qt-installer). In Qt choose version 6.5 or newer with **MinGW 64-bit**, plus **CMake**, **Ninja** and **Qt Creator**.
2. Get the code: `git clone https://github.com/arnecannaerts/campaignforge.git`
3. In Qt Creator choose **File > Open File or Project** and open `CMakeLists.txt`. Select the kit **Desktop Qt 6.x MinGW 64-bit**.
4. Click the green **Run** button. The first build takes a few minutes.

### Option 3: build it in the terminal

Open the Qt terminal from the start menu (**Qt 6.x (MinGW 64-bit)**), go to the project folder and run (change the Qt version in the path to yours):

```text
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build build
build\dnd.exe
```

The full steps and a list of common problems are in the [Readme](../Readme.md#building-the-project).

> When you build from source, don't move or delete the project folder afterwards. The program keeps its campaigns in the `saves` folder inside it.

---

## 2. Building a campaign

### The main menu

When you start the program you see the main menu:

| Button | What it does |
|---|---|
| **Continue campaign** | Opens a game that you already started |
| **Start new campaign** | Starts a game from one of the finished campaigns (templates) |
| **Edit campaign** | Opens a template in the editor |
| **Create campaign** | Makes a new template |
| **Quit** | Closes the program |

On the lists of campaigns every row has a **Delete** button. It asks first and then moves the file to the recycle bin.

### Standard or custom

When you choose **Create campaign**, you pick a kind:

- **Standard:** you build with ready-made options. Items, enemies and NPC roles come from a list, so you can start quickly.
- **Custom:** the same, but every list also has "My own". You can make your own items, enemies and NPC roles.

### The steps of the editor

The editor is a row of numbered tabs. You can click any tab, or use the **Previous** and **Next** buttons at the bottom. The order is a good order to build in:

1. The story
2. Lands
3. Places
4. Roads
5. People
6. Monsters
7. Groups
8. Quests
9. Treasure
10. Crafting
11. On the road
12. Heroes

At the bottom you also find **Back to menu** and the save button (**Create campaign**, or **Save changes** when you are editing). If you go back with unsaved changes, the program asks first. Nothing is saved until you click the save button.

Most tabs show a list on one side (or a map next to it) with the buttons **Add**, **Remove** and **Details**. A short explanation is written at the top of every tab.

### 1. The story

The first tab holds the basics:

- **Name:** also the name of the file, so it has to be unique.
- **Description:** what the campaign is about.
- **Prologue:** a text that the players read when a new game starts.
- **Prologue video:** optional. Paste a link that starts with `https://`, or click **Upload video**. In the game the video opens in the browser or video player of the computer.
- **Main quest:** the quest that ends the campaign. You can pick one you made, or click **New quest** to make one right here. You can also choose it later, once you have made your quests.

### 2. Lands

Here you draw the map of the world. A land is called a *biome*: forest, mountains, caves, jungle, desert, snow, plains, swamp or coast.

- Hold the mouse button and **draw around an area**. When you let go, a form asks for the kind of biome and its name.
- A line from one edge of the map to the other splits the map and fills the *smaller* side.
- **Fill tool:** switch it on and click in an empty spot. The empty space around it becomes a biome.
- **Random biomes:** the program makes a number of biomes for you. They replace the ones you have now, but your places stay.
- **Upload map:** use your own picture as the map. **Standard map** brings the drawn map back. On your own picture the players don't see the biome colours, but they do see the places.
- Select a biome in the list and click **Details** to change its name.

### 3. Places

Click inside a biome to put a place there, or drag a place to move it. A place has to lie inside a biome. The kinds of place on the world map are:

- **City:** has a population.
- **Castle:** has guards and can have a ruler (one of your NPCs).
- **Dungeon:** has a difficulty.
- **Enemies:** a spot where enemies stand, in the wild or anywhere else. They show up with a red edge.

**Every place has its own map.** Select a place and click **Go inside** (or double-click it) to put buildings and rooms in it: an **inn, temple, house, hall, chamber or cellar**, a shop (see below) or enemies. Click **Go back** to return to the map one level up. A building can have buildings in it too. You can also upload a picture as the map of a place.

In the **Details** of a place you set:

- **Name, icon and description.** The description is read to the players when they arrive.
- **On the map:** whether the place is always visible, or hidden. See [Hidden places](#hidden-places).
- **NPCs, enemies, enemy groups and items to find.** You tick the ones that belong in this place, or click **New NPC / New enemy / New group** to make one on the spot.
- **A puzzle.** See [Puzzles](#puzzles).

**Where do the players start?** The banner on the map shows it. Click **Set start** and then a place, or any other spot of the world map, even in the middle of the wild. If you set no start, the players begin in the first city.

#### Hidden places

A place can be hidden from the map until something happens:

| Setting | When the place appears |
|---|---|
| Always on the map | Right away |
| Hidden until the players explore there | When they walk or search nearby, off the main road |
| Hidden until they accept a quest | When the chosen quest has been given |
| Hidden until they have an item or a map | When somebody carries the chosen item. **New map** makes a map item of the land around the place. |
| Hidden until they solve a puzzle | When the puzzle in the chosen place is solved |
| Hidden until somebody tells them where it is | When an NPC with a question and answer points it out |

#### Puzzles

Every place can hold one puzzle. Choose a kind and fill in the fields that show up:

- **Riddle:** a story and the answers that are right (one on each line).
- **Right order:** the pieces to choose from and the right pieces, from first to last.
- **Lock with symbols:** the symbols on the rings and the right combination.
- **Lights:** a grid of lights. Touching a light switches it and its neighbours. You choose the size.
- **Broken mosaic:** a picture cut into tiles that the players swap back into place. You choose the picture and the size.

Every puzzle can have a **hint**, which the players get when they succeed at *looking closer*.

### 4. Roads

Choose **Main road** or **Dirt path**, hold the mouse button and draw it from place to place. A road that ends near a place or another road joins it.

- A **main road** is fast and always safe, but the players pay a toll for every player.
- A **dirt path** is free, but slower and less safe.
- **No road** means the wilderness: slow and dangerous, but the only way to find hidden places.

### 5. People

NPCs are everyone who is not a player and not an enemy. Click **Add** and choose a name, age, race, class, **role** (such as innkeeper or blacksmith; in a custom campaign you can type your own) and **attitude**. In the **Details** you can also give:

- an icon and the health,
- a **greeting** that they say when somebody talks to them,
- the **quests** that they give,
- **questions** that the players can ask, each with its answer. A question can show a hidden place on the map, and it can ask for a **skill check**: the players only get the answer when the roll succeeds, otherwise they get your text for failing and that character can try again after resting.

An NPC only exists on the map when you tick them in a place.

### 6. Monsters

Choose a ready-made enemy (each with a challenge rating), or in a custom campaign **My own enemy** with its race, class, health, stats and weapon. In the **Details** you pick **what it drops** when it is defeated. Enemies get more or less health depending on the number of players when a game starts.

### 7. Groups

A group is several enemies together, such as ten goblins and their leader. Give the group a name and choose how many of each enemy. You put a group in a place like a single enemy. When a game starts, the group becomes separate enemies.

### 8. Quests

A quest has a title, a description and a goal:

| Goal | The quest is done when… |
|---|---|
| The players decide when it is done | The group clicks **Complete quest** |
| Defeat someone | The chosen enemy or group is defeated |
| Obtain an item | Somebody has the item |
| Search a place | The players search the chosen place |

Other options:

- **Return to who gave the quest:** the players first have to go back to the NPC.
- **Text at the end:** what the players read when they complete the quest.
- **Only after:** the quest only becomes available after the quests you tick here are done. That is how you build chapters.
- **Starts by itself, nobody has to give it:** the quest begins on its own when it is available.

Quests that don't start by themselves are given by NPCs: open the NPC's details and tick the quest. Pick the **main quest** on the first tab.

### 9. Treasure

Items come in five categories: **weapons, armor, consumables, equipment and materials**. Click **Add**, pick a category, then a ready-made item (or **My own** in a custom campaign, with weight, value and the numbers that go with the category). You can upload your own icon for an item. Items can be dropped by places and enemies, found while searching, or given to new characters.

### 10. Crafting

The recipes, see Crafting further on.

### 11. On the road

Your own travel events, see Travelling further on.

### 12. Heroes

In a **standard** campaign you use the ready-made items, enemies and rules; you can change names, descriptions and pictures, and choose whether players roll, divide or type their stats. A **custom** campaign also lets you make your own items and enemies, change their weight, value and health, set the **stat points** to divide and per new level, and **change the rules** (XP per level, hit dice, how a stat becomes a bonus, critical hits and more). In a custom campaign the **Details** of any item or enemy change everything about it: several effects, armor resistances, all six stats, immunities, an enemy's weapon (a changed item also changes the copies that characters carry). **Own class abilities** (tab Heroes) adds abilities to a class, replaces a standard one with the same name, or takes standard ones away. A land or place can get its **own kind**: a land with its own travel time and encounter chance, a place with its own rule for resting. A character made under **My characters** has no stats yet and chooses them when it joins.

The last tab sets the rules for the group:

- **Minimum / Maximum players.**
- **Gold of the group** at the start.
- **How players get their stats:** *Roll dice*, *Divide points* or *Type in*.
- **New characters start with:** the items that you tick.

Click the save button when you are done. The campaign is now a template and shows on **Start new campaign**. You can open it again with **Edit campaign** at any time.

### The included campaigns

- *The Bell of Mirefield* (2 to 4 players): a short adventure for one evening.
- *The Drowned Crown* (2 to 6 players): a long story in six chapters with 91 places, cities and dungeons with their own maps, 33 quests and 29 puzzles. Open it with **Edit campaign** to see how everything is set up.

---

## 3. Playing a campaign

### Starting a game

1. In the main menu, click **Start new campaign** and choose a template. (To go on with a game you already started, click **Continue campaign** instead.)
2. On the *players* page, every player gets a character. The page shows how many players you have, and the minimum and maximum of the campaign. You can:
   - **Create character:** the player's real name, the character's name, age, race, class and backstory, and the stats (rolled, divided or typed in, as the campaign says).
   - **Generate characters:** type one real player name on each line and the program makes a random character for each of them.
   - **Import character:** pick one of the saved characters. Eight ready-made heroes are included.
   - **Save character:** keep the selected character for use in other campaigns.
   - **Remove player:** take the selected player out of the group.
3. Click **Start campaign** when enough players are in. The backstories are locked from now on.
4. If the campaign has a prologue, you read it first (and can watch its video). Then the group chooses the **game leader**.

The same template can be played several times. Each game is saved under its own name: "The Drowned Crown", "The Drowned Crown (2)" and so on. The game is saved after every action.

### The game leader

CampaignForge is made for a group around one computer. The **game leader** reads the story texts out loud and makes the final decision when the group has talked. The leader plays along like everybody else. You can change the leader at any time with **Change leader**.

### The screen

- **The party:** a card for each character, always on screen. Click one to open the character window with the abilities, items and backstory.
- **The map:** the world, with the faces of the players where they stand. Click a place to see its description and what you can do there. Double-click a place, or click **Enter**, to go inside; **Leave** brings you back out. Click an empty spot to select it as a destination.
- **The clock:** the day and the time of day. The map changes with the time and the weather.
- **Quests:** the main quest is always on top. The goal of every quest is written next to it.
- **The story:** the log of what happened.

Story texts and choices appear as big pages in the middle of the screen, so everyone can read along.

### A round

The game is played in **rounds**. Every round has three parts:

**1. The discussion.** A page tells what happened in the last round and lists topics to talk about: danger nearby, characters with few hit points, open quests, question marks on the map. Talk it over as a group. When you agree, the leader clicks the button to continue.

**2. The plan.** The leader decides where everybody goes:

- **Everybody to…:** select a place or a spot on the map, and click the travel button. Everybody goes there together.
- **Split up:** choose for every player where they go. The group can be in several places at once. Select a place far away on the map first if you want to send somebody there.
- **Everybody rests:** the whole group sleeps until the morning.
- **Start the turns:** nobody travels, and you go straight to the turns.

**3. The turns.** Every player gets a turn on a big page, with their portrait. Only the players in that place are affected by what the character does. The choices are:

| Choice | What it does |
|---|---|
| **Fight!** | Fights the enemies in the place. Everybody who is there joins. |
| **Solve the puzzle** | Tries the puzzle of the place. Everybody who is there can help. |
| **Talk to somebody** | Talks to an NPC in the place. |
| **Search for items** / **Explore this area** | Looks for loot and hidden things. Each character can search a place once until they rest. |
| **Rest until the morning** / **Camp in the open** | Heals. In the open it is not safe. |
| **Do nothing** | Passes the turn. |
| **Look around on the map first** | Closes the page so you can look at the map, and then gives the choices again. |

A round lasts as long as the longest action in it, and at least one hour. Then a new discussion starts. If you close the game in the middle of a round, you start with the discussion again next time.

### Shops

A shop is its own place, like a town. In the editor, add it on the map with the kind **Shop**. In its details you choose the **icon** (general store, blacksmith, weaponsmith, bow maker, herbalist, magic shop, or a picture that you upload) and what is **For sale**: tick items of your campaign and give each its price, or make one with **New item**. Click inside a town (**Go inside**) to give the town several shops, or put one on the world map as a travelling merchant. Like any place it can be hidden until the players explore there, accept a quest, have an item, solve a puzzle or are told about it (**On the map** in its details).

In the game, **Go shopping** appears at a shop or at a place with shops inside it. The gold is of the whole group, what you buy goes in the bag of whoever's turn it is. You can sell things for half their value (or half the lowest price a shop asks, if that is less), but not what you wear or hold, or what a quest still needs.

### Crafting

The tab **Crafting** in the editor holds the recipes: which item they make and how many of each material they need. Any item can be a material, and there are default ones such as iron ingot, wood, leather and wild herbs. Let the players find them (items to find, drops) or sell them in a shop. In the game, **Craft** appears when the campaign has recipes. It works wherever there are no enemies. The materials come out of the bags of everybody who is there, and what is made goes to whoever's turn it is.

### My characters, import and export

**My characters** in the main menu creates, renames and deletes characters without starting a campaign. A character made there has no items yet; it gets the starting items of the campaign it joins. During a game you can rename a character in its window, and **Save to my characters** keeps it for another campaign.

**Export** makes a zip of a character, campaign or playthrough with every picture and video you added to it. The zip has the same folders as the project (`saves/...`, `assets/...`), so you can also unzip it straight into the project folder. **Import** takes such a zip and never replaces what you have. Characters are imported under **My characters** or when adding a player, campaigns under **Start new campaign** or **Edit campaign**, playthroughs under **Continue campaign**.

### Travelling

When you travel, the program shows the way over the main road, a dirt path, or the wilderness, and how long it takes. If there is more than one way you choose:

- **Main road:** safe, but you pay toll for every player.
- **Dirt path:** free, a bit more dangerous.
- **Wilderness:** slow and dangerous, but you can find hidden places there.

You can add your own events on the tab **On the road** in the editor: a title, a story, a skill check, and what happens when it works or fails, everywhere or only in one kind of land. At night everything except the main road is more dangerous. On the way something can happen, never on a main road: wanderers, travellers, an ambush. Things that you run into ask for dice rolls, or a fight. If a place that was hidden is close to your path, you discover it (or you see a question mark on the map in the right region). Hidden places can also appear when you accept a quest, carry an item, solve a puzzle, or when an NPC tells you about them.

Time passes while you travel and rest. In the open you can **forage** during a search, and you can camp, but somebody has to keep watch and now and then something wakes the group.

### Dice and skill checks

Many actions ask for a skill check: searching, sneaking, scaring enemies off, asking for help, looking closer at a puzzle, events on the road. A window shows the d20 roll, the modifier of the best character in the group and the number that was needed. A character with the right skill is more likely to succeed. The leader makes the final call on who tries.

### Talking

Talking to an NPC gives a greeting that depends on what you did earlier (people remember completed quests). You can ask about quests, hear rumours, and give or receive quests. Talking about a quest costs a turn, saying goodbye does not. Hostile NPCs don't talk.

### Fighting

A fight takes place in a scene with a visible d20. Everybody in that place fights, and nobody from other places can join. You can choose how to start: **Attack!**, **Sneak up on them** (Stealth) to get the first strike, or **Scare them off** (Intimidation) to win without a fight. The last fight of the main quest can't be scared off.

- Everybody **rolls for initiative**. If somebody is surprised, they do nothing in the first round.
- On your turn you get an **action** and a **bonus action**. Actions are **Attack**, **Dodge**, **Use item** (such as a potion) or one of the three **abilities of your class**. Bonus actions are some abilities and using inspiration. Click **End turn** when you are done.
- Every class has its own abilities. Hover over a button to read what it does and why it can't be used.
- A player at 0 hit points is down and makes **death saves**. Nobody dies for good: after a won fight, everybody who is down gets up with 1 hit point.
- If everybody is down, the fight is undone: *you wake up as if the fight never happened*, back where you were before it began. Talk about what to do differently.
- Tick **Skip the animations** to play faster.
- After a win you get XP (when you gain a level the game tells you, and shows new abilities), gold and the drops of the enemies and the place. The group decides who takes each item.

### Puzzles

When there is an unsolved puzzle in a place, you can choose **Solve the puzzle**. Depending on the puzzle:

- **Riddle:** type the answer and click **Say it out loud**.
- **Right order:** click the pieces in the right order.
- **Lock with symbols:** turn every ring to the right symbol and click **Try the lock**.
- **Lights:** touch a light to switch it, and the lights next to it switch too. Light them all.
- **Broken mosaic:** click two tiles to swap them, until the picture is whole.

If it's too hard, click **Look closer (Investigation)** for a hint, or **Leave it for now** and come back later. The game counts your mistakes. Solving a puzzle can reveal new places.

### Quests, XP and gold

- A quest is given by an NPC when you talk about it, or starts by itself when its time has come. You see the story and the goal on a big page, and then in the quest list.
- Quests whose goal is *The players decide* are finished with the **Complete quest** button. The others complete themselves when the goal is reached. If the quest wants you to return to who gave it, the goal then says so.
- A finished quest gives gold and XP to everybody, and shows its ending text. A finished chapter can make the next quests start.
- When the **main quest** is finished, the campaign is won. You can keep playing if you want.
- Discovering a hidden place also earns XP.

### Resting

**Rest** takes the character until the morning and heals them. In a safe place (an inn, for example) that is peaceful. In the open it is not safe: someone has to keep watch, and the night can be interrupted. **Everybody rests** does this for the whole group, split up or not. An action only counts for the player who does it.

### Saving and leaving

The game is saved automatically after every action. Click **Back to menu** whenever you want to stop, and **Continue campaign** to carry on later. A round that you didn't finish is not saved, so you start with the discussion again.

---

## 4. Sharing campaigns and characters

CampaignForge has no **Import** or **Export** button for whole campaigns. A campaign is just a file, so you share it by copying the file. Everything is in the `saves` folder of the program. That is the project folder if you built the program yourself, and the `bin` folder of the install folder (next to `dnd.exe`) if you used the installer.

| What | Where it is | Extension |
|---|---|---|
| A campaign that you built (template) | `saves/templates` | `.cforge` |
| A game that you are playing | `saves/campaigns` | `.cforge` |
| A saved character | `saves/characters` | `.cfchar` |
| Your own pictures and videos | `assets/uploads` | any |
| Map pictures | `assets/maps` | any |

### Exporting a campaign

1. Save the campaign in the editor, so the file is up to date.
2. Copy its `.cforge` file from `saves/templates`. The file has the name of the campaign.
3. **Copy the pictures too.** The `.cforge` file only holds the *names* of pictures and videos, not the pictures themselves. If you uploaded a map, an icon, a puzzle picture or a video, copy those files from `assets/uploads`. If the campaign uses map pictures, such as *The Drowned Crown*, copy them from `assets/maps`. A link as the prologue video needs no file.
4. Send the files to the other person, for example in one zip file.

If you forget the pictures, the places and items that use them show without their picture.

### Importing a campaign

1. Put the `.cforge` file in `saves/templates` of the program.
2. Put the pictures in the same folders as on the computer of the sender: `assets/uploads` and `assets/maps`.
3. Go to the main menu and click **Start new campaign** (to play it) or **Edit campaign** (to change it). The list is read again every time you open it, so you don't have to restart the program.

If a campaign has the name of one that you already have, give the file another name first. A file that is damaged or made for another version is refused with a message that tells what is wrong. Only open files from people you trust.

### Sharing a game in progress

A game that you started (the file in `saves/campaigns`) holds the whole state: the characters, the map, the quests and the time. Copy that file to `saves/campaigns` on the other computer, and it shows under **Continue campaign**.

### Sharing characters

A character is shared with the buttons on the players page, before the campaign starts:

- **Save character:** select a player and click it. The character is saved to `saves/characters`. If there is already a character with this name, the program asks if it may replace it.
- **Import character:** shows the saved characters in `saves/characters`. Pick one and the character joins the party.

To give a character to somebody else, copy the `.cfchar` file from `saves/characters` to the same folder on their computer.

---

## 5. Making a campaign with an AI

You can also let an AI assistant write a campaign for you, as a `.cforge` file, instead of drawing it in the editor. The instructions for the assistant are in a skill file in this repository:

[`.claude/skills/campaign-writer/SKILL.md`](../.claude/skills/campaign-writer/SKILL.md)

It describes the format of the file, the names that are allowed, how the quests, places, people and puzzles refer to each other, which icons and map pictures can be used, and a checklist.

1. Give the assistant the skill file (with Claude Code in this repository, it is found by itself) and tell it what the campaign should be about: the story, the number of players, how long it takes.
2. Copy the `.cforge` file that it makes to `saves/templates`, and any pictures to `assets/maps` or `assets/uploads`, as described in [Importing a campaign](#importing-a-campaign).
3. Open the campaign with **Edit campaign**. If the program shows an error, give the message to the assistant and ask it to fix the file.
4. Look through the tabs, change what you don't like, and save. Then play it.

---

## Tips

- To get a feel for the editor, open *The Drowned Crown* with **Edit campaign** and click through the tabs.
- Never overwrite the template of a campaign someone is playing: playing makes a copy in `saves/campaigns`, so the template stays intact, but a game won't pick up later changes to its template.
- Uploaded pictures and videos are copied to `assets/uploads` and are not packed inside the `.cforge` file. See [Sharing campaigns and characters](#4-sharing-campaigns-and-characters).
- The first time you try a custom campaign, begin small: one biome, a few places, one quest, one enemy. Then play it, and add more.
