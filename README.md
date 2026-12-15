# Jazz the Rabbit – Adventure Edition

A classic-style 2D platformer written in C++ with SFML 3.0.0, built as the final project of an Object-Oriented Programming and Game Development course.

Team project by Avia Asulin, Shira Ahikam and Shirel Amar.

## Gameplay

Guide Jazz the Rabbit through three tile-based levels loaded from text files. Jazz can run, jump and double-jump, climb ladders and ropes, bounce on trampolines and travel through teleport pipes, while avoiding acid pits, crumbling blocks and enemies.

- **Levels 1–2:** collect every coin to open the exit gate.
- **Level 3:** defeat the boss guarding the princess (20 hits), then reach her to win.
- **Health:** 5 lives shown in the HUD. Getting hit triggers a short invincibility window. Carrots restore health, and lives carry over between levels.

### Enemies

| Enemy | Behavior |
| --- | --- |
| Patroller | Wanders randomly, changes direction every 2 seconds and shoots |
| Chaser | Chases the player within a 1,200 px detection range and climbs ladders |
| Flyer | Moves in a sine-wave path, unaffected by gravity |
| Boss | Advances slowly, shoots, throws arcing bombs and jumps away when the player gets too close |

### Power-ups and items

| Item | Effect |
| --- | --- |
| Shield | Blocks damage for 8 seconds |
| Coin magnet | Pulls coins within 300 px for 6 seconds |
| TNT | Thrown in an arc, deals area damage on explosion |
| Egg | Hatches a helper bird that auto-shoots the nearest enemy within 650 px |

### Controls

| Key | Action |
| --- | --- |
| Arrow keys | Move and climb |
| Space / Up | Jump (press twice quickly to double-jump) |
| X | Shoot |
| Z | Throw TNT |
| M | Mute / unmute (works on every screen) |
| Esc | Pause, or go back in menus |
| Mouse | Menu selection and sound button |

## Architecture

### Design patterns

- **State:** each game state (Menu, Help, Playing, Paused, GameOver, Victory) is a separate class derived from `Screen` with a shared `handleEvent / update / draw` interface. `Game` delegates to the current state.
- **Factory:** `StateFactory` creates screens from a registry of creator functions (`std::function<std::unique_ptr<Screen>()>`). Adding a new state means registering one creator, following the Open/Closed principle.
- **Singleton:** `ResourceManager` (cached textures, fonts and sounds) and `AudioManager` (overlapping sound effects and background music).

### Class hierarchy (main parts)

```
GameObject (abstract, AABB collision)
├── MovingObject (velocity, gravity)
│   ├── Player
│   └── Enemy
│       ├── RandomEnemy
│       ├── ChasingEnemy
│       ├── FlyingEnemy
│       └── Boss
├── Collectible (Coin, Carrot, TNT, Egg)
├── PowerUp (Shield, MagnetCoins)
└── Projectile, ThrownTNT, BossBomb, HelperBird, Princess
```

`Level` owns all game objects in polymorphic lists of `std::unique_ptr` and handles collisions, spawning, the camera and level-end logic. `Map` loads the tile map and builds its geometry. `LevelManager` handles level order and transitions.

### Templates

- `getOrLoad<Resource>`: one cached loader for textures, fonts and sounds, using `if constexpr` to pick the right load function at compile time.
- `removeInactive<T>`: removes dead objects from all seven object lists with the erase-remove idiom.
- `spawnAt<Object, Base>`: creates an object at a spawn point and adds it to a polymorphic list.
- `forEachPlayerHit<T, Action>`: an STL-style algorithm that runs a callable (including capturing lambdas) on every active object the player touches.

## Notable algorithms

- **Tile-based collision resolution:** floor snapping only while falling, separate left/right wall push-out, ceiling bounce only while rising, and special handling while climbing ladders.
- **Delta-time capping:** long frames (for example while textures load) are capped at `MAX_DELTA_TIME`, so fast objects don't tunnel through walls.
- **Pre-built tile geometry:** all static tiles are built once into an `sf::VertexArray`, so the whole map is drawn in a single GPU draw call.
- **Crumbling block state machine:** intact → triggered → crumbling (0.5 s) → collapsed → restored (3 s).
- **Boss AI:** advances toward the player, escapes with a back-jump when the player is too close (with a cooldown), throws ballistic bombs and stays within a patrol radius around the princess.
- **Double jump** with a 0.25 s window, **camera clamping** to the map bounds with pixel rounding to prevent jitter, **sine-wave** flight, **radius-based** blast damage and nearest-enemy search.

## Error handling

A failed resource load throws `std::runtime_error`. Every load site catches it and falls back to shapes drawn in code, so the game keeps running even when assets are missing.

## Extending the game

- **New level:** add a text file to `levels/` and list it in `levels.txt`. No code changes needed.
- **New game state:** register one creator function in `StateFactory`.
- **New enemy, item or power-up:** add a derived class. The existing `Level` logic doesn't need major changes.

## Building

Requires CMake and SFML 3.0.0.

1. Open the project folder in Visual Studio (File → Open → Folder). Visual Studio detects `CMakeLists.txt` automatically.
2. Select the preset and build.
3. Run the game. The window opens at 1200×900.

## Known limitations

- Resizing the window is not supported and may stretch the image or offset mouse clicks in menus.
- AABB hitboxes can be slightly larger than the sprites, so rare edge hits may register without visible contact.
