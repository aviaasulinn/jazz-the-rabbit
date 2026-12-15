#include "Carrot.h"
#include "Player.h"
#include "ScoreManager.h"
#include "ResourceManager.h"
#include "Constants.h"

Carrot::Carrot(const sf::Vector2f& position)
    : Collectible(position,
                  {Constants::CARROT_WIDTH, Constants::CARROT_HEIGHT},
                  Constants::CARROT_VALUE) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/items/coin/carrot.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - Collectible::draw will fall back to yellow rectangle
    }
}

void Carrot::onCollect(Player& player, ScoreManager& score) {
    m_active = false;
    score.addPoints(m_value);
    // Carrots restore health: each one adds a life (capped at the max).
    player.addLife();
}
