#include "Level.h"
#include "RandomEnemy.h"
#include "ChasingEnemy.h"
#include "FlyingEnemy.h"
#include "Boss.h"
#include "BossBomb.h"
#include "Coin.h"
#include "Carrot.h"
#include "TNT.h"
#include "Egg.h"
#include "Shield.h"
#include "MagnetCoins.h"
#include "ResourceManager.h"
#include "AudioManager.h"
#include "Constants.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

void Level::loadFromFile(const std::string& filename) {
    m_map.loadFromFile(filename);
    m_player = std::make_unique<Player>(m_map.getPlayerSpawn());
    spawnObjects();
    m_completed = false;
    m_warping = false;
    m_pipeLocked = false;

    // Confine the world to the top strip of the window, leaving the bottom
    // HUD_HEIGHT pixels as a separate panel for the HUD (drawn over the
    // default view in PlayScreen). The camera is recreated with each Level, so
    // its viewport is (re)applied here.
    m_camera.setViewport(sf::FloatRect(
        {0.f, 0.f},
        {1.f, Constants::PLAY_AREA_HEIGHT / Constants::WINDOW_HEIGHT}));

    try {
        // Pick the per-level background from the level number in the filename,
        // e.g. "levels/level2.txt" -> "level 2 backGround.png". Falls back to
        // level 1's background if no digit is found.
        std::string bgPath =
            "resources/textures/background/level 1 backGround.png";
        for (char c : filename) {
            if (c >= '1' && c <= '9') {
                bgPath = std::string("resources/textures/background/level ")
                       + c + " backGround.png";
                break;
            }
        }
        auto& texture = ResourceManager::instance().getTexture(bgPath);
        m_background = std::make_unique<sf::Sprite>(texture);
        // Scale the background to fill the window
        sf::Vector2u texSize = texture.getSize();
        m_background->setScale(
            {Constants::WINDOW_WIDTH / static_cast<float>(texSize.x),
             Constants::WINDOW_HEIGHT / static_cast<float>(texSize.y)});
    } catch (...) {
        // Texture missing - draw() will skip the background
    }

    // Optional level-exit door textures (locked / open). Any that fail to load
    // stay null and drawGoal() falls back to the drawn gate for that state.
    auto tryLoad = [](const char* path) -> const sf::Texture* {
        try { return &ResourceManager::instance().getTexture(path); }
        catch (...) { return nullptr; }
    };
    m_doorClosedTex = tryLoad("resources/textures/world/door closed.png");
    m_doorOpenTex   = tryLoad("resources/textures/world/door opened.png");
    m_bombExplosionTex =
        tryLoad("resources/textures/characters/enemies/boss/boss Explosion.png");
}

