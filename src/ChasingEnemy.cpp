#include "ChasingEnemy.h"
#include "Player.h"
#include "ResourceManager.h"
#include "Constants.h"
#include <cmath>
#include <string>
#include <filesystem>

ChasingEnemy::ChasingEnemy(const sf::Vector2f& position)
    : Enemy(position,
            {Constants::CHASING_ENEMY_SIZE, Constants::CHASING_ENEMY_SIZE},
            Constants::CHASING_ENEMY_SPEED) {
    loadFrames("resources/textures/characters/enemies/chasingEnemy/chasing enemy ");
    // Climb animation ("climbing chasing enemy 1.png", "2", ...) until missing.
    try {
        auto& rm = ResourceManager::instance();
        const std::string dir =
            "resources/textures/characters/enemies/chasingEnemy/climbing chasing enemy ";
        for (int i = 1; i <= 16; ++i) {
            std::string path = dir + std::to_string(i) + ".png";
            if (!std::filesystem::exists(path)) break;
            m_climbFrames.push_back(&rm.getTexture(path));
        }
    } catch (...) {
        // Missing - the enemy keeps its walk frames while climbing.
    }
}

void ChasingEnemy::update(float deltaTime) {
    if (m_target) {
        // Chase using centers on both axes so climbing lines up with the player.
        sf::Vector2f tSize = m_target->getBounds().size;
        float ex = m_position.x + m_size.x / 2.f;
        float ey = m_position.y + m_size.y / 2.f;
        float tx = m_target->getPosition().x + tSize.x / 2.f;
        float ty = m_target->getPosition().y + tSize.y / 2.f;
        float dx = tx - ex;
        float dy = ty - ey;
        float distX = std::abs(dx);
        bool inRange = distX < m_detectionRange;

        const float deadZone = Constants::CHASING_ENEMY_DEAD_ZONE;
        if (m_onLadder && inRange
            && std::abs(dy) > Constants::CHASING_ENEMY_CLIMB_DEAD_ZONE) {
            // On a ladder/rope with the player above or below: climb toward
            // them. Hold our column (vx = 0) so we don't drift off the ladder.
            m_velocity.y = (dy > 0.f ? 1.f : -1.f) * Constants::CHASING_ENEMY_CLIMB_SPEED;
            m_velocity.x = 0.f;
        } else {
            // Horizontal chase (dead zone avoids jittering on top of the target).
            if (distX < deadZone)      m_velocity.x = 0.f;
            else if (inRange)          m_velocity.x = (dx > 0.f ? 1.f : -1.f) * m_speed;
            else                       m_velocity.x = 0.f;
            // Resting on a ladder (vertically aligned): hold position, no fall.
            if (m_onLadder) m_velocity.y = 0.f;
        }
    }
    if (m_velocity.x > 0.f) m_facingRight = true;
    else if (m_velocity.x < 0.f) m_facingRight = false;

    // On a ladder/rope: cycle the climb frames, but only while actually moving
    // up/down (hold a frame when resting). Otherwise walk-animate horizontally.
    if (m_onLadder && !m_climbFrames.empty() && m_sprite) {
        if (std::abs(m_velocity.y) > 1.f) {
            m_climbTimer += deltaTime;
            if (m_climbTimer >= Constants::ENEMY_WALK_FRAME_INTERVAL) {
                m_climbTimer = 0.f;
                m_climbFrameIndex = (m_climbFrameIndex + 1) % m_climbFrames.size();
            }
        }
        if (m_climbFrames[m_climbFrameIndex])
            m_sprite->setTexture(*m_climbFrames[m_climbFrameIndex]);
    } else if (std::abs(m_velocity.x) > 1.f) {
        advanceFrames(deltaTime, Constants::ENEMY_WALK_FRAME_INTERVAL);
    }

    // Climbing cancels gravity; otherwise fall normally.
    if (!m_onLadder) applyGravity(deltaTime);
    applyMovement(deltaTime);
}

void ChasingEnemy::setTarget(const Player* target) { m_target = target; }
