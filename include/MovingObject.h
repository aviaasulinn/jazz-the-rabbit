#pragma once

#include "GameObject.h"

// Abstract class for objects that move (player, enemies).
// Adds velocity, speed, and gravity support to GameObject.
class MovingObject : public GameObject {
public:
    MovingObject(const sf::Vector2f& position, const sf::Vector2f& size, float speed);
    virtual ~MovingObject() = default;

    // Still pure virtual – each subclass defines its own movement
    virtual void update(float deltaTime) override = 0;

    // Velocity accessors
    sf::Vector2f getVelocity() const;
    void setVelocity(const sf::Vector2f& vel);

protected:
    // Apply gravitational acceleration to vertical velocity
    void applyGravity(float deltaTime);

    // Move the object by its current velocity * deltaTime
    void applyMovement(float deltaTime);

    sf::Vector2f m_velocity{0.f, 0.f};
    float m_speed;
};
