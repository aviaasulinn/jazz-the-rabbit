#pragma once

#include "MovingObject.h"
#include "Projectile.h"
#include <memory>
#include <vector>
#include <cstddef>
#include <string>

// Abstract base class for all enemy types.
// Each concrete enemy defines its own AI in update().
class Enemy : public MovingObject {
public:
    Enemy(const sf::Vector2f& position, const sf::Vector2f& size, float speed);
    virtual ~Enemy() = default;

    // Each enemy type implements its own AI
    virtual void update(float deltaTime) override = 0;

    // Common draw for all enemies
    void draw(sf::RenderWindow& window) const override;

    // Defeat state
    bool isDefeated() const;
    void defeat();

    // Called when a player bullet (damage 1) or a TNT blast (larger damage)
    // strikes this enemy. Returns true if the hit defeated it. Default: any hit
    // defeats a normal enemy regardless of amount. The Boss overrides this to
    // subtract from a health bar so it soaks up many hits before going down.
    virtual bool absorbHit(int damage = 1) { (void)damage; defeat(); return true; }

    // Whether the enemy should be snapped to the ground tile by physics.
    // Override and return false for enemies that fly / float freely.
    virtual bool affectedByGround() const { return true; }

    // If true, the enemy reverses direction when it's about to walk off the
    // edge of its current platform. Patrolling enemies want this; chasers don't.
    virtual bool turnsAtEdges() const { return false; }

    // The world Y at which Level samples this enemy's left/right sides for wall
    // collisions. Defaults to the given vertical center. FlyingEnemy overrides
    // it to a STABLE height (ignoring its sine bob) so wall detection doesn't
    // flicker as it bobs — which made it jitter against walls.
    virtual float wallProbeY(float centerY) const { return centerY; }

    // Whether this enemy can climb ladders/ropes to follow the player
    // vertically. Default no; ChasingEnemy overrides. When true, Level reports
    // ladder overlap via setOnLadder and skips ground/wall snapping while on it.
    virtual bool canClimb() const { return false; }
    void setOnLadder(bool onLadder) { m_onLadder = onLadder; }
    bool isOnLadder() const { return m_onLadder; }

    // Override to make an enemy that fires periodically. Default is no shooting.
    virtual std::unique_ptr<Projectile> tryShoot() { return nullptr; }

protected:
    // Frame-based animation. A subclass passes its (cached) frame textures to
    // setFrames in its constructor; calling advanceFrames each update cycles
    // through them by swapping the sprite's texture.
    void setFrames(std::vector<const sf::Texture*> frames);
    void advanceFrames(float deltaTime, float interval);

    // Load every frame named "<prefix>1.png", "<prefix>2.png", ... up to the
    // first one that is missing, then set them as the animation frames. Lets an
    // enemy use any number of frames without code changes.
    void loadFrames(const std::string& prefix);

    bool m_defeated = false;
    // True while overlapping a ladder/rope (set by Level for climbers).
    bool m_onLadder = false;
    // Direction the sprite is drawn facing. Subclasses update this whenever
    // their velocity changes so Enemy::draw can mirror the sprite horizontally.
    bool m_facingRight = true;

    // Animation state.
    std::vector<const sf::Texture*> m_frames;
    std::size_t m_frameIndex = 0;
    float m_frameTimer = 0.f;
};
