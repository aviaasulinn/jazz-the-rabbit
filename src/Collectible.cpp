#include "Collectible.h"
#include "Constants.h"
#include <cmath>

Collectible::Collectible(const sf::Vector2f& position, const sf::Vector2f& size, int value)
    : GameObject(position, size), m_value(value), m_baseY(position.y) {}

void Collectible::update(float deltaTime) {
    m_bobTimer += deltaTime;
    m_position.y = m_baseY + Constants::COLLECTIBLE_BOB_AMPLITUDE
                 * std::sin(m_bobTimer * Constants::COLLECTIBLE_BOB_SPEED);
}

void Collectible::draw(sf::RenderWindow& window) const {
    if (m_sprite) {
        sf::Vector2u texSize = m_sprite->getTexture().getSize();
        m_sprite->setScale({m_size.x / static_cast<float>(texSize.x),
                            m_size.y / static_cast<float>(texSize.y)});
        m_sprite->setPosition(m_position);
        window.draw(*m_sprite);
    } else {
        sf::RectangleShape shape(m_size);
        shape.setPosition(m_position);
        shape.setFillColor(sf::Color::Yellow);
        window.draw(shape);
    }
}

void Collectible::attractTo(const sf::Vector2f& target, float speed, float deltaTime) {
    sf::Vector2f delta = target - m_position;
    float dist2 = delta.x * delta.x + delta.y * delta.y;
    if (dist2 > 1.f) {
        float dist = std::sqrt(dist2);
        sf::Vector2f move = (delta / dist) * speed * deltaTime;
        m_position += move;
        m_baseY += move.y; // keep the bob anchor moving with the coin
    }
}