void Level::update(float deltaTime) {
    if (!m_player) return;

    // Tick time-based tiles (crumbling blocks collapse/respawn).
    m_map.update(deltaTime);

    sf::Vector2f pBounds = m_player->getBounds().size;
    sf::Vector2f pCenter = m_player->getPosition()
                         + sf::Vector2f{pBounds.x / 2.f, pBounds.y / 2.f};

    // ---- Fast-travel pipes ----
    // While warping the player is on rails: drive them to the exit at top
    // speed and freeze the rest of the level for the (very brief) trip.
    if (m_warping) {
        updateWarp(deltaTime);
        return;
    }
    // Probe the pipe at several heights along the player's vertical center line,
    // not just the exact center: a tall player's center can sit a tile above a
    // low pipe endpoint and miss it, so one endpoint would warp and its (lower)
    // pair wouldn't. Sampling the body catches the pipe wherever it overlaps.
    const float pipeProbes[] = {0.2f, 0.4f, 0.6f, 0.8f};
    const float pipeX = pCenter.x;
    const float pipeTop = m_player->getPosition().y;
    if (m_pipeLocked) {
        // Released once no part of the player still overlaps a pipe, so they can
        // come back through later without an instant ping-pong.
        bool stillOnPipe = false;
        for (float f : pipeProbes)
            if (m_map.isPipeAt({pipeX, pipeTop + pBounds.y * f})) { stillOnPipe = true; break; }
        if (!stillOnPipe) m_pipeLocked = false;
    } else {
        for (float f : pipeProbes) {
            sf::Vector2f destCenter;
            if (m_map.getPipeDestination({pipeX, pipeTop + pBounds.y * f}, destCenter)) {
                beginWarp(destCenter, pBounds);
                return;
            }
        }
    }

    // Tell the player whether it's currently overlapping a ladder or rope so it
    // can decide between gravity and climbing in its own update. We check the
    // center, the lower body, AND just below the feet. That last probe is what
    // lets the player climb DOWN: when standing on top of a ladder/rope the
    // climbable tile is the one under the feet, not within the body.
    const float px = pCenter.x;
    const float ptop = m_player->getPosition().y;
    m_player->setOnLadder(m_map.isClimbableAt({px, ptop + pBounds.y * 0.5f})
                          || m_map.isClimbableAt({px, ptop + pBounds.y - 4.f})
                          || m_map.isClimbableAt({px, ptop + pBounds.y + 2.f}));

    m_player->update(deltaTime);
    // Pick up a new bullet from the player if they want to shoot
    if (auto bullet = m_player->tryShoot()) {
        m_projectiles.push_back(std::move(bullet));
    }
    // Pick up a thrown stick of dynamite if the player pressed Z (and has one)
    if (auto tnt = m_player->tryThrowTnt()) {
        m_thrownTnts.push_back(std::move(tnt));
    }
    for (auto& enemy : m_enemies) {
        // Tell climbing enemies (e.g. ChasingEnemy) whether they're on a
        // ladder/rope so they can follow the player up and down. Like the
        // player, we probe the center AND near the feet so a tall enemy still
        // registers while standing on a platform's ladder hole.
        if (enemy->canClimb()) {
            sf::Vector2f eSize = enemy->getBounds().size;
            sf::Vector2f eCenter = enemy->getPosition() + eSize / 2.f;
            sf::Vector2f eFeet{eCenter.x,
                               enemy->getPosition().y + eSize.y - 4.f};
            enemy->setOnLadder(m_map.isClimbableAt(eCenter)
                               || m_map.isClimbableAt(eFeet));
        }
        enemy->update(deltaTime);
        if (enemy->isActive() && !enemy->isDefeated()) {
            if (auto bullet = enemy->tryShoot()) {
                m_projectiles.push_back(std::move(bullet));
            }
            // The boss lobs a bomb toward the player every few seconds.
            if (auto* boss = dynamic_cast<Boss*>(enemy.get())) {
                if (auto bomb = boss->tryThrowBomb())
                    m_bossBombs.push_back(std::move(bomb));
            }
        }
    }
    for (auto& collectible : m_collectibles) collectible->update(deltaTime);
    for (auto& powerUp : m_powerUps) powerUp->update(deltaTime);
    if (m_princess) m_princess->update(deltaTime);

    // Helper birds follow the player and auto-fire at nearby enemies; their
    // bullets join the projectile list and are handled like the player's.
    updateBirds(deltaTime);

    for (auto& projectile : m_projectiles) projectile->update(deltaTime);

    // Thrown dynamite: fly, then detonate on contact (handled inside).
    updateThrownTnts(deltaTime);

    // Boss bombs: arc, then explode on the floor/player.
    updateBossBombs(deltaTime);

    // Age the explosion flashes and drop the finished ones.
    for (auto& ex : m_explosions) ex.timer -= deltaTime;
    m_explosions.erase(
        std::remove_if(m_explosions.begin(), m_explosions.end(),
            [](const Explosion& e) { return e.timer <= 0.f; }),
        m_explosions.end());
    for (auto& bl : m_bombBlasts) bl.timer -= deltaTime;
    m_bombBlasts.erase(
        std::remove_if(m_bombBlasts.begin(), m_bombBlasts.end(),
            [](const BombBlast& b) { return b.timer <= 0.f; }),
        m_bombBlasts.end());

    // Coin magnet: while the powerup is active, pull nearby collectibles
    // toward the player so they fly into the score.
    if (m_player->hasMagnet()) {
        sf::Vector2f playerBounds = m_player->getBounds().size;
        sf::Vector2f playerCenter = m_player->getPosition()
            + sf::Vector2f{playerBounds.x / 2.f, playerBounds.y / 2.f};
        constexpr float magnetRadius = Constants::MAGNET_RADIUS;
        constexpr float magnetRadius2 = magnetRadius * magnetRadius;
        constexpr float pullSpeed = Constants::MAGNET_PULL_SPEED;
        for (auto& collectible : m_collectibles) {
            if (!collectible->isActive()) continue;
            sf::Vector2f d = playerCenter - collectible->getPosition();
            if (d.x * d.x + d.y * d.y < magnetRadius2) {
                collectible->attractTo(playerCenter, pullSpeed, deltaTime);
            }
        }
    }

    handleCollisions();
    removeInactiveObjects();

    // Boss arena (level 3): once the boss has been beaten, latch the win.
    if (m_hasBoss && !m_bossDefeated && !anyBossAlive())
        m_bossDefeated = true;

    // Level complete:
    //  - Boss level: once the boss is beaten, walk to the freed princess to
    //    rescue her and win (the boss had blocked the path to her).
    //  - Otherwise: every coin collected AND the player reaches the exit gate.
    if (!m_completed) {
        if (m_hasBoss) {
            if (m_bossDefeated) {
                if (m_princess) {
                    if (m_player->getBounds().findIntersection(m_princess->getBounds()))
                        m_completed = true;
                } else {
                    m_completed = true; // boss level with no princess: defeat = win
                }
            }
        } else if (m_map.hasGoal() && allCoinsCollected()) {
            if (m_player->getBounds().findIntersection(m_map.getGoalBounds()))
                m_completed = true;
        }
    }
}

