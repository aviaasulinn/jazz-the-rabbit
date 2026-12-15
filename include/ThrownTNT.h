#pragma once

#include "GameObject.h"

// A stick of dynamite thrown by the player (press Z while holding TNT).
// It flies horizontally in the facing direction and spins as it travels; the
// Level detonates it on contact with an enemy or a wall, or when its short
// fuse runs out. The blast (defeating nearby enemies) is handled by the Level,
// which owns the enemy list — this object just flies, spins, and draws.
class ThrownTNT : public GameObject {
public:
    ThrownTNT(const sf::Vector2f& position, bool facingRight);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Center of the crate, used as the blast origin.
    sf::Vector2f getCenter() const;

    // Mark as spent (called by the Level once it has exploded).
    void detonate();

private:
    sf::Vector2f m_velocity;
    float m_lifetime;
    float m_angle = 0.f; // current spin angle (degrees)
};
