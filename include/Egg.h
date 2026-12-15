#pragma once

#include "Collectible.h"

// An egg. Picking it up awards a small bonus and — handled by the Level —
// hatches a HelperBird that follows the player and fires at enemies.
class Egg : public Collectible {
public:
    explicit Egg(const sf::Vector2f& position);

    void onCollect(Player& player, ScoreManager& score) override;
    void draw(sf::RenderWindow& window) const override;

    bool isEgg() const override { return true; }
};
