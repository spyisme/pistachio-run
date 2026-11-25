# Object-oriented design

Escape from Pistachio uses composition to organize the game and inheritance where objects share a meaningful contract. The simulation and state flow compile independently of the SFML window. The desktop executable supplies input, audio and a concrete renderer.

## The four pillars

| Pillar | Example in the code |
| --- | --- |
| Encapsulation | `Character` keeps durability, velocity and status timers private. `Player` exposes the shared durability counter as lives and spends one per accepted hit or fall. `Weapon` keeps ammo and cooldown private and checks both inside `attack()`. |
| Abstraction | `GameObject` requires `update()` and `render()`. `GameState` defines event, simulation and render callbacks. `CombatPort` exposes hit, strike, projectile and sound operations to weapons and enemies. Callers rely on these contracts without needing the level's containers. |
| Inheritance | `Player` and `Enemy` share durability, collision movement and knockback from `Character`. The six desserts and King Pistachio extend `Enemy` with different behavior. The four concrete weapons extend the common `Weapon` cooldown and ammunition model. |
| Runtime polymorphism | `Level` updates a collection of `std::unique_ptr<Enemy>`. `Enemy::update()` calls each object's `behave()` override. `Player` calls `attack()` through a `Weapon` pointer and `Weapon::attack()` invokes the concrete `perform()`. `StateStack` calls the active state's event and update overrides and renders every state in the stack through `GameState`. |
| Pickup polymorphism | `Pickup::update()` handles motion, collection and audio. It calls `apply()` through the base class. `PistachioPickup` increments the nut count and returns points, while `ShieldPickup` starts a timed power-up. A `CombatTarget` lets weapons hit a crate and a character through the same contract. |

## Responsibilities

| Class | Responsibility |
| --- | --- |
| `Game` | Own the SFML window, resources, input and state stack. Poll events and run fixed 120 Hz simulation steps with clamped wall-clock time. |
| `StateStack` | Own game states. Apply requested transitions after callbacks complete. Render paused gameplay under the overlay while updating only the top state. |
| `MenuState`, `PlayState`, `PauseState`, `GameOverState`, `VictoryState` | Own screen-specific interaction. `PlayState` owns the active stage. The other states handle their own menus and transitions. |
| `Level` | Parse stage data and own the player, enemies, projectiles, pickups, crates and subsystems. Handle score, checkpoint recovery, one-time retirement and stage exits. |
| `GameObject`, `Character`, `Player`, `Enemy` | Represent entities, shared character rules, player controls and inventory, and shared enemy movement and contact attacks. Each concrete dessert owns the timers and decisions that define its behavior. |
| `Weapon`, `Fists`, `ButterKnife`, `LotusGun`, `NutellaBomb` | Gate attacks by ammo and cooldown. The concrete weapons decide what each attack emits. |
| `Projectile`, `Pickup`, `BreakableCrate` | Sweep projectile contacts, share pickup motion and collection, and expose destroyable or key-locked containers. |
| `LootTable` | Roll per-enemy nut counts and create bouncing pickups. Each concrete enemy configures a range and uses the same drop algorithm. |
| `PhysicsSystem`, `CombatSystem`, `ParticleSystem` | Resolve swept platform collisions, filter opposing-team damage, and animate flashes, fragments and floating score. |
| `Animation`, `Animator`, `SpriteRenderer`, `AssetManager` | Sample a frame timeline, track a character's active pose, draw with the frame's pivot and direction, and validate and cache SFML textures. |
| `Camera`, `ParallaxBackground`, `TileMap`, `HUD` | Follow the player and apply shake, scroll scene layers, own terrain and render tile artwork, and present progress and resources. |
| `InputManager`, `ResourceManager`, `RenderSurface` | Translate SFML input, own artwork and optional media, and draw through SFML. |

## Class diagram

```mermaid
classDiagram
    class GameObject {
        <<abstract>>
        +bounds() Rect
        +update(UpdateContext)
        +render(Canvas)
    }
    class Character {
        <<abstract>>
        +heal(int)
        +takeDamage(Damage) bool
        +health() int
        #move(UpdateContext)
    }
    class Enemy {
        <<abstract>>
        #behave(UpdateContext)*
        #contactDamage(int) Damage
    }
    class Weapon {
        <<abstract>>
        +attack(AttackContext) bool
        +ammo() int
        #perform(AttackContext)*
    }
    class GameState {
        <<abstract>>
        +handle(StateInput, StateStack)*
        +update(float, Controls, StateStack)*
        +render(SceneCanvas)*
    }
    class CombatPort {
        <<interface>>
    }
    class CombatTarget {
        <<interface>>
        +combatBounds() Rect
        +takeDamage(Damage) bool
    }
    class Pickup {
        <<abstract>>
        #apply(Player) int*
    }
    class Canvas {
        <<interface>>
    }
    GameObject <|-- Character
    GameObject <|-- Projectile
    GameObject <|-- Pickup
    GameObject <|-- BreakableCrate
    CombatTarget <|.. Character
    CombatTarget <|.. BreakableCrate
    Character <|-- Player
    Character <|-- Enemy
    Enemy <|-- PistachioJar
    Enemy <|-- Ashtota
    Enemy <|-- Konafa
    Enemy <|-- Croissant
    Enemy <|-- IceCream
    Enemy <|-- DubaiChocolate
    Enemy <|-- KingPistachio
    Weapon <|-- Fists
    Weapon <|-- ButterKnife
    Weapon <|-- LotusGun
    Weapon <|-- NutellaBomb
    Pickup <|-- PistachioPickup
    Pickup <|-- LifePickup
    Pickup <|-- AmmoPickup
    Pickup <|-- BombPickup
    Pickup <|-- SpeedBoostPickup
    Pickup <|-- JumpBoostPickup
    Pickup <|-- ShieldPickup
    Pickup <|-- BonusScorePickup
    Pickup <|-- KeyPickup
    GameState <|-- MenuState
    GameState <|-- PlayState
    GameState <|-- PauseState
    GameState <|-- GameOverState
    GameState <|-- VictoryState
    CombatPort <|.. CombatSystem
    Canvas <|-- SceneCanvas
    SceneCanvas <|-- RenderSurface
    Game *-- StateStack
    Game *-- ResourceManager
    Game *-- InputManager
    Game *-- RenderSurface
    StateStack *-- GameState
    PlayState *-- Level
    Level *-- Player
    Level *-- Enemy
    Level *-- Projectile
    Level *-- Pickup
    Level *-- BreakableCrate
    Level *-- PhysicsSystem
    Level *-- CombatSystem
    Level *-- Camera
    Level *-- TileMap
    Level *-- ParallaxBackground
    Player *-- Weapon
    Player *-- Animator
    Enemy *-- Animator
    Enemy *-- LootTable
    CombatSystem *-- ParticleSystem
    CombatSystem ..> CombatTarget
    LootTable ..> PistachioPickup
    Weapon ..> CombatPort
    Enemy ..> CombatPort
    ResourceManager *-- AssetManager
    AssetManager *-- Animation
    RenderSurface *-- SpriteRenderer
    SpriteRenderer --> AssetManager
    RenderSurface --> ResourceManager
    HUD ..> Level
```

