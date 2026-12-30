
cmake_minimum_required(VERSION 3.19)

project(dnd LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
# Export makes a zip with Qt's own zip classes, which are in the private part of Qt Gui
find_package(Qt6 OPTIONAL_COMPONENTS GuiPrivate)

qt_standard_project_setup()

qt_add_executable(dnd
    WIN32 MACOSX_BUNDLE

    # Main application
    src/main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui

    # Character
    src/character/character.cpp
    src/character/character.h
    src/character/playercharacter.cpp
    src/character/playercharacter.h
    src/character/characterstat.cpp
    src/character/characterstat.h
    src/character/character_enums.h
    src/character/npc.cpp
    src/character/npc.h
    src/character/enemy.cpp
    src/character/enemy.h

    # Campaign
    src/campaign/campaign.cpp
    src/campaign/campaign.h
    src/campaign/quest.cpp
    src/campaign/quest.h
    src/campaign/recipe.h
    src/campaign/player.cpp
    src/campaign/player.h

    # World
    src/world/map.cpp
    src/world/map.h
    src/world/area.cpp
    src/world/area.h
    src/world/poi.cpp
    src/world/poi.h
    src/world/biome.cpp
    src/world/biome.h
    src/world/forest.cpp
    src/world/forest.h
    src/world/mountain.cpp
    src/world/mountain.h
    src/world/city.cpp
    src/world/city.h
    src/world/castle.cpp
    src/world/castle.h
    src/world/dungeon.cpp
    src/world/dungeon.h
    src/world/jungle.cpp
    src/world/jungle.h
    src/world/desert.cpp
    src/world/desert.h
    src/world/snow.cpp
    src/world/snow.h
    src/world/plains.cpp
    src/world/plains.h
    src/world/swamp.cpp
    src/world/swamp.h
    src/world/coast.cpp
    src/world/coast.h
    src/world/volcanic.cpp
    src/world/volcanic.h
    src/world/caves.cpp
    src/world/caves.h

    # Mechanics
    src/mechanics/dice/dice.cpp
    src/mechanics/dice/dice.h
    src/inventory/item.h src/inventory/item.cpp
    src/inventory/inventory.h src/inventory/inventory.cpp
    Readme.md
    src/inventory/weapon.h src/inventory/weapon.cpp
    src/inventory/armor.h src/inventory/armor.cpp
    src/combat/damage_enums.h
    src/inventory/consumable.h src/inventory/consumable.cpp
    src/inventory/material.h src/inventory/material.cpp
    src/inventory/equipment.h src/inventory/equipment.cpp
    src/inventory/inventory_enums.h
    ROADMAP.md
    src/mechanics/ruleset/ruleset.h src/mechanics/ruleset/ruleset.cpp
    src/mechanics/ruleset/dnd5eruleset.h src/mechanics/ruleset/dnd5eruleset.cpp
    src/mechanics/ruleset/customruleset.h src/mechanics/ruleset/customruleset.cpp
    src/mechanics/dice/diceroll.h src/mechanics/dice/diceroll.cpp
    src/character/characterfactory.h src/character/characterfactory.cpp
    src/effect/effect.h
    src/effect/healeffect.h src/effect/healeffect.cpp
    src/effect/damageeffect.h src/effect/damageeffect.cpp
    src/effect/statmodifiereffect.h src/effect/statmodifiereffect.cpp
    src/combat/damage.h
    src/character/loadout.h src/character/loadout.cpp
    src/combat/encounter.h src/combat/encounter.cpp
    src/combat/attackresult.h
    src/combat/ability.h src/combat/ability.cpp
    src/mechanics/check.h src/mechanics/check.cpp
    src/persistence/campaignstorage.h src/persistence/campaignstorage.cpp
    src/persistence/cforgestorage.h src/persistence/cforgestorage.cpp
    src/persistence/transfer.h src/persistence/transfer.cpp

    # Screens
    src/ui/campaignlistpage.h src/ui/campaignlistpage.cpp
    src/ui/campaignbuilderpage.h src/ui/campaignbuilderpage.cpp
    src/ui/builderforms.h src/ui/builderforms.cpp
    src/ui/listtab.h src/ui/listtab.cpp
    src/ui/playerspage.h src/ui/playerspage.cpp
    src/ui/playpage.h src/ui/playpage.cpp
    src/ui/characterdialog.h src/ui/characterdialog.cpp
    src/ui/fightdialog.h src/ui/fightdialog.cpp
    src/ui/characterform.h src/ui/characterform.cpp
    src/ui/characterspage.h src/ui/characterspage.cpp
    src/ui/uihelpers.h
    src/ui/mapview.h src/ui/mapview.cpp
    src/ui/theme.h src/ui/theme.cpp
    src/ui/mapshapes.h src/ui/mapshapes.cpp
    src/ui/icons.h src/ui/icons.cpp
    src/ui/panel.h src/ui/panel.cpp
    src/ui/portrait.h src/ui/portrait.cpp
    src/ui/dieview.h src/ui/dieview.cpp
    src/ui/battleview.h src/ui/battleview.cpp
    src/ui/partyview.h src/ui/partyview.cpp
    src/ui/storydialogs.h src/ui/storydialogs.cpp
    src/character/enemygroup.h src/character/enemygroup.cpp
    src/world/interior.h src/world/interior.cpp
    src/world/enemyspot.h src/world/enemyspot.cpp

    # Default options and drops
    src/content/defaultoptions.h src/content/defaultoptions.cpp
    src/content/travelevents.h src/content/travelevents.cpp
    src/content/shops.h src/content/shops.cpp
    src/world/shop.h src/world/shop.cpp
    src/content/ambience.h src/content/ambience.cpp
    src/world/worldclock.h src/world/worldclock.cpp
    src/world/route.h src/world/route.cpp
    src/world/puzzle.h src/world/puzzle.cpp
    src/ui/puzzledialog.h src/ui/puzzledialog.cpp
    src/ui/cards.h src/ui/cards.cpp
    src/inventory/droptable.h src/inventory/droptable.cpp
)

# The images, built into the program: ":/map.png" and so on
qt_add_resources(dnd "assets"
    PREFIX "/"
    BASE assets
    FILES
        assets/map.png
        assets/inn.png
        assets/wood.png
        assets/sign.png
        assets/sign_hover.png
        assets/fonts/Cinzel-Bold.ttf
        assets/fonts/CrimsonText-Regular.ttf
        assets/fonts/CrimsonText-Italic.ttf
        assets/fonts/CrimsonText-SemiBold.ttf
)

# Every picture in assets/icons can be used as an icon. After adding one, run CMake again.
file(GLOB ICONS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS assets/icons/*.png)
qt_add_resources(dnd "icons" PREFIX "/" BASE assets FILES ${ICONS})

# Include directories
target_include_directories(dnd PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party   # nlohmann/json (single header, MIT license)
)

# The program keeps its saves in <project folder>/saves
target_compile_definitions(dnd PRIVATE PROJECT_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}")

# Qt libraries
target_link_libraries(dnd
    PRIVATE
        Qt::Core
        Qt::GuiPrivate
        Qt::Widgets
)

# Unit tests (vereiste 53): the game rules without the screens
enable_testing()
find_package(Qt6 REQUIRED COMPONENTS Test)
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
    src/campaign/*.cpp src/campaign/*.h
    src/character/*.cpp src/character/*.h
    src/combat/*.cpp src/combat/*.h
    src/content/*.cpp src/content/*.h
    src/effect/*.cpp src/effect/*.h
    src/inventory/*.cpp src/inventory/*.h
    src/mechanics/*.cpp src/mechanics/*.h
    src/persistence/*.cpp src/persistence/*.h
    src/world/*.cpp src/world/*.h
)
qt_add_executable(dnd_tests tests/tst_dnd.cpp ${GAME_SOURCES})
set_target_properties(dnd_tests PROPERTIES WIN32_EXECUTABLE FALSE MACOSX_BUNDLE FALSE)
target_include_directories(dnd_tests PRIVATE src third_party)
target_compile_definitions(dnd_tests PRIVATE PROJECT_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(dnd_tests PRIVATE Qt::Core Qt::GuiPrivate Qt::Test)
add_test(NAME dnd_tests COMMAND dnd_tests)

# Installation
include(GNUInstallDirs)

install(TARGETS dnd
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET dnd
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})
