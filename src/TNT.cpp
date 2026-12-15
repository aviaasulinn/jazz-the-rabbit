#include "TNT.h"
#include "Player.h"
#include "ScoreManager.h"
#include "ResourceManager.h"
#include "Constants.h"

TNT::TNT(const sf::Vector2f& position)
    : Collectible(position,
                  {Constants::TNT_WIDTH, Constants::TNT_HEIGHT},
                  Constants::TNT_VALUE) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/items/powerups/tnt.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - TNT::draw falls back to the shape crate below.
    }
}

void TNT::onCollect(Player& player, ScoreManager& score) {
    m_active = false;
    score.addPoints(m_value);
    // Store a stick of dynamite. The player throws it later with Z; the Level
    // handles the thrown crate's flight and explosion.
    player.addTnt();
}

void TNT::draw(sf::RenderWindow& window) const {
    if (m_sprite) { Collectible::draw(window); return; } // use the sprite

    // Red crate body
    sf::RectangleShape body(m_size);
    body.setPosition(m_position);
    body.setFillColor(Constants::TNT_COLOR);
    body.setOutlineColor(sf::Color(90, 20, 15));
    body.setOutlineThickness(2.f);
    window.draw(body);

    // Yellow warning band across the middle
    sf::RectangleShape band({m_size.x, m_size.y * 0.34f});
    band.setPosition({m_position.x, m_position.y + m_size.y * 0.33f});
    band.setFillColor(Constants::TNT_BAND_COLOR);
    window.draw(band);

    // A short fuse poking out the top
    sf::RectangleShape fuse({3.f, m_size.y * 0.22f});
    fuse.setPosition({m_position.x + m_size.x * 0.5f - 1.5f,
                      m_position.y - m_size.y * 0.2f});
    fuse.setFillColor(sf::Color(60, 40, 20));
    window.draw(fuse);
}
