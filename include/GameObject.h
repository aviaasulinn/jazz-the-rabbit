#pragma once

#include <SFML/Graphics.hpp>
#include <memory>

// Abstract base class for all objects in the game world.
// Every game object has a position, size, and can update/draw itself.
class GameObject {
public:
    GameObject(const sf::Vector2f& position, const sf::Vector2f& size);
    virtual ~GameObject() = default;

    // Update the object's state (pure virtual)
    virtual void update(float deltaTime) = 0;

    // Draw the object to the window (pure virtual)
    virtual void draw(sf::RenderWindow& window) const = 0;

    // Get the axis-aligned bounding box for collision detection
    sf::FloatRect getBounds() const;

    // Check collision with another game object
    bool collidesWith(const GameObject& other) const;

    // Position accessors
    sf::Vector2f getPosition() const;
    void setPosition(const sf::Vector2f& pos);

    // Active state
    bool isActive() const;

protected:
    // Sprite is created after texture is loaded (SFML 3: no default ctor)
    std::unique_ptr<sf::Sprite> m_sprite;
    sf::Vector2f m_position;
    sf::Vector2f m_size;
    bool m_active = true;
};
