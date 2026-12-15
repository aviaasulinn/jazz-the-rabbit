#pragma once

#include "GameObject.h"
#include "Constants.h"

// The level-3 rescue target. She stands behind the boss and simply waits (with
// a gentle idle bob). Defeating the boss rescues her and wins the game, so she
// has no behaviour of her own beyond drawing herself.
class Princess : public GameObject {
public:
    explicit Princess(const sf::Vector2f& position);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

private:
    float m_baseY = 0.f;    // resting Y; the figure bobs around this
    float m_bobTimer = 0.f;
};
