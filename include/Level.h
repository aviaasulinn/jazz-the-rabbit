#pragma once

#include "Map.h"
#include "Player.h"
#include "Enemy.h"
#include "Collectible.h"
#include "PowerUp.h"
#include "Projectile.h"
#include "ThrownTNT.h"
#include "BossBomb.h"
#include "HelperBird.h"
#include "Princess.h"
#include "ScoreManager.h"
#include "Constants.h"
#include <algorithm>
#include <memory>
#include <vector>

// Represents a single game level.
// Owns the map, player, and all game objects for that level.
class Level {
public:
    // Load the level from a text file
    void loadFromFile(const std::string& filename);

    // Per-frame update and draw
    void update(float deltaTime);
    void draw(sf::RenderWindow& window) const;

    // Draw the (parallax-style fixed) background. Caller should switch to
    // a screen-space view before calling this.
    void drawBackground(sf::RenderWindow& window) const;

    // Update the camera to follow the player, clamped to map bounds.
    void updateCamera();

    // The camera view through which the world is drawn.
    const sf::View& getCamera() const { return m_camera; }

    // Forward input events to game objects (e.g. player jump)
    void handleEvent(const sf::Event& event);

    // Access the player
    Player& getPlayer();
    const Player& getPlayer() const;

    // Check if the level is complete (all collectibles gathered or exit reached)
    bool isCompleted() const;

    // Boss-level queries, used by the HUD to show the right objective banner.
    bool isBossLevel() const { return m_hasBoss; }
    bool isBossDefeated() const { return m_bossDefeated; }

    // Set the score manager reference for collectible scoring
    void setScoreManager(ScoreManager* scoreManager);

private:
    // Erase every object whose isActive() turned false. One template serves
    // all the object lists below (enemies, collectibles, projectiles...).
    template <typename T>
    static void removeInactive(std::vector<std::unique_ptr<T>>& objects) {
        objects.erase(
            std::remove_if(objects.begin(), objects.end(),
                [](const auto& o) { return !o->isActive(); }),
            objects.end());
    }

    // Construct an Object at every spawn position and append it to a list of
    // Base pointers (Object derives from Base, or is Base itself). Covers the
    // common spawn case; objects needing extra setup (e.g. setTarget) are
    // still built with an explicit loop.
    template <typename Object, typename Base>
    static void spawnAt(const std::vector<sf::Vector2f>& positions,
                        std::vector<std::unique_ptr<Base>>& out) {
        for (const auto& pos : positions)
            out.push_back(std::make_unique<Object>(pos));
    }

    // Run action(obj) on every active object in the list that the player is
    // touching. Action is a template parameter (any callable taking T&), so
    // capturing lambdas work directly — STL-algorithm style.
    template <typename T, typename Action>
    void forEachPlayerHit(std::vector<std::unique_ptr<T>>& objects,
                          Action action) {
        for (auto& obj : objects)
            if (obj->isActive() && m_player->collidesWith(*obj))
                action(*obj);
    }

    // Create game objects based on map spawn points
    void spawnObjects();

    // Detect and resolve collisions between objects
    void handleCollisions();

    // Advance thrown dynamite: move each stick, and detonate it on contact with
    // an enemy or wall (or when its fuse expires).
    void updateThrownTnts(float deltaTime);

    // Detonate at a point: defeat every enemy within TNT_BLAST_RADIUS and spawn
    // an explosion flash. Triggered by a thrown stick of dynamite.
    void explodeAt(const sf::Vector2f& center);

    // Advance the boss's thrown bombs: each arcs, then explodes on the
    // floor/player (or fuse end), hurting the player if within the blast.
    void updateBossBombs(float deltaTime);

    // Make helper birds follow the player and auto-fire at nearby enemies.
    void updateBirds(float deltaTime);

    // Remove defeated enemies and collected items
    void removeInactiveObjects();

    // True once every coin in the level has been collected. The level is
    // completed when this holds AND the player reaches the goal gate.
    bool allCoinsCollected() const;

    // True while at least one (undefeated) Boss is still in the level. Used to
    // detect when the level-3 boss has been beaten.
    bool anyBossAlive() const;

    // Draw the level-exit gate (locked grey until all coins are collected,
    // then glowing green).
    void drawGoal(sf::RenderWindow& window) const;

