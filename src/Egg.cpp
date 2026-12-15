#include "Egg.h"
#include "ScoreManager.h"
#include "ResourceManager.h"
#include "Constants.h"

Egg::Egg(const sf::Vector2f& position)
    : Collectible(position,
                  {Constants::EGG_WIDTH, Constants::EGG_HEIGHT},
                  Constants::EGG_VALUE) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/items/powerups/egg.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - Egg::draw falls back to the shape shell below.
    }
}

void Egg::onCollect(Player& /*player*/, ScoreManager& score) {
    m_active = false;
    score.addPoints(m_value);
    // The HelperBird is spawned by the Level once it sees isEgg() == true.
}

void Egg::draw(sf::RenderWindow& window) const {
    if (m_sprite) { Collectible::draw(window); return; } // use the sprite

    // Oval shell: a circle scaled vertically so it's taller than it is wide.
    float r = m_size.x / 2.f;
    sf::CircleShape shell(r);
    shell.setOrigin({r, r});
    shell.setScale({1.f, m_size.y / m_size.x});
    shell.setPosition({m_position.x + m_size.x / 2.f, m_position.y + m_size.y / 2.f});
    shell.setFillColor(Constants::EGG_COLOR);
    shell.setOutlineColor(sf::Color(200, 185, 150));
    shell.setOutlineThickness(2.f);
    window.draw(shell);

    // A couple of brown speckles for character.
    sf::CircleShape speck(2.5f);
    speck.setFillColor(sf::Color(180, 150, 110));
    speck.setPosition({m_position.x + m_size.x * 0.3f, m_position.y + m_size.y * 0.42f});
    window.draw(speck);
    speck.setPosition({m_position.x + m_size.x * 0.58f, m_position.y + m_size.y * 0.6f});
    window.draw(speck);
}
