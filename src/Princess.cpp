#include "Princess.h"
#include "Constants.h"
#include "ResourceManager.h"
#include <cmath>

Princess::Princess(const sf::Vector2f& position)
    : GameObject(position,
                 {Constants::PRINCESS_WIDTH, Constants::PRINCESS_HEIGHT}),
      m_baseY(position.y) {
    try {
        auto& texture = ResourceManager::instance()
            .getTexture("resources/textures/characters/princess/princess.png");
        m_sprite = std::make_unique<sf::Sprite>(texture);
    } catch (...) {
        // Texture missing - Princess::draw falls back to the drawn figure.
    }
}

void Princess::update(float deltaTime) {
    m_bobTimer += deltaTime;
}

void Princess::draw(sf::RenderWindow& window) const {
    const float bob = std::sin(m_bobTimer * 2.f) * 3.f;
    const sf::Vector2f p{m_position.x, m_baseY + bob};
    const sf::Vector2f s = m_size;

    // If a texture was loaded, draw it scaled to the princess's box (with the
    // idle bob) and skip the drawn figure below.
    if (m_sprite) {
        sf::Vector2u ts = m_sprite->getTexture().getSize();
        // Mirror horizontally so she faces LEFT — toward the player, who
        // approaches from that side (the texture itself faces right). The +s.x
        // shift keeps the sprite aligned with her world position after mirroring.
        m_sprite->setScale({-s.x / static_cast<float>(ts.x),
                            s.y / static_cast<float>(ts.y)});
        m_sprite->setPosition({p.x + s.x, p.y});
        window.draw(*m_sprite);
        return;
    }

    // ---- Dress (a trapezoid widening toward the floor) ----
    sf::ConvexShape dress(4);
    dress.setPoint(0, {p.x + s.x * 0.40f, p.y + s.y * 0.40f});
    dress.setPoint(1, {p.x + s.x * 0.60f, p.y + s.y * 0.40f});
    dress.setPoint(2, {p.x + s.x * 1.00f, p.y + s.y * 1.00f});
    dress.setPoint(3, {p.x + s.x * 0.00f, p.y + s.y * 1.00f});
    dress.setFillColor(Constants::PRINCESS_DRESS);
    dress.setOutlineColor(sf::Color(200, 70, 150));
    dress.setOutlineThickness(2.f);
    window.draw(dress);

    // Torso
    sf::RectangleShape torso({s.x * 0.30f, s.y * 0.22f});
    torso.setPosition({p.x + s.x * 0.35f, p.y + s.y * 0.30f});
    torso.setFillColor(Constants::PRINCESS_DRESS);
    window.draw(torso);

    // ---- Head ----
    sf::CircleShape head(s.x * 0.26f);
    head.setPosition({p.x + s.x * 0.24f, p.y + s.y * 0.08f});
    head.setFillColor(Constants::PRINCESS_SKIN);
    window.draw(head);

    // ---- Crown: a band with three points ----
    sf::RectangleShape band({s.x * 0.50f, s.y * 0.06f});
    band.setPosition({p.x + s.x * 0.25f, p.y + s.y * 0.02f});
    band.setFillColor(Constants::PRINCESS_CROWN);
    window.draw(band);

    sf::CircleShape point(s.x * 0.07f, 3);
    point.setFillColor(Constants::PRINCESS_CROWN);
    point.setPosition({p.x + s.x * 0.25f, p.y - s.y * 0.04f});
    window.draw(point);
    point.setPosition({p.x + s.x * 0.435f, p.y - s.y * 0.04f});
    window.draw(point);
    point.setPosition({p.x + s.x * 0.62f, p.y - s.y * 0.04f});
    window.draw(point);
}