bool Level::anyBossAlive() const {
    for (const auto& e : m_enemies)
        if (e->isActive() && !e->isDefeated() && dynamic_cast<const Boss*>(e.get()))
            return true;
    return false;
}

bool Level::allCoinsCollected() const {
    for (const auto& c : m_collectibles)
        if (c->isActive() && c->isCoin()) return false;
    return true;
}

void Level::draw(sf::RenderWindow& window) const {
    m_map.draw(window);
    drawGoal(window);
    for (const auto& collectible : m_collectibles) collectible->draw(window);
    for (const auto& powerUp : m_powerUps) powerUp->draw(window);
    // Princess is drawn before the enemies so the boss stands in front of her.
    if (m_princess) m_princess->draw(window);
    for (const auto& enemy : m_enemies) enemy->draw(window);
    for (const auto& projectile : m_projectiles) projectile->draw(window);
    for (const auto& tnt : m_thrownTnts) tnt->draw(window);
    for (const auto& bomb : m_bossBombs) bomb->draw(window);
    for (const auto& bird : m_birds) bird->draw(window);
    if (m_player) m_player->draw(window);

    // Boss-bomb explosions: the explosion texture, grown and faded over its
    // short lifetime (falls back to an orange flash if the texture is missing).
    for (const auto& bl : m_bombBlasts) {
        float t = 1.f - bl.timer / Constants::BOSS_BOMB_EXPLOSION_TIME; // 0 -> 1
        t = std::clamp(t, 0.f, 1.f);
        float size = Constants::BOSS_BOMB_BLAST_RADIUS * 2.f * (0.55f + 0.45f * t);
        auto alpha = static_cast<std::uint8_t>(255.f * (1.f - t));
        if (m_bombExplosionTex) {
            sf::Sprite spr(*m_bombExplosionTex);
            sf::Vector2u ts = m_bombExplosionTex->getSize();
            // Bottom-center origin so the blast sits on the floor and grows up.
            spr.setOrigin({ts.x / 2.f, static_cast<float>(ts.y)});
            spr.setScale({size / static_cast<float>(ts.x),
                          size / static_cast<float>(ts.y)});
            spr.setPosition(bl.center);
            spr.setColor(sf::Color(255, 255, 255, alpha));
            window.draw(spr);
        } else {
            float radius = size / 2.f;
            sf::CircleShape c(radius);
            c.setOrigin({radius, radius * 2.f}); // bottom-center
            c.setPosition(bl.center);
            c.setFillColor(sf::Color(255, 140, 40, alpha));
            window.draw(c);
        }
    }

    // Explosion flashes on top: a circle that expands to the blast radius and
    // fades out over its short lifetime.
    for (const auto& ex : m_explosions) {
        float p = 1.f - ex.timer / Constants::TNT_EXPLOSION_TIME; // 0 -> 1
        p = std::clamp(p, 0.f, 1.f);
        float radius = Constants::TNT_BLAST_RADIUS * p;
        auto alpha = static_cast<std::uint8_t>(220.f * (1.f - p));
        sf::CircleShape blast(radius);
        blast.setOrigin({radius, radius});
        blast.setPosition(ex.center);
        blast.setFillColor(sf::Color(255, 160, 40, alpha));
        blast.setOutlineColor(sf::Color(255, 240, 180, alpha));
        blast.setOutlineThickness(3.f);
        window.draw(blast);
    }
}

void Level::drawBackground(sf::RenderWindow& window) const {
    if (m_background) window.draw(*m_background);
}

void Level::drawGoal(sf::RenderWindow& window) const {
    if (!m_map.hasGoal()) return;
    sf::Vector2f tile = m_map.getTileSize();
    sf::Vector2f p = m_map.getGoalTopLeft();
    const bool open = allCoinsCollected();

    // A 1-tile-wide, 2-tile-tall gate standing on the goal tile.
    sf::Vector2f size{tile.x, tile.y * 2.f};
    sf::Vector2f pos{p.x, p.y - tile.y};

    // If a door texture for the current (locked/open) state is loaded, draw it
    // (enlarged) and skip the drawn gate below. It's centered over the goal
    // tile with its base resting on it, so the overflow grows upward/sideways.
    const sf::Texture* doorTex = open ? m_doorOpenTex : m_doorClosedTex;
    if (doorTex) {
        sf::Vector2f drawSize{size.x * Constants::DOOR_DRAW_SCALE,
                              size.y * Constants::DOOR_DRAW_SCALE};
        sf::Vector2f drawPos{p.x + tile.x / 2.f - drawSize.x / 2.f,
                             (p.y + tile.y) - drawSize.y};
        sf::Sprite sprite(*doorTex);
        sf::Vector2u ts = doorTex->getSize();
        sprite.setScale({drawSize.x / static_cast<float>(ts.x),
                         drawSize.y / static_cast<float>(ts.y)});
        sprite.setPosition(drawPos);
        window.draw(sprite);
        return;
    }

    sf::RectangleShape gate(size);
    gate.setPosition(pos);
    gate.setFillColor(open ? sf::Color(60, 200, 90) : sf::Color(95, 95, 95));
    gate.setOutlineColor(open ? sf::Color(220, 255, 200) : sf::Color(60, 60, 60));
    gate.setOutlineThickness(3.f);
    window.draw(gate);

    // Inner doorway panel.
    sf::Vector2f inner{size.x * 0.5f, size.y * 0.68f};
    sf::RectangleShape door(inner);
    door.setPosition({pos.x + size.x * 0.25f, pos.y + size.y * 0.32f});
    door.setFillColor(open ? sf::Color(30, 120, 55) : sf::Color(55, 55, 55));
    window.draw(door);
}

