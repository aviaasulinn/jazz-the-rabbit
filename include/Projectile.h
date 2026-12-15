#pragma once

#include "GameObject.h"

// A small bullet fired by the player. Travels in a straight horizontal line
// until it hits something solid, an enemy, or runs out of lifetime.
class Projectile : public GameObject {
public:
    // hostile = true means an enemy fired it (damages the player). Otherwise
    // the player fired it (damages enemies).
    Projectile(const sf::Vector2f& position, bool facingRight, bool hostile = false);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Called when the bullet hits an enemy, the player, or a wall.
    void hit();

    bool isHostile() const { return m_hostile; }

private:
    sf::Vector2f m_velocity;
    float m_lifetime;
    bool m_hostile;
    bool m_facingRight; // needed by draw() to mirror the sprite
};
