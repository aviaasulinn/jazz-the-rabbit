#include "RandomEnemy.h"
#include "ResourceManager.h"
#include "Constants.h"
#include <cmath>
#include <string>

RandomEnemy::RandomEnemy(const sf::Vector2f& position)
    : Enemy(position,
            {Constants::RANDOM_ENEMY_SIZE, Constants::RANDOM_ENEMY_SIZE},
            Constants::RANDOM_ENEMY_SPEED) {
    m_velocity.x = m_speed; // start moving right
    loadFrames("resources/textures/characters/enemies/randomEnemy/random enemy ");
}

void RandomEnemy::update(float deltaTime) {
    m_directionTimer += deltaTime;
    if (m_directionTimer >= m_changeInterval) {
        m_directionTimer = 0.f;
        m_velocity.x = -m_velocity.x;
    }
    if (m_velocity.x > 0.f) m_facingRight = true;
    else if (m_velocity.x < 0.f) m_facingRight = false;

    if (m_shootCooldown > 0.f) m_shootCooldown -= deltaTime;

    // Walk animation while moving.
    if (std::abs(m_velocity.x) > 1.f)
        advanceFrames(deltaTime, Constants::ENEMY_WALK_FRAME_INTERVAL);

    applyGravity(deltaTime);
    applyMovement(deltaTime);
}

std::unique_ptr<Projectile> RandomEnemy::tryShoot() {
    if (m_shootCooldown > 0.f) return nullptr;
    m_shootCooldown = Constants::RANDOM_ENEMY_SHOOT_INTERVAL;
    sf::Vector2f spawn{
        m_position.x + (m_facingRight ? m_size.x : -Constants::PLAYER_MUZZLE_OFFSET),
        m_position.y + m_size.y * 0.4f
    };
    return std::make_unique<Projectile>(spawn, m_facingRight, /*hostile=*/true);
}
