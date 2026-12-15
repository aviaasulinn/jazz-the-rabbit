#include "Projectile.h"
#include "ResourceManager.h"
#include "Constants.h"

Projectile::Projectile(const sf::Vector2f& position, bool facingRight, bool hostile)
    : GameObject(position, {Constants::PROJECTILE_WIDTH, Constants::PROJECTILE_HEIGHT}),
      m_velocity{facingRight ? Constants::PROJECTILE_SPEED : -Constants::PROJECTILE_SPEED, 0.f},
      // Enemy bullets fizzle out fast (~450px range); player bullets carry
      // across most of the screen (~1350px).
      m_lifetime(hostile ? Constants::ENEMY_BULLET_LIFETIME
                         : Constants::PLAYER_BULLET_LIFETIME),
      m_hostile(hostile),
      m_facingRight(facingRight) {
    try {
        const std::string path = hostile
            ? "resources/textures/items/projectiles/enemyBullet.png"
            : "resources/textures/items/projectiles/playerBullet.png";
        auto& texture = ResourceManager::instance().getTexture(path);
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing — draw() will fall back to a colored rectangle
    }
}

void Projectile::update(float deltaTime) {
    m_position += m_velocity * deltaTime;
    m_lifetime -= deltaTime;
    if (m_lifetime <= 0.f) m_active = false;
}

void Projectile::draw(sf::RenderWindow& window) const {
    if (m_sprite) {
        sf::Vector2u texSize = m_sprite->getTexture().getSize();
        float scaleX = m_size.x / static_cast<float>(texSize.x);
        float scaleY = m_size.y / static_cast<float>(texSize.y);
        if (m_facingRight) {
            m_sprite->setScale({scaleX, scaleY});
            m_sprite->setPosition(m_position);
        } else {
            // Mirror horizontally; shift x by width so the hitbox lines up.
            m_sprite->setScale({-scaleX, scaleY});
            m_sprite->setPosition({m_position.x + m_size.x, m_position.y});
        }
        window.draw(*m_sprite);
    } else {
        sf::RectangleShape shape(m_size);
        shape.setPosition(m_position);
        if (m_hostile) {
            shape.setFillColor(sf::Color(255, 60, 60));
            shape.setOutlineColor(sf::Color(150, 20, 20));
        } else {
            shape.setFillColor(sf::Color(255, 220, 50));
            shape.setOutlineColor(sf::Color(200, 100, 0));
        }
        shape.setOutlineThickness(1.f);
        window.draw(shape);
    }
}

void Projectile::hit() { m_active = false; }
