#include "Shield.h"
#include "Player.h"
#include "ResourceManager.h"
#include "Constants.h"

Shield::Shield(const sf::Vector2f& position)
    : PowerUp(position,
              {Constants::POWERUP_SIZE, Constants::POWERUP_SIZE},
              Constants::SHIELD_DURATION, Constants::SHIELD_COLOR) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/items/powerups/shield.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - PowerUp::draw falls back to the glowing square.
    }
}

void Shield::apply(Player& player) {
    if (!m_used) {
        m_used = true;
        m_active = false;
        player.activateShield(m_duration);
    }
}
