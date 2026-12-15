#pragma once

#include "PowerUp.h"

// Attracts nearby coins toward the player for a limited time.
class MagnetCoins : public PowerUp {
public:
    explicit MagnetCoins(const sf::Vector2f& position);

    void apply(Player& player) override;
};
