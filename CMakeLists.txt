cmake_minimum_required(VERSION 3.24)
project(EscapeFromPistachio VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(PISTACHIO_BUILD_GAME "Build the SFML desktop game" ON)
include(CTest)

function(pistachio_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /EHsc)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(pistachio_core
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
pistachio_warnings(pistachio_core)

if(PISTACHIO_BUILD_GAME)
    find_package(SFML 3.0 CONFIG QUIET COMPONENTS Graphics Audio)
    set(sfml_archive "${CMAKE_CURRENT_SOURCE_DIR}/.local/dependencies/SFML-3.0.2-Windows.VS2022.x64.zip")
    if(NOT SFML_FOUND AND MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND EXISTS "${sfml_archive}")
        set(sfml_sdk "${CMAKE_CURRENT_BINARY_DIR}/_deps/sfml-sdk")
        set(sfml_config "${sfml_sdk}/SFML-3.0.2/lib/cmake/SFML")
        if(NOT EXISTS "${sfml_config}/SFMLConfig.cmake")
            file(ARCHIVE_EXTRACT INPUT "${sfml_archive}" DESTINATION "${sfml_sdk}")
        endif()
        find_package(SFML 3.0 CONFIG REQUIRED PATHS "${sfml_config}" NO_DEFAULT_PATH COMPONENTS Graphics Audio)
    endif()
    if(NOT SFML_FOUND)
        include(FetchContent)
        set(SFML_BUILD_NETWORK OFF CACHE BOOL "No network module needed")
        set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "No SFML examples needed")
        FetchContent_Declare(SFML
            URL https://github.com/SFML/SFML/archive/refs/tags/3.0.2.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        FetchContent_MakeAvailable(SFML)
    endif()
    add_executable(escape_from_pistachio
        game/src/main.cpp game/src/core/Game.cpp
        game/src/systems/InputManager.cpp game/src/systems/ResourceManager.cpp
        game/src/systems/AssetManager.cpp game/src/ui/SpriteRenderer.cpp)
    target_link_libraries(escape_from_pistachio PRIVATE pistachio_core SFML::Graphics SFML::Audio)
    pistachio_warnings(escape_from_pistachio)
    if(WIN32)
        file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/copy-runtime-$<CONFIG>.cmake" CONTENT [=[
set(runtime_dlls "$<TARGET_RUNTIME_DLLS:escape_from_pistachio>")
foreach(dll IN LISTS runtime_dlls)
    file(COPY "${dll}" DESTINATION "$<TARGET_FILE_DIR:escape_from_pistachio>")
endforeach()
]=])
        add_custom_command(TARGET escape_from_pistachio POST_BUILD
            COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_BINARY_DIR}/copy-runtime-$<CONFIG>.cmake"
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

if(BUILD_TESTING)
    add_executable(pistachio_tests game/tests/core_tests.cpp)
    target_link_libraries(pistachio_tests PRIVATE pistachio_core)
    pistachio_warnings(pistachio_tests)
    add_test(NAME pistachio.core COMMAND pistachio_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels" "${CMAKE_CURRENT_SOURCE_DIR}/game/tests/fixtures")
endif()
