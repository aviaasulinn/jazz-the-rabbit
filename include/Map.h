#pragma once

#include "Constants.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <utility>

// Represents the tile-based map for a single level.
// Loads a character grid from a text file and provides collision queries.
//
// Legend for level files:
//   '#' = solid wall/platform
//   '.' = empty/air
//   'P' = player spawn
//   'R' = random enemy spawn
//   'C' = chasing enemy spawn
//   'F' = flying enemy spawn
//   'K' = boss spawn (level 3: one large enemy that takes many hits)
//   'N' = princess spawn (level 3: the rescue target behind the boss)
//   'o' = coin spawn
//   'r' = carrot spawn
//   'H' = shield spawn
//   'M' = magnet spawn
//   'B' = TNT bomb (collectible; detonates all on-screen enemies when picked up)
//   'E' = egg (collectible; hatches a helper bird that auto-fires at enemies)
//   'T' = trampoline (solid; bounces the player on landing)
//   'L' = ladder (non-solid; the player can climb up/down)
//   'V' = rope (non-solid; climbable like a ladder, drawn as a hanging rope)
//   '0'..'9' = fast-travel pipe endpoint. Two endpoints sharing the same digit
//              form a pipe: stepping into one whisks the player to the other.
//   'G' = level-exit gate. Reaching it (after all coins are collected)
//         completes the level.
//   'A' = acid pool (non-solid hazard; damages the player on contact).
//   'X' = crumbling block (solid; collapses shortly after being stepped on,
//         then reappears).
class Map {
public:
    // Load the map from a text file
    void loadFromFile(const std::string& filename);

    // Advance time-based tiles (crumbling blocks).
    void update(float deltaTime);

    // Draw all tiles
    void draw(sf::RenderWindow& window) const;

    // Tile collision queries
    bool isSolid(int row, int col) const;
    bool isSolidAt(const sf::Vector2f& worldPos) const;
    bool isTrampolineAt(const sf::Vector2f& worldPos) const;
    bool isLadderAt(const sf::Vector2f& worldPos) const;
    bool isRopeAt(const sf::Vector2f& worldPos) const;

    // True on anything the player can climb (ladder OR rope). Use this for the
    // player's climbing logic so both behave the same.
    bool isClimbableAt(const sf::Vector2f& worldPos) const;

    // Tiles enemies treat as walkable ground (solid '#' only). Ladders and
    // trampolines are excluded so enemies don't sink into ladder shafts or get
    // affected by trampolines; patrol enemies just turn at those tiles.
    bool isEnemyWalkableAt(const sf::Vector2f& worldPos) const;

    // True if worldPos falls inside an acid pool tile (a hazard).
    bool isAcidAt(const sf::Vector2f& worldPos) const;

    // True if worldPos is on an intact crumbling block. triggerCrumbleAt starts
    // its collapse countdown (no-op if it is already collapsing or gone).
    bool isCrumbleAt(const sf::Vector2f& worldPos) const;
    void triggerCrumbleAt(const sf::Vector2f& worldPos);

    // True if worldPos falls inside a fast-travel pipe endpoint tile.
    bool isPipeAt(const sf::Vector2f& worldPos) const;

    // If worldPos is on a pipe endpoint that has a paired exit, writes the
    // center of that exit tile into outDestCenter and returns true.
    bool getPipeDestination(const sf::Vector2f& worldPos,
                            sf::Vector2f& outDestCenter) const;

    // Level-exit gate ('G'). hasGoal() is false if the map has none.
    bool hasGoal() const;
    sf::Vector2f getGoalTopLeft() const;
    sf::FloatRect getGoalBounds() const; // the gate tile's rectangle

    // Princess rescue target ('N'). hasPrincess() is false if the map has none.
    bool hasPrincess() const;
    sf::Vector2f getPrincessSpawn() const; // tile top-left

    // Map dimensions
    sf::Vector2f getTileSize() const;
    sf::Vector2i getMapSize() const; // size in tiles (cols, rows)

