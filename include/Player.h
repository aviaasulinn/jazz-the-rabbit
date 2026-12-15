#pragma once

#include "MovingObject.h"
#include "Projectile.h"
#include "Constants.h"
#include <SFML/Window.hpp>
#include <memory>
#include <vector>
#include <cstddef>

class ThrownTNT; // returned by tryThrowTnt

// The player character – Jazz the Rabbit.
// Handles input, jumping, power-up effects, lives, and animation.
class Player : public MovingObject {
public:
    explicit Player(const sf::Vector2f& position);

    void update(float deltaTime) override;
    void draw(sf::RenderWindow& window) const override;

    // Handle discrete key-press events (e.g. jump)
    void handleInput(const sf::Event& event);

    // Handle continuous key-hold states (e.g. move left/right)
    void handleRealtimeInput();

    // ---------- Power-up activation ----------
    void activateShield(float duration);
    void activateMagnet(float duration);

    // ---------- State queries ----------
    void loseLife();
    // Gain one life, capped at the starting maximum (the HUD heart count).
    void addLife();
    bool isAlive() const;
    int getLives() const;
    // Set the current life count (clamped to [0, PLAYER_INITIAL_LIVES]).
    // Used to carry the lives meter over from the previous level.
    void setLives(int lives);
    bool hasShield() const;
    bool hasMagnet() const;
    // Remaining seconds for each timed power-up (0 = inactive). Used by the HUD.
    float getShieldTimeLeft() const;
    float getMagnetTimeLeft() const;

    // Lose a life and start an invulnerability window. Subsequent calls during
    // the window are ignored, so touching an enemy or being shot can't
    // drain lives every single frame.
    void takeDamage();

    // Called by Level each frame to report whether the player's feet are
    // resting on solid ground. A normal jump may only START while this is true
    // (the mid-air double jump is the sole exception — see handleInput).
    void setGrounded(bool grounded);

    // Called by Level each frame: true if the player's center is on a ladder
    // tile. While true, gravity is disabled and up/down keys climb.
    void setOnLadder(bool onLadder);

    // Returns a new bullet if the player wanted to shoot this frame and the
    // shoot cooldown has elapsed; otherwise nullptr.
    std::unique_ptr<Projectile> tryShoot();

    // ---------- Dynamite ----------
    // Collecting a TNT crate stores one stick. getTntCount feeds the HUD.
    void addTnt();
    int getTntCount() const;

    // Returns a thrown stick of dynamite if the player pressed the throw key
    // (Z) this frame and is holding at least one TNT; otherwise nullptr.
    std::unique_ptr<ThrownTNT> tryThrowTnt();

private:
    void jump();
    void updatePowerUps(float deltaTime);

    int m_lives = Constants::PLAYER_INITIAL_LIVES;
    // True only while the feet rest on solid ground. Gates the normal jump so
    // the player can't jump from mid-air; updated every frame by Level.
    bool m_onGround = false;

    // Time remaining (seconds) in which a second jump-key press will be
    // treated as a "double tap" and boost the jump to double height.
    float m_doubleTapWindow = 0.f;

    // Power-up timers (0 = inactive)
    float m_shieldTimer = 0.f;
    float m_magnetTimer = 0.f;
    float m_baseSpeed = Constants::PLAYER_BASE_SPEED;

    // Build-up speed: after running in one direction for a few seconds the
    // player gets a 1.5x multiplier. Resets when stopping or reversing.
    float m_continuousRunTimer = 0.f;
    float m_lastRunDirection = 0.f;

    bool m_facingRight = true;
    bool m_onLadder = false;

    // Shooting: cooldown limits to ~3 shots/sec while X is held.
    float m_shootCooldown = 0.f;
    bool m_wantsToShoot = false;

    // Dynamite: how many sticks are held, and whether Z was pressed this frame.
    int m_tntCount = 0;
    bool m_wantsToThrow = false;

    // Brief invulnerability window after taking damage (touching an enemy or
    // being hit by a bullet). Player visually flashes while > 0.
    float m_invulnerabilityTimer = 0.f;

    // Animation: a standing texture plus a run cycle (several frames).
    // Pointers into ResourceManager's cache, which outlives the Player.
    const sf::Texture* m_standingTex = nullptr;
    std::vector<const sf::Texture*> m_runFrames;
    // Jump poses, shown while airborne. The frame is chosen by vertical velocity
    // (rise -> apex -> fall), so frames should run launch..fall in order.
    std::vector<const sf::Texture*> m_jumpFrames;
    // Climb animation, shown while on a ladder/rope (advances only while moving).
    std::vector<const sf::Texture*> m_climbFrames;
    std::size_t m_climbFrameIndex = 0;
    float m_climbTimer = 0.f;
    std::size_t m_runFrameIndex = 0;
    float m_animationTimer = 0.f;
    float m_runBobOffset = 0.f; // vertical sprite offset only (not the hitbox)
    float m_shieldAngle = 0.f;  // rotates the shield orbs / halo
    // Optional halo texture drawn around the player while the shield is active
    // (null -> the procedural orbiting orbs are drawn instead).
    const sf::Texture* m_shieldHaloTex = nullptr;
};
