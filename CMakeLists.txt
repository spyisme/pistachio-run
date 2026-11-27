cmake_minimum_required(VERSION 3.24)
project(EscapeFromPistachio VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(PISTACHIO_BUILD_GAME "Build the Qt game widget" ON)
option(PISTACHIO_BUILD_STANDALONE "Build the standalone game executable" ${PROJECT_IS_TOP_LEVEL})
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()

function(pistachio_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /EHsc)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(pistachio_core STATIC
    game/src/core/Level.cpp
    game/src/entities/Character.cpp
    game/src/entities/Player.cpp
    game/src/entities/Projectile.cpp
    game/src/entities/Pickup.cpp
    game/src/entities/Pickups.cpp
    game/src/entities/BreakableCrate.cpp
    game/src/enemies/Enemy.cpp
    game/src/enemies/Desserts.cpp
    game/src/weapons/Weapon.cpp
    game/src/states/StateStack.cpp
    game/src/states/States.cpp
    game/src/systems/PhysicsSystem.cpp
    game/src/systems/CombatSystem.cpp
    game/src/systems/LootTable.cpp
    game/src/systems/ParticleSystem.cpp
    game/src/systems/Camera.cpp
    game/src/ui/Art.cpp
    game/src/ui/Animation.cpp
    game/src/ui/ParallaxBackground.cpp
    game/src/ui/TileMap.cpp
    game/src/ui/HUD.cpp)
target_include_directories(pistachio_core PUBLIC game/include)
target_compile_features(pistachio_core PUBLIC cxx_std_17)
set_target_properties(pistachio_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
pistachio_warnings(pistachio_core)

if(PISTACHIO_BUILD_GAME)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Multimedia)
    add_library(pistachio_game STATIC
        game/src/core/Game.cpp
        game/src/systems/InputManager.cpp game/src/systems/ResourceManager.cpp
        game/src/systems/AssetManager.cpp game/src/ui/SpriteRenderer.cpp)
    add_library(Pistachio::Game ALIAS pistachio_game)
    target_include_directories(pistachio_game PUBLIC game/qt/include)
    target_compile_features(pistachio_game PUBLIC cxx_std_17)
    target_link_libraries(pistachio_game PUBLIC Qt6::Widgets PRIVATE pistachio_core Qt6::Multimedia)
    set_target_properties(pistachio_game PROPERTIES POSITION_INDEPENDENT_CODE ON)
    pistachio_warnings(pistachio_game)
endif()

if(PISTACHIO_BUILD_GAME AND PISTACHIO_BUILD_STANDALONE)
    add_executable(escape_from_pistachio game/src/main.cpp)
    target_link_libraries(escape_from_pistachio PRIVATE Pistachio::Game)
    pistachio_warnings(escape_from_pistachio)
    if(WIN32 AND TARGET Qt6::windeployqt AND NOT CMAKE_CROSSCOMPILING)
        add_custom_command(TARGET escape_from_pistachio POST_BUILD
            COMMAND Qt6::windeployqt --no-translations "$<TARGET_FILE:escape_from_pistachio>"
            VERBATIM)
    endif()
    add_custom_target(pistachio_data
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels" "$<TARGET_FILE_DIR:escape_from_pistachio>/levels"
        VERBATIM)
    add_dependencies(escape_from_pistachio pistachio_data)
    foreach(folder IN ITEMS processed panoramas sprites fonts audio)
        set(source "${CMAKE_CURRENT_SOURCE_DIR}/assets/${folder}")
        if(IS_DIRECTORY "${source}")
            add_custom_command(TARGET pistachio_data POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                    "${source}" "$<TARGET_FILE_DIR:escape_from_pistachio>/assets/${folder}"
                VERBATIM)
        endif()
    endforeach()
endif()

if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    add_executable(pistachio_tests game/tests/core_tests.cpp)
    target_link_libraries(pistachio_tests PRIVATE pistachio_core)
    pistachio_warnings(pistachio_tests)
    add_test(NAME pistachio.core COMMAND pistachio_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels" "${CMAKE_CURRENT_SOURCE_DIR}/game/tests/fixtures")
endif()
