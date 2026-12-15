#include "MagnetCoins.h"
#include "Player.h"
#include "ResourceManager.h"
#include "Constants.h"

MagnetCoins::MagnetCoins(const sf::Vector2f& position)
    : PowerUp(position,
              {Constants::POWERUP_SIZE, Constants::POWERUP_SIZE},
              Constants::MAGNET_DURATION, Constants::MAGNET_COLOR) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/items/powerups/magnet.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - PowerUp::draw falls back to the glowing square.
    }
}

void MagnetCoins::apply(Player& player) {
    if (!m_used) {
        m_used = true;
        m_active = false;
        player.activateMagnet(m_duration);
    }
}
