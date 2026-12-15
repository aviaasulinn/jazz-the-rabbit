#include "MovingObject.h"
#include "Constants.h"

MovingObject::MovingObject(const sf::Vector2f& position, const sf::Vector2f& size, float speed)
    : GameObject(position, size), m_speed(speed) {}

sf::Vector2f MovingObject::getVelocity() const { return m_velocity; }
void MovingObject::setVelocity(const sf::Vector2f& vel) { m_velocity = vel; }

void MovingObject::applyGravity(float deltaTime) {
    m_velocity.y += Constants::GRAVITY * deltaTime;
}

void MovingObject::applyMovement(float deltaTime) {
    m_position += m_velocity * deltaTime;
}