void Level::updateCamera() {
    if (!m_player) return;

    sf::Vector2f viewSize = m_camera.getSize();
    sf::Vector2f playerPos = m_player->getPosition();
    sf::Vector2f playerBounds = m_player->getBounds().size;
    sf::Vector2f playerCenter{playerPos.x + playerBounds.x / 2.f,
                              playerPos.y + playerBounds.y / 2.f};

    sf::Vector2i mapTiles = m_map.getMapSize();
    sf::Vector2f tileSize = m_map.getTileSize();
    float mapW = static_cast<float>(mapTiles.x) * tileSize.x;
    float mapH = static_cast<float>(mapTiles.y) * tileSize.y;

    float halfW = viewSize.x / 2.f;
    float halfH = viewSize.y / 2.f;

    // If the map is wider/taller than the window, clamp the camera so it never
    // shows past the map edges. Otherwise center the (small) map in the view.
    float camX = (mapW <= viewSize.x) ? mapW / 2.f
                                      : std::clamp(playerCenter.x, halfW, mapW - halfW);
    float camY = (mapH <= viewSize.y) ? mapH / 2.f
                                      : std::clamp(playerCenter.y, halfH, mapH - halfH);

    // Round to integer pixels to avoid sub-pixel jitter on tile edges
    m_camera.setCenter({std::round(camX), std::round(camY)});
}

void Level::handleEvent(const sf::Event& event) {
    // Controls are locked while the pipe is whisking the player along.
    if (m_player && !m_warping) m_player->handleInput(event);
}

void Level::beginWarp(const sf::Vector2f& destCenter, const sf::Vector2f& playerSize) {
    m_warping = true;
    // Aim so the player's center lands on the exit tile center.
    m_warpTarget = destCenter - playerSize / 2.f;
    m_player->setVelocity({0.f, 0.f});
}

void Level::updateWarp(float deltaTime) {
    sf::Vector2f pos = m_player->getPosition();
    sf::Vector2f toTarget = m_warpTarget - pos;
    float dist = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y);
    float step = Constants::PIPE_WARP_SPEED * deltaTime;

    if (dist <= step || dist == 0.f) {
        // Arrived: drop the player at the exit and hand control back. Gravity
        // and collisions resume next frame, snapping them onto the floor.
        m_player->setPosition(m_warpTarget);
        m_player->setVelocity({0.f, 0.f});
        m_warping = false;
        m_pipeLocked = true; // don't immediately warp back out of the exit
    } else {
        m_player->setPosition(pos + toTarget * (step / dist));
        m_player->setVelocity({0.f, 0.f});
    }
}

Player& Level::getPlayer() { return *m_player; }
const Player& Level::getPlayer() const { return *m_player; }
bool Level::isCompleted() const { return m_completed; }
void Level::setScoreManager(ScoreManager* scoreManager) { m_scoreManager = scoreManager; }

void Level::spawnObjects() {
    m_enemies.clear();
    m_collectibles.clear();
    m_powerUps.clear();
    m_birds.clear();
    m_projectiles.clear();
    m_thrownTnts.clear();
    m_explosions.clear();
    m_bossBombs.clear();
    m_bombBlasts.clear();
    m_princess.reset();
    m_hasBoss = false;
    m_bossDefeated = false;

    spawnAt<RandomEnemy>(m_map.getEnemySpawns('R'), m_enemies);
    for (const auto& pos : m_map.getEnemySpawns('C')) {
        auto enemy = std::make_unique<ChasingEnemy>(pos);
        enemy->setTarget(m_player.get());
        m_enemies.push_back(std::move(enemy));
    }
    spawnAt<FlyingEnemy>(m_map.getEnemySpawns('F'), m_enemies);

    // Level-3 boss: one large enemy that chases and shoots the player.
    auto bossSpawns = m_map.getEnemySpawns('K');
    for (const auto& pos : bossSpawns) {
        auto boss = std::make_unique<Boss>(pos);
        boss->setTarget(m_player.get());
        m_enemies.push_back(std::move(boss));
    }
    m_hasBoss = !bossSpawns.empty();

    // The princess waits behind the boss. Her spawn tile sits just above the
    // floor, so drop her so her feet rest on it (she is taller than one tile).
    if (m_map.hasPrincess()) {
        sf::Vector2f ps = m_map.getPrincessSpawn();
        float tileY = m_map.getTileSize().y;
        m_princess = std::make_unique<Princess>(
            sf::Vector2f{ps.x, ps.y + tileY - Constants::PRINCESS_HEIGHT});
    }
    spawnAt<Coin>(m_map.getCoinSpawns(), m_collectibles);
    spawnAt<Carrot>(m_map.getCarrotSpawns(), m_collectibles);
    spawnAt<TNT>(m_map.getTNTSpawns(), m_collectibles);
    spawnAt<Egg>(m_map.getEggSpawns(), m_collectibles);
    spawnAt<Shield>(m_map.getPowerUpSpawns('H'), m_powerUps);
    spawnAt<MagnetCoins>(m_map.getPowerUpSpawns('M'), m_powerUps);
}

