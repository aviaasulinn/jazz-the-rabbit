#include "Player.h"
#include "ThrownTNT.h"
#include "ResourceManager.h"
#include "AudioManager.h"
#include "Constants.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <filesystem>

Player::Player(const sf::Vector2f& position)
    : MovingObject(position,
                   {Constants::PLAYER_WIDTH, Constants::PLAYER_HEIGHT},
                   Constants::PLAYER_BASE_SPEED) {
    try {
        auto& rm = ResourceManager::instance();
        m_standingTex = &rm.getTexture("resources/textures/characters/player/standing player.png");
        // Load as many run frames as exist ("running player 1.png", "2.png", ...)
        // so the animation works with any number of frames.
        const std::string dir = "resources/textures/characters/player/running player ";
        for (int i = 1; i <= 16; ++i) {
            std::string path = dir + std::to_string(i) + ".png";
            // Existence check first so the expected "next frame missing" probe
            // doesn't spam the console with a failed load.
            if (!std::filesystem::exists(path)) break;
            try {
                m_runFrames.push_back(&rm.getTexture(path));
            } catch (...) {
                break;
            }
        }
        m_sprite = std::make_unique<sf::Sprite>(*m_standingTex);
    } catch (...) {
        // Texture missing - draw() will fall back to a green rectangle
    }

    // Optional climb animation ("climbing player 1.png", "2", ...), shown while
    // on a ladder/rope. Loaded separately so a missing file doesn't disturb the
    // standing/running sprites above.
    try {
        auto& rm = ResourceManager::instance();
        const std::string dir = "resources/textures/characters/player/climbing player ";
        for (int i = 1; i <= 16; ++i) {
            std::string path = dir + std::to_string(i) + ".png";
            if (!std::filesystem::exists(path)) break;
            m_climbFrames.push_back(&rm.getTexture(path));
        }
    } catch (...) {
        // Missing - the player just keeps the standing/running sprite on ladders.
    }

    // Optional jump animation ("jumping player 1.png", "2", ...), shown airborne.
    try {
        auto& rm = ResourceManager::instance();
        const std::string dir = "resources/textures/characters/player/jumping player ";
        for (int i = 1; i <= 16; ++i) {
            std::string path = dir + std::to_string(i) + ".png";
            if (!std::filesystem::exists(path)) break;
            m_jumpFrames.push_back(&rm.getTexture(path));
        }
    } catch (...) {
        // Missing - the player keeps the running/standing sprite while airborne.
    }

    // Optional shield halo, shown around the player while the shield is active.
    try {
        m_shieldHaloTex = &ResourceManager::instance()
            .getTexture("resources/textures/items/powerups/shield halo.png");
    } catch (...) {
        // Missing - the procedural orbiting orbs are drawn instead.
    }
}

