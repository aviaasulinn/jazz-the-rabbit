#pragma once

#include "Collectible.h"

// A coin collectible – adds points to the score.
class Coin : public Collectible {
public:
    explicit Coin(const sf::Vector2f& position);

    void onCollect(Player& player, ScoreManager& score) override;
    bool isCoin() const override { return true; }
};