void Level::updateThrownTnts(float deltaTime) {
    for (auto& tnt : m_thrownTnts) {
        if (!tnt->isActive()) continue;
        tnt->update(deltaTime);
        sf::Vector2f c = tnt->getCenter();

        // Detonate if the fuse expired (update marked it inactive), if it hit a
        // wall/floor, or if it struck an enemy.
        bool boom = !tnt->isActive();
        if (!boom && m_map.isSolidAt(c)) boom = true;
        if (!boom) {
            for (auto& enemy : m_enemies) {
                if (enemy->isActive() && !enemy->isDefeated()
                    && tnt->collidesWith(*enemy)) { boom = true; break; }
            }
        }
        if (boom) {
            explodeAt(c);
            tnt->detonate();
        }
    }
}

void Level::explodeAt(const sf::Vector2f& center) {
    constexpr float r2 = Constants::TNT_BLAST_RADIUS * Constants::TNT_BLAST_RADIUS;
    for (auto& enemy : m_enemies) {
        if (!enemy->isActive() || enemy->isDefeated()) continue;
        sf::Vector2f eCenter = enemy->getPosition() + enemy->getBounds().size / 2.f;
        sf::Vector2f d = eCenter - center;
        // A blast one-shots normal enemies but only chips the boss's health.
        if (d.x * d.x + d.y * d.y <= r2) enemy->absorbHit(Constants::TNT_BLAST_DAMAGE);
    }
    // Spawn the visual flash.
    m_explosions.push_back({center, Constants::TNT_EXPLOSION_TIME});
}

void Level::updateBossBombs(float deltaTime) {
    const float tileY = m_map.getTileSize().y;
    // The ground floor at the bottom of the screen: the top of the map's last
    // row. The bomb explodes only here — it ignores ledges and walls.
    const float groundY = static_cast<float>(m_map.getMapSize().y - 1) * tileY;
    for (auto& bomb : m_bossBombs) {
        if (!bomb->isActive()) continue;
        bomb->update(deltaTime);
        sf::Vector2f c = bomb->getCenter();

        // Explode only once the bomb has fallen to the bottom-of-screen floor.
        const float bombBottom = c.y + Constants::BOSS_BOMB_HEIGHT / 2.f;
        if (bombBottom < groundY) continue;

        // Place the explosion ON the floor surface.
        const sf::Vector2f blastPos{c.x, groundY};

        // Hurt the player if they're within the blast (unless shielded).
        if (m_player) {
            sf::Vector2f pc = m_player->getPosition() + m_player->getBounds().size / 2.f;
            sf::Vector2f d = pc - blastPos;
            constexpr float r2 = Constants::BOSS_BOMB_BLAST_RADIUS
                               * Constants::BOSS_BOMB_BLAST_RADIUS;
            if (d.x * d.x + d.y * d.y <= r2 && !m_player->hasShield())
                m_player->takeDamage();
        }
        m_bombBlasts.push_back({blastPos, Constants::BOSS_BOMB_EXPLOSION_TIME});
        bomb->detonate();
    }
}

void Level::updateBirds(float deltaTime) {
    if (m_birds.empty() || !m_player) return;

    sf::Vector2f pSize = m_player->getBounds().size;
    sf::Vector2f playerCenter = m_player->getPosition() + pSize / 2.f;
    constexpr float range2 = Constants::BIRD_RANGE * Constants::BIRD_RANGE;

    for (auto& bird : m_birds) {
        bird->update(deltaTime);
        bird->follow(playerCenter, deltaTime);
        if (!bird->canShoot()) continue;

        // Nearest-enemy search: scan all enemies, compare squared distances
        // (no sqrt needed), and keep the closest one within BIRD_RANGE.
        sf::Vector2f birdCenter = bird->getCenter();
        Enemy* nearest = nullptr;
        float bestDist2 = range2;
        for (auto& enemy : m_enemies) {
            if (!enemy->isActive() || enemy->isDefeated()) continue;
            sf::Vector2f eCenter = enemy->getPosition() + enemy->getBounds().size / 2.f;
            sf::Vector2f d = eCenter - birdCenter;
            float dist2 = d.x * d.x + d.y * d.y;
            if (dist2 < bestDist2) { bestDist2 = dist2; nearest = enemy.get(); }
        }

        if (nearest) {
            sf::Vector2f eCenter = nearest->getPosition()
                                 + nearest->getBounds().size / 2.f;
            m_projectiles.push_back(bird->shootAt(eCenter));
            AudioManager::instance().playSound(Constants::SOUND_SHOOT);
        }
    }
}

