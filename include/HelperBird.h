#pragma once

#include "GameObject.h"
#include "Projectile.h"
#include "Constants.h"
#include <memory>
#include <vector>

// A small bird that hatches from an egg, follows the player, and automatically
// fires a player-style bullet at the nearest enemy in range (the Level drives
// its targeting). It floats freely — no gravity, and it doesn't collide with
// the world.
class HelperBird : public GameObject {
public:
    explicit HelperBird(const sf::Vector2f& position);

    void update(float deltaTime) override;          // ticks shoot cooldown + bob
    void draw(sf::RenderWindow& window) const override;

    // Glide toward a hover spot near the player.
    void follow(const sf::Vector2f& playerCenter, float deltaTime);

    // Center of the bird, used by the Level to find the nearest enemy.
    sf::Vector2f getCenter() const;

    // True once the cooldown has elapsed and the bird may fire again.
    bool canShoot() const;

    // Fire a (non-hostile) bullet from the beak horizontally toward
    // targetCenter (turning to face it) and restart the cooldown. Only call
    // when canShoot() is true.
    std::unique_ptr<Projectile> shootAt(const sf::Vector2f& targetCenter);

private:
    // Wing-flap animation frames ("helper bird 1.png", "2", ...); empty if the
    // art is missing, in which case draw() falls back to the shape bird.
    std::vector<const sf::Texture*> m_frames;
    std::size_t m_frameIndex = 0;
    float m_frameTimer = 0.f;

    float m_shootCooldown = 0.f;
    float m_bobTimer = 0.f;
    float m_lifetime = Constants::BIRD_LIFETIME; // flies off after this many seconds
    bool m_facingRight = true;
};
