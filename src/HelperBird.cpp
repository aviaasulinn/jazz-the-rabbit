#include "HelperBird.h"
#include "ResourceManager.h"
#include "Constants.h"
#include <cmath>
#include <filesystem>

HelperBird::HelperBird(const sf::Vector2f& position)
    : GameObject(position, {Constants::BIRD_WIDTH, Constants::BIRD_HEIGHT}) {
    // Wing-flap frames ("helper bird 1.png", "2", ...) — load until the next
    // frame is missing. No art at all leaves m_frames empty and draw() falls
    // back to the shape bird.
    auto& rm = ResourceManager::instance();
    const std::string prefix =
        "resources/textures/items/powerups/helper bird/helper bird ";
    for (int i = 1; i <= 16; ++i) {
        std::string path = prefix + std::to_string(i) + ".png";
        if (!std::filesystem::exists(path)) break;
        try { m_frames.push_back(&rm.getTexture(path)); }
        catch (...) { break; }
    }
    if (!m_frames.empty())
        m_sprite = std::make_unique<sf::Sprite>(*m_frames[0]);
}

void HelperBird::update(float deltaTime) {
    if (m_shootCooldown > 0.f) m_shootCooldown -= deltaTime;
    m_bobTimer += deltaTime;
    m_lifetime -= deltaTime;
    if (m_lifetime <= 0.f) m_active = false; // flies off after BIRD_LIFETIME

    // Cycle the wing-flap frames.
    if (m_frames.size() >= 2 && m_sprite) {
        m_frameTimer += deltaTime;
        if (m_frameTimer >= Constants::BIRD_FRAME_INTERVAL) {
            m_frameTimer = 0.f;
            m_frameIndex = (m_frameIndex + 1) % m_frames.size();
            m_sprite->setTexture(*m_frames[m_frameIndex], /*resetRect=*/true);
        }
    }
}

void HelperBird::follow(const sf::Vector2f& playerCenter, float deltaTime) {
    // Hover spot: an offset from the player, plus a gentle vertical bob.
    sf::Vector2f targetCenter{
        playerCenter.x + Constants::BIRD_FOLLOW_OFFSET_X,
        playerCenter.y + Constants::BIRD_FOLLOW_OFFSET_Y
            + std::sin(m_bobTimer * 3.f) * 6.f
    };
    sf::Vector2f target = targetCenter - m_size / 2.f; // convert to top-left

    sf::Vector2f delta = target - m_position;
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    float step = Constants::BIRD_FOLLOW_SPEED * deltaTime;
    if (dist <= step || dist == 0.f)
        m_position = target;
    else
        m_position += delta * (step / dist);
}

sf::Vector2f HelperBird::getCenter() const {
    return m_position + m_size / 2.f;
}

bool HelperBird::canShoot() const { return m_shootCooldown <= 0.f; }

std::unique_ptr<Projectile> HelperBird::shootAt(const sf::Vector2f& targetCenter) {
    m_shootCooldown = Constants::BIRD_SHOOT_COOLDOWN;
    sf::Vector2f center = getCenter();
    // Turn toward the target so the shot leaves from the beak, facing it.
    m_facingRight = targetCenter.x >= center.x;
    sf::Vector2f spawn{
        m_position.x + (m_facingRight ? m_size.x : -Constants::PLAYER_MUZZLE_OFFSET),
        center.y - Constants::PROJECTILE_HEIGHT / 2.f
    };
    return std::make_unique<Projectile>(spawn, m_facingRight, /*hostile=*/false);
}

void HelperBird::draw(sf::RenderWindow& window) const {
    if (m_sprite) {
        sf::Vector2u texSize = m_sprite->getTexture().getSize();
        float scaleX = m_size.x / static_cast<float>(texSize.x);
        float scaleY = m_size.y / static_cast<float>(texSize.y);
        // Mirror horizontally to face the travel/aim direction.
        if (m_facingRight) {
            m_sprite->setScale({scaleX, scaleY});
            m_sprite->setPosition(m_position);
        } else {
            m_sprite->setScale({-scaleX, scaleY});
            m_sprite->setPosition({m_position.x + m_size.x, m_position.y});
        }
        window.draw(*m_sprite);
        return;
    }

    // Body
    sf::RectangleShape body(m_size);
    body.setPosition(m_position);
    body.setFillColor(Constants::BIRD_COLOR);
    body.setOutlineColor(sf::Color(30, 70, 150));
    body.setOutlineThickness(2.f);
    window.draw(body);

    // Lighter belly
    sf::RectangleShape belly({m_size.x * 0.5f, m_size.y * 0.45f});
    belly.setPosition({m_position.x + m_size.x * 0.25f,
                       m_position.y + m_size.y * 0.45f});
    belly.setFillColor(Constants::BIRD_BELLY_COLOR);
    window.draw(belly);

    // Beak pointing in the facing direction
    sf::RectangleShape beak({m_size.x * 0.25f, 5.f});
    float beakY = m_position.y + m_size.y * 0.4f;
    if (m_facingRight)
        beak.setPosition({m_position.x + m_size.x, beakY});
    else
        beak.setPosition({m_position.x - m_size.x * 0.25f, beakY});
    beak.setFillColor(sf::Color(245, 180, 40));
    window.draw(beak);

    // Eye
    sf::CircleShape eye(2.5f);
    eye.setFillColor(sf::Color::Black);
    float eyeX = m_facingRight ? (m_position.x + m_size.x * 0.6f)
                               : (m_position.x + m_size.x * 0.25f);
    eye.setPosition({eyeX, m_position.y + m_size.y * 0.22f});
    window.draw(eye);
}