void Level::handleCollisions() {
    if (!m_player) return;

    sf::Vector2f pos = m_player->getPosition();
    sf::Vector2f size = m_player->getBounds().size;
    sf::Vector2f tileSize = m_map.getTileSize();

    // Is the player over a climbable tile (ladder/rope)? Check the center AND a
    // point near the feet, so a tall player standing on a platform's ladder
    // hole (center above the ladder top) still counts as on the ladder.
    sf::Vector2f pCenter = pos + sf::Vector2f{size.x / 2.f, size.y / 2.f};
    bool playerOnLadder = m_map.isClimbableAt(pCenter)
        || m_map.isClimbableAt({pCenter.x, pos.y + size.y - 4.f})
        || m_map.isClimbableAt({pCenter.x, pos.y + size.y + 2.f}); // tile under the feet (to climb down)

    // Climbing DOWN: when on a ladder/rope, moving downward, and the tile just
    // below the feet is still climbable, let the player sink through a platform's
    // ladder hole instead of being snapped onto its top. At the very bottom the
    // tile below is solid floor (not climbable), so the ground snap resumes and
    // the player lands normally.
    sf::Vector2f belowFeet(pos.x + size.x / 2.f, pos.y + size.y + 2.f);
    bool descendingLadder = playerOnLadder
        && m_player->getVelocity().y > 0.f
        && m_map.isClimbableAt(belowFeet);

    // A normal jump is only allowed while grounded (see Player::handleInput).
    // Assume airborne; the landing branch below flips this back on when the
    // feet actually rest on a solid tile. A trampoline launch deliberately
    // leaves it false — you're in the air after a bounce.
    m_player->setGrounded(false);

    // ---- Player vs Map: Ground ----
    // Only snap to ground when descending (or stationary). Otherwise an
    // ascending jump would "magnetically" stick to platforms whose top edge
    // the feet pass through on the way up.
    sf::Vector2f feetLeft(pos.x + 2.f, pos.y + size.y);
    sf::Vector2f feetRight(pos.x + size.x - 2.f, pos.y + size.y);

    // Trampolines are solid for the feet (so they catch the player) but
    // not for walls/ceilings (so the player can walk past them sideways).
    bool feetOnGround = m_map.isSolidAt(feetLeft) || m_map.isSolidAt(feetRight)
                     || m_map.isTrampolineAt(feetLeft) || m_map.isTrampolineAt(feetRight);
    if (m_player->getVelocity().y >= 0.f && feetOnGround && !descendingLadder) {
        int row = static_cast<int>((pos.y + size.y) / tileSize.y);
        // If feet are below the map (e.g. at spawn with a tall sprite),
        // clamp to the last real row so we snap onto the bottom floor.
        int mapHeight = m_map.getMapSize().y;
        if (row >= mapHeight) row = mapHeight - 1;
        float tileTop = static_cast<float>(row) * tileSize.y;
        m_player->setPosition({pos.x, tileTop - size.y});

        // If the tile we just landed on is a trampoline, launch up;
        // otherwise stop vertical motion and refresh the jump.
        bool bounced = m_map.isTrampolineAt(feetLeft)
                    || m_map.isTrampolineAt(feetRight);
        if (bounced) {
            m_player->setVelocity({m_player->getVelocity().x,
                                   Constants::TRAMPOLINE_BOUNCE_VELOCITY});
        } else {
            m_player->setVelocity({m_player->getVelocity().x, 0.f});
            m_player->setGrounded(true);
        }
        pos = m_player->getPosition();
    }

    // While on a ladder we skip walls AND ceiling (computed above): the body is
    // wider than the ladder column, so the sides overlap adjacent platform tiles
    // and would otherwise shove the climber sideways or block the ladder hole.

    // ---- Player vs Map: Left Wall ----
    // Walls must run BEFORE ceiling: when the player is partially inside the
    // outer wall, the head check would otherwise hit the wall tile above and
    // be mistaken for a ceiling, pushing the player down into the floor.
    sf::Vector2f leftTop(pos.x - 1.f, pos.y + 2.f);
    sf::Vector2f leftBottom(pos.x - 1.f, pos.y + size.y - 2.f);

    if (!playerOnLadder && (m_map.isSolidAt(leftTop) || m_map.isSolidAt(leftBottom))) {
        // Use (pos.x - 1) so a player exactly on a tile boundary doesn't get
        // pushed one tile too far right.
        int col = static_cast<int>((pos.x - 1.f) / tileSize.x);
        float tileRight = static_cast<float>(col + 1) * tileSize.x;
        m_player->setPosition({tileRight, pos.y});
        m_player->setVelocity({0.f, m_player->getVelocity().y});
        pos = m_player->getPosition();
    }

    // ---- Player vs Map: Right Wall ----
    sf::Vector2f rightTop(pos.x + size.x + 1.f, pos.y + 2.f);
    sf::Vector2f rightBottom(pos.x + size.x + 1.f, pos.y + size.y - 2.f);

    if (!playerOnLadder && (m_map.isSolidAt(rightTop) || m_map.isSolidAt(rightBottom))) {
        int col = static_cast<int>((pos.x + size.x) / tileSize.x);
        float tileLeft = static_cast<float>(col) * tileSize.x;
        m_player->setPosition({tileLeft - size.x, pos.y});
        m_player->setVelocity({0.f, m_player->getVelocity().y});
        pos = m_player->getPosition();
    }

    // ---- Player vs Map: Ceiling ----
    // Only fire while ascending. Otherwise, after a ceiling push sets vy=0,
    // the head-check (at pos.y - 1) would still see the ceiling tile and
    // re-fire every frame, "pinning" the player just below it.
    sf::Vector2f headLeft(pos.x + 2.f, pos.y - 1.f);
    sf::Vector2f headRight(pos.x + size.x - 2.f, pos.y - 1.f);

    if (!playerOnLadder && m_player->getVelocity().y < 0.f
        && (m_map.isSolidAt(headLeft) || m_map.isSolidAt(headRight))) {
        // Use the head-check position (pos.y - 1) to find the ceiling tile's
        // row, then push the player just below it. The previous formula used
        // pos.y, which over-pushed by one tile and caused the player to drop
        // into the floor when standing under a low ceiling.
        int row = static_cast<int>((pos.y - 1.f) / tileSize.y);
        float tileBottom = static_cast<float>(row + 1) * tileSize.y;
        m_player->setPosition({pos.x, tileBottom});
        m_player->setVelocity({m_player->getVelocity().x, 0.f});
    }

    // ---- Crumbling blocks: standing on one starts its collapse ----
    if (feetOnGround) {
        m_map.triggerCrumbleAt({pos.x + 2.f, pos.y + size.y});
        m_map.triggerCrumbleAt({pos.x + size.x - 2.f, pos.y + size.y});
    }

    // ---- Acid pools: standing on an acid floor tile damages the player ----
    // Acid is flush with the floor, so we sample just below the feet.
    sf::Vector2f acidL(pos.x + 4.f, pos.y + size.y + 2.f);
    sf::Vector2f acidR(pos.x + size.x - 4.f, pos.y + size.y + 2.f);
    if (m_map.isAcidAt(acidL) || m_map.isAcidAt(acidR)) {
        if (!m_player->hasShield()) m_player->takeDamage();
    }

    // ---- Enemies vs Map (ground + wall bounce) ----
    for (auto& enemy : m_enemies) {
        if (!enemy->isActive()) continue;
        sf::Vector2f ePos = enemy->getPosition();
        sf::Vector2f eSize = enemy->getBounds().size;

        // Ground (skip for flying enemies — they manage their own y position).
        // Enemies treat L (ladder) tiles as walkable too, so they patrol the
        // whole platform even when a ladder pierces through it.
        // While climbing a ladder/rope the enemy controls its own vertical
        // motion, so skip ground snapping and wall bounce (just like the
        // player) — the body is wider than the ladder column.
        const bool enemyClimbing = enemy->isOnLadder();

        sf::Vector2f eFeet(ePos.x + eSize.x / 2.f, ePos.y + eSize.y);
        bool grounded = false;
        if (enemy->affectedByGround() && !enemyClimbing) {
            int row = static_cast<int>((ePos.y + eSize.y) / tileSize.y);
            int mapHeight = m_map.getMapSize().y;
            // Ground on # or L. The map's bottom row also counts as ground, so
            // an enemy over a non-walkable bottom tile (e.g. a floor-row
            // trampoline, which enemies now ignore) doesn't fall off the map.
            bool onGround = m_map.isEnemyWalkableAt(eFeet) || row >= mapHeight - 1;
            if (onGround) {
                // If feet are below the map (e.g. spawned with a tall sprite),
                // clamp to the last real row so we snap onto the bottom floor.
                if (row >= mapHeight) row = mapHeight - 1;
                float tileTop = static_cast<float>(row) * tileSize.y;
                enemy->setPosition({ePos.x, tileTop - eSize.y});
                enemy->setVelocity({enemy->getVelocity().x, 0.f});
                ePos = enemy->getPosition();
                grounded = true;
            }
        }

        // Edge detection: patrolling enemies reverse direction when the tile
        // their leading foot would land on is empty. No safety buffer — they
        // walk all the way to the platform edge before turning.
        if (grounded && enemy->turnsAtEdges()) {
            sf::Vector2f vel = enemy->getVelocity();
            if (vel.x != 0.f) {
                float aheadX = (vel.x > 0.f) ? (ePos.x + eSize.x)
                                             : (ePos.x - 1.f);
                float belowY = ePos.y + eSize.y + 1.f;
                if (!m_map.isEnemyWalkableAt({aheadX, belowY})) {
                    enemy->setVelocity({-vel.x, vel.y});
                }
            }
        }

        // Wall bounce: push back so the enemy can't phase into the wall,
        // then flip velocity so patrolling enemies (RandomEnemy) reverse.
        // Skipped while climbing, so the wide body can pass the platform tiles
        // flanking the ladder column.
        // Sample the sides at a per-enemy stable height (FlyingEnemy uses its
        // bob center) so a bobbing enemy doesn't flicker in and out of a wall.
        float probeY = enemy->wallProbeY(ePos.y + eSize.y / 2.f);
        sf::Vector2f eLeft(ePos.x - 1.f, probeY);
        sf::Vector2f eRight(ePos.x + eSize.x + 1.f, probeY);
        bool hitLeft = !enemyClimbing && m_map.isSolidAt(eLeft);
        bool hitRight = !enemyClimbing && m_map.isSolidAt(eRight);
        if (hitLeft && enemy->getVelocity().x < 0) {
            // Use (ePos.x - 1) so an enemy on a tile boundary doesn't
            // get pushed one tile too far right.
            int col = static_cast<int>((ePos.x - 1.f) / tileSize.x);
            float tileRight = static_cast<float>(col + 1) * tileSize.x;
            enemy->setPosition({tileRight, ePos.y});
            enemy->setVelocity({-enemy->getVelocity().x, enemy->getVelocity().y});
        } else if (hitRight && enemy->getVelocity().x > 0) {
            int col = static_cast<int>((ePos.x + eSize.x) / tileSize.x);
            float tileLeft = static_cast<float>(col) * tileSize.x;
            enemy->setPosition({tileLeft - eSize.x, ePos.y});
            enemy->setVelocity({-enemy->getVelocity().x, enemy->getVelocity().y});
        }
    }

    // ---- Player vs Collectibles ----
    forEachPlayerHit(m_collectibles, [&](Collectible& collectible) {
        if (!m_scoreManager) return;
        bool egg = collectible.isEgg();
        bool coin = collectible.isCoin();
        collectible.onCollect(*m_player, *m_scoreManager);
        // Egg: hatch a helper bird at the player's position.
        if (egg)
            m_birds.push_back(std::make_unique<HelperBird>(m_player->getPosition()));
        if (coin)
            AudioManager::instance().playSound(Constants::SOUND_COIN);
    });

    // ---- Player vs PowerUps ----
    forEachPlayerHit(m_powerUps, [&](PowerUp& powerUp) {
        powerUp.apply(*m_player);
    });

    // ---- Player vs Enemies ----
    // Touching an enemy damages the player (subject to an invulnerability
    // window) but does NOT kill the enemy — the player has to shoot it.
    forEachPlayerHit(m_enemies, [&](Enemy& enemy) {
        if (!enemy.isDefeated() && !m_player->hasShield())
            m_player->takeDamage();
    });

    // ---- Projectiles ----
    for (auto& projectile : m_projectiles) {
        if (!projectile->isActive()) continue;

        if (projectile->isHostile()) {
            // Enemy bullet — hits the player
            if (m_player->collidesWith(*projectile)) {
                if (!m_player->hasShield()) m_player->takeDamage();
                projectile->hit();
            }
        } else {
            // Player bullet — hits enemies. absorbHit() defeats a normal enemy
            // in one shot, but the boss soaks up many before going down.
            for (auto& enemy : m_enemies) {
                if (enemy->isActive() && !enemy->isDefeated()
                    && projectile->collidesWith(*enemy)) {
                    enemy->absorbHit();
                    projectile->hit();
                    break;
                }
            }
        }
        if (!projectile->isActive()) continue;

        // Walls / floor / ceiling — applies to both kinds
        sf::Vector2f bulletCenter = projectile->getPosition()
                                  + projectile->getBounds().size / 2.f;
        if (m_map.isSolidAt(bulletCenter)) {
            projectile->hit();
        }
    }
}

void Level::removeInactiveObjects() {
    removeInactive(m_enemies);
    removeInactive(m_collectibles);
    removeInactive(m_powerUps);
    removeInactive(m_projectiles);
    removeInactive(m_thrownTnts);
    removeInactive(m_bossBombs);
    removeInactive(m_birds);
}