## Ownership and lifetime

`Game` declares its window and resources before its `RenderSurface`, so they outlive the renderer's borrowed references. `ResourceManager` owns the `AssetManager`, font and sound buffers. The asset manager caches textures by file and gives animation clips shared ownership of their texture. Sprites borrow a texture for the duration of a draw. Each sound is destroyed before its buffer.

`StateStack`, `Level` and `Player` own polymorphic objects using `std::unique_ptr`. Their base classes have virtual destructors, so deleting through a base pointer destroys the concrete object. When advancing to the next stage, the current `Level` transfers its player with unique ownership and the destination level places that player at its spawn. Pushing the pause state preserves ownership of the active `PlayState` and its level.

During a simulation step, the level builds a list of borrowed `CombatTarget*` for characters and crates. The combat system queues projectile descriptions and hitboxes. After combat iteration, `Enemy::startDeath()` changes state once, so the level adds the enemy's defeat score and calls its `LootTable` exactly once. The enemy remains available for rendering until its death pose finishes. Drops are appended after pickup iteration and survive enemy removal.

`Animator` keeps elapsed time for a pose. `Animation` maps that time to a frame, using the clip's FPS and loop setting. `SpriteRenderer` applies the bottom-center pivot and horizontal facing against cached texture rectangles. Collision bounds stay in world coordinates and remain independent of art size, sprite changes, and enemy death poses.

`TileMap` stores solid terrain and one-way ledges separately. `PhysicsSystem` sweeps the ledges only on descent. Enemy constructors configure an ailment and its duration, and `Enemy::withAilment()` copies it into contact and projectile damage. `Player` owns the active effect timer. When the last life is lost, `Level` starts the camera's brief death shake and `PlayState` applies it to the entire view.

## Walk through a frame

1. `InputManager` translates SFML events into held movement and attack inputs, one-shot jump and weapon selection, and menu actions.
2. `Game` drives `StateStack::update()` at a fixed step. When `PlayState` is active, it calls `Level::update()`.
3. `Player` checks its selected `Weapon`. If it can fire, `Weapon::attack()` invokes the override. For example, `ButterKnife::perform()` submits a melee rectangle, while `NutellaBomb::perform()` submits a gravity-affected projectile with an explosion radius.
4. On the same step, `Enemy::update()` invokes each concrete enemy's decision logic, then applies common movement and contact rules. Dubai Chocolate overrides `Character::mitigate()` to reduce incoming damage.
5. Combat resolves against opposing teams. The level awards points and retires defeated enemies. The play state reads the result and requests a transition if the player died or reached an open exit.

## Extending the game

### Add an enemy

Define a class derived from `Enemy` under `game/include/enemies/` and implement its constructor and `behave(UpdateContext&)` in `game/src/enemies/`. Pass the desired nut range to the base constructor as a `LootTable`. For a ranged enemy, implement a private attack timer, call `context.combat.launch(...)` when it expires, and call `showAttack()` to play the attack pose. Override `drawWarning()` for a telegraph. Register the new ID and factory in `makeEnemy()`, then place the enemy with `enemy macaron 860 556` in a file under `assets/levels/`. Register the atlas clips and provide a procedural fallback in the art module.

### Add a weapon

Derive from `Weapon`, pass its cooldown, attack pose and optional ammo capacity to the constructor, and implement `perform(const AttackContext&)`. For a spread weapon, submit each shot to `context.combat.launch(...)`. Add a slot before `WeaponSlot::Count` and a corresponding entry in the weapon catalogue with its factory and supply ID. A row such as `pickup wafer 780 570 8` then unlocks or refills that slot. The inventory, number keys, cooldowns, damage resolution and HUD already use the shared contract and slot count.

### Add a pickup

Derive from `Pickup` and implement `apply(Player&)`. Supply the visual asset ID, fallback color and amount in the constructor. Register the factory under `makePickup()`. The same record format works for visible pickups and crate contents, such as `crate star 630 452 100` or `locked_crate golden 3280 424 0`.

The concrete classes own changing behavior. The level and factories own the wiring. That division illustrates single responsibility and the open/closed principle. Depending on the smaller `CombatPort` and `Canvas` contracts also lets the same gameplay work with an SFML desktop renderer or a headless test recorder.
