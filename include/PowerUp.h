#pragma once

#include "GameObject.h"

class Player;

// Abstract base class for power-up items.
// Each concrete power-up defines what happens when the player picks it up.
class PowerUp : public GameObject {
public:
    PowerUp(const sf::Vector2f& position, const sf::Vector2f& size,
            float duration, sf::Color color);
    virtual ~PowerUp() = default;

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Apply the power-up effect to the player (pure virtual)
    virtual void apply(Player& player) = 0;

protected:
    float m_duration;  // how long the effect lasts (seconds)
    bool m_used = false;

    // Glow/pulse animation timer
    float m_glowTimer = 0.f;
    sf::Color m_color;
};
