#pragma once

#include "Collectible.h"

// A TNT crate. Picking it up awards a small bonus and stores a stick of
// dynamite the player can later throw with Z (see Player / ThrownTNT).
class TNT : public Collectible {
public:
    explicit TNT(const sf::Vector2f& position);

    void onCollect(Player& player, ScoreManager& score) override;
    void draw(sf::RenderWindow& window) const override;
};
