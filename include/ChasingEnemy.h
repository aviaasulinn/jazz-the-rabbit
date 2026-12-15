#pragma once

#include "Enemy.h"
#include "Constants.h"

class Player;

// An enemy that chases the player when within detection range.
class ChasingEnemy : public Enemy {
public:
    explicit ChasingEnemy(const sf::Vector2f& position);

    void update(float deltaTime) override;

    // This enemy follows the player up and down ladders/ropes.
    bool canClimb() const override { return true; }

    // Set the player target for chasing
    void setTarget(const Player* target);

private:
    const Player* m_target = nullptr;
    float m_detectionRange = Constants::CHASING_ENEMY_DETECTION_RANGE;
    // Climb animation, shown on ladders/ropes (advances only while moving).
    std::vector<const sf::Texture*> m_climbFrames;
    std::size_t m_climbFrameIndex = 0;
    float m_climbTimer = 0.f;
};
