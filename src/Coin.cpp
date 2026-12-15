#include "Coin.h"
#include "ScoreManager.h"
#include "ResourceManager.h"
#include "Constants.h"

Coin::Coin(const sf::Vector2f& position)
    : Collectible(position,
                  {Constants::COIN_WIDTH, Constants::COIN_HEIGHT},
                  Constants::COIN_VALUE) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/items/coin/coin.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - Collectible::draw will fall back to yellow square
    }
}

void Coin::onCollect(Player& /*player*/, ScoreManager& score) {
    m_active = false;
    score.addPoints(m_value);
    score.addCoin();
}