    // Spawn positions parsed from the file
    sf::Vector2f getPlayerSpawn() const;
    std::vector<sf::Vector2f> getEnemySpawns(char type) const;
    std::vector<sf::Vector2f> getCoinSpawns() const;
    std::vector<sf::Vector2f> getCarrotSpawns() const;
    std::vector<sf::Vector2f> getTNTSpawns() const;
    std::vector<sf::Vector2f> getEggSpawns() const;
    std::vector<sf::Vector2f> getPowerUpSpawns(char type) const;

private:
    // Build the static tile geometry into m_tileVertices. Called once from
    // loadFromFile so draw() can blast the whole map in a single draw call
    // instead of constructing and drawing a shape per tile every frame.
    void buildTileGeometry();

    // Draw one sprite per tile position (used for trampolines/ladders/ropes
    // when their texture is present). No-op if tex is null or tiles is empty.
    // `scale` > 1 draws the sprite larger than its tile, centered horizontally
    // and bottom-aligned so it overflows upward (used for the trampoline).
    void drawTileSprites(sf::RenderWindow& window, const sf::Texture* tex,
                         const std::vector<sf::Vector2f>& tiles,
                         float scale = 1.f) const;

    // Draw the crumbling blocks (dynamic: their state changes at runtime, so
    // they can't live in the static vertex array).
    void drawCrumbles(sf::RenderWindow& window) const;

    std::vector<std::vector<char>> m_grid;
    sf::Vector2f m_tileSize{Constants::TILE_SIZE, Constants::TILE_SIZE};
    // Parsed from the level filename (e.g. level2.txt -> 2). Picks the
    // per-level wall texture ("wall level <n>.png").
    int m_levelNumber = 1;

    // Pre-built triangle geometry for the shape-drawn tiles (pipes, acid, and
    // any of wall/trampoline/ladder/rope whose sprite is missing). One draw call.
    sf::VertexArray m_tileVertices{sf::PrimitiveType::Triangles};

    // Textured triangle geometry for '#' walls (one draw call with the wall
    // texture). Empty when no wall texture is present (walls fall back to shapes
    // in m_tileVertices instead).
    const sf::Texture* m_wallTex = nullptr;
    sf::VertexArray m_wallVertices{sf::PrimitiveType::Triangles};

    // Optional tile textures (null if the file is missing -> shape fallback),
    // and the positions to stamp each one at. Filled in buildTileGeometry.
    const sf::Texture* m_trampolineTex = nullptr;
    const sf::Texture* m_ladderTex     = nullptr;
    const sf::Texture* m_ropeTex       = nullptr;
    const sf::Texture* m_pipeTex       = nullptr; // fast-travel pipe (black hole)
    std::vector<sf::Vector2f> m_trampolineTiles;
    std::vector<sf::Vector2f> m_ladderTiles;
    std::vector<sf::Vector2f> m_ropeTiles;

    // Acid pool ('A'): animated bubbling frames stamped over each acid tile.
    // Empty -> the shape fallback in buildTileGeometry is used instead.
    std::vector<const sf::Texture*> m_acidFrames;
    std::vector<sf::Vector2f> m_acidTiles;
    std::size_t m_acidFrameIndex = 0;
    float m_acidFrameTimer = 0.f;

    // A fast-travel pipe endpoint: its id (the digit) and tile top-left.
    struct PipeEndpoint {
        int id;
        sf::Vector2f topLeft;
    };

    // Level-exit gate, parsed from a 'G' tile.
    bool m_hasGoal = false;
    sf::Vector2f m_goalTopLeft;

    // Princess rescue target, parsed from an 'N' tile.
    bool m_hasPrincess = false;
    sf::Vector2f m_princessSpawn;

    // Crumbling block state. The grid keeps 'X' while the block is solid and
    // becomes '.' once it has collapsed; this tracks the collapse/respawn timer.
    struct Crumble {
        int row, col;
        bool triggered = false; // player stepped on it; counting down to collapse
        bool gone = false;      // collapsed; counting down to respawn
        float timer = 0.f;
    };
    std::vector<Crumble> m_crumbles;

    // Cached spawn positions
    sf::Vector2f m_playerSpawn;
    std::vector<std::pair<char, sf::Vector2f>> m_enemySpawns;
    std::vector<sf::Vector2f> m_coinSpawns;
    std::vector<sf::Vector2f> m_carrotSpawns;
    std::vector<sf::Vector2f> m_tntSpawns;
    std::vector<sf::Vector2f> m_eggSpawns;
    std::vector<std::pair<char, sf::Vector2f>> m_powerUpSpawns;
    std::vector<PipeEndpoint> m_pipes;
};
