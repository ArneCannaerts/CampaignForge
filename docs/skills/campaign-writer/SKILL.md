---
name: campaign-writer
description: Write a complete CampaignForge campaign as a .cforge JSON file (with the right assets) that the game opens as a template. Use when asked to make, generate or extend a CampaignForge campaign without the editor.
---

# Writing a CampaignForge campaign as a file

A campaign is one JSON file with the extension `.cforge` (not `.gforce`). The editor, the game and the saves all use this same file. If you write a valid one and put it in the `saves/templates` folder, it shows up under **Start new campaign** and **Edit campaign**.

Work like this:

1. **Plan first.** Decide the story, the main quest, the chapters, the places and the enemies. Write down the lists (quests, NPCs, enemies, items, places) in order, because everything refers to everything else by *position number* (see "References").
2. **Generate the file with a script**, not by hand. A script (Python, for example) that builds the lists and fills in the numbers by name is far less error-prone than typing numbers. Write the file with `indent=4` and UTF-8.
3. **Validate** (see the checklist at the end), then open the file in the program with **Edit campaign**. The program throws a readable error when a value is wrong ("Unknown biome: ...", "The save file is damaged: ...").
4. Study `saves/templates/The Bell of Mirefield.cforge` (small, one evening) and `saves/templates/The Drowned Crown.cforge` (large). Copy the shape of their objects exactly.

Where the file goes:

| Place | Folder |
|---|---|
| Built from source | `saves/templates/` in the project folder |
| Installed with the installer | `saves\templates\` next to `dnd.exe` (the `bin` folder of the install folder) |

The file name is free, but the editor names it after the campaign (letters, digits and spaces are safest).

## References: how objects point to each other

The file has separate lists. An object refers to another one by its **position (starting at 0) in the list that holds it**. `-1` means "none".

| Number | Position in |
|---|---|
| quest numbers (`mainQuest`, `after`, `quests` of an NPC, `revealQuest`) | `quests` |
| NPC numbers (`residents`, `ruler`, `targetNpcs`) | `characters.npcs` |
| enemy numbers (`enemies`, `targetEnemies`, `members[].enemy`) | `characters.enemies` |
| group numbers (`groups`, `targetGroup`) | `groups` |
| place numbers (`parent`, `place`, `revealPlace`) | `map.pois` |
| biome numbers (`biome` of a place) | `map.biomes` |

**Item numbers are different.** They are the `id` of an item in the `items` list, not the position. Start at 1 and count up. `0` means "none" (`revealItem`, `item` of a quest that has no item). Items are used in `startingItems`, in `drops` (`{"item": id, "chance": 1-100}`), in an inventory and loadout, `revealItem` and the `item` of a quest.

Each item id has to be unique inside the campaign. Items in a character's `inventory.items` are copies, with their own ids. The id has to be unique inside that inventory, and a loadout refers to those ids.

## The top level

```json
{
    "name": "The Name",
    "desc": "Shown on the list and the players page.",
    "prologue": "Text that the players read when a new game starts. May be empty.",
    "prologueVideo": "",
    "custom": true,
    "minPlayers": 2,
    "maxPlayers": 4,
    "statMethod": "Divide points",
    "gold": 30,
    "hours": 9,
    "ruleset": "D&D 5e",
    "startingItems": [1, 2],
    "items": [],
    "quests": [],
    "mainQuest": 0,
    "characters": {"playerCharacters": [], "npcs": [], "enemies": []},
    "groups": [],
    "players": [],
    "map": {"mapImage": "", "biomes": [], "pois": [], "roads": []},
    "party": {"x": 170, "y": 390}
}
```

- `name` is required and has to be unique among the templates. `desc`, `ruleset` (always exactly `"D&D 5e"`), `quests`, `characters`, `players` and `map` are required. The rest has a default.
- `statMethod`: `"Roll dice"`, `"Divide points"` or `"Type in"`.
- `custom`: `true` lets players of the editor make their own items and enemies. It doesn't change how the game plays.
- `hours`: the time at the start, in hours since midnight of day 1 (9 = nine in the morning).
- `party`: where the players start, as map coordinates (see "The map"). If it is missing, they start in the first city.
- A **template** has an empty `players` list and an empty `characters.playerCharacters` list. The players are added when a game starts.
- `prologueVideo` is an `https://` link, or `uploads/<file>` for a video in `assets/uploads`.

