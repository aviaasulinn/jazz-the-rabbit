#include "ThrownTNT.h"
#include "ResourceManager.h"
#include "Constants.h"

ThrownTNT::ThrownTNT(const sf::Vector2f& position, bool facingRight)
    : GameObject(position, {Constants::THROWN_TNT_WIDTH, Constants::THROWN_TNT_HEIGHT}),
      // Launch up and forward; gravity (applied in update) bends it into an arc.
      m_velocity{facingRight ? Constants::THROWN_TNT_VX : -Constants::THROWN_TNT_VX,
                 Constants::THROWN_TNT_VY},
      m_lifetime(Constants::THROWN_TNT_LIFETIME) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/items/powerups/tnt.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - draw() falls back to the shape crate.
    }
}

void ThrownTNT::update(float deltaTime) {
    m_velocity.y += Constants::THROWN_TNT_GRAVITY * deltaTime; // arc downward
    m_position += m_velocity * deltaTime;
    m_angle += Constants::THROWN_TNT_SPIN * deltaTime;
    m_lifetime -= deltaTime;
    if (m_lifetime <= 0.f) m_active = false; // fuse burned out -> air-burst
}

void ThrownTNT::draw(sf::RenderWindow& window) const {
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

    // Red crate body, spinning about its center.
    sf::RectangleShape body(m_size);
    body.setOrigin(m_size / 2.f);
    body.setPosition(center);
    body.setRotation(rot);
    body.setFillColor(Constants::TNT_COLOR);
    body.setOutlineColor(sf::Color(90, 20, 15));
    body.setOutlineThickness(2.f);
    window.draw(body);

    // Yellow warning band across the middle.
    sf::Vector2f bandSize{m_size.x, m_size.y * 0.34f};
    sf::RectangleShape band(bandSize);
    band.setOrigin(bandSize / 2.f);
    band.setPosition(center);
    band.setRotation(rot);
    band.setFillColor(Constants::TNT_BAND_COLOR);
    window.draw(band);
}

sf::Vector2f ThrownTNT::getCenter() const {
    return m_position + m_size / 2.f;
}

void ThrownTNT::detonate() {
    m_active = false;
}
