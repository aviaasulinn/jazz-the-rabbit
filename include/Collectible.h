#pragma once

#include "GameObject.h"

class Player;
class ScoreManager;

// Abstract base class for items the player can collect (coins, carrots).
class Collectible : public GameObject {
public:
    Collectible(const sf::Vector2f& position, const sf::Vector2f& size, int value);
    virtual ~Collectible() = default;

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Called when the player picks up this collectible (pure virtual)
    virtual void onCollect(Player& player, ScoreManager& score) = 0;

    // True for an egg: the Level hatches a HelperBird when one is picked up.
    virtual bool isEgg() const { return false; }

    // True only for coins. The Level requires all coins collected (plus
    // reaching the goal gate) to complete the level.
    virtual bool isCoin() const { return false; }

    // Slide the collectible toward 'target' (used by the coin magnet).
    // Updates m_baseY too so the bobbing animation follows the new position.
    void attractTo(const sf::Vector2f& target, float speed, float deltaTime);

protected:
    int m_value;

    // Floating bob animation
    float m_bobTimer = 0.f;
    float m_baseY;
};
