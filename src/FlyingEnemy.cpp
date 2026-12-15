#include "FlyingEnemy.h"
#include "ResourceManager.h"
#include "Constants.h"
#include <cmath>
#include <string>

FlyingEnemy::FlyingEnemy(const sf::Vector2f& position)
    : Enemy(position,
            {Constants::FLYING_ENEMY_SIZE, Constants::FLYING_ENEMY_SIZE},
            Constants::FLYING_ENEMY_SPEED), m_baseY(position.y) {
    m_velocity.x = m_speed; // start moving right
    loadFrames("resources/textures/characters/enemies/flyingEnemy/flying enemy ");
}

void FlyingEnemy::update(float deltaTime) {
    m_flyTimer += deltaTime;
    m_position.y = m_baseY + m_amplitude * std::sin(m_frequency * m_flyTimer);
    m_position.x += m_velocity.x * deltaTime;
    if (m_velocity.x > 0.f) m_facingRight = true;
    else if (m_velocity.x < 0.f) m_facingRight = false;
    // No gravity for flying enemies. Flap continuously through the 5 frames.
    advanceFrames(deltaTime, Constants::ENEMY_FLY_FRAME_INTERVAL);
}
