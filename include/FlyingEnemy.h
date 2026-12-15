#pragma once

#include "Enemy.h"
#include "Constants.h"

// An enemy that flies in a sine-wave pattern, ignoring gravity.
class FlyingEnemy : public Enemy {
public:
    explicit FlyingEnemy(const sf::Vector2f& position);

    void update(float deltaTime) override;

    // Flying enemies float freely; the ground snap would fight the sine motion
    bool affectedByGround() const override { return false; }

    // Sample walls at the bob CENTER, not the current (oscillating) position,
    // so hitting a wall is a clean single bounce instead of a jitter.
    float wallProbeY(float) const override { return m_baseY + m_size.y / 2.f; }

private:
    float m_baseY;               // the Y center of the sine wave
    float m_flyTimer = 0.f;
    float m_amplitude = Constants::FLYING_ENEMY_AMPLITUDE; // vertical oscillation range
    float m_frequency = Constants::FLYING_ENEMY_FREQUENCY; // oscillation speed
};
