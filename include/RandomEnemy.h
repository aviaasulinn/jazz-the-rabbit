#pragma once

#include "Enemy.h"
#include "Constants.h"

// An enemy that patrols randomly, changing direction at intervals.
class RandomEnemy : public Enemy {
public:
    explicit RandomEnemy(const sf::Vector2f& position);

    void update(float deltaTime) override;
    bool turnsAtEdges() const override { return true; }
    std::unique_ptr<Projectile> tryShoot() override;

private:
    float m_directionTimer = 0.f;
    float m_changeInterval = Constants::RANDOM_ENEMY_CHANGE_INTERVAL;
    // Starts at FIRST_SHOT_DELAY (not 0) so a fresh enemy doesn't fire the
    // instant it appears on screen.
    float m_shootCooldown = Constants::RANDOM_ENEMY_FIRST_SHOT_DELAY;
};
