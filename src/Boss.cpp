#include "Boss.h"
#include "BossBomb.h"
#include "Player.h"
#include "Constants.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

Boss::Boss(const sf::Vector2f& position)
    : Enemy(position,
            {Constants::BOSS_WIDTH, Constants::BOSS_HEIGHT},
            Constants::BOSS_SPEED),
      m_homeX(position.x) {
    // Body animation frames ("boss enemy 1.png", "2", ...). The last frame is
    // treated as the throw pose (held briefly while lobbing a bomb).
    loadFrames("resources/textures/characters/enemies/boss/boss enemy ");
}

void Boss::setTarget(const Player* target) { m_target = target; }

bool Boss::absorbHit(int damage) {
    if (m_defeated) return true;
    m_flashTimer = Constants::BOSS_HIT_FLASH;
    m_health -= damage;
    if (m_health <= 0) {
        m_health = 0;
        defeat();
        return true;
    }
    return false; // still standing — keep fighting
}

void Boss::update(float deltaTime) {
    if (m_flashTimer > 0.f)     m_flashTimer -= deltaTime;
    if (m_bombCooldown > 0.f)   m_bombCooldown -= deltaTime;
    if (m_jumpCooldown > 0.f)   m_jumpCooldown -= deltaTime;

    // Grounded proxy: vertical velocity is zeroed by the ground snap, so it is
    // ~0 only while resting on a surface (not mid-leap).
    const bool onGround = std::abs(m_velocity.y) < 1.f;

    if (m_target) {
        const float dx = m_target->getPosition().x - m_position.x;
        m_facingRight = dx >= 0.f; // always face the player so throws aim at them

        // Decisions are only made on the ground; mid-leap we keep our velocity
        // so the arc isn't cancelled by the chase logic.
        if (onGround) {
            if (m_jumpCooldown <= 0.f && std::abs(dx) < Constants::BOSS_FLEE_DISTANCE) {
                // Player got close — leap up and away to flee.
                m_velocity.y = Constants::BOSS_JUMP_VELOCITY;
                const float away = (dx < 0.f) ? 1.f : -1.f;
                m_velocity.x = away * m_speed;
                m_jumpCooldown = Constants::BOSS_JUMP_INTERVAL;
            } else if (std::abs(dx) > m_size.x * 0.5f) {
                // Otherwise advance slowly toward the player (dead zone avoids
                // jittering when right on top of them).
                m_velocity.x = (dx > 0.f ? 1.f : -1.f) * m_speed;
            } else {
                m_velocity.x = 0.f;
            }
        }
    }

    // Animation: hold the throw pose (last frame) briefly after a throw,
    // otherwise cycle the body frames.
    if (m_throwPoseTimer > 0.f) {
        m_throwPoseTimer -= deltaTime;
        if (m_sprite && !m_frames.empty() && m_frames.back())
            m_sprite->setTexture(*m_frames.back());
    } else {
        advanceFrames(deltaTime, Constants::BOSS_FRAME_INTERVAL);
    }

    applyGravity(deltaTime);
    applyMovement(deltaTime);

    // Leash: stay within BOSS_PATROL_RANGE of the spawn so the boss keeps
    // guarding the princess instead of chasing the player across the level.
    const float leftLimit  = m_homeX - Constants::BOSS_PATROL_RANGE;
    const float rightLimit = m_homeX + Constants::BOSS_PATROL_RANGE;
    if (m_position.x < leftLimit)  { m_position.x = leftLimit;  m_velocity.x = 0.f; }
    if (m_position.x > rightLimit) { m_position.x = rightLimit; m_velocity.x = 0.f; }
}

std::unique_ptr<BossBomb> Boss::tryThrowBomb() {
    if (m_bombCooldown > 0.f || m_defeated) return nullptr;
    m_bombCooldown = Constants::BOSS_BOMB_INTERVAL;
    m_throwPoseTimer = Constants::BOSS_THROW_POSE_TIME;
    // Spawn from the boss's hands on the facing side, at upper-body height.
    sf::Vector2f spawn{
        m_facingRight ? (m_position.x + m_size.x * 0.7f)
                      : (m_position.x + m_size.x * 0.3f - Constants::BOSS_BOMB_WIDTH),
        m_position.y + m_size.y * 0.25f
    };
    return std::make_unique<BossBomb>(spawn, m_facingRight);
}

void Boss::draw(sf::RenderWindow& window) const {
    const sf::Vector2f p = m_position;
    const sf::Vector2f s = m_size;

    // ---- Body sprite ----
    // The frames have different aspect ratios, so scale UNIFORMLY (fit the box
    // height, preserve aspect) and anchor at the feet — otherwise stretching
    // each frame to the box distorts/"cuts" some of them. A red tint flashes on
    // each hit.
    if (m_sprite) {
        sf::Vector2u ts = m_sprite->getTexture().getSize();
        // Fit the whole frame INSIDE the box, preserving aspect (uniform scale =
        // the smaller of the width/height fits). This guarantees no frame is
        // stretched or extends past the box into the health bar above it — which
        // is what "cut" the tall raised-orb pose.
        const float uni = std::min(s.x / static_cast<float>(ts.x),
                                   s.y / static_cast<float>(ts.y));
        const float dir = m_facingRight ? 1.f : -1.f;
        m_sprite->setOrigin({ts.x / 2.f, static_cast<float>(ts.y)}); // bottom-center
        m_sprite->setScale({dir * uni, uni});
        m_sprite->setPosition({p.x + s.x / 2.f, p.y + s.y}); // box bottom-center
        m_sprite->setColor(m_flashTimer > 0.f ? sf::Color(255, 120, 120)
                                              : sf::Color::White);
        window.draw(*m_sprite);
    } else {
        sf::RectangleShape body(s);
        body.setPosition(p);
        body.setFillColor(Constants::BOSS_COLOR);
        window.draw(body);
    }

    // ---- Health bar above the boss ----
    const float frac = std::max(0.f,
        static_cast<float>(m_health) / static_cast<float>(m_maxHealth));
    const float barH = 12.f;
    const float barY = p.y - 24.f;
    sf::RectangleShape barBg({s.x, barH});
    barBg.setPosition({p.x, barY});
    barBg.setFillColor(sf::Color(35, 35, 45));
    barBg.setOutlineColor(sf::Color::White);
    barBg.setOutlineThickness(2.f);
    window.draw(barBg);
    sf::RectangleShape barFill({s.x * frac, barH});
    barFill.setPosition({p.x, barY});
    barFill.setFillColor(sf::Color(225, 45, 45));
    window.draw(barFill);
}
