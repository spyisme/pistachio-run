# Escape from Pistachio — Initial Implementation Plan

See the [presentation guide](index.html) for the current game and study paths.

## Goal
Build a complete, playable desktop 2D side-scrolling action platformer for a university C++ OOP project. Escape from point A to point B while fighting animated pistachio desserts. No Unity, Unreal or other game engine.

## Technology
- C++17 and CMake, Windows-first with Linux portability.
- Use an installed Qt 6.2 or newer kit with Qt Widgets for the frontend and Qt Multimedia for audio.
- No external runtime services. Use original procedural placeholder art initially; support replaceable PNG sprites, fonts and audio. Document asset licenses. Game must run without optional assets.

## Gameplay
- A/D or arrows: move; Shift: sprint; Space: jump; J or left mouse: attack; 1–4: switch weapons; Esc: pause; R: restart after death.
- Side-view camera, gravity, solid platforms, gaps, hazards, checkpoints, health, invulnerability after damage, knockback, score and exit trigger.
- Five levels: Pistachio Invasion, Ashtota Alley, Frost Market, Chocolate Works and Royal Pistachio Palace. The final exit unlocks after the boss falls. Players can reach earlier exits without defeating every enemy.
- Enemy types: PistachioJar (chases), Ashtota (hops), Konafa (ranged), Croissant (telegraphed charge), IceCream (slowing attack), DubaiChocolate (armored). KingPistachio boss alternates telegraphed attacks and has two phases.
- Weapons: Fists (unlimited melee), ButterKnife (unlimited short-range melee), LotusGun (limited ammo, ranged), NutellaBomb (limited ammo, area damage). Pickups unlock weapons, replenish health and ammunition. Attacks have cooldowns. Friendly projectiles cannot hurt player.
- Main menu, playing, pause, game over, victory; restart and quit. HUD displays health, current weapon, ammo, score and boss health when applicable.

## OOP architecture (mandatory)
Use meaningful inheritance, composition and runtime polymorphism; do not add empty classes solely to demonstrate concepts.

- `Game`: owns window, resources and current game state; runs fixed-step simulation and rendering.
- `GameState` abstract interface: input/event handling, update, render. Concrete MenuState, PlayState, PauseState, GameOverState, VictoryState. Defer state transitions until callbacks finish; preserve play state while paused.
- `GameObject` abstract base: position, bounds, update/render contract, virtual destructor.
- `Character : GameObject`: encapsulates health, velocity, movement and damage; enforces health bounds.
- `Player : Character`: input, inventory, weapon switching; owns weapons through `std::unique_ptr<Weapon>`.
- `Enemy : Character`: abstract enemy behavior contract; concrete classes for all six enemy types and boss. Each overrides behavior; common movement and damage stay in base class.
- `Weapon` abstract interface: attack, cooldown, ammo query, virtual destructor. Concrete Fists, ButterKnife, LotusGun, NutellaBomb. Attack context provides position/direction and combat interface; no direct ownership of world.
- `Projectile`, `Pickup`: game objects. Use team identifiers for combat filtering.
- `Level`: owns entities and platforms; loads level data and handles spawn/checkpoint/exit rules.
- `Physics`: gravity and axis-separated collision resolution; `Combat`: damage, hitboxes and projectiles; `Camera`, `Resources`, `HUD`, `Input` handle their own responsibilities.
- Private fields, const-correct getters, validated mutations, override, virtual destructors, RAII, smart pointers, STL containers. Prefer composition over unnecessary inheritance. No owning raw pointers, global mutable game state, or giant switch statements dispatching enemy/weapon behavior.
- Use deferred spawn/removal queues to avoid invalidating entity iteration. Resources must outlive sprites referencing them. Clamp delta time and use fixed simulation steps.

## Repository layout
```text
CMakeLists.txt
README.md
index.html
plan.md
game/{window,actors,world,graphics,tests}/
assets/{levels,panoramas,processed}/
docs/OOP.md
```
Keep main.cpp small. Use clear names and comments explaining non-obvious decisions. Avoid premature frameworks, ECS, networking, databases and unnecessary dependencies.

## Execution order
1. Inspect repository and available compiler/CMake. Scaffold build and executable. Verify compilation.
2. Create a vertical slice: window, player movement, camera, platforms, one enemy, fists, health, exit, restart. Playable with primitive shapes.
3. Implement polymorphic weapons, projectiles, pickups and remaining enemies. Test damage, cooldowns and collisions.
4. Add the levels, checkpoints, boss, menus and HUD. Verify complete progression.
5. Add original dessert-themed procedural graphics, sprite-loading support, simple animations, particles and optional sound. Keep graphics readable and gameplay responsive. Do not block completion on external art.
6. Add automated tests and documentation; build and run tests; fix errors. Smoke-test game when graphical environment permits.

## Visual direction
Colorful pixel-art-inspired Egyptian dessert apocalypse. Pistachio green enemies, cream and brown environments, amber Lotus weapons. Enemies should have expressive faces and recognizable dessert silhouettes. Distinct attack telegraphs, hit flashes, parallax background, clear HUD. Use a 1280x720 logical view with resize handling. Procedural placeholder sprites may be replaced later without changing gameplay code.

## Acceptance criteria
- Clean CMake configure/build; executable launches with documented controls.
- Player can complete all five levels and defeat the boss. Death, restart, pause and resume work.
- Every enemy and weapon has distinct behavior; ammo, damage, health, collision and cooldown rules work.
- Enemy/weapon polymorphism is demonstrable without type-switch dispatch.
- CTest covers health clamping, damage, ammo/cooldowns, collision, enemy behavior or other deterministic core logic; tests do not require a graphics window.
- README includes exact build/run commands for the actual build configuration, controls and limitations. docs/OOP.md explains all four OOP pillars using actual class names, includes a Mermaid class diagram, composition, ownership and extension examples.
- Report actual build/test results and any unverified GUI behavior. Never claim tests ran if they did not.

## Scope priority
P0: playable vertical slice and strong OOP. P1: all levels, enemies, weapons and menus. P2: visual polish, sound and optional effects. If blocked, retain a working P0/P1 game and document remaining work. No multiplayer, online features or level editor in this version.