void Player::update(float deltaTime) {
    float prevRunDir = m_lastRunDirection;
    handleRealtimeInput();
    // Continuous-run timer: ticks up while running the same direction,
    // resets on stop or direction change.
    if (m_lastRunDirection != 0.f && m_lastRunDirection == prevRunDir) {
        m_continuousRunTimer += deltaTime;
    } else {
        m_continuousRunTimer = 0.f;
    }
    updatePowerUps(deltaTime);

    if (m_onLadder) {
        // On a ladder: ignore gravity, climb with up/down
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
            m_velocity.y = -Constants::PLAYER_CLIMB_SPEED;
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
            m_velocity.y = Constants::PLAYER_CLIMB_SPEED;
        else
            m_velocity.y = 0.f;
    } else {
        applyGravity(deltaTime);
    }
    applyMovement(deltaTime);

    if (m_doubleTapWindow > 0.f) {
        m_doubleTapWindow -= deltaTime;
        if (m_doubleTapWindow < 0.f) m_doubleTapWindow = 0.f;
    }

    // Shoot cooldown ticks down; X held + cooldown ready = queue a bullet
    if (m_shootCooldown > 0.f) m_shootCooldown -= deltaTime;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::X)
        && m_shootCooldown <= 0.f) {
        m_wantsToShoot = true;
    }

    if (m_invulnerabilityTimer > 0.f) m_invulnerabilityTimer -= deltaTime;

    // Energy shield orbit angle (1 full rotation per second)
    if (m_shieldTimer > 0.f) {
        m_shieldAngle += deltaTime * 360.f;
        while (m_shieldAngle > 360.f) m_shieldAngle -= 360.f;
    }

    // Update running animation: alternate left/right leg while moving, with
    // a small vertical "bob" so each step looks like a push-up + landing.
    // Standing frame (and no bob) when stationary.
    if (m_sprite && m_onLadder && !m_climbFrames.empty()) {
        // Climbing a ladder/rope: cycle the climb frames, but only while
        // actually moving up/down (hold a frame when idle on the ladder).
        if (std::abs(m_velocity.y) > 1.f) {
            m_climbTimer += deltaTime;
            if (m_climbTimer >= Constants::PLAYER_ANIM_FRAME_INTERVAL) {
                m_climbTimer = 0.f;
                m_climbFrameIndex = (m_climbFrameIndex + 1) % m_climbFrames.size();
            }
        }
        if (m_climbFrames[m_climbFrameIndex])
            m_sprite->setTexture(*m_climbFrames[m_climbFrameIndex]);
        m_runBobOffset = 0.f;
        m_animationTimer = 0.f;
        m_runFrameIndex = 0;
    } else if (m_sprite && !m_onGround && !m_jumpFrames.empty()) {
        // Airborne: pick the jump pose from the vertical velocity so it tracks
        // the arc (fast rise -> slow rise -> apex -> fall).
        const float vy = m_velocity.y;
        std::size_t idx;
        if      (vy < -500.f) idx = 0;
        else if (vy <    0.f) idx = 1;
        else if (vy <  500.f) idx = 2;
        else                  idx = 3;
        if (idx >= m_jumpFrames.size()) idx = m_jumpFrames.size() - 1;
        if (m_jumpFrames[idx]) m_sprite->setTexture(*m_jumpFrames[idx]);
        m_runBobOffset = 0.f;
        m_animationTimer = 0.f;
        m_runFrameIndex = 0;
    } else if (m_sprite && m_standingTex && !m_runFrames.empty()) {
        if (std::abs(m_velocity.x) > 1.f) {
            constexpr float frameInterval = Constants::PLAYER_ANIM_FRAME_INTERVAL;
            constexpr float bobAmplitude = Constants::PLAYER_ANIM_BOB_AMPLITUDE;
            m_animationTimer += deltaTime;
            if (m_animationTimer >= frameInterval) {
                m_animationTimer = 0.f;
                m_runFrameIndex = (m_runFrameIndex + 1) % m_runFrames.size();
            }
            // sin(pi * t / interval): 0 -> 1 -> 0 over each frame, so the
            // sprite floats up at mid-step and lands at the frame switch.
            float phase = m_animationTimer / frameInterval;
            m_runBobOffset = -bobAmplitude
                * std::sin(phase * 3.14159265f);
            if (m_runFrames[m_runFrameIndex])
                m_sprite->setTexture(*m_runFrames[m_runFrameIndex]);
        } else {
            m_sprite->setTexture(*m_standingTex);
            m_animationTimer = 0.f;
            m_runFrameIndex = 0;
            m_runBobOffset = 0.f;
        }
    }
}

