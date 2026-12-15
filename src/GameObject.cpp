#include "GameObject.h"

GameObject::GameObject(const sf::Vector2f& position, const sf::Vector2f& size)
    : m_position(position), m_size(size) {}

sf::FloatRect GameObject::getBounds() const {
    return sf::FloatRect(m_position, m_size);
}

bool GameObject::collidesWith(const GameObject& other) const {
    return getBounds().findIntersection(other.getBounds()).has_value();
}

sf::Vector2f GameObject::getPosition() const { return m_position; }
void GameObject::setPosition(const sf::Vector2f& pos) { m_position = pos; }
bool GameObject::isActive() const { return m_active; }
