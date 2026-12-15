#pragma once

#include "Collectible.h"

// A carrot collectible – restores health or gives bonus points.
class Carrot : public Collectible {
public:
    explicit Carrot(const sf::Vector2f& position);

    void onCollect(Player& player, ScoreManager& score) override;
};