void Player::draw(sf::RenderWindow& window) const {
    // Skip drawing on alternating intervals while invulnerable, so the player
    // visibly blinks after taking damage.
    if (m_invulnerabilityTimer > 0.f
        && static_cast<int>(m_invulnerabilityTimer * 12.f) % 2 == 0) {
        return;
    }

    if (m_sprite) {
        sf::Vector2u texSize = m_sprite->getTexture().getSize();
        float scaleX = m_size.x / static_cast<float>(texSize.x);
        float scaleY = m_size.y / static_cast<float>(texSize.y);
        // Vertical bob is applied to the sprite only — the hitbox stays put.
        float drawY = m_position.y + m_runBobOffset;
        if (m_facingRight) {
            m_sprite->setScale({scaleX, scaleY});
            m_sprite->setPosition({m_position.x, drawY});
        } else {
            // Mirror horizontally; shift position by width to keep alignment
            m_sprite->setScale({-scaleX, scaleY});
            m_sprite->setPosition({m_position.x + m_size.x, drawY});
        }
        window.draw(*m_sprite);
    } else {
        sf::RectangleShape shape(m_size);
        shape.setPosition(m_position);
        shape.setFillColor(sf::Color::Green);
        window.draw(shape);
    }

    // Shield active: draw the halo texture around the player (or, if it's
    // missing, the procedural orbiting orbs). Both pulse faster near expiry.
    if (m_shieldTimer > 0.f) {
        sf::Vector2f center{m_position.x + m_size.x / 2.f,
                            m_position.y + m_size.y / 2.f};

        // About to expire: pulse alpha quickly so the player knows.
        std::uint8_t alpha = 230;
        if (m_shieldTimer < 1.5f) {
            float pulse = (std::sin(m_shieldTimer * 18.f) + 1.f) * 0.5f;
            alpha = static_cast<std::uint8_t>(80 + 150 * pulse);
        }

        if (m_shieldHaloTex) {
            // Aura texture centered on the player, slowly rotating and pulsing.
            float base = (m_size.x > m_size.y) ? m_size.x : m_size.y;
            float diameter = base * Constants::SHIELD_HALO_SCALE;
            sf::Vector2u ts = m_shieldHaloTex->getSize();
            sf::Sprite halo(*m_shieldHaloTex);
            halo.setOrigin({ts.x / 2.f, ts.y / 2.f});
            halo.setScale({diameter / static_cast<float>(ts.x),
                           diameter / static_cast<float>(ts.y)});
            halo.setPosition(center);
            halo.setRotation(sf::degrees(m_shieldAngle));
            halo.setColor(sf::Color(255, 255, 255, alpha));
            window.draw(halo);
        } else {
            constexpr float orbitRadius = Constants::SHIELD_ORBIT_RADIUS;
            constexpr float orbSize = Constants::SHIELD_ORB_SIZE;
            constexpr int numOrbs = Constants::SHIELD_ORB_COUNT;
            constexpr float pi = 3.14159265f;
            for (int i = 0; i < numOrbs; ++i) {
                float angleDeg = m_shieldAngle + (360.f / numOrbs) * i;
                float angleRad = angleDeg * pi / 180.f;
                float ox = center.x + std::cos(angleRad) * orbitRadius - orbSize;
                float oy = center.y + std::sin(angleRad) * orbitRadius - orbSize;

                sf::CircleShape orb(orbSize);
                orb.setPosition({ox, oy});
                if (i % 2 == 0)
                    orb.setFillColor(sf::Color(80, 130, 255, alpha));
                else
                    orb.setFillColor(sf::Color(255, 70, 70, alpha));
                orb.setOutlineColor(sf::Color(255, 255, 255, alpha));
                orb.setOutlineThickness(2.f);
                window.draw(orb);
            }
        }
    }
}

void Player::handleInput(const sf::Event& event) {
    if (auto* key = event.getIf<sf::Event::KeyPressed>()) {
        // While on a ladder, Up is for climbing — only Space jumps off
        bool isJumpKey = (key->code == sf::Keyboard::Key::Space) ||
                         (key->code == sf::Keyboard::Key::Up && !m_onLadder);
        if (isJumpKey) {
            if (m_onGround || m_onLadder) {
                // A normal jump can only START from the ground (or by pushing
                // off a ladder). This is what prevents jumping in mid-air.
                jump();
                m_doubleTapWindow = Constants::PLAYER_DOUBLE_TAP_WINDOW;
                AudioManager::instance().playSound(Constants::SOUND_JUMP);
            } else if (m_doubleTapWindow > 0.f) {
                // The ONE permitted mid-air jump: a quick second tap right after
                // the ground jump boosts to double-height vy (height scales with
                // vy^2, so vy *= sqrt(2) doubles the apex).
                m_velocity.y = Constants::PLAYER_DOUBLE_JUMP_VELOCITY;
                m_doubleTapWindow = 0.f;
                AudioManager::instance().playSound(Constants::SOUND_JUMP);
            }
        }

        // Z throws a stick of dynamite (one per press). tryThrowTnt() checks
        // that the player is actually holding one.
        if (key->code == sf::Keyboard::Key::Z)
            m_wantsToThrow = true;
    }
}