## Items

Every item has: `id`, `type`, `name`, `description`, `icon`, `weight`, `value`. Then the fields of its type:

| `type` | Extra fields |
|---|---|
| `Weapon` | `damage` (`{"count":1,"die":8,"bonus":0}`), `damageType`, `range` (5 = melee), `category` (`Melee`, `Ranged`, `Magic`), `canDualWield`, `twoHands` |
| `Armor` | `armorClassBonus`, `slot` (`Head`, `Chest`, `Legs`, `Hands`, `Feet`, `Shield`), `category` (`Light`, `Medium`, `Heavy`, `Shield`), `resistances` (object, damage type to number), `requirements` (object, stat to number) |
| `Equipment` | `category` (`Tool`, `Toolkit`, `Light source`, `Container`, `Clothing`, `Accessory`, `Musical instrument`, `Camping gear`, `Other`), `slot` (`Head`, `Chest`, `Hands`, `Feet`, `Back`, `Belt`, `Accessory`, `None`), `requiredHands` |
| `Consumable` | `duration`, `uses`, `effects`: a list of `{"kind":"Heal","dice":{...}}`, `{"kind":"Damage","dice":{...},"damageType":"Fire"}` or `{"kind":"Stat modifier","stat":"Strength","amount":2}` |
| `Material` | `category` (`Metal`, `Wood`, `Stone`, `Leather`, `Cloth`, `Herb`, `Monster part`, `Gemstone`, `Other`), `rarity` (`Common`, `Uncommon`, `Rare`, `Epic`, `Legendary`), `craftingValue` |

`die` is the number of sides: 4, 6, 8, 10, 12, 20 or 100. Damage types: `Bludgeoning`, `Piercing`, `Slashing`, `Fire`, `Cold`, `Lightning`, `Thunder`, `Force`, `Necrotic`, `Radiant`, `Psychic`, `Poison`, `Acid`, `Explosive`, `True damage`. The types `Quest item` and `Misc` can't be loaded: use `Material` with category `Other` for quest items and maps (as the Bell does for its "Map of The Blackmire").

## Quests

```json
{
    "title": "Chapter 1: The Missing Bell",
    "description": "What the players read when the quest starts.",
    "status": "Open",
    "goal": "Defeat someone",
    "targetNpcs": [], "targetEnemies": [0], "targetGroup": -1,
    "item": 0, "place": -1,
    "mustReturn": true,
    "after": [],
    "startsByItself": false,
    "ending": "What the players read when it is done."
}
```