    // Fast-travel pipes: start whisking the player toward a pipe exit, and
    // advance that motion each frame until they arrive.
    void beginWarp(const sf::Vector2f& destCenter, const sf::Vector2f& playerSize);
    void updateWarp(float deltaTime);

    Map m_map;
    std::unique_ptr<Player> m_player;
    std::vector<std::unique_ptr<Enemy>> m_enemies;
    std::vector<std::unique_ptr<Collectible>> m_collectibles;
    std::vector<std::unique_ptr<PowerUp>> m_powerUps;
    std::vector<std::unique_ptr<Projectile>> m_projectiles;
    std::vector<std::unique_ptr<ThrownTNT>> m_thrownTnts;
    std::vector<std::unique_ptr<HelperBird>> m_birds;

    // Level-3 rescue: the princess behind the boss, and boss-defeat tracking.
    // When m_hasBoss is set and no boss remains alive, m_bossDefeated latches
    // true and the level is completed (the final victory).
    std::unique_ptr<Princess> m_princess;
    bool m_hasBoss = false;
    bool m_bossDefeated = false;

    // Bombs the boss has thrown, and their textured explosion flashes.
    std::vector<std::unique_ptr<BossBomb>> m_bossBombs;
    struct BombBlast {
        sf::Vector2f center;
        float timer; // counts down from BOSS_BOMB_EXPLOSION_TIME to 0
    };
    std::vector<BombBlast> m_bombBlasts;
    const sf::Texture* m_bombExplosionTex = nullptr;

    // Short-lived blast flashes (purely visual), drawn as expanding circles.
    struct Explosion {
        sf::Vector2f center;
        float timer; // counts down from TNT_EXPLOSION_TIME to 0
    };
    std::vector<Explosion> m_explosions;

    std::unique_ptr<sf::Sprite> m_background;

    // Optional level-exit door textures (null -> drawGoal draws the gate shape).
    // Picked by state: locked until all coins are collected, then open.
    const sf::Texture* m_doorClosedTex = nullptr;
    const sf::Texture* m_doorOpenTex   = nullptr;
    // The world camera covers only the play area (above the HUD panel). Its
    // viewport is set in loadFromFile so the world renders in the top strip of
    // the window and never under the HUD.
    sf::View m_camera{sf::FloatRect({0.f, 0.f},
                      {Constants::WINDOW_WIDTH, Constants::PLAY_AREA_HEIGHT})};

    ScoreManager* m_scoreManager = nullptr; // non-owning
    bool m_completed = false;

    // Fast-travel pipe state.
    bool m_warping = false;            // true while being whisked through a pipe
    sf::Vector2f m_warpTarget;         // player top-left position to arrive at
    bool m_pipeLocked = false;         // suppress re-trigger until player exits
};








/*
#########################################################################################
#.......................................................................................#
#...................................................................................o...#
#...............F.................................F..............................o....o.#
#..................................................................................1..o.#
#.....R..L1.......o.....H.R.......o...L.r.R.........o.....R.........o.L...R.....roR.L.M.#
#.#######L###...######V######...######L######...######V######...######L######...####L####
#........L............V...............L...............V...............L.............L...#
#........L............V...............L...............V...............L.............L...#
#........L....o.......V.......F.......L...............V...............L.............L...#
#........L............V...............L...............V.....F.........L.............L...#
#........L............V...............L...............V...............L.............L...#
#.....o..L....o...C...V.o...........R.L...o.......R...V.r.o.......C...L...o.........L...#
#.#######L###...######V######...######L######...######V######...######L######...####L####
#........L............V...............L...............V...............L.............L...#
#........L....o.......V...............L.......o.......V...............L.............L...#
#........L............V...........F...L...............V...............L.............L...#
#........L............V...............L...............V...............L.............L...#
#........L....o.......V...............L.......o.......V...............L.............L...#
#.....o..L..........R.V.r.........o...L...C.........B.V...o...........L.R.o.........L...#
#.#######L###...######V######...######L######...######V######...######L######...####L####
#........L....o.......................L.......o.......................L.............L...#
#........L............................L...............................L.............L...#
#..P.....L....T...................o...L.......T.....o...........o.....L.......o.....L...#
##############################T##########################################################*/
