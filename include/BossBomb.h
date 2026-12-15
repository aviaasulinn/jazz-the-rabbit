#pragma once

#include "GameObject.h"

// A bomb lobbed by the boss toward the player. It flies in an arc (forward kick
// plus gravity) and spins as it travels. The Level explodes it on contact with
// the floor/wall or the player (or when its fuse runs out); the blast that hurts
// the player is handled by the Level — this object just flies, spins, and draws.
class BossBomb : public GameObject {
public:
    BossBomb(const sf::Vector2f& position, bool facingRight);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Center of the bomb, used as the blast origin.
    sf::Vector2f getCenter() const;

    // Mark as spent (called by the Level once it has exploded).
    void detonate();

private:
    sf::Vector2f m_velocity;
    float m_lifetime;
    float m_angle = 0.f; // current spin angle (degrees)
};
