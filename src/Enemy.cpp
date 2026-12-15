#include "Enemy.h"
#include "ResourceManager.h"
#include <filesystem>

Enemy::Enemy(const sf::Vector2f& position, const sf::Vector2f& size, float speed)
    : MovingObject(position, size, speed) {}

void Enemy::draw(sf::RenderWindow& window) const {
    if (m_sprite) {
        sf::Vector2u texSize = m_sprite->getTexture().getSize();
        float scaleX = m_size.x / static_cast<float>(texSize.x);
        float scaleY = m_size.y / static_cast<float>(texSize.y);
        if (m_facingRight) {
            m_sprite->setScale({scaleX, scaleY});
            m_sprite->setPosition(m_position);
        } else {
            // Mirror horizontally; shift x by width so the bounding box still
            // lines up with the world position.
            m_sprite->setScale({-scaleX, scaleY});
            m_sprite->setPosition({m_position.x + m_size.x, m_position.y});
        }
        window.draw(*m_sprite);
    } else {
        sf::RectangleShape shape(m_size);
        shape.setPosition(m_position);
        shape.setFillColor(sf::Color::Red);
        window.draw(shape);
    }
}

bool Enemy::isDefeated() const { return m_defeated; }
void Enemy::defeat() { m_defeated = true; m_active = false; }

void Enemy::loadFrames(const std::string& prefix) {
    auto& rm = ResourceManager::instance();
    std::vector<const sf::Texture*> frames;
    for (int i = 1; i <= 16; ++i) {
        std::string path = prefix + std::to_string(i) + ".png";
        // Check existence first: the "next frame is missing" probe is expected,
        // so avoid the failed load that would spam the console.
        if (!std::filesystem::exists(path)) break;
        try { frames.push_back(&rm.getTexture(path)); }
        catch (...) { break; }
    }
    if (!frames.empty()) setFrames(std::move(frames));
}

void Enemy::setFrames(std::vector<const sf::Texture*> frames) {
    m_frames = std::move(frames);
    if (!m_frames.empty() && m_frames[0])
        m_sprite = std::make_unique<sf::Sprite>(*m_frames[0]);
}

void Enemy::advanceFrames(float deltaTime, float interval) {
    if (m_frames.size() < 2 || !m_sprite) return;
    m_frameTimer += deltaTime;
    if (m_frameTimer >= interval) {
        m_frameTimer = 0.f;
        m_frameIndex = (m_frameIndex + 1) % m_frames.size();
        if (m_frames[m_frameIndex])
            m_sprite->setTexture(*m_frames[m_frameIndex]);
    }
}
