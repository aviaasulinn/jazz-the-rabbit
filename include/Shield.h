#pragma once

#include "PowerUp.h"

// Grants temporary invincibility to the player.
class Shield : public PowerUp {
public:
    explicit Shield(const sf::Vector2f& position);

    void apply(Player& player) override;
};