void Player::handleRealtimeInput() {
    constexpr float runBoostThreshold = Constants::PLAYER_RUN_BOOST_THRESHOLD;
    constexpr float runBoostMultiplier = Constants::PLAYER_RUN_BOOST_MULTIPLIER;

    float dir = 0.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  dir = -1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) dir =  1.f;

    float speed = m_baseSpeed;
    if (m_continuousRunTimer >= runBoostThreshold) speed *= runBoostMultiplier;

    m_velocity.x = dir * speed;
    if (dir > 0.f) m_facingRight = true;
    else if (dir < 0.f) m_facingRight = false;

    m_lastRunDirection = dir;
}

void Player::activateShield(float duration) { m_shieldTimer = duration; }
void Player::activateMagnet(float duration) { m_magnetTimer = duration; }

void Player::loseLife() { if (m_lives > 0) --m_lives; }
void Player::addLife() {
    if (m_lives < Constants::PLAYER_INITIAL_LIVES) ++m_lives;
}

void Player::takeDamage() {
    if (m_invulnerabilityTimer > 0.f) return;
    loseLife();
    m_invulnerabilityTimer = Constants::PLAYER_INVULNERABILITY_TIME;
    AudioManager::instance().playSound(Constants::SOUND_HIT);
}
bool Player::isAlive() const { return m_lives > 0; }
int Player::getLives() const { return m_lives; }
void Player::setLives(int lives) {
    m_lives = std::clamp(lives, 0, Constants::PLAYER_INITIAL_LIVES);
}
bool Player::hasShield() const { return m_shieldTimer > 0.f; }
bool Player::hasMagnet() const { return m_magnetTimer > 0.f; }
float Player::getShieldTimeLeft() const { return m_shieldTimer; }
float Player::getMagnetTimeLeft() const { return m_magnetTimer; }

void Player::setGrounded(bool grounded) {
    m_onGround = grounded;
}

void Player::setOnLadder(bool onLadder) { m_onLadder = onLadder; }

std::unique_ptr<Projectile> Player::tryShoot() {
    if (!m_wantsToShoot) return nullptr;
    m_wantsToShoot = false;
    m_shootCooldown = Constants::PLAYER_SHOOT_COOLDOWN;
    AudioManager::instance().playSound(Constants::SOUND_SHOOT);
    // Spawn the bullet at the muzzle: just outside the player on the facing
    // side, at about chest height.
    sf::Vector2f spawn{
        m_position.x + (m_facingRight ? m_size.x : -Constants::PLAYER_MUZZLE_OFFSET),
        m_position.y + m_size.y * 0.4f
    };
    return std::make_unique<Projectile>(spawn, m_facingRight);
}

void Player::addTnt() { ++m_tntCount; }
int Player::getTntCount() const { return m_tntCount; }

std::unique_ptr<ThrownTNT> Player::tryThrowTnt() {
    if (!m_wantsToThrow) return nullptr;
    m_wantsToThrow = false;
    if (m_tntCount <= 0) return nullptr; // pressed Z but holding none
    --m_tntCount;
    // Spawn at the muzzle: just outside the player on the facing side, at about
    // chest height (same idea as tryShoot).
    sf::Vector2f spawn{
        m_position.x + (m_facingRight ? m_size.x : -Constants::THROWN_TNT_WIDTH),
        m_position.y + m_size.y * 0.35f
    };
    return std::make_unique<ThrownTNT>(spawn, m_facingRight);
}

void Player::jump() {
    m_velocity.y = Constants::PLAYER_JUMP_VELOCITY;
    m_onGround = false;
}

void Player::updatePowerUps(float deltaTime) {
    if (m_shieldTimer > 0.f) m_shieldTimer -= deltaTime;
    if (m_magnetTimer > 0.f) m_magnetTimer -= deltaTime;
}
