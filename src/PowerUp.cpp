#include "PowerUp.h"
#include <cmath>
#include <cstdint>

PowerUp::PowerUp(const sf::Vector2f& position, const sf::Vector2f& size,
                 float duration, sf::Color color)
    : GameObject(position, size), m_duration(duration), m_color(color) {}

void PowerUp::update(float deltaTime) {
    m_glowTimer += deltaTime;
}

void PowerUp::draw(sf::RenderWindow& window) const {
    if (m_sprite) {
        // Scale the sprite to the power-up's size and draw it.
        sf::Vector2u texSize = m_sprite->getTexture().getSize();
        m_sprite->setScale({m_size.x / static_cast<float>(texSize.x),
                            m_size.y / static_cast<float>(texSize.y)});
        m_sprite->setPosition(m_position);
        window.draw(*m_sprite);
        return;
    }

    sf::RectangleShape shape(m_size);
    shape.setPosition(m_position);
    float alpha = 180.f + 75.f * std::sin(m_glowTimer * 3.f);
    auto a = static_cast<uint8_t>(alpha);
    sf::Color c = m_color;
    c.a = a;
    shape.setFillColor(c);
    // Thin white outline so the colored fill pops against any background
    shape.setOutlineColor(sf::Color(255, 255, 255, a));
    shape.setOutlineThickness(2.f);
    window.draw(shape);
}