- `status` is always `"Open"` in a template.
- `goal` is one of `"The players decide when it is done"`, `"Defeat someone"`, `"Obtain an item"`, `"Search a place"`.
  - *Defeat someone*: fill `targetEnemies` and/or `targetNpcs`, **or** `targetGroup`. The unused ones are `[]` and `-1`.
  - *Obtain an item*: `item` is an item id that the players can really get (a drop, a place's items, a shop-like NPC...).
  - *Search a place*: `place` is a place number.
  - Always write all of `targetNpcs`, `targetEnemies`, `targetGroup`, `item` and `place`.
- `mustReturn`: after the goal is reached the players have to go back to the NPC who gave the quest. That NPC has to be a living, non-hostile resident of a place.
- `after`: quest numbers that have to be completed first. This is how you make **chapters**.
- `startsByItself: true`: no NPC has to give it. It begins when it becomes available (all of `after` completed). Use it for the first chapter and for the story quests. The main quest is not started this way; it is shown from the beginning.
- A quest that doesn't start by itself has to be given by an NPC: put its number in the `quests` of that NPC, and set the NPC's `questGiver` to `true`.
- The **main quest** (`mainQuest`) is the end of the campaign. Make sure it can be reached, and that the last fight against its target is a real fight (the game doesn't allow scaring off the end of the main quest).

## Characters

The three lists hold NPCs, enemies and (in templates) no player characters. Each character has these fields:

```json
{
    "name": "Brother Tomas", "age": 68, "icon": "", "level": 1, "xp": 0,
    "health": 8, "maxHealth": 8,
    "race": "Human", "class": "Cleric",
    "stats": {"Strength": 10, "Dexterity": 10, "Constitution": 10, "Intelligence": 10, "Wisdom": 10, "Charisma": 10},
    "inventory": {"maxWeight": 0.0, "items": []},
    "loadout": {"armor": {}, "equipment": {}, "weapons": []}
}
```

- Races: `Dragonborn`, `Dwarf`, `Elf`, `Gnome`, `Half-elf`, `Halfling`, `Half-orc`, `Human`, `Tiefling`.
- Classes: `Barbarian`, `Bard`, `Cleric`, `Druid`, `Fighter`, `Monk`, `Paladin`, `Ranger`, `Rogue`, `Sorcerer`, `Warlock`, `Wizard`. For an enemy the class only decides its abilities in a fight.
- `loadout.weapons` is a list of item ids from this character's own `inventory.items`. `loadout.armor` is `{"Chest": id}`, `loadout.equipment` is `{"Back": id}`.
- `icon` is the name of an icon (see "Assets"), or empty for a drawn portrait.

**NPCs** also have: `role` (any text, for example `"Priest"`), `greeting`, `attitude` (`Friendly`, `Neutral`, `Hostile`), `questGiver`, `locked` (`false`), `quests` (quest numbers) and `topics`: a list of `{"question":"...","answer":"...","place":-1}`. When a place number is given, the answer makes that hidden place show up on the map (use it with `"hiddenUntil": "Hidden until somebody tells them where it is"`). A topic can ask for a skill check: add `"skill"` (`Athletics`, `Stealth`, `Investigation`, `Survival`, `Persuasion` or `Intimidation`), `"needed"` (1-30, around 12 is normal) and `"failure"` (what they say when the roll fails). The answer and the place only come after a successful roll.

**Enemies** also have: `challengeRating` (0.125, 0.25, 0.5, 1, 2, ...), `immunities` (damage types), and `drops` (`[{"item": id, "chance": 50}]`, chance is a percentage). Give an enemy a weapon by putting it in its inventory and in `loadout.weapons`. The game scales the health of enemies to the number of players when a game starts (`players / 4`).

**Groups** (`groups`) are `{"name": "Hungry wolves", "members": [{"enemy": 0, "amount": 3}]}`. They become separate enemies when a game starts.

**Crafting recipes** (`recipes`, may be left out) are `[{"result": id, "ingredients": [{"item": id, "amount": 2}]}]`, with item ids from `items`. Make sure the players can find or buy every material.

**Stat rules**: `statMethod` is "Roll dice", "Divide points" or "Type in". `statPoints` (default 27) is what players divide, `pointsPerLevel` (default 0) is what they get with every level.

**Custom rules**: give `ruleset` your own name and add `rules`, with any of `maxStat` (20-30), `averageStat`, `pointsPerModifier`, `levelXp` (list, starts at 0), `proficiency`, `proficiencyEvery`, `hitDie` ({"Fighter": 10}), `baseArmorClass`, `meleeStat`/`rangedStat`/`magicStat`, `criticalFrom`, `missUpTo`, `initiativeDie` and `enemyXpPercent`. What is left out stays 5e. Set `custom` to true. `rules.abilities` is a list of own class abilities: `{"class": "Wizard", "name": "Frost Nova", "description": "", "level": 1, "uses": 0, "bonusAction": false, "kind": "Saving throw", "target": "All enemies", "dice": ..., "damageType": "Cold", "stat": "Intelligence", "saveStat": "Dexterity", "condition": "", "hits": 1}` (`dice` as for weapons). `rules.removedAbilities` is a list of `{"class": "Wizard", "name": "Magic Missile"}` that the class does not get. In a custom campaign a biome may also have `ownKind`, `travelCost` (1 = normal) and `danger` (0-1), and a place `ownKind` and `safeToRest`.

**Travel events** (`travelEvents`, a list next to `characters`, may be left out) are things that can happen while the players travel off the main road, on top of the built-in ones:

```json
{"title": "A broken bridge", "story": "The planks creak.", "skill": "Athletics", "needed": 12,
 "successText": "Everybody gets across.", "success": "Who rolled is inspired",
 "failureText": "A plank breaks.", "failure": "Everybody loses health", "land": "Swamp"}
```

`success` and `failure` are `"Nothing"`, `"Everybody loses health"`, `"Everybody gets health back"` or `"Who rolled is inspired"`. `land` is a biome kind; leave it out for an event that can happen everywhere.

## The map

- Every map is **1000 wide and 563 high**. The origin is the **bottom left**: `y` goes **up**. This is the case for the world map and for the inside of every place.
- `map.mapImage` is empty for the drawn map, or the name of a picture (see "Assets").

**Biomes** (`map.biomes`): `name`, `kind`, `area` (`{"topleft":{x,y},"bottomright":{x,y}}`, the box around the outline), `outline` (a list of `{x,y}` points, a closed polygon) and one extra field per kind:

| `kind` | Extra field |
|---|---|
| `Forest` | `density` (0-1) |
| `Mountains` | `altitude` |
| `Caves` | `depth` |
| `Jungle` | `humidity` (0-1) |
| `Desert` | `dayTemperature` |
| `Snow` | `snowDepth` |
| `Plains` | `roadCoverage` (0-1) |
| `Swamp` | `waterLevel` (0-1) |
| `Coast` | `tideRange` |
| `Volcanic` | `activity` (0-1) |

Biomes should cover the part of the map where places lie, and not leave holes between them. Later biomes are drawn on top of earlier ones.

**Roads** (`map.roads`): `{"way": "Main road", "points": [{x,y}, ...]}`; `way` is `"Main road"` or `"Dirt path"`. The first and last point should be exactly the coordinates of the places that the road connects. Roads connect only where their end points are the same as a place or another road. Where there is no road, the players cross the wilderness.

**Places** (`map.pois`): every place has these fields (all of them, also when empty):

```json
{
    "name": "Mirefield", "kind": "City", "position": {"x": 170, "y": 390},
    "biome": 0, "parent": -1, "icon": "city", "mapImage": "",
    "description": "Read to the players when they arrive.",
    "hiddenUntil": "Always on the map", "hinted": false,
    "revealQuest": -1, "revealItem": 0, "revealPlace": -1,
    "residents": [], "enemies": [], "groups": [], "drops": []
}
```

plus the fields of the kind:

| `kind` | Extra fields | Notes |
|---|---|---|
| `City` | `population` | |
| `Castle` | `guardCount`, `ruler` (NPC number or -1) | |
| `Dungeon` | `difficulty` (1-30) | |
| `Interior` | `type`: `Inn`, `Temple`, `House`, `Hall`, `Chamber`, `Cellar` | A room or building *inside* another place |
| `Shop` | `wares`: `[{"item": id, "price": 10}]`, items from `items` with the price in gold | Inside another place, or on the world map as a merchant (then `biome` counts, and it can be hidden like any place). `icon` is `shop` (general store), `anvil` (blacksmith), `sword` (weaponsmith), `feather-bow` (bow maker), `herbs` (herbalist), `moon-staff` (magic shop) or an `uploads/<file>` picture |
| `Enemies` | none | A spot where `enemies` and `groups` wait |

- A place on the **world map** has `"parent": -1` and a `biome` (its position lies inside that biome). A place **inside** another place (an `Interior` or an `Enemies` spot) has `"parent"` = the number of that place, and `position` is a spot on the inner map of the parent (0-1000, 0-563). Use `"biome": 0` or the biome of the parent; inside places it isn't used.
- A place can't be its own ancestor.
- `residents`: NPC numbers that live there. An NPC should live in one place. `enemies` / `groups`: the enemies that wait there. `drops`: items that can be found when searching: `[{"item": id, "chance": 100}]`.
- `hiddenUntil` is one of:
  - `"Always on the map"`
  - `"Hidden until the players explore there"`: found by walking nearby off the main road, or by searching. For a place inside another place it means "until they search the parent".
  - `"Hidden until they accept a quest"`: fill `revealQuest`.
  - `"Hidden until they have an item or a map"`: fill `revealItem` (an item id).
  - `"Hidden until they solve a puzzle"`: fill `revealPlace` (the place that has the puzzle).
  - `"Hidden until somebody tells them where it is"`: an NPC topic with this place number.
- The start place of the players shouldn't be hidden. Everything that is hidden has to be reachable some way, or the game can't be finished.
- `puzzle` is an optional field of a place:

```json
"puzzle": {"kind": "Riddle", "story": "...", "hint": "...", "answers": ["Echo"], "pieces": [], "size": 3, "picture": "", "solved": false}
```

| `kind` | How to fill it |
|---|---|
| `Riddle` | `answers`: every right answer. `pieces` empty. |
| `Right order` | `pieces`: everything they can choose. `answers`: the right pieces, first to last. |
| `Lock with symbols` | `pieces`: the symbols on every ring. `answers`: the right symbol for each ring. |
| `Lights` | `size` (2-6) is the grid size. `answers` and `pieces` empty. |
| `Broken mosaic` | `size` (2-6) and `picture`: a picture (`maps/<file>` or `uploads/<file>`). |

A piece with the name of an icon, such as `Skeleton`, also shows that icon. Always write all fields of `puzzle`, also the empty ones.

## Assets

- **Icons** are in `assets/icons/<name>.png`, and the `icon` field takes the name without `.png` (for example `"inn"`, `"boss-dragon"`, `"wolf"`). They are built into the program, so you can only use names that exist. List the folder before choosing. Items, places and characters without a valid icon get a standard picture. The icons come from game-icons.net (CC BY 3.0).
- **Map pictures** are the image of a map instead of the drawn one. Put the file in `assets/maps/` and write `"maps/<file name>"` in `mapImage` (world map or place). The picture should have the shape 1000 x 563 (16:9 is close). The painted maps of *The Drowned Crown* (`dc-*.jpg`) show the style. With a picture, the colours of biomes are only seen in the editor, and the icons of places are still drawn on top.
- **Own pictures** (item icons, puzzle pictures, videos) go in `assets/uploads/` and are written as `"uploads/<file name>"`. Only the file name counts, so the path can't point to other folders.
- Pictures and videos are **not stored in the .cforge**. Whoever uses the campaign needs the same files in the same folders. A **link** (`https://`) for the prologue video needs no file.
- When the program was installed with the installer, the `assets/maps` folder of the install is the one the installer shipped. New map files have to be copied there by hand.

## Making a good campaign

- Give the group a reason to talk: places with a choice, quests that can be done in a different order, a hidden place that needs a question to an NPC.
- Start in a place that is safe to rest in (a city, an inn), with an NPC who gives the first quest. Make the first chapter a quest that `startsByItself`.
- Let chapters follow each other with `after`. Give each chapter a clear goal and an `ending` text.
- Put enemies in places that make sense. Use `Enemies` spots for ambushes and wandering monsters, and `Dungeon` places with inner rooms for bigger fights.
- Balance: a first-level group of 2 to 4 players handles `challengeRating` 0.125 to 1. Save the big enemies for later chapters, and give the group a way to rest and heal in between.
- Descriptions are read out loud, so write them short and make them show the place instead of telling. Texts have to be plain text: no HTML.
- Start with the small campaign (about 10 places) before making a big one.

## Checklist before you hand over the file

1. It is valid JSON, UTF-8, and written with all fields listed above (no field missing).
2. Every position number is inside its list, or `-1`. Every item id exists. Names of kinds, races, classes, damage types, goals and `hiddenUntil` are spelled exactly as above (capital letters included).
3. Every quest can be completed: its goal exists, its giver is a living non-hostile NPC in a place that can be reached, and all quests in `after` can be completed.
4. The main quest is set, and nothing that is needed for it is hidden forever.
5. The players start in a known place, and every place can be reached (by a road, a path, or through the wilderness).
6. All files that the campaign uses exist: icons in `assets/icons`, pictures in `assets/maps` or `assets/uploads`.
7. The file loads: open it in the program with **Edit campaign**, or run the tests in `tests/` if you changed the format. Fix every error message, and look at the map, the places and one quest in the editor.
8. Tell the user which files to copy where: the `.cforge` to `saves/templates`, the pictures to `assets/maps` and `assets/uploads`.
