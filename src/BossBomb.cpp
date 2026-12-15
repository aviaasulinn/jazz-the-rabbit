#include "BossBomb.h"
#include "ResourceManager.h"
#include "Constants.h"

BossBomb::BossBomb(const sf::Vector2f& position, bool facingRight)
    : GameObject(position, {Constants::BOSS_BOMB_WIDTH, Constants::BOSS_BOMB_HEIGHT}),
      // Launch up and forward (toward the player, whom the boss faces); gravity
      // in update bends it into an arc.
      m_velocity{facingRight ? Constants::BOSS_BOMB_VX : -Constants::BOSS_BOMB_VX,
                 Constants::BOSS_BOMB_VY},
      m_lifetime(Constants::BOSS_BOMB_LIFETIME) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/characters/enemies/boss/boss bomb.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - draw() falls back to a dark round bomb.
    }
}

void BossBomb::update(float deltaTime) {
    m_velocity.y += Constants::BOSS_BOMB_GRAVITY * deltaTime; // arc downward
    m_position += m_velocity * deltaTime;
    m_angle += Constants::BOSS_BOMB_SPIN * deltaTime;
    m_lifetime -= deltaTime;
    if (m_lifetime <= 0.f) m_active = false; // fuse burned out -> air-burst
}

void BossBomb::draw(sf::RenderWindow& window) const {
    const sf::Vector2f center = getCenter();
    const sf::Angle rot = sf::degrees(m_angle);

    if (m_sprite) {
        sf::Vector2u ts = m_sprite->getTexture().getSize();
        m_sprite->setOrigin({ts.x / 2.f, ts.y / 2.f});
        m_sprite->setScale({m_size.x / static_cast<float>(ts.x),
                            m_size.y / static_cast<float>(ts.y)});
        m_sprite->setPosition(center);
        m_sprite->setRotation(rot);
        window.draw(*m_sprite);
        return;
    }

    // Fallback: a dark round bomb.
    sf::CircleShape body(m_size.x / 2.f);
    body.setOrigin({m_size.x / 2.f, m_size.x / 2.f});
    body.setPosition(center);
    body.setFillColor(sf::Color(30, 30, 38));
    body.setOutlineColor(sf::Color(90, 90, 100));
    body.setOutlineThickness(2.f);
    window.draw(body);
}

sf::Vector2f BossBomb::getCenter() const {
    return m_position + m_size / 2.f;
}

void BossBomb::detonate() {
    m_active = false;
}
